#pragma once
// Player names and the Service Record: each player's Deathmatch career on this PC (decompilation/user/service.txt).
// Experience only ever goes up - a loss still earns some - and it sets the player's Colonial Marine rank.
// The file lives in decompilation/user, which the launcher's updates carry over. It must stay readable by every version
// from v0.9.9 on: lines are tab-separated, a line or a trailing field a version doesn't know is skipped, never an error,
// and new fields only ever go on the end of a line (FileVersion counts the changes).
#include <windows.h>
#if defined(_WIN32)
#include <bcrypt.h>
#endif
#include <algorithm>
#include <cstring>
#include <cstdint>
#include <array>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

struct ServiceRecord
{
    std::wstring name;
    unsigned exp = 0, matches = 0, wins = 0, kills = 0, deaths = 0, suicides = 0, best = 0;
    std::array<unsigned, 6> medals{};
};

namespace explorer_service
{
inline constexpr unsigned MaxName = 15, FileVersion = 1;
inline constexpr const wchar_t* MedalNames[6] = { L"Double kill", L"Triple kill", L"Five in a row", L"Ten in a row", L"First strike", L"Payback" };

// Experience for a finished match: 10 for playing, 1 a kill, 2 a medal, 15 for the win.
inline unsigned matchExp(unsigned kills, unsigned medals, bool won) { return 10 + kills + medals * 2 + (won ? 15 : 0); }

struct Rank { unsigned exp; const wchar_t* name; };
inline constexpr Rank Ranks[] = {
    { 0, L"Recruit" },           { 30, L"Private" },              { 80, L"Private First Class" }, { 150, L"Lance Corporal" },
    { 250, L"Corporal" },        { 400, L"Sergeant" },            { 600, L"Staff Sergeant" },     { 850, L"Gunnery Sergeant" },
    { 1150, L"Master Sergeant" }, { 1500, L"Second Lieutenant" }, { 1950, L"First Lieutenant" },  { 2500, L"Captain" },
    { 3200, L"Major" },          { 4000, L"Lieutenant Colonel" }, { 5000, L"Colonel" },           { 6500, L"Brigadier General" },
    { 8500, L"Major General" },  { 11000, L"General" },
};
inline unsigned rankOf(unsigned exp)
{
    unsigned r = 0;
    for (unsigned i = 0; i < std::size(Ranks); ++i) { if (exp >= Ranks[i].exp) { r = i; } }
    return r;
}
inline std::wstring rankName(unsigned exp) { return Ranks[rankOf(exp)].name; }
inline unsigned nextRankExp(unsigned exp)   // ~0u at the top
{
    const unsigned r = rankOf(exp);
    return r + 1 < std::size(Ranks) ? Ranks[r + 1].exp : ~0u;
}

inline std::string utf8(const std::wstring& text)
{
    if (text.empty()) { return {}; }
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0, nullptr, nullptr);
    std::string out(size_t(std::max(n, 0)), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), out.data(), n, nullptr, nullptr);
    return out;
}
inline std::wstring wide(const std::string& text)
{
    if (text.empty()) { return {}; }
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0);
    std::wstring out(size_t(std::max(n, 0)), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), out.data(), n);
    return out;
}

// ---- Names ----
inline bool nameCharacter(wchar_t c) { return (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9') || c == L' ' || c == L'-' || c == L'_' || c == L'.' || c == L'!'; }
inline std::wstring cleanName(std::wstring name)
{
    name.erase(std::remove_if(name.begin(), name.end(), [](wchar_t c) { return !nameCharacter(c); }), name.end());
    while (!name.empty() && name.front() == L' ') { name.erase(name.begin()); }
    while (!name.empty() && name.back() == L' ') { name.pop_back(); }
    if (name.size() > MaxName) { name.resize(MaxName); }
    return name;
}
inline bool sameName(const std::wstring& a, const std::wstring& b)
{
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](wchar_t x, wchar_t y) { return std::towlower(x) == std::towlower(y); });
}

// The name filter: racist slurs and hate slogans, however they are dressed up. Letters stand-ins are folded back (n199a,
// n1gg@, 6 or 9 for g, l/1/!/| for i, 0 for o, 3 for e, 4/@ for a, 5/$/z for s, 7/+ for t, 8 for b, c/q for k), separators
// are dropped (n.i.g g-a), runs are squashed (niiigga) and the name is also read backwards. Swearing is allowed.
inline std::string fold(const std::wstring& text, bool squash = true)
{
    std::string out;
    for (wchar_t w : text)
    {
        char c = char(std::towlower(w));
        switch (c)
        {
        case '0': c = 'o'; break;
        case '1': case 'l': case '!': case '|': c = 'i'; break;
        case '3': c = 'e'; break;
        case '4': case '@': c = 'a'; break;
        case '5': case '$': case 'z': c = 's'; break;
        case '6': case '9': c = 'g'; break;
        case '7': case '+': c = 't'; break;
        case '8': c = 'b'; break;
        case 'c': case 'q': c = 'k'; break;
        default: break;
        }
        if (c < 'a' || c > 'z') { continue; }
        if (squash && !out.empty() && out.back() == c) { continue; }
        out += c;
    }
    return out;
}
inline bool nameAllowed(const std::wstring& name)
{
    // Anywhere in the name.
    static const wchar_t* const anywhere[] = {
        L"nigger", L"nigga", L"niglet", L"nignog", L"nibba", L"negroid", L"wetback", L"beaner", L"raghead", L"towelhead",
        L"jigaboo", L"porchmonkey", L"junglebunny", L"golliwog", L"zipperhead", L"chinaman", L"redskin", L"tarbaby",
        L"kaffir", L"kafir", L"cameljockey", L"slanteye", L"chink", L"spearchucker", L"sandnigger", L"heilhitler",
        L"siegheil", L"whitepower", L"gasthejews", L"killthejews", L"jewkiller", L"hitlerdidnothingwrong",
    };
    // As a whole word (they hide inside ordinary words).
    static const wchar_t* const words[] = {
        L"nig", L"coon", L"spic", L"spick", L"gook", L"kike", L"kyke", L"wog", L"abo", L"yid", L"paki", L"dago", L"jap",
        L"gyppo", L"gippo", L"pikey", L"darkie", L"darky", L"sambo", L"coolie", L"boong", L"heeb", L"hebe", L"injun",
        L"squaw", L"wop", L"niga", L"niger", L"negro",
    };
    std::wstring raw = name;
    for (auto& c : raw) { c = wchar_t(std::towlower(c)); }
    std::wstring digits;
    for (wchar_t c : raw) { if (c >= L'0' && c <= L'9') { digits += c; } }
    if (digits.find(L"1488") != std::wstring::npos || digits.find(L"8814") != std::wstring::npos) { return false; }
    if (fold(raw, false).find("kkk") != std::string::npos) { return false; }
    std::string whole = fold(raw);
    for (const char* fine : { "nigeria" }) { for (size_t p; (p = whole.find(fine)) != std::string::npos;) { whole.erase(p, std::string(fine).size()); } }
    std::string backward(whole.rbegin(), whole.rend());
    for (const auto* bad : anywhere)
    {
        const auto b = fold(bad);
        if (whole.find(b) != std::string::npos || backward.find(b) != std::string::npos) { return false; }
    }
    std::vector<std::string> tokens{ whole };
    std::wstring part;
    for (wchar_t c : raw + L' ')
    {
        if (c == L' ' || c == L'-' || c == L'_' || c == L'.') { if (!part.empty()) { tokens.push_back(fold(part)); } part.clear(); }
        else { part += c; }
    }
    for (const auto* bad : words)
    {
        const auto b = fold(bad);
        for (const auto& t : tokens)
        {
            if (t == b || t == b + "s" || std::string(t.rbegin(), t.rend()) == b) { return false; }
        }
    }
    return true;
}

inline ServiceRecord* find(std::vector<ServiceRecord>& records, const std::wstring& name)
{
    for (auto& r : records) { if (sameName(r.name, name)) { return &r; } }
    return nullptr;
}
inline ServiceRecord& ensure(std::vector<ServiceRecord>& records, const std::wstring& name)
{
    if (auto* r = find(records, name)) { return *r; }
    records.push_back({});
    records.back().name = name;
    return records.back();
}

// ---- The records file ----
// Each record line ends in a signature: HMAC-SHA256 (first 16 bytes, hex) of everything before it, keyed with a secret
// that release builds take from ServiceKey.txt beside the sources (never committed; the same key for every release, or
// older records stop counting). A line edited by hand fails it and that player's record starts again from Recruit.
#ifndef TRILOGY_SERVICE_KEY
#define TRILOGY_SERVICE_KEY "unofficial build"
#endif
// The key is stored scrambled, so it can't be read straight out of the program with a text search. That only keeps
// honest players honest: a game that checks its own records has to carry the key somewhere.
template <std::size_t N> struct ScrambledKey
{
    unsigned char bytes[N]{};
    static constexpr unsigned char mask(std::size_t i) { return static_cast<unsigned char>(0xa7 + i * 0x35 + (i * i >> 2)); }
    consteval ScrambledKey(const char (&text)[N]) { for (std::size_t i = 0; i < N; ++i) { bytes[i] = static_cast<unsigned char>(text[i]) ^ mask(i); } }
    std::string plain() const
    {
        const volatile unsigned char* from = bytes;   // volatile: or the compiler works the text out and stores it plain
        std::string out(N - 1, '\0');
        for (std::size_t i = 0; i + 1 < N; ++i) { out[i] = static_cast<char>(from[i] ^ mask(i)); }
        return out;
    }
};
#if !defined(_WIN32)
// ---- SHA-256 / HMAC-SHA256 (public domain, FIPS 180-4), used instead of BCrypt on Linux ----
// Self-consistent with the Windows path (both are standard HMAC-SHA256), so a Service
// Record file stays valid across platforms; the signature is the first 16 bytes, hex.
namespace sha256
{
    inline unsigned int rotr(unsigned int x, unsigned int n) { return (x >> n) | (x << (32 - n)); }
    inline void transform(unsigned int h[8], const unsigned char* block)
    {
        static const unsigned int k[64] = {
            0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f11119u,0x923f82a4u,0xab1c5ed5u,
            0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
            0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
            0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
            0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
            0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
            0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
            0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u };
        unsigned int w[64];
        for (int i = 0; i < 16; ++i) { w[i] = (unsigned(block[4*i]) << 24) | (unsigned(block[4*i+1]) << 16) | (unsigned(block[4*i+2]) << 8) | unsigned(block[4*i+3]); }
        for (int i = 16; i < 64; ++i) {
            unsigned int s0 = rotr(w[i-15], 7) ^ rotr(w[i-15], 18) ^ (w[i-15] >> 3);
            unsigned int s1 = rotr(w[i-2], 17) ^ rotr(w[i-2], 19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        unsigned int a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            unsigned int s1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
            unsigned int ch = (e & f) ^ (~e & g);
            unsigned int t1 = hh + s1 + ch + k[i] + w[i];
            unsigned int s0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
            unsigned int maj = (a & b) ^ (a & c) ^ (b & c);
            unsigned int t2 = s0 + maj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }
    inline void hash(const unsigned char* data, size_t len, unsigned char out[32])
    {
        unsigned int h[8] = {0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
        std::vector<unsigned char> msg(data, data + len);
        uint64_t bits = static_cast<uint64_t>(len) * 8;
        msg.push_back(0x80);
        while (msg.size() % 64 != 56) { msg.push_back(0x00); }
        for (int i = 7; i >= 0; --i) { msg.push_back(static_cast<unsigned char>(bits >> (8*i))); }
        for (size_t i = 0; i < msg.size(); i += 64) { transform(h, msg.data() + i); }
        for (int i = 0; i < 8; ++i) { out[4*i]=static_cast<unsigned char>(h[i]>>24); out[4*i+1]=static_cast<unsigned char>(h[i]>>16); out[4*i+2]=static_cast<unsigned char>(h[i]>>8); out[4*i+3]=static_cast<unsigned char>(h[i]); }
    }
    inline void hmac(const std::string& key, const std::string& text, unsigned char out[32])
    {
        unsigned char kk[64] = {};
        if (key.size() > 64) { hash(reinterpret_cast<const unsigned char*>(key.data()), key.size(), kk); }
        else { std::memcpy(kk, key.data(), key.size()); }
        unsigned char ipad[64], opad[64];
        for (int i = 0; i < 64; ++i) { ipad[i] = static_cast<unsigned char>(kk[i] ^ 0x36); opad[i] = static_cast<unsigned char>(kk[i] ^ 0x5c); }
        std::vector<unsigned char> innerInput;
        innerInput.insert(innerInput.end(), ipad, ipad + 64);
        innerInput.insert(innerInput.end(), text.begin(), text.end());
        unsigned char inner[32];
        hash(innerInput.data(), innerInput.size(), inner);
        std::vector<unsigned char> outerInput;
        outerInput.insert(outerInput.end(), opad, opad + 64);
        outerInput.insert(outerInput.end(), inner, inner + 32);
        hash(outerInput.data(), outerInput.size(), out);
    }
}
#endif
inline std::string sign(const std::string& text)
{
    static constexpr ScrambledKey stored("alien-trilogy-service-record:" TRILOGY_SERVICE_KEY);
    static const std::string key = stored.plain();
    unsigned char digest[32]{};
#if defined(_WIN32)
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    bool done = false;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG) >= 0)
    {
        if (BCryptCreateHash(algorithm, &hash, nullptr, 0, PUCHAR(key.data()), ULONG(key.size()), 0) >= 0)
        {
            done = BCryptHashData(hash, PUCHAR(text.data()), ULONG(text.size()), 0) >= 0 && BCryptFinishHash(hash, digest, sizeof digest, 0) >= 0;
            BCryptDestroyHash(hash);
        }
        BCryptCloseAlgorithmProvider(algorithm, 0);
    }
    if (!done) { return {}; }
#else
    sha256::hmac(key, text, digest);
#endif
    static const char hex[] = "0123456789abcdef";
    std::string out;
    for (unsigned i = 0; i < 16; ++i) { out += hex[digest[i] >> 4]; out += hex[digest[i] & 15]; }
    return out;
}
inline std::string recordLine(const ServiceRecord& r)
{
    std::string line = "record\t" + utf8(r.name) + '\t' + std::to_string(r.exp) + '\t' + std::to_string(r.matches) + '\t' + std::to_string(r.wins) + '\t' +
                       std::to_string(r.kills) + '\t' + std::to_string(r.deaths) + '\t' + std::to_string(r.suicides) + '\t' + std::to_string(r.best);
    for (auto m : r.medals) { line += '\t' + std::to_string(m); }
    return line;
}
inline std::vector<ServiceRecord> load(const std::filesystem::path& path, std::array<std::wstring, 2>& players, unsigned* rejected = nullptr)
{
    if (rejected) { *rejected = 0; }
    std::vector<ServiceRecord> records;
    std::ifstream f(path, std::ios::binary);
    std::string line;
    while (std::getline(f, line))
    {
        if (!line.empty() && line.back() == '\r') { line.pop_back(); }
        bool genuine = true;
        if (line.rfind("record\t", 0) == 0)
        {
            const auto cut = line.rfind('\t');
            const auto signature = line.substr(cut + 1);
            line.resize(cut);
            genuine = !signature.empty() && signature == sign(line);
        }
        std::vector<std::string> cells;
        std::stringstream s(line);
        for (std::string cell; std::getline(s, cell, '\t');) { cells.push_back(cell); }
        if (cells.size() == 2 && (cells[0] == "player1" || cells[0] == "player2")) { players[cells[0] == "player2"] = cleanName(wide(cells[1])); continue; }
        if (cells.size() < 15 || cells[0] != "record") { continue; }
        ServiceRecord r;
        r.name = cleanName(wide(cells[1]));
        if (r.name.empty()) { continue; }
        unsigned* fields[] = { &r.exp, &r.matches, &r.wins, &r.kills, &r.deaths, &r.suicides, &r.best };
        try
        {
            for (unsigned i = 0; i < 7; ++i) { *fields[i] = unsigned(std::stoul(cells[2 + i])); }
            for (unsigned i = 0; i < 6; ++i) { r.medals[i] = unsigned(std::stoul(cells[9 + i])); }
        }
        catch (...) { continue; }
        if (!genuine)
        {
            if (rejected) { ++*rejected; }
            ServiceRecord fresh;
            fresh.name = r.name;
            r = fresh;
        }
        if (find(records, r.name)) { continue; }
        records.push_back(r);
    }
    return records;
}
inline void save(const std::filesystem::path& path, const std::vector<ServiceRecord>& records, const std::array<std::wstring, 2>& players)
{
    std::filesystem::create_directories(path.parent_path());
    const std::filesystem::path temporary = path.wstring() + L".new";
    {
    std::ofstream f(temporary, std::ios::binary | std::ios::trunc);
    f << "version\t" << FileVersion << '\n';
    for (unsigned i = 0; i < 2; ++i) { if (!players[i].empty()) { f << "player" << i + 1 << '\t' << utf8(players[i]) << '\n'; } }
    for (const auto& r : records)
    {
        const auto line = recordLine(r);
        f << line << '\t' << sign(line) << '\n';
    }
    if (!f) { return; }
    }
    std::error_code e;
    std::filesystem::rename(temporary, path, e);   // whole or not at all: a crash mid-write never loses the records
}
}
