#include "S47WeekCaseChurch.h"
#include "S47CaseShot.h"
#include "S47DreadHaunt.h" // DREAD-SETS-20261202 (s47.horror.SetsQuiet)
#include "S47Audio.h"
#include "S47CalicheAccess.h"
#include "S47CaseTokens.h"
#include "S47Convent.h"
#include "S47EventPlaces.h"
#include "S47Feedback.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformCases.h"
#include "S47FreeformDirector.h"
#include "S47FarmSite.h"
#include "S47Happenings.h"
#include "S47HighwayUfo.h"
#include "S47LoudSlots.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightTally.h"
#include "S47NightRhythm.h"
#include "S47NightTiers.h"
#include "S47Omen.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Rhythm.h"
#include "S47Script.h"
#include "S47ScriptPlayer.h"
#include "S47ShedSound.h"
#include "S47Sneak.h"
#include "S47SpineBeats.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47WeekChurch,Log,All);

// PLAN-CHECK-3: the week's case in week two, at the church. See S47WeekCaseChurch.h. The machine is the shed's (FS47WeekCase::StepState);
// the hours are the week-three case's (by the tiers); here are only its place, its sounds, its looks and its words. Dale's lines go
// over the walkie as text (no recording has them), one at a time; with no set to hear them, a slip by the phone at SARO.
static constexpr int32 WeekCase2Default=1;
static TAutoConsoleVariable<int32> CVarWeekCase2(TEXT("s47.week.Case2"),WeekCase2Default,TEXT("PLAN-CHECK-3 (UKESAKER §2, week two): 1 the week's case in week two at the church in Caliche (one night of 9 to 12 from the seed, clear of week two's big night and the spine's nights): the bell with nobody at the rope, the altar's lamp, a carrier in the nave, knocking at the sacristy's back door, the door going in and a search of the church past three places to hide (low and dark), ways out A to E as the shed's. 0 = as before: week two has no case."),ECVF_Default);

namespace S47Hap
{
 bool Clean(const FString& Text);
 FString ClockText(double Clock);
}
namespace S47WeekChurch
{
 constexpr uint32 SaltNight=0x57433231u,SaltAuto=0x57433232u,SaltLen=0x57433233u,SaltLook=0x57433234u;
 const TCHAR* const SoundKey=TEXT("weekcase-church");
 const TCHAR* const OmenId=TEXT("weekcase:church");
 // Review (2 Dec, Tom's rule: Dale is voiced, never a new unrecorded line in his name): what he says on the set is only his own
 // recorded takes (Narrative/DaleVoice/catalog.json), word for word, so that they play voiced; everything else of the case is paper
 // (a note by the phone or in the log at SARO), in plain office words with no caption in his name.
 struct FTake { const TCHAR* Id; const TCHAR* Text; };
 const FTake Takes[]={
  {TEXT("FF_WEEK_NightCall"),TEXT("It's there again. Same bearing.")},
  {TEXT("FF_WEEK_MorningC_1"),TEXT("You stayed. You hid, and you drove when it let you. I did not think you had it in you.")},
  {TEXT("FF_WALKIE_hours"),TEXT("You sound wrong. Both times are in the log? Good. Tonight you stay in the building. Dale out.")},
  {TEXT("FF_WALKIE_hail"),TEXT("SARO night, this is Dale. Come in.")},
  {TEXT("FF_WEEK_HailAgain"),TEXT("SARO night. Pick up. My needle is doing it again.")},
  {TEXT("FF_WEEK_HailGiveUp"),TEXT("Fine. Do not answer. Out.")},
  {TEXT("FF_WALKIE_place_door_1"),TEXT("Something at the door, you do not open it to look. You stay in and you write the hour. Out.")},
  {TEXT("FF_EVENT_attention_hint_dale_2"),TEXT("If one comes close, kill the lamp and hold still. The small ones look right past you. Over.")}};
 const TCHAR* Take(const TCHAR* Id){for(const FTake& T:Takes)if(FCString::Strcmp(T.Id,Id)==0)return T.Text;return TEXT("");}
 // The morning before: where and when, never what. A typed line in the night log (paper, at SARO).
 const TCHAR* const HookNote=TEXT("OPS LOG / A typed line under the night's entries: \"Array bearing on the church in Caliche after midnight, the last two nights, a few minutes each time. Expected again tomorrow night.\"");
 const TCHAR* NightCall(){return Take(TEXT("FF_WEEK_NightCall"));}
 const TCHAR* const NightDesk=TEXT("WALKIE / From the set on the desk, a voice, flat: \"It's there again. Same bearing.\"");
 // The mornings: C and E his own takes; every way out also has its note by the phone (the only word where his take does not fit).
 const TCHAR* const NoteA=TEXT("PHONE MESSAGE / Caliche, the church: the back door of the sacristy found broken in this morning, and the bell rope tied off high, out of reach. The caller asked whether the station heard the bell. Nobody from the station was there.");
 const TCHAR* const NoteB=TEXT("OPS LOG / Array, last night: a burst a few minutes after the station truck left the church in Caliche.");
 const TCHAR* const NoteC=TEXT("OPS LOG / Array, last night: a burst in the same minute the back door of the church in Caliche went in. The operator was inside.");
 const TCHAR* const NoteD=TEXT("MOTOR POOL / The station truck is standing in front of the church in Caliche. Fetch it in daylight: the morning goes on it.");
 const TCHAR* const NoteE=TEXT("OPS LOG / The station log for last night has a gap of several hours, from the church in Caliche on.");
 const TCHAR* const FindingA=TEXT("The church in Caliche, as it was reported to SARO: the back door of the sacristy broken in, and the bell rope tied off high, out of anyone's reach. I was not there.");
 const TCHAR* HailFirst(){return Take(TEXT("FF_WALKIE_hail"));}
 const TCHAR* HailAgain(){return Take(TEXT("FF_WEEK_HailAgain"));}
 const TCHAR* HailGiveUp(){return Take(TEXT("FF_WEEK_HailGiveUp"));}
 // Church ending lines (FS47WeekCase::CloseCase asks EndingFor here for "church"): text only, as the shed's.
 const TCHAR* const NightRecord=TEXT("The church in Caliche after midnight: the bell rang with nobody at the rope, candles burning on the altar that nobody was there to light, and a carrier in the nave, steady, from nowhere I could find.");
 const TCHAR* const NightToast=TEXT("The bell, and nobody at the rope. Candles on the altar. You note the minute.");
 const TCHAR* const PewRecord=TEXT("The church in Caliche, after the back door went in: the dust on the back pew wiped in the shape of somebody sitting, the size of a child, and the bell rope pulled up and tied off high under the gable, out of anyone's reach.");
 const TCHAR* const PewToast=TEXT("The back pew. The dust on it is wiped where somebody sat. And the bell rope is tied off high, out of reach.");
 const TCHAR* const TraceB=TEXT("The church in the mirror as I drove off: the candles on the altar, and the bell going once more with nobody at the rope. The array logged a burst a few minutes after.");
 const TCHAR* const TraceC=TEXT("I was in the church when the back door went in, low between the pews while it looked. The array logged a burst in the same minute.");
 const TCHAR* const TraceD=TEXT("Walking home from the church in the dark: the bell once behind me, a long way back, and nobody on the road when I turned. The truck is still standing in town.");
 const TCHAR* const TraceE=TEXT("The church: I came to on the step of the front door, my things beside me, and hours of the night I cannot account for.");
 FString Dale(const FString& Text){return FString(TEXT("DALE"))+TEXT(": ")+Text;}
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("weekcase_church_%s_d%d"),What,Night);}
 double Pace(const US47Main* M){return M&&M->Freeform&&M->Freeform->Director?FMath::Max(1.,M->Freeform->Director->TestPaceNow()):1.;}
 double DayHour(double NightHour){return FMath::Fmod(NightHour,24.);}
 // The church's places to hide (S47Convent.h: "out of sight: behind the altar screen, behind the sacristy's curtains, between the
 // pews"), church metres, each with its two ways out.
 const S47ChurchCase::FHide HideList[]={
  {TEXT("screen"),TEXT("behind the altar screen"),11.15,-1.1,TEXT("front"),TEXT("back")},
  {TEXT("curtain"),TEXT("the sacristy's curtains"),13.3,1.5,TEXT("back"),TEXT("front")},
  {TEXT("pews"),TEXT("between the back pews"),2.86,2.9,TEXT("front"),TEXT("back")}};
 // The words of the whole-word and part bans (the happenings' and week cases' list).
 const TCHAR* const BannedWords[]={TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("ford"),TEXT("colour")};
 const TCHAR* const BannedParts[]={TEXT("47"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("silhouette"),TEXT("cable"),TEXT("thermos"),TEXT("the event")};
 bool Word(const FString& L,const TCHAR* W)
 {
  const int32 N=FCString::Strlen(W);
  for(int32 At=L.Find(W,ESearchCase::IgnoreCase);At!=INDEX_NONE;At=L.Find(W,ESearchCase::IgnoreCase,ESearchDir::FromStart,At+1))
   if((At==0||!FChar::IsAlpha(L[At-1]))&&(At+N>=L.Len()||!FChar::IsAlpha(L[At+N])))return true;
  return false;
 }
 // Back pew seated silhouette (pewS0 at x 2.23, z 2.25 in church metres), visible from the nave/entrance until approached or the beat ends.
 constexpr double PewX=2.23,PewZ=2.25,PewVanishM=1.8,PewBeatSeconds=2.4;
 constexpr float PewScale=0.74f;
 bool PewFigureVisible(bool bOn,FS47WeekCase::EPhase Phase,bool bPewSaid,double PewAt,double Paced,double DistToPew)
 {
  if(!bOn||Phase!=FS47WeekCase::EPhase::Phase1)return false;
  if(DistToPew>=0.&&DistToPew<PewVanishM)return false;
  if(!bPewSaid)return true;
  return PewAt>=0.&&(Paced-PewAt)<=PewBeatSeconds;
 }
 struct FPewFigure
 {
  TWeakObjectPtr<USceneComponent> Root;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
  TWeakObjectPtr<AS47Web> BuiltOn;
  bool bFailed=false;
 };
 TMap<const FS47WeekCaseChurch*,FPewFigure>& PewFigures(){static TMap<const FS47WeekCaseChurch*,FPewFigure> Map;return Map;}
 void ClearPewFigure(const FS47WeekCaseChurch* Owner)
 {
  FPewFigure* Fig=PewFigures().Find(Owner);
  if(!Fig)return;
  if(!IsEngineExitRequested()&&!GExitPurge&&!IsGarbageCollecting())
  {
   for(const TWeakObjectPtr<UStaticMeshComponent>& P:Fig->Parts)if(UStaticMeshComponent* C=P.Get();IsValid(C))C->DestroyComponent();
   if(USceneComponent* R=Fig->Root.Get();IsValid(R))R->DestroyComponent();
  }
  PewFigures().Remove(Owner);
 }
 bool BuildPewFigure(FPewFigure& Fig,AS47Web* Web)
 {
  if(Fig.Root.IsValid()&&Fig.BuiltOn.Get()==Web)return true;
  if(Fig.bFailed||!Web||!Web->IsLoaded()||!Web->GetRootComponent())return false;
  auto LoadSc02=[](const TCHAR* Name){return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Signal47/HorrorSC02/%s.%s"),Name,Name),nullptr,LOAD_NoWarn|LOAD_Quiet);};
  UStaticMesh* TorsoMesh=LoadSc02(TEXT("SM_SC02_PaleTorso"));
  UStaticMesh* HeadMesh=LoadSc02(TEXT("SM_SC02_PaleHead"));
  UStaticMesh* UpperArmMesh=LoadSc02(TEXT("SM_SC02_PaleUpperArm"));
  UStaticMesh* LowerArmMesh=LoadSc02(TEXT("SM_SC02_PaleLowerArm"));
  UStaticMesh* ThighMesh=LoadSc02(TEXT("SM_SC02_PaleThigh"));
  UStaticMesh* ShinMesh=LoadSc02(TEXT("SM_SC02_PaleShin"));
  UStaticMesh* SphereMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"),nullptr,LOAD_NoWarn|LOAD_Quiet);
  UStaticMesh* CylMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),nullptr,LOAD_NoWarn|LOAD_Quiet);
  const bool bHumanParts=TorsoMesh&&HeadMesh&&UpperArmMesh&&LowerArmMesh&&ThighMesh&&ShinMesh;
  if(!bHumanParts&&(!SphereMesh||!CylMesh)){Fig.bFailed=true;return false;}
  USceneComponent* Root=NewObject<USceneComponent>(Web,MakeUniqueObjectName(Web,USceneComponent::StaticClass(),TEXT("S47ChurchPewFigureRoot")));
  Root->SetMobility(EComponentMobility::Movable);
  Root->SetupAttachment(Web->GetRootComponent());
  Root->RegisterComponent();
  UMaterialInterface* BaseMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"),nullptr,LOAD_NoWarn|LOAD_Quiet);
  UMaterialInstanceDynamic* DarkMat=BaseMat?UMaterialInstanceDynamic::Create(BaseMat,Root):nullptr;
  if(DarkMat){DarkMat->SetVectorParameterValue(TEXT("Color"),FLinearColor(0.015f,0.015f,0.02f));DarkMat->SetScalarParameterValue(TEXT("Roughness"),0.95f);}
  auto AddPart=[&](const TCHAR* Tag,UStaticMesh* Mesh,USceneComponent* Parent,const FVector& At,const FRotator& Rot,const FVector& Scale)
  {
   UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Web,MakeUniqueObjectName(Web,UStaticMeshComponent::StaticClass(),Tag));
   C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Parent);C->SetStaticMesh(Mesh);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetGenerateOverlapEvents(false);
   C->SetCastShadow(true);C->SetReceivesDecals(false);
   if(DarkMat)C->SetMaterial(0,DarkMat);
   C->SetRelativeLocation(At);C->SetRelativeRotation(Rot);C->SetRelativeScale3D(Scale);
   C->RegisterComponent();
   Fig.Parts.Add(C);
   return C;
  };
  if(bHumanParts)
  {
   const FVector One(1,1,1),Mirror(1,-1,1);
   UStaticMeshComponent* Torso=AddPart(TEXT("S47PewTorso"),TorsoMesh,Root,FVector(0,0,58),FRotator(-8,0,0),One);
   AddPart(TEXT("S47PewHead"),HeadMesh,Torso,FVector(7.2,0,68),FRotator(12,-10,0),One);
   UStaticMeshComponent* ArmL=AddPart(TEXT("S47PewArmL"),UpperArmMesh,Torso,FVector(4.6,-21,58),FRotator(24,0,0),One);
   AddPart(TEXT("S47PewForeL"),LowerArmMesh,ArmL,FVector(0,0,-36),FRotator(52,0,0),One);
   UStaticMeshComponent* ArmR=AddPart(TEXT("S47PewArmR"),UpperArmMesh,Torso,FVector(4.6,21,58),FRotator(24,0,0),Mirror);
   AddPart(TEXT("S47PewForeR"),LowerArmMesh,ArmR,FVector(0,0,-36),FRotator(52,0,0),One);
   UStaticMeshComponent* ThighL=AddPart(TEXT("S47PewThighL"),ThighMesh,Root,FVector(0,-10,58),FRotator(86,0,0),One);
   AddPart(TEXT("S47PewShinL"),ShinMesh,ThighL,FVector(0,0,-49),FRotator(-86,0,0),One);
   UStaticMeshComponent* ThighR=AddPart(TEXT("S47PewThighR"),ThighMesh,Root,FVector(0,10,58),FRotator(86,0,0),Mirror);
   AddPart(TEXT("S47PewShinR"),ShinMesh,ThighR,FVector(0,0,-49),FRotator(-86,0,0),One);
  }
  else
  {
   AddPart(TEXT("S47PewTorso"),CylMesh,Root,FVector(0,0,86),FRotator(-8,0,0),FVector(0.28,0.34,0.58));
   AddPart(TEXT("S47PewHead"),SphereMesh,Root,FVector(6,0,126),FRotator::ZeroRotator,FVector(0.22,0.20,0.25));
   AddPart(TEXT("S47PewLap"),CylMesh,Root,FVector(18,0,58),FRotator(86,0,0),FVector(0.24,0.28,0.40));
  }
  Fig.Root=Root;Fig.BuiltOn=Web;
  Root->SetVisibility(false,true);
  return true;
 }
 void UpdatePewFigure(const FS47WeekCaseChurch* Owner,US47Main* Main,const FVector& SeatThree,bool bShow)
 {
  if(!bShow)
  {
   if(FPewFigure* Existing=PewFigures().Find(Owner);Existing&&Existing->Root.IsValid())Existing->Root->SetVisibility(false,true);
   return;
  }
  if(!Main||!Main->Web||!Main->Web->IsLoaded())return;
  FPewFigure& Fig=PewFigures().FindOrAdd(Owner);
  if(Fig.BuiltOn.IsValid()&&Fig.BuiltOn.Get()!=Main->Web.Get()){ClearPewFigure(Owner);FPewFigure& Fresh=PewFigures().FindOrAdd(Owner);if(!BuildPewFigure(Fresh,Main->Web.Get()))return;}
  else if(!Fig.Root.IsValid()&&!BuildPewFigure(Fig,Main->Web.Get()))return;
  FPewFigure* Active=PewFigures().Find(Owner);
  if(Active&&Active->Root.IsValid())
  {
   Active->Root->SetWorldLocationAndRotation(S47Three::ToUE(SeatThree),FRotator(0,0,0));
   Active->Root->SetWorldScale3D(FVector(PewScale));
   Active->Root->SetVisibility(true,true);
  }
 }
}

// ---------------------------------------------------------------- the pure part
bool S47ChurchCase::On(){return CVarWeekCase2.GetValueOnAnyThread()!=0;}
TConstArrayView<S47ChurchCase::FHide> S47ChurchCase::Hides(){return MakeArrayView(S47WeekChurch::HideList);}
bool S47ChurchCase::Inside(double X,double Z)
{
 // the nave (inside its walls' middle planes, 0 to 12 by 9) and the sacristy behind it (12 to 15, 4.5 wide)
 return (X>0.2&&X<11.8&&FMath::Abs(Z)<4.3)||(X>=11.8&&X<14.8&&FMath::Abs(Z)<2.05);
}
int32 S47ChurchCase::HideAt(double X,double Z)
{
 int32 Best=-1;double BestD=InReach;
 const TConstArrayView<FHide> All=Hides();
 for(int32 I=0;I<All.Num();++I){const double D=FVector2D::Distance(FVector2D(X,Z),FVector2D(All[I].X,All[I].Z));if(D<=BestD){BestD=D;Best=I;}}
 return Best;
}
TArray<int32> S47ChurchCase::LookOrder(int32 Seed)
{
 TArray<int32> Left;for(int32 I=0;I<Hides().Num();++I)Left.Add(I);
 TArray<int32> Out;Out.Add(-1);
 int32 K=0;
 while(Left.Num())
 {
  const int32 Pick=FMath::Clamp(int32(FS47NightRhythm::Roll(Seed,100+K,S47WeekChurch::SaltLook)*Left.Num()),0,Left.Num()-1);
  Out.Add(Left[Pick]);Left.RemoveAt(Pick);++K;
 }
 return Out;
}
double S47ChurchCase::LookTime(int32 I){return FirstLook+LookGap*double(FMath::Max(0,I));}
double S47ChurchCase::GiveUpTime(){return LookTime(Hides().Num())+GiveUpAfter;}
bool S47ChurchCase::LookFinds(int32 Looked,int32 PlayerHide,bool bInside,bool bLowDark)
{
 if(!bInside||bLowDark)return false;
 return PlayerHide<0||PlayerHide==Looked;
}
FString S47ChurchCase::BreachThought(){return TEXT("Get down. Behind the screen, the curtains, the back pews. No lamp.");}
const TCHAR* S47ChurchCase::ThoughtPew(){return TEXT("Somebody is sitting in the back pew.");}
const TCHAR* S47ChurchCase::ThoughtPewGone(){return TEXT("No. Nobody. Only the dust on the seat, wiped.");}
const TCHAR* S47ChurchCase::ThoughtKnock(){return TEXT("Knocking. At the back, behind the altar.");}
const TCHAR* S47ChurchCase::ThoughtPassed(){return TEXT("It looked right at me. And went on.");}
const TCHAR* S47ChurchCase::ThoughtSeen(){return TEXT("It has me. Out. Out of a door, now.");}
const TCHAR* S47ChurchCase::ThoughtGaveUp(){return TEXT("Quiet. It has gone back out the way it came.");}
const TCHAR* S47ChurchCase::ThoughtDoorNow(){return TEXT("The door. Now.");}
bool S47ChurchCase::FrontNearer(double X,double Z){return FVector2D::Distance(FVector2D(X,Z),FVector2D(0.,0.))<=FVector2D::Distance(FVector2D(X,Z),FVector2D(15.,0.));}
bool S47ChurchCase::WordsClean(const FString& Text,FString* OutWhich)
{
 const FString L=Text.ToLower();
 for(const TCHAR* W:S47WeekChurch::BannedWords)if(S47WeekChurch::Word(L,W)){if(OutWhich)*OutWhich=W;return false;}
 for(const TCHAR* P:S47WeekChurch::BannedParts)if(L.Contains(P)){if(OutWhich)*OutWhich=P;return false;}
 return true;
}

// ---------------------------------------------------------------- the plan
bool FS47WeekCaseChurch::SpineNight(int32 Night)
{
 for(const S47SpineBeats::FBeat& B:S47SpineBeats::All())if(B.Night==Night)return true;
 return false;
}
int32 FS47WeekCaseChurch::PlanNight(int32 Seed,int32 BigNight,int32 AvoidNight,int32 MinNight)
{
 const int32 Lo=FMath::Max(FirstNight,MinNight);
 TArray<int32> Best,Clear,NotOn;
 for(int32 N=Lo;N<=LastNight;++N)
 {
  if(N==AvoidNight||(BigNight>0&&N==BigNight))continue;
  NotOn.Add(N);
  if(BigNight>0&&FMath::Abs(N-BigNight)<BigClear)continue;
  Clear.Add(N);
  if(!SpineNight(N))Best.Add(N);
 }
 const TArray<int32>& From=Best.Num()?Best:Clear.Num()?Clear:NotOn;
 if(From.IsEmpty())return 0;
 return From[FMath::Clamp(int32(FS47NightRhythm::Roll(Seed,FirstNight,S47WeekChurch::SaltNight)*From.Num()),0,From.Num()-1)];
}
FS47WeekCase::FPlan FS47WeekCaseChurch::PlanFor(int32 Seed,int32 Night)
{
 FS47WeekCase::FPlan P;
 P.Night=Night;
 const int32 N=FMath::Max(1,Night);
 P.Phase1Auto=270.+60.*double(FS47NightRhythm::Roll(Seed,N,S47WeekChurch::SaltAuto));
 P.Phase2Len=80.+20.*double(FS47NightRhythm::Roll(Seed,N,S47WeekChurch::SaltLen));
 P.Rhythm=0;
 const double Glimpse=S47NightTiers::GlimpseHour(N);
 P.ArriveAt=FMath::Max(Glimpse,FS47WeekCase::AfterStory-P.Phase1Auto*UsualRate/3600.);P.CallAt=P.ArriveAt-.5;P.CallUntil=P.ArriveAt+.5;
 return P;
}
int32 FS47WeekCaseChurch::AnchorFor(int32 PlannedNight,int32 Night)
{
 if(PlannedNight>0)return PlannedNight-2;
 return Night>LastNight?-1:0;
}
bool FS47WeekCaseChurch::TierLets(double NightHour,double InRate,const FS47WeekCase::FPlan& P,int32 Night)
{
 const double R=FMath::Clamp(InRate,0.,600.);
 const double Breach=NightHour+FMath::Clamp(P.Phase2Len,30.,150.)*R/3600.;
 return S47NightTiers::Allows(ES47Allowed::Full,S47WeekChurch::DayHour(FMath::Min(Breach,31.9)),Night);
}
S47J::FObj FS47WeekCaseChurch::SaveState(const FS47WeekCase::FState& St,int32 InPlanned)
{
 S47J::FObj O=FS47WeekCase::SaveState(St);
 if(InPlanned<=0&&St.Phase!=EPhase::Done)return O;
 if(!O.IsValid())O=S47J::New();
 if(!O->HasField(TEXT("phase")))S47J::Set(O,TEXT("phase"),FS47WeekCase::PhaseName(FS47WeekCase::SavedPhase(St)));
 if(InPlanned>0)S47J::Set(O,TEXT("plan"),InPlanned);
 return O;
}
void FS47WeekCaseChurch::LoadState(const S47J::FObj& O,FS47WeekCase::FState& St,int32& OutPlanned)
{
 St=FS47WeekCase::LoadState(O);OutPlanned=0;
 if(!O.IsValid())return;
 OutPlanned=FMath::Clamp(S47J::Int(O,TEXT("plan")),0,LastNight);
}

// ---------------------------------------------------------------- asked by everyone else
bool FS47WeekCaseChurch::Holds(const US47Main* M)
{
 const FS47FreeformSession* F=M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;
 return F&&F->WeekChurch&&F->WeekChurch->HoldsGround();
}
bool FS47WeekCaseChurch::HoldsPlace(const US47Main* M)
{
 const FS47FreeformSession* F=M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;
 return F&&F->WeekChurch&&F->WeekChurch->HoldsPlace();
}
bool FS47WeekCaseChurch::NightHolds(const US47Main* M)
{
 const FS47FreeformSession* F=M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->WeekChurch)return false;
 const double Clock=F->Clock();
 return F->WeekChurch->NightHolds(FS47FreeformSession::NightOf(Clock),FS47Happenings::NightHour(Clock));
}

bool FS47WeekCaseChurch::TakeHere() const
{
 double X=0,Z=0;
 return TakeHereState(S47ChurchCase::On(),S.Phase,PlayerLocal(X,Z)&&S47ChurchCase::Inside(X,Z));
}
bool FS47WeekCaseChurch::ShutBackState(const FS47WeekCase::FState& St,int32 Night)
{
 if(!St.bDoorBroken||St.Outcome==EOutcome::None||(St.Phase!=EPhase::Out&&St.Phase!=EPhase::Done)||!St.bSettled)return false;
 if(St.Outcome==EOutcome::A&&!St.bMorning)return false; // (A: found broken in on its morning first)
 const int32 From=St.DoorNight+(St.Outcome==EOutcome::A?2:1);
 return Night>=From&&Night<=From+2; // (a few days only: after that the door is the player's own again)
}
// The sacristy's back door shut again (quietly, by day: somebody fixed it), unless the player stands in it.
void FS47WeekCaseChurch::StepBackDoor()
{
 if(bBackShut||!S47Convent::Standing()||!S47Convent::BackOpen())return;
 if(!ShutBackState(S,FS47FreeformSession::NightOf(M->Freeform->Clock())))return;
 double X=0,Z=0;
 if(PlayerLocal(X,Z)&&FVector2D::Distance(FVector2D(X,Z),FVector2D(15.,0.))<3.)return;
 bBackShut=true;S47Convent::SetBackOpen(false,true);
 UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the sacristy's back door is shut again (way out %s)"),FS47WeekCase::OutcomeName(S.Outcome));
}

// ---------------------------------------------------------------- in the game
FS47WeekCaseChurch::~FS47WeekCaseChurch(){Stop();}
void FS47WeekCaseChurch::Begin(const S47J::FObj& Saved)
{
 Stop();
 Loaded=Saved;
 LoadState(Saved,S,Planned);
 bDevBefore=false;DaleLines.Reset();DaleOwns=EDale::None;LastClock=-1;TryIn=0;Paced=0;HookSince=-1;SaidIn=0;bHailed=false;bOnGround=false;bBackShut=false;bDoorNowSaid=false;
 if(Saved.IsValid())UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: loaded %s"),*StateText());
}
void FS47WeekCaseChurch::Stop(){Clean(TEXT("stop"));}
S47J::FObj FS47WeekCaseChurch::Save() const
{
 // Off: what came in goes out again untouched, so that switching it back on finds the case where it was.
 if(!S47ChurchCase::On())return Loaded;
 return SaveState(S,Planned);
}
FString FS47WeekCaseChurch::StateText() const
{
 return FString::Printf(TEXT("%s, night %d (planned %d), outcome %s%s%s%s"),FS47WeekCase::PhaseName(S.Phase),S.CaseNight,Planned,FS47WeekCase::OutcomeName(S.Outcome),
  S.bForced?TEXT(", F10"):TEXT(""),S.bHeldForStory?TEXT(", held by the tiers or Story's minute"):TEXT(""),S47ChurchCase::On()?TEXT(""):TEXT(", s47.week.Case2 0"))
  +(S.Phase==EPhase::Phase3?FString::Printf(TEXT("; look %d of %d"),NextLook,Order.Num()):FString());
}
FString FS47WeekCaseChurch::HidesText() const
{
 FString Out;
 double PX=0,PZ=0;const bool bHere=PlayerLocal(PX,PZ);
 for(const S47ChurchCase::FHide& H:S47ChurchCase::Hides())
 {
  Out+=FString::Printf(TEXT("%s (%.1f, %.1f; out by the %s or the %s door)"),H.Label,H.X,H.Z,H.WayA,H.WayB);
  if(bHere)Out+=FString::Printf(TEXT(" %.1f m"),FVector2D::Distance(FVector2D(PX,PZ),FVector2D(H.X,H.Z)));
  Out+=TEXT("; ");
 }
 if(!S47Convent::Standing())Out+=TEXT("the mission church is not standing: no hiding places tonight");
 return Out;
}
int32 FS47WeekCaseChurch::BigWeekTwo() const
{
 const FS47Happenings* H=M&&M->Freeform?M->Freeform->Happenings.Get():nullptr;
 if(!H)return 0;
 if(H->BigAhead()==BigRound)return H->BigPlan().Night;
 if(H->BigAhead()==BigRound+1&&H->BigLatest()>0)return H->BigLatest();
 return 0;
}
int32 FS47WeekCaseChurch::ShedNight() const
{
 const FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 return F&&F->WeekCase&&F->WeekCase->Phase()!=EPhase::Done?F->WeekCase->CaseNight():0;
}
bool FS47WeekCaseChurch::HeldTonight(int32 Night) const
{
 const FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(!F)return false;
 if(F->Happenings&&F->Happenings->SpineHeldPlaces(Night).Contains(PlaceId))return true; // (s47.spine.HoldPlace)
 return S47CaseTokens::HeldTonight(*F).Contains(PlaceId); // (CASE-TOKENS-20261202: a recovery team held a day is due there)
}
// Before it begins: the big night has not moved onto it, the church is not held tonight. False: let go now.
bool FS47WeekCaseChurch::Recheck(int32 Night)
{
 if(S.bForced||(S.Phase!=EPhase::Hook&&S.Phase!=EPhase::Day&&S.Phase!=EPhase::Night))return true;
 auto* F=M->Freeform.Get();
 if(Planned<=0)
 {
  Planned=PlanNight(F->Seed(),BigWeekTwo(),ShedNight(),Night+1);
  if(Planned>0)UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: planned for night %d (week two's big night %d)"),Planned,BigWeekTwo());
  return true;
 }
 const int32 Big=BigWeekTwo(),Shed=ShedNight();
 const bool bBigOn=Big>0&&FMath::Abs(Big-Planned)<BigClear;
 const bool bHeld=Night==Planned&&HeldTonight(Night);
 if(!bBigOn&&!bHeld)return true;
 int32 Moved=0;
 if(bHeld)
 {
  // Held tonight (a spine beat or a recovery team at the church): a night later if the slip has not sent the player yet, else let go.
  if(S.Phase==EPhase::Night||S.bSlip){UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the church is held on its night %d: let go"),Planned);return false;}
  Moved=PlanNight(F->Seed(),Big,Shed,Planned+1);
  if(Moved<=0){UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the church is held and no night is left: let go"));return false;}
 }
 else
 {
  // The big night came near it since it was planned: moved while only predicted (its hook days); on its day, let go only when the
  // big night is on it; a night chosen near it on purpose (nothing clear was left) stays.
  if(S.Phase!=EPhase::Hook)
  {
   if(Big!=Planned)return true;
   UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the big night has moved onto night %d: let go"),Big);return false;
  }
  Moved=PlanNight(F->Seed(),Big,Shed,Night+1);
  if(Moved<=0||Moved==Planned)
  {
   if(Big!=Planned)return true;
   UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the big night is on it and no night is left: let go"));return false;
  }
 }
 UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: %s: moves from night %d to %d"),bHeld?TEXT("the church is held tonight"):TEXT("the big night came near it"),Planned,Moved);
 Planned=Moved;S.CaseNight=Moved;S.Phase=EPhase::Hook;S.bDaleHook=S.bSlip=S.bNightCall=false;HookSince=-1;M->RequestAutosave();
 return true;
}
bool FS47WeekCaseChurch::PlaceAt(FVector& Door,double& Dist) const
{
 Dist=-1;Door=FVector::ZeroVector;
 const FS47EventPlaces* E=M->Freeform->EventPlaces.Get();
 const FS47EventPlace* P=E?E->Find(PlaceId):nullptr;
 if(!P||!E->EntryNow(P->Id,Door))return false;
 Dist=E->DistanceFromPlayer(*P);
 return Dist>=0;
}
bool FS47WeekCaseChurch::PlayerLocal(double& X,double& Z) const
{
 const FS47EventPlaces* E=M&&M->Freeform?M->Freeform->EventPlaces.Get():nullptr;
 FVector2D At;
 if(!E||!E->PlayerRoad(At))return false;
 X=At.X-S47ChurchCase::OriginX;Z=At.Y-S47ChurchCase::OriginZ;
 return true;
}
FVector FS47WeekCaseChurch::ChurchAt(double X,double Up,double Z) const
{
 FVector Door;double D=-1;
 const bool bDoor=PlaceAt(Door,D);
 FVector W=S47OpenLand::FromRoad(TEXT("road"),S47ChurchCase::OriginX+X,S47ChurchCase::OriginZ+Z);
 W.Y=(bDoor?Door.Y:W.Y)+Up;
 return W;
}

FS47WeekCase::FIn FS47WeekCaseChurch::ReadIn(double Dt,const FS47WeekCase::FPlan& P)
{
 FS47WeekCase::FIn In;
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 In.Night=FS47FreeformSession::NightOf(Clock);In.Hour=FS47Happenings::NightHour(Clock);
 const bool bHeld=F->Held()||M->ModalOpen();
 In.Dt=bHeld?0.:Dt*S47WeekChurch::Pace(M);
 if(LastClock>=0&&Dt>0&&!bHeld){const double R=(Clock-LastClock)/Dt;if(R>0&&R<900)Rate=FMath::Lerp(Rate,R,.1);}
 LastClock=Clock;In.Rate=Rate;
 In.BigNight=S.bForced?FMath::Max(1,S.CaseNight-2):AnchorFor(Planned,In.Night);
 In.bLive=F->RulesLive()&&!F->InTutorial()&&!(M->Flow&&M->Flow->bDevRun);
 In.bDriving=M->World&&M->World->bDriving;
 FVector Door;double D=-1;
 In.bAtFarm=PlaceAt(Door,D)&&D<((bOnGround||(S.Phase==EPhase::Out&&!S.bSettled))?Leave:Reach);
 {
  const FName Busy=M->Rhythm?M->Rhythm->ReadNow().Busy:NAME_None;
  In.bGroundFree=(Busy.IsNone()||Busy==FName(TEXT("week_case")))&&!(F->Director&&F->Director->OtherDramatic()&&F->Director->EventPlace()==PlaceId)&&!(F->Taken&&F->Taken->Busy())
   &&!(F->FarmSite&&F->FarmSite->VisitWantsGround())&&!(M->HighwayUfo&&M->HighwayUfo->Busy())&&!(F->Happenings&&F->Happenings->BigLive());
 }
 In.bAtSaro=FS47FieldRadio::InSaroBuilding(M);
 In.bTaken=F->Taken&&(F->Taken->Stage()==FS47Taken::EStage::Lift||F->Taken->Stage()==FS47Taken::EStage::Away);
 In.bTierOk=TierLets(In.Hour,Rate,P,In.Night);
 // The search of the church gave up (its looks are done, or the taking was refused): C, settled by how the player leaves.
 In.bSearchGaveUp=S.Phase==EPhase::Phase3&&bGaveUp;
 return In;
}

void FS47WeekCaseChurch::Step(double Dt)
{
 if(!S47ChurchCase::On()){S47WeekChurch::ClearPewFigure(this);return;}
 if(!M||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active())return;
 auto* F=M->Freeform.Get();
 Paced+=Dt;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(S.Phase==EPhase::Hook&&!S.bForced&&Night>LastNight)
 {
  S.Phase=EPhase::Done;
  UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: this game is past night %d: none"),LastNight);
  return;
 }
 if(S.Phase!=EPhase::Done)
 {
  if(!Recheck(Night)){S.Phase=EPhase::Done;S.bHeldForStory=false;Clean(TEXT("let go before it began"));M->RequestAutosave();return;}
  const FS47WeekCase::FPlan P=PlanFor(F->Seed(),S.bForced?S.CaseNight:Planned);
  const EPhase Was=S.Phase;
  const FS47WeekCase::FIn In=ReadIn(Dt,P);
  const FS47WeekCase::FOut O=FS47WeekCase::StepState(S,P,In);
  if(S.Phase!=Was)UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: %s -> %s (%s) at %s, night %d"),FS47WeekCase::PhaseName(Was),FS47WeekCase::PhaseName(S.Phase),*O.Why,*S47Hap::ClockText(F->Clock()),In.Night);
  Apply(O,Was);
  if(S47NightTally::OneTallyOn())
  {
   if(HoldsGround())
   {
    const int32 TallyNight=FS47FreeformSession::NightOf(F->Clock());
    S47LoudSlots::TookOwn(S47LoudSlots::ESys::Spine,TallyNight,TEXT("weekcase:church"));
    S47NightTally::Keep(S47LoudSlots::ESys::Spine,TallyNight,TEXT("weekcase:church"),true,S47NightTally::HoldS(S47LoudSlots::ESys::Spine));
   }
   else if(S47NightTally::Owns(S47LoudSlots::ESys::Spine,TEXT("weekcase:church")))
    S47NightTally::End(S47LoudSlots::ESys::Spine,TEXT("weekcase:church"),TEXT("off the ground"));
  }
  StepDale();
  StepHail();
  const double D=F->Held()||M->ModalOpen()?0.:Dt;
  StepNightBell(D);
  StepGround(D);
 }
 else StepDale();
 StepBackDoor();
}

void FS47WeekCaseChurch::Keep(const FString& Id,const FString& Text,const FString& Toast)
{
 auto* F=M->Freeform.Get();
 if(F->HasFinding(Id))return;
 F->RecordEvidence(Id,Text);
 if(M->UI&&!Toast.IsEmpty())M->UI->Toast(Toast,6);
 UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: kept %s"),*Id);
 M->RequestAutosave();
}

// The church's lamps: the altar's (Altar) and the rest, the sacristy's and the room's own (Rest), 1 as built, 0 out.
void FS47WeekCaseChurch::Lamps(double Altar,double Rest)
{
 S47CalicheAccess::SetRoomLamp(TEXT("Church:altar"),Altar);
 S47CalicheAccess::SetRoomLamp(TEXT("Church:sacristy"),Rest);
 S47CalicheAccess::SetRoomLamp(TEXT("Church"),Rest);
 bDark=Altar<1.||Rest<1.;
}
// One stroke of the bell under the gable: a struck iron tone low, and its ring an octave up (the school's bell, pitched down).
void FS47WeekCaseChurch::Toll(int32 Var)
{
 if(!M->Audio)return;
 const FVector At=ChurchAt(0.02,5.65,0.);
 FS47Sound B;B.Gain=.95f;B.Rate=.42f+.02f*float(Var%3);B.Lp=2600.f;B.At=At;
 M->Audio->Sfx(M->Audio->Or(TEXT("metalTap"),TEXT("thudSoft")),B);
 B.Gain=.4f;B.Rate=.84f;B.When=.04f;M->Audio->Sfx(M->Audio->Or(TEXT("metalTap"),TEXT("thudSoft")),B);
}

void FS47WeekCaseChurch::Apply(const FS47WeekCase::FOut& O,EPhase Was)
{
 auto* F=M->Freeform.Get();
 if(O.bDaleHook&&Paced>=TryIn)SayHook();
 if(O.bSlip&&Paced>=TryIn)GiveSlip();
 if(O.bNightCall&&Paced>=TryIn)SayNightCall();
 if(O.bBegan)
 {
  bOnGround=true;bHailed=false;KnockIn=4;BreathIn=6;BellLeft=3;BellIn=0;PewAt=-1;bPewSaid=false;bGaveUp=false;bTakeTried=false;SeenFor=-1;NextLook=0;bSaidIn=false;
  Order=S47ChurchCase::LookOrder(F->Seed()+S.CaseNight);
  if(M->Rhythm){M->Rhythm->Began(TEXT("week_case"));bRhythmBegan=true;}
  if(!bScriptsHeld){bScriptsHeld=true;FS47ScriptPlayer::Hold(TEXT("week_case_church"),true);}
  // The altar's lamp comes up: the candles, lit by nobody seen. The rest stays dark.
  Lamps(1.,0.);
  const FString Id=S47WeekChurch::Key(TEXT("night"),S.CaseNight);
  if(!F->HasFinding(Id))
  {
   Keep(Id,S47WeekChurch::NightRecord,S47WeekChurch::NightToast);
   if(F->RulesLive()&&!S.bForced)
   {
    const int32 Paid=F->EarnSide(FS47FreeformSession::FieldRecordPay,TEXT("field record"));
    if(const FString L=S47Feedback::RecordPayLine(Paid,true);!L.IsEmpty()&&M->UI)M->UI->Toast(L,3.5f);
   }
  }
  UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: phase one at the church, %s"),*S47Hap::ClockText(F->Clock()));
 }
 if(O.bEscalated)
 {
  // The sacristy's back door shut (unless the player stands in it), then the knocking on it, from outside.
  if(S47Convent::Standing())
  {
   double PX=0,PZ=0;const bool bAtBack=PlayerLocal(PX,PZ)&&FVector2D::Distance(FVector2D(PX,PZ),FVector2D(15.,0.))<2.;
   if(!bAtBack)S47Convent::SetBackOpen(false,true);
  }
  if(M->UI)M->UI->Thought(S47ChurchCase::ThoughtKnock(),4.5f);
  UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: phase two at %s"),*S47Hap::ClockText(F->Clock()));
 }
 if(O.bBreach)
 {
  if(bLoop&&M->Audio){M->Audio->Stop(S47WeekChurch::SoundKey,.05f);bLoop=false;}
  NextLook=0;bGaveUp=false;SeenFor=-1;bTakeTried=false;bDoorNowSaid=false;PewAt=-1;
  S47WeekChurch::ClearPewFigure(this);
  Lamps(0.,0.);
  if(M->Audio)
  {
   const FVector Back=ChurchAt(15.,1.,0.);
   S47ShedSound::Play(M,S47ShedSound::EKind::Splinter,Back,1.f,1.1f,int32(S.CaseNight)%4);
   FS47Sound B;B.Gain=.3f;B.At=Back;B.Dur=1.6f;M->Audio->Sfx(TEXT("alienRadio"),B);
  }
  if(S47Convent::Standing())S47Convent::SetBackOpen(true,false);
  if(M->UI&&S47Convent::Standing())M->UI->Thought(S47ChurchCase::BreachThought(),5.f);
  if(S47Convent::Standing())S47CaseShot::Offer(M,S47CaseShot::EKind::Door,ChurchAt(15.,1.2,0.),S.CaseNight,TEXT("church")); // CASE-SHOT-20261204 (N-11)
  UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: phase three, the back door goes in, at %s; looks %d"),*S47Hap::ClockText(F->Clock()),S47Convent::Standing()?Order.Num():0);
 }
 if(O.bOver)
 {
  Clean(TEXT("over"));
  UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: over, way out %s%s"),FS47WeekCase::OutcomeName(S.Outcome),S.bSettled?TEXT(""):TEXT(" (until the player leaves)"));
 }
 // Through the search and still standing: the back pew, and the risk paid outside the allowance.
 const bool bSawIt=(O.bOver||O.bSettled)&&(Was==EPhase::Phase3||Was==EPhase::Out)&&S.Outcome!=EOutcome::E&&S.Outcome!=EOutcome::None;
 if(bSawIt&&!F->HasFinding(S47WeekChurch::Key(TEXT("pew"),S.CaseNight)))
 {
  Keep(S47WeekChurch::Key(TEXT("pew"),S.CaseNight),S47WeekChurch::PewRecord,S47WeekChurch::PewToast);
  if(F->RulesLive()&&!S.bForced)
  {
   F->EarnOutside(FS47FreeformSession::CloseWorkPay,TEXT("close work"));
   if(M->UI)M->UI->Toast(FString::Printf(TEXT("+$%d for working close. Not part of your field pay."),int32(FS47FreeformSession::CloseWorkPay)),4);
  }
 }
 if(O.bSettled)UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: way out %s"),FS47WeekCase::OutcomeName(S.Outcome));
 if(O.bMorning&&Paced>=TryIn)Morning();
 if(O.bDone){UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: done, way out %s"),FS47WeekCase::OutcomeName(S.Outcome));M->RequestAutosave();}
}

// The Night phase, after its arrival hour: the church stands dark, and from the street the bell now and then, nobody at the rope.
void FS47WeekCaseChurch::StepNightBell(double Dt)
{
 if(S.Phase!=EPhase::Night){return;}
 const FS47WeekCase::FPlan P=PlanFor(M->Freeform->Seed(),S.bForced?S.CaseNight:Planned);
 const double Hour=FS47Happenings::NightHour(M->Freeform->Clock());
 const int32 Night=FS47FreeformSession::NightOf(M->Freeform->Clock());
 if(Night!=S.CaseNight||(!S.bForced&&Hour<P.CallAt))return;
 if(!bDark)Lamps(0.,0.);
 FVector Door;double D=-1;
 if(Dt<=0||!PlaceAt(Door,D)||D>220.)return;
 BellIn-=Dt;
 if(BellIn<=0){Toll(int32(Paced));BellIn=22.+10.*FMath::Frac(Paced*.31);}
}

// What is heard and felt at the church while it holds the ground. A menu or a paper holds it (Dt 0).
void FS47WeekCaseChurch::StepGround(double Dt)
{
 if(!HoldsGround()){if(bLoop||bOmen)Clean(TEXT("off the ground"));return;}
 FVector Door;double D=-1;
 if(!PlaceAt(Door,D))return;
 if((S.Phase==EPhase::Phase1||S.Phase==EPhase::Phase2)&&!bLoop&&M->Audio)
 {
  FS47Sound O;O.Gain=.2f;O.bLoop=true;O.Lp=1800.f;O.At=ChurchAt(9.4,1.2,0.);
  M->Audio->LoopSfx(S47WeekChurch::SoundKey,TEXT("radio_static"),O);bLoop=true;
 }
 if(M->Omen)
 {
  FS47OmenSource Src;Src.Id=S47WeekChurch::OmenId;Src.At=ChurchAt(9.,1.2,0.);Src.Reach=90;
  Src.Severity=S.Phase==EPhase::Phase1?.22:S.Phase==EPhase::Phase2?.55:.85;
  M->Omen->Post(Src,1.);bOmen=true;
 }
 double LocalX=0,LocalZ=0;
 const bool bHaveLocal=PlayerLocal(LocalX,LocalZ);
 const double DistPew=bHaveLocal?FVector2D::Distance(FVector2D(LocalX,LocalZ),FVector2D(S47WeekChurch::PewX,S47WeekChurch::PewZ)):-1.;
 if(S.Phase!=EPhase::Phase1)S47WeekChurch::UpdatePewFigure(this,M,ChurchAt(S47WeekChurch::PewX,0.,S47WeekChurch::PewZ),false);
 else if(Dt<=0||!M->Audio)S47WeekChurch::UpdatePewFigure(this,M,ChurchAt(S47WeekChurch::PewX,0.,S47WeekChurch::PewZ),S47WeekChurch::PewFigureVisible(S47ChurchCase::On(),S.Phase,bPewSaid,PewAt,Paced,DistPew));
 if(Dt<=0||!M->Audio)return;
 const int32 Var=int32(Paced*3.)%4;
 // Phase one: the bell's three strokes on arrival, then one now and then; inside with the lamp on, the back pew.
 if(S.Phase==EPhase::Phase1)
 {
  BellIn-=Dt;
  if(BellIn<=0&&(BellLeft>0||S.Age>20.))
  {
   Toll(Var);
   if(BellLeft>0){--BellLeft;BellIn=BellLeft==1?4.3:2.8;}else BellIn=35.+25.*FMath::Frac(Paced*.43);
  }
  const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0;
  if(!bPewSaid&&bLamp&&bHaveLocal&&S47ChurchCase::Inside(LocalX,LocalZ)&&M->UI)
  {
   bPewSaid=true;PewAt=Paced;
   M->UI->Thought(S47ChurchCase::ThoughtPew(),2.5f);
   S47ShedSound::Play(M,S47ShedSound::EKind::Heavy,ChurchAt(2.2,1.,2.3),.5f,1.f,Var,0.f);
  }
  if(PewAt>=0&&(Paced-PewAt>S47WeekChurch::PewBeatSeconds||(bHaveLocal&&DistPew<S47WeekChurch::PewVanishM))&&M->UI){PewAt=-1;M->UI->Thought(S47ChurchCase::ThoughtPewGone(),4.f);}
  S47WeekChurch::UpdatePewFigure(this,M,ChurchAt(S47WeekChurch::PewX,0.,S47WeekChurch::PewZ),S47WeekChurch::PewFigureVisible(S47ChurchCase::On(),S.Phase,bPewSaid,PewAt,Paced,DistPew));
 }
 KnockIn-=Dt;BreathIn-=Dt;
 // Phase two: knocking at the sacristy's back door from outside, then blows.
 if(S.Phase==EPhase::Phase2&&KnockIn<=0)
 {
  const bool bKick=S.Age>40.;
  S47ShedSound::Play(M,bKick?S47ShedSound::EKind::Kick:S47ShedSound::EKind::Knock,ChurchAt(15.3,1.,0.),bKick?.9f:.7f,1.f,Var,1400.f);
  KnockIn=bKick?2.2+1.5*FMath::Frac(Paced*.37):3.+2.*FMath::Frac(Paced*.53);
 }
 if(S.Phase==EPhase::Phase3)StepLooks(Dt);
}

// Phase three: it looks through the church, the nave first, then the hiding places in the seed's order. Without the mission church
// (no hiding places) it breathes along the front and gives up at the cap, as at the empty post.
void FS47WeekCaseChurch::StepLooks(double Dt)
{
 const int32 Var=int32(Paced*3.)%4;
 if(!S47Convent::Standing()||Order.IsEmpty())
 {
  if(BreathIn<=0)
  {
   S47ShedSound::Play(M,FMath::Frac(Paced*.29)<.5?S47ShedSound::EKind::Breath:S47ShedSound::EKind::Heavy,ChurchAt(-1.,1.,FMath::Sin(Paced*.7)*4.),.8f,1.f,Var,0.f);
   BreathIn=3.+4.*FMath::Frac(Paced*.41);
  }
  return;
 }
 auto* F=M->Freeform.Get();
 double PX=0,PZ=0;
 const bool bKnown=PlayerLocal(PX,PZ);
 const bool bInside=bKnown&&S47ChurchCase::Inside(PX,PZ);
 const int32 InHide=bKnown?S47ChurchCase::HideAt(PX,PZ):-1;
 const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0;
 const bool bLowDark=M->Player&&S47Sneak::LowAndDark(M->Player->Sneak(),bLamp);
 if(InHide>=0&&bLowDark&&!bSaidIn&&M->UI){bSaidIn=true;M->UI->Thought(TEXT("Low. Still. No lamp."),3.f);}
 // Seen: out of a door within the grace, or taken (the dark one's taking, through the night's own gates).
 if(SeenFor>=0)
 {
  SeenFor+=Dt;
  if(bInside&&!bDoorNowSaid&&SeenFor>=S47ChurchCase::SeenGrace*.5)
  {
   // Halfway: the way out said, and the nearer door heard (its latch knocks, as if the wind had it).
   bDoorNowSaid=true;
   if(M->UI)M->UI->Thought(S47ChurchCase::ThoughtDoorNow(),2.5f);
   const bool bFront=S47ChurchCase::FrontNearer(PX,PZ);
   if(M->Audio){FS47Sound Cue;Cue.Gain=.9f;Cue.At=bFront?ChurchAt(0.,1.,0.):ChurchAt(15.,1.,0.);M->Audio->Sfx(M->Audio->Or(TEXT("door_latch"),TEXT("switch")),Cue);}
  }
  if(!bInside){SeenFor=-1;UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: seen, and out of the church in time"));}
  else if(SeenFor>=S47ChurchCase::SeenGrace&&!bTakeTried)
  {
   bTakeTried=true;
   if(F->Taken&&F->Taken->TakeNow(ES47Taker::Shade,TEXT("the church"))){UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: seen in the church and taken"));}
   else{bGaveUp=true;SeenFor=-1;if(M->UI)M->UI->Thought(S47SetsQuiet::Say(S47ChurchCase::ThoughtGaveUp()),4.f);S47SetsQuiet::AllClear(M,ChurchAt(15.,1.,0.),true,true); /* DREAD-SETS: steps going off on the floor, a door shut far off */UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: seen, the taking refused: it goes back"));}
  }
  return;
 }
 if(bGaveUp)return;
 if(NextLook<Order.Num()&&S.Age>=S47ChurchCase::LookTime(NextLook))
 {
  const int32 Looked=Order[NextLook++];
  const FVector At=Looked<0?ChurchAt(6.,1.,0.):ChurchAt(S47ChurchCase::Hides()[Looked].X,1.,S47ChurchCase::Hides()[Looked].Z);
  S47ShedSound::Play(M,S47ShedSound::EKind::Breath,At,.85f,1.f,Var,0.f);
  if(M->Omen){FS47OmenSource Src;Src.Id=S47WeekChurch::OmenId;Src.At=At;Src.Reach=40;Src.Severity=1.;M->Omen->Post(Src,1.);}
  const bool bFound=S47ChurchCase::LookFinds(Looked,InHide,bInside,bLowDark);
  UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: look %d at %s: the player %s%s, %s"),NextLook,Looked<0?TEXT("the nave"):S47ChurchCase::Hides()[Looked].Id,
   bInside?TEXT("inside"):TEXT("outside"),InHide>=0?*(FString(TEXT(" in "))+S47ChurchCase::Hides()[InHide].Id):TEXT(""),bFound?TEXT("found"):TEXT("not found"));
  if(bFound){SeenFor=0;bDoorNowSaid=false;if(M->UI)M->UI->Thought(S47SetsQuiet::Say(S47ChurchCase::ThoughtSeen()),4.5f);S47ShedSound::Play(M,S47ShedSound::EKind::Heavy,At,1.f,1.f,Var,0.f);return;}
  if(Looked>=0&&Looked==InHide)S47CaseShot::Offer(M,S47CaseShot::EKind::Light,ChurchAt(6.,1.,0.),S.CaseNight,TEXT("church")); // CASE-SHOT-20261204 (N-11): its light over the place the player is in
  if(Looked>=0&&Looked==InHide&&M->UI)M->UI->Thought(S47SetsQuiet::Say(S47ChurchCase::ThoughtPassed()),4.f);
 }
 if(NextLook>=Order.Num()&&S.Age>=S47ChurchCase::GiveUpTime())
 {
  bGaveUp=true;
  if(M->UI)M->UI->Thought(S47SetsQuiet::Say(S47ChurchCase::ThoughtGaveUp()),4.f);S47SetsQuiet::AllClear(M,ChurchAt(15.,1.,0.),true,true); /* DREAD-SETS: steps going off on the floor, a door shut far off */
  UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the search gave up after %d looks"),Order.Num());
 }
}

void FS47WeekCaseChurch::Clean(const TCHAR* Why)
{
 const bool bWorld=!IsEngineExitRequested()&&!GExitPurge&&!IsGarbageCollecting()&&IsValid(M);
 if(bLoop&&bWorld&&IsValid(M->Audio))M->Audio->Stop(S47WeekChurch::SoundKey,.3f);
 bLoop=false;
 if(bOmen&&bWorld&&M->Omen){FS47OmenSource Src;Src.Id=S47WeekChurch::OmenId;M->Omen->Post(Src,0.);}
 bOmen=false;
 if(bDark&&bWorld)Lamps(1.,1.);
 bDark=false;
 if(bScriptsHeld){bScriptsHeld=false;FS47ScriptPlayer::Hold(TEXT("week_case_church"),false);}
 if(bRhythmBegan&&bWorld&&M->Rhythm)M->Rhythm->Ended(TEXT("week_case"),true);
 bRhythmBegan=false;bOnGround=false;SeenFor=-1;
 S47NightTally::End(S47LoudSlots::ESys::Spine,TEXT("weekcase:church"),Why);
 S47WeekChurch::ClearPewFigure(this);
 if(bWorld&&FCString::Strcmp(Why,TEXT("stop"))!=0)UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: cleaned up (%s)"),Why);
}

// ---------------------------------------------------------------- Dale, the slip, the morning (as the week-three case's)
bool FS47WeekCaseChurch::Dale(const TArray<FString>& Lines,EDale Who)
{
 if(!M->FieldRadio.IsValid()||!M->FieldRadio->HearsDale()||!DaleLines.IsEmpty())return false;
 for(const FString& L:Lines)DaleLines.Add(S47WeekChurch::Dale(L));
 DaleOwns=Who;SaidIn=Paced+.5;DaleUntil=Paced+240;
 return true;
}
void FS47WeekCaseChurch::DaleHeard(EDale Who)
{
 switch(Who)
 {
 case EDale::Hook:S.bDaleHook=true;UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the hook heard on the walkie"));M->RequestAutosave();break;
 case EDale::Night:S.bNightCall=true;UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the call heard on the walkie"));break;
 case EDale::Morning:MorningDone();break;
 default:break;
 }
}
void FS47WeekCaseChurch::StepDale()
{
 if(!DaleLines.IsEmpty()&&Paced>DaleUntil)
 {
  UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: %d of Dale's lines not heard, let go"),DaleLines.Num());
  DaleLines.Reset();DaleOwns=EDale::None;TryIn=0;
 }
 if(DaleLines.IsEmpty()||Paced<SaidIn||!M->FieldRadio.IsValid()||M->ModalOpen())return;
 if(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing()){SaidIn=Paced+.5;return;}
 const FString Line=DaleLines[0];
 if(M->FieldRadio->Message(Line))
 {
  DaleLines.RemoveAt(0);
  SaidIn=Paced+FMath::Clamp(3.+double(Line.Len()-6)/18.,6.,11.)+.5;
  if(DaleLines.IsEmpty()){const EDale Who=DaleOwns;DaleOwns=EDale::None;DaleHeard(Who);}
 }
 else SaidIn=Paced+3;
}
void FS47WeekCaseChurch::SayHook()
{
 TryIn=Paced+2;
 if(DaleOwns==EDale::Hook)return;
 if(HookSince<0){HookSince=Paced;return;}
 if(Paced-HookSince<20||M->ModalOpen()||(M->FieldRadio.IsValid()&&(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing())))return;
 // The shed's own hook still to be said or on the set: it goes first.
 if(const FS47WeekCase* W=M->Freeform->WeekCase.Get();W&&(W->HookPending()||W->DaleTalking()))return;
 // No take of his fits this hook (review, Tom's voice rule): a typed line in the night log, read at SARO.
 if(FS47FieldRadio::InSaroBuilding(M)&&M->UI)
 {
  M->UI->Toast(S47WeekChurch::HookNote,10);
  S.bDaleHook=true;UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the hook, a line in the night log at SARO"));M->RequestAutosave();
 }
}
void FS47WeekCaseChurch::GiveSlip()
{
 TryIn=Paced+5;
 auto* F=M->Freeform.Get();
 const FS47EventPlace* P=F->EventPlaces?F->EventPlaces->Find(PlaceId):nullptr;
 if(!F->Places||!P)return;
 if(F->Places->PointAt(P->Title,P->X,P->Z)){S.bSlip=true;UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the evening's bearing slip points at the church"));return;}
 if(F->Director&&!F->Director->MayPointOut(FS47FreeformSession::NightOf(F->Clock())))
 {S.bSlip=true;UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: tonight's one bearing had already pointed elsewhere"));}
}
void FS47WeekCaseChurch::SayNightCall()
{
 TryIn=Paced+3;
 if(M->ModalOpen()||DaleOwns==EDale::Night)return;
 if(Dale({S47WeekChurch::NightCall()},EDale::Night)){UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the call, Dale on the walkie"));return;}
 if(FS47FieldRadio::InSaroBuilding(M)&&M->UI){M->UI->Toast(S47WeekChurch::NightDesk,7);S.bNightCall=true;UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the call from the desk set"));}
}
void FS47WeekCaseChurch::Morning()
{
 TryIn=Paced+3;
 if(M->ModalOpen()||DaleOwns==EDale::Morning)return;
 // C and E: his own take on the set (voiced); else, and for A, B and D always, the note by the phone at SARO.
 const TArray<FString> Lines=MorningLines(S.Outcome);
 if(!Lines.IsEmpty()&&Dale(Lines,EDale::Morning))return;
 if(!FS47FieldRadio::InSaroBuilding(M)||!M->UI)return;
 if(const FString Note=MorningNote(S.Outcome);!Note.IsEmpty())M->UI->Toast(Note,11);
 MorningDone();
}
void FS47WeekCaseChurch::MorningDone()
{
 auto* F=M->Freeform.Get();
 if(S.Outcome==EOutcome::A&&F)
 {
  Keep(S47WeekChurch::Key(TEXT("a"),S.CaseNight),S47WeekChurch::FindingA,FString());
  if(S47Convent::Standing()&&!S47Convent::BackOpen())S47Convent::SetBackOpen(true,true); // (as he says: the sacristy's back door found broken in)
 }
 if(F&&FS47WeekCase::OutcomeTracesOn()&&!TraceText(S.Outcome).IsEmpty())Keep(TraceKey(S.Outcome,S.CaseNight),TraceText(S.Outcome),FString());
 if(!S.bMorning)FS47WeekCase::CloseCase(M,S.Outcome,S.CaseNight,TEXT("The church in Caliche"),TEXT("the church in Caliche"),TEXT("church"));
 S.bMorning=true;
 UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: the morning after, way out %s"),FS47WeekCase::OutcomeName(S.Outcome));
 M->RequestAutosave();
}
void FS47WeekCaseChurch::StepHail()
{
 if(bHailed||!HoldsGround()||!M->FieldRadio.IsValid()||M->ModalOpen())return;
 const bool bDue=(S.Phase==EPhase::Phase1&&S.Age>=70.)||S.Phase==EPhase::Phase2;
 if(!bDue||!DaleLines.IsEmpty()||M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing()||!M->FieldRadio->Owned())return;
 FS47FieldRadio::FHail H;H.First=S47WeekChurch::HailFirst();H.Again=S47WeekChurch::HailAgain();H.GiveUp=S47WeekChurch::HailGiveUp();
 const TWeakPtr<uint8> A=Alive;
 bHailed=true;
 if(M->FieldRadio->Hail(H,[this,A]
  {
   if(!A.IsValid())return;
   UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: Dale answered: his help"));
   Dale(HelpLines(),EDale::Help);
  },[A]{if(A.IsValid())UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: Dale's hail not answered"));}))
  UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: Dale hails on the walkie"));
}

TArray<FString> FS47WeekCaseChurch::MorningLines(EOutcome O)
{
 TArray<FString> L;
 if(O==EOutcome::C)L.Add(S47WeekChurch::Take(TEXT("FF_WEEK_MorningC_1")));
 if(O==EOutcome::E)L.Add(S47WeekChurch::Take(TEXT("FF_WALKIE_hours")));
 return L;
}
FString FS47WeekCaseChurch::MorningNote(EOutcome O)
{
 switch(O)
 {
 case EOutcome::A:return S47WeekChurch::NoteA;case EOutcome::B:return S47WeekChurch::NoteB;case EOutcome::C:return S47WeekChurch::NoteC;
 case EOutcome::D:return S47WeekChurch::NoteD;case EOutcome::E:return S47WeekChurch::NoteE;default:return FString();
 }
}
TArray<FString> FS47WeekCaseChurch::HelpLines(){return {S47WeekChurch::Take(TEXT("FF_WALKIE_place_door_1")),S47WeekChurch::Take(TEXT("FF_EVENT_attention_hint_dale_2"))};}
TArray<FString> FS47WeekCaseChurch::DaleWords()
{
 TArray<FString> L;
 L.Add(S47WeekChurch::NightCall());L.Add(S47WeekChurch::HailFirst());L.Add(S47WeekChurch::HailAgain());L.Add(S47WeekChurch::HailGiveUp());
 for(const EOutcome O:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})L.Append(MorningLines(O));
 L.Append(HelpLines());
 return L;
}
TArray<FString> FS47WeekCaseChurch::TakeTexts(){TArray<FString> L;for(const S47WeekChurch::FTake& T:S47WeekChurch::Takes)L.Add(T.Text);return L;}
TArray<FString> FS47WeekCaseChurch::TakeIds(){TArray<FString> L;for(const S47WeekChurch::FTake& T:S47WeekChurch::Takes)L.Add(T.Id);return L;}
FS47WeekCase::FEnding FS47WeekCaseChurch::EndingFor(EOutcome O)
{
 // As the shed's (FS47WeekCase::EndingFor): the same pay, attention and telex for each way out; the church's own words.
 FS47WeekCase::FEnding E;
 switch(O)
 {
 case EOutcome::A:
  E.Concluded=TEXT("Something got into the church in Caliche with nobody from the station there: the sacristy's back door broken in, the bell rope tied off high.");
  E.Means=TEXT("Only the report is left. Nothing was seen, so nothing is paid and nothing goes to Dr. Ward.");
  E.Short=TEXT("It got in. Nobody was there.");E.bNoPay=true;break;
 case EOutcome::B:
  E.Concluded=TEXT("The bell and the knocking at the back of the church, and I drove off before the back door went in. The array logged a burst.");
  E.Means=TEXT("A log and the damage, but nobody saw it happen. Paid as one field record.");
  E.Short=TEXT("I drove off before the door went.");E.Pay=10;break;
 case EOutcome::C:
  E.Concluded=TEXT("I was inside the church when the back door went in, and I kept low while it looked. The array logged the same minute.");
  E.Means=TEXT("Seen and logged at once: the best record the station has of it. Paid as close work. Out there they know my truck now.");
  E.Short=TEXT("I hid while it looked. Same minute on the array.");E.Pay=15;E.Attention=6;break;
 case EOutcome::D:
  E.Concluded=TEXT("The back door of the church went in while I was there on foot. I left the truck in town and walked home in the dark.");
  E.Means=TEXT("Nothing is paid for a night on foot. Walking in the dark drew it nearer to the station.");
  E.Short=TEXT("The door went in. I walked home.");E.Attention=10;break;
 case EOutcome::E:
  E.Concluded=TEXT("It found me in the church. The next I knew, I was on the front step and hours of the night were gone.");
  E.Means=TEXT("Nothing I can put in a report. Dr. Ward's office wants the missing hours accounted for.");
  E.Short=TEXT("It found me. Hours are gone.");E.bWardTelex=true;break;
 default:break;
 }
 return E;
}
FString FS47WeekCaseChurch::TraceText(EOutcome O)
{
 switch(O)
 {
 case EOutcome::B:return S47WeekChurch::TraceB;
 case EOutcome::C:return S47WeekChurch::TraceC;
 case EOutcome::D:return S47WeekChurch::TraceD;
 case EOutcome::E:return S47WeekChurch::TraceE;
 default:return FString();
 }
}
FString FS47WeekCaseChurch::TraceKey(EOutcome O,int32 Night)
{
 const TCHAR* const Ways[]={TEXT("b"),TEXT("c"),TEXT("d"),TEXT("e")};
 const int32 I=int32(O)-int32(EOutcome::B);
 return I>=0&&I<4?S47WeekChurch::Key(Ways[I],Night):FString();
}
// Every word of the case that is not one of his recorded takes (those are his, word for word: DaleWords, TakeTexts).
TArray<FString> FS47WeekCaseChurch::AllWords()
{
 TArray<FString> All;
 All.Add(S47WeekChurch::HookNote);All.Add(S47WeekChurch::NightDesk);All.Add(S47WeekChurch::FindingA);
 for(const EOutcome O:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})
 {
  All.Add(MorningNote(O));All.Add(TraceText(O));
  const FS47WeekCase::FEnding E=EndingFor(O);All.Add(E.Concluded);All.Add(E.Means);All.Add(E.Short);
 }
 All.Add(S47WeekChurch::NightRecord);All.Add(S47WeekChurch::NightToast);All.Add(S47WeekChurch::PewRecord);All.Add(S47WeekChurch::PewToast);
 All.Add(S47ChurchCase::BreachThought());
 for(const TCHAR* T:{S47ChurchCase::ThoughtPew(),S47ChurchCase::ThoughtPewGone(),S47ChurchCase::ThoughtKnock(),S47ChurchCase::ThoughtPassed(),S47ChurchCase::ThoughtSeen(),S47ChurchCase::ThoughtGaveUp(),S47ChurchCase::ThoughtDoorNow()})All.Add(T);
 All.Add(TEXT("Low. Still. No lamp."));
 for(const S47ChurchCase::FHide& H:S47ChurchCase::Hides())All.Add(H.Label);
 All.RemoveAll([](const FString& T){return T.IsEmpty();});
 return All;
}

// ---------------------------------------------------------------- F10
bool FS47WeekCaseChurch::DevStart(FString& Why)
{
 auto* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()){Why=TEXT("Freeform only");return false;}
 if(!S47ChurchCase::On()){Why=TEXT("s47.week.Case2 is 0");return false;}
 if(!bDevBefore){DevBefore=S;DevPlanned=Planned;bDevBefore=true;}
 Clean(TEXT("F10 start"));
 S=FS47WeekCase::FState();S.Phase=EPhase::Night;S.bForced=true;S.bDaleHook=S.bSlip=S.bNightCall=true;
 S.CaseNight=FS47FreeformSession::NightOf(F->Clock());Planned=S.CaseNight;
 Why=TEXT("waiting at the church: walk up to it");
 UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: F10 start, night %d"),S.CaseNight);
 return true;
}
bool FS47WeekCaseChurch::DevPhase3(FString& Why)
{
 if(!S47ChurchCase::On()){Why=TEXT("s47.week.Case2 is 0");return false;}
 auto* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()){Why=TEXT("Freeform only");return false;}
 if(!HoldsGround()){Why=TEXT("not on the ground: start it and walk up to the church first");return false;}
 const EPhase Was=S.Phase;
 if(Order.IsEmpty())Order=S47ChurchCase::LookOrder(F->Seed()+S.CaseNight);
 S.Phase=EPhase::Phase3;S.Age=0;S.bHeldForStory=false;S.bDoorBroken=true;S.DoorNight=S.CaseNight;
 FS47WeekCase::FOut O;O.bBreach=true;
 Apply(O,Was);
 Why=TEXT("the back door goes in now");
 return true;
}
bool FS47WeekCaseChurch::DevForce(EOutcome O,FString& Why)
{
 auto* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()){Why=TEXT("Freeform only");return false;}
 if(!S47ChurchCase::On()){Why=TEXT("s47.week.Case2 is 0");return false;}
 if(O==EOutcome::None){Why=TEXT("no way out given");return false;}
 if(!bDevBefore){DevBefore=S;DevPlanned=Planned;bDevBefore=true;}
 Clean(*FString::Printf(TEXT("F10 way out %s"),FS47WeekCase::OutcomeName(O)));
 DaleLines.Reset();DaleOwns=EDale::None;
 S=FS47WeekCase::DevOutState(O,FS47WeekCase::DevCaseNight(F->Clock()));Planned=S.CaseNight;
 const FString Kept=O==EOutcome::A?S47WeekChurch::Key(TEXT("a"),S.CaseNight):TraceKey(O,S.CaseNight);
 Why=F->HasFinding(Kept)?FString(TEXT("this night's record of it is already kept")):FString();
 UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: F10 way out %s for night %d; its morning is next"),FS47WeekCase::OutcomeName(O),S.CaseNight);
 return true;
}
void FS47WeekCaseChurch::DevStop()
{
 Clean(TEXT("F10 stop"));
 DaleLines.Reset();DaleOwns=EDale::None;
 if(bDevBefore){S=DevBefore;Planned=DevPlanned;}else S=FS47WeekCase::FState();
 if(HoldsGround())S.Phase=EPhase::Night;
 bDevBefore=false;
 UE_LOG(LogS47WeekChurch,Display,TEXT("S47: week two case: F10 stop: %s"),*StateText());
}

// ---------------------------------------------------------------- self-test
bool FS47WeekCaseChurch::SelfTest(TArray<FString>& Lines)
{
 using FState=FS47WeekCase::FState;using FIn=FS47WeekCase::FIn;using FOut=FS47WeekCase::FOut;
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s week two case: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 {
  IConsoleVariable* Var=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.week.Case2"));
  Check(WeekCase2Default==1&&Var!=nullptr&&S47ChurchCase::On()==(Var->GetInt()!=0),FString::Printf(TEXT("s47.week.Case2 is registered, 1 by default, and the case reads it (now %d)"),Var?Var->GetInt():-1));
 }
 // The plan: inside nights 9 to 12, never on week two's big night and two clear of it where it can be, off the spine's nights and
 // the shed's night where the window lets it, over 500 seeds and every big night the rounds may give.
 {
  bool bIn=true,bOff=true,bClear=true,bSpine=true,bShed=true,bSame=true,bShift=true;int32 NPlanned=0;
  for(int32 Seed=1;Seed<=500;++Seed)
   for(int32 Big=0;Big<=15;++Big)
    for(const int32 Shed:{0,5,9,11})
    {
     const int32 N=PlanNight(Seed,Big,Shed);
     if(N<=0){bIn=false;continue;}
     ++NPlanned;
     bIn&=N>=FirstNight&&N<=LastNight;bOff&=Big<=0||N!=Big;bShed&=N!=Shed;
     bool bAnyClear=false,bAnyFree=false;
     for(int32 K=FirstNight;K<=LastNight;++K)if(K!=Shed&&(Big<=0||FMath::Abs(K-Big)>=BigClear)){bAnyClear=true;bAnyFree|=!SpineNight(K);}
     bClear&=!bAnyClear||Big<=0||FMath::Abs(N-Big)>=BigClear;
     bSpine&=!bAnyFree||!SpineNight(N);
     bSame&=N==PlanNight(Seed,Big,Shed);
     const int32 Moved=PlanNight(Seed,Big,Shed,N+1);
     bShift&=Moved==0||(Moved>N&&Moved<=LastNight);
    }
  Check(bIn&&NPlanned>0,TEXT("over 500 seeds the case night always falls in nights 9 to 12"));
  Check(bOff&&bClear,TEXT("never on week two's big night, and two nights clear of it whenever the window allows"));
  Check(bSpine&&SpineNight(10)&&!SpineNight(9),TEXT("off the story spine's nights (night 10's low lights) whenever another night is free"));
  Check(bShed,TEXT("never on the shed's own night"));
  Check(bSame&&bShift,TEXT("the same seed plans the same night, and a shift is always later and inside the window"));
  Check(AnchorFor(11,9)==9&&AnchorFor(0,LastNight+1)<0&&AnchorFor(0,8)==0,TEXT("the anchor is two nights before; a game past night 12 with none planned has none"));
 }
 // The phases: hook the morning before, its day, the slip, the call, arrival, phase one, two (by the tiers), the breach, then C.
 {
  const int32 Night=11;const FS47WeekCase::FPlan P=PlanFor(3,Night);const int32 Anchor=AnchorFor(Night,10);
  const auto At=[Anchor](int32 N,double H){FIn In;In.Night=N;In.Hour=H;In.BigNight=Anchor;In.Rate=14.67;In.Dt=0;return In;};
  FState St;
  FOut O=FS47WeekCase::StepState(St,P,At(10,9.));
  const bool bHook=O.bDaleHook&&St.Phase==EPhase::Hook&&St.CaseNight==Night;St.bDaleHook=true;
  O=FS47WeekCase::StepState(St,P,At(11,9.));const bool bDay=St.Phase==EPhase::Day;
  O=FS47WeekCase::StepState(St,P,At(11,20.));const bool bSlip=O.bSlip;St.bSlip=true;
  O=FS47WeekCase::StepState(St,P,At(11,P.CallAt+.01));const bool bNight=St.Phase==EPhase::Night;
  O=FS47WeekCase::StepState(St,P,At(11,P.CallAt+.02));const bool bCall=O.bNightCall;St.bNightCall=true;
  FIn Early=At(11,P.ArriveAt-.05);Early.bAtFarm=true;O=FS47WeekCase::StepState(St,P,Early);const bool bWaits=!O.bBegan;
  FIn Busy=At(11,P.ArriveAt+.05);Busy.bAtFarm=true;Busy.bGroundFree=false;O=FS47WeekCase::StepState(St,P,Busy);const bool bWaitsGround=!O.bBegan&&St.Phase==EPhase::Night;
  FIn Arrive=At(11,P.ArriveAt+.05);Arrive.bAtFarm=true;Arrive.bTierOk=TierLets(Arrive.Hour,14.67,P,Night);O=FS47WeekCase::StepState(St,P,Arrive);
  const bool bBegan=O.bBegan&&St.Phase==EPhase::Phase1;
  Check(bHook&&bDay&&bSlip&&bNight&&bCall&&bWaits&&bWaitsGround&&bBegan,TEXT("hook the morning before, its day, the slip, the call; it waits for the player and for free ground, and begins on arrival"));
  FIn Run=Arrive;Run.Dt=1;FOut Any;
  for(int32 T=0;T<1400&&St.Phase==EPhase::Phase1;++T){Run.Hour+=Run.Rate/3600.;Run.bTierOk=TierLets(Run.Hour,Run.Rate,P,Night);O=FS47WeekCase::StepState(St,P,Run);Any.bEscalated|=O.bEscalated;}
  const bool bTwo=Any.bEscalated&&St.Phase==EPhase::Phase2&&S47NightTiers::Allows(ES47Allowed::Full,FMath::Fmod(Run.Hour+P.Phase2Len*Run.Rate/3600.,24.),Night);
  for(int32 T=0;T<200&&St.Phase==EPhase::Phase2;++T){Run.Hour+=Run.Rate/3600.;O=FS47WeekCase::StepState(St,P,Run);Any.bBreach|=O.bBreach;}
  const bool bThree=Any.bBreach&&St.Phase==EPhase::Phase3;
  FIn Gave=Run;Gave.bSearchGaveUp=true;O=FS47WeekCase::StepState(St,P,Gave);
  const bool bGave=St.Phase==EPhase::Out&&!St.bSettled&&St.Outcome==EOutcome::C;
  FIn Car=Run;Car.bAtFarm=false;Car.bDriving=true;O=FS47WeekCase::StepState(St,P,Car);
  const bool bC=St.Outcome==EOutcome::C&&St.bSettled;
  FIn Saro=At(12,10.);Saro.bAtSaro=true;O=FS47WeekCase::StepState(St,P,Saro);const bool bMorning=O.bMorning;
  St.bMorning=true;FS47WeekCase::StepState(St,P,Saro);
  Check(bTwo&&bThree,TEXT("phase two after phase one's own few minutes, its breach in the full tier"));
  Check(bGave&&bC&&bMorning&&St.Phase==EPhase::Done,TEXT("the search gives up with the player inside (C, open), away in the truck settles C, its morning at the station, then done"));
 }
 // The ways out A to E.
 {
  const int32 Night=11;const FS47WeekCase::FPlan P=PlanFor(5,Night);
  const auto Ground=[&](EPhase Ph){FState G;G.Phase=Ph;G.CaseNight=Night;G.bNightCall=G.bSlip=G.bDaleHook=true;return G;};
  FIn In;In.Night=Night;In.Hour=27.;In.BigNight=Night-2;In.Rate=14.67;In.Dt=1;In.bAtFarm=true;
  FState A=Ground(EPhase::Night);FIn Late=In;Late.bAtFarm=false;Late.Hour=FS47WeekCase::ArriveBy;FS47WeekCase::StepState(A,P,Late);
  FState B=Ground(EPhase::Phase1);FIn Gone=In;Gone.bAtFarm=false;FS47WeekCase::StepState(B,P,Gone);
  FState D=Ground(EPhase::Phase3);FS47WeekCase::StepState(D,P,Gone);
  FState E=Ground(EPhase::Phase3);FIn Taken=In;Taken.bTaken=true;FS47WeekCase::StepState(E,P,Taken);
  FState C=Ground(EPhase::Phase3);FIn Drove=Gone;Drove.bDriving=true;FS47WeekCase::StepState(C,P,Drove);
  Check(A.Outcome==EOutcome::A&&B.Outcome==EOutcome::B&&C.Outcome==EOutcome::C&&D.Outcome==EOutcome::D&&E.Outcome==EOutcome::E,
   TEXT("A never came, B left before the door went, C drove after it, D on foot after it, E taken"));
  bool bEach=true;TSet<FString> Keys;Keys.Add(S47WeekChurch::Key(TEXT("a"),Night));Keys.Add(S47WeekChurch::Key(TEXT("night"),Night));Keys.Add(S47WeekChurch::Key(TEXT("pew"),Night));
  for(const EOutcome O:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})
  {
   const FS47WeekCase::FEnding En=EndingFor(O),Shed=FS47WeekCase::EndingFor(O,TEXT("x"));
   bEach&=!MorningNote(O).IsEmpty()&&!En.Concluded.IsEmpty()&&!En.Means.IsEmpty()&&!En.Short.IsEmpty()&&En.Short.Len()<60&&!En.Concluded.Contains(TEXT("broke out"))
    &&En.Pay==Shed.Pay&&En.bNoPay==Shed.bNoPay&&En.bWardTelex==Shed.bWardTelex&&FMath::IsNearlyEqual(En.Attention,Shed.Attention);
  }
  for(const EOutcome O:{EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})
  {
   const FString K=TraceKey(O,Night);
   bEach&=!TraceText(O).IsEmpty()&&!Keys.Contains(K)&&FS47FreeformCases::LineForFinding(K)==FS47FreeformCases::LandLine&&!FS47Happenings::IsNightFinding(K);
   Keys.Add(K);
  }
  bEach&=TraceText(EOutcome::A).IsEmpty()&&TraceKey(EOutcome::A,Night).IsEmpty()&&EndingFor(EOutcome::None).Concluded.IsEmpty();
  Check(bEach,TEXT("every way out has its note, B to E a record of their own on the land, and each closes in the church's own words with the shed's pay, attention and telex"));
  // The taking at the church (FS47Taken::CaseTakeHere: its roof would refuse it otherwise): only in phase three, only inside, only switched on.
  Check(TakeHereState(true,EPhase::Phase3,true)&&!TakeHereState(false,EPhase::Phase3,true)&&!TakeHereState(true,EPhase::Phase2,true)&&!TakeHereState(true,EPhase::Phase3,false)&&!TakeHereState(true,EPhase::Out,true),
   TEXT("a taking at the church is the case's own only in phase three with the player inside, and never with s47.week.Case2 0"));
  // The back door shut again: B to E the morning after, A (found broken in on its morning) the day after that; never on the ground.
  {
   FState W;W.Phase=EPhase::Done;W.Outcome=EOutcome::C;W.bSettled=true;W.bDoorBroken=true;W.DoorNight=Night;W.bMorning=true;
   FState WA=W;WA.Outcome=EOutcome::A;
   FState WG=W;WG.Phase=EPhase::Phase3;
   FState WAN=WA;WAN.bMorning=false;
   Check(!ShutBackState(W,Night)&&ShutBackState(W,Night+1)&&!ShutBackState(WA,Night+1)&&ShutBackState(WA,Night+2)&&!ShutBackState(WG,Night+1)&&!ShutBackState(WAN,Night+2)&&!ShutBackState(W,Night+5),
    TEXT("the back door is shut again the morning after (A: the day after it was found), never while it is on the ground"));
  }
 }
 // The places to hide: two ways out each, inside the walls, clear of the plan's walls and blocks, and both doors lead out.
 {
  const S47Convent::FPlan& Pl=S47Convent::Plan();
  bool bTwo=true,bIn=true,bFree=true;
  for(const S47ChurchCase::FHide& H:S47ChurchCase::Hides())
  {
   bTwo&=FCString::Strcmp(H.WayA,H.WayB)!=0;
   bIn&=S47ChurchCase::Inside(H.X,H.Z)&&S47ChurchCase::HideAt(H.X,H.Z)>=0;
   for(const S47Convent::FRectL& R:Pl.Walls)bFree&=!(H.X>R.X0-.3&&H.X<R.X1+.3&&H.Z>R.Z0-.3&&H.Z<R.Z1+.3);
   for(const S47Convent::FRectL& R:Pl.Blocks)bFree&=!(H.X>R.X0-.3&&H.X<R.X1+.3&&H.Z>R.Z0-.3&&H.Z<R.Z1+.3);
  }
  Check(S47ChurchCase::Hides().Num()==3&&bTwo&&bIn,TEXT("three places to hide inside the church, each left by two different doors"));
  Check(Pl.bRead&&bFree&&S47Convent::WayOut(Pl,true,false)&&S47Convent::WayOut(Pl,false,true),
   Pl.bRead?FString(TEXT("each clear of the church's walls and furniture, and out by the front door alone or the back door alone")):TEXT("church_convent.json is not read: the hiding places cannot be checked against the church (")+Pl.Error+TEXT(")"));
  Check(S47ChurchCase::FrontNearer(2.86,2.9)&&!S47ChurchCase::FrontNearer(13.3,1.5)&&!S47ChurchCase::FrontNearer(11.15,-1.1),TEXT("the nearer door: the front for the back pews, the back for the sacristy and behind the screen"));
  Check(S47ChurchCase::HideAt(6.,0.)<0&&!S47ChurchCase::Inside(-3.,0.)&&S47ChurchCase::Inside(13.,0.),TEXT("the aisle is no hiding place; the forecourt is outside, the sacristy inside"));
 }
 // The looks: the nave first, then each place once from the seed; low and dark is never found; standing, found in the open or where it looks.
 {
  bool bOrder=true;TSet<int32> Firsts;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   const TArray<int32> L=S47ChurchCase::LookOrder(Seed);
   TSet<int32> Seen;for(const int32 V:L)Seen.Add(V);
   bOrder&=L.Num()==4&&L[0]==-1&&Seen.Num()==4&&Seen.Contains(0)&&Seen.Contains(1)&&Seen.Contains(2)&&L==S47ChurchCase::LookOrder(Seed);
   if(L.Num()>1)Firsts.Add(L[1]);
  }
  Check(bOrder&&Firsts.Num()==3,TEXT("the nave first, then every place to hide once, in an order the seed draws"));
  const bool bRule=!S47ChurchCase::LookFinds(-1,-1,true,true)&&!S47ChurchCase::LookFinds(1,1,true,true)&&S47ChurchCase::LookFinds(-1,-1,true,false)
   &&S47ChurchCase::LookFinds(2,2,true,false)&&!S47ChurchCase::LookFinds(0,2,true,false)&&S47ChurchCase::LookFinds(0,-1,true,false)&&!S47ChurchCase::LookFinds(-1,-1,false,false);
  Check(bRule,TEXT("low and dark is never found; standing or lit, found in the open or in the place it looks at; outside the walls, never"));
  Check(S47ChurchCase::GiveUpTime()<FS47WeekCase::Phase3Cap&&S47ChurchCase::LookTime(0)>S47ChurchCase::SeenGrace,TEXT("it gives up before phase three's cap, and its first look leaves time to get down"));
 }
 // Save and Continue: an older save has none; on the ground it is the night waiting again; done is kept; the key is listed.
 {
  FState St;int32 Pn=0;LoadState(nullptr,St,Pn);
  Check(St.Phase==EPhase::Hook&&Pn==0&&!SaveState(St,0).IsValid(),TEXT("an older save has none and writes none until it is planned"));
  FState G;G.Phase=EPhase::Phase3;G.CaseNight=11;G.bDaleHook=G.bSlip=G.bNightCall=true;
  FState LG;int32 LP=0;LoadState(SaveState(G,11),LG,LP);
  Check(LG.Phase==EPhase::Night&&LG.CaseNight==11&&LP==11&&LG.bDaleHook&&LG.bNightCall&&LG.Outcome==EOutcome::None,TEXT("saved on the ground it is the night waiting again (Continue goes back to SARO's log)"));
  FState Out;Out.Phase=EPhase::Out;Out.Outcome=EOutcome::D;Out.CaseNight=11;Out.bSettled=true;
  FState LO;int32 LOP=0;LoadState(SaveState(Out,11),LO,LOP);
  FState Dn;Dn.Phase=EPhase::Done;FState LD;int32 LDP=0;LoadState(SaveState(Dn,0),LD,LDP);
  Check(LO.Phase==EPhase::Out&&LO.Outcome==EOutcome::D&&LD.Phase==EPhase::Done,TEXT("a way out is kept with its letter, and done stays done"));
  Check(FS47FreeformSession::ListedSaveKeys().Contains(TEXT("weekChurch")),TEXT("weekChurch is on the listed save keys"));
  FS47WeekCaseChurch C(nullptr);
  C.S.Phase=EPhase::Phase2;const bool bGround=!S47ChurchCase::On()||(C.HoldsGround()&&!C.HoldsPlace());
  C.S.Phase=EPhase::Night;const bool bNightHeld=!S47ChurchCase::On()||(!C.HoldsGround()&&C.HoldsPlace());
  C.S.Phase=EPhase::Done;const bool bDone=!C.HoldsGround()&&!C.HoldsPlace();
  Check(bGround&&bNightHeld&&bDone&&!Holds(nullptr)&&!HoldsPlace(nullptr)&&!NightHolds(nullptr),TEXT("on the ground it holds the ground, from the call the place, and both let go when done"));
  {
   using namespace S47WeekChurch;
   Check(PewFigureVisible(true,EPhase::Phase1,false,-1.,0.,8.)
    &&PewFigureVisible(true,EPhase::Phase1,true,10.,11.5,4.)
    &&!PewFigureVisible(true,EPhase::Phase1,true,10.,11.5,1.2)
    &&!PewFigureVisible(true,EPhase::Phase1,false,-1.,0.,1.2)
    &&!PewFigureVisible(true,EPhase::Phase1,true,10.,13.0,4.)
    &&!PewFigureVisible(true,EPhase::Phase1,true,-1.,13.0,4.)
    &&!PewFigureVisible(true,EPhase::Phase2,false,-1.,0.,8.)
    &&!PewFigureVisible(false,EPhase::Phase1,false,-1.,0.,8.),
    TEXT("back pew silhouette shows in phase 1 before/during the beat and clears when approached, dismissed, escalated, or switched off"));
   C.Clean(TEXT("stop"));
  }
 }
 // Phase/state invariants, TierLets/PlanFor bounds, s47.week.Case2 0, and DevPhase3/DevStop guards.
 {
  const FS47WeekCase::FPlan PT=PlanFor(7,11);
  const double BreachedAt=FMath::Min(PT.ArriveAt+FMath::Clamp(PT.Phase2Len,30.,150.)*UsualRate/3600.,31.9);
  Check(PT.ArriveAt>=S47NightTiers::GlimpseHour(11)&&FMath::IsNearlyEqual(PT.CallAt,PT.ArriveAt-.5)&&FMath::IsNearlyEqual(PT.CallUntil,PT.ArriveAt+.5)
   &&PT.Phase1Auto>=270.&&PT.Phase1Auto<=330.&&PT.Phase2Len>=80.&&PT.Phase2Len<=100.
   &&TierLets(PT.ArriveAt,UsualRate,PT,11)==S47NightTiers::Allows(ES47Allowed::Full,S47WeekChurch::DayHour(BreachedAt),11),
   TEXT("church plan hours, phase lengths, and TierLets agree with the night tiers"));

  FS47WeekCaseChurch Dev(nullptr);
  bool bPhases=true;
  for(const EPhase Ph:{EPhase::Hook,EPhase::Day,EPhase::Night,EPhase::Phase1,EPhase::Phase2,EPhase::Phase3,EPhase::Out,EPhase::Done})
  {
   Dev.S=FState();Dev.S.Phase=Ph;Dev.S.CaseNight=11;Dev.S.bSettled=(Ph==EPhase::Out);
   const bool bWantGround=S47ChurchCase::On()&&(Ph==EPhase::Phase1||Ph==EPhase::Phase2||Ph==EPhase::Phase3);
   const bool bWantPlace=S47ChurchCase::On()&&Ph==EPhase::Night;
   const bool bWantNight=S47ChurchCase::On()&&(Ph==EPhase::Day||Ph==EPhase::Night||Ph==EPhase::Phase1||Ph==EPhase::Phase2||Ph==EPhase::Phase3);
   bPhases&=Dev.HoldsGround()==bWantGround&&Dev.HoldsPlace()==bWantPlace&&Dev.NightHolds(11,26.5)==bWantNight;
   if(Ph==EPhase::Day)bPhases&=!Dev.NightHolds(11,18.);
   if(Ph==EPhase::Out){Dev.S.bSettled=false;bPhases&=Dev.NightHolds(11,26.5)==S47ChurchCase::On();}
  }
  FString WhyNull;
  Dev.S=FState();Dev.S.Phase=EPhase::Phase1;Dev.S.CaseNight=11;
  const bool bRefusesNull=!Dev.DevStart(WhyNull)&&!WhyNull.IsEmpty()&&!Dev.DevPhase3(WhyNull)&&!WhyNull.IsEmpty()&&!Dev.DevForce(EOutcome::C,WhyNull)&&!WhyNull.IsEmpty();
  Dev.DevBefore=FState();Dev.DevBefore.Phase=EPhase::Phase2;Dev.DevBefore.CaseNight=10;Dev.DevPlanned=10;Dev.bDevBefore=true;
  Dev.S.Phase=EPhase::Phase3;Dev.S.CaseNight=11;Dev.Planned=11;
  Dev.DevStop();
  const bool bRestored=Dev.Phase()==(S47ChurchCase::On()?EPhase::Night:EPhase::Phase2)&&Dev.S.CaseNight==10&&Dev.PlannedNight()==10&&!Dev.bDevBefore;
  Check(bPhases&&bRefusesNull&&bRestored,TEXT("all church phases keep hold/night invariants, dev transitions refuse without Freeform, and DevStop restores prior state"));

  if(IConsoleVariable* Case2Var=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.week.Case2")))
  {
   const int32 Was=Case2Var->GetInt();const EConsoleVariableFlags By=EConsoleVariableFlags(FMath::Max<uint32>(uint32(Case2Var->GetFlags()&ECVF_SetByMask),uint32(ECVF_SetByCode)));
   FState G;G.Phase=EPhase::Phase3;G.CaseNight=11;G.bDaleHook=G.bSlip=G.bNightCall=true;
   const S47J::FObj In=SaveState(G,11);const FString InText=S47J::Write(In);
   Case2Var->Set(TEXT("0"),By);
   FS47WeekCaseChurch Off(nullptr);Off.S.Phase=EPhase::Phase3;Off.S.CaseNight=11;Off.Planned=11;Off.Loaded=In;
   FString WhyOff;
   const S47J::FObj OutObj=Off.Save();
   const bool bOff=!S47ChurchCase::On()&&!Off.HoldsGround()&&!Off.HoldsPlace()&&!Off.NightHolds(11,26.5)&&!Off.TakeHere()
    &&!Off.DevStart(WhyOff)&&!Off.DevPhase3(WhyOff)&&!Off.DevForce(EOutcome::C,WhyOff)&&OutObj.IsValid()&&S47J::Write(OutObj)==InText;
   Case2Var->Set(*FString::FromInt(Was),By);
   Check(bOff&&S47ChurchCase::On()==(Was!=0),TEXT("s47.week.Case2 0 holds nothing, takes nobody, refuses dev starts, and returns loaded save untouched"));
  }
 }
 // The words: clean by the happenings' list, the script lint, no Story's number or clock, no names; the hook says where and when, never what.
 {
  FString Bad;
  for(const FString& T:AllWords())
  {
   FString Which;
   if(!S47ChurchCase::WordsClean(T,&Which)||!S47Hap::Clean(T)||!S47Script::LintText(T).IsEmpty()||T.Contains(TEXT("8:15"))||T.Contains(TEXT("20:15"))||T.Contains(TEXT("Reyes")))Bad+=T.Left(48)+TEXT(" [")+Which+TEXT("] / ");
  }
  Check(Bad.IsEmpty(),TEXT("every line is clean ")+Bad);
  FString W1,W2,W3;
  Check(!S47ChurchCase::WordsClean(TEXT("Dale said"),&W1)&&!S47ChurchCase::WordsClean(TEXT("a UFO"),&W2)&&!S47ChurchCase::WordsClean(TEXT("at 0347"),&W3)&&S47ChurchCase::WordsClean(TEXT("the dalesman, afforded"))
   ,TEXT("the banned list: whole words and parts, and a word inside another is no match"));
  bool bNoWhat=true;
  {const FString L=FString(S47WeekChurch::HookNote).ToLower();for(const TCHAR* Wd:{TEXT("creature"),TEXT("knock"),TEXT("bell"),TEXT("door"),TEXT("taken"),TEXT("pew"),TEXT("candle")})bNoWhat&=!L.Contains(Wd);}
  Check(bNoWhat,TEXT("the hook says where and when, never what"));
  bool bNoHead=true;for(const FString& T:AllWords())bNoHead&=!T.StartsWith(TEXT("DALE"))&&!T.Contains(TEXT(" D.\""));
  Check(bNoHead,TEXT("nothing on paper is captioned or signed in his name"));
 }
 // Tom's voice rule: every line the case sends over the set in his name (DALE: head, his hail) is one of his recorded takes, word for word.
 {
  const TArray<FString> Said=DaleWords(),Texts=TakeTexts(),Ids=TakeIds();
  bool bAll=Said.Num()>0;FString Missing;
  for(const FString& T:Said)if(!Texts.Contains(T)){bAll=false;Missing+=T.Left(40)+TEXT(" / ");}
  TSet<FString> Unique;for(const FString& T:Texts)Unique.Add(T);
  Check(bAll&&Unique.Num()==Texts.Num()&&Ids.Num()==Texts.Num(),TEXT("every line in his name is one of the reused takes ")+Missing);
  // Against the bank itself (Content/Audio/Raw/voices.json, "dale"): each take there, its exact words, on the walkie.
  FString Raw;
  const FString Bank=FPaths::ProjectContentDir()/TEXT("Audio/Raw/voices.json");
  if(FFileHelper::LoadFileToString(Raw,*Bank))
  {
   S47J::FObj Root;const TSharedRef<TJsonReader<>> R=TJsonReaderFactory<>::Create(Raw);
   TMap<FString,FString> Have;
   if(FJsonSerializer::Deserialize(R,Root)&&Root.IsValid())
    for(const TSharedPtr<FJsonValue>& V:S47J::Arr(S47J::Obj(S47J::Obj(Root,TEXT("dale")),TEXT("catalog")),TEXT("clips")))
    {
     const S47J::FObj C=V.IsValid()?V->AsObject():nullptr;
     if(C.IsValid()&&S47J::Str(C,TEXT("channel"))==TEXT("walkie"))Have.Add(S47J::Str(C,TEXT("id")),S47J::Str(C,TEXT("text")));
    }
   bool bBank=Have.Num()>0;FString Off;
   for(int32 I=0;I<Ids.Num();++I){const FString* T=Have.Find(Ids[I]);if(!T||*T!=Texts[I]){bBank=false;Off+=Ids[I]+TEXT(" ");}}
   Check(bBank,FString::Printf(TEXT("each reused take is in the voice bank on the walkie with these exact words (%d takes) %s"),Have.Num(),*Off));
  }
  else Lines.Add(TEXT("SKIP week two case: voices.json is not here (")+Bank+TEXT("): the reused takes are checked against the list only (verified against Narrative/DaleVoice/catalog.json on 2 Dec)"));
 }
 return OK;
}
