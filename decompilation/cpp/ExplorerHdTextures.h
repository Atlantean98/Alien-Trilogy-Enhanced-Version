#pragma once
// Optional HD textures (Options > Graphics > HD textures, off by default): higher-resolution images for the original
// texture pages, from a texture pack placed anywhere under textures/ beside the game. Made for ElectronicRave's Alien
// Trilogy HD Texture Pack (credited in the credits). textures/index.txt says which image covers which page and where
// (tools/build_hd_texture_index.py matched them by picture); a page is known by an FNV-1a hash of its raw texels and its
// palette bank, so the same page is found whichever file or level loads it. Enemy sprite frames are known by an FNV-1a
// hash of their decoded pixels (the index's sprite lines come from frames dumped by the --sprite-dump probe).
// With this on, a GPU renderer draws the first-person weapon itself (ExplorerGpu::hudSprite), so its frames get theirs too.
// Only the GPU renderers draw them (ExplorerGpu swaps the image in when it uploads a page); software keeps the originals.
// Dump textures (Modern Enhancements): every page and sprite frame a GPU renderer uploads is saved once to textures/dump/
// as a PNG, with an index.txt in the same format. Copied to textures/<any name>/ and edited, it loads as a pack of its own
// (every index.txt under textures/ is read, except dump's). Images may keep the original size (a recolour) or be larger.
// The HUD's art is dumped too (hud-*.png: panels, digits, letters, tracker frames) and replaced the same way (issue 72).
#define NOMINMAX
#include <windows.h>
#if defined(_WIN32)
#include <wincodec.h>
#else
#include <stb_image.h>         /* the Linux HD-texture codec: public domain, vendored under third_party/stb */
#include <stb_image_write.h>
#endif
#include <ctype.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <set>
#include <string>
#include <vector>

class ExplorerHdTextures {
public:
    struct Image {unsigned width=0,height=0;std::vector<unsigned> pixels;};   // 0xAARRGGBB, alpha 0 = see-through
    // Never destroyed: global scenes let go of their pages after other statics have gone.
    static ExplorerHdTextures& current(){static auto* instance=new ExplorerHdTextures;return *instance;}

    static uint64_t key(const unsigned char* texels,size_t texelBytes,const unsigned char* palette,size_t paletteBytes){
        uint64_t h=0xcbf29ce484222325ull;
        for(size_t i=0;i<texelBytes;++i)h=(h^texels[i])*0x100000001b3ull;
        for(size_t i=0;i<paletteBytes;++i)h=(h^palette[i])*0x100000001b3ull;
        return h;}

    // Turn the images on or off; true when that changed (the GPU must then upload its pages again).
    bool enable(bool on,const std::filesystem::path& root){
        std::lock_guard lock(mutex);if(on&&!indexed){indexed=true;readIndex(root);}
        if(on==enabled)return false;enabled=on;if(!on)cache.clear();return true;}
    bool on()const{return enabled;}
    // Self-tests: read the packs again at the next enable (another fixture folder).
    void forgetIndex(){std::lock_guard lock(mutex);indexed=false;entries.clear();cache.clear();}
    // Start or stop saving textures to <root>/textures/dump; true when it started (the GPU must upload its pages again).
    bool dump(bool on,const std::filesystem::path& root){
        std::lock_guard lock(mutex);if(on==dumping)return false;dumping=on;if(!on)return false;
        dumpFolder=root/"textures"/"dump";dumped.clear();std::ifstream f(dumpFolder/"index.txt");std::string hex;
        while(f>>hex){try{dumped.insert(std::stoull(hex,nullptr,16));}catch(...){}std::getline(f,hex);}
        return true;}
    bool dumpingTextures()const{return dumping;}
    unsigned images()const{return unsigned(entries.size());}

    // ExplorerTextures says which pages it holds (bind) and when it lets them go (unbind).
    void bind(const std::vector<unsigned>* page,uint64_t pageKey){std::lock_guard lock(mutex);keys[page]=pageKey;}
    void unbind(const std::vector<unsigned>* page){std::lock_guard lock(mutex);auto it=keys.find(page);if(it==keys.end())return;auto k=it->second;keys.erase(it);
        if(std::none_of(keys.begin(),keys.end(),[&](auto& e){return e.second==k;}))cache.erase(k);}

    // The HD image for a 256x256 page, or null (off, no image for it, or the image could not be read).
    const Image* image(const std::vector<unsigned>* page){
        std::lock_guard lock(mutex);if(!page||page->size()!=65536)return nullptr;
        auto k=keys.find(page);if(k!=keys.end()&&dumping)save(k->second,*page,256,256,"page");
        if(!enabled||k==keys.end())return nullptr;auto e=entries.find(k->second);if(e==entries.end())return nullptr;
        if(auto c=cache.find(k->second);c!=cache.end())return c->second.width?&c->second:nullptr;
        auto& out=cache[k->second];build(*page,256,256,e->second,out);return out.width?&out:nullptr;}

    // The HD image for an enemy sprite frame (w x h, 0xAARRGGBB), known by its pixels; null when off or none.
    const Image* sprite(const std::vector<unsigned>& pixels,unsigned w,unsigned h){
        std::lock_guard lock(mutex);if(pixels.size()!=size_t(w)*h||!w||(!dumping&&(!enabled||entries.empty())))return nullptr;
        const auto k=key(reinterpret_cast<const unsigned char*>(pixels.data()),pixels.size()*4,nullptr,0);
        if(dumping)save(k,pixels,w,h,"sprite");
        if(!enabled)return nullptr;auto e=entries.find(k);if(e==entries.end())return nullptr;
        for(auto& entry:e->second)if(entry.x||entry.y||entry.w!=w||entry.h!=h)return nullptr;
        // Built afresh into one buffer, not kept: the GPU holds its own copy once uploaded, and there are hundreds of frames.
        scratch={};build(pixels,w,h,e->second,scratch);return scratch.width?&scratch:nullptr;}

    // The HD image for a piece of HUD art (issue 72), known by its pixels like a sprite, saved as hud-<key>.png while dumping.
    // Used as it is, at any size and with its own soft edges (kept, unlike the sprites' cut-out); null when off or none.
    const Image* hud(const std::vector<unsigned>& pixels,unsigned w,unsigned h){
        std::lock_guard lock(mutex);if(pixels.size()!=size_t(w)*h||!w||(!dumping&&(!enabled||entries.empty())))return nullptr;
        const auto k=key(reinterpret_cast<const unsigned char*>(pixels.data()),pixels.size()*4,nullptr,0);
        if(dumping)save(k,pixels,w,h,"hud");
        if(!enabled)return nullptr;if(auto c=cache.find(k);c!=cache.end())return c->second.width?&c->second:nullptr;
        auto e=entries.find(k);if(e==entries.end())return nullptr;
        auto& out=cache[k];const auto& entry=e->second.back();if(entry.x||entry.y||entry.w!=w||entry.h!=h||!decode(entry.file,out))out={};
        return out.width?&out:nullptr;}
    // PNG reading and writing, for the self-tests.
    static bool readPng(const std::filesystem::path& file,Image& out){return decode(file,out);}
    static bool writePng(const std::filesystem::path& file,const std::vector<unsigned>& pixels,unsigned w,unsigned h){return encode(file,pixels,w,h);}
    // Development: why a page has no image.
    std::string why(const std::vector<unsigned>* page){std::lock_guard lock(mutex);auto k=keys.find(page);if(k==keys.end())return "not bound";char hex[17];snprintf(hex,sizeof hex,"%016llx",(unsigned long long)k->second);
        auto e=entries.find(k->second);if(e==entries.end())return std::string(hex)+" not indexed";Image img;return std::string(hex)+(decode(e->second[0].file,img)?" decodes "+std::to_string(img.width):" does not decode "+e->second[0].file.string());}
private:
    struct Entry {unsigned x,y,w,h;std::filesystem::path file;};
    std::mutex mutex;bool enabled=false,indexed=false,dumping=false;std::filesystem::path dumpFolder;std::set<uint64_t> dumped;

    // Once per texture: <kind>-<key>.png (0xAARRGGBB as BGRA, so see-through stays see-through) and its index line.
    void save(uint64_t k,const std::vector<unsigned>& pixels,unsigned w,unsigned h,const char* kind){
        if(!dumped.insert(k).second)return;char name[48];snprintf(name,sizeof name,"%s-%016llx.png",kind,(unsigned long long)k);
        std::error_code ec;std::filesystem::create_directories(dumpFolder,ec);if(!encode(dumpFolder/name,pixels,w,h))return;
        char hex[17];snprintf(hex,sizeof hex,"%016llx",(unsigned long long)k);std::ofstream(dumpFolder/"index.txt",std::ios::app)<<hex<<" 0 0 "<<w<<" "<<h<<" "<<name<<"\n";}
    static bool encode(const std::filesystem::path& file,const std::vector<unsigned>& pixels,unsigned w,unsigned h){
#if defined(_WIN32)
        static bool com=SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))||true;(void)com;
        IWICImagingFactory* factory=nullptr;if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))))return false;
        std::unique_ptr<IWICImagingFactory,void(*)(IWICImagingFactory*)> f(factory,[](IWICImagingFactory* p){p->Release();});
        IWICStream* stream=nullptr;if(FAILED(factory->CreateStream(&stream)))return false;std::unique_ptr<IWICStream,void(*)(IWICStream*)> s(stream,[](IWICStream* p){p->Release();});
        if(FAILED(stream->InitializeFromFilename(file.wstring().c_str(),GENERIC_WRITE)))return false;
        IWICBitmapEncoder* encoder=nullptr;if(FAILED(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder)))return false;std::unique_ptr<IWICBitmapEncoder,void(*)(IWICBitmapEncoder*)> e(encoder,[](IWICBitmapEncoder* p){p->Release();});
        if(FAILED(encoder->Initialize(stream,WICBitmapEncoderNoCache)))return false;
        IWICBitmapFrameEncode* frame=nullptr;if(FAILED(encoder->CreateNewFrame(&frame,nullptr)))return false;std::unique_ptr<IWICBitmapFrameEncode,void(*)(IWICBitmapFrameEncode*)> fr(frame,[](IWICBitmapFrameEncode* p){p->Release();});
        WICPixelFormatGUID format=GUID_WICPixelFormat32bppBGRA;
        if(FAILED(frame->Initialize(nullptr))||FAILED(frame->SetSize(w,h))||FAILED(frame->SetPixelFormat(&format))||format!=GUID_WICPixelFormat32bppBGRA)return false;
        std::vector<unsigned> rows(pixels);   /* WritePixels takes a non-const buffer */
        return SUCCEEDED(frame->WritePixels(h,w*4,UINT(rows.size()*4),reinterpret_cast<BYTE*>(rows.data())))&&SUCCEEDED(frame->Commit())&&SUCCEEDED(encoder->Commit());
#else
        // Linux: stb_image_write (vendored, public domain) writes the PNG. The pixels are
        // 0xAARRGGBB and PNG wants RGBA bytes, so red and blue trade places per pixel.
        std::vector<unsigned char> rgba(pixels.size()*4);
        for(size_t i=0;i<pixels.size();++i){const unsigned p=pixels[i];
            rgba[i*4]=static_cast<unsigned char>(p>>16);rgba[i*4+1]=static_cast<unsigned char>(p>>8);rgba[i*4+2]=static_cast<unsigned char>(p);rgba[i*4+3]=static_cast<unsigned char>(p>>24);}
        return stbi_write_png(file.string().c_str(),int(w),int(h),4,rgba.data(),int(w)*4)!=0;
#endif
    }
    std::map<uint64_t,std::vector<Entry>> entries;std::map<const std::vector<unsigned>*,uint64_t> keys;std::map<uint64_t,Image> cache;Image scratch;

    void readIndex(const std::filesystem::path& root){
        const auto folder=root/"textures";std::error_code ec;if(!std::filesystem::is_directory(folder,ec))return;
        std::map<std::string,std::filesystem::path> files;   // the pack can sit anywhere under textures/
        std::vector<std::filesystem::path> indexes;   // textures/index.txt first, then each pack's own (laid over it)
        for(auto it=std::filesystem::recursive_directory_iterator(folder,std::filesystem::directory_options::skip_permission_denied,ec);
            !ec&&it!=std::filesystem::recursive_directory_iterator();it.increment(ec)){
            if(it->is_directory(ec)&&_stricmp(it->path().filename().string().c_str(),"dump")==0){it.disable_recursion_pending();continue;}
            if(!it->is_regular_file(ec))continue;auto name=it->path().filename().string();
            if(_stricmp(name.c_str(),"index.txt")==0){indexes.push_back(it->path());continue;}if(name.size()>4&&_stricmp(name.c_str()+name.size()-4,".png")==0){std::transform(name.begin(),name.end(),name.begin(),::tolower);files.emplace(name,it->path());}}
        std::sort(indexes.begin(),indexes.end(),[&](auto& a,auto& b){const bool ra=a.parent_path()==folder,rb=b.parent_path()==folder;return ra!=rb?ra:a<b;});
        for(const auto& index:indexes){std::ifstream f(index);std::string line;
        while(std::getline(f,line)){if(line.empty()||line[0]=='#')continue;std::istringstream in(line);std::string hex,name;Entry e{};
            if(!(in>>hex>>e.x>>e.y>>e.w>>e.h>>name)||!e.w||!e.h||e.x+e.w>2048||e.y+e.h>2048)continue;std::transform(name.begin(),name.end(),name.begin(),::tolower);
            auto found=files.find(name);if(found==files.end())continue;e.file=found->second;uint64_t k=0;try{k=std::stoull(hex,nullptr,16);}catch(...){continue;}entries[k].push_back(std::move(e));}}}

    static bool decode(const std::filesystem::path& file,Image& out){
#if defined(_WIN32)
        static bool com=SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))||true;(void)com;
        IWICImagingFactory* factory=nullptr;if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))))return false;
        std::unique_ptr<IWICImagingFactory,void(*)(IWICImagingFactory*)> f(factory,[](IWICImagingFactory* p){p->Release();});
        IWICBitmapDecoder* decoder=nullptr;if(FAILED(factory->CreateDecoderFromFilename(file.wstring().c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder)))return false;
        std::unique_ptr<IWICBitmapDecoder,void(*)(IWICBitmapDecoder*)> d(decoder,[](IWICBitmapDecoder* p){p->Release();});
        IWICBitmapFrameDecode* frame=nullptr;if(FAILED(decoder->GetFrame(0,&frame)))return false;std::unique_ptr<IWICBitmapFrameDecode,void(*)(IWICBitmapFrameDecode*)> fr(frame,[](IWICBitmapFrameDecode* p){p->Release();});
        IWICFormatConverter* convert=nullptr;if(FAILED(factory->CreateFormatConverter(&convert)))return false;std::unique_ptr<IWICFormatConverter,void(*)(IWICFormatConverter*)> c(convert,[](IWICFormatConverter* p){p->Release();});
        if(FAILED(convert->Initialize(frame,GUID_WICPixelFormat32bppBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))return false;
        UINT w=0,h=0;if(FAILED(convert->GetSize(&w,&h))||!w||!h||w>8192||h>8192)return false;out.width=w;out.height=h;out.pixels.assign(size_t(w)*h,0);
        return SUCCEEDED(convert->CopyPixels(nullptr,w*4,UINT(out.pixels.size()*4),reinterpret_cast<BYTE*>(out.pixels.data())));
#else
        // Linux: stb_image reads any PNG format as 8-bit RGBA; the game keeps 0xAARRGGBB.
        int w=0,h=0,comp=0;
        unsigned char* raw=stbi_load(file.string().c_str(),&w,&h,&comp,4);
        if(!raw||!w||!h||w>8192||h>8192){if(raw)stbi_image_free(raw);return false;}
        out.width=unsigned(w);out.height=unsigned(h);out.pixels.resize(size_t(w)*h);
        for(size_t i=0;i<out.pixels.size();++i){const unsigned char* b=raw+i*4;
            out.pixels[i]=(unsigned(b[3])<<24)|(unsigned(b[0])<<16)|(unsigned(b[1])<<8)|unsigned(b[2]);}
        stbi_image_free(raw);
        return true;
#endif
    }

    // The texture (a page or a sprite frame) at the images' scale: the original texels enlarged, with each image laid
    // over the part it covers.
    static void build(const std::vector<unsigned>& source,unsigned width,unsigned height,const std::vector<Entry>& images,Image& out){
        std::vector<Image> decoded(images.size());unsigned scale=1;bool any=false;
        for(size_t i=0;i<images.size();++i)if(decode(images[i].file,decoded[i])){any=true;scale=std::max(scale,std::min(8u,(decoded[i].width+images[i].w/2)/images[i].w));}
        if(!any)return;   /* at the original size too: a recoloured dump */const unsigned sw=width*scale,sh=height*scale;out.width=sw;out.height=sh;out.pixels.resize(size_t(sw)*sh);
        for(unsigned y=0;y<sh;++y)for(unsigned x=0;x<sw;++x)out.pixels[size_t(y)*sw+x]=source[size_t(y/scale)*width+x/scale];
        for(size_t i=0;i<images.size();++i){auto& img=decoded[i];if(!img.width)continue;const auto& e=images[i];const unsigned w=e.w*scale,h=e.h*scale;
            for(unsigned y=0;y<h&&e.y*scale+y<sh;++y)for(unsigned x=0;x<w&&e.x*scale+x<sw;++x){unsigned c=img.pixels[size_t(std::min(img.height-1,y*img.height/h))*img.width+std::min(img.width-1,x*img.width/w)];
                out.pixels[size_t(e.y*scale+y)*sw+e.x*scale+x]=(c>>24)>=128?(c|0xff000000u):(c&0x00ffffffu);}}}
};
