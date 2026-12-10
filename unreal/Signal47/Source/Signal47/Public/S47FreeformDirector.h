#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47DuskOrb.h"
#include "S47ArrayOrbs.h"
#include "S47FreeformObservation.h"
#include "S47NightTiers.h"
class US47Main;
struct FS47AlbumShot;
class FS47Missions;
namespace S47PhotoLoop { struct FGradeIn; enum class EShot : uint8; }

// Freeform schedules contextual, bounded world events. Story's authored scenes remain separate.
// ANCHOR-SARO-20261203 (S47SaroAnchors.h): the low lights' drawn place and flight age, as the station's window anchor holds them.
namespace S47SaroAnchors
{
 SIGNAL47_API FVector OrbDrawn(int32 Incident,const FVector& Anchor,double Age,int32 Index,int32 Seed);
 SIGNAL47_API double FlightAge(int32 Incident,double Age);
}
class FS47FreeformDirector
{
public:
 // Nothing new for this long of active time: after being taken there is calm.
 void RestFor(double Seconds);
 // What the rhythm's rules read (S47Rhythm.h), straight, without a Save. And the night's count of dangerous meetings, saved.
 void FillRhythm(struct FS47RhythmNow& Out) const;
 void NoteDanger();
 int32 DangerTonight() const;
 // ALIEN-INPLAY-20261120: for a test that has Stop()ped the director, whose active time then no longer runs (a rest would never end)
 void TestEndRest(){RestUntil=FMath::Min(RestUntil,ActiveTime);}
 // LOOP-1-20261109 (HELHETLIG_LOKKE step 1): what at SARO points the player out at the land (the bearing slip a registration gives,
 // FS47Places::AfterRegistered) comes at most PointOutLimit times a night. Nights as FS47FreeformSession::NightOf; saved with the
 // night, so a Continue does not give a second one. FIELD-SOURCES-20261114 trinn 2 (Tom 14 November, point 8: «én peiling per kilde,
 // med et samlet tak»): the limit is the night's cap, director.json's globals.point_out_cap (point_out_per_night in an older file, 1
 // without either); one bearing per source is FS47Places' (FS47FieldSources::Pointed). FillPointOuts: the night is spent whole (the
 // week's case, FS47Places::PointAt, keeps its night to itself).
 int32 PointOutLimit() const;
 int32 PointOutsOn(int32 Night) const{return PointNight==Night?PointCount:0;}
 bool MayPointOut(int32 Night) const{return PointOutsOn(Night)<PointOutLimit();}
 void NotePointOut(int32 Night);
 void FillPointOuts(int32 Night);
 // PT-FEEDER-20261109 (d37): whether lights may come tonight, past their own dice and hours. Neither kind on the big night's night
 // (FS47Happenings::BigOwns): it owns the night. And lights heard of (town_lights) send the player out, so they are the night's one
 // pointing-out: not after a bearing slip, and none after them (Start notes it).
 static bool LightsMayCome(const FString& Id,bool bBigOwnsNight,bool bMayPointOut){return !bBigOwnsNight&&(Id!=TEXT("town_lights")||bMayPointOut);}
 // FEEDER-LEAD-20261110: a feeder fault on a night with a lead drawn would leave the lead unreachable (no power, no pointing, until the road
 // cabinet is mended): none starts then. Mended, or already out, it is as before.
 static bool FeederMayFail(bool bLeadTonight){return !bLeadTonight;}
 // Whether what an event left out on the land may be pointed at now: the event's tier in director.json against the hour
 // (S47NightTiers: before midnight only a hint). An event the file does not have counts as full. DARK-OUT-20261117: by the county's
 // tiers (it is out there): a glimpse's place from dark, a full meeting's from midnight in the first week (AtPlace, away).
 bool MayPointAt(const FString& EventId,double Clock,int32 Night) const;
 static bool TierAllowsAt(ES47Allowed Need,double Clock,int32 Night);
 int32 PointNight=0,PointCount=0;
 // Critic round 5: the night the rhythm's danger slot was taken (FS47Rhythm::Began, DangerSlotOpen) and the night of the last peek in
 // at a window (FS47Rhythm::BeganOn), saved with the night's dangers: a load of the same night, or a Continue, has them as they were.
 int32 SlotNight=0,PeekNight=0;
 // The hint on the player's objective line while lights are reported somewhere.
 FString TipLine() const;
 // Test: tonight is a night for lights, at the next scheduler tick.
 void TestLightsTonight();
 // Test: a natural event's whole life, without waiting for its dice. Force keeps the older fixture behaviour instead.
 bool TestBegin(const FString& Id);
 // Test: the save an event starts with fails, as a full disk would make it.
 void TestSaveFails(bool bFails){bTestSaveFails=bFails;}
 int32 LightsDrawnNight() const{return PendingLightNight;}
 void TestSchedule(float Dice,double LightHour,double Scale){TestDice=Dice;TestLightAfter=LightHour;TestScale=Scale;}
 // Test: an event's own age runs this much faster too (1: none). F10's natural night, which keeps its speed under an event with
 // nothing to see: without it a five-minute fragment in the yard lasted two days and closed both nights (krit9, 8 November).
 void TestEventPace(double Scale){TestPace=FMath::Clamp(Scale,1.,60.);}
 // How many active seconds a real one is just now (1 outside that run): for whatever else counts a while out in the night.
 double TestPaceNow() const{return TestPace;}
 // Tests: the director starts nothing of its own, without that counting as the rhythm's rest (which would also stop draws like the field visit).
 void TestHush(bool bOn){bTestHush=bOn;}
 bool IsHushed() const{return bTestHush;}
 // The event on the ground leaves the sky to the formations: nothing of it is up there or out in the dark. An instrument, a
 // fault, the fragment, the parked car (its light is FS47Taken's and asks for itself), the room light, a small thing.
 bool LeavesSkyFree() const;
 // Days before an event can come again, from the rhythm file's cooldown_days (two to four where it has none).
 int32 CoolFor(const FString& Id,int32 Last) const;
 // The night's mystery (FS47FreeformCases::MysteryLine). Test: its own dice, -1 for the usual. A developer run draws none
 // unless a test asks, so that the fixtures built on other events stay as they were.
 void TestMysteryDice(float Dice){MysteryDice=Dice;}
 // The empty car, rarely and only after two: a light stands over it (FF-RESEARCH-08). Test: its own dice, -1 for the
 // usual; a developer run draws none unless a test asks.
 void TestCarDice(float Dice){CarDice=Dice;}
 // The low lights' visits in the dark. A developer run keeps to the dusk unless a test asks, as with the dice above.
 void TestOrbNight(bool bOn){bTestOrbNight=bOn;}
 // Where one low light is on this visit's flight, and the stop it is holding at (-1 between them).
 // FELT-EVENTS-20261204 (REVIEW F3): the far figure hidden and the felt state let go (Stop, S47FeltEvents::Release)
 void ResetFelt();
 // FELT-EVENTS-20261204 (s47.events.Felt): the observer kept far (before night 5): 2 its figure stands (Out: its feet), 1 not
 // yet (Out: the anchor), 0 not so (the old visit, a body may come near)
 int32 FeltObserver(FVector& Out)const{if(Felt.Event!=TEXT("observer")||Event!=TEXT("observer")||!Felt.bFar)return 0;Out=Felt.FigAge>=0?Felt.FigAt:Anchor;return Felt.FigAge>=0?2:1;}
 FVector OrbAt(int32 Index=0)const{return FeltOrb(S47SaroAnchors::OrbDrawn(IncidentSerial,Anchor,Age,Index,DuskOrb.VisitSeed()),Index);} // (FELT-EVENTS-20261204: FeltOrb, nearer and in the view band with s47.events.Felt) // (ANCHOR-SARO-20261203: FS47DuskOrb::Position unless saro:ctrl_window holds this visit)
 int32 OrbStopNow(int32 Index=0)const{return FS47DuskOrb::StopAt(S47SaroAnchors::FlightAge(IncidentSerial,Age),Index,DuskOrb.VisitSeed());}
 const FS47DuskOrb& DuskOrbState()const{return DuskOrb;}
 // Test: 0 as played; 1 the effect hidden, so that only the lights' own effect on the world shows; 2 that with the lights out.
 void TestOrbLightProbe(int32 Mode){OrbLightProbe=Mode;}
 // Test: how many of the orbs' point lights are on now, and how many of those cast shadows.
 void OrbLightCount(int32& On,int32& Shadowed,float& Lumens,float& Radius) const;
 // Where the photographic record of the first orb is now.
 FVector OrbRecordAt() const;
 bool CarLightDrawn() const{return bCarLight;}
 int32 CarLightStage() const{return CarStage;}
 int32 MysteryDrawnNight() const{return PendingMysteryNight;}
 int32 MysteryNoticeClue() const{return MysteryClue;}
 double MysteryNoticeAge() const{return MysteryAge;}
 // Whatever is at the other place can still be found.
 bool MysteryTrailOpen() const{return MysteryClearAt>0;}
 // A long rest crosses this night, to wake at about the clock At: its dice, as the scheduler would throw them. True only
 // if something that would really start then, and can be noticed, is drawn; the scheduler then looks again soon after waking.
 // GateRoll >= 0: the rest's seeded draw for the .85 gate (s47.rest.WakeSeeded, N-30); -1: Random.FRand as before.
 bool DrawForNight(int32 Night,double At,float GateRoll=-1.f);
 // Why the player cannot lie down now, in words for the player; empty when they can. Only what is close or after them.
 FString RestBlock() const;
 // Whatever else is going on ends when the player sleeps. A fault stays in the equipment.
 void EndForRest();
 // A task row while lights are reported somewhere, and while their marks stand. Empty otherwise.
 FString ReportedLine() const;
 // BURST-FOLLOW-20261115 (Tom: what sends the player out has a map mark and a NOW row): the event place ReportedLine names; empty with none.
 FString ReportedPlace() const;
 // D45-20261110 (D45-26: Tom rested at 21:02 and never saw the 21:15 visit). The first evening's appointment: from 19:00 on the first
 // night while the night's first visit of the low lights is still to come, a task row (and a toast once, as it goes on the note) that
 // they are seen over the dishes most evenings around nine. Empty otherwise. EveningLightsAt: the same, pure.
 FString EveningLightsLine() const;
 static FString EveningLightsAt(double Clock,int32 NightVisits,double NightDue);
 static constexpr double EveningGap=5; // LOOP-R3A-20261116: seconds the YARD toast waits after its line first holds (not with FIRST SHIFT / 19:00)
 // PT-FEEDER-20261109 (d37: the feeder looked at, the line still open): the report on tonight's note is ticked off once the player
 // has been to the place and found something there, or found it gone over and empty (FS47FarmSite::Checked). Not while the lights
 // are still up, and not for a landing's report, which is its own.
 bool ReportDone() const;
 // TOM-REPORTED-20261117 (Tom: went to the pull-off, saw the lights go up as he came, registered their photographs; the row stayed
 // open): seen there (come near enough that they went up, or photographed: Finish keeps the place, ReportWitnessed) ticks it as
 // well as the place's marks looked at. bWitnessed: ReportWitnessedAt.
 static bool ReportDoneWith(bool bLightsUp,bool bArmed,bool bChecked,bool bWitnessed=false){return !bLightsUp&&bArmed&&(bChecked||bWitnessed);}
 static bool ReportWitnessedAt(const FString& Witnessed,const FString& Place){return !Witnessed.IsEmpty()&&Witnessed==Place;}
 // What the night's mystery still has to show, as a task row, while it can be found.
 FString MysteryTrailHint() const;
 // PT-NOTEBOOK-20261109 (Tom, d37: the feeder looked at, its line gone without a tick): the trail's rows while it can be found
 // (until MysteryClearAt), each clue's row ticked off once it is seen instead of dropped: the remote feeder, the receiver chart.
 TArray<TPair<FString,bool>> MysteryTrailRows() const;
 // MISSION-ALDERETE-20261115: the planned scenes (S47MissionAlderete.h), on this Director's one event place. OtherDramatic: something
 // dramatic of the Director's own is under way (not an instrument, a fault on the equipment or a small background hint), or a taking,
 // a visit on the ground, the week's case or the road's craft: a planned scene waits for it. MissionRows/MissionMark: its NOW rows and map mark.
 FS47Missions* Mission() const{return Missions.Get();}
 bool OtherDramatic() const;
 // MISSION-WAIT-PLACE-20261117: what a planned scene at the player waits for (S47Mission::EventHoldsScene): what holds the player
 // anywhere, or the Director's own dramatic event near the player. OtherDramatic stays the whole land's answer.
 bool OtherDramaticHere() const;
 bool HoldsPlayerElsewhere() const; // a taking, the road's craft, a visit on the ground, the week's case
 bool OwnDramatic() const;          // the Director's own event under way, not background
 bool EventDistance(double& OutM) const; // its anchor from the player, in road terms (or on the same ground); false: not known
 TArray<TPair<FString,bool>> MissionRows() const;
 FString MissionGives() const; // LOOP-R3A-20261116: what the first open mission row pays (FS47Missions::Gives)
 bool MissionMark(double& OutX,double& OutZ,FString& OutText) const;
 // MISSION-CIRCLE-20261116: the first bearing followed up by the mission's second fix, and the farm's circle (FS47Missions).
 bool MissionFollowed(const FString& Target,double BearingClock) const;
 bool MissionCircle(double& OutX,double& OutZ,double& OutR,FString& OutLabel,bool& bOutChecked) const;
 // MISSION-PLACES-20261116: the planned mission's places, kept from random events on this night (FS47Missions::HeldPlaces).
 TArray<FString> MissionPlaces(int32 Night) const;
 bool MissionHolds(const FString& Where,int32 Night) const{return MissionPlaces(Night).Contains(Where);}
 void MissionExposure(bool bOn);
 explicit FS47FreeformDirector(US47Main* Main);
 ~FS47FreeformDirector();
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;
 bool Busy() const;
 bool Use(const FString& Id);
 FString Label(const FString& Id) const;
 void RoomLightInput(const FString& Room,int32 Serial,bool bOff);
 FString InspectRoomLight(const FString& Room);
 bool Force(const FString& Id); // explicit developer/test action; still needs a usable world
 // FIX-20261110 (Tom, point 2): the next forced flyover or close pass takes the mains as one in play does (a fixture otherwise
 // keeps its older, immediate life). Sag: seconds of dips before it; After: seconds the mains stay out once it has gone.
 void SkyCutNext(double Sag=45,double After=75){bSkyCutNext=true;SkyCutSag=FMath::Max(1.,Sag);SkyCutAfter=FMath::Max(1.,After);}
 bool SkyCutHeld() const{return SkyPrelude>0;}
 bool ForceLights(const FString& Place); // town lights at one named place, same conditions as Force
 // F10: this event at this place from the list (S47EventPlaces), same conditions as Force. Place empty: the draw, as in play.
 bool ForceAt(const FString& Id,const FString& Place);
 // PEAK-COMES-20261204 (S47PeakComes.h, s47.night.PeakComes): the night's Peak act brought to the player, in any run (not F10's). Id
 // "town_lights": the lights over the land held over Ground (three's metres, on the ground) Lift metres up, drawn at the farm's size (read
 // from half a kilometre), named after Place (S47EventPlaces); their marks are left under them at the end, and no radio tip goes out (the
 // player is looking at them). Id "response_lights": SARO's own over the station. Why: what stopped it. False: nothing started.
 bool PeakStart(const FString& Id,const FVector* Ground,double Lift,const FString& Place,FString& Why);
 bool PeakActUp() const{return bPeakAct&&!Event.IsEmpty();}
 // The place from the list the event under way was given; empty for one that has none (the station's own).
 const FString& EventPlace() const{return PlaceId;}
 // Where the draw would put this event now, without starting it: for F10 and its panel. Empty: nowhere fits.
 FString PreviewPlace(const FString& Id) const;
 FVector LightPlacePoint(const FString& Place) const;
 FString LightPlaceTitle(const FString& Place) const;
 // FIELD-SOURCES-20261114 trinn 1: SourceId, the field source of the place and night the claim was first made at (FS47FreeformSession::SourceHere); saved as "src", optional.
 struct FPhotoClaim { FString Id,PhotoId,Title,ControlOriginalId,ControlPhotoId,LocalNoiseOriginalId; double ControlPlannedAt=-1,LocalNoisePlannedAt=-1; int32 Reward=20; double Quality=0; bool bPaid=false; FString SourceId; bool bClose=false; /* LOOP-R4C: close work (CloseShot), saved as "close" */ bool bHot=false; /* LOOP-LEDGER-20261120: a hot frame (S47LoopLedger), saved as "hot" */ };
 // D48-20261110 (Tom: every photo of aliens, events and strange things pays, if it is good enough). A strange subject outside the
 // Director's own incidents (a visitor's body, a figure on the road, the lights in the high sky, a landing's ring, a dead cow, ...)
 // makes a claim named "strange.<group>.n<night>": one a group a night, the best frame stands, paid once at OPS through the same
 // path. StrangeGroupOf: a happenings prop kind's group, empty for the ordinary (dust devil, animals, people, cars, humour: no pay).
 // StrangeBase: the group's pay before quality (rarer pays more, never above the week's side cap); PhotoReward: the claim's pay,
 // 20 for the Director's own incidents as before, base times 0.6 (just legible) to 1.25 (large in frame) for the rest.
 static FString StrangeGroupOf(const FString& PropKind);
 static int32 StrangeBase(const FString& Group);
 FString PrintLine(const FString& ShotId) const; // PHOTO-OWN-20261120: what a collected print shows (S47PhotoOwn::CollectLine)
 bool PrintEmpty(const FString& ShotId) const; // SHUTTER-QUIET-20261120: the frame was too dark to make out (S47PhotoOwn::EmptyLine)
 static bool FigureClaim(const FString& ClaimId); // LOOP-R2A-20261116: a flash-lit figure pays S47CameraKit::FlashFigurePay more
 static int32 PhotoReward(const FString& ClaimId,double Quality);
 // LOOP-R4C (round 3's +$10 close work could only come at a field source or with a figure in the frame): a frame of quality .25 or
 // better, or a flash frame from CloseFlashM or nearer, is close work too (FS47FreeformSession::EarnFieldFor, its bNearBeing).
 static constexpr double CloseQuality=.25,CloseFlashM=15.;
 static bool CloseShot(double Quality,bool bFlash,double DistM){return (FMath::IsFinite(Quality)&&Quality>=CloseQuality)||(bFlash&&DistM>=0&&DistM<=CloseFlashM);}
 // LOOP-R4C (the horror critic): lights over the land (farm_lights) are followed by a sound from the Alderete barn, sure to come within
 // BarnLatest game seconds: from BarnSoonest, at once when the player is within BarnEarshotM of it; at BarnLatest wherever they are
 // (from the barn's way, BarnFarM off, when they are further).
 static constexpr double BarnSoonest=120.,BarnLatest=600.,BarnEarshotM=300.,BarnFarM=120.;
 static bool BarnSoundNow(double Since,double DistM){return Since>=BarnSoonest&&(Since>=BarnLatest||(DistM>=0&&DistM<=BarnEarshotM));}
 double BarnPending() const{return BarnFrom;}
 // LOOP-R10B (the critic: the barn led nowhere): heard, the barn is where the night's marks are and something waits (FS47FarmSite::
 // ArmBarn: a site_visit for whoever walks out to it); nobody within BarnMetM of the door by BarnTraceHour (06:00), and the barn's door
 // is found bent the next morning (DuskOrb's "barn", FoundLeft). True: the morning trace is due now.
 static constexpr double BarnMetM=55.,BarnTraceHour=6.;
 static bool BarnTraceDue(double HeardClock,double Now,bool bMet){return HeardClock>=0&&!bMet&&Now>=FS47DuskOrb::MorningAfter(HeardClock)-(7.-BarnTraceHour)*3600.;}
 bool BarnWatching() const{return BarnHeardAt>=0;}
 // LOOP-R10B (the critic: service_door_open had no consequence): the service door the night opened (service_door_open), left standing
 // open, draws tonight's yard visit (PendingThreatNight), and it comes in by that door; shut again before it comes, the draw it made
 // is given back. 1: drawn by the open door, -1: given back, 0: nothing. DoorDay: the day the door was opened (0: none).
 static int32 ServiceDoorDraw(int32 Day,bool bOpen,int32& DoorDay,int32& Prev,int32& Pending);
 // One night tick at SARO: the door first, then the night's danger slot (M7 B1), so that a draw the door gives back is taken again
 // by the slot when it is still open. Returns ServiceDoorDraw's.
 static int32 NightThreatStep(int32 Day,bool bSlotOpen,bool bDoorOpen,int32& DoorDay,int32& Prev,int32& Pending);
 // The yard's visit has begun: whatever door drew it is spent (nothing to give back once it has come).
 void ServiceDoorSpent(){ServiceDoorDay=0;ServiceDoorPrev=-1;}
 // LOOP-R10B: the yard's hunt gives way to another body come for the player (the restroom's visit): its body withdraws now, as
 // when the player is safe inside. True if it did.
 bool YieldYard(const TCHAR* Why);
 // Outside the service door (doorEast), where a yard visit comes in when it stands open.
 static FVector ServiceDoorWay(){return FVector(7.6,0,1.6);}
 // FIELD-SOURCES-20261114 trinn 3: what a claim pays: at a field source (SourceId) its group's base, distance giving no bonus; else PhotoReward.
 static int32 ClaimReward(const FPhotoClaim& Claim);
 static int32 ClaimRewardLead(const FPhotoClaim& Claim); // STANDING-20261124: before s47.econ.EvidenceStanding halves it (ClaimReward)
 // LOOP-SIMPLE-20261124 (s47.econ.EvidenceLeads): a source's base by the frame's quality, 3/4 of it (quality 0) to twice it (.25 or more). Pure.
 static int32 SourceReward(int32 Base,double Quality);
 // Review (trinn 3): a print is secured when it is out of the camera (in the tank or further, or an instant print) and not fogged.
 // A claim's print secured is never swapped for one that is not (MaySwap); a fogged one gives way to any secured print of the same
 // claim (SecureClaims, from SyncFog: the claims changed). ShotCounts: whether OPS may register that print (RegisterPhotoClaim).
 static bool Secured(const FS47AlbumShot& Shot,bool bFogged);
 static bool MaySwap(const FS47AlbumShot* Current,bool bCurrentFogged,double CurrentQuality,double NewQuality);
 static bool ShotCounts(const FS47AlbumShot& Shot,bool bFogged);
 int32 SecureClaims(const TArray<FS47AlbumShot>& Shots,const TSet<FString>& Fogged);
 const TArray<FPhotoClaim>& PhotoClaims() const { return Claims; }
 bool RegisterPhotoClaim(const FString& Id);
 // LOOP-3-20261109 (HELHETLIG_LOKKE step 3): OPS's one way to register what came back from the field. A claim (one of the Director's
 // own incidents) as RegisterPhotoClaim; otherwise Id is an album photograph from one of the night's happenings out there, or a trip
 // camera frame, which OPS pays for once as field money under the week's cap (FS47FreeformSession::RegisterNightPhoto). Dr. Ward's
 // count of the album does not wait on it.
 bool RegisterFieldRecord(const FString& Id);
 bool PlanPhotoControl(const FString& Id);
 bool PlanLocalNoiseCheck(const FString& Id);
 FString LocalNoisePlanHint(const FString& Id) const;
 FString PhotoControlHint(const FString& Id) const;
 FString PhotoControlFieldHint(bool& bReady) const;
 bool FollowPhotoControl(const FString& Id);
 FString PhotoControlFocusId() const;
 bool CanRegisterPhotoControl(const FString& Id,const FString& ControlPhotoId) const;
 bool RegisterPhotoControl(const FString& Id,const FString& ControlPhotoId);
 // ENLARGE-20261108 (-> M3, 13 Nov): a strange thing in the clear but too small in the frame to make out (a quarter of the legible
 // size or more, under it) pays nothing as the print is; TagPhoto keeps it on the frame as "freeform-small:<size x 10000>:<claim>"
 // at its place in the frame. Enlarged in the darkroom from the negative, with it inside the enlarged part and the enlargement
 // making it legible, the enlargement is that claim's photograph, registered at OPS as any (EnlargedClaim, from FS47Enlarger::Print).
 static constexpr double SmallSubject=.025/4;
 static constexpr const TCHAR* SmallPrefix=TEXT("freeform-small:");
 // Pure: the small subject inside the window an enlargement of Frac (1/power) centred on U, V shows (kept in the frame as
 // FS47Enlarger::Crop keeps it), legible at Power; its claim id and its size in the enlargement, or empty.
 static FString EnlargedSubject(const TArray<TPair<FString,FVector2D>>& Targets,double U,double V,int32 Power,double& OutSize,FVector2D& OutAt);
 // The enlargement EnlargedId of Source, part centred on U, V at Power: its claim (made, or a better frame for one not yet paid)
 // and the target to put on the enlargement; empty when it shows nothing that pays. Pixels: the enlargement, for the light rule.
 FString EnlargedClaim(const FS47AlbumShot& Source,double U,double V,int32 Power,const TArray<FColor>& Pixels,int32 W,int32 H,FVector2D& OutAt,int32& OutReward);
 void ClaimEnlargement(const FString& ClaimId,const FString& EnlargedId,double Quality);
 // DEVELOP-FINDS-20261117 (Tom: «DETTE bør jo komme frem i fremkalling»): the developing makes the best enlargement the enlarger
 // could have made of each small subject (its nine parts, or the subject's own place, at 4x or 2x, kept in the frame). Pure: the
 // window and power that make one legible at its largest; its claim, its size there, the window's middle, and where it is on the frame.
 static FString PrintedSubject(const TArray<TPair<FString,FVector2D>>& Targets,double& OutSize,FVector2D& OutCentre,int32& OutPower,FVector2D& OutFrameAt);
 // Every small subject so, each at its own best window, the largest first (the next is tried when one fails the light rule).
 struct FPrintedFind { FString Claim; double Size=0; FVector2D Centre=FVector2D(.5,.5),FrameAt=FVector2D(.5,.5); int32 Power=0; };
 static TArray<FPrintedFind> PrintedSubjects(const TArray<TPair<FString,FVector2D>>& Targets);
 // A claim the developing brought out of this frame (its small mark is on it): paid as the enlargement print was, no flash bonus.
 static bool FoundOnPrint(const FS47AlbumShot& Shot,const FString& ClaimId);
 // The frame itself becomes the claim's photograph, as an enlargement would have (ClaimEnlargement: same pay, once a claim): its
 // target goes on the frame. False when the claim is paid, already has as good a photograph, or is on this frame already.
 bool PrintFind(FS47AlbumShot& Shot,const FString& ClaimId,double Size,const FVector2D& FrameAt);
 void TagPhoto(FS47AlbumShot& Shot); // rendered exposures only, before album persistence
 void Photo(const FS47AlbumShot& Shot);
 // TRAIL-CAM-20261114: a frame the trail camera took out at its post (FS47TrailCamera) is photo evidence only: its claim by the same rules
 // as Photo (once an incident), but the event is not seen by the player (no seen/photographed state, no observation, no report, the orb
 // not photographed), nothing is said on screen, no field source of the player's; its file is pencilled at the post (PostWhere: road-local
 // on the survey sheet, or none) at the frame's hour.
 void PhotoQuiet(const FS47AlbumShot& Shot,const FVector2D* PostWhere=nullptr)
 {const bool bWas=bQuietPhoto;bQuietPhoto=true;bQuietWhere=PostWhere!=nullptr;QuietWhere=PostWhere?*PostWhere:FVector2D::ZeroVector;Photo(Shot);bQuietPhoto=bWas;bQuietWhere=false;}
 double LastPhotoSubjectMean() const { return PhotoSubjectMean; } // last non-emissive exposure, -1 if no valid region
 // FELT-0212 (s47.photo.LiveFocus, S47PhotoLoop.h (f)): the subject in the raised camera's frame now, by the sources the shutter's frame
 // test reads (the bodies out at night, the drawn strange things, the light over the land, the lights in the sky): the largest legible one
 // in the clear, its size, distance, place in the frame, and whether it is watching or coming as GradeNow judges. False with none. Const:
 // asks the world (a few line traces) and changes nothing; the photo lab asks it four times a second while the camera is up.
 bool LiveSubject(S47PhotoLoop::FGradeIn& Out) const;
 // FELT-0212 (s47.photo.ShutterFeel): what the last free frame ShotId caught, as TagPhoto and Photo judged it (Empty for another frame),
 // and whether it was a hot frame.
 S47PhotoLoop::EShot ShutterResult(const FString& ShotId,bool& bOutHot) const;

 const TArray<FS47FreeformObservation>& Observations() const { return FieldObservations; }
 // The live event's print, and the one waiting to be developed and registered.
 bool HoldsPhoto(const FString& Id) const { return Id==PhotoId||Id==TaggedShot; }
 // STRIKE-FIELD-20261116 (its test): what the last photograph tagged was tagged as, if ShotId is that photograph.
 bool TaggedFor(const FString& ShotId,FString& OutIncident) const { if(ShotId.IsEmpty()||ShotId!=TaggedShot)return false; OutIncident=TaggedIncident; return true; }
 void RetainObservation(const FS47FreeformObservation& Observation);

 const FString& ActiveEvent() const { return Event; }
 const FString& EventId() const { return Event; }
 // DALE-PLACES-20261124: the event under way in this scene near the player (or seen), or the Alderete barn's mission at its farm:
 // its id and a key for this one time of it. False: nothing (S47DalePlaces::LiveNow).
 bool LiveHere(double Radius,FString& OutId,FString& OutKey) const;
 // SCEN-ARRAYORBS-20261121 (S47ArrayOrbs.h, S47ArrayOrbsPlay.cpp): scenario A over the antennas, its state, and what the world reads of
 // it now: S-02 or S-03 dropping out on the receiver (the array PC's NO SIGNAL), their cabinets' pilots dark in step, the light over the
 // truck (three-space, and how much of it shows). For its game test (-S47ArrayOrbsTest): its rules live outside a real game, the place
 // (empty: the seed's), the evenings already seen, a visit started now, the close pass asked for now.
 const FS47ArrayOrbs& ArrayOrbs() const{return AOrbs;}
 FString ArrayOrbsPlace() const;
 bool ArrayOrbsDropout(const FString& Dish) const{return bAOrbsVisit&&AOrbsDrop!=0&&Dish==FS47ArrayOrbs::DishOf(AOrbsDrop);}
 bool ArrayOrbsPilotDark(const FString& Dish) const{return ArrayOrbsDropout(Dish);}
 bool ArrayOrbsTruck(FVector& OutAt,double& OutShow) const;
 bool ArrayOrbsVisit() const{return bAOrbsVisit;}
 void DevArrayOrbs(const FString& Place,int32 Evenings){bAOrbsTest=true;AOrbsPlace=Place;AOrbs.Reset();AOrbs.TestEvenings(Evenings);}
 bool DevArrayOrbsVisit();
 // TOM-1127-22 (s47.spine.Weeks24b, S47SpineBeats.h): a beat of the night spine asks for a visit as the schedule asks (not forced: every
 // rule of Eligible holds, and SpineVisitRefusal's): dusk_orb over the array (bOverTruck: with the scenario's light over the truck in the
 // yard, for that visit only), or farm_lights over OverPlace (through the place draw's own filter for lights seen from here, with no
 // walkie tip: the player is standing there). False: refused for now.
 bool SpineVisit(const FString& Id,const FString& OverPlace,bool bOverTruck=false);
 // What of the Director's own rules refuses such a visit tonight, wherever the player is (nullptr: none does): held, the first shift, a
 // visit, a taking or the week's case on the ground, a mission's slot or its place, the month's first days; farm_lights' cooldown and
 // once a day, the big night's lights; dusk_orb's calm night and the crew's eyes kept away (S47AlienAgenda::EyesKeep). The spine opens
 // a beat, shows its row and books its miss only while this is nullptr.
 // From (road metres): where the beat waits for the player; farm_lights is then also refused when OverPlace is not 250 to 1600 m from
 // there, the draw's own distance for lights seen from here (PickLightPlace).
 static constexpr double SpineLightsMinM=250.,SpineLightsMaxM=1600.; // PickLightPlace's farm_lights distances
 const TCHAR* SpineVisitRefusal(const FString& Id,const FString& OverPlace,const FVector2D* From=nullptr) const;
 FString StageName() const { return FString::Printf(TEXT("phase%d"),Stage); }
 bool CancelForTest();
 void TestKeepGroup(){bTestKeepGroup=true;}
 int32 EventStage() const { return Stage; }
 double EventAge() const { return Age; }
 FVector EventAnchor() const { return Anchor; }
 // close_pass: where the craft is on its line over the station now (S47Omen reads it; the gear and the animals feel it there).
 FVector ClosePassNow() const;
 // The event's anchor is in the area the player is in now (its scene, the town's two as one).
 bool AnchorHere() const { return SameScene(); }
 // MILITARY-20261108: a landing_trace whose ground the military went over first (S47Visitors::Cleared, the night its place was
 // used): no marks, no fragment and nothing for the counter. The event ends at the next step, the raked circle where it lay.
 bool TraceRaked() const;
 bool PhysicalObjectPresented() const; // actual component visibility: physical props/sky, including scene and adopted ancestors
 FString Status() const;
 static TArray<FString> EventIds();
 static TArray<FString> CatalogIds() { return EventIds(); }
 static bool SelfTest(TArray<FString>& Lines);
 // FELT-WEEK1-20261114 (→ M1, M3): the lights tip and the night watch on one night. Hours on the shift's clock (25.5 is 01:30).
 // A tip that would come at At inside [watch up - 45 min, suggested + 10 min] waits until five minutes after that (02:20 at the
 // earliest); one that would then pass its own latest hour (LightsLatest) returns -1: it comes the next night lights can. Outside the
 // window At comes back unchanged. Pure: only called while the night's watch is still to be worked.
 static constexpr double LightsLatest=26.5;
 static double HoldLightsForWatch(double At,double WatchUp,double WatchSuggested);
private:
 struct FEffects;
 FS47DuskOrb DuskOrb;
 TUniquePtr<FEffects> Effects;
 TUniquePtr<FS47Missions> Missions;
 US47Main* M=nullptr;
 bool bEnabled=false,bApplied=false,bEffectsApplied=false,bChoiceStored=false,bSeen=false,bPhoto=false,bControlled=false,bCompared=false;
 // Started by Force: a test fixture, which keeps the older life of an event across a change of area. Never in a real game.
 bool bForcedEvent=false,bTestSaveFails=false;
 bool bFeltForced=false; // FELT-EVENTS-20261204: the event under way was started forced (Start(Id, true), also TestBegin, which clears bForcedEvent); saved "feltForced" (old saves: false)
 // A fault lives in the equipment, not in Event. Its finding is written when the equipment says it is mended.
 bool bOwedArray=false,bOwedFeeder=false;
 void StepOwed();
 void StepBarn(); // LOOP-R4C
 double LightsBegan=-1;bool LightsHeldSaid=false; // EVENTS-WAIT-20261127: the clock the low lights were rung in (not saved: a Continue lets them go at their time)
 // LIGHTS-WITHDRAW-20261204 (s47.lights.Withdraw): the game clock the low lights were first up on the player's ground and not held for him
 // (-1 none yet), and whether they went up for their time, not for the player coming near (not saved: a Continue counts again)
 double LightsShownClock=-1;bool bLightsWithdrew=false;
 double BarnFrom=-1; // LOOP-R4C: the clock farm_lights began, until the barn has been heard (not saved: a reload lets it go)
 // LOOP-R10B: the barn heard (its clock, -1 none), where its door is (SARO), and whether the player went to it; saved ("barnWatch").
 double BarnHeardAt=-1;FVector BarnDoorAt=FVector::ZeroVector;bool bBarnMet=false;
 void ArmBarn(bool bHiveMark=false); // bHiveMark (HOOK-WAITS-20261203): the Hive's mark under the barn's marks, when they are laid
 // LOOP-R10B: the day service_door_open opened the door, and the pending threat night before the open door drew one (-1: it drew
 // none); saved ("serviceDoorDay", "serviceDoorPrev").
 int32 ServiceDoorDay=0,ServiceDoorPrev=-1;
 FString Event,PhotoId,Scene,IncidentId,TaggedShot,LightPlace,NextLightPlace;
 FString ReportWitnessed; // TOM-REPORTED-20261117: the place the last reported lights were seen at (saved "reportSeen")
 // The event's place from the list, saved; and the one F10 asked for next, not saved.
 FString PlaceId,NextPlace;
 // Lights seen from here (farm_lights) or heard of (town_lights): one draw from the list for either (Tom, 8 November).
 // bFixture: started by Force alone, as the older tests are: on the ground the player is on, where they can be seen.
 FString PickLightPlace(const FString& Id,bool bFixture=false) const;
 // HOOK-WAITS-20261203 (S47Crosstalk.h, s47.hive.HookWaits): the lights on now are tonight's lure's hook over the place it pointed at.
 // bLureLights: these lights were brought over the lure's place when they started (only those wait and mark for it; saved "lureLights").
 bool LureHoldsHere() const;
 bool bLureLights=false;
 // Marked ground and a fragment: open ground within reach, in the area the player is in. False: none.
 bool PickTrace(FString& OutPlace,FVector& OutAt,bool bForced=false) const;
 bool bTracePlaced=false;
 // The low lights' visit: which antennas it is over (ARRAY-ORBS). The shift from the first spot is in Anchor, saved.
 FString OrbPair;
 void OrbSite(int32 Seed,FVector2D& OutShift,FString& OutPair) const;
 void OrbSawPlayer(); // AGENDA2-EYES-20261124: the low lights fled from the player: seen by the crew's eyes (attention, S47AlienAgenda::EyesSeen)
 FString TaggedIncident,TaggedTitle;
 bool bTaggedLamps=false;
 int32 IncidentSerial=0;
 FBox2D TaggedRegion = FBox2D(ForceInit); // transient projection of the photographed native component
 double TaggedQuality=0,PhotoSubjectMean=-1;
 struct FPendingOrd { FString SourceId; FBox2D Bounds=FBox2D(ForceInit); bool bLit=false; };
 TArray<FPendingOrd> PendingOrds;
 FString PendingOrdShot;
 bool bQuietPhoto=false,bQuietWhere=false; // TRAIL-CAM-20261114: PhotoQuiet
 FString ShutterShot; uint8 ShutterKind=0; bool bShutterHot=false; // FELT-0212: the last free frame's result (not saved)
 FVector2D QuietWhere=FVector2D::ZeroVector;
 TArray<FPhotoClaim> Claims;
 // SHUTTER-QUIET-20261120: frames too dark to make out, newest last (saved as "photoDark", only when there are any; none in an older save)
 static constexpr int32 MostDark=24;
 TArray<FString> DarkShots;
 FString PhotoControlFocus; // Presentation preference only; never evidence or payment.
 bool PhotoControlOriginalAvailable(const FPhotoClaim& Claim) const;
 TArray<FS47FreeformObservation> FieldObservations;
 void ObserveVisitor(const FVector& At,bool bHeard=false);
 int32 SkyLeft=0; // the day's lights in the distance and quiet ground: their own pot, not spent by the day's instruments
 int32 Stage=0,Variant=0,SeenDay=0,MinorLeft=0,MinorBudget=0,InvestLeft=0,ThreatRollDay=0,MajorRollDay=0,LastThreatDay=0,LastMajorDay=-3;
 int32 PendingThreatNight=0,PendingMajorNight=0,LightRollDay=0,PendingLightNight=0;
 int32 DangerNight=0,DangerCount=0;
 // When tonight's lights are due, in hours from the night's own midday (25.5 is 01:30). 0: as soon as they can.
 double LightAfter=0;
 // FELT-WEEK1-20261114: a lights tip held past its latest hour for the night watch: the next night that can draw lights has them.
 bool bLightOwed=false;
 bool HoldLightsTonight();
 // A figure at the base, and one at the remote feeder or array cabinet: each its own night's draw. The second waits for
 // the player to come to that place, however long the night lasts.
 int32 ObserverRollDay=0,PendingObserverNight=0,SiteRollDay=0,PendingSiteNight=0;
 // TOM-0112-20261201: the site's night came only by the presence lift away from SARO: the feeder may take it, the array cabinet not.
 bool bSiteFeederOnly=false;
 double SiteCheckAt=0;
 // A night's mystery: one draw a night until its case has opened. Started by the player being at either place once the
 // drawn hour has passed. A short notice, then what was found is kept, and the other place stays worth a look until noon.
 int32 MysteryRollDay=0,PendingMysteryNight=0,MysterySeen=0,MysteryClue=-1;
 double MysteryAfter=0,MysteryClearAt=0,MysteryAge=0;
 float MysteryDice=-1;
 float CarDice=-1;
 bool bCarLight=false,bCarTaken=false;
 int32 CarStage=0; // 0 not yet, 1 the light is on, 2 it has gone
 double CarLightClock=-1;
 bool StepCarLight(double Duration);
 static constexpr double MysteryNoticeSeconds=6;
 void StepMystery(double Dt);
 int32 MysteryClueHere() const;
 bool MysteryQuiet() const;
 void NoticeMystery(int32 Clue,bool bFirst);
 // Tests: override the dice for every night's draw (-1: none), force the lights' draw and its hour (-1: none), and run
 // the scheduler's active-time clock faster to match a test's faster world clock (1: none).
 float TestDice=-1;
 double TestLightAfter=-1,TestScale=1,TestPace=1;
 bool bTestHush=false;
 // The first shift was on at the last tick (Step): its end gives the scheduler an ordinary interval before its first draw.
 bool bWasFirstShift=false;
 bool bEveningTold=false; // D45-20261110: EveningLightsLine's toast said in this sitting (a Continue in the evening says it again)
 double EveningSeenAt=-1; // LOOP-R3A-20261116: ActiveTime the line first held; its toast waits EveningGap after that (the first shift's close is up then)
 void RollTonight(int32 Day);
 bool SameScene() const;
 double OrbFleeAge=-1; // running, not saved: a Continue finds the lights where their route puts them
 // FELT-EVENTS-20261204 (s47.events.Felt, S47FeltEvents.h): what makes the station's scene events noticed. Running, not saved: a Continue
 // takes the player's place again for the lights and shows the figure again from the start.
 struct FFelt
 {
  FString Event;                                  // the event this belongs to (cleared when another starts)
  FVector OrbEye=FVector::ZeroVector;bool bOrbEye=false,bOrbHeld=false,bOrbLogged=false; // dusk_orb: where the player's eyes were when the lights came
  int32 Steps=0;bool bRoofLogged=false;           // roof_steps: steps heard so far
  double FigAge=-1,FigSeen=0;bool bFigTried=false,bFigLamp=false,bFigLogged=false,bFar=false;FVector FigAt=FVector::ZeroVector; // observer
 };
 FFelt Felt;
 TSharedPtr<class FS47CardSilhouette> FeltFigure; // the observer's far figure (made once per web)
 TWeakObjectPtr<class AS47Web> FeltFigureWeb;     // the web it was made under (a rebuilt web: made again)
 FVector FeltOrb(const FVector& Drawn,int32 Index)const;
 void StepFelt(double Dt);
 void FeltRoofStep(FVector& StepAt,float& Gain,float& Lp);
 // The observer's far figure: true while it has the event this frame (the old Stage 0 waits); bOutFinish: done, finish now.
 bool StepFeltObserver(double Dt,bool& bOutFinish);
 void HideFeltFigure();
 double OrbSeenCheck=0; // DALE-ORBHINT-20261124: the next look whether the lights are in sight, for Dale (every half second)
 bool bTestOrbNight=false;
 int32 OrbLightProbe=0;
 int32 OrbStopLogged[FS47DuskOrb::Count]={-1,-1,-1};
 double Age=0,ActiveTime=0,NextAt=90,RestUntil=0,SoundAt=0,LastPhotoAt=-10;
 double SkyPrelude=0,SkyCutSag=45,SkyCutAfter=75;bool bSkyCut=false,bSkyCutNext=false; // not saved: see FS47FreeformSession::SkyCutBegin
 bool bSpineLight=false; // LIGHTS-ONE-20261203: an authored visit starting (the spine's, the array orbs' flat): Eligible lets it past the night's light act; not saved
 FVector Anchor=FVector::ZeroVector;
 // PEAK-COMES-20261204: the event under way is the Peak's (bPeakAct; bPeakLights: the lights held over PeakGround; saved "peak", "peakGround")
 bool bPeakAct=false,bPeakLights=false,bPeakNext=false;FVector PeakGround=FVector::ZeroVector,PeakNextGround=FVector::ZeroVector;double PeakNextLift=25;
 FRandomStream Random;
 TMap<FString,int32> LastDays;
 S47J::FObj GroupRestore;
 FString ReactiveRoom;
 int32 ReactiveSerial=0;
 double ReactiveAge=0,ReactiveOffClock=0,ReactiveOnClock=0;
 bool bReactiveLeft=false,bReactiveApplied=false,bReactiveInspected=false;
 bool ReactiveValid() const;
 bool ReactiveReady() const;
 void StepReactive(double Dt);
 bool Start(const FString& Id,bool bForced);
 // At: the clock to ask about, for a rest that would wake then. Negative: now.
 bool Eligible(const FString& Id,bool bForced,double At=-1) const;
 bool RollNightChoice(int32 Day,int32 FirstDay,float Chance,int32& RolledDay,int32& PendingNight);
 bool ExpireNightChoices(int32 Day,bool bNight);
 bool StartPendingNightChoice(const FString& Id,int32 Day,int32& PendingNight);
 void Apply();
 void Draw();
 void Finish(bool bEvidence,const FString& Text=FString());
 void Changed();
 bool Near(const FVector& At,double Range) const;
 bool InView(const FVector& At,double Range=120) const;
 bool Night() const;
 void StepGroup(double Dt);
 bool bTestKeepGroup=false; // A test that stops the planner still needs the bodies to walk.
 // SCEN-ARRAYORBS-20261121 (S47ArrayOrbsPlay.cpp): the scenario's state (saved "arrayOrbs"), the place the test gave it, its rules live
 // for the test; bAOrbsVisit while the event up is one of its visits (not saved: a Continue ends a visit as the dusk orb's own), whether
 // the player was out on the ground while it was up, the drop-out now, the tries for Earl's line and the close pass, the first drop-out told.
 FS47ArrayOrbs AOrbs;
 FString AOrbsPlace;
 bool bAOrbsTest=false,bAOrbsVisit=false,bAOrbsWasOut=false,bAOrbsTruck=false,bAOrbsTold=false,bAOrbsPass=false;
 // TOM-1127-22 (s47.spine.Weeks24b): the incident of the spine's own visit (saved "spineIncident"), and whether it has the light over
 // the truck ("spineTruck"): ArrayOrbsTruck shows it for that incident only, as long as it runs; the walkie tip is not sent for it.
 FString SpineIncident;
 bool bSpineOverTruck=false;
 bool bSpinePickSaid=false; // the place draw's refusal of the spine's lights logged once (not saved)
 int32 AOrbsDrop=0,AOrbsLights=0;
 double AOrbsCallTry=0,AOrbsPassTry=0,AOrbsVisitClock=-1;
 // M1-ORBS-NIGHT-20261122: the owed visit's next try, the night its tries are counted for and how many there were (not saved).
 double AOrbsOwedTry=0;int32 AOrbsTriesNight=0,AOrbsTries=0;
 bool ArrayOrbsHoldsDusk() const; // the Director's own dusk visit is held tonight (the night before the scenario's first)
 bool ArrayOrbsLive() const;
 // At the start of a dusk_orb (or the flat's low lights): whether this visit is the scenario's, and where it hangs (Start's Anchor).
 bool ArrayOrbsTake(const FString& Id);
 void ArrayOrbsSite(FVector2D& InOutShift,bool& bInOutHome,FString& InOutPair);
 void ArrayOrbsEnded();
 void StepArrayOrbs(double Dt);
 // The flat north's evening: the low lights over land:flat_north in place of the dusk orb's visit (true: started).
 bool StartArrayOrbsFlat(bool bOwed=false);
};
