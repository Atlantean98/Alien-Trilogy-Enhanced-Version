#include "ExplorerHud.h"
#include "WeaponRuntime.h"
#include "PickupRuntime.h"
#include "ExplorerAudio.h"
#include "ExplorerHdTextures.h"
#include <algorithm>
#include <stdexcept>
#include <cmath>
#include <array>
#include <chrono>
#include <tuple>
using namespace trilogy::original;
namespace {constexpr unsigned Object=0x31d000;}
void ExplorerHud::load(PlayerControlMemory memory,const std::filesystem::path& root,bool alien){m=memory;soundCues.clear();flameActive=false;flameHold=flameVolume=flameApplied=0;opened={};assetRoot=root;auto statusFile=root/"GameData/PS1/CD/LANGUAGE"/(alien?"PNL1GFXU.BND":"PNL0GFXU.BND");if(!std::filesystem::exists(statusFile))statusFile=root/"GameData/PS1/CD/LANGUAGE"/(alien?"PNL1GFXU.BND":"PNL0GFXU.BND");statusArt.load(statusFile,0);statusIndices=explorerChunks(statusFile).at("TP00");statusPalette=explorerChunks(statusFile).at("CL00");for(auto& [page,pixels]:statusArt.pages)for(auto& pixel:pixels)if((pixel&0xffffff)==0)pixel=0;statusImage.width=320;statusImage.height=240;statusImage.pixels.resize(320*240);selectedWeapon=0;table=0x9ce14;
    pieces.clear();hudDumped=false;    trackerFrame=trackerTicks=trackerPause=trackerHold=0;trackerPing=false;ExplorerTextures art;art.load(root/"GameData/PS1/CD/GFX"/(alien?"PANEL3GF.BND":"PANELGFX.BND"));
    for(unsigned frame=0;frame<8;++frame){auto& image=trackerFrames[frame];image.width=82;image.height=74;image.left=223;image.top=155;image.pixels.assign(82*74,0);
        auto blit=[&](unsigned descriptor,int left,int top,int width,int height,bool flipX,bool flipY){auto r=art.rect(descriptor);if(!r)throw std::runtime_error("Missing original motion tracker descriptor");for(int y=0;y<height;++y)for(int x=0;x<width;++x){auto color=art.pixel(r->page,r->x+(flipX?width-1-x:x),r->y+(flipY?height-1-y:y));if(color>>24)image.pixels[(top+y)*82+left+x]=0x80000000u|(((color>>16&255)/2)<<16)|(((color>>8&255)/2)<<8)|((color&255)/2);}};
        blit(203,0,0,82,5,false,true);blit(203,0,69,82,5,false,false);
        blit(205+frame,1,5,40,32,false,false);blit(205+frame,41,5,40,32,true,false);blit(205+frame,1,37,40,32,false,true);blit(205+frame,41,37,40,32,true,true);
    }
chunks=explorerChunks(root/"GameData/PS1/CD/GFX/MM9.BND");auto clut=chunks.at("C000");palette.assign(768,0);for(unsigned i=0;i<256;++i){unsigned c=clut.at(i*2)|(unsigned(clut.at(i*2+1))<<8);palette[i*3]=(c&31)*63/31;palette[i*3+1]=((c>>5)&31)*63/31;palette[i*3+2]=((c>>10)&31)*63/31;}m.b(0xa0ab4,0);for(unsigned p=0xa0abe;p<=0xa0ad4;p+=2)m.w(p,0);resetWeaponSlots(m);m.w(0xa0aae,0);m.w(0xa0aac,0);awardPickup(m,0,15,2);ammo=m.w(0xa0abe);reloadTicks=0;cache.clear();animation(0);weapon();}
void ExplorerHud::animation(unsigned index){mode=index;group=m.d(table+index*8);program=m.d(table+index*8+4);m.d(Object+0x14,group);m.d(Object+0x18,program+2);m.d(Object+0x1c,program+4);m.w(Object+0x30,1);m.w(Object+0x32,m.w(program));m.b(Object+0x36,0);m.w(Object+0x3a,0);advanceAnimation(m,Object);captureSound();}
void ExplorerHud::tick(bool rapidFire){++blinkTicks;
    previousSwitchOffset=switchOffset;
    // PS1 0x8003b570: the flame sound holds while the flamethrower is out and its 15 frames run, then loses 300 a frame
    if(flameVolume){if(selectedWeapon==4&&flameHold)--flameHold;else if(flameVolume>300)flameApplied=flameVolume-=300;else flameVolume=flameApplied=0;}
    if(switchStage==1){switchOffset=std::min(128u,switchOffset+16);if(switchOffset==128){const unsigned target=pendingWeapon;select(target);switchStage=2;switchOffset=previousSwitchOffset=128;}}
    else if(switchStage==2){switchOffset-=16;if(!switchOffset)switchStage=0;}
    // PS1 0x80036278 steps the tracker every frame: a ping every 48 (1.6 s in DuckStation); this stepped every other tick
    ++trackerTicks;if(trackerPause)--trackerPause;else if(trackerHold)--trackerHold;else{trackerFrame=(trackerFrame+1)&7;trackerHold=1;if(!trackerFrame){trackerPause=32;trackerPing=true;}}
if(reloadTicks)--reloadTicks;syncAmmo();for(unsigned i=0;i<(rapidFire&&mode==1?2u:1u);++i){bool due=m.w(Object+0x30)==1;advanceAnimation(m,Object);if(due)captureSound();if(m.b(Object+0x36)&6)break;}if(mode&&(m.b(Object+0x36)&6))animation(0);if(!ammo&&!mode&&!reloadTicks)reload();}
void ExplorerHud::fire(bool consume){if(consume&&!canFire())return;if(consume){--ammo;m.w(ammoAddress(),ammo);}else syncAmmo();if(selectedWeapon==4)flameActive=true;if(mode!=1||selectedWeapon!=4)animation(1);}
void ExplorerHud::reload(){if(!switchStage&&!reloadTicks&&reserveAddress()&&ammo<(selectedWeapon==0?15u:100u)&&(reserve()||(keepRounds&&opened[selectedWeapon])||(selectedWeapon==0&&!ammo))){{   // The PlayStation reloads at once and fires again 7 (pistol), 8 (pulse rifle) or 10 (smartgun) frames later
     // (DuckStation: refilled 6/12/8 frames after the last shot, the next shot 13/20/18); this waited 30 ticks, then refilled.
     constexpr unsigned settle[]={7,0,8,10,0};auto address=reserveAddress();
     const unsigned clip=selectedWeapon==0?15:100;auto& open=opened[selectedWeapon];
     if(keepRounds&&(open||(address&&m.w(address)))){const unsigned need=clip-ammo;if(open<need&&address&&m.w(address)){m.w(address,m.w(address)-1);open=static_cast<unsigned short>(open+clip);}const unsigned take=std::min<unsigned>(need,open);open=static_cast<unsigned short>(open-take);m.w(ammoAddress(),ammo+take);}
     else if(address&&m.w(address)){m.w(address,m.w(address)-1);m.w(ammoAddress(),clip);}else if(selectedWeapon==0)m.w(ammoAddress(),1);
     syncAmmo();reloadTicks=settle[selectedWeapon];}animation(2);if(selectedWeapon!=3)soundCues.push_back(reloadSound());}}
const ExplorerSprite& ExplorerHud::weapon(){auto frame=m.d(Object+0x10);static const ExplorerSprite empty{};if(!frame)return empty;if(cache.contains(frame))return cache.at(frame);unsigned width=m.w(frame+4),height=m.w(frame+6);if(!width||!height||width*height>65536)throw std::runtime_error("Invalid weapon frame size");const std::vector<unsigned char>* selected=nullptr;unsigned count=program>group&&(program-group)%12==0?std::min(32u,(program-group)/12):1;
    for(auto& [tag,data]:chunks)if(tag[0]=='F'){bool valid=true;for(unsigned i=0;i<count;++i){auto r=group+i*12;try{explorerDecodeFrame(data,m.d(r+8),m.w(r+4)*unsigned(m.w(r+6)));}catch(const std::exception&){valid=false;break;}}if(valid){selected=&data;break;}}
    if(!selected)throw std::runtime_error("Weapon frame group does not match selected weapon bundle");auto raw=explorerDecodeFrame(*selected,m.d(frame+8),width*height);ExplorerSprite sprite;sprite.width=width;sprite.height=height;sprite.left=m.s(frame);sprite.top=m.s(frame+2);sprite.pixels.resize(raw.size());for(unsigned i=0;i<raw.size();++i){unsigned index=raw[i];if(!index)continue;unsigned p=index*3;if(p+2>=palette.size())p=0;auto channel=[&](unsigned c){return std::min(255u,unsigned(palette[p+c])*4);};sprite.pixels[i]=0xff000000u|(channel(0)<<16)|(channel(1)<<8)|channel(2);}return cache.emplace(frame,std::move(sprite)).first->second;
}

std::vector<const ExplorerSprite*> ExplorerHud::weaponFrames(){
    std::vector<const ExplorerSprite*> out;const auto savedFrame=m.d(Object+0x10);const auto savedGroup=group,savedProgram=program;
    for(unsigned i=0;i<8;++i){auto g=m.d(table+i*8),p=m.d(table+i*8+4);if(!g||!p||g>=0x1000000||p>=0x1000000)break;group=g;program=p;
        unsigned count=p>g&&(p-g)%12==0?std::min(32u,(p-g)/12):1;
        for(unsigned k=0;k<count;++k){m.d(Object+0x10,g+k*12);try{auto& s=weapon();if(s.width)out.push_back(&s);}catch(const std::exception&){}}}
    group=savedGroup;program=savedProgram;m.d(Object+0x10,savedFrame);return out;
}

std::vector<std::array<double,2>> ExplorerHud::contacts(PlayerControlMemory m,std::span<const unsigned> entities,const Vec3s& player,int yaw){
    std::vector<std::array<double,2>> result;double angle=yaw*6.283185307179586/4096,cs=std::cos(angle),sn=std::sin(angle);
    for(auto e:entities){auto kind=m.b(e+0x74),state=m.b(e+0x6f);if(kind>=15||!kind||state>=7||(kind==10&&state==4))continue;if(auto task=m.d(e+0xc0);task&&m.d(task+4)==0x3032c)continue;   /* a facehugger on your face isn't on the tracker */if(kind!=10&&!m.w(e+0x30)&&!m.w(e+0x32)&&!m.w(e+0x34)&&(state<3||state>6))continue;
        int dx=int(player[0])-m.s(e),dz=int(player[2])-m.s(e+4);if(std::abs(dx)>12288||std::abs(dz)>12288)continue;
        result.push_back({(dx*cs+dz*sn)/256.0,(-dx*sn+dz*cs)/256.0});
    }return result;
}

int ExplorerHud::trackerSound(unsigned movingContacts){
    bool sweep=takeTrackerPing();
    // Request only the currently appropriate tone. The audio channel owns
    // playback completion, so the long original clip cannot overlap itself.
    return movingContacts?22:sweep?21:-1;
}

unsigned ExplorerHud::ammoAddress()const{constexpr unsigned addresses[]={0xa0abe,0xa0ac2,0xa0ac4,0xa0acc,0xa0aca};return addresses[selectedWeapon];}
unsigned ExplorerHud::reserveAddress()const{constexpr unsigned addresses[]={0xa0ac0,0,0xa0ac6,0xa0ace,0};return addresses[selectedWeapon];}
void ExplorerHud::syncAmmo(){ammo=m.w(ammoAddress());}
unsigned ExplorerHud::reserve()const{return reserveAddress()?m.w(reserveAddress()):0;}
bool ExplorerHud::owns(unsigned weapon)const{constexpr unsigned flags[]={4,8,16,64,32};return weapon<5&&(m.b(0xa0ab4)&flags[weapon]);}
const wchar_t* ExplorerHud::weaponName()const{constexpr const wchar_t* names[]={L"Pistol",L"Shotgun",L"Pulse rifle",L"Smartgun",L"Flamethrower"};return names[switchStage==1?pendingWeapon:selectedWeapon];}
unsigned ExplorerHud::fireSound()const{constexpr unsigned sounds[]={ExplorerAudio::PistolFire,16,6,19,11};return sounds[selectedWeapon];}
unsigned ExplorerHud::reloadSound()const{constexpr unsigned sounds[]={ExplorerAudio::PistolReload,15,5,18,10};return sounds[selectedWeapon];}
bool ExplorerHud::select(unsigned weapon){
    if(!owns(weapon)||weapon==selectedWeapon)return false;constexpr unsigned tables[]={0x9ce14,0x9ce04,0x9cde4,0x9ce44,0x9ce2c};constexpr const char* bundles[]={"MM9.BND","SHOTGUN.BND","PULSE.BND","SMART.BND","FLAME.BND"};
    soundCues.clear();stopFiring();switchStage=switchOffset=previousSwitchOffset=0;selectedWeapon=weapon;table=tables[weapon];m.w(0xa0aae,weapon);reloadTicks=0;chunks=explorerChunks(assetRoot/"GameData/PS1/CD/GFX"/bundles[weapon]);auto clut=chunks.at("C000");for(unsigned i=0;i<256;++i){unsigned c=clut.at(i*2)|(unsigned(clut.at(i*2+1))<<8);palette[i*3]=(c&31)*63/31;palette[i*3+1]=((c>>5)&31)*63/31;palette[i*3+2]=((c>>10)&31)*63/31;}cache.clear();syncAmmo();animation(0);this->weapon();return true;   // no sound: the PS1 plays none on a weapon switch (DuckStation, 25 switches)
}
bool ExplorerHud::cycle(int direction){const unsigned from=switchStage==1?pendingWeapon:selectedWeapon;for(unsigned offset=1;offset<5;++offset){unsigned candidate=(int(from)+direction*int(offset)+25)%5;if(owns(candidate))return choose(candidate);}return false;}
bool ExplorerHud::choose(unsigned weapon){
    if(!animatedSwitch)return select(weapon);
    if(!owns(weapon)||(switchStage!=1&&weapon==selectedWeapon)||(switchStage==1&&weapon==pendingWeapon))return false;
    pendingWeapon=weapon;if(switchStage!=1){switchStage=1;stopFiring();if(mode&&mode!=2)animation(0);}return true;
}

void ExplorerHud::captureSound(){if(!(m.b(Object+0x36)&16))return;const unsigned sound=m.w(Object+0x38);soundCues.push_back(sound);
    if(sound==11){if(!flameVolume)flameApplied=0x2fff;flameHold=15;flameVolume=0x2fff;}}   // PS1 0x800397b0: a new sound starts at 0x2fff; one still playing only has its hold and level reset
void ExplorerHud::stopFiring(){if(flameActive){flameActive=false;animation(0);}}   // the PS1 plays no release sound: the flame's own sound fades out

const ExplorerHud::Piece* ExplorerHud::piece(unsigned descriptor){
 if(auto it=pieces.find(descriptor);it!=pieces.end())return it->second.width?&it->second:nullptr;
 auto& out=pieces[descriptor];auto r=statusArt.rect(descriptor);if(!r)return nullptr;const bool indexed=statusIndices.size()==32768;
 if(r->width<=(indexed?1u:0u)||r->height<=(indexed?1u:0u))return nullptr;out.width=r->width-(indexed?1:0);out.height=r->height-(indexed?1:0);out.pixels.assign(size_t(out.width)*out.height,0);
 for(unsigned py=0;py<out.height;++py)for(unsigned px=0;px<out.width;++px){auto color=statusArt.pixel(r->page,r->x+px,r->y+py);
  if(indexed){unsigned n=(r->y+py)*256+r->x+px,index=(statusIndices[n/2]>>((n&1)*4))&15;unsigned offset=4+(48+index)*2;if(offset+1>=statusPalette.size())continue;unsigned c=statusPalette[offset]|(statusPalette[offset+1]<<8);
   if(!index||(index==3&&(descriptor==175||descriptor==176||descriptor==201||(descriptor>=39&&descriptor<=48))))continue;color=0xff000000u|((c&31)*255/31<<16)|(((c>>5)&31)*255/31<<8)|((c>>10)&31)*255/31;
   if(descriptor==175||descriptor==176||descriptor==201){unsigned light=std::max({color>>16&255,color>>8&255,color&255});color=0xff000000u|(light/5<<16)|(light<<8)|light/5;}}   /* the green Charge/Armour lines; status() turns them red when hurt */
  if(color>>24)out.pixels[size_t(py)*out.width+px]=color;}
 return &out;}
const std::vector<unsigned>* ExplorerHud::hdImage(const std::vector<unsigned>& pixels,unsigned w,unsigned h,unsigned& imageWidth,unsigned& imageHeight){
 auto* image=ExplorerHdTextures::current().hud(pixels,w,h);if(!image)return nullptr;imageWidth=image->width;imageHeight=image->height;return &image->pixels;}
unsigned ExplorerHud::drawHdPiece(unsigned* target,int width,int height,const std::vector<unsigned>& image,unsigned iw,unsigned ih,double left,double top,double w,double h,std::array<unsigned,3> tint,bool red){
 if(!iw||!ih||w<=0||h<=0||image.size()<size_t(iw)*ih)return 0;unsigned drawn=0;
 const double sx=iw/w,sy=ih/h;const int nx=std::clamp(int(std::ceil(sx)),1,8),ny=std::clamp(int(std::ceil(sy)),1,8);   /* several samples a pixel when the image is bigger than its box */
 auto texel=[&](double u,double v,double* sum){   /* bilinear, premultiplied */
  u=std::clamp(u-.5,0.,double(iw-1));v=std::clamp(v-.5,0.,double(ih-1));const unsigned x0=unsigned(u),y0=unsigned(v),x1=std::min(iw-1,x0+1),y1=std::min(ih-1,y0+1);const double fx=u-x0,fy=v-y0;
  for(auto [x,y,k]:{std::tuple{x0,y0,(1-fx)*(1-fy)},std::tuple{x1,y0,fx*(1-fy)},std::tuple{x0,y1,(1-fx)*fy},std::tuple{x1,y1,fx*fy}}){const unsigned c=image[size_t(y)*iw+x];const double a=(c>>24)/255.*k;sum[0]+=a;sum[1]+=(c>>16&255)*a;sum[2]+=(c>>8&255)*a;sum[3]+=(c&255)*a;}};
 for(int y=std::max(0,int(std::floor(top)));y<std::min(height,int(std::ceil(top+h)));++y)for(int x=std::max(0,int(std::floor(left)));x<std::min(width,int(std::ceil(left+w)));++x){
  double sum[4]{};for(int j=0;j<ny;++j)for(int i=0;i<nx;++i){const double px=x+(i+.5)/nx,py=y+(j+.5)/ny;if(px<left||py<top||px>=left+w||py>=top+h)continue;texel((px-left)*sx,(py-top)*sy,sum);}
  const double n=nx*ny,a=sum[0]/n;if(a<=1./512)continue;double r=sum[1]/n,g=sum[2]/n,b=sum[3]/n;
  if(red){r=std::max({r,g,b})*tint[0]/128;g=b=0;}else{r=r*tint[0]/128;g=g*tint[1]/128;b=b*tint[2]/128;}
  const unsigned src[4]={unsigned(std::lround(a*255)),unsigned(std::min(255.,r)),unsigned(std::min(255.,g)),unsigned(std::min(255.,b))},keep=255-src[0];
  auto& d=target[size_t(y)*width+x];unsigned out=0;for(int c=0;c<4;++c){const unsigned shift=24-8*c;out|=std::min(255u,src[c]+(d>>shift&255)*keep/255)<<shift;}d=out;++drawn;}
 return drawn;}
const ExplorerSprite& ExplorerHud::status(){
 auto& pixels=statusImage.pixels;std::fill(pixels.begin(),pixels.end(),0);hdPieces.clear();statusHealth=m.w(0xa0ab8);statusArmor=m.w(0xa0aba);statusAmmo=ammo+(selectedWeapon==0?reserve()*15:selectedWeapon==2||selectedWeapon==3?reserve()*100:0);
 std::vector<std::pair<unsigned,unsigned>> backing;   /* HUD backing Hidden: the panels' dark pixels, cleared after the bars are drawn (they also shape the bar segments) */
 auto rectangle=[&](int x,int y,int w,int h,unsigned color){for(int py=std::max(0,y);py<std::min(240,y+h);++py)for(int px=std::max(0,x);px<std::min(320,x+w);++px)pixels[py*320+px]=color;};
 auto sprite=[&](unsigned descriptor,int x,int y,std::array<unsigned,3> tint={128,128,128}){const auto* art=piece(descriptor);if(!art)return;
  const bool line=statusIndices.size()==32768&&(descriptor==175||descriptor==176||descriptor==201)&&hudRed();   /* the Charge/Armour lines' own hurt red */
  unsigned iw=0,ih=0;if(auto* image=hdImage(art->pixels,art->width,art->height,iw,ih)){hdPieces.push_back({image,iw,ih,x,y,art->width,art->height,line?std::array<unsigned,3>{128,0,0}:tint,line||(tint[1]==0&&tint[2]==0)});return;}
  for(unsigned py=0;py<art->height;++py)for(unsigned px=0;px<art->width;++px){auto color=art->pixels[py*art->width+px];if(!(color>>24))continue;
   if(line)color=0xff000000u|((color>>8&255)<<16);
   if(tint!=std::array<unsigned,3>{128,128,128})color=0xff000000u|(std::min(255u,(color>>16&255)*tint[0]/128)<<16)|(std::min(255u,(color>>8&255)*tint[1]/128)<<8)|std::min(255u,(color&255)*tint[2]/128);
   if(x+int(px)>=0&&x+int(px)<320&&y+int(py)>=0&&y+int(py)<240){pixels[(y+py)*320+x+px]=color;if(backingHidden&&(descriptor==173||descriptor==174)&&std::max({color>>16&255,color>>8&255,color&255})<48)backing.push_back({unsigned((y+py)*320+x+px),color});}}};
 if(ExplorerHdTextures::current().dumpingTextures()){if(!hudDumped){hudDumped=true;unsigned iw,ih;   /* Dump textures: every piece of HUD art at once, not only what is on screen now */
   for(unsigned d:{173u,174u,175u,176u,201u})if(auto* a=piece(d))hdImage(a->pixels,a->width,a->height,iw,ih);
   for(unsigned c=33;c<127;++c)if(auto* a=piece(c-9))hdImage(a->pixels,a->width,a->height,iw,ih);   /* the panel font: ASCII c at c-9, the digits among them */
   for(auto& frame:trackerFrames)hdImage(frame.pixels,frame.width,frame.height,iw,ih);}}else hudDumped=false;
 auto number=[&](unsigned amount,unsigned digitBase,int x,int y,std::array<unsigned,3> tint={128,128,128}){amount=std::min(999u,amount);for(unsigned divisor:{100u,10u,1u}){auto digit=amount/divisor%10;auto r=statusArt.rect(digitBase+digit);if(r){sprite(digitBase+digit,x,y,tint);x+=r->width-1;}}};
 // Issue 66, from the PlayStation's own HUD code (DuckStation 2026-12-15): no box behind the panels - their dark insides and
 // rounded corners are the artwork. Each bar is two flat quads under the art's holes: the whole length dim (0,g,0) (0x80036f30,
 // 0x80037264) and the lit part (0,2g,0) (0x80036e74, 0x8003719c), g from the HUD colour (120).
 // Health: lit 0.8 a point (78 at 100) from x 225, yellow below 76, blinking red below 31; the digits stay white.
 // Ammo: 4 pixels a round up to 22 from x 48, red at 5 or fewer.
 // While the damage cooldown runs (0x8009a0b8, the port's 0xa0b30: 30 ticks after any hurt, acid burns included) the whole
 // HUD is drawn red - panels, bars, digits, the grenade/armour lines and the tracker (a 2026-12-15 recording, frame by frame:
 // red for 58 frames from each burn, normal for the 2 frames before the next).
 {constexpr unsigned g=120,lit=240;const bool hurt=hudRed();const bool blink=(blinkTicks>>2)&1;   /* 0x8008d380 bit 3: the PlayStation's 60 Hz frame count, so 4 game ticks lit, 4 dim */
  auto quad=[&](int left,int top,int right,int bottom,unsigned r,unsigned gg,unsigned b){rectangle(left,top,right-left,bottom-top,0xff000000u|(r<<16)|(gg<<8)|b);};
  const unsigned health=statusHealth,healthWidth=health>=100?78u:health*80/100;
  if(hurt)quad(225,22,303,48,g,0,0);else quad(225,22,303,48,0,g,0);
  if(healthWidth){if(hurt)quad(225,22,225+int(healthWidth),48,lit,0,0);else if(health<31){if(blink)quad(225,22,225+int(healthWidth),48,lit,0,0);else quad(225,22,225+int(healthWidth),48,g,0,0);}else if(health<76)quad(225,22,225+int(healthWidth),48,lit,lit,0);else quad(225,22,225+int(healthWidth),48,0,lit,0);}
  const unsigned rounds=std::min(22u,statusAmmo);
  if(hurt)quad(48,217,136,224,g,0,0);else quad(48,217,136,224,0,g,0);
  if(rounds){if(hurt||rounds<=5)quad(48,217,48+4*int(rounds),224,lit,0,0);else quad(48,217,48+4*int(rounds),224,0,lit,0);}
  const std::array<unsigned,3> panel=hurt?std::array<unsigned,3>{g,0,0}:std::array<unsigned,3>{g,g,g},digits=hurt?std::array<unsigned,3>{lit,0,0}:std::array<unsigned,3>{g,g,g};
  sprite(173,14,211,panel);number(statusAmmo,39,18,217,digits);
  sprite(174,215,19,panel);number(statusHealth,130,221,22,digits);}
 unsigned grenades=m.w(selectedWeapon==2?0xa0ac8:0xa0ad0);statusLines=(grenades?1:0)+(statusArmor?1:0);
 if(grenades){sprite(selectedWeapon==2?201:175,221,57);number(grenades,39,281,57,hudRed()?std::array<unsigned,3>{240,0,0}:std::array<unsigned,3>{128,128,128});}
 if(statusArmor){int y=grenades?72:57;sprite(176,221,y);number(statusArmor,39,281,y,hudRed()?std::array<unsigned,3>{240,0,0}:std::array<unsigned,3>{128,128,128});}
 if(showItemTimers){   /* Item timers (issue 71), drawn like Charge/Armour: the panel art's own font (ASCII c at descriptor c-9; '0' is 39), the name green, the value grey */
  const std::array<unsigned,3> green=hudRed()?std::array<unsigned,3>{240,0,0}:std::array<unsigned,3>{26,128,26},grey=hudRed()?std::array<unsigned,3>{240,0,0}:std::array<unsigned,3>{128,128,128};
  auto width=[&](const std::string& s){int w=0;for(char c:s){if(c==' '){w+=4;continue;}if(auto r=statusArt.rect(unsigned(c)-9))w+=r->width-1;}return w;};
  auto text=[&](const std::string& s,int x,int y,const std::array<unsigned,3>& tint){for(char c:s){if(c==' '){x+=4;continue;}const unsigned d=unsigned(c)-9;auto r=statusArt.rect(d);if(!r)continue;sprite(d,x,y,tint);x+=r->width-1;}};
  static const std::string names[]={"Boots","Lamp","Goggles"};unsigned line=statusLines;
  for(unsigned item=0;item<3;++item){const int seconds=itemSeconds(item);if(seconds<0)continue;const int y=57+15*int(line++);text(names[item],221,y,green);const std::string time=std::to_string(seconds/60)+":"+(seconds%60<10?"0":"")+std::to_string(seconds%60);text(time,313-width(time),y,grey);}   /* m:ss, ending where Charge's digits end */
 }
 if(statusHealth>100){unsigned bars=std::min(10u,std::max(1u,(std::min(200u,statusHealth)-100)/10));for(unsigned i=0;i<bars;++i){unsigned h=m.w(0x9cb60+i*2);rectangle(265+i*4,47-h,2,h,0xff003c78);   /* 0x80036b8c: 2 wide, (0,g/2,b) = (0,60,120) */}}
 for(auto [at,color]:backing)if(pixels[at]==color)pixels[at]=0;
 if(backingHidden){auto copy=pixels;for(int y=0;y<240;++y)for(int x=0;x<320;++x){if(copy[y*320+x])continue;bool edge=false;for(int dy=-1;dy<=1&&!edge;++dy)for(int dx=-1;dx<=1;++dx){int X=x+dx,Y=y+dy;if(X>=0&&X<320&&Y>=0&&Y<240&&copy[Y*320+X]){edge=true;break;}}if(edge)pixels[y*320+x]=0xff000000u;}}   /* HUD backing Hidden: a 1-pixel black outline keeps the digits and bars readable over bright scenes */
 statusPixels=0;for(auto pixel:pixels)statusPixels+=pixel!=0;return statusImage;
}

ExplorerHud::NetworkState ExplorerHud::networkState()const{return {selectedWeapon,mode,group,program,ammo,reloadTicks,trackerFrame,trackerTicks,trackerPause,trackerHold,flameActive,0,{opened[0],opened[1],opened[2],opened[3],opened[4]}};}
void ExplorerHud::networkState(const NetworkState& state){if(state.selected>4||state.mode>3||state.trackerFrame>7||state.reloadTicks>300||std::any_of(std::begin(state.opened),std::end(state.opened),[](unsigned short n){return n>100;}))throw std::runtime_error("Invalid co-op HUD state");for(unsigned i=0;i<5;++i)opened[i]=state.opened[i];if(state.selected!=selectedWeapon)select(state.selected);selectedWeapon=state.selected;mode=state.mode;group=state.group;program=state.program;ammo=state.ammo;reloadTicks=state.reloadTicks;trackerFrame=state.trackerFrame;trackerTicks=state.trackerTicks;trackerPause=state.trackerPause;trackerHold=state.trackerHold;flameActive=state.flameActive;soundCues.clear();}
