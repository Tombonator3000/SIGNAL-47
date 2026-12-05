#include "S47CowTracks.h"
#include "S47Dossier.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47EventPlaces.h"
#include "S47FarmWorld.h"
#include "S47FxPass.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Herd.h"
#include "S47HoofPrints.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47PlasterCast.h"
#include "S47Three.h"
#include "S47TownLayer.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47Wind.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "NiagaraComponent.h"
#include "Misc/App.h"

// COW-TRACKS-20261122 (S47CowTracks.h)

DEFINE_LOG_CATEGORY_STATIC(LogS47CowTracks,Log,All);

namespace S47CowTracksLocal
{
 TAutoConsoleVariable<int32> CvCowTracks(TEXT("s47.cast.CowTracks"),1,TEXT("Cow tracks to cast (PLASTER-CAST): 1 ordinary cattle trails by the herd and at the trough and the tank, a hoof cast filed as ordinary livestock, the clawed prints castable and filed with their unknown; 0 none of it, as before."));
 TAutoConsoleVariable<int32> CvDuskTrail(TEXT("s47.cast.DuskTrail"),1,TEXT("N-59: night 13 from 19:00 to the big night's hour, the claw trail at the flat-top rock west of town, round where the player stood there before (the truck's spot wider), taken by the wind piece by piece before the hour; castable, filed with the unknown. 0 none of it and no visit noted, as before."));
 constexpr int32 N=int32(S47CowTracks::EWhere::Count);
 struct FOne
 {
  FS47HoofPrintCards Cards{S47HoofPrints::ELook::Trail};
  S47CowTracks::FTrail T;
  bool bHere=false;      // laid in this scene now
  FVector Front=FVector::ZeroVector; // three-space world: the front print
  FString Key;           // (made again only when the trail moves: a new night, the trough moved, another scene)
  int32 KeyNight=-1;FVector2D KeyRoad=FVector2D(1e9,1e9);FVector KeyCentre=FVector(1e9);
 };
 struct FState
 {
  TWeakObjectPtr<US47Main> Main;
  FOne One[N];
  double Next=0;
  TFunction<double(double,double)> Floor; // made once: what the player would stand on there
  // N-59 DUSK-TRAIL-20261205: the pieces of the claw trail at the rock (ELook::Claw), what is laid of them, and the night's logs
  TArray<FS47HoofPrintCards> Dusk;
  TArray<S47CowTracks::FPiece> DuskAt; // road-local, as laid now
  TArray<FVector> DuskCentre;          // three-space world, as laid now
  int32 DuskLeft=0,DuskNightNow=0,DuskLaidNight=0,DuskUpNight=0,DuskWindNight=0,DuskLeftLogged=-1;double DuskEndClock=-1;
  // the wind taking a piece: when its fade began (real seconds; -1 whole, -2 gone), the dust puff and when it stops
  TArray<double> DuskGoneAt;
  TWeakObjectPtr<UNiagaraComponent> DuskDust;bool bDuskDustTried=false;double DuskDustOff=-1;
 };
 TUniquePtr<FState>& State(){static TUniquePtr<FState> S;return S;}
 FS47FreeformSession* Session(US47Main* M){return M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;}
 bool Live(US47Main* M)
 {
  FS47FreeformSession* F=Session(M);
  return F&&F->SourcesLive()&&M->Web&&M->Web->IsLoaded()&&M->Player;
 }
 // The scenes whose ground is the road's (as FS47Happenings::WorldOf: Roswell and the other station have their own frames).
 bool RoadScene(const FString& Area){return Area==TEXT("saro")||Area==TEXT("motel")||Area==TEXT("road")||Area==TEXT("diner");}
}

bool S47CowTracks::Enabled(){return S47CowTracksLocal::CvCowTracks.GetValueOnGameThread()!=0;}
const TCHAR* S47CowTracks::IdOf(EWhere W){return W==EWhere::Pen?TEXT("pen"):W==EWhere::Trough?TEXT("trough"):W==EWhere::Tank?TEXT("tank"):TEXT("");}
FVector2D S47CowTracks::Compass(double Az){const double A=FMath::DegreesToRadians(Az);return FVector2D(FMath::Sin(A),-FMath::Cos(A));}
FVector2D S47CowTracks::Turned(double Yaw,const FVector2D& Local)
{
 // as S47Three::Euler(0, Yaw, 0) turns three's x, z (a turn about +y: +z goes to (sin, cos))
 const double S=FMath::Sin(Yaw),C=FMath::Cos(Yaw);
 return FVector2D(C*Local.X+S*Local.Y,-S*Local.X+C*Local.Y);
}
int32 S47CowTracks::SeedOf(EWhere W,int32 GameSeed,int32 Night){return int32((uint32(GameSeed)*2654435761u)^(uint32(Night)*40503u)^(uint32(W)*977u))&0x7fffffff;}
S47CowTracks::FTrail S47CowTracks::PenTrail(const FVector2D& HerdMiddle,int32 GameSeed,int32 Night)
{
 // out of the herd toward the farm yard: the front to the east of the cows, the line back to them (local +z onto -x)
 FTrail T;T.Where=EWhere::Pen;T.Road=HerdMiddle+FVector2D(PenOffX,PenOffZ);T.Yaw=FMath::Atan2(-1.,0.);T.bBack=false;T.Seed=SeedOf(EWhere::Pen,GameSeed,Night);
 return T;
}
S47CowTracks::FTrail S47CowTracks::WaterTrail(EWhere W,const FVector2D& Water,int32 GameSeed,int32 Night)
{
 const bool bTank=W==EWhere::Tank;
 const FVector2D Off=Compass(bTank?TankAz:TroughAz);
 FTrail T;T.Where=W;T.Road=Water+Off*(bTank?TankRadiusM+TankShortM:TroughHalfM+TroughShortM);
 T.Yaw=FMath::Atan2(Off.X,Off.Y);T.bBack=true;T.Seed=SeedOf(W,GameSeed,Night);
 return T;
}
FString S47CowTracks::Ref(EWhere W,int32 Night){return FString::Printf(TEXT("cow_trail_%s_d%d"),IdOf(W),Night);}
FString S47CowTracks::PlaceOf(EWhere W)
{
 if(W==EWhere::Pen)return TEXT("the cattle pen on the farm");
 const FS47Places::FDef* D=FS47Places::Def(IdOf(W));
 return D?FString(D->Title):FString(IdOf(W));
}

void S47CowTracks::Here(US47Main* M,TArray<FTrail>& Out)
{
 Out.Reset();
 using namespace S47CowTracksLocal;
 if(!Enabled()||!Live(M))return;
 FS47FreeformSession* F=Session(M);
 const FString Area=M->Web->Area();
 if(!RoadScene(Area))return;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 // the herd of this scene, where the farm's mode has put it (FS47Herd keeps one for SARO's scene and one for the road's)
 if(S47FarmWorld::Enabled(M)&&M->TownLayer)
  for(const TSharedPtr<FS47Herd>& H:M->TownLayer->Herds)
  {
   if(!H.IsValid()||!(H->Area==Area||(Area==TEXT("diner")&&H->Area==TEXT("road"))||(Area==TEXT("motel")&&H->Area==TEXT("saro"))))continue;
   const FVector Mid=H->Middle();double X=0,Z=0;
   if(S47OpenLand::RoadOf(Area,Mid.X,Mid.Z,X,Z)){Out.Add(PenTrail(FVector2D(X,Z),F->Seed(),Night));break;}
  }
 for(const EWhere W:{EWhere::Trough,EWhere::Tank})
 {
  double X=0,Z=0;
  const FString Id(IdOf(W));
  // the trough drifts (FS47Places::Spot: where it stands today); the tank is where it always is
  if(F->Places&&F->Places->Spot(Id,X,Z)){Out.Add(WaterTrail(W,FVector2D(X,Z),F->Seed(),Night));continue;}
  if(const FS47Places::FDef* D=FS47Places::Def(Id))Out.Add(WaterTrail(W,FVector2D(D->X,D->Z),F->Seed(),Night));
 }
}

namespace S47CowTracksLocal
{
 void HideDusk(FState& St)
 {
  for(FS47HoofPrintCards& C:St.Dusk){C.SetFade(1);C.Hide();}
  for(double& G:St.DuskGoneAt)G=-1;
  St.DuskLeft=0;St.DuskLeftLogged=-1;
  if(UNiagaraComponent* D=St.DuskDust.Get())if(D->IsActive())D->DeactivateImmediate();
  St.DuskDustOff=-1;
 }
 // N-59 (review): each frame, the pieces the wind is taking fade over FadeS, and the dust puff stops on time
 void FadeDusk(FState& St)
 {
  const double Now=FPlatformTime::Seconds();
  for(int32 I=0;I<St.DuskGoneAt.Num()&&I<St.Dusk.Num();++I)
  {
   double& G=St.DuskGoneAt[I];
   if(G<0)continue;
   const double K=1.-(Now-G)/S47CowTracks::FadeS;
   if(K<=0){St.Dusk[I].SetFade(1);St.Dusk[I].Hide();G=-2;}
   else St.Dusk[I].SetFade(float(K));
  }
  if(St.DuskDustOff>=0&&Now>=St.DuskDustOff){if(UNiagaraComponent* D=St.DuskDust.Get())D->Deactivate();St.DuskDustOff=-1;}
 }
 // N-59 (review): the wind takes a piece where the player can see it: a gust heard, the brush whipped toward Away, sand off the ground
 void WindTakes(US47Main* M,FState& St,const FVector& Centre,const FVector2D& Away)
 {
  if(M->Audio&&M->Audio->Night.IsValid())M->Audio->Night->GustNow();
  S47Wind::GustFor(S47CowTracks::GustK,Away,S47CowTracks::GustS);
  if(!St.bDuskDustTried){St.bDuskDustTried=true;St.DuskDust=S47FxPass::Make(M->Web.Get(),M->Web->GetRootComponent(),S47FxPass::Smoke,TEXT("S47DuskTrailDust"));}
  if(UNiagaraComponent* D=St.DuskDust.Get())
  {
   const S47FxPass::FSmoke Sm=S47CowTracks::WindDust(Away,S47FxPass::Tier(M));
   D->SetWorldLocation(S47Three::ToUE(Centre+FVector(0,.15,0)));
   S47FxPass::Apply(D,S47FxPass::SmokeFrame(Sm));
   D->Activate(true);
   St.DuskDustOff=FPlatformTime::Seconds()+S47CowTracks::DustS;
  }
 }
 FString HourWords(double NightHour){const int32 Min=FMath::RoundToInt(FMath::Fmod(NightHour,24.)*60.)%(24*60);return FString::Printf(TEXT("%02d:%02d"),Min/60,Min%60);}
 bool RockAt(FS47FreeformSession* F,FVector2D& Out)
 {
  double X=0,Z=0;
  if(F&&F->Places&&F->Places->Spot(S47CowTracks::RockId,X,Z)){Out=FVector2D(X,Z);return true;}
  if(const FS47Places::FDef* D=FS47Places::Def(S47CowTracks::RockId)){Out=FVector2D(D->X,D->Z);return true;}
  return false;
 }
 // N-59: note the player's visit near the rock (the cab's spot when driving), lay the night's pieces, and let the wind take them
 void StepDusk(US47Main* M,FState& St,const FString& Area,int32 Night)
 {
  using namespace S47CowTracks;
  FS47FreeformSession* F=Session(M);
  FVector2D Rock;
  if(!DuskTrailOn()||!F||!RoadScene(Area)||!RockAt(F,Rock)){HideDusk(St);return;}
  const double Clock=F->Clock(),Hour=FS47Happenings::NightHour(Clock);
  // where the player is (road-local): the cab when driving
  double Px=0,Pz=0;bool bTruck=false,bMe=false;
  if(M->World&&M->World->bDriving)if(const FS47Truck* Cab=M->World->CabTruck()){bTruck=true;bMe=S47OpenLand::RoadOf(Area,Cab->Position.X,Cab->Position.Z,Px,Pz);}
  if(!bTruck)bMe=S47OpenLand::RoadOf(Area,M->Player->Pos.X,M->Player->Pos.Z,Px,Pz);
  const FVector2D Me(Px,Pz);
  if(bMe&&MayNote(Night,Hour)&&FVector2D::Distance(Me,Rock)<=NoteM)
  {
   FS47PlasterCasts& C=F->Casts;
   // (review) the nearest the player has come to the rock, on any visit
   if(NearerNote(Rock,Me,C.WalkedNight,C.WalkedAt))
   {
    if(C.WalkedNight<=0||FVector2D::Distance(Me,C.WalkedAt)>3.)UE_LOG(LogS47CowTracks,Display,TEXT("S47: cow tracks: the player's visit at Saucer Rock noted (night %d, %s, road %.1f %.1f, %.0f m from it)"),Night,bTruck?TEXT("the truck"):TEXT("on foot"),Px,Pz,FVector2D::Distance(Me,Rock));
    C.WalkedAt=Me;C.WalkedNight=Night;C.bWalkedTruck=bTruck;
   }
  }
  int32 BigNight=0;double BigHour=DuskFallbackEnd;bool bCame=false;
  if(F->Happenings)
  {
   bCame=F->Happenings->BigLatest()==Night||F->Happenings->BigLive();
   const FS47Happenings::FBigPlan P=F->Happenings->BigPlan();BigNight=P.Night;BigHour=P.Hour;
  }
  const double End=DuskTrailEnd(BigNight,BigHour);
  if(!DuskTrailUp(Night,Hour,BigNight,BigHour,bCame))
  {
   if(St.DuskUpNight==Night&&St.DuskWindNight!=Night)
   {
    St.DuskWindNight=Night;
    UE_LOG(LogS47CowTracks,Display,TEXT("S47: cow tracks: claw trail at Saucer Rock taken by the wind (night %d, %s%s)"),Night,*HourWords(Hour),bCame?TEXT(", the big night came"):TEXT(""));
   }
   HideDusk(St);return;
  }
  St.DuskUpNight=Night;St.DuskNightNow=Night;St.DuskEndClock=(Night-1)*86400.+End*3600.;
  const FS47PlasterCasts& C=F->Casts;
  bool bWalked=C.WalkedNight>0&&C.WalkedNight<=Night;
  TArray<FPiece> Pieces=DuskPieces(Rock,bWalked,C.WalkedAt,C.bWalkedTruck);
  // not on the made road or a pad (where the truck stood on it): those pieces are not laid; none left, the line to the rock instead
  Pieces.RemoveAll([](const FPiece& P){return S47HoofPrints::OnHard(P.Road.X,P.Road.Y);});
  if(Pieces.IsEmpty()){bWalked=false;Pieces=DuskPieces(Rock,false,C.WalkedAt,false);}
  const int32 Left=PiecesLeft(Pieces.Num(),Hour,End);
  if(St.DuskLeftLogged>Left&&Left>0)UE_LOG(LogS47CowTracks,Display,TEXT("S47: cow tracks: the wind takes the claw trail at Saucer Rock, %d of %d pieces left (%s)"),Left,Pieces.Num(),*HourWords(Hour));
  St.DuskLeftLogged=Left;
  while(St.Dusk.Num()<Pieces.Num())St.Dusk.Emplace(S47HoofPrints::ELook::Claw);
  St.DuskGoneAt.SetNum(St.Dusk.Num());
  St.DuskAt=Pieces;St.DuskCentre.SetNum(Pieces.Num());St.DuskLeft=0;
  bool bNear=bMe;
  if(bNear){double Least=1e9;for(const FPiece& P:Pieces)Least=FMath::Min(Least,FVector2D::Distance(P.Road,Me));bNear=Least<=DrawM;}
  int32 Laid=0;
  for(int32 I=0;I<St.Dusk.Num();++I)
  {
   if(!bNear||!Pieces.IsValidIndex(I)){St.Dusk[I].SetFade(1);St.Dusk[I].Hide();St.DuskGoneAt[I]=-1;continue;}
   if(I>=Left)
   {
    // (review) the wind takes it in front of the player: fading, a gust, the brush, the sand (once; FadeDusk hides it after)
    if(St.DuskGoneAt[I]==-1&&St.Dusk[I].Shown()>0)
    {
     St.DuskGoneAt[I]=FPlatformTime::Seconds();
     const FVector2D Away=(Pieces[I].Road-Rock).GetSafeNormal();
     WindTakes(M,St,St.DuskCentre.IsValidIndex(I)?St.DuskCentre[I]:S47OpenLand::FromRoad(Area,Pieces[I].Road.X,Pieces[I].Road.Y),Away.IsNearlyZero()?Compass(LineAz+180):Away);
     UE_LOG(LogS47CowTracks,Display,TEXT("S47: cow tracks: a gust takes piece %d of the claw trail at Saucer Rock (fading %.1f s, dust, the brush whipped)"),I+1,FadeS);
    }
    else if(St.DuskGoneAt[I]==-1){St.Dusk[I].Hide();St.DuskGoneAt[I]=-2;}
    continue;
   }
   if(St.DuskGoneAt[I]!=-1){St.Dusk[I].SetFade(1);St.DuskGoneAt[I]=-1;} // (the clock set back: whole again)
   FVector Centre=S47OpenLand::FromRoad(Area,Pieces[I].Road.X,Pieces[I].Road.Y);
   const double Fl=St.Floor(Centre.X,Centre.Z);
   Centre.Y=FMath::IsFinite(Fl)?Fl:M->Player->FloorY;
   St.DuskCentre[I]=Centre;
   const FString Key=FString::Printf(TEXT("dusk/%s/%d/%d/%.2f/%.2f"),*Area,Night,I,Pieces[I].Road.X,Pieces[I].Road.Y);
   St.Dusk[I].Show(M->Web.Get(),Key,Centre,Pieces[I].Yaw,0,St.Floor,true);
   Laid+=St.Dusk[I].Shown();
  }
  St.DuskLeft=bNear?Left:0;
  // (CastGround offers only I < DuskLeft: a fading piece is not offered)
  if(Laid>0&&St.DuskLaidNight!=Night)
  {
   St.DuskLaidNight=Night;
   const FString How=bWalked?FString::Printf(TEXT("round where %s stood on night %d (road %.1f %.1f)"),C.bWalkedTruck?TEXT("the truck"):TEXT("the player"),C.WalkedNight,C.WalkedAt.X,C.WalkedAt.Y)
    :FString(TEXT("in a line up to the rock (never there before)"));
   UE_LOG(LogS47CowTracks,Display,TEXT("S47: cow tracks: claw trail at Saucer Rock (night %d, until %s): %d prints in %d pieces, %s"),Night,*HourWords(End),Laid,Left,*How);
  }
 }
}

void S47CowTracks::Update(US47Main* M)
{
 using namespace S47CowTracksLocal;
 TUniquePtr<FState>& Ptr=State();
 if(Ptr&&Ptr->Main.Get()!=M){Hide();Ptr.Reset();}
 if(!Enabled()||!Live(M)){Hide();return;}
 if(!Ptr)
 {
  Ptr=MakeUnique<FState>();Ptr->Main=M;
  const TWeakObjectPtr<US47Main> Weak=M;
  Ptr->Floor=[Weak](double X,double Z)->double
  {
   const US47Main* Mm=Weak.Get();const AS47Walker* W=Mm?Mm->Player.Get():nullptr;
   if(!W)return NAN;
   if(W->LandFloor){const double Y=W->LandFloor(X,Z);if(FMath::IsFinite(Y))return Y;}
   return W->Floor?W->Floor(X,Z):W->FloorY;
  };
 }
 FState& St=*Ptr;
 if(St.DuskGoneAt.Num()>0)FadeDusk(St); // N-59 (review): every frame, the wind's fade
 // four times a second: the cards stay laid between (nothing made each frame)
 St.Next-=FApp::GetDeltaTime();
 if(St.Next>0)return;
 St.Next=.25;
 TArray<FTrail> Trails;Here(M,Trails);
 const FString Area=M->Web->Area();
 double Px=0,Pz=0;
 const bool bMe=S47OpenLand::RoadOf(Area,M->Player->Pos.X,M->Player->Pos.Z,Px,Pz);
 const int32 Night=FS47FreeformSession::NightOf(M->Freeform->Clock());
 for(int32 I=0;I<N;++I)
 {
  FOne& One=St.One[I];
  const FTrail* T=Trails.FindByPredicate([I](const FTrail& X){return int32(X.Where)==I;});
  if(!T||!bMe||FVector2D::Distance(T->Road,FVector2D(Px,Pz))>DrawM){One.Cards.Hide();One.bHere=false;continue;}
  FVector Centre=S47OpenLand::FromRoad(Area,T->Road.X,T->Road.Y);
  const double Fl=St.Floor(Centre.X,Centre.Z);
  Centre.Y=FMath::IsFinite(Fl)?Fl:M->Player->FloorY;
  const bool bNew=One.KeyNight!=Night||!One.KeyRoad.Equals(T->Road,.01)||!One.KeyCentre.Equals(Centre,.01);
  if(bNew)
  {
   One.KeyNight=Night;One.KeyRoad=T->Road;One.KeyCentre=Centre;
   One.Key=FString::Printf(TEXT("cow/%s/%s/%d/%.2f/%.2f"),*Area,IdOf(T->Where),Night,T->Road.X,T->Road.Y);
  }
  One.T=*T;
  One.Cards.Show(M->Web.Get(),One.Key,Centre,T->Yaw,T->Seed,St.Floor,true,T->bBack);
  One.bHere=One.Cards.Shown()>0;
  if(bNew)UE_LOG(LogS47CowTracks,Display,TEXT("S47: cow tracks: the %s trail laid at road %.1f %.1f, night %d, %d prints (%s)"),IdOf(T->Where),T->Road.X,T->Road.Y,Night,One.Cards.Shown(),
   One.Cards.PhotoShown()?TEXT("Codex' photographed sheet"):TEXT("the drawn map"));
  One.Front=Centre; // (the layout's first print is at its origin)
 }
 StepDusk(M,St,Area,Night); // N-59 DUSK-TRAIL-20261205
}

void S47CowTracks::CastGround(US47Main* M,TArray<S47Cast::FGround>& Out)
{
 using namespace S47CowTracksLocal;
 const TUniquePtr<FState>& Ptr=State();
 if(!Ptr||Ptr->Main.Get()!=M||!Enabled()||!Live(M))return;
 const FVector Me(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 for(const FOne& One:Ptr->One)
 {
  if(!One.bHere||FVector2D::Distance(FVector2D(One.Front.X,One.Front.Z),FVector2D(Me.X,Me.Z))>OfferM)continue;
  const int32 Night=FS47FreeformSession::NightOf(M->Freeform->Clock());
  S47Cast::FGround G;
  G.Ref=Ref(One.T.Where,Night);G.Kind=TEXT("cattle");G.Place=PlaceOf(One.T.Where);
  G.Who=S47Dossier::EKind::None; // ordinary livestock: never filed with any of them (S47PlasterCast: the control)
  G.Shape=S47Cast::EShape::Hoof;G.At=One.Front;G.Night=Night;G.Until=-1;
  G.bHard=S47HoofPrints::OnHard(One.T.Road.X,One.T.Road.Y);
  Out.Add(G);
 }
 // N-59 DUSK-TRAIL-20261205: the nearest piece of the claw trail at the rock still lying, its clearest print (ClawTrail's first)
 if(DuskTrailOn()&&Ptr->DuskLeft>0)
 {
  static const FVector2D First0=S47HoofPrints::ClawTrail()[0].At;
  int32 Best=-1;double BestD=OfferM;FVector2D BestAt;
  for(int32 I=0;I<Ptr->DuskLeft&&I<Ptr->DuskAt.Num()&&I<Ptr->DuskCentre.Num()&&I<Ptr->Dusk.Num();++I)
  {
   if(Ptr->Dusk[I].Shown()<=0)continue;
   const FVector2D At2=FVector2D(Ptr->DuskCentre[I].X,Ptr->DuskCentre[I].Z)+Turned(Ptr->DuskAt[I].Yaw,First0);
   const double D=FVector2D::Distance(At2,FVector2D(Me.X,Me.Z));
   if(D<=BestD){Best=I;BestD=D;BestAt=At2;}
  }
  if(Best>=0)
  {
   double Y=Ptr->DuskCentre[Best].Y;
   if(Ptr->Floor){const double L=Ptr->Floor(BestAt.X,BestAt.Y);if(FMath::IsFinite(L))Y=L;}
   const int32 Night=Ptr->DuskNightNow;
   const FS47EventPlace* P=M->Freeform->EventPlaces?M->Freeform->EventPlaces->Find(RockId):nullptr;
   S47Cast::FGround G;
   G.Ref=DuskRef(Night);G.Kind=TEXT("dusk_claws");G.Place=P?P->Title:FString(TEXT("the flat-top rock west of town"));
   G.TagKey=G.Ref;G.Who=S47Dossier::EKind::Low; // (as the arroyo's claw trail: the same prints, the low one's)
   G.Shape=S47Cast::EShape::Claw;G.At=FVector(BestAt.X,Y,BestAt.Y);G.Night=FMath::Max(1,Night);G.Until=Ptr->DuskEndClock;G.bHard=false;
   Out.Add(G);
  }
 }
}

void S47CowTracks::Hide()
{
 if(TUniquePtr<S47CowTracksLocal::FState>& Ptr=S47CowTracksLocal::State()){for(S47CowTracksLocal::FOne& One:Ptr->One){One.Cards.Hide();One.bHere=false;}S47CowTracksLocal::HideDusk(*Ptr);}
}

// ---------- N-59 DUSK-TRAIL-20261205 ----------
bool S47CowTracks::DuskTrailOn(){return Enabled()&&S47CowTracksLocal::CvDuskTrail.GetValueOnGameThread()!=0;}
double S47CowTracks::DuskTrailEnd(int32 BigNight,double BigHour)
{
 return BigNight==DuskNight&&FMath::IsFinite(BigHour)&&BigHour>DuskFrom?BigHour:DuskFallbackEnd;
}
bool S47CowTracks::DuskTrailUp(int32 Night,double Hour,int32 BigNight,double BigHour,bool bBigCame)
{
 return Night==DuskNight&&!bBigCame&&Hour>=DuskFrom&&Hour<DuskTrailEnd(BigNight,BigHour);
}
int32 S47CowTracks::PiecesLeft(int32 Pieces,double Hour,double End)
{
 if(Pieces<=0||Hour>=End)return 0;
 const double From=End-WindHours;
 if(Hour<From)return Pieces;
 // one piece a step of the wind's time, the last one taken at the hour itself
 return FMath::Clamp(int32(FMath::CeilToDouble(Pieces*(End-Hour)/WindHours)),1,Pieces);
}
bool S47CowTracks::NearerNote(const FVector2D& Rock,const FVector2D& Me,int32 WalkedNight,const FVector2D& WalkedAt)
{
 return WalkedNight<=0||FVector2D::Distance(Me,Rock)<FVector2D::Distance(WalkedAt,Rock)-.5;
}
bool S47CowTracks::MayNote(int32 Night,double Hour){return Night<DuskNight||(Night==DuskNight&&Hour<DuskFrom);}
TArray<S47CowTracks::FPiece> S47CowTracks::DuskPieces(const FVector2D& Rock,bool bWalked,const FVector2D& At,bool bTruck)
{
 // the layout walks toward its -z (ClawTrail's strides): its yaw turns +z onto where it came from
 TArray<FPiece> Out;
 const auto YawFrom=[](const FVector2D& Back){return FMath::Atan2(Back.X,Back.Y);};
 if(bWalked)
 {
  // round the spot, going round it the sun's way; the first piece on the side toward the rock
  const double R=bTruck?RingTruckM:RingFootM;
  // (review) a spot farther off is drawn in toward the rock, so the ring is there to be seen on arriving
  const FVector2D Centre=FVector2D::Distance(At,Rock)>RingCapM?Rock+(At-Rock).GetSafeNormal()*RingCapM:At;
  const FVector2D ToRock=(Rock-Centre).GetSafeNormal();
  const double A0=ToRock.IsNearlyZero()?0.:FMath::Atan2(ToRock.Y,ToRock.X);
  for(int32 I=0;I<RingPieces;++I)
  {
   const double A=A0+2*UE_DOUBLE_PI*I/RingPieces;
   const FVector2D Radial(FMath::Cos(A),FMath::Sin(A)),Ahead(-FMath::Sin(A),FMath::Cos(A));
   Out.Add({Centre+Radial*R,YawFrom(-Ahead)});
  }
  return Out;
 }
 // never there: one line up from the southwest, its front short of the rock
 const FVector2D Off=Compass(LineAz);
 for(int32 I=0;I<LinePieces;++I)Out.Add({Rock+Off*(LineShortM+LineStepM*I),YawFrom(Off)});
 return Out;
}
S47FxPass::FSmoke S47CowTracks::WindDust(const FVector2D& Away,S47FxPass::ETier T)
{
 // low and quick: sand lifted off the ground and blown on the way the gust goes (BigDust's colour, close to the ground)
 S47FxPass::FSmoke S;
 const FVector2D A=Away.IsNearlyZero()?FVector2D(1,0):Away.GetSafeNormal();
 S.Rate=float(T==S47FxPass::ETier::Low?14:T==S47FxPass::ETier::Medium?24:40);
 S.Velocity=S47Three::DirToUE(FVector(A.X,0,A.Y))*260.+FVector(0,0,25);S.Rise=18;S.Spread=180;S.Size=55;S.Grow=320;S.Life=2.4f;
 S.Color=FLinearColor(.52f,.45f,.37f,.24f);
 return S;
}
FString S47CowTracks::DuskRef(int32 Night){return FString::Printf(TEXT("dusk_claws_d%d"),Night);}

int32 S47CowTracks::Shown()
{
 int32 Sum=0;
 if(const TUniquePtr<S47CowTracksLocal::FState>& Ptr=S47CowTracksLocal::State())for(const S47CowTracksLocal::FOne& One:Ptr->One)Sum+=One.Cards.Shown();
 return Sum;
}

bool S47CowTracks::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s cow tracks: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // the compass as the herd's azimuth has it (FS47Herd: (sin, 0, -cos)), and the layout's turn as S47Three::Euler(0, Yaw, 0)
 {
  const bool bNorth=Compass(0).Equals(FVector2D(0,-1),1e-9)&&Compass(90).Equals(FVector2D(1,0),1e-9)&&Compass(180).Equals(FVector2D(0,1),1e-9);
  bool bTurn=true;
  for(const double Y:{-2.,-.5,0.,.7,2.9})
  {
   const FVector Q=FQuat(FVector(0,1,0),Y).RotateVector(FVector(.3,0,1.7));
   bTurn&=Turned(Y,FVector2D(.3,1.7)).Equals(FVector2D(Q.X,Q.Z),1e-9);
  }
  Check(bNorth&&bTurn,TEXT("north is -z and east +x; the trail turned as the cards are"));
 }
 // the waters: in from the bearing, the front ten feet short of the trough's end, nothing near the tank's rim, the line back off the way
 // they came; every print in its place for any seed and night
 {
  const FVector2D Water(240,1740),Tank(-190,1010);
  bool bShort=true,bRim=true,bAway=true,bSame=true,bFresh=false;
  for(int32 Night=1;Night<=30;++Night)
  {
   const FTrail T=WaterTrail(EWhere::Trough,Water,77,Night),K=WaterTrail(EWhere::Tank,Tank,77,Night);
   bShort&=FMath::IsNearlyEqual(FVector2D::Distance(T.Road,Water),TroughHalfM+TroughShortM,1e-6)&&T.bBack&&K.bBack;
   for(const FTrail* X:{&T,&K})
   {
    const bool bTank=X==&K;const FVector2D W=bTank?Tank:Water;
    const TArray<S47HoofPrints::FHoof> P=S47HoofPrints::HoofTrail(X->Seed,true);
    double Least=1e9;for(const S47HoofPrints::FHoof& H:P)Least=FMath::Min(Least,FVector2D::Distance(X->Road+Turned(X->Yaw,H.At),W));
    if(bTank)bRim&=Least>TankRadiusM+TankShortM-1.;else bShort&=Least>TroughHalfM+TroughShortM-.5;
    // the line in comes from the bearing: its back end farther from the water than its front
    bAway&=FVector2D::Distance(X->Road+Turned(X->Yaw,FVector2D(0,3.5)),W)>FVector2D::Distance(X->Road,W)+3.;
   }
   bSame&=WaterTrail(EWhere::Trough,Water,77,Night).Seed==T.Seed;
   bFresh|=Night>1&&T.Seed!=WaterTrail(EWhere::Trough,Water,77,Night-1).Seed;
  }
  const FVector2D NW=Compass(TroughAz);
  Check(bShort&&bRim&&bAway&&bSame&&bFresh&&NW.X<0&&NW.Y<0,TEXT("at the trough the prints stop about ten feet short and go back to the northwest; at the tank none near the rim; fresh each night, the same for a seed"));
 }
 // the pen: the front toward the yard, the line back toward the herd, never in the yard's buildings
 {
  const FVector2D Mid(55,240);
  const FTrail P=PenTrail(Mid,5,3);
  const FVector2D Back=P.Road+Turned(P.Yaw,FVector2D(0,3.5));
  Check(P.Road.Equals(Mid+FVector2D(PenOffX,PenOffZ))&&!P.bBack&&FVector2D::Distance(Back,Mid)<FVector2D::Distance(P.Road,Mid)-3.&&S47FarmWorld::InRoadAccess(P.Road.X,P.Road.Y)&&!S47HoofPrints::OnHard(P.Road.X,P.Road.Y),
   TEXT("by the herd: a cow's line out of it toward the farm yard, on the farm's ground, not hard"));
 }
 // their own ground for the plaster, once a night each, and words fit for the file
 {
  TSet<FString> Refs;for(int32 W=0;W<int32(EWhere::Count);++W)for(int32 Night=3;Night<=4;++Night)Refs.Add(Ref(EWhere(W),Night));
  const FString Bad=S47Dossier::LintWords({PlaceOf(EWhere::Pen),PlaceOf(EWhere::Trough),PlaceOf(EWhere::Tank)});
  Check(Refs.Num()==6&&Ref(EWhere::Trough,4)==TEXT("cow_trail_trough_d4")&&PlaceOf(EWhere::Trough)==TEXT("the salt lick and trough")&&PlaceOf(EWhere::Tank)==TEXT("the water tank on the old grade")&&Bad.IsEmpty(),
   TEXT("each trail its own ground once a night, under the place's own title")+(Bad.IsEmpty()?FString():TEXT(": ")+Bad));
 }
 // without a game nothing is drawn or offered
 {
  TArray<FTrail> None;Here(nullptr,None);TArray<S47Cast::FGround> G;CastGround(nullptr,G);
  Check(None.IsEmpty()&&G.IsEmpty(),TEXT("without a Freeform game none are drawn, none offered"));
 }
 // N-59 DUSK-TRAIL-20261205, in named parts
 // (a) the window: night 13 from 19:00 to the big night's hour, never another night, never once the big night came
 {
  const double Big=26.4;
  bool bIn=DuskTrailUp(13,19,13,Big)&&DuskTrailUp(13,22.5,13,Big)&&DuskTrailUp(13,Big-.01,13,Big);
  bool bOut=!DuskTrailUp(13,18.99,13,Big)&&!DuskTrailUp(13,Big,13,Big)&&!DuskTrailUp(13,27,13,Big)&&!DuskTrailUp(13,22,13,Big,true);
  for(int32 Night=1;Night<=30;++Night)if(Night!=DuskNight)for(const double H:{9.,19.,20.5,23.,25.,27.})bOut&=!DuskTrailUp(Night,H,13,Big)&&!DuskTrailUp(Night,H,Night,Big);
  // the big night elsewhere (s47.story.BigNightFixed 0): to 02:00
  bIn&=DuskTrailUp(13,25.9,12,Big)&&FMath::IsNearlyEqual(DuskTrailEnd(14,Big),DuskFallbackEnd)&&!DuskTrailUp(13,DuskFallbackEnd,14,Big);
  Check(bIn&&bOut,TEXT("dusk trail (a): night 13 from 19:00 to the big night's hour (02:00 when it is not that night), never another night, gone once it came"));
 }
 // (b) the wind: all pieces until it starts, fewer as the hour nears, none at it; the route is noted only before the window opens
 {
  const double End=26.4;
  bool bWind=PiecesLeft(RingPieces,20,End)==RingPieces&&PiecesLeft(RingPieces,End-WindHours-.001,End)==RingPieces&&PiecesLeft(RingPieces,End,End)==0&&PiecesLeft(RingPieces,End-.001,End)==1;
  int32 Was=RingPieces;for(double H=End-WindHours;H<End;H+=.01){const int32 L=PiecesLeft(RingPieces,H,End);bWind&=L<=Was&&L>=1;Was=L;}
  const bool bNote=MayNote(9,23)&&MayNote(12,31)&&MayNote(13,10)&&MayNote(13,18.99)&&!MayNote(13,19)&&!MayNote(13,25)&&!MayNote(14,12);
  Check(bWind&&bNote,TEXT("dusk trail (b): the wind takes the pieces one by one before the hour, none left at it; a visit is noted only before night 13's dusk"));
 }
 // (c) the pieces: round where the player stood (wider round the truck), going round it, the first toward the rock; never there: a line up to it
 {
  const FVector2D Rock(-760,2240),At(-748,2251);
  bool bRing=true;
  for(const bool bTruck:{false,true})
  {
   const TArray<FPiece> P=DuskPieces(Rock,true,At,bTruck);const double R=bTruck?RingTruckM:RingFootM;
   bRing&=P.Num()==RingPieces;
   for(const FPiece& X:P)
   {
    const FVector2D Radial=(X.Road-At).GetSafeNormal(),Walk=-Turned(X.Yaw,FVector2D(0,1));
    bRing&=FMath::IsNearlyEqual(FVector2D::Distance(X.Road,At),R,1e-6)&&FMath::Abs(FVector2D::DotProduct(Radial,Walk))<1e-6;
   }
   bRing&=P.Num()>0&&FVector2D::Distance(P[0].Road,Rock)<FVector2D::Distance(At,Rock);
  }
  const TArray<FPiece> L=DuskPieces(Rock,false,At,false);
  bool bLine=L.Num()==LinePieces&&FMath::IsNearlyEqual(FVector2D::Distance(L[0].Road,Rock),LineShortM,1e-6);
  for(const FPiece& X:L)bLine&=FVector2D::Distance(X.Road+Turned(X.Yaw,FVector2D(0,-1)),Rock)<FVector2D::Distance(X.Road,Rock); // walking toward the rock
  Check(bRing&&bLine,TEXT("dusk trail (c): the prints go round where the player stood (wider round the truck's spot), the first toward the rock; never there, a line up to it"));
 }
 // (d) a cast poured and set before the hour holds after it; one still setting when the wind comes is spoilt; the route survives Continue
 {
  const double EndClock=12*86400.+26.4*3600.;
  S47Cast::FGround G;G.Ref=DuskRef(13);G.Kind=TEXT("dusk_claws");G.Place=TEXT("the flat-top rock west of town");G.TagKey=G.Ref;G.Who=S47Dossier::EKind::Low;
  G.Shape=S47Cast::EShape::Claw;G.At=FVector(1,0,1);G.Night=13;G.Until=EndClock;
  FS47PlasterCasts Early,Late;
  const int32 A=Early.Pour(G,FString(),TEXT("road"),-750,2250,EndClock-3600);
  const bool bLift=A>0&&Early.Lift(A,EndClock-3600+S47Cast::CureSeconds+1);
  bool bHolds=bLift;if(FS47PlasterCasts::FCast* C=Early.Find(A)){bHolds&=!Early.Spoil(*C,EndClock+60,-1)&&C->Stage==S47Cast::EStage::Carried;}else bHolds=false;
  const int32 B=Late.Pour(G,FString(),TEXT("road"),-750,2250,EndClock-600);
  bool bWet=B>0;if(FS47PlasterCasts::FCast* C=Late.Find(B)){bWet&=Late.Spoil(*C,EndClock+1,-1)&&C->Stage==S47Cast::EStage::Spoilt;}else bWet=false;
  FS47PlasterCasts W;W.WalkedAt=FVector2D(-748.5,2251.25);W.WalkedNight=9;W.bWalkedTruck=true;
  FS47PlasterCasts Back;Back.Load(S47J::Read(S47J::Write(W.Save())));
  FS47PlasterCasts None;const bool bOld=!None.Save().IsValid();Back.Load(nullptr);const bool bCleared=Back.WalkedNight==0;
  FS47PlasterCasts Back2;Back2.Load(S47J::Read(S47J::Write(W.Save())));
  const bool bTrip=Back2.WalkedNight==9&&Back2.bWalkedTruck&&Back2.WalkedAt.Equals(W.WalkedAt,1e-6);
  const FString Bad=S47Dossier::LintWords({G.Place});
  Check(bHolds&&bWet&&bTrip&&bOld&&bCleared&&Bad.IsEmpty()&&!G.Place.Contains(TEXT("saucer")),TEXT("dusk trail (d): a cast set before the hour holds after it, one still setting is spoilt by the wind; the player's spot near the rock is saved and loaded; no banned word")+(Bad.IsEmpty()?FString():TEXT(": ")+Bad));
 }
 // (e) with s47.cast.CowTracks 0 nothing of it (the switch is the cow tracks' too); without a game nothing offered
 {
  IConsoleVariable* Cv=S47CowTracksLocal::CvCowTracks.AsVariable();
  const int32 Was=S47CowTracksLocal::CvCowTracks.GetValueOnGameThread();
  Cv->Set(0,ECVF_SetByCode);
  const bool bTook=S47CowTracksLocal::CvCowTracks.GetValueOnGameThread()==0;
  const bool bOff=!DuskTrailOn();
  Cv->Set(Was,ECVF_SetByCode);
  TArray<S47Cast::FGround> G;CastGround(nullptr,G);
  if(!bTook)
  {
   // (review) a setter of higher priority holds the switch: the off check cannot be made here, so it is skipped, not failed
   UE_LOG(LogS47CowTracks,Display,TEXT("S47: cow tracks: dusk trail (e) skipped: s47.cast.CowTracks is held at %d by a higher-priority setter"),Was);
   Check(G.IsEmpty(),TEXT("dusk trail (e): without a game nothing offered (the s47.cast.CowTracks 0 check skipped: held by a higher-priority setter)"));
  }
  else Check(bOff&&G.IsEmpty(),TEXT("dusk trail (e): with s47.cast.CowTracks 0 none of it; without a game nothing offered"));
 }
 // (f) review: the nearest visit kept, the ring drawn in within RingCapM of the rock; the gust swells and dies; the sand blows away low
 {
  const FVector2D Rock(-760,2240);
  const bool bNearest=NearerNote(Rock,FVector2D(-740,2240),0,FVector2D::ZeroVector)&&NearerNote(Rock,FVector2D(-750,2240),9,FVector2D(-740,2240))
   &&!NearerNote(Rock,FVector2D(-700,2240),12,FVector2D(-740,2240))&&!NearerNote(Rock,FVector2D(-740.2,2240),12,FVector2D(-740,2240));
  bool bCap=true;
  for(const bool bTruck:{false,true})
  {
   const FVector2D Far(-760+60,2240),Mid=Rock+FVector2D(RingCapM,0);
   const TArray<FPiece> P=DuskPieces(Rock,true,Far,bTruck);
   for(const FPiece& X:P)bCap&=FMath::IsNearlyEqual(FVector2D::Distance(X.Road,Mid),bTruck?RingTruckM:RingFootM,1e-6);
  }
  const bool bGust=S47Wind::GustEnvelope(-.1,GustS)==0&&S47Wind::GustEnvelope(GustS,GustS)==0&&S47Wind::GustEnvelope(GustS*.5,GustS)>.99&&S47Wind::GustEnvelope(.5,GustS)>0&&S47Wind::GustEnvelope(1,0)==0;
  const S47FxPass::FSmoke D=WindDust(FVector2D(0,1),S47FxPass::ETier::Low),E=WindDust(FVector2D(1,0),S47FxPass::ETier::High);
  const bool bDust=D.Rate>0&&E.Rate>D.Rate&&D.Velocity.Y>200&&FMath::Abs(D.Velocity.X)<1e-6&&E.Velocity.X>200&&D.Velocity.Z<D.Velocity.Y*.2&&D.Life<4;
  Check(bNearest&&bCap&&bGust&&bDust,TEXT("dusk trail (f): the visit nearest the rock kept, the ring drawn in within 25 m of it; the wind's gust swells and dies in 5 s, its sand blown off low"));
 }
 return OK;
}
