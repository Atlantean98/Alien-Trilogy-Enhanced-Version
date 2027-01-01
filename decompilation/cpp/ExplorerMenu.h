#pragma once
#include <span>
#include "ExplorerSurvivalState.h"
#include "ExplorerAchievements.h"
#define NOMINMAX
#include <windows.h>
#include "ExplorerAssets.h"
#include "ExplorerMonitors.h"
#include "ExplorerPrompts.h"
#include "ExplorerController.h"
#include "ExplorerPresentation.h"
#include "ExplorerService.h"
#include <array>
#include <functional>
// The title-screen pages: the main menu, Play Game and its Multiplayer page share the title art and layout.
inline bool explorerTitlePage(const std::string& page){return page=="main"||page=="play"||page=="multiplayer";}
// Main menu / Play Game layout (ExplorerMenu.cpp): rows under the title art, in three columns where one would be cramped.
int menuReserve(bool controller);unsigned menuColumns(const std::string& page,int height,size_t count,bool controller);
std::pair<int,int> menuRows(const std::string& page,int height,size_t count,bool controller);
class ExplorerMenu {
public:
 ExplorerAchievements achievements;
 bool isolationPlaytest=false;
 bool isolationUnlocked()const{return isolationPlaytest||achievements.campaignCompleted();}
 unsigned achievementIndex=1;
 std::vector<std::filesystem::path> replayFiles;
 unsigned replayIndex=0;
 std::filesystem::path replayDirectory()const{return root/"replays";}
 std::filesystem::path replayScreenshots(const std::filesystem::path& clip)const{return root/"screenshots"/clip.stem();}
 void refreshReplays();
 void showReplays(){refreshReplays();enter("replays");}
 void showStats();
 std::wstring statsSummary()const;
 std::vector<unsigned> unlockedAchievements;
 unsigned unlockedAchievementIndex=0;
 unsigned survivalArena=0;
 unsigned survivalSkulls=0,survivalRunIndex=0;
 std::vector<SurvivalRun> survivalRuns;
 std::filesystem::path survivalHistoryPath()const{return root/"survival_history.txt";}
 enum Command {None,Start,Resume,Load1,Load2,Load3,Save1,Save2,Save3,Display,Quit,Apply,Restart,Weapon0,Weapon1,Weapon2,Weapon3,Weapon4,NextMission,LoadPassword,CheatsChanged,UseBattery,CoopHost,CoopJoin,CoopStart,CoopReady,CoopLeave,CoopCopyInvite,CoopPasteInvite,CoopAdvance,MainMenu,SurvivalStart,ReplayWatch,ReplayScreenshots,QueensRevengeStart,IsolationStart,IsolationContinue,ExterminationSave1,ExterminationSave2,ExterminationSave3,ExterminationLoad1,ExterminationLoad2,ExterminationLoad3,StateSave1,StateSave2,StateSave3,StateLoad1,StateLoad2,StateLoad3,SplitOpen,SplitContinue,SplitNew,SplitSurvival,SplitQueensRevenge,SplitDeathmatch,CoopTeam,CoopCharacter};
 bool coopSession=false;bool coopHost=false,coopConnected=false,coopReady=false,coopFinished=false;unsigned coopDifficulty=1,coopMode=0,coopTeam=0;bool coopUpnp=true;
 unsigned coopCharacter=0;   /* online Deathmatch: how the others see you (0 Alien Handler, 1 Soldier, 2 Crew: the Recreation Rooms security guards) */
 static const wchar_t* characterName(unsigned c){return c==1?L"Soldier":c==2?L"Crew":L"Alien Handler";}
   /* host: open the port on the router (UPnP) */   /* coopMode 3 Deathmatch, 4 Team Deathmatch (up to 8 players); coopTeam: 0 red, 1 blue */std::wstring coopStatus,coopScoreText;std::wstring coopAddress=L"127.0.0.1",coopPort=L"27871",coopInvitation;int coopEditing=-1;
 std::vector<ExplorerMonitor> monitors;std::string monitorDevice;void refreshMonitors(){monitors=explorerMonitors();}
 bool usingController=false,playstationPrompts=false;void drawPrompts(HDC dc,int width,int top,double scale,const std::vector<ExplorerPrompt>& prompts)const{explorerDrawPrompts(dc,originalFont,prompts,playstationPrompts,width,top,scale);}
 int continueSlot=-1;std::string continueCode;void refreshContinue();
 // Extermination's own save (decompilation/user/saves/extermination.sav, apart from the story's slots and co-op):
 // the level to continue from (2 or 3), 0 when there is none. Read when its page opens.
 unsigned exterminationSaved=0;void refreshExtermination();
 // Extermination's three save slots (decompilation/user/saves/extermination_slot<n>.sav: the level to play), its own
 // apart from the story's slots and co-op. exterminationGame: an Extermination level is being played (its pause menu
 // saves and loads these slots), exterminationLevel which one.
 bool exterminationGame=false;unsigned exterminationLevel=0;
 std::filesystem::path exterminationSlotPath(unsigned i)const{return root/"decompilation/user/saves"/("extermination_slot"+std::to_string(i+1)+".sav");}
 unsigned exterminationSlotLevel(unsigned i)const;std::wstring exterminationSlot(unsigned i)const;
 void inputCharacter(wchar_t c);void bindController(unsigned button);
 void load(const std::filesystem::path&,const std::filesystem::path& settingsRoot={});
 void showResults(const std::array<unsigned,3>&,bool passed=true,unsigned required=0);bool resultsReady()const;
 // Split-screen (ExplorerSplitScreen.inc): the Survival page starts a split-screen run when it was opened from Split-screen;
 // splitSession while one runs (its results and pause pages say main menu, not lobby); the players panel and the save line.
 bool splitSurvival=false,splitSession=false;unsigned versusMap=0,versusLimit=1;std::function<std::wstring(unsigned)> versusMapName;std::function<bool(unsigned)> versusMapAvailable;unsigned nextVersusMap(int direction)const{unsigned m=versusMap%10;for(unsigned i=0;i<10;++i){m=unsigned((int(m)+10+direction)%10);if(!versusMapAvailable||versusMapAvailable(m))return m;}return versusMap%10;}   /* skips the DOS-only maps a player lacks */struct MapPicture {unsigned width=0,height=0;std::vector<unsigned> pixels;unsigned long long tried=0;};std::array<MapPicture,10> versusPreviews;std::function<bool(unsigned,MapPicture&)> versusPreview;struct LobbySeat {unsigned id=0,ready=0,team=0,exp=0;std::wstring name;unsigned character=0;};std::vector<LobbySeat> lobbySeats;std::wstring lobbyNote;unsigned lobbyYou=0;   /* the online Deathmatch lobby, as the connection last saw it */
 bool versusLobby()const{return page=="coop-lobby"&&coopMode>=3&&!lobbySeats.empty();}void drawVersusLobby(HDC dc,int width,int height);   /* the Deathmatch lobby's picture of each map, made by the game from the installed data */   /* split-screen Deathmatch: map and kill limit (5/10/15/25) */
 std::function<std::wstring()> splitPlayers,splitSaveLine;
 // Player names and the Service Record (ExplorerService.h): player 1 is this PC's player, asked for on first start;
 // player 2 is split-screen's (a saved name or a guest). serviceSaves is off in self-tests, so they never touch the file.
 std::vector<ServiceRecord> service;std::array<std::wstring,2> playerNames;std::filesystem::path servicePath;bool serviceSaves=false;unsigned serviceRejected=0;
 std::wstring nameText;unsigned nameTarget=0,nameKey=0;bool nameShift=true,nameTyped=false,nameFirst=false;
 void loadService();void saveService()const;void askName();void editName(unsigned target);void finishName();std::wstring displayName(unsigned id)const;
 std::wstring serviceSummary()const;std::wstring leaderboardSummary()const;void nameKeyPress(unsigned key);void drawNameEntry(HDC dc,int width,int height);
 void enterPage(const std::string& name){enter(name);}
 mutable int lastDescriptionTop=0;   /* the description box's top as last drawn (it grows to fit the text) */
 mutable unsigned lastColumns=1;   /* main menu / Play Game columns as last drawn (menuColumns) */
 void show(bool running);void pauseGame();void close(){open=false;mapZoomed=false;}
 int soundEvent=-1;bool hover(int x,int y,int width,int height);
 Command key(unsigned key);Command click(int x,int y,int width,int height,bool dragging=false);
 // Rows whose value Left/Right steps through (drawn with an arrow either side; clicking an arrow steps it).
 int settingId()const;   // the Display, Graphics or Modern Enhancements setting on the selected row (-1: Back, or another page)
 std::span<const unsigned> settingIds()const;   // that page's settings, in row order
 bool adjustable(unsigned row)const;int arrowAt(int x,int y,int width,int height,unsigned row)const;
 void draw(HDC,int width,int height);
 // The automap can be turned by dragging it (mapGrab on the button going down, mapDrag while it moves, mapDragging false
 // when it comes up); mapRotation is the turn in radians, mapBox where it was last drawn.
 bool mapGrab(int x,int y);void mapDrag(int x,int y);bool mapDragging=false;double mapRotation=0,mapDragAngle=0;
 /* the Auto Mapper's close-up (issue 68, the original's 0x80042e9c): 28 squares across, centred on mapView, moved a square a frame by held directions */
 bool mapZoomed=false;int mapViewX=0,mapViewZ=0;void zoomMap(bool in);bool mapScroll(int right,int down);
 void drawMap(HDC,RECT box,int height)const;mutable RECT mapBox{};
 void drawOriginalText(HDC dc,const std::wstring& text,int x,int y,double scale,unsigned color=0xffffff)const{originalFont.paragraph(dc,text,x,y,scale,color);}
 void persist()const;void defaults();
 std::wstring slot(unsigned)const;
 std::vector<std::wstring> labels()const{return rows();}
 bool performanceDisplay=false;unsigned crosshair=2;   // ExplorerCrosshair::Style: 0 off, 1 static, 2 reactive
 bool damageFlash=false;bool reloadKeepsRounds=false;bool bulletRangeMatchesDraw=false;unsigned bulletSpeed=0;bool shotAimCrosshair=false;bool hudBackingHidden=false;bool itemTimers=false;bool mapAlways=false;bool minimap=false;   /* Modern Enhancements > Map (issue 68): Always shows the explored-rooms map without the Auto Mapper */   /* Modern Enhancements > Item timers (issue 71) */   /* Shot aim (issue 70): Original starts your rounds below the eye, as the PlayStation; Crosshair starts them at eye height */bool fullSpeedStrafe=true;   /* Strafing: Full speed (the default) keeps forward speed at an angle; Original drops to half, as the PS1 does - fine with its tank controls, sluggish with mouse look and two sticks */   /* Bullet speed (issue 65): 0 Original, 1 Fast, 2 Instant - the player's own rounds only */unsigned brightness=5;unsigned hudOpacity=100;   // HUD opacity, 0..100 % (0: hidden, for a hardcore run; the gun stays) (issue 49): the status panel, tracker and blips blended over the game; 100 = the original
 int contrast=0,gamma=0,highlights=0,midtones=0,shadows=0;   // Graphics > Brightness's page, -10..10 each (ExplorerColorGrade.h)
 bool pictureOpen()const{return open&&page=="picture";}   // the Brightness page: the game shows live behind its panel   // 1-9, 5 = the original
 // The world's brightness curve for a level, as the exponent of a gamma curve (out = in^e, 0..1): 5 is the original
 // (1); 9 lifts the shadows (0.7: near-black 0.05 -> 0.12, mid-grey 0.5 -> 0.62, white stays white); 1 darkens (1.25).
 static float brightnessScale(unsigned level){const int d=int(std::clamp(level,1u,9u))-5;return d<0?1.f-d*.0625f:1.f-d*.075f;}bool hdTextures=false,dumpTextures=false;   // HD textures from a pack under textures/ (ExplorerHdTextures.h), off by default
 bool progressSaved=false;   // saved since this mission's results came up (else Continue asks first)
 bool saveAnywhere=false;   // save states (Options; off by default): the solo campaign only
 bool stateAllowed=false;   // set when pausing: the game in play is the solo campaign
 std::wstring stateSlot(unsigned)const;unsigned hitVibration=2;   // rumble when hurt: 0 off, 1 light (fixed), 2 strong (by the damage)   // a faint red flash over the view when the player is hurt (not in the original)
 bool headphoneAudio=false;unsigned textureFiltering=0;unsigned antialiasing=0;std::vector<unsigned> antialiasingModes{0,2,4,8};
 std::array<unsigned,11> controllerBindings=ExplorerController::DefaultBindings;int controllerListening=-1;bool controllerRumbleTest=false;unsigned controllerSensitivityY=3,controllerVibration=70;
 bool controllerEnabled=true,controllerInvert=false,vsync=false;unsigned controllerSensitivity=3,controllerDeadzone=18,frameLimit=60;
 enum DisplayMode : unsigned {Windowed, Borderless, Fullscreen};
 unsigned displayMode=Windowed;
 bool startRandomised=false,startNightmare=false;unsigned randomShuffle=15;std::uint32_t randomSeedChoice=0;bool randomSeedEditing=false;std::wstring randomSeedText;   /* the Randomiser page: what a Randomised game shuffles (RandomEnemies..RandomWeapons bits) and its seed (0: a fresh one each game) */
 static constexpr unsigned RandomEnemies=1,RandomItems=2,RandomOrder=4,RandomWeapons=8,RandomAliens=16,RandomHumans=32,RandomQueen=64,RandomElitesSome=128,RandomElitesMany=256,RandomSpeedFast=512,RandomSpeedSlow=1024,RandomAll=15;   /* RandomQueen: one Praetorian (a smaller, weaker Queen) in a level with room for her */   /* Aliens/Humans: with RandomEnemies, which kinds enemies become */
    /* Nightmare: Xenomania with no HUD and faster enemies, picked on the new-game difficulty page */   /* the game type picked after the difficulty: Normal game or Randomised (enemies and pickups shuffled) */
 int dragRow=-1;   /* the row a mouse drag began on */
 // In a Deathmatch (online or split-screen) every Modern Enhancements setting but the field of view, and camera sway and
 // bob, are the playtest's (the user, 2026-12-18) and can't be changed; the player's own come back when it ends and are
 // what is saved meanwhile.
 struct PvpSettings{unsigned drawDistance,crtFilter;bool hdTextures,dumpTextures,levelFades;unsigned crosshair;bool damageFlash,hudBackingHidden,itemTimers,mapAlways,minimap,alwaysRun,fullSpeedStrafe,originalWeaponSwitch,reloadKeepsRounds,saveAnywhere,shotAimCrosshair;unsigned bulletSpeed;bool bulletRangeMatchesDraw,sway,headBob;};
 static constexpr PvpSettings PvpLockedSettings{3,0,false,false,true,2,false,false,false,false,true,false,true,true,true,false,false,0,true,true,true};
 bool pvpLocked=false,pvpChanged=false;PvpSettings pvpOwn{};
 PvpSettings pvpCurrent()const;void pvpApply(const PvpSettings&);
 void lockPvp(bool on){if(on==pvpLocked)return;if(on){pvpOwn=pvpCurrent();pvpApply(PvpLockedSettings);}else pvpApply(pvpOwn);pvpLocked=on;pvpChanged=true;}bool draggingFov()const;
 bool difficultyLocked=false;bool open=false,hasGame=false,invert=false,sway=false,headBob=false;unsigned difficulty=1,sensitivity=30,sfx=100,music=100,resolution=0,renderQuality=0,renderer=
#if !defined(_WIN32)
 2,   /* Linux fresh settings: default to Vulkan (bgfx has no D3D11 here; 0 fell back to software). */
#else
 0,
#endif
 fov=70,aspect=0;
 // Slot 8 (Restart) is kept so older settings files still line up, but it is no longer shown or used: the mission is
 // restarted from the pause menu only. Controls rows skip it (bindingAt).
 static constexpr unsigned HiddenBinding=8;unsigned bindingRows()const{return unsigned(bindings.size())-1;}unsigned bindingAt(unsigned row)const{return row<HiddenBinding?row:row+1;}
 // The mouse wheel as two bindable "keys" (codes Windows leaves unassigned). Unbound, the wheel changes weapon.
 static constexpr unsigned WheelUp=0x0E,WheelDown=0x0F;
 bool bound(unsigned key)const{return std::find(bindings.begin(),bindings.end(),key)!=bindings.end();}
 // Translations run longer than the English, so text is fitted rather than left to spill: a menu row's text never
 // gets wider than rowTextLimit (it shrinks a little instead, and the arrows stay inside the row), and the pause
 // list's column widens to its longest label, up to 260 (of 480) lines, shrinking anything longer still.
 static int rowTextLimit(int width,int line){return std::max(1,width*3/4-4*line);}
 int pauseColumn(int height)const;
 bool remapping()const{return listening>=0;}   // a control is waiting for its new key or button
 std::wstring bindingName(unsigned key)const{return keyName(key);}
 std::array<unsigned,13> bindings{'W','S','A','D',VK_SPACE,'E','Q','B',VK_BACK,VK_SHIFT,VK_RBUTTON,'C','R'};   // ... Restart (Backspace), ..., Look (hold), Reload (R)
 // Reload: not in the original (it reloads when a clip runs dry); tops the clip up from a spare one, if not already full.
 // Free look (Options): the mouse and right stick look up and down. Off is the original PC game's way: hold Look and
 // Forward/Back tilt the view, which springs back level when Look is let go.
 // Mouse sensitivity in tenths: 1-100 (0.1-10.0), 30 = 3.0. Steps of 0.1 below 2.0 and 0.5 above, for high-DPI mice.
 static int sensitivityStep(unsigned,int direction){return direction<0?-1:1;}   /* 0.1 at a time all the way (playtest 2026-12-17: it went 0.5 at a time above 2.0) */
 static std::wstring sensitivityText(unsigned tenths){return std::to_wstring(tenths/10)+L"."+std::to_wstring(tenths%10);}
 bool freeLook=true;bool recordReplays=true;   // Replays page: record each mission and Survival run
 bool reducedPain=false;
 unsigned retroResolution=0;bool integerScaling=false,ps1Wobble=false,ps1Dither=false,scanlines=false;unsigned scanlineStrength=50;   /* Graphics (issue 74): the world at full size, a whole-number part of it (1/2..1/6) or the original 240 lines, whole-number scaling for 240, PS1 jitter and warp */
 unsigned bloomStrength=0;   /* Graphics: bloom glow over the world, 0 = off, 10-100% */
 unsigned renderScale=0;   /* Graphics: supersampling of the world, 0 off, 1 = 1.5x, 2 = 2x */
 unsigned ssao=0;   /* Graphics: ambient occlusion strength over the world, 0 off, 10-100% in steps of 10 */
 static constexpr unsigned RetroDivisors[5]={1,2,3,4,6},RetroOriginal=5;   /* retroResolution: 0-4 divide the picture by these, 5 the original 240 lines */
 static unsigned retroDivisor(unsigned resolution){return resolution<RetroOriginal?RetroDivisors[resolution]:1;}
 unsigned crtFilter=0;   // Graphics: 0 off, 1 the game, 2 the Auto Mapper, 3 both (ExplorerCrt.h)
 unsigned drawDistance=0;   // Graphics: 0 original, 1 far, 2 farther, 3 farthest (the fade 1, 1.5, 2, 3 times as far)
 static double drawDistanceScale(unsigned level){constexpr double scales[]={1,1.5,2,3};return scales[std::min(level,3u)];}
 bool alwaysRun=false;   // Controls page: run without holding Sprint, which then walks   // Difficulty page: Enemy flinching (see trilogy::original::reducedEnemyPain)
 void deleteReplay(bool all);bool originalWeaponSwitch=true,levelFades=true;
 std::array<unsigned,3> resultPercent{};ULONGLONG resultsStarted{};bool resultsRevealed=false,assessmentPassed=true;unsigned assessmentRequired=0;
 std::wstring controllerName=L"No controller connected";
 // The mission's parts for the Mission page and the pause panel: its title, briefing and objective counts
 // (missionNote is all three together). missionScroll: the briefing's first line shown on the Mission page.
 std::wstring missionTitle,missionBriefing,missionProgress;int missionScroll=0,missionScrollMax=0;
 void scrollMission(int lines){missionScroll=std::clamp(missionScroll+lines,0,std::max(0,missionScrollMax));}
 std::wstring message,missionNote,passwordText,levelPassword;bool cheatsUnlocked=false,godMode=false,infiniteAmmo=false,noClip=false,giveWeapons=false,rocketMan=false,chipmunk=false,explodingCorpses=false,recoilOverdrive=false,knockbackParty=false;   /* the last five: wacky cheats (Cheats page) */unsigned startLevel=0;std::array<unsigned,5> ammunition{},reserves{};std::array<bool,5> owned{};unsigned equipped{};unsigned batteries{};unsigned selection=0;std::string page="main";
 unsigned mapWidth=0,mapHeight=0,mapPlayerX=0,mapPlayerZ=0;int mapPlayerYaw=0;bool mapAutoMapper=false;std::vector<unsigned char> mapCells;
 std::filesystem::path root,assets;
private:
 ExplorerFont originalFont;ExplorerModelPreview originalModels;
 struct Image {unsigned width{},height{};std::vector<unsigned> pixels;};std::array<Image,2> images;Image resultsImage;
 std::vector<std::wstring> rows()const;
 std::wstring optionDescription(std::wstring_view label)const;
 void drawSurvivalArena(HDC dc,int width,int top,int height);
 struct ArenaPreview {unsigned width=0,height=0;std::vector<unsigned> pixels;};
 std::array<ArenaPreview,std::size(SurvivalArenaNames)> arenaPreviews;
 int listening=-1;std::vector<std::pair<std::string,unsigned>> history;
 Command activate(unsigned key);int rowAt(int x,int y,int width,int height)const;
 struct Arrows {int left,right,middle,size;};Arrows arrows(int width,int rowTop,int line,int height)const;struct ArrowColumn {std::string page;int width=0,height=0,widest=0;};mutable ArrowColumn arrowColumn;
 void enter(const std::string&);void back();std::wstring keyName(unsigned)const;
};
