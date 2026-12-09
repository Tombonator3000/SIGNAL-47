#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

// TOM-1127-22, slice 2's rest (Tom 27 Nov: «en hendelse hver natt som leder gjennom hver dag/natt gjennom 30 dager»; plan in
// ~/scratch-bm/night-spine-20261127/PLAN.md, story in Docs/Design/World/UFOHistorie30/05 to 07). Behind s47.spine.Weeks24b (1; 0 = the
// game exactly as before) with s47.spine.Weeks24 and s47.story.NightSpine. No new mechanic and no new voice: each beat is something the
// game already does (the Director's low lights and their flight from a person, the light over the truck, the lights over a place, the
// danger slot's figure_near, the radio's carrier and the walkie's open squelch), asked for on its night at its place, waiting there for
// the player, with words on TONIGHT/NOW, a field record, and on a miss "<pin>, missed" on the map and a slip by the phone the next morning.
//  Night 10 (with its OLD MINE row): from 20:30 the low lights come over the dishes once the player is at SARO (Drone10). When they see
//      the player near (they flee from a person, FS47FreeformDirector::OrbSawPlayer, or the player stands out on the ground near them a
//      few seconds) they have reported: tonight the danger slot's figure_near is planned from 23:00 where the player is (it still asks
//      the rhythm, its tiers, the near-contact hours and the night's one danger; never indoors at SARO, it needs the player on foot).
//  Night 19 (with its ALDERETE PLACE row): from 00:30 with the truck in SARO's yard and the player there, the low lights come and one
//      stands over the truck (Truck19, the scenario's light over the truck). From 02:50, after it, 1420 drowns: the carrier over Earl on
//      every set on 1420 and the walkie opening on nobody (Drown19, the night-6 landing's carrier), once it can be heard.
//  Night 21 (with its CALICHE GAS row): from 21:00, with the player in town by the gas station, the low lights work over the flat-top
//      rock west of town (Flat21, the Director's farm_lights at saucer_rock). The attendant, when he is at his post and the player is by
//      the station while they are up, stops and watches them, and says nothing (Attendant21, text only: his line on 1420 needs a voice).
//  Night 25 (the big night's round 3 at night, its own): in the afternoon, from 15:00 until 22:00, well before the round, the desk at OPS
//      has been tidied by someone, with two strips side by side ringed at the same minute (Desk25, the field logger's and the array's).
namespace S47SpineBeats
{
 SIGNAL47_API bool On(); // s47.spine.Weeks24b and S47SpineWeek1::WeeksOn()

 enum class EBeat : uint8 { Drone10, Truck19, Drown19, Flat21, Attendant21, Desk25, FencePale19, Num };
 inline constexpr int32 BeatCount=int32(EBeat::Num);
 struct FBeat
 {
  EBeat Beat=EBeat::Num;
  int32 Night=0;
  double From=-1,Until=-1;       // night hours (past midnight over 24): asked for from, waits for the player until
  double RowFrom=-1;             // TONIGHT/NOW's row from (night hours); under 0: no row
  const TCHAR* Place=nullptr;    // FS47EventPlaces id where it waits; a miss is pencilled there. nullptr: a follow-on, never missed
  const TCHAR* Pin=nullptr;      // the map's word when missed
  const TCHAR* Row=nullptr;      // TONIGHT/NOW's row
  const TCHAR* Slip=nullptr;     // the slip the morning after a miss
  bool bNeedsRow=true;           // only on a night whose Weeks24 row is scheduled (S47SpineWeek1: never a big night's, nor the mission's)
  EBeat After=EBeat::Num;        // comes only once this one is done (Num: none)
 };
 SIGNAL47_API const FBeat& Of(EBeat B);
 SIGNAL47_API TArrayView<const FBeat> All();
 inline uint32 Bit(EBeat B){return 1u<<uint32(B);}
 // The world clock a beat's slip can no longer be read at (20:00 the day after its night, S47SpineWeek1::SlipDue).
 SIGNAL47_API double SlipGoneAt(const FBeat& B);

 // What the game keeps of them ("spineBeats" in FS47Happenings' save; an older save has none, a new game none).
 struct FN3State
 {
  bool bPostPosted=false,bPostPicked=false,bPostPaid=false,bDewRuined=false;
  double AwaySeconds=0.;
  bool bWasAway=false,bOpsDone=false,bLogbookNote=false;
  bool Any() const{return bPostPosted||bPostPicked||bPostPaid||bDewRuined||AwaySeconds>0||bWasAway||bOpsDone||bLogbookNote;}
 };
 struct FState
 {
  uint32 Done=0,Missed=0,Opened=0,Came=0,Slips=0;
  bool bReported=false; // night 10: the low lights saw the player near
  FN3State N3;
  bool Has(uint32 Bits,EBeat B) const{return (Bits&Bit(B))!=0;}
  bool IsDone(EBeat B) const{return Has(Done,B);}
  bool IsMissed(EBeat B) const{return Has(Missed,B);}
 };
 SIGNAL47_API S47J::FObj Save(const FState& S); // invalid when there is nothing to keep
 SIGNAL47_API FState Load(const S47J::FObj& O);

 // Live tonight: switched on, its night, its Weeks24 row scheduled when it needs one, the big night not on the ground.
 SIGNAL47_API bool Live(bool bOn,const FBeat& B,int32 Night,bool bRowScheduled,bool bBigLive);
 // Not done or missed, and what it follows done.
 SIGNAL47_API bool Ready(const FState& S,const FBeat& B);
 SIGNAL47_API bool InWindow(const FBeat& B,double NightHour);
 // The world clock its window closes at (night N runs 08:00 to 08:00).
 SIGNAL47_API double CloseAt(const FBeat& B);
 // Missed now: it has a place, its window is closed, it was open at some moment with nothing but the player's absence keeping it back
 // (Opened), the player never came while it was (Came: then a refusal lapses it, never a miss), and it never came.
 SIGNAL47_API bool MissNow(const FState& S,const FBeat& B,double Clock);
 // TONIGHT/NOW's row (empty: none): ready, from RowFrom to its window's close.
 SIGNAL47_API FString RowText(const FState& S,const FBeat& B,double NightHour);
 // Integration review (1 Dec, s47.spine.HoldPlace; 0 = as before): the places tonight's beats hold (each beat with a place, live on Night by
 // Live's rules and not missed; one that came still holds it, its lights may still be up), kept out of the drive-out's draw and the hive's
 // land places (LandPlaceFor, HiveSpot) that night, as a mission's are. Night 21: saucer_rock, where the Director's farm_lights works.
 SIGNAL47_API bool HoldPlaceOn();
 SIGNAL47_API TArray<FString> PlacesTonight(bool bOn,const FState& S,int32 Night,bool bRowScheduled,bool bBigLive);

 // ---- night 10: the low lights see the player, and the pale one is planned ----
 inline constexpr double DroneSeesM=40.,DroneSeesS=4.; // out on SARO's ground this near the lights this long: seen
 SIGNAL47_API bool DroneSees(bool bOutside,double DistM,double ForS);
 inline constexpr double PaleEarliest=23.,PaleLatest=28.; // night hours
 // figure_near's hour once reported at NightHour: never before 23:00, a quarter of an hour on; under 0 past PaleLatest (too late tonight).
 SIGNAL47_API double PaleFrom(double NightHour);
 // The plan's hour for figure_near (under 0: none added). One the night drew already stays where it is, its forewarnings (the dogs, the
 // animals) on its hour. None drawn: added only when no other danger is planned tonight (bOtherDanger) and the night is not calm, at the
 // pale one's hour, or at the night's danger slot (SlotAt, night hours; under 0 none) when that is later, where the forewarnings point.
 SIGNAL47_API double PalePlanned(double Existing,double Pale,double SlotAt,bool bOtherDanger,bool bCalm);

 // ---- night 19: 1420 drowns after the light over the truck ----
 inline constexpr double DrownS=7.;     // seconds of carrier over Earl
 inline constexpr double DrownTryS=5.;  // asked again this often (the night's pace) while nothing can hear it
 inline constexpr double CarHearM=12.;  // the truck's radio counts only with the player at the wheel or this near the truck
 inline constexpr double SignOffHour=28.; // night hours: 1420 is off the air from four (S47Radio::SIGN_OFF), nobody to drown

 // ---- night 21: the attendant watches the lights over the rock ----
 inline constexpr double FlatNearM=450.;     // the player this near the gas station (road metres) for the lights to be asked for
 inline constexpr double AttendantNearM=60.; // and this near for the attendant to be seen watching them
 SIGNAL47_API bool AttendantSees(bool bLightsUp,double DistM,bool bAway);

 // ---- night 19: pale figure by the yard fence under the yard lamp edge (after Drown19) ----
 inline constexpr double FencePaleStandS=4.,FencePaleStareGoneS=2.2,FencePaleMaxS=90.,FencePaleNearM=7.;

 // ---- night 3: the post box before the dew (19:30..20:40) and returning to OPS (20:10+) ----
 inline constexpr int32 N3FilmMoney=15;
 inline constexpr double N3FromHour=19.5,N3RowWarnHour=20.5,N3DewHour=20.+40./60.,N3OpsHour=20.+10./60.;
 inline constexpr double N3DewAt=2.*86400.+N3DewHour*3600.;
 inline constexpr double N3AwayOpsS=20.*60.,N3AwayLogbookS=40.*60.;
 inline const TCHAR* const N3MailId=TEXT("spine:n3_postbox");
 inline const TCHAR* const N3PostKey=TEXT("spine_postbox_d3");
 inline const TCHAR* const N3DewKey=TEXT("spine_postbox_dew_d3");
 inline const TCHAR* const N3OpsKey=TEXT("spine_ops_return_d3");
 inline const TCHAR* const N3LogKey=TEXT("spine_logbook_d3");
 SIGNAL47_API bool N3OpsReady(const FN3State& N3,double NightHour,bool bInOps);
 SIGNAL47_API FString N3RowText(const FN3State& N3,double NightHour,double Clock);

 // ---- the words ----
 SIGNAL47_API FString Key(EBeat B);
 SIGNAL47_API FString ReportRecord(const FString& Clock);
 // The clock as the records write it: HH:MM, a minute on where it would read 47 (never Story's number).
 SIGNAL47_API FString ClockSafe(double Clock);
 SIGNAL47_API FString DrownToast(bool bCarSet,bool bOffAir);
 SIGNAL47_API FString DrownRecord(const FString& Clock,bool bCarSet,bool bOffAir,bool bAfterLight);
 SIGNAL47_API FString FencePaleToast();
 SIGNAL47_API FString FencePaleRecord(const FString& Clock);
 SIGNAL47_API FString N3DalePostToast();
 SIGNAL47_API FString N3PostPaidToast(int32 Pay);
 SIGNAL47_API FString N3DewToast();
 SIGNAL47_API FString N3OpsToast(bool bLogbook);
 SIGNAL47_API FString N3PostRecord(const FString& Clock,int32 Pay);
 SIGNAL47_API FString N3DewRecord(const FString& Clock);
 SIGNAL47_API FString N3OpsRecord(const FString& Clock,bool bChairTurned);
 SIGNAL47_API FString N3LogbookRecord(const FString& Clock);
 SIGNAL47_API FString AttendantToast();
 SIGNAL47_API FString AttendantRecord(const FString& Clock);
 SIGNAL47_API FString DeskToast();
 SIGNAL47_API FString DeskRecord();

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
