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

class SplitScreen {
public:
    enum class Mode { None, Campaign, Survival };
    using Phase = trilogy::coop::Phase;
    using Action = trilogy::coop::Recovery::Action;

    SplitScreen()
    {
        coop.splitCommand = [this](ExplorerMenu::Command c) { return command(c); };
        scene.menu.splitPlayers = [] { return playersText(); };
        scene.menu.splitSaveLine = [this] { return saveLine(); };
    }

    // ---- Drawing ----------------------------------------------------------------------------------------------
    bool views() const
    {
        return mode != Mode::None && coop.running && !scene.menu.open && !scene.mission.briefing && !scene.hasMovies() &&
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
        if (mode == Mode::None) { first.avoid(0); return; }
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
    void testPlace(const Vec3s& at, unsigned only = 2)   // both players (or one) to a spot (tests and probes)
    {
        for (unsigned id = 0; id < 2; ++id)
        {
            if (only < 2 && id != only) { continue; }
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
            if (mode == Mode::None) { return false; }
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

    bool begin(Mode m)
    {
        if (pads().empty() && !followTest)
        {
            scene.menu.message = L"Connect a controller for player 2.";
            return false;
        }
        end();
        mode = m;
        padId = 0;
        padScan = 0;
        lookX = lookY = 0;
        coop.localSplit = true;
        coop.splitLobby = [this] { squadLost(); };
        coop.splitAfterTick = [this] { afterTick(); };
        coop.splitDeathRule = [this] { return deaths(); };
        coop.splitCollected = [this](unsigned id, unsigned p, unsigned kind) { collected(id, p, kind); };
        scene.menu.splitSession = true;
        if (m != Mode::Survival) { g_survival = {}; }
        return true;
    }
    void end()
    {
        if (mode == Mode::None) { return; }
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
        if (mode == Mode::Survival) { end(); scene.returnToMainMenu(); return; }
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
    void afterTick() { coop.remote.buttons &= ~unsigned(trilogy::coop::Use | trilogy::coop::Grenade); }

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

    // ---- Shared pickups ---------------------------------------------------------------------------------------
    // Player `id` (active) collected pickup p of `kind`: the teammate's copy goes too - and its contents with it,
    // except batteries and objective items, which stay with the player who picked them up.
    void collected(unsigned id, unsigned p, unsigned kind)
    {
        const unsigned other = 1 - id;
        const auto it = coop.slots[id].pickupIds.find(p);
        if (it == coop.slots[id].pickupIds.end()) { return; }
        const unsigned shared = it->second;
        unsigned copy = 0;
        for (auto [address, ident] : coop.slots[other].pickupIds) { if (ident == shared) { copy = address; break; } }
        if (!copy) { return; }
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
            releaseDroppedPickup(m, copy);
            const bool personal = kind == 7 || kind == 8 || kind == 15;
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
        coop.activate(id);
    }
};
SplitScreen g_split;
