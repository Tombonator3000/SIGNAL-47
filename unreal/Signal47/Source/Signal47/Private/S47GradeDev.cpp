#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47Freeform.h"
#include "S47Grade.h"
#include "S47Happenings.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Walker.h"

// F10 "Scenarios after night 30 (J to N)", scenario J (SCEN-GRADE-20261122, S47Grade.h): each line forces its night (31 if the game is
// before it), its hour and its place, and stands the player where the scenario is met: at the survey stake (the hum in its flagging, the
// thing coming down unseen out on the grade), 60 m off it looking at it, at the SARO yard for the flat north, the next morning at the
// four holes; and a line to stop and clear it, and one that says where it is. The night is forced, not kept to it: the rest of the
// night goes on (the game test keeps it alone). Nothing here is saved in a developer run.
void FS47DevFreeform::AddGrade(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Scenarios after night 30 (J to N)");
 const auto Haps=[this]()->FS47Happenings*{auto* F=Session();if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return nullptr;}return F->Happenings.Get();};
 // Night 31 or the game's own night when it is 31 to 40 (false: past 40, nothing can be forced).
 const auto NightFor=[this](int32& Out)->bool{auto* F=Session();if(!F)return false;Out=FMath::Max(F->Day(),FS47Grade::FirstNight);if(Out>FS47Grade::LastNight){Tell(false,TEXT("the game is past night 40: scenario J is over for it"));return false;}return true;};
 const auto Road=[](double X,double Z){const FVector R=S47Legs::ORIGINS(TEXT("road"));return FVector2D(R.X+X,R.Z+Z);};
 // On the land at road-local (X, Z) at the night's Hour (a clock window), looking at road-local (LX, LZ); then Then.
 const auto Stand=[this,Road](int32 Day,double From,double To,double X,double Z,double LX,double LZ,TFunction<void()> Then)
 {
  FStage Stage;Stage.Day=Day;Stage.From=From;Stage.To=To;Stage.Area=TEXT("road");
  const FVector2D At=Road(X,Z),Look=Road(LX,LZ);
  Stage.Where=[At]{return At;};
  Go(Stage,[this,Look,Then]{if(M&&M->Player)AimAt(FVector(Look.X,M->Player->FloorY+1.,Look.Y));if(Then)Then();});
 };
 E.AddFreeform(G,TEXT("J, the old grade: go now, at the survey stake (night 31, 23:00)"),TEXT("it comes down unseen west of the tank; the hum is in the stake's flagging (record it); nearer than 25 m on foot the legs are held"),[this,Haps,NightFor,Stand]
 {
  FS47Happenings* H=Haps();int32 Night=0;if(!H||!NightFor(Night))return;
  H->DevGrade(FString(FS47Grade::Places[0]),false);
  double Sx=0,Sz=0,Tx=0,Tz=0;
  if(!H->GradeStake(Tx,Tz)||!H->GradeSpot(Sx,Sz)){Tell(false,TEXT("the stake or the grade is not on this land"));return;}
  const FVector2D Away=FVector2D(Tx-Sx,Tz-Sz).GetSafeNormal();
  Stand(Night,23,2.5,Tx+Away.X*3,Tz+Away.Y*3,Tx+Away.X*60,Tz+Away.Y*60,[this]{Tell(true,TEXT("At the stake, looking away. It comes down behind you, out on the grade: turn round, listen, record. Then walk out to its light."),8);});
 });
 E.AddFreeform(G,TEXT("J, the old grade: 60 m from it, looking at it"),TEXT("night 31, 23:00; the lamp on its visor from 40 m throws the glint back; the camera takes it; walk on past 25 m"),[this,Haps,NightFor,Stand]
 {
  FS47Happenings* H=Haps();int32 Night=0;if(!H||!NightFor(Night))return;
  H->DevGrade(FString(FS47Grade::Places[0]),false);
  double Sx=0,Sz=0,Tx=0,Tz=0;
  if(!H->GradeStake(Tx,Tz)||!H->GradeSpot(Sx,Sz)){Tell(false,TEXT("the stake or the grade is not on this land"));return;}
  const FVector2D Toward=FVector2D(Tx-Sx,Tz-Sz).GetSafeNormal();
  Stand(Night,23,2.5,Sx+Toward.X*60,Sz+Toward.Y*60,Sx,Sz,[this]{Tell(true,TEXT("60 m from where it stands. If it is not there yet, look away for a moment: it comes down unseen."),7);});
 });
 E.AddFreeform(G,TEXT("J, the flat north of SARO: go now, from the yard"),TEXT("night 31, 23:00; it comes down on the flat north of the station, its light seen from the yard; the SARO LOG has it from the building"),[this,Haps,NightFor]
 {
  FS47Happenings* H=Haps();int32 Night=0;if(!H||!NightFor(Night))return;
  H->DevGrade(FString(FS47Grade::Places[1]),false);
  FStage Stage;Stage.Day=Night;Stage.From=23;Stage.To=2.5;Stage.Area=TEXT("saro");Stage.Where=[]{return FVector2D(7,19);};Stage.Yaw=0;
  Go(Stage,[this]{Tell(true,TEXT("The SARO yard. Look north, out past the array: a soft orange-red light low on the flat."),7);});
 });
 E.AddFreeform(G,TEXT("J: the next morning at the four holes"),TEXT("09:00, 3 m from them, on foot; by daylight they are found (GROUND); the counter over them climbs (GEIGER)"),[this,Haps,Stand]
 {
  FS47Happenings* H=Haps();if(!H)return;
  double Hx=0,Hz=0;
  if(!H->GradeHoles(Hx,Hz)){Tell(false,TEXT("no holes lie on the land yet: let it come down first (and go)"));return;}
  Stand(0,9,15,Hx+3,Hz,Hx,Hz,[this]{Tell(true,TEXT("The four holes, by daylight. Walk up to them; hold the counter over them."),7);});
 });
 E.AddFreeform(G,TEXT("J: stop and clear"),TEXT("it is gone at once, the legs given back, the hum stopped; the scenario's state cleared"),[this,Haps]
 {
  if(FS47Happenings* H=Haps()){H->DevGradeStop();Tell(true,TEXT("Scenario J stopped and cleared."),5);}
 });
 E.AddFreeform(G,TEXT("J: where it is now"),TEXT("its phase, its place, its file, the holes"),[this,Haps]
 {
  FS47Happenings* H=Haps();if(!H)return;
  const FS47Grade& Q=H->Grade();double X=0,Z=0;const bool bAt=H->GradeSpot(X,Z);
  Tell(true,FString::Printf(TEXT("J: %s at %s (%.0f %.0f%s); seen %d nights; its file %d kinds from %d nights (%s); holes from night %d%s"),FS47Grade::PhaseName(Q.Phase()),*H->GradePlace(),X,Z,bAt?TEXT(""):TEXT(", not on this land"),
   Q.Sightings(),Q.Kinds(),Q.Nights(),Q.Stage()>=2?TEXT("MARKS"):Q.Stage()==1?TEXT("OUTLINE"):TEXT("none"),Q.HolesNight(),FS47Grade::Enabled()?TEXT(""):TEXT("; s47.scen.Grade is 0")),9);
 });
}
