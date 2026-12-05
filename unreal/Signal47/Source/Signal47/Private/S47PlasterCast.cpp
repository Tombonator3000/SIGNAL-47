#include "S47PlasterCast.h"
#include "S47Rumble.h"
#include "S47Arroyo.h"
#include "S47CowTracks.h"
#include "S47MissedPrints.h"
#include "S47EventPlaces.h"
#include "S47FarmSite.h"
#include "S47FieldPay.h"
#include "S47FieldQuestions.h"
#include "S47Audio.h"
#include "S47FieldSources.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47GreyErrand.h"
#include "S47Happenings.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47MissionAlderete.h"
#include "S47SaroSave.h"
#include "S47Script.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Weather.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

static TAutoConsoleVariable<int32> CvControlCloseWork(TEXT("s47.econ.ControlCloseWork"),0,TEXT("1: a control cast (cow tracks) may earn close work as before; 0 (default): risk pays, a control carries none (ECON-R3 hole, 23 Nov)."),ECVF_Default);

// PLASTER-CAST-20261114: plaster casts of prints and marks (S47PlasterCast.h). Every word here says what the cast shows, never what
// made it; S47Dossier::LintWords checks them all in the self-test.

DEFINE_LOG_CATEGORY_STATIC(LogS47PlasterCast,Log,All);

namespace S47PlasterCastLocal
{
 using namespace S47Cast;
 const TCHAR* const ShapeIds[]={TEXT("small"),TEXT("low"),TEXT("tall"),TEXT("pad"),TEXT("hoof"),TEXT("claw")};
 const TCHAR* const StageIds[]={TEXT("setting"),TEXT("spoilt"),TEXT("carried"),TEXT("saro"),TEXT("shelf")};
 const TCHAR* const Labels[]={TEXT("small narrow print"),TEXT("print in fours"),TEXT("long narrow print"),TEXT("pressed mark"),TEXT("hoof print"),TEXT("clawed print")};
 const TCHAR* const Prompts[]={TEXT("Small narrow prints / pour a cast"),TEXT("Prints in fours / pour a cast"),TEXT("Long narrow prints / pour a cast"),
  TEXT("Pressed mark / pour a cast"),TEXT("Hoof prints / pour a cast"),TEXT("Clawed prints / pour a cast")};
 static_assert(UE_ARRAY_COUNT(ShapeIds)==int32(EShape::Count)&&UE_ARRAY_COUNT(Labels)==int32(EShape::Count)&&UE_ARRAY_COUNT(Prompts)==int32(EShape::Count),"a word for each shape");
 // What the cast shows, two wordings a shape: its form, never what left it.
 const TCHAR* const Readings[int32(EShape::Count)][2]={
  {TEXT("A narrow bare foot, about seven inches long. Three long toes, spread, and a short one set back on the inside. No arch to speak of. It went in less than a quarter of an inch: too light for its size."),
   TEXT("Narrow and bare, the toes longer than a child's and spread wide. The heel hardly pressed in at all. Whatever stood here weighed less than a foot that long should.")},
  {TEXT("One of the fours: a round pad with four short toes close together in front of it, a hand across. Deep at the front and shallow behind, as if it was up on its toes. No claw marks."),
   TEXT("Four short round toes and a pad, the front pressed deep and the back hardly at all. The edges are clean. Nothing dragged.")},
  {TEXT("Long and narrow, longer than my boot, the toes no wider than the heel. Pressed evenly and very shallow all along: too light for its size. The next one was a long stride on."),
   TEXT("A long narrow print with straight sides, a few millimetres deep from end to end, as if something long stood on it very lightly.")},
  {TEXT("A flat hollow with a level floor and a rim cut sharp, about a hand deep. The sand inside had set to a crust and came away on the plaster. No print of anything walking in or out of it."),
   TEXT("Dead level across the floor, the edge square. Three short grooves run across it, evenly spaced. The crust it lifted is lighter than the sand round it.")},
  {TEXT("A cloven hoof, a cow's, the ordinary size and weight. That is a result as well: it closes one explanation."),
   TEXT("A cow's hoof, pressed deep at the toe where she turned. Ordinary. It closes one explanation.")},
  // COW-TRACKS-20261122: the claw trail's prints and the grooves in the mud alike, by their form
  {TEXT("Long narrow toes, each pressed to a deep point, and the ground dragged out behind them where they pulled free. The ridges between are sharp. The plaster went in an inch at the points: heavy for the size of it."),
   TEXT("Deep narrow grooves side by side, cut hard at the front and drawn out behind. No pad to speak of, nothing round about it. Whatever stood here bore down hard.")}};
 const TCHAR* const NoPlaster=TEXT("No plaster left. Caliche Feed & Seed sells plaster, 7 AM to 6 PM.");
 const TCHAR* const Concrete=TEXT("Dust on concrete. Plaster would only lift the dust.");
 const TCHAR* const Washed=TEXT("The rain has been at it since. Nothing left sharp enough to cast.");
 const TCHAR* const Gone=TEXT("Gone over. Nothing left sharp enough to cast.");
 const TCHAR* const Had=TEXT("I have a cast of this one already.");
 const TCHAR* const Full=TEXT("The field case holds four casts. They go on the shelf at SARO first.");
 const TCHAR* const SpoiltRain=TEXT("The rain got into the plaster before it set. A white puddle with nothing in it.");
 const TCHAR* const SpoiltGone=TEXT("The plaster is broken up, and the print under it with it.");
 const TCHAR* const ShelfFull=TEXT("The shelf is full of casts.");
 const TCHAR* const NoneToShelve=TEXT("No cast in the field case to put on the shelf.");
 const TCHAR* const PaidBefore=TEXT(" A cast from this place and night is already paid for: this one goes in the file, not in the allowance.");
 const TCHAR* const Capped=TEXT(" This week's field allowance is used up.");
 FString Clock(double At)
 {
  if(!FMath::IsFinite(At)||At<0)return TEXT("--:--");
  const int32 Min=int32(FMath::Fmod(At,86400.)/60.);
  return FString::Printf(TEXT("%02d:%02d"),Min/60,Min%60);
 }
 bool Valid(EShape S){return int32(S)>=0&&int32(S)<int32(EShape::Count);}
 bool Valid(EStage S){return int32(S)>=0&&int32(S)<int32(EStage::Count);}
 FString PayWords(int32 Paid){return Paid>0?FString::Printf(TEXT(" Field allowance: $%d."),Paid):Paid==-1?FString(PaidBefore):Paid==-2?FString(Capped):FString();}
}

namespace S47Cast
{
const TCHAR* ShapeId(EShape Shape){return S47PlasterCastLocal::Valid(Shape)?S47PlasterCastLocal::ShapeIds[int32(Shape)]:TEXT("");}
EShape ShapeOfId(const FString& Id){for(int32 K=0;K<int32(EShape::Count);++K)if(Id==S47PlasterCastLocal::ShapeIds[K])return EShape(K);return EShape::None;}
const TCHAR* StageId(EStage Stage){return S47PlasterCastLocal::Valid(Stage)?S47PlasterCastLocal::StageIds[int32(Stage)]:TEXT("setting");}
EStage StageOfId(const FString& Id){for(int32 K=0;K<int32(EStage::Count);++K)if(Id==S47PlasterCastLocal::StageIds[K])return EStage(K);return EStage::Setting;}
double MadeAt(int32 Night){return (FMath::Max(1,Night)-1)*86400.+MadeFrom;}
double RainBetween(int32 Seed,double From,double To)
{
 if(!FMath::IsFinite(From)||!FMath::IsFinite(To)||To<=From)return -1;
 From=FMath::Max(From,To-4*86400.);
 constexpr double Step=600.;
 for(double T=FMath::FloorToDouble(From/Step)*Step+Step;T<=To+.5;T+=Step)
 {
  const double At=FMath::Min(T,To);
  if(At<=From)continue;
  const int32 Day=int32(FMath::FloorToDouble(At/86400.))+1;
  if(S47Weather::Now(Seed,Day,FMath::Fmod(At,86400.)).Rain>=RainWash)return At;
 }
 return -1;
}
FString Label(EShape Shape){return S47PlasterCastLocal::Valid(Shape)?S47PlasterCastLocal::Labels[int32(Shape)]:TEXT("print");}
FString Reading(EShape Shape,int32 Variant){return S47PlasterCastLocal::Valid(Shape)?S47PlasterCastLocal::Readings[int32(Shape)][Variant&1]:TEXT("");}
FString CastLine(int32 N,EShape Shape,const FString& Place,double PouredAt,double LiftedAt,int32 Variant)
{
 using namespace S47PlasterCastLocal;
 return FString::Printf(TEXT("CAST %d / %s / %s / POURED %s, LIFTED %s. "),N,*Label(Shape).ToUpper(),Place.IsEmpty()?TEXT("OUT ON THE LAND"):*Place.ToUpper(),*Clock(PouredAt),*Clock(LiftedAt))+Reading(Shape,Variant);
}
FString ShelfLine(int32 N,EShape Shape,const FString& Place,int32 Paid)
{
 return FString::Printf(TEXT("CAST %d / %s / %s. On the shelf in parts storage, east wing, labelled with the place and the time."),N,*Label(Shape).ToUpper(),Place.IsEmpty()?TEXT("OUT ON THE LAND"):*Place.ToUpper())+S47PlasterCastLocal::PayWords(Paid);
}
FString GroundPrompt(EShape Shape){return S47PlasterCastLocal::Valid(Shape)?S47PlasterCastLocal::Prompts[int32(Shape)]:TEXT("");}
FString SettingPrompt(double MinutesLeft){const int32 Min=FMath::Max(1,FMath::CeilToInt(MinutesLeft));return FString::Printf(TEXT("Plaster setting / about %d minute%s more"),Min,Min==1?TEXT(""):TEXT("s"));}
FString SetPrompt(){return TEXT("The plaster has set / lift the cast");}
FString SpoiltPrompt(){return TEXT("Spoilt plaster / nothing in it");}
FString ShelfPrompt(int32 N){return FString::Printf(TEXT("Shelving / put cast %d on the shelf"),N);}
FString ShelfLook(int32 OnShelf){return OnShelf==1?FString(TEXT("Shelving / one cast on the shelf")):FString::Printf(TEXT("Shelving / %d casts on the shelf"),OnShelf);}
FString PouredToast(EShape Shape){return FString::Printf(TEXT("PLASTER / Mixed with water from the can and poured into the %s. About twenty minutes to set. Leave it be."),*Label(Shape));}
FString LiftedToast(int32 N,EShape Shape){return FString::Printf(TEXT("CAST %d / Lifted with the ground under it, brushed off and wrapped in newspaper. Into the field case: %s."),N,*Label(Shape));}
FString ShelvedToast(int32 N,EShape Shape,int32 Paid){return FString::Printf(TEXT("CAST %d / %s on the shelf."),N,*Label(Shape))+S47PlasterCastLocal::PayWords(Paid);}
FString NoPlasterToast(){return S47PlasterCastLocal::NoPlaster;}
FString ConcreteToast(){return S47PlasterCastLocal::Concrete;}
FString WashedToast(){return S47PlasterCastLocal::Washed;}
FString GoneToast(){return S47PlasterCastLocal::Gone;}
FString HadToast(){return S47PlasterCastLocal::Had;}
FString FullToast(){return S47PlasterCastLocal::Full;}
FString NotYetToast(double MinutesLeft){const int32 Min=FMath::Max(1,FMath::CeilToInt(MinutesLeft));return FString::Printf(TEXT("Still soft. About %d minute%s more."),Min,Min==1?TEXT(""):TEXT("s"));}
FString SpoiltRainToast(){return S47PlasterCastLocal::SpoiltRain;}
FString SpoiltGoneToast(){return S47PlasterCastLocal::SpoiltGone;}
FString ShelfFullToast(){return S47PlasterCastLocal::ShelfFull;}
FString NoneToShelveToast(){return S47PlasterCastLocal::NoneToShelve;}
FString DiscardPrompt(){return TEXT("Shelving full / take the oldest cast down and throw it out");}
FString DiscardToast(int32 N,EShape Shape){return FString::Printf(TEXT("CAST %d / %s lifted down off the shelf and thrown out, to make room. Its notes stay in the file."),N,*Label(Shape));}
FString LostToast(int32 N){return FString::Printf(TEXT("CAST %d was never lifted. Two days out there and it is broken up or gone."),N);}
FString RainComing(){return TEXT(" (rain coming; it won't set)");}
FString DepthLine(EShape Shape)
{
 switch(Shape)
 {
 case EShape::Small:return TEXT(" Turned over, the print stands up off the plaster about a finger deep, sharp at every edge.");
 case EShape::Low:return TEXT(" Turned over, the print stands up two fingers deep, the front pressed in harder than the heel.");
 case EShape::Tall:return TEXT(" Turned over, the print stands up a full hand deep. Whatever stood here was heavy.");
 case EShape::Pad:return TEXT(" Turned over, a round pad stands up about a finger deep, its rim sharp all the way round.");
 case EShape::Hoof:return TEXT(" Turned over, the split hoof stands up two fingers deep, as a grown cow's would.");
 case EShape::Claw:return TEXT(" Turned over, the toes stand up two fingers deep and the claw marks deeper still.");
 default:return FString();
 }
}
FString SetToast(int32 N){return FString::Printf(TEXT("CAST %d / The plaster has gone white and hard. It can be lifted."),N);}
uint32 SettingHex(double K)
{
 // wet plaster is a dull grey and dries out white from the edges in; set, it is chalk white
 K=FMath::IsFinite(K)?FMath::Clamp(K,0.,1.):0.;
 const auto Mix=[K](int32 A,int32 B){return uint32(FMath::RoundToInt(A+(B-A)*FMath::Pow(K,1.4)));};
 if(K>=1)return 0xf4f1ea;
 return (Mix(0x9c,0xe8)<<16)|(Mix(0x98,0xe4)<<8)|Mix(0x8f,0xda);
}
double DepthOf(EShape Shape){return Shape==EShape::Tall?.09:Shape==EShape::Small||Shape==EShape::Pad?.035:.055;}
double SpoiltGoneAt(double PouredAt,double Until){return Until>=0?FMath::Min(Until,PouredAt+12*3600.):PouredAt+12*3600.;}
bool Controls(EShape Shape){return Shape==EShape::Hoof&&S47CowTracks::Enabled();}
bool FilesUnknown(EShape Shape){return Shape==EShape::Claw&&S47CowTracks::Enabled();}
FString ControlNote(){return TEXT(" Filed with ordinary livestock: a control. Not one of the unknowns.");}
FString ControlRow(){return TEXT("ORDINARY LIVESTOCK, A CONTROL");}
FString ClawFiledToast(){return TEXT(" Filed with the prints it matches.");}
TArray<FString> Words()
{
 TArray<FString> Out={SetPrompt(),SpoiltPrompt(),ShelfPrompt(12),ShelfLook(1),ShelfLook(5),NoPlasterToast(),ConcreteToast(),WashedToast(),GoneToast(),HadToast(),FullToast(),
  NotYetToast(1),NotYetToast(12),SpoiltRainToast(),SpoiltGoneToast(),ShelfFullToast(),NoneToShelveToast(),SettingPrompt(.5),SettingPrompt(14),DiscardPrompt(),LostToast(4),GroundPrompt(EShape::Low)+RainComing(),
  ControlNote(),ControlRow(),ClawFiledToast(),LiftedToast(3,EShape::Hoof)+ControlNote(),LiftedToast(3,EShape::Claw)+ClawFiledToast(),SetToast(3)};
 for(int32 S=0;S<int32(EShape::Count);++S)
 {
  const EShape Sh=EShape(S);
  Out.Add(GroundPrompt(Sh));Out.Add(PouredToast(Sh));Out.Add(LiftedToast(3,Sh));Out.Add(LiftedToast(3,Sh)+DepthLine(Sh)); // FELT-0212: the depth
  for(int32 V=0;V<2;++V)Out.Add(CastLine(5,Sh,TEXT("SARO, by the pickup"),23*3600.+10*60.,23*3600.+31*60.,V));
  for(const int32 Paid:{6,2,0,-1,-2}){Out.Add(ShelfLine(5,Sh,TEXT("the dry wash"),Paid));Out.Add(ShelvedToast(5,Sh,Paid));}
  Out.Add(DiscardToast(5,Sh));
 }
 return Out;
}
FVector ShelfSlot(int32 Slot)
{
 const int32 S=FMath::Clamp(Slot,0,ShelfSlots-1);
 const double Tier=S<4?1.4525:1.8925;
 return FVector(30.86,Tier,-.98+(S%4-1.5)*.28);
}
FVector ShelfFront(){return FVector(30.86,1.62,-.98);}
}

// ---------- the register ----------
bool FS47PlasterCasts::Has(const FString& Ref) const{return List.ContainsByPredicate([&Ref](const FCast& C){return C.Ref==Ref&&C.Stage!=S47Cast::EStage::Spoilt;});}
int32 FS47PlasterCasts::InHand() const
{
 int32 N=0;for(const FCast& C:List)N+=C.Stage==S47Cast::EStage::Setting||C.Stage==S47Cast::EStage::Carried?1:0;
 return N;
}
int32 FS47PlasterCasts::Pour(const S47Cast::FGround& G,const FString& SourceId,const FString& Area,double RoadX,double RoadZ,double Clock)
{
 if(!S47PlasterCastLocal::Valid(G.Shape)||G.Ref.IsEmpty()||G.Ref.Len()>64||SourceId.Len()>40||!FMath::IsFinite(Clock)||G.At.ContainsNaN()||!FMath::IsFinite(RoadX)||!FMath::IsFinite(RoadZ)
  ||Has(G.Ref)||InHand()>=S47Cast::Carry)return 0;
 // review: a spoilt cast of the same print gives way to the new one; a full register drops its spoilt rows first
 List.RemoveAll([&G](const FCast& C){return C.Ref==G.Ref&&C.Stage==S47Cast::EStage::Spoilt;});
 if(List.Num()>=MaxCasts)List.RemoveAll([](const FCast& C){return C.Stage==S47Cast::EStage::Spoilt;});
 if(List.Num()>=MaxCasts)return 0;
 int32 Last=0;for(const FCast& C:List)Last=FMath::Max(Last,C.N);
 FCast C;C.N=Last+1;while(FString::FromInt(C.N).Contains(TEXT("47")))++C.N;
 C.Shape=G.Shape;C.Stage=S47Cast::EStage::Setting;C.Ref=G.Ref;C.SourceId=SourceId;C.Kind=G.Kind.Left(40);C.Place=G.Place.Left(80);C.TagKey=G.TagKey.Left(64);C.Who=G.Who;
 C.Area=Area.Left(24);C.At=G.At;C.RoadX=RoadX;C.RoadZ=RoadZ;C.Night=FMath::Max(1,G.Night);C.PouredAt=Clock;C.Until=FMath::IsFinite(G.Until)?G.Until:-1;
 List.Add(C);
 return C.N;
}
bool FS47PlasterCasts::Spoil(FCast& C,double Clock,double RainAt)
{
 if(C.Stage!=S47Cast::EStage::Setting)return false;
 const double SetAt=C.PouredAt+S47Cast::CureSeconds;
 if((RainAt>=0&&RainAt<SetAt)||(C.Until>=0&&C.Until<SetAt&&Clock>=C.Until)){C.Stage=S47Cast::EStage::Spoilt;return true;}
 return false;
}
bool FS47PlasterCasts::Lift(int32 N,double Clock)
{
 FCast* C=Find(N);
 if(!C||!Cured(*C,Clock))return false;
 C->Stage=S47Cast::EStage::Carried;C->LiftedAt=Clock;
 return true;
}
int32 FS47PlasterCasts::BringIn()
{
 int32 N=0;for(FCast& C:List)if(C.Stage==S47Cast::EStage::Carried){C.Stage=S47Cast::EStage::AtSaro;++N;}
 return N;
}
FS47PlasterCasts::FCast* FS47PlasterCasts::NextToShelve(){return List.FindByPredicate([](const FCast& C){return C.Stage==S47Cast::EStage::AtSaro;});}
int32 FS47PlasterCasts::FreeSlot() const
{
 for(int32 S=0;S<S47Cast::ShelfSlots;++S)if(!List.ContainsByPredicate([S](const FCast& C){return C.Stage==S47Cast::EStage::Shelved&&C.Slot==S;}))return S;
 return -1;
}
bool FS47PlasterCasts::Shelve(int32 N,double Clock)
{
 FCast* C=Find(N);const int32 Slot=FreeSlot();
 if(!C||C->Stage!=S47Cast::EStage::AtSaro||Slot<0)return false;
 C->Stage=S47Cast::EStage::Shelved;C->Slot=Slot;C->ShelvedAt=Clock;
 return true;
}
int32 FS47PlasterCasts::OnShelf() const{int32 N=0;for(const FCast& C:List)N+=C.Stage==S47Cast::EStage::Shelved?1:0;return N;}
FS47PlasterCasts::FCast* FS47PlasterCasts::Find(int32 N){return List.FindByPredicate([N](const FCast& C){return C.N==N;});}
const FS47PlasterCasts::FCast* FS47PlasterCasts::Find(int32 N) const{return List.FindByPredicate([N](const FCast& C){return C.N==N;});}
FS47PlasterCasts::FCast* FS47PlasterCasts::SettingNear(const FString& Area,const FVector& At,double Reach)
{
 FCast* Best=nullptr;double BestD=Reach;
 for(FCast& C:List)
 {
  if(C.Stage!=S47Cast::EStage::Setting||C.Area!=Area)continue;
  const double D=FVector2D::Distance(FVector2D(C.At.X,C.At.Z),FVector2D(At.X,At.Z));
  if(D<=BestD&&FMath::Abs(C.At.Y-At.Y)<2.){Best=&C;BestD=D;}
 }
 return Best;
}
TArray<const FS47PlasterCasts::FCast*> FS47PlasterCasts::OfSource(const FString& SourceId) const
{
 TArray<const FCast*> Out;
 if(SourceId.IsEmpty())return Out;
 for(const FCast& C:List)if(C.SourceId==SourceId&&C.Stage!=S47Cast::EStage::Spoilt)Out.Add(&C);
 return Out;
}
S47J::FObj FS47PlasterCasts::Save() const
{
 if(IsEmpty())return nullptr;
 const S47J::FObj O=S47J::New();
 if(RainSeen>=0)S47J::Set(O,TEXT("rain"),RainSeen);
 if(WalkedNight>0) // N-59 DUSK-TRAIL-20261205
 {
  const S47J::FObj W=S47J::New();
  S47J::Set(W,TEXT("x"),WalkedAt.X);S47J::Set(W,TEXT("z"),WalkedAt.Y);S47J::Set(W,TEXT("night"),WalkedNight);
  if(bWalkedTruck)S47J::Set(W,TEXT("truck"),1);
  S47J::Set(O,TEXT("walked"),W);
 }
 TArray<TSharedPtr<FJsonValue>> Rows;
 for(const FCast& C:List)
 {
  const S47J::FObj R=S47J::New();
  S47J::Set(R,TEXT("n"),C.N);S47J::Set(R,TEXT("shape"),S47Cast::ShapeId(C.Shape));S47J::Set(R,TEXT("ref"),C.Ref);
  if(!C.SourceId.IsEmpty())S47J::Set(R,TEXT("src"),C.SourceId);
  S47J::Set(R,TEXT("kind"),C.Kind);S47J::Set(R,TEXT("place"),C.Place);
  if(!C.TagKey.IsEmpty())S47J::Set(R,TEXT("tag"),C.TagKey);
  if(C.Who!=S47Dossier::EKind::None)S47J::Set(R,TEXT("who"),int32(C.Who));
  S47J::Set(R,TEXT("area"),C.Area);S47J::Set(R,TEXT("x"),C.At.X);S47J::Set(R,TEXT("y"),C.At.Y);S47J::Set(R,TEXT("z"),C.At.Z);
  S47J::Set(R,TEXT("rx"),C.RoadX);S47J::Set(R,TEXT("rz"),C.RoadZ);S47J::Set(R,TEXT("night"),C.Night);S47J::Set(R,TEXT("at"),C.PouredAt);S47J::Set(R,TEXT("until"),C.Until);
  S47J::Set(R,TEXT("stage"),S47Cast::StageId(C.Stage));
  if(C.LiftedAt>=0)S47J::Set(R,TEXT("lift"),C.LiftedAt);
  if(C.ShelvedAt>=0)S47J::Set(R,TEXT("shelf"),C.ShelvedAt);
  if(C.Slot>=0)S47J::Set(R,TEXT("slot"),C.Slot);
  if(C.Paid>=0)S47J::Set(R,TEXT("paid"),C.Paid);
  Rows.Add(MakeShared<FJsonValueObject>(R));
 }
 O->SetArrayField(TEXT("list"),Rows);
 return O;
}
void FS47PlasterCasts::Load(const S47J::FObj& Saved)
{
 Reset();
 if(!Saved.IsValid())return;
 RainSeen=S47J::Num(Saved,TEXT("rain"),-1);if(!FMath::IsFinite(RainSeen))RainSeen=-1;
 if(const S47J::FObj W=S47J::Obj(Saved,TEXT("walked"));W.IsValid()) // N-59 DUSK-TRAIL-20261205 (absent: never near the rock)
 {
  const FVector2D At(S47J::Num(W,TEXT("x")),S47J::Num(W,TEXT("z")));const int32 Night=S47J::Int(W,TEXT("night"));
  if(Night>0&&FMath::IsFinite(At.X)&&FMath::IsFinite(At.Y)){WalkedAt=At;WalkedNight=Night;bWalkedTruck=S47J::Int(W,TEXT("truck"))!=0;}
 }
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(Saved,TEXT("list")))
 {
  if(!V.IsValid()||V->Type!=EJson::Object||List.Num()>=MaxCasts)continue;
  const S47J::FObj R=V->AsObject();if(!R.IsValid())continue;
  FCast C;C.N=S47J::Int(R,TEXT("n"));C.Shape=S47Cast::ShapeOfId(S47J::Str(R,TEXT("shape")));C.Ref=S47J::Str(R,TEXT("ref")).Left(64);C.SourceId=S47J::Str(R,TEXT("src")).Left(40);
  C.Kind=S47J::Str(R,TEXT("kind")).Left(40);C.Place=S47J::Str(R,TEXT("place")).Left(80);C.TagKey=S47J::Str(R,TEXT("tag")).Left(64);
  const int32 Who=S47J::Int(R,TEXT("who"),-1);C.Who=Who>=0&&Who<int32(S47Dossier::EKind::Count)?S47Dossier::EKind(Who):S47Dossier::EKind::None;
  C.Area=S47J::Str(R,TEXT("area")).Left(24);C.At=FVector(S47J::Num(R,TEXT("x")),S47J::Num(R,TEXT("y")),S47J::Num(R,TEXT("z")));
  C.RoadX=S47J::Num(R,TEXT("rx"));C.RoadZ=S47J::Num(R,TEXT("rz"));C.Night=FMath::Max(1,S47J::Int(R,TEXT("night"),1));
  C.PouredAt=S47J::Num(R,TEXT("at"),-1);C.Until=S47J::Num(R,TEXT("until"),-1);C.Stage=S47Cast::StageOfId(S47J::Str(R,TEXT("stage")));
  C.LiftedAt=S47J::Num(R,TEXT("lift"),-1);C.ShelvedAt=S47J::Num(R,TEXT("shelf"),-1);C.Slot=S47J::Int(R,TEXT("slot"),-1);C.Paid=S47J::Int(R,TEXT("paid"),-1);
  if(C.N<1||!S47PlasterCastLocal::Valid(C.Shape)||C.Ref.IsEmpty()||C.At.ContainsNaN()||!FMath::IsFinite(C.RoadX)||!FMath::IsFinite(C.RoadZ)||!FMath::IsFinite(C.PouredAt)||C.PouredAt<0
   ||!FMath::IsFinite(C.Until)||!FMath::IsFinite(C.LiftedAt)||!FMath::IsFinite(C.ShelvedAt)||Find(C.N)||(C.Stage!=S47Cast::EStage::Spoilt&&Has(C.Ref)))continue;
  // a shelf slot is one cast's; a shelved cast without a sound slot goes back to waiting for the shelf
  if(C.Stage==S47Cast::EStage::Shelved&&(C.Slot<0||C.Slot>=S47Cast::ShelfSlots||List.ContainsByPredicate([&C](const FCast& O){return O.Stage==S47Cast::EStage::Shelved&&O.Slot==C.Slot;})))
  {C.Stage=S47Cast::EStage::AtSaro;C.Slot=-1;}
  if(C.Stage!=S47Cast::EStage::Shelved)C.Slot=-1;
  List.Add(C);
 }
}
bool FS47PlasterCasts::SelfTest(TArray<FString>& Lines)
{
 using namespace S47Cast;
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("PLASTER-CAST: ")+Name);};
 { // the words
  const FString Why=S47Dossier::LintWords(Words());
  bool bPlain=true;
  for(const FString& W:Words()){const FString L=W.ToLower();bPlain&=!L.Contains(TEXT("alien"))&&!L.Contains(TEXT("ufo"))&&!W.IsEmpty();}
  Check(Why.IsEmpty()&&bPlain,TEXT("no cast says alien or UFO, names what made it, or fails Freeform's word checks"));
  if(!Why.IsEmpty())Lines.Add(TEXT("     ")+Why);
  Check(Reading(EShape::Small,0).Contains(TEXT("too light for its size"))&&Reading(EShape::Small,0).Contains(TEXT("Three long toes"))&&Reading(EShape::Hoof,0).Contains(TEXT("closes one explanation"))
   &&CastLine(3,EShape::Tall,TEXT("the dry wash"),23*3600.,23*3600.+21*60.,0).StartsWith(TEXT("CAST 3 / LONG NARROW PRINT / THE DRY WASH / POURED 23:00, LIFTED 23:21.")),
   TEXT("the cast's line: its number, shape, place and clocks, then its form (a narrow foot, three toes, too light for its size; a hoof closes one explanation)"));
 }
 FS47PlasterCasts K;
 S47Cast::FGround G;G.Ref=TEXT("grey_errand_d3");G.Kind=TEXT("grey_errand");G.Place=TEXT("SARO, by the pickup");G.Shape=EShape::Small;G.At=FVector(11.4,-.42,8.6);G.Night=3;G.Until=3*86400.+12*3600.;
 G.TagKey=TEXT("grey_errand_trace_d3");G.Who=S47Dossier::EKind::Small;
 const double At=2*86400.+23*3600.;
 const int32 A=K.Pour(G,TEXT("src.n3.2"),TEXT("saro"),812,-1440,At);
 const bool bOnce=A==1&&K.Pour(G,TEXT("src.n3.2"),TEXT("saro"),812,-1440,At)==0&&K.InHand()==1;
 FCast* C=K.Find(A);
 const bool bCure=C&&!K.Cured(*C,At+CureSeconds-1)&&!K.Lift(A,At+CureSeconds-1)&&FMath::IsNearlyEqual(K.MinutesLeft(*C,At+10*60.),10.)&&K.Cured(*C,At+CureSeconds)&&K.Lift(A,At+CureSeconds)
  &&K.Find(A)->Stage==EStage::Carried&&!K.Lift(A,At+CureSeconds+60);
 Check(bOnce&&bCure,TEXT("a print is cast once; the plaster cannot be lifted before twenty minutes on the clock, and then once"));
 // rain before it set spoils it; rain after does not; the print going before it set spoils it
 S47Cast::FGround G2=G;G2.Ref=TEXT("road_tracks_d3");G2.Shape=EShape::Low;
 S47Cast::FGround G3=G;G3.Ref=TEXT("landing_d3");G3.Shape=EShape::Pad;G3.Until=At+600;
 S47Cast::FGround G4=G;G4.Ref=TEXT("cattle_ring_d3");G4.Shape=EShape::Hoof;
 const int32 B=K.Pour(G2,FString(),TEXT("road"),0,0,At),Cn=K.Pour(G3,FString(),TEXT("road"),0,0,At),D=K.Pour(G4,FString(),TEXT("road"),0,0,At);
 const bool bFull=K.InHand()==4&&K.Pour(G,TEXT("x"),TEXT("road"),0,0,At)==0;
 const bool bRain=K.Spoil(*K.Find(B),At+300,At+240)&&K.Find(B)->Stage==EStage::Spoilt&&!K.Spoil(*K.Find(D),At+CureSeconds+400,At+CureSeconds+300)&&K.Find(D)->Stage==EStage::Setting;
 const bool bGone=!K.Spoil(*K.Find(Cn),At+500,-1)&&K.Spoil(*K.Find(Cn),At+600,-1)&&K.OfSource(FString()).IsEmpty();
 Check(bFull&&bRain&&bGone,TEXT("four casts in the field case at once; rain before the plaster set spoils it, after it does not; the print going before it set spoils it"));
 // at SARO: brought in, on the shelf, a slot each
 const bool bShelf=K.NextToShelve()==nullptr&&K.BringIn()==1&&K.NextToShelve()&&K.NextToShelve()->N==A&&K.Shelve(A,At+3600)&&K.Find(A)->Slot==0&&K.OnShelf()==1&&!K.Shelve(A,At+3600)&&K.FreeSlot()==1
  &&ShelfSlot(0).Y<ShelfSlot(4).Y&&FMath::IsNearlyEqual(ShelfSlot(3).Z-ShelfSlot(0).Z,.84);
 K.Find(A)->Paid=6;K.RainSeen=At+240;
 FS47PlasterCasts Back;Back.Load(S47J::Read(S47J::Write(K.Save())));
 const FCast* R=Back.Find(A);
 Check(bShelf&&R&&R->Stage==EStage::Shelved&&R->Slot==0&&R->SourceId==TEXT("src.n3.2")&&R->Place==TEXT("SARO, by the pickup")&&R->TagKey==TEXT("grey_errand_trace_d3")&&R->Who==S47Dossier::EKind::Small
  &&R->Paid==6&&FMath::IsNearlyEqual(R->PouredAt,At)&&FMath::IsNearlyEqual(R->LiftedAt,At+CureSeconds)&&R->At.Equals(G.At,1e-6)&&Back.All().Num()==4&&Back.Find(B)->Stage==EStage::Spoilt&&FMath::IsNearlyEqual(Back.RainSeen,At+240)
  &&Back.OfSource(TEXT("src.n3.2")).Num()==1,
  TEXT("brought in, a cast goes on the shelf in parts storage, a slot each; the casts, where, when and of what, survive a save"));
 FS47PlasterCasts None;None.Load(nullptr);
 Check(!None.Save().IsValid()&&None.IsEmpty(),TEXT("no cast writes nothing (an older save reads as none)"));
 return bOk;
}

// ---------- the session's part ----------
int32 FS47FreeformSession::PlasterInStock() const
{
 return Casts.TestPlaster>=0?Casts.TestPlaster:Field?Field->InventoryCount(S47Cast::PlasterId):0;
}
double FS47FreeformSession::RainIn(double From,double To) const
{
 double At=Casts.RainSeen>From&&Casts.RainSeen<=To?Casts.RainSeen:-1;
 if(Casts.bSky){const double Sky=S47Cast::RainBetween(Seed(),From,To);if(Sky>=0&&(At<0||Sky<At))At=Sky;}
 return At;
}
FString FS47FreeformSession::CastRefusal(const S47Cast::FGround& G) const
{
 using namespace S47Cast;
 if(Casts.Has(G.Ref))return HadToast();
 if(G.bHard)return ConcreteToast();
 if(G.Until>=0&&WorldClock>=G.Until)return GoneToast();
 if(RainIn(MadeAt(G.Night),WorldClock)>=0)return WashedToast();
 if(Casts.InHand()>=Carry||Casts.All().Num()>=FS47PlasterCasts::MaxCasts)return FullToast();
 if(PlasterInStock()<=0)return NoPlasterToast();
 return FString();
}
int32 FS47FreeformSession::PourCast(const S47Cast::FGround& G,const FString& Area,double RoadX,double RoadZ,FString& Words)
{
 Words.Reset();
 if(!SourcesLive()||G.Ref.IsEmpty()||G.Shape==S47Cast::EShape::None)return 0;
 Words=CastRefusal(G);
 if(!Words.IsEmpty())return 0;
 // its source: the one at that place that night (trinn 1), or one made for it now
 FString Src=SourceNear(RoadX,RoadZ,S47Cast::MadeAt(G.Night));
 if(Src.IsEmpty())Src=SourceFor(G.Night,G.Kind,G.Place,RoadX,RoadZ);
 // the plaster: one cast's worth from the stock (TOWN-SHOPS: logged with the week's supplies)
 if(Casts.TestPlaster>=0)--Casts.TestPlaster;
 else if(!Field||!Field->UseFieldSupply(S47Cast::PlasterId)){Words=S47Cast::NoPlasterToast();return 0;}
 const int32 N=Casts.Pour(G,Src,Area,RoadX,RoadZ,WorldClock);
 if(N<=0)
 {
  // review: nothing poured, the plaster back in the stock
  if(Casts.TestPlaster>=0)++Casts.TestPlaster;else if(Field)Field->AddItem(S47Cast::PlasterId,1);
  Words=S47Cast::FullToast();return 0;
 }
 if(!Src.IsEmpty())SourceLink(Src,TEXT("trace"),FString::Printf(TEXT("cast.%d"),N));
 UE_LOG(LogS47PlasterCast,Display,TEXT("S47: plaster cast %d poured: %s (%s) at %s, source %s, sets at %s"),N,S47Cast::ShapeId(G.Shape),*G.Ref,*G.Place,Src.IsEmpty()?TEXT("none"):*Src,*S47Script::PlayerClock(WorldClock+S47Cast::CureSeconds));
 Words=S47Cast::PouredToast(G.Shape);
 Changed();
 return N;
}
bool FS47FreeformSession::LiftCast(int32 N,FString& Words)
{
 using namespace S47Cast;
 FS47PlasterCasts::FCast* C=Casts.Find(N);
 if(!C){Words.Reset();return false;}
 if(C->Stage==EStage::Spoilt){Words=SpoiltPrompt();return false;}
 if(C->Stage!=EStage::Setting)return false;
 if(!Casts.Cured(*C,WorldClock)){Words=NotYetToast(Casts.MinutesLeft(*C,WorldClock));return false;}
 Casts.Lift(N,WorldClock);
 const FString Key=FString::Printf(TEXT("cast.%d"),N);
 // COW-TRACKS-20261122: a hoof cast says it is the control, ordinary livestock
 RecordEvidence(Key,CastLine(N,C->Shape,C->Place,C->PouredAt,WorldClock,N+C->Night)+(Controls(C->Shape)?ControlNote():FString()));
 // COW-TRACKS-20261122: a clawed cast goes in the file of the unknown whose prints they are, its find tagged now if the player has
 // not looked at it yet (the ground's box, the night they were made)
 bool bFiledNow=false;
 if(FilesUnknown(C->Shape)&&!C->TagKey.IsEmpty()&&C->Who!=S47Dossier::EKind::None&&!Unknowns.HasTag(C->TagKey))
 {
  const FString TagKey=C->TagKey;const S47Dossier::EKind Who=C->Who;const int32 Night=C->Night;
  bFiledNow=TagEvidence(TagKey,Who,S47Dossier::EType::Ground,Night);
  C=Casts.Find(N); // (TagEvidence may have changed the session's lists; the register is the same, but ask again)
  if(!C)return false;
 }
 // the file: the find of these prints, if the player has found it (looked at it), with this source; never filed for them here
 if(!C->TagKey.IsEmpty())
 {
  if(Unknowns.HasTag(C->TagKey)&&!C->SourceId.IsEmpty()&&Unknowns.SourceOf(C->TagKey).IsEmpty())Unknowns.SetSource(C->TagKey,C->SourceId);
 }
 UE_LOG(LogS47PlasterCast,Display,TEXT("S47: plaster cast %d lifted (%s, source %s)%s"),N,ShapeId(C->Shape),C->SourceId.IsEmpty()?TEXT("none"):*C->SourceId,
  Controls(C->Shape)?TEXT(", filed as ordinary livestock (a control)"):bFiledNow?TEXT(", its find filed with its unknown now"):TEXT(""));
 // FELT-GAPS-20261205 (s47.field.CountAtSource): lifted at its source, the cast is that source's TOUCHED now, for its outcome (the night
 // may close before it reaches the shelf); the shelf still pays it under the source as before, and answers nothing twice
 if(!C->SourceId.IsEmpty()&&S47FieldQuestions::TieAtSource(*this,M,C->SourceId,Key,TEXT("cast")))
 {
  UE_LOG(LogS47PlasterCast,Display,TEXT("S47: plaster cast %d tied to source %s: its TOUCHED counts for its outcome"),N,*C->SourceId);
  C=Casts.Find(N);if(!C)return false;
 }
 Words=LiftedToast(N,C->Shape)+(Controls(C->Shape)?ControlNote():bFiledNow||(FilesUnknown(C->Shape)&&!C->TagKey.IsEmpty()&&Unknowns.HasTag(C->TagKey))?ClawFiledToast():FString());
 Changed();
 return true;
}
bool FS47FreeformSession::ShelveCast(FString& Words)
{
 using namespace S47Cast;
 Casts.BringIn(); // standing at the shelf, at SARO
 FS47PlasterCasts::FCast* C=Casts.NextToShelve();
 if(!C){Words=NoneToShelveToast();return false;}
 if(Casts.FreeSlot()<0){Words=ShelfFullToast();return false;}
 const int32 N=C->N;
 Casts.Shelve(N,WorldClock);
 C=Casts.Find(N);
 const FString Ref=C->SourceId.IsEmpty()?C->Ref:C->SourceId;
 EFieldPay Why=EFieldPay::Paid;
 // ECON-R3 hole (23 Nov): a control cast (the cows' hoof prints) names its own "cattle" source as it is poured, so it was always "close
 // work" and paid +$10 outside the cap every night for no risk. Risk pays (DECISIONS ECON-R3); a control carries none: no close work.
 const double CloseAt=Controls(C->Shape)&&CvControlCloseWork.GetValueOnGameThread()==0?-1.:C->PouredAt;
 const int32 Paid=EarnFieldFor(Pay,TEXT("plaster cast"),Ref,PayType,&Why,CloseAt);
 C->Paid=Paid;
 const int32 Code=Paid>0?Paid:Why==EFieldPay::Before?-1:-2;
 RecordEvidence(FString::Printf(TEXT("cast-shelf.%d"),N),ShelfLine(N,C->Shape,C->Place,Code));
 UE_LOG(LogS47PlasterCast,Display,TEXT("S47: plaster cast %d on the shelf, slot %d; paid %d for %s / %s"),N,C->Slot,Paid,*Ref,PayType);
 Words=ShelvedToast(N,C->Shape,Code);
 Changed();
 return true;
}
bool FS47FreeformSession::DiscardCast(FString& Words)
{
 // review: the oldest cast on the shelf taken down and thrown out, to make room (its notebook lines and its pay stay)
 FS47PlasterCasts::FCast* Old=nullptr;
 for(FS47PlasterCasts::FCast& C:Casts.Mutable())if(C.Stage==S47Cast::EStage::Shelved&&(!Old||C.ShelvedAt<Old->ShelvedAt))Old=&C;
 if(!Old){Words=S47Cast::NoneToShelveToast();return false;}
 const int32 N=Old->N;const S47Cast::EShape Shape=Old->Shape;
 RecordEvidence(FString::Printf(TEXT("cast-discard.%d"),N),S47Cast::DiscardToast(N,Shape));
 Casts.Mutable().RemoveAll([N](const FS47PlasterCasts::FCast& C){return C.N==N;});
 UE_LOG(LogS47PlasterCast,Display,TEXT("S47: plaster cast %d taken down off the shelf and thrown out"),N);
 Words=S47Cast::DiscardToast(N,Shape);
 Changed();
 return true;
}
int32 FS47FreeformSession::StepCasts()
{
 int32 Made=0;
 // review: a set cast never lifted is lost after two days out there; a spoilt one goes once its puddle would have gone
 TArray<FS47PlasterCasts::FCast>& All=Casts.Mutable();
 for(int32 I=All.Num()-1;I>=0;--I)
 {
  const FS47PlasterCasts::FCast& C=All[I];
  if(C.Stage==S47Cast::EStage::Setting&&WorldClock>=C.PouredAt+S47Cast::CureSeconds+S47Cast::LostAfter)
  {
   RecordEvidence(FString::Printf(TEXT("cast-lost.%d"),C.N),S47Cast::LostToast(C.N));
   UE_LOG(LogS47PlasterCast,Display,TEXT("S47: plaster cast %d never lifted, lost"),C.N);
   All.RemoveAt(I);++Made;
  }
  else if(C.Stage==S47Cast::EStage::Spoilt&&WorldClock>=S47Cast::SpoiltGoneAt(C.PouredAt,C.Until)){All.RemoveAt(I);++Made;}
 }
 for(FS47PlasterCasts::FCast& C:All)
 {
  if(C.Stage!=S47Cast::EStage::Setting)continue;
  const double To=FMath::Min(WorldClock,C.PouredAt+S47Cast::CureSeconds);
  const double Rain=To>C.PouredAt?RainIn(C.PouredAt,To):-1;
  if(!Casts.Spoil(C,WorldClock,Rain))continue;
  RecordEvidence(FString::Printf(TEXT("cast-spoilt.%d"),C.N),Rain>=0?S47Cast::SpoiltRainToast():S47Cast::SpoiltGoneToast());
  UE_LOG(LogS47PlasterCast,Display,TEXT("S47: plaster cast %d spoilt before it set (%s)"),C.N,Rain>=0?TEXT("rain"):TEXT("the print went"));
  ++Made;
 }
 if(Made>0)Changed();
 return Made;
}

bool FS47FreeformSession::PlasterCastSelfTest(TArray<FString>& Lines)
{
 using namespace S47Cast;
 bool bOk=FS47PlasterCasts::SelfTest(Lines);
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("PLASTER-CAST session: ")+Name);};
 const double Night3=2*86400.;
 FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.Casts.bSky=false;S.Casts.TestPlaster=2;
 S.WorldClock=Night3+23*3600.;S.DayNumber=3;
 const double From=Night3+22*3600.;
 const FString Lead=S.FieldSources.Ensure(3,TEXT("landing"),TEXT("the dry wash"),812,-1440,From,From+3600);
 FGround Pad;Pad.Ref=TEXT("landing_d3");Pad.Kind=TEXT("landing");Pad.Place=TEXT("the dry wash");Pad.Shape=EShape::Pad;Pad.At=FVector(5,0,5);Pad.Night=3;Pad.Until=Night3+40*3600.;
 FGround Slab=Pad;Slab.Ref=TEXT("grey_errand_d3");Slab.Kind=TEXT("grey_errand");Slab.Place=TEXT("SARO, by the garage door");Slab.bHard=true;
 FGround Old=Pad;Old.Ref=TEXT("landing_d1");Old.Night=1;Old.Until=Night3+1800;
 FString Words;
 const int32 Cash0=S.Budget();
 const bool bHard=S.PourCast(Slab,TEXT("saro"),0,0,Words)==0&&Words==ConcreteToast();
 const bool bGone=S.PourCast(Old,TEXT("road"),812,-1440,Words)==0&&Words==GoneToast();
 const int32 N=S.PourCast(Pad,TEXT("road"),820,-1440,Words);
 const FS47PlasterCasts::FCast* C=S.Casts.Find(N);
 Check(bHard&&bGone&&N==1&&C&&C->SourceId==Lead&&Words==PouredToast(EShape::Pad)&&S.Casts.TestPlaster==1&&S.FieldSources.Find(Lead)->Links.ContainsByPredicate([](const FS47FieldSources::FLink& L){return L.What==TEXT("trace")&&L.Ref==TEXT("cast.1");}),
  TEXT("not on concrete, not when the print is gone; poured with plaster from the stock at a source's place, it carries the source and the source a link to it"));
 const bool bSoft=!S.LiftCast(N,Words)&&Words.StartsWith(TEXT("Still soft. About 20 minutes"));
 S.WorldClock+=CureSeconds;
 const bool bLift=S.LiftCast(N,Words)&&Words==LiftedToast(1,EShape::Pad)&&S.HasFinding(TEXT("cast.1"))
  &&S.FindingText(TEXT("cast.1")).StartsWith(TEXT("CAST 1 / PRESSED MARK / THE DRY WASH / POURED 23:00, LIFTED 23:20."))&&S.Casts.Find(1)->Stage==EStage::Carried;
 Check(bSoft&&bLift,TEXT("the plaster sets in twenty minutes on the clock; lifted, the notebook has the cast with place, clocks and its form"));
 // a second print of the same place and night: its own cast, paid once
 FGround Print=Pad;Print.Ref=TEXT("road_tracks_d3");Print.Kind=TEXT("road_glimpse");Print.Shape=EShape::Tall;Print.TagKey=TEXT("road_tracks_d3");Print.Who=S47Dossier::EKind::Tall;
 // review: the cast files no find of its print the player has not looked at (the Pad's mark has none: nothing tagged); the one looked at gets its source
 const bool bUnseen=!S.Unknowns.HasTag(TEXT("road_tracks_d3"));
 S.TagEvidence(TEXT("road_tracks_d3"),S47Dossier::EKind::Tall,S47Dossier::EType::Ground,3); // as the look at the prints files it
 const int32 N2=S.PourCast(Print,TEXT("road"),816,-1438,Words);
 S.WorldClock+=CureSeconds;
 const bool bTwo=bUnseen&&N2==2&&S.LiftCast(N2,Words)&&S.Unknowns.HasTag(TEXT("road_tracks_d3"))&&S.Unknowns.SourceOf(TEXT("road_tracks_d3"))==Lead;
 const bool bNone=S.PourCast(Print,TEXT("road"),816,-1438,Words)==0&&Words==HadToast()&&S.PourCast(Old,TEXT("road"),812,-1440,Words)==0;
 FGround Third=Pad;Third.Ref=TEXT("cattle_ring_d3");Third.Shape=EShape::Hoof;
 const bool bEmpty=S.PlasterInStock()==0&&S.PourCast(Third,TEXT("road"),816,-1438,Words)==0&&Words==NoPlasterToast();
 Check(bTwo&&bNone&&bEmpty,TEXT("the print's find goes in its file with the source; a print is cast once; with no plaster in stock, none"));
 // at SARO: on the shelf, paid once a source and the kind "cast"
 const bool bShelf1=S.ShelveCast(Words)&&Words.EndsWith(FString::Printf(TEXT("Field allowance: $%d."),Pay))&&S.Casts.Find(1)->Slot==0;
 const bool bShelf2=S.ShelveCast(Words)&&Words.Contains(TEXT("already paid"))&&S.Casts.Find(2)->Paid==0&&!S.ShelveCast(Words)&&Words==NoneToShelveToast();
 Check(bShelf1&&bShelf2&&S.Budget()==Cash0+Pay+FirstKindPay+CloseWorkPay&&S.FieldPay.HasFirst(TEXT("landing"))&&S.FieldPaidFor(Lead,PayType)&&S.HasFinding(TEXT("cast-shelf.1")),TEXT("on the shelf a cast pays once a source and the kind cast (and $15 once for the first landing, LOOP-R2A); the second of the same place and night goes in the file, not in the allowance"));
 // the source's entry in its file has the casts
 const FString Entry=S.SourceEntry(Lead);
 Check(Entry.Contains(TEXT("CAST 1 / PRESSED MARK / ON THE SHELF AT SARO"))&&Entry.Contains(TEXT("CAST 2 / LONG NARROW PRINT"))&&S47Dossier::LintWords(TArray<FString>{Entry}).IsEmpty(),
  TEXT("the source's entry in the file lists its casts and where each is"));
 { // review: room. A full shelf gives way (the oldest thrown out); a set cast never lifted is lost after two days; a spoilt one goes
  FS47FreeformSession R(nullptr);R.Begin(S47J::Read(S47J::Write(S.Save())));R.TestLiveRules();R.Casts.bSky=false;R.Casts.TestPlaster=1;
  R.WorldClock=S.WorldClock;R.DayNumber=3;
  const bool bOut=R.DiscardCast(Words)&&R.Casts.OnShelf()==1&&!R.Casts.Find(1)&&R.HasFinding(TEXT("cast-discard.1"))&&R.FieldPaidFor(Lead,PayType);
  const int32 Left=R.PourCast(Third,TEXT("road"),816,-1438,Words);
  R.WorldClock+=CureSeconds+LostAfter-60;R.StepCasts();
  const bool bKept=Left>0&&R.Casts.Find(Left)!=nullptr;
  R.WorldClock+=120;R.StepCasts();
  Check(bOut&&bKept&&!R.Casts.Find(Left)&&!R.Casts.Has(Third.Ref)&&R.HasFinding(FString::Printf(TEXT("cast-lost.%d"),Left)),
   TEXT("review: the oldest cast on the shelf can be thrown out to make room (its pay stays); a set cast never lifted is lost after two days"));
  R.Stop();
 }
 // rain: before it set it is spoilt; since the night, the print is washed out
 {
  FS47FreeformSession W(nullptr);W.Begin(nullptr);W.TestLiveRules();W.Casts.bSky=false;W.Casts.TestPlaster=2;
  W.WorldClock=Night3+23*3600.;W.DayNumber=3;
  W.FieldSources.Ensure(3,TEXT("landing"),TEXT("the dry wash"),812,-1440,From,From+3600);
  const int32 Wet=W.PourCast(Pad,TEXT("road"),812,-1440,Words);
  W.Casts.RainSeen=W.WorldClock+300;W.WorldClock+=600;
  const bool bSpoilt=W.StepCasts()==1&&W.Casts.Find(Wet)->Stage==EStage::Spoilt&&!W.LiftCast(Wet,Words)&&W.HasFinding(FString::Printf(TEXT("cast-spoilt.%d"),Wet));
  const bool bWashed=W.PourCast(Print,TEXT("road"),812,-1440,Words)==0&&Words==WashedToast();
  // review: the spoilt cast does not hold its print (cast again were it still sharp), and its row goes with its puddle
  const bool bAgain=!W.Casts.Has(Pad.Ref);
  W.WorldClock=SpoiltGoneAt(W.Casts.Find(Wet)->PouredAt,W.Casts.Find(Wet)->Until)+1;W.StepCasts();
  const bool bCleared=!W.Casts.Find(Wet);
  // a Continue keeps the casts, the case and the rain; an older save has none
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));
  FS47FreeformSession Fresh(nullptr);Fresh.Begin(nullptr);
  Check(bSpoilt&&bWashed&&bAgain&&bCleared&&Back.Casts.OnShelf()==2&&Back.Casts.Find(1)->Slot==0&&Back.FieldPaidFor(Lead,PayType)&&Fresh.Casts.IsEmpty()&&!Fresh.Save()->HasField(TEXT("casts")),
   TEXT("rain before the plaster set spoils it, rain since the night washes the print out; the shelf survives a Continue, a new game has none"));
  W.Stop();Back.Stop();Fresh.Stop();
 }
 // COW-TRACKS-20261122: at the trough the cows' hoof print is cast beside the claw grooves in the mud. The hoof says it is the control
 // (ordinary livestock) in its notebook line, its toast and its row in the entry; the clawed one files the mud's find with its unknown
 // when lifted, looked at or not, and the source with it. Both kept by shape through a Continue.
 {
  FS47FreeformSession W(nullptr);W.Begin(nullptr);W.TestLiveRules();W.Casts.bSky=false;W.Casts.TestPlaster=2;
  W.WorldClock=Night3+23*3600.;W.DayNumber=3;
  const FString Water=W.FieldSources.Ensure(3,TEXT("pump"),TEXT("trough"),240,1740,From,From+3600);
  FGround Hoof=Pad;Hoof.Ref=TEXT("cow_trail_trough_d3");Hoof.Kind=TEXT("cattle");Hoof.Place=TEXT("the salt lick and trough");Hoof.Shape=EShape::Hoof;Hoof.Until=-1;
  FGround Claw=Hoof;Claw.Ref=TEXT("pump_grooves_d3");Claw.Kind=TEXT("pump");Claw.Shape=EShape::Claw;Claw.TagKey=TEXT("pump_mud_d3");Claw.Who=S47Dossier::EKind::Claws;Claw.At=FVector(6,0,5);
  const int32 H=W.PourCast(Hoof,TEXT("road"),241,1735,Words),K=W.PourCast(Claw,TEXT("road"),241,1735,Words);
  W.WorldClock+=CureSeconds;
  const bool bMudUnseen=!W.Unknowns.HasTag(TEXT("pump_mud_d3"));
  FString HoofWords,ClawWords;
  const bool bLifted=H==1&&K==2&&W.LiftCast(H,HoofWords)&&W.LiftCast(K,ClawWords)&&W.Casts.Find(1)->SourceId==Water&&W.Casts.Find(2)->SourceId==Water;
  const FString WaterEntry=W.SourceEntry(Water);
  const bool bOn=S47CowTracks::Enabled();
  const bool bControl=bOn?HoofWords==LiftedToast(1,EShape::Hoof)+ControlNote()&&W.FindingText(TEXT("cast.1")).EndsWith(ControlNote())&&WaterEntry.Contains(TEXT("CAST 1 / HOOF PRINT / ")+ControlRow())
   :HoofWords==LiftedToast(1,EShape::Hoof)&&!WaterEntry.Contains(ControlRow());
  const bool bFiled=!bOn||!S47Dossier::LaterOwn()||(bMudUnseen&&W.Unknowns.HasTag(TEXT("pump_mud_d3"))&&W.Unknowns.SourceOf(TEXT("pump_mud_d3"))==Water
   &&ClawWords==LiftedToast(2,EShape::Claw)+ClawFiledToast()&&WaterEntry.Contains(TEXT("CAST 2 / CLAWED PRINT / CARRIED"))&&!W.FindingText(TEXT("cast.2")).Contains(ControlNote()));
  FS47PlasterCasts Back;Back.Load(S47J::Read(S47J::Write(W.Casts.Save())));
  const bool bKept=Back.Find(1)&&Back.Find(1)->Shape==EShape::Hoof&&Back.Find(2)&&Back.Find(2)->Shape==EShape::Claw&&ShapeOfId(TEXT("claw"))==EShape::Claw&&FString(ShapeId(EShape::Claw))==TEXT("claw");
  Check(bLifted&&bControl&&bFiled&&bKept,TEXT("a hoof cast is filed as ordinary livestock, the control; a clawed cast goes in the file of its unknown with its source; both kept by shape"));
  W.Stop();
 }
 S.Stop();
 return bOk;
}

// ---------- the world's part ----------
namespace S47PlasterCastLocal
{
 struct FPick{TWeakObjectPtr<UStaticMeshComponent> C;int32 Node=-1;};
 struct FState
 {
  TWeakObjectPtr<US47Main> Main;
  TWeakObjectPtr<AS47Web> BuiltFor;
  FPick Ground,Shelf;
  TMap<int32,TWeakObjectPtr<UStaticMeshComponent>> Plaster; // a cast's white in the print or on the shelf
  bool bHere=false;S47Cast::FGround Here;int32 HereCast=0;
  double StepLast=-1e9;
  // FELT-0212 (s47.field.CastFeel): the casts said set here, and a lifted one lying by its print until (real seconds) with where it lies
  // (keyed by the cast's number and its pour clock, so a number used again in a new game or a load is a new cast; Seen: the casts met
  // since this state began, one already set at first sight is not said again)
  TMap<int32,double> SetSaid,Seen;TMap<int32,double> LiftShow;const FS47FreeformSession* For=nullptr;
  // -S47PlasterCastTest
  int32 Test=-2;double TestT=0,TestSince=0;int32 TestN=0,TestN2=0;bool bTestOk=true;FString TestRef;
 };
 TUniquePtr<FState>& State(){static TUniquePtr<FState> S;return S;}
 FS47FreeformSession* Session(US47Main* M){return M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;}

 UStaticMeshComponent* MakeMesh(AS47Web* W,const TCHAR* Shape,const FString& Name,uint32 Colour,bool bPick)
 {
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,Shape);
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  if(!Mesh||!Base||!W)return nullptr;
  auto* Mat=UMaterialInstanceDynamic::Create(Base,W);
  Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Colour));Mat->SetScalarParameterValue(TEXT("Roughness"),.92f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
  auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(*Name)));
  C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(W->GetRootComponent());C->SetStaticMesh(Mesh);C->SetMaterial(0,Mat);C->SetCastShadow(false);
  if(bPick)
  {
   // only the use trace answers it, and it is never drawn
   C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);C->SetHiddenInGame(true);
  }
  else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->RegisterComponent();
  return C;
 }
 void Colour(UStaticMeshComponent* C,uint32 Hex)
 {
  if(auto* Mid=C?Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)):nullptr)Mid->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Hex));
 }
 // A cast's own look: a round slab for a mark or a hoof, a long one for a foot.
 void PoseCast(UStaticMeshComponent* C,const FVector& At,S47Cast::EShape Shape,double Thick,double Yaw)
 {
  const bool bRound=Shape==S47Cast::EShape::Pad||Shape==S47Cast::EShape::Hoof;
  const FVector Size=bRound?FVector(.24,Thick,.24):Shape==S47Cast::EShape::Low?FVector(.17,Thick,.20):Shape==S47Cast::EShape::Claw?FVector(.22,Thick,.32):FVector(.12,Thick,Shape==S47Cast::EShape::Tall?.30:.24);
  const FVector U=S47Three::DirToUE(Size);
  C->SetWorldLocation(S47Three::ToUE(At+FVector(0,Thick*.5,0)));C->SetWorldRotation(FRotator(0,Yaw,0));
  C->SetWorldScale3D(FVector(FMath::Abs(U.X),FMath::Abs(U.Y),FMath::Abs(U.Z)));
 }
 void HideAll(FState& St)
 {
  for(auto& P:St.Plaster)if(UStaticMeshComponent* C=P.Value.Get())C->SetVisibility(false);
  for(FPick* P:{&St.Ground,&St.Shelf})if(UStaticMeshComponent* C=P->C.Get())C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  St.bHere=false;St.HereCast=0;
 }
 bool InSaro(US47Main* M){return M&&M->Web&&M->Web->IsLoaded()&&M->Web->Area()==TEXT("saro");}
 // The two things to use, once a scene: the ground here and the shelf.
 void BuildPicks(US47Main* M,FState& St)
 {
  if(St.BuiltFor==M->Web&&St.Ground.C.IsValid()&&St.Shelf.C.IsValid())return;
  St.BuiltFor=M->Web;St.Plaster.Reset();St.Ground=FPick();St.Shelf=FPick();
  AS47Web* W=M->Web.Get();
  const TWeakObjectPtr<US47Main> Weak=M;
  for(int32 I=0;I<2;++I)
  {
   const bool bShelf=I==1;
   const FString Id=bShelf?TEXT("ff:cast:shelf"):TEXT("ff:cast:ground");
   UStaticMeshComponent* C=MakeMesh(W,TEXT("/Engine/BasicShapes/Cube.Cube"),bShelf?TEXT("S47PlasterShelfPick"):TEXT("S47PlasterGroundPick"),0xffffff,true);
   if(!C)continue;
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   const int32 Node=W->AdoptNode(C,INDEX_NONE,bShelf?TEXT("S47PlasterShelfPick"):TEXT("S47PlasterGroundPick"));
   if(Node<0){C->DestroyComponent();continue;}
   W->MarkUsable(Node,Id);
   (bShelf?St.Shelf:St.Ground)=FPick{C,Node};
   FS47Interactable It;It.Id=Id;It.Object=W->ObjAt(Node);It.Range=bShelf?2.4:S47Cast::ReachM+.4;
   It.Label=[Weak,bShelf]()->FString
   {
    US47Main* Mm=Weak.Get();FS47FreeformSession* F=Session(Mm);TUniquePtr<FState>& P=State();
    if(!F||!P||!F->SourcesLive())return FString();
    if(bShelf)
    {
     if(!S47SaroSave::InStation(Mm))return FString();
     for(const FS47PlasterCasts::FCast& C:F->Casts.All())if(C.Stage==S47Cast::EStage::Carried||C.Stage==S47Cast::EStage::AtSaro)return F->Casts.FreeSlot()<0?S47Cast::DiscardPrompt():S47Cast::ShelfPrompt(C.N);
     const int32 On=F->Casts.OnShelf();
     return On>0?S47Cast::ShelfLook(On):FString();
    }
    if(P->HereCast>0)
    {
     const FS47PlasterCasts::FCast* C=F->Casts.Find(P->HereCast);
     if(!C)return FString();
     if(C->Stage==S47Cast::EStage::Spoilt)return S47Cast::SpoiltPrompt();
     return F->Casts.Cured(*C,F->Clock())?S47Cast::SetPrompt():S47Cast::SettingPrompt(F->Casts.MinutesLeft(*C,F->Clock()));
    }
    if(!P->bHere)return FString();
    // review: rain due before plaster poured now would set
    return F->RainIn(F->Clock(),F->Clock()+S47Cast::CureSeconds)>=0?S47Cast::GroundPrompt(P->Here.Shape)+S47Cast::RainComing():S47Cast::GroundPrompt(P->Here.Shape);
   };
   It.Use=[Weak,bShelf]
   {
    US47Main* Mm=Weak.Get();FS47FreeformSession* F=Session(Mm);TUniquePtr<FState>& P=State();
    if(!F||!P||!F->SourcesLive())return;
    FString Words;
    if(bShelf){F->Casts.BringIn();if(F->Casts.NextToShelve()&&F->Casts.FreeSlot()<0)F->DiscardCast(Words);else F->ShelveCast(Words);}
    else if(P->HereCast>0)
    {
     const int32 N=P->HereCast;
     // FELT-0212 (s47.field.CastFeel): the lift breaks the ground with a thud, the newspaper rustles; turned over it shows how deep it went
     if(F->LiftCast(N,Words)&&S47FieldQuestions::CastFeel())if(const FS47PlasterCasts::FCast* C=F->Casts.Find(N))
     {
      Words+=S47Cast::DepthLine(C->Shape);
      P->LiftShow.Add(N,FPlatformTime::Seconds()+14.); // (a lift shows for seconds; reset with the state on a new game)
      if(Mm->Audio){FS47Sound T;T.Gain=.5f;T.Rate=.75f;T.At=C->At;Mm->Audio->Sfx(TEXT("thudSoft"),T);FS47Sound R;R.Gain=.3f;R.When=.35f;R.At=C->At;Mm->Audio->Sfx(TEXT("paper0"),R);}
      S47Rumble::Pulse(Mm,.45f,.2f,S47Rumble::Thump); // FELT-0212
     }
    }
    else if(P->bHere)
    {
     FVector2D Road(0,0);
     if(F->EventPlaces)F->EventPlaces->PlayerRoad(Road);
     const S47Cast::FGround Here=P->Here;
     // FELT-0212 (s47.field.CastFeel): the pour is heard, and a tap of the can
     if(F->PourCast(Here,Mm->Web?Mm->Web->Area():FString(),Road.X,Road.Y,Words)>0&&S47FieldQuestions::CastFeel()&&Mm->Audio)
     {
      Mm->Audio->PourThree(TOptional<FVector>(Here.At));
      FS47Sound Can;Can.Gain=.25f;Can.When=1.7f;Can.At=Here.At;Mm->Audio->Sfx(TEXT("metalTap"),Can);
     }
    }
    if(Mm->UI&&!Words.IsEmpty())Mm->UI->Toast(Words,5.f);
    if(!Words.IsEmpty())Mm->RequestAutosave();
   };
   It.Examine=[]{return FString();}; // review: never a closer look of its own, so it does not take the ring's, the cattle's or the marks'
   M->Inter->Add(It);
  }
  UE_LOG(LogS47PlasterCast,Display,TEXT("S47: plaster cast: the ground's and the shelf's use built in this scene"));
 }
 UStaticMeshComponent* PlasterOf(US47Main* M,FState& St,const FS47PlasterCasts::FCast& C)
 {
  if(UStaticMeshComponent* P=St.Plaster.FindRef(C.N).Get())return P;
  const bool bRound=C.Shape==S47Cast::EShape::Pad||C.Shape==S47Cast::EShape::Hoof;
  UStaticMeshComponent* P=MakeMesh(M->Web.Get(),bRound?TEXT("/Engine/BasicShapes/Cylinder.Cylinder"):TEXT("/Engine/BasicShapes/Cube.Cube"),FString::Printf(TEXT("S47PlasterCast%d"),C.N),0xd8d3c8,false);
  if(P)St.Plaster.Add(C.N,P);
  return P;
 }
 // The shelf's tier under a slot: a short trace down onto it (the export's own shelf), else the tier's height as measured.
 FVector OnShelf(US47Main* M,int32 Slot)
 {
  const FVector Want=S47Cast::ShelfSlot(Slot);
  FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PlasterShelf),true);
  if(M->Web->GetWorld()&&M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(Want+FVector(0,.3,0)),S47Three::ToUE(Want-FVector(0,.15,0)),ECC_Visibility,Q))
   return S47Three::ToThree(Hit.ImpactPoint);
  return Want;
 }

 void StepTest(US47Main* M,FState& St,FS47FreeformSession* F,double Dt);
}

void S47PlasterCast::GroundHere(US47Main* M,TArray<S47Cast::FGround>& Out)
{
 Out.Reset();
 FS47FreeformSession* F=S47PlasterCastLocal::Session(M);
 if(!F||!M->Web||!M->Web->IsLoaded()||!M->Player)return;
 if(S47PlasterCastLocal::InSaro(M))S47GreyErrand::CastGround(M,Out);
 if(F->Happenings)F->Happenings->CastGround(Out);
 if(F->FarmSite)F->FarmSite->CastGround(Out);
 // COW-TRACKS-20261122: the cows' trails by the herd and at the waters, and the claw trail up out of the arroyo
 S47CowTracks::CastGround(M,Out);
 S47MissedPrints::CastGround(M,Out); // MISSED-PRINTS-20261205 (N-46): the prints of what the player did not see
 if(S47CowTracks::Enabled()&&F->Director&&F->Director->Mission())if(const FS47MissionArroyo* A=F->Director->Mission()->ArroyoMission())A->CastGround(Out);
 const FVector Me(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 Out.RemoveAll([&Me](const S47Cast::FGround& G){return G.Ref.IsEmpty()||G.Shape==S47Cast::EShape::None||G.At.ContainsNaN()||FMath::Abs(G.At.Y-Me.Y)>2.;});
 Out.Sort([&Me](const S47Cast::FGround& A,const S47Cast::FGround& B){return FVector2D::DistSquared(FVector2D(A.At.X,A.At.Z),FVector2D(Me.X,Me.Z))<FVector2D::DistSquared(FVector2D(B.At.X,B.At.Z),FVector2D(Me.X,Me.Z));});
}

void S47PlasterCast::Update(US47Main* M)
{
 using namespace S47PlasterCastLocal;
 TUniquePtr<FState>& Ptr=State();
 if(Ptr&&Ptr->Main.Get()!=M)Ptr.Reset();
 FS47FreeformSession* F=Session(M);
 // -S47PlasterCastTest is a command-line (developer) run: it asks for the real rules itself, never on a Story night
 if(F&&!F->SourcesLive()&&FParse::Param(FCommandLine::Get(),TEXT("S47PlasterCastTest")))F->TestLiveRules();
 S47CowTracks::Update(M); // COW-TRACKS-20261122: the cows' trails near the player (it hides them itself outside a live game)
 const bool bLive=F&&F->SourcesLive()&&M->Web&&M->Web->IsLoaded()&&M->Player&&M->Inter;
 if(!bLive){if(Ptr)HideAll(*Ptr);return;}
 if(!Ptr){Ptr=MakeUnique<FState>();Ptr->Main=M;}
 FState& St=*Ptr;
 BuildPicks(M,St);
 const double Clock=F->Clock();
 const FString Area=M->Web->Area();
 // rain on the world now (a shower, F10's too) is noted for the prints and the plaster
 if(S47Weather::Live().bOn&&S47Weather::Live().Rain>=S47Cast::RainWash)F->Casts.RainSeen=Clock;
 if(FMath::Abs(Clock-St.StepLast)>=10.){St.StepLast=Clock;F->StepCasts();}
 if(S47SaroSave::InStation(M))F->Casts.BringIn();
 // what is here: a cast of the player's in the ground first, then the nearest print or mark
 const FVector Me(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const bool bOnFoot=!(M->World&&M->World->bDriving);
 St.HereCast=0;St.bHere=false;
 FVector PickAt=FVector::ZeroVector;
 if(bOnFoot)
 {
  if(FS47PlasterCasts::FCast* C=F->Casts.SettingNear(Area,Me,S47Cast::ReachM+1.5)){St.HereCast=C->N;PickAt=C->At;}
  else
  {
   TArray<S47Cast::FGround> Here;if(F->PlasterInStock()>0)GroundHere(M,Here);
   if(!Here.IsEmpty()&&FVector2D::Distance(FVector2D(Here[0].At.X,Here[0].At.Z),FVector2D(Me.X,Me.Z))<=S47Cast::ReachM+1.5){St.bHere=true;St.Here=Here[0];PickAt=Here[0].At;}
  }
 }
 if(UStaticMeshComponent* P=St.Ground.C.Get())
 {
  const bool bOn=St.HereCast>0||(St.bHere&&F->PlasterInStock()>0);
  P->SetCollisionEnabled(bOn?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
  if(bOn){P->SetWorldLocation(S47Three::ToUE(PickAt+FVector(0,.1,0)));P->SetWorldScale3D(FVector(.4,.4,.1));}
 }
 const bool bSaro=InSaro(M);
 if(UStaticMeshComponent* P=St.Shelf.C.Get())
 {
  P->SetCollisionEnabled(bSaro?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
  if(bSaro)
  {
   P->SetWorldLocation(S47Three::ToUE(S47Cast::ShelfFront()));
   const FVector U=S47Three::DirToUE(FVector(.55,.75,1.25));P->SetWorldScale3D(FVector(FMath::Abs(U.X),FMath::Abs(U.Y),FMath::Abs(U.Z)));
  }
 }
 // the plaster: white in the print while it sets (paler as it does), a puddle when spoilt (until the print would have gone), on the
 // shelf once it is put there
 TSet<int32> Shown;
 const bool bFeel=S47FieldQuestions::CastFeel();
 if(St.For!=F||F->Casts.All().IsEmpty()){St.For=F;St.SetSaid.Reset();St.Seen.Reset();St.LiftShow.Reset();} // FELT-0212: a new game or a load starts its own
 for(const FS47PlasterCasts::FCast& C:F->Casts.All())
 {
  if(bFeel)
  {
   // FELT-0212: first met (a load, a new game) already set: said before, or not this player's moment now
   const double* Was=St.Seen.Find(C.N);
   if(!Was||*Was!=C.PouredAt)
   {
    St.Seen.Add(C.N,C.PouredAt);St.SetSaid.Remove(C.N);St.LiftShow.Remove(C.N);
    if(C.Stage!=S47Cast::EStage::Setting||F->Casts.Cured(C,Clock))St.SetSaid.Add(C.N,C.PouredAt);
   }
  }
  bool bShow=false;FVector At=C.At;double Thick=.03,Yaw=FMath::Fmod(C.N*67.,360.);uint32 Hex=0xeeeae2;
  if(C.Stage==S47Cast::EStage::Setting&&C.Area==Area)
  {
   bShow=true;const double K=FMath::Clamp((Clock-C.PouredAt)/S47Cast::CureSeconds,0.,1.);
   Hex=K>=1?0xf2efe8:K>.5?0xe2ded5:0xcfcac0;Thick=.02;
   if(bFeel)
   {
    // FELT-0212: the surface dries from wet grey to white over the twenty minutes and stands up a little as it does; set, it is said
    Hex=S47Cast::SettingHex(K);Thick=.012+.01*K;
    if(K>=1&&!(St.SetSaid.Contains(C.N)&&St.SetSaid[C.N]==C.PouredAt)&&FVector2D::Distance(FVector2D(C.At.X,C.At.Z),FVector2D(Me.X,Me.Z))<30.)
    {
     St.SetSaid.Add(C.N,C.PouredAt);
     if(M->UI)M->UI->Toast(S47Cast::SetToast(C.N),4.f);
     if(M->Audio){FS47Sound T;T.Gain=.3f;T.Rate=1.25f;T.At=C.At;M->Audio->Sfx(TEXT("click"),T);}
    }
   }
  }
  else if(bFeel&&C.Stage==S47Cast::EStage::Carried&&C.Area==Area&&St.LiftShow.FindRef(C.N)>FPlatformTime::Seconds())
  {
   // FELT-0212: lifted, it lies turned over beside the print a while, standing as high as the print was deep
   bShow=true;At=C.At+FVector(.38,0,.12);Thick=S47Cast::DepthOf(C.Shape)+.02;Hex=0xf4f1ea;Yaw+=180;
  }
  else if(C.Stage==S47Cast::EStage::Spoilt&&C.Area==Area&&Clock<S47Cast::SpoiltGoneAt(C.PouredAt,C.Until)){bShow=true;Hex=0xb9b4aa;Thick=.008;}
  else if(C.Stage==S47Cast::EStage::Shelved&&bSaro){bShow=true;At=OnShelf(M,C.Slot);Thick=.045;Yaw=90;}
  if(!bShow)continue;
  if(UStaticMeshComponent* P=PlasterOf(M,St,C)){Colour(P,Hex);PoseCast(P,At,C.Shape,Thick,Yaw);P->SetVisibility(true);Shown.Add(C.N);}
 }
 for(auto& P:St.Plaster)if(!Shown.Contains(P.Key))if(UStaticMeshComponent* C=P.Value.Get())C->SetVisibility(false);
 StepTest(M,St,F,FApp::GetDeltaTime());
}

// ---------- -S47PlasterCastTest ----------
void S47PlasterCastLocal::StepTest(US47Main* M,FState& St,FS47FreeformSession* F,double Dt)
{
 if(St.Test==-2)St.Test=FParse::Param(FCommandLine::Get(),TEXT("S47PlasterCastTest"))?0:-1;
 if(St.Test<0||St.Test>=9)return;
 St.TestT+=FMath::Max(0.,Dt);
 const auto Say=[&St](bool bGood,const TCHAR* What){St.bTestOk&=bGood;UE_LOG(LogS47PlasterCast,Display,TEXT("S47: plaster cast test %s: %s"),bGood?TEXT("PASS"):TEXT("FAIL"),What);};
 const auto End=[&St]{St.Test=9;UE_LOG(LogS47PlasterCast,Display,TEXT("S47: plaster cast test %s"),St.bTestOk?TEXT("PASS"):TEXT("FAIL"));FPlatformMisc::RequestExitWithStatus(false,St.bTestOk?0:1);};
 FString Words;
 FVector2D Road(0,0);
 if(F->EventPlaces)F->EventPlaces->PlayerRoad(Road);
 switch(St.Test)
 {
  case 0:
  {
   // a Freeform game on foot, its world built: a print at the player's feet (the test's own, as a hook would give it)
   if(St.TestT<3.)return;
   F->Casts.bSky=false; // the day's weather is not this test's: a shower would spoil it at random
   if(F->Field&&F->PlasterInStock()<2)F->Field->AddItem(S47Cast::PlasterId,2);
   const int32 Have=F->PlasterInStock();
   S47Cast::FGround G;G.Night=FS47FreeformSession::NightOf(F->Clock());G.Ref=FString::Printf(TEXT("devtest_d%d"),G.Night);G.Kind=TEXT("grey_errand");G.Place=TEXT("the test print");
   G.Shape=S47Cast::EShape::Small;G.Until=F->Clock()+6*3600.;
   G.At=FVector(M->Player->Pos.X-FMath::Sin(M->Player->Yaw)*1.2,M->Player->FloorY,M->Player->Pos.Z-FMath::Cos(M->Player->Yaw)*1.2);
   St.TestRef=G.Ref;
   St.TestN=F->PourCast(G,M->Web->Area(),Road.X,Road.Y,Words);
   const FS47PlasterCasts::FCast* C=F->Casts.Find(St.TestN);
   Say(St.TestN>0&&C&&C->Stage==S47Cast::EStage::Setting&&F->PlasterInStock()==Have-1&&!C->SourceId.IsEmpty(),TEXT("poured at the player's feet with one cast of plaster from the stock, with a field source"));
   if(St.TestN<=0){UE_LOG(LogS47PlasterCast,Display,TEXT("S47: plaster cast test: %s"),*Words);End();return;}
   St.Test=1;St.TestSince=St.TestT;return;
  }
  case 1:
  {
   if(St.TestT-St.TestSince<2.)return;
   const UStaticMeshComponent* P=St.Plaster.FindRef(St.TestN).Get();
   Say(P&&P->IsVisible(),TEXT("the white plaster lies in the print while it sets"));
   const bool bSoft=!F->LiftCast(St.TestN,Words)&&Words.StartsWith(TEXT("Still soft"));
   F->TestAdvance(S47Cast::CureSeconds-60.);
   const bool bStill=!F->LiftCast(St.TestN,Words);
   F->TestAdvance(90.);
   Say(bSoft&&bStill&&F->LiftCast(St.TestN,Words),TEXT("not liftable before twenty minutes on the clock, then lifted"));
   const FString Key=FString::Printf(TEXT("cast.%d"),St.TestN);
   const FS47PlasterCasts::FCast* C=F->Casts.Find(St.TestN);
   const FS47FieldSources::FSource* Src=C?F->FieldSources.Find(C->SourceId):nullptr;
   Say(F->HasFinding(Key)&&F->FindingText(Key).Contains(TEXT("THE TEST PRINT"))&&Src&&Src->Links.ContainsByPredicate([&Key](const FS47FieldSources::FLink& L){return L.Ref==Key;}),
    TEXT("the notebook has the cast with its place and clocks; its source links to it"));
   St.Test=2;St.TestSince=St.TestT;return;
  }
  case 2:
  {
   // a second print of the same place and night, then both to the shelf: paid once
   const FS47PlasterCasts::FCast* First=F->Casts.Find(St.TestN);
   if(!First){Say(false,TEXT("the first cast is kept"));End();return;}
   S47Cast::FGround G;G.Night=First->Night;G.Ref=St.TestRef+TEXT("b");G.Kind=TEXT("grey_errand");G.Place=TEXT("the test print");
   G.Shape=S47Cast::EShape::Pad;G.At=First->At+FVector(.6,0,0);
   const FString FirstSrc=First->SourceId;
   St.TestN2=F->PourCast(G,M->Web->Area(),Road.X,Road.Y,Words);
   F->TestAdvance(S47Cast::CureSeconds+30.);
   const bool bTwo=St.TestN2>0&&F->LiftCast(St.TestN2,Words)&&F->Casts.Find(St.TestN2)->SourceId==FirstSrc;
   F->Casts.BringIn();
   const int32 Cash=F->Budget(),Firsts=F->FirstKindsPaid(); // LOOP-R2A-20261116: the first of its kind pays outside the allowance
   const bool bFirst=F->ShelveCast(Words);const int32 Paid1=F->Casts.Find(St.TestN)->Paid;
   const bool bSecond=bTwo&&F->ShelveCast(Words);const int32 Paid2=bTwo?F->Casts.Find(St.TestN2)->Paid:-1;
   // ECON-R3-20261117: the first cast was poured while its source was live (from when it was first met), so its shelf pay brings close
   // work with it, CloseWorkPay outside the allowance, once (the second, paid before, brings none); the shelf self-test counts it too
   const FS47PlasterCasts::FCast* C1=F->Casts.Find(St.TestN);const FS47FieldSources::FSource* Src=F->FieldSources.Find(FirstSrc);
   const int32 Close=C1&&Src&&FS47FreeformSession::CloseWork(Src->From,Src->Until,C1->PouredAt,false)?int32(FS47FreeformSession::CloseWorkPay):0;
   UE_LOG(LogS47PlasterCast,Display,TEXT("S47: plaster cast test: shelf pay %d then %d, close work %d (budget %d -> %d)"),Paid1,Paid2,Close,Cash,F->Budget());
   Say(bTwo&&bFirst&&bSecond&&Paid1>=0&&Paid2==0&&F->Budget()==Cash+Paid1+Close+(F->FirstKindsPaid()-Firsts)&&F->FieldPaidFor(FirstSrc,S47Cast::PayType),TEXT("both on the shelf; the source and the kind cast paid once, close work with the first"));
   St.Test=3;St.TestSince=St.TestT;return;
  }
  case 3:
  {
   if(St.TestT-St.TestSince<1.)return;
   FS47PlasterCasts Back;Back.Load(S47J::Read(S47J::Write(F->Casts.Save())));
   const FS47PlasterCasts::FCast* A=Back.Find(St.TestN);const FS47PlasterCasts::FCast* B=Back.Find(St.TestN2);
   Say(A&&B&&A->Stage==S47Cast::EStage::Shelved&&B->Stage==S47Cast::EStage::Shelved&&A->Slot!=B->Slot,TEXT("the shelf survives a save round trip"));
   const FString Entry=A?F->SourceEntry(A->SourceId):FString();
   Say(Entry.Contains(FString::Printf(TEXT("CAST %d"),St.TestN))&&S47Dossier::LintWords(TArray<FString>{Entry}).IsEmpty(),TEXT("the source's entry lists the casts"));
   End();return;
  }
  default:return;
 }
}
