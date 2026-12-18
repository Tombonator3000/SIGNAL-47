#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Mission.h"
class US47Main;

// SCEN-WATERTANK-20261121 (ALIEN_SCENARIOS_20261121, scenario F «Vannkaret»; Tom 21 November: «Ja til alt», C, F and G are planned
// missions). «The water tank on the old grade», a planned mission on the frame in S47Mission.h with the mine's four steps
// (S47MissionMine.h): a signal, a place, a vantage (here: the wait after three), a report. Owned, stepped and saved by FS47Missions
// ("missions" -> "tank"), sharing the Director's one event place as the others' scenes do. The Tall One's own: nights 15 to 21, from
// three in the morning. Its place is the seed's: the tank on the old grade in most games (the ranch tally book in the farmhouse kitchen
// already names it, with clock times after dark), else the Baca windmill or the San Isidro cemetery.
//
//  opens   on night 15 to 17 by the seed (OpenNight), from 21:00 (early, so that the player can be out there by three): the SARO log's
//          slow deep pulses and a creak of metal toward the place (a toast, a low pulse on the speaker), Dale on the walkie when he is
//          heard (go after three, and use the lamp first). The tally book's tank, said, when it was read.
//  signal  near the place (FollowM) the walkie and the car radio catch the signature (S47AlienKinds' Tall: slow deep pulses, a breathing
//          hiss, a creak) and the fix closes on it; or the SARO log gives it, from 23:00 the night it opened, from 21:00 after.
//  place   at the place (RimM), any hour: no prints at the rim in any direction, the water's skin unbroken, the counter climbing over it
//          when it is held up (the Tall One's factor). Then the wait.
//  wait    after three (FromHour), on foot within WatchM: the forewarning (a pulse in the ground, the creak, the birds going up all at
//          once) and then the visit, FS47FarmSite's own (PlannedVisit, kind 2): its warning, the body out sitting at the rim, still,
//          while the player keeps further than RiseM; nearer, it shifts its weight (a low sound) and stands and walks. The lamp on it
//          first: it freezes (the farm's own rule-tall-froze), sometimes "shh", and the player can back off to the truck: the habit
//          ("Lamp on it first. It stops. Then back off."). A photograph while it freezes is the camera's claim (strange.tall). Turning
//          the back on it, it comes on; caught, it is the taking (FS47Taken, through the one gate, the time the tall one's).
//  report  at SARO: complete (pays ReportPay once) with a photograph of it or the freeze seen; provisional with only the sitting seen
//          or a taking (the wait comes again the next night while the nights last). By daylight after a visit, long narrow prints
//          round the place, a stride of nearly four feet (GROUND).
// It never breaks the month's rules: the visit asks the rhythm as every field visit does (one danger a night, near contact rare
// before 22, nothing before night 5: it is not even open before 15), and any taking is FS47Taken's, through its gate.
// s47.scen.WaterTank (1): 0 never opens it; one already open lies still (no rows, no mark, no scene) and is kept in the save as it was.
class FS47MissionTank
{
public:
 explicit FS47MissionTank(US47Main* Main):M(Main){}
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const{return St.Save();}
 bool HoldsSlot() const;
 void EndForRest();
 TArray<TPair<FString,bool>> Rows() const;
 // ERRAND-AGES-20261124 (S47Mission::HandOver): Dr. Ward's office takes it over (S47LoopDirection.cpp says it); false while under way; bDo false only asks.
 bool HandOver(int32 Night,bool bDo=true){return bOn&&!bVisit&&!HoldsSlot()&&S47Mission::HandOver(St,Def(),Night,bDo);}
 FString Gives() const;
 bool Mark(double& OutX,double& OutZ,FString& OutText) const;
 TArray<FString> HeldPlaces(int32 Night) const;
 const FS47MissionState& State() const{return St;}

 static constexpr int32 FirstNight=15,LastNight=21;
 static constexpr double OpenHour=21,FromHour=27,UntilHour=29.8; // night hours (24 is midnight): opens at 21:00, the wait from 03:00
 static constexpr double LogFirstNight=23,LogLater=21;
 static constexpr double FollowM=260,RimM=16,WatchM=70,RiseM=17; // d162: it sits on inside the lamp's 25 m (seen plainly), rises nearer than 17
 static constexpr double BackedM=32;      // after the freeze, this far from it (or in the truck), not taken: backed off
 static constexpr double ForewarnSeconds=9;
 static constexpr int32 ReportPay=25;
 static const TCHAR* const Places[3];
 static bool Enabled(); // s47.scen.WaterTank
 static const FS47MissionDef& Def();
 static FString PlaceFor(int32 Seed);
 static int32 OpenNight(int32 Seed){return FirstNight+((Seed%3)+3)%3;}
 static bool Opens(int32 Seed,int32 Night,double NightHour){return Night>=OpenNight(Seed)&&Night<=LastNight&&NightHour>=OpenHour&&NightHour<30;}
 static bool WaitHour(double NightHour){return NightHour>=FromHour&&NightHour<UntilHour;}
 static bool LogGate(double NightHour,int32 Night,int32 OpenedNight){return NightHour>=(Night<=OpenedNight?LogFirstNight:LogLater);}
 // Where the body first sits (road-local x, z): beside the place's rim, off the line from the player, a little past it, so that the
 // tank does not hide it (RimOff metres from the place's middle for the place).
 static FVector2D SitAt(const FVector2D& Place,const FVector2D& Player,const FString& PlaceId);
 static double RimOff(const FString& PlaceId){return PlaceId==TEXT("tank")?4.4:3.2;}
 // What the report files (pure): 2 complete (a photograph or the freeze), 1 provisional (seen sitting, or taken), 0 nothing to file.
 static int32 FileAs(bool bPhoto,bool bFroze,bool bSat,bool bTaken){return bPhoto||bFroze?2:bSat||bTaken?1:0;}
 static bool SelfTest(TArray<FString>& Lines);
 // Tests: open it now on this night at this place (empty: the seed's), past the dice and the cvar; and force the visit's rhythm.
 void DevOpen(const FString& InPlace){DevPlace=InPlace;bDevForced=true;St.Reset();}
 FString PlaceId() const;
 bool PlaceAt(FVector2D& Out) const{return AnchorAt(TEXT("place"),Out);}
 bool VisitOn() const{return bVisit;}
 bool Rose() const{return bRose;}
 bool Froze() const{return St.Has(TEXT("froze"));}
private:
 US47Main* M=nullptr;
 FS47MissionState St;
 bool bOn=false,bReportArmed=false,bDevForced=false;
 FString DevPlace;
 int32 Beat=0;
 double SigAt=0;bool bSig=false;
 // The visit the wait began (not saved: a visit is over on Continue, as every visit is).
 bool bVisit=false,bSatOnce=false,bSatSeen=false,bRose=false,bFrozeNow=false,bFrozeSeen=false,bBacked=false,bTakenNow=false,bShh=false,bTaped=false;
 int32 VisitNight=0, PendingVisitNight=0;
 bool AnchorAt(const FString& Anchor,FVector2D& Out) const;
 bool RoadPos(FVector2D& Out) const;
 bool Near(const FString& Anchor,double Radius) const;
 bool InSaroRoom() const;
 bool Daylight() const;
 void Begun(const FString& Scene);
 void Ended(const FString& Scene,bool bWhole);
 void Forewarn(double Dt);
 void Signature(bool bOnNow,double Dt,float Level);
 void StartVisit();
 void StepVisit();
 void VisitOver();
 void Signs();
 bool Photographed(int32 FromNight) const;
 void Report();
 void Toast(const FString& Text,double Secs=6) const;
 void Thought(const FString& Text,double Secs=4.5,bool bOnce=false) const; // bOnce: US47UI::Thought's
 bool Record(const FString& Key,const FString& Text) const;
 void Note(const TCHAR* Id,const TCHAR* Kind,const FString& Where=FString());
};
