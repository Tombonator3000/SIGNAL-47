#pragma once
#include "CoreMinimal.h"
#include "S47Grade.h" // SCEN-GRADE-20261122
#include "S47FigureLife.h" // FIGURE-LIFE-20261122
#include "S47CattleGuard.h"
#include "S47Cairn.h"
#include "S47SchoolYard.h"
#include "S47FarSigns.h"
#include "S47ShadowMan.h"
#include "S47Haulroad.h" // SCEN-HAULROAD-20261122
#include "S47Exposed.h"
#include "S47RedHill.h" // SCEN-REDHILL-20261122
#include "S47Json.h"
#include "S47Obj.h"
#include "S47RoswellWorld.h"
#include "S47RoadGlimpse.h"
#include "S47GeigerSurvey.h"
#include "S47HoofPrints.h"
#include "S47Pump.h"
#include "S47ImpactSite.h"
#include "S47Siege.h" // SCEN-SIEGE-20261122
#include "S47CloseEncounter.h"
#include "S47ArcadeWakes.h"
#include "S47SpineBeats.h" // TOM-1127-22 (s47.spine.Weeks24b)
class US47Main;
class AS47Web;
namespace S47SpineWeek1{struct FRow;struct FHeldBy;} // TOM-1127-22: the spine's own rows (S47SpineWeek1.h)
class FS47FreeformDirector;
class FS47AnimalWarn;
class FS47Calm;
class UStaticMeshComponent;
class UPointLightComponent;
class UPrimitiveComponent;
struct FS47PaleBody;
namespace S47Cast{struct FGround;}
struct FS47MapView;
struct FS47RhythmNow;
struct FS47RhythmData;
struct FS47EventPlace;

// M1-REACH-20261121 (S47M1Reach.cpp): the cvar s47.m1.Reach (default 1) holds every change of that round: the background sites told of to a
// player under a roof, the small SARO sounds leaving a pencil mark, wider hours and places for the floor, humour and the AM caller kept as
// night records, room 6 and the blackout seen from afar. 0: all as before.
namespace S47M1{SIGNAL47_API bool Reach();SIGNAL47_API bool Room6Seen();SIGNAL47_API bool WhereIAm();SIGNAL47_API bool SoftGlow();SIGNAL47_API bool FarShade();SIGNAL47_API bool ShadeSeen();SIGNAL47_API bool Lull();SIGNAL47_API bool LullHeard();SIGNAL47_API bool RedrawSite();SIGNAL47_API bool HeardBand();SIGNAL47_API bool RadioWakes();SIGNAL47_API bool UneaseNoticed();SIGNAL47_API bool PowerFelt();SIGNAL47_API int32 PowerSagStage(double T);constexpr double PowerToastDelay=1.5;
 // FIRSTHOUR-20261122: the truck's radio switched on by itself for Secs (the dial lit) and off again after, as unease 6 has it (RadioWakes);
 // true when the set is on now (it was, or it woke). Nothing when there is no radio in the cab.
 SIGNAL47_API bool WakeCarRadio(US47Main* Main,double Secs);} // Room6Seen: M1-ROOM6SEEN-20261122 (cvar s47.m1.Room6Seen, default 1: the lit window of room 6 a blue additive glow card seen from the road, counted as seen only within 700 m, 0 = as d168); SoftGlow: M1-SOFTGLOW-20261122 (cvar s47.m1.SoftGlow, default 1: the town's glow a soft additive dome, 0 = the old ball); FarShade: cvar s47.m1.FarShade, default 1 (the far tall shade's cold fill, 0 = as d166); WhereIAm: M1-WHEREIAM-20261122 (cvar s47.m1.WhereIAm, default 1); Lull: M1-LULL-20261122; PowerFelt: M1-POWERFELT-20261122 (cvar s47.m1.PowerFelt, default 1)

// HUMOR-LATE-20261203 (Tom 3 Dec approved TOTAL-PAKKE.md 5, cut 8): s47.happen.HumorLate 1: the humorous ones only in week one (to night 7)
// and after the thirty nights (31 on); never on nights 8 to 30, nor on the week's case's night (its old exception gone). 0: as before.
namespace S47HumorLate{inline constexpr int32 WeekOneLast=7,MonthLast=30;SIGNAL47_API bool On();SIGNAL47_API bool AllowedWith(bool bOn,int32 Night);SIGNAL47_API bool Allowed(int32 Night);}

// Freeform only (Tom, 8 November: NIGHT31 proposals 1 to 8, and GEIGER). What can happen out in the night, each a real event in the
// night's rhythm (Content/Director/director.json, system "night"): asked of FS47Rhythm before it starts, counted when it does, with
// the rest after a danger. Each leaves something: a record, money, a bearing on the map, or a lead to a place.
//
//   car_dies      on the road at night something goes over; the lights, the dash and the radio die for a few seconds (Levelland).
//   clock_ahead   after such a passing the dash clock runs forty minutes ahead of the station's until morning.
//   cattle_ring   cattle out on the land stand in a ring, every head the same way (toward the last landing, when there is one).
//   cb_stranded   a driver stuck far out calls on the CB: real (pull him out: pay and thanks), an empty rig, or rarely a voice
//                 that is not right. A wrong voice can come back a later night and say something you did (cb_echo, a danger).
//   landing       lights come down out on the land, seen from wherever you stand outside or logged by the array at SARO; a bearing
//                 on the map; out there a scorched ring, four marks, dead beetles and plants.
//   hitchhiker    a woman by the highway asks for a ride with her hand, never answers, and is gone in the mirror (a danger).
//   stranded_rv   a camper far out with every light on and nobody in it; a book, and a chemical smell (a homage, nothing named).
//   humor         at most once a week, never on a night with a danger, never in Story: a pink convertible running at the diner, a
//                 singer by the motel pool, something tall and hairy crossing the road, a small man at the pump who wants water.
//                 Each skips itself when its model is missing.
//   figure_near   on foot out in the dark (a danger, from the second week): a figure on the open ground that is gone when it is seen
//                 and stands nearer the next time, until a light comes down over whoever is still out there (S47Taken).
//   road_glimpse  at the wheel between midnight and two (the glimpse tier), at most once a week: something tall and thin, or low on
//                 four, crosses the highway 60 to 120 m ahead in the lights and is gone before the truck comes up; some nights prints
//                 on the far shoulder the next day (S47RoadGlimpse). The figure on the rise and the one on foot may be Tom's Nordic or
//                 Cosmic (the seed's, when this build has them); Zet stays in the humorous ones.
//
// The build-up (Tom's critics, 8 November): director.json's curve says, week by week, what each level is worth, how likely the
// night's one danger is and how near things come; each night builds toward their hours (draw.at), with the small things first.
// A night's danger is one slot, at an hour in their hours, taken by whichever danger fits where the player is then.
//
// "Seen" is seen (SeenLit): in view and in range, nothing solid between, and light on it. What is far off or in the dark is
// heard, not told: the words on the screen are what the player does, not what they should make of it.
//
// Places come from the place catalogue (FS47EventPlaces, M1-A) through Where(), its one door here; without it, the land's own
// places (FS47Places). Everything that stands out on the land is kept road-local and drawn in whichever area the player is in.
//
// The counter (GEIGER-20261108): built at the SARO bench from tested parts and the tube from the stores (FS47Workshop "geiger",
// FS47Openings "geiger_tube"). It ticks on foot, faster near a landing's ring, marks left by visits and the places a bearing has
// pointed at, and pegs in the middle of a ring. What it reads is shown on its own dial, held up in the lower corner of the view.
class FS47Happenings
{
public:
 explicit FS47Happenings(US47Main* Main);
 ~FS47Happenings();
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;

 // The rhythm's ids, as director.json has them.
 static const TArray<FString>& Ids();
 static bool IsDanger(const FString& Id);
 // On the ground now, or (the clock) running ahead.
 bool Live(const FString& Id) const;
 // The one holding the ground now, empty when none.
 const FString& Ground() const;
 // F10-NORDIC-COSMIC-20261109: the variant the one on the ground was given; for the figures and the crossing, its body ("nordic",
 // "cosmic", "tall", "shadow", "crawler"; empty: the shade). Empty when none is on.
 const FString& LiveVariant() const;
 void FillRhythm(FS47RhythmNow& Out) const;
 // A humorous one happened tonight: nothing dangerous may follow it (Tom: never the same night as a danger).
 bool HumorTonight() const;
 void FillMap(FS47MapView& View) const;
 bool LandingRumorDue(double Clock) const;
 FString LandingRumorLead(double Clock) const;
 // BURST-FOLLOW-20261115 (Tom: «Fikk melding all array moved av seg selv, ingenting skjer videre»): the burst off the main beam sends
 // the player out. From the burst until the noon after it: its place (a FS47Places id), the place's title, the clock it came and its
 // night. The map has a pencil cross there, NOW a row (BurstRow, THE LAND / until noon / unknown), and the place a fresh mark
 // (FS47Places::Use, BurstMark). False when there is none or it has gone cold.
 bool BurstLead(double Clock,FString& OutPlace,FString& OutTitle,double& OutClock,int32& OutNight) const;
 FString BurstRow(double Clock,bool& bOutDone) const;
 static FString BurstMarkKey(int32 Night){return FString::Printf(TEXT("place_burst_d%d"),Night);}
 // The fresh mark at the burst's place, in plain words (pure); and its noon: the first 12:00 after Clock.
 static FString BurstMark(double Az);
 // MAP-DONE-CIRCLES-20261124: the burst of Night has had its mark found at Clock (its circle grey to the 08:00 after). Once.
 void BurstMarkFound(int32 Night,double Clock);
 static double BurstNoon(double Clock){const double Day=FMath::FloorToDouble(Clock/86400.)*86400.;return Clock<Day+12*3600.?Day+12*3600.:Day+36*3600.;}
 // What the dash clock shows: the game's own, or forty minutes ahead after a passing, until the morning.
 static FString DashClock(const US47Main* M,const FString& Usual);
 double DashAhead() const;
 // F10 and tests: start one here and now, past its draw. Variant: real, empty or wrong for cb_stranded; car, singer, crossing or
 // pump for humor; nordic, cosmic or shade for horizon_figure and figure_near; tall, low or a body for road_glimpse. Why: what
 // stopped it.
 bool DevStart(const FString& Id,const FString& Variant,FString& Why);
 // F10 and tests: as the night itself would start it, with every condition asked (only the rhythm's dice and draws left out).
 bool DevTry(const FString& Id,FString& Why){return StartEvent(Id,FString(),false,Why);}
 // PT-FEEDER-20261109: asked for by a place the player has come out to (FS47FarmSite: a figure far off past the marks), with every
 // condition asked as the night itself would ask it: the rhythm, the tier, the player's situation. Why: what stopped it.
 bool Request(const FString& Id,FString& Why){return StartEvent(Id,FString(),false,Why);}
 int32 DangersMet() const{return MetTotal;}
 // SCEN-GRADE-20261122 (S47Grade.h, S47GradePlay.cpp): scenario J on the old grade, its state; for its game test (-S47GradeTest) and F10
 // its night forced (Place empty: the seed's; bAlone: the night kept to it, the test's); where it stands, the figure, the stake and the
 // four holes (road-local; false: not now); GradeHolds: nothing else starts while it stands with the player within FS47Grade::HoldsM of it,
 // nor while the legs are (about to be) held, nor in its test; farther off the night's other things go on.
 const FS47Grade& Grade() const{return QGrade;}
 void DevGrade(const FString& Place,bool bAlone);
 void DevGradeStop();
 FString GradePlace() const;
 bool GradeSpot(double& OutX,double& OutZ) const;
 bool GradeFigure(double& OutX,double& OutZ) const;
 bool GradeStake(double& OutX,double& OutZ) const;
 bool GradeHoles(double& OutX,double& OutZ) const;
 bool GradeHolds() const{return QGrade.Holding()||bGradeAlone||(QGrade.Up()&&GradeNearM<FS47Grade::HoldsM);}
 // SCEN-CATTLEGUARD-20261121 (S47CattleGuard.h, S47CattleGuardPlay.cpp): scenario B at the cattle guard, its state, and for its game test
 // (-S47CattleGuardTest) the place it is at and its rules live outside a real game. Place empty: the seed's.
 const FS47CattleGuard& CattleGuard() const{return CGuard;}
 void DevCattleGuard(const FString& Place){bGuardTest=true;GuardPlace=Place;CGuard.Reset();}
 FString CattleGuardPlace() const;
 // Where the pale strand hangs on the fence past its prints (false: none tonight), road-local x, z.
 bool CattleGuardStrand(double& OutX,double& OutZ) const;
 bool CattleGuardPrints(double& OutX,double& OutZ) const; // its prints on the far shoulder (the roadtracks site), road-local
 // SCEN-READABLE-20261121: for its game test, why the strand is not found from where the player stands now ("" when it would be).
 FString CattleGuardStrandWhy() const;
 // SCEN-READABLE-20261121: a road glimpse under way and in its stop on the crown, turned to the lights (for the test's picture).
 bool RoadGlimpseStanding() const;
 // For a test's log: a prop's parts as drawn (shown, where, how big) and its own beam.
 FString PropWhere(const FString& Kind) const;
 // SCEN-SIEGE-20261122 (S47Siege.h, S47SiegePlay.cpp): scenario L, the siege at the Baca place (nights 34 to 45), its state, and for its game
 // test (-S47SiegeTest) and F10 its place forced (empty: the seed's) and its night a siege's outside a real game. SiegeOpening: an opening of
 // the shelter the player is in (or was last in near the place), three-space: where a figure stands at it and the point it is looked at by.
 // SiegeFigure: where a drawn figure (slot 0 or 1) stands now. SiegeShut/SiegeSetShut: the line shack's window board (0), its door (1, the
 // model's own: read only) and its back door plank (2), as the player's use shuts or opens them.
 const FS47Siege& Siege() const{return SiegeS;}
 void DevSiege(const FString& Place);
 void DevSiegeOff(){bSiegeTest=false;SiegeDevPlace.Empty();SiegeS.Reset();SiegeStop();} // (F10: the game's own again)
 FString SiegePlace() const;
 FS47Siege::EShelter SiegeShelter() const;
 bool SiegeOpening(int32 Opening,FVector& OutFoot,FVector& OutLook) const;
 bool SiegeFigure(int32 Slot,FVector& Out) const;
 bool SiegeShut(int32 Opening) const;
 void SiegeSetShut(int32 Opening,bool bShut);
 // SCEN-CAIRN-20261121 (S47Cairn.h, S47CairnPlay.cpp): scenario E, the man at the cairn, its state, and for its game test
 // (-S47CairnTest) the place it is at and its night forced outside a real game. Place empty: the seed's.
 const FS47Cairn& CairnMan() const{return CMan;}
 void DevCairn(const FString& Place){bCairnTest=true;CairnDevPlace=Place;CMan.Reset();}
 FString CairnPlace() const;
 bool CairnPlaceAt(double& OutX,double& OutZ) const; // road-local, where it is today (the cairn drifts)
 bool CairnFigure(double& OutX,double& OutZ) const;  // where he stands now, road-local (false: he does not)
 // SCEN-SCHOOLYARD-20261121 (S47SchoolYard.h, S47SchoolYardPlay.cpp): scenario D, the small ones in the schoolyard, its state, and for its game
 // test (-S47SchoolYardTest) the place it is at, its night forced and its visit past the near-contact refusals outside a real game. Place empty: the seed's.
 const FS47SchoolYard& SchoolYard() const{return SYard;}
 void DevSchoolYard(const FString& Place,bool bForceVisit){bYardTest=true;YardDevPlace=Place;bYardForceVisit=bForceVisit;SYard.Reset();bYardEnded=YardSawBody=false;YardGroupNight=YardGroupCount=0;YardUp=0;}
 FString SchoolYardPlace() const;
 // Road-local, where its things stand (0 swing, 1 chalk, 2 lamp, 3 bell, 4 prints, 5 bell post); false: this place has not that.
 bool SchoolYardPoint(int32 Which,double& OutX,double& OutZ) const;
 // SCHOOLYARD-APRON-20261122: the same in the world, on what the walker stands on there (SchoolYardWorld); false: not here or no land.
 bool SchoolYardWorldAt(int32 Which,FVector& Out) const;
 bool SchoolYardHolds(int32 Seed,int32 Night) const; // the plain school_swing happening keeps off its nights at the school
 bool SchoolYardSawBody() const{return YardSawBody;}
 int32 SchoolYardGroup() const{return YardGroupCount;}
 // SCEN-PUMP-20261122 (S47Pump.h, S47PumpPlay.cpp): scenario K, the pump at the water, its state; for its game test (-S47PumpTest) and F10 the
 // place forced (empty: the seed's) and its night forced outside a real game (MetNight: as if it had met the player that night, bTook: and
 // carried off the can, for the morning's traces); the water's middle, where it stands now and the can's spot by the gas station's bay
 // door (road-local; false: none).
 const FS47Pump& PumpScene() const{return PumpS;}
 void DevPump(const FString& Place,int32 MetNight=0,bool bTook=false);
 bool PumpTest() const;
 FString PumpPlace() const;
 bool PumpWater(double& OutX,double& OutZ) const;
 bool PumpFigure(double& OutX,double& OutZ) const;
 bool PumpCanSpot(double& OutX,double& OutZ) const;
 // SCEN-SHADOWMAN-20261121 (S47ShadowMan.h, S47ShadowManPlay.cpp): scenario I, the Shadow Man in the Plaza's hall, its state, and for its
 // game test (-S47ShadowManTest) its night forced outside a real game. ShadowFigure: where he stands now, three-space of the town's area
 // (false: he does not). ShadowRoot: the Plaza's frame (false: the building does not stand in this world).
 const FS47ShadowMan& ShadowMan() const{return SMan;}
 void DevShadowMan(){bShadowTest=true;SMan.Reset();}
 // SHADE-SHOTS-20261203 (the picture test -S47ShadeShots=<dir> only, S47ShadeShotsTest.cpp): the Shadow Man's body stood still at Foot
 // (three-space, on the ground) and turned to Face, by the game's own prop and pose (figure_near's "shade": its parts, paint and
 // PoseProp's yaw toward the player). bOld: the shadow crossing's prop ("glimpse_shadow") instead, which the test has made after
 // s47.cryptid.NewShade 0, so that it is the old painted body (ShadePath(): ShadePathFor(false,...)); the other one is hidden. Out: the
 // drawn body's mesh path and its height in metres from its drawn bounds. False (nothing made) without the flag. DevShadeHide puts both away.
 bool DevShadeAt(const FVector& Foot,const FVector& Face,bool bOld,FString& OutMesh,double& OutHeightM);
 void DevShadeHide();
 bool ShadowFigure(FVector& Out) const;
 // D164 view test (S47M1ViewTest.cpp): a far sign forced (0 arroyo, 1 cairn, 2 tank, 3 feed) as if the player at SARO were due it; its source in
 // three-space; whether one runs; the town's glow forced; a road-local point in three-space.
 bool DevFarSign(int32 Kind,FVector& OutSrc,FString& Why);
 bool DevFarRunning() const{return FarRun.Active>=0;}
 bool DevGlowOut(FString& Why){return BeginGlowOut(true,Why);}
 bool DevWorldOf(double RoadX,double RoadZ,FVector& Out) const{return WorldOf(RoadX,RoadZ,Out);}
 // PLAY-1126-08 (-S47CattleRigShots): the drive-out's call heard now, its gate at road RoadX, RoadZ (its circle on the map for today, the
 // call itself not asked again tonight); and what its rig is doing (false: not drawn).
 bool DevDriveOut(double RoadX,double RoadZ,FString& Why);
 bool DevDriveOutRig(FVector& RigAt,double& Yaw,double& Age,bool& bNew) const;
 int32 DevDriveOutSightAsks() const{return DriveOutSightAsks;}
 void DevStopFar(){FarRun.Stop();}
 FString DevNowId() const{return FString::Printf(TEXT("%s/%s age %.1f"),*Now.Id,*Now.Variant,Now.Age);}
 bool ShadowRoot(FVector& OutRoot) const;
 // The Plaza's local metres (x depth into the building, y across; the contract's frame) to the town's three-space, on the hall's floor.
 FVector ShadowWorld(const FVector& Root,const FVector2D& Local) const;
 // SCEN-REDHILL-20261122 (S47RedHill.h, S47RedHillPlay.cpp): scenario M, the red light on the ridge. For its game test (-S47RedHillTest) and
 // F10: the place forced (empty: the seed's), its night forced (bTest: and the night's other events kept off, as the scenario tests do).
 // Where the top is, where the figure and the far point stand now (road-local; the far point in this area's three-space), a stripe's segment.
 const FS47RedHill& RedHill() const{return RHill;}
 void DevRedHill(const FString& Place,bool bTest,int32 StripeOn=0); // StripeOn: the stripe laid on that night (F10's morning line)
 FString RedHillPlace() const;
 bool RedHillTopAt(double& OutX,double& OutZ) const;
 bool RedHillFigure(double& OutX,double& OutZ) const;
 bool RedHillFarAt(FVector& Out) const;
 // SCEN-CE5-20261121 (S47Exposed.h, S47ExposedPlay.cpp): scenario H, the lights that count, and the exposed night it starts with its
 // dread ladder. For the game test (-S47ExposedTest): the place forced (DevCe5, empty: the seed's), the night's rules live outside a
 // real game; what step of the ladder is drawn now (0 none) and where (UE-free three's world point of this area: what to look at).
 const FS47Ce5Lights& Ce5() const{return Ce5L;}
 const FS47Exposed& Exposed() const{return ExN;}
 bool ExposedNow() const;
 void DevCe5(const FString& Place){bCe5Test=true;Ce5DevPlace=Place;Ce5L.Reset();ExN.Reset();ExShown=0;}
 FString Ce5Place() const;
 bool Ce5PlaceAt(double& OutX,double& OutZ) const;
 bool Ce5Figure(double& OutX,double& OutZ) const;
 int32 ExposedShown() const{return bExMorning&&(ExShown==7||ExN.IsDone(7))?7:ExPhase>0?ExShown:0;}
 bool ExposedLit() const{return ExLit;} // the step's thing is lit or shown now (a blink's bright half)
 bool ExposedShownAt(FVector& Out) const{if(ExShown<=0)return false;Out=ExAt;return true;}
 // SCEN-HAULROAD-20261122 (S47Haulroad.h, S47HaulroadPlay.cpp): scenario N, the road for the trucks, its state, and for its game test
 // (-S47HaulroadTest) and F10 its nights forced outside a real game. HaulroadAt: road-local, 0 the pull-off, 1 the den, 2 the trail's end,
 // 3 the post, 4+ where each stood, 10+ each now; HaulroadFigure: where one stands now (Three, this area); HaulroadHood: the middle of
 // the hood of the truck here, on its paint, where its prints are looked for (Three, this area; false in the cab or without a truck).
 const FS47Haulroad& Haulroad() const{return Haul;}
 void DevHaulroad(bool bOn,bool bMet=false); // bMet: as if they had been met once (F10's den line)
 bool HaulroadAt(int32 Which,FVector2D& Out) const;
 bool HaulroadFigure(int32 I,FVector& Out) const;
 bool HaulroadHood(FVector& Out) const;
 // SCEN-N-FIX3-20261122: a scenario's meeting holds the night (J's GradeHolds, the shadow man up, the siege, the red light's meeting,
 // N's HaulHolds): no happening starts on top of it (MayStart), nor FS47Calm's false alarm, whose rhythm rest (90 s) would shut the
 // meeting's room for a danger until long after it is over.
 bool ScenarioHolds() const;
 // The step the test waits on stands where it is drawn now; the step's own clock (main's seconds since it was drawn).
 double ExposedShownFor() const;
 // Whatever is on the ground is over at once; with bSites the lasting ones go too. Test runs only.
 void DevClear(bool bSites);
 // Where a lasting one stands in the area the player is in now (Kind: landing, truck, rv). False: none, or not in this area.
 bool SiteHere(const FString& Kind,FVector& Out) const;
 // Where the one on the ground stands now, in this area (the woman, the car, the singer, the small man, the lights). False: none.
 bool LiveAt(FVector& Out) const;
 bool HasSite(const FString& Kind) const;
 // A danger the player has met, while it lasts (FS47Stress, the Director's RestBlock): why there is no lying down now. Empty: none.
 FString RestBlock() const;
 // The one on the ground is a danger whose light may take the player: being taken is that same meeting (S47Taken, FS47Rhythm).
 bool HoldsTaking() const;
 // FF-FARM-MISSING-TIME-01: the siege's own taking is under way (it puts the player on the porch itself when it is over: FS47Taken leaves
 // the waking place to it).
 bool SiegeTakes() const{return bSiegeTaking;}
 // ARCADE-WAKES-20261122 (S47ArcadeWakes.cpp): E on the diner's arcade cabinet while the night happening holds it (true: taken).
 bool UseArcade();
 // What the player has to see something by: its own light, against the sky, or the lamp, the truck's lights or the day on it.
 // Pure, for the self-test: the hour, and how far off and how far from the middle of each light the thing is.
 struct FLightOn{double Hour=0;bool bOwn=false,bSky=false,bLamp=false,bHeadlights=false,bTown=false;double LampM=1e9,LampDeg=180,CarM=1e9,CarDeg=180,TownM=1e9;};
 static bool LitBy(const FLightOn& L);
 // The night's hour, 8 to 32: from the morning the night is drawn in to the next (FS47FreeformSession::NightOf turns at eight).
 static double NightHour(double Clock);
 // LOOP-R10A:/ One of tonight's draws as PlanTonight makes it (director.json's per_night times the week's worth, and its draw.at hours, or these):
 // drawn or not, and its hour. R null: the numbers given. Pure on its inputs.
 static bool DrawOne(const class FS47Rhythm* R,int32 Seed,int32 Night,const TCHAR* Id,uint32 Salt,int32 FirstNight,float Usual,double From,double Span,float AtLeast,double& OutHour);
 static constexpr uint32 SaltHorizon=0x484f525au,SaltDishes=0x44534c54u;
 // CLOSE-ENCOUNTERS-20261118 (S47CloseEncounter.h): PlanTonight's own draws, by themselves, so that the self-test draws the same
 // nights. DrawPlain: every event with a draw of its own (bCalm keeps to what a calm night has; bNoLanding: no landing noticed yet).
 // DrawShapes: the night's one danger slot's shapes, at the slot's hour (Out, the county's, when it has one; else At), and never a
 // shape that can show one of them or take the player (CE-3, CE-4) before S47CloseEncounter::LateHour. True: a shape was planned.
 static void DrawPlain(const class FS47Rhythm* R,int32 Seed,int32 Night,bool bCalm,bool bNoLanding,TMap<FString,double>& Out);
 // FirstAt: the earliest hour a shape was planned at (the build-up leads to it, PlanTonight), untouched when none.
 static bool DrawShapes(const class FS47Rhythm* R,int32 Seed,int32 Night,double At,double Out,bool bEcho,TMap<FString,double>& Into,double* FirstAt=nullptr);
 // A record one of these leaves (FS47FreeformCases, FieldRecordKept, the 30-day assessment). Humour and pay are not.
 static bool IsNightFinding(const FString& Id);
 // Its kind, for counting kinds: "cattle_ring_d4" -> "cattle_ring".
 static FString NightFindingKind(const FString& Id);
 // TOM-PHOTOCLAIM-20261117: every kind NightKeys has (for the photo desk's self-test: each one a decision)
 static TArray<FString> NightFindingKinds();
 // The counter.
 bool GeigerBuilt() const;
 // Its own key: held up, or put away. False when it is not built.
 bool ToggleCounter();
 float GeigerReading() const{return Dose;}
 bool GeigerShown() const{return bGeigerUp;}
 void DevGeiger(bool bGive,bool bHold){bDevGeiger|=bGive;bGeigerHeld=bHold;}
 // N-64 (F10): came to HoursAgo hours ago, the counter in hand; the sleeve, the chair and the cot read as they would then.
 bool DevBodyKeeps(double HoursAgo);
 // N-64: the clothes' reading Since seconds after coming to: the first hour everywhere, the rest only held still to the body.
 float BodyRead(double Since) const;
 // N-64: of the dose now, the body's excess over the cvar at 0 (held-still sleeve past the hour, chair, cot): never in a survey, background or hotspot.
 float BodyExcess(double Since) const;
 // N-64: the OPS chair and the cot over the station, the morning after a taking; Which is the place the foot is at (empty: none).
 float BodyPlaces(const FVector& Foot,FString& Which) const;
 // N-70 (s47.hive.SurveyCopy): the counter's tick over a stone laid on a point of the player's own survey (S47Geiger::StoneDose, FS47Places::SurveyTick)
 // at the player's feet; sound only. CleanDose: Dose without the body's excess and without this: what a survey point, a level, a payment and a
 // finding read. SurveyWalk: the walk kept at a place (FS47Places lays the stones on it).
 float StoneTick() const;
 float StoneTickAt(const FVector& Foot) const;
 float CleanDose() const;
 const FS47GeigerSurvey::FWalk* SurveyWalk(const FString& Id) const{return Survey.WalkFor(Id);}
 const FS47GeigerSurvey::FWalk* NewestSurveyWalk() const{return Survey.Walks().Num()?&Survey.Walks().Last():nullptr;} // N-81 (the latest kept)
 // F10: a survey of 14 readings kept at the first land place, walked on night 9, so that night 10 shows it in stones.
 bool DevSurveyCopy(FString& OutPlace,FVector2D& OutWorld);
 // D45-20261110 (F10): the ring's coals as they are now (shown, heat, smoke and how it is drawn, crackle), and the ring made Hours older.
 bool DevEmbers(FString& Out) const;
 bool DevAgeRing(double Hours);
 // ROCK-LANDING-20261205 (S47RockLanding, N-45): the ring of a craft that sat at a known spot (road-local), as a landing leaves its own
 // (the burned ring, its coals, its four pressed feet to cast; the newer landing's ring replaces the older, as ever). bKnown: its bearing
 // may go on the map (seen). Called only by s47.ufo.RockLanding's end.
 void LeaveRingAt(const FString& Place,const FString& Title,double RoadX,double RoadZ,int32 Night,double Clock,bool bKnown);
 // IMPACT-SITE-20261117: the big night's mark made this many hours old (as if it came down that long ago), and what is drawn on it now.
 bool DevMarkAge(double Hours);
 FString DevImpact() const{return Impact.Report();}
 // The bench's job for the counter (FS47FreeformWorld): empty when the tube is there.
 static FString GeigerBench(const US47Main* M);
 // GEIGER-USE-20261114 (S47GeigerSurvey.h): the surveys, the station's background, the sleeve, kept hot spots.
 const FS47GeigerSurvey& GeigerSurvey() const{return Survey;}
 // At the TEST LAB bench: the counter held to field jar Jar, or to the fragment (sealed or not); the bench's words, and one notebook
 // line a jar (or the fragment) a day. False: not built, no such jar at SARO, no fragment.
 bool GeigerToJar(int32 Jar,FString& Words);
 bool GeigerToFragment(FString& Words);
 // When the bench has read jar Jar (FS47FreeformSession::ReadJar): a jar from within HotM of a hot spot reads more plainly; its line
 // (and the notebook's "sample-hot.jar<n>"), empty for any other.
 FString GeigerJarNote(int32 Jar);
 // The sleeve read after coming to (its record) while a jar of it can still be taken; empty: none.
 FString SleeveRecord(double Clock) const;

 // Unease (Docs/Design/Director/URO.md, TODO UNEASE-20261108, Tom 8 November): 25 small things with no danger, no reward and no
 // explanation, two or three a night, never two alike in a night, never just before or after a danger. The player is never quite
 // sure anything happened. Nr. 3 (your name) and nr. 20 (a note in your own hand) come at most once in a game.
 static int32 UneaseCount();
 static const TCHAR* UneaseId(int32 I);
 static const TCHAR* UneaseTitle(int32 I);
 // F10: this one now, as far as where the player stands allows. Why: what stopped it.
 bool DevUnease(int32 I,FString& Why);
 // LOOP-R4C: the take's echo the next night (FS47Aftermath::StepEcho): the first piece of unease that can happen where the player is,
 // tonight's order first, past the night's rules (as F10's), never the two strong ones nor those that wait for a moment. Why: what stopped it.
 bool EchoUnease(FString& Why);
 static bool EchoMayUse(int32 I){return I!=2&&I!=19&&I!=11&&I!=12&&I!=14;}
 bool UneaseLive() const{return Uneasy.I>=0;}
 int32 UneaseDoneTonight() const{return UneaseDone.Num();}
 // UNEASE-20261114 (URO.md's rules, pure): «høyst to til tre uroting per natt»: three at most, two on a calm night (its quiet is the
 // night's own); never the same piece two nights running; never two within three quarters of an hour of the night's clock, so that
 // one is not heard on top of the last. Asked of every piece that is not F10's: the night's own, the reserve at midnight and the floor.
 static constexpr int32 UneaseMost=3,UneaseMostCalm=2;
 static constexpr double UneaseGapS=45*60.;
 // How many tonight wants: one in the first week, two in the second, then up to the cap. Many: the night's own roll, 0 to 1.
 static int32 UneaseWantFor(int32 Night,float Many,bool bCalm);
 // LastNightOfIt: the night this piece last came (0 never); LastClock: the clock the last piece of any kind came (-1e9 none).
 static bool UneaseMayCome(int32 Night,int32 DoneTonight,bool bCalm,int32 LastNightOfIt,double LastClock,double Clock,FString* Why=nullptr);
 static bool UneaseRulesSelfTest(TArray<FString>& Lines);
 // UNEASE-WARN-20261117 (URO.md: «noen få kan bli forvarsel om en ekte hendelse samme natt, men aldri alle»): now and then one piece of
 // unease 10 to 25 game minutes before a real event drawn tonight that it fits (UneaseWarnRow), from the seed. It is one of the night's
 // own (UneaseWant, the cap and the gap); with the budget spent there is none. Never on the first night, never for what cannot come
 // tonight (from_day later, or come already today). Event: the plan's id; EventAt and At: hours of the night; Pieces: the row's that
 // may still come, tried in order where the player is.
 static constexpr double UneaseWarnLeadMin=10.,UneaseWarnLeadMax=25.;
 struct FUneaseWarn{FString Event;double EventAt=-1,At=-1;TArray<int32> Pieces;bool bDone=false;bool IsSet() const{return At>0&&!Pieces.IsEmpty();}};
 static TArray<int32> UneaseWarnRow(const FString& Event);
 static float UneaseWarnChance(int32 Night){return Night<=1?0.f:Night<8?.2f:.4f;}
 static FUneaseWarn DrawUneaseWarn(int32 Seed,int32 Night,const TMap<FString,double>& InPlan,const TMap<FString,int32>& FromDays,const TSet<FString>& DoneToday,
  const TMap<int32,int32>& LastNights,const TArray<FString>& Once,const TArray<int32>& DoneTonight,float WeekDanger=1.f);
 // LOOP-DIRECTION-20261120: a forewarning promises something. Drawn only for what can come this week (no danger while the week's
 // danger is 0: DrawUneaseWarn's WeekDanger), and once given, something seen or heard follows that night: the event itself, or,
 // when it has not come WarnFollowGraceH after its hour, the first of WarnFollowFallbacks that starts where the player is (each
 // calm, each seen or heard there). WarnFollowStep: None (no promise), Wait, Force (start one now), Done (kept, or the night over).
 enum class EWarnFollow:uint8{None,Wait,Force,Done};
 static constexpr double WarnFollowGraceH=15./60.;
 static EWarnFollow WarnFollowStep(bool bPending,bool bCame,double H,double EvAt);
 static const TArray<FString>& WarnFollowFallbacks();
 // LOOP-DIRECTION-20261120: the floor's trace in words, for the record (Line, "At 02:14, at the Alderete farm, ...: ..."), the wake
 // ("The dogs at the Alderete farm barked all at once, then stopped.") and the map's pencil (Label, "dogs 02:14"). Every event the
 // floor offers and every piece of unease has its words; an unknown id the plain ones. Pure.
 static void FloorTraceWords(const FString& Id,const FString& Title,const FString& Where,const FString& Clock,FString& Line,FString& Wake,FString& Label);
 // The ids the floor may offer (its calm ones, its dangers) and the unease it may give, for the self-test.
 static TArray<FString> FloorIds();
 // A rest broken for the floor: the floor asks at once, so that what woke the player is what came (FS47FreeformSession::WaitUntil).
 void FloorTryNow(){FloorTryClock=0;}
 // Room for it now: inside tonight's want as well as UneaseMayCome's cap, gap and no-repeat.
 static bool UneaseWarnRoom(int32 Night,int32 Want,int32 DoneTonight,bool bCalm,int32 LastNightOfIt,double LastClock,double Clock);
 // What tonight's forewarning does now: None (not yet held, or none), Wait (holds the night's and the floor's unease, before its hour),
 // Try (its hour has come: tried, still holding), LetGo (the event has left the plan or come, tonight's unease is spent, or the gap
 // after the last piece ends too late: GapEndsH, the hour it ends). Tried no later than UneaseWarnCloseH before the event.
 enum class EUneaseWarnStep:uint8{None,Wait,Try,LetGo};
 static constexpr double UneaseWarnCloseH=5./60.;
 static EUneaseWarnStep UneaseWarnStep(bool bPending,double H,double WarnAt,bool bInPlan,double EvAt,bool bCame,bool bSpent,double GapEndsH);
 static bool UneaseWarnHeld(EUneaseWarnStep S){return S==EUneaseWarnStep::Wait||S==EUneaseWarnStep::Try;}
 // The floor always wins: its unease is held for a forewarning only when the floor is shut or something has been noticed tonight.
 static bool FloorUneaseHeld(bool bWarnHeld,bool bFloorOpen,bool bNoticedTonight){return bWarnHeld&&!(bFloorOpen&&!bNoticedTonight);}
 static bool SelfTest(TArray<FString>& Lines);
 // M1-MEASURE-20261113: another system's encounter, perceived by the player (its own seen/heard/told), into tonight's summary line
 // ("other noticed"). Kind is the summary's word for it; Key makes it once a night (a place, a serial). Measurement only.
 void OtherNoticed(const TCHAR* Kind,const FString& Key);
 // TENSION-20261127 slice 2 (s47.tension.Promises): a happening a CROSSTALK circle promised, started now where the player has come into
 // the circle: on already is true; never twice in a day, a danger only when tonight drew it, and the rhythm asked as for any start
 // (MayStart; StartEvent unforced). False: why not, in Why.
 bool PlayPromised(const FString& Id,FString& Why);
 // HIVE-PLACES-20261201 (s47.hive.RealPlaces, S47Crosstalk.h): where a happening of Night will really be, as its own Begin places it: a
 // night place's place (BeginPlace), the cinema (cinema_film), the motel (room6_tv), tonight's lead at its drawn place (LeadSpot). False:
 // it has no place of its own (it comes where the player is, or is drawn when it starts). FixedPlaceOf: the first three, pure (nullptr: none).
 bool HivePlace(const FString& Id,int32 Night,FString& OutPlace,double& OutX,double& OutZ) const;
 // Integration review (1 Dec, s47.spine.HoldPlace): the places tonight's spine beats hold (S47SpineBeats::PlacesTonight; empty when off),
 // kept out of the drive-out's draw (Where's Skip) and the hive's land places (LandPlaceFor's Held, HiveSpot) for Night.
 TArray<FString> SpineHeldPlaces(int32 Night) const;
 static const TCHAR* FixedPlaceOf(const FString& Id);
 // Review 1 Dec: what a land happening's own Begin asks of its place (Where's All, Any, Not; first try), so that the hive's place for it is
 // one it can use (S47Crosstalk::LandPlaceFor). False: it asks nothing of a place (it comes where the player is).
 bool HiveNeed(const FString& Kind,uint32& OutAll,uint32& OutAny,uint32& OutNot) const;
 // Whether a circled place may hold a Where draw (HiveSpot): its traits meet the draw's needs, it is within MaxM of the player (0: any;
 // Away under 0: not known) and the promise's window is open (Now up to Until). Pure.
 static bool HiveSpotFits(uint32 Traits,uint32 All,uint32 Any,uint32 Not,double Away,double MaxM,double Now,double Until);
 // Review 27 Nov: the act's own end tonight in night hours, for the hold's release: a danger's DangerUntil, a drawn one's window (From,
 // DrawWindow and what a pointed landing held it, as Due); -1 when tonight did not draw it.
 double PromiseOwnEnd(const FString& Id) const;
 // WAKE-FOR-BEAT-20261127 (s47.tension.WakeForBeat): the first beat the player must feel (S47Tension::MustFeel) between the clocks From and
 // To: night 1's array turn while it is still to come, tonight's drawn array burst while it has not come today; -1 none (OutId: which).
 double MustFeelBetween(double From,double To,FString& OutId) const;
 // A rest was broken for it (FS47FreeformSession::WaitUntil): night 1's array log then waits through a second sleep (FFirstTick::bWokeForBeat).
 void NoteBeatWake(int32 Night){if(Night==1)FirstDay.bWokeForBeat=true;}
 // SAVE-VHS-20261122: for a save's synopsis: the last kind of other thing noticed tonight (empty: none) and whether anything was noticed at all.
 void SaveGlance(FString& OutKind,bool& bOutNoticed) const{OutKind=Tally.LastOther;bOutNoticed=Tally.NNoticed>0||Tally.NOther>0;}
 // The same from anywhere with a game: Freeform with happenings only, nothing otherwise.
 static void TellOther(US47Main* M,const TCHAR* Kind,const FString& Key);

 // LOOP-4-20261109 (HELHETLIG_LOKKE step 4). The night's one pointing-out at the land (FS47FreeformDirector::MayPointOut) is taken by
 // the array's own burst and by a landing the array logs with nobody watching, as by the bearing slip: true when this one may point
 // out (and it is counted); without a Director, always.
 static bool TakePointOut(FS47FreeformDirector* Director,int32 Night);
 // D45-20261110 (D45-26: night 1 had nothing an operator indoors could meet). The first night's one sure thing before midnight is the
 // array's burst at SARO, drawn between 22:00 and 23:15 (FirstBurstHour, from the seed), toward the noon slip's place with its bearing
 // (FS47Places::ArcPlace). It waits for the player to be in the building until 01:30 (FirstBurstUntil) and is never swapped away; until
 // it has come the night's one pointing-out is kept for it (FirstBurstOwed: a slip printed before it does not take it). The
 // night's one unease is pinned before midnight too, half an hour or more from the burst (FirstUneaseHour). Pure but the last.
 static constexpr double FirstBurstFrom=22.,FirstBurstSpan=1.25,FirstBurstUntil=25.5;
 static double FirstBurstHour(int32 Seed);
 static double FirstUneaseHour(int32 Seed);
 bool FirstBurstOwed(int32 Night) const;
 // MISSION-PLACES-20261116: the first of these ways the burst may point that the planned mission does not hold (empty: it waits).
 static FString BurstFree(const TArray<FString>& Ways,const TArray<FString>& Held);
 // M1-FLOOR-20261112 (TODO «Milepæler for Freeform», M1: something every night that the player notices). If by two on the night's
 // clock (M1-FLOOR-20261113: was three; the full tier's first hour, so that two hours are left for it before four) nothing the player
 // noticed has happened tonight (Noticed, the night's tally), the rhythm loosens (FS47Rhythm::Loosens) for one
 // small thing where the player is now: one of FloorOrder's events or a piece of unease (FloorUneaseFits), each asked by its own
 // conditions as the night would ask them, tiers and hours included. A danger only when tonight leans so (FloorLeansDanger), never on a Story night, the big night's night or
 // the first night (each is authored). Once a night at most, saved ("floorNight"; and "noticedNight", so that a Continue knows
 // something was noticed already). Until half past five; after that nothing more is made up for.
 static constexpr double FloorFrom=26.,FloorUntil=29.5;
 static bool FloorOpen(double Hour,int32 Night,bool bNoticedTonight,int32 FloorDone,bool bAuthored);
 // The events the floor may offer where the player is (SituationNow's bits), in tonight's order (the seed's): those heard or felt at
 // the player as they start first (FloorHeard), then those that must be seen. A calm night: only the small ones.
 // FLOOR-DANGER-20261117 (Tom, 17 Nov: the reserve may be calm, unsettling or dangerous): bDangerFirst puts the dangers that fit
 // where the player is (S47HapFloor::DangerFits; the voice on the CB only when it is armed, bEcho) ahead of the rest, in tonight's
 // order; the rest is the calm order unchanged, for when none of them starts.
 static TArray<FString> FloorOrder(uint32 Sit,bool bQuiet,int32 Seed,int32 Night,bool bDangerFirst=false,bool bEcho=false);
 // FLOOR-DANGER-20261117: whether tonight's floor leans dangerous, once a night by the seed: a roll under the week's danger
 // (director.json; 0 in the first days), never on a calm night.
 static bool FloorLeansDanger(float WeekDanger,bool bQuiet,int32 Seed,int32 Night);
 // WARNING-KEPT-20261124 (s47.loop.WarningKept, 1; 0: as before. The 30-night proof of 0.9.193: Dale's read said "Stay in after two" on
 // 22 nights, the player was out after the hour on every one of them, and a danger was met on 4: the lean acts only through the floor,
 // and the floor only opens on a night with nothing noticed). On a night whose read is StayIn (FS47FreeformSession::NightReadTonight,
 // with s47.loop.Direction), from WarningKeptFrom, with the player out in the county (AwayOutdoorsNow) at or after the hour the read
 // named and before the floor's end, and no danger met yet tonight, StepFloor asks the dangers that fit where the player is
 // (S47HapFloor::DangerFits, FloorOrder's danger-first part) even when something was noticed or the floor has had its offer: by the
 // rhythm loosened (AllowFloor: the danger limit, the rest and the tiers still asked), each by its own StartEvent (a taking only
 // through FS47Taken::Gate). Nothing else: if no danger fits, nothing comes of it. One danger a night at most (KeptNight, not saved:
 // after a Continue the night's danger met says it).
 static bool WarningKeptOn();
 static constexpr int32 WarningKeptFrom=8; // the week's danger opens on night 5; week 1 stays as it is
 static bool WarningKeptDue(bool bStayIn,int32 Night,double Hour,double StayInClockHour,bool bAway,bool bDangerMet,int32 KeptNight);
 // FLOOR-DANGER-20261117 (review): StepFloor's own wiring, the week's danger read from the rules (FS47RhythmData::Week) for Night.
 static bool FloorLeansTonight(const FS47RhythmData& Rules,bool bQuiet,int32 Seed,int32 Night);
 // FLOOR-DANGER-20261117: the kind the floor's log names: "dangerous" (IsDanger), else "calm" (the small events heard or seen).
 static const TCHAR* FloorKind(const FString& Id);
 // FLOOR-SLEEP-20261117 (Tom: something noticed every night, before it ends): a sleep from SleptFrom to Target over the night whose
 // midnight is Midnight is broken for the floor at 02:00 and a seeded 0-20 minutes (FloorFrom), or, asleep already inside the floor's
 // hours, ten minutes and that after lying down; never later than a quarter to its close (05:15), never at or past Target. bWants:
 // the floor would open for that night (FloorWakeFrom>=0). -1: no wake for it. FromHour: the floor's first hour for this sleeper
 // (FloorWakeFrom: FloorFrom, or the big night's cut on its own night).
 static double FloorWakeAt(double SleptFrom,double Target,double Midnight,int32 Night,bool bWants,int32 Seed,double FromHour=FloorFrom);
 // FLOOR-SLEEP-20261117: the hour of the night from which the floor would open for this night if the player were awake for it, -1
 // none: from the second night, nothing noticed on it yet, the floor not yet had, not a Story night, where the night's own rules run
 // (not the tutorial). FLOOR-BIG-20261117 (review): on the big night's own night not before its cut (FloorBigCut, as StepFloor has
 // it), never while it is under way. The rule by itself (FloorWakeRule) and as this game has it (FloorWakeFrom).
 // CALM-SLEEP-20261117 (Tom, 17 November: «Rolige netter skal få være i fred»): never on a calm night (bQuiet: FS47NightRhythm::Quiet,
 // FS47FreeformSession::QuietNight), at the station, out on the cot or at the motel; awake, the floor still offers its small thing.
 static double FloorWakeRule(bool bRulesLive,bool bTutorial,bool bNoticed,int32 Night,int32 FloorDone,bool bBigOwns,bool bBigLive,double BigHour,bool bQuiet);
 double FloorWakeFrom(int32 Night) const;
 // FLOOR-MOTEL-20261117: something of another system's met the player at the player tonight (the motel's own night: the door handle,
 // the car idling, the phone) counts for the floor as noticed (NoticedNight); the tally's counting is left as it is.
 void FloorNoticed(int32 Night){if(Night>NoticedNight)NoticedNight=Night;}
 // FLOOR-BIG-20261117: the big night owns its night for the floor only until it has had its chance: an hour past its planned hour
 // (BigHour, on the night's clock; at most 04:30, when it no longer waits for the rhythm), 03:30 if unknown (<=0). Once it is under
 // way it holds the ground itself (BigLive), and once it has come it was noticed (Noticed), which closes the floor anyway.
 static double FloorBigCut(double BigHour);
 static bool FloorBigHolds(bool bBigOwns,bool bBigLive,double Hour,double BigHour);
 static bool FloorHeard(const FString& Id);
 // The unease the floor may offer: heard or seen at the player at once (not the strong once-a-game ones, nor those that wait for a moment).
 static bool FloorUneaseFits(int32 I);
 // M1-FLOOR-20261113: where each of them can be had (SituationNow's bits, all of them; 0: not the floor's), as FireUnease asks it.
 static uint32 FloorUneaseWhere(int32 I);
 static bool FloorSelfTest(TArray<FString>& Lines);
 // The magnetometer's history (FS47Places::Use): something has happened near a place in the last two nights, whether or not anyone
 // saw it (what stands out there now, and what stood there and has gone). Road-local metres; Day as FS47FreeformSession::Day. Not a
 // bearing's sector: a needle that swung wherever a bearing points would be a metal detector.
 struct FStir{double X=0,Z=0;int32 Night=0;};
 static constexpr double StirReach=350;
 static constexpr int32 StirNights=2,MostPast=24;
 static bool Stirred(const TArray<FStir>& Near,double X,double Z,int32 Day);
 bool StirredNear(double X,double Z) const;

 // CHAIN-1-20261109: the night's one thing out on the land that the station's own work can lead to. Of what was drawn for tonight
 // (PlanTonight, from the seed), the first of these that leaves something standing, and its place from the place list, drawn at
 // dusk from SARO instead of when it starts. What comes, and when, is as before; only where is settled early, so that a card's
 // discrepancy and the bearing slip (FS47Places::AfterRegistered) are about the same thing. Saved ("lead"; an older save has
 // none and draws it again). A calm night, or one with none of these drawn, has none: nothing is made up.
 struct FLead{int32 Night=0;FString Kind,Place;bool bPointed=false;bool IsSet() const{return Night>0&&!Kind.IsEmpty()&&!Place.IsEmpty();}};
 const FLead& Lead() const{return LeadNow;}
 // FIELD-SOURCES-20261114 trinn 1: the night's lead written to the session's field sources once it is drawn (S47FieldSources.h).
 void LeadSource(int32 Night);
 // Which of a night's draws it is: a landing before a carcass before a missing man's pickup, a camper, a stuck driver. Empty: none.
 static FString LeadKindOf(const TMap<FString,double>& Drawn);
 // Whether it may start at its drawn place with the player this far off (road-local metres, under 0: no player). Never on top of
 // the player; once a slip has pointed there (bPointed) it is held to, however far off that is.
 static bool LeadFits(double Away,double MinM,double MaxM,bool bPointed);
 // What is out there tonight for a bearing to point at: what has come already and nobody has been out to (where it stands), or the
 // one still to come (bAhead; where it will be). Event: its id in director.json, for the tier. False: nothing real tonight.
 bool OutTonight(int32 Night,FString& Event,FString& Title,double& X,double& Z,bool& bAhead) const;
 // A slip pointed at the one still to come: it is held to its place, and waits out the night for its chance.
 void PointedTonight(int32 Night);
 // CHAIN-5B-20261109 (SAMMENFLETTING, dead time at SARO): one word a night about what is out there tonight (OutTonight), from Earl on
 // the request line, the CB in the truck or the printer at the rack, whichever the player comes to first ("earl", "cb", "printer").
 // Never a place's name and never on the map: a compass word from SARO, for what has come already, or for the one still to come only
 // once a slip has pointed there (it agrees with the slip). It takes nothing from the night's one pointing-out. Empty: nothing tonight,
 // said already tonight, or not the night's hours (20:00 to 05:30).
 FString WordOfTonight(const FString& Who);
 // The words by themselves: Kind the event's id (OutTonight's Event), Way a compass word or empty, bAhead it has not come yet.
 static FString WordLine(const FString& Who,const FString& Kind,const FString& Way,bool bAhead);

 // M7, the first big night (Tom, 9 November: «Det må skje noe stort natt to eller tre», S47BigNight.cpp). Once in a game, on the
 // second or third night (the seed's), after two: the whole array turns by itself to one point low on the horizon while the power
 // flickers, every instrument in the rack goes off at once, a low note comes up through the ground, and for a few seconds something
 // stands, falls or rises out on the land in that direction (the seed's variant: "column", "fall" or "rise"). Felt wherever the
 // player is: at SARO the lights and the rack, in the truck the dash and the lamps, in Caliche the street lamps, on foot the lamp.
 // Nothing dangerous and nobody taken. It leaves a mark at the place, a line in the night log (the array's own record), the array
 // still pointing there in the morning, Dale on the walkie, 1420 and the CB talking, the Ledger's front page, and a lead to the
 // visitors' case. Slept through, it still happened: the morning finds what it left.
 struct FBigPlan{int32 Night=0;double Hour=0;int32 Variant=0;};
 // Pure, from the seed: the night (2 or 3), the hour of the night (26.1 to 27.6, never the 02:20s to 02:40s), the variant.
 static FBigPlan BigPlanFor(int32 Seed);
 // CHAIN-4-20261109 (SAMMENFLETTING step 4): the same night again in week two (Round 1, nights 11 to 14 since LOOP-R8B-20261117, was 9
 // to 12) and week three (Round 2, 16 to 19), each in a shape the player has not had (Had: the shapes that came) and somewhere it has
 // not stood. Round 0 is BigPlanFor.
 // M7-SPREAD-20261113: and week four (Round 3, nights 23 to 26), in any shape but the last one's once all three have come.
 // TOM-1127-23 (Tom 27 Nov, 30-nattershistorien runde 2 (5); s47.story.BigNightFixed 1 by default): rounds 1 to 3 on nights 13, 16
 // and 25 (BigFixedNight), never on a week's case (5, 12, 18, 26), night 17, Ward's Monday or the finale's nights; the shape, the
 // hour and the place from the seed as before. 0 = the old windows (11 to 14, 16 to 19, 23 to 26). bFixed: the switch by default.
 static constexpr int32 BigRounds=4;
 static bool BigFixedOn();
 static int32 BigFixedNight(int32 Round){return Round==1?13:Round==2?16:Round>=3?25:0;}
 static FBigPlan BigPlanAt(int32 Seed,int32 Round,const TArray<int32>& Had,bool bFixed=BigFixedOn());
 // The days after a round that are its own (1420 talks of it to the third); the next round waits them out.
 static constexpr int32 BigDaysAfter=3;
 // TOM-1127-23: a round's own days after (StepBigDue puts it by after them): BigDaysAfter, or with the fixed nights only as many as
 // leave the next round's night free (round 1 on 13: two, put by on day 16 for round 2 that night).
 static int32 BigDaysAfterFor(int32 Round,int32 Night,bool bFixed=BigFixedOn());
 // LOOP-R8B-20261117: a round's planned night moved out of the last one's days after (PrevNight, 0 or less: none), within its window.
 // TOM-1127-23: with the fixed nights, the round's fixed night (never moved).
 static int32 BigRoundNight(int32 Planned,int32 Round,int32 PrevNight,bool bFixed=BigFixedOn());
 static const TCHAR* BigVariantName(int32 Variant);
 static int32 BigVariantOf(const FString& Name);
 // This game's: from the seed, moved to the other of the two nights when the drawn one is calm and the other is not. CHAIN-4: the
 // round still to come once one has come (BigAhead), the last one's own after the third.
 FBigPlan BigPlan() const;
 // The night the first one came (or was slept through), 0 not yet, -1 never in this game (a save from after its nights).
 int32 BigHappened() const{return BigPast.IsEmpty()?BigNight:BigPast[0].Night;}
 // CHAIN-4: the night the latest round came (its day after: 1420, the night log), 0 while the next waits; the round still to come, -1 none.
 int32 BigLatest() const{return BigNight;}
 // LOOP-R11A-20261117: the round now (0 to BigRounds-1; BigLatest is its night once it has come)
 int32 BigRoundNow() const{return BigRound;}
 int32 BigAhead() const{return BigNight==0?BigRound:BigRound+1<BigRounds?BigRound+1:-1;}
 bool BigLive() const{return Now.Id==TEXT("big_night");}
 // DALE-PLACES-20261124: what holds the ground where the player stands now (within Radius of its place, road-local, or seen), or its
 // unease (always where the player is): its id and a key for this one time of it. False: nothing (S47DalePlaces::LiveNow).
 bool LiveHere(double Radius,FString& OutId,FString& OutKey) const;
 // N1110 (pace, critic 2): clock seconds of the last false alarm (S47Calm), -1e9 if none: the animals' lone warning keeps clear of it.
 double LastFalseAlarmAt() const;
 // A sleeper on this night is woken for it (FS47FreeformDirector::DrawForNight).
 bool BigWakes(int32 Night) const;
 // LOOP-R4C (the horror critic, 16 November: the big night came cold): its night leads up to it. The dogs go quiet 1.1 h before,
 // Dale stops answering the walkie 0.75 h before, the animals run past 0.55 h before (PlanTonight, FS47Predecessor::AnswerWalkie).
 static constexpr double BigDogsLead=1.1,BigDaleLead=.75,BigAnimalsLead=.55,BigCloseHour=29.;
 // Tonight is its night, it has not come yet, and its hour is less than BigDaleLead away (or past and it waits to start).
 bool DaleHushedForBig() const;
 static bool DaleHushAt(double HourOfNight,double BigHour){return HourOfNight>=BigHour-BigDaleLead&&HourOfNight<BigCloseHour;}
 static void BigLead(TMap<FString,double>& Plan,double BigHour){Plan.Add(TEXT("dogs_hush"),BigHour-BigDogsLead);Plan.Add(TEXT("animals_flee"),BigHour-BigAnimalsLead);}
 // Game minutes to what comes tonight: the danger's slot (DangerAt) or the big night, the nearer; -1 when neither is still ahead.
 // LOOP-R13A: the slot where the player is (LeadWhere): out in the county with an outdoor shape planned, the county's sooner hour.
 double MinutesToComing() const;
 // LOOP-R13A (11): the danger slot's county hour tonight (its hour out there, S47NightTiers::AwayStartHour; -1 none), as PlanTonight drew it.
 double SlotOutTonight(int32 Night) const{return PlanNight==Night?DangerOutAt:-1;}
 // Something on the ground of these now (an event, the big night among them).
 bool EventOn() const{return !Now.Id.IsEmpty();}
 // PT-FEEDER-20261109 (d37): the big night's night is its own from dusk to morning, before it comes and after: no lights reported or
 // seen elsewhere (FS47FreeformDirector::LightsMayCome), no bearing slip (FS47Places), nothing more to marks already standing.
 bool BigOwns(int32 Night) const;
 // The rule by itself: the planned night while it has not come (and the game is not a dev run), or the night it came.
 static bool BigOwnsNight(int32 Night,int32 PlannedNight,int32 CameNight,bool bWaits){return Night>0&&((CameNight==0&&bWaits&&Night==PlannedNight)||CameNight==Night);}
 // What of the day after has come: "array", "dale", "slip", "radio", "cb", "seen", "felt", "trace", "unseen".
 bool BigHas(const FString& What) const{return BigFollow.Contains(What);}
 // F10 and tests: the day after's follow-ups now, as far as where the player is allows (Dale's hail, the array's record).
 void DevBigMorning();
 // F10: the planner's own draw from now on, in a developer run too, as if this game had not reached it yet.
 void DevBigNatural();
 // F10: tonight's big night as if slept through, in this shape (empty: the seed's): the mark is out there, the day after to come.
 bool DevBigSlept(const FString& Variant,FString& Why);
 // F10: as E on the mark.
 void DevUseBig(){UseBig();}
 // BIGNIGHT-SEEN-20261109: how long its height has waited for the player's eyes (seconds of the night), and whether it has come.
 double BigHeldFor() const;
 bool BigCameUp() const;
 // BIGNIGHT-CONTOUR-20261204 (s47.bignight.Contour, S47BigNight.cpp): the middle of the formation over the outline while it holds or
 // withdraws (false: none now), and its state in one line (F10)
 bool BigContourAt(FVector& Out) const;
 FString BigContourState() const;
 double BigBearing() const{return BigAz;}
 double BigElevation() const{return BigEl;}
 const FString& BigPlaceTitle() const{return BigTitle;}
 static bool BigSelfTest(TArray<FString>& Lines);
 // LOOP-WEEK1-20261120 (s47.loop.Week1, S47LoopWeek1.h; S47BigNight.cpp): what the player did while it stood. BigTakeOpen: at SARO, from
 // the array's turn until the lights come back, no take kept yet. BigTakeNow: START RECORDING at the receiver then keeps one ("rx"
 // in what followed; Said: the receiver's line); its take and its bearing slip come when the printer runs (Record). BigPhotoSubject:
 // the drawn shape while it stands, for the camera (FS47FreeformDirector, "bigglow"); false before or after it, or with the switch off.
 // BigSheet: the morning sheet's lines for Night when it was the big night's (empty otherwise). BigPhotoClaim: a claim on its frame.
 bool BigTakeOpen() const;
 bool BigTakeNow(FString& Said);
 bool BigPhotoSubject(FBox& OutBox,TArray<const UPrimitiveComponent*>& OutParts) const;
 FString BigSheet(int32 Night) const;
 static bool BigTakeWindow(double Age,bool bTaken,bool bAtSaro);
 // TOM-1127-22 (s47.spine.Week1b, S47SpineWeek1.h): the night after the first big night, TONIGHT/NOW's row to its marks while they
 // wait (empty: none).
 FString AftermathRow(double Clock) const;
 static bool BigPhotoClaim(const FString& ClaimId,int32 Night);
 static bool BigPhotoRole(uint8 Role);
 static bool BigOutcomeSelfTest(TArray<FString>& Lines);

 // D46-20261110 (D46-3, Tom 10 November: "must have more action/events the first 24 hours"; S47FirstDay.cpp). The first day's
 // script: small authored beats across day 1 and night 1 from what the game already has (the CB in the truck, Dale's set in OPS, a
 // dog far off, the rack, the phone), each one that can be explained away before midnight and only machinery and sound after it,
 // and the cliffhanger at 00:41: every dish on remote turns by itself to the night's line (the burst's bearing) and stays there; slept
 // through or away, it is found turned at SARO before the evening after. Its once-flag is the field record FirstTurnKey (no new save
 // key); Dale's first line on day 2 answers it (FS47Predecessor, bark "turned"). The beats themselves are not saved: a Continue drops
 // those whose window has opened. Hours are hours from midnight before day 1 (night 1 is 8 to 32).
 struct FFirstBeat{const TCHAR* Id;double From,Until;bool bHint;bool bSure=false;};
 static const TArray<FFirstBeat>& FirstBeats();
 // NIGHT1-PACE-20261120 (s47.loop.Night1, 1 by default; 0 is the script as before). The first day and night paced so that nothing
 // leaves the player more than about four real minutes without something (FirstBeatsFor(true): the first day's lessons, "n1_",
 // each heard once on the walkie, the OPS line or Dale's list, teaching one thing and handing over to the next), and every beat of
 // the script leaves a note in the notebook ("night1-"); the lessons with a chore pay a little once it is done. Nothing dangerous.
 static bool Night1On();
 static const TArray<FFirstBeat>& FirstBeatsFor(bool bNight1);
 // The longest stretch in real minutes between the sure moments of a schedule (its bSure beats and the fixed anchors from Start to
 // the night's last word), for the self-test and the timeline.
 // bMission1945: the planned mission's log and Dale's line at 19:45 is one of them (not with the first hour: the burst opens it).
 static double Night1LongestGap(const TArray<FFirstBeat>& Beats,double Start,double End,bool bMission1945=true);
 // PT159-NIGHT1-FIX-20261121 (the d159 playtest: every day lesson "not met (window over)" at 19:00). What StepFirstDay does with one
 // tick, pure, so the self-test walks the same path: the first shift (the tutorial) no longer holds the paced day back (it held
 // everything until 19:00 when the training card ran long); a sure lesson waits for something else only so long (BusyWaitFor
 // paced seconds), never through a danger, a big night or an encounter (bHardBusy); a clock jump passes the tick. Try: the beats to
 // try now, in order (the first that goes is the tick's beat); Over: those whose window has closed.
 // WAKE-FOR-BEAT-20261127: bWokeForBeat, a rest this night was broken for the array's turn (FS47Tension::BeatWakeAt): night 1's array log
 // is not let go to a second sleep then, but comes late, until the evening after (FirstFoundUntil).
 struct FFirstTick{double Hour=8,Paced=0,LastBeatAt=-1e9,BusyFor=0;bool bNight1=true,bTutorial=false,bBusy=false,bHardBusy=false,bJumped=false,bWokeForBeat=false,bSleepLate=false;};
 // NIGHT1-VISIBLE-20261204 (s47.dale.SleepLineLate, FFirstTick::bSleepLate): the night's last word, held for the Afterglow, may come until 04:30
 static constexpr double SleepLateUntil=28.5;
 static constexpr double BusyWaitFor=90;
 static void FirstPick(const TArray<FFirstBeat>& Beats,const TSet<FString>& Done,const FFirstTick& T,TArray<int32>& Try,TArray<int32>& Over);
 // The first tick after a start or a Continue (bLoaded): the script's beats whose window has opened are passed; a lesson is done when
 // its note is in the notebook (Heard), so a Continue gets the ones not heard, in their order, while their windows last.
 static void FirstPrime(const TArray<FFirstBeat>& Beats,double Hour,bool bLoaded,const TFunctionRef<bool(const FString&)> Heard,TSet<FString>& Done);
 static constexpr double FirstTurnHour=24.+41./60.,FirstTurnLive=25.5,FirstFoundUntil=24.+18.;
 static constexpr const TCHAR* FirstTurnKey=TEXT("array_turn_d1");
 // What the cliffhanger does now: wait, turn in front of the player, be found turned, or never (past the evening after).
 enum class EFirstTurn:uint8{Wait,Live,Found,Never};
 static EFirstTurn FirstTurnFate(double Hour,bool bAtSaro,bool bPowered,bool bMissed,bool bBusy);
 // Real minutes from 08:00 on day 1 to Hour on an unheld clock (daylight 13 h in 30 minutes, the dark 11 h in 45).
 static double FirstRealMinutes(double Hour);
 static bool FirstDaySelfTest(TArray<FString>& Lines);
 // FIRSTHOUR-20261122 (s47.loop.FirstHour, 1 by default, and only with s47.loop.Night1; Tom 22 Nov: «Ta nr 1», the proposal "Night One
 // Is One Line", ~/scratch-bm/m1-20261121/FIRST_HOUR_PROPOSAL.md). Night 1 on one line, from the noon slip to the morning: the burst
 // between 22:00 and 22:15 at the receiver (or on the truck's radio) points at the Alderete barn and opens the mission there; the truck's
 // radio wakes by the farm and the barn answers in threes (the night's one FLARES hit); a small figure in the hay door that only the
 // enlarger shows; at 00:41 the dishes turn with the rack's relays and their red lamps blinking as one; at 08:00 the pay slip of the
 // chores, Ward's receipt on the telex and THE REPEATED INTERVAL with its tests on NOW. 0: night 1 exactly as before.
 static bool FirstHourOn();
 // Authored leads that reuse Happenings in the first week. Hours after midnight stay above 24.
 // TOM-1127-22 (1 Dec, later): and the spine's own rows (S47SpineWeek1::RowOf: night 2 with the big night on 3, nights 8 and 22), their
 // hours whatever the switches; SpineLeadOf says whether a night has one scheduled now (its happening's id; nullptr: none).
 static double SpineLeadFrom(int32 Night);
 static double SpineLeadUntil(int32 Night);
 const TCHAR* SpineLeadOf(int32 Night) const;
 bool SpineLeadStarted(int32 Night) const;
 // A rest at SARO wakes for tonight's lead (nights 6 and 7, and night 2's windmill), until it has started.
 bool SpineLeadWakes(int32 Night) const;
 // TONIGHT/NOW's written row toward tonight's spine row (night 2's windmill, 8's cow, 22's room 6; empty: none or done).
 FString SpineRowText(double Clock) const;
 // TOM-1127-22 review: Dale on the set now (the big night's lines, the walkie, a hail) or the week case's hook still to come or being said:
 // a slip by the phone or a scripted sabotage waits.
 bool SpineVoicesBusy() const;
 // TOM-1127-22 review: night 16 is the big night's round 2 too: the spine's sabotage keeps off its planned hour (-15 min to +100 min).
 bool SpineSabHeld(int32 Night,double ClockHour) const;
 // TOM-1127-22 (s47.spine.Weeks24b, S47SpineBeats.h): TONIGHT/NOW's row toward tonight's beat of the chain (night 10's dishes at dusk,
 // 19's yard after 00:30, 21's flat-top rock from town, 25's desk in the afternoon; empty: none), and the low lights fleeing from the
 // player (FS47FreeformDirector::OrbSawPlayer): on night 10 they have reported.
 FString SpineBeatRow(double Clock) const;
 void SpineOrbSaw();
 FString SpineStatusLine() const;
 bool DevSpinePlayLead(FString& OutWhy);
 bool DevSpineTriggerMiss(FString& OutWhy);
 // Each beat of it, for the log and the game test (-S47FirstHourTest): "S47: first hour: <id> at HH:MM <heard|seen|text>". Not saved.
 enum class EFirstHow:uint8{Heard,Seen,Text};
 struct FFirstHourRec{FString Id;double Clock=0;EFirstHow How=EFirstHow::Text;};
 void FirstHourBeat(const TCHAR* Id,EFirstHow How);
 static void TellFirstHour(US47Main* Main,const TCHAR* Id,EFirstHow How);
 const TArray<FFirstHourRec>& FirstHourBeats() const{return FirstHourLog;}
 static const TCHAR* FirstHowWord(EFirstHow How){return How==EFirstHow::Heard?TEXT("heard"):How==EFirstHow::Seen?TEXT("seen"):TEXT("text");}
 // The pure rules (FirstHourSelfTest). The night-1 burst's hour (22:00 to 22:15 with the first hour, 22:00 to 23:15 without), its spread
 // (a branch back narrows it: 20 degrees with none, 12 with the west branch), and where it may come: in the building (1), in the truck
 // through its radio (2), or it waits (0). The beats each route is held to (Routes: 1 went out, 2 stayed home, 3 both), and the
 // longest stretch in real minutes between heard or seen beats (FirstRealMinutes), with the beats on either side of it.
 static double FirstBurstHourFor(int32 Seed,bool bFirstHour);
 static double FirstHourSpread(int32 Branches);
 static int32 FirstHourBurstVia(bool bForced,bool bInBuilding,bool bDriving,bool bFirstHourNight1);
 struct FFirstHourWant{const TCHAR* Id;double From,Until;uint8 Routes;};
 static const TArray<FFirstHourWant>& FirstHourWants();
 static double FirstHourLongest(const TArray<TPair<double,FString>>& Beats,FString& OutFrom,FString& OutTo);
 static bool FirstMorningDue(double Hour,bool bAtSaro,bool bDone){return !bDone&&bAtSaro&&Hour>=32.&&Hour<FirstFoundUntil+1.;}
 // Ward's receipt (no judgement of the photograph and no pay: PHOTO-OWN's Ward is Tom's to decide): the burst, the 00:41 slew and what is
 // filed with the case, the barn's frame (Frame: its id; empty for the stay-home route) or the printer's strip. Pure.
 static FString FirstHourTelex(const FString& BurstClock,double BurstAz,const FString& SlewText,const FString& Frame,const FString& FrameClock);
 static FString FirstHourCaseRow(int32 Test);
 static bool FirstHourSelfTest(TArray<FString>& Lines);
 // The night-1 burst went the first hour's way (its site at the barn, variant "firsthour"); the noon slip's wedge is kept on the map
 // beside the burst's (its circle ticked as followed up) while the burst's lead lasts.
 bool FirstHourSite() const;
 bool FirstHourKeepsWedge(int32 SlipDay,double Clock) const;
 // The small figure in the barn's hay door (glimpse_quarouble, S47Tripo5): shown (Foot in this area's three metres, facing Yaw) or
 // hidden; its drawn parts for the camera while shown (FS47FreeformDirector::TagPhoto: claim strange.visor.n1.barn, the enlarger's only).
 bool FirstHourFigure(bool bShow,const FVector& Foot=FVector::ZeroVector,double Yaw=0);
 bool FirstHourFigureShown() const{return bFhFigure;}
 bool FirstHourFigureSubject(FBox& OutBox,TArray<const UPrimitiveComponent*>& OutParts) const;
 // A developed print collected at the wet bench: with the barn figure's small target on it, a thought (S47PhotoLab, the game test).
 void FirstHourPrintCollected(const FString& ShotId);
 static constexpr const TCHAR* FirstHourBarnTail=TEXT(".barn");
 // The 00:41 turn's relays heard and its beacons held (the game test reads them), and the game test's paced seconds: what a hop of the
 // clock (TestAdvance) would have been at x1, so that the lessons' spacing and the Later timers keep their real pace.
 int32 FirstHourClacks() const{return FhClacks;}
 bool FirstHourBeaconsHeld() const{return FhBlinkN>0;}
 void DevOweAgain(){FirstDay.Again=1;FirstDay.AgainSeenS=0;FirstDay.AgainStamp=-1;} // F10 (N-15): night 2's swing owed
 void TestPaced(double Seconds){if(FMath::IsFinite(Seconds)&&Seconds>0)Paced+=Seconds;}
 // (Review, 22 Nov.) The schedule with the first hour (FirstBeats when it is on): the paced night and one printer line between 19:25 and
 // 19:50 (n1_watch: the night watch opens, the dishes on remote, where a burst would print), in the hour the 19:45 opening used to fill.
 static const TArray<FFirstBeat>& FirstBeatsFirstHour();
 // A player who stays at SARO, from the tables (the stay-home route's FirstHourWants, the schedule's beats a player in the building gets)
 // and the one anchor that is no table's (the dusk orb at 18:30): (hour, id), for the self-test's gap.
 static TArray<TPair<double,FString>> FirstHourHome();
 // Seen is a beat the player has in the picture: At (UE) projected into the middle of the view (a fifth off each side), no trace. A
 // watch logs Id as seen the first frame it is, within Seconds (paced) of now; never looked at, it is not a beat (the log says so).
 static bool FirstHourInView(const US47Main* Main,const FVector& AtUE);
 void FirstHourWatch(const TCHAR* Id,const FVector* AtUE,int32 N,double Seconds);
 static void WatchFirstHour(US47Main* Main,const TCHAR* Id,const FVector& AtUE,double Seconds);
 // The chores whose pay waits for the morning's slip, and the morning's steps done (the slip, Ward's receipt, the case: each tried
 // until it has gone, so that a Continue between them loses none), saved ("fhHeld", "fhMorning"). For the game test and F10.
 static constexpr int32 FhMorningSlip=1,FhMorningTelex=2,FhMorningCase=4;
 int32 FirstHourHeld() const{return FhHeld.Num();}
 int32 FirstHourMorningSteps() const{return FhMorning;}

 // NIGHT31-PLACES-20261114 (S47NightPlaces.cpp; TODO NIGHT31-20261108 and ANYWHERE-20261108, Tom 8 November: «hendelser ved gården
 // kan komme hvor som helst i verdenen»). Nine more of the night's happenings, each at one place of the catalogue beyond the farm and
 // made of what the world already has: its sounds, its lamps, the gas station's bay door, the needle's history, the night log.
 //   Heard  windmill_knock (the Baca windmill), school_swing (the school's playground), mine_knock (the old mine), bay_door (the gas
 //          station's service bay): heard from within a band of the place, stopped when the player comes up to it.
 //   Lit    cemetery_lamp (a lamp among the graves), shack_lamp (a lamp in the line shack), road_flare (a flare on the shoulder ahead):
 //          seen by their own light, out when the player comes up.
 //   Mark   cairn_stones (stones laid in a ring round the cairn), trough_birds (dead birds round the trough): left out there unseen,
 //          found close to in light, by day or by the lamp; they stir the needle while they stand.
 // Each one noticed leaves a night record (OUT ON THE LAND, the night log's SEEN AND HEARD, Dr. Ward's remark), something the
 // cb_echo voice can say back, and its place on the needle's history; the bay door stays up (a way into the station through the
 // bay, saved by the town's doors); the birds nobody found are talked of the next evening. Tiers, weeks and hours are director.json's.
 enum class EPlaceShape:uint8{Heard,Lit,Mark};
 struct FPlaceDef{const TCHAR* Id;const TCHAR* Place;EPlaceShape Shape;int32 FromDay;float Usual;double From,Span;bool bCalm;const TCHAR* Key;};
 static const TArray<FPlaceDef>& PlaceDefs();
 static const FPlaceDef* PlaceDef(const FString& Id);
 // The record one leaves (its key: Key followed by the night). Outcome 0: heard or seen from off; 1: walked up to it; 2: a mark found
 // after it was heard. Pure.
 static FString PlaceRecord(const FString& Id,const FString& Clock,int32 Outcome,const FString& Title);
 // The clock as a record says it, never on the minute that reads as Story's number.
 static FString PlaceClock(double Clock);
 static uint32 PlaceSalt(const FString& Id);
 // NIGHT31-PLACES review (14 November, «felt, not fired»), the rules by themselves:
 //  a light starts only with its place in front of the player (PlaceStartDeg, the cab's nose or the eye) and counts as seen within
 //  PlaceSeenDeg; a sound counts as heard within half of its reach, the cairn's stones within CairnHeardM; the windmill and the swing
 //  only below PlaceStillMph (the records say there was no wind); none on a Story night but F10's; whatever holds the ground ends at
 //  half past five or when the day turns (after a sleep nothing burns on into the morning); the marks are talked of from 19:30 to
 //  01:00 any evening after, until they are said or found. One never noticed spends neither the night's start nor its cooldown.
 static constexpr double PlaceStartDeg=35.,PlaceSeenDeg=22.,PlaceStillMph=5.,CairnHeardM=400.,PlaceTalkFrom=19.5,PlaceTalkUntil=25.;
 static bool PlaceInView(double OffDeg,double DistM,double MaxM){return OffDeg>=0&&OffDeg<=PlaceStartDeg&&DistM>=0&&DistM<=MaxM;}
 static bool PlaceHeardAt(double DistM,double MaxM){return DistM>=0&&DistM<=MaxM*.5;}
 static bool PlaceStill(double Mph){return Mph<PlaceStillMph;}
 static bool PlaceOver(double StartClock,double Clock);
 static bool PlaceTalkNow(double HourOfNight,int32 SiteNight,int32 Today){return SiteNight<Today&&HourOfNight>=PlaceTalkFrom&&HourOfNight<PlaceTalkUntil;}
 // What a driver on the CB says of one heard far off (Id a heard one) or of a mark the next evening; bPassed: as Dale passes it on.
 static FString PlaceWord(const FString& Id,const FString& Named,bool bPassed);
 static bool PlaceSelfTest(TArray<FString>& Lines);
 // M1-REACH-20261121 (S47M1Reach.cpp): the changes behind s47.m1.Reach, and their self-test.
 static bool ReachSelfTest(TArray<FString>& Lines);
 // A small sound at SARO (or the roof over the player) leaves its pencil mark and a line in the notebook (Director calls it as it starts).
 static void SmallTrace(US47Main* Main,const FString& Id,bool bForced);
 static bool IsSmallTraceId(const FString& Id);

 // A place for one of these, with what it needs: the catalogue's, or the land's own.
 struct FSpot{FString Place,Title;double X=0,Z=0;bool bSet=false;};
 struct FProp;
 // D48-20261110: what the camera may find among the drawn props of this area: its kind, the box round its drawn parts (UE) and those parts.
 // TOM-PHOTOCLAIM-20261117: Lights, its lamps lit now (UE world): a lantern, a flare or a lit window reads on the print by its glow.
 struct FPhotoSubject{FString Kind;FBox Box=FBox(ForceInit);TArray<const UPrimitiveComponent*> Parts;TArray<FVector> Lights;};
 void PhotoSubjects(TArray<FPhotoSubject>& Out) const;
 // PLASTER-CAST-20261114 (S47PlasterCast.h): what out on the land here a cast can be poured in, while the site stands: the prints
 // off the shoulder (one of the fours, or a long narrow one), the pressed feet of a landing's ring (not one the military raked),
 // the cattle's hoof prints running out of their ring. In this area's scene; the clock each is gone by is the site's own.
 void CastGround(TArray<S47Cast::FGround>& Out) const;
 // COW-TRACKS-20261122 (S47CowTracks.h, s47.cast.CowTracks): scenario K's claw grooves in the mud where it stood, while the mud is drawn:
 // a clawed print, filed with the clawed one's find of the mud (pump_mud_d<the night it came>; with s47.dossier.Later 0 with nobody).
 void PumpCastGround(TArray<S47Cast::FGround>& Out) const;
private:
 US47Main* M=nullptr;
 TSharedPtr<uint8> Life;
 TWeakObjectPtr<AS47Web> Scene;
 // What holds the ground now.
 struct FActive
 {
  FString Id,Variant,Place,Title;
  int32 Stage=0,Serial=0;
  double Age=0,Len=0,X=0,Z=0,Yaw=0,Clock=0;
  FVector At=FVector::ZeroVector,Dir=FVector::ZeroVector;
  bool bSeen=false,bForced=false,bDone=false,bDanger=false;
  // A danger counts when the player meets it (MeetDanger), not when it is drawn. Watch: until this age, the player out on foot is
  // taken (BeginOver), as under the light over the truck.
  bool bMet=false;double Watch=-1;
  // FIX10-9 (→ M3): seen from inside the SARO building (the figure on the rise through a control room window). Saved ("inside").
  bool bInside=false;
 } Now;
 // What stays out on the land after: a landing's ring, a stuck truck, a camper.
 struct FSite
 {
  FString Kind,Variant,Place,Title;
  int32 Night=0,Serial=0;
  double X=0,Z=0,Yaw=0,Az=-1,Spread=0,Until=0;
  // bKnown: a landing's bearing may go on the map (seen, logged or found); its Az is set when it comes down, known or not.
  bool bFound=false,bDone=false,bHeard=false,bKnown=false,bRumored=false;
  // MAP-DONE-CIRCLES-20261124: a burst's mark found at (clock; -1 not yet). Saved "markAt"; an older save's found mark takes the load's clock.
  double MarkAt=-1;
  // EVENTS-WAIT-20261127 (S47EventsWait.h): a reported one held past its time for the player, not come by dawn: the clock it was
  // missed at (-1 not). Saved "missedAt"; an older save has none.
  double MissedAt=-1;
 };
 // EVENTS-WAIT-20261127: told of (on the radio, by Dale, the rumour) the way FillMap and M1-REACH read it, for the kinds that are told.
 static bool SiteTold(const FSite& S);
 // For what the interaction list holds on to: lives as long as this does, across every Begin.
 TSharedPtr<uint8> Alive=MakeShared<uint8>(0);
 TArray<FSite> Sites;
 TSet<int32> HeldSiteSaid; // EVENTS-WAIT-20261127: the serials whose wait past their time was logged (not saved)
 // LOOP-4-20261109: where something stood out there that has since gone, and its night (saved, "past"; an older save has none).
 TArray<FStir> Past;
 TMap<FString,int32> LastDays;
public:
 // HOOK-WAITS-20261203: the day a happening last came (LastDays, saved; 0 never)
 int32 CameDay(const FString& Id) const{return LastDays.FindRef(Id);}
private:
 TArray<FString> Deeds; // what the player did, in a voice's words, for one that repeats it
 int32 Serial=0,HumorNight=-100,EchoFrom=0,LateNight=0,PlanNight=0,AheadNight=0;
 double AheadSeconds=0;
 bool bLate=false,bEchoArmed=false;
 // Tonight's draws: id -> the hour (of the night, 19 to 30) it may start from. Absent: not drawn. Never saved: from the seed.
 TMap<FString,double> Plan;
 // LOOP-R10A (the critic's paper play of nights 3-7): which of tonight's draws are the lead up to the danger's slot or the big night
 // (the dogs at -1.1 h, the animals at -0.55 h). Never saved: drawn with the plan.
 TSet<FString> Leads;
 // When each may be tried again after a refusal (main's own seconds), so that a refusal is not asked again every frame.
 TMap<FString,double> TryAt;
 // Between 23 and 01: something else came (bLate), and when the fallback may next try (game clock).
 double LateTryClock=0;
 FString HumorKind;
 FString LastArea;
 struct FSay{FString Text;double In=0;float Secs=6;};
 TArray<FSay> Says;
 TArray<TUniquePtr<FProp>> Props;
 // HOOF-PRINTS-20261115: the cattle ring's hoof prints where the cast hook points (S47HoofPrints.h; not saved: laid from the site)
 FS47HoofPrintCards Hooves;
 // IMPACT-SITE-20261117: what the big night's mark is dressed in while it is hot and after (S47ImpactSite.h; not saved: from the site)
 FS47ImpactSiteFx Impact;
 bool CattleHoofAt(const FSite& S,const FVector& At,FVector& Out,bool& bHard) const;
 // The passing over the truck, and the truck's electrics while it is over them.
 double DimLeft=0;bool bDimmed=false;
 // The counter.
 // D45-20261110: no tick debt any more (the counts are a Poisson process, S47Hap::PoissonCount): GmMeter is the dial's own count rate,
 // counts a second through its time constant, and bGmRoar whether the dense loop of counts is playing where it pegs.
 float Dose=0,Needle=0;double GmMeter=0,GeigerUpFor=0,GeigerNoteIn=0,GeigerReadFor=0; /* GeigerReadFor: EVIDENCE-DOSSIER slice 2, seconds out and near what came */ bool bGeigerUp=false,bGeigerHeld=false,bDevGeiger=false,bGeigerAway=false,bGmRoar=false;int32 GeigerLevel=0,GeigerSaid=0; /* TEXT-CALM-20261115: the level the counter reads (S47TickText::CounterLevel) and the one last said */
 TSet<FString> GeigerNoted;
 FS47GeigerSurvey Survey;int32 TakenSeen=-1;bool bSleeveSaid=false;bool bBodyHeld=false;double BodyStill=0;FVector BodyLast=FVector::ZeroVector;FString BodyLogged;/* N-64: held still to the body; where it stood; the places said this taking */ // GEIGER-USE-20261114 (bSleeveSaid: the sleeve has lifted the counter once this taking; TakenSeen: FS47FreeformSession::TimesTaken last seen; -1 not yet)
 // ---- the night ----
 void PlanTonight(int32 Night);
 // CHAIN-1-20261109: tonight's lead (above), and its draw at the end of PlanTonight.
 FLead LeadNow;
 void DrawLead(int32 Night);
 // CHAIN-5B-20261109: the night the word of tonight was said (WordOfTonight; saved, "wordNight"), and when the CB may next try it.
 int32 WordNight=0;double WordTry=0;
 // The night's own pace: one at x1 in play; F10's natural night runs its minutes at its speed, so what lasts is measured in the
 // night's minutes and not in seconds of the screen (critics, 8 November: at x30 a figure held the ground for twenty hours).
 double NightPace() const;
 double Paced=0; // main's seconds, at the night's pace
 // This week's row of the curve (director.json): how near things come, and the night's danger slot (an hour of the night; -1 none).
 double NearK=1,DangerAt=-1;
 static constexpr double DangerUntil=29.;
 // Measured for the log (Tom's critics: the run must say what the player met, how far off, and whether they noticed it).
 // M1-MEASURE-20261113: what the player met tonight from the other systems (a visit, a taking, the director's events, the highway's
 // light, the animals, the idle lure, the visitors), each told once a night by its own key. Only for the log; never saved.
 struct FTally{int32 Night=0,NStarted=0,NNoticed=0,NNear=0,NMet=0,NRefused=0;double Nearest=1e9;TArray<TPair<FString,int32>> Other;TSet<FString> OtherKeys;int32 NOther=0;FString LastOther;};
 FTally Tally;
 FString SummaryText() const;
 TSet<int32> NoticedSerials;
 TMap<FString,FString> RefusedSaid;
 // SUBSTITUTE-20261127 (s47.tension.Substitute): each draw's last refusal tonight, the stale draws whose swap found no stand-in (said
 // once), and at the night's end the draws that never started, with why (LogLapsed, from PlanTonight before the plan is redrawn).
 TMap<FString,FString> LastNo;
 TSet<FString> SwapSaid;
 // TRIGGERS-20261201 (s47.tension.Triggers): tonight's draws turned away for where the player is (PlaceRefusal): offers that wait at
 // their place to DangerUntil (Due, PromiseOwnEnd; S47Tension::OfferUntil). INTEG-FIX-20261201: saved with their night ("placeWaits",
 // "placeWaitsNight", optional: an older save has none); taken back by PlanTonight on that night (WaitsLoaded), after its reset.
 TSet<FString> PlaceWaits;
 TArray<FString> WaitsLoaded;int32 WaitsLoadedNight=0;
 void LogLapsed();
 // The first stand-in in Order that fits Sit and the rhythm's answer (Why: the verdict's reason for each); empty: none. Pure.
 static FString PickStandIn(const TArray<FString>& Order,uint32 Sit,const TFunctionRef<bool(const FString&)> Skip,const TFunctionRef<FString(const FString&)> Why);
 // HORROR-MORE-20261130 (s47.horror.StandInPlace 1): StartEvent's own place checks, dry: what each draw's Begin refuses first for WHERE
 // the player is (driving, at speed, on foot, in the SARO building, the lamp, the CB or walkie), with the same words; empty: the place
 // fits (the finer ones, a house in sight or open ground, are still the Begin's). FPlaceNow is SituationNow's finer half. Pure.
 struct FPlaceNow{bool bDrive=false,bSpeed=false,bOutdoors=true,bSaroArea=false,bSaroBuilding=false,bLand=false,bLamp=false,bCb=false,bCall=false,bCounty=false,bRadio1420=false,bBurstVia=false;};
 static FString PlaceGate(const FString& Id,const FPlaceNow& P);
 FPlaceNow PlaceNow() const;
 static bool StandInPlace();
 mutable TSet<FString> LateDrawSaid;
 void CloseTally(int32 NewNight);
 void Refused(const FString& Id,const FString& Why);
 // Where the player stands, in this area's terms: the cab when driving.
 FVector PlayerAt() const;
 double AwayFrom(const FVector& At) const;
 // From the player to the one on the ground now, or to what it left; -1 when it has no place (a word on the radio).
 double AwayNow(const FString& Id) const;
 // Sounds left at a lasting thing (the cattle, the camper's generator, the projector): started near, stopped away.
 TSet<FString> LoopsOn;
 double SoundNext=0;
 void SiteSounds();
 // Before an observation too, now and then, a far cue: not only before a danger.
 mutable FS47RoswellWorld Sight;
 double HourOfNight(double Clock) const;
 bool Due(const FString& Id) const;
 bool MayStart(const FString& Id);
 bool StartEvent(const FString& Id,const FString& Variant,bool bForced,FString& Why);
 void EndEvent(bool bEvidence);
 void StepEvent(double Dt);
 void StepSites(double Dt);
 void StepLate();
 // M1-FLOOR-20261112: the night's floor (FloorOpen). FloorNight: the night it offered (saved); NoticedNight: the last night something
 // was noticed (saved); FloorWarned: the event the animals went ahead of for it, let through loosened when it comes; bFloorTry: the
 // rhythm is asked loosened (MayStart) while the floor tries.
 void StepFloor();
 // The floor's event or unease has started: the night has had its floor (saved, and an autosave asked for).
 void FloorStarted(int32 Night);
 int32 UneaseSerial=0; // M1-UNEASENOTICED-20261122: the serial the unease just fired was counted under
 int32 FloorNight=0,NoticedNight=0,FloorNoneNight=0;double FloorTryClock=0;bool bFloorTry=false;FString FloorWarned;
 int32 KeptNight=0,KeptNoneNight=0; // WARNING-KEPT-20261124: the night a kept warning's danger started; the night its none was said
 // Drawing to where the player is (coordinator, 8 November): a draw that cannot happen there gives its place to one that can.
 uint32 SituationNow() const;
 static uint32 NeedMask(const FString& Id);
 TArray<FString> SwapOrder(int32 Night) const;
 void StepSwap();
 // M1-WHEREIAM-20261122: a draw turned away for its PLACE (not driving, not in the building, no view) is drawn again among what fits
 // where the player is now, at most three a night. Rhythm, day and tier refusals stand. True when it gave its place to another.
 static bool PlaceRefusal(const FString& Why);
 static bool SiteMissing(const FString& Why); // M1 proof 22 Nov: the refusal says the place has nothing of its own (s47.m1.RedrawSite)
 static FString PickRedraw(const TArray<FString>& Order,uint32 Sit,const TSet<FString>& Skip);
 bool RedrawForPlace(const FString& Id,const FString& Why);
 int32 RedrawNight=0,RedrawCount=0;double FigureNudgeAt=0;
 TSet<FString> SiteRefused; // M1 proof 22 Nov review: tonight's happenings that found no site of their own here, not drawn back in (RedrawForPlace)
 // M1-LULL-20261122: the lull fill (StepLull). LullDue: 75 game minutes (LullMinutes) since the last notice, 19:00 to 05:30, under LullMax fills.
 // LullLastNight/LullLastH: the last notice (any kind, LullNoticed); LullBaseH: where tonight's count began; LullHoldH: the last fill's hour.
 static constexpr double LullMinutes=75.;static constexpr int32 LullMax=2;
 // LOOP-CURVE-20261123 (s47.loop.WeekRise): Minutes and Most by the week (S47WeekCurve::LullMinutesFor, LullMaxFor); the defaults as before.
 static bool LullDue(double Hour,double LastNoticedHour,int32 Done,double Minutes=LullMinutes,int32 Most=LullMax);
 void LullNoticed();
 void StepLull();
 int32 LullNight=0,LullCount=0,LullLastNight=0;double LullBaseH=-1,LullLastH=-1,LullHoldH=-1,LullTryClock=0;
 // T16-17 (15) TAPE-LULL-20261124 (s47.loop.TapeLull 1; 0 = as before): «hendelser under opptak». While the field recorder runs (FS47Tape::
 // Recording, carried by the player), the lull fill may come after TapeLullMinutes of tape with nothing noticed (since the recording
 // began and since the last notice), once a night, on tonight's draw (TapeLullChance: 0.5 in week 1, 0.7 in week 2, 0.85 from week 3),
 // one over the night's lull count at most. Only what is heard at the player (the lull's heard pass, then unease where one sits), so it
 // is on the tape; never the strong pass, never a danger, never near contact. The tiers, the rhythm (Busy, MayStart), the big night and
 // a calm night's rules stand as for any lull fill. Nothing is saved: a recording on Continue starts its count again.
 static constexpr double TapeLullMinutes=12.;static constexpr int32 TapeLullMost=1;static constexpr uint32 SaltTapeLull=0x5441504cu;
 static bool TapeLullOn();
 static float TapeLullChance(int32 Night){return Night<2?0.f:Night<8?.5f:Night<15?.7f:.85f;}
 // Pure: the tape's fill due now. RecFromH: the night hour the recording was first seen running (<0: not running); TapeDone: tape
 // fills tonight; Roll: tonight's draw (FS47NightRhythm::Roll with SaltTapeLull); Most: tonight's lull most (LullMaxFor).
 static bool TapeLullDue(int32 Night,double Hour,double LastNoticedHour,double RecFromH,int32 Done,int32 Most,int32 TapeDone,float Roll);
 int32 TapeLullNight=0,TapeLullDone=0;double TapeFromH=-1;
 // TAPE-LULL-20261124 review: the pieces of unease that are a sound at the player (the alarm, knocks, steps, the dog, the tap, the radio,
 // the phone, the laugh, the hum stopping), the only ones the tape's fill may use; not the shadow under the door, the lamps or the birds.
 static bool UneaseHeard(int32 I);
 // LOOP-R10A: a lead the player cannot hear where they are (the dogs and the animals are out on foot only) is given, at its own hour
 // and not an hour late, to a small thing of the Director's heard indoors (S47SmallHints): the crickets stop for the dogs, taps along
 // the fence (at SARO) or the roof (elsewhere) for the animals. The night's forewarning goes with it (S47HapOmen::Forewarn).
 // LeadIndoorAlt: pure, the hint for lead Id planned at At, at hour H in situation Sit; nullptr while it is not that.
 static const TCHAR* LeadIndoorAlt(const FString& Id,double H,double At,uint32 Sit);
 // The danger's lead, as PlanTonight draws it (Leads: what was added as a lead).
 static void DangerLead(TMap<FString,double>& InPlan,TSet<FString>& InLeads,double InDangerAt,int32 Night);
 // DARK-OUT-20261117: the hour the night's build-up (DangerLead, PlanCues) leads to: the slot's SARO hour, or the county's (Out) when one
 // of the outdoor shapes is planned there, whichever is sooner, so that the dogs and the cues always come before it. Pure.
 static double LeadHour(double At,double Out,bool bOutShape){return bOutShape&&Out>0?(At>0?FMath::Min(At,Out):Out):At;}
 double LeadAt=-1; // tonight's LeadHour (PlanTonight), what PlanCues leads to
 // LOOP-R13A (Tom's integration critic, 17 November: the leads and the hush followed different hours). The build-up follows the player:
 // out in the county (bAway: AwayOutdoorsNow) with an outdoor shape planned (Out > 0), the county's sooner hour (LeadHour); at SARO and
 // under a roof the slot's own SARO hour (At), so that a desk-stayer does not hear the dogs go quiet hours before anything can come. Pure.
 static double LeadWhere(double At,double Out,bool bAway){return bAway?LeadHour(At,Out,Out>0):At;}
 double DangerOutAt=-1,LeadOutAt=-1; // tonight's slot out there (raw), and the same when an outdoor shape is planned at it (else -1)
 bool bLeadsMove=false,bLeadAway=false; // the leads are the slot's (DangerLead, not the big night's) and move; where the player was last
 // Moves what is still to come of the slot's leads (dogs_hush, animals_flee) and the cues before it to LeadWhere now. StepSwap's pace.
 void StepLeadsWhere(double H);
 // Day: the game's day (LastDays, saved, so that a Continue inside its window does not hear it again). OutAlt: what it became.
 // Without a game (the self-test) only the plan and LastDays move.
 bool StepLeadIndoors(double H,uint32 Sit,int32 Night,int32 Day,FString* OutAlt=nullptr,FString* OutLead=nullptr);
 double SwapTry=0;
 void StepSays(double Dt);
 void Say(const FString& Text,double In=0,float Secs=6);
 void Cb(const TArray<FString>& Lines,const FString& Voice,bool bWrong,TFunction<void()> OnHeard=nullptr);
 // A stranger's word that need not be heard on a CB: on one if one is to hand, otherwise Dale passes Passed on over the walkie.
 // OnDale (DALEHINT-20261117): called as well once Dale has passed it on, never for the CB (FS47Predecessor::WillAsk: what he sent
 // the player to check).
 void Tip(const TArray<FString>& Lines,const FString& Voice,const FString& Passed,TFunction<void()> OnHeard=nullptr,TFunction<void()> OnDale=nullptr);
 // Dangers met in this game (saved): humour waits for the first. The humorous ones seen, so that the small man comes last.
 int32 MetTotal=0;TArray<FString> HumorSeen;
 // The night a figure was asked for on the next photograph: it is not carried into another night.
 int32 GhostNight=0;
 // What a voice may say back to the player (cb_echo): only what they really did, never humour or F10.
 void Deed(const FString& Text,bool bEcho=true);
 // The danger on the ground is met: counted now (FS47Rhythm::Began), and shown in stress and the rest it blocks.
 void MeetDanger();
 // The watch over a danger: the player out on foot is taken.
 void StepWatch();
 // What is drawn for each, put away when it is over or the game stops (and the room's television with it).
 void PutAway(const FString& Id);
 // Something was seen or heard (StepLate between 23 and 01: only what the player noticed near them counts; the log and the tally).
 // Dist: how far off it was, -1 where the player is. How: by sight, sound, the radio, the hand.
 void Noticed(const FString& Id=FString(),double Dist=-1,const TCHAR* How=TEXT("here"),int32 Ser=0);
 // What the spoken words call a place: never a sign's capitals.
 static FString Spoken(const FString& Title);
 // Before a danger that is drawn, one or two small things, closer each time; on other nights now and then the same with nothing after.
 // bCounty (round 12d): before a glimpse drawn for the county's dark (before SARO's glimpse hour): given only to one out there.
 // Before (LOOP-R13A): hours ahead of the slot's lead hour, -1 not one.
 struct FCue{double Hour=0;int32 Kind=0;bool bDone=false,bCounty=false;double Before=-1;};
 TArray<FCue> Cues;
 // LOOP-R13A (3): the leads still ahead of hour H (and the cues before the slot) to lead hour To. Pure.
 static void MoveLeads(TMap<FString,double>& InPlan,const TSet<FString>& InLeads,TArray<FCue>& InCues,double H,double To);
 void PlanCues(int32 Night);
 void StepCues();
 // A small thing that dips the room's hum or the lamp is undone at this (main's seconds); -1: nothing to undo.
 double ToneBack=-1;
 // What nobody saw comes back as talk the next evening (StepSites): when that may next be tried (main's seconds).
 double RumorTry=0;
 // A draw has its window: an hour and a half from its time, then it is gone (or given to one that fits, StepSwap).
 // HORROR-MORE-20261130 (s47.horror.DrawWindow 1): three hours, so a draw the player is away from waits for them longer; 0 = 1.5.
 static constexpr double DrawWindowOld=1.5,DrawWindowLong=3.;
 static double DrawWindowWith(bool bLong){return bLong?DrawWindowLong:DrawWindowOld;}
 static double DrawWindow();
 // LEAD-FIX-20261110: hours of the night each draw was held back by a pointed landing sitting on the ground (S47Hap::SitHold), added
 // to its window (Due) so it comes right after instead of losing its night; and the clock when that was last counted (-1: not sitting).
 TMap<FString,double> SitHeld;double SitHeldClock=-1;
 // Between 23 and 01: tonight's hour for the reserve, and the nights that keep a hush instead.
 double LateAt=24.5;bool bLateHush=false;
 // The truck walked back to after a while away (hood_warm, truck_tracks): main's seconds then, and how long away (game seconds).
 double ReturnedAt=-1e9,ReturnedAway=0;
 // The missing man's pickup: noted, and called in at the next CB or phone.
 void StepReport();
 // Which unease came last on which night: the ones of the last three nights wait at the back.
 TMap<int32,int32> UneaseLast;
 // Synthesised sounds the recordings lack: a whisper, a far laugh, many wings, the truck's alarm (made once, kept in the audio).
 FString Synth(const TCHAR* Name);
 // ---- each one ----
 bool BeginCar(bool bForced,FString& Why);
 bool BeginCattle(bool bForced,FString& Why);
 bool BeginStranded(const FString& Variant,bool bForced,FString& Why);
 bool BeginEcho(bool bForced,FString& Why);
 bool BeginLanding(bool bForced,FString& Why);
 FSpot SpineLandingSpot() const;
 void LeaveLandingRing(const FSpot& Spot,int32 Night,int32 SiteSerial,double Clock);
 void LeaveRoadTracks(int32 Night,int32 SiteSerial,double Z,double Off,bool bLow);
 void LeaveMissedSpineTrace(int32 Night);
 // TOM-1127-22 (s47.spine.Week1b night 2, s47.spine.Weeks24 nights 8 and 22, S47SpineWeek1.h): the night's row as scheduled now
 // (nullptr: none), the first big night it reads (as happened, else as planned), a row never met (pencilled missed at its place, the
 // slip owed), and every frame the cow not looked at by dawn and the slip the morning after.
 const S47SpineWeek1::FRow* SpineRowOf(int32 Night) const;
 int32 SpineBigNight() const;
 void MissSpineRow(const S47SpineWeek1::FRow& R,int32 Night);
 void StepSpineRows();
 // The nights whose row's happening began ("spineDone"), missed with the place's title ("spineMissN"/"spineMissT"), their slip read
 // ("spineSlips"). Saved; an older save has none.
 TSet<int32> SpineDone,SpineSlipsRead;
 TMap<int32,FString> SpineMissed;
 // Review (1 Dec): the nights whose row was open at some moment (S47SpineWeek1::OpenNow; "spineOpen", saved; an older save has none,
 // and its row lapses unmissed), what held it now (SpineHeldBy), and the big night's planned night cached per night and round
 // (SpineRowOf asks it every frame; cleared in PlanTonight).
 TSet<int32> SpineOpen;
 S47SpineWeek1::FHeldBy SpineHeldBy(const S47SpineWeek1::FRow& R,int32 Night) const;
 mutable int32 SpineBigKeyNight=-1,SpineBigKeyRound=-1,SpineBigKeyPast=-1,SpineBigKeyFirst=-1,SpineBigPlanned=0;
 // TOM-1127-22 (s47.spine.Weeks24b, S47SpineBeats.h): the chain's beats, what has come, been missed, been open, been come to and had its
 // slip read, and night 10's report ("spineBeats", saved; an older save or a new game has none). Not saved: how long the low lights have
 // had the player near on night 10 (SpineSeesFor) and when the drowning is asked next (SpineDrownTry, on Paced), and when a beat's visit is asked next (SpineVisitTry).
 S47SpineBeats::FState SpineBeats;
 double SpineSeesFor=0,SpineDrownTry=0,SpineVisitTry=0;
 // Review (1 Dec): tonight's beats live (SpineBeatLive) and refused by the Director's own rules (SpineVisitRefusal), asked every couple of
 // seconds of the night's pace and on a new night (SpineCacheNight), so that neither the step nor TONIGHT/NOW asks them every frame.
 int32 SpineCacheNight=-1;
 uint32 SpineLiveBits=0,SpineRefusedBits=0;
 double SpineCacheAt=-1;
 bool SpinePaleSaid=false; // night 10: why no figure_near was added, said once (not saved)
 bool SpineBeatLive(const S47SpineBeats::FBeat& B,int32 Night) const;
 void StepSpineBeats(double Dt);
 void MissSpineBeat(const S47SpineBeats::FBeat& B);
 void SpineReport(const TCHAR* How);
 struct FFencePaleRun
 {
  TSharedPtr<FS47PaleBody> Body;
  TWeakObjectPtr<AS47Web> Web;
  FVector At=FVector::ZeroVector;
  double Yaw=0,HeadYaw=0,Age=0,SeenFor=0,RetreatLeft=0;
  bool bActive=false,bSeen=false,bRetreating=false,bDevForced=false;
 };
 FFencePaleRun SpineFencePale;
 // bDevForce: bypasses SpineBeatLive/Ready (e.g. farm-mission row hold) for F10 dev testing; keeps area/safety gates.
 void StepSpineFencePale(double Dt,int32 Night,double Hour,double Clock,const FString& Area,bool bDevForce=false);
 void StopSpineFencePale();
 double N3AwayPrevClock=-1.;
 // ANYWHERE-20261108: a landing that came down unseen and unlogged is called in by somebody out there who saw it, on the CB or
 // through Dale on the walkie (CallNow). Nothing is marked until the call is really heard (CallHeard). False: nothing to hear it on.
 bool CallInLanding(FSite& R);
 // How a call from out there reaches the player now: the CB in the seat, Dale audible on the walkie in hand, or neither.
 uint8 CallNow() const; // S47Hap::ECallBy
 // The call about the site with this serial (a landing, a stuck driver's truck) has really been heard: OnHeard of Cb/Tip/Report.
 void CallHeard(int32 Ser,uint32 Gen);
 static bool RumorOpen(const FSite& Site,double Clock);
 void RumorHeard(int32 Ser,uint32 Gen,double Clock);
 void StepRumors(double Clock);
 // The OnHeard for a call about this serial, of this session (CallGen).
 TFunction<void()> HeardHook(int32 Ser);
 // A site whose call is sent now: on the list first (a call heard at once finds it), then Send is given the OnHeard to pass on.
 void PostCall(FSite&& Site,const TFunction<void(TFunction<void()>)>& Send);
 // A stuck driver's truck whose call was never heard by Due (or has no call on its way: lost to a Continue) is let go. Pure.
 static bool CallLapsed(const FSite& S,const double* Due,double PacedNow);
 void StepCalls();
 // Pure: how far off the true line a called-in bearing is drawn, within half the spread, at least CallMinOff degrees.
 static double CallOffset(float Roll,double Spread);
 static constexpr double CallMinOff=5,CallWaitS=600;
 TMap<int32,double> CallsDue; // serial: Paced by which its call should have been heard (not saved)
 uint32 CallGen=0;
 // Pure. A call heard (bFresh: on the site's own night; after it, heard of and nothing on the map, a driver let go): the site is heard of; a truck goes on the map by that; a landing's bearing only when bPin (LOOP-4: at SARO
 // only with the night's one pointing-out, CallPins), wide (at least Wide degrees) and drawn within that by Roll, never exact.
 // True: something new went on the map. Never for one found or done.
 static bool CallMarks(FSite& S,bool bFresh,bool bPin,const FVector2D& Saro,float Roll,double Wide);
 static constexpr bool CallPins(bool bLanding,bool bAtSaro,bool bPointOutLeft){return !bLanding||!bAtSaro||bPointOutLeft;}
 static constexpr double CallSpread=30;
 bool BeginAhead(bool bForced,FString& Why);
 bool BeginHitcher(bool bForced,FString& Why);
 bool BeginRv(bool bForced,FString& Why);
 bool BeginHumor(const FString& Variant,bool bForced,FString& Why);
 // Variant: "nordic" or "cosmic" (F10), or "shade"; empty: the seed's (S47RoadGlimpse::FigureFor).
 bool BeginFigure(const FString& Variant,bool bForced,FString& Why);
 void StepFigure(double Dt);
 // The crossing far ahead now on the road (road_glimpse): its body, side, distance, and whether it stops or leaves prints.
 S47RoadGlimpse::FPlan Glimpse;
 // What the figure did, for the one record at the end: each time it stood and was seen, how far and which way.
 TArray<FString> FigureSeen;
 double FigureSeenFor=0;int32 FigureStageSeen=-1;
 // PHOTO-SNEAK-20261130 (Gruppe 2, 4; s47.photo.SecondLook): seen, and gone without taking anyone, the figure stands once more, a
 // second look, FigureBack seconds of the night's pace later (30 to 90), off to another side of the player than where it went, if
 // the night's rules still have the ground for it (stage 10 of StepFigure: seen for its while, lit, come at or left long enough, it
 // is gone for good; no light, no taking, not the night's danger: Now.bDanger false). Once a night, shared (FS47Glimpses::SecondLookFree). Not saved: a Continue forgets one due.
 double FigureBackAt=-1,FigureBackClock=-1;int32 FigureBackNight=0;
 FVector FigureBackFrom=FVector::ZeroVector;FString FigureBackBody,FigureBackTitle,FigureBackPlace;
 void StepFigureBack(); // its due time and the night's rules (FS47Glimpses::BackDue), from Step
 bool BeginFigureBack();
 void StepCar(double Dt);
 // CLOSE-ENCOUNTERS-20261118 (CE-5): the flashlight's flashes at lights over a place (not saved: a pattern is seconds long), and the
 // lights' answer, blinked back (SignalBack: dark and bright steps still to come, at SignalNext, main's seconds).
 void StepSignal();
 // SCEN-GRADE-20261122 (S47GradePlay.cpp): the scenario's state (saved "grade"), the place and the night F10 or the test forced, the night
 // kept to it (the test's), what is drawn and heard (the thing, the figure, the glint, the holes; the hum at it and at the stake, high in
 // the warning), the legs held (the walker's MoveScale is this scenario's while so), the fade after the lost minutes, the lamp's flicker,
 // the needle's next toast, when 1420 or the CB may be tried, and the place's index (no string made each frame). GradeNearM: the player's
 // road metres from it at the last step (GradeHolds); bGradeTaking: only while its taking's FS47Taken::TakeNow runs (HoldsTaking: the
 // held legs' meeting, already counted, ends in it).
 FS47Grade QGrade;
 FString GradeDevPlace;
 bool bGradeForce=false,bGradeAlone=false,bGradeShown=false,bGradeHum=false,bGradeHumHi=false,bGradeStakeHum=false,bGradeHeldMove=false,bGradeVisorShown=false,bGradeHolesShown=false;
 bool bGradeTaking=false;
 int32 GradeNeedleNight=0,GradeFileKinds=0;
 double GradeFadeLeft=0,GradeFlick=-1,GradeNeedleIn=0,GradeCallTry=0,GradeLostClock=0,GradeBodyTry=0;
 double GradeNearM=1e9;
 FString GradeLostAt;
 S47FigureLife::FLife GradeLife; // FIGURE-LIFE-20261122: the figure's breath, sway and look (not saved: it starts still each time it stands)
 void StepGrade(double Dt);
 void GradeRelease();
 void GradeHide(bool bHoles);
 void GradeFile(int32 Night);
 int32 GradePlaceIndex() const;
 // SCEN-CATTLEGUARD-20261121 (S47CattleGuardPlay.cpp): the scenario's state (saved "cguard"), the place F10 or the test gave it, its rules
 // live for the test, the crossing it asked for (bGuardStart while StartEvent runs; bGuardLive while that road glimpse is under way),
 // where and from which side, the radio's beat, the coyotes running, and when a refused crossing may be asked again.
 FS47CattleGuard CGuard;
 FString GuardPlace;
 bool bGuardTest=false,bGuardStart=false,bGuardLive=false,bGuardHiss=false;
 double GuardAhead=90,GuardSide=1,GuardBeatAt=0,GuardTry=0,GuardCallTry=0,CoyAge=-1,CoyZ=0;
 int32 GuardRefusedNight=0;
 void StepCattleGuard(double Dt);
 void GuardBeat(double Beat);
 void GuardProps(const FS47EventPlace& Pl,bool bSigns,double Dt);
 void GuardCrossed(bool bSeen);
 // SCEN-SIEGE-20261122 (S47SiegePlay.cpp): the scenario's state (saved "siege"), what is drawn of it (S47SiegePlay.cpp's own, built once),
 // the place the test or F10 forced, and its taking under way (the same meeting: HoldsTaking).
 FS47Siege SiegeS;
 TSharedPtr<struct FS47SiegeWorld> SiegeW;
 FString SiegeDevPlace;
 bool bSiegeTest=false,bSiegeTaking=false;
 void StepSiege(double Dt);
 void SiegeStop();
 void SiegeReset(); // (Begin: the world side's try-timers and per-run state; the built things stay)
 // SCEN-CAIRN-20261121 (S47CairnPlay.cpp): the scenario's state (saved "cairnman"), the place the test gave it, the test's night,
 // where he stands (road-local), his body shown, and the chord on the car radio (its cursor in the signature).
 FS47Cairn CMan;
 FString CairnDevPlace;
 bool bCairnTest=false,bCairnShown=false,bCairnChord=false;
 double CairnAtX=0,CairnAtZ=0,CairnChordAt=0;
 void StepCairn(double Dt);
 // SCEN-SCHOOLYARD-20261121 (S47SchoolYardPlay.cpp): the scenario's state (saved "schoolyard"), the place and the visit the test forced, the visit
 // ended and handled, a body seen, how many came, the night the group was drawn, the swing's pendulum and the bell's kick, which props stand
 // (a bit each), and when the caller may be asked again.
 FS47SchoolYard SYard;
 FString YardDevPlace;
 bool bYardTest=false,bYardForceVisit=false,bYardEnded=false,YardSawBody=false;
 int32 YardGroupNight=0,YardGroupCount=0,YardSwingDir=0,YardSwingBeat=0;
 uint32 YardUp=0;
 double YardCallTry=0,YardSwingAge=0,YardSwingPrev=0,YardBellKick=0;
 void StepSchoolYard(double Dt);
 void SchoolYardProps(const FS47EventPlace& Pl,const FS47SchoolYard::FOut& O,const FS47SchoolYard::FIn& In,double Dt);
 // SCHOOLYARD-APRON-20261122: WorldOf, lifted onto a site's floor laid over the land there (the school's apron over its ground cut).
 bool SchoolYardWorld(double RoadX,double RoadZ,FVector& Out) const;
 // M1-FARSIGNS-20261121 (S47FarSigns.h, S47FarSignsPlay.cpp): the far signs of scenarios C, E, F and G, for the player at SARO or on the road.
 FS47FarSigns::FRun FarRun;
 void StepFarSigns(double Dt);
 bool FarRunDone(FS47FarSigns::EKind K,int32 Night,bool bRoad) const;
 // SCEN-PUMP-20261122 (S47PumpPlay.cpp): the scenario's state (saved "pump"), and what is drawn and heard for it and the lift's hold on the
 // view (not saved); PumpStop lets all of that go.
 FS47Pump PumpS;TSharedPtr<struct FS47PumpWorld> PumpW;
 void StepPump(double Dt);
 void PumpStop();
 // SCEN-SHADOWMAN-20261121 (S47ShadowManPlay.cpp): the scenario's state (saved "shadowman"), the test's night, his body drawn, the projector's
 // loop and the forced show, the light's flicker next at, the forewarning told tonight, the chase's record waiting for its end.
 FS47ShadowMan SMan;
 bool bShadowTest=false,bShadowShown=false,bShadowLoop=false,bShadowProj=false;
 int32 ShadowTipNight=0;
 double ShadowRaggedNext=0;
 void StepShadowMan(double Dt);
 // SCEN-HAULROAD-20261122 (S47HaulroadPlay.cpp): scenario N's state (saved "haulroad"), its drawn parts and timers, its test's night.
 FS47Haulroad Haul;TSharedPtr<FS47HaulWorld> HaulW;bool bHaulTest=false;
 void StepHaulroad(double Dt);bool HaulHolds() const;
 void FillHaulroadMap(FS47MapView& View) const;void HaulroadPhotoSubjects(TArray<FPhotoSubject>& Out) const;
 // SCEN-CE5-20261121 (S47ExposedPlay.cpp): scenario H's state (saved "ce5"), the exposed night's (saved "exposed"), the test's place,
 // where the one who shines stands (road-local), its lights' answer blinking (dark and bright steps still to come at Ce5BlinkNext),
 // its pattern counter, and the ladder's step drawn now (ExShown, ExAt in this area, ExT main's seconds it began; ExPhase its own
 // stage; ExSeen how long it has been seen; ExBack one of its things to put away), the pattern blinked by a lamp (ExBlink*), the dishes.
 FS47Ce5Lights Ce5L;FS47Exposed ExN;
 FString Ce5DevPlace;
 bool bCe5Test=false,bCe5Shown=false;
 double Ce5AtX=0,Ce5AtZ=0,Ce5BlinkNext=0;int32 Ce5Blink=0,Ce5Pip=0;
 S47CloseEncounter::FSignalCount Ce5Signal;
 int32 ExShown=0,ExPhase=0,ExTimes=0,ExBlink=0,ExDish=0,ExVariant=0;
 FVector ExAt=FVector::ZeroVector;FString ExArea;
 double ExT=0,ExSeen=0,ExBlinkNext=0,ExDishNext=0,ExYaw=0,ExNoteClock=0;
 bool bExTruckLit=false,bExCattle=false,bExPrints=false,bExMorning=false,ExLit=false;
 FVector ExCattleAt=FVector::ZeroVector,ExPrintsAt=FVector::ZeroVector;FString ExCattleArea,ExPrintsArea;
 void StepCe5(double Dt);
 void StepExposed(double Dt);
 void StartExposed(int32 Pattern,const FString& Place);
 bool ExposedStep(int32 Step,double Dt,double Clock); // true: the step is over (done)
 void ExposedHideAll();
 void ExposedKeep(int32 Step,int32 Variant);
 void ExposedBeeps(int32 Pattern,double After);
 void ExposedMorning(double Clock);
 // SCEN-REDHILL-20261122 (S47RedHillPlay.cpp): the scenario's state (saved "redhill"), the test's and F10's place and night, and what it
 // keeps in the world (its mist, the camera's grade, the lamp's sag, the legs, the faint's fade: FS47RedHillWorld, made there).
 FS47RedHill RHill;
 FString RedHillDevPlace;
 bool bRedHillTest=false,bRedHillForced=false;
 TSharedPtr<struct FS47RedHillWorld> RHillW;
 void StepRedHill(double Dt);
 void RedHillStop();
 bool RedHillSource(FVector& OutAt,float& OutK) const; // the counter's source at the top, in this area (FS47Happenings::DoseAt)
 // Shows the first N parts of a shown prop (the prints coming one by one); a figure's beam from a point onto it (Cd 0: off).
 void PropPartsUpTo(FProp& P,int32 N);
 void PropBeamFrom(FProp& P,const FVector& From,double Cd,double Head);
public:
 // WALKIE-CE5-20261118: the light signal's own condition (StepSignal): their lights (the dishes', a landing's) hang over a place and
 // are seen now. Place: what to call it in the record. The walkie on channel 3 asks it (FS47FieldRadio).
 bool LightsSignal(FString* Place=nullptr) const;
private:
 int32 SignalBack=0;double SignalNext=0;
 S47CloseEncounter::FSignalCount Signal; // the flashlight's or the truck spotlight's flashes (SPOTLIGHT-CE5-20261118)
 void StepCattle(double Dt);
 void StepLanding(double Dt);
 void StepHitcher(double Dt);
 void StepHumor(double Dt);
 // The rest of the 31 (S47Happenings.cpp, "the rest of NATTHENDELSER-31").
 bool BeginMore(const FString& Id,const FString& Variant,bool bForced,FString& Why);
 bool StepMore(double Dt);
 void UsePhone();
 // ARCADE-WAKES-20261122 (S47ArcadeWakes.cpp): the cabinet outside the Mesa Diner wakes. Its run is not saved: a Continue cuts it (the
 // day is not spent unless it was noticed), and it may come again in its window. Echo: what its screen and its tune play back; Start: the
 // loop's first beat on ArcadeNow's clock (the audio's, so the picture keeps time with the tune); Down: when it began to shut off.
 bool BeginArcade(bool bForced,FString& Why);
 bool StepArcade(double Dt);
 void EndArcade(int32 Outcome);
 void KeepArcade(int32 Outcome);
 void PutAwayArcade();
 double ArcadeNow() const;
 // Cab: the cabinet it woke (compared, never read: a scene built again mid-run ends it); bRoad: Now.X and Z are the cabinet's, road-local.
 struct FArcadeRun{S47ArcadeWakes::FEcho Echo;const FS47ArcadeLive* Cab=nullptr;double Start=0,Down=-1,ScoreUntil=-1;int32 Shown=-1,Outcome=0;bool bAudio=false,bOwn=false,bScored=false,bLoop=false,bRoad=false;FString Letters;} Arcade;
 // PHOTO-LOOP-20261122 (S47DriveOut.cpp, S47PhotoLoop.h, s47.photo.DriveOut): the harmless thing to drive out to, beside the night's
 // happenings (it holds no ground, is no danger and asks nothing of the rhythm). On its night (S47PhotoLoop::Tonight) its call comes once
 // the ANYWHERE way (Tip: a stranger's own words on the CB, or Dale's gist on the walkie); heard on its night (DriveOutHeard) it is a note
 // and a vague circle on the map (FS47Places::CallCircle, its To the gate). The rig stands at the gate while the circle is live in the dark,
 // or while the player is still by it (StepDriveOutRig), backs the last metres as the player comes, and once seen is a night record (made out
 // near, the record says so). Not saved here: after a Continue the rig stands again from its circle, and the call is never made twice.
 void StepDriveOut(double Dt);
 void StepDriveOutRig(double Dt);
 void DriveOutHeard(int32 Night,uint32 Gen,const FString& Place,const FString& Title,double X,double Z);
 void HideDriveOut();
 double DriveOutTry=0,DriveOutAge=-1,DriveOutSeeIn=0;int32 DriveOutCalled=0,DriveOutNear=0,DriveOutKeyDay=0;bool bDriveOutShown=false;FString DriveOutKey;
 // PLAY-1126-08 (s47.events.CattleRig2): the new rig's sight asked four times a second until it starts backing, the cattle's next call and
 // kick, the engine's idle playing, and its models or its driver missing in this build (then the old rig, or no driver; not asked again).
 // The engine's idle is its own loop here (its place follows the cab as it backs, IdleMoveIn; tried once per showing, not every frame).
 // DriveOutNearFor: seconds the player has been within Rig2StartM while it waits (the fallback); DriveOutSightAsks: the sight asked.
 double DriveOutSightIn=0,DriveOutMooIn=0,DriveOutKickIn=0,DriveOutNearFor=0,DriveOutIdleMoveIn=0;int32 DriveOutSightAsks=0;
 bool bDriveOutIdle=false,bDriveOutIdleTried=false,bDriveOutNoRig2=false,bDriveOutNoDriver=false,bDriveOutNew=false,bDriveOutDev=false;
 TSharedPtr<class FS47BufferSourceNode> DriveOutIdleSrc;TSharedPtr<class FS47GainNode> DriveOutIdleGain;TSharedPtr<class FS47PannerNode> DriveOutIdlePan;
 void HideDriveOutSet(bool bNew);
 void StopDriveOutIdle(double Fade);
 // Whether this build has the new rig's models (the pickup and the trailer) or its driver: the packages, not whether a prop could be made now.
 static bool DriveOutModelsHere(bool bDriver);
 void StepDriveOutSounds(double Dt,const FVector& RigAt,const FQuat& Turn,double WasAge,double Away);
 // NIGHT31-PLACES-20261114 (S47NightPlaces.cpp): the nine at their places, what each does while it holds the ground, and the marks.
 bool BeginPlace(const FString& Id,bool bForced,FString& Why);
 bool StepPlace(double Dt);
 void EndPlace(int32 Outcome);
 // Its record, its deed and its place on the needle's history, once (Now.bDone marks it kept: the bay door keeps it as it goes up).
 void KeepPlace(int32 Outcome);
 void StepPlaceMarks();
 // The far-off word for a heard one drawn tonight, said once a night (id -> night; not saved: a Continue may say it once more).
 void StepPlaceWords();
 TMap<FString,int32> PlaceWordNight;
 // M1-REACH-20261121 (S47M1Reach.cpp): a lasting thing out on the land told of to a player under a roof or at SARO, who would never
 // see it: on the CB in the seat or by Dale's walkie; once heard its place goes on the map. And 1420's caller, repeated by Dale at SARO.
 enum class EReach:uint8{No,Cattle,Rv,Carcass,HouseLit,Cinema,Cairn,Birds};
 struct FReachAsk{bool bSaro=false,bIndoors=false,bDrive=false,bEars=false,bBusy=false;double Hour=0;int32 Day=0;double AwayM=1e9;};
 static EReach ReachKindOf(const FString& SiteKind);
 static bool ReachWants(const FSite& S,const FReachAsk& A);
 static FString ReachLine(EReach K,const FString& Named,bool bPassed);
 static const TCHAR* ReachEventOf(EReach K);
 void StepReach();
 void ReachTold(int32 SiteSerial);
 TSet<int32> ReachAsked;
 double ReachTryAt=0;int32 ReachNight=0,ReachToldTonight=0;
 FString AmCallerWrong();
 static FString AmCallerRecord(const FString& Clock,const FString& Wrong,bool bByDale);
 TMap<int32,double> ReachDueAt;
 void StepAmWord();
 int32 AmWordNight=0;
 // Humour's hours by kind: the singer and the car from ten at night, the rest from five (M1-REACH).
 static bool HumorHourFits(const FString& Kind,double HourOfNight);
 // Room 6's window seen from the road, and the town's glow going out seen from SARO (M1-REACH).
 bool BeginGlowOut(bool bForced,FString& Why);
 bool StepGlowOut();
 // Every lamp of a prop at K of its strength (S47Happenings.cpp, where a prop's insides are known).
 void PropLamps(FProp& P,float K);
 // The clock the last piece of unease came (UNEASE-20261114; saved "uneaseClock", an older save has none).
 double UneaseClock=-1e9;
 int32 HoodNight=0; // the truck's hood was warm tonight: the counter finds it too
 void UseSite(const FString& Kind);
 void UseCattle();
 void UseHitcher();
 void UseHumor();
 // ---- the world ----
 // Skip (s47.spine.HoldPlace): places this draw must not use, beside the mission's (nullptr: none, as before).
 FSpot Where(const FString& Kind,uint32 All,uint32 Any,uint32 Not,double MinM,double MaxM,float FarShare,uint32 Salt,bool bSameArea=false,const TArray<FString>* Skip=nullptr) const;
 // CHAIN-1-20261109: the lead's own place for the event that is tonight's lead, when it fits (LeadFits). Not set: draw as before.
 FSpot LeadSpot(const FString& Kind,double MinM,double MaxM) const;
 // HIVE-PLACES-20261201: a land happening whose CROSSTALK was caught (or whose leak was tracked) starts at the place its circle was given
 // (S47Hive's emission's place), out past the player as a pointed lead is when they stand too near. Unset: as before.
 FSpot HiveSpot(const FString& Kind,uint32 All,uint32 Any,uint32 Not,double MinM,double MaxM,bool bSameArea) const;
 void UsedPlace(const FString& Place,const FString& Kind) const;
 bool PlayerRoad(double& X,double& Z) const;
 bool WorldOf(double RoadX,double RoadZ,FVector& Out) const;
 bool RoadOfWorld(const FVector& W,double& X,double& Z) const;
 bool Outdoors() const;
 bool Driving() const;
 bool OnHighway(double& RoadX,double& RoadZ,double& TruckSpeed) const;
 bool CanHearCb() const;
 bool Seen(const FVector& At,double Range,double Deg=32) const;
 // Seen in fact: in view and range (Seen), nothing solid between (FS47RoswellWorld::ClearSight, past the prop itself) and lit (LitBy).
 // How: what light it can be seen by, LitOwn / LitSky / LitGround. Own: the prop kind that is the thing, not in the way of itself.
 static constexpr uint32 LitOwn=1,LitSky=2,LitGround=4;
 bool SeenLit(const FVector& At,double Range,double Deg,uint32 How,const TCHAR* Own=nullptr,const TCHAR* Own2=nullptr) const;
 bool SeenLit(const struct FS47Cam& Cam,const FVector& At,double Range,double Deg,uint32 How,const TCHAR* Own=nullptr,const FS47Obj* OwnObj=nullptr,const TCHAR* Own2=nullptr) const; // SCEN-HAULROAD-20261122: the camera read once for several; OwnObj: a web object the thing is on (the truck under the hood's prints), not in its way either
 // SCHOOLYARD-APRON-20261122: what stops SeenLit's line from the eye to At (the same line, the same rules), named with its owner and its web
 // node; empty when nothing does. For a why-not-found note only (a few traces and an FString), never every frame.
 FString SightStop(const FVector& At,const TCHAR* Own=nullptr) const;
 FVector Eye() const;
 const FSite* SiteOf(const FString& Kind) const;
 FSite* SiteOf(const FString& Kind);
 FString DirectionFrom(const FVector& From,const FVector& To) const;
 int32 Branches() const;
 // ---- what is drawn ----
 FProp* Prop(const FString& Kind);
 FProp* FindProp(const FString& Kind) const;
 // PHOTO-GAZE-20261203: the drawn parts of a prop (for a sight line that passes the thing itself); appended to Out.
 void PropParts(const FProp* P,TArray<UPrimitiveComponent*,TInlineAllocator<16>>& Out) const;
 // Tilt: laid on the slope it stands on (the ring), identity for what stands upright.
 void PoseProp(FProp& P,const FVector& Foot,double Yaw,const FQuat& Tilt=FQuat::Identity);
 // FIGURE-LIFE-20261122: a figure body with its life (S47FigureLife: the breath as Scale, the sway and lean in Tilt), posed every time it
 // is asked; the next PoseProp poses it whole again.
 void PoseLife(FProp& P,const FVector& Foot,double Yaw,const FQuat& Tilt,const FVector& Scale);
 void Room6Card(FProp& P,bool bWindow); // M1-ROOM6SEEN-20261122 (S47Happenings.cpp)
 void ShowProp(FProp& P,bool bOn);
 // SCEN-READABLE-20261121: a figure body's own spot (FProp::FarBeam, lighting channel 1: the body alone) from From at Aim, Cd candelas,
 // a cone Radius metres wide at the aim; 0 turns it off. Nothing else is lit by it: the ground and the sky stay as they are.
 void PropBeam(FProp& P,const FVector& From,const FVector& Aim,double Cd,double Radius);
 // SCEN-READABLE-20261121: an unlit pale added over a figure body (its own light, Brightness 0 takes it off): the body reads in the
 // dark without any light that would lift the ground or the sky.
 void PropSheen(FProp& P,uint32 Colour,float Brightness);
 void HideAll();
 void PlaceSites();
 // ---- unease ----
 struct FUneasy{int32 I=-1,Stage=0;double Age=0,Len=0,Clock=0,X=0,Z=0,Yaw=0,Next=0;FVector At=FVector::ZeroVector,Dir=FVector::ZeroVector;bool bForced=false;};
 FUneasy Uneasy;
 TArray<FString> UneaseOnce;  // 3 and 20: never twice in a game (saved)
 TArray<int32> UneaseDone;    // tonight's, never two alike (saved with UneaseNight)
 TArray<int32> UneasePool;    // tonight's draw, in order; the first ones wanted, the rest stand by
 TArray<double> UneaseAt;     // hour of the night (19 to 30) each of the wanted ones may come from
 int32 UneaseNight=0,UneaseWant=0,DangerSeen=0;
 FUneaseWarn UneaseWarn;double UneaseWarnTry=0;bool bWarnTry=false;int32 UneaseWarnedNight=0; // UNEASE-WARN-20261117: tonight's forewarning; the night one came (saved)
 EUneaseWarnStep UneaseWarnNow(double Clock) const;
 // LOOP-DIRECTION-20261120: the forewarning given tonight and the hour of its event, until something follows it (not saved: a
 // Continue after the forewarning keeps no promise)
 FString WarnFollowEvent;double WarnFollowAt=-1,WarnFollowTry=0;int32 WarnFollowNight=0;
 void StepWarnFollow(double Clock);
 void LeaveFloorTrace(const FString& Id);
 double DangerClock=-1e9,UneaseTry=0,OutsideSince=-1,TruckAwaySince=-1;
 bool bWasDriving=false,bWasIndoors=false,bChairUp=false;
 // Tips heard by nobody yet, kept until a CB (the stranger's own words) or Dale's walkie (his) is there to hear them.
 struct FHeldTip{TArray<FString> Lines;FString Voice,Passed;double Until=0;TFunction<void()> OnHeard,OnDale;};
 TArray<FHeldTip> HeldTips;
 void StepTips();
 TFunction<FString()> ClockSay;double ClockRange=-1;bool bClockHeld=false;
 void PlanUnease(int32 Night);
 void StepUnease(double Dt);
 bool FireUnease(int32 I,bool bForced,FString& Why);
 void StepUneasy(double Dt,double Pc=1);
 void EndUneasy();
 // ---- the first big night (S47BigNight.cpp) ----
 int32 BigNight=0,BigVar=-1,BigSerial=0,BigDaleAt=0;
 // CHAIN-4-20261109: which round the state above is (0 the first), and the rounds put by (saved, optional: an older save has none).
 int32 BigRound=0;
 struct FBigPast{int32 Night=0,Var=-1;FString Place,Title;};
 TArray<FBigPast> BigPast;
 void BigNextRound();
 double BigClock=0,BigAz=0,BigEl=3,BigX=0,BigZ=0,BigTry=0,BigFollowTry=0,BigFlick=0,BigDaleIn=0;
 FString BigPlace,BigTitle;
 TSet<FString> BigFollow;
 TArray<FString> BigDaleLines;
 // Stepped during its night in this game (saved): only then is a night slept through the night it happened.
 bool bBigSawNight=false,bBigPower=false,bBigMotors=false,bBigDimmed=false,bBigToneOn=false;
 // F10's natural line: the plan is asked outside the night's own rules too (not saved).
 bool bBigDevNatural=false;
 // The last clock StepBigDue saw (a long jump is a rest), whether the player slept on its night, and the hour a waking brings it on.
 double BigLastClock=-1,BigSoon=-1;bool bBigSlept=false;
 // TOM-1127-23 (not saved): the round this session first asked about (BigFixedAsked) and, when that session came in after the round's
 // fixed night with the round still to come (an older save from the old windows), that round: it keeps its old window (BigPlan).
 int32 BigFixedAsked=-1,BigFixedLate=-1;
 bool BeginBig(const FString& Variant,bool bForced,FString& Why);
 void StepBig(double Dt);
 void StepBigDue();
 void StepBigAfter();
 void EndBigEffects();
 void UseBig();
 void BigTurnArray(bool bSnap);
 void BigRecordArray(bool bWasThere);
 void BigUnseen(int32 Night,bool bSlept);
 void BigFelt();
 void BigOutcomes(); // LOOP-WEEK1-20261120: the take kept and the frame noted, when the printer runs
 void StepAftermath(); // TOM-1127-22 (s47.spine.Week1b): the marks missed at the aftermath's dawn, and the slip the morning after
 bool BigPhotoKept() const;
 bool BigSite(int32 Night,double Clock);
 FString BigSpoken() const;
 S47J::FObj SaveBig() const;
 void LoadBig(const S47J::FObj& O);
 void ResetBig();
 // BIGNIGHT-SEEN-20261109 (S47BigNight.cpp): what is drawn of it (soft light, one set for every area), the wait for the player's eyes
 // before its height, and its words on the walkie, the CB and 1420, one at a time.
 struct FBigNow;
 TSharedPtr<FBigNow> BigNow;
 FBigNow& BigState();
 void DrawBig(double Age,const FVector& Ground,bool bHere);
 void HideBigLook();
 void SayBig();
 void QueueBig(int32 Kind,const TArray<FString>& Lines,const FString& Voice,double In,double Within);
 // A drawn thing of the big night: built if need be, at Foot, each part's size times Scale, its lamps at LampK of their strength.
 bool ShowBig(const FString& Kind,const FVector& Foot,double Yaw,const FVector& Scale,float LampK,bool bOn);
 // ---- the counter ----
 void StepGeiger(double Dt);
 float DoseAt(const FVector& Foot,FString& Near,double& NearM) const;
 void PoseGeiger(bool bShow);
 // GEIGER-USE-20261114: held up and walked, the survey; in the SARO yard, the station's background; after coming to, the sleeve.
 void StepSurvey(double Dt);
 void EndSurvey();
 // D45-20261110: a landing's coals and their smoke at its ring, Hot and SmokeK from 1 down to 0 over the hours after it came down.
 void StepEmbers(FProp& P,double Hot,double SmokeK);
 // ---- the first day's script (S47FirstDay.cpp, D46-20261110) ----
 struct FFirstDayNow
 {
  TSet<FString> Done;
  TArray<TPair<double,TFunction<void()>>> Later; // what a beat does a few seconds on (Paced)
  double LastHour=-1,MotorsAt=0;
  bool bPrimed=false,bLoaded=false,bMissed=false,bMotors=false;
  bool bSignDone=false;    // SELF-TURN-SIGN-20261124: the light answering the array's own turn has been shown (or could not be), once
  bool bWokeForBeat=false; // WAKE-FOR-BEAT-20261127: a rest on night 1 was broken for the array's turn (not saved)
  double LastBeatAt=-1e9; // NIGHT1-PACE-20261120: Paced at the last beat, so that lessons queued behind a long first shift come apart
  int32 ShotsAt=-1;        // NIGHT1-PACE-20261120: the album's frames when the camera lesson was said (-1: not counted yet)
  double BusySince=-1;     // PT159-NIGHT1-FIX-20261121: Paced when something else began holding the ground (-1: nothing)
 // FOUND-QUIET-20261205 (N-15): the dishes were found turned and wait for the look (s47.loop.FoundQuiet), the look's seconds so far and
 // the Paced of the last count; and night 2's swing (s47.loop.TurnAgain): Again 0 not owed, 1 owed (night 1 was found, not seen), 2
 // given or lapsed (saved as "fhAgain"), the look's seconds toward it and its Paced stamp.
  bool bFoundWait=false;double FoundSeenS=0,FoundStamp=-1;
  int32 Again=0;double AgainSeenS=0,AgainStamp=-1;
  bool bAgainOut=false;double AgainReturnAt=0;TArray<double> AgainAz,AgainEl; // the swing out: each dish's own bearing before, and when they are sent back (EndFirstDay too)
 };
 FFirstDayNow FirstDay;
 TSharedPtr<FS47AnimalWarn> AnimalWarn; // N1110 (ANIMALS-20261108): the animals a few seconds before some events (S47AnimalWarn.cpp)
 TSharedPtr<FS47Calm> Calm; // N1110 (rhythm, items 5 and 11): false alarms and the ease after a danger (S47Calm.cpp)
 void StepFirstDay();
 void EndFirstDay();
 bool FirstBeat(const FString& Id);
 bool Night1Beat(const FString& Id); // NIGHT1-PACE-20261120 (S47FirstDay.cpp)
 bool Night1Tell(const FString& Dale,const FString& Ops,const FString& List);
 void Night1Note(const FString& Beat,const FString& Text);
 void StepNight1Chores();
 bool Night1Ahead(const FString& Beat);     // the lesson's chore (or its subject) is in hand already: said shorter, or the other way
 bool Night1ChoreDone(const FString& Beat); // the lesson's chore is done now
 double FirstBearing() const;
 void TurnFirstArray(bool bFound,bool bSeenNow=false);
 // FOUND-QUIET-20261205 (N-15, S47FirstDay.cpp): s47.loop.FoundQuiet (1) a turn found after the fact is shown by the look at the dishes, not by a
 // toast anywhere in the SARO area; s47.loop.TurnAgain (1) night 2 at 00:38 the dishes swing out and back once while they are in view.
 // 0 each: exactly as before. The pure rules are for the self test.
 static bool FoundQuietOn();
 static bool TurnAgainOn();
 static constexpr double FoundSeenNeed=1.,FoundQuietUntil=24.+7.5,AgainHour=48.+38./60.,AgainUntil=49.+10./60.,AgainSwingDeg=20.;
 // Still waiting for the look? (Hour: the clock in hours; bSeen: the seconds counted reach FoundSeenNeed.) False: show it now (seen, or the morning's near).
 static bool FoundQuietHolds(bool bOn,double Hour,double SeenS){return bOn&&Hour<FoundQuietUntil&&SeenS<FoundSeenNeed;}
 // Is night 2's swing due: owed (Again==1), within 00:38 to 01:10 on night 2, the night not a big one's, and the look long enough.
 static bool AgainDue(bool bOn,int32 Owed,double Hour,bool bBigNight,double SeenS){return bOn&&Owed==1&&!bBigNight&&Hour>=AgainHour&&Hour<AgainUntil&&SeenS>=FoundSeenNeed;}
 bool DishesInSight() const;
 void StepFoundQuiet();
 void StepTurnAgain();
 void ReturnAgain();
 void SilentFound();
 // FIRSTHOUR-20261122 (S47FirstDay.cpp): the beats so far (reserved in Begin, cleared when night 1 is planned), how the beat now being
 // said is perceived (set by Night1Tell and the printer), the beacons held at the 00:41 turn (which dish, its blink before; 32 at most),
 // the relays heard and the figure shown. The morning is once a game (its steps FhMorning, its record "firsthour-morning" once the case is open).
 TArray<FFirstHourRec> FirstHourLog;
 EFirstHow FhHow=EFirstHow::Heard;
 static constexpr int32 FhBeaconMax=32;
 int32 FhBlinkDish[FhBeaconMax]={};
 FVector2D FhBlinkWas[FhBeaconMax];
 int32 FhBlinkN=0,FhClacks=0;
 bool bFhFigure=false;
 // (review) the held chores (beat ids) and the morning's steps (FhMorning bits), saved; when the morning stepped (Paced), the receipt's
 // next try, and the morning all done (not saved: found again on a load); the Seen watches (literal ids, four places each)
 TArray<FString> FhHeld;
 int32 FhMorning=0;
 double FhMorningAt=0,FhTelexTry=0;
 bool bFhMorningOver=false;
 struct FFhWatch{const TCHAR* Id=nullptr;FVector At[4];int32 N=0;double Until=0;};
 static constexpr int32 FhWatchMax=4;
 FFhWatch FhWatch[FhWatchMax];
 bool FirstHourHolds() const;
 int32 FirstHourPayHeld(bool& bOutSlip);
 void StepFirstHourWatch();
 void LoadFirstHour(const S47J::FObj& Saved);
 void SaveFirstHour(const S47J::FObj& O) const;
 void FirstHourBeacons(int32 Turned);
 void FirstHourBeaconsBack();
 void StepFirstMorning();
 // The night-1 burst the first hour's way (BeginMore, array_burst): the three pulses twice after the script's pips, through Dest (the
 // truck's radio speaker, or the effects bus), After seconds on.
 static void FirstHourPulses(US47Main* Main,float After,bool bRadio);
};
