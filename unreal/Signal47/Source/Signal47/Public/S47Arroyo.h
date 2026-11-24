#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47HoofPrints.h"
#include "S47Mission.h"
class US47Main;
namespace S47Cast{struct FGround;}

// SCEN-ARROYO-20261121 (ALIEN_SCENARIOS_20261121, scenario C «Arroyoen under gruva»; DECISIONS, Tom 21 November: one scenario for each
// of them; C, F and G are planned missions; the creatures' order shuffled by the seed within each week's danger level). The low one
// (the Pale One's body folded to all fours, the site visit's kind 1) in the arroyo below the Esperanza mine, week two. A planned
// mission on the frame in S47Mission.h, owned, stepped and saved by FS47Missions ("missions" -> "arroyo") beside Esperanza and Saucer
// Rock. What the player sees:
//   1 bearing    on one of the week's low nights (S47AlienKinds::WeekKind: the seed decides which three or four nights of 8 to 14 are
//                the low one's), from 20:00: SARO LOG, a fix on a double pulse and a rasping breath toward the place (the seed's:
//                the arroyo below the mine most games, else the wash under the west mesa, or the mine itself), marked on the map, and
//                Dale on the walkie when he is heard. After the Esperanza report the words tie it to the mine the player knows.
//   2 signs      at the place on foot, any hour of the night (not dangerous): coyotes howl up the wash, and stop all at once; a dead
//                calf on the bank with no flies on it; the magnetometer's needle will not settle while the counter shows background
//                and nothing more (that is the trace); from the mine up the hill, knocking two and two like a heart, and the walkie
//                hiss goes to a double pulse and a rasp. Dossier (Low): ANIMALS, GEIGER, TAPE.
//   3 the visit  from 23:00 (week two's full hour out in the county: FS47FarmSite::TheirHours), on foot within ArmWithinM of the place:
//                marks at the place and a planned site visit (FS47FarmSite::Plan: kind 1, in stages, breaking the rule, not up high).
//                It still asks what every visit asks: the rhythm's one dangerous meeting a night and the near-contact rules, the
//                truck, the roof, and FS47Taken::Gate for any taking. The warning first (the visit's own: radio noise, the coyote that
//                stares, the truck that will not start; here also the heart from the mine and a line), then it shows StartM off and to
//                one side, low, and comes along the bottom in short stages: down, a sprint, slow; slower when it loses the trail.
//   4 choices    stand still with the lamp off: it does not help against this one (FS47RuleBreak, learned or not: it stops, turns its
//                head, comes on; reaching a player still standing there it has them, after the chase's sign); get up high (on the
//                bank, the tailings, the truck: HighM over it): it stops below within HighReachM, circles, and goes (HighGiveUpSeconds);
//                get indoors (the roof ends a visit before SARO's full hour, as always); photograph it from the edge (the camera's own
//                claims: SHAPE); be taken (the low one's terms: 120 to 240 minutes, come to 150 to 300 m off).
//   5 after      prints in fours out of the wash at a run where it went (GROUND, on foot within PrintsM, lamp or daylight); the habit
//                as a thought and a record once it was learned («Get indoors, or get up high»); the report at SARO: complete ($25,
//                once, the week's cap) when it came, provisional (no pay) when the week ran out with only the signs.
// No new models or places: the place list's own (FS47EventPlaces), the visit's crab body, the game's sounds. s47.scen.Arroyo (1): 0
// turns it off (never opens; an open one stops where it is). Pure here; FS47MissionArroyo (S47ArroyoPlay.cpp) measures and acts;
// -S47ArroyoTest (S47ArroyoTest.cpp) forces night 9 and logs each phase with pictures of it close and lit.
class SIGNAL47_API FS47Arroyo
{
public:
 static constexpr int32 FirstNight=8,LastNight=14;
 static constexpr double OpenHour=20,VisitHour=23,NightEnd=29.5; // night hours (24 is midnight)
 static constexpr double SignsRadius=70,ArmWithinM=160,PrintsM=12;
 static constexpr double StartM=34;               // where it shows, off to one side of the view (FS47FarmSite::PutBody)
 static constexpr double CrouchM=.22;             // how far it lowers itself before a sprint
 static constexpr double HighM=2.2,HighReachM=14,HighGiveUpSeconds=10;
 static constexpr int32 ReportPay=25;
 static const TCHAR* const Places[3];
 static bool Enabled(); // s47.scen.Arroyo
 // The game's place (the seed's): the arroyo below the mine in about three games of five, else the west wash or the mine.
 static FString PlaceFor(int32 Seed);
 // One of the low one's nights in week two (S47AlienKinds::WeekKind), or a test's forced night.
 static bool LowNight(int32 Seed,int32 Night,int32 ForcedNight=0);
 static bool Opens(int32 Seed,int32 Night,double NightHour,int32 ForcedNight=0)
 {return Enabled()&&LowNight(Seed,Night,ForcedNight)&&NightHour>=OpenHour&&NightHour<NightEnd;}
 static bool VisitHourOpen(double NightHour){return NightHour>=VisitHour&&NightHour<NightEnd;}
 // Its stages from T seconds after it gathered itself: Period seconds each, down (still, low), a sprint, slow. Asked: what the chase
 // asked; bLost: it has lost the trail (searching, or giving up): half of all of it. StageLow: 0 to 1, how low it is now.
 static constexpr double Period=4.2,DownFor=1.3,SprintFor=1.7,SprintMps=4.6,SlowMps=.7;
 static double StageSpeed(double T,double Asked,bool bLost);
 static double StageLow(double T);
 // The player stands up high over it (feet heights, metres, three's Y up).
 static bool UpHigh(double PlayerFeetY,double BodyFeetY){return PlayerFeetY-BodyFeetY>=HighM;}
 static const FS47MissionDef& Def();
 static FString PhaseName(const FString& Phase){return Phase.IsEmpty()?FString(TEXT("closed")):Phase;}
 struct Say
 {
  static FString HighThought();
  static FString HighGone();
  static FString Habit();
  static FString Opens(const FString& Where,bool bAfterMine);
  static FString Dale(const FString& Where);
  static FString Report(int32 Night,const FString& Where,int32 Outcome,bool bSigns,bool bBroke,bool bPrints);
 };
 static bool SelfTest(TArray<FString>& Lines);
};

// The mission in the game (S47ArroyoPlay.cpp): FS47MissionMine's shape.
class FS47MissionArroyo
{
public:
 explicit FS47MissionArroyo(US47Main* Main):M(Main){}
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt,bool bAfterMine);
 S47J::FObj Save() const{return St.Save();}
 bool HoldsSlot() const{return false;} // its scenes are not dramatic; the visit is the site visit's own
 void EndForRest();
 TArray<TPair<FString,bool>> Rows() const;
 // ERRAND-AGES-20261124 (S47Mission::HandOver): Dr. Ward's office takes it over (S47LoopDirection.cpp says it); false while under way; bDo false only asks.
 bool HandOver(int32 Night,bool bDo=true){return bOn&&S47Mission::HandOver(St,FS47Arroyo::Def(),Night,bDo);}
 bool Mark(double& OutX,double& OutZ,FString& OutText) const;
 TArray<FString> HeldPlaces(int32 Night) const;
 const FS47MissionState& State() const{return St;}
 FString Place() const;
 // Road-local: the place's own point (FS47EventPlaces).
 bool PlaceAt(FVector2D& Out) const;
 // Tests: this night counts as one of the low one's (0: the seed's own), and the visit forced past the near-contact refusals.
 void TestForce(int32 Night,const FString& InPlace,bool bForceVisit){ForcedNight=Night;TestPlace=InPlace;bTestForceVisit=bForceVisit;}
 int32 PrintsShown() const{return Tracks.Shown();}
 // COW-TRACKS-20261122 (S47CowTracks.h): the claw trail up out of the wash is a cast's ground while it is drawn: a clawed print, filed
 // with the low one's find of it (arroyo_prints_d<the night it came>). Nothing is made unless the player is within a few metres of it.
 void CastGround(TArray<S47Cast::FGround>& Out) const;
 int32 Outcome() const{return int32(St.Var(TEXT("outcome")));}
private:
 US47Main* M=nullptr;
 FS47MissionState St;
 FS47HoofPrintCards Tracks{true};
 bool bOn=false,bReportArmed=false,bWarned=false;
 int32 Beat=0,ForcedNight=0,LastStage=-1;
 FString TestPlace;
 bool bTestForceVisit=false;
 double HeartIn=0;
 bool RoadPos(FVector2D& Out) const;
 bool Near(const FString& Anchor,double Radius) const;
 bool InSaroRoom() const;
 bool OurMarks() const;
 void Signs();
 void Visit(int32 Night,double NightHour,double Dt);
 void After(int32 Night);
 void Heart(double Gain) const;
 void Report();
 void Toast(const FString& Text,double Secs=6) const;
 void Record(const FString& Key,const FString& Text) const;
 void Tag(const FString& Key,int32 Type) const;
};
