#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"
#include "S47VisitAttention.h"
#include "S47RuleBreak.h"
#include "S47IdleLure.h"
#include "S47FieldChase.h"
#include "S47NightTiers.h"
#include "S47HoofPrints.h"
#include "S47TallOne.h"
#include "S47PaleOne.h"
#include "S47HiveMark.h"
#include "UObject/StrongObjectPtr.h"
class US47Main;
class AS47Web;
class FS47FreeformSession;
class UStaticMeshComponent;
class UPrimitiveComponent;
class ULocalFogVolumeComponent;
class UDecalComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTexture2D;
class UNiagaraComponent;
struct FS47EventPlace;
struct FS47Truck;
enum class ES47Clip : uint8;
namespace S47Cast{struct FGround;}

// Freeform only: what the lights leave behind until the next morning, at the farm or a place in town. Pressed
// ground, a low local haze and an occasional sound from that spot; looking closer keeps a field record.
// GROUND-FX-20261203 (s47.hive.GroundFx): the site's decals for the four, their instances, the shared maps (held strongly: only the
// instances point at them, and week 4's char takes them off) and the Niagara pieces. Reset with the scene; Build adds four of each.
struct FS47GroundFxParts
{
 TArray<TWeakObjectPtr<UDecalComponent>> FxPrint,FxHalo; TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> FxPrintMid,FxHaloMid;
 TStrongObjectPtr<UObject> FxDecalMat,FxWhite,FxFlat,FxDustOrh; bool bFxChar=false; // (the maps are UTexture2D)
 TStrongObjectPtr<UObject> FxSoilColor,FxSoilNormal,FxSoilOrh; // GROUND-FX2-20261203: the FAB soil scan (S47HiveMark::GroundFxSoilColor ..)
 uint32 FxKey[4]={}; bool bFxUsed[4]={}; bool bFxScorchLaid[4]={};
 TWeakObjectPtr<UNiagaraComponent> FxDust,FxEmber; bool bFxNiagaraTried=false;
 /** Back to nothing made (a new scene: the old one's pieces went with it). */
 void Reset();
 /** One mark's two decals and their instances, in order. */
 void AddMark(UDecalComponent* Print,UMaterialInstanceDynamic* PrintMid,UDecalComponent* Halo,UMaterialInstanceDynamic* HaloMid);
 /** Exactly four of each: the decals can be drawn. */
 bool Whole() const;
 int32 Count() const { return FxPrint.Num() + FxHalo.Num() + FxPrintMid.Num() + FxHaloMid.Num(); }
 /** The soil scan's three maps are held (the imprint and the dust are dirt, not a flat colour). */
 bool Soil() const { return FxSoilColor.IsValid() && FxSoilNormal.IsValid() && FxSoilOrh.IsValid(); }
};

class FS47FarmSite
{
public:
 explicit FS47FarmSite(US47Main* Main):M(Main){}
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;
 void ArmFarm(double Clock);
 // LOOP-R10B: the barn heard after the farm's lights: the marks by its door (Door, SARO's frame), and something waiting at them
 // (a site_visit for whoever walks out there in their hours), unless a taking has just been. False: a visit is under way; nothing moved.
 bool ArmBarn(double Clock,const FVector& Door);
 // Finds open ground beside Point, so the marks are never inside the building they name.
 void Arm(double Clock,const FString& InPlace,const FString& InTitle,const FString& InArea,const FVector& Point);
 // HIVE-MARK2-20261203 (s47.hive.MarkWorld; TOTAL-PAKKE.md 2.4 G): the next Arm lays its first four marks as the Hive's mark (Mk, the
 // caller's S47HiveMark::For; nothing when not shown): three on the arc at equal steps and the fourth too near and to the side, week 3
 // the fourth first, 28-29 the fourth's place empty; week 4 (bOnPlayer) the fourth at Own (under the parked truck or where the player
 // stood) when it is near. Used by that Arm only; any other Arm lies as before.
 void MarkNext(const S47HiveMark::FMark& Mk,const FVector& Own,bool bOwn){NextMk=Mk;NextOwn=Own;bNextOwn=bOwn;bNextMk=true;}
 // HIVE-MARK3-20261203 (s47.hive.MarkRest; TOTAL-PAKKE.md 2.4 G, 8.4): the Hive's own fresh marks at a week-3 lure's place, laid at the
 // catch before anything lands: armed as Arm does, but with nothing coming to them and no second report (the act is what comes). Only
 // on a site with nothing standing (S47HiveMark::FreshMayArm: not armed, raked, a week case's or a landing's, nor a field visit). A later
 // Arm at the same place (the landing) keeps their layout (S47HiveMark::FreshKept). Saved ("hmFresh"). False: not laid.
 bool ArmFresh(double Clock,const FString& InPlace,const FString& InTitle,const FString& InArea,const FVector& Point);
 // The fresh marks stand at this place (the arrival reads them as the marks it found).
 bool FreshAt(const FString& InPlace) const;
 // CASE-HONEST-20261203 (s47.case.Honest): the marks standing now are the Hive's (its fresh marks, or laid as its mark); not a field visit.
 bool HiveMarked() const{return ClearAt>0&&!bField&&!Raked()&&(bHiveFresh||CurMk.bShow);} // (CurMk is set anew at each Arm; ClearAt 0 once they clear)
 // HIVE-NEXT-20261203 (s47.hive.LandOnFresh): where the fresh marks stand now (their place, area and middle, three-space); false: none.
 bool FreshSpot(FString& OutPlace,FString& OutArea,FVector& OutMiddle) const;
 // ... and nothing stands within NeedM of their middle (walls, props: the arming's own open-ground traces, in the area shown; another
 // area's ground is not loaded and is taken as it was laid).
 bool FreshClear(double NeedM) const;
 bool Use();
 FString Label() const;
 bool Armed() const{return ClearAt>0;}
 // MILITARY-20261108: the marks' night was gone over in the morning (S47Visitors::Cleared): no marks, nothing to read, no flake.
 bool Raked() const;
 // Whether a body is coming or here at this site, so that spawning may use the open ground round the player.
 bool VisitWantsGround() const{return Visit>=1&&Visit<=3;}
 int32 VisitStage() const{return Visit;}
 // The quiet before it: the night's own sounds stop a few seconds ahead of the warning, and stay stopped.
 bool VisitHushed() const{return VisitWantsGround()||(Visit==0&&VisitDwell>5);}
 // The warning has no body yet: what a radio breaks up on is the place itself.
 TOptional<FVector> VisitWarningAt() const{return Visit==1?TOptional<FVector>(Middle+FVector(0,1,0)):TOptional<FVector>();}
 // Test: a visit now, past the dice. The player counts as noticed whatever they do, for the tests of what happens if it reaches them.
 void TestVisit(int32 Who=0){Visit=1;VisitAge=0;VisitUntil=0;bVisitSeen=false;bVisitTaken=false;VisitWho=Who;bTestNoticed=true;bTestSpotted=false;}
 int32 VisitKind() const{return VisitWho;}
 // EVIDENCE-DOSSIER slice 2 (14 November): who came to these marks, when a visit's body was out at them (0 the small ones, 1 the
 // crab, 2 the tall one; -1 nobody known, or marks laid since). The counter over them reads by it (S47Dossier::GeigerFactor), and by
 // daylight its prints are among them (PrintsText). Saved with the marks ("marksBy", "marksByNight").
 int32 MarksBy() const;
 int32 MarksByNight() const{return MarksWhoNight;}
 static FString PrintsText(int32 Who); // one sentence, a leading space; empty for nobody
 // EVIDENCE-DOSSIER slice 3 (REVIEW 14 Nov): the lamp raised this frame (off the frame before, on now); Was is the lamp as it was, and
 // is taken every frame (Step, before anything returns early), so that a lamp raised a while ago never reads as raised now.
 static bool LampRaised(bool bOnNow,bool& bWas){const bool bUp=bOnNow&&!bWas;bWas=bOnNow;return bUp;}
 bool BodyOut() const{return bBodyOut;}
 // Marks that will still be there at this clock, with a visit still to come.
 bool WillStandAt(double Clock) const{return (Visit==0||bFalseCall)&&ClearAt>Clock&&Clock>=CalmUntil;}
 // The second report, on the set if the player has it. False: no marks to report.
 bool WakeCall();
 bool Nudged() const{return bNudged;}
 // Some second calls lead nowhere: the marks have nothing coming, or on a calm night there are no marks at all.
 bool FalseCall() const{return bFalseCall;}
 static FString SecondCallLine(int32 Index,const FString& About);
 static constexpr int32 SecondCallLines=4;
 // Test: how high the moved body's head is over its feet, -1 when it is not out.
 double VisitHeadHeight() const;
 // Test: the next visit's draw, in place of the dice. Goes through PickWho like any other.
 void TestRollWho(float Roll){TestRoll=Roll;}
 // No body before about two in the morning (Tom, 28 October: the evening is a normal job). Lights and sounds may.
 static bool TheirHours(double Clock);
 // DARK-OUT-20261117: where the player is (FS47FreeformSession::AwayOutdoorsNow), by the full tier of the clock's own night (every week).
 static bool TheirHours(double Clock,bool bAwayOutdoors);
 // VISIT-DAWN-20261113 (play39 m1tour2: a field visit begun at 03:52 on night 9 held the ground through the day and took the
 // player at 20:19 on day 10, so the big night planned for night 10 was slept through): a visit is over by the clock it began
 // on, whatever its own real-second patience says: by the next six in the morning (FS47NightRhythm::EndHour), and never more
 // than MaxVisitHours of the night's own time. A take already lifting or away runs on to its end; one not yet begun lets go.
 static constexpr double MaxVisitHours=3;
 static double VisitDeadline(double StartClock);
 // Who comes: 0 Roswell, 1 crab, 2 tall. The open pasture is where the crab comes; town is mostly the small ones;
 // the tall one keeps to the last of the night. Roll is 0 to 1.
 static int32 PickWho(const FString& InPlace,double Hour,float Roll);
 double VisitBodyDistance() const;
 // Tests: what the body is doing about the lamp and noise, its next lamp draw in place of the dice, and the visit's two clocks.
 const FS47VisitAttention& VisitAttention() const{return Attention;}
 void TestAttentionRoll(float Roll){AttentionRoll=Roll;}
 // Just out of the lamp's reach (FS47VisitAttention::BeamReach): nearer than this the tall one is on its feet.
 static constexpr double SitBeyond=26;
 // Tests: the next tall visit's draw to sit far off, in place of the dice, and the clip the body out now is playing.
 void TestSitRoll(float Roll){SitRoll=Roll;}
 ES47Clip VisitClipNow() const;
 // Test: no hunt and no surprise from the set, so that each reaction can be looked at by itself.
 void TestHoldHunt(){bTestHoldHunt=true;}
 void TestFreshPatience(){VisitPatience=120;}
 double VisitPatienceLeft() const{return VisitPatience;}
 double VisitHuntClock() const{return VisitHunt;}
 // FELT-0212 (s47.farm.HuntFelt; audit 4: «besøksinteresse bygges stille til ett jaktsignal»). A visit's interest builds where it can be
 // heard and seen, in steps: at a quarter, a half and three quarters of the way to its hunt (HuntStep). The small ones: their hunt clock
 // against their temper's HuntAfter; the low one and the tall one: how near they have come (ApproachInterest, 40 m to 10 m) while not
 // yet hunting. Each step once a visit, each stronger: the night goes quiet round the player and the lamp sags (FS47Omen, as the sign
 // near), a step out there nearer each time, the lamp browning out, the place's radio noise, the breath and the pad. The hunt's own
 // cues (SayChase) rumble, shake the view and go first in the queue (S47Felt::DangerThought, s47.ui.DangerPriority). A hunt refused
 // (one a night) is felt too: the steps go off, the night comes back, «It's pulling back.» 0: as before.
 static bool HuntFeltOn();
 static int32 HuntStep(double Interest);
 static double ApproachInterest(double Metres);
 int32 HuntFeltSteps() const{return HuntFelt;}
 // HORROR-LADDER-20261202 (horror critique 12; s47.farm.Aftermath 1): a hunt survived leaves the place wrong for the rest of the night:
 // the crickets do not come back there (a hush on FS47Omen round the place's middle, nothing on the gear), the lamp stutters the next
 // time it is switched on, and on the drive away the truck's radio carries the place's noise for about twenty seconds. Not saved (a
 // Continue finds the night as it was). 0: nothing after, as before. The visit's own ladder (s47.felt.*, S47Rumble.h S47Felt) owns the
 // one ladder while a visit is on here.
 static bool AftermathOn();
 // pure: whether a visit that ended this way leaves the aftermath: this very visit hunted the player (bHunted, set as its hunt began;
 // not a calm visit later the same night, not a visit after a Continue) and did not take them
 static bool AftermathWith(bool bOn,bool bTaken,bool bHunted);
 bool AftermathArmed() const{return AfterNight>0;}
 // pure: how long the night stays wrong after something withdraws (s47.felt.QuietRules: 20 to 40 s by Seed)
 static double WithdrawLinger(uint32 Seed);
 // D48-20261110: the body out now as the camera can see it (its skinned mesh, only while it is drawn), and the marks standing, drawn.
 UPrimitiveComponent* VisitPhotoBody() const;
 TArray<UPrimitiveComponent*> PhotoMarks() const;
 // GROUND-FX3-20261204 (N-12; -S47MarkWorldShots): where the Hive's I'th (0..3) mark lies now, three-space on the ground, when it is laid
 // as the Hive's mark in its line (GroundReads) and is not the gap; also while it is drawn as decals (its wall hidden, so not in PhotoMarks).
 bool HiveMarkAt(int32 I,FVector& OutThree) const;
 // PHOTO-DECAL-MARKS-20261204 (s47.hive.PhotoDecalMarks): the Hive's marks drawn as decals now (walls hidden): a box each (engine cm, the
 // print's extent) and its hidden wall as the part. Nothing with the switch off, the site not shown, or no mark drawn so.
 void PhotoDecalMarks(TArray<FBox>& OutBoxes,TArray<const UPrimitiveComponent*>& OutParts) const;
 TOptional<FVector> VisitBodyEye() const{return bBodyOut?TOptional<FVector>(BodyAt+FVector(0,VisitWho==1?.6:1.9,0)):TOptional<FVector>();}
 // D45-20261110: the body out now walks at the player and is near (13 m), not held back by a lamp: what the music calls being
 // come at (FS47FieldRadio). Standing off, sitting or walking up from far off is not.
 bool VisitBodyComing() const{return bBodyOut&&bBodyComing;}
 // ALIEN-OWNER-20261123 (S47PaleOne.h): the Pale One out now holds its breath while it listens (s47.alien.PaleListen): its rasp is not
 // heard then (FS47FieldRadio gives the body no voice for that while).
 bool VisitBodyHoldsBreath() const{return bBodyOut&&PaleOwned()&&Pale.Listening();}
 // N1110 (N1110-7): the door loop's chase has the player now: the body goes, and how it ends is the loop's (gone, or the taking),
 // so it leaves no record of its own here.
 void YieldToDoors(){if(Visit>=1&&Visit<=3)EndVisit(true);}
 // After being taken, no new visit before this clock.
 void SetCalm(double Until){CalmUntil=Until;}
 // GROUND-FX2-20261203 (-S47MarkWorldShots): the marks' dust settling started now, as the lamp's first fall on them starts it in play.
 // False: no mark drawn as decals or no dust here.
 bool TestGroundDust();
 // NEAR-CONTACT-20261117: a test's or F10's readied visit is forced: past the rhythm's two near-contact refusals (FS47Rhythm::May:
 // first_days, near_rare), on any night and hour; everything else still asks. Spent when a visit begins.
 void TestReadyVisit(){Visit=0;VisitDwell=0;bSiteForced=true;ForcedNight=-1;}
 FVector Centre() const{return Middle;}
 FString FindingId() const;
 // The second look the note asks for: what the marks are by daylight, the morning after. 0 ordinary, 1 undecided, 2 strange;
 // fixed by the game, the place and the day, so looking again never changes it.
 FString DaylightId() const;
 // PLASTER-CAST-20261114 (S47PlasterCast.h): while the marks stand and are drawn (not raked, not a field visit's open ground), one of
 // the nine pressed marks, and the prints of what came to them (MarksBy) in the middle, as ground a cast can be poured in.
 void CastGround(TArray<S47Cast::FGround>& Out) const;
 // FARM-HOOVES-20261118 (PLASTER-CAST: «kuspor mangler»): the Alderete cattle walk the pasture round the farm's marks; their hoof
 // prints (S47HoofPrints) lie in a patch just outside the ring while the marks stand, and are ground a cast can be poured in. The cast
 // reads a cow's hoof: it closes one explanation. Only at the farm (Place "farm"), not for a field visit, not once raked. Pure.
 static bool HoovesFor(const FString& InPlace,bool bInField,bool bIsRaked){return InPlace==TEXT("farm")&&!bInField&&!bIsRaked;}
 static FVector HoofSpot(const FVector& InMiddle){return InMiddle+FVector(7.2,0,1.8);}
 static FString HoofRef(const FString& InFindingId,int32 Night){return InFindingId+FString::Printf(TEXT("_hooves_d%d"),Night);}
 static int32 DaylightRead(int32 Seed,const FString& InPlace,int32 Day);
 static FString DaylightText(int32 Read,bool bFarm);
 static bool ByDaylight(double Clock);
 FString PlaceId() const{return bField?Home.Place:Place;}
 FString PlaceTitle() const{return bField?Home.Title:Title;}
 // A visit with no marks at all: someone on foot, out from under any roof past the station, in their hours (T16-17, 4). Its own
 // draw once a night, once they have been out there a while. The marks somewhere else, if any, stand as they were.
 bool FieldVisit() const{return bField;}
 static constexpr double FieldDwellSeconds=60;
 // Tom, 8 November: out on open ground a dangerous meeting about every second or third night, never the first. The night's
 // chance (FS47NightRhythm::FieldChance) and this much more for each draw out there that came to nothing since the last.
 static constexpr float FieldMissBonus=.15f;
 static float FieldChanceFor(int32 Night,int32 Misses,bool bLit);
 static bool OutOnFoot(const FString& Area,double FromStation,bool bDriving,bool bRoof);
 int32 FieldDrawnNight() const{return FieldNight;}
 // PT-FEEDER-20261109 (d37, Tom: «lights at the remote feeder ... skal det være noe mer?»). A trip out to a reported place always
 // brings something home (HELHETLIG_LOKKE: an empty trip rules a place out or gives a lead). What is there, by the hour of arrival:
 //   always      the arrival record (below), the marks to look closer at, the sound from the place, the haze, the look by daylight
 //   18 to 24    a smell of struck matches over the marks: a hint, explained away by a truck or a fuse
 //   24 to 02    singed grass or scorched brush round the marks; a figure far off past them, if nothing is coming to them
 //   after 02    something dead at the edge of the marks; the figure far off, or the visit (the dice, the rhythm)
 //   morning     what the night left, by daylight
 // The arrival record is kept the first time the player is on foot within ArriveWithin of the marks: a field record in the notebook
 // and a lead in OUT ON THE LAND (FS47FreeformCases::LineForFinding, lights_trace_), and the toast says where the marks are.
 static constexpr double ArriveWithin=30;
 static constexpr int32 ArrivalTiers=4,ArrivalPicks=2; // tiers: 0 hint, 1 glimpse, 2 full, 3 by daylight
 static FString ArrivalKey(const FString& InPlace,int32 Night){return FString::Printf(TEXT("lights_trace_%s_arrive_d%d"),*InPlace,Night);}
 // Hour: the hour of the day (0 to 24) the record is kept at; its time words come from the clock, the tier only picks what is there
 // (CRIT9). Under 0: the tier's own word (the self-tests).
 static FString ArrivalText(int32 Tier,int32 Pick,const FString& InTitle,double Hour=-1);
 static FString ArrivalWhen(int32 Tier,double Hour);
 static FString ArrivalToast(int32 Tier);
 // The night the marks were made (they clear at the next noon), 0 with none.
 int32 SiteNight() const;
 // The report on tonight's note is done (FS47FreeformDirector::ReportDone): the player has been there and found something (the
 // arrival record, the marks looked at, the daylight look), or found the place gone over and empty.
 bool Checked() const;
 static bool CheckedIn(const FS47FreeformSession& F,const FString& InPlace,int32 Night,bool bEmpty);
 // The big night owns its night (FS47Happenings::BigOwns): marks standing tonight stay what they are, a record to find, but nothing
 // more comes to them, no second call is made about them and no figure stands past them.
 void YieldTo(const TCHAR* Why);
 bool Yielded() const{return bYielded;}
 // Test: marks standing until Until with a visit still to come, as Arm leaves them, without a world.
 void TestArm(double Until){ClearAt=Until;Visit=0;bNudged=false;bFalseCall=false;bYielded=false;bCheckedEmpty=false;}
 // Test: the next field draw, in place of the game's own.
 // bForced (NEAR-CONTACT-20261117): a test's or F10's, past the two near-contact refusals as TestReadyVisit; the cot's wake is not forced.
 void TestFieldRoll(float Roll,bool bForced=false){FieldRoll=Roll;if(bForced){bFieldForced=true;ForcedNight=-1;}}
 // IDLE-LURE-20261112 (Tom, 12 Nov): the truck left idling near a visit draws its body (S47IdleLure.h). Tests: what it is doing, and
 // its next draw (under FS47IdleLure::IrkChance it strikes the hood when left alone) in place of the dice.
 const FS47IdleLure& IdleLure() const{return Lure;}
 void TestLureRoll(float Roll){LureRoll=Roll;}
 // FIELD-CHASE-20261114 (Tom, 14 November, «Jakt i feltet»; S47FieldChase.h): a body out at a visit knows only what it saw or heard.
 // The low one and the tall one are FieldChase's here; the small ones' hunt is their brain's (FS47RoswellBrain::SearchFor), with the
 // same signs. One chase a night (ChaseNight, saved): a second visit the same night may look at the player but does not hunt them.
 const FS47FieldChase& FieldChase() const{return Chase;}
 int32 ChaseNightNow() const{return ChaseNight;}
 // Test: a visit now whose body has the player in sight as it comes out, with the sign shown, and nothing more: from then on it only
 // knows what it sees and hears (TestVisit's player counts as noticed whatever they do).
 void TestChase(int32 Who){TestVisit(Who);bTestNoticed=false;bTestSpotted=true;}
 // CAMERA-UPGRADES-20261116 (S47CameraKit.h): the camera's flash went off at Eye (three metres) facing Yaw. The body out at a visit
 // that has a clear line to it within S47CameraKit::SeenM knows where the player is at once and hunts, whatever tonight's chase was
 // (the flash is the sign; the take still waits its seconds). True: it saw it. Defined in S47CameraKit.cpp.
 bool FlashSeen(const FVector& Eye,double Yaw);
 // LOOP-R13A (10). Pure: whether the roof over the player ends a visit begun out there (RoofEndsVisit), the barn's own excepted, and whether a take
 // under that roof must wait (the barn before SARO's full hour: the visit ends at the door, nothing taken).
 static bool RoofEnds(double HourOfDay,int32 Night,bool bUnderRoof,bool bDriving,bool bInOwnBarn){return !bInOwnBarn&&S47NightTiers::RoofEndsVisit(HourOfDay,Night,bUnderRoof,bDriving);}
 static bool BarnStopsTake(double HourOfDay,int32 Night,bool bInOwnBarn){return bInOwnBarn&&!S47NightTiers::Allows(ES47Allowed::Full,HourOfDay,Night);}
 // LOOP-R13A (11): week one's owed danger (FS47Rhythm::SlotAtLeast) out on foot: the night's field draw, when it would come to nothing,
 // waits for the slot's county hour (OwedOut, FS47Happenings::SlotOutTonight) and then comes (StepFieldDraw). 0: the dice as always;
 // 1: not yet, the draw is not spent; 2: it comes now. Not when the slot is taken already (bTaken), the player is not away outdoors, or a
 // case holds the place (bHeld: FS47WeekCase::HoldsFarm, FS47WeekCasePost::HoldsPlace; the big night is held before the draw). Pure.
 static int32 OwedField(double NightHour,double OwedOut,bool bOwed,bool bTaken,bool bAway,bool bHeld)
 {if(!bOwed||OwedOut<=0||bTaken||!bAway||bHeld||NightHour>=29.)return 0;return NightHour<OwedOut?1:2;}
 // A field visit that begins while an owed slot is pending (Owed > 0: by its own dice or forced) is the night's danger: the slot is taken.
 static bool OwedTakesSlot(int32 Owed){return Owed>0;}
 // SCEN-WATERTANK-20261121 + SCEN-ARROYO-20261121 (S47MissionTank.h, S47Arroyo.h): a planned visit, a mission's. One at a time: a new plan
 // is refused while a visit, a taking or another plan's visit is under way, and the plan is cleared when its visit ends (PlanEnded
 // says how) or by the next Arm. It asks the rhythm as every visit does (one dangerous meeting a night, the near-contact hours,
 // FS47Taken's gate). Who: 0 the small ones, 1 the low one, 2 the Tall One. The options:
 //  bBreaksRule: lamp off and still does not help against it, learned or not (FS47RuleBreak once this visit, its fair warning kept),
 //   and if it reaches a player still standing there it has seen them (the chase's sign first).
 //  bStages: it comes in short stages (it lowers itself, sprints, slows) and starts further off, in view, so it is seen coming.
 //  bHighSafe: a player up high over it (FS47Arroyo::UpHigh) is not reached: it stops below, circles, and goes.
 //  bSits: the tall one sits at its first spot while the player keeps further off than RiseM (PlannedSitting).
 struct FPlan{int32 Who=-1;bool bBreaksRule=false,bStages=false,bHighSafe=false,bSits=false;double RiseM=0;};
 // At the armed marks (Arm them first): Visit 0, something may come to them, by the plan's own ways.
 bool Plan(const FPlan& P);
 // As a field visit at Spot (the area's x, z: no marks; marks elsewhere stand as they were), named InTitle. Its body is out first at
 // Spot, when that is not in the player's view (after PlannedPopAfter seconds of the warning wherever it is). bForced is a test's.
 // False: refused; nothing changed.
 bool PlannedVisit(const FPlan& P,const FString& InTitle,const FVector& Spot,bool bForced=false);
 // A planned visit is under way (begun, not ended).
 bool HasPlan() const{return PlanNow.Who>=0;}
 bool Planned() const{return bPlanBegan&&PlanNow.Who>=0&&Visit>=1&&Visit<=3;}
 const FPlan& PlanOf() const{return PlanNow;}
 // The planned tall one is out and still sitting (it has not shifted its weight yet).
 bool PlannedSitting() const{return Planned()&&PlanNow.bSits&&bBodyOut&&TallSits();}
 static constexpr double PlannedPopAfter=18;
 // The nearest a planned sitter may let the player come before it rises (d162: inside the lamp's 25 m, so it is plainly seen sitting).
 static constexpr double PlannedRiseMin=12;
 // 0 none yet (or not planned), 1 it went with nothing taken, 2 the player was taken, 3 it gave up below a player up high, 4 it
 // ended before a body showed (driven off, gone under a roof in its warning).
 int32 PlanEnded() const{return PlanEnd;}
 bool PlanBegun() const{return bPlanBegan;}
 bool PlanRuleBroke() const{return bPlanBroke;}
 FVector BodyFeetNow() const{return BodyAt;}
 FS47RuleBreak::EPart RulePart() const{return RuleBreak.Part();}
private:
 FPlan PlanNow;
 int32 PlanEnd=0;
 bool bPlanBegan=false,bPlanHigh=false,bPlanBroke=false;
 double PlanHighFor=0;
 US47Main* M=nullptr;
 TWeakObjectPtr<AS47Web> Scene;
 TSharedPtr<uint8> Life;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Marks,Spots;
 // GROUND-SEEN-20261203 (s47.hive.GroundReads): the first four marks' darkest core, pressed-up rim and dust (or scorch), laid with them
 // when they read as the Hive's mark; bGrPainted: that mark's wall carries the readable look (put back to the old disc when it does not)
 TArray<TWeakObjectPtr<UStaticMeshComponent>> GrCore,GrRim,GrHalo; bool bGrUsed[4]={}; bool bGrPainted[4]={};
 // the ring's turn (in its steps) chosen for the night's marks at GrTurnAt, kept for that night (saved "hmTurn", "hmTurnN"); -1 none yet
 int32 GrTurnK=-1,GrTurnNight=0; FVector GrTurnAt=FVector::ZeroVector;
 // GROUND-FX-20261203 (s47.hive.GroundFx): the four as decals on the ground instead of GroundReads' pieces: each one's imprint and its
 // dust (week 4 a char), their instances and the imprint's maps (remade when the mark's look or turn changes, FxKey); bFxUsed: that
 // mark is drawn so (its cylinder and GroundReads' pieces hidden); all of it in Gfx, reset with the scene (FS47GroundFxParts). The dust
 // settling (once a night a place, when the lamp first falls on the marks; looked for ten times a second) and week 4's ember at the fourth
 // (its week asked once a night).
 FS47GroundFxParts Gfx;
 int32 FxDustNight=-1; FString FxDustPlace; double FxDustAge=-1; int32 FxDustMark=-1; double FxEmberClock=0,FxLookIn=0;
 int32 FxEmberNight=-1; bool bFxEmberWeek=false,bFxEmberSet=false;
 void LayGroundFx(int32 FxI,double FxX,double FxY,double FxZ,double FxA,const S47HiveMark::FGroundLook& FxGl,double FxK);
 void StepGroundFx(double Dt);
 void StopGroundFx();
 bool bHiveFresh=false; // HIVE-MARK3-20261203 (ArmFresh)
 TWeakObjectPtr<UStaticMeshComponent> EarTag; int32 EarNight=0; FString EarPlace; FVector EarAt=FVector::ZeroVector; // HIVE-NEXT-20261203 (s47.hive.EarTag): the tag's piece; the one site it lay at (saved "hmEar", "hmEarPlace", "hmEarAt")
 bool EarHere() const;
 S47HiveMark::FMark NextMk,CurMk; FVector NextOwn=FVector::ZeroVector,CurOwn=FVector::ZeroVector; bool bNextOwn=false,bCurOwn=false,bNextMk=false; // HIVE-MARK2-20261203
 TWeakObjectPtr<ULocalFogVolumeComponent> Haze;
 FS47Obj SpotSaro,SpotRoad;
 FString Place,Title,AreaId;
 FVector Middle=FVector::ZeroVector;
 double ClearAt=0,SoundIn=0;
 // A visit: 0 may come, 1 the warning, 2 it sneaks toward the player, 3 it hunts, 4 over for this site.
 int32 Visit=4;
 double VisitAge=0,VisitDwell=0;
 double VisitUntil=0; // VISIT-DAWN-20261113: the clock this visit is over by; 0 until its first step (not saved: a saved visit is over on Continue)
 bool bVisitSeen=false,bVisitTaken=false;
 int32 VisitRounds=0;
 // LOOP-R13A (10): the marks are the barn's (ArmBarn): its own roof does not end the visit (S47NightTiers::RoofEndsVisit); before
 // SARO's full hour the light stops at its door instead of taking (BarnRoofM: within this of the marks, under a roof, is the barn).
 bool bBarnArmed=false;
 static constexpr double BarnRoofM=30.;
 int32 OwedWaitNight=0;
 double CalmUntil=0;
 int32 VisitWho=0; // 0 Roswell, 1 crab, 2 tall
 // Crab and tall are moved here; the small ones have their own brain.
 // One each, so that each can be given its own model (S47KindBody); VisitBody is the one out now.
 TSharedPtr<struct FS47PaleBody> VisitBody,CrabBody,TallBody;
 FVector BodyAt=FVector::ZeroVector;
 double BodyYaw=0,BodyClock=0;
 static constexpr double ShhWithin=12;
 // The tall one stands where it is for this long, to be found. Nothing comes of it before that: not walking, not its light.
 static constexpr double TallStands=12;
 double ShhLeft=0;
 bool bShhTried=false;
 // The tall one. Stopped dead the first time a lamp finds it; sitting, some visits, while it is too far off for any lamp.
 static constexpr double SitChance=.5;
 double FreezeLeft=0;
 bool bFreezeTried=false,bSitsFar=false,bSatLogged=false;
 // LOOP-R3C-20261116: the flash has held it once this visit (FS47FarmSite::FlashSeen)
 bool bFlashHeld=false;
 // ALIEN-OWNER-20261123 (S47TallOne.h): the Tall One's visit is its one decision owner's, chosen as the visit begins (s47.alien.TallOwner):
 // its waits, seat, freeze, finger, light and reach from what it knows this frame (TallKnow: its senses' clues, or the true reading
 // with s47.alien.Contract 0), and unaware it walks to where the player stood when the visit began (TallDrawn). Off: the fields above.
 FS47TallOne Tall;
 FS47TallOne::FKnow TallKnow;
 FVector TallDrawn=FVector::ZeroVector;
 bool bTallOwned=false,bTallSaidUnseen=false;
 bool TallHolds=false; // ALIEN-GOALS-20261124: its owner holds it now (FS47TallOne::Pursue), for the log's one line
 bool TallOwned() const{return bTallOwned&&VisitWho==2;}
 bool TallSits() const{return TallOwned()?Tall.Sitting():bSitsFar;}
 bool TallFreezeTried() const{return TallOwned()?Tall.TriedFreeze():bFreezeTried;}
 double TallFreezeLeft() const{return TallOwned()?Tall.FreezeSecondsLeft():FreezeLeft;}
 double TallShhLeft() const{return TallOwned()?Tall.ShhSecondsLeft():ShhLeft;}
 FS47TallOne::FKnow TallKnowNow(const FVector& Feet,bool bSeen,const TOptional<FVector>& Heard,FS47FieldChase::EBy By) const;
 // ALIEN-OWNER-20261123 (S47PaleOne.h): the Pale One's visit (kind 1, the low one) is its one decision owner's, chosen as the visit begins
 // (s47.alien.PaleOwner): its light over a roof, its reach and its rush from what it knows this frame (PaleKnow: its senses' clues, or the
 // true reading with s47.alien.Contract 0), unaware it walks to where the player stood when the visit began (PaleDrawn), a flash's hold
 // and its listen where it lost the player are its own. Off: the site's old reads.
 FS47PaleOne Pale;
 FS47PaleOne::FKnow PaleKnow;
 FS47PaleOne::FBodyDo PaleDo;
 FVector PaleDrawn=FVector::ZeroVector;
 bool bPaleOwned=false,bPaleSaidListen=false;
 bool PaleOwned() const{return bPaleOwned&&VisitWho==1;}
 // ANCHOR-FARM-20261203 (S47FarmAnchors.h, s47.anchor.Farm): farm:lamp_edge. At a visit at the farm, the Pale One is put at the edge of
 // the lamp's light (or on the anchor's Stage) as its body comes out and stands still there for S47FarmAnchors::LampWaitS; its head turns
 // only while the player is not looking (S47Gaze), then the visit goes on as always. bLampEdge: chosen as the visit begins; bLampEdgeOn:
 // holding now; LampEdgeBlend: the head's blend back after. LampEdgeDrop: let go (its gaze line) wherever a visit ends or is reset.
 bool bLampEdge=false,bLampEdgeOn=false,bLampEdgeStage=false;
 double LampEdgeT=0,LampEdgeHead=0,LampEdgeBlend=0;
 FVector LampEdgeStage=FVector::ZeroVector;
 void LampEdgeDrop();
 // The hold on the body out now that keeps its attention from stepping: the Tall One's freeze, the Pale One's flash hold, or the site's.
 double HoldLeftNow() const{return TallOwned()?Tall.FreezeSecondsLeft():PaleOwned()?Pale.HeldSecondsLeft():FreezeLeft;}
 // ALIEN-PROFILE-20261123 (S47AlienProfile.h): how long the body out waits before its legs go or its light comes (the Tall One stands
 // to be found, the low one gathers itself): its owner's number, from its card (s47.alien.Profiles), or the site's own on the old path.
 double BodyWaitSeconds() const{return TallOwned()?FS47TallOne::Numbers().WaitSeconds:PaleOwned()?FS47PaleOne::Numbers().WaitSeconds:VisitWho==2?TallStands:1.6;}
 FS47PaleOne::FKnow PaleKnowNow(const FVector& Feet,bool bSeen,const TOptional<FVector>& Heard,FS47FieldChase::EBy By) const;
 // Its listen, stepped once a frame with the chase's cue (None with the chase off); true when it said the player's thought for it, in
 // place of the chase's own line.
 bool StepPaleListen(double Dt,FS47FieldChase::ECue Cue,bool bChaseOn);
 // SCEN-WATERTANK-20261121: a planned field visit's first spot (PlannedVisit); false for a plan at the marks
 bool bPlanAtSpot=false;
 FVector PlanSpot=FVector::ZeroVector;
 float SitRoll=-1;
 bool bBodyOut=false,bBodyComing=false;
 bool bStallSet=false,bNudged=false,bFalseCall=false;
 int32 EmptyTipNight=0;
 bool Hours(double Clock) const;
 // The place on the list these marks are at (S47EventPlaces), and what its ground is: open, stock, town. Null: not on it.
 const FS47EventPlace* PlaceOnList() const;
 bool OpenGround() const;
 FString GroundKind() const;
 struct FHome{FString Place,Title,Area;FVector Middle=FVector::ZeroVector;int32 Visit=4;};
 FHome Home;
 bool bField=false;
 int32 FieldNight=0;
 // Draws out on foot since the last field visit came, saved: each one that came to nothing makes the next likelier.
 int32 FieldMisses=0;
 double FieldDwell=0;int32 FieldHeldNight=0;
 float FieldRoll=-1;
 // NEAR-CONTACT-20261117: a forced site visit (TestReadyVisit) and a forced field visit (TestFieldRoll(.., true)), each its own; for the
 // night they were first seen on (ForcedNight), and let go by Arm (the site's), EndVisit, Begin and the next night (ForcedFor).
 bool bSiteForced=false,bFieldForced=false;int32 ForcedNight=-1;
 void ForcedFor(int32 Night){if(!bSiteForced&&!bFieldForced)return;if(ForcedNight<0)ForcedNight=Night;else if(ForcedNight!=Night){bSiteForced=bFieldForced=false;ForcedNight=-1;}}
 void ClearForced(){bSiteForced=bFieldForced=false;ForcedNight=-1;}
 void StepFieldDraw(double Dt);
 void RestoreHome();
 bool Live() const{return Armed()||bField;}
 // PT-FEEDER-20261109: the arrival record, the place found gone over, and the figure far off past the marks (asked for once).
 bool bYielded=false,bCheckedEmpty=false,bFigureAsked=false;
 double FigureIn=0;
 void StepArrival(double Dist);
 void StepFigure(double Dt,double Dist);
 void StepEmptyTip();
 double HushIn=0;
 float TestRoll=-1,AttentionRoll=-1;
 FS47VisitAttention Attention;
 // IDLE-LURE-20261112: the body at the idling truck. Goal/Face: where the moved body walks and looks this frame instead of the player;
 // RingFrom: the angle round the truck it came to it at; the truck whose frost has the hand in it, and how long it has been driven since.
 FS47IdleLure Lure;
 float LureRoll=-1;
 TOptional<FVector> LureGoal,LureFace;
 FVector LureHood=FVector::ZeroVector; // where it stands to touch the truck (kept for the moment after the stall)
 double LureRingFrom=0,LureNoiseIn=0,LureCoughIn=-1,FrostDriven=0;
 bool bLureLamp=false,bLureHeld=false;
 FS47Truck* FrostTruck=nullptr;
 // Critic 12 Nov: the truck whose lamps the lure dimmed, so that they come back on it when the player gets in or the engine dies
 // (IdleTruckNow is null then). Live: the kept truck while it is still one of the world's (US47World::OwnsTruck), else null.
 FS47Truck* LureLampTruck=nullptr;
 FS47Truck* LiveTruck(FS47Truck* T) const;
 void RestoreLureLamp();
 void StepLure(double Dt);
 void EndLure();
 void StepFrost(double Dt);
 // N1110 (N1110-6): the rule taught (lamp off and still, they pass) and broken once by the Pale One (S47RuleBreak.h); StillHeld: seconds
 // the small one has lost the player so far this visit.
 FS47RuleBreak RuleBreak;
 double StillHeld=0;
 bool bRuleBrokenThisSession=false; // N1110: set at the break, so that a full finding list cannot let it break twice
 // Hunt clock and how long it stays interested. Both slow or quicken with what the player gives it to go on.
 double VisitHunt=0,VisitPatience=120,RadioIn=-1;
 // FELT-0212: the steps of the visit's interest felt so far (HuntStep), and the wait before the next may come
 int32 HuntFelt=0;double HuntFeltWait=0;bool bTakeFeltWas=false;
 void StepHuntFelt(double Dt,double Interest,const FVector& From,const FVector& Feet);
 void WithdrawFelt(const FVector& From,const FVector& Feet);
 // HORROR-LADDER-20261202: the felt step itself; the hush before the last (VisitAge it is due at, -1 none); the aftermath (the night it
 // holds, where, the lamp's next switching on, the drive away), and where the player hid when the hunt let go
 void HuntFeltTell(int32 Step,const FVector& From,const FVector& Feet);
 double HuntHushDue=-1;
 int32 AfterNight=0;FVector AfterAt=FVector::ZeroVector;FString AfterArea;double AfterPostIn=0,AfterLampLeft=-1,AfterRadioLeft=-1;
 TArray<TSharedPtr<class FS47BufferSourceNode>> AfterRadioSrc;TArray<TSharedPtr<class FS47GainNode>> AfterRadioGain; // the drive away's noise, to stop it
 void StopAfterRadio();
 void EndAfterLamp();
 bool bHuntedVisit=false; // this visit hunted the player (its hunt began)
 bool bAfterLamp=false,bAfterLampWas=false,bAfterRadio=false,bAfterDroveWas=false,bHidKnown=false;
 FVector HidAt=FVector::ZeroVector;
 void StepAftermath(double Dt);
 FVector AttentionFeet=FVector::ZeroVector;
 bool bAttentionFeet=false,bWasDriving=false,bWasRunning=false,bTestHoldHunt=false,bTestNoticed=false,bSawTurn=false,bSawSetTurn=false;
 bool bHabitLampWas=false,bHabitLampUp=false; // EVIDENCE-DOSSIER slice 3: the lamp as it was, and raised this frame (LampRaised, every frame)
 int32 RadioSeen=0;
 // FIELD-CHASE-20261114: the chase, the night it last hunted, and what the attention measured this frame for it.
 FS47FieldChase Chase;
 int32 ChaseNight=0;
 double ChaseSignAge=-1e6,ChaseLostFor=0,ChasePace=0,ChaseSaidAt=-1e6;
 bool bChaseDriveStart=false,bBeamOnBody=false,bSmallHunting=false,bSmallSearchSaid=false,bSmallGaveUp=false,bChaseRefused=false,bTestSpotted=false;
 TOptional<FVector> ChaseGoal;
 bool ChaseAllowed() const;
 void SayChase(FS47FieldChase::ECue Cue,FS47FieldChase::EBy By,const FVector& At,bool bThought=true);
 bool ChaseSees(const FVector& Feet,bool& bSeen,TOptional<FVector>& Heard,FS47FieldChase::EBy& By);
 bool PutBody(const FVector& Near);
 void StepBody(double Dt,double Speed);
 void HideBody();
 void SayNudge();
 int32 BodyKind=0; // the kind whose body is out now, whatever VisitWho says
 // EVIDENCE-DOSSIER slice 2: who came to the marks and the night; the animals before a visit, by who comes (FS47AnimalWarn::ForVisit),
 // whether they went, and the dogs' quiet a moment after their barks.
 int32 MarksWho=-1,MarksWhoNight=0,AnimalsWho=-1;
 bool bAnimalsWent=false,bAnimalsTagged=false,bDogsHushed=true;
 void WarnAnimals();
 void StepAnimals(bool bAway);
 void StepVisit(double Dt,double Dist);
 void StepAttention(double Dt,bool bDriving,bool& bNothingToGoOn);
 void LetAttentionGo();
 void EndVisit(bool bTaken);
 bool bBuilt=false,bActive=false,bBound=false,bShown=false;
 bool Build();
 void Show(bool bShow);
 void Layout();
 FS47HoofPrintCards Hooves; // FARM-HOOVES-20261118
 void ShowHooves(bool bShow);
 double GroundAt(double X,double Y,double Z) const;
 bool Here() const;
};
