#include "S47Happenings.h"
#include "S47Album.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Sneak.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Glimpses.h"
#include "S47Grade.h"
#include "S47Cryptid.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightTiers.h"
#include "S47Openings.h"
#include "S47Places.h"
#include "S47Radio.h"
#include "S47Rhythm.h"
#include "S47Script.h"
#include "S47Seen.h"
#include "S47Story.h"
#include "S47Taken.h"
#include "S47Tape.h"
#include "S47Tripo5.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47Web.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Grade,Log,All);

// SCEN-GRADE-20261122 (S47Grade.h): scenario J in the world. What FS47Grade says is drawn with what the happenings have: the dark round
// thing and its four holes (props gr_craft, gr_holes, the visor's glint gr_visor: basic shapes in S47Happenings.cpp's Prop), Tom's static
// figure (glimpse_quarouble, S47Tripo5; a build without the private model has none and says so), the made low tone for the hum, the lamp's
// flicker and the car radio's drift on its beat, the magnetometer's needle, 1420 (or the CB, or Dale), the SARO LOG, the camera's album,
// the field recorder, the counter (DoseAt), the danger count, the tiers, their attention and FS47Taken (the Grade taker, through its gate).
// The walker's MoveScale is this scenario's only while the legs are held, and is given back whatever ends it (GradeRelease).
// SCEN-DOSSIER-JN-20261122: what the player gets of it (SHAPE, TAPE, GROUND, GEIGER) goes in its own dossier kind's file too, the short
// one with the visor (S47Dossier::EKind::Visor; the marks by the night it stood), beside its own file here (s47.dossier.Later 0: here only).
namespace S47Hap
{
 FString ClockText(double Clock);
 double HourOf(double Clock);
}
namespace S47GradePlayLocal
{
 const TCHAR* const HumKey=TEXT("gradeHum");
 const TCHAR* const StakeKey=TEXT("gradeStake");
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("grade_%s_d%d"),What,Night);}
 FString Clk(double Clock){return S47Script::PlayerClock(Clock);}
 bool Daylight(double Clock){const double H=S47Hap::HourOf(Clock);return H>=6.2&&H<19.6;}
 // Made once, never each frame: the props' kinds, the lamp's source name, the kit's id.
 const FString& Craft(){static const FString S(TEXT("gr_craft"));return S;}
 const FString& Holes(){static const FString S(TEXT("gr_holes"));return S;}
 const FString& Visor(){static const FString S(TEXT("gr_visor"));return S;}
 const FString& Body(){static const FString S(TEXT("glimpse_quarouble"));return S;}
 const FString& Flick(){static const FString S(TEXT("grade"));return S;}
 const FString& Magnet(){static const FString S(TEXT("magnetometer"));return S;}
 const FString& Stake(){static const FString S(TEXT("stake"));return S;}
 const FString& Tank(){static const FString S(TEXT("tank"));return S;}
 // (the figures' table is fixed: looked up once, not each frame)
 double FigureHeight(){static const double H=[]{const S47Tripo5::FModel* T5=S47Tripo5::Find(TEXT("quarouble"));return T5?T5->HeightM:1.;}();return H;}
 // The figure is seen within this (SeenLit's reach): no camera, trace or light is asked for it farther off.
 constexpr double FigSeenM=320;
 // The hum: the made low tone (two near notes that beat, and one an octave up) a little higher, close and dull.
 constexpr float HumRate=1.55f,HumHiRate=1.9f;
 // SCEN-DOSSIER-JN-20261122: into the dossier, once a key (FS47FreeformSession::TagEvidence refuses one it has)
 void DossierTag(FS47FreeformSession* F,const FString& K,S47Dossier::EType Type,int32 Night){if(F&&S47Dossier::LaterOwn())F->TagEvidence(K,S47Dossier::EKind::Visor,Type,Night);}
}

int32 FS47Happenings::GradePlaceIndex() const
{
 if(!GradeDevPlace.IsEmpty())return GradeDevPlace==FS47Grade::Places[1]?1:0;
 if(!M||!M->Freeform)return 0;
 return FS47Grade::PlaceIndex(M->Freeform->Seed());
}
FString FS47Happenings::GradePlace() const{return FS47Grade::Places[GradePlaceIndex()];}
bool FS47Happenings::GradeSpot(double& OutX,double& OutZ) const
{
 if(!M||!M->Freeform||!M->Freeform->EventPlaces)return false;
 // (the event places' table is fixed; the place's id is made once per index)
 static const FString Ids[2]={FString(FS47Grade::Places[0]),FString(FS47Grade::Places[1])};
 const int32 I=GradePlaceIndex();
 const FS47EventPlace* Pl=M->Freeform->EventPlaces->Find(Ids[I]);if(!Pl)return false;
 const FVector2D S=FS47Grade::SpotOf(Ids[I],FVector2D(Pl->X,Pl->Z));
 OutX=S.X;OutZ=S.Y;return true;
}
bool FS47Happenings::GradeFigure(double& OutX,double& OutZ) const
{
 if(!QGrade.Up())return false;
 OutX=QGrade.FigurePos.X;OutZ=QGrade.FigurePos.Y;return true;
}
bool FS47Happenings::GradeStake(double& OutX,double& OutZ) const
{
 return M&&M->Freeform&&M->Freeform->Places&&M->Freeform->Places->Spot(S47GradePlayLocal::Stake(),OutX,OutZ);
}
bool FS47Happenings::GradeHoles(double& OutX,double& OutZ) const
{
 if(!FS47Grade::Enabled()||!M||!M->Freeform||!QGrade.HolesLie(FS47FreeformSession::NightOf(M->Freeform->Clock())))return false;
 OutX=QGrade.HolesAt().X;OutZ=QGrade.HolesAt().Y;return true;
}
void FS47Happenings::DevGrade(const FString& Place,bool bAlone)
{
 GradeRelease();GradeHide(true);
 bGradeForce=true;bGradeAlone=bAlone;GradeDevPlace=Place;QGrade.Reset();GradeFileKinds=0;GradeNeedleNight=0;GradeCallTry=0;GradeNearM=1e9;
 UE_LOG(LogS47Grade,Display,TEXT("S47: grade: forced (%s)%s"),Place.IsEmpty()?TEXT("the seed's place"):*Place,bAlone?TEXT(", the night kept to it"):TEXT(""));
}
void FS47Happenings::DevGradeStop()
{
 GradeRelease();GradeHide(true);
 bGradeForce=bGradeAlone=false;GradeDevPlace.Empty();QGrade.Reset();GradeFileKinds=0;GradeNearM=1e9;
 UE_LOG(LogS47Grade,Display,TEXT("S47: grade: stopped and cleared"));
}
void FS47Happenings::GradeRelease()
{
 // The legs given back, the hum stopped dead, the lamp's flicker off: whatever ended it (a stop, the switch, a load, the ground).
 if(bGradeHeldMove){if(M&&IsValid(M->Player))M->Player->MoveScale=1;bGradeHeldMove=false;}
 if(M&&IsValid(M->Audio)&&!IsEngineExitRequested())
 {
  if(bGradeHum)M->Audio->Stop(S47GradePlayLocal::HumKey,0.f);
  if(bGradeStakeHum)M->Audio->Stop(S47GradePlayLocal::StakeKey,0.f);
 }
 bGradeHum=bGradeHumHi=bGradeStakeHum=false;
 if(GradeFlick>0&&M&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,S47GradePlayLocal::Flick());
 GradeFlick=-1;
 if(GradeFadeLeft>0&&M&&IsValid(M->UI))M->UI->Fade(false);
 GradeFadeLeft=0;
}
void FS47Happenings::GradeHide(bool bHoles)
{
 using namespace S47GradePlayLocal;
 if(IsEngineExitRequested()||IsGarbageCollecting())return;
 if(FProp* P=FindProp(Craft())){PropLamps(*P,0.f);ShowProp(*P,false);}
 if(FProp* P=FindProp(Body())){PropBeam(*P,FVector::ZeroVector,FVector::ZeroVector,0.,0.);ShowProp(*P,false);}
 if(FProp* P=FindProp(Visor()))ShowProp(*P,false);
 if(bHoles)if(FProp* P=FindProp(Holes()))ShowProp(*P,false);
 bGradeShown=bGradeVisorShown=false;if(bHoles)bGradeHolesShown=false;
 GradeLife.Reset(); // (FIGURE-LIFE-20261122: shown again, it starts still)
}
void FS47Happenings::GradeFile(int32 Night)
{
 // Its own file, written again each time a box is newly filled (a record a kind: the notebook keeps each as it stood).
 auto* F=M?M->Freeform.Get():nullptr;if(!F)return;
 const int32 Kinds=QGrade.Kinds();
 if(Kinds<=GradeFileKinds)return;
 GradeFileKinds=Kinds;
 bool Boxes[4];for(int32 I=0;I<4;++I)Boxes[I]=QGrade.HasBox(FS47Grade::EBox(I));
 F->RecordEvidence(FString::Printf(TEXT("grade_file_%d"),Kinds),FS47Grade::FileText(Boxes,QGrade.Stage()));
 UE_LOG(LogS47Grade,Display,TEXT("S47: grade: its file has %d kinds from %d nights: %s (night %d)"),Kinds,QGrade.Nights(),QGrade.Stage()>=2?TEXT("MARKS"):TEXT("OUTLINE"),Night);
}

void FS47Happenings::StepGrade(double Dt)
{
 using namespace S47GradePlayLocal;
 auto* F=M->Freeform.Get();
 if(!F||!F->EventPlaces||!M->World||!M->Web||!M->Player)return;
 const double Clock=F->Clock(),H=HourOfNight(Clock),HourOfDay=FMath::Fmod(Clock,86400.)/3600.;
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 // s47.scen.Grade 0: nothing of it runs, is drawn or heard; one under way is over at once and gives the legs back.
 if(!FS47Grade::Enabled())
 {
  if(QGrade.Up())QGrade.Abort(Night);
  if(bGradeHeldMove||bGradeHum||bGradeStakeHum||GradeFlick>0||GradeFadeLeft>0)GradeRelease();
  if(bGradeShown||bGradeVisorShown||bGradeHolesShown)GradeHide(true);
  return;
 }
 // The fade after the lost minutes comes up by itself.
 if(GradeFadeLeft>0)
 {
  GradeFadeLeft-=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
  if(GradeFadeLeft<=0)
  {
   GradeFadeLeft=0;
   if(M->UI){M->UI->Fade(false);M->UI->Thought(FString::Printf(TEXT("%s. It was %s a moment ago."),*Clk(F->Clock()),*GradeLostAt),5.f);}
  }
 }
 // Nothing to do on a night it cannot come, with nothing of it left on the land or to report (no work each frame then).
 if(!bGradeForce&&!FS47Grade::NightOpen(Night)&&!QGrade.Up()&&!QGrade.HolesLie(Night)&&QGrade.Got()==0&&!bGradeHeldMove)
 {
  if(bGradeHum||bGradeStakeHum||GradeFlick>0)GradeRelease();
  if(bGradeShown||bGradeVisorShown||bGradeHolesShown)GradeHide(true);
  return;
 }
 double SpX=0,SpZ=0;
 if(!GradeSpot(SpX,SpZ)){GradeNearM=1e9;if(QGrade.Up()||bGradeHeldMove)GradeRelease();return;}
 const int32 PlaceI=GradePlaceIndex();
 const TCHAR* const PlaceId=FS47Grade::Places[PlaceI];
 const bool bLive=bGradeForce||(F->RulesLive()&&!F->InTutorial());
 // ---- 1 the word before: 1420's caller (the truck's radio on it), else the CB's stranger or Dale on the walkie ----
 if(bLive&&FS47Grade::Enabled()&&!bGradeAlone&&QGrade.CallerDue(Night)&&FS47Grade::NightOpen(Night)&&(bGradeForce||FS47Grade::HisNight(F->Seed(),Night))
  &&H>=FS47Grade::CallFrom&&H<FS47Grade::CallUntil&&Now.Id.IsEmpty()&&Paced>=GradeCallTry)
 {
  GradeCallTry=Paced+20;
  bool bSaid=false;
  if(M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche")&&M->Radio&&M->Story)
  {
   if(const TSharedPtr<FS47Station>* St=M->Radio->Stations.Find(TEXT("caliche"));St&&St->IsValid())
   {
    TArray<FS47RadioLine> Lines;
    Lines.Add(FS47RadioLine(FS47Grade::CallerLine(),TEXT("man"),TEXT("a caller")));
    Lines.Add(FS47RadioLine(FS47Grade::EarlLine(),TEXT("host")));
    if((*St)->Slot(Lines,M->Story->Clock()))
    {
     bSaid=true;QGrade.CallerSaid(Night);
     F->RecordEvidence(Key(TEXT("caller"),Night),FS47Grade::CallerRecord(Clk(Clock),true));
     if(PlaceI==0&&F->Places)F->Places->Hear(Tank());
     UE_LOG(LogS47Grade,Display,TEXT("S47: grade: 1420's caller on the old grade, night %d %s"),Night,*Clk(Clock));
     M->RequestAutosave();
    }
   }
  }
  if(!bSaid&&H>=FS47Grade::TipAfter)
  {
   QGrade.CallerSaid(Night);
   const TWeakPtr<uint8> Guard=Life;const int32 N=Night;const int32 PlaceIdx=PlaceI;
   Tip({FS47Grade::CbLine()},TEXT("man"),FS47Grade::DaleLine(),[this,Guard,N,PlaceIdx]
   {
    if(!Guard.IsValid()||!M||!M->Freeform)return;
    auto* S=M->Freeform.Get();
    S->RecordEvidence(S47GradePlayLocal::Key(TEXT("caller"),N),FS47Grade::CallerRecord(S47GradePlayLocal::Clk(S->Clock()),false));
    if(PlaceIdx==0&&S->Places)S->Places->Hear(S47GradePlayLocal::Tank());
    M->RequestAutosave();
   });
   UE_LOG(LogS47Grade,Display,TEXT("S47: grade: no 1420 in the truck: the word on the CB or by Dale, night %d"),Night);
  }
 }
 // ---- 5 the report, at SARO once it has gone (the building asked only with something to file) ----
 if(QGrade.Got()!=0&&!QGrade.Up()&&QGrade.ReportDue(FS47FieldRadio::InSaroBuilding(M)))
 {
  const int32 Got=QGrade.Got(),On=QGrade.GotOn();
  int32 Paid=0;FString Pay;
  if(FS47Grade::FileAs(Got)==2&&!QGrade.Paid())
  {
   FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
   Paid=F->EarnFieldFor(FS47Grade::ReportPay,TEXT("field report"),TEXT("scen.grade"),TEXT("report"),&Why);
   Pay=TEXT(" ")+FS47FreeformSession::FieldPayLine(Paid,Why);
   QGrade.SetPaid();
  }
  F->RecordEvidence(Key(TEXT("report"),On),FS47Grade::ReportText(On,Got,PlaceId,Paid));
  if(M->UI)M->UI->Toast(FString(FS47Grade::FileAs(Got)==2?TEXT("Field report filed: the old grade."):TEXT("Field report filed provisional: the old grade."))+Pay,7.f);
  QGrade.Reported(On);
  UE_LOG(LogS47Grade,Display,TEXT("S47: grade: the report filed at SARO for night %d (%s, paid %d)"),On,FS47Grade::FileAs(Got)==2?TEXT("complete"):TEXT("provisional"),Paid);
  M->RequestAutosave();
 }
 // Off its hours (or not its night) with nothing standing, nothing held and no holes lying: no more work this frame.
 const bool bHisHours=FS47Grade::HourOpen(H)&&FS47Grade::NightOpen(Night)&&(bGradeForce||FS47Grade::HisNight(F->Seed(),Night));
 if(!QGrade.Up()&&!QGrade.Holding()&&!bGradeHeldMove&&!QGrade.HolesLie(Night)&&!bHisHours)
 {
  GradeNearM=1e9;
  if(bGradeHum||bGradeStakeHum||GradeFlick>0)GradeRelease();
  if(bGradeShown||bGradeVisorShown||bGradeHolesShown)GradeHide(true);
  return;
 }
 double Px=0,Pz=0;const bool bWhere=PlayerRoad(Px,Pz);
 const FVector2D Player(Px,Pz),Spot(SpX,SpZ);
 // The holes, while they lie with nothing standing on them: how far off they are.
 double LieX=0,LieZ=0;
 const double HolesD=!QGrade.Up()&&bWhere&&GradeHoles(LieX,LieZ)?FVector2D::Distance(Player,FVector2D(LieX,LieZ)):1e9;
 const bool bMayLand=bLive&&bHisHours&&!QGrade.Up()&&QGrade.DoneNight()!=Night;
 // Nothing standing or held, nothing more to come down tonight, the holes (if they lie: days of them) far off: nothing is measured or drawn.
 if(!QGrade.Up()&&!QGrade.Holding()&&!bGradeHeldMove&&!bMayLand&&HolesD>=FS47Grade::HolesNearM)
 {
  GradeNearM=1e9;
  if(bGradeHum||bGradeStakeHum||GradeFlick>0)GradeRelease();
  if(bGradeShown||bGradeVisorShown||bGradeHolesShown)GradeHide(true);
  return;
 }
 // ---- the measures (each only where it can matter: no camera, trace, light or count is asked for nothing) ----
 FS47Grade::FIn In;In.Seed=F->Seed();In.Night=Night;In.Hour=H;In.Secs=M->T;In.bLive=bLive;In.bForced=bGradeForce;
 double StX=0,StZ=0;const bool bStake=GradeStake(StX,StZ);
 In.PlaceM=bWhere?FVector2D::Distance(Player,Spot):1e9;
 In.StakeM=bWhere&&bStake?FVector2D::Distance(Player,FVector2D(StX,StZ)):1e9;
 In.FigureM=bWhere&&QGrade.Up()?FVector2D::Distance(Player,QGrade.FigurePos):1e9;
 const double Near=FMath::Min(In.PlaceM,In.FigureM);
 GradeNearM=Near;
 In.bDriving=bWhere&&Driving();
 // On foot and in the building are asked only while it stands or by its holes (Outdoors is a trace).
 if(QGrade.Up()||HolesD<FS47Grade::HolesNearM)
 {
  In.bInSaro=FS47FieldRadio::InSaroBuilding(M);
  In.bOnFoot=bWhere&&!In.bDriving&&!In.bInSaro&&Outdoors();
 }
 In.bGroundFree=Now.Id.IsEmpty()&&!FS47WeekCase::HoldsFarm(M)&&!FS47WeekCasePost::HoldsPlace(M)&&!(F->Taken&&F->Taken->Busy());
 // Where it stands in the world: while it stands, or when it may come down now within sight of the player (it comes down unseen).
 const bool bLandCheck=bMayLand&&(bGradeForce||H>=FS47Grade::LandHour(F->Seed(),Night))&&In.PlaceM<=FS47Grade::AppearFarM;
 const bool bSpotTried=QGrade.Up()||bLandCheck;
 FVector SpotAt=FVector::ZeroVector;bool bSpotAt=bSpotTried&&WorldOf(Spot.X,Spot.Y,SpotAt);
 In.bSpotInView=bLandCheck&&bSpotAt&&Seen(SpotAt+FVector(0,1.5,0),2000,38);
 FVector FigAt=FVector::ZeroVector;const bool bFigAt=QGrade.Up()&&WorldOf(QGrade.FigurePos.X,QGrade.FigurePos.Y,FigAt);
 const double FigH=FigureHeight();
 const FVector VisorAt=bFigAt?FigAt+FVector(FMath::Sin(QGrade.FigureYaw)*.17,FigH*.78,FMath::Cos(QGrade.FigureYaw)*.17):FVector::ZeroVector;
 if(bFigAt&&In.FigureM<=FigSeenM)
 {
  // Seen: in the view, nothing solid between, by the thing's own light (it stands in it) or the lamp, the truck's lights, the day.
  In.bFigureSeen=SeenLit(FigAt+FVector(0,FigH*.6,0),FigSeenM,30,LitOwn|LitGround);
  // A light held on its visor: the spotlight from the cab, aimed, within VisorSpotM; or the flashlight within VisorLampM, held on it.
  const FS47TruckLamp* Spot0=F->TruckLamp.Get();
  if(In.bDriving&&Spot0&&Spot0->Shining()&&In.FigureM<=FS47Grade::VisorSpotM&&Spot0->Aims(VisorAt)&&In.bFigureSeen){In.bVisorLit=true;In.bVisorSpot=true;}
  const FS47Flashlight* Lamp=M->Night?M->Night->Flashlight.Get():nullptr;
  if(!In.bVisorLit&&In.bFigureSeen&&In.bOnFoot&&In.FigureM<=FS47Grade::VisorLampM+3&&Lamp&&Lamp->bOn&&!Lamp->Dead())
  {
   const FS47Cam Cam=M->Night->GlimpseIn(true).Cam;
   const FVector To=VisorAt-Cam.Pos;
   const double Off=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Cam.Forward.GetSafeNormal(),To.GetSafeNormal()),-1.,1.)));
   In.bVisorLit=To.Size()<=FS47Grade::VisorLampM&&Off<=FS47Grade::VisorDeg;
  }
 }
 In.bRecording=F->Tape&&F->Tape->Recording();
 In.Shots=M->Night&&M->Night->Album?M->Night->Album->Shots().Num():0;
 In.Attention=F->Attention?F->Attention->Score():0.;
 // SCEN-SNEAK-20261201 (s47.scen.Sneak): on foot, how plainly it makes the player out: crouched with the lamp off it notices them nearer
 // (FS47Grade::NearFor). A crouched walker cannot run (AS47Walker stands up first), so its pace is a creep: S47Sneak::ScenCreepMps.
 if(In.bOnFoot&&M->Player)In.SeenK=S47Sneak::ScenSeen(M->Player->Sneak(),M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn&&!M->Night->Flashlight->Dead(),0.,S47Sneak::ScenOn());
 if(Near<FS47Grade::NearFor(In.SeenK)&&In.bOnFoot&&!QGrade.Holding())
 {
  // Asked only as the player comes near on foot: the night's danger count against the rhythm's limit for this night (its own day and
  // assessment: two from night 22), the tiers out there, nobody being taken now.
  const int32 Limit=M->Rhythm?M->Rhythm->Data().DangerLimit(F->Day(),M->Rhythm->Data().AssessNow()):1;
  const int32 Tonight=F->Director?F->Director->DangerTonight():0;
  In.bDangerOk=(Limit<0||Tonight<Limit)&&S47NightTiers::AllowsAt(ES47Allowed::Full,HourOfDay,Night,true)&&!(F->Taken&&F->Taken->Busy());
 }
 // The taking is asked only when it is wanted: the legs' last moment, a night from 22, their attention over the line (the gate logs a no).
 if(QGrade.WantsTake()&&F->Taken&&FS47Grade::MayTake(Night,In.Attention,true))In.bTakeOk=F->Taken->Gate(false);
 const FS47Grade::EPhase Was=QGrade.Phase();
 FS47Grade::FOut O=QGrade.Step(Dt,In);
 // CRYPTID-QUIET-20261203 (S47Cryptid): the quiet while it stands (its body where the figure is, for the photograph's one less)
 if(QGrade.Up()&&In.PlaceM<600)
 {
  FVector CqAt;const bool bCqFig=!QGrade.FigurePos.IsZero()&&WorldOf(QGrade.FigurePos.X,QGrade.FigurePos.Y,CqAt);
  if(bCqFig)S47Cryptid::Hold(TEXT("grade"),CqAt,uint8(S47Cryptid::FBody|S47Cryptid::FYield));
  else if(WorldOf(Spot.X,Spot.Y,CqAt))S47Cryptid::Hold(TEXT("grade"),CqAt,uint8(S47Cryptid::FYield));
 }
 // Come down this step with the player farther off than it is measured from: where it stands, from now.
 if(QGrade.Up()&&!bSpotTried)bSpotAt=WorldOf(Spot.X,Spot.Y,SpotAt);
 if(QGrade.Phase()!=Was)
  UE_LOG(LogS47Grade,Display,TEXT("S47: grade phase %s -> %s, night %d %s, at %s, the player %.0f m from it%s"),FS47Grade::PhaseName(Was),FS47Grade::PhaseName(QGrade.Phase()),Night,*Clk(Clock),PlaceId,In.PlaceM,
   In.bOnFoot?TEXT(" on foot"):In.bDriving?TEXT(" at the wheel"):TEXT(""));
 US47Audio* A=IsValid(M->Audio)?M->Audio.Get():nullptr;
 // ---- 1 it comes down: the figure beside it, turned along the grade; the holes under it from now ----
 if(O.bLand)
 {
  QGrade.FigurePos=FS47Grade::FigureAt(Spot,bWhere?Player:Spot+FVector2D(200,0));
  QGrade.CraftYaw=FMath::Fmod(double(F->Seed())*.731+Night*1.37,2.*UE_DOUBLE_PI);
  // Turned along the grade at first (west), and from there it turns its head to whoever comes.
  QGrade.FigureYaw=-UE_DOUBLE_PI*.5;
  QGrade.LayHoles(Night,Spot,QGrade.CraftYaw);
  GradeHide(true);
  UE_LOG(LogS47Grade,Display,TEXT("S47: grade: it stands at %.0f %.0f (%s), the figure at %.0f %.0f, the player %.0f m off, night %d %s%s"),Spot.X,Spot.Y,PlaceId,QGrade.FigurePos.X,QGrade.FigurePos.Y,In.PlaceM,Night,*Clk(Clock),
   Prop(Body())?TEXT(""):TEXT(" (no figure model in this build: the thing alone is drawn)"));
 }
 if(O.bSaroLog)
 {
  const FString Line=FS47Grade::LogLine(PlaceId);
  if(M->UI)M->UI->Toast(Line,6.f);
  if(A)for(int32 I=0;I<3;++I)A->Beep(180.f,.35f,.05f,float(I)*.7f,TEXT("sine"));
  F->RecordEvidence(Key(TEXT("log"),Night),FString::Printf(TEXT("At %s. %s"),*Clk(Clock),*Line));
  if(PlaceI==0&&F->Places)F->Places->Hear(Tank());
  UE_LOG(LogS47Grade,Display,TEXT("S47: grade: the SARO LOG's carrier toward %s, night %d"),PlaceId,Night);
 }
 // ---- what is drawn ----
 const bool bUp=QGrade.Up();
 if(bUp&&bSpotAt)
 {
  if(FProp* P=Prop(Craft()))
  {
   PoseProp(*P,SpotAt,QGrade.CraftYaw);ShowProp(*P,true);
   // Its light: steady and soft; swelling through the warning to all it has; pulsing while the legs are held (PropLamps: up to 1.5).
   const double K=QGrade.Phase()==FS47Grade::EPhase::Warn?.65+.85*FMath::Clamp(QGrade.WarnSoFar()/FS47Grade::WarnSeconds,0.,1.)
    :QGrade.Phase()==FS47Grade::EPhase::Held?1.25+.25*FMath::Sin(M->T*9.):.65;
   PropLamps(*P,float(K));
  }
  bGradeShown=true;
 }
 if(bFigAt)
 {
  FProp* P=FindProp(Body());
  if(!P&&M->T>=GradeBodyTry){P=Prop(Body());if(!P)GradeBodyTry=M->T+5;}
  // FIGURE-LIFE-20261122 (s47.scen.Life, S47FigureLife): with the eye near, its breath, a slow sway about its feet and the faint drift of
  // its look about the player, over the grade's own turn; worked out at most 30 times a second and posed only then. 0 or far: still, as before.
  const bool bLife=P&&S47FigureLife::Live(S47FigureLife::Enabled(),true,In.FigureM);
  if(P)
  {
   // It turns its head to the player (the truck), slowly: the whole static body comes round.
   const FVector To=PlayerAt()-FigAt;
   QGrade.FigureYaw=FS47Grade::TurnToward(QGrade.FigureYaw,FMath::Atan2(To.X,To.Z),Dt);
   if(bLife)
   {
    GradeLife.Use(S47FigureLife::EKind::Quarouble,S47FigureLife::SeedFor(F->Seed(),S47FigureLife::EKind::Quarouble,0));
    if(GradeLife.Step(Dt,FigAt,QGrade.FigureYaw)){const S47FigureLife::FPose& L=GradeLife.Pose();PoseLife(*P,L.Foot,L.Yaw,L.Tilt,L.Scale);}
   }
   else{GradeLife.Reset();PoseProp(*P,FigAt,QGrade.FigureYaw);}
   ShowProp(*P,true);
   // The thing's orange light on it, from its side (lighting channel 1: the figure alone), so that it reads in the dark.
   PropBeam(*P,SpotAt+FVector(0,1.2,0),FigAt+FVector(0,FigH*.55,0),Daylight(Clock)?0.:420.,1.2);
  }
  if(FProp* G=Prop(Visor()))
  {
   if(In.bVisorLit&&bLife&&GradeLife.Ready())
   {
    // The glint on the visor where the visor is now (the head swaying with the body), swelling with its breath and wavering as the
    // helmet's curve turns under the light: a flat glint that is never quite still (posed when the life stepped).
    if(GradeLife.Stepped()>0||!bGradeVisorShown)
    {
     const S47FigureLife::FPose& L=GradeLife.Pose();
     const double Waver=1.+.14*L.Breath+.12*FMath::Sin(L.Clock*3.7+L.Yaw*5.);
     PoseLife(*G,L.On(FVector(0,FigH*.78,.17)),L.Yaw,L.Tilt,FVector(Waver));
    }
    ShowProp(*G,true);bGradeVisorShown=true;
   }
   else if(In.bVisorLit){PoseProp(*G,VisorAt,QGrade.FigureYaw);ShowProp(*G,true);bGradeVisorShown=true;}
   else if(bGradeVisorShown){ShowProp(*G,false);bGradeVisorShown=false;}
  }
 }
 if(!bUp&&bGradeShown)GradeHide(false);
 // The four holes while they lie, where nothing stands on them.
 {
  double Hx=0,Hz=0;FVector HolesAt3;
  const bool bHoles=!bUp&&GradeHoles(Hx,Hz)&&bWhere&&FVector2D::Distance(Player,FVector2D(Hx,Hz))<FS47Grade::HolesNearM&&WorldOf(Hx,Hz,HolesAt3);
  if(bHoles){if(FProp* P=Prop(Holes())){PoseProp(*P,HolesAt3,QGrade.HolesTurn());ShowProp(*P,true);bGradeHolesShown=true;}}
  else if(bGradeHolesShown){if(FProp* P=FindProp(Holes()))ShowProp(*P,false);bGradeHolesShown=false;}
  if(bHoles)
  {
   const double D=FVector2D::Distance(Player,FVector2D(Hx,Hz));
   // GROUND: found close to, on foot, by day or by the lamp.
   const bool bLit=D<=FS47Grade::HolesFindM&&SeenLit(HolesAt3+FVector(0,.15,0),FS47Grade::HolesFindM+3,60,LitGround);
   if(QGrade.FindHoles(Night,D,bLit,In.bOnFoot))
   {
    F->RecordEvidence(Key(TEXT("holes"),QGrade.HolesNight()),FS47Grade::HolesRecord(PlaceId,Clk(Clock),Daylight(Clock)));
    S47GradePlayLocal::DossierTag(F,Key(TEXT("holes"),QGrade.HolesNight()),S47Dossier::EType::Ground,QGrade.HolesNight());
    Deed(TEXT("You found four holes in the ground on the old grade."));
    UE_LOG(LogS47Grade,Display,TEXT("S47: grade: the four holes found at %.1f m (night %d, laid night %d)"),D,Night,QGrade.HolesNight());
    GradeFile(Night);M->RequestAutosave();
   }
   // GEIGER: the counter out over them (its clicks climb there: DoseAt).
   if(QGrade.ReadGeiger(Night,Dt,GeigerShown(),D))
   {
    F->RecordEvidence(Key(TEXT("geiger"),QGrade.HolesNight()),FS47Grade::GeigerRecord(Clk(Clock)));
    S47GradePlayLocal::DossierTag(F,Key(TEXT("geiger"),QGrade.HolesNight()),S47Dossier::EType::Geiger,QGrade.HolesNight());
    UE_LOG(LogS47Grade,Display,TEXT("S47: grade: the counter over the four holes (night %d)"),Night);
    GradeFile(Night);M->RequestAutosave();
   }
  }
 }
 // ---- 2 the hum: at it, and in the stake's flagging; dead stops; high through the warning and the held legs ----
 if(A)
 {
  const bool bWant=O.bHum&&In.PlaceM<FS47Grade::HumM*1.2&&bSpotAt,bHi=QGrade.Holding();
  if(bWant!=bGradeHum||(bWant&&bHi!=bGradeHumHi))
  {
   if(bWant)
   {
    FS47Sound S;S.At=SpotAt+FVector(0,1.5,0);S.Gain=bHi?.95f:.6f;S.Rate=bHi?HumHiRate:HumRate;S.Lp=bHi?1100.f:650.f;
    A->LoopSfx(HumKey,Synth(TEXT("lowtone")),S);
   }
   else A->Stop(HumKey,0.f);
   bGradeHum=bWant;bGradeHumHi=bWant&&bHi;
  }
  FVector StakeAt;
  const bool bStakeWant=O.bHum&&!bHi&&bStake&&In.StakeM<FS47Grade::StakeHumM*1.6&&WorldOf(StX,StZ,StakeAt);
  if(bStakeWant!=bGradeStakeHum)
  {
   if(bStakeWant){FS47Sound S;S.At=StakeAt+FVector(0,1.1,0);S.Gain=.42f;S.Rate=HumRate;S.Lp=520.f;A->LoopSfx(StakeKey,Synth(TEXT("lowtone")),S);}
   else A->Stop(StakeKey,0.f);
   bGradeStakeHum=bStakeWant;
  }
 }
 // The lamp and the car radio on its beat.
 if(M->Night&&M->Night->Flashlight)
 {
  const double K=O.Flicker;
  if(FMath::Abs(K-GradeFlick)>.02||(K==0&&GradeFlick>0)){M->Night->Flashlight->Flicker(K,Flick());GradeFlick=K;}
 }
 if(O.bHumEdge&&O.bHum&&In.PlaceM<FS47Grade::HumM&&M->CarRadio&&M->CarRadio->Live())M->CarRadio->Drift(QGrade.Holding()?6.:4.,.85);
 // The needle along the grade, while it hums, on foot near it or at the stake.
 if(O.bHum&&In.bOnFoot&&(In.PlaceM<FS47Grade::NeedleM||In.StakeM<FS47Grade::StakeHumM)&&F->HasKit(Magnet())&&!M->ModalOpen())
 {
  GradeNeedleIn-=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
  if(GradeNeedleIn<=0&&bSpotAt)
  {
   GradeNeedleIn=5;
   if(A)A->Beep(380.f,.09f,.05f);
   if(M->UI)M->UI->Toast(FS47Grade::NeedleToast(TEXT("toward the ")+DirectionFrom(PlayerAt(),SpotAt)),3.f);
   if(GradeNeedleNight!=Night){GradeNeedleNight=Night;F->RecordEvidence(Key(TEXT("needle"),Night),FS47Grade::NeedleRecord(PlaceId,Clk(Clock)));}
  }
 }
 // ---- 3 and 4: what was seen and done ----
 if(O.bSeenNow)
 {
  const FString K=Key(TEXT("man"),Night);
  if(!F->HasFinding(K))F->RecordEvidence(K,FS47Grade::SeenRecord(PlaceId,Clk(Clock),QGrade.Sightings()));
  S47GradePlayLocal::DossierTag(F,K,S47Dossier::EType::Shape,Night);
  Deed(TEXT("You saw something standing on the old grade."));
  UE_LOG(LogS47Grade,Display,TEXT("S47: grade: the figure seen at %.0f m (%d nights in the game)"),In.FigureM,QGrade.Sightings());
  M->RequestAutosave();
 }
 if(O.bVisor)
 {
  F->RecordEvidence(Key(TEXT("visor"),Night),FS47Grade::VisorRecord(Clk(Clock),In.bVisorSpot));
  S47GradePlayLocal::DossierTag(F,Key(TEXT("visor"),Night),S47Dossier::EType::Shape,Night);
  if(F->Attention)F->Attention->Add(1.,TEXT("grade visor lit"));
  UE_LOG(LogS47Grade,Display,TEXT("S47: grade: the visor's glint in the %s at %.0f m"),In.bVisorSpot?TEXT("spotlight"):TEXT("lamp"),In.FigureM);
  M->RequestAutosave();
 }
 if(O.Photo>0)
 {
  const FString K=Key(TEXT("photo"),Night);const FString Text=FS47Grade::PhotoRecord(Clk(Clock),O.Photo);
  if(!F->HasFinding(K))F->RecordEvidence(K,Text);else F->AppendFinding(K,TEXT(" ")+Text);
  S47GradePlayLocal::DossierTag(F,K,S47Dossier::EType::Shape,Night); // (the camera's own claim of it is strange.visor: its file too)
  UE_LOG(LogS47Grade,Display,TEXT("S47: grade: a frame of it (%s)"),O.Photo==2?TEXT("the visor lit"):O.Photo==3?TEXT("blurred, the legs held"):TEXT("plain"));
  M->RequestAutosave();
 }
 if(O.bTape)
 {
  F->RecordEvidence(Key(TEXT("tape"),Night),FS47Grade::TapeRecord(Clk(Clock),O.bTapeStake));
  S47GradePlayLocal::DossierTag(F,Key(TEXT("tape"),Night),S47Dossier::EType::Tape,Night);
  // A bearing back to the grade: the place goes on the map.
  if(PlaceI==0&&F->Places)F->Places->Hear(Tank());
  UE_LOG(LogS47Grade,Display,TEXT("S47: grade: the hum on the field recorder %s (night %d)"),O.bTapeStake?TEXT("at the stake"):TEXT("near it"),Night);
  M->RequestAutosave();
 }
 if(O.bWarn)
 {
  // The night's dangerous meeting begins here; and they know the player came.
  if(F->Director)F->Director->NoteDanger();
  if(F->Attention)F->Attention->Add(3.,TEXT("grade approach"));
  Deed(TEXT("You walked toward the thing on the old grade."));
  UE_LOG(LogS47Grade,Display,TEXT("S47: grade: the warning (%.1f s), counted as tonight's dangerous meeting (%d tonight)"),FS47Grade::WarnSeconds,F->Director?F->Director->DangerTonight():0);
 }
 if(O.bHeld)
 {
  if(IsValid(M->Player)){M->Player->MoveScale=0;bGradeHeldMove=true;}
  if(A){FS47Sound S;S.Gain=.8f;S.Rate=.7f;A->Sfx(TEXT("thudSoft"),S);}
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->FlickerOut(.6);
  UE_LOG(LogS47Grade,Display,TEXT("S47: grade: the legs will not go on (%.1f s); the head and the camera still do"),QGrade.HeldLength());
 }
 // A walker's MoveScale that something else gave back while the legs are held is taken again; held, or not at all.
 if(bGradeHeldMove&&QGrade.Phase()==FS47Grade::EPhase::Held&&IsValid(M->Player))M->Player->MoveScale=0;
 if(O.bTake||O.LostMinutes>0)
 {
  GradeRelease();GradeHide(false);
  bool bTook=false;
  if(O.bTake&&F->Taken)
  {
   // The night's dangerous meeting was counted when the warning began: this is its end, not another. While TakeNow runs HoldsTaking
   // says so, and the rhythm's Began("taken") does not count it a second time (two would spend the whole of a night's two from 22).
   const int32 DangerBefore=F->Director?F->Director->DangerTonight():0;
   bGradeTaking=true;
   bTook=F->Taken->TakeNow(ES47Taker::Grade,PlaceI==1?FString(TEXT("The flat north of the station")):FString(TEXT("The old grade past the water tank")),false);
   bGradeTaking=false;
   UE_LOG(LogS47Grade,Display,TEXT("S47: grade: the time does not come back (%s), night %d %s; dangerous meetings tonight %d -> %d"),bTook?TEXT("FS47Taken::TakeNow(Grade)"):TEXT("the taking was refused: the minutes instead"),Night,*Clk(Clock),
    DangerBefore,F->Director?F->Director->DangerTonight():0);
  }
  if(!bTook)
  {
   // Refused after all (the gate at the last moment, the director's camera, a taking already under way): the held legs and their
   // minutes, in the night's record and the report, not contact.
   if(O.bTake){QGrade.TakeRefused();O.Gone=FS47Grade::EGone::Held;}
   const int32 Minutes=O.LostMinutes>0?O.LostMinutes:FS47Grade::LostFor(F->Seed(),Night);
   GradeLostAt=Clk(Clock);GradeLostClock=Clock;
   F->SpendTime(Minutes*60.);
   F->RecordEvidence(Key(TEXT("held"),Night),FS47Grade::HeldRecord(GradeLostAt,Clk(F->Clock()),Minutes));
   if(M->UI){M->UI->Fade(true);GradeFadeLeft=1.8;}
   UE_LOG(LogS47Grade,Display,TEXT("S47: grade: gone, and %d minutes with it (%s -> %s)"),Minutes,*GradeLostAt,*Clk(F->Clock()));
  }
  M->RequestAutosave();
 }
 if(O.Gone!=FS47Grade::EGone::None)
 {
  UE_LOG(LogS47Grade,Display,TEXT("S47: grade: gone (%s), night %d %s"),FS47Grade::GoneName(O.Gone),Night,*Clk(Clock));
  if(O.Gone==FS47Grade::EGone::Lifted)F->RecordEvidence(Key(TEXT("lifted"),Night),FS47Grade::LiftedRecord(Clk(Clock)));
  if(O.Gone==FS47Grade::EGone::Left){F->RecordEvidence(Key(TEXT("left"),Night),FS47Grade::LeftRecord(Clk(Clock)));Deed(TEXT("You left the thing on the old grade standing."));}
  if(O.Gone!=FS47Grade::EGone::Held&&O.Gone!=FS47Grade::EGone::Taken)GradeRelease();
  GradeHide(false);
  M->RequestAutosave();
 }
 if(O.bFile)GradeFile(Night);
}
