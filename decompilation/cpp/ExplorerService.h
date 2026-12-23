#pragma once
// Player names and the Service Record: each player's Deathmatch career on this PC (decompilation/user/service.txt).
// Experience only ever goes up - a loss still earns some - and it sets the player's Colonial Marine rank.
// The file lives in decompilation/user, which the launcher's updates carry over. It must stay readable by every version
// from v0.9.9 on: lines are tab-separated, a line or a trailing field a version doesn't know is skipped, never an error,
// and new fields only ever go on the end of a line (FileVersion counts the changes).
#include <windows.h>
#include <bcrypt.h>
#include <algorithm>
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
inline std::string sign(const std::string& text)
{
    static constexpr ScrambledKey stored("alien-trilogy-service-record:" TRILOGY_SERVICE_KEY);
    static const std::string key = stored.plain();
    unsigned char digest[32]{};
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
