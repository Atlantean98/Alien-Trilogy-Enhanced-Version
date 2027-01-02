#pragma once
#include <windows.h>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>
// Windows' Compression API (cabinet.dll, Windows 8 and later), used by replays and the packed cinematics. Its MinGW header
// hides it for the older Windows version this build targets, so the calls are declared here.
#if defined(_WIN32)
extern "C" {
typedef void* COMPRESSOR_HANDLE;typedef void* DECOMPRESSOR_HANDLE;
__declspec(dllimport) BOOL WINAPI CreateCompressor(DWORD,void*,COMPRESSOR_HANDLE*);
__declspec(dllimport) BOOL WINAPI Compress(COMPRESSOR_HANDLE,const void*,SIZE_T,void*,SIZE_T,SIZE_T*);
__declspec(dllimport) BOOL WINAPI CloseCompressor(COMPRESSOR_HANDLE);
__declspec(dllimport) BOOL WINAPI CreateDecompressor(DWORD,void*,DECOMPRESSOR_HANDLE*);
__declspec(dllimport) BOOL WINAPI Decompress(DECOMPRESSOR_HANDLE,const void*,SIZE_T,void*,SIZE_T,SIZE_T*);
__declspec(dllimport) BOOL WINAPI CloseDecompressor(DECOMPRESSOR_HANDLE);
}
#else
// Linux has no cabinet.dll. The same names and signatures are kept so the replay
// and movie code still compiles and links, but every call fails here: replays are
// written and read with the game's own zero-run packing (format 3) and movies are
// left switched off, which the callers already treat as "unavailable".
extern "C" {
typedef void* COMPRESSOR_HANDLE;typedef void* DECOMPRESSOR_HANDLE;
inline BOOL CreateCompressor(DWORD,void*,COMPRESSOR_HANDLE*){return FALSE;}
inline BOOL Compress(COMPRESSOR_HANDLE,const void*,SIZE_T,void*,SIZE_T,SIZE_T*){return FALSE;}
inline BOOL CloseCompressor(COMPRESSOR_HANDLE){return FALSE;}
inline BOOL CreateDecompressor(DWORD,void*,DECOMPRESSOR_HANDLE*){return FALSE;}
inline BOOL Decompress(DECOMPRESSOR_HANDLE,const void*,SIZE_T,void*,SIZE_T,SIZE_T*){return FALSE;}
inline BOOL CloseDecompressor(COMPRESSOR_HANDLE){return FALSE;}
}
inline bool explorerUnderWine(){return false;}
#endif
inline constexpr DWORD CompressXpress=3,CompressXpressHuff=4,CompressLzms=5;   // COMPRESS_ALGORITHM_*

// Wine and Proton (Steam Deck, Linux, GameHub on Android) export these calls but only as stubs: calling one raises Wine's
// "unimplemented function" exception (0x80000100), which no C++ handler catches, so the game closed at the first replay
// frame of a level. Their ntdll exports wine_get_version, which Windows never has; there the game uses its own packing.
// The self-tests can switch it on (explorerForceBuiltinPacking) to exercise that path on Windows.
inline bool explorerForceBuiltinPacking=false;
#if defined(_WIN32)
inline bool explorerUnderWine(){
    static const bool wine=[]{const auto ntdll=GetModuleHandleW(L"ntdll.dll");return ntdll&&GetProcAddress(ntdll,"wine_get_version")!=nullptr;}();
    return wine;
}
#endif
inline bool explorerWindowsCompression(){
#if defined(_WIN32)
    return !explorerUnderWine()&&!explorerForceBuiltinPacking;
#else
    return false;   // no cabinet.dll: always use the game's own zero-run packing
#endif
}

// The game's own packing, for replay frames where Windows' is missing. Replay frames are XORed with the frame before, so
// they are mostly zero: each step is a varint n, then for even n a run of n/2 literal bytes, for odd n a run of n/2 zeros.
inline void explorerVarint(std::vector<unsigned char>& out,std::uint64_t value){
    while(value>=128){out.push_back(static_cast<unsigned char>(value|128));value>>=7;}
    out.push_back(static_cast<unsigned char>(value));
}
inline std::vector<unsigned char> explorerPackZeros(std::span<const unsigned char> data){
    std::vector<unsigned char> out;out.reserve(data.size()/4+16);
    size_t at=0;
    while(at<data.size()){
        size_t zeros=0;while(at+zeros<data.size()&&!data[at+zeros])++zeros;
        if(zeros>=4||at+zeros==data.size()){if(zeros){explorerVarint(out,std::uint64_t(zeros)*2+1);at+=zeros;}continue;}
        // a literal run lasts until the next run of four or more zeros
        size_t end=at;
        while(end<data.size()){if(!data[end]){size_t run=0;while(end+run<data.size()&&!data[end+run]&&run<4)++run;if(run>=4||end+run==data.size())break;end+=run;}else ++end;}
        explorerVarint(out,std::uint64_t(end-at)*2);out.insert(out.end(),data.begin()+at,data.begin()+end);at=end;
    }
    return out;
}
inline void explorerUnpackZeros(std::span<const unsigned char> packed,std::span<unsigned char> out){
    size_t in=0,at=0;
    while(in<packed.size()){
        std::uint64_t value=0;unsigned shift=0;
        for(;;){if(in>=packed.size()||shift>56)throw std::runtime_error("Damaged replay frame");const auto byte=packed[in++];value|=std::uint64_t(byte&127)<<shift;if(!(byte&128))break;shift+=7;}
        const auto count=value>>1;
        if(count>out.size()-at)throw std::runtime_error("Damaged replay frame");
        if(value&1)std::fill_n(out.begin()+at,count,0);
        else{if(count>packed.size()-in)throw std::runtime_error("Damaged replay frame");std::copy_n(packed.begin()+in,count,out.begin()+at);in+=count;}
        at+=count;
    }
    if(at!=out.size())throw std::runtime_error("Damaged replay frame");
}
