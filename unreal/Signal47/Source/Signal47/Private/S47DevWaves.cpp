#include "S47DevWaves.h"
#include "S47DevWavesInternal.h"

DEFINE_LOG_CATEGORY(LogS47DevWaves);

namespace S47DevWavesLocal
{
 FS47DevWaves*& Live(){static FS47DevWaves* P=nullptr;return P;}
 // ALIEN-INPLAY-20261120: the owner of an encounter in a normal night under way (S47AlienInPlay::Live)
 FS47DevWaves*& PlayLive(){static FS47DevWaves* P=nullptr;return P;}

 // -S47DevWaves=play: a person plays (no bot): the title's WAVES (DEV) line relaunches a Freeform test run with this, and the shooter
 // starts as soon as the night is in the player's hands. Never in a self-test.
 bool PlayFlag()
 {
  static const bool bPlay=[]
  {
   const TCHAR* Cmd=FCommandLine::Get();
   FString V;
   return FParse::Value(Cmd,TEXT("S47DevWaves="),V)&&V.Equals(TEXT("play"),ESearchCase::IgnoreCase)&&!FParse::Param(Cmd,TEXT("S47SelfTest"));
  }();
  return bPlay;
 }

 // D76-MENU: the title's WAVES (DEV) in this process (FS47DevWaves::PlayNow), as -S47DevWaves=play; and StepAuto's own wait,
 // started again with each wish
 bool& Asked(){static bool b=false;return b;}
 FAutoWait& AutoWait(){static FAutoWait W;return W;}

 bool AutoFlag()
 {
  // (the command line does not change: read once, not every frame)
  static const bool bAuto=[]
  {
   const TCHAR* Cmd=FCommandLine::Get();
   FString V;
   return FParse::Value(Cmd,TEXT("S47DevWaves="),V)&&V.Equals(TEXT("auto"),ESearchCase::IgnoreCase)&&!FParse::Param(Cmd,TEXT("S47SelfTest"));
  }();
  return bAuto;
 }

 // A run nobody plays, or one that tries every F10 line by itself: the shooter is never started there (but for -S47DevWaves=auto,
 // which asks for exactly that).
 bool NobodyPlays()
 {
  const TCHAR* Cmd=FCommandLine::Get();
  FString Dir;
  if(FParse::Param(Cmd,TEXT("S47SelfTest"))||FParse::Value(Cmd,TEXT("S47DevSweep="),Dir)||FParse::Value(Cmd,TEXT("S47DevEventsContract="),Dir)||FParse::Value(Cmd,TEXT("S47DevProof="),Dir)||FParse::Value(Cmd,TEXT("S47ShotStills="),Dir))return true;
  if(AutoFlag()||PlayFlag()||Asked()||S47AlienPath::TestFlag())return false;
  return FApp::IsUnattended()||FParse::Param(Cmd,TEXT("unattended"))||FParse::Param(Cmd,TEXT("S47SmokeTest"));
 }

 const TCHAR* KindName(S47DevWaves::EKind K) { return S47AlienAI::KindName(K); }
 const S47DevWaves::FArena& ArenaAt(int32 I) { const TArray<S47DevWaves::FArena>& A=S47DevWaves::Arenas(); return A[FMath::Clamp(I,0,A.Num()-1)]; }

 // What a round struck, by the names of the thing and what it is made of (the world has no physical materials).
 ESurf SurfOf(const FHitResult& Hit)
 {
  FString Name;
  if(const UPrimitiveComponent* C=Hit.GetComponent())
  {
   Name=C->GetName();
   if(const UMaterialInterface* Mat=C->GetMaterial(0))Name+=TEXT(" ")+Mat->GetName();
  }
  Name=Name.ToLower();
  static const TCHAR* const Metal[]={TEXT("metal"),TEXT("steel"),TEXT("iron"),TEXT("tin"),TEXT("alu"),TEXT("rust"),TEXT("galv"),TEXT("dish"),TEXT("truck"),TEXT("pipe"),TEXT("fence"),TEXT("tank"),TEXT("antenna"),TEXT("sign"),TEXT("door"),TEXT("barrel"),TEXT("chrome"),TEXT("jeep"),TEXT("mast")};
  for(const TCHAR* K:Metal)if(Name.Contains(K))return ESurf::Metal;
  static const TCHAR* const Dirt[]={TEXT("sand"),TEXT("dirt"),TEXT("ground"),TEXT("soil"),TEXT("gravel"),TEXT("terrain"),TEXT("desert"),TEXT("grass"),TEXT("relief"),TEXT("caliche")};
  for(const TCHAR* K:Dirt)if(Name.Contains(K))return ESurf::Dirt;
  return Hit.ImpactNormal.Z>.7?ESurf::Dirt:ESurf::Stone;
 }
}

FS47DevWaves::FS47DevWaves(US47Main* InM):M(InM){}

// ---------- INVASION-20261116: the data ----------

// ---------- INVASION-R2: the arena's rooms and doors ----------
namespace S47DevWavesNav
{
 using namespace S47AlienAI;
 // Every door of the arena open while INVASION runs (Tom 16 Nov: «SARO-dørene er låst i INVASION; de skal være åpne»): the web's
 // doors and the east wing's, without a word to the save (the web's change hook is let go while they are set, and they are given
 // back as they stood when it ends; saving waits while it runs).
 void HoldDoors(US47Main* M,FS47InvasionNav& N,bool bHold)
 {
  if(!M||!M->Web)return;
  AS47Web* Web=M->Web.Get();
  const TFunction<void(const FString&,bool)> Hook=Web->OnDoorChanged;
  Web->OnDoorChanged=nullptr;
  if(bHold&&!N.bWebHeld)
  {
   N.WebDoors=Web->DoorStates();
   for(const TPair<FString,bool>& D:N.WebDoors)if(!D.Value)Web->SetDoorById(D.Key,true,true);
   N.bWebHeld=true;
  }
  else if(!bHold&&N.bWebHeld)
  {
   for(const TPair<FString,bool>& D:N.WebDoors)if(!D.Value)Web->SetDoorById(D.Key,false,true);
   N.bWebHeld=false;
  }
  Web->OnDoorChanged=Hook;
  if(M->EastWing&&M->EastWing->Built()&&N.bWingHeld!=bHold){M->EastWing->HoldOpen(bHold);N.bWingHeld=bHold;}
  int32 Shut=0;for(const TPair<FString,bool>& D:N.WebDoors)Shut+=D.Value?0:1;
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: %d doors of %d %s"),Shut,N.WebDoors.Num(),bHold?TEXT("opened for the round (and the east wing's)"):TEXT("shut again as they were (and the east wing's given back)"));
 }

 // The openings between thin pieces of wall in one line (a door's gap): Out gets a portal for each gap of 0.7 to 4.6 m.
 void Gaps(const TArray<FS47Rect>& Walls,TArray<FPortal>& Out)
 {
  const auto Thin=[](const FS47Rect& R,bool bAlongX){const double X=R.MaxX-R.MinX,Z=R.MaxZ-R.MinZ;return bAlongX?Z<.45&&X>.3:X<.45&&Z>.3;};
  for(int32 I=0;I<Walls.Num();++I)
  {
   const FS47Rect& A=Walls[I];
   for(const bool bAlongX:{true,false})
   {
    if(!Thin(A,bAlongX))continue;
    // the nearest piece in the same line after this one's end
    double BestGap=1e9;const FS47Rect* Next=nullptr;
    for(int32 J=0;J<Walls.Num();++J)
    {
     const FS47Rect& B=Walls[J];
     if(J==I||!Thin(B,bAlongX))continue;
     const double Line=bAlongX?FMath::Abs((A.MinZ+A.MaxZ)-(B.MinZ+B.MaxZ))*.5:FMath::Abs((A.MinX+A.MaxX)-(B.MinX+B.MaxX))*.5;
     if(Line>.08)continue;
     const double Gap=bAlongX?B.MinX-A.MaxX:B.MinZ-A.MaxZ;
     if(Gap>-.01&&Gap<BestGap){BestGap=Gap;Next=&B;}
    }
    if(!Next||BestGap<.7||BestGap>4.6)continue;
    FPortal P;
    P.Id=A.Id+TEXT("|")+Next->Id;
    if(bAlongX){P.Mid=FVector2D((A.MaxX+Next->MinX)*.5,(A.MinZ+A.MaxZ)*.5);P.Through=FVector2D(0,1);}
    else{P.Mid=FVector2D((A.MinX+A.MaxX)*.5,(A.MaxZ+Next->MinZ)*.5);P.Through=FVector2D(1,0);}
    P.Half=BestGap*.5;
    Out.Add(P);
   }
  }
 }

 // The rooms and doors of the arena now under the player (SARO: the station's rooms and the east wing's four).
 void Build(US47Main* M,FS47InvasionNav& N)
 {
  N.Rooms.Reset();N.Portals.Reset();
  if(!M||!M->Web||!M->Web->IsLoaded())return;
  N.Area=M->Web->Area();
  const TArray<FS47Rect>& Zones=M->Web->Zones();
  if(N.Area==TEXT("saro"))
  {
   // the station: the control room (the export's first walk, round the middle), the corridor, the records room, the lab
   for(const FS47Rect& Z:Zones)
   {
    const bool bControl=Z.Id.IsEmpty()&&Z.MinX<0&&Z.MaxX>0&&Z.MinZ<0&&Z.MaxZ>0&&Z.MaxX-Z.MinX<14;
    if(bControl||Z.Id==TEXT("corridor")||Z.Id==TEXT("records")||Z.Id==TEXT("lab"))
     N.Rooms.Add({FBox2D(FVector2D(Z.MinX,Z.MinZ),FVector2D(Z.MaxX,Z.MaxZ)),bControl?FString(TEXT("control room")):Z.Id});
   }
   if(M->EastWing&&M->EastWing->Built())
   {
    static const TCHAR* const Names[]={TEXT("wing lab"),TEXT("wing parts"),TEXT("wing calibration"),TEXT("garage")};
    for(int32 I=0;I<4;++I)N.Rooms.Add({FS47EastWing::Room(I),Names[I]});
   }
  }
  // the web's doors: each door's walk across its doorway (its id ends in Door, or a gate), the way through its long side
  for(const FS47Rect& Z:Zones)
  {
   if(!Z.Id.EndsWith(TEXT("Door"))&&Z.Id!=TEXT("gate"))continue;
   FPortal P;P.Id=Z.Id;
   P.Mid=FVector2D((Z.MinX+Z.MaxX)*.5,(Z.MinZ+Z.MaxZ)*.5);
   const bool bX=Z.MaxX-Z.MinX>=Z.MaxZ-Z.MinZ;
   P.Through=bX?FVector2D(1,0):FVector2D(0,1);
   P.Half=(bX?Z.MaxZ-Z.MinZ:Z.MaxX-Z.MinX)*.5;
   N.Portals.Add(P);
  }
  // and every opening between two pieces of wall in a line (the east wing's doors, its inner doorways, the roll-up)
  TArray<FS47Rect> Walls;
  for(const FS47Rect& C:M->Web->Colliders())if(!C.Id.Contains(TEXT("lock-")))Walls.Add(C);
  TArray<FPortal> Found;Gaps(Walls,Found);
  for(const FPortal& P:Found)if(!N.Portals.ContainsByPredicate([&](const FPortal& Q){return FVector2D::Distance(P.Mid,Q.Mid)<.8;}))N.Portals.Add(P);
  LinkPortals(N.Portals,N.Rooms);
  N.Portals.RemoveAll([](const FPortal& P){return P.A==P.B;});
  FString Said;
  for(const FPortal& P:N.Portals)Said+=FString::Printf(TEXT(" %s(%s>%s)"),*P.Id,P.A>=0?*N.Rooms[P.A].Id:TEXT("out"),P.B>=0?*N.Rooms[P.B].Id:TEXT("out"));
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: %d rooms and %d doors in %s:%s"),N.Rooms.Num(),N.Portals.Num(),*N.Area,*Said);
 }

 // A spot in a room or under a roof: none comes out there (and so never in the room the player is in).
 bool Indoors(const FS47InvasionNav* N,UWorld* World,const FVector& At,const AActor* Ignore)
 {
  if(N&&RoomAt(N->Rooms,FVector2D(At.X,At.Z))>=0)return true;
  if(FS47EastWing::Footprint().IsInsideOrOn(FVector(At.X,At.Y,At.Z))&&N&&N->Area==TEXT("saro"))return true;
  if(!World)return false;
  FCollisionQueryParams Up(SCENE_QUERY_STAT(S47DevWavesRoof),true,Ignore);
  FHitResult Roof;
  return World->LineTraceSingleByChannel(Roof,S47Three::ToUE(At+FVector(0,.6,0)),S47Three::ToUE(At+FVector(0,9.,0)),ECC_Visibility,Up);
 }
}

// LOOP-R12A-20261117: intended, not a bug: only the value until the title is built (a run that never shows it). US47Flow::ShowTitle sets it
// from S47Unlocks::InvasionOpenNow() each time: open while s47.invasion.Lock=0 (development); with 1, locked until Ward's assessment is read.
bool FS47DevWaves::bInvasionUnlocked=true;
FString& FS47DevWaves::Look(){static FString L=TEXT("bodycam");return L;}
TFunction<void(const FString&)>& FS47DevWaves::LookHook(){static TFunction<void(const FString&)> F;return F;}

const TCHAR* S47DevWaves::WeatherName(EWeather W)
{
 switch(W){case EWeather::Dust:return TEXT("wind and dust");case EWeather::Storm:return TEXT("rain and lightning");case EWeather::Fog:return TEXT("fog");default:return TEXT("a clear night");}
}

const TArray<S47DevWaves::FArena>& S47DevWaves::Arenas()
{
 // The SARO yard, as F10's "Go: SARO yard", then the others (INVASION-EXTRAS-20261116: S47InvasionArenas)
 static const TArray<FArena> All=S47InvasionArenas::AsArenas();
 return All;
}


const S47DevWaves::FWeapon& S47DevWaves::Weapon(int32 I)
{
 // Our carbine, then three of Tom's six (Cosmos «FPS 4K Custom Modern Shotguns VOL.3»; the whole gun is Meshes/SM_<name>_00a, 1.2 to
 // 3.3 MB, the 01a-01l and 02b-02r beside it its loose parts: stock, slide, sights, shells). The three least far from 1986: the 3Dem 12G
 // and the P12 AWS, plain tube-fed pumps, and the Perun (its own plain albedo, no glow map); the Sweeper carries a glow texture
 // (TX_Sweeper_01a_EMM) and a 12-round drum, the Shockstorm X94 a 20-round drum, the Vita Mortem a name and five rounds that are no
 // pump's. Every shotgun: 8 to 10 pellets, a short reach, a hard kick, the pump between shots (Gap), 6 to 8 shells loaded one at a time.
 static const FWeapon All[NumWeapons]={
  {TEXT("carbine"),TEXT("SARO SEC-7 CARBINE"),nullptr,30,.1,2.2,0.,1.,1,1},
  {TEXT("3dem12g"),TEXT("3DEM 12G PUMP"),TEXT("/Game/FPSShotguns_VOL3/Meshes/SM_3Dem12G_00a.SM_3Dem12G_00a"),6,.72,3.,5.5,2.6,9,1,.52,24.},
  {TEXT("p12aws"),TEXT("P12 AWS PUMP"),TEXT("/Game/FPSShotguns_VOL3/Meshes/SM_P12AWS_00a.SM_P12AWS_00a"),8,.78,3.6,6.5,2.3,8,1,.46,22.},
  {TEXT("perun"),TEXT("PERUN 12G PUMP"),TEXT("/Game/FPSShotguns_VOL3/Meshes/SM_Perun_00a.SM_Perun_00a"),7,.84,3.5,5.,3.,10,1,.56,26.},
 };
 return All[FMath::Clamp(I,0,NumWeapons-1)];
}

FS47DevWaves::~FS47DevWaves()
{
 // The game itself is going: nothing is given back, only let go.
 if(S47DevWavesLocal::PlayLive()==this)S47DevWavesLocal::PlayLive()=nullptr;
 if(S47DevWavesLocal::Live()==this)
 {
  S47DevWavesLocal::Live()=nullptr;
  FS47ScriptPlayer::Hold(S47DevWavesLocal::HoldName,false);
 }
 Fx.Reset();
 if(Hud&&!IsEngineExitRequested()&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef());
 Hud.Reset();
}

bool FS47DevWaves::AnyOn()
{
 const FS47DevWaves* W=S47DevWavesLocal::Live();
 return W&&W->Running();
}

bool FS47DevWaves::On(const US47Main* InM)
{
 const FS47DevWaves* W=S47DevWavesLocal::Live();
 return InM&&W&&W->M==InM&&W->Running();
}

void FS47DevWaves::PlayNow(bool bWant)
{
 if(S47DevWavesLocal::Asked()==bWant)return;
 S47DevWavesLocal::Asked()=bWant;
 if(bWant)S47DevWavesLocal::AutoWait()=S47DevWavesLocal::FAutoWait();
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: %s"),bWant?TEXT("asked for from the title (WAVES (DEV), in this process)"):TEXT("the title's wish taken back"));
}

void FS47DevWaves::Say(const FString& Text,float Seconds) const
{
 const FSpeaks Mine; // (INVASION-TOAST-20261124: its own lines are put up while it runs)
 if(M&&M->UI)M->UI->Toast(Text,Seconds);
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: %s"),*Text);
}

void FS47DevWaves::AddEntries(FS47DevEvents& E)
{
 E.AddFreeform(S47DevWavesLocal::MenuGroup,TEXT("INVASION: start"),
  TEXT("INVASION (the title's own line starts it too). Puts you in the SARO yard at night with the SARO security carbine, and three pump shotguns to be found in the supply crates after waves 2 and 3 and after a boss wave (keys 1 to 4, the wheel or the d-pad; -S47ShotgunsNow holds them from the start); they come in waves, each wave its own weather, a craft over the yard between them. Left mouse fires, right mouse aims down the sights, R reloads, Shift runs. A supply crate is marked between waves. The night waits, nothing is saved, and you are put back where you stood when it stops."),
  [this]{Start();});
 FS47InvasionExtras::AddEntries(E,S47DevWavesLocal::MenuGroup,M);
 E.AddFreeform(S47DevWavesLocal::MenuGroup,TEXT("INVASION: stop"),
  TEXT("Ends INVASION at once: the figures and the gun gone, you back where you stood, the night, the weather and the look as they were."),
  [this]
  {
   if(Running())Stop(TEXT("stopped from F10"));
   else Say(TEXT("INVASION is not running."),3);
  });
 // ALIEN-AI-20261116 (Tom: «Fiende-AI-en må også kunne brukes i normalt spill»): the same brain in an ordinary Freeform night, never
 // touching: two figures that watch, keep low, slip away and are gone. Behind -S47AlienAI until it is tried.
 if(S47AlienAI::FreeformOn())
 {
  E.AddFreeform(S47DevWavesLocal::MenuGroup,TEXT("Figure AI: watchers (Freeform, never touch)"),
   TEXT("-S47AlienAI: a Tall One and a small Roswell out in the dark round you with the figures' brain in its Freeform use: they watch, keep their distance, go low, slip away when you come near or look at them too long, and vanish. They never touch. -S47AlienAIDebug shows each one's state over its head."),
   [this]{if(bWatching)StopWatch();else StartWatch();});
 }
}

// Why it may not begin now (empty: it may). As the director's camera asks: nothing of the night is cut off half way.
FString FS47DevWaves::WhyNot() const
{
 if(S47DevWavesLocal::NobodyPlays())return TEXT("a run nobody plays");
 if(!M||M->Mode!=US47Main::EMode::Play||M->bPausedByMenu)return TEXT("not in play");
 const FS47FreeformSession* F=M->Freeform.Get();
 if(!M->IsFreeform()||!F||!F->Active())return TEXT("Freeform only");
 const AS47Walker* W=M->Player.Get();
 if(!W||!W->IsActive()||!M->Web||!M->Web->IsLoaded()||!M->World)return TEXT("the player is not in your hands");
 if(M->World->bDriving)return TEXT("at the wheel");
 if(!S47InvasionArenas::AreaOk(M->Web->Area(),S47InvasionArenas::Chosen()))return TEXT("only at SARO (F10, Time and place, Go: SARO yard)");
 if(M->ModalOpen())return TEXT("a panel is open");
 if(W->bCameraHeld)return TEXT("the camera is held by something else");
 if(M->FieldCamera&&M->FieldCamera->bRaised)return TEXT("the field camera is raised");
 if((F->Handling&&F->Handling->Holding())||(F->Field&&F->Field->ParcelStage()==2))return TEXT("your hands are full: put it down first");
 if((F->Taken&&F->Taken->Busy())||(M->Away&&M->Away->Abduction&&M->Away->Abduction->Busy()))return TEXT("being taken");
 if(F->Attention&&F->Attention->Visiting())return TEXT("a visit at SARO is under way");
 if(F->DoorLoop&&F->DoorLoop->Active())return TEXT("the door loop is under way");
 if(F->FarmSite&&F->FarmSite->VisitWantsGround())return TEXT("a visit is out for the player");
 if(F->IndoorDread&&F->IndoorDread->DoorActive())return TEXT("a door visit is under way");
 if(FS47WeekCase::Holds(M))return TEXT("the week's case is on the ground");
 if(const FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);P&&P->Running())return TEXT("a script is playing");
 FString Big;
 if(FS47ScriptPlayer::BigEvent(M,Big))return TEXT("a big event holds the night: ")+Big;
 if(M->DevEvents&&M->DevEvents->FreeformDev()&&M->DevEvents->FreeformDev()->Natural())return TEXT("Natural rhythm is on: turn it off first");
 if(M->OneAtATime())return TEXT("something else holds the night");
 if(F->Held())return TEXT("the night is held");
 return FString();
}

// Why it must end now (empty: it goes on).
FString FS47DevWaves::WhyOff() const
{
 if(!M||M->Mode!=US47Main::EMode::Play)return TEXT("out of play");
 if(!M->IsFreeform()||!M->Freeform||!M->Freeform->Active())return TEXT("the session stopped");
 const AS47Walker* W=Shooter.Get();
 if(!W||W!=M->Player.Get()||!M->Web||!M->Web->IsLoaded())return TEXT("the player went");
 if(M->Web->Area()!=StoodArea)return TEXT("left SARO");
 if(M->World&&M->World->bDriving)return TEXT("at the wheel");
 if((M->Freeform->Taken&&M->Freeform->Taken->Busy())||(M->Away&&M->Away->Abduction&&M->Away->Abduction->Busy()))return TEXT("taken");
 return FString();
}

S47DevWaves::FStand FS47DevWaves::ReadStand() const
{
 S47DevWaves::FStand S;
 if(const AS47Walker* W=M?M->Player.Get():nullptr)
 {
  S.Pos=W->Pos;S.FloorY=W->FloorY;S.Yaw=W->Yaw;S.Pitch=W->Pitch;S.bCrouch=W->bCrouch;
 }
 return S;
}

void FS47DevWaves::WriteStand(const S47DevWaves::FStand& S) const
{
 AS47Walker* W=Shooter.Get();
 if(!W)return;
 // (Place reads the floor from near the floor it has: the floor it stood on first)
 W->FloorY=S.FloorY;
 W->Place(S.Pos.X,S.Pos.Z,S.Yaw);
 W->Pitch=S.Pitch;
 if(S.bCrouch)W->SetCrouch(true);
}

void FS47DevWaves::Start()
{
 using namespace S47DevWaves;
 if(Running()){Say(TEXT("INVASION is already running. F10, INVASION: stop ends it."),3);return;}
 if(!bInvasionUnlocked){Say(TEXT("INVASION is not unlocked yet."),3);return;}
 const FString Why=WhyNot();
 if(!Why.IsEmpty()){Say(TEXT("INVASION not started: ")+Why+TEXT("."));return;}
 ArenaIndex=S47InvasionArenas::Chosen();if(S47InvasionArenas::Travel(M,ArenaIndex))return; // INVASION-EXTRAS: out to the arena first; it starts there
 if(bWatching)StopWatch();
 // Whatever another F10 line left out goes first (its bodies, its walks).
 if(M->DevEvents&&M->DevEvents->FreeformDev())M->DevEvents->FreeformDev()->ClearRunning();
 AS47Walker* W=M->Player.Get();
 Shooter=W;
 // INVASION is fought at night (Tom 16 Nov): deep night is kept, any other hour is put at 00:40 (a bot's run asked for an hour keeps it)
 if(M->Freeform)
 {
  FString HourAsked;
  const double Now=FMath::Fmod(M->Freeform->Clock(),86400.);
  if(!FParse::Value(FCommandLine::Get(),TEXT("S47DevWavesHour="),HourAsked)&&!IsDeepNight(Now))
  {
   M->Freeform->TestAdvance(FMath::Fmod(NightClock-Now+86400.,86400.));
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: the clock put at night (%.2f h to %.2f h)"),Now/3600.,NightClock/3600.);
  }
 }
 Stood=ReadStand();StoodArea=M->Web->Area();StoodClock=M->Freeform->Clock();
 // Use is put away while it runs: nothing is picked up, opened or driven, so hands, pockets and doors are as they were after.
 StoodUse=W->OnUse;
 W->OnUse=[](const FString&){};
 {const S47DevWaves::FArena& A=S47DevWavesLocal::ArenaAt(ArenaIndex);W->Place(A.X,A.Z,A.Yaw);}
 // INVASION-R2: every door of the arena open for the round, and its rooms and doors read for the aliens' way through
 Nav=MakeShared<FS47InvasionNav>();
 S47DevWavesNav::HoldDoors(M,*Nav,true);
 S47DevWavesNav::Build(M,*Nav);
 Pathing=MakeShared<FS47InvasionPathing>(); // INVASION-PATH-20261124: the grid is read over the first frames (StepPathing)
 FS47ScriptPlayer::Hold(S47DevWavesLocal::HoldName,true);
 S47DevWavesLocal::Live()=this;
 for(int32 I=0;I<NumWeapons;++I){Guns[I].Arm(Weapon(I));bHave[I]=I==0||FParse::Param(FCommandLine::Get(),TEXT("S47ShotgunsNow"));}
 Held=0;Gun=Guns[0];
 Spread=FSpread();
 Round.Begin();
 SpawnSerial=0;SpawnWait=0;SpawnDry=0;LastFlash=-10;LastShot=-10;TailOwed=-1;HeartWait=0;Age=0;FightAge=0;HurtSaid=-10;ShotSerial=0;LastBeat=-1;bTriggerWas=false;
 for(bool& bNo:bNoKind)bNo=false;
 BuildGun();
 Arm(0,false);
 ShowHud(true);
 // the look (Bodycam unless the title chose another) and the stage: the blue night, the weather, the craft, the score
 if(LookHook()&&!Look().IsEmpty()){LookHook()(Look());bLookSet=true;}
 Stage=MakeShared<FS47InvasionStage>(M);
 Taken=MakeShared<FS47InvasionTaken>(M);
 Stage->Begin(FVector(W->Pos.X,W->FloorY,W->Pos.Z));
 Extras=MakeShared<FS47InvasionExtras>(M,ArenaIndex);Extras->Begin();
 S47InvasionArenas::StartCheck(M,ArenaIndex); // TAFOYA-WALK-20261116: on ground, steps open, not held (a Warning when not)
 // INVASION-VOICES-20261116: the aliens' own voices, when they are staged
 Voices=MakeShared<FS47InvasionVoices>();
 if(!Voices->Load(M->Audio.Get()))Voices.Reset();
 if(Fx)Fx->Snd(TEXT("wave_sting"),FS47Sound{.Gain=.7f},TEXT("switch"));
 WriteHud(0);
 int32 Guns0=1;if(Fx)for(int32 I=1;I<NumWeapons;++I)Guns0+=Fx->GunComp[I].IsValid();
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION on, the player from %.1f %.1f (%s) at clock %.0f, the gun %s, %d guns, look %s"),Stood.Pos.X,Stood.Pos.Z,*StoodArea,StoodClock,Fx&&Fx->bModel?TEXT("the carbine"):TEXT("the stand-in boxes (no /Game/Signal47/Dev/Waves in this build)"),Guns0,*Look());
 // INVASION-PAD-20261124 (Tom played it on the pad and was told the mouse's keys): the keys of what is in the hands, by the game's
 // own names for the pad (S47Gamepad::Label: RT, LT, LS CLICK, MENU)
 if(M->UI&&!S47DevWavesLocal::AutoFlag()&&!S47AlienPath::TestFlag())
 {
  const FSpeaks Mine;
  const FString Pad=FString::Printf(TEXT("INVASION. %s fires, %s aims, X reloads, %s runs, DPAD LEFT or RIGHT changes the gun, LB fires the flash (shotguns are found in the supply crates). %s, then Quit to title ends it; nothing is saved."),
   *S47Gamepad::Label(TEXT("shutter")),*S47Gamepad::Label(TEXT("zoom")),*S47Gamepad::Label(TEXT("run")),*S47Gamepad::Label(TEXT("pause")));
  M->UI->Toast(S47Gamepad::UsingGamepad()?Pad:FString(TEXT("INVASION. Left mouse fires, right mouse aims, R reloads, Shift runs, 1 to 4 or the wheel changes the gun (shotguns are found in the supply crates). Quit to title ends it; nothing is saved.")),S47Gamepad::UsingGamepad()?9:7);
 }
}

void FS47DevWaves::PutAway(FS47DevWaveBody& B) const
{
 if(UBoxComponent* Root=B.Body.RootComp.Get())
 {
  Root->SetRelativeScale3D(B.Scale0);
  Root->SetVisibility(false,true);
 }
 B.bOut=false;B.Fall=-1;B.Arrive=0;
 B.bCrumple=false;B.bCrumpleSettled=false;B.CrumpleBase.Reset(); // F8
}

void FS47DevWaves::Restart()
{
 using namespace S47DevWaves;
 AS47Walker* W=Shooter.Get();
 if(!W){Stop(TEXT("the player went"));return;}
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: a new round (the last one: wave %d, %d down, score %d, best streak %d)"),Round.Wave,Round.Kills,Round.Score,Round.BestStreak);
 if(Taken)Taken->End();
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B&&B->Body.RootComp.IsValid())PutAway(*B);
 {const S47DevWaves::FArena& A=S47DevWavesLocal::ArenaAt(ArenaIndex);W->Place(A.X,A.Z,A.Yaw);}
 for(int32 I=0;I<NumWeapons;++I){Guns[I].Arm(Weapon(I));bHave[I]=I==0||FParse::Param(FCommandLine::Get(),TEXT("S47ShotgunsNow"));}
 Held=0;Gun=Guns[0];
 Arm(0,false);
 Spread=FSpread();
 Round.Begin();
 SpawnSerial=0;SpawnWait=0;SpawnDry=0;FightAge=0;LastBeat=-1;TailOwed=-1;
 if(Fx)
 {
  Fx->bCrateOut=false;Fx->Climb=Fx->ClimbYaw=0;Fx->bLockedBack=false;Fx->bPrevValid=false;
  if(UStaticMeshComponent* C=Fx->CrateComp.Get())C->SetVisibility(false);
  if(USpotLightComponent* L=Fx->CrateLamp.Get())L->SetVisibility(false);
  Fx->Snd(TEXT("wave_sting"),FS47Sound{.Gain=.7f},TEXT("switch"));
 }
}

void FS47DevWaves::Stop(const TCHAR* Why)
{
 if(bInPlay)EndInPlay(Why,false); // ALIEN-INPLAY-20261120: the session ended (or INVASION's own stop): nothing left out, no record
 if(!Running())return;
 const int32 Reached=Round.Wave,Points=Round.Score,Down=Round.Kills;
 if(Taken){Taken->End();Taken.Reset();}
 if(Extras){if(Round.Phase!=S47DevWaves::EPhase::Dead&&(Points>0||Reached>1))Extras->End(Reached,Points);Extras->Stop();Extras.Reset();}
 Round=S47DevWaves::FRound();
 if(S47DevWavesLocal::Live()==this)S47DevWavesLocal::Live()=nullptr;
 FS47ScriptPlayer::Hold(S47DevWavesLocal::HoldName,false);
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B&&B->Body.RootComp.IsValid())PutAway(*B);
 Bodies.RemoveAll([](const TSharedPtr<FS47DevWaveBody>& B){return !B||!B->Body.RootComp.IsValid();});
 if(Nav){S47DevWavesNav::HoldDoors(M,*Nav,false);Nav.Reset();}
 Pathing.Reset();
 if(Stage){Stage->Stop();Stage.Reset();}
 if(Voices){Voices->Drop();Voices.Reset();}
 if(bLookSet&&LookHook())LookHook()(FString());
 bLookSet=false;
 DropGun();
 ShowHud(false);
 bool bBack=false;
 if(AS47Walker* W=Shooter.Get())
 {
  W->OnUse=StoodUse;
  // Only in the place it was taken from: a point of one area means nothing in another.
  if(M&&M->Web&&M->Web->IsLoaded()&&M->Web->Area()==StoodArea){WriteStand(Stood);bBack=true;}
 }
 StoodUse=nullptr;Shooter.Reset();
 S47InvasionArenas::Return(M); // INVASION-EXTRAS: back where they were taken from, when they were taken to the arena
 const double ClockNow=M&&M->Freeform?M->Freeform->Clock():StoodClock;
 if(FMath::Abs(ClockNow-StoodClock)>.5){UE_LOG(LogS47DevWaves,Warning,TEXT("S47: INVASION: the clock moved %.1f s while it ran (it should stand)"),ClockNow-StoodClock);}
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION off (%s): wave %d, %d down, score %d, the player %s"),Why?Why:TEXT("-"),Reached,Down,Points,bBack?TEXT("put back"):TEXT("left where they are"));
 if(M&&M->UI&&M->Mode==US47Main::EMode::Play)
  M->UI->Toast(FString::Printf(TEXT("INVASION over (%s). Wave reached: %d, score %d.%s"),Why?Why:TEXT("-"),Reached,Points,bBack?TEXT(" You are back where you stood."):TEXT("")),5);
}

// ---------- the aliens ----------

void FS47DevWaves::Show(FS47DevWaveBody& B,bool bShow,double Dt) const
{
 using namespace S47DevWaves;
 if(!B.Body.bBuilt||!B.Body.RootComp.IsValid())return;
 const AS47Walker* W=Shooter.Get();
 const double Face=W?FMath::Atan2(W->Pos.Z-B.At.Z,W->Pos.X-B.At.X):B.Yaw;
 const bool bMoving=B.Speed>.05,bDown=B.Fall>=0;
 const S47AlienAI::FIntent& I=B.Intent;
 UBoxComponent* Root=B.Body.RootComp.Get();
 // PLAY-1126-14 (F1): INVASION's own round only, never Freeform's watchers (bWatching): only then may s47.invasion.Anim2 change its clips
 B.Body.bInvasion=!bWatching;
 if(B.Statue.IsValid())
 {
  // a figure baked in its pose (the Nordic, the Cosmic one; no rig in this build), moved as a whole so that it reads as meant
  // (INVASION-R2, S47AlienAI::FigurePose): the Nordic walks calmly, its weight from foot to foot, and turns its front to the player
  // when it stands; the Cosmic one floats a hand over the ground, turns slowly about itself and glides. Down, the death moves it.
  Root->SetVisibility(bShow,true);
  for(const auto& Part:B.Body.All)if(UStaticMeshComponent* C=Part.Get())C->SetVisibility(false);
  if(UPoseableMeshComponent* C=B.Body.Creature.Mesh.Get())C->SetVisibility(false,true);
  if(!bShow||bDown)return;
  const S47AlienAI::FFigurePose P=S47AlienAI::FigurePose(B.Kind,B.Clock,B.Travelled,B.Speed,FMath::UnwindRadians(Face-B.Yaw));
  const FVector Right(-FMath::Sin(B.Yaw),0,FMath::Cos(B.Yaw));
  Root->SetWorldLocationAndRotation(S47Three::ToUE(B.At+FVector(0,P.Up,0)+Right*P.Side),FRotator(P.Pitch-I.Low*10.,FMath::RadiansToDegrees(B.Yaw)+P.Yaw,P.Roll));
  if(UStaticMeshComponent* St=B.Statue.Get())St->SetWorldScale3D(B.StatueScale*FVector(1,1,P.Squash));
  return;
 }
 if(B.bFigureSkinned&&B.Kind==EKind::Cosmic)
 {
  // the Cosmic one on its own rig: it stands in its idle and never walks; it floats and glides as the baked one does
  const S47AlienAI::FFigurePose P=S47AlienAI::FigurePose(B.Kind,B.Clock,B.Travelled,B.Speed,0);
  B.Body.Act=I.Act;B.Body.Stand=ES47Clip::Num;
  B.Body.Apply(bShow,B.At+FVector(0,bDown?0.:P.Up,0),B.Yaw+(bDown?0.:FMath::DegreesToRadians(P.Yaw)),Face,0.,B.Clock*3,B.Clock,FS47PaleBody::EPose::Listen);
  return;
 }
 if(B.Kind==EKind::Crab){B.Body.ApplyCrab(bShow,B.At,B.Yaw,Face,B.Clock,1.,!bDown&&B.Speed>.3);return;}
 if(B.Kind==EKind::Small)
 {
  // As the F10 "Eye glint" stands a small Roswell: its root placed, then its own motion (its clips: the fall, the fright, the sneak)
  Root->SetVisibility(bShow,true);
  if(!bShow)return;
  Root->SetWorldLocationAndRotation(S47Three::ToUE(B.At),FRotator(0,FMath::RadiansToDegrees(B.Yaw),0));
  FS47RoswellPose P;
  P.Mode=bDown?ES47RoswellMotion::Idle:B.Speed>1.6?ES47RoswellMotion::Run:bMoving?(I.Low>.4?ES47RoswellMotion::Stalk:ES47RoswellMotion::Walk):ES47RoswellMotion::Listen;
  P.SpeedMps=B.Speed;P.DistanceTravelled=B.Travelled;P.Crouch=bDown?0.:FMath::Clamp(I.Low,0.,1.);
  P.HeadYaw=bDown?0.:FMath::UnwindRadians(Face-B.Yaw);
  P.Act=bDown?(B.ClipFall>0?ES47Clip::Fall:ES47Clip::Num):I.Act;
  B.Motion.Apply(B.Body.Creature,P,FMath::Min(Dt,.1));
  return;
 }
 // The Pale One and the Tall One: the chase when running, the walk when not, listening (or its own watching clip) when it stands;
 // an act over either (the Pale One's rage, the Tall One frozen in the lamp), and the fall clip when it is shot down
 B.Body.Act=bDown?(B.ClipFall>0?ES47Clip::Fall:ES47Clip::Num):I.Act;
 B.Body.Stand=bDown?ES47Clip::Num:I.Stand;
 const FS47PaleBody::EPose Pose=bDown||!bMoving?FS47PaleBody::EPose::Listen:I.bRun?FS47PaleBody::EPose::Chase:FS47PaleBody::EPose::Walk;
 B.Body.Apply(bShow,B.At,B.Yaw,bDown?B.Yaw:Face,bMoving&&!bDown?(I.bRun?1.4:.8):0.,B.Clock*3,B.Clock,Pose);
}

FS47DevWaveBody* FS47DevWaves::Take(S47DevWaves::EKind Want)
{
 using namespace S47DevWaves;
 if(!M||!M->Web||!M->Web->IsLoaded())return nullptr;
 // A body whose parts went with their world is forgotten.
 Bodies.RemoveAll([](const TSharedPtr<FS47DevWaveBody>& B){return !B||(!B->bOut&&!B->Body.RootComp.IsValid());});
 if(bNoKind[int32(Want)])Want=EKind::Pale;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(!B->bOut&&B->Kind==Want){B->bCrumple=false;B->bCrumpleSettled=false;B->CrumpleBase.Reset();return B.Get();} // F8
 if(Bodies.Num()<S47DevWavesLocal::MostBodies)
 {
  const S47AlienAI::FProfile& Pr=S47AlienAI::Profile(Want);
  bool bStatue=Pr.Body==S47AlienAI::EBody::Statue;
  TSharedPtr<FS47DevWaveBody> N=MakeShared<FS47DevWaveBody>();
  N->Kind=Want;
  // INVASION-R2: the Nordic and the Cosmic one on their own rig and clips when this build has them imported (S47KindBody::Nordic,
  // Cosmic); without them, the figure baked in its pose, moved in code
  N->Body.CreatureAsset=Want==EKind::Small?S47KindBody::Roswell:Want==EKind::Tall?S47KindBody::Tall:Want==EKind::Crab?S47KindBody::Crab:
   Want==EKind::Nordic?S47KindBody::Nordic:Want==EKind::Cosmic?S47KindBody::Cosmic:S47KindBody::Pale;
  if(Want==EKind::Tall)N->Body.Style=ES47PaleStyle::Tall;
  if(N->Body.Build(M->Web.Get(),TEXT("#root"),*FString::Printf(TEXT("DevWaves%d_"),++BodySerial)))
  {
   if(!bStatue&&Want!=EKind::Pale&&!N->Body.Creature.Ready())
   {
    // No skinned model for this kind in this build: it comes as the pale stand-in, and so do the rest of its kind.
    bNoKind[int32(Want)]=true;N->Kind=EKind::Pale;
    UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: no skinned body for the %s here; the pale body stands in"),S47DevWavesLocal::KindName(Want));
   }
   UBoxComponent* Root=N->Body.RootComp.Get();
   if(Root)N->Scale0=Root->GetRelativeScale3D();
   if(bStatue&&N->Body.Creature.Ready())
   {
    bStatue=false;N->bFigureSkinned=true;
    UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: a %s on its own rig (%s)"),S47DevWavesLocal::KindName(Want),*N->Body.CreatureAsset);
   }
   // the Cosmic one's light (Tom: «Cosmic må ha lysende vesen-effekt i Niagara»): NS_S47_Cosmic, else the strange lights' glow, and its lamp
   const auto AddAura=[&]()
   {
    AS47Web* Web=M->Web.Get();
    UNiagaraComponent* A=S47FxPass::Make(Web,Root,S47FxPass::Cosmic,*FString::Printf(TEXT("DevWavesCosmic%d"),BodySerial));
    N->bAuraOwn=A!=nullptr;
    if(!A)A=S47FxPass::Make(Web,Root,S47FxPass::Glow,*FString::Printf(TEXT("DevWavesCosmicGlow%d"),BodySerial));
    if(A){A->SetRelativeLocation(N->bAuraOwn?FVector::ZeroVector:FVector(0,0,Pr.Height*62.));N->Aura=A;}
    UPointLightComponent* L=NewObject<UPointLightComponent>(Web);
    L->SetupAttachment(Root);L->SetMobility(EComponentMobility::Movable);
    L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(0.f);L->SetLightColor(FLinearColor(.45f,.95f,1.f));
    L->SetAttenuationRadius(700.f);L->SetCastShadows(false);L->SetRelativeLocation(FVector(0,0,Pr.Height*60.));
    L->RegisterComponent();
    N->AuraLight=L;
   };
   if(N->bFigureSkinned&&Want==EKind::Cosmic&&Root)AddAura();
   if(bStatue&&Root)
   {
    // The Nordic and the Cosmic one: Tom's Tripo figure (or its stand-in), baked in its pose, on the pale body's root (its own
    // parts hidden): faces the root's +X, scaled for itself.
    for(const auto& Part:N->Body.All)if(UStaticMeshComponent* C=Part.Get()){C->SetHiddenInGame(true,true);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
    if(UPoseableMeshComponent* C=N->Body.Creature.Mesh.Get())C->SetHiddenInGame(true,true);
    const S47TripoNew::FModel* Mo=S47TripoNew::Find(Want==EKind::Nordic?TEXT("nordic"):TEXT("cosmic"));
    bool bOwn=false;
    const TCHAR* Path=Mo?S47TripoNew::Resolve(*Mo,&bOwn):TEXT("/Engine/BasicShapes/Cube.Cube");
    UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Mesh)Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Mesh)
    {
     AS47Web* Web=M->Web.Get();
     UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Web);
     C->SetupAttachment(Root);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);
     C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);C->SetCastShadow(true);
     const bool bCube=Mesh->GetName()==TEXT("Cube");
     const FBox Bx=Mesh->GetBoundingBox();
     const double H=FMath::Max(1.,double(Bx.GetSize().Z));
     const double Want100=Pr.Height*100.;
     N->StatueScale=bCube?FVector(Pr.Height*.3,Pr.Height*.22,Pr.Height):FVector(bOwn?1.:Want100/H);
     C->SetUsingAbsoluteScale(true);
     C->SetRelativeLocationAndRotation(bCube?FVector(0,0,Want100*.5):FVector::ZeroVector,FRotator(0,-90,0));
     C->SetWorldScale3D(N->StatueScale);
     if(!bOwn||bCube)
     {
      // a stand-in in the kind's colours: the Nordic pale, the Cosmic one blue-green and lit from within
      UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,Want==EKind::Cosmic?TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"):TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
      if(UMaterialInstanceDynamic* Mi=Base?UMaterialInstanceDynamic::Create(Base,Web):nullptr)
      {
       Mi->SetVectorParameterValue(TEXT("Color"),Want==EKind::Cosmic?FLinearColor(.25f,.8f,.85f):FLinearColor(.78f,.78f,.76f));
       Mi->SetScalarParameterValue(TEXT("Brightness"),Want==EKind::Cosmic?1.6f:0.f);
       Mi->SetScalarParameterValue(TEXT("Roughness"),.7f);Mi->SetScalarParameterValue(TEXT("NativeLighting"),1);
       for(int32 I=0;I<FMath::Max(1,C->GetNumMaterials());++I)C->SetMaterial(I,Mi);
      }
     }
     C->RegisterComponent();
     N->Statue=C;
     if(Want==EKind::Cosmic)
     {
      if(bOwn)N->bGlow=S47TripoNew::AddCosmicGlow(Web,C,N->Glow);
      AddAura();
     }
    }
    UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: a %s from %s%s"),S47DevWavesLocal::KindName(Want),Path,bOwn?TEXT(""):TEXT(" (stand-in)"));
   }
   Bodies.Add(N);
   return N.Get();
  }
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: a %s body could not be built"),S47DevWavesLocal::KindName(Want));
  if(Want!=EKind::Pale)bNoKind[int32(Want)]=true;
 }
 // None of that kind free: any body put away will do.
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(!B->bOut)return B.Get();
 return nullptr;
}

// One more out of sight: on the ground round the player, behind something or behind their back when there is such a place. Its
// light and its sound stand there a moment first (the aliens' own cue), so the player knows which way to turn.
bool FS47DevWaves::PickSpot(double Near,bool bGate,FVector& Out,S47AlienAI::FSpawnSpot& OutSpot)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 AS47Walker* W=Shooter.Get();
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 if(!W||!World)return false;
 const FVector Feet(W->Pos.X,W->FloorY,W->Pos.Z);
 const FVector Eye=S47Three::ToThree(W->EyeUE());
 const FVector2D Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw));
 // INVASION-R2 (Tom 16 Nov: «inne i et rom i garasjen spawner fiender bak spilleren»): never nearer than 25 m, never in the player's
 // view or in plain sight of them, never in a room or under a roof (so never in the room the player is in); out at the arena's
 // edges, and in through its doors (StepBody's way). The ground the walker can stand on first, any ground after; else none now.
 TOptional<FVector> Best;
 S47AlienAI::FSpawnSpot BestSpot;
 double BestScore=-1;
 int32 Tried=0,Near0=0,InView=0,Inside=0,Seen=0;
 const double Turn=FMath::FRand()*2*PI;
 // ALIEN-INPLAY-20261120: in a normal night never nearer than S47AlienInPlay::SpawnMinM
 const double MinM=bInPlay?S47AlienInPlay::SpawnMin(Near):bWatching?FMath::Max(8.,(Near>0?Near:20.)*.75):S47AlienAI::SpawnMinM;
 const double Ring=Near>0?FMath::Max(Near,MinM+2.):34.;
 // INVASION-PATH-20261124: nor in a wall or in what stands there, where the grid of the arena knows the ground
 const S47AlienPath::FGrid* Grid=Pathing&&(bWatching?S47AlienPath::SharedOn():S47AlienPath::On())?Pathing->Grid:nullptr;
 // a spot as the rules see it (the ring below and INVASION-EXTRAS' arena ways in alike)
 const auto Judge=[&](const FVector& Spot0,bool& bHid)
 {
  FCollisionQueryParams Sight(SCENE_QUERY_STAT(S47DevWavesSpawnSight),true,W);
  FHitResult Block;
  bHid=World->LineTraceSingleByChannel(Block,S47Three::ToUE(Eye),S47Three::ToUE(Spot0.X,Spot0.Y+1.,Spot0.Z),ECC_Visibility,Sight);
  const FVector2D P(Spot0.X,Spot0.Z);
  S47AlienAI::FSpawnSpot S;
  S.Dist=FVector2D::Distance(P,FVector2D(Feet.X,Feet.Z));
  S.LookCos=FVector2D::DotProduct(Ahead,(P-FVector2D(Feet.X,Feet.Z)).GetSafeNormal());
  // in plain sight at the edge of the view, where one turn of the head finds it, counts as seen
  S.bSeen=!bHid&&S.LookCos>-.2;
  S.bIndoors=S47DevWavesNav::Indoors(Nav.Get(),World,Spot0,W);
  S.bWalkable=W->Walkable(P.X,P.Y);
  return S;
 };
 for(int32 Tier=0;Tier<2&&!Best;++Tier)
 for(int32 I=0;I<16;++I)for(const double Metres:{Ring*.8,Ring,Ring*1.2,Ring*1.45})
 {
  if(Metres<MinM)continue;
  const double Ang=Turn+I*(2*PI/16);
  const FVector2D C(Feet.X+FMath::Cos(Ang)*Metres,Feet.Z+FMath::Sin(Ang)*Metres);
  FCollisionQueryParams Under(SCENE_QUERY_STAT(S47DevWavesSpawnGround),true,W);
  FHitResult Ground;
  if(!World->LineTraceSingleByChannel(Ground,S47Three::ToUE(C.X,Feet.Y+10.,C.Y),S47Three::ToUE(C.X,Feet.Y-10.,C.Y),ECC_Visibility,Under))continue;
  const double G=S47Three::ToThree(Ground.ImpactPoint).Y;
  if(G-Feet.Y>2.5)continue; // a roof, not the ground
  ++Tried;
  if(Grid&&!Grid->Open(C)){++Inside;continue;}
  const FVector At(C.X,G,C.Y);
  bool bHidden=false;
  const S47AlienAI::FSpawnSpot Spot=Judge(At,bHidden);
  if(!S47AlienAI::SpawnOk(Spot,MinM,Tier))
  {
   Near0+=Spot.Dist<MinM;InView+=Spot.LookCos>S47AlienAI::SpawnConeCos;Inside+=Spot.bIndoors;Seen+=Spot.bSeen;
   continue;
  }
  // hidden, behind, far: the farther out the more it is the arena's edge
  const double Score=(bHidden?3.:0.)+(Spot.LookCos<-.3?1.5:0.)+Spot.Dist/Ring+FMath::FRand()*.9;
  if(Score>BestScore){BestScore=Score;Best=At;BestSpot=Spot;}
 }
 // INVASION-EXTRAS: the arena's ways in and the craft's beam, when the same rules allow them (never in view, nearer than 25 m or inside)
 if(FVector Gate;bGate&&Extras&&!bWatching&&Extras->SpawnPoint(SpawnSerial,Feet,Gate))
 {
  bool bGateHidden=false;
  const S47AlienAI::FSpawnSpot GateSpot=Judge(Gate,bGateHidden);
  if(S47AlienAI::SpawnOk(GateSpot,MinM,1)&&(!Grid||Grid->Open(FVector2D(Gate.X,Gate.Z)))){Best=Gate;BestSpot=GateSpot;}
 }
 if(!Best)
 {
  static double Said=-100;
  if(Age-Said>5.){Said=Age;UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: nowhere to come out yet (%d spots: %d too near, %d in view, %d seen, %d indoors); waits"),Tried,Near0,InView,Seen,Inside);}
  return false;
 }
 Out=*Best;OutSpot=BestSpot;
 return true;
}

bool FS47DevWaves::Spawn(TOptional<S47DevWaves::EKind> Kind,double Near,const FVector* At)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 AS47Walker* W=Shooter.Get();
 if(!W||!M||!M->Web)return false;
 const FVector Feet(W->Pos.X,W->FloorY,W->Pos.Z);
 TOptional<FVector> Best;
 S47AlienAI::FSpawnSpot BestSpot;
 if(At)Best=*At;
 else
 {
  FVector Picked=FVector::ZeroVector;
  if(!PickSpot(Near,true,Picked,BestSpot))return false;
  Best=Picked;
 }
 const int32 PlayerRoom=Nav?S47AlienAI::RoomAt(Nav->Rooms,FVector2D(Feet.X,Feet.Z)):-1;
 UE_LOG(LogS47DevWaves,Verbose,TEXT("S47: INVASION: one comes out %.0f m off, the player in %s"),FVector::Dist(*Best,Feet),PlayerRoom>=0?*Nav->Rooms[PlayerRoom].Id:TEXT("the open"));
 const EKind Want=Kind?*Kind:KindOf(Round.Wave,SpawnSerial);
 FS47DevWaveBody* B=Take(Want);
 if(!B)return false;
 LastSpot=BestSpot;LastBody=B; // (ALIEN-INPLAY-20261120: where it came out, as judged, and which body)
 B->bOut=true;B->At=*Best;B->Yaw=FMath::Atan2(Feet.Z-B->At.Z,Feet.X-B->At.X);
 B->Clock=FMath::FRand()*3;B->Travelled=0;B->Speed=0;B->TouchWait=0;B->Stagger=0;B->StaggerRest=0;B->Fall=-1;B->Blocked=0;B->Steer=0;B->SteerLeft=0;B->MoteWait=0;B->bFizzed=false;
 B->Lean=FSpring();B->Twist=FSpring();
 B->Arrive=ArriveSeconds;
 B->Flank=FlankOf(SpawnSerial)*Rnd(.7,1.15);
 B->PaceK=1.+Rnd(-PaceSpread,PaceSpread);
 B->Hp=HealthOf(B->Kind);
 B->ClipFall=0;B->Side=FMath::RandBool()?1.:-1.;B->bStruckNow=false;B->bVoiced=false;B->bFledVoiced=false;B->SeeWait=0;B->CoverWait=0;B->bCoverOk=false;
 B->Way.Reset();B->WayFrom=B->WayTo=-2;B->WayStep=0;B->bRoute=false;B->Stuck=S47AlienAI::FStuck();B->Stuck.Mark=FVector2D(B->At.X,B->At.Z);B->SideLeft=0;
 B->PathReset();
 S47AlienAI::Begin(B->Brain,B->Kind,SpawnSerial,bWatching?S47AlienAI::EUse::Freeform:S47AlienAI::EUse::Invasion);
 B->Intent=S47AlienAI::FIntent();B->Known=S47AlienAI::FKnown();
 B->Motion.Reset();
 ++SpawnSerial;
 if(UBoxComponent* Root=B->Body.RootComp.Get()){Root->SetRelativeScale3D(B->Scale0);Root->SetVisibility(false,true);}
 if(UStaticMeshComponent* St=B->Statue.Get())St->SetWorldScale3D(B->StatueScale);
 // the cue: a cold light where it will stand, and the aliens' own sound from there (the watchers in Freeform come without it)
 const double Tall=HeightOf(B->Kind);
 if(Fx&&!bWatching)
 {
  const FVector Mid=S47Three::ToUE(B->At+FVector(0,Tall*.5,0));
  const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
  if(FS47DevWaveSprite* S=Fx->Spark(false,Mid,FVector::ZeroVector,FLinearColor(.45f,.8f,1.f),40.,Tall*130.,ArriveSeconds+.25,bCalm?.5:1.3))S->Pow=.6;
  if(FS47DevWaveSprite* S=Fx->Spark(false,S47Three::ToUE(B->At+FVector(0,.08,0)),FVector::ZeroVector,FLinearColor(.4f,.75f,1.f),60.,260.,ArriveSeconds+.5,bCalm?.3:.7))S->Pow=1.4;
 }
 if(M->Audio&&!bWatching)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.55f,.Rate=float(B->Kind==EKind::Tall?.7:B->Kind==EKind::Small?1.35:B->Kind==EKind::Cosmic?.6:1.),.At=B->At+FVector(0,Tall*.6,0),.Dur=.8f});
 if(bWatching)B->Arrive=0;
 return true;
}

bool FS47DevWaves::PathClear(const FS47DevWaveBody& B,double Heading) const
{
 using namespace S47DevWaves;
 const AS47Walker* W=Shooter.Get();
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 if(!World)return true;
 FCollisionQueryParams Probe(SCENE_QUERY_STAT(S47DevWavesProbe),true,W);
 for(const auto& Part:B.Body.All)if(const auto* Own=Part.Get())Probe.AddIgnoredComponent(Own);
 const FVector From=B.At+FVector(0,FMath::Min(.9,HeightOf(B.Kind)*.42),0);
 const FVector To=From+FVector(FMath::Cos(Heading),0,FMath::Sin(Heading))*(RadiusOf(B.Kind)+.6);
 FHitResult Hit;
 return !World->LineTraceSingleByChannel(Hit,S47Three::ToUE(From),S47Three::ToUE(To),ECC_Visibility,Probe);
}

// The alien brain (S47AlienAI) decides; this moves the body as it wants, round what stands in the way, and through it after a while
// (none is left stuck behind a wall). At touch range in INVASION it hurts; in Freeform never. Struck, it gives with the round; shot
// down, it falls by its own clip or collapses in code, lies, and only then thins away into its own light.
void FS47DevWaves::StepBody(FS47DevWaveBody& B,double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 AS47Walker* W=Shooter.Get();
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 UBoxComponent* Root=B.Body.RootComp.Get();
 if(!Root||!W||!World)
 {
  if(B.Fall<0&&!bWatching)Round.Lost();
  B.bOut=false;
  return;
 }
 B.Clock+=Dt;
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 const double Tall=HeightOf(B.Kind);
 const S47AlienAI::EUse Use=bWatching?S47AlienAI::EUse::Freeform:S47AlienAI::EUse::Invasion;
 if(B.Arrive>0)
 {
  // its light stands where it will; then it is there
  B.Arrive-=Dt;
  if(B.Arrive>0)return;
  B.Arrive=0;
  Show(B,true,0);
  if(Fx)for(int32 I=0;I<5;++I)
   if(FS47DevWaveSprite* S=Fx->Spark(false,S47Three::ToUE(B.At+FVector(Rnd(-.3,.3),Rnd(.2,Tall),Rnd(-.3,.3))),FVector(Rnd(-30,30),Rnd(-30,30),Rnd(20,90)),FLinearColor(.5f,.85f,1.f),5.,2.,Rnd(.4,.8),bCalm?.6:1.6))S->Pow=1.5;
  return;
 }
 const auto Aura=[&](double Strength)
 {
  // the Cosmic one's light: its glow on the body, its Niagara, its small lamp; breathing, never off while it stands
  if(B.bGlow)S47TripoNew::StepCosmicGlow(B.Glow,Dt);
  const double Pulse=.5+.5*FMath::Sin(B.Clock*1.9);
  if(UNiagaraComponent* A=B.Aura.Get())
  {
   if(!A->IsActive()&&Strength>0)A->Activate(true);
   if(B.bAuraOwn)S47FxPass::Apply(A,S47FxPass::CosmicFrame(Tall*100.,Pulse,Strength,S47FxPass::Tier(M),bCalm));
   else
   {
    A->SetVariableLinearColor(FName(TEXT("User.OrbColor")),FLinearColor(.45f,.95f,1.f));A->SetVariableFloat(FName(TEXT("User.Size")),float(Tall*60.));
    A->SetVariableFloat(FName(TEXT("User.Brightness")),float(Strength*(.7+.3*Pulse)));A->SetVariableFloat(FName(TEXT("User.Phase")),float(B.Clock));
    S47FxPass::Apply(A,S47FxPass::GlowExtra(3,Strength>0?12:0,.3,S47FxPass::Tier(M)==S47FxPass::ETier::Low,bCalm));
   }
  }
  if(UPointLightComponent* L=B.AuraLight.Get())L->SetIntensity(float(Strength*(14.+8.*Pulse)));
 };
 if(B.Fall>=0&&B.Kind==EKind::Cosmic)
 {
  // INVASION-R2: the Cosmic one does not fall. It flickers (three dark beats a second at most, none with calm flashes), rises a
  // little, turns faster, flares, and comes apart into its own light.
  B.Fall+=Dt;
  B.Brain.State=S47AlienAI::EState::Dead;
  const S47AlienAI::FDissolve D=S47AlienAI::DissolveAt(B.Fall,bCalm);
  if(D.bGone){Aura(0);PutAway(B);return;}
  B.Speed=0;
  Show(B,true,Dt);
  const S47AlienAI::FFigurePose P=S47AlienAI::FigurePose(B.Kind,B.Clock,B.Travelled,0,0);
  Root->SetWorldLocationAndRotation(S47Three::ToUE(B.At+FVector(0,P.Up+D.Rise,0)),FRotator(0,FMath::RadiansToDegrees(B.Yaw)+P.Yaw+D.Spin,P.Roll));
  const double K=FMath::Max(.02,D.Thin);
  if(UStaticMeshComponent* St=B.Statue.Get()){St->SetWorldScale3D(B.StatueScale*FVector(K,K,FMath::Lerp(1.,K,.5)));St->SetVisibility(D.Shown>.5,true);}
  else{Root->SetRelativeScale3D(B.Scale0*K);if(UPoseableMeshComponent* C=B.Body.Creature.Mesh.Get())C->SetVisibility(D.Shown>.5,true);}
  if(Fx)
  {
   if(!B.bFizzed){B.bFizzed=true;Fx->Snd(TEXT("alien_dissolve"),FS47Sound{.Gain=.55f,.Rate=.7f,.At=B.At+FVector(0,Tall*.5,0)});}
   B.MoteWait-=Dt;
   if(B.MoteWait<=0)
   {
    // motes of its light, from all over the body, rising
    B.MoteWait=.03;
    const FVector From=B.At+FVector(Rnd(-.35,.35)*K,P.Up+D.Rise+Rnd(.1,Tall),Rnd(-.35,.35)*K);
    if(FS47DevWaveSprite* S=Fx->Spark(false,S47Three::ToUE(From),FVector(Rnd(-20,20),Rnd(-20,20),Rnd(60,160)),FLinearColor(.45f,.95f,1.f),Rnd(3.,7.),1.5,Rnd(.8,1.5),bCalm?.5:1.4)){S->Pow=1.4;S->Drag=.5;}
   }
  }
  Aura(.8*D.Glow*K+.2*D.Glow);
  return;
 }
 if(B.Fall>=0)
 {
  B.Fall+=Dt;
  B.Brain.State=S47AlienAI::EState::Dead;
  const S47AlienAI::FCollapse C=B.ClipFall>0?S47AlienAI::AfterClipAt(B.Fall,B.ClipFall):B.bCrumple?S47AlienAI::CrumpleAt(B.Fall,B.Side):S47AlienAI::CollapseAt(B.Kind,B.Fall,B.Side);
  if(C.bGone){Aura(0);PutAway(B);return;}
  B.Speed=0;
  // F5: crumpling, its standing clip is posed only until the pose it was struck in is taken; then the crumple alone poses it
  if(!B.bCrumple||B.CrumpleBase.IsEmpty())Show(B,true,Dt);
  // the collapse in code (a kind with no fall clip): the knees, over with its weight, the give as it lands; after a clip only the sink
  // PLAY-1126-14: crumpling, the root only sags a little to its side (CrumpleAt: Pitch 0); the legs and the back do the rest
  const FRotator Down=B.ClipFall>0?FRotator(0,FMath::RadiansToDegrees(B.Yaw),0):FRotator(C.Pitch,FMath::RadiansToDegrees(B.Yaw),C.Roll+B.Twist.X*(B.bCrumple?.5:1.));
  Root->SetWorldLocationAndRotation(S47Three::ToUE(B.At-FVector(0,C.Sink,0)),Down);
  if(B.bCrumple&&!B.bCrumpleSettled)
  {
   UPoseableMeshComponent* Mesh=B.Body.Creature.Mesh.Get();
   // the pose it stood in when struck, taken once; the crumple is laid over that held pose (decided, bones and all, when it was struck)
   if(Mesh&&B.CrumpleBase.Num()!=Mesh->BoneSpaceTransforms.Num())B.CrumpleBase=Mesh->BoneSpaceTransforms;
   B.Body.Creature.Crumple(B.CrumpleBase,C.Bend,C.Fold);
   // once it lies and its settling give has died away (half a second), the pose is left as it is: nothing more to pose
   B.bCrumpleSettled=C.bDown&&B.Fall>S47AlienAI::CrumpleSeconds+.5;
  }
  // the Nordic (baked) folds as it goes down: its height gives at the knees before it goes over
  if(B.Kind==EKind::Nordic)if(UStaticMeshComponent* St=B.Statue.Get())St->SetWorldScale3D(B.StatueScale*FVector(1,1,S47AlienAI::CrumpleSquash(C))*FMath::Max(.02,C.Thin));
  if(C.Thin<1.)
  {
   Root->SetRelativeScale3D(B.Scale0*FMath::Max(.02,C.Thin));
   if(B.Kind!=EKind::Nordic)if(UStaticMeshComponent* St=B.Statue.Get())St->SetWorldScale3D(B.StatueScale*FMath::Max(.02,C.Thin));
   if(Fx)
   {
    if(!B.bFizzed){B.bFizzed=true;Fx->Snd(TEXT("alien_dissolve"),FS47Sound{.Gain=.5f,.Rate=float(B.Kind==EKind::Tall?.8:1.1),.At=B.At+FVector(0,.3,0)});}
    B.MoteWait-=Dt;
    if(B.MoteWait<=0)
    {
     B.MoteWait=.04;
     // (it lies back from its feet, along its yaw turned about: the motes come from along that line)
     const double Along=Rnd(0.,Tall)*(B.ClipFall>0?.6:1.)*(1.-(1.-C.Thin)*.5);
     const FVector From=B.At-FVector(FMath::Cos(B.Yaw),0,FMath::Sin(B.Yaw))*Along+FVector(Rnd(-.2,.2),Rnd(.05,.3),Rnd(-.2,.2));
     if(FS47DevWaveSprite* S=Fx->Spark(false,S47Three::ToUE(From),FVector(Rnd(-25,25),Rnd(-25,25),Rnd(50,130)),FLinearColor(.55f,.9f,1.f),Rnd(3.,6.),1.5,Rnd(.7,1.3),bCalm?.5:1.5)){S->Pow=1.3;S->Drag=.6;}
     if(FS47DevWaveSprite* S=Fx->Spark(true,S47Three::ToUE(From),FVector(Rnd(-15,15),Rnd(-15,15),Rnd(20,60)),FLinearColor(.02f,.025f,.03f),18.,46.,Rnd(.5,.9),.02,.3)){S->Pow=1.2;S->Drag=1.;}
    }
   }
  }
  Aura(C.bDown?.35*C.Thin:.8);
  return;
 }
 const FVector Feet(W->Pos.X,W->FloorY,W->Pos.Z);
 const FVector2D To(Feet.X-B.At.X,Feet.Z-B.At.Z);
 const double Dist=To.Size(),Face=FMath::Atan2(To.Y,To.X);
 B.TouchWait=FMath::Max(0.,B.TouchWait-Dt);
 B.Stagger=FMath::Max(0.,B.Stagger-Dt);
 B.StaggerRest=FMath::Max(0.,B.StaggerRest-Dt);
 B.Lean.Step(Dt,4.2,.5);
 B.Twist.Step(Dt,4.8,.5);
 FCollisionQueryParams Own(SCENE_QUERY_STAT(S47DevWavesSense),true,W);
 for(const TSharedPtr<FS47DevWaveBody>& O:Bodies)for(const auto& Part:O->Body.All)if(const auto* P=Part.Get())Own.AddIgnoredComponent(P);
 // ---- what it perceives: the player, the lamp on it, a shot, the gun down, its own kind round it, something to stand behind ----
 S47AlienAI::FSense S;
 S.Dist=Dist;S.Face=Face;S.PlayerLowness=W->Sneak();
 S.Night=bWatching&&M&&M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):0; // LOOP-R4C: bold from night five (S47AlienAI::BoldFrom)
 if(bInPlay)S.Night=S47AlienInPlay::BrainNight(PlayOut.Mode,S.Night); // ALIEN-INPLAY-20261120: one that only watches keeps the first nights' rule
 if(S47AlienSense::On())
 {
  // ALIEN-SENSE-20261123 (S47AlienSense.h): the shared perception tick senses for it (how squarely the player looks, the lamp on it, the
  // shot, its line of sight from .9 of its height every .2 to .3 s: the same numbers, the same line to the walker's own eye, the same
  // draw) and keeps what it knows in the figures' one table; s47.alien.SharedSense 0: here, as before.
  S47AlienSense::FWatchIn See;
  See.Kind=B.Kind;See.Feet=B.At;See.PlayerFeet=Feet;See.PlayerEye=S47Three::ToThree(W->EyeUE());See.To=To;See.Dist=Dist;
  See.PlayerAhead=FVector2D(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw));
  See.bLamp=(Fx.IsValid()&&!GunLampDark())||(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn);
  See.bShot=Running()&&Age-LastShot<.15;
  const auto Line=[World,W,&Own](const FVector& From,const FVector&){FHitResult Hit;return !World->LineTraceSingleByChannel(Hit,S47Three::ToUE(From),W->EyeUE(),ECC_Visibility,Own);};
  const auto Roll=[](){return FMath::FRand();};
  S47AlienSense::Watcher(S,B.SeeWait,B.bSee,Dt,See,Line,Roll,&S47AlienSense::Live(),&B);
  S.bReloading=Running()&&(Gun.Reload>0||Gun.Mag<=0);
 }
 else
 {
 {
  const FVector2D Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw));
  const double Dot=Dist>.01?FVector2D::DotProduct(Ahead,(-To)/Dist):0.;
  S.PlayerLook=FMath::Clamp(Dot,0.,1.);
  // the gun's lamp (22 degrees, about 48 m) or the night's flashlight
  const bool bLamp=(Fx.IsValid()&&!GunLampDark())||(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn);
  S.Light=bLamp?FMath::Clamp((Dot-.927)/.06,0.,1.)*FMath::Clamp(1.-Dist/48.,0.,1.):0.;
  S.PlayerLit=bLamp?1.:.35;
 }
 S.Noise=Running()&&Age-LastShot<.15?1.:0.;
 S.bReloading=Running()&&(Gun.Reload>0||Gun.Mag<=0);
 B.SeeWait-=Dt;
 if(B.SeeWait<=0)
 {
  B.SeeWait=.2+.1*FMath::FRand();
  FHitResult Hit;
  B.bSee=!World->LineTraceSingleByChannel(Hit,S47Three::ToUE(B.At+FVector(0,Tall*.9,0)),W->EyeUE(),ECC_Visibility,Own);
 }
 }
 S.bCanSee=B.bSee;
 for(const TSharedPtr<FS47DevWaveBody>& O:Bodies)
 {
  if(O.Get()==&B||!O->bOut||O->Fall>=0||O->Arrive>0||O->Kind!=B.Kind)continue;
  if(FVector2D(O->At.X-B.At.X,O->At.Z-B.At.Z).Size()<14.)++S.Allies;
  if(O->Brain.Serial<B.Brain.Serial)++S.Index;
 }
 S.HealthK=double(B.Hp)/FMath::Max(1,HealthOf(B.Kind));
 S.bStruck=B.bStruckNow;B.bStruckNow=false;
 // cover: a few places towards the player that the player cannot see (a truck, a building, a rock), looked for now and then
 B.CoverWait-=Dt;
 if(B.CoverWait<=0&&S47AlienAI::Profile(B.Kind).Cover>0&&Dist>8.)
 {
  B.CoverWait=.7+.4*FMath::FRand();
  B.bCoverOk=false;
  double BestD=1e9;
  for(int32 I=0;I<7;++I)
  {
   const double A=Face+(I-3)*.42,R=FMath::Min(Dist*.45,9.)*(.6+.1*(I%3));
   const FVector2D C(B.At.X+FMath::Cos(A)*R,B.At.Z+FMath::Sin(A)*R);
   FHitResult Hit;
   if(!World->LineTraceSingleByChannel(Hit,W->EyeUE(),S47Three::ToUE(C.X,B.At.Y+.8,C.Y),ECC_Visibility,Own))continue; // seen from there: no cover
   if(Hit.Distance<200.f)continue; // (something at the player's own feet)
   const double D=FVector2D::Distance(C,FVector2D(Feet.X,Feet.Z));
   if(D<BestD){BestD=D;B.CoverAt=C;B.bCoverOk=true;}
  }
 }
 if(B.bCoverOk)
 {
  const FVector2D Off=B.CoverAt-FVector2D(B.At.X,B.At.Z);
  S.bCover=true;S.CoverDist=Off.Size();S.CoverHeading=FMath::Atan2(Off.Y,Off.X);
 }
 // ALIEN-AI-RISK-20261120: what it may go on (S47AlienAI::Observed); S itself stays the owner's true reading, for the body's own rules
 // ALIEN-OWNER-20261123: the Tall One is its one decision owner's (FS47TallOne: the same brain through the same Observed, INVASION's
 // true reading the named exception there too); s47.alien.TallOwner 0: called here, as before (the same answers). The Pale One and the
 // small one the same (FS47PaleOne, FS47SmallOne; s47.alien.PaleOwner 0, s47.alien.SmallOwner 0: called here).
 // INV-SNEAK-20261202 (S47InvasionSneak.h, s47.inv.Sneak): in INVASION a figure goes by what it perceives of a player who keeps low
 // and dark (SIn: S itself while it perceives them, or the rule off); a lost one searches (its intent shaped after). Freeform: S.
 FS47InvasionSneakRun* InvSneak=!bWatching&&Extras?Extras->SneakRun():nullptr;
 const S47AlienAI::FSense SIn=InvSneak?InvSneak->Sense(B.Brain.Serial,B.Kind,S,FVector2D(B.At.X,B.At.Z),FVector2D(Feet.X,Feet.Z),Dt,&B.At):S;
 // HORROR-SETS-20261202 (s47.inv.SneakQuiet): found again, it is heard from the body (its own notice voice, else the radio's chirp)
 if(InvSneak&&InvSneak->TakeFoundVoice(B.Brain.Serial))
 {
  const FVector Mouth=B.At+FVector(0,HeightOf(B.Kind)*.8,0);
  if(!(Voices&&Voices->Say(B.Kind,S47InvasionVoice::EEvent::Notice,Mouth,FVector(Feet.X,Feet.Y+1.6,Feet.Z),Age,int32(GetTypeHash(&B))))&&M->Audio)
   M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.45f,.Rate=float(B.Kind==EKind::Tall?.75:B.Kind==EKind::Small?1.4:1.05),.At=Mouth,.Dur=.4f});
 }
 S47AlienAI::FIntent I=B.Kind==EKind::Tall&&FS47TallOne::On()
  ?FS47TallOne::Think(B.Brain,B.Known,SIn,FVector2D(B.At.X,B.At.Z),FVector2D(Feet.X,Feet.Z),B.Yaw,Use,Dt)
  :FS47PaleOne::Owns(B.Kind)&&FS47PaleOne::On()
  ?FS47PaleOne::Think(B.Brain,B.Known,SIn,FVector2D(B.At.X,B.At.Z),FVector2D(Feet.X,Feet.Z),B.Yaw,Use,Dt)
  :FS47SmallOne::Owns(B.Kind)&&FS47SmallOne::On()
  ?FS47SmallOne::Think(B.Brain,B.Known,SIn,FVector2D(B.At.X,B.At.Z),FVector2D(Feet.X,Feet.Z),B.Yaw,Use,Dt)
  :S47AlienAI::Think(B.Brain,B.Kind,S47AlienAI::Observed(B.Known,B.Kind,SIn,FVector2D(B.At.X,B.At.Z),FVector2D(Feet.X,Feet.Z),B.Yaw,Use),Use,Dt);
 if(InvSneak)InvSneak->Shape(B.Brain.Serial,I);
 B.Intent=I;
 // INVASION-VOICES-20261116: it has seen the player (fully aware): its voice, once, from where it stands
 if(Voices&&!bWatching&&!B.bVoiced&&B.Brain.Aware>=.9&&Round.Phase==EPhase::Fight)
 {
  B.bVoiced=true;
  Voices->Say(B.Kind,S47InvasionVoice::EEvent::Notice,B.At+FVector(0,HeightOf(B.Kind)*.8,0),FVector(Feet.X,Feet.Y+1.6,Feet.Z),Age,int32(GetTypeHash(&B)));
 }
 // AMBIENT2-20261116 (Tom: the INVASION voices in ordinary play too): a Freeform watcher that has seen you, or that slips away, may
 // be heard out in the dark, sparingly (S47InvasionVoice::FreeformMay). It never touches and is never shot, so its attack, hit and
 // death are not heard here: its flight takes the hit's voice (a start), its noticing the notice's.
 if(Voices&&bWatching)
 {
  using namespace S47InvasionVoice;
  const bool bFled=B.Brain.State==S47AlienAI::EState::Flee||B.Brain.State==S47AlienAI::EState::Vanish;
  const bool bNotice=!B.bVoiced&&B.Brain.Aware>=.9;
  if(bNotice||(bFled&&!B.bFledVoiced))
  {
   const FVector Mouth=B.At+FVector(0,HeightOf(B.Kind)*.8,0),Ear(Feet.X,Feet.Y+1.6,Feet.Z);
   if(bNotice)B.bVoiced=true;else B.bFledVoiced=true;
   // LOOP-R4C: the first voice of the game comes from behind, fifteen metres off or more and out of sight (FreeformFirstMay)
   const bool bFirstVoice=FreeVoiceAt<-1e8;
   if(FreeformMay(Age,FreeVoiceAt,FVector::Dist(Mouth,Ear),FMath::FRand())&&(!bFirstVoice||FreeformFirstMay(FVector::Dist(Mouth,Ear),S.PlayerLook))&&Voices->Say(B.Kind,bNotice?EEvent::Notice:EEvent::Hit,Mouth,Ear,Age,int32(GetTypeHash(&B)),FreeformScale))
    FreeVoiceAt=Age;
  }
 }
 // the Cosmic one is somewhere else: out where it stood, in again round the side
 if(B.Brain.bBlink)
 {
  B.Brain.bBlink=false;
  const double A=Face+PI+(FMath::RandBool()?1.:-1.)*Rnd(.6,1.1),R=FMath::Max(7.,Dist+Rnd(-3.,2.));
  const FVector Old=B.At;
  B.At=FVector(Feet.X+FMath::Cos(A)*R,B.At.Y,Feet.Z+FMath::Sin(A)*R);
  FHitResult G;
  if(World->LineTraceSingleByChannel(G,S47Three::ToUE(B.At+FVector(0,6,0)),S47Three::ToUE(B.At-FVector(0,8,0)),ECC_Visibility,Own))B.At.Y=S47Three::ToThree(G.ImpactPoint).Y;
  // (INVASION-R2: never into a room the player is not in, nor through a wall into theirs)
  if(Nav&&S47AlienAI::RoomAt(Nav->Rooms,FVector2D(B.At.X,B.At.Z))!=S47AlienAI::RoomAt(Nav->Rooms,FVector2D(Old.X,Old.Z)))B.At=Old;
  // (INVASION-PATH-20261124: nor into a wall, or to where no way leads from where it stood)
  if(Pathing&&Pathing->Grid&&(bWatching?S47AlienPath::SharedOn():S47AlienPath::On())&&Pathing->Grid->In(FVector2D(B.At.X,B.At.Z))
   &&(!Pathing->Grid->Open(FVector2D(B.At.X,B.At.Z))||(Pathing->Grid->In(FVector2D(Old.X,Old.Z))&&Pathing->Grid->Open(FVector2D(Old.X,Old.Z))&&!Pathing->Grid->Same(FVector2D(B.At.X,B.At.Z),FVector2D(Old.X,Old.Z)))))B.At=Old;
  // (REVIEW3-20261125: the same-way rule only from an open cell: one already in a wall may blink out of it)
  if(Fx)for(const FVector& P:{Old,B.At})
   if(FS47DevWaveSprite* Sp=Fx->Spark(false,S47Three::ToUE(P+FVector(0,Tall*.5,0)),FVector::ZeroVector,FLinearColor(.45f,.95f,1.f),30.,Tall*110.,.5,bCalm?.4:1.1))Sp->Pow=1.;
  if(M->Audio)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.35f,.Rate=.5f,.At=B.At+FVector(0,Tall*.6,0),.Dur=.5f});
 }
 // ---- moving as the brain wants, round what stands in the way ----
 const bool bFight=bWatching||Round.Phase==EPhase::Fight;
 const double Base=bWatching?1.7:WaveSpeed(Round.Wave);
 double Pace=0,Head=I.Heading,WantPace=I.Pace;
 // INVASION-R2: the way through the buildings. Not in the player's room: to the near side of the next door on the way (a point
 // before the opening), through it to the far side, then the next; in the player's room, as the brain wants.
 const FVector2D Me(B.At.X,B.At.Z);
 const int32 MyRoom=Nav?S47AlienAI::RoomAt(Nav->Rooms,Me):-1,PlRoom=Nav?S47AlienAI::RoomAt(Nav->Rooms,FVector2D(Feet.X,Feet.Z)):-1;
 B.bRoute=false;
 // INVASION-PATH-20261124 (s47.invasion.Pathing, S47AlienPath.h): inside the grid of the arena's real walk it heads over that:
 // with a straight walk open to the player, as the brain wants; else along the way found, door by door. Where it is going: at the
 // player, or (INVASION-SARO-POWER) to SARO's generator, or where -S47InvasionPathTest sends it. Outside the grid, or with no way
 // known, as before.
 const FVector2D PlayerAt(Feet.X,Feet.Z);
 FVector2D GoalAt=PlayerAt;
 const bool bGoal=!bWatching&&(B.bTestGoal||(Extras&&Extras->Goal(B.Brain.Serial,GoalAt)));
 if(B.bTestGoal)GoalAt=B.TestGoal;
 const double GoalStop=B.bTestGoal?.6:S47InvasionExtras::GenReachM*.6;
 const bool bGrid=Pathing&&Pathing->Grid&&(bWatching?S47AlienPath::SharedOn():S47AlienPath::On());
 // ALIEN-PATH-20261124: Freeform's watchers and night-5 encounters (s47.alien.SharedPathing) go the same way, by their own rules:
 // the brain's heading and pace as they are (never faster, never nearer), only round a wall by the door when it heads for the
 // player and a wall is between; nothing pushes one that stands, and none is ever taken out and put in again.
 B.bQueued=false; // REVIEW3-20261125: set again below each tick it waits (so it clears when the fight/pace block is skipped)
 B.bPathing=bGrid&&Pathing->Grid->In(Me)&&PathSteer(B,I,PlayerAt,GoalAt,bGoal,GoalStop,Dt,Head,WantPace);
 if(!B.bPathing){B.bTrail=false;B.bQueued=false;}
 // REVIEW3-20261125: only a way found over the grid sets the old door route aside; with no way found it goes door by door as before
 if(B.bPathing){B.Way.Reset();B.WayFrom=B.WayTo=-2;B.WayStep=0;}
 else if(Nav&&MyRoom!=PlRoom&&B.Brain.State!=S47AlienAI::EState::Lurk)
 {
  if(B.WayFrom!=MyRoom||B.WayTo!=PlRoom){S47AlienAI::Route(Nav->Portals,MyRoom,PlRoom,B.Way);B.WayFrom=MyRoom;B.WayTo=PlRoom;B.WayStep=0;}
  if(B.Way.Num()>0&&Nav->Portals.IsValidIndex(B.Way[0]))
  {
   const S47AlienAI::FPortal& P=Nav->Portals[B.Way[0]];
   B.WayAt=S47AlienAI::PortalPoint(P,MyRoom,B.WayStep==1);
   // at the near side: on through the opening (straight across it, never round its frame)
   if(B.WayStep==0&&FVector2D::Distance(Me,B.WayAt)<.45){B.WayStep=1;B.WayAt=S47AlienAI::PortalPoint(P,MyRoom,true);B.Stuck.Tries=0;}
   const FVector2D To2=B.WayAt-Me;
   Head=FMath::Atan2(To2.Y,To2.X);
   WantPace=FMath::Max(I.Pace,.75);
   B.bRoute=true;
  }
 }
 else{B.Way.Reset();B.WayFrom=B.WayTo=-2;B.WayStep=0;}
 // INVASION-SARO-POWER-20261116: at the SARO yard a quarter of the wave makes for SARO's own generator while the station has power
 // (it stands there to sabotage it: FS47InvasionExtras counts it), not for the player
 if(!B.bPathing&&!B.bRoute&&bGoal)
 {
  const FVector2D To2=GoalAt-Me;
  Head=FMath::Atan2(To2.Y,To2.X);
  WantPace=To2.Size()>GoalStop?FMath::Max(I.Pace,.7):0.;
 }
 B.SideLeft=FMath::Max(0.,B.SideLeft-Dt);
 if(bFight&&B.Stagger<=0&&WantPace>0)
 {
  const double Want=Head;
  B.SteerLeft-=Dt;
  if(B.SteerLeft<=0)B.Steer=0;
  bool bClear=false;
  // (INVASION-PATH-20261124: over the grid nothing is probed for: its step is kept out of the walls; at a narrow place another is
  // passing it waits, a second and a half at most)
  if(B.bPathing)
  {
   const S47AlienPath::FGrid& G=*Pathing->Grid;
   const FVector2D Dir(FMath::Cos(Head),FMath::Sin(Head));
   bool bWait=false;
   if(FMath::Min(G.Clear(Me),G.Clear(Me+Dir*.5))<S47AlienPath::NarrowM)
    for(const TSharedPtr<FS47DevWaveBody>& O:Bodies)
     if(O.Get()!=&B&&O->bOut&&O->Fall<0&&O->Arrive<=0&&!O->bQueued&&S47AlienPath::WaitsFor(Me,Dir,B.Brain.Serial,FVector2D(O->At.X,O->At.Z),O->PathDir,O->Brain.Serial)){bWait=true;break;}
   // REVIEW3-20261125: waits only while under the 1.5 s cap (it latched on for good before)
   B.bQueued=bWait&&B.QueueSpent<1.5;
   if(B.bQueued)B.QueueSpent+=Dt;
   else if(!bWait)B.QueueSpent=FMath::Max(0.,B.QueueSpent-Dt*.5);
   bClear=true;
  }
  else if(B.SideLeft>0){Head=B.SideHeading;bClear=true;}
  // on the way through a door and near it: straight at the opening (the frame's edges would turn it aside)
  else if(B.bRoute&&FVector2D::Distance(Me,B.WayAt)<3.){bClear=true;}
  else for(const double Try:{B.Steer,0.,.75,-.75,1.5,-1.5})
  {
   if(!PathClear(B,Want+Try))continue;
   if(Try!=0&&Try!=B.Steer){B.Steer=Try;B.SteerLeft=.6;}
   Head=Want+Try;bClear=true;
   break;
  }
  if(bClear)B.Blocked=0;else B.Blocked+=Dt;
  if(bClear||B.Blocked>1.2)Pace=Base*PaceOf(B.Kind)*B.PaceK*WantPace*(B.bQueued?.12:1.);
 }
 B.PathDir=FVector2D(FMath::Cos(Head),FMath::Sin(Head));
 // held against something (it wants to go and comes no nearer): a step aside, and still held, on to its next point
 // INVASION-PATH-20261124: over the grid, held is under .3 m on in 2 s while it tries to move: a new way, three times; then it backs
 // off and goes round the place; then, out of the player's sight, it is taken out and comes in again at a way in (never in view)
 if(B.bPathing)
 {
  const bool bTrying=bFight&&B.Stagger<=0&&WantPace>0&&!B.bQueued&&(bGoal||Dist>(bWatching?S47AlienAI::FreeformNearM:TouchReach*1.6));
  S47AlienPath::EStuck Was=S47AlienPath::StepStuck(B.Held,Me,bTrying,Dt);
  if(bWatching&&Was==S47AlienPath::EStuck::Respawn){Was=S47AlienPath::EStuck::BackOff;B.Held.Replans=S47AlienPath::StuckReplans;} // (Freeform: never taken out; it backs off again)
  switch(Was)
  {
  case S47AlienPath::EStuck::Replan:
   B.bTrail=false;B.bNoPath=false;B.ForceTrail=3.;
   if(S47AlienPath::DebugOn())UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv ai: %d %s held in %s (%.1f %.1f), a new way (%d)"),B.Brain.Serial,S47DevWavesLocal::KindName(B.Kind),Pathing->Grid->Where(Me),Me.X,Me.Y,B.Held.Replans);
   break;
  case S47AlienPath::EStuck::BackOff:
   B.Avoid.Add({Me,1.5});B.AvoidLeft=12.;B.BackLeft=.8;B.BackHeading=Head+PI;B.bTrail=false;B.bNoPath=false;B.ForceTrail=5.;
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: %s: a %s held in %s (%.1f %.1f) after %d new ways: it backs off and goes round"),bWatching?TEXT("alien path"):TEXT("INVASION"),S47DevWavesLocal::KindName(B.Kind),Pathing->Grid->Where(Me),Me.X,Me.Y,S47AlienPath::StuckReplans);
   break;
  case S47AlienPath::EStuck::Respawn:
   if(!B.bSee&&Relocate(B))return;
   B.BackLeft=.8;B.BackHeading=Head+PI*(FMath::RandBool()?.75:-.75);B.bTrail=false;B.bNoPath=false;
   break;
  default: break;
  }
 }
 else
 switch(S47AlienAI::StepStuck(B.Stuck,Me,bFight&&B.Stagger<=0&&WantPace>0&&Dist>(bWatching?S47AlienAI::FreeformNearM:TouchReach*1.6),Dt))
 {
 case S47AlienAI::EStuck::Side:
  B.SideHeading=Head+(FMath::RandBool()?1.:-1.)*PI*.5;B.SideLeft=.7;
  break;
 case S47AlienAI::EStuck::Skip:
  if(B.bRoute&&!B.bSee)
  {
   // out of the player's sight: it is through (to the far side of the door it is held at)
   B.At.X=B.WayAt.X;B.At.Z=B.WayAt.Y;
   if(B.WayStep==0&&Nav&&B.Way.Num()>0)
   {
    const FVector2D Far=S47AlienAI::PortalPoint(Nav->Portals[B.Way[0]],MyRoom,true);
    B.At.X=Far.X;B.At.Z=Far.Y;
   }
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: a %s held at a door, put through it"),S47DevWavesLocal::KindName(B.Kind));
  }
  else{B.SideHeading=Head+PI*(FMath::RandBool()?.75:-.75);B.SideLeft=1.2;}
  break;
 default: break;
 }

 // it turns to where it goes, and when it stands, to the player (they watch you)
 const double Turn=Pace>.05?Head:Face;
 B.Yaw+=FMath::UnwindRadians(Turn-B.Yaw)*FMath::Min(1.,Dt*(Pace>.05?7.:3.));
 const double Keep=Use==S47AlienAI::EUse::Freeform?S47AlienAI::FreeformNearM*.8:TouchReach*.7;
 // (on its way through a door the wall is between: no keeping off; over the grid: kept off when a straight walk to the player is open)
 double Moved=FMath::Min(Pace*Dt,FMath::Max(0.,FMath::Cos(Head-Face)>0&&(B.bPathing&&!bWatching?B.bLine:!B.bRoute)?Dist-Keep:1e9));
 if(B.bPathing)Moved=PathMove(B,Head,Moved,Dt);
 else{B.At.X+=FMath::Cos(Head)*Moved;B.At.Z+=FMath::Sin(Head)*Moved;}
 if(B.Stagger>0&&B.Kind==EKind::Tall)
 {
  // the Tall One reels: a step and a half back off the line of the fire (INVASION-PATH: never into a wall)
  const double Back=1.5*FMath::Min(1.,B.Stagger/StaggerSeconds)*Dt;
  const FVector2D Reel(B.At.X-FMath::Cos(Face)*Back,B.At.Z-FMath::Sin(Face)*Back);
  const FVector2D End=B.bPathing?Pathing->Grid->Slide(FVector2D(B.At.X,B.At.Z),Reel):Reel;
  B.At.X=End.X;B.At.Z=End.Y;
 }
 B.Travelled+=Moved;B.Speed=Dt>0?Moved/Dt:0.;
 // The ground under it, not its own stand-in parts.
 {
  FHitResult Floor;
  if(World->LineTraceSingleByChannel(Floor,S47Three::ToUE(B.At.X,B.At.Y+1.,B.At.Z),S47Three::ToUE(B.At.X,B.At.Y-3.,B.At.Z),ECC_Visibility,Own))
   B.At.Y=FMath::FInterpTo(B.At.Y,S47Three::ToThree(Floor.ImpactPoint).Y,Dt,12.);
 }
 if(!bWatching&&bFight&&I.bMayHurt&&B.Stagger<=0&&B.TouchWait<=0&&Dist<=TouchReach&&FMath::Abs(B.At.Y-Feet.Y)<2.&&(B.bPathing?!Pathing->Grid->Wall(FVector2D(B.At.X,B.At.Z),PlayerAt):MyRoom==PlRoom)&&!S47AlienPath::TestFlag()) // (never through a wall; INVASION-PATH: by the grid's straight walk, so in a doorway too)
 {
  B.TouchWait=TouchGap;
  if(S47AlienAI::Profile(B.Kind).Attack!=ES47Clip::Num){B.Brain.Act=S47AlienAI::Profile(B.Kind).Attack;B.Brain.ActLeft=.5;}
  Round.Touched();
  if(Voices)Voices->Say(B.Kind,S47InvasionVoice::EEvent::Attack,B.At+FVector(0,HeightOf(B.Kind)*.8,0),FVector(Feet.X,Feet.Y+1.6,Feet.Z),Age,int32(GetTypeHash(&B)));
  if(W->bHeadMotion)W->Shake=FMath::Max(W->Shake,.75);
  if(Fx)
  {
   Fx->Snd(TEXT("player_hurt"),FS47Sound{.Gain=.85f,.Rate=float(Rnd(.92,1.06))},TEXT("thudSoft"));
   if(Stage)S47InvasionChip::Layer(M->Audio.Get(),TEXT("damage"),.5f); // INVASION-CHIP-20261126
   Fx->ViewPitch.Kick(-1.6,7.);
   Fx->ViewYaw.Kick(Rnd(-1.4,1.4),7.);
  }
  if(M->Audio&&Age-HurtSaid>1.6){HurtSaid=Age;M->Audio->Gasp();}
  if(HudText)
  {
   // where from, for the mark on the screen: clockwise from straight ahead
   const FVector2D Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw)),Right(FMath::Cos(W->Yaw),-FMath::Sin(W->Yaw)),From(-To.X,-To.Y);
   int32 Slot=0;
   for(int32 K=1;K<3;++K)if(HudText->HurtAt[K]<HudText->HurtAt[Slot])Slot=K;
   HudText->HurtAt[Slot]=1;
   HudText->HurtDeg[Slot]=float(FMath::RadiansToDegrees(FMath::Atan2(FVector2D::DotProduct(From,Right),FVector2D::DotProduct(From,Ahead))));
   HudText->HurtK=1;
  }
  if(Round.Phase==EPhase::Dead)
  {
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: the player went down in wave %d, score %d"),Round.Wave,Round.Score);
   if(M->Audio)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.5f,.Rate=.7f,.Dur=2.5f});
  }
 }
 // gone in Freeform: it slipped away
 if(bWatching&&I.Shown<=.02){Aura(0);PutAway(B);return;}
 Show(B,true,Dt);
 // struck: back and round with the round, over its own walk
 if(FMath::Abs(B.Lean.X)>.05||FMath::Abs(B.Twist.X)>.05)Root->AddLocalRotation(FRotator(B.Lean.X,B.Twist.X,0));
 if(Taken&&Taken->LookUp()>.01)Root->AddLocalRotation(FRotator(Taken->LookUp(),0,0)); // (taken: they stop, and look up)
 Aura(I.Shown);
 if(S47AlienAI::DebugOn())DrawDebug(B);
}

// ---------- INVASION-PATH-20261124: the way over the grid (S47AlienPath.h) ----------

// Where it heads this step and how fast it wants to go; false: no way is known (as before this step, by the probe).
bool FS47DevWaves::PathSteer(FS47DevWaveBody& B,const S47AlienAI::FIntent& I,const FVector2D& Player,const FVector2D& GoalAt,bool bGoal,double StopM,double Dt,double& Head,double& WantPace)
{
 const S47AlienPath::FGrid& G=*Pathing->Grid;
 const FVector2D Me(B.At.X,B.At.Z);
 const FVector2D Target=bGoal?GoalAt:Player;
 B.TrailAge+=Dt;
 B.ForceTrail=FMath::Max(0.,B.ForceTrail-Dt);
 B.AvoidLeft-=Dt;
 if(B.AvoidLeft<=0&&B.Avoid.Num()>0)B.Avoid.Reset();
 const TArray<S47AlienPath::FAvoid>* Avoid=B.Avoid.Num()>0?&B.Avoid:nullptr;
 // a straight walk to the player (to where a body may stand nearest him: he may stand against a wall) and to its goal, now and then
 B.LineWait-=Dt;
 if(B.LineWait<=0)
 {
  B.LineWait=.2+.1*FMath::FRand();
  FVector2D At=Player;
  B.bLine=G.Nearest(Player,.8,At)&&G.Line(Me,At);
  B.bGoalLine=bGoal?G.Line(Me,GoalAt):B.bLine;
 }
 // in a wall (a blink, a reel, a push put it there): out by the nearest way
 if(!G.Open(Me))
 {
  FVector2D Out;
  B.bTrail=false;
  if(!G.Nearest(Me,4.,Out))return false;
  Head=FMath::Atan2(Out.Y-Me.Y,Out.X-Me.X);
  WantPace=bWatching?FMath::Max(WantPace,.5):FMath::Max(WantPace,.75);
  return true;
 }
 const bool bFree=bWatching; // Freeform: the brain's own pace, never more
 if(B.BackLeft>0){B.BackLeft-=Dt;Head=B.BackHeading;WantPace=bFree?I.Pace:.8;B.bTrail=false;return true;}
 if(bGoal&&FVector2D::Distance(Me,Target)<=StopM){WantPace=0;B.bTrail=false;return true;} // (there: it stands)
 const bool bStraight=bGoal?B.bGoalLine:B.bLine;
 // (Freeform: a way is looked for only while the brain heads for the player and moves; fleeing, circling, standing: its own heading)
 const double PlayerFace=FMath::Atan2(Player.Y-Me.Y,Player.X-Me.X);
 const bool bOwn=bFree&&(I.Pace<=0||FMath::Cos(I.Heading-PlayerFace)<.5);
 if(bOwn||(!bGoal&&B.Brain.State==S47AlienAI::EState::Lurk)||(bStraight&&B.ForceTrail<=0))
 {
  // nothing between: as the brain wants (its weave, its flank, its cover), or straight at its goal; the step slides along a wall
  B.bTrail=false;
  if(bGoal){Head=FMath::Atan2(Target.Y-Me.Y,Target.X-Me.X);WantPace=FMath::Max(I.Pace,.7);}
  return true;
 }
 // a way: a new one when there is none, when where it leads has moved, or now and then (one looked for a frame, for all of them)
 const bool bNeed=B.bTrail?(B.TrailAt>=B.Trail.Num()||FVector2D::Distance(Target,B.TrailTo)>FMath::Max(1.,B.TrailLen*.15)||B.TrailAge>6.):(!B.bNoPath||B.TrailAge>1.);
 if(bNeed&&Pathing->Budget>0)
 {
  --Pathing->Budget;++Pathing->Searches;
  const bool bFound=G.Path(Me,Target,B.Trail,Avoid)&&B.Trail.Num()>0;
  B.bTrail=bFound;B.bNoPath=!bFound;B.TrailAt=0;B.TrailTo=Target;B.TrailAge=0;
  B.TrailLen=bFound?S47AlienPath::Length(B.Trail,0,Me):0.;
  if(!bFound)
  {
   ++Pathing->NoWay;
   if(++B.NoWays==1||S47AlienPath::DebugOn())UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien path: no way over the grid for a %s from %s (%.1f %.1f) to %s (%.1f %.1f); as before for now"),
    S47DevWavesLocal::KindName(B.Kind),G.Where(Me),Me.X,Me.Y,G.Where(Target),Target.X,Target.Y);
  }
 }
 if(!B.bTrail)
 {
  if(B.bNoPath)return false;
  // (its turn to look for a way has not come this frame: on towards it, the step kept out of the walls)
  Head=FMath::Atan2(Target.Y-Me.Y,Target.X-Me.X);WantPace=bFree?I.Pace:FMath::Max(I.Pace,.75);
  return true;
 }
 // along it: on to the next point when this one is reached, or when a straight walk to the next has room (a corner is cut round)
 int32 Looks=0;
 while(B.TrailAt<B.Trail.Num()-1&&(FVector2D::Distance(Me,B.Trail[B.TrailAt])<.3||(Looks++<2&&G.Line(Me,B.Trail[B.TrailAt+1],Avoid))))++B.TrailAt;
 const FVector2D To=B.Trail[B.TrailAt]-Me;
 if(B.TrailAt==B.Trail.Num()-1&&To.Size()<.15){B.bTrail=false;return true;} // (at its end: as the brain wants; a new way next step if still not there)
 Head=FMath::Atan2(To.Y,To.X);
 WantPace=bFree?I.Pace:FMath::Max(I.Pace,.75);
 return true;
}

// Its step: Moved along Head, and off the others that stand too near; never into a wall. What it went along its heading.
double FS47DevWaves::PathMove(FS47DevWaveBody& B,double Head,double Moved,double Dt)
{
 using namespace S47DevWaves;
 const S47AlienPath::FGrid& G=*Pathing->Grid;
 const FVector2D Me(B.At.X,B.At.Z);
 FVector2D Push=FVector2D::ZeroVector;
 for(const TSharedPtr<FS47DevWaveBody>& O:Bodies)
  if(!bWatching&&O.Get()!=&B&&O->bOut&&O->Fall<0&&O->Arrive<=0)Push+=S47AlienPath::Push(Me,RadiusOf(B.Kind),FVector2D(O->At.X,O->At.Z),RadiusOf(O->Kind),B.Brain.Serial);
 const FVector2D Now=G.Slide(Me,Me+FVector2D(FMath::Cos(Head),FMath::Sin(Head))*Moved+Push.GetClampedToMaxSize(1.)*(1.2*Dt));
 B.At.X=Now.X;B.At.Z=Now.Y;
 return FMath::Min(Moved,FVector2D::Distance(Me,Now));
}

// Held to the last: out where it stands (the player does not see it) and in again at a way in, as any of them comes (its light
// first, never near, in view or indoors). Its health and its place in the wave are kept.
bool FS47DevWaves::Relocate(FS47DevWaveBody& B)
{
 using namespace S47DevWaves;
 FVector At=FVector::ZeroVector;
 S47AlienAI::FSpawnSpot Spot;
 if(!PickSpot(0,false,At,Spot))return false;
 const AS47Walker* W=Shooter.Get();
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: a %s held at %.1f %.1f, out of sight: taken out, in again at %.1f %.1f (%.0f m off)"),S47DevWavesLocal::KindName(B.Kind),B.At.X,B.At.Z,At.X,At.Z,Spot.Dist);
 const int32 Events=B.Held.Events,Respawns=B.Respawns+1;
 // PATH-TEST2-20261125: and whether it has already been counted as there (-S47InvasionPathTest): PathReset cleared it, so a body
 // that arrived, was held at the goal among the others and was put in again was counted a second time ("13 of 12 arrived")
 const bool bTest=B.bTestGoal,bTestDone=B.bTestDone;const FVector2D TestGoal=B.TestGoal;const double TestT=B.TestT;
 B.At=At;
 if(W)B.Yaw=FMath::Atan2(W->Pos.Z-At.Z,W->Pos.X-At.X);
 B.PathReset();
 S47AlienPath::Free(B.Held,FVector2D(At.X,At.Z));
 B.Held.Events=Events;B.Respawns=Respawns;B.bTestGoal=bTest;B.bTestDone=bTestDone;B.TestGoal=TestGoal;B.TestT=TestT;
 B.Stuck=S47AlienAI::FStuck();B.Stuck.Mark=FVector2D(At.X,At.Z);B.SideLeft=0;B.Blocked=0;B.Speed=0;
 B.Arrive=S47DevWavesLocal::ArriveSeconds;
 B.Motion.Reset();
 if(UBoxComponent* Root=B.Body.RootComp.Get())Root->SetVisibility(false,true);
 if(UNiagaraComponent* A=B.Aura.Get())A->Deactivate();
 if(UPointLightComponent* L=B.AuraLight.Get())L->SetIntensity(0.f);
 if(Fx)
 {
  const double Tall=HeightOf(B.Kind);
  const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
  if(FS47DevWaveSprite* S=Fx->Spark(false,S47Three::ToUE(B.At+FVector(0,Tall*.5,0)),FVector::ZeroVector,FLinearColor(.45f,.8f,1.f),40.,Tall*130.,S47DevWavesLocal::ArriveSeconds+.25,bCalm?.5:1.3))S->Pow=.6;
 }
 return true;
}

// The grid of the place (FS47AlienPathWorld: one for every figure, read a slice a frame), asked for each frame a figure is out; the
// log and the lines of s47.invasion.PathDebug; the developer's run.
void FS47DevWaves::StepPathing(double Dt)
{
 using namespace S47DevWaves;
 AS47Walker* W=Shooter.Get();
 if(!Pathing)Pathing=MakeShared<FS47InvasionPathing>();
 FS47InvasionPathing& P=*Pathing;
 P.Budget=1; // (one way looked for a frame, for all of them: a search is a millisecond or a few)
 P.Grid=nullptr;
 if(!(Running()||bWatching)||!W||!M||!M->Web||!M->Web->IsLoaded())return;
 // INVASION: s47.invasion.Pathing (read even at 0, for the audit's lines and a switch thrown mid-round); Freeform's watchers and
 // night-5 encounters: s47.alien.SharedPathing
 if(!Running()&&!S47AlienPath::SharedOn())return;
 P.Grid=FS47AlienPathWorld::Use(M);
 if(!P.Grid)return;
 // s47.invasion.PathDebug: each one's state every 2 s, its way drawn
 if(S47AlienPath::DebugOn())
 {
  P.LogWait-=Dt;
  const bool bSay=P.LogWait<=0;
  if(bSay)P.LogWait=2.;
  const FVector2D Player(W->Pos.X,W->Pos.Z);
  for(const TSharedPtr<FS47DevWaveBody>& Bp:Bodies)
  {
   const FS47DevWaveBody& B=*Bp;
   if(!B.bOut||B.Fall>=0||B.Arrive>0)continue;
   const FVector2D Me(B.At.X,B.At.Z);
   FVector2D Target=Player;
   const bool bGen=!B.bTestGoal&&Extras&&Extras->Goal(B.Brain.Serial,Target);
   if(B.bTestGoal)Target=B.TestGoal;
   if(bSay)UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv ai: %d %s, %s (%.1f %.1f), target %s in %s (%.1f m), path %.1f m (%d of %d points), stuck %.1f s, replans %d, held %d, put in again %d, %s"),
    B.Brain.Serial,S47DevWavesLocal::KindName(B.Kind),P.Grid->Where(Me),Me.X,Me.Y,B.bTestGoal?TEXT("test goal"):bGen?TEXT("generator"):TEXT("player"),P.Grid->Where(Target),FVector2D::Distance(Me,Target),
    B.bTrail?S47AlienPath::Length(B.Trail,B.TrailAt,Me):FVector2D::Distance(Me,Target),B.bTrail?B.TrailAt:0,B.bTrail?B.Trail.Num():0,B.Held.Still,B.Held.Replans,B.Held.Events,B.Respawns,
    !B.bPathing?(P.Grid->In(Me)?TEXT("as before (no way)"):TEXT("as before (outside the grid)")):B.BackLeft>0?TEXT("backs off"):B.bQueued?TEXT("waits its turn"):B.bTrail?TEXT("on its way"):TEXT("straight (the brain's)"));
#if ENABLE_DRAW_DEBUG
   if(UWorld* World=M->Web->GetWorld();World&&B.bTrail)
   {
    FVector From=B.At+FVector(0,.2,0);
    for(int32 K=B.TrailAt;K<B.Trail.Num();++K)
    {
     const FVector To(B.Trail[K].X,B.At.Y+.2,B.Trail[K].Y);
     DrawDebugLine(World,S47Three::ToUE(From),S47Three::ToUE(To),B.Held.Replans>0?FColor(255,90,60):FColor(60,255,220),false,0.f,0,3.f);
     From=To;
    }
   }
#endif
  }
 }
 StepPathTest(Dt);
}

// D209-TESTFIX, how to run it (no -S47DevWaves=auto needed: the flag starts INVASION at SARO by itself, StepAuto, and with it the
// bot is held anyway; wave 1's Fight begins after the 7 s banner and no wave body comes, so the Fight lasts):
//   Signal47 -game -UserDir=/tmp/s47-pathtest -S47Freeform -S47Relaunched -S47InvasionPathTest -unattended -windowed -ResX=1600 -ResY=900 -log
// (optional -S47InvasionPathTestN=2 -S47InvasionPathTestSeconds=120). It waits for StepPathing's grid (FS47AlienPathWorld::Use;
// "S47: alien path: grid of saro ready ..."), then "S47: inv path test: <n> sent ... to the control room" for each of the four rooms,
// and ends with "S47: inv path test PASS|FAIL: ..." and quits (exit 0/1); about 6-7 minutes at most. Before D209 the grid of SARO
// never got cells (the far rooms of SARO's walk, the motel and the antenna aprons, made its bounds too big), so this never began.
// -S47InvasionPathTest: once the grid is read, one body (-S47InvasionPathTestN=<n>: n) is put out at each way in and sent to the
// control room, then the photo lab, the east wing and the garage; how many arrive within 90 s (-S47InvasionPathTestSeconds=<s>) and
// how many were held is said for each, then PASS or FAIL, and the run ends. The wave's own do not come, and nobody is hurt.
void FS47DevWaves::StepPathTest(double Dt)
{
 using namespace S47DevWaves;
 if(!S47AlienPath::TestFlag()||!Pathing||Pathing->bTestDone||!Pathing->Grid||Round.Phase!=EPhase::Fight)return;
 FS47InvasionPathing& P=*Pathing;
 AS47Walker* W=Shooter.Get();
 UWorld* World=M->Web->GetWorld();
 if(!W||!World)return;
 static const TCHAR* const Goals[]={TEXT("control room"),TEXT("photo lab"),TEXT("wing lab"),TEXT("garage")};
 const auto Finish=[&P](bool bGood,const FString& Result)
 {
  P.bTestDone=true;
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test %s: %s"),bGood?TEXT("PASS"):TEXT("FAIL"),*Result);
  FPlatformMisc::RequestExitWithStatus(false,bGood?0:1);
 };
 if(P.TestStage==0)
 {
  // a goal begins: where in the room a body may stand, and one from every way in
  if(P.TestGoal==0)
  {
   FParse::Value(FCommandLine::Get(),TEXT("S47InvasionPathTestN="),P.TestPerWay);
   FParse::Value(FCommandLine::Get(),TEXT("S47InvasionPathTestSeconds="),P.TestLimit);
   P.TestPerWay=FMath::Clamp(P.TestPerWay,1,4);
   if(FS47AlienPathWorld::Ways().Num()==0){Finish(false,TEXT("no way in round the grid"));return;}
  }
  if(P.TestGoal>=int32(UE_ARRAY_COUNT(Goals)))
  {
   // ALIEN-PATH-20261124: and the Roswell bodies' own planner (FS47RoswellWorld::Path, each leg proved by their physical test) from
   // every way in within its 35 m to every room: how many routes it finds with the shared way offered first, and without
   int32 Asked=0,WithShared=0,Without=0;
   // STALL-ROUTES-20261125: the ends were put at the shooter's floor height and kept only when a floor was within 0.3 m of it
   // (Floor), so ways in out on SARO's sloping yard were mostly not asked; now the ground there is asked too (FloorOrGround), the
   // ends that are left out are counted by why, and each route asked says how it ended (bounded: at most 16 lines)
   int32 NoFloor=0,NotStandable=0,Lines=0,StandLines=0;
   TMap<FString,int32> Ends,StandWhy;
   {
    S47LoopTest::FSharedPathingHold SharedHold(true);
    FS47RoswellWorld Roswell;Roswell.Init(M);
    const S47AlienPath::FInput& In0=P.Grid->Input();
    for(const S47AlienPath::FBoxId& R:In0.Rooms)
    {
     FVector2D To2;
     if(!P.Grid->Nearest(R.Box.GetCenter(),4.,To2))continue;
     for(const FVector2D& Way:FS47AlienPathWorld::Ways())
     {
      if(FVector2D::Distance(Way,To2)>34.)continue;
      FVector From(Way.X,W->FloorY,Way.Y),To(To2.X,W->FloorY,To2.Y);
      const TOptional<double> Fy=Roswell.FloorOrGround(From),Ty=Roswell.FloorOrGround(To);
      if(!Fy.IsSet()||!Ty.IsSet()){++NoFloor;continue;}
      From.Y=Fy.GetValue();To.Y=Ty.GetValue();
      if(!Roswell.IsStandable(From)||!Roswell.IsStandable(To))
      {
       ++NotStandable;
       // ROSWELL-HITS2-20261125: why, for each end (counted by reason; the first few with where and, for a capsule, what it met)
       for(int32 E=0;E<2;++E)
       {
        const FVector& End=E==0?From:To;
        const TCHAR* Why=Roswell.StandWhy(End);
        if(!Why)continue;
        ++StandWhy.FindOrAdd(FString::Printf(TEXT("%s: %s"),E==0?TEXT("the way in"):TEXT("the room's end"),Why));
        if(StandLines++<12)UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test: Roswell end not standable: %s at %.2f %.2f (floor %.2f) for the %s: %s%s"),
         E==0?TEXT("the way in"):TEXT("the room's end"),End.X,End.Z,End.Y,*R.Id,Why,
         FCString::Strcmp(Why,TEXT("something solid in the body's capsule"))==0?*(TEXT(" (")+Roswell.StandHit()+TEXT(")")):TEXT(""));
       }
       continue;
      }
      ++Asked;
      { S47LoopTest::FSharedPathingHold OnHold(true); const bool bWith=Roswell.Path(From,To).Num()>0;WithShared+=bWith;
      // (PATH-TEST2-20261125: and how the shared way itself fared: offered or not, where a leg was refused, its queries)
      const FString WithHow=FString::Printf(TEXT("%s/%s, %d queries; the shared way: %s"),Roswell.LastPathMethod(),Roswell.LastPathOutcome(),Roswell.LastPathQueries(),*Roswell.LastPathShared());
      ++Ends.FindOrAdd(FString(TEXT("shared offered: "))+Roswell.LastPathOutcome());
      bool bOld=false;
      { S47LoopTest::FSharedPathingHold OffHold(false); bOld=Roswell.Path(From,To).Num()>0;Without+=bOld; }
      ++Ends.FindOrAdd(FString(TEXT("old planner: "))+Roswell.LastPathOutcome());
      if(Lines++<16)UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test: Roswell route from the way in at %.1f %.1f (floor %.2f) to the %s (%.1f %.1f, floor %.2f), %.1f m apart: shared offered %s (%s); old planner %s (%s/%s, %d queries)"),
       From.X,From.Z,From.Y,*R.Id,To.X,To.Z,To.Y,FVector2D::Distance(Way,To2),bWith?TEXT("found"):TEXT("none"),*WithHow,bOld?TEXT("found"):TEXT("none"),
       Roswell.LastPathMethod(),Roswell.LastPathOutcome(),Roswell.LastPathQueries()); }
     }
    }
   }
   FString EndsSaid;
   for(const TPair<FString,int32>& E:Ends)EndsSaid+=FString::Printf(TEXT("%s%s %d"),EndsSaid.IsEmpty()?TEXT(""):TEXT("; "),*E.Key,E.Value);
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test: Roswell bodies' routes (their own physical test on every leg): %d asked, %d found with the shared way offered, %d by their old planner alone; ends left out: %d with no floor, %d where a Roswell body may not stand; how they ended: %s"),
    Asked,WithShared,Without,NoFloor,NotStandable,EndsSaid.IsEmpty()?TEXT("-"):*EndsSaid);
   // ROSWELL-HITS2-20261125: why the ends were not standable, a line a reason
   for(const TPair<FString,int32>& E:StandWhy)UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test: Roswell ends not standable: %s %d"),*E.Key,E.Value);
   // PATH-TEST2-20261125: and, where any Roswell route was asked, at least one found with the shared way offered (0 of 9 passed before)
   Finish(P.TestSentAll>0&&P.TestArrivedAll==P.TestSentAll&&WithShared>=Without&&(Asked==0||WithShared>0||!S47AlienPath::TestRoswellStrict()),FString::Printf(TEXT("%d of %d arrived (every kind: small, pale, tall, crab, Nordic, cosmic), held %d times in all, %d ways looked for (%d found none); Roswell routes %d with the shared way, %d without, of %d; audit %s; s47.invasion.Pathing %d"),
    P.TestArrivedAll,P.TestSentAll,P.TestHeldAll,P.Searches,P.NoWay,WithShared,Without,Asked,FS47AlienPathWorld::AuditOk()?TEXT("ok"):TEXT("found something (see the audit's lines)"),int32(S47AlienPath::On())));
   return;
  }
  const S47AlienPath::FInput& In=P.Grid->Input();
  const S47AlienPath::FBoxId* Room=In.Rooms.FindByPredicate([&](const S47AlienPath::FBoxId& R){return R.Id==Goals[P.TestGoal];});
  FVector2D GoalAt=FVector2D::ZeroVector;
  if(!Room||!P.Grid->Nearest(Room->Box.GetCenter(),4.,GoalAt))
  {
   UE_LOG(LogS47DevWaves,Warning,TEXT("S47: inv path test: %s: no such room in this arena's grid, or nowhere to stand in it; skipped"),Goals[P.TestGoal]);
   ++P.TestGoal;
   return;
  }
  P.TestSent=P.TestArrived=0;P.TestT=0;P.TestSlowest=0;
  for(int32 Wi=0;Wi<FS47AlienPathWorld::Ways().Num();++Wi)for(int32 N=0;N<P.TestPerWay;++N)
  {
   FVector At(FS47AlienPathWorld::Ways()[Wi].X,W->FloorY,FS47AlienPathWorld::Ways()[Wi].Y);
   FCollisionQueryParams Under(SCENE_QUERY_STAT(S47DevWavesPathTestGround),true,W);
   FHitResult Ground;
   if(World->LineTraceSingleByChannel(Ground,S47Three::ToUE(At.X,W->FloorY+10.,At.Z),S47Three::ToUE(At.X,W->FloorY-10.,At.Z),ECC_Visibility,Under))At.Y=S47Three::ToThree(Ground.ImpactPoint).Y;
   LastBody=nullptr;
   if(!Spawn(EKind((Wi+N)%int32(EKind::Num)),0,&At)||!LastBody)continue;
   LastBody->bTestGoal=true;LastBody->TestGoal=GoalAt;LastBody->Arrive=0.05;
   ++P.TestSent;
  }
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test: %d sent from %d ways in to the %s (%.1f %.1f)"),P.TestSent,FS47AlienPathWorld::Ways().Num(),Goals[P.TestGoal],GoalAt.X,GoalAt.Y);
  P.TestStage=1;
  return;
 }
 // under way: who is there
 P.TestT+=Dt;
 int32 Left=0;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)
 {
  if(!B->bOut||!B->bTestGoal||B->bTestDone)continue;
  B->TestT+=Dt;
  if(FVector2D::Distance(FVector2D(B->At.X,B->At.Z),B->TestGoal)<1.2){B->bTestDone=true;++P.TestArrived;P.TestSlowest=FMath::Max(P.TestSlowest,B->TestT);}
  else ++Left;
 }
 if(Left>0&&P.TestT<P.TestLimit)return;
 int32 HeldTimes=0,Again=0,NoWays=0;FString Lost;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)
 {
  if(!B->bOut||!B->bTestGoal)continue;
  HeldTimes+=B->Held.Events;Again+=B->Respawns;NoWays+=B->NoWays;
  if(!B->bTestDone)Lost+=FString::Printf(TEXT(" %s at %.1f %.1f in %s (%s);"),S47DevWavesLocal::KindName(B->Kind),B->At.X,B->At.Z,P.Grid->Where(FVector2D(B->At.X,B->At.Z)),B->bPathing?TEXT("on the grid"):TEXT("as before"));
  PutAway(*B);
 }
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test: %s: %d of %d arrived in %.0f s (the slowest %.1f s), held %d times, put in again %d, no way %d%s%s"),Goals[P.TestGoal],P.TestArrived,P.TestSent,P.TestT,P.TestSlowest,HeldTimes,Again,NoWays,
  Lost.IsEmpty()?TEXT(""):TEXT("; not there:"),*Lost);
 P.TestSentAll+=P.TestSent;P.TestArrivedAll+=P.TestArrived;P.TestHeldAll+=HeldTimes;
 ++P.TestGoal;P.TestStage=0;
}

// ---------- INVASION-PAD-20261124, INVASION-TOAST-20261124 ----------

bool FS47DevWaves::TakesKey(const US47Main* InM,FName Action,const FKey& Key)
{
 if(!On(InM))return false;
 // the field camera and the walkie have no place in INVASION (the camera's key is the flash there: FS47InvasionExtras::StepFlash)
 if(Action==TEXT("camera")||Action==TEXT("shutter")||Action==TEXT("walkie")||Action==TEXT("radio")||Action==TEXT("channel"))return true;
 // the pad's D-pad left and right change the gun, its LB is the flash
 if((Action==TEXT("map")||Action==TEXT("describe"))&&(Key==EKeys::Gamepad_DPad_Left||Key==EKeys::Gamepad_DPad_Right))return true;
 return Action==TEXT("notebook")&&Key==EKeys::Gamepad_LeftShoulder;
}

bool FS47DevWaves::GunLampDark() const{const FS47InvasionSneakRun* R=Extras?Extras->SneakRun():nullptr;return R&&R->LampDark();} // INV-SNEAK-20261202

namespace S47DevWavesLocal { int32& Speaking(){static int32 N=0;return N;} }
FS47DevWaves::FSpeaks::FSpeaks(){++S47DevWavesLocal::Speaking();}
FS47DevWaves::FSpeaks::~FSpeaks(){--S47DevWavesLocal::Speaking();}
bool FS47DevWaves::HoldsToast(const US47Main* InM)
{
 // (a menu over it speaks for itself: its lines are let through)
 return On(InM)&&S47DevWavesLocal::Speaking()<=0&&!InM->bPausedByMenu&&!InM->ModalOpen();
}

// ---------- the gun ----------

