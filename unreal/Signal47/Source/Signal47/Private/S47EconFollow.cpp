#include "S47EconFollow.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47FieldLife.h"
#include "S47Freeform.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47Openings.h"
#include "S47Truck.h"
#include "S47UI.h"
#include "S47World.h"
#include "CoreGlobals.h"
#include "HAL/IConsoleManager.h"
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47EconFollow, Log, All);

// ECON-FOLLOW-20261122: see S47EconFollow.h.
namespace S47EconFollowLocal
{
 TAutoConsoleVariable<int32> CvWinch(TEXT("s47.econ.FollowWinch"),S47EconFollow::DefaultOn,TEXT("ECON-FOLLOW-20261122: the electric winch on the truck's bumper, a week-3 buy at OPS ($95) that gets a stuck truck out of sand or mud in six minutes, and the mud round the stock tank and the trough it weaves with. 1 on, 0 as before (no winch on the stores list, no mud)."));
 TAutoConsoleVariable<int32> CvWorkLights(TEXT("s47.econ.FollowWorkLights"),S47EconFollow::DefaultOn,TEXT("ECON-FOLLOW-20261122: the work lights on the truck's roll bar, a week-2 buy at OPS ($35), switched in the cab, lighting the ground all round the truck and seen from far off. 1 on, 0 as before (not on the stores list, never lit)."));
 TAutoConsoleVariable<int32> CvCardTime(TEXT("s47.econ.FollowCardTime"),S47EconFollow::DefaultOn,TEXT("ECON-FOLLOW-20261122: each card's write-up at the desk takes 20 minutes of the night's clock, besides the take. 1 on, 0 as before."));
 const TCHAR* const LightsKit=TEXT("truck_worklights");
 bool Dark(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H>=18||H<6;}
}

bool S47EconFollow::Winch(){return S47EconFollowLocal::CvWinch.GetValueOnAnyThread()!=0;}
bool S47EconFollow::WorkLights(){return S47EconFollowLocal::CvWorkLights.GetValueOnAnyThread()!=0;}
bool S47EconFollow::CardTime(){return S47EconFollowLocal::CvCardTime.GetValueOnAnyThread()!=0;}

double S47EconFollow::CardDeskSeconds(bool bOn,bool bTraining){return bOn&&!bTraining?CardMinutes*60.:0.;}

FString S47EconFollow::CardTimeLine(double Seconds,double ClockAfter)
{
 if(!(Seconds>0)||!FMath::IsFinite(ClockAfter))return FString();
 const int32 S=int32(FMath::Fmod(FMath::Max(0.,ClockAfter),86400.));
 const int32 Min=FMath::RoundToInt(Seconds/60.);
 return FString::Printf(TEXT(" Writing it up took %d minutes at the desk; the clock says %02d:%02d."),Min,S/3600,(S/60)%60);
}

bool S47EconFollow::RoofLitTonight(const FS47FreeformSession& F,int32 Night)
{
 return (F.TruckLamp&&F.TruckLamp->LitTonight(Night))||(F.WorkLights&&F.WorkLights->LitTonight(Night));
}

bool S47EconFollow::InRing(const FVector& Truck,const FVector& Feet)
{
 return FVector2D(Feet.X-Truck.X,Feet.Z-Truck.Z).SizeSquared()<=WorkReach*WorkReach;
}

bool S47EconFollow::StandsLit(const US47Main* M,const FVector& Feet)
{
 FVector At;
 return M&&M->IsFreeform()&&M->Freeform&&M->Freeform->WorkLights&&M->Freeform->WorkLights->LitAt(At)&&InRing(At,Feet);
}

// ---------- the work lights ----------
bool FS47WorkLights::Owned() const
{
 static const FString Id(S47EconFollowLocal::LightsKit); // (made once: asked every frame)
 return S47EconFollow::WorkLights()&&M&&M->Freeform&&M->Freeform->HasKit(Id);
}

FS47Truck* FS47WorkLights::Active() const
{
 if(!M||!IsValid(M->World)||M->World->bCommuteVehicle)return nullptr;
 return M->World->bDriving?M->World->CabTruck():M->World->TruckHere();
}

bool FS47WorkLights::LitAt(FVector& Out) const
{
 if(!Lit())return false;
 const FS47Truck* T=Active();
 if(!T||!T->IsValid()||!T->WorkLampsBurning())return false; // (burning: shown, and the electrics up)
 Out=T->Position;return true;
}

void FS47WorkLights::Begin()
{
 bOn=false;bTold=false;LitNight=WordNight=0;LitFor=0;
 // The key, once: through the session, so that a new one finds it too (as the field recorder's).
 if(M&&!M->Keys.ContainsByPredicate([](const US47Main::FKeyHandler& K){return K.Action==FName(TEXT("worklights"));}))
 {
  US47Main* Owner=M;
  M->OnAction(TEXT("worklights"),[Owner]{return IsValid(Owner)&&Owner->IsFreeform()&&Owner->Freeform&&Owner->Freeform->WorkLights&&Owner->Freeform->WorkLights->Toggle();});
 }
}

void FS47WorkLights::Stop()
{
 bOn=false;LitFor=0;
 // (as the outfit's: at exit or in the purge the world and its trucks may already be gone)
 if(!M||IsEngineExitRequested()||IsGarbageCollecting()||!IsValid(M)||M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)||!IsValid(M->World))return;
 Fit(false);
}

void FS47WorkLights::Fit(bool bLit)
{
 if(!M||!IsValid(M->World))return;
 FS47Truck* const Lit=bLit?Active():nullptr;
 // every copy of the player's truck this world has out; only the one where it stands burns (cheap while nothing changes)
 for(FS47Truck* T:{M->World->CabTruck(),M->World->TruckHere(),M->World->SaroTruck()})if(T)T->SetWorkLamps(T==Lit);
}

bool FS47WorkLights::Toggle()
{
 if(!Owned()||!M||!IsValid(M->World)||!M->World->bDriving||M->World->bCommuteVehicle)return false;
 bOn=!bOn;
 if(M->Audio)M->Audio->Sfx(TEXT("switch"),FS47Sound{.Gain=.5f});
 if(M->UI)M->UI->Toast(bOn?TEXT("Work lights on. The ground lit all round the truck, thirty feet out."):TEXT("Work lights off."),2.5f);
 UE_LOG(LogS47EconFollow,Display,TEXT("S47: work lights %s"),bOn?TEXT("on"):TEXT("off"));
 Fit(Lit());
 return true;
}

void FS47WorkLights::Step(double Dt)
{
 if(!M||!M->Freeform||!IsValid(M->World)||!FMath::IsFinite(Dt)||Dt<0)return;
 FS47FreeformSession& F=*M->Freeform;
 const bool bOwned=Owned();
 if(!bOwned)bOn=false; // (the switch off, or nothing fitted: dark)
 Fit(bOn&&bOwned);
 // Said once a session, the first time in the cab with them fitted in the dark: the key, what they do, and that they are seen.
 if(bOwned&&!bTold&&M->World->bDriving&&S47EconFollowLocal::Dark(F.Clock())&&M->UI&&!M->ModalOpen())
 {
  bTold=true;
  M->UI->Toast(FString::Printf(TEXT("Work lights on the roll bar: %s in the cab. They light the ground all round the truck, and anything out there can see them."),*S47Keys::Said(TEXT("worklights"))),6);
 }
 // Only while a lamp actually burns where the truck stands (LitAt): switched on but dark (the truck parked in another area, the commute
 // car, a flat battery) is not seen, leans no night's draws and is not said.
 FVector At;
 if(!LitAt(At)||!F.RulesLive()||F.Held()){LitFor=0;return;}
 const double Hour=FMath::Fmod(FMath::Max(0.,F.Clock()),86400.)/3600.;
 if(!FS47Attention::WarnHours(Hour)){LitFor=0;return;}
 // In the dark they are seen: the night's draws lean toward the lit truck (RoofLitTonight), and their attention rises while they burn.
 const int32 Night=FS47FreeformSession::NightOf(F.Clock());
 if(LitNight!=Night){LitNight=Night;UE_LOG(LogS47EconFollow,Display,TEXT("S47: work lights lit on night %d: the night's draws lean their way"),Night);}
 if(F.Attention)F.Attention->Add(S47EconFollow::WorkLightsPerSec*Dt,TEXT("the work lights burning in the dark"));
 LitFor+=Dt;
 if(WordNight!=Night&&LitFor>=S47EconFollow::WorkWordAfter&&M->UI&&!M->ModalOpen())
 {
  WordNight=Night;
  M->UI->Thought(TEXT("Those work lights are the brightest thing for miles. Anything out there knows exactly where the truck is."),5.f);
 }
}

// ---------- the self-test ----------
bool S47EconFollow::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s econ follow: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 IConsoleManager& Con=IConsoleManager::Get();
 IConsoleVariable* CvW=Con.FindConsoleVariable(TEXT("s47.econ.FollowWinch"));
 IConsoleVariable* CvL=Con.FindConsoleVariable(TEXT("s47.econ.FollowWorkLights"));
 IConsoleVariable* CvC=Con.FindConsoleVariable(TEXT("s47.econ.FollowCardTime"));
 Check(CvW&&CvL&&CvC&&DefaultOn==1,TEXT("the three switches are there, on by default (the recommended answers, for Tom's question sheet)"));
 // ---- the offers: where they stand on the stores list and what they cost against the $0 to $150 week ----
 const FS47KitOffer* W=FS47Openings::Def(TEXT("truck_winch"));
 const FS47KitOffer* L=FS47Openings::Def(TEXT("truck_worklights"));
 const FS47KitOffer* Lamps=FS47Openings::Def(TEXT("truck_lamps"));
 int32 LateCheapest=100000,LateDearest=0;
 for(const FS47KitOffer& O:FS47Openings::DefsFor(false,false))if(O.Week>=3&&!FS47Openings::CameraKit(O.Id)){LateCheapest=FMath::Min(LateCheapest,O.Price);LateDearest=FMath::Max(LateDearest,O.Price);}
 const int32 Tow=FS47TruckCare::TowFeeFor(1e7);
 Check(W&&W->Week==3&&W->Price>=LateCheapest&&W->Price<=LateDearest&&W->Price<=150&&W->Price>Tow&&W->Price<=2*Tow&&FString(FS47Openings::Kind(W->Id))==TEXT("TRUCK")&&!FS47Openings::ByMail(W->Id)&&!FS47Openings::InTown(W->Id),
  FString::Printf(TEXT("the winch is a dear truck upgrade at OPS from week 3: $%d, within the late list's $%d to $%d, inside a careful week's $0 to $150, dearer than one county tow ($%d) and no dearer than two"),W?W->Price:0,LateCheapest,LateDearest,Tow));
 Check(L&&Lamps&&L->Week==2&&L->Price>=20&&L->Price<=Lamps->Price&&FString(FS47Openings::Kind(L->Id))==TEXT("TRUCK")&&!FS47Openings::ByMail(L->Id)&&!FS47Openings::InTown(L->Id),
  FString::Printf(TEXT("the work lights are a truck upgrade at OPS from week 2: $%d, no dearer than the driving lamps ($%d)"),L?L->Price:0,Lamps?Lamps->Price:0));
 {
  const auto Has=[](const TArray<FS47KitOffer>& List,const TCHAR* Id){return List.ContainsByPredicate([Id](const FS47KitOffer& O){return FCString::Strcmp(O.Id,Id)==0;});};
  const TArray<FS47KitOffer>& None=FS47Openings::DefsFor(false,false);const TArray<FS47KitOffer>& Both=FS47Openings::DefsFor(true,true);
  const TArray<FS47KitOffer>& OnlyW=FS47Openings::DefsFor(true,false);const TArray<FS47KitOffer>& OnlyL=FS47Openings::DefsFor(false,true);
  Check(None.Num()+2==Both.Num()&&!Has(None,TEXT("truck_winch"))&&!Has(None,TEXT("truck_worklights"))&&Has(Both,TEXT("truck_winch"))&&Has(Both,TEXT("truck_worklights"))
   &&Has(OnlyW,TEXT("truck_winch"))&&!Has(OnlyW,TEXT("truck_worklights"))&&Has(OnlyL,TEXT("truck_worklights"))&&!Has(OnlyL,TEXT("truck_winch"))&&FS47Openings::Defs().Num()==FS47Openings::DefsFor(Winch(),WorkLights()).Num(),
   TEXT("each stands on the stores list only while its switch is on; with both off the list is as it was"));
  // ---- old saves: none in one from before; one bought is kept by name with its switch off, not offered nor sold, and saved again ----
  FS47FreeformSession S(nullptr);S.Begin(nullptr);
  const bool bNone=!S.HasKit(TEXT("truck_winch"))&&!S.HasKit(TEXT("truck_worklights"));
  const S47J::FObj Saved=S.Save();S.Stop();
  S47J::Set(Saved,TEXT("kit"),TArray<FString>{TEXT("truck_winch"),TEXT("truck_worklights")});
  const int32 WasW=CvW?CvW->GetInt():1,WasL=CvL?CvL->GetInt():1;
  if(CvW)CvW->Set(0,ECVF_SetByCode);
  if(CvL)CvL->Set(0,ECVF_SetByCode);
  FS47FreeformSession Off(nullptr);Off.Begin(S47J::Read(S47J::Write(Saved)));
  const bool bKept=Off.HasKit(TEXT("truck_winch"))&&Off.HasKit(TEXT("truck_worklights"));
  const bool bShut=!Off.KitWaits(TEXT("truck_winch")).IsEmpty()&&!Off.KitWaits(TEXT("truck_worklights")).IsEmpty()&&!Has(FS47Openings::Defs(),TEXT("truck_winch"))&&!Has(FS47Openings::Defs(),TEXT("truck_worklights"))
   &&!Off.BuyKit(TEXT("truck_winch"))&&(!Off.WorkLights||!Off.WorkLights->Owned());
  const TArray<FString> Again=S47J::Strs(Off.Save(),TEXT("kit"));Off.Stop();
  if(CvW)CvW->Set(WasW,ECVF_SetByCode);
  if(CvL)CvL->Set(WasL,ECVF_SetByCode);
  Check(bNone&&bKept&&bShut&&Again.Contains(TEXT("truck_winch"))&&Again.Contains(TEXT("truck_worklights")),
   TEXT("an older save has neither; one bought is kept by name with the switches off, though not on the list, not for sale and dark, and is saved again"));
 }
 {
  // ---- when they open: the work lights from day 8 and the winch from day 15 (the surplus sale), each with a field record ----
  FS47FreeformSession S(nullptr);S.Begin(nullptr);
  const bool bShutFirst=!S.KitWaits(TEXT("truck_winch")).IsEmpty()&&!S.KitWaits(TEXT("truck_worklights")).IsEmpty();
  S.TestAdvance(7*86400.);
  const bool bWantsField=!S.KitWaits(TEXT("truck_worklights")).IsEmpty();
  S.RecordEvidence(TEXT("place_tank"),TEXT("ECON-FOLLOW self-test: a field record"));
  const bool bLights=S.KitWaits(TEXT("truck_worklights")).IsEmpty()==WorkLights()&&!S.KitWaits(TEXT("truck_winch")).IsEmpty();
  S.TestAdvance(7*86400.);
  const bool bWinch=S.KitWaits(TEXT("truck_winch")).IsEmpty()==Winch()&&S.Day()==15;
  S.Stop();
  Check(bShutFirst&&bWantsField&&bLights&&bWinch,TEXT("the work lights open on day 8 and the winch on day 15, each once a field record is kept out on the land"));
 }
 // ---- the work lights: seen, and how much ----
 {
  const double Night=2700,NightHours=11; // a night's real seconds (19:00 to 06:00) and its hours
  Check(WorkLightsPerSec<FS47Attention::GenPerSec&&WorkLightsPerSec*Night>=FS47Attention::SabotageAt&&WorkLightsPerSec*Night<FS47Attention::VisitAt&&WorkLightsPerSec*Night/NightHours<FS47Attention::TellAt,
   FString::Printf(TEXT("the work lights are seen: an hour of the night burning adds %.1f to their attention, a whole night %.0f (sabotage at %.0f, never a visit by themselves); less than the generator heard"),WorkLightsPerSec*Night/NightHours,WorkLightsPerSec*Night,FS47Attention::SabotageAt));
  Check(InRing(FVector(10,0,20),FVector(10+8,3,20))&&InRing(FVector(10,0,20),FVector(10,0,20-6))&&!InRing(FVector(10,0,20),FVector(10+12,0,20))&&!InRing(FVector(0,0,0),FVector(7,0,7)),TEXT("a player within thirty feet of the lit truck stands in its light, one past it does not"));
  FS47WorkLights None(nullptr);None.Begin();
  FS47FreeformSession S(nullptr);S.Begin(nullptr);
  Check(!None.Owned()&&!None.Lit()&&!None.Toggle()&&!None.On()&&!None.LitTonight(1)&&!RoofLitTonight(S,1)&&!StandsLit(nullptr,FVector::ZeroVector),TEXT("without them nothing is lit, the switch does nothing and no night leans their way"));
  S.Stop();
 }
 // ---- the card's time at the desk ----
 Check(CardDeskSeconds(true,false)==CardMinutes*60.&&CardMinutes==20&&CardDeskSeconds(true,true)==0&&CardDeskSeconds(false,false)==0&&3*CardDeskSeconds(true,false)==3600.,
  TEXT("each card's write-up takes 20 minutes of the clock: three an evening take an hour of the night's eleven; none for the first shift's card, none with the switch off"));
 {
  const FString Line=CardTimeLine(1200,23*3600.+40*60.),Late=CardTimeLine(1200,86400.+30*60.);
  Check(Line.Contains(TEXT("20 minutes"))&&Line.Contains(TEXT("23:40"))&&Late.Contains(TEXT("00:30"))&&CardTimeLine(0,23*3600.).IsEmpty(),FString::Printf(TEXT("the desk line says it: \"%s\""),*Line));
 }
 // ---- the winch and the mud (the rest in the truck care's own test) ----
 Check(WinchMinutes<FS47TruckCare::RopeDigMinutes&&FS47TruckCare::RopeDigMinutes<FS47TruckCare::DigMinutes&&WinchLoud>1&&WinchLoud<=2,TEXT("the winch is the quickest way out (six minutes against the come-along's ten and the spade's twenty-five), and loud"));
 {
  const S47Keys::FAction* Key=S47Keys::Find(TEXT("worklights"));
  Check(Key&&Key->Default[0]==EKeys::L&&Key->Group==TEXT("In the truck"),TEXT("the work-lights key is L in the truck, rebindable in Settings"));
 }
 return OK;
}
