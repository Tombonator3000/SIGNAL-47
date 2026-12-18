// SCEN-ARROYO-20261121: scenario C in the game (S47Arroyo.h): the planned mission FS47Missions owns ("arroyo").
#include "S47Arroyo.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47EventPlaces.h"
#include "S47FarmSite.h"
#include "S47OpenLand.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47UI.h"
#include "S47Audio.h"
#include "S47Ambience.h"
#include "S47FieldRadio.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47Script.h"
#include "S47Dossier.h"
#include "S47CowTracks.h"
#include "S47PlasterCast.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Arroyo,Log,All);

namespace S47ArroyoPlayLocal
{
 const FVector2D SaroRoad(31,-281); // (FS47MissionMine's SARO anchor)
 double NightHour(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H<12?H+24:H;}
 bool IsNight(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H>=19||H<6;}
 FString ClockText(double At){const int32 S=int32(FMath::Fmod(FMath::Max(0.,At),86400.));int32 H=S/3600,Mi=(S/60)%60;if(Mi==47)Mi=48;return FString::Printf(TEXT("%02d:%02d"),H,Mi);}
}

void FS47MissionArroyo::Begin(const S47J::FObj& Saved){Tracks.Hide();St.Load(Saved,FS47Arroyo::Def());bOn=true;bReportArmed=false;bWarned=false;Beat=0;LastStage=-1;HeartIn=0;}
void FS47MissionArroyo::Stop(){bOn=false;Tracks.Hide();St.Active.Empty();St.Pending.Empty();Beat=0;}

FString FS47MissionArroyo::Place() const
{
 if(!TestPlace.IsEmpty())return TestPlace;
 // Fixed the night it opened (a save keeps it), else the seed's.
 const int32 Which=int32(St.Var(TEXT("place"),-1));
 if(Which>=0&&Which<3)return FS47Arroyo::Places[Which];
 return M&&M->Freeform?FS47Arroyo::PlaceFor(M->Freeform->Seed()):FString(FS47Arroyo::Places[0]);
}
bool FS47MissionArroyo::PlaceAt(FVector2D& Out) const
{
 const FS47EventPlace* P=M&&M->Freeform&&M->Freeform->EventPlaces?M->Freeform->EventPlaces->Find(Place()):nullptr;
 if(!P)return false;
 Out=FVector2D(P->X,P->Z);return true;
}
bool FS47MissionArroyo::RoadPos(FVector2D& Out) const
{
 if(!M||!M->Player||!M->Web)return false;double X=0,Z=0;
 if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,X,Z))return false;
 Out=FVector2D(X,Z);return true;
}
bool FS47MissionArroyo::Near(const FString& A,double R) const
{
 FVector2D P,At;if(!RoadPos(P))return false;
 if(A==TEXT("saro")){if(M->Web->Area()!=TEXT("saro"))return false;At=S47ArroyoPlayLocal::SaroRoad;}
 else if(!PlaceAt(At))return false;
 return FVector2D::Distance(P,At)<=R;
}
bool FS47MissionArroyo::InSaroRoom() const
{
 return M&&M->Web&&M->Player&&M->Web->Area()==TEXT("saro")&&M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos)&&!M->Player->OnRoof(); // (LADDERS-20261126: not on its roof)
}
bool FS47MissionArroyo::OurMarks() const
{
 return M&&M->Freeform&&M->Freeform->FarmSite&&M->Freeform->FarmSite->Armed()&&M->Freeform->FarmSite->PlaceId()==Place()&&int32(St.Var(TEXT("armedNight")))>0;
}

void FS47MissionArroyo::Step(double Dt,bool bAfterMine)
{
 if(!bOn||!M||!M->Freeform||!M->Freeform->Active()||!FMath::IsFinite(Dt)||Dt<0)return;
 if(!FS47Arroyo::Enabled()){Tracks.Hide();return;} // An open mission stops where it is while disabled.
 const double Clock=M->Freeform->Clock();const double Hour=S47ArroyoPlayLocal::NightHour(Clock);
 FS47MissionFacts F;F.Clock=Clock;F.Night=FS47FreeformSession::NightOf(Clock);F.bNight=S47ArroyoPlayLocal::IsNight(Clock);
 F.bDriving=M->World&&M->World->bDriving;
 F.bOpen=!M->Freeform->InTutorial()&&FS47Arroyo::Opens(M->Freeform->Seed(),F.Night,Hour,ForcedNight)&&(ForcedNight>0||M->Freeform->EventPlaces);
 F.Near=[this](const FString& A,double R){return Near(A,R);};
 const FString PhaseWas=St.Phase;
 FString Sc;const ES47MissionStep R=S47Mission::Step(FS47Arroyo::Def(),St,F,Dt,Sc);
 if(PhaseWas.IsEmpty()&&!St.Phase.IsEmpty())
 {
  const FString Where=TestPlace.IsEmpty()?FS47Arroyo::PlaceFor(M->Freeform->Seed()):TestPlace;
  for(int32 I=0;I<3;++I)if(Where==FS47Arroyo::Places[I])St.Vars.Add(TEXT("place"),I);
  St.Vars.Add(TEXT("openNight"),F.Night);
  const FString Title=M->Freeform->EventPlaces?M->Freeform->EventPlaces->TitleOf(Place()):FString(TEXT("the wash"));
  UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: phase bearing: opens night %d at %s, toward %s%s"),F.Night,*S47ArroyoPlayLocal::ClockText(Clock),*Place(),ForcedNight>0?TEXT(" (a test's night)"):TEXT(""));
  const FString Words=FS47Arroyo::Say::Opens(Title,bAfterMine);
  Toast(Words,8);Record(TEXT("arroyo-bearing"),Words);
  if(M->FieldRadio&&M->FieldRadio->HearsDale())M->FieldRadio->Message(FString(TEXT("DALE: "))+FS47Arroyo::Say::Dale(Title));
  // its sound on the receiver is the night's lean (S47AlienKinds::NightLean): on the low one's nights the double pulse and the rasp
  if(M->Audio)for(int32 I=0;I<2;++I){M->Audio->Beep(180.f,.09f,.05f,.3f+I*1.1f);M->Audio->Beep(150.f,.09f,.04f,.55f+I*1.1f);}
 }
 if(R==ES47MissionStep::Started){Beat=0;UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: phase signs: the signs scene starts at %s"),*S47ArroyoPlayLocal::ClockText(Clock));}
 if(R==ES47MissionStep::Ended||R==ES47MissionStep::Interrupted){UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: the signs scene %s (beat %d)"),R==ES47MissionStep::Ended?TEXT("ends"):TEXT("interrupted"),Beat);Beat=0;}
 if(St.Active==TEXT("signs"))Signs();
 if(St.Phase==TEXT("watch"))Visit(F.Night,Hour,Dt);
 After(F.Night);
 Report();
 if(St.Phase!=PhaseWas){UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: phase %s -> %s"),*FS47Arroyo::PhaseName(PhaseWas),*FS47Arroyo::PhaseName(St.Phase));M->RequestAutosave();}
}

void FS47MissionArroyo::Heart(double Gain) const
{
 // From the mine up the hill (or from the place, at the mine itself): two soft knocks low and muffled, like a heart.
 if(!M||!IsValid(M->Audio)||!M->Player)return;
 FVector2D Mine(-560,1340);FVector2D At;if(PlaceAt(At)&&Place()==TEXT("mine"))Mine=At+FVector2D(0,-25);
 const FString Leg=M->Web?M->Web->Area():FString(TEXT("road"));
 FVector From=S47OpenLand::FromRoad(Leg,Mine.X,Mine.Y);From.Y=M->Player->FloorY+2;
 // never further than it can be heard, from its own side
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 FVector Dir=From-Feet;Dir.Y=0;if(Dir.Size()>60)From=Feet+Dir.GetSafeNormal()*60+FVector(0,2,0);
 FS47Sound O;O.Gain=float(Gain);O.Rate=.55f;O.Lp=420.f;O.At=From;
 const FString Thud=M->Audio->Or(TEXT("thudSoft"),TEXT("metalTap"));
 M->Audio->Sfx(Thud,O);O.When=.26f;O.Gain*=.7f;O.Rate=.5f;M->Audio->Sfx(Thud,O);
}

void FS47MissionArroyo::Signs()
{
 // The forewarning at the place, plainly, one thing at a time (theatrical: each one a sound and a line).
 const double T=St.ActiveAge;const int32 Night=FS47FreeformSession::NightOf(M->Freeform->Clock());
 const FVector Feet=M->Player?FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z):FVector::ZeroVector;
 FVector2D At;const bool bAt=PlaceAt(At);
 const FVector Up=bAt&&M->Web?S47OpenLand::FromRoad(M->Web->Area(),At.X,At.Y-90):Feet;
 if(Beat<1&&T>=.5)
 {
  Beat=1;if(M->Audio&&M->Audio->Night)M->Audio->Night->CoyotesFrom(Feet,Up);
  Toast(TEXT("Coyotes, up the wash. A lot of them, close."),5);
 }
 if(Beat<2&&T>=5)
 {
  Beat=2;Toast(TEXT("They stop. All at once, in the middle of a howl."),5);
  const FString K=FString::Printf(TEXT("arroyo_coyotes_d%d"),Night);
  Record(K,FString::Printf(TEXT("%s. Coyotes up the wash, close, and then nothing, all at once, in the middle of it."),*S47Script::PlayerClock(M->Freeform->Clock())));
  Tag(K,int32(S47Dossier::EType::Animals));
 }
 if(Beat<3&&T>=8.5)
 {
  Beat=3;Toast(TEXT("On the bank, a dead calf. No flies on it. Not one."),6);
  Record(FString::Printf(TEXT("arroyo_calf_d%d"),Night),FString::Printf(TEXT("%s. A dead calf on the bank of the wash. No flies on it, and no smell yet."),*S47Script::PlayerClock(M->Freeform->Clock())));
 }
 if(Beat<4&&T>=12)
 {
  Beat=4;Toast(TEXT("The magnetometer's needle will not settle. The counter ticks at background. Nothing more, right over the wash."),7);
  if(M->Audio)for(int32 I=0;I<4;++I)M->Audio->Beep(3200.f,.004f,.05f,.2f+I*.9f);
  const FString K=FString::Printf(TEXT("arroyo_counter_d%d"),Night);
  Record(K,FString::Printf(TEXT("%s. The counter at background over the wash, nothing more, where everything else I carry says something is wrong. The needle would not settle."),*S47Script::PlayerClock(M->Freeform->Clock())));
  Tag(K,int32(S47Dossier::EType::Geiger));
 }
 if(Beat<5&&T>=15)
 {
  Beat=5;Heart(.5);
  Toast(TEXT("From the mine up the hill, knocking. Two and two, like a heart. The walkie's hiss goes to the same beat, and a rasp under it, like breathing."),8);
  if(M->Audio)M->Audio->Sfx(M->Audio->Or(TEXT("radio_crackle_short"),TEXT("alienRadio")),FS47Sound{.Gain=.3f,.At=Feet+FVector(0,1,0)});
  const FString K=FString::Printf(TEXT("arroyo_beat_d%d"),Night);
  Record(K,FString::Printf(TEXT("%s. Knocking from the mine, two and two like a heart. The walkie took the same beat, a double pulse, and a rasp under it."),*S47Script::PlayerClock(M->Freeform->Clock())));
  Tag(K,int32(S47Dossier::EType::Tape));
  UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: the signs: coyotes, the calf, the counter at background, the heart from the mine"));
 }
}

void FS47MissionArroyo::Visit(int32 Night,double Hour,double Dt)
{
 FS47FarmSite* Site=M->Freeform->FarmSite.Get();if(!Site)return;
 const bool bLow=FS47Arroyo::LowNight(M->Freeform->Seed(),Night,ForcedNight);
 // The visit under way: its warning, plainly, once; and the heart from the mine while it is out.
 if(OurMarks()&&Site->PlanBegun())
 {
  const int32 Stage=Site->VisitStage();
  if(Stage!=LastStage){UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: phase visit stage %d (body %s, %.0f m)"),Stage,Site->BodyOut()?TEXT("out"):TEXT("not out"),Site->VisitBodyDistance());LastStage=Stage;}
  if(Stage==1&&!bWarned){bWarned=true;Toast(TEXT("The wash has gone quiet. Something is moving down at the bottom of it, low."),5);Heart(.6);HeartIn=1.4;}
  if(Stage>=1&&Stage<=3){HeartIn-=Dt;if(HeartIn<=0){Heart(Site->BodyOut()&&Site->VisitBodyDistance()<20?.7:.4);HeartIn=Site->BodyOut()&&Site->VisitBodyDistance()<15?.8:1.4;}}
 }
 if(Site->PlanEnded()==4&&OurMarks()&&int32(St.Var(TEXT("shyNight")))!=Night)
 {
  // it never showed (driven off, or under a roof in its warning): nothing met; another of its nights may bring it
  St.Vars.Add(TEXT("shyNight"),Night);
  UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: the visit ended before it showed (night %d); the watch stays"),Night);
 }
 if(Site->PlanEnded()>0&&Site->PlanEnded()<4&&OurMarks())
 {
  const int32 Out=Site->PlanEnded();
  St.Vars.Add(TEXT("outcome"),Out);St.Vars.Add(TEXT("metNight"),St.Var(TEXT("armedNight"),Night));
  const FVector At=Out==2?Site->Centre():Site->BodyFeetNow();
  St.Vars.Add(TEXT("printX"),At.X);St.Vars.Add(TEXT("printZ"),At.Z);
  const FVector Away=At-Site->Centre();
  St.Vars.Add(TEXT("printYaw"),FMath::Atan2(-Away.X,-Away.Z));
  const bool bBroke=Site->PlanRuleBroke();
  if(bBroke)St.Vars.Add(TEXT("broke"),1);
  UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: phase after: the visit ended %s (night %d)"),Out==2?TEXT("with the player taken away"):Out==3?TEXT("below a player up high"):TEXT("with it gone"),Night);
  // the habit, once it was learned here: standing still did not help, or up high did
  if((Out==3||bBroke)&&!M->Freeform->HasFinding(TEXT("arroyo-habit")))
  {
   if(M->UI)M->UI->Thought(FS47Arroyo::Say::Habit(),6.f);
   Record(TEXT("arroyo-habit"),FString::Printf(TEXT("%s. %s"),*S47Script::PlayerClock(M->Freeform->Clock()),*FS47Arroyo::Say::Habit()));
   Tag(TEXT("arroyo-habit"),int32(S47Dossier::EType::Lamp));
  }
  St.Phase=TEXT("report");bWarned=false;LastStage=-1;
  return;
 }
 // The week has run out with only the signs: the report, provisional.
 if(Night>FS47Arroyo::LastNight&&ForcedNight<=0&&!(Site->VisitWantsGround()&&OurMarks()))
 {
  St.Vars.Add(TEXT("outcome"),0);St.Phase=TEXT("report");
  UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: week two is over and it never came; the report waits as provisional"));
  return;
 }
 FS47FarmSite::FPlan Plan;Plan.Who=1;Plan.bBreaksRule=Plan.bStages=Plan.bHighSafe=true;
 // Continue restores waiting marks. Reattach their plan without moving the marks or rearming a finished visit.
 if(int32(St.Var(TEXT("armedNight")))==Night)
 {
  if(OurMarks()&&!Site->HasPlan()&&Site->PlanEnded()==0&&Site->WillStandAt(M->Freeform->Clock()))
   Site->Plan(Plan);
  return;
 }
 // New marks and a planned visit, from 23:00 on its night and on foot near the place.
 if(!bLow||!FS47Arroyo::VisitHourOpen(Hour))return;
 if((M->World&&M->World->bDriving)||!Near(TEXT("place"),FS47Arroyo::ArmWithinM))return;
 if(Site->VisitWantsGround()||Site->FieldVisit())return; // something else is out there now: it waits its turn
 const FS47EventPlace* P=M->Freeform->EventPlaces?M->Freeform->EventPlaces->Find(Place()):nullptr;
 const FVector Point=P&&M->Freeform->Director?M->Freeform->Director->LightPlacePoint(Place()):FVector::ZeroVector;
 if(!P||Point.IsZero())return;
 if(Site->Armed()&&Site->PlaceId()!=Place())UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: the marks at %s give way to the arroyo's"),*Site->PlaceId());
 Site->Arm(M->Freeform->Clock(),P->Id,P->Title,FS47EventPlaces::AreaOf(*P),Point);
 if(!Site->Plan(Plan))return;
 if(bTestForceVisit)Site->TestReadyVisit(); // a test's: past the near-contact refusals (FS47Rhythm), as F10's
 St.Vars.Add(TEXT("armedNight"),Night);bWarned=false;LastStage=-1;
 UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: phase wait: marks at %s, the low one may come (night %d, %s)"),*Place(),Night,*S47ArroyoPlayLocal::ClockText(M->Freeform->Clock()));
 M->RequestAutosave();
}

void FS47MissionArroyo::After(int32 Night)
{
 // Draw the trail at the persisted encounter point and keep it visible after it is recorded.
 if(St.Var(TEXT("outcome"))<=0||!St.Vars.Contains(TEXT("printX"))||!M->Player||!M->Web||!M->Web->IsLoaded())
 {Tracks.Hide();return;}
 const FS47EventPlace* P=M->Freeform->EventPlaces?M->Freeform->EventPlaces->Find(Place()):nullptr;
 const FVector2D Local(St.Var(TEXT("printX")),St.Var(TEXT("printZ")));
 const FString Area=M->Web->Area();
 const FString Leg=P?FS47EventPlaces::AreaOf(*P):FString();
 FVector2D At,PlayerRoad;
 if((Area!=Leg&&!(Area==TEXT("diner")&&Leg==TEXT("road")))||
    !S47OpenLand::RoadOf(Leg,Local.X,Local.Y,At.X,At.Y)||!RoadPos(PlayerRoad))
 {Tracks.Hide();return;}
 const double Dist=FVector2D::Distance(At,PlayerRoad);
 if(Dist>50.){Tracks.Hide();return;}
 auto Floor=[this](double X,double Z)
 {
  const auto& Walker=*M->Player;
  if(Walker.LandFloor)
  {
   const double Y=Walker.LandFloor(X,Z);
   if(FMath::IsFinite(Y))return Y;
  }
  return Walker.Floor?Walker.Floor(X,Z):Walker.FloorY;
 };
 FVector Centre(Local.X,Floor(Local.X,Local.Y),Local.Y);
 if(!FMath::IsFinite(Centre.Y))Centre.Y=M->Player->FloorY;
 const FString Key=FString::Printf(TEXT("arroyo/%s/%.3f/%.3f"),*Area,Local.X,Local.Y);
 Tracks.Show(M->Web.Get(),Key,Centre,St.Var(TEXT("printYaw")),0,Floor,true);
 if(St.Has(TEXT("prints"))||Dist>FS47Arroyo::PrintsM||(M->World&&M->World->bDriving))return;
 const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0;
 if(!bLamp&&S47ArroyoPlayLocal::IsNight(M->Freeform->Clock()))return;
 St.Vars.Add(TEXT("prints"),1);
 const FString K=FString::Printf(TEXT("arroyo_prints_d%d"),int32(St.Var(TEXT("metNight"),Night)));
 Toast(TEXT("Prints in fours, wide apart, up out of the wash. Whatever made them was running."),6);
 Record(K,FString::Printf(TEXT("%s. Prints in fours up the bank of the wash, wide apart, the way a thing runs. Not a dog's. Not a cat's."),*S47Script::PlayerClock(M->Freeform->Clock())));
 Tag(K,int32(S47Dossier::EType::Ground));
 UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: the prints found"));
 M->RequestAutosave();
}

void FS47MissionArroyo::CastGround(TArray<S47Cast::FGround>& Out) const
{
 // COW-TRACKS-20261122: the trail's clearest print (S47HoofPrints::ClawTrail's first), where After lays it; only while it is drawn
 // (asked every frame the plaster is in stock: the keys and the first print made once, nothing made unless the player is at it)
 static const FString KOutcome(TEXT("outcome")),KX(TEXT("printX")),KZ(TEXT("printZ")),KYaw(TEXT("printYaw"));
 static const FVector2D First0=S47HoofPrints::ClawTrail()[0].At;
 if(Tracks.Shown()<=0||!S47CowTracks::Enabled()||!M||!M->Player||!M->Freeform||St.Var(KOutcome)<=0||!St.Vars.Contains(KX))return;
 const FVector2D Local(St.Var(KX),St.Var(KZ));
 const FVector2D First=S47CowTracks::Turned(St.Var(KYaw),First0);
 const FVector2D At2=Local+First;
 if(FVector2D::Distance(At2,FVector2D(M->Player->Pos.X,M->Player->Pos.Z))>S47CowTracks::OfferM)return;
 double Y=M->Player->FloorY;
 if(M->Player->LandFloor){const double L=M->Player->LandFloor(At2.X,At2.Y);if(FMath::IsFinite(L))Y=L;}
 else if(M->Player->Floor){const double L=M->Player->Floor(At2.X,At2.Y);if(FMath::IsFinite(L))Y=L;}
 const int32 Met=int32(St.Var(TEXT("metNight"),St.Var(TEXT("armedNight"))));
 const FS47EventPlace* P=M->Freeform->EventPlaces?M->Freeform->EventPlaces->Find(Place()):nullptr;
 S47Cast::FGround G;
 G.Ref=FString::Printf(TEXT("arroyo_claws_d%d"),Met);G.Kind=TEXT("arroyo");G.Place=P?P->Title:Place();
 G.TagKey=FString::Printf(TEXT("arroyo_prints_d%d"),Met);G.Who=S47Dossier::EKind::Low; // (Tag: the find of these prints is the low one's)
 G.Shape=S47Cast::EShape::Claw;G.At=FVector(At2.X,Y,At2.Y);G.Night=FMath::Max(1,Met);G.Until=-1;G.bHard=false;
 Out.Add(G);
}

void FS47MissionArroyo::Report()
{
 if(!InSaroRoom()){bReportArmed=true;return;} // as the other missions: coming back in files it, being loaded in does not
 if(!bReportArmed||St.Phase!=TEXT("report"))return;
 const double Now=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 const int32 Out=int32(St.Var(TEXT("outcome")));
 const FString Title=M->Freeform->EventPlaces?M->Freeform->EventPlaces->TitleOf(Place()):FString(TEXT("the wash"));
 const bool bSigns=St.Has(TEXT("signs"));
 Record(TEXT("arroyo-report"),FS47Arroyo::Say::Report(Night,Title,Out,bSigns,St.Var(TEXT("broke"))>0,St.Has(TEXT("prints"))));
 M->Freeform->MissionFiled(TEXT("The arroyo report"));
 St.ReportLevel=Out>0?2:1;St.ReportNight=Night;St.Phase=TEXT("done");
 FString Pay;
 if(Out>0&&St.Credit(TEXT("mission.arroyo.report")))
 {
  FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
  const int32 Paid=M->Freeform->EarnFieldFor(FS47Arroyo::ReportPay,TEXT("field report"),TEXT("mission.arroyo"),TEXT("report"),&Why);
  Pay=TEXT(" ")+FS47FreeformSession::FieldPayLine(Paid,Why);
 }
 Toast(FString(Out>0?TEXT("Field report filed: the arroyo."):TEXT("Field report filed as provisional: the arroyo. No field credit."))+Pay,7);
 UE_LOG(LogS47Arroyo,Display,TEXT("S47 arroyo: phase report: filed night %d, outcome %d"),Night,Out);
 M->RequestAutosave();
}

void FS47MissionArroyo::EndForRest()
{
 if(St.Active.IsEmpty()||!M||!M->Freeform)return;
 S47Mission::End(FS47Arroyo::Def(),St,false,FS47FreeformSession::NightOf(M->Freeform->Clock()));Beat=0;
}
TArray<TPair<FString,bool>> FS47MissionArroyo::Rows() const
{
 TArray<TPair<FString,bool>> Out;
 if(!bOn||St.Phase.IsEmpty()||St.Phase==TEXT("done")||!M||!M->Freeform)return Out;
 const FString T=M->Freeform->EventPlaces?M->Freeform->EventPlaces->TitleOf(Place()):FString(TEXT("the wash"));
 const FString Up=T.Left(1).ToUpper()+T.Mid(1);
 if(St.Phase==TEXT("signal"))Out.Add({FString::Printf(TEXT("%s: the log's fix points down into it. Go and look, on foot"),*Up),false});
 else if(St.Phase==TEXT("watch"))Out.Add({FString::Printf(TEXT("%s: after eleven, watch the bottom of it. Know your way up out of it"),*Up),false});
 else if(St.Phase==TEXT("report"))Out.Add({TEXT("SARO: hand in the arroyo field report"),false});
 return Out;
}
bool FS47MissionArroyo::Mark(double& X,double& Z,FString& Text) const
{
 if(!bOn||St.Phase.IsEmpty())return false;
 const FS47MissionPhase* P=FS47Arroyo::Def().Phase(St.Phase);if(!P||P->Mark.IsEmpty())return false;
 FVector2D At;
 if(P->Mark==TEXT("saro"))At=S47ArroyoPlayLocal::SaroRoad;else if(!PlaceAt(At))return false;
 X=At.X;Z=At.Y;Text=P->MarkText;return true;
}
TArray<FString> FS47MissionArroyo::HeldPlaces(int32 Night) const
{
 // While it sends the player there (and the night it came), no random event is drawn at its place.
 TArray<FString> Out;
 if(!bOn)return Out;
 if(St.Phase==TEXT("signal")||St.Phase==TEXT("watch")||int32(St.Var(TEXT("metNight")))==Night)Out.Add(Place());
 return Out;
}
void FS47MissionArroyo::Toast(const FString& Text,double Secs) const{if(M&&M->UI)M->UI->Toast(Text,float(Secs));}
void FS47MissionArroyo::Record(const FString& Key,const FString& Text) const{if(M&&M->Freeform&&!M->Freeform->HasFinding(Key))M->Freeform->RecordEvidence(Key,Text);}
void FS47MissionArroyo::Tag(const FString& Key,int32 Type) const{if(M&&M->Freeform)M->Freeform->TagEvidence(Key,S47Dossier::EKind::Low,S47Dossier::EType(Type));}
