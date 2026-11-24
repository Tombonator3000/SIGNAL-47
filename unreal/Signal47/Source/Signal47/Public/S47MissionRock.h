#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Mission.h"
class US47Main;

// MISSION-SAUCER-20261116 (runde 4: tredje oppdrag). «The ring at Saucer Rock», the third planned mission, on the frame in S47Mission.h
// with the mine's four steps (S47MissionMine.h): a signal, a place, a vantage point, a report. Owned, stepped and saved by FS47Missions
// ("missions" -> "rock"), sharing the Director's one event place as the other two do.
//
//  opens   the night after the Esperanza report is filed, night 9 at the earliest, from 20:00, and only with the survey magnetometer
//          owned (FS47Openings "magnetometer", the stores list / the catalog): the tool is what opens it, and what the place asks for.
//          Never while Alderete's mission is still open (its retry): one mission open at a time. A toast, Dale after it (as Alderete's).
//  signal  a slow swing on the log, toward the cairn on the rise. At the cairn the needle leans on toward Saucer Rock (in the field); a
//          player who stays at SARO gets it in the log from 02:00 that night, from 21:00 later ones (no field credit).
//  rock    Saucer Rock: the swept ring of stones nobody has crossed, and under one stone a strip of orange survey flagging, the same as
//          the stake off the track (the one before's tag at the stake, FS47Predecessor "tag_stake": the thread is the flagging, never said).
//  reading at the ring's edge with the magnetometer (Edge): the needle leaves the rock for the middle of the ring; while the player stands
//          there the night goes quiet round them (FS47Omen: the crickets stop, the lamp dips, the walkie crackles, the gear's own
//          answers), something sets the swept sand moving, and the needle goes straight down. The reading is the evidence. Once a night;
//          leaving or driving before its end gives it again.
//  report  at SARO: the report on the record and its pay once, then done.
// Pay (ECON-R3-20261117, foreløpig): the reading ReadingPay from the week's field allowance (EarnFieldFor, once), with close work
// (FS47FreeformSession::CloseWorkPay, outside the cap: it was taken while something was there); the report ReportPay outside the cap,
// once, as Alderete's. A magnetometer reading is no new kind of source: no «first of its kind».
class FS47MissionRock
{
public:
 explicit FS47MissionRock(US47Main* Main):M(Main){}
 void Begin(const S47J::FObj& Saved);
 void Stop();
 // MineLevel, MineNight: the Esperanza report (FS47MissionState::ReportLevel, ReportNight); bOtherOpen: another mission is open now.
 void Step(double Dt,int32 MineLevel,int32 MineNight,bool bOtherOpen);
 S47J::FObj Save() const{return St.Save();}
 bool HoldsSlot() const;
 void EndForRest();
 TArray<TPair<FString,bool>> Rows() const;
 // ERRAND-AGES-20261124 (S47Mission::HandOver): Dr. Ward's office takes it over (S47LoopDirection.cpp says it); false while under way; bDo false only asks.
 bool HandOver(int32 Night,bool bDo=true){return bOn&&!HoldsSlot()&&S47Mission::HandOver(St,Def(),Night,bDo);}
 bool Mark(double& OutX,double& OutZ,FString& OutText) const;
 TArray<FString> HeldPlaces(int32 Night) const;
 const FS47MissionState& State() const{return St;}
 // Open: phase set and not done (for the one-at-a-time rule).
 bool IsOpen() const{return bOn&&!St.Phase.IsEmpty()&&St.Phase!=TEXT("done");}

 static const FS47MissionDef& Def();
 static constexpr int32 FirstNight=9;
 static constexpr double OpenHour=20,LogFirstNight=26,LogLater=21,DaleAfter=9;
 static const TCHAR* Tool(){return TEXT("magnetometer");}
 // Pure: whether it opens now.
 static bool Opens(int32 Night,double NightHour,int32 MineLevel,int32 MineNight,bool bOtherOpen,bool bHasTool)
 {return bHasTool&&!bOtherOpen&&MineLevel>=1&&MineNight>0&&Night>MineNight&&Night>=FirstNight&&NightHour>=OpenHour&&NightHour<30;}
 static bool LogGate(double Clock,int32 Night,int32 OpenedNight);
 // LOOP-R6B-20261116 (sekvenstest 3): without the magnetometer it would never be seen. On the night it would open but for the tool,
 // Dale (or OPS, without the walkie) says once that there is something on the log and no line to it without the needle (saved as
 // the var "toolTold", the mission still unopened); from then NOW's NEXT row points at the magnetometer with its price (ToolNext).
 static bool ToolWord(int32 Night,double NightHour,int32 MineLevel,int32 MineNight,bool bOtherOpen,bool bHasTool,bool bTold)
 {return !bHasTool&&!bTold&&Opens(Night,NightHour,MineLevel,MineNight,bOtherOpen,true);}
 bool WantsTool() const{return bOn&&St.Phase.IsEmpty()&&St.Var(TEXT("toolTold"))>0&&!HasTool();}
 static FString ToolNext(int32 Price,const FString& Waits);
 static constexpr int32 ReadingPay=15,ReportPay=25;
 // Road-local: the ring's edge, a little off the rock (the reading is taken there).
 static FVector2D EdgeOff(){return FVector2D(9,-6);}
 static constexpr double ReadSeconds=24;
 static bool SelfTest(TArray<FString>& Lines);
private:
 US47Main* M=nullptr;
 FS47MissionState St;
 bool bOn=false,bReportArmed=false;
 int32 Beat=0;
 double DaleIn=0;
 bool HasTool() const;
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
