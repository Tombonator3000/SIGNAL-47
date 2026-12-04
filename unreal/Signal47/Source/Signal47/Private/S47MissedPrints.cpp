#include "S47MissedPrints.h"
#include "S47AnchorActs.h"
#include "S47CowTracks.h"
#include "S47Dossier.h"
#include "S47FarmSite.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47PlasterCast.h"
#include "S47Three.h"
#include "S47TownAnchors.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

// MISSED-PRINTS-20261205 (S47MissedPrints.h)

DEFINE_LOG_CATEGORY_STATIC(LogS47MissedPrints,Log,All);

namespace S47MissedPrintsLocal
{
 TAutoConsoleVariable<int32> CvMissedPrints(TEXT("s47.anchor.MissedPrints"),1,TEXT("MISSED-PRINTS-20261205 (N-46): 1 a body of an anchor's act that ends missed (road:cairn_rise, road:wagon23's headlights, the town's doorway figure, farm:lamp_edge) leaves a line of 6-10 bare long prints from where it stood toward where the player stood, drawn near it until the morning after, castable, saved; 0 none of it, as before."));
 const TCHAR* const FarmId=TEXT("farm:lamp_edge");
 const TCHAR* const DevId=TEXT("dev:missed");
 struct FFollow{int32 Night=0;FVector2D Stage=FVector2D::ZeroVector,Seat=FVector2D::ZeroVector;bool bStage=false,bSeat=false;};
 struct FOne
 {
  TUniquePtr<FS47HoofPrintCards> Cards=MakeUnique<FS47HoofPrintCards>(S47HoofPrints::ELook::Bare);
  FString Id;int32 Night=0;   // the trail laid in this slot now
  TArray<FVector> At;         // where its prints lie (scene), for the plaster
  FString Said;               // its "laid" line said for this
 };
 struct FState
 {
  TWeakObjectPtr<US47Main> Main;
  TArray<S47MissedPrints::FTrail> Trails; // saved
  TMap<FString,FFollow> Follow;           // by id, while its act is up (this session)
  TSet<FString> Done;                     // "id|night" read from the gaze's list
  FOne One[S47MissedPrints::MaxTrails];
  double Next=0;
  double Since=-1; // FPlatformTime at ResetSession: gaze lines ended before it (an earlier run of this night) are not read
 };
 FState& State(){static FState S;return S;}
 FS47FreeformSession* Session(US47Main* M){return M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;}
 // the scenes whose ground is the road's (as S47CowTracks)
 bool RoadScene(const FString& Area){return Area==TEXT("saro")||Area==TEXT("motel")||Area==TEXT("road")||Area==TEXT("diner");}
 void HideCards(FState& St){for(FOne& O:St.One){O.Cards->Hide();O.At.Reset();O.Id.Empty();}}
 double SegDist(const FVector2D& P,const FVector2D& A,const FVector2D& B)
 {
  const FVector2D Ab=B-A;const double L2=Ab.SizeSquared();
  const double T=L2>1e-9?FMath::Clamp(FVector2D::DotProduct(P-A,Ab)/L2,0.,1.):0.;
  return FVector2D::Distance(P,A+Ab*T);
 }
 bool DoorFigureId(const FString& Id)
 {
  const S47TownAnchors::FDef* D=S47TownAnchors::Find(Id);
  return D&&D->Act==S47TownAnchors::EAct::DoorFigure;
 }
 bool ActFigureId(const FString& Id)
 {
  for(const S47AnchorActs::FDef& D:S47AnchorActs::All())if(Id==D.Id&&D.bFigure&&(D.Act==S47AnchorActs::EAct::RiseFigure||D.Act==S47AnchorActs::EAct::WagonLights))return true;
  return false;
 }
 FString MainLine(const S47MissedPrints::FTrail& T,int32 N)
 {
  return FString::Printf(TEXT("S47: missed prints: %s, %d prints toward where the player stood (night %d, road %.1f %.1f to %.1f %.1f, %.0f m)"),*T.Id,N,T.Night,T.Stage.X,T.Stage.Y,T.Seat.X,T.Seat.Y,FVector2D::Distance(T.Stage,T.Seat));
 }
 TFunction<double(double,double)> FloorOf(US47Main* M)
 {
  // what the player would stand on there; NaN where nothing is found (no print there)
  const TWeakObjectPtr<US47Main> Weak=M;
  return [Weak](double X,double Z)->double
  {
   const US47Main* Mm=Weak.Get();const AS47Walker* W=Mm?Mm->Player.Get():nullptr;
   if(!W)return NAN;
   // the land, or a floor laid over it (the church's nave, a slab): the higher of the two where both are found
   const double L=W->LandFloor?W->LandFloor(X,Z):NAN,A=W->Floor?W->Floor(X,Z):NAN;
   if(FMath::IsFinite(L)&&FMath::IsFinite(A))return FMath::Max(L,A);
   return FMath::IsFinite(L)?L:A;
  };
 }

 // While an act with a body is shown: where it stands and where the player is, road-local.
 void Follow(US47Main* M,FS47FreeformSession* F,FState& St,int32 Night)
 {
  const FString Area=M->Web->Area();
  double Px=0,Pz=0;
  if(!S47OpenLand::RoadOf(Area,M->Player->Pos.X,M->Player->Pos.Z,Px,Pz))return;
  const auto Note=[&](const FString& Id,const FVector& At)
  {
   double Sx=0,Sz=0;
   if(!S47OpenLand::RoadOf(Area,At.X,At.Z,Sx,Sz))return;
   FFollow& W=St.Follow.FindOrAdd(Id);
   if(W.Night!=Night){W=FFollow();W.Night=Night;}
   W.Stage=FVector2D(Sx,Sz);W.bStage=true;W.Seat=FVector2D(Px,Pz);W.bSeat=true;
  };
  {
   S47AnchorActs::EAct A=S47AnchorActs::EAct::Num;FVector At;
   // the row itself (road:wagon23's craft shares the id with its headlights' figure: only the body is followed)
   if(S47AnchorActs::ShownAct(A,At)){const S47AnchorActs::FDef& D=S47AnchorActs::Def(A);if(D.bFigure&&(A==S47AnchorActs::EAct::RiseFigure||A==S47AnchorActs::EAct::WagonLights))Note(D.Id,At);}
  }
  {
   const TCHAR* Id=S47TownAnchors::HoldingNow();FVector At;
   if(Id&&DoorFigureId(Id)&&S47TownAnchors::ShownAt(At))Note(Id,At);
  }
  if(const S47Gaze::FWatcher* W=S47Gaze::Find(FarmId))
   if(W->bActive&&F->FarmSite.IsValid()&&F->FarmSite->VisitBodyEye().IsSet())Note(FarmId,F->FarmSite->BodyFeetNow());
 }

 // The gaze's list: a missed body of one of the four, settled, gives its trail.
 void Ingest(FS47FreeformSession* F,FState& St,int32 Night)
 {
  const double Now=FPlatformTime::Seconds();
  for(const S47Gaze::FRecord& R:S47Gaze::Records())
  {
   if((R.Night!=Night&&R.Night!=Night-1)||!S47MissedPrints::Tracked(R.Id))continue;
   const FString Key=FString::Printf(TEXT("%s|%d"),*R.Id,R.Night);
   if(St.Done.Contains(Key))continue;
   if(R.EndedAt<0||R.EndedAt<St.Since)continue; // (before this session's start: a reload earlier the same night replays its act)
   if(Now-R.EndedAt<S47MissedPrints::SettleS)continue; // (a photograph just after may still make it seen)
   St.Done.Add(Key);
   if(!S47MissedPrints::Leaves(R.Id,R.Kind,R.Verdict))
   {
    UE_LOG(LogS47MissedPrints,Display,TEXT("S47: missed prints: %s night %d was %s (%s): no prints"),*R.Id,R.Night,S47Gaze::VerdictName(R.Verdict),*R.Kind);
    continue;
   }
   const FFollow* W=St.Follow.Find(R.Id);
   if(!W||W->Night!=R.Night||!W->bStage||!W->bSeat)
   {
    UE_LOG(LogS47MissedPrints,Display,TEXT("S47: missed prints: %s night %d missed, but where it stood was not followed this session: no prints"),*R.Id,R.Night);
    continue;
   }
   S47MissedPrints::FTrail T;T.Id=R.Id;T.Night=R.Night;T.Stage=W->Stage;T.Seat=W->Seat;T.Seed=S47MissedPrints::SeedOf(R.Id,R.Night,F->Seed());
   FVector2D Front;double Yaw=0;
   const int32 N=S47MissedPrints::Layout(T,Front,Yaw).Num();
   if(N<2){UE_LOG(LogS47MissedPrints,Display,TEXT("S47: missed prints: %s night %d missed, but it stood %.1f m from the player: no room for prints"),*R.Id,R.Night,FVector2D::Distance(T.Stage,T.Seat));continue;}
   if(S47MissedPrints::AddTo(St.Trails,T))UE_LOG(LogS47MissedPrints,Display,TEXT("%s"),*MainLine(T,N));
  }
 }

 // Four times a second: the trails near the player laid, the rest hidden.
 void Lay(US47Main* M,FState& St)
 {
  const FString Area=M->Web->Area();
  double Px=0,Pz=0;
  const bool bMe=RoadScene(Area)&&S47OpenLand::RoadOf(Area,M->Player->Pos.X,M->Player->Pos.Z,Px,Pz);
  const TFunction<double(double,double)> Floor=FloorOf(M);
  for(int32 I=0;I<S47MissedPrints::MaxTrails;++I)
  {
   FOne& One=St.One[I];
   if(!bMe||I>=St.Trails.Num()){One.Cards->Hide();One.At.Reset();One.Id.Empty();continue;}
   const S47MissedPrints::FTrail& T=St.Trails[I];
   FVector2D Front;double Yaw=0;
   const TArray<S47HoofPrints::FHoof> All=S47MissedPrints::Layout(T,Front,Yaw);
   if(SegDist(FVector2D(Px,Pz),T.Stage,Front)>S47MissedPrints::DrawM){One.Cards->Hide();One.At.Reset();One.Id.Empty();continue;}
   // none on the highway, its shoulders or SARO's own ground
   TArray<S47HoofPrints::FHoof> Kept;
   for(const S47HoofPrints::FHoof& H:All){const FVector2D R=S47MissedPrints::RoadOfPrint(Front,Yaw,H.At);if(!S47HoofPrints::OnHard(R.X,R.Y))Kept.Add(H);}
   FVector Centre=S47OpenLand::FromRoad(Area,Front.X,Front.Y);
   const double Fl=Floor(Centre.X,Centre.Z);
   Centre.Y=FMath::IsFinite(Fl)?Fl:M->Player->FloorY;
   // where they lie, as Show lays them: a print with no ground found is skipped there, so the count of grounded ones is in the key
   // (laid again as the ground comes in, never frozen on a first look without it)
   const FQuat Turn=S47Three::Euler(0,Yaw,0);
   TArray<FVector> Grounded;
   for(const S47HoofPrints::FHoof& H:Kept)
   {
    FVector At=Centre+Turn.RotateVector(FVector(H.At.X,0,H.At.Y));
    const double Fa=Floor(At.X,At.Z);
    if(!FMath::IsFinite(Fa))continue;
    At.Y=Fa;Grounded.Add(At);
   }
   const FString Key=FString::Printf(TEXT("missed/%s/%s/%d/%.2f/%.2f/%.2f/%.2f/%d/%d"),*Area,*T.Id,T.Night,T.Stage.X,T.Stage.Y,T.Seat.X,T.Seat.Y,Kept.Num(),Grounded.Num());
   One.Cards->SetPrints(Kept);
   One.Cards->Show(M->Web.Get(),Key,Centre,Yaw,T.Seed,Floor,true);
   One.Id=T.Id;One.Night=T.Night;
   // the plaster is offered only prints drawn now (Show lays the grounded ones in order, as many as it has cards for)
   Grounded.SetNum(FMath::Min(Grounded.Num(),One.Cards->Shown()));
   One.At=MoveTemp(Grounded);
   if(One.Said!=Key&&One.Cards->Shown()>0)
   {
    One.Said=Key;
    UE_LOG(LogS47MissedPrints,Display,TEXT("S47: missed prints: %s laid, %d prints (%d of %d off hard ground and on it), night %d, %.0f m from the player"),*T.Id,One.Cards->Shown(),Kept.Num(),All.Num(),T.Night,SegDist(FVector2D(Px,Pz),T.Stage,Front));
   }
  }
 }
}

bool S47MissedPrints::On(){return S47MissedPrintsLocal::CvMissedPrints.GetValueOnGameThread()!=0;}

bool S47MissedPrints::Tracked(const FString& Id)
{
 using namespace S47MissedPrintsLocal;
 return Id==FarmId||ActFigureId(Id)||DoorFigureId(Id);
}
bool S47MissedPrints::Leaves(const FString& Id,const FString& Kind,S47Gaze::EVerdict V)
{
 return V==S47Gaze::EVerdict::Missed&&Kind==TEXT("figure")&&Tracked(Id);
}
int32 S47MissedPrints::CountFor(int32 Seed,double DistM)
{
 const int32 Want=MinPrints+int32(uint32(Seed)%uint32(MaxPrints-MinPrints+1));
 if(!FMath::IsFinite(DistM))return 0;
 const int32 Fit=int32(FMath::FloorToDouble((DistM-NearSeatM)/S47HoofPrints::BareStepM))+1;
 return Fit<2?0:FMath::Min(Want,Fit);
}
int32 S47MissedPrints::SeedOf(const FString& Id,int32 Night,int32 GameSeed)
{
 return int32((GetTypeHash(Id)*2654435761u)^(uint32(Night)*40503u)^(uint32(GameSeed)*977u))&0x7fffffff;
}
double S47MissedPrints::UntilOf(int32 Night){return FMath::Max(1,Night)*86400.+UntilHour*3600.;}
FVector2D S47MissedPrints::RoadOfPrint(const FVector2D& Front,double Yaw,const FVector2D& Local){return Front+S47CowTracks::Turned(Yaw,Local);}
TArray<S47HoofPrints::FHoof> S47MissedPrints::Layout(const FTrail& T,FVector2D& OutFront,double& OutYaw)
{
 const FVector2D Way=T.Seat-T.Stage;
 const double Dist=Way.Size();
 const FVector2D Dir=Dist>1e-3?Way/Dist:FVector2D(0,1);
 const int32 N=CountFor(T.Seed,Dist);
 // the last print at the Stage, the front one (N-1) strides on toward the Seat; the layout's +z back toward the Stage
 OutFront=T.Stage+Dir*(FMath::Max(0,N-1)*S47HoofPrints::BareStepM);
 OutYaw=FMath::Atan2(-Dir.X,-Dir.Y);
 return N>0?S47HoofPrints::BareTrail(N,T.Seed):TArray<S47HoofPrints::FHoof>();
}
bool S47MissedPrints::AddTo(TArray<FTrail>& List,const FTrail& T)
{
 if(List.ContainsByPredicate([&T](const FTrail& X){return X.Id==T.Id&&X.Night==T.Night;}))return false;
 List.Add(T);
 while(List.Num()>MaxTrails)List.RemoveAt(0);
 return true;
}
void S47MissedPrints::ExpireIn(TArray<FTrail>& List,double Clock)
{
 List.RemoveAll([Clock](const FTrail& T){return Clock>=UntilOf(T.Night);});
}
FString S47MissedPrints::PlaceOf(const FString& Id)
{
 if(Id==TEXT("road:cairn_rise"))return TEXT("the rise by the cairn");
 if(Id==TEXT("road:wagon23"))return TEXT("by the old wagon off the highway");
 if(Id==S47MissedPrintsLocal::FarmId)return TEXT("the Alderete place, past the lamp");
 if(Id==S47MissedPrintsLocal::DevId)return TEXT("the test prints");
 if(S47MissedPrintsLocal::DoorFigureId(Id))return TEXT("a doorway in Caliche");
 return TEXT("where something stood");
}
FString S47MissedPrints::Ref(const FTrail& T)
{
 FString Short=T.Id;Short.ReplaceInline(TEXT(":"),TEXT("_"));
 return FString::Printf(TEXT("missed_prints_%s_d%d"),*Short,T.Night);
}
S47J::FObj S47MissedPrints::SaveList(const TArray<FTrail>& List)
{
 if(List.IsEmpty())return S47J::FObj();
 S47J::FObj O=S47J::New();
 TArray<TSharedPtr<FJsonValue>> Arr;
 for(const FTrail& T:List)
 {
  const S47J::FObj R=S47J::New();
  S47J::Set(R,TEXT("id"),T.Id);S47J::Set(R,TEXT("night"),T.Night);S47J::Set(R,TEXT("seed"),T.Seed);
  S47J::Set(R,TEXT("sx"),T.Stage.X);S47J::Set(R,TEXT("sz"),T.Stage.Y);S47J::Set(R,TEXT("px"),T.Seat.X);S47J::Set(R,TEXT("pz"),T.Seat.Y);
  Arr.Add(MakeShared<FJsonValueObject>(R));
 }
 O->SetArrayField(TEXT("list"),Arr);
 return O;
}
TArray<S47MissedPrints::FTrail> S47MissedPrints::LoadList(const S47J::FObj& O)
{
 TArray<FTrail> Out;
 if(!O.IsValid())return Out;
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(O,TEXT("list")))
 {
  const TSharedPtr<FJsonObject>* R=nullptr;
  if(!V.IsValid()||!V->TryGetObject(R)||!R)continue;
  FTrail T;T.Id=S47J::Str(*R,TEXT("id")).Left(64);T.Night=S47J::Int(*R,TEXT("night"));T.Seed=S47J::Int(*R,TEXT("seed"));
  T.Stage=FVector2D(S47J::Num(*R,TEXT("sx")),S47J::Num(*R,TEXT("sz")));T.Seat=FVector2D(S47J::Num(*R,TEXT("px")),S47J::Num(*R,TEXT("pz")));
  if(T.Id.IsEmpty()||T.Night<=0||T.Stage.ContainsNaN()||T.Seat.ContainsNaN())continue;
  AddTo(Out,T);
 }
 return Out;
}

void S47MissedPrints::Step(US47Main* M,double Dt)
{
 using namespace S47MissedPrintsLocal;
 FState& St=State();
 if(St.Main.Get()!=M){HideCards(St);St.Main=M;}
 FS47FreeformSession* F=Session(M);
 if(!On()||!F||!M->Web||!M->Web->IsLoaded()||!M->Player){HideCards(St);return;}
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 Follow(M,F,St,Night);
 Ingest(F,St,Night);
 ExpireIn(St.Trails,Clock);
 St.Next-=Dt;
 if(St.Next>0)return;
 St.Next=.25;
 Lay(M,St);
}

void S47MissedPrints::CastGround(US47Main* M,TArray<S47Cast::FGround>& Out)
{
 using namespace S47MissedPrintsLocal;
 FState& St=State();
 if(!On()||!M||St.Main.Get()!=M||!M->Player||!Session(M))return;
 const FVector Me(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 for(int32 I=0;I<MaxTrails&&I<St.Trails.Num();++I)
 {
  const FOne& One=St.One[I];const FTrail& T=St.Trails[I];
  if(One.Id!=T.Id||One.Night!=T.Night||One.Cards->Shown()<=0)continue;
  const FVector* Best=nullptr;double BestD=OfferM;
  for(const FVector& A:One.At){const double D=FVector2D::Distance(FVector2D(A.X,A.Z),FVector2D(Me.X,Me.Z));if(D<=BestD){BestD=D;Best=&A;}}
  if(!Best)continue;
  S47Cast::FGround G;
  G.Ref=Ref(T);G.Kind=TEXT("missed_prints");G.Place=PlaceOf(T.Id);
  G.Who=S47Dossier::EKind::Tall;G.Shape=S47Cast::EShape::Tall; // the long narrow print (as the road's tall prints)
  G.At=*Best;G.Night=T.Night;G.Until=UntilOf(T.Night);G.bHard=false;
  Out.Add(G);
 }
}

void S47MissedPrints::Hide(){S47MissedPrintsLocal::HideCards(S47MissedPrintsLocal::State());}
int32 S47MissedPrints::Shown()
{
 int32 Sum=0;
 for(const S47MissedPrintsLocal::FOne& O:S47MissedPrintsLocal::State().One)Sum+=O.Cards->Shown();
 return Sum;
}
const TArray<S47MissedPrints::FTrail>& S47MissedPrints::Trails(){return S47MissedPrintsLocal::State().Trails;}
void S47MissedPrints::ResetSession()
{
 using namespace S47MissedPrintsLocal;
 FState& St=State();
 HideCards(St);St.Trails.Reset();St.Follow.Reset();St.Done.Reset();St.Next=0;St.Since=FPlatformTime::Seconds();
}
S47J::FObj S47MissedPrints::Save()
{
 if(!On())return S47J::FObj();
 TArray<FTrail> L=S47MissedPrintsLocal::State().Trails;
 L.RemoveAll([](const FTrail& T){return T.Id==S47MissedPrintsLocal::DevId;}); // (F10's trail is for pictures only, never saved)
 return SaveList(L);
}
void S47MissedPrints::Load(const S47J::FObj& O)
{
 S47MissedPrintsLocal::FState& St=S47MissedPrintsLocal::State();
 St.Trails=LoadList(O);
 for(const FTrail& T:St.Trails)St.Done.Add(FString::Printf(TEXT("%s|%d"),*T.Id,T.Night)); // (made already: never twice)
 if(St.Trails.Num())UE_LOG(LogS47MissedPrints,Display,TEXT("S47: missed prints: %d kept from the save"),St.Trails.Num());
}

bool S47MissedPrints::DevLay(US47Main* M,FString& OutWhy)
{
 using namespace S47MissedPrintsLocal;
 FS47FreeformSession* F=Session(M);
 if(!On()){OutWhy=TEXT("s47.anchor.MissedPrints is 0");return false;}
 if(!F||!M->Web||!M->Web->IsLoaded()||!M->Player){OutWhy=TEXT("no Freeform game");return false;}
 const FString Area=M->Web->Area();
 if(!RoadScene(Area)){OutWhy=TEXT("not in the road's scenes (SARO, the motel, the road, the diner)");return false;}
 const FVector Ahead=S47Three::ToThree(M->Player->EyeUE()+M->Player->ForwardUE().GetSafeNormal2D()*1400.);
 FTrail T;T.Id=DevId;T.Night=FS47FreeformSession::NightOf(F->Clock());
 double X=0,Z=0;
 if(!S47OpenLand::RoadOf(Area,Ahead.X,Ahead.Z,X,Z)){OutWhy=TEXT("no road frame here");return false;}
 T.Stage=FVector2D(X,Z);
 if(!S47OpenLand::RoadOf(Area,M->Player->Pos.X,M->Player->Pos.Z,X,Z)){OutWhy=TEXT("no road frame here");return false;}
 T.Seat=FVector2D(X,Z);T.Seed=SeedOf(T.Id,T.Night,F->Seed());
 FState& St=State();
 St.Main=M;
 St.Trails.RemoveAll([&T](const FTrail& Was){return Was.Id==T.Id&&Was.Night==T.Night;});
 AddTo(St.Trails,T);St.Next=0;
 FVector2D Front;double Yaw=0;
 const int32 N=Layout(T,Front,Yaw).Num();
 UE_LOG(LogS47MissedPrints,Display,TEXT("%s"),*MainLine(T,N));
 OutWhy=FString::Printf(TEXT("%d prints from 14 m ahead toward where you stand; look down with the lamp"),N);
 return true;
}

FString S47MissedPrints::Readout()
{
 const TArray<FTrail>& L=Trails();
 FString S=FString::Printf(TEXT("missed prints: %d"),L.Num());
 for(int32 I=0;I<L.Num();++I)S+=FString::Printf(TEXT("%s%s d%d"),I?TEXT(", "):TEXT(" ("),*L[I].Id,L[I].Night);
 if(L.Num())S+=TEXT(")");
 return S+FString::Printf(TEXT(", %d cards laid"),Shown());
}

bool S47MissedPrints::SelfTest(TArray<FString>& Lines)
{
 using namespace S47MissedPrintsLocal;
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s missed prints: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // which ends leave prints: a missed body of the four acts; not seen, not glimpsed, not a light, not another anchor
 {
  FString Door;
  for(const S47TownAnchors::FDef& D:S47TownAnchors::All())if(D.Act==S47TownAnchors::EAct::DoorFigure){Door=D.Id;break;}
  using S47Gaze::EVerdict;
  const bool bMissed=Leaves(TEXT("road:cairn_rise"),TEXT("figure"),EVerdict::Missed)&&Leaves(TEXT("road:wagon23"),TEXT("figure"),EVerdict::Missed)
   &&Leaves(FarmId,TEXT("figure"),EVerdict::Missed)&&!Door.IsEmpty()&&Leaves(Door,TEXT("figure"),EVerdict::Missed);
  const bool bSeen=!Leaves(TEXT("road:cairn_rise"),TEXT("figure"),EVerdict::Seen)&&!Leaves(TEXT("road:cairn_rise"),TEXT("figure"),EVerdict::Glimpsed)&&!Leaves(FarmId,TEXT("figure"),EVerdict::Seen);
  const bool bLight=!Leaves(TEXT("road:wagon23"),TEXT("light"),EVerdict::Missed)&&!Leaves(TEXT("road:mesa_notch"),TEXT("light"),EVerdict::Missed)&&!Leaves(TEXT("farm:mesa_light"),TEXT("lights"),EVerdict::Missed);
  const bool bOther=!Leaves(TEXT("saro:desk_hide"),TEXT("figure"),EVerdict::Missed)&&!Leaves(TEXT("road:none"),TEXT("figure"),EVerdict::Missed)&&!Tracked(DevId);
  Check(bMissed,TEXT("a missed figure of road:cairn_rise, road:wagon23, farm:lamp_edge and the town's doorway (")+Door+TEXT(") gives prints"));
  Check(bSeen,TEXT("seen or glimpsed gives none"));
  Check(bLight&&bOther,TEXT("a light gives none (the wagon's craft, the notch, the mesa light), nor an anchor not in the four"));
 }
 // the trail lies on the line from the Stage toward the Seat: from the Stage, toes toward the Seat, short of it, 6 to 10
 {
  bool bCount=true,bSix=false,bTen=false;
  for(int32 S=0;S<60;++S){const int32 N=CountFor(SeedOf(TEXT("road:cairn_rise"),S,77),120);bCount&=N>=MinPrints&&N<=MaxPrints;bSix|=N==MinPrints;bTen|=N==MaxPrints;}
  Check(bCount&&bSix&&bTen,TEXT("6 to 10 prints by the seed when there is room"));
  FTrail T;T.Id=TEXT("road:cairn_rise");T.Night=28;T.Stage=FVector2D(310,520);T.Seat=FVector2D(282,556);T.Seed=SeedOf(T.Id,28,77);
  FVector2D Front;double Yaw=0;
  const TArray<S47HoofPrints::FHoof> P=Layout(T,Front,Yaw);
  const FVector2D Dir=(T.Seat-T.Stage).GetSafeNormal();const double Dist=FVector2D::Distance(T.Stage,T.Seat);
  bool bLine=P.Num()>=MinPrints&&P.Num()<=MaxPrints,bBetween=true;
  double Near=1e9,Far=-1e9;
  for(const S47HoofPrints::FHoof& H:P)
  {
   const FVector2D R=RoadOfPrint(Front,Yaw,H.At)-T.Stage;
   const double Along=FVector2D::DotProduct(R,Dir),Across=FMath::Abs(R.X*Dir.Y-R.Y*Dir.X);
   bLine&=Across<=S47HoofPrints::BareHalfWidthM+.05;
   bBetween&=Along>=-.2&&Along<=Dist-NearSeatM+.1;
   Near=FMath::Min(Near,Along);Far=FMath::Max(Far,Along);
  }
  // the layout's +z (where it came from) turned back toward the Stage; its toes (-z) toward the Seat
  const FVector2D Back=(RoadOfPrint(Front,Yaw,FVector2D(0,1))-Front).GetSafeNormal();
  const bool bWay=FVector2D::DotProduct(Back,-Dir)>.999&&FVector2D::Distance(T.Seat,Front)<FVector2D::Distance(T.Seat,T.Stage);
  const FVector Q=S47Three::Euler(0,Yaw,0).RotateVector(FVector(.3,0,1.7));const FVector2D Tq=S47CowTracks::Turned(Yaw,FVector2D(.3,1.7));
  Check(bLine&&bBetween&&bWay&&Near<.3&&Far>(P.Num()-1.5)*S47HoofPrints::BareStepM&&FVector2D(Q.X,Q.Z).Equals(Tq,1e-6),
   FString::Printf(TEXT("on the line from the Stage toward the Seat, %d prints from where it stood, the toes toward the player, none past the Seat"),P.Num()));
  FTrail Short=T;Short.Seat=T.Stage+Dir*4.;
  FTrail TooNear=T;TooNear.Seat=T.Stage+Dir*1.;
  FVector2D F2;double Y2=0;
  const int32 Ns=Layout(Short,F2,Y2).Num();
  const bool bShort=Ns>=2&&Ns<MinPrints&&FVector2D::Distance(F2,Short.Seat)>=NearSeatM-1e-6;
  Check(bShort&&Layout(TooNear,F2,Y2).Num()==0,TEXT("a Seat near the Stage gets fewer, stopping short of it; a Seat on top of it none"));
  const TArray<S47HoofPrints::FHoof> Again=Layout(T,F2,Y2);
  bool bSame=Again.Num()==P.Num();for(int32 I=0;bSame&&I<P.Num();++I)bSame&=Again[I].At.Equals(P[I].At,1e-9);
  Check(bSame&&P.Num()>0&&P[0].Fade==1.,TEXT("the same prints every time for a seed, the front one the clearest"));
 }
 // at most four, once an id a night, gone after the morning
 {
  TArray<FTrail> L;
  const TCHAR* Ids[]={TEXT("a"),TEXT("b"),TEXT("c"),TEXT("d"),TEXT("e")};
  for(const TCHAR* Id:Ids){FTrail T;T.Id=Id;T.Night=9;AddTo(L,T);}
  FTrail Again;Again.Id=TEXT("e");Again.Night=9;
  const bool bTwice=!AddTo(L,Again)&&L.Num()==MaxTrails;
  Check(L.Num()==MaxTrails&&L[0].Id==TEXT("b")&&L.Last().Id==TEXT("e")&&bTwice,TEXT("at most four, the oldest goes; once an id a night"));
  TArray<FTrail> E;FTrail T;T.Id=TEXT("x");T.Night=28;E.Add(T);
  ExpireIn(E,UntilOf(28)-1);const bool bKept=E.Num()==1;
  ExpireIn(E,UntilOf(28));
  Check(bKept&&E.IsEmpty()&&UntilOf(28)>(28*86400.+8*3600.)&&FS47FreeformSession::NightOf(UntilOf(28)-1)==29,TEXT("they stand through the night and into the morning after, then are gone"));
 }
 // they survive a save and a Continue (the Director's "missedPrints"), and nothing is saved without one
 {
  FState& St=State();
  const TArray<FTrail> WasTrails=St.Trails;const TMap<FString,FFollow> WasFollow=St.Follow;const TSet<FString> WasDone=St.Done;const double WasSince=St.Since;
  TArray<FTrail> L;
  FTrail A;A.Id=TEXT("road:cairn_rise");A.Night=28;A.Stage=FVector2D(310.25,520.5);A.Seat=FVector2D(282,556);A.Seed=12345;AddTo(L,A);
  FTrail B=A;B.Id=FarmId;B.Night=27;B.Seed=77;AddTo(L,B);
  FTrail Dev=A;Dev.Id=DevId;
  St.Trails=L;St.Trails.Add(Dev);
  const bool bNoDev=!On()||LoadList(Save()).Num()==2; // (F10's trail is never saved)
  St.Trails=L;
  const S47J::FObj Saved=S47J::Read(S47J::Write(SaveList(St.Trails))); // (as Save, whatever the switch says now)
  ResetSession();
  const bool bGone=St.Trails.IsEmpty();
  Load(Saved);
  bool bSame=St.Trails.Num()==2&&St.Done.Contains(TEXT("road:cairn_rise|28"));
  for(int32 I=0;bSame&&I<2;++I)bSame&=St.Trails[I].Id==L[I].Id&&St.Trails[I].Night==L[I].Night&&St.Trails[I].Seed==L[I].Seed&&St.Trails[I].Stage.Equals(L[I].Stage,1e-9)&&St.Trails[I].Seat.Equals(L[I].Seat,1e-9);
  const bool bEmpty=!SaveList(TArray<FTrail>()).IsValid()&&LoadList(S47J::FObj()).IsEmpty();
  St.Trails=WasTrails;St.Follow=WasFollow;St.Done=WasDone;St.Since=WasSince;
  Check(bGone&&bSame&&bEmpty&&bNoDev,TEXT("kept through a save and a Continue (id, night, seed, both points); an older save has none; F10's test trail never saved"));
 }
 // the cast and the words, the map, and without a game nothing
 {
  FTrail T;T.Id=TEXT("road:cairn_rise");T.Night=28;
  const FString Bad=S47Dossier::LintWords({PlaceOf(TEXT("road:cairn_rise")),PlaceOf(TEXT("road:wagon23")),PlaceOf(FarmId),PlaceOf(TEXT("town:church_side_door")),PlaceOf(TEXT("x"))});
  Check(Ref(T)==TEXT("missed_prints_road_cairn_rise_d28")&&Bad.IsEmpty()&&S47Cast::DepthOf(S47Cast::EShape::Tall)>0,TEXT("a cast of the long narrow print, its own ground once a night, words fit for the file")+(Bad.IsEmpty()?FString():TEXT(": ")+Bad));
  const FColor Mid=S47HoofPrints::BareTexel(.5,.62),Corner=S47HoofPrints::BareTexel(.05,.05),Side=S47HoofPrints::BareTexel(.1,.5);
  Check(Mid.A>128&&Corner.A==0&&Side.A==0&&!S47HoofPrints::CodexWanted(S47HoofPrints::ELook::Bare),TEXT("the bare print drawn long on its card, nothing at its sides; never the photographed sheets"));
  TArray<S47Cast::FGround> G;CastGround(nullptr,G);
  FString Why;
  Check(G.IsEmpty()&&!DevLay(nullptr,Why),TEXT("without a Freeform game none are offered or laid"));
 }
 return OK;
}
