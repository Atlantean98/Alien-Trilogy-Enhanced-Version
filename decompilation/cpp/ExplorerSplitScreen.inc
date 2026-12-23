// Split-screen: the campaign and Survival for two players on one PC (Play Game > Multiplayer > Split-screen).
//
// Included into LevelExplorer.cpp right after the co-op runtime's global. It runs the online co-op host
// (ExplorerCoopRuntime.inc) locally, with no connection: player 1 is the host's own slot (keyboard and mouse, and a
// controller when there are two) and player 2 the remote slot, fed from a controller here. With one controller, player 1
// plays on keyboard and mouse and player 2 takes the controller. One world, two marines; the runtime already keeps each
// player's position, inventory, HUD and pickups apart and swaps them in and out. Ported from the Xbox 360 version.
//
//   Drawing      two views, top and bottom, each with its own HUD and the teammate marker (scene.draw per view with
//                coopLocal set; ExplorerGpu::splitView, or two bitmaps in software). Menus, briefings and results are
//                full screen.
//   Campaign     all 35 missions in order, the section movies and bonus levels as solo play decides them
//                (mission.nextCode). Its own save, decompilation/user/splitscreen/campaign.sav, written at the start of
//                each mission - the solo campaign's saves are never touched. A fallen player comes back beside their
//                teammate when no enemy is near (the online co-op rule); both down retries the mission with the
//                inventories you entered it with.
//   Survival     Classic Survival or Queen's Revenge! in the arena the Survival page picked, run by the co-op runtime's
//                own Survival (newSurvival: its shared lives, respawns, supply drops for both and results).
//   Pickups      shared: what one player collects, the other gets too (and it is gone for both) - except batteries
//                and objective items (ID tags), which only the player who picks them up holds.
//   Deathmatch   player against player (v0.9.9 work, a working name): one of ten PlayStation campaign levels made into an
//                arena (versusArenas; no DOS data, the user 2026-12-18) - its enemies and their triggers gone, every door
//                open for good, spawn points spread over the floor that can be walked to and back from. Rounds and grenade blasts hurt the other player, kills
//                score, and a fallen player comes back after 3 seconds on a random path node away from the other and out of
//                their sight -
//                the DOS game's own network spawns (0x109e5 at the start, 0x10482 on a respawn: one of the first 64
//                nodes). First to the kill limit wins. Pickups are taken from both, their contents only by the taker,
//                and come back where they were: 60 seconds for the smartgun, flamethrower and explosives, 30 for the rest.

// ---- Deathmatch maps -------------------------------------------------------------------------------------------
// 0-4: the DOS release's network maps that were campaign levels with edits - built here from the player's own PS1 level
// with those edits (ExplorerArenas.h). 5-9: the network maps the DOS team drew from scratch, offered only when the
// player has their own DOS data in GameData\CD (nothing of it ships).
struct VersusArena { const char* code; const wchar_t* name; };
constexpr VersusArena versusArenas[10] = { { "111", L"Entrance" }, { "122", L"Recreation Rooms" }, { "141", L"Garage" },
                                           { "231", L"Mining and Smelting" }, { "311", L"Tunnels" }, { "902", L"Medical Lab" },
                                           { "904", L"Atmosphere Processor" }, { "905", L"Atmosphere Processor 2" },
                                           { "906", L"Mixed Arena 1" }, { "909", L"Mixed Arena 2" } };
constexpr unsigned VersusBuiltIn = 5;
inline const ExplorerArenaPatch* versusArenaPatch(unsigned map) { return map % 10 < VersusBuiltIn ? &explorerArenaPatches[map % 10] : nullptr; }
inline std::filesystem::path versusArenaPath(const std::filesystem::path& root, unsigned map)
{
    map %= 10;
    if (map >= VersusBuiltIn)
    {
        const auto dos = root / ("GameData/CD/SECT90/L" + std::string(versusArenas[map].code) + "LEV.MAP");
        return std::filesystem::exists(dos) ? dos : std::filesystem::path{};
    }
    const std::string file = std::string("L") + versusArenas[map].code + "LEV.MAP";
    std::error_code error;
    for (auto& folder : std::filesystem::directory_iterator(root / "GameData/PS1/CD", error))
    {
        if (folder.is_directory() && std::filesystem::exists(folder.path() / file)) { return folder.path() / file; }
    }
    return {};
}

// ---- Online Deathmatch: the guest's side ----------------------------------------------------------------------
// The host runs the match (SplitScreen, below, with online set); each snapshot carries its state, read here onto this
// PC's HUD: the score and kill feed, the other player's fall and tracker blip, death cries and the results. At the end
// the guest's own Service Record takes the match, on the guest's PC.
inline void versusContact(const Vec3s& at, int yaw, const trilogy::coop::Marine& who, std::vector<std::array<double, 2>>& out)
{
    const double angle = yaw * 2 * Pi / 4096, cs = std::cos(angle), sn = std::sin(angle);
    const double dx = double(at[0]) - who.position[0], dz = double(at[2]) - who.position[2];
    if (std::abs(dx) > 12288 || std::abs(dz) > 12288) { return; }
    out.push_back({ (dx * cs + dz * sn) / 256.0, (-dx * sn + dz * cs) / 256.0 });   // as ExplorerHud::contacts places an enemy
}
// The score line under the minimap: your kills (your team's, in Team Deathmatch) against the best of the rest.
inline std::array<unsigned, 2> versusScore(const std::array<unsigned, 8>& kills, const std::array<unsigned, 8>& playing, const std::array<unsigned, 8>& team, bool teams, unsigned id)
{
    std::array<unsigned, 2> score{};
    for (unsigned o = 0; o < 8; ++o)
    {
        if (!playing[o]) { continue; }
        if (teams) { score[team[o] == team[id] ? 0 : 1] += kills[o]; }
        else if (o == id) { score[0] = kills[o]; }
        else { score[1] = std::max(score[1], kills[o]); }
    }
    return score;
}
inline std::wstring versusLine(const std::array<unsigned, 2>& score, bool teams, unsigned limit)
{
    return std::wstring(teams ? L"TEAM " : L"YOU ") + std::to_wstring(score[0]) + L" - " + std::to_wstring(score[1]) + L"   FIRST TO " + std::to_wstring(limit);
}
class VersusReplica {
public:
    struct State
    {
        unsigned match = 0, map = 0, limit = 0, teams = 0, over = 0, winners = 0, feedTicks = 0, cries = 0, crySlot = 0;
        int cryX = 0, cryZ = 0;
        std::array<unsigned, 8> playing{}, team{}, kills{}, deaths{}, down{}, moving{}, suicides{}, best{};
        std::array<std::array<unsigned, 6>, 8> medals{};
        std::wstring feed, results;
    };
    VersusReplica(Scene& s, ExplorerCoopRuntime& c) : scene(s), coop(c) {}
    bool on = false;
    State st;
    unsigned recorded = 0;
    void read(trilogy::coop::Reader& r)
    {
        const unsigned present = r.pod<unsigned>();
        if (present > 1) { throw std::runtime_error("Invalid Deathmatch state"); }
        if (!present) { if (on) { clear(); } return; }
        State n;
        n.match = r.pod<unsigned>(); n.map = r.pod<unsigned>(); n.limit = r.pod<unsigned>(); n.teams = r.pod<unsigned>();
        n.playing = r.pod<decltype(n.playing)>(); n.team = r.pod<decltype(n.team)>();
        n.kills = r.pod<decltype(n.kills)>(); n.deaths = r.pod<decltype(n.deaths)>(); n.down = r.pod<decltype(n.down)>(); n.moving = r.pod<decltype(n.moving)>();
        n.suicides = r.pod<decltype(n.suicides)>(); n.best = r.pod<decltype(n.best)>(); n.medals = r.pod<decltype(n.medals)>();
        n.over = r.pod<unsigned>(); n.winners = r.pod<unsigned>(); n.feedTicks = r.pod<unsigned>();
        n.cries = r.pod<unsigned>(); n.crySlot = r.pod<unsigned>(); n.cryX = r.pod<int>(); n.cryZ = r.pod<int>();
        n.feed = explorer_service::wide(r.text()); n.results = explorer_service::wide(r.text());
        bool valid = n.map < 10 && n.limit >= 1 && n.limit <= 100 && n.teams <= 1 && n.over <= 1 && n.winners < 256 && n.feedTicks <= 300 && n.crySlot < 256 &&
                     n.feed.size() <= 160 && n.results.size() <= 4000 && std::abs(n.cryX) <= 65536 && std::abs(n.cryZ) <= 65536;
        for (unsigned id = 0; id < 8; ++id)
        {
            valid = valid && n.playing[id] <= 1 && n.team[id] <= 1 && n.kills[id] <= 1000 && n.deaths[id] <= 1000 && n.down[id] <= 100000 && n.moving[id] <= 300 &&
                    n.suicides[id] <= 1000 && n.best[id] <= 1000;
            for (auto m : n.medals[id]) { valid = valid && m <= 1000; }
        }
        if (!valid) { throw std::runtime_error("Invalid Deathmatch state"); }
        coop.levelOverride = versusArenaPath(scene.root, n.map);
        scene.arenaPatch = versusArenaPatch(n.map);
        if (coop.levelOverride.empty()) { throw std::runtime_error(n.map < VersusBuiltIn ? "Deathmatch map missing from the PlayStation data" : "This Deathmatch map needs the DOS game's data in GameData\\CD"); }
        if (!on) { install(); }
        if (on && n.cries != st.cries && n.crySlot) { scene.audio->playAt(n.crySlot, float(n.cryX), float(n.cryZ)); }
        if (n.over && recorded != n.match) { recorded = n.match; record(n); }
        if (n.over) { scene.menu.coopScoreText = n.results; }
        st = n;
        on = true;
    }
    void clear()
    {
        on = false;
        st = {};
        scene.coopVersus = false;
        scene.versusText = {};
        scene.versusDown = {};
        scene.versusContacts = {};
        scene.versusAlly = {};
        coop.levelOverride.clear();
        scene.arenaPatch = nullptr;
    }
private:
    Scene& scene;
    ExplorerCoopRuntime& coop;
    bool foes(unsigned a, unsigned b) const { return a != b && (!st.teams || st.team[a] != st.team[b]); }
    void install()
    {
        scene.coopVersus = true;
        scene.versusText = [this](unsigned id) {
            id = std::min(id, 7u);
            std::wstring text = versusLine(versusScore(st.kills, st.playing, st.team, st.teams != 0, id), st.teams != 0, st.limit);
            if (id == scene.coopLocal && st.feedTicks) { text += L"\n" + st.feed; }
            return text;
        };
        scene.coopLooks = {};   // split-screen: everyone is an Alien Handler
        scene.versusDown = [this](unsigned id) { return id < 8 && st.playing[id] && !scene.coopMarines[id].health ? st.down[id] : 0u; };
        scene.versusContacts = [this](unsigned viewer, const Vec3s& at, int yaw, std::vector<std::array<double, 2>>& out) {
            if (viewer > 7) { return; }
            for (unsigned other = 0; other < 8; ++other)
            {
                if (!st.playing[other] || !foes(viewer, other) || !scene.coopMarines[other].health || !st.moving[other]) { continue; }
                versusContact(at, yaw, scene.coopMarines[other], out);
            }
        };
        scene.versusAlly = [this](unsigned a, unsigned b) { return a < 8 && b < 8 && a != b && st.teams && st.playing[b] && st.team[a] == st.team[b]; };
    }
    void record(const State& n)   // this PC's player: the host's player coopLocal
    {
        auto& menu = scene.menu;
        const unsigned me = std::min(scene.coopLocal, 7u);
        if (menu.playerNames[0].empty() || !n.playing[me]) { return; }
        auto& r = explorer_service::ensure(menu.service, menu.playerNames[0]);
        unsigned medals = 0;
        for (auto m : n.medals[me]) { medals += m; }
        const bool won = (n.winners >> me) & 1;
        r.exp += explorer_service::matchExp(n.kills[me], medals, won);
        ++r.matches;
        r.wins += won;
        r.kills += n.kills[me];
        r.deaths += n.deaths[me];
        r.suicides += n.suicides[me];
        r.best = std::max(r.best, n.best[me]);
        for (unsigned m = 0; m < 6; ++m) { r.medals[m] += n.medals[me][m]; }
        menu.saveService();
    }
};

class SplitScreen {
public:
    enum class Mode { None, Campaign, Survival, Versus };
    using Phase = trilogy::coop::Phase;
    using Action = trilogy::coop::Recovery::Action;

    SplitScreen()
    {
        coop.splitCommand = [this](ExplorerMenu::Command c) { return command(c); };
        scene.menu.splitPlayers = [] { return playersText(); };
        scene.menu.splitSaveLine = [this] { return saveLine(); };
        scene.menu.versusMapName = [](unsigned i) { return std::wstring(versusArenas[i % 10].name); };
        scene.menu.versusMapAvailable = [this](unsigned i) { return i % 10 < VersusBuiltIn || !versusArenaPath(scene.root, i).empty(); };
        coop.versusStart = [this] { startVersus(true); };
        coop.afterLobby = [this] { finishOnline(); };
        coop.versusEncode = [this](trilogy::coop::Writer& w, unsigned viewer) { encodeVersus(w, viewer); };
        coop.versusDecode = [this](trilogy::coop::Reader& r) { guest.read(r); };
    }
    VersusReplica guest{ scene, coop };   // this PC as an online Deathmatch guest

    // ---- Drawing ----------------------------------------------------------------------------------------------
    bool views() const
    {
        return mode != Mode::None && !online && coop.running && !scene.menu.open && !scene.mission.briefing && !scene.hasMovies() &&
               !scene.mission.complete;
    }
    // The GPU renderers: each player's view in its half, one frame. The two HUDs share the lines one screen's HUD would
    // have (uh, capped at 480 in play), as on the 360; each keeps the half's shape (uw is worked out again).
    void paint(ExplorerGpu& gpu, int rw, int rh, int, int uh)
    {
        const int halfH = std::max(1, rh / 2), halfUi = std::max(1, std::min(halfH, uh / 2));
        const int uw = std::max(1, int(std::lround(double(rw) * halfUi / halfH)));
        for (unsigned v = 0; v < 2; ++v)
        {
            coop.activate(v);
            scene.coopLocal = v;   // the other player's marker
            gpu.splitView(int(v));
            auto target = gpu.begin(unsigned(rw), unsigned(halfH), unsigned(uw), unsigned(halfUi));
            drawView(target, uw, halfUi, &gpu);
            if (v == 0) { scene.drawPerformance(target, uw, halfUi); }
            gpu.finish(false, scene.transitionBrightness());
        }
        gpu.splitView(-1);
        coop.activate(0);
        scene.coopLocal = 0;
    }
    // The software renderer: each view drawn into its own bitmap, then into its half of the frame.
    void paint(HDC frame, int rw, int rh)
    {
        const int halfH = std::max(1, rh / 2);
        for (unsigned v = 0; v < 2; ++v)
        {
            coop.activate(v);
            scene.coopLocal = v;
            auto dc = CreateCompatibleDC(frame);
            auto bitmap = CreateCompatibleBitmap(frame, rw, halfH);
            auto old = SelectObject(dc, bitmap);
            drawView(dc, rw, halfH, nullptr);
            if (scene.crtGameActive()) { scene.applyCrt(dc, rw, halfH); }
            BitBlt(frame, 0, v ? rh - halfH : 0, rw, halfH, dc, 0, 0, SRCCOPY);
            SelectObject(dc, old);
            DeleteObject(bitmap);
            DeleteDC(dc);
        }
        coop.activate(0);
        scene.coopLocal = 0;
    }

    // ---- Player 2's controller (called every frame by the game loop, after player 1's) ---------------------------
    template <class Press>
    void secondPlayer(double elapsed, bool focused, Press&& press, ExplorerController& first)
    {
        if (mode == Mode::None || online) { first.avoid(0); return; }
        {   // player 2 hears the world too: each sound from whichever player is nearer
            const auto& two = coop.slots[1];
            scene.audio->secondListener(coop.running, float(two.world.position[0]), float(two.world.position[2]), float(two.yaw * 2 * Pi / 4096));
        }
        if (!followTest) { pickPad(first); }
        pad2.configure(scene.menu.controllerBindings);
        // Not polled before a pad is chosen: with no preference it would open player 1's.
        auto p = padId ? pad2.poll(scene.menu.controllerDeadzone / 100.f, focused) : ExplorerController::State{};
        auto& in = coop.remote;
        coop.lastRemote = GetTickCount64();
        in.forward = in.strafe = 0;
        in.buttons &= trilogy::coop::Use | trilogy::coop::Grenade;   // presses wait for the next game tick
        if (followTest)
        {
            follow();   // the self-test: no second controller - player 2 keeps up with player 1
            return;
        }
        if (!p.connected)
        {
            if (wasConnected && coop.running && !scene.menu.open && !scene.hasMovies())
            {
                press(VK_ESCAPE);
                scene.menu.message = L"Player 2's controller disconnected";
            }
            wasConnected = false;
            return;
        }
        wasConnected = true;
        if (scene.hasMovies()) { return; }
        if (scene.mission.briefing && !scene.menu.open)
        {
            if (p.pressed & ExplorerController::Confirm) { press(VK_RETURN); }
            return;
        }
        const bool live = coop.running && coop.phase == Phase::Playing && !scene.menu.open && !scene.mission.complete;
        if (!live) { lookX = lookY = 0; return; }
        if (p.pressed & ExplorerController::Pause) { press(VK_ESCAPE); return; }
        // Look: the same curve and settings as player 1's controller.
        const double speed = scene.menu.controllerSensitivity * 360., verticalSpeed = scene.menu.controllerSensitivityY * 360.;
        lookX += p.lookX * std::abs(p.lookX) * elapsed * speed;
        lookY += p.lookY * std::abs(p.lookY) * elapsed * verticalSpeed * (scene.menu.controllerInvert ? -1 : 1);
        const int x = int(lookX), y = int(lookY);
        lookX -= x;
        lookY -= y;
        in.yaw = (in.yaw + x) & 4095;
        in.pitch = std::clamp(in.pitch - y, -910, 910);
        in.forward = short(std::clamp(double(p.moveY), -1., 1.) * 1000);
        in.strafe = short(std::clamp(double(p.moveX), -1., 1.) * 1000);
        if (p.buttons & ExplorerController::Fire) { in.buttons |= trilogy::coop::Fire; }
        if (p.buttons & ExplorerController::Sprint) { in.buttons |= trilogy::coop::Sprint; }
        if (p.pressed & ExplorerController::Use) { in.buttons |= trilogy::coop::Use; }
        if (p.pressed & ExplorerController::Grenade) { in.buttons |= trilogy::coop::Grenade; }
        if (p.pressed & (ExplorerController::Next | ExplorerController::Previous))
        {
            coop.activate(1);
            scene.hud.cycle((p.pressed & ExplorerController::Next) ? 1 : -1);
            in.weapon = scene.hud.selected();
            coop.capture();
            coop.activate(0);
        }
        else if (coop.selected == 0) { in.weapon = coop.slots[1].hud.selected(); }   // follows pickups' auto-switch
    }

    bool active() const { return mode != Mode::None; }
    // Self-tests: a session without a second controller (player 2 follows player 1), and its menu commands.
    bool followTest = false;
    bool run(ExplorerMenu::Command c) { return command(c); }
    void stop() { end(); }
    void testActivate(unsigned id) { coop.activate(id); }   // developer probes
    unsigned testHitDamage(unsigned kind, unsigned shooter, unsigned victim, double height) { return hitDamage(kind, shooter, victim, height); }
    unsigned testHeadshots() const { return vs.headshots; }
    unsigned testMoved() const { return vs.moved; }
    unsigned testSpawnPoints() const { return vs.spawnPoints; }
    unsigned testMiddle() const { return vs.middle; }
    void testCollect(unsigned id, unsigned p, unsigned kind) { collected(id, p, kind); }
    unsigned testReturnTicks(unsigned kind) const { for (const auto& r : vs.returns) { if (r.kind == kind) { return r.ticks; } } return 0; }
    void testRunReturns(unsigned ticks) { for (unsigned i = 0; i < ticks; ++i) { versusTick(); } }
    const std::vector<char>& testUsable() const { return vs.usable; }
    void testDropAt(unsigned kind, unsigned amount, unsigned reserve, unsigned x, unsigned z) { dropEverywhere(kind, amount, reserve, x, z); }
    unsigned testDropped() const { return unsigned(vs.dropped.size()); }
    void testPlace(const Vec3s& at, unsigned only = 99)   // both players (or one) to a spot (tests and probes)
    {
        for (unsigned id = 0; id < 8; ++id)
        {
            if ((only < 8 && id != only) || (only >= 8 && id > 1) || !coop.present[id]) { continue; }
            coop.activate(id);
            scene.player.position = at;
            scene.previousPosition = at;
            scene.player.currentCell = scene.grid.index(unsigned(int(at[0]) + scene.player.originX), unsigned(int(at[2]) + scene.player.originZ));
            coop.capture();
        }
        coop.activate(0);
    }

    static std::filesystem::path savePath(const std::filesystem::path& root) { return root / "decompilation/user/splitscreen/campaign.sav"; }

private:
    Mode mode = Mode::None;
    ExplorerController pad2;
    bool padReady = false, wasConnected = false;
    unsigned padId = 0;
    ULONGLONG padScan = 0;
    double lookX = 0, lookY = 0;

    void drawView(HDC target, int w, int h, ExplorerGpu* gpu)
    {
        try { scene.draw(target, w, h, gpu); }
        catch (const std::exception& e)
        {
            static std::string last;
            if (last != e.what()) { last = e.what(); ExplorerDiagnostics::error(std::string("split-screen draw: ") + e.what()); }
        }
    }

    // The connected controllers' ids.
    static std::vector<unsigned> pads()
    {
        SDL_InitSubSystem(SDL_INIT_GAMEPAD);
        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        std::vector<unsigned> list;
        for (int i = 0; i < count; ++i) { list.push_back(unsigned(ids[i])); }
        SDL_free(ids);
        return list;
    }
    static std::wstring padName(unsigned id)
    {
        const char* name = SDL_GetGamepadNameForID(SDL_JoystickID(id));
        std::string text = name && *name ? name : "Controller";
        return std::wstring(text.begin(), text.end());
    }
    // The players panel on the split-screen pages: what each player plays with.
    static std::wstring playersText()
    {
        const auto list = pads();
        std::wstring one, two;
        if (list.empty()) { one = L"Keyboard and mouse"; two = L"Connect a controller"; }
        else if (list.size() == 1) { one = L"Keyboard and mouse"; two = padName(list[0]); }
        else { one = padName(list[0]) + L"\n" + L"or keyboard and mouse"; two = padName(list[1]); }
        return L"PLAYER 1\n" + one + L"\n\nPLAYER 2\n" + two;
    }

    // Player 2's controller: the second connected one, or the only one (player 1 then plays on keyboard and mouse).
    // Player 1's controller is kept off it. A controller that drops out is found again by its id.
    void pickPad(ExplorerController& first)
    {
        if (!padReady) { padReady = pad2.initialize(); }
        if (!padReady || GetTickCount64() < padScan) { return; }
        padScan = GetTickCount64() + 1000;
        const auto list = pads();
        if (!padId && !list.empty())
        {
            unsigned chosen = list.size() == 1 ? list[0] : 0;
            if (!chosen) { for (auto id : list) { if (id != first.instance()) { chosen = id; break; } } }
            if (!chosen) { chosen = list[1]; }
            padId = chosen;
            pad2.select(padId);
        }
        first.avoid(padId);
    }

    // The self-test's player 2: turns to player 1 and walks over when more than about two cells away (forward for yaw a
    // is (-sin a, cos a), as the camera and the weapons use it).
    void follow()
    {
        auto& in = coop.remote;
        if (!coop.running || coop.phase != Phase::Playing || scene.menu.open || scene.mission.complete) { return; }
        const auto& a = scene.coopMarines[1].position;
        const auto& b = scene.coopMarines[0].position;
        const double dx = double(b[0]) - a[0], dz = double(b[2]) - a[2], distance = std::hypot(dx, dz);
        if (distance < 1) { return; }
        in.yaw = int(std::lround(std::atan2(-dx, dz) * 4096.0 / (2 * Pi))) & 4095;
        in.pitch = 0;
        if (distance > 1100) { in.forward = 1000; }
        if (distance > 3000) { in.buttons |= trilogy::coop::Sprint; }
    }

    // ---- Menu commands (ExplorerCoopRuntime::command runs this first) -----------------------------------------
    bool command(ExplorerMenu::Command c)
    {
        using Menu = ExplorerMenu;
        try
        {
            if (c == Menu::SplitOpen)
            {
                if (pads().empty() && !followTest) { scene.menu.message = L"Connect a controller for player 2."; return true; }
                scene.menu.enterPage("split");
                return true;
            }
            if (c == Menu::SplitNew) { startCampaign(); return true; }
            if (c == Menu::SplitContinue) { continueCampaign(); return true; }
            if (c == Menu::SplitSurvival || c == Menu::SplitQueensRevenge) { startSurvival(c == Menu::SplitQueensRevenge); return true; }
            if (c == Menu::SplitDeathmatch) { startVersus(); return true; }
            if (mode == Mode::None || online) { return false; }   // online, the co-op session handles its own commands
            if (c == Menu::CoopAdvance) { advance(); return true; }
            if (c == Menu::CoopLeave) { end(); scene.returnToMainMenu(); return true; }
            if (c == Menu::MainMenu) { end(); return false; }   // the game's own main-menu return follows
        }
        catch (const std::exception& error)
        {
            end();
            scene.returnToMainMenu();
            std::string text = error.what();
            scene.menu.message.assign(text.begin(), text.end());
            return true;
        }
        return false;
    }

    bool begin(Mode m, bool net = false)
    {
        if (!net && pads().empty() && !followTest)
        {
            scene.menu.message = L"Connect a controller for player 2.";
            return false;
        }
        if (!net || !online) { end(); }
        mode = m;
        online = net;
        padId = 0;
        padScan = 0;
        lookX = lookY = 0;
        coop.localSplit = !net;
        if (!net) { coop.splitLobby = [this] { squadLost(); }; }
        coop.splitAfterTick = [this] { afterTick(); };
        coop.splitDeathRule = [this] { return deaths(); };
        coop.splitCollected = [this](unsigned id, unsigned p, unsigned kind) { collected(id, p, kind); };
        scene.menu.splitSession = !net;
        if (m != Mode::Survival) { g_survival = {}; }
        return true;
    }
    void end()
    {
        if (mode == Mode::None) { return; }
        if (online) { finishOnline(); return; }
        scene.finishReplayRecording();   // the session's clip is kept however it ended (lobby() is ours: splitLobby)
        coop.leave();
        coop.localSplit = false;
        scene.audio->secondListener(false, 0, 0, 0);
        coop.splitLobby = {};
        coop.splitAfterTick = {};
        coop.splitDeathRule = {};
        coop.splitCollected = {};
        mode = Mode::None;
        padId = 0;
        scene.coopVersus = false;
        scene.versusText = {};
        scene.versusContacts = {};
        scene.versusDown = {};
        coop.levelOverride.clear();
        scene.arenaPatch = nullptr;
        scene.coopLocal = 0;
        scene.coopRestore = {};
        scene.menu.coopSession = scene.menu.coopHost = false;
        scene.menu.splitSession = false;
    }

    // After a level is loaded: player 2's view and weapon from their slot, and the exits.
    void afterLevel()
    {
        coop.activate(1);
        coop.remote.yaw = scene.yaw & 4095;
        coop.remote.pitch = std::clamp(scene.pitch, -910, 910);
        coop.remote.weapon = scene.hud.selected();
        coop.activate(0);
        coop.remote.forward = coop.remote.strafe = 0;
        coop.remote.buttons = 0;
        coop.lastRemote = GetTickCount64();
        scene.coopRecovery = {};
        // A timed mission running out is its end, as in solo play; otherwise both players must reach the exit.
        scene.coopExit = [this](bool timed) {
            if (!timed) { return coop.extract(); }
            coop.capture();
            coop.phase = Phase::Extracting;
            coop.fade = 0;
            scene.exitFading = true;
            scene.exitFadeTicks = 0;
            scene.exitStatistics = scene.mission.statistics();
            coop.passed = scene.mission.eligible();
            return true;
        };
        scene.menu.coopSession = scene.menu.coopHost = true;
    }

    // ---- Campaign ---------------------------------------------------------------------------------------------
    // The campaign page's first line: "Continue: Mission 2.1.1  Raging Terror", or empty without a save.
    std::wstring saveLine() const
    {
        std::ifstream f(savePath(scene.root));
        std::string magic, code;
        unsigned difficulty = 0;
        if (!(f >> magic >> code >> difficulty) || magic != "ATSPLIT1" || code.size() != 3 || difficulty > 2) { return L""; }
        static const wchar_t* const names[] = { L"Acid Reign", L"Raging Terror", L"Xenomania" };
        return std::wstring(L"Continue: Mission ") + wchar_t(code[0]) + L"." + wchar_t(code[1]) + L"." + wchar_t(code[2]) + L"  " +
               names[difficulty];
    }
    void startCampaign()
    {
        if (!begin(Mode::Campaign)) { return; }
        scene.coopScore = {};
        coop.newLevel("111", true);
        afterLevel();
        writeSave();
    }
    void continueCampaign()
    {
        std::ifstream f(savePath(scene.root));
        std::string magic, code, scoreHex;
        unsigned difficulty = 0;
        std::array<std::string, 2> inventoryHex;
        std::array<unsigned, 2> weapons{};
        if (!(f >> magic >> code >> difficulty >> scoreHex >> inventoryHex[0] >> weapons[0] >> inventoryHex[1] >> weapons[1]) ||
            magic != "ATSPLIT1" || difficulty > 2)
        {
            scene.menu.message = L"The split-screen save could not be read.";
            return;
        }
        std::array<std::array<unsigned char, 50>, 2> inventory{};
        trilogy::coop::TeamScore score{};
        if (!unhex(scoreHex, reinterpret_cast<unsigned char*>(&score), sizeof score) || !unhex(inventoryHex[0], inventory[0].data(), 50) ||
            !unhex(inventoryHex[1], inventory[1].data(), 50) || weapons[0] > 4 || weapons[1] > 4)
        {
            scene.menu.message = L"The split-screen save could not be read.";
            return;
        }
        if (!begin(Mode::Campaign)) { return; }
        scene.menu.coopDifficulty = difficulty;
        coop.newLevel(code, true);
        for (unsigned id = 0; id < 2; ++id)
        {
            coop.activate(id);
            scene.inventory(inventory[id], weapons[id]);
            coop.capture();
            coop.slots[id].entry = scene.inventory();
            coop.slots[id].entryWeapon = scene.hud.selected();
        }
        coop.activate(0);
        scene.coopScore = score;
        afterLevel();
    }
    // Results' Continue: the next mission (a failed one is played again), saved as you enter it.
    void advance()
    {
        if (mode == Mode::Survival || mode == Mode::Versus) { end(); scene.returnToMainMenu(); return; }
        if (!coop.passed)
        {
            coop.newLevel(scene.mission.sourceCode, false, true);
            afterLevel();
            return;
        }
        const auto code = scene.mission.nextCode();
        const bool installed = !code.empty() && std::any_of(scene.physicalLevels.begin(), scene.physicalLevels.end(),
                                                            [&](const auto& p) { return p.stem().string() == "L" + code + "LEV"; });
        if (!installed)
        {
            // The campaign is over: the ending, and the next split-screen campaign starts afresh.
            if (scene.mission.index == 34) { scene.queueMovie("GAMEOVER"); }
            std::error_code error;
            std::filesystem::remove(savePath(scene.root), error);
            end();
            scene.returnToMainMenu();
            return;
        }
        if (code[0] != scene.mission.sourceCode[0]) { scene.queueMovie(code[0] == '2' ? "S1_2" : "S2_3"); }
        coop.newLevel(code, false);
        afterLevel();
        writeSave();
    }
    // Both players down (or the session's lobby otherwise): the mission again, as you entered it.
    void squadLost()
    {
        if (mode == Mode::Campaign && coop.running)
        {
            coop.newLevel(scene.mission.sourceCode, false, true);
            afterLevel();
            scene.notice = L"Squad lost - mission restarted";
            scene.noticeTicks = 150;
            return;
        }
        // Survival: the runtime has shown the run's results; leave them up.
        if (mode == Mode::Survival) { end(); return; }
        end();
        scene.returnToMainMenu();
    }
    void writeSave()
    {
        std::error_code error;
        const auto path = savePath(scene.root);
        std::filesystem::create_directories(path.parent_path(), error);
        std::ofstream f(path, std::ios::trunc);
        f << "ATSPLIT1 " << scene.mission.sourceCode << ' ' << scene.menu.coopDifficulty << ' '
          << hex(reinterpret_cast<const unsigned char*>(&scene.coopScore), sizeof scene.coopScore);
        for (unsigned id = 0; id < 2; ++id) { f << ' ' << hex(coop.slots[id].entry.data(), 50) << ' ' << coop.slots[id].entryWeapon; }
        f << '\n';
    }
    static std::string hex(const unsigned char* data, std::size_t n)
    {
        static const char digits[] = "0123456789abcdef";
        std::string s;
        for (std::size_t i = 0; i < n; ++i) { s += digits[data[i] >> 4]; s += digits[data[i] & 15]; }
        return s;
    }
    static bool unhex(const std::string& s, unsigned char* out, std::size_t n)
    {
        if (s.size() != n * 2) { return false; }
        auto v = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
        for (std::size_t i = 0; i < n; ++i)
        {
            const int hi = v(s[i * 2]), lo = v(s[i * 2 + 1]);
            if (hi < 0 || lo < 0) { return false; }
            out[i] = static_cast<unsigned char>(hi * 16 + lo);
        }
        return true;
    }

    // ---- Survival ---------------------------------------------------------------------------------------------
    void startSurvival(bool queensRevenge)
    {
        if (!begin(Mode::Survival)) { return; }
        coop.splitDeathRule = {};   // the runtime's own Survival rule: shared lives, respawn beside the teammate
        scene.coopScore = {};
        scene.menu.coopMode = queensRevenge ? 2 : 1;
        coop.newSurvival();         // the arena the Survival page picked (menu.survivalArena), both players
        scene.mission.briefing = false;
        scene.menu.open = false;
        afterLevel();
    }

    // Every game tick (inside the host step, player 1 active).
    void afterTick()
    {
        coop.remote.buttons &= ~unsigned(trilogy::coop::Use | trilogy::coop::Grenade);
        if (mode == Mode::Versus) { versusTick(); }
    }

    // Who comes back, and when (in place of the online co-op's rule).
    Action deaths()
    {
        auto& marines = scene.coopMarines;
        const auto action = scene.coopRecovery.tick(marines, {});
        if (action == Action::RespawnHost || action == Action::RespawnGuest)
        {
            // Respawn here so the native death flag can be cleared too (it blocks dropped pickups).
            const unsigned id = action == Action::RespawnHost ? 0 : 1;
            for (auto e : scene.enemies->active())
            {
                auto m = scene.mem();
                if (m.s(e + 0x58) <= 0 || m.b(e + 0x74) == 10) { continue; }
                const auto& p = marines[1 - id].position;
                const auto dx = std::int64_t(p[0]) - m.s(e), dz = std::int64_t(p[2]) - m.s(e + 4);
                if (dx * dx + dz * dz < 4096ll * 4096) { return Action::None; }   // not safe yet
            }
            comeBack(id);
        }
        return action == Action::ReturnToLobby ? action : Action::None;
    }
    void comeBack(unsigned id)
    {
        coop.respawn(id);
        coop.activate(id);
        auto m = scene.mem();
        m.b(0xa0c90, m.b(0xa0c90) & ~0x20u);   // the native death flag (dropped pickups refuse a dead player)
        scene.firing = false;
        scene.hud.stopFiring();
        if (id == 1) { coop.remote.yaw = scene.yaw & 4095; coop.remote.pitch = 0; }
        coop.capture();
        coop.activate(0);
    }

    // ---- Deathmatch ---------------------------------------------------------------------------------------------
    struct Flight { int x, y, z; unsigned kind; };
    struct Versus
    {
        unsigned limit = 10, seed = 1;
        std::array<unsigned, 8> kills{}, deadTicks{}, deaths{};
        std::array<bool, 8> credited{};
        std::map<unsigned, Flight> flight;   // each round's place before this tick's move
        std::set<unsigned> spent;            // rounds that have hit someone (they expire next tick)
        std::set<unsigned> seen;             // rounds already in flight last tick
        std::map<unsigned, Flight> roundEnd; // each round's place after last tick (updateProjectiles moves every round in one batch before the per-round hooks, so "before" already sees the new place)
        std::map<unsigned, unsigned> struck; // per shotgun/smartgun round, the players it has hit (one bit each): they go on through, but hit each player once
        std::vector<char> usable;            // the arena's floor that can be walked to and back from (prepareArena)
        std::array<std::wstring, 8> feed;    // each player's last kill-feed line, and how long it stays
        std::array<unsigned, 8> feedTicks{};
        std::array<std::array<short, 3>, 8> last{};   // where each player was last tick: moving players show on the tracker
        std::array<unsigned, 8> moving{};   // ticks each player stays on the others' trackers: a second after they last moved or fired
        struct Return { unsigned kind, amount, reserve, x, z, ticks; };
        std::vector<Return> returns;         // pickups taken, coming back where they were
        std::array<bool, 8> flamed{};          // burnt this tick
        unsigned splashes = 0;               // hit effects shown (self-test)
        unsigned cry = 0, lastPool = 0;   // lastPool: which choice the last spawn came from (1 far and hidden, 2 hidden, 3 farthest)
                           // the last death cry's sound slot (self-test)
        bool over = false;
        // For the leaderboard and the Service Record: kills in a row, the best run, quick kills, medals, payback.
        unsigned ticks = 0;
        bool anyKill = false;
        std::array<unsigned, 8> streak{}, best{}, suicides{}, quick{}, lastKillAt{};
        std::array<unsigned, 8> lastKiller{ ~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u };
        std::array<std::array<unsigned, 6>, 8> medals{};
        unsigned winner = 0, winners = 0, cries = 0;   // winners: a bit for each player on the winning side; cries: death cries so far
        int cryX = 0, cryZ = 0;
        std::wstring results;
        unsigned impactShooter = ~0u, impactTick = 0;   // whose round last struck something: a barrel it sets off is theirs
        unsigned headshots = 0;                        // self-test
        std::map<unsigned, unsigned> dropped;          // online: weapons dead players dropped (shared pickup id: ticks left)
        unsigned moved = 0;                            // pickups moved in from outside the map (self-test)
        unsigned spawnPoints = 0;                      // the arena's spawn points (self-test)
        unsigned middle = ~0u;                         // the smartgun's square (self-test, plans)
        unsigned pulseBefore = 0;                      // the taker's pulse rifle rounds as a pickup was checked
        unsigned added = 0;                            // guns the map lacked, added (self-test)
    } vs;
    bool online = false;                     // an online host's match (the guests are players 2-8)
    bool teams = false;                      // Team Deathmatch: red (0) against blue (1), no friendly fire
    std::array<std::wstring, 8> vsNames;     // the players' names ("" a guest), their experience at the start,
    std::array<unsigned, 8> vsExp{};         // whether this PC keeps their Service Record, and their team
    std::array<bool, 8> vsRecord{};
    std::array<unsigned, 8> vsTeam{};
    bool plays(unsigned id) const { return id < 8 && coop.present[id]; }
    bool foes(unsigned a, unsigned b) const { return a != b && (!teams || vsTeam[a] != vsTeam[b]); }
    std::array<unsigned, 8> playing() const { std::array<unsigned, 8> p{}; for (unsigned id = 0; id < 8; ++id) { p[id] = plays(id); } return p; }
    // Back to the co-op lobby, or the session ended: the online match's hooks go.
    void finishOnline()
    {
        if (!online) { return; }
        online = false;
        teams = false;
        mode = Mode::None;
        coop.splitAfterTick = {};
        coop.splitDeathRule = {};
        coop.splitCollected = {};
        coop.levelOverride.clear();
        scene.arenaPatch = nullptr;
        scene.coopVersus = false;
        scene.versusText = {};
        scene.versusContacts = {};
        scene.versusDown = {};
        scene.versusAlly = {};
        scene.menu.splitSession = false;
        vs = {};
    }
    void encodeVersus(trilogy::coop::Writer& w, unsigned viewer)
    {
        const bool on = online && mode == Mode::Versus;
        w.pod(unsigned(on));
        if (!on) { return; }
        viewer = std::min(viewer, 7u);
        std::array<unsigned, 8> down{};
        for (unsigned id = 0; id < 8; ++id) { down[id] = plays(id) && !scene.coopMarines[id].health ? vs.deadTicks[id] : 0u; }
        w.pod(vs.seed); w.pod(scene.menu.versusMap % 10); w.pod(vs.limit); w.pod(unsigned(teams)); w.pod(playing()); w.pod(vsTeam);
        w.pod(vs.kills); w.pod(vs.deaths); w.pod(down); w.pod(vs.moving); w.pod(vs.suicides); w.pod(vs.best); w.pod(vs.medals);
        w.pod(unsigned(vs.over)); w.pod(vs.winners); w.pod(vs.feedTicks[viewer]);
        w.pod(vs.cries); w.pod(vs.cry); w.pod(vs.cryX); w.pod(vs.cryZ);
        w.text(explorer_service::utf8(vs.feed[viewer]));
        w.text(explorer_service::utf8(vs.over ? vs.results : std::wstring()));
    }
    static constexpr unsigned SmartgunFirst = 60 * 30, SmartgunAgain = 120 * 30;   // online: the middle smartgun's minute, and two after each pickup
    static constexpr unsigned TrackerTicks = 30, RespawnTicks = 90, SpawnProtection = 60, Radius = 224, BlastRadius = 1280;
    static constexpr int BodyBelow = 64, BodyAbove = 1150;   // the marine's height above (and a little below) its feet; up is positive
    static unsigned versusDamage(unsigned kind)   // a player's health is 100 (plus armour)
    {
        switch (kind)
        {
        // Each a kill in about 1-1.5 seconds of hits at its own rate (measured: pistol 5 rounds a second, pulse rifle 8,
        // smartgun 12, shotgun 2 - two blasts at close range).
        case 0: return 13;   // pistol
        case 1: return 50;   // shotgun
        case 2: return 10;   // pulse rifle
        case 3: return 3;    // flamethrower, once a tick while in the flame
        case 4: return 9;    // smartgun
        default: return 15;
        }
    }
    static bool explosive(unsigned kind) { return kind == 11 || kind == 12 || kind == 13 || kind == 19; }
    // Online PvP's own weapons (the playtest of 2026-12-17): damage that falls off from "near" to "far", where it stays at
    // "least"; a head hit counts half again. Split-screen, co-op and the campaign keep the original numbers above.
    struct Tuning { double full, closeRange, longRange, least; };
    static Tuning onlineTuning(unsigned kind)
    {
        switch (kind)
        {
        case 0: return { 13, 3072, 8192, 7 };     // pistol: 8 hits close up, falling off with range
        case 1: return { 100, 1024, 6144, 10 };   // shotgun: one round a shot (no pellets); a close hit kills (user, 2026-12-20), weak far
        case 2: return { 20, 4096, 10240, 10 };   // pulse rifle: 20 a round
        case 4: return { 14, 8192, 12288, 10 };   // smartgun: harder hitting, steady to long range
        default: return { double(versusDamage(kind)), 1e9, 1e9, double(versusDamage(kind)) };
        }
    }
    static constexpr int HeadFrom = 900;                     // a hit this far above the feet is in the head
    static constexpr unsigned SmartgunReach = 6144, SmartgunCone = 256, SeismicRadius = 2048, BarrelRadius = 1536;
    unsigned hitDamage(unsigned kind, unsigned shooter, unsigned victim, double hitHeight)
    {
        if (!online) { return versusDamage(kind); }
        const auto t = onlineTuning(kind);
        const auto& a = scene.coopMarines[shooter];
        const auto& b = scene.coopMarines[victim];
        const double d = std::hypot(double(a.position[0] - b.position[0]), double(a.position[2] - b.position[2]));
        double amount = d <= t.closeRange ? t.full : d >= t.longRange ? t.least : t.full + (t.least - t.full) * (d - t.closeRange) / (t.longRange - t.closeRange);
        if (kind != 3 && hitHeight >= HeadFrom) { amount *= 1.5; ++vs.headshots; }
        return unsigned(std::lround(amount));
    }
    unsigned versusRandom() { vs.seed = vs.seed * 1103515245u + 12345u; return (vs.seed >> 8) & 0xffffff; }

    // net: an online host (the co-op lobby's Start, mode 3); the guest is player 2 and gets the match in each snapshot.
    void startVersus(bool net = false)
    {
        const auto path = versusArenaPath(scene.root, scene.menu.versusMap);
        if (path.empty()) { scene.menu.message = scene.menu.versusMap % 10 < VersusBuiltIn ? L"This map needs the PlayStation game's data in GameData\\PS1." : L"This map needs the DOS game's data in GameData\\CD."; return; }
        if (!begin(Mode::Versus, net)) { return; }
        {
            auto expOf = [&](const std::wstring& n) { const auto* r = explorer_service::find(scene.menu.service, n); return r ? r->exp : 0u; };
            teams = net && scene.menu.coopMode == 4;
            vsNames = {}; vsExp = {}; vsRecord = {}; vsTeam = {};
            for (unsigned id = 0; id < 8; ++id)
            {
                if (!plays(id)) { continue; }
                vsNames[id] = id == 0 ? scene.menu.playerNames[0] : net ? coop.remoteNames[id] : scene.menu.playerNames[1];
                vsExp[id] = net && id ? coop.remoteExps[id] : expOf(vsNames[id]);
                vsRecord[id] = !vsNames[id].empty() && (id == 0 || !net);   // online, each guest's own PC keeps their record
                vsTeam[id] = teams ? coop.teams[id] & 1 : 0;   // free-for-all: one side, foes() tells players apart
            }
        }
        coop.splitDeathRule = [this] { return versusDeaths(); };
        coop.levelOverride = path;
        scene.arenaPatch = versusArenaPatch(scene.menu.versusMap);
        scene.coopScore = {};
        scene.menu.coopDifficulty = 1;
        coop.newLevel("pvp", true);
        scene.coopVersus = true;
        scene.versusText = [this](unsigned id) { return versusText(id); };
        scene.versusDown = [this](unsigned id) { return plays(id) && !scene.coopMarines[id].health ? vs.deadTicks[id] : 0u; };
        scene.versusContacts = [this](unsigned viewer, const Vec3s& at, int yaw, std::vector<std::array<double, 2>>& out) {
            if (viewer > 7) { return; }
            for (unsigned other = 0; other < 8; ++other)
            {
                if (!plays(other) || !foes(viewer, other) || !scene.coopMarines[other].health || !vs.moving[other]) { continue; }
                versusContact(at, yaw, scene.coopMarines[other], out);
            }
        };
        scene.versusAlly = [this](unsigned a, unsigned b) { return teams && plays(a) && plays(b) && a != b && vsTeam[a] == vsTeam[b]; };
        {
            auto m = scene.mem();
            m.d(0x2365e0, 0);   // the map's 4 parked network bodies (kind 13) and their tasks
            m.d(0x22ceb8, 0);
            m.w(0xa0c1a, 0);
        }
        static const unsigned limits[] = { 5, 10, 15, 25 }, teamLimits[] = { 10, 25, 40, 50 };
        vs = {};
        vs.limit = (teams ? teamLimits : limits)[scene.menu.versusLimit % 4];
        vs.seed = unsigned(GetTickCount64()) | 1;
        prepareArena();
        arrangePickups();
        afterLevel();
        scene.coopExit = [](bool) { return false; };   // no exit race: the kill limit ends it
        {
            auto original = scene.objects.blast;
            scene.objects.blast = [this, original](unsigned object, unsigned cell) {
                auto m = scene.mem();
                const unsigned grace = m.w(0xa0b30);
                m.w(0xa0b30, 255);   // the original blast hurts only the player being updated: kept off them, all are hurt below
                if (original) { original(object, cell); }
                m.w(0xa0b30, grace);
                versusBarrel(object);
            };
        }
        auto base = scene.enemies->coopProjectile;
        scene.enemies->coopProjectile = [this, base](unsigned p, bool before) {
            if (before) { versusBefore(p); }
            if (base) { base(p, before); }
            if (!before) { versusAfter(p); }
        };
        coop.phase = Phase::Playing;
        scene.mission.briefing = false;
        scene.menu.open = false;
        const unsigned first = versusNode(0, ~0u);
        versusSpawn(0, first);
        for (unsigned id = 1; id < 8; ++id) { if (plays(id)) { versusSpawn(id, id == 1 ? versusNode(1, first) : versusNode(id, ~0u)); } }
        coop.capture();
        scene.arriveTicks = scene.menu.levelFades ? Scene::ArriveFadeTicks : 0;   // the match fades in, as a level does
    }

    // A built-in map (0-4): the campaign level with the DOS network map's tables. Its doors open for anyone who comes up
    // to them (versusDoors) rather than by the campaign's switches; Tunnels' door 0, which the network map leaves out,
    // stays open. The floor players can walk to and come back from (a climb of 256 a square, or a ramp: running climbs
    // those) is worked out from the spawn points, so a lift that wants power leaves nothing stranded up there.
    bool doorCell(unsigned address) const   // one of a door's own squares (the outside of a map is flagged shut too)
    {
        for (const auto& d : scene.doors.entries) { if (std::find(d.cells.begin(), d.cells.end(), address) != d.cells.end()) { return true; } }
        return false;
    }
    void prepareArena()
    {
        auto m = scene.mem();
        const unsigned width = m.w(0xa0c30), height = m.w(0xa0c32), grid = m.d(0xa0c40);
        if (!width || !height || !scene.arenaPatch) { return; }
        const bool tunnels = std::string(scene.arenaPatch->code) == "311";
        for (unsigned i = 0; i < scene.doors.entries.size(); ++i)
        {
            auto& d = scene.doors.entries[i];
            d.scripted = true;
            if (tunnels && d.gx == 103 && d.gz == 23)
            {
                d.target = true; d.remaining = ~0u;
                d.state = ExplorerDoor::Waiting; d.step = d.raised = d.steps; d.amount = d.previous = 1;
                for (auto c : d.cells) { m.b(c + 7, m.b(c + 7) & 127); m.b(c + 13, d.ceiling / 32); }
            }
        }
        const unsigned cells = width * height;
        auto at = [&](unsigned c) { return grid + c * 16; };
        auto open = [&](unsigned c) { const unsigned attr = m.b(at(c) + 10); return !(attr >= 20 && attr < 45) && m.b(at(c) + 13) > m.b(at(c) + 11); };
        auto ramp = [&](unsigned c) { const unsigned attr = m.b(at(c) + 10); return attr >= 0x35 && attr <= 0x38; };
        auto step = [&](unsigned from, unsigned to) { return int(m.b(at(to) + 11)) - int(m.b(at(from) + 11)) <= 8 || ramp(from) || ramp(to); };
        auto flood = [&](const std::vector<unsigned>& starts, bool backwards) {
            std::vector<char> seen(cells, 0);
            std::vector<unsigned> stack;
            for (unsigned s0 : starts) { if (!seen[s0]) { seen[s0] = 1; stack.push_back(s0); } }
            while (!stack.empty())
            {
                const unsigned c = stack.back(), x = c % width, z = c / width;
                stack.pop_back();
                const unsigned next[4][2] = { { x + 1, z }, { x - 1, z }, { x, z + 1 }, { x, z - 1 } };
                for (auto [nx, nz] : next)
                {
                    if (nx >= width || nz >= height) { continue; }
                    const unsigned n = nz * width + nx;
                    const bool doorway = doorCell(at(n));   // a shut door: anyone can open these
                    if (seen[n] || (!open(n) && !doorway) || !(backwards ? step(n, c) : step(c, n))) { continue; }
                    seen[n] = 1;
                    stack.push_back(n);
                }
            }
            return seen;
        };
        std::vector<unsigned> spawns;
        const unsigned nodes = m.d(0xa0c50);
        for (unsigned i = 0; i < std::min<unsigned>(m.w(0xa0c18), 64); ++i)
        {
            const unsigned c = m.b(nodes + i * 8 + 1) * width + m.b(nodes + i * 8);
            if (c < cells && open(c)) { spawns.push_back(c); }
        }
        if (spawns.empty()) { return; }
        const auto there = flood(spawns, false), back = flood(spawns, true);
        vs.usable.assign(cells, 0);
        for (unsigned c = 0; c < cells; ++c) { vs.usable[c] = there[c] && back[c]; }
        vs.spawnPoints = unsigned(spawns.size());
    }
    // Arena doors open when anyone alive comes within three squares, and stay a second and a half after (the door
    // runtime then waits for the doorway to clear).
    void versusDoors()
    {
        if (!scene.arenaPatch) { return; }
        for (auto& d : scene.doors.entries)
        {
            if (d.remaining == ~0u) { continue; }
            for (unsigned id = 0; id < 8; ++id)
            {
                const auto& p = scene.coopMarines[id];
                if (!plays(id) || !p.health || std::abs(p.position[0] - d.x) > 1536 || std::abs(p.position[2] - d.z) > 1536) { continue; }
                d.target = true;
                d.remaining = 45;
                break;
            }
        }
    }

    // A path node to spawn on: one of the first 64 (the DOS respawn pool), on open floor, chosen at random from those at
    // least 8 cells from the other player and out of their sight; failing that, out of sight at any distance; failing that,
    // the farthest.
    unsigned versusNode(unsigned id, unsigned avoid)
    {
        auto m = scene.mem();
        const unsigned nodes = m.d(0xa0c50), count = std::min<unsigned>(m.w(0xa0c18), 64), width = m.w(0xa0c30), height = m.w(0xa0c32);
        std::vector<unsigned> opponents;
        for (unsigned o = 0; o < 8; ++o) { if (plays(o) && foes(id, o) && scene.coopMarines[o].health) { opponents.push_back(o); } }
        const bool opponent = avoid == ~0u && !opponents.empty();
        std::vector<unsigned> best, hidden;
        unsigned farthest = 0;
        std::int64_t farthestDistance = -1;
        for (unsigned i = 0; i < count; ++i)
        {
            const unsigned x = m.b(nodes + i * 8), z = m.b(nodes + i * 8 + 1);
            if (x >= width || z >= height || i == avoid) { continue; }
            const unsigned attr = m.b(m.d(0xa0c40) + (z * width + x) * 16 + 10);
            if (attr >= 20 && attr < 45) { continue; }
            const int px = int(x) * 512 + 256 - scene.player.originX, pz = int(z) * 512 + 256 - scene.player.originZ;
            std::int64_t d = INT64_MAX / 4;
            bool seen = false;
            if (avoid != ~0u)
            {
                const unsigned ax = m.b(nodes + avoid * 8), az = m.b(nodes + avoid * 8 + 1);
                d = ((std::int64_t(x) - ax) * (std::int64_t(x) - ax) + (std::int64_t(z) - az) * (std::int64_t(z) - az)) * 512 * 512;
                seen = versusSees(int(ax) * 512 + 256 - scene.player.originX, int(az) * 512 + 256 - scene.player.originZ, px, pz);
            }
            else if (opponent)
            {
                for (unsigned o : opponents)   // the nearest of them, and any of them seeing it
                {
                    const auto& other = scene.coopMarines[o];
                    const std::int64_t dx = px - other.position[0], dz = pz - other.position[2];
                    d = std::min(d, dx * dx + dz * dz);
                    seen = seen || versusSees(other.position[0], other.position[2], px, pz);
                }
            }
            if (!seen) { hidden.push_back(i); if (d >= 4096ll * 4096) { best.push_back(i); } }
            if (d > farthestDistance) { farthestDistance = d; farthest = i; }
        }
        vs.lastPool = best.empty() ? hidden.empty() ? 3 : 2 : 1;
        if (!best.empty()) { return best[versusRandom() % best.size()]; }
        if (!hidden.empty()) { return hidden[versusRandom() % hidden.size()]; }
        return farthest;
    }
    // Could someone standing at (x, z) see (tx, tz)? Walls, shut doors and anything with no headroom block the view (as
    // ExplorerLogic::lineOfSight, the original's test for a switch shot from afar).
    bool versusSees(int x, int z, int tx, int tz) const
    {
        auto m = scene.mem();
        const int ox = m.w(0xa0c34), oz = m.w(0xa0c36), width = m.w(0xa0c30), height = m.w(0xa0c32);
        const unsigned steps = unsigned(std::hypot(double(tx - x), double(tz - z)) / 96) + 1;
        for (unsigned i = 1; i < steps; ++i)
        {
            const int cx = (x + (tx - x) * int(i) / int(steps) + ox) >> 9, cz = (z + (tz - z) * int(i) / int(steps) + oz) >> 9;
            if (cx < 0 || cz < 0 || cx >= width || cz >= height) { return false; }
            const unsigned c = m.d(0xa0c40) + unsigned(cz * width + cx) * 16;
            const unsigned attr = m.b(c + 10);
            if ((attr >= 20 && attr < 45) || (m.b(c + 7) & 128) || m.b(c + 13) <= m.b(c + 11)) { return false; }
        }
        return true;
    }

    void versusSpawn(unsigned id, unsigned node)
    {
        coop.activate(id);
        auto m = scene.mem();
        const unsigned nodes = m.d(0xa0c50);
        const unsigned x = m.b(nodes + node * 8) * 512u + 256, z = m.b(nodes + node * 8 + 1) * 512u + 256;
        scene.inventory(coop.slots[id].entry, coop.slots[id].entryWeapon);
        scene.player.position = { short(int(x) - scene.player.originX), short(floorHeight(scene.grid, x, z)), short(int(z) - scene.player.originZ) };
        scene.previousPosition = scene.player.position;
        scene.player.currentCell = scene.grid.index(x, z);
        m.d(0xa0ab0, m.d(0xa0c40) + scene.player.currentCell * 16);   // the square they now stand on (marked as the step ends)
        m.b(m.d(0xa0ab0) + 12, 255);
        scene.acceleration.speed = 0;
        for (unsigned a = 0; a < 3; ++a) { m.w(0xa0a48 + a * 2, scene.player.position[a]); }
        scene.player.health = 100;
        m.w(0xa0ab8, 100);
        m.w(0xa0aba, 0);
        m.w(0xa0b30, 0);
        m.w(0xa0ae4, SpawnProtection);
        m.b(0xa0ab5, m.b(0xa0ab5) & 254);
        m.b(0xa0c90, m.b(0xa0c90) & ~0x20u);
        scene.enemies->attachmentState({});
        scene.firing = false;
        scene.hud.stopFiring();
        // Facing the middle of the map.
        const double dx = double(m.w(0xa0c30)) * 256 - x, dz = double(m.w(0xa0c32)) * 256 - z;
        scene.yaw = int(std::lround(std::atan2(-dx, dz) * 4096.0 / (2 * Pi))) & 4095;
        scene.pitch = 0;
        if (id) { coop.remotes[id].yaw = scene.yaw; coop.remotes[id].pitch = 0; coop.remotes[id].weapon = scene.hud.selected(); }
        vs.deadTicks[id] = 0;
        vs.credited[id] = false;
        coop.capture();
        coop.activate(0);
    }

    void versusBefore(unsigned p)
    {
        auto m = scene.mem();
        if (vs.spent.count(p))
        {
            if (m.b(p + 0x1c) <= 1) { vs.seen.erase(p); return; }   // the round that hit, going this tick
            vs.spent.erase(p);                    // its slot, reused by a new round
        }
        const unsigned pos = m.d(p);
        Flight now{ m.s(pos), m.s(pos + 2), m.s(pos + 4), m.b(p + 0x1e) };
        if (const auto owner = coop.owners.find(p); owner != coop.owners.end() && owner->second < 8 && vs.seen.insert(p).second)
        {
            vs.struck.erase(p); vs.roundEnd.erase(p);   // a new round in this slot
            const unsigned shooter = owner->second;
            vs.moving[shooter] = TrackerTicks;
            if (now.kind != 3 && !explosive(now.kind))
            {
                // A round appears a little ahead of the gun: its first stretch starts at the shooter, so a target (or a
                // barrel) right in front of them is not skipped.
                now.x = scene.coopMarines[shooter].position[0];
                now.z = scene.coopMarines[shooter].position[2];
                if (online && now.kind == 4) { smartgunTrack(p, shooter); }
            }
        }
        else if (const auto was = vs.roundEnd.find(p); was != vs.roundEnd.end() && was->second.kind == now.kind)
        {
            now.x = was->second.x; now.y = was->second.y; now.z = was->second.z;   // this tick's path starts where the last one ended: no gaps between ticks
        }
        vs.flight[p] = now;
    }
    // Online PvP: a smartgun round turns, as it leaves the gun, onto the nearest opponent within 22 degrees of where it
    // flies and 12 cells away (the original smartgun only ever tracked enemies).
    void smartgunTrack(unsigned p, unsigned shooter)
    {
        auto m = scene.mem();
        const unsigned pos = m.d(p), vel = m.d(p + 4);
        const double vx = m.s(vel), vy = m.s(vel + 2), vz = m.s(vel + 4), speed = std::sqrt(vx * vx + vy * vy + vz * vz);
        if (speed < 1) { return; }
        const double heading = std::atan2(vx, vz);
        unsigned best = ~0u;
        double bestDistance = SmartgunReach;
        for (unsigned o = 0; o < 8; ++o)
        {
            if (!plays(o) || !foes(shooter, o) || !scene.coopMarines[o].health) { continue; }
            const auto& who = scene.coopMarines[o];
            const auto& gun = scene.coopMarines[shooter];   // measured from the shooter: the round leaves a little to one side
            const double dx = who.position[0] - gun.position[0], dz = who.position[2] - gun.position[2], d = std::hypot(dx, dz);
            double off = std::remainder(std::atan2(dx, dz) - heading, 2 * Pi);
            if (d < bestDistance && std::abs(off) <= SmartgunCone * 2 * Pi / 4096) { bestDistance = d; best = o; }
        }
        if (best == ~0u) { return; }
        const auto& who = scene.coopMarines[best];
        const double dx = who.position[0] - m.s(pos), dy = who.position[1] + 600 - m.s(pos + 2), dz = who.position[2] - m.s(pos + 4);
        const double length = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (length < 1) { return; }
        m.w(vel, short(std::lround(dx / length * speed)));
        m.w(vel + 2, short(std::lround(dy / length * speed)));
        m.w(vel + 4, short(std::lround(dz / length * speed)));
    }
    // After a round's move this tick: did its path pass through the other player?
    void versusAfter(unsigned p)
    {
        const auto it = vs.flight.find(p);
        if (it == vs.flight.end()) { return; }
        const Flight from = it->second;
        vs.flight.erase(it);
        const auto owner = coop.owners.find(p);
        if (owner == coop.owners.end()) { return; }
        const unsigned shooter = owner->second;
        auto m = scene.mem();
        const auto live = coop.projectiles();
        const bool alive = std::find(live.begin(), live.end(), p) != live.end();
        Flight to = from;
        if (alive) { const unsigned pos = m.d(p); to = { m.s(pos), m.s(pos + 2), m.s(pos + 4), from.kind }; }
        // Whom it passed through first, of the shooter's opponents.
        unsigned victim = ~0u;
        double nearest = 2;
        for (unsigned o = 0; o < 8; ++o)
        {
            if (!plays(o) || !foes(shooter, o)) { continue; }
            if (const auto hit = vs.struck.find(p); hit != vs.struck.end() && (hit->second >> o & 1)) { continue; }   // (moving 256 a tick through a 448-wide player it was in them 2-3 ticks: 70, 140 or 210 at random)
            const double t = versusThrough(from, to, o);
            if (t >= 0 && t < nearest) { nearest = t; victim = o; }
        }
        if (!alive) { vs.impactShooter = shooter; vs.impactTick = vs.ticks; vs.seen.erase(p); vs.struck.erase(p); vs.roundEnd.erase(p); }
        else { vs.roundEnd[p] = to; }
        if (explosive(from.kind))
        {
            if (!alive) { versusBlast(shooter, from); }
            else if (victim != ~0u) { m.b(p + 0x1c, 1); }   // a direct hit: it goes off next tick
            return;
        }
        if (victim == ~0u) { return; }
        if (from.kind == 3)
        {
            if (vs.flamed[victim]) { return; }   // a flame's many bits burn once a tick
            vs.flamed[victim] = true;
        }
        if (from.kind == 1 || from.kind == 4) { vs.struck[p] |= 1u << victim; }
        const double hitHeight = from.y + (to.y - from.y) * nearest - scene.coopMarines[victim].position[1];
        versusHit(shooter, victim, hitDamage(from.kind, shooter, victim, hitHeight));
        if (alive && from.kind != 3) { scene.enemies->hitParticles(p, 8); ++vs.splashes; }   // the human blood a round knocks out of a soldier (0x2a6e0, type 8)
        if (alive && from.kind != 1 && from.kind != 4 && from.kind != 3) { m.b(p + 0x1c, 1); vs.spent.insert(p); }
    }
    // How far along its move (0-1) a round passed through the victim, or -1 if it missed them.
    double versusThrough(const Flight& a, const Flight& b, unsigned victim) const
    {
        const auto& who = scene.coopMarines[victim];
        if (!who.health) { return -1; }
        const double vx = who.position[0], vy = who.position[1], vz = who.position[2];
        const double ex = b.x - a.x, ey = b.y - a.y, ez = b.z - a.z, length = ex * ex + ez * ez;
        double t = length > 0 ? ((vx - a.x) * ex + (vz - a.z) * ez) / length : 0;
        t = std::clamp(t, 0.0, 1.0);
        const double px = a.x + ex * t - vx, py = a.y + ey * t, pz = a.z + ez * t - vz;
        return px * px + pz * pz < double(Radius) * Radius && py >= vy - BodyBelow && py <= vy + BodyAbove ? t : -1;
    }
    void versusBlast(unsigned shooter, const Flight& at)
    {
        for (unsigned victim = 0; victim < 8; ++victim)   // every opponent in reach
        {
            if (!plays(victim) || !foes(shooter, victim)) { continue; }
            const auto& who = scene.coopMarines[victim];
            if (!who.health) { continue; }
            const double dx = at.x - who.position[0], dy = at.y - (who.position[1] + 512), dz = at.z - who.position[2];
            const double d = std::sqrt(dx * dx + dy * dy + dz * dz), reach = online && at.kind == 19 ? SeismicRadius : BlastRadius;
            if (d < reach) { versusHit(shooter, victim, unsigned(std::lround(25 + 75 * (1 - d / reach)))); }
        }
    }
    // A barrel going off: everyone near it is hurt (the original only hurt whichever player was being updated), and a
    // kill is the player's whose round set it off in the last three seconds.
    void versusBarrel(unsigned object)
    {
        auto m = scene.mem();
        const double x = m.s(object), y = m.s(object + 2), z = m.s(object + 4);
        const unsigned shooter = vs.impactShooter != ~0u && vs.ticks - vs.impactTick <= 90 ? vs.impactShooter : ~0u;
        for (unsigned victim = 0; victim < 8; ++victim)
        {
            if (!plays(victim) || !scene.coopMarines[victim].health) { continue; }
            if (shooter != ~0u && shooter != victim && !foes(shooter, victim)) { continue; }
            const auto& who = scene.coopMarines[victim];
            const double dx = x - who.position[0], dy = y - (who.position[1] + 512), dz = z - who.position[2];
            const double d = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (d < BarrelRadius) { versusHit(shooter == victim ? ~0u : shooter, victim, unsigned(std::lround(25 + 75 * (1 - d / BarrelRadius)))); }
        }
    }
    void versusHit(unsigned shooter, unsigned victim, unsigned amount)
    {
        const unsigned back = coop.selected;
        coop.activate(victim);
        auto m = scene.mem();
        bool dead = false;
        if (m.s(0xa0ab8) > 0 && !m.w(0xa0ae4))
        {
            m.w(0xa0b30, 0);   // every round counts: no grace period between hits, just a short red flash
            if (const unsigned armour = m.w(0xa0aba); online && armour && amount > armour)
            {
                scene.enemies->hurtPlayer(armour);   // online: armour soaks what it can, the rest reaches health
                m.w(0xa0b30, 0);
                amount -= armour;
            }
            scene.enemies->hurtPlayer(amount);
            m.w(0xa0b30, 6);
            scene.player.health = m.w(0xa0ab8);
            coop.capture();
            dead = m.s(0xa0ab8) <= 0;
            if (dead && shooter < 8) { versusKill(shooter, victim); }
        }
        coop.activate(back);
        if (dead) { dropWeapon(victim); }
    }
    void versusNotice(unsigned id, const std::wstring& text)
    {
        vs.feed[id] = text;
        vs.feedTicks[id] = 150;
    }
    // Under the minimap, in place of co-op's team score: the score, and the kill feed while it lasts.
    std::wstring versusText(unsigned id) const
    {
        id = std::min(id, 7u);
        std::wstring text = versusLine(versusScore(vs.kills, playing(), vsTeam, teams, id), teams, vs.limit);
        if (vs.feedTicks[id]) { text += L"\n" + vs.feed[id]; }
        return text;
    }
    std::wstring versusName(unsigned id) const { return vsNames[id].empty() ? L"Player " + std::to_wstring(id + 1) : vsNames[id]; }
    // A kill, and the medals it earns: double and triple (each within 4 seconds of the last), five and ten in a row
    // without dying, the match's first kill, and payback on whoever last killed you.
    void versusKill(unsigned shooter, unsigned victim)
    {
        vs.credited[victim] = true;
        if (vs.over) { return; }
        ++vs.kills[shooter];
        std::wstring medal;
        auto award = [&](unsigned m) { ++vs.medals[shooter][m]; medal = explorer_service::MedalNames[m]; };
        vs.quick[shooter] = vs.lastKillAt[shooter] && vs.ticks + 1 - vs.lastKillAt[shooter] <= 120 ? vs.quick[shooter] + 1 : 1;
        vs.lastKillAt[shooter] = vs.ticks + 1;
        if (!vs.anyKill) { vs.anyKill = true; award(4); }
        if (vs.lastKiller[shooter] == victim) { award(5); vs.lastKiller[shooter] = ~0u; }
        ++vs.streak[shooter];
        vs.best[shooter] = std::max(vs.best[shooter], vs.streak[shooter]);
        if (vs.streak[shooter] == 5) { award(2); }
        if (vs.streak[shooter] == 10) { award(3); }
        if (vs.quick[shooter] == 2) { award(0); }
        if (vs.quick[shooter] >= 3) { award(1); }
        vs.streak[victim] = 0;
        vs.lastKiller[victim] = shooter;
        versusNotice(shooter, L"You killed " + versusName(victim) + (medal.empty() ? L"" : L" - " + medal + L"!"));
        versusNotice(victim, L"Killed by " + versusName(shooter));
    }
    // Who comes back, and when (the host step's death rule): 3 seconds down, then a spawn away from the other player. A
    // death nobody caused (your own grenade, a fall) costs a kill.
    Action versusDeaths()
    {
        for (unsigned id = 0; id < 8; ++id)
        {
            if (!plays(id) || scene.coopMarines[id].health) { continue; }
            if (vs.deadTicks[id]++ == 0)
            {
                ++vs.deaths[id];
                versusCry(id);
                if (!vs.credited[id] && !vs.over)
                {
                    if (vs.kills[id]) { --vs.kills[id]; }
                    ++vs.suicides[id];
                    vs.streak[id] = 0;
                    versusNotice(id, L"You killed yourself");
                }
            }
            if (vs.deadTicks[id] >= RespawnTicks && !vs.over) { versusSpawn(id, versusNode(id, ~0u)); }
        }
        return Action::None;
    }
    // The cry a handler gives as it falls (its death animation's sound command, opcode 1), where the player went down.
    unsigned versusCry(unsigned id)
    {
        auto m = scene.mem();
        const auto& who = scene.coopMarines[id];
        const unsigned e = 0x31e200;   // the body the scene draws for the other player, set up as it does
        for (unsigned i = 0; i < 208; ++i) { m.b(e + i, 0); }
        m.w(e, who.position[0]);
        m.w(e + 2, who.position[1] + 32);
        m.w(e + 4, who.position[2]);
        scene.dressMarine(m, e, id);   // their own character's fall, and its cry
        startEntityAnimation(m, e, scene.fallAnimation(id));
        unsigned slot = 0;
        for (unsigned i = 0; i < 240 && !slot; ++i)
        {
            if (m.b(e + 0xb6) & 16) { slot = m.w(e + 0xb8); break; }
            if (m.b(e + 0xb6) & 6) { break; }
            advanceAnimation(m, e + 128);
        }
        vs.cry = slot;
        ++vs.cries;
        vs.cryX = who.position[0];
        vs.cryZ = who.position[2];
        if (slot) { scene.audio->playAt(slot, float(who.position[0]), float(who.position[2])); }
        return slot;
    }
    // A pickup put down for every player; its shared id.
    unsigned dropEverywhere(unsigned kind, unsigned amount, unsigned reserve, unsigned x, unsigned z)
    {
        std::set<unsigned> before;
        for (auto [address, ident] : coop.slots[0].pickupIds) { before.insert(ident); }
        coop.eachPickup([&] { scene.pickups.dropSurvivalPickup(kind, amount, reserve, x, z); });
        for (auto [address, ident] : coop.slots[0].pickupIds) { if (!before.count(ident)) { return ident; } }
        return 0;
    }
    void removeEverywhere(unsigned shared)
    {
        const unsigned back = coop.selected;
        for (unsigned id = 0; id < 8; ++id)
        {
            if (!plays(id)) { continue; }
            auto& ids = coop.slots[id].pickupIds;
            const auto it = std::find_if(ids.begin(), ids.end(), [&](const auto& e) { return e.second == shared; });
            if (it == ids.end()) { continue; }
            const unsigned copy = it->first;
            ids.erase(it);
            coop.activate(id);
            auto m = scene.mem();
            const auto list = scene.pickups.active();
            if (std::find(list.begin(), list.end(), copy) != list.end())
            {
                const auto following = m.d(copy + 0x28), previous = m.d(copy + 0x2c);
                if (following) { m.d(following + 0x2c, previous); }
                if (previous) { m.d(previous + 0x28, following); }
                else { m.d(0x236c44, following); }
                m.d(copy + 0x2c, 0);
                m.d(copy + 0x28, 0);
                releaseDroppedPickup(m, copy);
            }
            coop.capture();
        }
        coop.activate(back);
    }
    // Online: a player who dies drops the gun in their hands (not the pistol) with what was left in it, for 30 seconds.
    void dropWeapon(unsigned victim)
    {
        if (!online) { return; }
        static constexpr unsigned kinds[] = { 0, 1, 2, 4, 3 }, ammunition[] = { 0xa0abe, 0xa0ac2, 0xa0ac4, 0xa0acc, 0xa0aca };
        const unsigned back = coop.selected;
        coop.activate(victim);
        auto m = scene.mem();
        const unsigned weapon = scene.hud.selected(), cell = scene.player.currentCell, width = m.w(0xa0c30);
        const unsigned amount = weapon < 5 ? std::min<unsigned>(m.w(ammunition[weapon]), 255) : 0;
        coop.activate(back);
        if (weapon == 0 || weapon >= 5 || !amount || !width) { return; }
        if (const unsigned shared = dropEverywhere(kinds[weapon], amount, 0, cell % width, cell / width)) { vs.dropped[shared] = 900; }
    }
    // The network maps' pickups, put right at the start of a match. Many of the maps list pickups on cells outside the
    // level that no one can reach: each is moved onto open floor inside it, as far as can be from the others. Online
    // also has its own weapons (playtest 2026-12-17): one smartgun, in the middle, and no smartgun rounds lying about
    // (they become flamethrower fuel); a pulse rifle and smartgun come with less in them.
    // Online: no ammunition for a gun the player has not got, and the pulse rifle carries at most 200 rounds (the
    // playtest of 2026-12-17). Asked of the player being updated.
    static constexpr unsigned PulseMost = 200;
    bool refused(unsigned kind)
    {
        if (!online || !scene.coopVersus) { return false; }
        auto m = scene.mem();
        if (kind == 2 || kind == 11) { vs.pulseBefore = m.w(0xa0ac4) + m.w(0xa0ac6) * 100u; }   // checked just before a pickup is taken
        unsigned gun = 0;
        switch (kind)
        {
        case 9: case 27: gun = 4; break;
        case 10: case 26: gun = 8; break;
        case 11: case 12: gun = 16; break;
        case 13: gun = 32; break;
        case 14: gun = 64; break;
        default: break;
        }
        if (gun && !(m.b(0xa0ab4) & gun)) { return true; }
        const bool pulseFull = m.w(0xa0ac4) + m.w(0xa0ac6) * 100u >= PulseMost;
        return pulseFull && (kind == 11 || (kind == 2 && (m.b(0xa0ab4) & 16)));
    }
    // After the player being updated took `kind`: the pulse rifle's 200, and fuel counted twice (the original gives a
    // flat 100 whatever the pickup holds).
    // Online, pulse rifle ammunition is all loose rounds (33-round magazines don't fit the original's 100-round clips):
    // what the player had before the pickup, plus its rounds, up to 200.
    void tookOnline(unsigned kind, unsigned amount = 0)
    {
        if (!online) { return; }
        auto m = scene.mem();
        if (kind == 13) { m.w(0xa0aca, std::min<unsigned>(m.w(0xa0aca) + 100, 500)); }
        if (kind == 2 || kind == 11) { m.w(0xa0ac4, std::min<unsigned>(vs.pulseBefore + amount, PulseMost)); m.w(0xa0ac6, 0); }
        const unsigned rounds = std::min<unsigned>(m.w(0xa0ac4), PulseMost);
        m.w(0xa0ac4, rounds);
        m.w(0xa0ac6, std::min<unsigned>(m.w(0xa0ac6), (PulseMost - rounds) / 100));
        scene.hud.syncAmmo();
    }
    void arrangePickups()
    {
        auto m = scene.mem();
        const unsigned width = m.w(0xa0c30), height = m.w(0xa0c32), grid = m.d(0xa0c40);
        if (!width || !height) { return; }
        auto open = [&](unsigned x, unsigned z) {
            if (x >= width || z >= height) { return false; }
            const unsigned c = grid + (z * width + x) * 16, attr = m.b(c + 10);
            return !(attr >= 20 && attr < 45) && m.b(c + 13) > m.b(c + 11);   // as the plans printed 2026-12-18 were made
        };
        std::vector<char> reach(size_t(width) * height, 0);
        std::vector<unsigned> stack, spawns;
        const unsigned nodes = m.d(0xa0c50);
        for (unsigned i = 0; i < std::min<unsigned>(m.w(0xa0c18), 64); ++i)
        {
            const unsigned x = m.b(nodes + i * 8), z = m.b(nodes + i * 8 + 1);
            if (open(x, z)) { spawns.push_back(z * width + x); if (!reach[z * width + x]) { reach[z * width + x] = 1; stack.push_back(z * width + x); } }
        }
        while (!stack.empty())
        {
            const unsigned c = stack.back(), x = c % width, z = c / width;
            stack.pop_back();
            const unsigned next[4][2] = { { x + 1, z }, { x - 1, z }, { x, z + 1 }, { x, z - 1 } };
            for (auto [nx, nz] : next) { if (open(nx, nz) && !reach[nz * width + nx]) { reach[nz * width + nx] = 1; stack.push_back(nz * width + nx); } }
        }
        std::vector<unsigned> roomy;   // reachable, with open floor all round, and not on a spawn point
        double cx = 0, cz = 0, total = 0;
        for (unsigned c = 0; c < width * height; ++c)
        {
            if (!reach[c]) { continue; }
            const unsigned x = c % width, z = c / width;
            cx += x; cz += z; ++total;
            if (x < 1 || z < 1 || x + 1 >= width || z + 1 >= height) { continue; }
            if (!reach[c - 1] || !reach[c + 1] || !reach[c - width] || !reach[c + width]) { continue; }
            if (std::any_of(spawns.begin(), spawns.end(), [&](unsigned sp) { return std::abs(int(sp % width) - int(x)) + std::abs(int(sp / width) - int(z)) < 2; })) { continue; }
            roomy.push_back(c);
        }
        if (roomy.empty() || !total) { return; }
        struct Plan { unsigned address, kind, amount, reserve, cell; bool remove; };
        std::vector<Plan> plans;
        std::vector<unsigned> taken;   // cells with a pickup on them
        unsigned fuel = 0, clips = 0;
        for (auto q : scene.pickups.active())
        {
            const unsigned cell = (m.d(q + 0x1c) - grid) / 16, kind = m.b(q + 0x20);
            plans.push_back({ q, kind, m.b(q + 0x21), m.b(q + 0x22), cell, false });
            if (kind == 13) { fuel = std::max<unsigned>(fuel, m.b(q + 0x21)); }
        }
        if (!fuel) { fuel = 50; }
        for (auto& plan : plans)
        {
            if (plan.kind == 7 || plan.kind == 15) { plan.remove = true; continue; }   // batteries and ID tags: every door is open
            if (online && plan.kind == 4) { plan.remove = true; continue; }
            if (online && plan.kind == 14) { plan.kind = 13; plan.amount = fuel; }        // smartgun rounds: fuel instead
            else if (online && plan.kind == 13) { plan.amount = std::min(plan.amount * 2, 250u); }   // and twice the fuel
            if (online)   // online ammunition (the user, 2026-12-18): pulse rifle 99, its magazines 33, shotgun and its shells 8
            {
                if (plan.kind == 2) { plan.amount = 99; plan.reserve = 0; }
                if (plan.kind == 11) { plan.amount = 33; plan.reserve = 0; }
                if (plan.kind == 1 || plan.kind == 10 || plan.kind == 26) { plan.amount = 8; plan.reserve = 0; }
            }
            if (online && plan.kind == 11 && clips++ % 3) { plan.remove = true; continue; }   // few spare pulse rifle clips: one in three stays
            if (plan.cell < reach.size() && reach[plan.cell]) { taken.push_back(plan.cell); }
        }
        auto farthest = [&] {
            unsigned best = roomy[0];
            long long bestScore = -1;
            for (unsigned c : roomy)
            {
                long long nearest = 1ll << 40;
                for (unsigned t : taken) { const long long dx = int(t % width) - int(c % width), dz = int(t / width) - int(c / width); nearest = std::min(nearest, dx * dx + dz * dz); }
                if (nearest > bestScore) { bestScore = nearest; best = c; }
            }
            return best;
        };
        for (auto& plan : plans)
        {
            if (plan.remove || (plan.cell < reach.size() && reach[plan.cell])) { continue; }
            plan.cell = farthest();
            taken.push_back(plan.cell);
            ++vs.moved;
        }
        unsigned middle = ~0u;
        if (online)   // the power weapon's square: the open floor nearest the middle of all the floor that can be reached
        {
            cx /= total; cz /= total;
            double best = 1e18;
            for (unsigned c : roomy)
            {
                const double dx = double(c % width) - cx, dz = double(c / width) - cz;
                if (dx * dx + dz * dz < best && std::find(taken.begin(), taken.end(), c) == taken.end()) { best = dx * dx + dz * dz; middle = c; }
            }
        }
        const unsigned back = coop.selected;
        for (unsigned id = 0; id < 8; ++id)
        {
            if (!plays(id)) { continue; }
            coop.activate(id);
            auto w = scene.mem();
            for (const auto& plan : plans)
            {
                const unsigned q = plan.address;
                if (plan.remove)
                {
                    const auto following = w.d(q + 0x28), previous = w.d(q + 0x2c);
                    if (following) { w.d(following + 0x2c, previous); }
                    if (previous) { w.d(previous + 0x28, following); }
                    else { w.d(0x236c44, following); }
                    w.d(q + 0x2c, 0);
                    w.d(q + 0x28, 0);
                    releaseDroppedPickup(w, q);
                    coop.slots[id].pickupIds.erase(q);
                    continue;
                }
                const unsigned x = plan.cell % width, z = plan.cell / width, cell = grid + plan.cell * 16;
                if (!scene.pickups.refuse) { scene.pickups.refuse = [this](unsigned kind) { return refused(kind); }; }
                w.w(q, short(x * 512 + 256 - w.w(0xa0c34)));
                w.w(q + 4, short(z * 512 + 256 - w.w(0xa0c36)));
                w.w(q + 2, short(w.b(cell + 11) * 32 + w.w(0x9cda4 + plan.kind * 2)));
                w.d(q + 0x1c, cell);
                w.b(q + 0x20, plan.kind);
                w.b(q + 0x21, plan.amount);
                w.b(q + 0x22, plan.reserve);
                w.d(q + 0x18, w.d(0x236bc4 + plan.kind * 4));
            }
            coop.capture();
        }
        coop.activate(back);
        if (online)   // every gun on every map (the user, 2026-12-18): any the map lacks is added, as far as can be from the rest
        {
            std::vector<unsigned> added;
            if (middle != ~0u) { taken.push_back(middle); }
            static constexpr unsigned amounts[4][2] = { { 15, 1 }, { 8, 0 }, { 99, 0 }, { 100, 0 } };   // pistol, shotgun, pulse rifle, flamethrower
            for (unsigned gun = 0; gun < 4; ++gun)
            {
                if (std::any_of(plans.begin(), plans.end(), [&](const Plan& plan) { return !plan.remove && plan.kind == gun; })) { continue; }
                const unsigned at = farthest();
                taken.push_back(at);
                dropEverywhere(gun, amounts[gun][0], amounts[gun][1], at % width, at / width);
                ++vs.added;
            }
        }
        if (middle != ~0u)   // the power weapon: in a minute, then two minutes after each pickup (the user, 2026-12-18)
        {
            vs.returns.push_back({ 4, 99, 0, middle % width, middle / width, SmartgunFirst });   // 99 rounds
            vs.middle = middle;
        }
    }
    void versusTick()
    {
        ++vs.ticks;
        versusDoors();
        for (auto& t : vs.feedTicks) { if (t) { --t; } }
        vs.flamed = {};
        for (auto it = vs.dropped.begin(); it != vs.dropped.end();)
        {
            if (--it->second) { ++it; continue; }
            const unsigned shared = it->first;
            it = vs.dropped.erase(it);
            removeEverywhere(shared);
        }
        for (auto it = vs.returns.begin(); it != vs.returns.end();)
        {
            if (--it->ticks) { ++it; continue; }
            const auto back = *it;
            it = vs.returns.erase(it);
            coop.eachPickup([&] { scene.pickups.dropSurvivalPickup(back.kind, back.amount, back.reserve, back.x, back.z); });
        }
        for (unsigned id = 0; id < 8; ++id)
        {
            if (!plays(id)) { continue; }
            const auto& p = scene.coopMarines[id].position;
            if (p[0] != vs.last[id][0] || p[2] != vs.last[id][2]) { vs.moving[id] = TrackerTicks; }
            else if (vs.moving[id]) { --vs.moving[id]; }
            vs.last[id] = p;
        }
        for (auto it = vs.spent.begin(); it != vs.spent.end();)
        {
            const auto live = coop.projectiles();
            if (std::find(live.begin(), live.end(), *it) == live.end()) { it = vs.spent.erase(it); } else { ++it; }
        }
        if (vs.over) { return; }
        {
            const auto p = playing();
            unsigned top = 0;
            for (unsigned id = 0; id < 8; ++id) { if (p[id]) { top = std::max(top, versusScore(vs.kills, p, vsTeam, teams, id)[0]); } }
            if (top < vs.limit) { return; }
        }
        vs.over = true;
        vs.results = versusResults();
        scene.menu.coopScoreText = vs.results;
        coop.activate(0);
        scene.finishReplayRecording();
        coop.finished = true;
        coop.phase = Phase::Finished;
        scene.menu.open = true;
        scene.menu.hasGame = true;
        scene.menu.coopSession = scene.menu.coopHost = scene.menu.coopFinished = true;
        scene.menu.page = "coop-results";
        scene.menu.selection = 0;
    }
    // The match's end: the leaderboard (places by kills, then fewest deaths), then what each named player earned. EXP
    // only ever adds up - a loss still counts - and a guest (no name) plays without a record.
    std::wstring versusResults()
    {
        using namespace explorer_service;
        std::vector<unsigned> order;
        for (unsigned id = 0; id < 8; ++id) { if (plays(id)) { order.push_back(id); } }
        std::array<unsigned, 2> teamKills{}, teamDeaths{};
        for (unsigned id : order) { if (teams) { teamKills[vsTeam[id]] += vs.kills[id]; teamDeaths[vsTeam[id]] += vs.deaths[id]; } }
        const unsigned winTeam = teamKills[1] > teamKills[0] || (teamKills[1] == teamKills[0] && teamDeaths[1] < teamDeaths[0]) ? 1 : 0;
        std::stable_sort(order.begin(), order.end(), [&](unsigned a, unsigned b) {
            if (teams && vsTeam[a] != vsTeam[b]) { return vsTeam[a] == winTeam; }
            return vs.kills[a] != vs.kills[b] ? vs.kills[a] > vs.kills[b] : vs.deaths[a] < vs.deaths[b];
        });
        const unsigned winner = order.empty() ? 0 : order[0];
        vs.winner = winner;
        vs.winners = 0;
        for (unsigned id : order) { if (teams ? vsTeam[id] == winTeam : id == winner) { vs.winners |= 1u << id; } }
        auto won = [&](unsigned id) { return ((vs.winners >> id) & 1) != 0; };
        auto& menu = scene.menu;
        std::array<unsigned, 8> before{}, gained{};
        for (unsigned id : order)
        {
            unsigned medals = 0;
            for (auto m : vs.medals[id]) { medals += m; }
            gained[id] = matchExp(vs.kills[id], medals, won(id));
            before[id] = vsExp[id];
            if (!vsRecord[id]) { continue; }
            auto& r = ensure(menu.service, vsNames[id]);
            r.exp += gained[id];
            ++r.matches;
            r.wins += won(id);
            r.kills += vs.kills[id];
            r.deaths += vs.deaths[id];
            r.suicides += vs.suicides[id];
            r.best = std::max(r.best, vs.best[id]);
            for (unsigned m = 0; m < 6; ++m) { r.medals[m] += vs.medals[id][m]; }
        }
        menu.saveService();
        static const wchar_t* places[] = { L"1st", L"2nd", L"3rd", L"4th", L"5th", L"6th", L"7th", L"8th" };
        std::wstring text = teams ? std::wstring(winTeam ? L"BLUE TEAM WINS " : L"RED TEAM WINS ") + std::to_wstring(teamKills[winTeam]) + L" - " + std::to_wstring(teamKills[1 - winTeam]) + L"\n\n"
                                  : versusName(winner) + L" WINS\n\n";
        for (unsigned place = 0; place < order.size(); ++place)
        {
            const unsigned id = order[place];
            const bool named = !vsNames[id].empty();
            text += std::wstring(places[place]) + L"  " + versusName(id) + L" / " + (named ? rankName(before[id] + gained[id]) : std::wstring(L"Guest")) +
                    (teams ? vsTeam[id] ? L" / Blue" : L" / Red" : L"") +
                    L" / Kills " + std::to_wstring(vs.kills[id]) + L" / Deaths " + std::to_wstring(vs.deaths[id]) + L" / Best run " + std::to_wstring(vs.best[id]) + L"\n";
        }
        text += L"\n";
        for (unsigned id : order)
        {
            if (vsNames[id].empty()) { continue; }
            text += versusName(id) + L"  +" + std::to_wstring(gained[id]) + L" EXP";
            if (rankOf(before[id] + gained[id]) > rankOf(before[id])) { text += L" / Promoted to " + rankName(before[id] + gained[id]) + L"!"; }
            std::wstring medals;
            for (unsigned m = 0; m < 6; ++m)
            {
                if (vs.medals[id][m]) { medals += (medals.empty() ? L" / " : L", ") + std::wstring(MedalNames[m]) + (vs.medals[id][m] > 1 ? L" x" + std::to_wstring(vs.medals[id][m]) : L""); }
            }
            text += medals + L"\n";
        }
        return text;
    }
public:
    // Self-test probes.
    std::array<std::array<unsigned, 6>, 8> versusMedals() const { return vs.medals; }
    unsigned versusWinners() const { return vs.winners; }
    bool versusTeams() const { return teams; }
    void testOnlineStart() { startVersus(true); }   // as the co-op lobby's Start in Deathmatch mode
    bool testOnline() const { return online; }
    std::array<unsigned, 8> versusBest() const { return vs.best; }
    std::array<unsigned, 8> versusKills() const { return vs.kills; }
    std::array<unsigned, 8> versusDeathCount() const { return vs.deaths; }
    bool versusOver() const { return vs.over; }
    bool testRunning() const { return coop.running; }
    void testCapture() { coop.capture(); }
    std::vector<unsigned> testRounds() { return coop.projectiles(); }
    void testOwn(unsigned p, unsigned id) { coop.owners[p] = id; }
    void versusKillLimit(unsigned limit) { vs.limit = limit; }
    unsigned versusCrySlot() const { return vs.cry; }
    unsigned versusSplashes() const { return vs.splashes; }
    unsigned versusSpawnPool() const { return vs.lastPool; }
    bool versusCanSee(int x, int z, int tx, int tz) const { return versusSees(x, z, tx, tz); }
    unsigned versusReturning() const { return unsigned(vs.returns.size()); }
    void versusReturnSoon() { for (auto& r : vs.returns) { r.ticks = 1; } }
private:

    // ---- Shared pickups ---------------------------------------------------------------------------------------
    // Player `id` (active) collected pickup p of `kind`: the teammate's copy goes too - and its contents with it,
    // except batteries and objective items, which stay with the player who picked them up.
    void collected(unsigned id, unsigned p, unsigned kind)
    {
        if (mode == Mode::Versus) { tookOnline(kind, scene.mem().b(p + 0x21)); }
        const auto it = coop.slots[id].pickupIds.find(p);
        if (it == coop.slots[id].pickupIds.end()) { return; }
        const unsigned shared = it->second;
        bool returning = false;
        for (unsigned other = 0; other < 8; ++other)
        {
            if (other == id || !plays(other)) { continue; }
            unsigned copy = 0;
            for (auto [address, ident] : coop.slots[other].pickupIds) { if (ident == shared) { copy = address; break; } }
            if (!copy) { continue; }
            coop.activate(other);
            auto m = scene.mem();
            const auto list = scene.pickups.active();
            if (std::find(list.begin(), list.end(), copy) != list.end())
            {
                const auto following = m.d(copy + 0x28), previous = m.d(copy + 0x2c);
                if (following) { m.d(following + 0x2c, previous); }
                if (previous) { m.d(previous + 0x28, following); }
                else { m.d(0x236c44, following); }
                m.d(copy + 0x2c, 0);
                m.d(copy + 0x28, 0);
                const unsigned k = m.b(copy + 0x20), amount = m.b(copy + 0x21), reserve = m.b(copy + 0x22);
                if (mode == Mode::Versus && !returning && vs.dropped.erase(shared)) { returning = true; }   // a dead player's weapon: gone for good
                if (mode == Mode::Versus && !returning)   // it comes back once, for everyone
                {
                    returning = true;
                    const unsigned index = (m.d(copy + 0x1c) - m.d(0xa0c40)) / 16, width = m.w(0xa0c30);
                    const bool power = k == 3 || k == 4 || k == 6 || k == 12;
                    vs.returns.push_back({ k, amount, reserve, index % width, index / width, online && k == 4 ? SmartgunAgain : power ? 1800u : 900u });
                }
                releaseDroppedPickup(m, copy);
                const bool personal = kind == 7 || kind == 8 || kind == 15 || mode == Mode::Versus;
                if (!personal)
                {
                    awardPickup(m, static_cast<std::uint16_t>(k), static_cast<std::uint16_t>(amount), static_cast<std::uint16_t>(reserve));
                    scene.hud.syncAmmo();
                    if (const wchar_t* name = ExplorerPickups::name(k))
                    {
                        scene.notice = std::wstring(L"Teammate shared: ") + name;
                        scene.noticeTicks = 60;
                    }
                }
            }
            coop.slots[other].pickupIds.erase(copy);
            coop.capture();
        }
        coop.activate(id);
    }
};
SplitScreen g_split;
