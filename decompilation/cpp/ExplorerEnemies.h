#pragma once
// Playable-host integration. Navigation/display bridges here are provisional,
// separate from the original routines in the recovered library.
#include "EnemyAI.h"
#include "WorldMovement.h"
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>
struct ExplorerSprite {unsigned width{},height{};int left{},top{};std::vector<unsigned> pixels;};
namespace trilogy::coop {struct Writer;struct Reader;}
class ExplorerEnemies {
public:
    void fireEnemyShot(unsigned entity){external(m,0x2a8bc,entity,0,0);}   // self-tests: an enemy bullet (0x80024e00) from this enemy
    ExplorerEnemies(trilogy::original::PlayerControlMemory,const std::filesystem::path&);
    void initialize(unsigned difficulty=1);
        bool lineOfSight(unsigned e,int yaw,unsigned distance)const;   // the PlayStation's 0x8002d058
    void impactSparks(unsigned projectile,unsigned surface);   // 0x2a4e8 (PS1 0x80024998): a round hits a wall, crate or floor
    void hitParticles(unsigned projectile,unsigned kind);      // 0x2a6e0: a round hits an alien (kind 8/9/10 debris and acid)
    bool lineOfFire(unsigned e,int yaw,unsigned distance);   // the PlayStation's 0x8002d764
    // The campaign keeps the map's area bits (cell +8) so enemies only notice the player from areas visible from theirs, as the
    // original; Survival, co-op and the isolation stage leave every cell in every area, as before.
    bool originalAreas=false;
    int eyeOffset=0;   // the original's head bob (0x80039824) on the 768 eye height: where shots and flame leave from
    void saveState(trilogy::coop::Writer&)const;void loadState(trilogy::coop::Reader&);   // save states (ExplorerSaveState.h)
    void crateEnemy(unsigned object,unsigned index);
    unsigned spawnSurvivalEnemy(unsigned index);
    void perchSurvivalQueen(unsigned entity);
    void releaseSurvivalQueen();
    void activateSurvivalQueen(unsigned entity);
    void killWithTrap(unsigned entity);
    void addExterminationAlly(unsigned entity);
    void healExterminationSquad();
    void moveExterminationSquad(const trilogy::original::Vec3s& player);   // the squad rides the elevator too
    const std::map<unsigned,unsigned>& exterminationSquad()const{return squadHealth;}
    unsigned squadAttacksAbsorbed=0;   // alien attacks that reached an ally
    // The marines' pulse rounds, drawn as the player's are (a short bright streak flying from the gun to the alien;
    // the hit itself lands as the shot is fired). age: ticks since the shot.
    struct SquadRound {trilogy::original::Vec3s from,to;unsigned age=0;};
    static constexpr double SquadRoundSpeed=768,SquadRoundLength=384;
    std::vector<SquadRound> squadRounds;
    unsigned squadShots=0;
    bool exterminationDowned(unsigned entity)const{return squadDowned.contains(entity);}
    bool reviveExterminationAlly(unsigned entity);   // a downed marine back up with a third of their health
    void preloadSurvivalEnemy(unsigned kind);
    void retireSurvivalCorpse(unsigned entity);
    void blast(unsigned position,unsigned cell);
    void trigger(unsigned delta,unsigned index);
    struct AttachmentState {unsigned entity{};int screenY=340;std::array<unsigned,2> programs{};};
    AttachmentState attachmentState()const{return {attachmentEntity,attachmentScreenY,attachmentPrograms};}void attachmentState(const AttachmentState& value){attachmentEntity=value.entity;attachmentScreenY=value.screenY;attachmentPrograms=value.programs;}
    std::function<void(unsigned)> coopTarget,coopEmitted;
    std::function<void(unsigned,bool)> coopProjectile;
    void tick(const trilogy::original::Vec3s&,unsigned health);
    unsigned health() const;
    void terrainDamage(unsigned amount,unsigned type,bool healthOnly=false);
    unsigned ventEmissions{},hazardHits{},ventsDisabled{};
    std::function<void(unsigned,unsigned,float,float,bool)> ambient;
    std::function<void(const std::wstring&)> hazardNotice;
    bool attached()const{return attachmentEntity!=0;}
    bool isAttachedEntity(unsigned e)const{return attachmentEntity==e;}
    int attachmentY()const{return attachmentScreenY;}
    const ExplorerSprite& attachmentSprite(unsigned half);
    unsigned attachments{},completedAttachments{};
    std::vector<unsigned> active() const;
    const ExplorerSprite& sprite(unsigned entity);
    static constexpr unsigned EliteGrenadeChance=40;   /* percent of an elite's rounds that go as grenades, besides a handler's own grenade attacks */
    std::vector<unsigned> praetorians,elites;   /* elites: a Randomised Elite squad's members (LevelExplorer), drawn black-clad */
    static ExplorerSprite eliteFrame(const ExplorerSprite& base);
    unsigned spawnExtraEnemy(unsigned index);   /* a Randomised Praetorian mini-boss (LevelExplorer): drawn from the Queen's frames, blue-black and with thicker arms and legs */
    static ExplorerSprite praetorianFrame(const ExplorerSprite& queen);
    // Development: every animation frame of the enemies now in the level (their animation tables walked), decoded.
    std::vector<const ExplorerSprite*> levelFrames();
    bool throwGrenade(const trilogy::original::Vec3s&,int yaw,int pitch,bool pulse,short movement=0,bool rocket=false);
    std::function<void(int,int,int)> explosion;
    bool fireWeapon(const trilogy::original::Vec3s&,int yaw,int pitch,unsigned weapon,short movement=0);
    // The aliens the Smart Gun would fire at now (fireWeapon's own rule, from the distances and bearings the enemies
    // last worked out): for the crosshair's lock-on boxes. Read only.
    std::vector<unsigned> smartGunTargets(int yaw);
    void tickProjectiles();
    bool shoot(const trilogy::original::Vec3s&,int yaw,int pitch,double focal);
    // Free look off: the shot's pitch towards the nearest live enemy or intact crate/barrel in front (within the player's
    // hit range, not behind a wall, roughly in line with where they face), so level shots still reach things above and
    // below; else fallback. weapon: the pistol skips barrels, which it can't harm.
    int autoAimPitch(const trilogy::original::Vec3s& position,int yaw,int fallback,unsigned weapon=1);
    std::function<void(unsigned,unsigned)> sound;
    std::function<void(unsigned)> droppedItem,projectileAction,levelAction;
    unsigned survivalSkulls=0, ammoUsed=0, accurateShots=0;
    bool rocketMan=false, explodingCorpses=false, knockbackParty=false;   // wacky cheats: grenades from every gun; enemies blow up when they die; hits throw enemies
    std::map<unsigned,int> corpseHealth;   // Exploding corpses: each enemy's health at the last tick
    struct Knock{float dx,dz;int speed;};std::map<unsigned,Knock> knocked;   // Knockback party: direction and speed
    void knockAway(unsigned entity);void slideKnocked();
    void kill(unsigned entity);   // straight into the original's death (0x30518), for tests
    unsigned flameKills{};
    unsigned shots{},hits{},kills{},movingTicks{},attackTicks{},decodedFrames{},unknownServices{},ledgeLeaps{},acidHits{},hatchLeaps{};
    std::map<unsigned,unsigned> effects;
    // Issue 54: the original fires an enemy bullet from the middle of the body (0x80024e00), not from the muzzle flash
    // on the firing frame, so the round flies from the wrong place. The shot itself is left as the original's (so
    // aiming, walls and hits do not change); it is drawn starting at the flash, the offset shrinking to nothing by the
    // time it reaches the player. side: along the camera's right, up: world up, flight: ticks to the player.
    struct MuzzleShot {short side{},up{};unsigned flight{1};};
    std::map<unsigned,MuzzleShot> muzzleShots;
    std::set<unsigned> playerRounds;   // the player's own pistol, pulse rifle and smartgun rounds in flight (drawn from the gun up close)
    static MuzzleShot muzzleOffset(unsigned kind);
    // Spent casings (PS1 0x80025280, after every pistol and shotgun round): a pistol casing (kind 21, PICKMOD M027 at half
    // size) or a shotgun shell (kind 20, M026), thrown from in front of the eye, falling 6 a tick and spinning, gone after 32
    // ticks. The original keeps them in its projectile pool; here they are drawn only, so they take no random numbers and
    // no pool records from the game (replays, co-op and save states are unchanged).
    struct Casing {double x,y,z,vx,vy,vz,px,py,pz;unsigned short ax,ay,az,pax,pay;unsigned life;bool shell;};
    std::vector<Casing> casings;unsigned casingSeed=0x2545f491u;
    void ejectCasing(bool shell,int yaw,int pitch,short movement);
    // Where an acid, blood or synthetic drop lands (PS1 0x80024b64): an 8-frame splash task (0x8003fc4c/fcc0/fd34, drawn by
    // 0x8003f8c0), 2 ticks a frame. Drawn only, as the casings.
    struct Splash {int x,y,z;unsigned kind,age;};
    std::vector<Splash> splashes;
    void tickEffects();   // casings and splashes, once a game tick (tickProjectiles)
private:
    std::map<unsigned,unsigned> squadHealth, squadCooldown;
    // Extermination: ticks of the firing pose / of the pain flash per ally; the target each alien chose (0 = the
    // player) and its countdown to choosing again; the ally the alien being run is after (0 = the player).
    std::map<unsigned,unsigned> squadFiring, squadHurt, squadChoice, squadRetarget;
    std::map<unsigned,unsigned> homeWait;   // ticks a facehugger in its vent has had no way to crawl out
    std::set<unsigned> hatchRescued;   // aliens already given their one leap out of something solid
    std::set<unsigned> squadDowned;
    std::map<unsigned,std::array<int,2>> squadLast;std::map<unsigned,unsigned> squadStuck;   // getting a marine unstuck
    bool squadCatchUp(unsigned entity,const trilogy::original::Vec3s& player,int nearest=2);
    void releaseSquadCell(unsigned entity);
    unsigned squadVictim=0;
    void tickExterminationAlly(unsigned entity,const trilogy::original::Vec3s& position);
    unsigned exterminationVictim(unsigned alien,const trilogy::original::Vec3s& player,unsigned playerHealth);
    using Mem=trilogy::original::PlayerControlMemory;
    Mem m;std::filesystem::path root;trilogy::original::PlayerControlService services,survivalServices;
public:
    void hurtPlayer(unsigned amount){services(m,0x3dee8,amount,4,0);}   /* split-screen Deathmatch: another player's hit, through the original damage routine (armour, pain sound) */
private:
    std::array<short,4096> sine{};unsigned ticks{},fireCooldown{};
    std::map<std::string,std::vector<std::vector<unsigned char>>> bundles;
    std::map<unsigned,unsigned> sectionForGroup;
    std::map<unsigned,bool> rawForGroup;
    std::map<std::string,std::vector<unsigned>> bundlePalettes;
    std::map<unsigned,ExplorerSprite> sprites,praetorianSprites,eliteSprites;std::map<unsigned,unsigned> ventOriginCells;
    unsigned perchedQueen{};
    std::map<unsigned,unsigned> survivalShotProjectiles;
    std::set<unsigned> survivalShotsHit;
    void applySurvivalSpawnModifiers(unsigned entity);
    unsigned survivalShotSerial=0;
    bool explosiveDamage=false, enemyGrenadeDamage=false;
    bool playerGrenadeDamage=false;
    std::vector<std::pair<unsigned,unsigned>> pendingChainBlasts;
    void flushChainBlasts();
    bool survivalMovement=false;
    std::array<unsigned char,128> stalledTicks{};
    unsigned attachmentEntity{};int attachmentScreenY=340;
    std::array<unsigned,2> attachmentPrograms{};
    void tickVent(unsigned task);void emitVent(unsigned entity,unsigned kind,int speed);
    bool attach(unsigned);void tickAttachment(unsigned);
    const ExplorerSprite& frameSprite(unsigned,unsigned,unsigned,unsigned);
    bool sight(unsigned,int,unsigned,bool) const;
    bool clearSegment(unsigned,int,int,int,int,bool) const;
    bool openLeap(unsigned,const trilogy::original::Vec3s&) const;
    bool podBeside(unsigned cell) const;
    bool navigate(unsigned,bool recovering=false);
    // The PlayStation's chase destinations (0x8002dc70, 0x8002e128, 0x8002e5c0, 0x8002e920), in the DOS build's slots.
    bool chaseNearPlayer(unsigned);bool chaseByNodes(unsigned,bool towardPlayer);bool wanderAhead(unsigned);
    bool usableTarget(unsigned e,bool allowPlayerMark)const;

    trilogy::original::PlayerControlResult external(Mem&,unsigned,unsigned,unsigned,unsigned);
    void loadBundle(const std::string&);
};
