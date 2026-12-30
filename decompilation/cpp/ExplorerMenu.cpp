#include <string_view>
#include "ExplorerDisplay.h"
#include "ExplorerMenu.h"
#include "ExplorerLanguage.h"
#include "ExplorerSaveState.h"
#include "ExplorerVersion.h"
#include "ExplorerSurvivalState.h"
#include "ExplorerCheckpoint.h"
#include "ExplorerReplay.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <span>
// Options > Display, Graphics and Modern Enhancements: one list of settings (rows() builds it, activate() handles each
// by its id), split between the three pages. Display: display mode, resolution, monitor, aspect ratio, frame rate,
// vertical sync, brightness and the performance display. Graphics: rendering, graphics API, antialiasing and texture
// filtering. Modern Enhancements: field of view, draw distance, bullet range, crosshair, damage flash, weapon switch,
// reload, level fades, HD textures, the CRT filter and save anywhere.
namespace {constexpr unsigned DisplaySettings[]={0,1,9,5,6,7,15,11,4,35},GraphicsSettings[]={2,3,8,10,32,33,34,36,37,38,39,40,41},VisualSettings[]={16,18,14,26,21},HudSettings[]={12,13,28,29,30,31},GameplaySettings[]={24,25,19,20,22,27,23,17};constexpr unsigned FovRow=8;
 bool modernPage(const std::string& page){return page=="modern-visuals"||page=="modern-hud"||page=="modern-gameplay";}}   // Modern Enhancements in three pages; FovRow: field of view (setting 4) on Display, beside Camera Sway (35)
namespace {const wchar_t* Difficulty[]={L"Acid Reign",L"Raging Terror",L"Xenomania"};const wchar_t* PadActions[]={L"Fire",L"Grenade / secondary fire",L"Use",L"Next weapon",L"Previous weapon",L"Sprint",L"Objectives",L"Auto mapper",L"Pause",L"Look (hold)",L"Reload"};const wchar_t* Actions[]={L"Forward",L"Backward",L"Strafe left",L"Strafe right",L"Fire",L"Use",L"Next weapon",L"Objectives",L"Restart",L"Sprint",L"Grenade / secondary fire",L"Look (hold)",L"Reload"};}
void ExplorerMenu::load(const std::filesystem::path& path,const std::filesystem::path& settingsRoot){assets=path;root=settingsRoot.empty()?path:settingsRoot;isolationPlaytest=bool(std::ifstream(root/"decompilation/user/isolation-playtest.txt"));refreshMonitors();servicePath=root/"decompilation/user/service.txt";loadService();refreshContinue();originalFont.load(path);originalModels.load(path);ExplorerTextures art;art.load(assets/"GameData/PS1/CD/GFX/LOGOSGFX.BND");for(unsigned image=0;image<2;++image){auto a=art.rect(image*2),b=art.rect(image*2+1);if(!a||!b||a->height!=b->height)throw std::runtime_error("Original menu image is incomplete");auto& out=images[image];unsigned aw=a->width-1,bw=b->width-1;out.width=aw+bw;out.height=a->height-1;out.pixels.resize(out.width*out.height);for(unsigned y=0;y<out.height;++y)for(unsigned x=0;x<out.width;++x)out.pixels[y*out.width+x]=x<aw?art.pixel(a->page,a->x+x,a->y+y):art.pixel(b->page,b->x+x-aw,b->y+y);}
 resultsImage=images[1];explorerPs1Image(assets,"BACKDROP",resultsImage.width,resultsImage.height,resultsImage.pixels);for(auto& pixel:resultsImage.pixels)pixel=(pixel&0xff000000u)|(((pixel>>16&255)*3/8)<<16)|(((pixel>>8&255)*3/8)<<8)|((pixel&255)*3/8);
 /* First ever launch (no settings yet): the resolution that matches the main monitor, else the biggest on the list that fits it.
    Only then: a size someone chose stays theirs. */
 if(!std::filesystem::exists(root/"decompilation/user/settings.cfg")){const auto screens=explorerMonitors();const auto at=std::find_if(screens.begin(),screens.end(),[](const ExplorerMonitor& s){return s.primary;});
  if(at!=screens.end()){const long w=at->area.right-at->area.left,h=at->area.bottom-at->area.top;long best=-1;
   for(unsigned i=0;i<ExplorerResolutions.size();++i){const auto& r=ExplorerResolutions[i];if(r.width==w&&r.height==h){resolution=i;best=-2;break;}if(r.width<=w&&r.height<=h&&long(r.width)*r.height>best){best=long(r.width)*r.height;resolution=i;}}}}
 std::ifstream f(root/"decompilation/user/settings.cfg");std::string key;unsigned value;bool savedReloadKey=false;std::string language="en";while(f>>key){if(key=="monitorDevice"){f>>monitorDevice;continue;}if(key=="language"){f>>language;continue;}if(!(f>>value))break;if(key=="difficulty")difficulty=std::min(2u,value);else if(key=="performanceDisplay")performanceDisplay=value!=0;else if(key=="crosshair")crosshair=std::min(2u,value);else if(key=="damageFlash")damageFlash=value!=0;else if(key=="brightness")brightness=std::clamp(value,1u,9u);else if(key=="contrast")contrast=int(std::min(value,20u))-10;else if(key=="gamma")gamma=int(std::min(value,20u))-10;else if(key=="highlights")highlights=int(std::min(value,20u))-10;else if(key=="midtones")midtones=int(std::min(value,20u))-10;else if(key=="shadows")shadows=int(std::min(value,20u))-10;else if(key=="bulletRange")bulletRangeMatchesDraw=value!=0;else if(key=="bulletSpeed")bulletSpeed=std::min(value,2u);else if(key=="shotAim")shotAimCrosshair=value!=0;else if(key=="hudBacking")hudBackingHidden=value!=0;else if(key=="itemTimers")itemTimers=value!=0;else if(key=="mapAlways")mapAlways=value!=0;else if(key=="minimap")minimap=value!=0;else if(key=="randomShuffle")randomShuffle=value&2047;else if(key=="onlineCharacter")coopCharacter=value%3;else if(key=="randomSeed")randomSeedChoice=std::uint32_t(value);else if(key=="fullSpeedStrafe")fullSpeedStrafe=value!=0;else if(key=="reloadKeepsRounds")reloadKeepsRounds=value!=0;else if(key=="hudOpacity"||key=="hudBrightness")hudOpacity=std::min(value,100u)/10*10;/* hudBrightness: v0.9.7's name for it */else if(key=="hdTextures")hdTextures=value!=0;else if(key=="dumpTextures")dumpTextures=value!=0;else if(key=="saveAnywhere")saveAnywhere=value!=0;else if(key=="freeLook")freeLook=value!=0;else if(key=="drawDistance")drawDistance=std::min(value,3u);else if(key=="crtFilter")crtFilter=std::min(value,3u);else if(key=="retroResolution")retroResolution=std::min(value,5u);else if(key=="integerScaling")integerScaling=value!=0;else if(key=="ps1Wobble")ps1Wobble=value!=0;else if(key=="ps1Dither")ps1Dither=value!=0;else if(key=="scanlines")scanlines=value!=0;else if(key=="scanlineStrength")scanlineStrength=std::clamp(value/10*10,10u,100u);else if(key=="bloom")bloomStrength=std::clamp(value,0u,100u);else if(key=="alwaysRun")alwaysRun=value!=0;else if(key=="reducedPain")reducedPain=value!=0;else if(key=="recordReplays")recordReplays=value!=0;else if(key=="originalWeaponSwitch")originalWeaponSwitch=value!=0;else if(key=="levelFades")levelFades=value!=0;else if(key=="headphoneAudio")headphoneAudio=value!=0;else if(key=="coopUpnp")coopUpnp=value!=0;else if(key=="textureFiltering")textureFiltering=std::min(value,2u);else if(key=="renderScale")renderScale=std::min(value,2u);else if(key=="ssao")ssao=std::clamp(value,0u,100u);else if(key=="msaa"){if(value==0||value==2||value==4||value==8)antialiasing=value;}else if(key=="fps"){if(value==0||value==30||value==60||value==120||value==144||value==165||value==175||value==240||value==360)frameLimit=value;}else if(key=="vsync")vsync=value!=0;else if(key=="controller")controllerEnabled=value!=0;else if(key=="padSensitivity"){controllerSensitivity=std::clamp(value,1u,10u);controllerSensitivityY=controllerSensitivity;}else if(key=="padSensitivityY")controllerSensitivityY=std::clamp(value,1u,10u);else if(key=="padVibration")controllerVibration=std::min(100u,value);else if(key=="hitVibration")hitVibration=std::min(2u,value);else if(key.starts_with("padBind")){auto text=key.substr(7);if(!text.empty()&&text.find_first_not_of("0123456789")==std::string::npos){unsigned index=unsigned(std::stoul(text));if(index<controllerBindings.size()&&(value<26||value==32||value==33))controllerBindings[index]=value;}}else if(key=="padDeadzone")controllerDeadzone=std::clamp(value,5u,40u);else if(key=="padInvert")controllerInvert=value!=0;else if(key=="sensitivity")sensitivity=std::clamp(value,1u,10u)*10;else if(key=="mouseSensitivity")sensitivity=std::clamp(value,1u,100u);else if(key=="sfx")sfx=std::min(100u,value);else if(key=="music")music=std::min(100u,value);else if(key=="fullscreen")displayMode=value?Borderless:Windowed;else if(key=="display_mode")displayMode=std::min(value,2u);else if(key=="sway")sway=headBob=value!=0;else if(key=="headBob")headBob=value!=0;else if(key=="invert")invert=value!=0;else if(key=="resolution")resolution=std::min(unsigned(ExplorerResolutions.size()-1),value);else if(key=="aspect")aspect=std::min(unsigned(ExplorerAspects.size()-1),value);else if(key=="fov")fov=std::clamp(value,50u,110u);else if(key=="renderer")renderer=std::min(3u,value);else if(key=="quality")renderQuality=std::min(1u,value);else if(key.starts_with("key")){auto i=std::stoi(key.substr(3));if(i>6)--i;else if(i==6)continue;if(i>=0&&i<int(bindings.size())&&value>0&&value<256){bindings[i]=value;savedReloadKey|=i==12;}}}
 // Settings saved before Reload existed: Restart on R would now clash with Reload, so it takes its new default (Backspace).
 // Anything the player remapped elsewhere stays as it is.
 if(!savedReloadKey&&bindings[8]=='R')bindings[8]=VK_BACK;
 ExplorerLanguage::current().scan(assets);ExplorerLanguage::current().select(std::wstring(language.begin(),language.end()));
}
ExplorerMenu::PvpSettings ExplorerMenu::pvpCurrent()const{return {drawDistance,crtFilter,hdTextures,dumpTextures,levelFades,crosshair,damageFlash,hudBackingHidden,itemTimers,mapAlways,minimap,alwaysRun,fullSpeedStrafe,originalWeaponSwitch,reloadKeepsRounds,saveAnywhere,shotAimCrosshair,bulletSpeed,bulletRangeMatchesDraw,sway,headBob};}
void ExplorerMenu::pvpApply(const PvpSettings& v){drawDistance=v.drawDistance;crtFilter=v.crtFilter;hdTextures=v.hdTextures;dumpTextures=v.dumpTextures;levelFades=v.levelFades;crosshair=v.crosshair;damageFlash=v.damageFlash;hudBackingHidden=v.hudBackingHidden;itemTimers=v.itemTimers;mapAlways=v.mapAlways;minimap=v.minimap;alwaysRun=v.alwaysRun;fullSpeedStrafe=v.fullSpeedStrafe;originalWeaponSwitch=v.originalWeaponSwitch;reloadKeepsRounds=v.reloadKeepsRounds;saveAnywhere=v.saveAnywhere;shotAimCrosshair=v.shotAimCrosshair;bulletSpeed=v.bulletSpeed;bulletRangeMatchesDraw=v.bulletRangeMatchesDraw;sway=v.sway;headBob=v.headBob;}
void ExplorerMenu::persist()const{
 if(pvpLocked){auto own=*this;own.pvpApply(pvpOwn);own.pvpLocked=false;own.persist();return;}   /* in a Deathmatch the player's own settings are what is saved */
 if(const auto launcher=root/"launcher.cfg";std::filesystem::exists(launcher)){   /* the launcher's own copy of the renderer: one choice, wherever it is made */
  std::ifstream in(launcher);unsigned saved=0;std::string rest;in>>saved;std::getline(in,rest,'\0');in.close();
  if(saved!=renderer){std::ofstream out(launcher,std::ios::trunc);out<<renderer<<rest;}}
auto dir=root/"decompilation/user";std::filesystem::create_directories(dir);std::ofstream f(dir/"settings.cfg",std::ios::trunc);if(!f)throw std::runtime_error("Cannot save menu settings");f<<"difficulty "<<difficulty<<"\nmouseSensitivity "<<sensitivity<<"\nsfx "<<sfx<<"\nmusic "<<music<<"\ndisplay_mode "<<displayMode<<"\ninvert "<<invert<<"\nresolution "<<resolution<<"\nsway "<<sway<<"\nheadBob "<<headBob<<"\nquality "<<renderQuality<<"\nrenderer "<<renderer<<"\nfov "<<fov<<"\naspect "<<aspect<<"\n";f<<"performanceDisplay "<<performanceDisplay<<"\n";f<<"crosshair "<<crosshair<<"\n";f<<"damageFlash "<<damageFlash<<"\n";f<<"brightness "<<brightness<<"\n";f<<"contrast "<<contrast+10<<"\n";f<<"gamma "<<gamma+10<<"\n";f<<"highlights "<<highlights+10<<"\n";f<<"midtones "<<midtones+10<<"\n";f<<"shadows "<<shadows+10<<"\n";f<<"reloadKeepsRounds "<<reloadKeepsRounds<<"\n";f<<"bulletRange "<<bulletRangeMatchesDraw<<"\n";f<<"bulletSpeed "<<bulletSpeed<<"\n";f<<"shotAim "<<shotAimCrosshair<<"\n";f<<"hudBacking "<<hudBackingHidden<<"\n";f<<"itemTimers "<<itemTimers<<"\n";f<<"mapAlways "<<mapAlways<<"\n";f<<"minimap "<<minimap<<"\n";f<<"randomShuffle "<<randomShuffle<<"\n";f<<"onlineCharacter "<<coopCharacter<<"\n";f<<"randomSeed "<<randomSeedChoice<<"\n";f<<"fullSpeedStrafe "<<fullSpeedStrafe<<"\n";f<<"hudOpacity "<<hudOpacity<<"\n";f<<"hdTextures "<<hdTextures<<"\n";f<<"dumpTextures "<<dumpTextures<<"\n";f<<"saveAnywhere "<<saveAnywhere<<"\n";f<<"freeLook "<<freeLook<<"\n";f<<"drawDistance "<<drawDistance<<"\n";f<<"crtFilter "<<crtFilter<<"\n";f<<"retroResolution "<<retroResolution<<"\nintegerScaling "<<integerScaling<<"\nps1Wobble "<<ps1Wobble<<"\nps1Dither "<<ps1Dither<<"\nscanlines "<<scanlines<<"\nscanlineStrength "<<scanlineStrength<<"\n";f<<"bloom "<<bloomStrength<<"\n";f<<"alwaysRun "<<alwaysRun<<"\n";f<<"reducedPain "<<reducedPain<<"\n";f<<"recordReplays "<<recordReplays<<"\n";f<<"originalWeaponSwitch "<<originalWeaponSwitch<<"\n";f<<"levelFades "<<levelFades<<"\n";{std::string language;for(auto c:ExplorerLanguage::current().code())language+=char(c);f<<"language "<<language<<"\n";}f<<"headphoneAudio "<<headphoneAudio<<"\n";f<<"coopUpnp "<<coopUpnp<<"\n";f<<"textureFiltering "<<textureFiltering<<"\n";f<<"renderScale "<<renderScale<<"\n";f<<"ssao "<<ssao<<"\n";f<<"msaa "<<antialiasing<<"\n";f<<"fps "<<frameLimit<<"\nvsync "<<vsync<<"\ncontroller "<<controllerEnabled<<"\npadSensitivity "<<controllerSensitivity<<"\npadDeadzone "<<controllerDeadzone<<"\npadInvert "<<controllerInvert<<"\n";f<<"padSensitivityY "<<controllerSensitivityY<<"\npadVibration "<<controllerVibration<<"\nhitVibration "<<hitVibration<<"\n";for(unsigned i=0;i<controllerBindings.size();++i)f<<"padBind"<<i<<" "<<controllerBindings[i]<<"\n";for(unsigned i=0;i<bindings.size();++i)f<<"key"<<(i>=6?i+1:i)<<" "<<bindings[i]<<"\n";if(!monitorDevice.empty())f<<"monitorDevice "<<monitorDevice<<"\n";}
void ExplorerMenu::defaults(){controllerEnabled=true;controllerSensitivity=controllerSensitivityY=3;controllerVibration=70;controllerBindings=ExplorerController::DefaultBindings;controllerDeadzone=18;controllerInvert=false;sensitivity=30;invert=false;alwaysRun=false;bindings={'W','S','A','D',VK_SPACE,'E','Q','B',VK_BACK,VK_SHIFT,VK_RBUTTON,'C','R'};}
void ExplorerMenu::show(bool running){mapZoomed=false;refreshContinue();controllerListening=-1;open=true;hasGame=running;page="main";selection=0;listening=-1;history.clear();message.clear();}
void ExplorerMenu::showResults(const std::array<unsigned,3>& values,bool passed,unsigned required){progressSaved=false;assessmentPassed=passed;assessmentRequired=required;show(true);page="results";resultPercent=values;for(auto& value:resultPercent)value=std::min(value,100u);resultsStarted=GetTickCount64();resultsRevealed=false;}
bool ExplorerMenu::resultsReady()const{return resultsRevealed||GetTickCount64()-resultsStarted>=4500;}
void ExplorerMenu::pauseGame(){show(true);page=coopSession?"coop-pause":"pause";}
void ExplorerMenu::enter(const std::string& name){history.push_back({page,selection});page=name;selection=0;message.clear();}
void ExplorerMenu::back(){listening=-1;message.clear();if(history.empty()){if(hasGame)open=false;return;}auto entry=history.back();history.pop_back();page=entry.first;selection=entry.second;}
std::wstring ExplorerMenu::keyName(unsigned key)const{if(key==VK_LBUTTON)return L"Left mouse";if(key==VK_RBUTTON)return L"Right mouse";if(key==VK_MBUTTON)return L"Middle mouse";if(key==VK_XBUTTON1)return L"Mouse 4";if(key==VK_XBUTTON2)return L"Mouse 5";if(key==WheelUp)return L"Wheel up";if(key==WheelDown)return L"Wheel down";wchar_t text[80]{};GetKeyNameTextW(LONG(MapVirtualKeyW(key,MAPVK_VK_TO_VSC)<<16),text,80);return *text?std::wstring(text):std::to_wstring(key);}
unsigned ExplorerMenu::exterminationSlotLevel(unsigned i)const{
 std::ifstream f(exterminationSlotPath(i));std::string magic;unsigned version=0,level=0;
 return f>>magic>>version>>level&&magic=="ATEXTERM_SLOT"&&version==1&&level>=1&&level<=4?level:0;   // 4: level 3's Queen's Lair
}
std::wstring ExplorerMenu::exterminationSlot(unsigned i)const{
 const auto level=exterminationSlotLevel(i);
 if(!level)return L"Slot "+std::to_wstring(i+1)+L" - Empty";
 std::ifstream objectives(assets/"GameData/Isolation"/std::to_string(level)/"objectives.txt");std::string title;std::getline(objectives,title);
 return L"Slot "+std::to_wstring(i+1)+L" - Level "+std::to_wstring(std::min(level,3u))+(title.empty()?std::wstring():L": "+std::wstring(title.begin(),title.end()));
}
void ExplorerMenu::refreshExtermination(){
 exterminationSaved=0;std::ifstream f(root/"decompilation/user/saves/extermination.sav");std::string magic;unsigned version=0,stage=0;
 if(f>>magic>>version>>stage&&magic=="ATEXTERM"&&version==1&&stage>=2&&stage<=4)exterminationSaved=stage;
}
std::wstring ExplorerMenu::slot(unsigned i)const{std::ifstream f(root/"decompilation/user/saves"/("slot"+std::to_string(i+1)+".sav"));std::string magic,code;unsigned version,difficulty;if(f>>magic>>version>>code>>difficulty&&magic=="TRILOGY_NATIVE_PROGRESS"&&version==2)return L"Slot "+std::to_wstring(i+1)+L" - "+std::wstring(code.begin(),code.end());return L"Slot "+std::to_wstring(i+1)+L" - Empty";}
namespace {
// Original pixel art. The long dome and exposed jaw read at menu size.
void drawXenoSkull(HDC dc,int x,int y,int size,bool enabled,bool mirrored=false){
    constexpr const char* art[]={
        "....########....",
        "..##++++++**##..",
        ".#++++***+++++#.",
        "#++++++#####+++#",
        "#+++###:::::##+#",
        ".####:::::###++#",
        ".....#####+o#++#",
        "........#+###++#",
        "........##++##+#",
        ".........#o*o##.",
        ".........######.",
        "..........####.."
    };
    const COLORREF colors[]={RGB(15,29,24),RGB(45,76,60),RGB(91,144,115),
        RGB(155,217,176),RGB(211,240,208)};
    constexpr std::string_view shades="#:+*o";
    HBRUSH brushes[5];
    for(unsigned i=0;i<5;++i){
        const auto c=colors[i];
        brushes[i]=CreateSolidBrush(enabled?c:RGB(GetRValue(c)/2,GetGValue(c)/2,GetBValue(c)/2));
    }
    for(int row=0;row<int(std::size(art));++row)for(int col=0;col<16;++col){
        const auto shade=shades.find(art[row][col]);
        if(shade==shades.npos)continue;
        const int c=mirrored?15-col:col;
        RECT pixel{x+c*size,y+row*size,x+(c+1)*size,y+(row+1)*size};
        FillRect(dc,&pixel,brushes[shade]);
    }
    for(auto brush:brushes)DeleteObject(brush);
}
constexpr const wchar_t* SkullDescriptions[]={
    L"Enemy acid deals twice the damage.",
    L"Walk and sprint 25% slower.",
    L"Hides the gameplay HUD.",
    L"Firing uses twice the normal ammo.",
    L"Xenos, the Queen, synths and humans have 25% more health.",
    L"Fire twice as fast.",
    L"Walk and sprint twice as fast.",
    L"Infinite ammo, charges and grenades.",
    L"Some enemies look half-size or double-size. Hitboxes stay the same.",
    L"Every gun fires grenades using its own ammo.",
    L"You have one life for the entire run.",
    L"Fixed caches start stocked and never refill. Enemy loot still drops.",
    L"25% more Xenos per wave. The active enemy limit stays the same.",
    L"Barrels and grenade kills have a 50% chance to trigger a second blast.",
    L"Some Xenos are replaced by facehuggers each wave.",
    L"Each wave equips a random weapon you own and gives you ammo for it.",
    L"Enemies deal double damage. Scores 20x with Exoskeleton Upgrade."
};
static_assert(std::size(SkullDescriptions)==std::size(SurvivalSkullNames));
bool isSkullList(const std::string& page){
    return page=="scoring-skulls"||page=="fun-skulls";
}
std::vector<unsigned> skullIds(const std::string& page){
    std::vector<unsigned> ids;
    for(unsigned i=0;i<std::size(SurvivalSkullNames);++i)
        if((SurvivalSkullMultipliers[i]==0)==(page=="fun-skulls"))ids.push_back(i);
    return ids;
}
}   // (the menu layout below is shared with the self-tests: ExplorerMenu.h)
// Main menu and Play Game: the entries sit under the title art and above the selected entry's description (its text
// starts 46 pixels above the bottom, or 84 with a controller, whose button prompts go under it). Where one column would
// only fit with its rows under 90% of their usual height (the Steam Deck's 1280x800 with a controller, 720p, 1024x768
// and smaller), the entries go in three columns, as on the Xbox 360: Left/Right move between them.
int menuReserve(bool controller){return controller?84:46;}
unsigned menuColumns(const std::string& page, int height, size_t count, bool controller){
    if(!explorerTitlePage(page)||count<4)return 1;
    const int preferredLine=std::max(20,height/27),available=height-height*71/100-menuReserve(controller);
    return available*10<int(count)*preferredLine*9?3u:1u;
}
std::pair<int, int> menuRows(const std::string& page, int height, size_t count, bool controller){
    const int preferredLine=std::max(20,height/27);   // (no upper cap: the text scales with the height, so must the rows)
    if(page=="survival")return {height/5,std::max(1,std::min(preferredLine,height/23))};
    if(isSkullList(page))return {height/5,std::max(1,std::min(preferredLine,(height*4/5-52)/int(count)))};
    if(page=="mission")return {height-96-preferredLine,preferredLine};   // clear of the description, controller prompts too
    if(!explorerTitlePage(page))return {height/5,preferredLine};

    // The title artwork extends to about 68% of the screen.
    const int top=height*71/100;
    const int available=height-top-menuReserve(controller);
    const unsigned columns=menuColumns(page,height,count,controller);
    const int line=std::max(1,std::min(preferredLine,available/std::max(1,int((count+columns-1)/columns))));
    return {top,line};
}
namespace {
int arenaPreviewHeight(int height){return height*36/100;}
std::wstring mainMenuDescription(std::wstring_view label,const std::string& continueCode){
    if(label==L"Continue"&&!continueCode.empty())return L"Continue from mission "+std::wstring(continueCode.begin(),continueCode.end())+L" with your saved equipment.";
    static constexpr std::pair<std::wstring_view,const wchar_t*> descriptions[]={
        {L"Continue",L"Return to your current game."},
        {L"Resume Game",L"Return to your current game."},
        {L"Start",L"Choose a difficulty and begin the solo campaign."},
        {L"Extermination",L"Hunt Xenomorphs with a squad of Alien Handlers across three Colony missions."},
        {L"Survival",L"Fight waves in Classic Survival or face five Queens in Queen's Revenge!"},
        {L"Custom Maps",L"Custom map support is planned for a future update."},
        {L"Multiplayer",L"Play the campaign or Survival with a friend."},
 {L"Split-screen",L"Play the campaign or either Survival mode with a friend on this PC."},
 {L"Campaign",L"All 35 missions in order, with a save of its own."},
 {L"New campaign",L"Start the split-screen campaign from the first mission."},
        {L"Online Co-Op",L"Host or join the full campaign or either Survival mode with a friend."},
        {L"Load",L"Choose an end-of-mission save and restore your equipment and progress."},
        {L"Options",L"Adjust graphics, display, audio, and controls."},
        {L"Enter Password",L"Enter an original level password or cheat code."},
        {L"Stats",L"Review campaign progress, Survival records, and achievements."},
        {L"Replays",L"Watch recorded gameplay and open its screenshots."},
        {L"Exit",L"Close Alien Trilogy and return to Windows."},
        {L"Play Game",L"Start, load or continue the campaign, Survival, Extermination or online co-op."},
        {L"Back",L"Return to the main menu."},
    };
    for(const auto& [option,description]:descriptions)if(option==label)return description;
    return {};
}
}
void ExplorerMenu::refreshReplays(){
    replayFiles.clear();
    std::error_code error;
    for(std::filesystem::directory_iterator it(replayDirectory(),error),end;!error&&it!=end;it.increment(error)){
        if(it->path().extension()!=".atr")continue;
        std::error_code fileError;
        if(it->is_regular_file(fileError)&&ExplorerReplay::hasPlayback(it->path(),it->file_size(fileError))&&!fileError)
            replayFiles.push_back(it->path());
    }
    std::sort(replayFiles.rbegin(),replayFiles.rend());
    replayIndex=0;
}
// Deletes the replay on show (or all of them) and its in-progress twin; screenshots taken from it stay.
void ExplorerMenu::deleteReplay(bool all){
    std::error_code error;unsigned removed=0;
    if(all){for(const auto& file:replayFiles)removed+=std::filesystem::remove(file,error);}
    else if(replayIndex<replayFiles.size())removed+=std::filesystem::remove(replayFiles[replayIndex],error);
    const unsigned keep=all?0:replayIndex;
    refreshReplays();replayIndex=std::min(keep,replayFiles.empty()?0u:unsigned(replayFiles.size()-1));
    if(page=="replays"&&replayFiles.empty())selection=0;
    message=removed?(all?L"All replays deleted":L"Replay deleted"):L"The replay could not be deleted";
}
void ExplorerMenu::showStats(){
    survivalRuns=readSurvivalRuns(survivalHistoryPath());
    survivalRunIndex=unlockedAchievementIndex=0;
    unlockedAchievements.clear();
    for(unsigned id=1;id<std::size(ExplorerAchievementCatalog);++id)
        if(achievements.has(id))unlockedAchievements.push_back(id);
    refreshReplays();
    enter("stats");
}
std::wstring ExplorerMenu::statsSummary()const{
    unsigned campaign=0,perfect=0,victories=0,bestWaves=0,points=0;
    std::uint64_t kills=0,deaths=0,seconds=0,ammo=0,best=0;
    for(auto id:unlockedAchievements){
        points+=ExplorerAchievementCatalog[id].points;
        campaign+=id>=1&&id<=22;
        perfect+=id>=23&&id<=44;
    }
    for(const auto& run:survivalRuns){
        kills+=run.kills;deaths+=run.deaths;seconds+=run.seconds;ammo+=run.ammo;
        victories+=run.outcome==L"Victory";best=std::max(best,run.score);
        bestWaves=std::max(bestWaves,run.waves);
    }
    return L"Campaign missions cleared  "+std::to_wstring(campaign)+L" / 22   Perfect  "+std::to_wstring(perfect)+
           L"\nSurvival runs  "+std::to_wstring(survivalRuns.size())+L"   Wins  "+std::to_wstring(victories)+
           L"\nSurvival kills  "+std::to_wstring(kills)+L"   Deaths  "+std::to_wstring(deaths)+
           L"\nAmmo used  "+std::to_wstring(ammo)+L"   Minutes played  "+std::to_wstring(seconds/60)+
           L"\nBest score  "+std::to_wstring(best)+L"   Best waves  "+std::to_wstring(bestWaves)+
           L"\nAchievements  "+std::to_wstring(unlockedAchievements.size())+L" / "+std::to_wstring(std::size(ExplorerAchievementCatalog)-1)+
           L"   Points  "+std::to_wstring(points)+L"\nSaved replays  "+std::to_wstring(replayFiles.size());
}
// ---- Player names and the Service Record ----
void ExplorerMenu::loadService(){if(servicePath.empty())servicePath=root/"decompilation/user/service.txt";service=explorer_service::load(servicePath,playerNames,&serviceRejected);if(serviceRejected&&serviceSaves)saveService();}
void ExplorerMenu::saveService()const{if(serviceSaves)explorer_service::save(servicePath,service,playerNames);}
void ExplorerMenu::askName(){if(!playerNames[0].empty())return;editName(0);history.clear();nameFirst=true;}
void ExplorerMenu::editName(unsigned target){nameTarget=target;nameText=playerNames[target];nameKey=0;nameShift=nameText.empty();nameTyped=false;nameFirst=false;enter("name-entry");}
std::wstring ExplorerMenu::displayName(unsigned id)const{return playerNames[id].empty()?L"Player "+std::to_wstring(id+1):playerNames[id];}
void ExplorerMenu::finishName(){
 const auto name=explorer_service::cleanName(nameText);
 if(name.empty()){message=L"Enter a name first.";return;}
 if(!explorer_service::nameAllowed(name)){message=L"That name is not allowed. Choose another.";return;}
 const unsigned other=1-nameTarget;
 if(!playerNames[other].empty()&&explorer_service::sameName(name,playerNames[other])){message=nameTarget?L"Player 1 already uses that name.":L"Player 2 uses that name - choose another.";return;}
 if(nameTarget==0&&!playerNames[0].empty()&&!explorer_service::find(service,name))if(auto* mine=explorer_service::find(service,playerNames[0]))mine->name=name;   /* a new name keeps your record */
 playerNames[nameTarget]=name;explorer_service::ensure(service,name);saveService();
 if(nameFirst){nameFirst=false;history.clear();page="main";selection=0;message=L"Welcome, "+name+L".";}else back();
}
namespace{constexpr wchar_t NameGrid[]=L"ABCDEFGHIJKLMNOPQRSTUVWXYZ-_.!0123456789";}
// The on-screen keyboard (a controller can't type): 4 rows of 10 keys, then Shift, Space, Delete and Done.
void ExplorerMenu::nameKeyPress(unsigned key){
 const bool special=nameKey>=40;const unsigned row=special?4:nameKey/10,col=special?(nameKey-40)*10/4+1:nameKey%10;
 if(key==VK_LEFT||key==VK_RIGHT||key==VK_UP||key==VK_DOWN)nameTyped=false;
 if(key==VK_LEFT||key==VK_RIGHT){const int step=key==VK_RIGHT?1:-1;nameKey=special?40+unsigned((int(nameKey-40)+step+4)%4):row*10+unsigned((int(col)+step+10)%10);soundEvent=0;return;}
 if(key==VK_UP){nameKey=row==0?40+std::min(3u,col*4/10):special?30+std::min(9u,col):nameKey-10;soundEvent=0;return;}
 if(key==VK_DOWN){nameKey=row==3?40+std::min(3u,col*4/10):special?std::min(9u,col):nameKey+10;soundEvent=0;return;}
 if(key==VK_BACK){if(!nameText.empty())nameText.pop_back();if(nameText.empty())nameTyped=false;message.clear();return;}
 if(key==VK_ESCAPE){if(!nameText.empty()){nameText.pop_back();message.clear();}else if(!nameFirst)back();return;}
 if(key!=VK_RETURN)return;
 soundEvent=1;
 if(nameTyped||nameKey==43){finishName();return;}
 message.clear();
 if(nameKey<40){if(nameText.size()>=explorer_service::MaxName)return;wchar_t c=NameGrid[nameKey];if(c>=L'A'&&c<=L'Z'){if(!nameShift)c=wchar_t(c-L'A'+L'a');nameShift=false;}nameText+=c;}
 else if(nameKey==40)nameShift=!nameShift;
 else if(nameKey==41){if(!nameText.empty()&&nameText.size()<explorer_service::MaxName)nameText+=L' ';}
 else if(nameKey==42){if(!nameText.empty())nameText.pop_back();}
}
void ExplorerMenu::drawNameEntry(HDC dc,int width,int height){
 const bool blink=(GetTickCount64()/400)%2;
 originalFont.box(dc,nameText+(blink&&nameText.size()<explorer_service::MaxName?L"_":L" "),RECT{0,height*21/100,width,height*29/100},height/420.,0xffffff,true);
 const int cw=std::min(width*7/100,height*9/100),ch=height*8/100,left=(width-10*cw)/2,top=height*33/100;
 for(unsigned i=0;i<44;++i){
  const int x=i<40?left+int(i%10)*cw:left+int(i-40)*cw*10/4,y=top+int(i<40?i/10:4)*ch,w=i<40?cw:cw*10/4;
  RECT cell{x+2,y+2,x+w-2,y+ch-2};
  if(i==nameKey){auto brush=CreateSolidBrush(RGB(10,65,25));FillRect(dc,&cell,brush);DeleteObject(brush);}
  std::wstring label;
  if(i<40){wchar_t c=NameGrid[i];if(c>=L'A'&&c<=L'Z'&&!nameShift)c=wchar_t(c-L'A'+L'a');label=std::wstring(1,c);}
  else label=i==40?(nameShift?L"abc":L"ABC"):i==41?L"Space":i==42?L"Delete":L"Done";
  originalFont.box(dc,label,RECT{x,y+ch/4,x+w,y+ch},height/620.,i==nameKey?0xebffeb:0x33d25a,true);
 }
 const std::wstring hint=nameFirst?L"Your name is shown to other players and keeps your Service Record. Type it, then press Enter.":L"Type a name, or pick letters, then Done.";
 originalFont.box(dc,message.empty()?hint:message,RECT{width/12,top+5*ch+ch/3,width*11/12,top+7*ch},height/760.,message.empty()?0xffffff:0xff4040,true);
}
std::wstring ExplorerMenu::serviceSummary()const{
 using namespace explorer_service;
 std::wstring text;
 if(serviceRejected)text=L"A record edited outside the game was reset.\n\n";
 if(playerNames[0].empty())return text+L"No name chosen yet.";
 ServiceRecord blank;blank.name=playerNames[0];
 const ServiceRecord* found=nullptr;for(const auto& r:service)if(sameName(r.name,playerNames[0]))found=&r;
 const auto& r=found?*found:blank;
 const unsigned next=nextRankExp(r.exp);
 auto ratio=[](unsigned k,unsigned d){const unsigned hundredths=d?k*100/d:k*100;return std::to_wstring(hundredths/100)+L"."+(hundredths%100<10?L"0":L"")+std::to_wstring(hundredths%100);};
 text+=r.name+L"\n"+rankName(r.exp)+L" / EXP "+std::to_wstring(r.exp)+L"\n"+(next==~0u?std::wstring(L"Highest rank reached"):L"Next: "+std::wstring(Ranks[rankOf(r.exp)+1].name)+L" at "+std::to_wstring(next)+L" EXP")
  +L"\n\nDeathmatch  "+std::to_wstring(r.matches)+L" played / "+std::to_wstring(r.wins)+L" won\nKills "+std::to_wstring(r.kills)+L" / Deaths "+std::to_wstring(r.deaths)+L" / K/D "+ratio(r.kills,r.deaths)
  +L"\nSuicides "+std::to_wstring(r.suicides)+L" / Best streak "+std::to_wstring(r.best)+L"\n";
 std::wstring medals;for(unsigned i=0;i<6;++i)if(r.medals[i])medals+=(medals.empty()?L"":L" / ")+std::wstring(MedalNames[i])+L" x"+std::to_wstring(r.medals[i]);
 return text+L"\nMedals: "+(medals.empty()?std::wstring(L"none yet"):medals);
}
std::wstring ExplorerMenu::leaderboardSummary()const{
 using namespace explorer_service;
 std::vector<const ServiceRecord*> order;for(const auto& r:service)order.push_back(&r);
 std::stable_sort(order.begin(),order.end(),[](auto a,auto b){return a->exp!=b->exp?a->exp>b->exp:a->wins>b->wins;});
 if(order.empty())return L"No Deathmatch players on this PC yet.";
 std::wstring text=L"Players on this PC, by experience\n\n";
 for(unsigned i=0;i<order.size()&&i<10;++i){const auto& r=*order[i];text+=std::to_wstring(i+1)+L". "+r.name+L" / "+rankName(r.exp)+L" / "+std::to_wstring(r.exp)+L" EXP / "+std::to_wstring(r.wins)+L" wins\n";}
 return text;
}
std::vector<std::wstring> ExplorerMenu::rows()const{
 if(page=="colony isolation")return exterminationSaved?std::vector<std::wstring>{L"Continue Extermination - Level "+(exterminationSaved==4?std::wstring(L"3: Queen's Lair"):std::to_wstring(exterminationSaved)),L"Play Extermination",L"Load Extermination",L"Back"}:std::vector<std::wstring>{L"Play Extermination",L"Load Extermination",L"Back"};
 if(page=="extermination load"||page=="extermination save")return {exterminationSlot(0),exterminationSlot(1),exterminationSlot(2),L"Back"};
 if(page=="replays"){const std::wstring record=recordReplays?L"Record replays: On":L"Record replays: Off";
  return replayFiles.empty()?std::vector<std::wstring>{record,L"Back"}:std::vector<std::wstring>{L"Watch Replay",L"Screenshots",L"Older Replay",L"Newer Replay",L"Delete Replay",L"Delete All Replays",record,L"Back"};}
 if(page=="replay-delete"||page=="replays-delete-all")return {L"No",L"Yes"};
 if(page=="stats")return {L"Unlocked Achievements",L"All Achievements",L"Survival Run History",L"Service Record",L"Leaderboard",L"Back"};
 if(page=="service-record")return {playerNames[0].empty()?L"Choose a name":L"Change name",L"Back"};
 if(page=="leaderboard")return {L"Back"};
 if(page=="name-entry")return {};
 if(page=="unlocked achievements")return unlockedAchievements.empty()?std::vector<std::wstring>{L"Back"}:std::vector<std::wstring>{L"Previous achievement",L"Next achievement",L"Back"};
 if(page=="achievements")return {L"Previous achievement",L"Next achievement",L"Back"};
 if(page=="survival")return {std::wstring(L"Arena: ")+SurvivalArenaNames[survivalArena],L"Xeno Skulls",L"Play Classic Survival",L"Play Queen's Revenge!"};
 if(page=="survival-skulls")return {L"Scoring Skulls",L"Fun Skulls",L"Back"};
 if(isSkullList(page)){
  std::vector<std::wstring> rows;
  for(unsigned i:skullIds(page)){
   const auto multiplier=SurvivalSkullMultipliers[i];
   rows.push_back(std::wstring(SurvivalSkullNames[i])+L"  "+((survivalSkulls&(1u<<i))?L"ON":L"OFF")
       +(multiplier?L"  "+std::to_wstring(multiplier)+L"x":L"  No score"));
  }
  rows.push_back(L"Back");return rows;
 }
 if(page=="survival-history")return {L"Previous run",L"Next run",L"Back"};
 if(page=="survival results")return {L"Main menu"};
 if(page=="coop")return {L"Host game",L"Host IP: "+coopAddress,coopInvitation.empty()?L"Paste invitation code":L"Invitation code: pasted",L"Join game",(coopMode>=3?L"Kill limit: "+std::to_wstring((coopMode==4?std::array{10,25,40,50}:std::array{5,10,15,25})[versusLimit%4]):std::wstring(L"Difficulty: ")+Difficulty[coopDifficulty]),L"TCP port: "+coopPort,std::array{L"Mode: Campaign",L"Mode: Classic Survival",L"Mode: Queen's Revenge!",L"Mode: Deathmatch",L"Mode: Team Deathmatch"}[coopMode%5],coopMode>=3?L"Map: "+(versusMapName?versusMapName(versusMap):std::to_wstring(versusMap+1)):std::wstring(L"Arena: ")+SurvivalArenaNames[survivalArena],coopUpnp?L"Router port: Open automatically (UPnP)":L"Router port: I forward it myself",L"Back"};
 if(page=="coop-lobby"){const std::wstring team=coopTeam?L"Team: Blue":L"Team: Red",character=L"Character: "+std::wstring(characterName(coopCharacter));   /* Deathmatch: a team (Team Deathmatch) and a character */
  std::vector<std::wstring> list{coopHost?L"Start session":coopReady?L"Ready - waiting":L"Ready"};if(coopHost)list.push_back(L"Copy invitation code");if(coopMode==4)list.push_back(team);if(coopMode>=3)list.push_back(character);list.push_back(L"Leave lobby");return list;}
 if(page=="coop-pause")return {L"Resume Game",L"Scores",L"Options",L"Exit to main menu"};
 if(page=="coop-scores")return {L"Back"};
 if(page=="coop-results"){if(coopFinished)return {splitSession?L"Return to main menu":L"Return to co-op lobby"};return {L"Continue",L"Scores",splitSession?L"Exit to main menu":L"Disconnect"};}
 if(page=="pause"&&exterminationGame)return {L"9mm Pistol",L"Shotgun",L"Flamethrower",L"Pulse Rifle",L"Smart Gun",L"Batteries",L"Mission",L"Restart Mission",L"Save Game",L"Load Game",L"Options",L"Exit to main menu",L"Exit Game"};
 if(page=="pause"){std::vector<std::wstring> r{L"9mm Pistol",L"Shotgun",L"Flamethrower",L"Pulse Rifle",L"Smart Gun",L"Batteries",L"Mission",L"Restart Mission"};if(saveAnywhere&&stateAllowed){r.push_back(L"Save State");r.push_back(L"Load State");}r.insert(r.end(),{L"Load Game",L"Options",L"Exit to main menu",L"Exit Game"});return r;}
 if(page=="state save"||page=="state load")return {stateSlot(0),stateSlot(1),stateSlot(2),L"Back"};
 if(page=="unsaved")return {L"Save game",progressSaved?L"Continue game":L"Continue without saving"};
 if(page=="main"){
  std::vector<std::wstring> rows;
  if(hasGame||continueSlot>=0)rows.push_back(L"Continue");
  rows.push_back(L"Play Game");
  if(!hasGame)rows.insert(rows.end(),{L"Stats",L"Replays"});
  rows.insert(rows.end(),{L"Options",L"Exit"});
  return rows;
 }
 if(page=="multiplayer")return {L"Online Co-Op",L"Split-screen",L"Back"};   /* Play Game > Multiplayer */
 if(page=="split")return {L"Campaign",L"Survival",L"Deathmatch",L"Back"};
 if(page=="split-versus"){static const unsigned limits[]={5,10,15,25};return {L"Player 2: "+(playerNames[1].empty()?std::wstring(L"Guest"):playerNames[1]),L"Map: "+(versusMapName?versusMapName(versusMap):std::to_wstring(versusMap+1)),L"Kill limit: "+std::to_wstring(limits[versusLimit%4]),L"Start",L"Back"};}   /* Multiplayer > Split-screen */
 if(page=="split-campaign"){auto line=splitSaveLine?splitSaveLine():std::wstring();if(line.empty())return {L"New campaign",L"Back"};return {line,L"New campaign",L"Back"};}
 if(page=="split-difficulty")return {Difficulty[0],Difficulty[1],Difficulty[2],L"Back"};
 if(page=="play"){   // the ways into a game, off the main menu so it fits 1280x800 (the Steam Deck)
  std::vector<std::wstring> rows{L"Start",L"Load",L"Survival"};
  if(!hasGame&&isolationUnlocked())rows.push_back(L"Extermination");
  rows.insert(rows.end(),{L"Multiplayer",L"Enter Password"});
  if(cheatsUnlocked&&!hasGame&&!coopSession)rows.push_back(L"Cheats");   // on the front end, Cheats sits here; in a game, in Options
  rows.push_back(L"Back");
  return rows;
 }
 if(page=="assessment"){if(!assessmentPassed)return {L"Retry Mission",L"Quit Game"};return {L"Continue game",L"Save game"};}
 if(page=="cheats"&&coopSession)return {L"Cheats unavailable in co-op",L"Back"};
 if(page=="cheats")return {godMode?L"Player indestructible: On":L"Player indestructible: Off",infiniteAmmo?L"Unlimited ammunition: On":L"Unlimited ammunition: Off",L"Gimme weapons",L"Starting level: "+std::to_wstring(startLevel+1),rocketMan?L"Rocket Man: On":L"Rocket Man: Off",chipmunk?L"Chipmunk mode: On":L"Chipmunk mode: Off",explodingCorpses?L"Exploding corpses: On":L"Exploding corpses: Off",recoilOverdrive?L"Recoil overdrive: On":L"Recoil overdrive: Off",knockbackParty?L"Knockback party: On":L"Knockback party: Off",noClip?L"No clipping: On":L"No clipping: Off",L"Back"};
 if(page=="password")return {L"Enter",L"Back"};
 if(page=="options"){std::vector<std::wstring> r{L"Display",L"Graphics",L"Volume",L"Controls",(difficultyLocked||coopSession)?L"Difficulty (Locked)":L"Difficulty",freeLook?L"Free look: On":L"Free look: Off",L"Modern Enhancements"};if(cheatsUnlocked&&!coopSession&&hasGame)r.push_back(L"Cheats");   // in a game, once unlocked (on the front end it is on Play Game)
 r.insert(r.end(),{L"Language: "+ExplorerLanguage::current().name(),L"Credits",L"Back"});   // the rows are handled by their labels, as Cheats moves the ones after it
 return r;}
 if(page=="controller")return {controllerEnabled?L"Controller: On":L"Controller: Off",L"Horizontal sensitivity: "+std::to_wstring(controllerSensitivity),L"Vertical sensitivity: "+std::to_wstring(controllerSensitivityY),controllerInvert?L"Invert look: On":L"Invert look: Off",L"Stick deadzone: "+std::to_wstring(controllerDeadzone)+L"%",controllerVibration?L"Vibration: "+std::to_wstring(controllerVibration)+L"%":L"Vibration: Off",std::array{L"Hit vibration: Off",L"Hit vibration: Light",L"Hit vibration: Strong"}[hitVibration],L"Remap buttons",L"Test vibration",L"Restore controller defaults",controllerName,L"Back"};
 if(page=="controller-bindings"){std::vector<std::wstring> rows;for(unsigned i=0;i<controllerBindings.size();++i)rows.push_back(std::wstring(PadActions[i])+L": "+explorerButtonName(controllerBindings[i],playstationPrompts));rows.push_back(L"Restore default layout");rows.push_back(L"Back");return rows;}
 if(page=="volume")return {L"Sound Effects: "+std::to_wstring(sfx)+L"%",L"Disc Music: "+std::to_wstring(music)+L"%",headphoneAudio?L"Spatial audio: Headphones":L"Spatial audio: Stereo",L"Back"};
 if(page=="controls"){std::vector<std::wstring> r;for(unsigned row=0;row<bindingRows();++row){const unsigned i=bindingAt(row);r.push_back(std::wstring(Actions[i])+L": "+keyName(bindings[i]));}r.push_back(L"Mouse sensitivity: "+sensitivityText(sensitivity));r.push_back(invert?L"Invert mouse: On":L"Invert mouse: Off");r.push_back(L"Restore defaults");r.push_back(L"Controller settings");r.push_back(L"Back");return r;}
 if(page=="difficulty")return {Difficulty[0],Difficulty[1],Difficulty[2],reducedPain?L"Enemy flinching: Reduced":L"Enemy flinching: Original",L"Back"};
 if(page=="new-difficulty")return {Difficulty[0],Difficulty[1],Difficulty[2],L"Death March",L"Back"};
 if(page=="new-mode")return {L"Normal game",L"Randomised",L"Back"};
 if(page=="new-random"){auto on=[&](unsigned bit){return (randomShuffle&bit)!=0;};const std::wstring seed=randomSeedEditing?randomSeedText+L"_":randomSeedChoice?std::to_wstring(randomSeedChoice):L"Random";
  return {!on(RandomEnemies)?L"Enemies: Original":on(RandomAliens)&&on(RandomHumans)?L"Enemies: Facehuggers only":on(RandomAliens)?L"Enemies: Aliens only":on(RandomHumans)?L"Enemies: Humanoids only":L"Enemies: Shuffled",on(RandomItems)?L"Items: Shuffled":L"Items: Original",on(RandomOrder)?L"Level order: Shuffled":L"Level order: Original",
   on(RandomWeapons)?L"Starting weapons: All four":L"Starting weapons: Original",on(RandomQueen)?L"Praetorian mini-boss: On":L"Praetorian mini-boss: Off",on(RandomElitesMany)?L"Elite squads: Many":on(RandomElitesSome)?L"Elite squads: Some":L"Elite squads: Off",std::array{L"Enemy speed: Original",L"Enemy speed: Fast",L"Enemy speed: Slow",L"Enemy speed: Mixed"}[(randomShuffle>>9)&3],L"Seed: "+seed,L"Start game",L"Back"};}
 if(page=="picture"){auto value=[](int v){return v>0?L"+"+std::to_wstring(v):std::to_wstring(v);};
  return {L"Brightness: "+std::to_wstring(brightness)+(brightness==5?L" (original)":L""),L"Contrast: "+value(contrast),L"Gamma: "+value(gamma),L"Highlights: "+value(highlights),L"Midtones: "+value(midtones),L"Shadows: "+value(shadows),L"HUD opacity: "+std::to_wstring(hudOpacity)+L"%"+(hudOpacity==100?L" (original)":hudOpacity==0?L" (hidden)":L""),L"OK"};}
 if(page=="modern")return {L"Visuals",L"HUD",L"Gameplay",L"Back"};
 if(page=="graphics"||page=="display"||modernPage(page)){const std::vector<std::wstring> all{std::array{L"Display: Windowed",L"Display: Borderless fullscreen",L"Display: Fullscreen"}[displayMode],std::wstring(L"Resolution: ")+ExplorerResolutions[resolution].label,renderQuality?L"Rendering: Full resolution":L"Rendering: Performance",std::wstring(L"Graphics API: ")+std::array<const wchar_t*,4>{L"DirectX 11",L"DirectX 12",L"Vulkan",L"Software"}[renderer],L"Field of view: "+std::to_wstring(fov)+L" degrees",std::wstring(L"Aspect ratio: ")+ExplorerAspects[aspect].label,frameLimit?L"Frame rate: "+std::to_wstring(frameLimit)+L" FPS":L"Frame rate: Unlimited",vsync?L"Vertical sync: On":L"Vertical sync: Off",renderer==3?L"Antialiasing: Off (GPU only)":antialiasing?L"Antialiasing: "+std::to_wstring(antialiasing)+L"x MSAA":L"Antialiasing: Off",L"Monitor: "+(monitors.empty()?std::wstring(L"Primary display"):monitors[explorerMonitorIndex(monitors,monitorDevice)].label),renderer==3?L"Texture filtering: Nearest (software)":textureFiltering==2?L"Texture filtering: Anisotropic":textureFiltering?L"Texture filtering: Bilinear":L"Texture filtering: Nearest (original)",performanceDisplay?L"Performance display: On (F10)":L"Performance display: Off (F10)",std::array{L"Crosshair: Off",L"Crosshair: Static",L"Crosshair: Reactive"}[crosshair],damageFlash?L"Damage flash: On":L"Damage flash: Off",hdTextures?L"HD textures: On":L"HD textures: Off",L"Brightness",std::array{L"Draw distance: Original",L"Draw distance: Far",L"Draw distance: Farther",L"Draw distance: Farthest"}[std::min(drawDistance,3u)],bulletRangeMatchesDraw?L"Bullet range: Match draw distance":L"Bullet range: Original",std::array{L"CRT filter: Off",L"CRT filter: Game",L"CRT filter: Map",L"CRT filter: Both"}[std::min(crtFilter,3u)],originalWeaponSwitch?L"Weapon switch: Original":L"Weapon switch: Fast",reloadKeepsRounds?L"Reload: Keep rounds":L"Reload: Original",levelFades?L"Level fades: On":L"Level fades: Off",saveAnywhere?L"Save anywhere: On":L"Save anywhere: Off",std::array{L"Bullet speed: Original",L"Bullet speed: Fast",L"Bullet speed: Instant"}[std::min(bulletSpeed,2u)],alwaysRun?L"Always run: On":L"Always run: Off",fullSpeedStrafe?L"Strafing: Full speed":L"Strafing: Original",dumpTextures?L"Dump textures: On":L"Dump textures: Off",shotAimCrosshair?L"Shot aim: Crosshair":L"Shot aim: Original",hudBackingHidden?L"HUD backing: Hidden":L"HUD backing: Original",itemTimers?L"Item timers: On":L"Item timers: Off",mapAlways?L"Map: Always":L"Map: Original",minimap?L"Minimap: On":L"Minimap: Off",std::array{L"Render resolution: Full",L"Render resolution: 1/2",L"Render resolution: 1/3",L"Render resolution: 1/4",L"Render resolution: 1/6",L"Render resolution: Original (240 lines)"}[std::min(retroResolution,5u)],integerScaling?L"Integer scaling: On":L"Integer scaling: Off",ps1Wobble?L"PS1 wobble: On":L"PS1 wobble: Off",sway?L"Camera Sway: Sway and bob":headBob?L"Camera Sway: Bob only":L"Camera Sway: Off",ps1Dither?L"PS1 dithering: On":L"PS1 dithering: Off",scanlines?L"Scanlines: On":L"Scanlines: Off",L"Scanline strength: "+std::to_wstring(scanlineStrength)+L"%",bloomStrength?std::wstring(L"Bloom: ")+std::to_wstring(bloomStrength)+L"%":std::wstring(L"Bloom: Off"),std::array{L"Supersampling: Off",L"Supersampling: 1.5x",L"Supersampling: 2x"}[renderScale],ssao?std::wstring(L"Ambient occlusion: ")+std::to_wstring(ssao)+L"%":std::wstring(L"Ambient occlusion: Off")};std::vector<std::wstring> r;for(auto id:settingIds())r.push_back(all[id]);r.push_back(L"Back");return r;}
 if(page=="load"||page=="save")return {slot(0),slot(1),slot(2),L"Back"};
 if(page=="confirm"||page=="new-confirm"||page=="restart-confirm")return {L"No",L"Yes"};return {L"Back"};
}
std::wstring ExplorerMenu::optionDescription(std::wstring_view label)const{
 if(explorerTitlePage(page))return mainMenuDescription(label,hasGame?std::string{}:continueCode);
 if(page=="results")return resultsReady()?L"Continue to the mission result options.":L"Reveal the full mission statistics.";
 if(page=="credits")return L"Scroll to see the credits: Alien Trilogy: Enhanced Version, then the original game.";
 if(isSkullList(page)){
  const auto ids=skullIds(page);
  if(selection<ids.size())return SkullDescriptions[ids[selection]];
 }
 if(page=="colony isolation"&&label==L"Back")return L"Return to the main menu.";
 if(page=="extermination load")return label==L"Back"?L"Return to the previous menu.":L"Play the Extermination level saved in this slot.";
 if(page=="extermination save")return label==L"Back"?L"Return to the previous menu.":L"Save this Extermination level to this slot (you restart it from its beginning).";
 if(page=="pause"&&exterminationGame&&(label==L"Save Game"||label==L"Load Game"))return label==L"Save Game"?L"Save this Extermination level to one of Extermination's own slots.":L"Load a level from Extermination's own save slots.";
 if(label==L"Load Extermination")return L"Play an Extermination level from one of its three save slots.";
 if(label==L"Back"&&page=="mission"&&missionScrollMax)return L"Scroll the briefing with Up/Down or the mouse wheel.";
 if(label==L"Back")return page=="map"?L"Enter or the wheel: zoom in and out. Arrows: move the close-up, or turn the map. Escape: close the map.":L"Return to the previous menu.";
 if(page=="controls"&&selection<bindingRows())return L"Choose a new keyboard or mouse input for this action.";
 if(page=="controller-bindings"&&selection<controllerBindings.size())return L"Assign a different controller input to this action.";
 if(page=="load")return L"Load campaign progress and equipment from this slot.";
 if(page=="save")return L"Save the next mission and your carried equipment to this slot.";
 if(page=="difficulty"&&selection<3&&(difficultyLocked||coopSession))return L"Difficulty stays locked for the current campaign.";
 if(page=="new-confirm")return selection?L"Replace the current mission and choose a difficulty for a new campaign.":L"Keep your current campaign.";
 if(page=="restart-confirm")return selection?L"Restart this mission from its entrance.":L"Keep playing from your current position.";
 if(page=="replay-delete")return selection?L"Delete this replay for good. Its screenshots are kept.":L"Keep this replay.";
 if(page=="replays-delete-all")return selection?L"Delete every replay for good. Screenshots are kept.":L"Keep your replays.";
 if(page=="confirm")return selection?L"Close the game. Progress since your last save will be lost.":L"Cancel and return to the previous screen.";
 if(page=="coop-results"&&label==L"Continue")return L"The host advances after a pass or retries a failed mission.";
 if(page=="coop"&&selection==2)return L"Paste the invitation code shared by the host.";
 if(page=="coop"&&selection==8)return L"When you host, ask your router (UPnP) to open the TCP port, and close it again afterwards.";
 if(page=="coop"&&selection==4)return L"Set the difficulty for the next hosted campaign.";
 if(page=="controller"&&selection==10)return L"Shows the currently detected controller.";
 if(page=="unsaved")return selection==0?L"Choose a slot for your mission progress and equipment.":progressSaved?L"Proceed to the next mission.":L"Your progress is not saved. Quitting before your next save loses this mission.";
 if(page=="state save")return selection<3?L"Save the game exactly as it is now to this slot.":L"Return to the previous menu.";
 if(page=="state load")return selection<3?L"Return to the moment saved in this slot.":L"Return to the previous menu.";
 if(page=="pause"&&label==L"Save State")return L"Save the game exactly as it is now.";
 if(page=="pause"&&label==L"Load State")return L"Return to a moment you saved.";
 if(page=="pause"&&selection<5)return L"Inspect this weapon and equip it if you own it.";
 if(auto shared=mainMenuDescription(label==L"Load Game"?L"Load":label==L"Exit Game"?L"Exit":label,continueCode);!shared.empty())return shared;

 static constexpr std::pair<std::wstring_view,const wchar_t*> descriptions[]={
  {L"Play Extermination",L"Clear three Colony decks, recover crew ID tags and defeat the Queen."},
  {L"Continue Extermination",L"Pick up from the Extermination level you reached (its own save, apart from the story and co-op)."},
  {L"Play Classic Survival",L"Survive ten waves and defeat the final Queen in the selected arena."},
  {L"Arena: ",L"Cycle between Colony Hive, Foundry Lair, and Derelict Lair."},
  {L"Play Queen's Revenge!",L"Start with all five weapons and defeat five Queens in one wave."},
  {L"Xeno Skulls",L"Choose modifiers for your next Survival run."},
  {L"Scoring Skulls",L"Increase the challenge for a higher final score."},
  {L"Fun Skulls",L"Change the rules for fun and disable scoring for the run."},
  {L"Previous run",L"View an older Survival run."},{L"Next run",L"View a more recent Survival run."},
  {L"Unlocked Achievements",L"Browse the achievements you have earned."},
  {L"All Achievements",L"Browse the full achievement list and its requirements."},
  {L"Survival Run History",L"Review kills, accuracy, waves, and score for each recorded run."},
  {L"Previous achievement",L"View the previous achievement in this list."},
  {L"Next achievement",L"View the next achievement in this list."},
  {L"Watch Replay",L"Play the selected recorded mission or Survival run."},
  {L"Screenshots",L"Open the screenshot folder for this replay."},
  {L"Older Replay",L"Select an older recording."},{L"Newer Replay",L"Select a more recent recording."},
  {L"Host game",L"Open a lobby using the selected mode and arena."},{L"Mode: ",L"Choose the campaign or a Survival mode."},
  {L"Host IP: ",L"Enter the host's IP address before joining."},
  {L"Join game",L"Connect using the host's address, TCP port, and invitation code."},
  {L"TCP port: ",L"Set the connection port. Both players must use the same port."},
  {L"Start session",L"Start the selected mode once your teammate is ready."},
  {L"Copy invitation code",L"Copy the session invitation to share with your teammate."},
  {L"Leave lobby",L"Close your connection and return to the main menu."},
  {L"Ready - waiting",L"You are ready. The host can start the campaign."},
  {L"Ready",L"Tell the host you are ready to play."},
  {L"Scores",L"View the team's points, kills, and deaths."},
  {L"Return to co-op lobby",L"Return to the lobby with your teammate after the campaign."},
  {L"Disconnect",L"Leave the co-op session and return to the main menu."},
  {L"Batteries",L"Check available batteries and use one on a nearby compatible panel."},
  {L"Mission",L"Review mission objectives and the map."},
  {L"Restart Mission",L"Start this mission again from its entrance, with the equipment you brought into it."},
  {L"Exit to main menu",L"End the current session and return to the title screen."},
  {L"Main menu",L"Return to the title screen."},
  {L"Retry Mission",L"Restart the failed mission from its entrance."},
  {L"Quit Game",L"Open the confirmation to quit Alien Trilogy."},
  {L"Continue game",L"Proceed to the next mission."},
  {L"Save game",L"Choose a slot for your mission progress and equipment."},
  {L"Volume",L"Adjust sound effects, music, and headphone audio."},
  {L"SFX and music",L"Adjust sound effects, music, and headphone audio."},
  {L"Controls",L"Set keyboard, mouse, and controller inputs."},
  {L"Difficulty (Locked)",L"Difficulty stays locked for the current campaign."},
  {L"Difficulty",L"Choose the default difficulty for a new campaign."},
  {L"Camera Sway",L"Sway and bob tilts the camera from side to side with each step, as the original does. Bob only keeps the up and down bob. Off holds the camera still."},
  {L"Display",L"Set the display mode, resolution, monitor, frame rate and brightness."},
  {L"Graphics",L"Set rendering, the graphics API, antialiasing and texture filtering."},
  {L"Modern Enhancements",L"Optional modern changes: field of view, crosshair, weapon switching, HD textures and more."},
  {L"Visuals",L"Field of view, draw distance, the CRT filter, HD textures and level fades."},
  {L"HUD",L"Crosshair, damage flash, the HUD backing, item timers and the map."},
  {L"Gameplay",L"Running, strafing, weapon switching, reloads, saving and how your shots fly."},
  {L"Credits",L"Read the credits for Alien Trilogy: Enhanced Version and the original game."},
  {L"Cheats unavailable in co-op",L"Cheats are disabled during online co-op."},
  {L"Cheats",L"Manage the cheats unlocked by password."},
  {L"Player indestructible: ",L"Toggle protection from damage."},
  {L"Unlimited ammunition: ",L"Toggle unlimited ammunition."},
  {L"Gimme weapons",L"Grant all weapons."},
  {L"Starting level: ",L"Choose which mission a new campaign starts on."},
  {L"Rocket Man: ",L"Every gun fires grenades, using its own ammunition."},
  {L"Chipmunk mode: ",L"Sound effects and voices play fast and squeaky."},
  {L"Exploding corpses: ",L"Enemies blow up when they die. Stand well back."},
  {L"Recoil overdrive: ",L"Every shot shoves you backwards. The shotgun sends you flying."},
  {L"Knockback party: ",L"Anything you hit goes flying. Try it with Recoil overdrive."},
  {L"No clipping: ",L"Walk through walls and closed doors."},
  {L"Enter",L"Submit the entered level password or cheat code."},
  {L"Controller: ",L"Enable or disable controller input."},
  {L"Horizontal sensitivity: ",L"Adjust how fast the right stick turns the camera."},
  {L"Vertical sensitivity: ",L"Adjust how fast the right stick looks up and down."},
  {L"Invert look: ",L"Reverse vertical camera movement on the right stick."},
  {L"Stick deadzone: ",L"Set how far a stick must move before it responds."},
  {L"Vibration: ",L"Adjust controller rumble strength."},
  {L"Remap buttons",L"Choose a controller input for each action."},
  {L"Test vibration",L"Play a short rumble on the connected controller."},
  {L"Restore controller defaults",L"Reset controller settings and bindings."},
  {L"Restore default layout",L"Reset controller bindings to the default layout."},
  {L"Sound Effects: ",L"Adjust the volume of effects, weapons, and menu sounds."},
  {L"Disc Music: ",L"Adjust the volume of the original soundtrack."},
  {L"Spatial audio: ",L"Switch between headphone spatial audio and stereo."},
  {L"Mouse sensitivity: ",L"Adjust how fast the camera turns when you move the mouse. Go below 1.0 for high-DPI mice."},
  {L"Invert mouse: ",L"Reverse vertical mouse look."},
  {L"Restore defaults",L"Reset the controls to their default settings."},
  {L"Controller settings",L"Adjust controller aim, vibration, and button bindings."},
  {L"Normal game",L"The campaign as the original made it."},
  {L"Randomised",L"Shuffle the enemies, items and level order. Choose what gets shuffled, and the seed, on the next page."},
  {L"Enemies: ",L"Shuffled: each enemy becomes a random kind, alien or human. Aliens only or Humanoids only: every one becomes an alien, or a guard, soldier, synthetic or handler. Facehuggers only: every one becomes a facehugger, and every crate hides one more. No Queens in normal levels, and missions change to match. Original: as the original put them."},
  {L"Items: ",L"Shuffled: weapons, ammunition, health, armour and equipment swap places. ID tags only go where you can always reach them, and batteries never move. Original: items stay put."},
  {L"Level order: ",L"Shuffled: levels come in a random order inside their own section (Colony, Prison, Bone Ship). Boss levels and bonus stages stay where they are. Original: the usual order."},
  {L"Starting weapons: ",L"All four: the shotgun, pulse rifle, flamethrower and smartgun are all in the first level you play. Original: weapons turn up where the level puts them."},
  {L"Praetorian mini-boss: ",L"On: each level with room for her gets a Praetorian, the Queen's black-skinned guardian, in place of one of its enemies (two in the biggest levels). Big and fast, but far easier to kill than the Queen. Never in the Queen's own lairs. Off: no Praetorians."},
  {L"Elite squads: ",L"Off: no elites. Some or Many: each level rolls a chance (Some 5%, Many 15%) that a pair of black-clad alien handlers comes hunting you once, at a random time, arriving out of sight. The next level rolls again. Elites run as fast as the aliens, never stop hunting, take far more punishment, fire four times as often (rounds that take 3 health, and a good chance any shot is a pulse rifle grenade), and drop ammunition for the gun you're shortest on. They don't count towards kills."},
  {L"Enemy speed: ",L"How fast enemies move. Slow: three quarters of their usual speed. Fast: half as fast again. Mixed: each enemy gets its own speed, from slow to fast. Original: as the level made them. Their attacks are unchanged."},
  {L"Seed: ",L"Random: every game gets a new layout. Press Enter to type a seed, so you can play a layout again or share it; the same seed and settings give the same game. Left or Right sets it back to Random."},
  {L"Start game",L"Begin the Randomised campaign with these settings."},
  {L"Acid Reign",L"Select the easiest campaign difficulty."},
  {L"Raging Terror",L"Select the standard campaign difficulty."},
  {L"Xenomania",L"Select the hardest campaign difficulty."},
  {L"Death March",L"Xenomania with no HUD: no health, ammo or tracker on screen, only your gun. Enemies move 1.5x faster."},
  {L"Display: ",L"Switch between windowed, borderless fullscreen, and fullscreen."},
  {L"Resolution: ",L"Choose the game's display resolution."},
  {L"Rendering: ",L"Choose full-resolution rendering or reduce rendering cost in Performance mode."},
  {L"Graphics API: ",L"Choose a renderer. Restart the game to apply the change."},
  {L"Field of view: ",L"Adjust how much of the world is visible. HUD size stays the same."},
  {L"Aspect ratio: ",L"Choose the shape of the gameplay area."},
  {L"Frame rate: ",L"Set a maximum frame rate or allow unlimited FPS."},
  {L"Vertical sync: ",L"Sync presentation to the monitor to reduce tearing."},
  {L"Antialiasing: ",L"Smooth geometry edges with MSAA on a GPU renderer."},
  {L"Monitor: ",L"Choose which monitor displays the game."},
  {L"Texture filtering: ",L"Choose sharp original pixels, smoother bilinear textures or anisotropic filtering (keeps textures sharp at a distance)."},
  {L"Supersampling: ",L"Render the world at 1.5x or 2x the window's resolution, then scale it down: smoother edges and texture detail (on top of MSAA)."},
  {L"Ambient occlusion: ",L"Darken the corners and creases where geometry meets, using the world's depth (a screen-space ambient occlusion pass)."},
  {L"Render resolution: ",L"Draw the 3D world at a whole fraction of the screen for a chunkier look, every pixel the same size; the HUD stays sharp. Original draws 240 lines, as the PlayStation did."},
  {L"Integer scaling: ",L"With Original render resolution, enlarge the picture by a whole number so every pixel is the same size, with black borders."},
  {L"Scanlines: ",L"Dark lines between the original's 240, as an OSSC shows the PlayStation's picture on a modern screen. No tube curve or colour stripes: for those, use the CRT filter."},
  {L"Scanline strength: ",L"How dark the gaps between scanlines are: 10% is faint, 100% black."},
  {L"Bloom: ",L"A soft glow around the brightest parts of the world, like light bleeding on a CRT. 0% is off."},
  {L"PS1 dithering: ",L"Shade with the PlayStation's 4x4 dither pattern in 15-bit colour, for its grainy, cross-hatched gradients. The HUD stays clean."},
  {L"PS1 wobble: ",L"Snap corners to the PlayStation's pixel grid and map textures without perspective, so polygons jitter and warp as on the original."},
  {L"Performance display: ",L"Show or hide FPS and frame time. You can also press F10."},
  {L"Language: ",L"Choose the language the game is shown in. Language packs go in the languages folder."},
  {L"Hit vibration: ",L"Rumble when you are hurt: Strong follows the damage, Light is a fixed short pulse."},
  {L"Free look: ",L"Look up and down with the mouse or right stick. Off is the original: hold Look (hold) and use Forward/Back."},
  {L"Weapon switch: ",L"Original lowers the gun out of view and raises the next one, as the original. Fast swaps at once."},
  {L"Level fades: ",L"Fade in as a level starts, and turn round in the lift as it fades out at the exit. Off loads at once."},
  {L"Record replays: ",L"Record each mission and Survival run to watch later from this page. Off saves disk space."},
  {L"Enemy flinching: ",L"Reduced: enemies flinch on one hit in four instead of every hit, so steady fire can't keep them stunned. Damage is unchanged."},
  {L"Always run: ",L"Run without holding Sprint. Holding Sprint then walks instead."},
  {L"Strafing: ",L"Original: as on the PlayStation, pressing left or right while moving forward slows you to half speed. Full speed: you keep your forward speed at an angle. Strafing straight sideways and walking backwards stay at half speed."},
  {L"Bullet range: ",L"Original: your shots stop hitting at the original fade distance. Match draw distance: they reach as far as you can see. Off in online co-op."},
  {L"Bullet speed: ",L"How fast your own rounds fly. Original: as on the PlayStation. Fast: twice as fast. Instant: they hit at once. Range and damage stay the same; enemy shots, grenades and the flamethrower are unchanged. Off in online co-op."},
  {L"Minimap: ",L"A square map in the top-left corner that turns with you, like a small pause map: under mist where you haven't been, unless you have the Auto Mapper or Map: Always. Pickup messages move down below it."},
  {L"Map: ",L"Original: as on the PlayStation, the map (Pause > Mission, or the Auto Mapper key) is under mist that clears as you explore, and the level's Auto Mapper shows it all. Always: the whole level's map is there from the start."},{L"Item timers: ",L"On: while acid boots, the shoulder lamp or night vision goggles are working, the HUD shows how long each has left, under Charge and Armor. Off: as on the PlayStation, nothing shows how long they last."},{L"HUD backing: ",L"Original: the health and ammo panels have their dark backing, as on the PlayStation. Hidden: only the numbers and bars are drawn, so you see the game behind them."},{L"Shot aim: ",L"Original: as on the PlayStation, your rounds leave from below your eye, so at a distance they hit enemies' legs. Crosshair: they leave from eye height and fly through the middle of the screen, so they hit what you aim at. Off in online co-op."},
  {L"Draw distance: ",L"How far the levels stay lit before fading to black. Original is the original game's short fade."},
  {L"CRT filter: ",L"Scanlines and a tube's soft edges over the game, the Auto Mapper or both, like an old TV."},
  {L"Reload: ",L"Original: reloading early throws away the rounds left in the clip. Keep rounds: they stay, and the clip is topped up."},
  {L"Save anywhere: ",L"Save and load the campaign at any moment from the pause menu (F5 saves, F8 loads). Off keeps the original saving."},
  {L"Damage flash: ",L"Flash the edges of the screen red when you are hurt. Off keeps the original look."},
  {L"Brightness: ",L"Make the levels lighter or darker. 5 is the original; the HUD stays as it is."},
  {L"Contrast: ",L"Stretch or soften the difference between dark and light. 0 is the original."},
  {L"Gamma: ",L"Lift or deepen the middle of the range without touching black and white. 0 is the original."},
  {L"Highlights: ",L"Brighten or dim the lightest parts. 0 is the original."},
  {L"Midtones: ",L"Brighten or dim the middle shades. 0 is the original."},
  {L"Shadows: ",L"Lift or deepen the darkest parts. 0 is the original."},
  {L"HUD opacity: ",L"Make the health, ammunition and tracker displays see-through, so the game shows behind them. Helps against OLED burn-in. 100% is the original."},
  {L"OK",L"Keep these settings and return to Display."},
  {L"Brightness",L"Brightness, contrast, gamma, highlights, midtones and shadows, with the game shown live as you change them."},
  {L"Dump textures: ",L"Saves each texture the game draws to the textures\\dump folder as a PNG, with an index.txt. Edit them, copy the folder to textures\\<any name>, then turn on HD textures to play with yours. Needs a GPU renderer, except for the HUD's art (hud-*.png), which every renderer draws."},
  {L"HD textures: ",L"Use ElectronicRave's HD texture pack, placed in the textures folder. Needs a GPU renderer. Off keeps the original textures."},
  {L"Crosshair: ",L"Reactive: a crosshair for each weapon that opens as you fire and move and turns red on a target."},
 };
 for(const auto& [option,description]:descriptions)
  if(option.ends_with(L": ")?label.starts_with(option):label==option)return description;
 if(label.starts_with(L"Camera Sway: "))return L"Sway and bob tilts the camera from side to side with each step, as the original does. Bob only keeps the up and down bob. Off holds the camera still.";
 return {};
}
ExplorerMenu::Command ExplorerMenu::key(unsigned key){
 if(controllerListening>=0){soundEvent=-1;if(key==VK_ESCAPE){controllerListening=-1;message.clear();}return None;}
 if(page=="mission"&&(key==VK_UP||key==VK_DOWN||key==VK_PRIOR||key==VK_NEXT)){soundEvent=-1;scrollMission((key==VK_UP?-1:key==VK_DOWN?1:key==VK_PRIOR?-8:8));return None;}
 if(page=="map"&&mapAutoMapper&&(key==VK_RETURN||(key==VK_ESCAPE&&mapZoomed))){zoomMap(key==VK_RETURN?!mapZoomed:false);return None;}
 if(page=="map"&&mapZoomed&&(key==VK_LEFT||key==VK_RIGHT||key==VK_UP||key==VK_DOWN)){soundEvent=-1;return None;}   /* held, they scroll the close-up (LevelExplorer) */
 if(page=="map"&&(key==VK_LEFT||key==VK_RIGHT)){soundEvent=-1;mapRotation=std::remainder(mapRotation+(key==VK_RIGHT?1:-1)*6.283185307179586/4,6.283185307179586);return None;}   // turn the map a quarter
 soundEvent=-1;auto oldPage=page;unsigned oldSelection=selection;bool binding=listening>=0;auto command=activate(key);
 if(key==VK_UP||key==VK_DOWN){if(selection!=oldSelection){soundEvent=0;if(page!="credits")message.clear();}}
 else if(key==VK_LEFT||key==VK_RIGHT){if(command==Apply||command==Display)soundEvent=0;}
 else if(key==VK_RETURN||binding||(key==VK_ESCAPE&&(page!=oldPage||!open)))soundEvent=1;
 return command;
}
ExplorerMenu::Command ExplorerMenu::activate(unsigned key){
 if(page=="name-entry"){nameKeyPress(key);return None;}
 if(page=="main"&&key==VK_F1){enter("options");return None;}
 if(page=="coop"&&coopEditing>=0){auto& text=coopEditing==0?coopAddress:coopPort;if(key==VK_BACK&&!text.empty())text.pop_back();if(key==VK_RETURN||key==VK_ESCAPE){coopEditing=-1;message.clear();}return None;}

 if(page=="new-random"&&randomSeedEditing){if(key==VK_BACK&&!randomSeedText.empty())randomSeedText.pop_back();if(key==VK_RETURN||key==VK_ESCAPE){const unsigned long long v=randomSeedText.empty()?0:std::stoull(randomSeedText);randomSeedChoice=std::uint32_t(v);randomSeedEditing=false;persist();}return None;}
 if(coopSession&&(page=="cheats"||page=="password")){if(key==VK_ESCAPE||key==VK_RETURN)back();return None;}
 if(page=="password"){if(key==VK_BACK){if(!passwordText.empty())passwordText.pop_back();return None;}if(key==VK_ESCAPE){back();return None;}if(key==VK_RETURN){if(selection==1)back();else return LoadPassword;return None;}}
 if(coopSession&&!coopHost&&(page=="results"||page=="coop-results"||page=="coop-scores"))return None;
 if(page=="results"){if(!resultsReady())resultsRevealed=true;else{page=coopSession?"coop-results":"assessment";selection=0;message.clear();}return None;}
 if(listening>=0){if(key!=VK_ESCAPE){auto it=std::find(bindings.begin(),bindings.end(),key);if(it!=bindings.end()&&it!=bindings.begin()+HiddenBinding)std::swap(*it,bindings[listening]);else if(it!=bindings.end())*it=0;bindings[listening]=key;persist();}listening=-1;message.clear();return Apply;}
 auto list=rows();if(page=="credits"&&(key==VK_UP||key==VK_DOWN)){if(key==VK_DOWN)++selection;else if(selection)--selection;return None;}if(key==VK_ESCAPE){if(page=="assessment"||page=="coop-results"||page=="coop-lobby")return None;back();return open?None:Resume;}if(key==VK_UP){selection=(selection+list.size()-1)%list.size();return None;}if(key==VK_DOWN){selection=(selection+1)%list.size();return None;}
 bool adjust=key==VK_LEFT||key==VK_RIGHT;int direction=key==VK_LEFT?-1:1;if(!adjust&&key!=VK_RETURN)return None;
 if(explorerTitlePage(page)&&adjust&&lastColumns>1){const unsigned per=unsigned((list.size()+lastColumns-1)/lastColumns);
  if(per){if(direction>0&&selection+per<list.size())selection+=per;else if(direction<0&&selection>=per)selection-=per;}return None;}
 if(page=="coop"){if(selection==6){coopMode=(coopMode+5+direction)%5;return None;}if(selection==7){if(coopMode>=3)versusMap=nextVersusMap(direction);else survivalArena=(survivalArena+3+direction)%3;return None;}if(selection==8){coopUpnp=!coopUpnp;persist();return None;}if(selection==4){if(coopMode>=3)versusLimit=(versusLimit+4+direction)%4;else coopDifficulty=(coopDifficulty+3+direction)%3;return None;}if(adjust)return None;if(selection==0)return CoopHost;if(selection==2)return CoopPasteInvite;if(selection==3)return CoopJoin;if(selection==1||selection==5){coopEditing=selection==1?0:1;message=selection==1?L"Type the host IPv4 address. Enter to finish.":L"Type TCP port (1-65535). Enter to finish.";return None;}back();return None;}
 if(page=="new-random"&&selection<8){if(selection==0){static constexpr unsigned modes[]={0,RandomEnemies,RandomEnemies|RandomAliens,RandomEnemies|RandomHumans,RandomEnemies|RandomAliens|RandomHumans};unsigned at=0;for(unsigned i=0;i<5;++i)if((randomShuffle&(RandomEnemies|RandomAliens|RandomHumans))==modes[i])at=i;
   randomShuffle=(randomShuffle&~(RandomEnemies|RandomAliens|RandomHumans))|modes[(at+(adjust&&direction<0?4:1))%5];}else if(selection<4)randomShuffle^=1u<<selection;else if(selection==4)randomShuffle^=RandomQueen;else if(selection==5){const unsigned at=randomShuffle&RandomElitesMany?2:randomShuffle&RandomElitesSome?1:0,to=(at+(adjust&&direction<0?2:1))%3;randomShuffle=(randomShuffle&~(RandomElitesSome|RandomElitesMany))|(to==1?RandomElitesSome:to==2?RandomElitesMany:0);}else if(selection==6){static constexpr unsigned order[]={0,2,1,3};unsigned at=0;for(unsigned i=0;i<4;++i)if(order[i]==((randomShuffle>>9)&3))at=i;randomShuffle=(randomShuffle&~(RandomSpeedFast|RandomSpeedSlow))|(order[(at+(adjust&&direction<0?3:1))%4]<<9);}else if(adjust)randomSeedChoice=0;else{randomSeedEditing=true;randomSeedText=randomSeedChoice?std::to_wstring(randomSeedChoice):L"";}persist();return None;}
 if(page=="coop-lobby"){const unsigned first=coopHost?2u:1u,teamRow=coopMode==4?first:99u,characterRow=coopMode>=3?first+(coopMode==4?1u:0u):99u;
  if(selection==characterRow){coopCharacter=(coopCharacter+(direction<0?2u:1u))%3;persist();return CoopCharacter;}   /* left/right too */
  if(adjust)return None;if(coopHost&&selection==1)return CoopCopyInvite;if(selection==teamRow)return CoopTeam;if(selection==first+(coopMode==4?1u:0u)+(coopMode>=3?1u:0u))return CoopLeave;return coopHost?CoopStart:CoopReady;}
 if(page=="split"){if(adjust)return None;if(selection==0)enter("split-campaign");else if(selection==1){splitSurvival=true;enter("survival");}else if(selection==2)enter("split-versus");else back();return None;}
 if(page=="split-versus"){if(selection==0){if(!adjust){editName(1);return None;}   /* left/right: the saved names (not player 1's) and Guest */
   std::vector<std::wstring> names{L""};for(const auto& r:service)if(!explorer_service::sameName(r.name,playerNames[0]))names.push_back(r.name);
   size_t at=0;for(size_t i=0;i<names.size();++i)if(explorer_service::sameName(names[i],playerNames[1]))at=i;playerNames[1]=names[(at+names.size()+(direction<0?-1:1))%names.size()];saveService();return None;}
  if(selection==1){versusMap=nextVersusMap(adjust&&direction<0?-1:1);return None;}if(selection==2){versusLimit=(versusLimit+4+(adjust&&direction<0?-1:1))%4;return None;}if(adjust)return None;if(selection==3)return SplitDeathmatch;back();return None;}
 if(page=="split-campaign"){if(adjust)return None;const bool has=splitSaveLine&&!splitSaveLine().empty();if(has&&selection==0)return SplitContinue;if(selection==(has?1u:0u)){enter("split-difficulty");selection=1;return None;}back();return None;}
 if(page=="split-difficulty"){if(adjust)return None;if(selection<3){coopDifficulty=selection;return SplitNew;}back();return None;}
 if(page=="coop-pause"){if(adjust)return None;if(selection==0){open=false;return Resume;}if(selection==1)enter("coop-scores");else if(selection==2)enter("options");else return CoopLeave;return None;}
 if(page=="coop-results"){if(adjust)return None;if(!coopHost)return selection==1?CoopLeave:None;if(coopFinished)return CoopAdvance;if(selection==2)return CoopLeave;if(selection==1){enter("coop-scores");return None;}return CoopAdvance;}
 if(page=="cheats"&&selection==3){startLevel=(startLevel+35+direction)%35;return None;}
 if(page=="volume"&&selection==2){headphoneAudio=!headphoneAudio;persist();return Apply;}
 if(page=="volume"&&selection<2){auto& value=selection?music:sfx;value=unsigned(std::clamp(int(value)+direction*5,0,100));persist();return Apply;}
 if(page=="controls"){if(selection<bindingRows()&&!adjust){listening=int(bindingAt(selection));message=L"Press a key or mouse button. Esc cancels.";return None;}if(selection==bindingRows())sensitivity=unsigned(std::clamp(int(sensitivity)+sensitivityStep(sensitivity,direction),1,100));else if(selection==bindingRows()+1)invert=!invert;else if(selection==bindingRows()+2&&!adjust)defaults();else if(selection==bindingRows()+3&&!adjust){enter("controller");return None;}else if(selection==bindingRows()+4&&!adjust)back();persist();return Apply;}
 if(page=="controller"){if(selection==0)controllerEnabled=!controllerEnabled;else if(selection==1)controllerSensitivity=unsigned(std::clamp(int(controllerSensitivity)+direction,1,10));else if(selection==2)controllerSensitivityY=unsigned(std::clamp(int(controllerSensitivityY)+direction,1,10));else if(selection==3)controllerInvert=!controllerInvert;else if(selection==4)controllerDeadzone=unsigned(std::clamp(int(controllerDeadzone)+direction,5,40));else if(selection==5)controllerVibration=unsigned(std::clamp(int(controllerVibration)+direction*10,0,100));else if(selection==6)hitVibration=(hitVibration+3+direction)%3;else if(selection==7&&!adjust){enter("controller-bindings");return None;}else if(selection==8&&!adjust){controllerRumbleTest=true;message=controllerVibration?L"Testing vibration":L"Vibration is off";}else if(selection==9&&!adjust){controllerBindings=ExplorerController::DefaultBindings;controllerSensitivity=controllerSensitivityY=3;controllerDeadzone=18;controllerInvert=false;controllerVibration=70;hitVibration=2;controllerEnabled=true;}else if(selection==11&&!adjust)back();persist();return Apply;}
 if(page=="controller-bindings"){if(selection<controllerBindings.size()&&adjust){constexpr unsigned candidates[]={0,1,2,3,4,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,32,33};auto it=std::find(std::begin(candidates),std::end(candidates),controllerBindings[selection]);int index=it==std::end(candidates)?0:int(it-std::begin(candidates)),count=int(std::size(candidates));controllerListening=int(selection);bindController(candidates[(index+count+direction)%count]);return Apply;}if(selection<controllerBindings.size()&&!adjust){controllerListening=int(selection);message=L"Press a button/trigger. "+explorerButtonName(1,playstationPrompts)+L" or Esc cancels.";}else if(selection==9&&!adjust){controllerBindings=ExplorerController::DefaultBindings;persist();message=L"Default layout restored";}else if(selection==10&&!adjust)back();return None;}
 const int sid=settingId();   // Display, Graphics and Modern Enhancements: the setting on the selected row
 if(pvpLocked&&modernPage(page)&&sid>=0&&sid!=4)return None;   /* a Deathmatch: all but the field of view locked */
 const std::wstring option=(page=="options"||page=="modern")&&selection<list.size()?list[selection]:std::wstring();   // Options and Modern Enhancements: its row's label
 if(sid==6){constexpr unsigned rates[]={30,60,120,144,165,175,240,360,0};auto it=std::find(std::begin(rates),std::end(rates),frameLimit);int index=it==std::end(rates)?1:int(it-std::begin(rates));frameLimit=rates[(index+9+direction)%9];persist();return Apply;}
 if(sid==17){bulletRangeMatchesDraw=!bulletRangeMatchesDraw;persist();return Apply;}   // issue 40
 if(sid==23){bulletSpeed=(bulletSpeed+3+((key==VK_LEFT)?-1:1))%3;persist();return Apply;}   // issue 65
 if(sid==27){shotAimCrosshair=!shotAimCrosshair;persist();return Apply;}   // issue 70
 if(sid==28){hudBackingHidden=!hudBackingHidden;persist();return Apply;}   // issue 66
 if(sid==29){itemTimers=!itemTimers;persist();return Apply;}   // issue 71
 if(sid==30){mapAlways=!mapAlways;persist();return Apply;}   // issue 68
 if(sid==31){minimap=!minimap;persist();return Apply;}
 if(sid==24){alwaysRun=!alwaysRun;persist();return Apply;}
 if(sid==25){fullSpeedStrafe=!fullSpeedStrafe;persist();return Apply;}   // issue 62's fix, made optional
 if(sid==18){crtFilter=(crtFilter+4+((key==VK_LEFT)?-1:1))%4;persist();return Apply;}
 if(sid==32){retroResolution=(retroResolution+6+((key==VK_LEFT)?-1:1))%6;persist();return Apply;}
 if(sid==33){integerScaling=!integerScaling;persist();return Apply;}
 if(sid==34){ps1Wobble=!ps1Wobble;persist();return Apply;}
 if(sid==36){ps1Dither=!ps1Dither;persist();return Apply;}
 if(sid==37){scanlines=!scanlines;persist();return Apply;}
 if(sid==38){scanlineStrength=(scanlineStrength/10+(key==VK_LEFT?8u:0u))%10*10+10;persist();return Apply;}   /* 10-100% in tens, round the end */
 if(sid==39){bloomStrength=(bloomStrength/10+(key==VK_LEFT?9u:1u))%11*10;persist();return Apply;}
 if(sid==40){renderScale=unsigned((int(renderScale)+3+((key==VK_LEFT)?-1:1))%3);persist();return Apply;}
 if(sid==41){ssao=(ssao/10+(key==VK_LEFT?9u:1u))%11*10;persist();return Apply;}
 if(sid==35){if(pvpLocked)return None;const int s=(sway?2:headBob?1:0),t=(s+3+((key==VK_LEFT)?-1:1))%3;sway=t==2;headBob=t>=1;persist();return Apply;}   /* Camera Sway, on Display */
 if(sid==16){drawDistance=(drawDistance+4+((key==VK_LEFT)?-1:1))%4;persist();return Apply;}   // Left steps back, Right/Enter on
 if(sid==15){if(key==VK_RETURN||key==VK_SPACE){enter("picture");selection=0;}return None;}   // Brightness: its own page
 if(page=="picture"){   // Brightness, Contrast, Gamma, Highlights, Midtones, Shadows, HUD brightness, OK
  if(selection==7){if(key==VK_RETURN||key==VK_SPACE){back();return Apply;}return None;}
  if(key!=VK_LEFT&&key!=VK_RIGHT)return None;
  if(selection==0)brightness=unsigned(std::clamp(int(brightness)+direction,1,9));
  else if(selection==6)hudOpacity=unsigned(std::clamp(int(hudOpacity)+direction*10,0,100));
  else{int* value[]={&contrast,&gamma,&highlights,&midtones,&shadows};*value[selection-1]=std::clamp(*value[selection-1]+direction,-10,10);}
  persist();return Apply;}   // Left/Right step, Enter cycles
 if(sid==26){if(renderer==3){message=L"Dumping textures requires DirectX 11, DirectX 12 or Vulkan";return None;}dumpTextures=!dumpTextures;persist();return Apply;}
 if(sid==14){if(renderer==3){message=L"HD textures require DirectX 11, DirectX 12 or Vulkan";return None;}hdTextures=!hdTextures;persist();return Apply;}
 if(sid==13){damageFlash=!damageFlash;persist();return Apply;}
 if(sid==12){crosshair=(crosshair+3+direction)%3;persist();return Apply;}
 if(sid==11){performanceDisplay=!performanceDisplay;persist();return Apply;}
 if(sid==10){if(renderer==3){message=L"Bilinear filtering requires DirectX 11, DirectX 12 or Vulkan";return None;}textureFiltering=(textureFiltering+1)%3;persist();return Apply;}
 if(sid==9){refreshMonitors();unsigned current=explorerMonitorIndex(monitors,monitorDevice);monitorDevice=monitors[(int(current)+int(monitors.size())+direction)%int(monitors.size())].id;persist();return Display;}
 if(sid==8){if(renderer==3){message=L"MSAA requires DirectX 11, DirectX 12 or Vulkan";return None;}auto it=std::find(antialiasingModes.begin(),antialiasingModes.end(),antialiasing);int index=it==antialiasingModes.end()?0:int(it-antialiasingModes.begin()),count=int(antialiasingModes.size());if(count)antialiasing=antialiasingModes[(index+count+direction)%count];persist();return Apply;}
 if(sid==7){vsync=!vsync;persist();return Apply;}
 if(sid==5){aspect=(aspect+int(ExplorerAspects.size())+direction)%ExplorerAspects.size();persist();return Apply;}
 if(sid==4){fov=unsigned(std::clamp(int(fov)+direction*5,50,110));persist();return Apply;}
 if(sid>=0&&sid<4){if(sid==0)displayMode=(displayMode+3+direction)%3;else if(sid==1)resolution=(resolution+int(ExplorerResolutions.size())+direction)%ExplorerResolutions.size();else if(sid==2)renderQuality=!renderQuality;else{renderer=(renderer+4+direction)%4;message=L"Restart the game to apply the graphics API.";}persist();return sid==3?Apply:Display;}
 if(page=="survival"&&selection==0){
  const auto count=std::size(SurvivalArenaNames);
  survivalArena=unsigned((survivalArena+(direction<0?count-1:1))%count);
  return None;
 }
 if(sid==22){saveAnywhere=!saveAnywhere;persist();return Apply;}
 if(option.starts_with(L"Free look: ")){freeLook=!freeLook;persist();return Apply;}
 if(sid==19){originalWeaponSwitch=!originalWeaponSwitch;persist();return Apply;}
 if(sid==21){levelFades=!levelFades;persist();return Apply;}
 if(sid==20){reloadKeepsRounds=!reloadKeepsRounds;persist();return Apply;}
 if(option.starts_with(L"Language: ")&&adjust){const auto& packs=ExplorerLanguage::current().packs();auto at=std::find_if(packs.begin(),packs.end(),[](auto& p){return p.code==ExplorerLanguage::current().code();});int index=at==packs.end()?0:int(at-packs.begin()),count=int(packs.size());ExplorerLanguage::current().select(packs[(index+count+direction)%count].code);persist();return Apply;}
 if(page=="cheats"&&!coopSession&&selection<2&&adjust){if(selection==0)godMode=!godMode;else infiniteAmmo=!infiniteAmmo;return CheatsChanged;}if(page=="cheats"&&!coopSession&&selection>=4&&selection<=9&&adjust){bool& flag=selection==4?rocketMan:selection==5?chipmunk:selection==6?explodingCorpses:selection==7?recoilOverdrive:selection==8?knockbackParty:noClip;flag=!flag;return CheatsChanged;}
 if(adjust)return None;
 if(page=="pause"){if(selection<5){constexpr unsigned weapons[]={0,1,4,2,3};return Command(Weapon0+weapons[selection]);}const auto label=list[selection];if(label==L"Batteries"){message=std::to_wstring(batteries)+L" batteries available";return UseBattery;}else if(label==L"Mission"){missionScroll=0;enter("mission");}else if(label==L"Restart Mission")enter("restart-confirm");else if(label==L"Save State")enter("state save");else if(label==L"Load State")enter("state load");else if(label==L"Save Game")enter("extermination save");else if(label==L"Load Game")enter(exterminationGame?"extermination load":"load");else if(label==L"Options")enter("options");else if(label==L"Exit to main menu")return MainMenu;else if(label==L"Exit Game")enter("confirm");}
 else if(page=="state save"||page=="state load"){if(selection==3)back();else{if(page=="state load"&&stateSlot(selection).ends_with(L" - Empty")){message=L"This slot is empty.";return None;}return Command((page=="state save"?StateSave1:StateLoad1)+selection);}}
 else if(page=="extermination load"||page=="extermination save"){if(selection==3)back();else{if(page=="extermination load"&&!exterminationSlotLevel(selection)){message=L"This slot is empty.";return None;}return Command((page=="extermination load"?ExterminationLoad1:ExterminationSave1)+selection);}}
 else if(page=="assessment"){if(!assessmentPassed){if(selection)enter("confirm");else{open=false;return Restart;}return None;}if(selection==1)enter("save");else if(selection==2)enter("confirm");else{if(!progressSaved){enter("unsaved");return None;}open=false;return NextMission;}}
 else if(page=="unsaved"){if(selection==0)enter("save");else{open=false;return NextMission;}}
 else if(page=="cheats"){if(selection==0)godMode=!godMode;else if(selection==1)infiniteAmmo=!infiniteAmmo;else if(selection==4)rocketMan=!rocketMan;else if(selection==5)chipmunk=!chipmunk;else if(selection==6)explodingCorpses=!explodingCorpses;else if(selection==7)recoilOverdrive=!recoilOverdrive;else if(selection==8)knockbackParty=!knockbackParty;else if(selection==9)noClip=!noClip;else if(selection==10){back();return None;}return CheatsChanged;}
 else if(explorerTitlePage(page)){auto label=list[selection];if(label==L"Play Game"){enter("play");return None;}if(label==L"Back"){back();return None;}if(label==L"Continue"){if(hasGame){open=false;return Resume;}refreshContinue();if(continueSlot<0){selection=0;message=L"No valid progress save is available.";return None;}return Command(Load1+continueSlot);}if(label==L"Replays"){showReplays();return None;}if(label==L"Stats"){showStats();return None;}if(label==L"Extermination"){refreshExtermination();enter("colony isolation");return None;}if(label==L"Survival"){splitSurvival=false;enter("survival");return None;}if(label==L"Multiplayer"){enter("multiplayer");return None;}if(label==L"Split-screen")return SplitOpen;if(label==L"Online Co-Op"){enter("coop");return None;}if(label==L"Options"){enter("options");return None;}if(label==L"Enter Password"){passwordText.clear();enter("password");return None;}if(label==L"Cheats"){enter("cheats");return None;}if(label==L"Start"){if(hasGame){enter("new-confirm");return None;}enter("new-difficulty");return None;}if(label==L"Load")enter("load");else if(label==L"Exit")enter("confirm");}
 else if(page=="modern"){if(option==L"Visuals")enter("modern-visuals");else if(option==L"HUD")enter("modern-hud");else if(option==L"Gameplay")enter("modern-gameplay");else back();return None;}
 else if(page=="options"){if(option.starts_with(L"Language: ")){const auto& packs=ExplorerLanguage::current().packs();auto at=std::find_if(packs.begin(),packs.end(),[](auto& p){return p.code==ExplorerLanguage::current().code();});int index=at==packs.end()?0:int(at-packs.begin()),count=int(packs.size());ExplorerLanguage::current().select(packs[(index+count+1)%count].code);persist();return Apply;}if(option==L"Cheats"){enter("cheats");return None;}if(option.starts_with(L"Camera Sway: ")&&!pvpLocked){const int s=(sway?2:headBob?1:0);const int t=(s+3+-1)%3;sway=t==2;headBob=t>=1;persist();return Apply;}const std::pair<const wchar_t*,const char*> pages[]{{L"Display","display"},{L"Graphics","graphics"},{L"Volume","volume"},{L"Controls","controls"},{L"Difficulty","difficulty"},{L"Difficulty (Locked)","difficulty"},{L"Modern Enhancements","modern"},{L"Credits","credits"}};for(auto [label,name]:pages)if(option==label){enter(name);return None;}back();}
 else if(page=="survival results")return MainMenu;
 else if(page=="replays"){
  const unsigned row=replayFiles.empty()?selection+6:selection;   // with no replays only "Record replays" and "Back" show
  if(row==7)back();
  else if(row==6){recordReplays=!recordReplays;persist();return Apply;}
  else if(row==5)enter("replays-delete-all");
  else if(row==4)enter("replay-delete");
  else if(row==0)return ReplayWatch;
  else if(row==1)return ReplayScreenshots;
  else if(row==2)replayIndex=std::min(replayIndex+1,unsigned(replayFiles.size()-1));
  else if(replayIndex)--replayIndex;
 }
 else if(page=="replay-delete"||page=="replays-delete-all"){const bool all=page=="replays-delete-all",yes=selection!=0;back();if(yes)deleteReplay(all);}
 else if(page=="stats"){
  if(selection==0)enter("unlocked achievements");
  else if(selection==1)enter("achievements");
  else if(selection==2)enter("survival-history");
  else if(selection==3){loadService();enter("service-record");}
  else if(selection==4){loadService();enter("leaderboard");}
  else back();
 }
 else if(page=="service-record"){if(selection==0)editName(0);else back();}
 else if(page=="leaderboard")back();
 else if(page=="unlocked achievements"){
  const auto count=unlockedAchievements.size();
  if(!count||selection==2)back();
  else unlockedAchievementIndex=unsigned((unlockedAchievementIndex+(selection==0?count-1:1))%count);
 }
 else if(page=="achievements"){
  constexpr unsigned count=std::size(ExplorerAchievementCatalog)-1;
  if(selection==0)achievementIndex=(achievementIndex+count-2)%count+1;
  else if(selection==1)achievementIndex=achievementIndex%count+1;
  else back();
 }
 else if(page=="colony isolation"){const auto label=list[selection];if(label==L"Play Extermination")return IsolationStart;if(label.starts_with(L"Continue Extermination"))return IsolationContinue;if(label==L"Load Extermination"){enter("extermination load");return None;}back();}
 else if(page=="survival"){
  if(selection==2)return splitSurvival?SplitSurvival:SurvivalStart;
  if(selection==3)return splitSurvival?SplitQueensRevenge:QueensRevengeStart;
  if(selection==1)enter("survival-skulls");
 }
 else if(page=="survival-skulls"){
  if(selection==0)enter("scoring-skulls");
  else if(selection==1)enter("fun-skulls");
  else back();
 }
 else if(isSkullList(page)){
  const auto ids=skullIds(page);
  if(selection<ids.size())survivalSkulls^=1u<<ids[selection];
  else back();
 }
 else if(page=="survival-history"){
  const auto& runs=survivalRuns;
  if(selection==2)back();
  else if(!runs.empty()){
   if(selection==0)survivalRunIndex=std::min(survivalRunIndex+1,unsigned(runs.size()-1));
   else if(survivalRunIndex)--survivalRunIndex;
  }
 }
 else if(page=="new-difficulty"){if(selection<4){difficulty=std::min(selection,2u);startNightmare=selection==3;persist();enter("new-mode");return None;}back();}
 else if(page=="new-mode"){if(selection==0){startRandomised=false;open=false;return Start;}if(selection==1){enter("new-random");return None;}back();}
 else if(page=="new-random"){if(selection==8){startRandomised=true;open=false;return Start;}if(selection==9)back();}
 else if(page=="difficulty"){if(selection==3){reducedPain=!reducedPain;persist();return Apply;}if(selection<3){if(difficultyLocked||coopSession){message=L"Difficulty is locked for this campaign.";return None;}difficulty=selection;persist();message=std::wstring(Difficulty[difficulty])+L" selected for the next mission";return Apply;}back();}
 else if(page=="load"||page=="save"){if(selection==3)back();else return Command((page=="load"?Load1:Save1)+selection);}
 else if(page=="confirm"){if(selection)return Quit;back();}
 else if(page=="restart-confirm"){if(selection){open=false;return Restart;}back();}
 else if(page=="new-confirm"){if(selection){enter("new-difficulty");}else back();}
 else back();return None;
}
int ExplorerMenu::settingId()const{
 const auto ids=settingIds();return selection<ids.size()?int(ids[selection]):-1;
}
std::span<const unsigned> ExplorerMenu::settingIds()const{
 if(page=="display")return DisplaySettings;
 if(page=="graphics")return GraphicsSettings;
 if(page=="modern-visuals")return VisualSettings;if(page=="modern-hud")return HudSettings;if(page=="modern-gameplay")return GameplaySettings;
 return {};
}
bool ExplorerMenu::adjustable(unsigned row)const{
 if(page=="display"||page=="graphics"||modernPage(page))return row<settingIds().size();
 if(page=="picture")return row<7;
 if(page=="volume")return row<3;
 if(page=="controller")return row<7;
 if(page=="controls")return row>=bindingRows()&&row<=bindingRows()+1;
 if(page=="options"){const auto list=rows();return row<list.size()&&(list[row].starts_with(L"Free look: ")||list[row].starts_with(L"Language: "));}
 if(page=="cheats")return !coopSession&&(row<2||(row>=3&&row<=9));
 if(page=="survival")return row==0;
 if(page=="coop")return row==4||row==6||row==7||row==8;
 return false;
}
// The arrows of a row: one column either side of the page's widest adjustable row (with its selection marker), so they
// line up down the page. The column is rounded out in steps and only ever widens while the page is up, so it stays put
// under the mouse while a value's text changes length.
int ExplorerMenu::pauseColumn(int height)const{
 const double scale=height/480.;int widest=0;for(const auto& label:rows())widest=std::max(widest,originalFont.width(label,scale));
 return std::clamp(widest+int(10*scale),int(164*scale),int(260*scale));
}
ExplorerMenu::Arrows ExplorerMenu::arrows(int width,int rowTop,int line,int height)const{
 const double fontScale=explorerTitlePage(page)?std::min(height/600.,line/16.):height/600.;
 const auto list=rows();int widest=0;
 for(unsigned i=0;i<list.size();++i)if(adjustable(i))widest=std::max(widest,originalFont.width(L"> "+list[i],fontScale));
 if(page=="modern-visuals")widest=std::max(widest,width/3+line*2);   // clear of the field of view slider (the middle third)
 const int step=std::max(1,line*2);widest=(widest+step-1)/step*step;
 if(arrowColumn.page!=page||arrowColumn.width!=width||arrowColumn.height!=height)arrowColumn={page,width,height,0};
 widest=arrowColumn.widest=std::min(std::max(arrowColumn.widest,widest),rowTextLimit(width,line));
 const int size=std::max(3,int(line*.22)),gap=std::max(6,line/2);
 return {(width-widest)/2-gap-size,(width+widest)/2+gap+size,rowTop+line/2,size};
}
static std::array<int,4> picturePanel(int width,int height,size_t rows);
// -1 or 1 when (x, y) is on the left or right arrow of an adjustable row, else 0.
int ExplorerMenu::arrowAt(int x,int y,int width,int height,unsigned row)const{
 if(!adjustable(row))return 0;
 if(page=="picture"){const auto [left,right,top,line]=picturePanel(width,height,rows().size());if(y<top+int(row)*line||y>=top+int(row+1)*line||x<left||x>=right)return 0;const int third=(right-left)/3;return x<left+third?-1:x>=right-third?1:0;}   // the panel's outer thirds step the value
 const auto list=rows();if(row>=list.size())return 0;
 const auto [top,line]=menuRows(page,height,list.size(),usingController);
 const int rowTop=top+int(row)*line+(page=="survival"&&row>0?arenaPreviewHeight(height):0);
 const auto a=arrows(width,rowTop,line,height);
 if(std::abs(y-a.middle)>line/2)return 0;
 if(page=="display"&&row==FovRow){   // field of view: its slider takes the rest of the row, so only the arrows themselves
  const int reach=std::max(a.size*2,line/2);
  if(std::abs(x-a.left)<=reach)return -1;
  if(std::abs(x-a.right)<=reach)return 1;
  return 0;
 }
 // Either side of the text as it reads now steps the value that way (the arrows sit there), so a click lands even when
 // a translated value changes the text's width.
 const double fontScale=explorerTitlePage(page)?std::min(height/600.,line/16.):height/600.;
 const int textWidth=originalFont.width(L"> "+list[row],fontScale);
 if(x<(width-textWidth)/2-2)return -1;
 if(x>(width+textWidth)/2+2)return 1;
 return 0;
}
// The Brightness page's panel: left, right, the first row's top and the row height (draw, rowAt and arrowAt share it).
static std::array<int,4> picturePanel(int width,int height,size_t rows){const double scale=height/480.;const int line=int(20*scale),panelTop=height-int(rows+2)*line-int(30*scale);return {width/4,width*3/4,panelTop+line,line};}
struct VersusLobbyLayout {int left,right,top,line;};
static VersusLobbyLayout versusLobbyLayout(int width,int height,bool controller){const auto [top,line]=menuRows("coop-lobby",height,4,controller);return {width*5/100,width*45/100,top,line};}
int ExplorerMenu::rowAt(int x,int y,int width,int height)const{
 if(page=="picture"){const auto list=rows();const auto [left,right,top,line]=picturePanel(width,height,list.size());const int row=line>0?(y-top)/line:-1;return y>=top&&x>=left&&x<right&&row>=0&&row<int(list.size())?row:-1;}
 auto list=rows();if(page=="password"){auto fit=explorerFit(width,height,4,3);double scale=fit.height/240.;int top=fit.y+int(155*scale),line=std::max(1,int(20*scale)),row=(y-top)/line;return y>=top&&x>=fit.x&&x<fit.x+fit.width&&row>=0&&row<int(list.size())?row:-1;}if(page=="assessment"){auto fit=explorerFit(width,height,4,3);double scale=fit.height/240.;int top=fit.y+int(145*scale),line=std::max(1,int(20*scale)),row=(y-top)/line;return y>=top&&x>=fit.x&&x<fit.x+fit.width&&row>=0&&row<int(list.size())?row:-1;}if(page=="pause"){double scale=height/480.;int row=(y-int(10*scale))/std::max(1,int(23*scale));return y>=int(10*scale)&&x>=int(10*scale)&&x<=int(10*scale)+pauseColumn(height)&&row>=0&&row<int(list.size())?row:-1;}
 if(versusLobby()){const auto [left,right,top,line]=versusLobbyLayout(width,height,usingController);const int row=line>0?(y-top)/line:-1;return y>=top&&x>=left&&x<right&&row>=0&&row<int(list.size())?row:-1;}
 const auto [top,line]=menuRows(page,height,list.size(),usingController);
 if(page=="survival"&&y>=top+line){
  if(y<top+line+arenaPreviewHeight(height))return -1;
  y-=arenaPreviewHeight(height);
 }
 if(const unsigned columns=menuColumns(page,height,list.size(),usingController);columns>1){
  const int per=int((list.size()+columns-1)/columns),row=(y-top)/line,column=(x-width/8)/std::max(1,width*3/4/int(columns)),index=column*per+row;
  return y>=top&&row>=0&&row<per&&x>width/8&&x<width*7/8&&index<int(list.size())?index:-1;
 }
 int row=(y-top)/line;return y>=top&&row>=0&&row<int(list.size())&&x>width/8&&x<width*7/8?row:-1;
}
bool ExplorerMenu::hover(int x,int y,int width,int height){soundEvent=-1;if(page=="name-entry"||listening>=0||controllerListening>=0||coopEditing>=0||randomSeedEditing||page=="results"||page=="credits"||coopSession&&!coopHost&&(page=="coop-results"||page=="coop-scores"))return false;int row=rowAt(x,y,width,height);if(row<0||unsigned(row)==selection)return false;selection=unsigned(row);message.clear();soundEvent=0;return true;}
bool ExplorerMenu::draggingFov()const{return page=="display"&&dragRow==int(FovRow);}
ExplorerMenu::Command ExplorerMenu::click(int x,int y,int width,int height,bool dragging){soundEvent=-1;if(page=="name-entry")return None;if(page=="results")return key(VK_RETURN);if(listening>=0)return key(VK_LBUTTON);int row=rowAt(x,y,width,height);
 if(!dragging)dragRow=row;else{if(page!="display"||dragRow!=int(FovRow))return None;row=dragRow;}   /* a drag stays on the row it began on: moving up or down off the FOV slider pressed Enter on the rows beside it (playtest 2026-12-17) */
 if(row>=0){selection=unsigned(row);
  if(!dragging)if(int step=arrowAt(x,y,width,height,unsigned(row))){const auto before=rows();auto command=key(step<0?VK_LEFT:VK_RIGHT);if(soundEvent<0&&rows()!=before)soundEvent=0;return command;}
 if(page=="display"&&row==FovRow){int start=width/3,span=std::max(1,width/3);auto value=unsigned(std::clamp(50+int(std::lround(double(x-start)*60/span/5))*5,50,110));if(value==fov)return None;fov=value;soundEvent=0;persist();return Apply;}return key(VK_RETURN);}return None;}
void ExplorerMenu::drawSurvivalArena(HDC dc,int width,int top,int height){
 auto& preview=arenaPreviews[survivalArena];
 if(preview.pixels.empty()&&!preview.width){
  try{
   ExplorerLevelConfig cfg;
   if(!explorerLoadSurvivalConfig(assets/"GameData"/SurvivalArenaFolders[survivalArena],cfg))
    throw std::runtime_error("Missing Survival arena");
   const auto chunks=explorerChunks(cfg.map);
   const auto& bytes=chunks.at("MAP0");
   auto word=[&](size_t p){return unsigned(bytes.at(p))|(unsigned(bytes.at(p+1))<<8);};
   const size_t offset=36+word(0)*8ull+word(2)*20ull;
   const unsigned w=word(4),h=word(6);
   if(!w||!h||w!=cfg.width||h!=cfg.height||w>127||h>127||offset+w*h*16ull>bytes.size())
    throw std::runtime_error("Invalid arena preview grid");
   preview={w,h,std::vector<unsigned>(w*h)};
   for(unsigned z=0;z<h;++z)for(unsigned x=0;x<w;++x){
    const auto cell=offset+(z*w+x)*16;
    const auto attr=bytes[cell+10];
    const bool wall=attr>=20&&attr<45;
    preview.pixels[(h-1-z)*w+(w-1-x)]=wall?0x0b261b:((x+z)%2?0x47ad83:0x358d6c);
   }
   for(const auto& door:cfg.doors)if(door.x<w&&door.z<h)
    preview.pixels[(h-1-door.z)*w+(w-1-door.x)]=0xffad52;
   if(cfg.startX<w&&cfg.startZ<h)preview.pixels[(h-1-cfg.startZ)*w+(w-1-cfg.startX)]=0xffffff;
  }catch(const std::exception&){preview.width=1;}
 }
 if(preview.pixels.empty()){
  originalFont.box(dc,L"Arena map unavailable",RECT{width/8,top,width*7/8,top+height},height/230.,0xffffff,true);
  return;
 }
 const auto fit=explorerFit(width*3/4,std::max(1,height-16),preview.width,preview.height);
 RECT border{width/8+fit.x-2,top+8+fit.y-2,width/8+fit.x+fit.width+2,top+8+fit.y+fit.height+2};
 auto brush=CreateSolidBrush(RGB(76,204,146));FillRect(dc,&border,brush);DeleteObject(brush);
 BITMAPINFO info{};
 info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=preview.width;
 info.bmiHeader.biHeight=-int(preview.height);info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
 SetStretchBltMode(dc,COLORONCOLOR);
 StretchDIBits(dc,border.left+2,border.top+2,fit.width,fit.height,0,0,preview.width,preview.height,preview.pixels.data(),&info,DIB_RGB_COLORS,SRCCOPY);
 const int start=std::max(0,int(height*.04));
 originalFont.box(dc,L"White: start\nAmber: elevators",RECT{border.right+8,top+start,width-5,top+height},std::clamp(height/250.,.65,1.5),0xffffff,false);
}
// The automap (the original automapper's look, the whole level): one pixel per cell, scaled to fit the box and turned by
// mapRotation (drag it round with the mouse). The player is the original's blinking lavender marker.
void ExplorerMenu::drawMap(HDC dc,RECT box,int height)const{
 if(box.right-box.left<32||box.bottom-box.top<32)return;
 mapBox=box;
 auto border=CreateSolidBrush(RGB(16,80,32)),bg=CreateSolidBrush(RGB(2,12,6));FillRect(dc,&box,border);RECT inner{box.left+1,box.top+1,box.right-1,box.bottom-1};FillRect(dc,&inner,bg);DeleteObject(border);DeleteObject(bg);
 const int w=int(mapWidth),h=int(mapHeight);
 // the cells, x reversed (the player's right is world -x) and z up the page, in the original automapper's colours (HUD
 // palette entries 0x4c, 0x47, 0x4f, 0x3e); a found secret room fades slowly to yellow and back (4 s, far below
 // flashing rates)
 static constexpr COLORREF colours[]{0,RGB(0,57,0),RGB(41,148,41),RGB(8,8,8),RGB(255,0,0)};
 const double pulse=.15+.45*(.5-.5*std::cos(double(GetTickCount64()%4000)/4000.*6.283185307179586));
 BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=w;info.bmiHeader.biHeight=-h;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
 void* bits=nullptr;auto memory=CreateCompatibleDC(dc);auto bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);if(!bitmap){DeleteDC(memory);return;}
 auto oldBitmap=SelectObject(memory,bitmap);auto* px=static_cast<unsigned*>(bits);
 for(int z=0;z<h;++z)for(int x=0;x<w;++x){
  const unsigned char c=mapCells[size_t(h-1-z)*w+(w-1-x)];const unsigned kind=c&7;COLORREF col=RGB(2,12,6);
  if(kind==5){   /* mist over the unexplored: a soft grey-green haze drifting slowly, so nothing of the layout shows through */
   const double t=double(GetTickCount64()%600000)/1000.;
   auto hash=[](int u,int v){unsigned h=unsigned(u)*374761393u+unsigned(v)*668265263u;h=(h^(h>>13))*1274126177u;return double((h^(h>>16))&1023)/1023.;};
   auto value=[&](double u,double v){const int iu=int(std::floor(u)),iv=int(std::floor(v));double fu=u-iu,fv=v-iv;fu=fu*fu*(3-2*fu);fv=fv*fv*(3-2*fv);
    return (hash(iu,iv)*(1-fu)+hash(iu+1,iv)*fu)*(1-fv)+(hash(iu,iv+1)*(1-fu)+hash(iu+1,iv+1)*fu)*fv;};
   const double cloud=.55*value(x/7.+t*.05,z/7.+t*.03)+.3*value(x/3.5-t*.08,z/3.5+t*.06)+.15*value(x/1.7+t*.11,z/1.7-t*.09);
   const int k=int(12+20*cloud);col=RGB(k-4,k+3,k);}
  else if(c&&kind<=4){col=colours[kind];if((c&8)&&(kind==1||kind==2)){auto mix=[&](int from,int to){return int(from+(to-from)*pulse);};col=RGB(mix(GetRValue(col),230),mix(GetGValue(col),200),mix(GetBValue(col),40));}}
  px[size_t(z)*w+x]=(unsigned(GetRValue(col))<<16)|(unsigned(GetGValue(col))<<8)|GetBValue(col);
 }
 GdiFlush();
 // fit the turned map in the box
 // in quarter turns only: between them the stretch made the cells uneven and the fit shrank and grew the map (issue 37)
 const double quarter=std::round(mapRotation/1.5707963267948966)*1.5707963267948966;
 const double cs=std::round(std::cos(quarter)),sn=std::round(std::sin(quarter)),bw=box.right-box.left-8,bh=box.bottom-box.top-8;
 const double scale=mapZoomed?std::min(bw,bh)/28:std::min(bw/(w*std::abs(cs)+h*std::abs(sn)),bh/(w*std::abs(sn)+h*std::abs(cs)));
 const double cx=(box.left+box.right)/2.,cy=(box.top+box.bottom)/2.,cu=mapZoomed?w-mapViewX:w/2.,cv=mapZoomed?h-mapViewZ:h/2.;
 auto at=[&](double u,double v){const double dx=(u-cu)*scale,dy=(v-cv)*scale;return POINT{int(std::lround(cx+dx*cs-dy*sn)),int(std::lround(cy+dx*sn+dy*cs))};};
 const int saved=SaveDC(dc);IntersectClipRect(dc,inner.left,inner.top,inner.right,inner.bottom);SetStretchBltMode(dc,COLORONCOLOR);
 POINT corners[3]{at(0,0),at(w,0),at(0,h)};PlgBlt(dc,corners,memory,0,0,w,h,nullptr,0,0);
 // the player, as the original's (0x80041560 / 0x800416d4): lavender (192,192,255), on 16 frames and off 16 (bit 4 of its
 // 60 Hz count); in the close-up a flat triangle turned with the player, its point 2 squares ahead and its back corners
 // 1 square behind and 1 either side (0x80040a70); in the whole map a dot 3 squares across
 const auto centre=at(w-1-int(mapPlayerX)+.5,h-1-int(mapPlayerZ)+.5);
 if(GetTickCount64()*60/1000&16){
  auto brush=CreateSolidBrush(RGB(192,192,255));auto oldBrush=SelectObject(dc,brush);auto pen=CreatePen(PS_SOLID,1,RGB(192,192,255));auto oldPen=SelectObject(dc,pen);
  if(mapZoomed){const double yaw=mapPlayerYaw*6.283185307179586/4096.,fx0=std::sin(yaw),fy0=-std::cos(yaw),fx=(fx0*cs-fy0*sn)*scale,fy=(fx0*sn+fy0*cs)*scale;
   POINT point[3]{{int(std::lround(centre.x+fx*2)),int(std::lround(centre.y+fy*2))},{int(std::lround(centre.x-fx-fy)),int(std::lround(centre.y-fy+fx))},{int(std::lround(centre.x-fx+fy)),int(std::lround(centre.y-fy-fx))}};Polygon(dc,point,3);}
  else{const int half=std::max(2,int(std::lround(scale*1.5)));Rectangle(dc,centre.x-half,centre.y-half,centre.x+half,centre.y+half);}
  SelectObject(dc,oldPen);DeleteObject(pen);SelectObject(dc,oldBrush);DeleteObject(brush);
 }
 RestoreDC(dc,saved);SelectObject(memory,oldBitmap);DeleteObject(bitmap);DeleteDC(memory);
 if(crtFilter&2){   // CRT filter on the map: dark scanlines at the original's 240 lines across its box
  auto black=CreateCompatibleDC(dc);auto pixel=CreateCompatibleBitmap(dc,1,1);auto old=SelectObject(black,pixel);SetPixel(black,0,0,RGB(0,0,0));BLENDFUNCTION shade{AC_SRC_OVER,0,110,0};
  const double period=std::max(2.,height/240.);for(double y=box.top;y<box.bottom;y+=period){const int top=int(y),thick=std::max(1,int(period*.45));AlphaBlend(dc,box.left,top,box.right-box.left,std::min(thick,int(box.bottom)-top),black,0,0,1,1,shade);}
  SelectObject(black,old);DeleteObject(pixel);DeleteDC(black);
 }
}
// The close-up, as the original's: Cross on the Auto Mapper shows 28 squares across centred on the player, kept 14 squares
// in from each edge, and its click (0x80015f2c) sounds as it opens and closes.
void ExplorerMenu::zoomMap(bool in){soundEvent=0;mapZoomed=in;if(in){mapViewX=int(mapPlayerX);mapViewZ=int(mapPlayerZ);mapScroll(0,0);}}
// One frame's move, in screen directions: turned with the map, x reversed and z up the page as drawn. False at an edge.
bool ExplorerMenu::mapScroll(int right,int down){
 const double quarter=std::round(mapRotation/1.5707963267948966)*1.5707963267948966;const int cs=int(std::lround(std::cos(quarter))),sn=int(std::lround(std::sin(quarter)));
 const int du=right*cs+down*sn,dv=down*cs-right*sn;
 auto fit=[](int v,unsigned size){const int low=14,high=int(size)-14;return high<low?int(size)/2:std::clamp(v,low,high);};
 const int x=fit(mapViewX-du,mapWidth),z=fit(mapViewZ-dv,mapHeight);const bool moved=x!=mapViewX||z!=mapViewZ;mapViewX=x;mapViewZ=z;return moved;
}
// Dragging the map round (mouse): the map turns with the pointer about the map's centre.
bool ExplorerMenu::mapGrab(int x,int y){
 if(!(page=="map"||(page=="pause"&&selection==6))||!mapAutoMapper||x<mapBox.left||x>=mapBox.right||y<mapBox.top||y>=mapBox.bottom)return false;
 mapDragging=true;mapDragAngle=std::atan2(y-(mapBox.top+mapBox.bottom)/2.,x-(mapBox.left+mapBox.right)/2.);return true;
}
void ExplorerMenu::mapDrag(int x,int y){
 if(!mapDragging)return;const double angle=std::atan2(y-(mapBox.top+mapBox.bottom)/2.,x-(mapBox.left+mapBox.right)/2.);
 mapRotation=std::remainder(mapRotation+angle-mapDragAngle,6.283185307179586);mapDragAngle=angle;
}
// The online Deathmatch lobby: options, the game and its map (a picture of it) on the left, the players on the right.
void ExplorerMenu::drawVersusLobby(HDC dc,int width,int height){
 const auto list=rows();const auto [left,right,top,line]=versusLobbyLayout(width,height,usingController);
 const double big=height/640.,small=height/820.;const int info=originalFont.lineHeight(small),floor=height-int(height*(usingController?.16:.12));
 auto fill=[&](RECT r,COLORREF c){auto brush=CreateSolidBrush(c);FillRect(dc,&r,brush);DeleteObject(brush);};
 for(unsigned i=0;i<list.size();++i){RECT r{left,top+int(i)*line,right,top+int(i+1)*line};if(i==selection)fill(r,RGB(10,65,25));originalFont.draw(dc,list[i],left+line/3,r.top+(line-int(16*big))/2,big,i==selection?0xebffeb:0x33d25a);}
 static const unsigned limits[]={5,10,15,25},teamLimits[]={10,25,40,50};const unsigned map=versusMap%10;
 const std::wstring mode=coopMode==4?L"Team Deathmatch":L"Deathmatch",name=versusMapName?versusMapName(map):L"Map "+std::to_wstring(map+1);
 int y=top+int(list.size())*line+line/2;
 for(const auto& text:{L"GAME: "+mode,L"MAP: "+name,L"KILL LIMIT: "+std::to_wstring((coopMode==4?teamLimits:limits)[versusLimit%4])}){originalFont.draw(dc,text,left+line/3,y,small,0xc8ffc8);y+=info;}
 y+=info/2;int boxWidth=right-left,boxHeight=boxWidth*9/16;if(y+boxHeight+info+4>floor){boxHeight=std::max(0,floor-info-4-y);boxWidth=boxHeight*16/9;}
 if(boxHeight>=24){
  fill(RECT{left,y,left+boxWidth+4,y+boxHeight+4},RGB(76,204,146));
  auto& picture=versusPreviews[map];if(picture.pixels.empty()&&versusPreview&&GetTickCount64()-picture.tried>1000){picture.tried=GetTickCount64();versusPreview(map,picture);}
  if(!picture.pixels.empty()){BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=int(picture.width);bmi.bmiHeader.biHeight=-int(picture.height);bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;
   SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,nullptr);StretchDIBits(dc,left+2,y+2,boxWidth,boxHeight,0,0,int(picture.width),int(picture.height),picture.pixels.data(),&bmi,DIB_RGB_COLORS,SRCCOPY);}
  else{fill(RECT{left+2,y+2,left+2+boxWidth,y+2+boxHeight},RGB(4,10,6));originalFont.box(dc,versusPreview?L"Preparing a picture of this map...":L"No picture",RECT{left+8,y+boxHeight/2-info,left+boxWidth-4,y+boxHeight/2+info},small,0x33d25a,true);}
  originalFont.draw(dc,mode+L" on "+name,left,y+boxHeight+6,small,0xffffff);
 }
 const int rosterLeft=width*52/100,rosterRight=width*95/100,bar=std::max(line,info*2),gap=std::max(2,line/10);
 originalFont.draw(dc,std::to_wstring(lobbySeats.size())+L" players (8 max)",rosterLeft,top-info-gap,small,0xc8ffc8);
 int rowTop=top;
 for(const auto& seat:lobbySeats){
  const COLORREF colour=coopMode==4?(seat.team?RGB(38,70,165):RGB(165,38,38)):RGB(22,78,40);
  if(seat.id==lobbyYou)fill(RECT{rosterLeft-2,rowTop-2,rosterRight+2,rowTop+bar+2},RGB(235,255,235));
  fill(RECT{rosterLeft,rowTop,rosterRight,rowTop+bar},colour);
  std::wstring state=seat.id==0?L"HOST":seat.ready?L"READY":L"NOT READY";const std::wstring rank=explorer_service::rankName(seat.exp);{std::wstring look=characterName(seat.character);std::transform(look.begin(),look.end(),look.begin(),towupper);state=look+L"   "+state;}
  const int stateWidth=originalFont.width(state,small),rankWidth=originalFont.width(rank,small),nameRoom=rosterRight-rosterLeft-std::max(stateWidth,rankWidth)-line;
  const int nameWidth=originalFont.width(seat.name,big);const double nameScale=nameWidth>nameRoom&&nameWidth>0?big*nameRoom/nameWidth:big;
  originalFont.draw(dc,seat.name,rosterLeft+line/3,rowTop+(bar-int(16*nameScale))/2,nameScale,0xffffff);
  originalFont.draw(dc,rank,rosterRight-line/3-rankWidth,rowTop+bar/2-info,small,0xffe0a0);
  originalFont.draw(dc,state,rosterRight-line/3-stateWidth,rowTop+bar/2,small,seat.id==0||seat.ready?0xb0ffb0:0xffb0b0);
  rowTop+=bar+gap;
 }
 if(!lobbyNote.empty())originalFont.box(dc,lobbyNote,RECT{rosterLeft,rowTop+info/2,rosterRight,floor},small,0xc0c0c0,false);
}
void ExplorerMenu::draw(HDC dc,int width,int height){
 const auto list=rows();
 if(page=="picture"){   // Graphics > Brightness: a panel at the bottom; the game, drawn first, shows live above it
  const double scale=height/480.;const auto [left,right,firstRow,line]=picturePanel(width,height,list.size());const int panelTop=firstRow-line;
  {RECT box{left,panelTop,right,height-int(8*scale)};auto brush=CreateSolidBrush(RGB(6,14,9));FillRect(dc,&box,brush);DeleteObject(brush);}   // solid: readable over any scene, on either renderer
  originalFont.box(dc,L"BRIGHTNESS",RECT{left,panelTop+int(4*scale),right,panelTop+line},height/700.,0xffffff,true);
  for(unsigned i=0;i<list.size();++i){const int top=firstRow+int(i)*line;RECT r{left+int(8*scale),top,right-int(8*scale),top+line};
   if(i==selection){auto brush=CreateSolidBrush(RGB(10,65,25));FillRect(dc,&r,brush);DeleteObject(brush);}
   std::wstring text=list[i];if(i<6)text=(i==selection?L"< ":L"  ")+text+(i==selection?L" >":L"  ");
   const double s=height/640.;originalFont.draw(dc,text,(left+right-originalFont.width(text,s))/2,top+(line-int(16*s))/2,s,i==selection?0xebffeb:0x33d25a);}
  const std::wstring help(optionDescription(selection<list.size()?std::wstring_view(list[selection]):std::wstring_view{}));if(!help.empty())originalFont.box(dc,help,RECT{left+int(8*scale),height-int(36*scale),right-int(8*scale),height-int(8*scale)},height/900.,0xc0c0c0,true);
  return;
 }
 const auto description=optionDescription(selection<list.size()?std::wstring_view(list[selection]):std::wstring_view{});
 auto drawDescription=[&](const std::wstring& text,int above=0){   // above: the button prompts' top, when they sit higher
  const int bottom=above>0&&usingController&&message.empty()?above-2:height-(usingController&&message.empty()?46:8);
  const double scale=height/(usingController?800.:700.);const int lines=originalFont.box(dc,text,RECT{width/12,0,width*11/12,0},scale,0xffffff,true);   /* measured first: nothing is drawn in an empty box */
  lastDescriptionTop=std::min(bottom-38,bottom-lines*originalFont.lineHeight(scale));originalFont.box(dc,text,RECT{width/12,lastDescriptionTop,width*11/12,bottom},scale,0xffffff,true);   /* taller for a long description, so it isn't cut off */
 };
 if(page=="results"||page=="assessment"||page=="password"){
  RECT all{0,0,width,height};FillRect(dc,&all,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));auto fit=explorerFit(width,height,4,3);double sx=fit.width/320.,sy=fit.height/240.,fontScale=fit.height/320.;auto x=[&](double n){return fit.x+int(n*sx);};auto y=[&](double n){return fit.y+int(n*sy);};
  auto& image=resultsImage;BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=image.width;info.bmiHeader.biHeight=-int(image.height);info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;SetStretchBltMode(dc,COLORONCOLOR);StretchDIBits(dc,fit.x,fit.y,fit.width,fit.height,0,0,image.width,image.height,image.pixels.data(),&info,DIB_RGB_COLORS,SRCCOPY);
  auto centered=[&](const std::wstring& text,double top,unsigned color){originalFont.draw(dc,text,fit.x+(fit.width-originalFont.width(text,fontScale))/2,y(top),fontScale,color);};
  // The selected option's bar (dimmer than the other menus', so the password above stays the brightest thing on screen).
  // Solid in the middle, fading out over the outer fifth at each end (a one-row image with alpha, stretched and blended).
  auto selectedBar=[&](double top){const int left=x(48),right=x(272),barTop=y(top-3),barBottom=y(top+15),w=std::max(1,right-left),h=std::max(1,barBottom-barTop);
   BITMAPINFO bar{};bar.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bar.bmiHeader.biWidth=w;bar.bmiHeader.biHeight=-1;bar.bmiHeader.biPlanes=1;bar.bmiHeader.biBitCount=32;
   void* bits=nullptr;auto memory=CreateCompatibleDC(dc);auto bitmap=CreateDIBSection(dc,&bar,DIB_RGB_COLORS,&bits,nullptr,0);if(!bitmap){DeleteDC(memory);return;}auto old=SelectObject(memory,bitmap);
   const double fade=w*.2;for(int i=0;i<w;++i){const double edge=std::min(i+.5,w-i-.5),t=std::clamp(edge/fade,0.,1.),a=t*t*(3-2*t);   // smooth ramp
    const unsigned alpha=unsigned(std::lround(255*a));static_cast<unsigned*>(bits)[i]=(alpha<<24)|((8*alpha/255)<<16)|((46*alpha/255)<<8)|(18*alpha/255);}
   GdiFlush();BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};AlphaBlend(dc,left,barTop,w,h,memory,0,0,w,1,blend);SelectObject(memory,old);DeleteObject(bitmap);DeleteDC(memory);};
  if(page=="results"){
   centered(L"MISSION ASSESSMENT",24,0x33ff33);constexpr const wchar_t* labels[]={L"Aliens:",L"Secrets:",L"Mission:"};unsigned elapsed=unsigned(GetTickCount64()-resultsStarted);
   for(unsigned row=0;row<3;++row){unsigned value=resultsReady()?resultPercent[row]:resultPercent[row]*std::min(1500u,elapsed>row*1500?elapsed-row*1500:0u)/1500;unsigned color=value>=(assessmentRequired?assessmentRequired:50)?0x33ff33:0xff2020;originalFont.draw(dc,labels[row],x(26),y(70+row*48),fontScale,color);originalFont.draw(dc,std::to_wstring(value)+L"%",x(110),y(60+row*48),fontScale,color);
    for(unsigned segment=0;segment<40;++segment){unsigned red=segment<20?255:unsigned((39-segment)*255/19),green=segment<20?segment*255/19:255;int baseline=85+row*48,height=4+22*segment/39;RECT bar{x(110+segment*4),y(baseline-height),x(112+segment*4),y(baseline)};auto brush=CreateSolidBrush(segment<value*40/100?RGB(red,green,0):RGB(0,8,0));FillRect(dc,&bar,brush);DeleteObject(brush);RECT dot{x(108+segment*4),y(baseline+3),x(109+segment*4),y(baseline+4)};brush=CreateSolidBrush(RGB(175,190,55));FillRect(dc,&dot,brush);DeleteObject(brush);}
   }
  }else if(page=="password"){
   centered(L"ENTER PASSWORD",35,0x33ff33);centered(passwordText.substr(0,16),75,0x33ff33);centered(passwordText.size()>16?passwordText.substr(16):L"",95,0x33ff33);centered(message,120,0xff3030);auto list=rows();if(selection<list.size())selectedBar(155+selection*20.);for(unsigned i=0;i<list.size();++i)centered(list[i],155+i*20,i==selection?0xffffff:0x33ff33);
  }else{
   if(assessmentPassed&&!levelPassword.empty()){centered(L"LEVEL PASSWORD",49,0x33ff33);centered(levelPassword.substr(0,16),79,0x33ff33);centered(levelPassword.substr(16,16),99,0x33ff33);}else
   centered(assessmentPassed?L"MISSION COMPLETE":L"MISSION FAILED",49,0x33ff33);if(!assessmentPassed||levelPassword.empty())centered(L"Mission: "+std::to_wstring(resultPercent[2])+L"%",80,assessmentPassed?0x33ff33:0xff2020);if(!assessmentPassed)centered(L"Required: "+std::to_wstring(assessmentRequired)+L"%",99,0xff2020);
   auto list=rows();if(page!="results"&&selection<list.size())selectedBar(145+selection*20.);for(unsigned i=0;i<list.size();++i)centered(list[i],145+i*20,i==selection?0xffffff:0x33ff33);
  }
  if(message.empty()||page!="password")drawDescription(message.empty()?description:message,height-int(23*sy));
  if(usingController)drawPrompts(dc,width,height-int(23*sy),sy*.65,page=="results"?std::vector<ExplorerPrompt>{{0,L"Continue"}}:page=="password"?std::vector<ExplorerPrompt>{{0,L"Enter"},{1,L"Back"}}:std::vector<ExplorerPrompt>{{100,L"Select"},{0,L"Confirm"}});return;
 }

 if(page=="pause"){
  RECT all{0,0,width,height};FillRect(dc,&all,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));double scale=height/480.;int row=int(23*scale),margin=int(10*scale),column=pauseColumn(height);auto list=rows();for(unsigned i=0;i<list.size();++i){RECT r{margin,margin+int(i)*row,margin+column,margin+int(i+1)*row-2};auto brush=CreateSolidBrush(i==selection?RGB(16,94,40):RGB(0,32,12));FillRect(dc,&r,brush);DeleteObject(brush);unsigned color=i==selection?0x33ff66:0x188234;if(i<5){constexpr unsigned ids[]={0,1,4,2,3};if(ids[i]==equipped)color=0xebebeb;}{const int room=column-int(8*scale),wide=originalFont.width(list[i],scale);const double fitted=wide>room?scale*room/wide:scale;originalFont.draw(dc,list[i],margin+int(4*scale),r.top+2+int((16*(scale-fitted))/2),fitted,color);}}
  int panel=margin+column+int(15*scale),paneWidth=width-panel-margin;double rotation=GetTickCount64()/1000.;if(selection<5){constexpr unsigned ids[]={0,1,4,2,3},models[]={0,1,3,2,4},ammo[]={9,10,13,11,14};auto weapon=ids[selection];originalModels.draw(dc,models[selection],false,panel,margin,paneWidth,int(height*.48),rotation);originalModels.draw(dc,ammo[selection],false,panel,int(height*.51),paneWidth,int(height*.25),rotation);std::wstring status=equipped==weapon?L"Selected":owned[weapon]?L"Available":L"Not available";originalFont.draw(dc,status,panel,int(height*.80),scale,0x33ff66);std::wstring amount=L"Ammunition "+std::to_wstring(ammunition[weapon]);if(reserves[weapon])amount+=L"   Clips "+std::to_wstring(reserves[weapon]);originalFont.draw(dc,amount,panel,int(height*.86),scale,0x188234);}
  else if(selection==5){originalModels.draw(dc,7,false,panel,margin,paneWidth,int(height*.68),rotation);originalFont.draw(dc,std::to_wstring(batteries)+L" Available",panel,int(height*.79),scale);}
  else if(selection==6){
   const int mapBottom=height-(usingController?84:48);
   if(mapAutoMapper&&mapWidth&&mapHeight&&mapCells.size()==size_t(mapWidth)*mapHeight){
    const double s=scale*.75;const int line=originalFont.lineHeight(s);
    int y=margin+originalFont.box(dc,missionTitle,RECT{panel,margin,panel+paneWidth,mapBottom},s,0x33ff66)*line+line/2;
    if(!missionProgress.empty())y+=originalFont.box(dc,missionProgress,RECT{panel,y,panel+paneWidth,mapBottom},s,0x33ff66)*line;
    drawMap(dc,RECT{panel,y+line/2,panel+paneWidth,mapBottom},height);
   }else originalFont.box(dc,missionNote,RECT{panel,margin,panel+paneWidth,mapBottom},scale*.75,0x33ff66);
  }
  else if(selection<list.size()&&list[selection]==L"Load Game")originalModels.draw(dc,5,true,panel,margin,paneWidth,int(height*.70),rotation);
  drawDescription(message.empty()?description:message);
  if(usingController)drawPrompts(dc,width,height-int(25*scale),scale*.7,{{100,L"Select"},{0,L"Use / select"},{1,L"Resume"}});return;
 }
auto& image=images[explorerTitlePage(page)?0:1];BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=image.width;info.bmiHeader.biHeight=-int(image.height);info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;SetStretchBltMode(dc,COLORONCOLOR);if(page=="pause"||page=="mission"||page=="assessment"){RECT r{0,0,width,height};FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));}else StretchDIBits(dc,0,0,width,height,0,0,image.width,image.height,image.pixels.data(),&info,DIB_RGB_COLORS,SRCCOPY);
 const auto [top,line]=menuRows(page,height,list.size(),usingController);
 if(page=="survival")drawSurvivalArena(dc,width,top+line,arenaPreviewHeight(height));
 const auto visibleSkulls=isSkullList(page)?skullIds(page):std::vector<unsigned>{};
 if(!explorerTitlePage(page)){SetTextColor(dc,RGB(70,255,110));std::wstring title=page=="coop-results"?std::wstring(splitSession?L"Match Results":L"Results"):page=="name-entry"?std::wstring(nameTarget?L"Player 2 Name":L"Your Name"):page=="service-record"?L"Service Record":page=="leaderboard"?L"Leaderboard":page=="survival-skulls"?L"Xeno Skulls":page=="scoring-skulls"?L"Scoring Skulls":page=="fun-skulls"?L"Fun Skulls":page=="survival-history"?L"Run History":page=="unsaved"?L"Progress not saved":page=="modern"?L"Modern Enhancements":page=="modern-visuals"?L"Visuals":page=="modern-hud"?L"HUD":page=="modern-gameplay"?L"Gameplay":page=="new-mode"?L"Game Type":page=="split-versus"?L"Deathmatch":page=="coop-lobby"?std::wstring(coopMode>=3?L"Deathmatch Lobby":L"Co-op Lobby"):page=="new-random"?L"Randomiser":page=="new-difficulty"?L"Difficulty":std::wstring(page.begin(),page.end());std::transform(title.begin(),title.end(),title.begin(),towupper);RECT r{width/8,height/10,width*7/8,height/5};originalFont.box(dc,title,r,height/600.,0xffffff,true);}
 const unsigned columns=menuColumns(page,height,list.size(),usingController),perColumn=unsigned((list.size()+columns-1)/columns);lastColumns=columns;
 for(unsigned i=0;page!="credits"&&page!="map"&&!versusLobby()&&i<list.size();++i){const int column=int(i/perColumn),columnWidth=width*3/4/int(columns);const int rowTop=top+int(i%perColumn)*line+(page=="survival"&&i>0?arenaPreviewHeight(height):0);RECT r{width/8+column*columnWidth,rowTop,columns>1?width/8+(column+1)*columnWidth:width*7/8,rowTop+line};if(!explorerTitlePage(page)&&i==selection){auto brush=CreateSolidBrush(RGB(10,65,25));FillRect(dc,&r,brush);DeleteObject(brush);}SetTextColor(dc,i==selection?RGB(240,255,240):RGB(51,210,90));std::wstring text=(i==selection?L"> ":L"  ")+list[i];if(page=="difficulty"&&i==(coopSession?coopDifficulty:difficulty))text+=L" *";double fontScale=(explorerTitlePage(page)||isSkullList(page))?std::min(height/600.,line/16.):height/600.;unsigned tint=i==selection?0xebffeb:0x33d25a;if(page=="controller-bindings"&&i<controllerBindings.size())drawPrompts(dc,width,r.top+(line-int(20*fontScale))/2,fontScale,{{controllerBindings[i],PadActions[i]}});else if(i<visibleSkulls.size()){
     const int iconPixel=std::max(1,line/14),gap=std::max(4,line/4);
     const int left=(width-originalFont.width(text,fontScale)-16*iconPixel-gap)/2;
     drawXenoSkull(dc,left,r.top+(line-12*iconPixel)/2,iconPixel,(survivalSkulls&(1u<<visibleSkulls[i]))!=0);
     originalFont.draw(dc,text,left+16*iconPixel+gap,r.top+(line-int(16*fontScale))/2,fontScale,tint);
 }else{const int wide=originalFont.width(text,fontScale),limit=columns>1?std::max(1,int(r.right-r.left)-line/2):rowTextLimit(width,line);const double fitted=wide>limit?fontScale*limit/wide:fontScale;originalFont.draw(dc,text,(int(r.left+r.right)-originalFont.width(text,fitted))/2,r.top+(line-int(16*fitted))/2,fitted,tint);
  if(page=="new-difficulty"&&i==3){   /* Death March: a xeno skull either side, both facing the name */
   const int iconPixel=std::max(1,line/12),gap=std::max(4,line/3),textLeft=(width-originalFont.width(text,fitted))/2,y=r.top+(line-12*iconPixel)/2;
   drawXenoSkull(dc,textLeft-gap-16*iconPixel,y,iconPixel,true,false);drawXenoSkull(dc,textLeft+originalFont.width(text,fitted)+gap,y,iconPixel,true,true);
  }
  if(adjustable(i)){   // a triangle either side of the value: Left/Right (or a click on one) steps it
   const auto a=arrows(width,r.top,line,height);auto brush=CreateSolidBrush(RGB((tint>>16)&255,(tint>>8)&255,tint&255));auto oldBrush=SelectObject(dc,brush);auto oldPen=SelectObject(dc,GetStockObject(NULL_PEN));
   POINT left[]{{a.left-a.size,a.middle},{a.left+a.size,a.middle-a.size},{a.left+a.size,a.middle+a.size}},right[]{{a.right+a.size,a.middle},{a.right-a.size,a.middle-a.size},{a.right-a.size,a.middle+a.size}};
   Polygon(dc,left,3);Polygon(dc,right,3);SelectObject(dc,oldPen);SelectObject(dc,oldBrush);DeleteObject(brush);
  }
 }}
 if(page=="fun-skulls"){
  originalFont.box(dc,L"Enabling any Fun Skull makes the run unscored.",
      RECT{width/10,top+int(list.size())*line+4,width*9/10,height-52},height/700.,0xffffff,true);
 }
 if(page=="display"){int x=width/3,w=std::max(1,width/3),y=top+int(FovRow+1)*line-4;RECT track{x,y,x+w,y+3};auto brush=CreateSolidBrush(RGB(12,50,22));FillRect(dc,&track,brush);DeleteObject(brush);track.right=x+w*int(fov-50)/60;brush=CreateSolidBrush(RGB(60,220,95));FillRect(dc,&track,brush);DeleteObject(brush);}
 if(page=="map"&&mapAutoMapper&&mapWidth&&mapHeight&&mapCells.size()==size_t(mapWidth)*mapHeight)
  drawMap(dc,RECT{width/8,height/5,width/8+width*3/4,height-56},height);
 if(page=="mission"){
  // the title and objective counts stay in view; the briefing scrolls under them (Up/Down, Page Up/Down, the wheel);
  // with the Auto Mapper the map takes the right-hand side
  const bool map=mapAutoMapper&&mapWidth&&mapHeight&&mapCells.size()==size_t(mapWidth)*mapHeight;
  const double scale=height/700.;const int line=originalFont.lineHeight(scale);
  const int left=width/10,right=map?width*52/100:width*9/10,top=height/6,bottom=height-104-menuRows(page,height,1,usingController).second;
  RECT header{left,top,right,bottom};
  int y=top+originalFont.box(dc,missionTitle,header,scale,0xffffff)*line+line/2;
  if(!missionProgress.empty())y+=originalFont.box(dc,missionProgress,RECT{left,y,right,bottom},scale,0x33ff66)*line+line/2;
  const RECT text{left,y,right,bottom};const int visible=std::max(1,int((text.bottom-text.top)/line));
  const int total=originalFont.box(dc,missionBriefing,text,scale,0x50e678,false,missionScroll);
  missionScrollMax=std::max(0,total-visible);if(missionScroll>missionScrollMax){missionScroll=missionScrollMax;}
  if(missionScrollMax){   // which way there is more: small triangles at the text's right edge
   auto brush=CreateSolidBrush(RGB(80,230,120));auto oldBrush=SelectObject(dc,brush);auto oldPen=SelectObject(dc,GetStockObject(NULL_PEN));const int s=std::max(3,line/3),x=right+s*2;
   if(missionScroll>0){POINT up[]{{x,text.top},{x-s,text.top+s},{x+s,text.top+s}};Polygon(dc,up,3);}
   if(missionScroll<missionScrollMax){POINT down[]{{x,text.bottom},{x-s,text.bottom-s},{x+s,text.bottom-s}};Polygon(dc,down,3);}
   SelectObject(dc,oldPen);SelectObject(dc,oldBrush);DeleteObject(brush);
  }
  if(map)drawMap(dc,RECT{width*56/100,top,width*9/10,bottom},height);
 }
 if(versusLobby())drawVersusLobby(dc,width,height);else if(page=="coop-lobby"||page=="coop-scores"||page=="coop-results"){auto text=page=="coop-lobby"?coopStatus:coopScoreText;RECT panel{width/10,height/2,width*9/10,height-100};originalFont.box(dc,text,panel,height/650.,0xffffff,true);}
 if(page=="replays"){
  std::wstring summary=L"No recorded gameplay yet.";
  if(!replayFiles.empty()){
   const auto stem=replayFiles[replayIndex].stem().wstring();
   const auto split=stem.find(L'_');
   summary=split==std::wstring::npos?stem:stem.substr(split+1)+L"\n"+stem.substr(0,split);
   summary+=L"\n"+std::to_wstring(replayIndex+1)+L" / "+std::to_wstring(replayFiles.size());
   {std::error_code error;const auto size=std::filesystem::file_size(replayFiles[replayIndex],error);
    if(!error){wchar_t text[32];swprintf(text,32,L"   %.1f MB",size/1048576.);summary+=text;}}
  }
  originalFont.box(dc,summary,RECT{width/10,height/2,width*9/10,height-55},height/650.,0xffffff,true);
 }
 if(page=="stats"||page=="unlocked achievements"){
  std::wstring summary;
  if(page=="stats")summary=statsSummary();
  else if(unlockedAchievements.empty())summary=L"No achievements unlocked yet.";
  else{
   const auto& item=ExplorerAchievementCatalog[unlockedAchievements[unlockedAchievementIndex]];
   summary=std::wstring(item.title)+L"\n"+item.description+L"\n"+std::to_wstring(item.points)+L" points   "+
       std::to_wstring(unlockedAchievementIndex+1)+L" / "+std::to_wstring(unlockedAchievements.size());
  }
  originalFont.box(dc,summary,RECT{width/10,height/2,width*9/10,height-55},height/650.,0xffffff,true);
 }
 if(page=="achievements"){
  const auto& item=ExplorerAchievementCatalog[achievementIndex];
  unsigned points=0,earned=0;
  for(unsigned id=1;id<std::size(ExplorerAchievementCatalog);++id)
   if(achievements.has(id)){++earned;points+=ExplorerAchievementCatalog[id].points;}
  const auto summary=std::to_wstring(achievementIndex)+L"/101   "+item.title+L"\n"+item.description+
      L"\n"+(achievements.has(achievementIndex)?L"Unlocked   ":L"Locked   ")+std::to_wstring(item.points)+
      L"G\n\n"+std::to_wstring(earned)+L"/101 unlocked   "+std::to_wstring(points)+L"/1500G";
  originalFont.box(dc,summary,RECT{width/10,height*2/5,width*9/10,height-55},height/650.,0xffffff,true);
 }
 if(page=="survival-history"){
  const auto& runs=survivalRuns;
  std::wstring summary=L"No Survival runs recorded.";
  if(!runs.empty()){
   const auto index=std::min(survivalRunIndex,unsigned(runs.size()-1));
   const auto& run=runs[runs.size()-1-index];
   summary=run.map+L"  "+std::to_wstring(index+1)+L"/"+std::to_wstring(runs.size())
       +L"\n"+survivalRunDetails(run);
  }
  originalFont.box(dc,summary,RECT{width/10,height/3,width*9/10,height-55},height/650.,0xffffff,true);
 }
 if(page=="service-record"||page=="leaderboard"){
  const auto text=page=="service-record"?serviceSummary():leaderboardSummary();
  originalFont.box(dc,text,RECT{width/10,height*3/10,width*9/10,height-55},height/650.,0xffffff,true);
 }
 if(page=="name-entry")drawNameEntry(dc,width,height);
 if(page=="survival results"){
  std::wstring summary;
  for(const auto& row:g_survivalResults){summary+=row;summary+=L'\n';}
  originalFont.box(dc,summary,RECT{width/10,height/3,width*9/10,height-55},height/650.,0xffffff,true);
 }
 if(page=="credits"){std::ifstream f(assets/"GameData/PS1/CD/GFX/CREDITS.TXT");std::string text((std::istreambuf_iterator<char>(f)),{});std::wstring credits=std::wstring(L"Alien Trilogy: Enhanced Version\r\n")+TrilogyVersion+std::wstring(L"\r\n\r\nCreated by\r\nAtlantean / NobleElite\r\n\r\nwith assistance from AI\r\n\r\nHD Texture Pack\r\nElectronicRave\r\n\r\n\r\n---\r\n\r\n\r\nOriginal Game\r\n\r\n\r\n")+std::wstring(text.begin(),text.end());int saved=SaveDC(dc);IntersectClipRect(dc,width/10,height/4,width*9/10,height*4/5);RECT r{width/10,height/4-int(selection)*line,width*9/10,height*4/5+10000};SetTextColor(dc,RGB(80,230,120));originalFont.box(dc,credits,r,height/700.,0xffffff,true);RestoreDC(dc,saved);}
 if(page=="main"){   // the version, small in the bottom-right corner
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(51,140,70));HFONT small=CreateFontW(-std::max(12,height/48),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");auto old=SelectObject(dc,small);
  RECT corner{0,0,width-12,height-8};DrawTextW(dc,TrilogyVersion,-1,&corner,DT_RIGHT|DT_BOTTOM|DT_SINGLELINE);SelectObject(dc,old);DeleteObject(small);
 }
 if(splitPlayers&&(page=="split"||page=="split-campaign"||page=="split-difficulty"||page=="split-versus")){   /* who plays with what */
  RECT panel{width*7/10,height/4,width*39/40,height*3/4};HBRUSH fill=CreateSolidBrush(RGB(10,40,20));FillRect(dc,&panel,fill);DeleteObject(fill);
  RECT inner{panel.left+8,panel.top+8,panel.right-8,panel.bottom-8};originalFont.box(dc,splitPlayers(),inner,height/760.,0xffffff,true);}
 drawDescription(!message.empty()?message:!description.empty()?(page=="main"&&!usingController?description+L"   F1: Options":description):L"Arrow keys: select/change   Enter: confirm   Esc: back");
 if(usingController&&message.empty())drawPrompts(dc,width,height-40,height/700.,page=="main"?std::vector<ExplorerPrompt>{{100,L"Navigate"},{0,L"Confirm"},{3,L"Options"}}:page=="controller-bindings"?std::vector<ExplorerPrompt>{{100,L"Choose"},{0,L"Assign"},{1,L"Back"}}:std::vector<ExplorerPrompt>{{100,L"Navigate"},{0,L"Confirm"},{1,L"Back"}});
}

void ExplorerMenu::inputCharacter(wchar_t c){if(page=="name-entry"){if(c>=32&&explorer_service::nameCharacter(c)&&nameText.size()<explorer_service::MaxName&&!(c==L' '&&nameText.empty())){nameText+=c;nameTyped=true;message.clear();}return;}if(page=="new-random"&&randomSeedEditing){if(c>=L'0'&&c<=L'9'&&randomSeedText.size()<10&&std::stoull(randomSeedText+c)<=0xffffffffull)randomSeedText+=c;return;}if(page=="coop"&&coopEditing>=0){auto& text=coopEditing==0?coopAddress:coopPort;size_t limit=coopEditing==0?15:5;if(text.size()<limit&&((c>=L'0'&&c<=L'9')||(coopEditing==0&&c==L'.')))text+=c;return;}if(page=="password"&&passwordText.size()<32&&((c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'?'))passwordText+=towupper(c);}

void ExplorerMenu::bindController(unsigned button){if(controllerListening<0||controllerListening>=int(controllerBindings.size())||!(button<26||button==32||button==33))return;auto index=unsigned(controllerListening);auto other=std::find(controllerBindings.begin(),controllerBindings.end(),button);if(other!=controllerBindings.end())std::swap(*other,controllerBindings[index]);controllerBindings[index]=button;controllerListening=-1;message=L"Button assigned";persist();}

void ExplorerMenu::refreshContinue(){
 continueSlot=-1;continueCode.clear();std::filesystem::file_time_type newest{};auto directory=root/"decompilation/user/saves";
 for(unsigned slot=0;slot<3;++slot){auto path=directory/("slot"+std::to_string(slot+1)+".sav");auto save=explorerReadCheckpoint(path);if(!save)continue;
 bool installed=false;std::error_code error;auto cd=assets/"GameData/PS1/CD";for(std::filesystem::recursive_directory_iterator it(cd,std::filesystem::directory_options::skip_permission_denied,error),end;!error&&it!=end;it.increment(error)){if(it->path().filename()=="L"+save->code+"LEV.MAP"){installed=true;break;}}if(!installed)continue;
 auto written=std::filesystem::last_write_time(path,error);if(error)continue;if(continueSlot<0||written>newest){newest=written;continueSlot=int(slot);continueCode=save->code;}
 }
}
std::wstring ExplorerMenu::stateSlot(unsigned i)const{const auto name=explorer_state::label(root/"decompilation/user/saves"/("state"+std::to_string(i+1)+".sav"));return L"Slot "+std::to_wstring(i+1)+L" - "+(name.empty()?std::wstring(L"Empty"):name);}
