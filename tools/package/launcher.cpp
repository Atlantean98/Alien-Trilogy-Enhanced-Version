// Alien Trilogy: Enhanced Version - the packaged game's launcher.
// Play stays locked until the player's own disc (BIN/CUE, NTSC-U SLUS-00007) has been imported into game/GameData:
// the launcher runs the bundled Python importer (game/tools/package/package_import.py), shows its progress, then
// starts the game with the chosen renderer. Settings and saves stay inside the game folder.
// Updates (issue #57): on each start, unless "Check for updates" is unticked, the bundled Python asks GitHub for the newest
// release (game/tools/package/update.py). If there is one, UPDATE TO vX appears; nothing downloads until the player clicks
// it. The new release is unpacked beside this copy, never over it, the player's imported disc, settings and saves are
// copied in, and the new launcher starts and asks whether to delete this old copy.
#define NOMINMAX
#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <uxtheme.h>
#include <vector>
#include "ExplorerVersion.h"
namespace fs = std::filesystem;

namespace {
HINSTANCE instance{};
HWND window{}, dosButton{}, chooseButton{}, playButton{}, readmeButton{}, logsButton{}, rendererBox{}, statusBox{}, progressBar{}, updateButton{}, notesButton{}, updatesBox{};
HFONT font{}, small{}, heading{};
HBRUSH background{};
fs::path folder, game;
PROCESS_INFORMATION importer{}, running{}, checker{}, updater{};
std::wstring updateTag, updateNotes;   // a newer release, once the check has found one
double updateMegabytes = 0;
bool refreshing = false;                // the importer is checking GameData from another copy (refreshGameData)
fs::path updatedFrom;                  // the old copy this one was updated from (--updated-from)
bool deleting = false;
// Raise with package_import.py's IMPORT_VERSION when a release changes what the import writes.
constexpr unsigned ImportVersion = 1;
constexpr UINT AskDeleteOld = WM_APP + 1, OldDeleted = WM_APP + 2;
enum { Choose = 1, Play, Readme, Renderer, Logs, Update, Notes, Updates, DosMaps };
unsigned dosMapsPresent();
constexpr const wchar_t* RendererNames[] = {L"DirectX 11", L"DirectX 12", L"Vulkan", L"Software"};
constexpr const wchar_t* RendererFlags[] = {L"dx11", L"dx12", L"vulkan", L"software"};

std::wstring wide(const std::string& text) {
    int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0);
    std::wstring out(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), out.data(), n);
    return out;
}
std::string read(const fs::path& path) {   // shared so the importer can replace the file while we poll it
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return {};
    std::string out; char buffer[4096]; DWORD count = 0;
    while (ReadFile(file, buffer, sizeof buffer, &count, nullptr) && count) out.append(buffer, count);
    CloseHandle(file);
    return out;
}
std::wstring quote(const std::wstring& value) {
    std::wstring out = L"\""; unsigned slashes = 0;
    for (auto c : value) {
        if (c == L'\\') { ++slashes; continue; }
        out.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\'); out += c; slashes = 0;
    }
    return out.append(slashes * 2, L'\\') + L"\"";
}
// Which importer made GameData ("import-version N" in package-ready.txt; imports from before that line are 1).
unsigned importVersion() {
    auto text = read(game / "GameData/package-ready.txt");
    auto at = text.find("import-version ");
    return at == std::string::npos ? 1u : unsigned(std::strtoul(text.c_str() + at + 15, nullptr, 10));
}
bool imported() { return fs::exists(game / "GameData/package-ready.txt") && fs::exists(game / "GameData/PS1/CD/SLUS_000.07") && importVersion() >= ImportVersion; }
bool staleImport() { return fs::exists(game / "GameData/package-ready.txt") && importVersion() < ImportVersion; }
// The version that last checked GameData ("release X" in package-ready.txt). Another one means GameData came from an
// older copy - the updater carries it over, or a new version was unzipped over an old folder - so it is checked once
// and its generated levels rebuilt with this version's tools (package_import.py --refresh).
bool otherRelease() {
    auto text = read(game / "GameData/package-ready.txt");
    auto at = text.find("release ");
    std::string release = at == std::string::npos ? "" : text.substr(at + 8, text.find_first_of("\r\n", at) - at - 8);
    return release != TRILOGY_VERSION_TEXT;
}
// The cinematics: the disc's own movie files (the game plays them itself), or an older import's FFmpeg-decoded ones.
bool hasMovies() { std::error_code e; return fs::exists(game / "GameData/PS1/Movies/INTRO.STR", e) || fs::exists(game / "GameData/PS1/Movies/INTRO.fmv", e); }
unsigned renderer() { auto i = SendMessageW(rendererBox, CB_GETCURSEL, 0, 0); return i >= 0 && i < 4 ? unsigned(i) : 0; }
void status(const std::wstring& text, int percent) { SetWindowTextW(statusBox, text.c_str()); SendMessageW(progressBar, PBM_SETPOS, percent, 0); }
void controls() {
    const bool idle = !importer.hProcess && !running.hProcess && !updater.hProcess && !deleting;
    EnableWindow(chooseButton, idle); EnableWindow(rendererBox, idle); EnableWindow(dosButton, idle);
    SetWindowTextW(dosButton, dosMapsPresent() == 5 ? L"EXTRA DOS MAPS: ADDED" : L"ADD DOS DEATHMATCH MAPS (OPTIONAL)"); EnableWindow(playButton, idle && imported());
    ShowWindow(updateButton, updateTag.empty() ? SW_HIDE : SW_SHOW); ShowWindow(notesButton, updateTag.empty() ? SW_HIDE : SW_SHOW);
    EnableWindow(updateButton, idle);
    SetWindowTextW(chooseButton, imported() ? L"RE-IMPORT DISC" : L"SELECT DISC (.CUE/.CHD)");
}
void idleStatus() {
    if (!updateTag.empty())
        status(L"Version " + updateTag + L" is out. Choose UPDATE to install it beside this copy: your imported disc, settings and saves come along, "
               L"and this copy stays until you choose to delete it. Or choose a renderer, then PLAY.", imported() ? 100 : 0);
    else if (staleImport())
        status(L"This version imports your disc differently, so it needs it once more: choose RE-IMPORT DISC and select your .cue or .chd file.", 0);
    else if (imported())
        status(hasMovies() ? L"Your disc is imported. Choose a renderer, then PLAY."
                           : L"Your disc is imported, without the cinematics. Choose RE-IMPORT DISC to add them (nothing to install), or choose a renderer, then PLAY.", 100);
    else
        status(L"To play, select your own disc image: Alien Trilogy for PlayStation, NTSC-U (USA), SLUS-00007, dumped as BIN/CUE.\r\n"
               L"Choose its .cue or .chd file, or drop it onto this window. See README.md for help.", 0);
}
// The game writes one folder per run under game\logs (session.log, and crash.txt after a crash).
fs::path latestLog() {
    fs::path newest; std::error_code e;
    for (const auto& entry : fs::directory_iterator(game / "logs", e))
        if (entry.is_directory(e) && (newest.empty() || entry.path().filename() > newest.filename())) newest = entry.path();
    return newest;
}
void openFolder(const fs::path& path) {
    std::error_code e; fs::create_directories(path, e);
    ShellExecuteW(window, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}
// launcher.cfg: the renderer, then "updates 0/1" (whether to check for updates; on unless the player unticked it).
bool checkUpdates() { return SendMessageW(updatesBox, BM_GETCHECK, 0, 0) == BST_CHECKED; }
void saveRenderer() { std::ofstream(game / "launcher.cfg") << renderer() << "\nupdates " << (checkUpdates() ? 1 : 0) << "\n"; }
unsigned loadRenderer() { unsigned i = 0; std::ifstream(game / "launcher.cfg") >> i; return i < 4 ? i : 0; }
// The game writes its own Graphics API choice to launcher.cfg (Options > Display), so show that one, and start with it
// next time. Every choice made here is saved at once, so the file always holds the latest.
void syncRenderer() { if (rendererBox && loadRenderer() != renderer()) SendMessageW(rendererBox, CB_SETCURSEL, loadRenderer(), 0); }
bool loadCheckUpdates() { auto text = read(game / "launcher.cfg"); return text.find("updates 0") == std::string::npos; }

bool start(const fs::path& exe, const std::vector<std::wstring>& args, PROCESS_INFORMATION& info, const fs::path& log) {
    std::wstring command = quote(exe.wstring());
    for (auto& a : args) command += L" " + quote(a);
    STARTUPINFOW startup{}; startup.cb = sizeof startup;
    HANDLE out = INVALID_HANDLE_VALUE, in = INVALID_HANDLE_VALUE;
    const bool logged = !log.empty();
    if (logged) {
        SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
        out = CreateFileW(log.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, nullptr);
        in = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
        startup.dwFlags = STARTF_USESTDHANDLES; startup.hStdOutput = startup.hStdError = out; startup.hStdInput = in;
    }
    const bool ok = CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, logged, logged ? CREATE_NO_WINDOW : 0, nullptr,
                                   exe.parent_path().c_str(), &startup, &info) != 0;
    if (out != INVALID_HANDLE_VALUE) CloseHandle(out);
    if (in != INVALID_HANDLE_VALUE) CloseHandle(in);
    if (ok) { CloseHandle(info.hThread); info.hThread = nullptr; }
    return ok;
}
fs::path python() { return game / "tools/python/python.exe"; }
void checkForUpdate() {
    if (checker.hProcess || !checkUpdates() || !fs::exists(game / "tools/package/update.py")) return;
    std::error_code e; fs::remove(game / "update_check.txt", e);
    start(python(), {L"-I", (game / "tools/package/update.py").wstring(), L"check", L"--current", wide(TRILOGY_VERSION_TEXT),
                     L"--out", (game / "update_check.txt").wstring()}, checker, game / "update.log");
}
void update() {
    if (updateTag.empty() || importer.hProcess || running.hProcess || updater.hProcess) return;
    wchar_t size[32]; swprintf(size, 32, L"%.0f MB", updateMegabytes);
    std::wstring ask = L"Download " + updateTag + L" (" + size + L") from the project's GitHub releases and install it in a new folder beside this one?\n\n"
                       L"Your imported disc, settings, saves, replays and screenshots are copied across, so there's nothing to set up again. "
                       L"This copy isn't changed; you can delete it afterwards.";
    if (MessageBoxW(window, ask.c_str(), TrilogyTitle, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    std::error_code e; fs::remove(game / "update_progress.txt", e);
    if (!start(python(), {L"-I", (game / "tools/package/update.py").wstring(), L"install", L"--tag", updateTag, L"--root", folder.wstring()}, updater, game / "update.log")) {
        MessageBoxW(window, L"The updater could not start. You can download the new version from the project's GitHub releases page instead.", TrilogyTitle, MB_OK | MB_ICONERROR);
        return;
    }
    status(L"Starting the update...", 0); controls();
}
// The old copy this one replaced: only a folder that holds a copy of this game, and never this one or one above it.
bool removableOldCopy(const fs::path& old) {
    std::error_code e;
    if (old.empty() || !fs::exists(old / "game/decompilation/cpp/build/recovered_world_explorer.exe", e)) return false;
    auto a = fs::weakly_canonical(old, e), b = fs::weakly_canonical(folder, e);
    if (a == b) return false;
    for (auto p = b; p.has_relative_path(); p = p.parent_path()) if (p == a) return false;
    return true;
}
void askDeleteOld() {
    if (!removableOldCopy(updatedFrom)) return;
    std::wstring ask = std::wstring(L"Updated to ") + TrilogyVersion + L". Your imported disc, settings and saves were copied here.\n\n"
                       L"Delete the old copy?\n" + updatedFrom.wstring();
    if (MessageBoxW(window, ask.c_str(), TrilogyTitle, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    deleting = true; controls(); status(L"Deleting the old copy...", 50);
    std::thread([old = updatedFrom, hwnd = window] {
        std::error_code e; fs::remove_all(old, e);
        PostMessageW(hwnd, OldDeleted, e ? 0 : 1, 0);
    }).detach();
}
// Optional: the five Deathmatch maps the DOS release drew from scratch, from the player's own DOS game (its install
// folder, or the CD - an ISO opens as a drive when double-clicked). Only those five map files are copied, into
// game/GameData/CD/SECT90, where the game looks for them; the five built-in maps need nothing from DOS.
const wchar_t* const DosMapFiles[] = { L"L902LEV.MAP", L"L904LEV.MAP", L"L905LEV.MAP", L"L906LEV.MAP", L"L909LEV.MAP" };
unsigned dosMapsPresent() { unsigned n = 0; std::error_code e; for (auto f : DosMapFiles) n += fs::exists(game / "GameData/CD/SECT90" / f, e); return n; }
fs::path pickFolder() {
    fs::path chosen; IFileOpenDialog* dialog = nullptr;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) {
        DWORD options = 0; dialog->GetOptions(&options); dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
        dialog->SetTitle(L"Select your DOS Alien Trilogy folder or CD drive");
        IShellItem* item = nullptr; PWSTR path = nullptr;
        if (SUCCEEDED(dialog->Show(window)) && SUCCEEDED(dialog->GetResult(&item))) {
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) { chosen = path; CoTaskMemFree(path); }
            item->Release();
        }
        dialog->Release();
    }
    if (SUCCEEDED(com)) CoUninitialize();
    return chosen;
}
void importDosMaps() {
    if (importer.hProcess || running.hProcess || updater.hProcess) return;
    const auto from = pickFolder(); if (from.empty()) return;
    std::error_code e; unsigned found = 0;
    fs::create_directories(game / "GameData/CD/SECT90", e);
    auto lower = [](std::wstring s) { for (auto& c : s) c = wchar_t(towupper(c)); return s; };
    for (fs::recursive_directory_iterator it(from, fs::directory_options::skip_permission_denied, e), end; it != end; it.increment(e)) {
        if (e) { e.clear(); continue; }
        if (it.depth() > 4) { it.disable_recursion_pending(); continue; }
        if (!it->is_regular_file(e)) continue;
        const auto name = lower(it->path().filename().wstring());
        for (auto f : DosMapFiles) if (name == f && fs::copy_file(it->path(), game / "GameData/CD/SECT90" / f, fs::copy_options::overwrite_existing, e)) ++found;
    }
    const unsigned have = dosMapsPresent();
    std::wstring text = have == 5 ? L"The five extra DOS Deathmatch maps are added: Medical Lab, Atmosphere Processor 1 and 2, and Mixed Arena 1 and 2."
                      : found ? L"Only " + std::to_wstring(have) + L" of the five extra DOS Deathmatch maps were found there. Select the folder the DOS game is installed in, or its CD drive."
                              : L"No DOS Deathmatch maps were found there. Select the folder the DOS game is installed in, or its CD drive (an ISO opens as a drive when you double-click it).";
    MessageBoxW(window, text.c_str(), TrilogyTitle, MB_OK | (have == 5 ? MB_ICONINFORMATION : MB_ICONWARNING));
    controls();
}
void import(const fs::path& image) {
    if (importer.hProcess || running.hProcess || updater.hProcess) return;
    auto ext = image.extension().wstring();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
    if (ext != L".cue" && ext != L".bin" && ext != L".chd") {
        MessageBoxW(window, L"Choose the disc image's .cue or .chd file. Alien Trilogy needs a BIN/CUE or CHD dump of your own NTSC-U disc (ISO images lose the CD music).", TrilogyTitle, MB_OK | MB_ICONWARNING);
        return;
    }
    std::error_code ignored;
    fs::remove(game / "GameData/package-ready.txt", ignored);
    if (!start(game / "tools/python/python.exe", {L"-I", (game / "tools/package/package_import.py").wstring(), L"--disc", image.wstring(),
                                                  L"--release", wide(TRILOGY_VERSION_TEXT)}, importer, game / "import.log")) {
        MessageBoxW(window, L"The bundled importer could not start. Extract the whole package to a folder you can write to, then try again.", TrilogyTitle, MB_OK | MB_ICONERROR);
        return;
    }
    status(L"Checking your disc image...", 1);
    controls();
}
// First start after an update (or an unzip over an older copy): check the imported disc files and rebuild the levels.
void refreshGameData() {
    if (!imported() || !otherRelease() || importer.hProcess || running.hProcess || updater.hProcess) return;
    if (!start(game / "tools/python/python.exe", {L"-I", (game / "tools/package/package_import.py").wstring(), L"--refresh",
                                                  L"--release", wide(TRILOGY_VERSION_TEXT)}, importer, game / "import.log")) return;
    refreshing = true;
    status(L"Checking the game data this copy was given...", 1);
    controls();
}
void choose() {
    wchar_t selected[32768]{};
    OPENFILENAMEW dialog{}; dialog.lStructSize = sizeof dialog; dialog.hwndOwner = window;
    dialog.lpstrFilter = L"Disc image (*.cue, *.chd)\0*.cue;*.chd\0Disc image track (*.bin)\0*.bin\0\0";
    dialog.lpstrFile = selected; dialog.nMaxFile = 32768;
    dialog.lpstrTitle = L"Select your Alien Trilogy (PlayStation, NTSC-U, SLUS-00007) .cue or .chd file";
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&dialog)) import(selected);
}
void play() {
    if (!imported() || importer.hProcess || running.hProcess || updater.hProcess) return;
    saveRenderer();
    if (!start(game / "decompilation/cpp/build/recovered_world_explorer.exe", {L"--renderer", RendererFlags[renderer()]}, running, {})) {
        MessageBoxW(window, L"The game could not start. Make sure the whole package was extracted.", TrilogyTitle, MB_OK | MB_ICONERROR);
        return;
    }
    status(L"Playing...", 100); controls(); ShowWindow(window, SW_MINIMIZE);
}
void tick() {
    if (checker.hProcess) {
        DWORD code = STILL_ACTIVE;
        if (GetExitCodeProcess(checker.hProcess, &code) && code != STILL_ACTIVE) {
            CloseHandle(checker.hProcess); checker = {};
            auto text = wide(read(game / "update_check.txt"));
            if (text.rfind(L"newer\t", 0) == 0) {
                std::vector<std::wstring> parts; size_t at = 0;
                for (size_t tab; (tab = text.find(L'\t', at)) != std::wstring::npos; at = tab + 1) parts.push_back(text.substr(at, tab - at));
                parts.push_back(text.substr(at));
                if (parts.size() >= 4) {
                    updateTag = parts[1]; updateNotes = parts[2]; updateMegabytes = _wtof(parts[3].c_str()) / 1e6;
                    SetWindowTextW(updateButton, (L"UPDATE TO " + updateTag).c_str());
                    controls();
                    if (!importer.hProcess && !running.hProcess && !deleting) idleStatus();
                }
            }
        }
    }
    if (updater.hProcess) {
        auto text = read(game / "update_progress.txt");
        if (auto end = text.find('\n'); end != std::string::npos) {
            int percent = 0; try { percent = std::clamp(std::stoi(text.substr(0, end)), 0, 100); } catch (...) {}
            status(wide(text.substr(end + 1)), percent);
        }
        DWORD code = STILL_ACTIVE;
        if (GetExitCodeProcess(updater.hProcess, &code) && code != STILL_ACTIVE) {
            CloseHandle(updater.hProcess); updater = {};
            const fs::path next = wide(read(game / "update_done.txt"));
            PROCESS_INFORMATION started{};
            if (code == 0 && !next.empty() && fs::exists(next)) {
                std::wstring done = updateTag + L" is installed in:\n" + next.parent_path().wstring() + L"\n\nStart it now? It will ask whether to delete this old copy.";
                if (MessageBoxW(window, done.c_str(), TrilogyTitle, MB_YESNO | MB_ICONINFORMATION) == IDYES && start(next, {L"--updated-from", folder.wstring()}, started, {})) {
                    CloseHandle(started.hProcess); DestroyWindow(window); return;
                }
                status(updateTag + L" is installed in " + next.parent_path().filename().wstring() + L", beside this copy. Start it from there.", 100);
                updateTag.clear(); controls();
            } else {
                auto error = wide(read(game / "update_error.txt"));
                if (error.empty()) error = L"The update did not finish. This copy is unchanged; see game\\update.log for details.";
                status(L"Update failed: " + error, 0); controls();
                MessageBoxW(window, error.c_str(), L"Update failed", MB_OK | MB_ICONERROR);
            }
        }
    }
    if (importer.hProcess) {
        auto text = read(game / "import_progress.txt");
        if (auto end = text.find('\n'); end != std::string::npos) {
            int percent = 0; try { percent = std::clamp(std::stoi(text.substr(0, end)), 0, 100); } catch (...) {}
            status(wide(text.substr(end + 1)), percent);
        }
        DWORD code = STILL_ACTIVE;
        if (GetExitCodeProcess(importer.hProcess, &code) && code != STILL_ACTIVE) {
            CloseHandle(importer.hProcess); importer = {};
            const bool wasRefresh = refreshing; refreshing = false;
            controls();
            if (code == 0 && imported()) {
                idleStatus();
                if (!wasRefresh && !hasMovies()) MessageBoxW(window, L"Your disc is imported and the game is ready, but its cinematics could not be copied. See game\\import.log for details, and try RE-IMPORT DISC.", TrilogyTitle, MB_OK | MB_ICONINFORMATION);
            } else {
                auto error = wide(read(game / "import_error.txt"));
                if (error.empty()) error = L"The import did not finish. See game\\import.log for details.";
                status((wasRefresh ? L"Game data check failed: " : L"Import failed: ") + error, 0);
                MessageBoxW(window, error.c_str(), wasRefresh ? L"Game data check" : L"Disc import failed", MB_OK | MB_ICONERROR);
            }
        }
    }
    if (running.hProcess) {
        syncRenderer();
        DWORD code = STILL_ACTIVE;
        if (GetExitCodeProcess(running.hProcess, &code) && code != STILL_ACTIVE) {
            CloseHandle(running.hProcess); running = {}; syncRenderer();
            controls(); ShowWindow(window, SW_RESTORE); SetForegroundWindow(window);
            if (code) {
                const auto log = latestLog();
                const bool crashed = !log.empty() && fs::exists(log / "crash.txt");
                status(L"The game closed with an error. Its log is in game\\logs\\" + log.filename().wstring() +
                       L" - attach it to a bug report on the project's GitHub Issues page.", 100);
                std::wstring text = std::wstring(crashed ? L"The game crashed." : L"The game closed with an error.") +
                    L"\n\nA report was saved in:\ngame\\logs\\" + log.filename().wstring() +
                    L"\n\nTo help get it fixed, open a bug report on the project's GitHub Issues page and attach session.log" +
                    (crashed ? L" and crash.txt" : L"") + L" from that folder.\n\nOpen the folder now?";
                if (!log.empty() && MessageBoxW(window, text.c_str(), TrilogyTitle, MB_YESNO | MB_ICONWARNING) == IDYES) openFolder(log);
            } else idleStatus();
        }
    }
}
void layout() {
    RECT r{}; GetClientRect(window, &r);
    const int w = r.right, h = r.bottom;
    MoveWindow(chooseButton, 32, 150, 220, 44, TRUE);
    MoveWindow(rendererBox, 268, 158, 150, 200, TRUE);
    MoveWindow(playButton, 434, 150, 140, 44, TRUE);
    MoveWindow(readmeButton, w - 32 - 110, 150, 110, 44, TRUE);
    MoveWindow(logsButton, w - 32 - 110 - 12 - 130, 150, 130, 44, TRUE);
    MoveWindow(progressBar, 32, 214, w - 64, 16, TRUE);
    MoveWindow(statusBox, 32, 246, w - 64, std::max(40, h - 346), TRUE);
    MoveWindow(updateButton, 32, h - 90, 240, 40, TRUE);
    MoveWindow(notesButton, 284, h - 90, 140, 40, TRUE);
    MoveWindow(updatesBox, w - 32 - 190, h - 38, 190, 24, TRUE);
    MoveWindow(dosButton, w - 32 - 376, h - 90, 376, 40, TRUE);
    InvalidateRect(window, nullptr, TRUE);
}
LRESULT CALLBACK procedure(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
    switch (message) {
    case WM_CREATE: {
        window = hwnd;
        chooseButton = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, HMENU(Choose), instance, nullptr);
        playButton = CreateWindowW(L"BUTTON", L"PLAY", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 0, 0, 0, 0, hwnd, HMENU(Play), instance, nullptr);
        readmeButton = CreateWindowW(L"BUTTON", L"README", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, HMENU(Readme), instance, nullptr);
        logsButton = CreateWindowW(L"BUTTON", L"OPEN LOGS", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, HMENU(Logs), instance, nullptr);
        rendererBox = CreateWindowW(WC_COMBOBOXW, L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 0, 0, hwnd, HMENU(Renderer), instance, nullptr);
        for (auto name : RendererNames) SendMessageW(rendererBox, CB_ADDSTRING, 0, LPARAM(name));
        SendMessageW(rendererBox, CB_SETCURSEL, loadRenderer(), 0);
        progressBar = CreateWindowW(PROGRESS_CLASSW, L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, nullptr, instance, nullptr);
        SendMessageW(progressBar, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
        statusBox = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY, 0, 0, 0, 0, hwnd, nullptr, instance, nullptr);
        updateButton = CreateWindowW(L"BUTTON", L"UPDATE", WS_CHILD | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, HMENU(Update), instance, nullptr);
        notesButton = CreateWindowW(L"BUTTON", L"WHAT'S NEW", WS_CHILD | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, HMENU(Notes), instance, nullptr);
        dosButton = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, HMENU(DosMaps), instance, nullptr);
        updatesBox = CreateWindowW(L"BUTTON", L"Check for updates", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 0, 0, hwnd, HMENU(Updates), instance, nullptr);
        SetWindowTheme(updatesBox, L"", L"");   // unthemed, so it takes the launcher's colours
        SendMessageW(updatesBox, BM_SETCHECK, loadCheckUpdates() ? BST_CHECKED : BST_UNCHECKED, 0);
        for (auto c : {chooseButton, playButton, readmeButton, logsButton, rendererBox, statusBox, updateButton, notesButton, dosButton}) SendMessageW(c, WM_SETFONT, WPARAM(font), TRUE);
        SendMessageW(updatesBox, WM_SETFONT, WPARAM(small), TRUE);
        DragAcceptFiles(hwnd, TRUE);
        SetTimer(hwnd, 1, 200, nullptr);
        controls(); idleStatus();
        checkForUpdate();
        refreshGameData();
        if (!updatedFrom.empty()) PostMessageW(hwnd, AskDeleteOld, 0, 0);
        return 0;
    }
    case WM_SIZE: layout(); return 0;
    case WM_ACTIVATE: if (LOWORD(w) != WA_INACTIVE) syncRenderer(); break;   // the game may have been started without the launcher
    case WM_GETMINMAXINFO: reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize = {880, 420}; return 0;
    case WM_COMMAND:
        if (HIWORD(w) == BN_CLICKED) {
            if (LOWORD(w) == Choose) choose();
            if (LOWORD(w) == Play) play();
            if (LOWORD(w) == Readme) ShellExecuteW(hwnd, L"open", (folder / "README.md").c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            if (LOWORD(w) == Logs) openFolder(game / "logs");
            if (LOWORD(w) == Update) update();
            if (LOWORD(w) == Notes && !updateNotes.empty()) ShellExecuteW(hwnd, L"open", updateNotes.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            if (LOWORD(w) == Updates) { saveRenderer(); checkForUpdate(); }
            if (LOWORD(w) == DosMaps) importDosMaps();
        }
        if (LOWORD(w) == Renderer && HIWORD(w) == CBN_SELCHANGE) saveRenderer();
        return 0;
    case WM_DROPFILES: {
        auto drop = HDROP(w); wchar_t path[32768]{};
        if (DragQueryFileW(drop, 0, path, 32768)) import(path);
        DragFinish(drop);
        return 0;
    }
    case WM_TIMER: tick(); return 0;
    case AskDeleteOld: askDeleteOld(); return 0;
    case OldDeleted:
        deleting = false; controls(); idleStatus();
        if (!w) MessageBoxW(hwnd, (L"Some of the old copy could not be deleted (a file in it may be open). You can delete it yourself:\n" + updatedFrom.wstring()).c_str(), TrilogyTitle, MB_OK | MB_ICONWARNING);
        return 0;
    case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT:
        SetTextColor(HDC(w), RGB(170, 224, 180)); SetBkColor(HDC(w), RGB(10, 16, 13)); return LRESULT(background);
    case WM_ERASEBKGND: { RECT r{}; GetClientRect(hwnd, &r); FillRect(HDC(w), &r, background); return 1; }
    case WM_PAINT: {
        PAINTSTRUCT paint{}; auto dc = BeginPaint(hwnd, &paint); RECT r{}; GetClientRect(hwnd, &r);
        SetBkMode(dc, TRANSPARENT);
        auto old = SelectObject(dc, heading); SetTextColor(dc, RGB(65, 238, 95));
        RECT title{32, 26, r.right - 32, 66}; DrawTextW(dc, L"ALIEN TRILOGY: ENHANCED VERSION", -1, &title, DT_LEFT | DT_SINGLELINE);
        SelectObject(dc, font); SetTextColor(dc, RGB(184, 207, 187));
        RECT sub{32, 72, r.right - 32, 96}; std::wstring line = std::wstring(TrilogyVersion) + L"   |   Native PC port   |   Beta";
        DrawTextW(dc, line.c_str(), -1, &sub, DT_LEFT | DT_SINGLELINE);
        SelectObject(dc, small); SetTextColor(dc, RGB(120, 150, 125));
        RECT need{32, 100, r.right - 32, 140};
        DrawTextW(dc, L"Requires your own copy: Alien Trilogy for PlayStation, NTSC-U (USA), SLUS-00007, as a BIN/CUE disc image. No game files are included.", -1, &need, DT_LEFT | DT_WORDBREAK);
        RECT foot{32, r.bottom - 40, r.right - 32 - 200, r.bottom - 10};
        DrawTextW(dc, L"By Atlantean / NobleElite. Unofficial fan project; Alien Trilogy belongs to its respective owners.", -1, &foot, DT_LEFT | DT_SINGLELINE);
        SelectObject(dc, old); EndPaint(hwnd, &paint);
        return 0;
    }
    case WM_CLOSE:
        if (importer.hProcess && MessageBoxW(hwnd, L"The disc import is still running. Stop it and close?", TrilogyTitle, MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
        if (updater.hProcess && MessageBoxW(hwnd, L"The update is still running. Stop it and close? This copy stays as it is.", TrilogyTitle, MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
        if (deleting) { MessageBoxW(hwnd, L"Still deleting the old copy; one moment.", TrilogyTitle, MB_OK | MB_ICONINFORMATION); return 0; }
        if (importer.hProcess) TerminateProcess(importer.hProcess, 1);
        if (updater.hProcess) TerminateProcess(updater.hProcess, 1);
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY: KillTimer(hwnd, 1); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, message, w, l);
}
}  // namespace

int WINAPI wWinMain(HINSTANCE app, HINSTANCE, PWSTR, int show) {
    instance = app;
    int argc = 0;
    if (auto argv = CommandLineToArgvW(GetCommandLineW(), &argc)) {
        for (int i = 1; i + 1 < argc; ++i) if (std::wstring(argv[i]) == L"--updated-from") updatedFrom = argv[i + 1];
        LocalFree(argv);
    }
    SetProcessDPIAware();
    wchar_t exe[32768]{}; GetModuleFileNameW(nullptr, exe, 32768);
    folder = fs::path(exe).parent_path(); game = folder / "game";
    if (!fs::exists(game / "decompilation/cpp/build/recovered_world_explorer.exe")) {
        MessageBoxW(nullptr, L"The game folder is missing. Extract the whole zip (not just this file) and run the launcher from there.", TrilogyTitle, MB_OK | MB_ICONERROR);
        return 1;
    }
    INITCOMMONCONTROLSEX common{sizeof common, ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&common);
    background = CreateSolidBrush(RGB(10, 16, 13));
    font = CreateFontW(-17, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    small = CreateFontW(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    heading = CreateFontW(-28, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    WNDCLASSW wc{}; wc.hInstance = app; wc.lpfnWndProc = procedure; wc.lpszClassName = L"AlienTrilogyEnhancedVersionLauncher";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); wc.hIcon = LoadIconW(app, MAKEINTRESOURCEW(1)); if (!wc.hIcon) wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hbrBackground = background;
    RegisterClassW(&wc);
    std::wstring title = std::wstring(TrilogyTitle) + L" - Launcher";
    if (!CreateWindowW(wc.lpszClassName, title.c_str(), WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 900, 460, nullptr, nullptr, app, nullptr)) return 1;
    ShowWindow(window, show); UpdateWindow(window);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return int(msg.wParam);
}
