#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Mission.h"
class US47Main;

// MISSION-ESPERANZA-20261116 (→ M1, M3, M7; critic, round 2: «ett oppdrag til»). «The cold air at the Esperanza mine», the second planned
// mission, on the frame in S47Mission.h with Alderete's four steps (S47MissionAlderete.h): a signal, a place, a vantage point, a report.
// Owned, stepped and saved by FS47Missions ("missions" -> "mine"), sharing the Director's one event place as Alderete's scenes do.
//
//  opens   the night after Alderete's report is filed (provisional or complete), night 3 to 5 by the seed at the earliest (OpenNight),
//          from 20:00: a toast, and Dale on the walkie when he is heard.
//  signal  ticks in threes on the log, toward the line shack. At the shack a fix points on to the mine (in the field); a player who stays
//          at SARO gets it in the log from 02:00 that night, from 21:00 on later ones.
//  mine    the Esperanza mine's adit: the cold air, and the boards stacked neat (as Reyes's last survey tag has it). The same place April's
//          file's last line points at (FS47SaroKnows::BearingPlace): the thread is the place, never said.
//  watch   from a little way off the adit, out of its draught (Vantage): a hum, three breaths of cold air, a light deep inside in threes.
//          Once a night; leaving or driving before its end gives it again. Unease only, nothing comes out.
//  report  at SARO: the report on the record and its pay once (EarnFieldFor, the week's cap), then done.
// No new models: the mine and the shack are FS47Places' own; the sounds are the game's; the light is words and a sound.
class FS47MissionMine
{
public:
 explicit FS47MissionMine(US47Main* Main):M(Main){}
 void Begin(const S47J::FObj& Saved);
 void Stop();
 // AldLevel, AldNight: Alderete's report (FS47MissionState::ReportLevel, ReportNight).
 void Step(double Dt,int32 AldLevel,int32 AldNight);
 S47J::FObj Save() const{return St.Save();}
 bool HoldsSlot() const;
 void EndForRest();
 TArray<TPair<FString,bool>> Rows() const;
 // ERRAND-AGES-20261124 (S47Mission::HandOver): Dr. Ward's office takes it over (S47LoopDirection.cpp says it); false while under way; bDo false only asks.
 bool HandOver(int32 Night,bool bDo=true){return bOn&&!HoldsSlot()&&S47Mission::HandOver(St,Def(),Night,bDo);}
 bool Mark(double& OutX,double& OutZ,FString& OutText) const;
 TArray<FString> HeldPlaces(int32 Night) const;
 const FS47MissionState& State() const{return St;}
 bool LandingOwnsOpening(int32 Night) const;
 static bool IsLineShackRow(const FString& Row);

 static const FS47MissionDef& Def();
 // Pure: the first night it may open for this seed (3, 4 or 5), and whether it opens now.
 static int32 OpenNight(int32 Seed){return 3+((Seed%3)+3)%3;}
 static bool Opens(int32 Seed,int32 Night,double NightHour,int32 AldLevel,int32 AldNight)
 {return AldLevel>=1&&AldNight>0&&Night>AldNight&&Night>=OpenNight(Seed)&&NightHour>=OpenHour&&NightHour<30;}
 static constexpr double OpenHour=20,LogFirstNight=26,LogLater=21;
 // LOOP-R3C-20261116: the log's fix at SARO (Step's gate): from 02:00 the night it opened (OpenNight: the mission's "openNight"), 21:00 later.
 static bool LogGate(double Clock,int32 Night,int32 OpenedNight);
 static constexpr int32 ReportPay=12;
 // Road-local anchors: the shack and the mine where FS47Places has them, the vantage a little off the mine's adit.
 static FVector2D VantageOff(){return FVector2D(14,-8);}
 static bool SelfTest(TArray<FString>& Lines);
private:
 US47Main* M=nullptr;
 FS47MissionState St;
 bool bOn=false,bReportArmed=false;
 int32 Beat=0;
 double RetryOpeningIn=0;
 void TryOpeningCall(double Dt,const FS47MissionFacts& Facts);
 bool AnchorAt(const FString& Anchor,FVector2D& Out) const;
 bool RoadPos(FVector2D& Out) const;
 bool Near(const FString& Anchor,double Radius) const;
 bool InSaroRoom() const;
 void Begun(const FString& Scene);
 void Ended(const FString& Scene,bool bWhole);
 void Scene();
 void Report();
 void Toast(const FString& Text,double Secs=6) const;
 void Record(const FString& Key,const FString& Text) const;
};
