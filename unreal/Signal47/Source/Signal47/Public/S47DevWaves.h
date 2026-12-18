#pragma once
#include "CoreMinimal.h"
#include "S47AlienAI.h"
#include "S47AlienInPlay.h"
#include "InputCoreTypes.h"

class US47Main;
class AS47Walker;
class FS47DevEvents;
class SWidget;
struct FHitResult;
struct FS47DevWaveBody;
struct FS47DevWaveHud;
struct FS47DevWaveFx;
class FS47InvasionStage;
class FS47InvasionTaken;
class FS47InvasionExtras;
class FS47InvasionVoices;

// DEV TOY, not part of the game (Tom, 13 November 2026: "lag fps mode skytespill med waves med aliens i og rundt SARO, brukes kun
// fra F10 dev"; the same day: it is to FEEL like a big shooter). A first-person wave shooter in the SARO yard, started and stopped
// only from F10 ("Wave shooter (dev toy)"). The Director never draws it, nothing of it is saved, and it does not start in a run
// nobody plays (but -S47DevWaves=auto, which puts a bot at the trigger for pictures). The rules live here as plain numbers and small
// structs so that -S47SelfTest holds them ("devWaves:" lines, from FS47DevFreeform::SelfTest). Everything in it is our own: an
// invented carbine (ArtSource/DevWaves), no other game's weapons, names, screen or sounds.
namespace S47DevWaves
{
 // INVASION-20261116 (Tom 16 Nov: «Wave shooter var faktisk morsomt. Endre tittelen til INVASION»): the kinds are the alien brain's
 // (S47AlienAI.h): Small, the small Roswell; Pale, the Pale One; Tall, the Tall One; Crab, the Pale One on all fours; Nordic; Cosmic.
 using EKind = S47AlienAI::EKind;
 enum class EPhase : uint8 { Off, Banner, Fight, Dead };

 inline constexpr int32 MagSize=30, StartReserve=150, MostReserve=300, CrateAmmo=120, CrateHeal=40, StartHealth=100, TouchDamage=12, WaveHeal=10, MostAtOnce=8, MostInWave=40;
 inline constexpr double ReloadSeconds=2.2, ShotGap=.1, TouchReach=S47AlienAI::TouchReach, TouchGap=.9, Range=120, BannerSeconds=7., CardSeconds=6., StreakGap=4., CrateReach=1.7;
 // The muzzle's light: never closer together than this, so at most three in any second (the project's flash limit), and none at
 // all with Calm flashes chosen in Settings. (The small glow at the muzzle itself is a sprite, not a light on the world.)
 inline constexpr double FlashGap=.34;
 // The Tall One reels when struck, but not again at once: fire cannot hold it in place.
 inline constexpr double StaggerSeconds=.55, StaggerRest=1.3;

 // ---- the waves (data, for the arenas, the boss wave, the records and the radio that come after: one row per wave) ----
 inline int32 WaveSize(int32 Wave) { return FMath::Clamp(3+3*FMath::Max(1,Wave),1,MostInWave); }     // 6, 9, 12 ... 40
 inline int32 WaveAtOnce(int32 Wave) { return FMath::Clamp(2+FMath::Max(1,Wave),1,MostAtOnce); }     // 3, 4, 5 ... 8
 inline double WaveSpeed(int32 Wave) { return FMath::Min(2.+.22*(FMath::Max(1,Wave)-1),4.2); }       // m/s; the player runs at about 3
 inline double WaveGap(int32 Wave) { return FMath::Max(.45,1.6-.12*(FMath::Max(1,Wave)-1)); }       // seconds between two coming out
 // Who comes: the first row that fits (from its wave on, Index % Every in [Offset, Offset+Count)); otherwise a small Roswell.
 // The Nordics come three together (they close round as a group).
 struct FMix { EKind Kind; int32 From, Every, Offset, Count; };
 inline constexpr FMix Mix[]={ {EKind::Tall,4,5,4,1}, {EKind::Cosmic,3,7,5,1}, {EKind::Crab,3,4,2,1}, {EKind::Nordic,2,8,5,3}, {EKind::Pale,2,3,1,1} };
 inline EKind KindOf(int32 Wave,int32 Index)
 {
  for(const FMix& R:Mix){const int32 At=((Index%R.Every)+R.Every)%R.Every;if(Wave>=R.From&&At>=R.Offset&&At<R.Offset+R.Count)return R.Kind;}
  return EKind::Small;
 }
 // The weather of a wave (Tom: «Forskjellige væreffekter som skifter mellom bølgene»): a clear night, wind and dust, rain and
 // lightning, fog; then round again.
 enum class EWeather : uint8 { Clear, Dust, Storm, Fog, Num };
 inline EWeather WeatherOf(int32 Wave) { return EWeather((FMath::Max(1,Wave)-1)%int32(EWeather::Num)); }
 SIGNAL47_API const TCHAR* WeatherName(EWeather W);
 // One wave as data: what the waves above say, and what the stage does with it (the score's piece, the craft between).
 struct FWaveDef { int32 Wave=1, Size=6, AtOnce=3; double Speed=2, Gap=1.6; EWeather Weather=EWeather::Clear; int32 Music=0; bool bUfo=true, bBoss=false; };
 inline FWaveDef WaveDef(int32 Wave)
 {
  FWaveDef D; D.Wave=FMath::Max(1,Wave); D.Size=WaveSize(D.Wave); D.AtOnce=WaveAtOnce(D.Wave); D.Speed=WaveSpeed(D.Wave); D.Gap=WaveGap(D.Wave);
  D.Weather=WeatherOf(D.Wave); D.Music=FMath::Min(D.Wave-1,4); D.bUfo=true; D.bBoss=D.Wave%5==0; // (bBoss: the boss wave, S47InvasionExtras::IsBoss)
  return D;
 }
 // Where a round is fought (a list, for the arenas to come): the area, the middle (three metres) and the way the player first faces.
 struct FArena { const TCHAR* Id; const TCHAR* Label; const TCHAR* Area; double X, Z, Yaw; };
 SIGNAL47_API const TArray<FArena>& Arenas();
 // The night INVASION is fought at (Tom: «Modusene må skje om natten, men ikke helt bekmørkt»): the clock is put at NightClock
 // unless it is already deep night, and the moon and sky fill are lifted (FS47Sky::InvasionLift) so the land and the shapes on it
 // read in a blue dark: never under MinNight times the night as approved at a half moon.
 inline constexpr double NightClock=40*60., MinNight=2.4, MostLift=9.;
 inline bool IsDeepNight(double ClockOfDay) { const double H=FMath::Fmod(FMath::Fmod(ClockOfDay,86400.)+86400.,86400.)/3600.; return H>=22.||H<4.; }
 inline double NightLift(double MoonK) { return FMath::Clamp(MinNight/FMath::Max(.05,MoonK),1.,MostLift); }

 // How many rounds each takes (a shot in the head counts double).
 inline int32 HealthOf(EKind K) { return S47AlienAI::Profile(K).Health; }
 inline double PaceOf(EKind K) { return S47AlienAI::Profile(K).Pace; }
 inline double HeightOf(EKind K) { return S47AlienAI::Profile(K).Height; }
 inline double RadiusOf(EKind K) { return S47AlienAI::Profile(K).Radius; }
 inline int32 ScoreOf(EKind K) { return S47AlienAI::Profile(K).Score; }
 inline bool HeadShot(EKind K,double HitHeight) { return K!=EKind::Crab&&HitHeight>=HeightOf(K)*.8; }
 inline int32 ShotDamage(bool bHead) { return bHead?2:1; }
 // Kills in a row, none more than StreakGap after the one before and no touch in between: every three more is one more times the score, to five.
 inline int32 StreakTimes(int32 Streak) { return FMath::Clamp(1+FMath::Max(0,Streak)/3,1,5); }
 // Who comes round the side: every third straight on, the others from the left and from the right (radians off the straight line).
 inline double FlankOf(int32 Serial) { const int32 S=((Serial%3)+3)%3; return S==0?0.:S==1?.95:-.95; }

 // ---- the guns: the SARO carbine (ours), and three of Tom's bought shotguns (Cosmos «FPS 4K Custom Modern Shotguns VOL.3», under
 // /Game/FPSShotguns_VOL3, never in Git). The carbine is held from the start; each shotgun is found in a supply crate (the crates
 // after waves 2 and 3, and the one after a boss wave: CrateGun). Keys 1 to 4, the wheel, or the pad's d-pad left and right.
 // A shotgun whose mesh this build lacks is still found and fired, in the carbine's body (CarbineShown). ----
 struct FWeapon
 {
  const TCHAR* Id; const TCHAR* Label; const TCHAR* Mesh; // Mesh: null for the carbine (its own parts)
  int32 Mag; double Gap, Reload, Spread, Kick; int32 Pellets, Damage;
  double Shell=0, Reach=0; // Shell: >0 loaded a shell at a time, seconds each (a shotgun; Gap is then the pump). Reach: metres, 0 = Range
 };
 inline constexpr int32 NumWeapons=4;
 SIGNAL47_API const FWeapon& Weapon(int32 I);
 inline bool IsShotgun(int32 I) { return I>0&&I<NumWeapons; }
 // The gun found in the crate a cleared wave leaves (-1: rounds only): the next not yet held, after wave 2, after wave 3 and after
 // each boss wave; and the first one in any later crate if the crates of waves 2 and 3 were never fetched.
 inline int32 CrateGun(int32 Cleared,const bool (&Own)[NumWeapons])
 {
  int32 Next=-1;
  for(int32 I=1;I<NumWeapons;++I)if(!Own[I]){Next=I;break;}
  if(Next<0||Cleared<2)return -1;
  if(Cleared<=3||WaveDef(Cleared).bBoss||Next==1)return Next;
  return -1;
 }
 // The carbine's own parts are shown for the carbine, and for a shotgun whose bought mesh is not in this build.
 inline bool CarbineShown(int32 Held,bool bMeshLoaded) { return Held<=0||!bMeshLoaded; }

 // ---- the reload, beat by beat (fractions of ReloadSeconds): the hand does one thing at a time, and each has its sound ----
 enum class EBeat : uint8 { Lower, MagOut, MagIn, BoltBack, BoltHome, Raise, Num };
 inline double BeatAt(EBeat B)
 {
  switch(B)
  {
  case EBeat::MagOut:return .17;
  case EBeat::MagIn:return .58;
  case EBeat::BoltBack:return .75;
  case EBeat::BoltHome:return .87;
  case EBeat::Raise:return .93;
  default:return 0.;
  }
 }
 inline EBeat BeatOf(double Frac) { EBeat B=EBeat::Lower; for(int32 I=0;I<int32(EBeat::Num);++I)if(Frac>=BeatAt(EBeat(I)))B=EBeat(I); return B; }

 // ---- the gun: a magazine and what is carried besides, a pause between shots, a reload that takes its time ----
 struct FGun
 {
  int32 Mag=MagSize, Reserve=StartReserve;
  double Reload=0, Cool=0;
  // the gun's own numbers (the carbine's unless Arm gives another's)
  int32 Cap=MagSize, Carry=MostReserve, Give=CrateAmmo;
  double Gap=ShotGap, ReloadS=ReloadSeconds;
  // a shotgun: a shell at a time (ShellS each, a shot stops it), the pump worked after each shot (Gap) and after loading from empty
  double ShellS=0;
  int32 Loaded=0; // shells put in during the last Step (one sound each)
  bool bRack=false, bRacked=false; // bRack: the reload began empty, the pump is owed at its end; bRacked: worked in the last Step
  void Arm(const FWeapon& W) { Cap=W.Mag; Gap=W.Gap; ShellS=W.Shell; ReloadS=ShellS>0?ShellS:W.Reload; Mag=Cap; Carry=FMath::Max(Cap*10,MostReserve*Cap/MagSize); Reserve=FMath::Min(Carry,Cap*5); Give=FMath::Max(Cap*4,1); Reload=0; Cool=0; bRack=false; }
  bool CanFire() const { return Mag>0&&(Reload<=0||ShellS>0)&&Cool<=0; }
  bool Fire() { if(!CanFire())return false; Reload=0; bRack=false; --Mag; Cool=Gap; return true; }
  bool Pumping() const { return ShellS>0&&Cool>0; }
  bool StartReload() { if(Reload>0||Mag>=Cap||Reserve<=0)return false; Reload=ReloadS; bRack=ShellS>0&&Mag==0; return true; }
  // 0 as it starts to 1 as the magazine is full (a shotgun: as this shell goes in); 0 with no reload under way.
  double ReloadFrac() const { return Reload>0?FMath::Clamp(1.-Reload/ReloadS,0.,1.):0.; }
  // True in the step the magazine is filled (from what is carried, as far as that goes).
  bool Step(double Dt)
  {
   Loaded=0; bRacked=false;
   Cool=FMath::Max(0.,Cool-Dt);
   if(Reload<=0)return false;
   Reload-=Dt;
   if(Reload>0)return false;
   if(ShellS>0)
   {
    for(;;)
    {
     if(Mag<Cap&&Reserve>0){ ++Mag; --Reserve; ++Loaded; }
     if(Mag>=Cap||Reserve<=0)break;
     Reload+=ShellS;
     if(Reload>0)return false;
    }
    Reload=0;
    if(bRack){ bRack=false; bRacked=true; Cool=FMath::Max(Cool,Gap); }
    return true;
   }
   Reload=0;
   const int32 Moved=FMath::Min(Cap-Mag,Reserve);
   Mag+=Moved; Reserve-=Moved;
   return true;
  }
  void Supply() { Reserve=FMath::Min(Carry,Reserve+Give); }
 };

 // ---- how wide the shots go, degrees: the stance (Ads 0 from the hip to 1 down the sights), the walk (Move 0 to 1), and what fire has added ----
 struct FSpread
 {
  double Bloom=0, Still=9;
  static double Base(double Ads,double Move) { return FMath::Lerp(1.05,.1,FMath::Clamp(Ads,0.,1.))+FMath::Clamp(Move,0.,1.5)*FMath::Lerp(.9,.22,FMath::Clamp(Ads,0.,1.)); }
  void Shot(double Ads) { const double A=FMath::Clamp(Ads,0.,1.); Bloom=FMath::Min(FMath::Lerp(3.2,.75,A),Bloom+FMath::Lerp(.42,.1,A)); Still=0; }
  void Step(double Dt) { Still+=Dt; if(Still>.11)Bloom=FMath::Max(0.,Bloom-Dt*7.); }
  double Deg(double Ads,double Move) const { return Base(Ads,Move)+Bloom; }
 };

 // A damped spring that rests at nothing: what a kick does to the view and to the gun in the hand.
 struct FSpring
 {
  double X=0, V=0;
  // Peak: about how far the kick throws it at this stiffness.
  void Kick(double Peak,double Hz) { V+=Peak*Hz*14.; }
  void Step(double Dt,double Hz,double Damp)
  {
   const double Om=2.*UE_DOUBLE_PI*Hz;
   for(double Left=FMath::Clamp(Dt,0.,.1);Left>1e-6;)
   {
    const double H=FMath::Min(Left,1./240.);
    Left-=H;
    V+=(-Om*Om*X-2.*Damp*Om*V)*H;
    X+=V*H;
   }
  }
 };

 inline int32 Hurt(int32 Health,int32 Damage) { return FMath::Max(0,Health-FMath::Max(0,Damage)); }
 inline bool FlashMay(double Now,double Last,bool bCalm) { return !bCalm&&Now-Last>=FlashGap; }

 // ---- one round: the waves in turn, the health, the score ----
 struct FRound
 {
  EPhase Phase=EPhase::Off;
  int32 Wave=0, ToCome=0, Out=0, Health=StartHealth, Score=0, Kills=0, Streak=0, BestStreak=0, Heads=0;
  double Wait=0, StreakLeft=0;
  bool bCrate=false; // a supply crate waits to be fetched
  void Begin() { *this=FRound(); Wave=1; ToCome=WaveSize(1); Phase=EPhase::Banner; Wait=BannerSeconds; }
  int32 Left() const { return ToCome+Out; }
  bool MaySpawn() const { return Phase==EPhase::Fight&&ToCome>0&&Out<WaveAtOnce(Wave); }
  void Spawned() { if(ToCome>0){ --ToCome; ++Out; } }
  // One that was out is gone without being shot (its body went with its world): it comes again.
  void Lost() { if(Out>0){ --Out; ++ToCome; } }
  // What the kill scored.
  int32 Killed(EKind K,bool bHead=false)
  {
   Out=FMath::Max(0,Out-1); ++Kills;
   if(bHead)++Heads;
   const int32 Got=ScoreOf(K)*FMath::Max(1,Wave)*StreakTimes(Streak)*(bHead?3:2)/2;
   Score+=Got; ++Streak; BestStreak=FMath::Max(BestStreak,Streak); StreakLeft=StreakGap;
   if(Phase==EPhase::Fight&&Left()==0)
   {
    ++Wave; ToCome=WaveSize(Wave); Phase=EPhase::Banner; Wait=BannerSeconds;
    Health=FMath::Min(StartHealth,Health+WaveHeal); bCrate=true;
   }
   return Got;
  }
  void Touched()
  {
   if(Phase!=EPhase::Fight)return;
   Health=Hurt(Health,TouchDamage); Streak=0; StreakLeft=0;
   if(Health<=0){ Phase=EPhase::Dead; Wait=CardSeconds; }
  }
  // True in the step the crate is taken: health comes back (the caller fills the gun).
  bool TakeCrate()
  {
   if(!bCrate||Phase==EPhase::Dead||Phase==EPhase::Off)return false;
   bCrate=false; Health=FMath::Min(StartHealth,Health+CrateHeal);
   return true;
  }
  // True once the "you went down" card has been up its time: the round is over, and a new one begins.
  bool Step(double Dt)
  {
   if(StreakLeft>0){ StreakLeft-=Dt; if(StreakLeft<=0){ StreakLeft=0; Streak=0; } }
   if(Phase==EPhase::Banner){ Wait-=Dt; if(Wait<=0){ Wait=0; Phase=EPhase::Fight; } }
   else if(Phase==EPhase::Dead){ Wait-=Dt; if(Wait<=0)return true; }
   return false;
  }
 };

 // How far along a shot (Eye, unit Dir; scene metres, y up) a standing body is hit, as an upright capsule from its feet; below 0: missed.
 inline double RayBody(const FVector& Eye,const FVector& Dir,const FVector& Feet,double Height,double Radius)
 {
  const FVector Low=Feet+FVector(0,Radius,0), Spine=FVector(0,FMath::Max(0.,Height-2*Radius),0), Off=Eye-Low;
  const double DirSpine=FVector::DotProduct(Dir,Spine), SpineLen2=Spine.SizeSquared(), DirOff=FVector::DotProduct(Dir,Off), SpineOff=FVector::DotProduct(Spine,Off);
  const double Den=SpineLen2-DirSpine*DirSpine;
  double Up=SpineLen2<1e-9||Den<1e-9?0.:FMath::Clamp((SpineOff-DirSpine*DirOff)/Den,0.,1.);
  double Along=FMath::Max(0.,DirSpine*Up-DirOff);
  if(SpineLen2>=1e-9){ Up=FMath::Clamp((SpineOff+DirSpine*Along)/SpineLen2,0.,1.); Along=FMath::Max(0.,DirSpine*Up-DirOff); }
  return FVector::Dist(Eye+Dir*Along,Low+Spine*Up)<=Radius?Along:-1.;
 }

 // What is given back when it stops: where the player stood and looked. (The clock is not moved at all: the night is held.)
 struct FStand
 {
  FVector Pos=FVector::ZeroVector;
  double FloorY=0, Yaw=0, Pitch=0;
  bool bCrouch=false;
  bool operator==(const FStand& O) const { return Pos==O.Pos&&FloorY==O.FloorY&&Yaw==O.Yaw&&Pitch==O.Pitch&&bCrouch==O.bCrouch; }
 };
}

// INVASION (Tom 16 Nov; was the DEV TOY wave shooter): the shooter itself. Owned by FS47DevFreeform (the F10 lines of a Freeform night), stepped from its Step.
class SIGNAL47_API FS47DevWaves
{
public:
 // INVASION-20261116: the title's look for INVASION ("bodycam" unless chosen otherwise on the title; S47Picture ids), and the
 // flow's hook that puts a look on the screen ("": the player's own look back). The lock: set by the title from
 // S47Unlocks::InvasionOpenNow() (LOOP-R12A-20261117: Ward's assessment read, or s47.invasion.Lock=0 in development).
 static FString& Look();
 static TFunction<void(const FString&)>& LookHook();
 static bool bInvasionUnlocked;
 explicit FS47DevWaves(US47Main* InM);
 ~FS47DevWaves();
 // The F10 group "Wave shooter (dev toy)": start and stop.
 void AddEntries(FS47DevEvents& E);
 void Step(double Dt);
 void Start();
 // Over at once: the bodies away, the gun and the screen gone, the player back where they stood, every hold let go.
 void Stop(const TCHAR* Why);
 bool Running() const { return Round.Phase!=S47DevWaves::EPhase::Off; }
 // The shooter runs in this game: asked by what must wait (the session's Held, OneAtATime, the Director, the rhythm, the taking, saving).
 static bool On(const US47Main* InM);
 // PADALL-20261201: the shooter runs in any game (the pad's LB layer stands aside: LB is the flash)
 static bool AnyOn();
 // -S47DevWaves=auto on the command line: a developer run that starts the shooter by itself with a bot at the trigger, for pictures.
 // D76-MENU (Tom 16 Nov): the title's WAVES (DEV) in this process: the next night started starts the shooter as -S47DevWaves=play
 // would (a person at the keys, no bot), once it is in the player's hands at SARO. False takes the wish back (the title).
 static void PlayNow(bool bWant);
 static bool SelfTest(TArray<FString>& Lines);
 // ALIEN-INPLAY-20261120 (S47AlienInPlay.h): an encounter of the figures' brain in a normal Freeform night is under way for this game,
 // and its bodies in plain view (S47AlienInPlay::Live, PhotoBodies).
 static bool InPlayOn(const US47Main* InM);
 // INVASION-PAD-20261124: while INVASION runs, a key of the game's own action that INVASION uses for something else (the pad's X
 // reloads, its D-pad left and right change the gun, its LB is the flash; the camera's key is the flash) or that has no place in it
 // (the field camera, the walkie) is not the game's: the HUD's key loop asks before it answers one.
 static bool TakesKey(const US47Main* InM,FName Action,const FKey& Key);
 // INVASION-TOAST-20261124: Freeform's own lines (its tasks, its guidance, its gear) are not put up while INVASION runs; INVASION's
 // own are, said inside an FSpeaks. US47UI::Toast asks.
 static bool HoldsToast(const US47Main* InM);
 // INV-SNEAK-20261202 (S47InvasionSneak.h): the gun's lamp put out with the light key (s47.inv.Sneak).
 bool GunLampDark() const;
 struct FSpeaks { FSpeaks(); ~FSpeaks(); };
 static void InPlayPhotoBodies(const US47Main* InM,TArray<S47AlienInPlay::FPhotoBody>& Out);
private:
 US47Main* M=nullptr;
 S47DevWaves::FRound Round;
 S47DevWaves::FGun Gun;
 // ---- the guns in the hand: one magazine each, the one held, and the arena fought in ----
 S47DevWaves::FGun Guns[S47DevWaves::NumWeapons];
 int32 Held=0, ArenaIndex=0;
 bool bHave[S47DevWaves::NumWeapons]={};
 void Arm(int32 Index,bool bSay);
 void StepSwitch(const class APlayerController* PC);
 void Pellet(const FVector& AimUE,bool bTracer,bool bMarks,int32& Kills);
 // ---- the stage: the night, the weather, the craft between the waves, the score ----
 TSharedPtr<FS47InvasionStage> Stage;
 // INVASION-ABDUCTION: at no health the player is taken before the card (S47InvasionTaken.h)
 TSharedPtr<FS47InvasionTaken> Taken;
 TSharedPtr<FS47InvasionVoices> Voices; // INVASION-VOICES-20261116
 bool bLookSet=false;
 TSharedPtr<FS47InvasionExtras> Extras; // INVASION-EXTRAS-20261116: the boss wave, the post, the radio, the flash, slow motion, the records
 // ---- Freeform's watchers (-S47AlienAI, F10): the same bodies and brain, never touching ----
 bool bWatching=false;
 double FreeVoiceAt=-1e9; // AMBIENT2-20261116: when a Freeform watcher was last heard (Age)
 void StartWatch();
 void StopWatch();
 void StepWatch(double Dt);
 // ---- ALIEN-INPLAY-20261120: the same watchers in a normal Freeform night (S47AlienInPlay.h): the gate once a second, one encounter
 // a night (the forewarning, the bodies out of sight, the brain), and what it leaves (the record, their attention, the rest) ----
 bool bInPlay=false,bPlayHalfSaid=false;
 S47AlienInPlay::EPhase PlayPhase=S47AlienInPlay::EPhase::Idle;
 S47AlienInPlay::FOutcome PlayOut,PlayLast;
 int32 PlayNight=0,PlayCapNight=0,PlaySeed=0,PlayOpenNight=0,PlayEver=0;
 double PlayT=0,PlayGateWait=0,PlayOpenFor=0,PlayAttention0=0,PlayLastPoints=0,PlaySignWait=0;
 FVector PlayWarnAt=FVector::ZeroVector,PlayFrom=FVector::ZeroVector;
 FString PlayWhy,PlayArea,PlayLastKey;
 TArray<S47AlienAI::FSpawnSpot> PlaySpots; // where each came out, as the rules judged it
 S47AlienAI::FSpawnSpot LastSpot;          // Spawn's last: the spot as judged
 FS47DevWaveBody* LastBody=nullptr;        // Spawn's last: the body put out
 TSharedPtr<struct FS47AlienInPlayTest> PlayTest; // -S47AlienInPlayTest
 S47AlienInPlay::FGate ReadPlayGate() const;
 FString PlayBusy() const;
 void PostPlaySign(const FVector& At,bool bComing,double Seconds) const;
 void StepPlayGate(double Dt);
 void BeginInPlay(const S47AlienInPlay::FVerdict& V,const S47AlienInPlay::FGate& G);
 void StepPlay(double Dt);
 void EndInPlay(const TCHAR* Why,bool bConsequence);
 void StepPlayTest(double Dt);
 void DrawDebug(const FS47DevWaveBody& B) const;
 S47DevWaves::FSpread Spread;
 // ---- what is given back ----
 S47DevWaves::FStand Stood;
 FString StoodArea;
 double StoodClock=0;
 TFunction<void(const FString&)> StoodUse;
 TWeakObjectPtr<AS47Walker> Shooter;
 S47DevWaves::FStand ReadStand() const;
 void WriteStand(const S47DevWaves::FStand& S) const;
 FString WhyNot() const;
 FString WhyOff() const;
 void Say(const FString& Text,float Seconds=5) const;
 // A new round after the card: bodies away, the gun full, back at the yard's middle.
 void Restart();
 // ---- the aliens ----
 TArray<TSharedPtr<FS47DevWaveBody>> Bodies;
 // INVASION-R2: the rooms and the doors of the arena (the way through), and the doors held open while it runs
 TSharedPtr<struct FS47InvasionNav> Nav;
 bool bNoKind[int32(S47DevWaves::EKind::Num)]={};
 int32 BodySerial=0, SpawnSerial=0;
 double SpawnWait=0, SpawnDry=0;
 FS47DevWaveBody* Take(S47DevWaves::EKind Want);
 // (At: put out exactly there, asked by -S47InvasionPathTest; else where PickSpot says)
 bool Spawn(TOptional<S47DevWaves::EKind> Kind=TOptional<S47DevWaves::EKind>(),double Near=0,const FVector* At=nullptr);
 // Where one may come out now (never near, in view, seen or indoors: S47AlienAI::SpawnOk); bGate: the arena's ways in may say so.
 bool PickSpot(double Near,bool bGate,FVector& Out,S47AlienAI::FSpawnSpot& OutSpot);
 void StepBody(FS47DevWaveBody& B,double Dt);
 // INVASION-PATH-20261124 (S47AlienPath.h; s47.invasion.Pathing): the grid of the arena's walk, read a slice a frame; where a
 // body heads over it (false: no way known, as before this step); its step, kept out of walls and off the others; one held too long
 // taken out and put in again at a way in, out of sight; the log and the lines of s47.invasion.PathDebug; -S47InvasionPathTest.
 TSharedPtr<struct FS47InvasionPathing> Pathing;
 void StepPathing(double Dt);
 bool PathSteer(FS47DevWaveBody& B,const S47AlienAI::FIntent& I,const FVector2D& Player,const FVector2D& GoalAt,bool bGoal,double StopM,double Dt,double& Head,double& WantPace);
 double PathMove(FS47DevWaveBody& B,double Head,double Moved,double Dt);
 bool Relocate(FS47DevWaveBody& B);
 void StepPathTest(double Dt);
 bool PathClear(const FS47DevWaveBody& B,double Heading) const;
 void Show(FS47DevWaveBody& B,bool bShow,double Dt) const;
 void PutAway(FS47DevWaveBody& B) const;
 // ---- the gun in the hand, what it throws out, what it sounds like, the bot (all built at Start and gone at Stop) ----
 TSharedPtr<FS47DevWaveFx> Fx;
 double Age=0, FightAge=0, HurtSaid=-10, LastFlash=-10, LastShot=-10, TailOwed=-1, HeartWait=0;
 int32 ShotSerial=0, LastBeat=-1;
 bool bTriggerWas=false;
 void BuildGun();
 void DropGun();
 void PoseGun(double Dt);
 void Fire(bool bPulled);
 void Reload();
 void StepReload(double Dt);
 void StepCrate(double Dt);
 void StepSound(double Dt);
 void StepBot(double Dt);
 void StepAuto(double Dt);
 void StepPictures(double Dt);
 void Strike(const FHitResult& Wall,const FVector& DirUE);
 // ---- the screen ----
 TSharedPtr<FS47DevWaveHud> HudText;
 TSharedPtr<SWidget> Hud;
 void ShowHud(bool bShow);
 void WriteHud(double Dt);
};
