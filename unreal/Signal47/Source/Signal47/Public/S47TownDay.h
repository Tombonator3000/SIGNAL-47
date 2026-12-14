#pragma once

#include "CoreMinimal.h"

class US47Main;
class AS47Web;

// NPC-DAY-20261109 (Tom, 9 November, about 13:50: "Sheriffen (og andre NPC-er) må ha en rutine: gå rundt, sitte inne og så videre.
// Være på jobb og være hjemme, alt etter tidspunktet." He had stood still in the substation's doorway all day). Freeform only.
//
// Each of Caliche's people has a day, worked out from the game's seed, the calendar day and the clock alone: nothing is saved, a
// Continue finds them where they would be. The sheriff (FS47TripoNpcs' "deputy" body) is at the substation 08:00 to 17:00 on a
// weekday: at his desk most of the time, now and then at the map on the wall, the coffee, the files, the window, out on the step or
// at his car, and on some afternoons out on patrol in the car (car gone). Lunch at the Mesa Diner about 12, in a booth or at the
// counter. He drives home about five (the car goes with him) and is at home in the evening, his lamp lit until he goes to bed.
// On a night the county's round comes by (FS47DeputyRound: the letter said it would), he is out in the car for it. Saturday a
// half day, Sunday at home. The diner's day key "cook" is Darlene, the Mesa's day waitress (FS47TripoNpcs' "waitress", SISTERS-20261124),
// on the kitchen side of the counter from six until dusk with breaks; the gas station's attendant is the town's night man and is always at
// the station (the night window), now and then out at the pumps or for a smoke; the souvenir man keeps the shop's hours
// (FS47TownUse: 10 to 17), at the counter or on his stoop, and walks home up the east side in the evening.
//
// They walk between places at a walking pace (real time, not the clock's), along a small set of known paths in the town (doors,
// steps, the street's edge), turn to where they are going, breathe and sway a little standing; where a table or a counter hides
// their legs they sit (the figures are single poses: a seated figure is the standing one lowered behind the table). Inside a house
// or a back room they are not drawn. Out of the player's sight (another area, far off, or the clock jumped) they are simply where
// the plan says. The sheriff's place drives the town's own switches (FS47Town: the lit window, the knock and talk at his door, the
// car outside), and at lunch he can be talked to in his booth. Townsfolk who are gone (FS47Townsfolk) stay gone.
// Each house's lamp is lit while its owner is home and awake (S47CalicheAccess::SetRoomLamp). -S47TownDayOff: as before.
// CALICHE-HOMELIFE-20261122: the walk home at dusk, the lamp a minute after one comes in, the windows dark one by one and the night
// owl (FLife below: s47.town.WalkHome, s47.town.HomeLife).
namespace S47TownDay
{
 // The people with a day: "deputy" (the sheriff), "cook" (the diner's cook: FS47TripoNpcs' spare "waitress" figure, so that the
 // waitress at the counter, FS47Townsfolk's "waitress", being gone does not take her too), "attendant", "souvenir_man".
 // CALICHE-HOMES: and "mesa_waitress" (FS47Townsfolk's "waitress", the night counter), "earl" (1420 AM), "bench_woman" (the woman
 // with the radio on the laundromat's bench) and "regular" (the Mesa's regular): only their homes' lamps go by the day; their bodies
 // are their own scenes', so none of their spots is drawn here.
 SIGNAL47_API const TArray<FString>& People();
 struct FSpot
 {
  const TCHAR* Id; const TCHAR* Place; double X, Z, Yaw; uint8 Kind; const TCHAR* Via;
  enum : uint8 { Stand = 0, Sit = 1, Hidden = 2, Away = 3, Anchor = 4 };
 };
 // TOWN-REMODEL-20261118: the day's nodes, paths and spots made again from the tables and from the rebuilt buildings that stand now
 // (S47TownRemodel::Init calls it for each new world). The spots keep their places in memory.
 SIGNAL47_API void Reseat();
 SIGNAL47_API const TArray<FSpot>& Spots();
 SIGNAL47_API const FSpot* Spot(const FString& Id);
 // "office", "diner", "home", "patrol", "gas", "souvenir": where a spot is.
 SIGNAL47_API FString PlaceOf(const FString& SpotId);
 struct FRow { double From = 0, To = 0; FString Spot; };
 // A night the county's round comes (FS47DeputyRound::Comes) and the hour it is due (past midnight it runs on from 24).
 struct FNight { bool bRound = false; double Due = 0; };
 // CALICHE-HOMELIFE-20261122 (DECISIONS: "Caliche trenger kanskje et par hus til, så folk har steder å bo"; the town lived in by night).
 // Two switches, read live (0 each: the town as it was):
 //  s47.town.WalkHome: at dusk the souvenir man stays out by his shop's door after closing and walks home up the east side between
 //   18:30 and 19:18; the cook leaves the kitchen between 19:21 and 20:00 (after the waitress has the counter), out by the diner's
 //   back and down the west side of the street to her door (no wall crossed: the day's known paths). A home's window lights 40 to 90
 //   game seconds after its owner is in (about a minute), not as the door shuts.
 //  s47.town.HomeLife: the windows go dark one by one, 22:06 to 00:00 (the three who sleep in town in a seeded order, then the
 //   regular, then Earl off to the studio; with s47.town.EarlNightLine he has gone at eight); one home a night (seeded: the deputy's, the souvenir man's, the cook's or the regular's
 //   trailer) is the night owl, its lamp lit through the night; the woman with the radio, sent home by the weather after 00:30, goes
 //   to bed (dark) instead of sitting up with the lamp. The yard life is S47CalicheNewHomes'.
 // NPC-DAY-FOLLOW-20261123 (s47.town.EarlNightLine, read live): Earl in the 1420 studio's chair for Freeform's Night Line, which is his
 // from eight (S47NightLine::OnFrom: the programme, its callers and his recorded voice), a few minutes before it to four; off: midnight
 // to four, as on 14 November (the old evening studio card). The rest of his day is as it was.
 struct FLife { bool bWalkHome = true, bHomeLife = true, bEarlNightLine = true; };
 SIGNAL47_API FLife LifeNow();
 // The day: rows from 0 to 24 hours for calendar day Day (0: the first), WeekDay 0 Monday to 6 Sunday. Prev: the night that ends
 // this morning; Tonight: the one that starts this evening. Life: the two switches above (null: as the cvars are now).
 SIGNAL47_API TArray<FRow> Plan(int32 Seed, int32 Day, int32 WeekDay, const FString& Who, const FNight& Prev = FNight(), const FNight& Tonight = FNight(), const FLife* Life = nullptr);
 // CALICHE-HOMELIFE (pure): whether a home's lamp is lit: its owner in and awake for Delay game seconds (SinceIn: game seconds since
 // the owner came in, negative: not in), or asleep there as tonight's night owl.
 SIGNAL47_API bool LampLit(bool bHomeAwake, double SinceIn, double Delay, bool bOwlAsleep);
 // The game seconds between a person coming in and the lamp going on that day (40 to 90).
 SIGNAL47_API double LampDelay(int32 Seed, int32 Day, const FString& Who);
 // Tonight's night owl (a house id: "H02", "H03", "H04" or "H08"); Night is the calendar day the night begins on (before noon:
 // yesterday's). Its hours: OwlHours.
 SIGNAL47_API FString NightOwl(int32 Seed, int32 Night);
 inline bool OwlHours(double Hour) { return Hour >= 20. || Hour < 5.5; }
 // Bed time of one of the three who sleep in town (deputy, cook, souvenir_man) with HomeLife on: 22.1 + 0.45 a place in a seeded
 // order, and up to 0.3 more (22:06 to 23:18, never within 9 minutes of another).
 SIGNAL47_API double BedSlot(int32 Seed, int32 Day, const FString& Who);
 // Whether the running day has Role's body out of doors, outside the diner (FS47TripoNpcs draws the cook with the town there).
 SIGNAL47_API bool Outdoors(const FString& Role);
 // The running day's lamp for Who's house now, and why ("in", "owl", "waiting" (in, inside the delay), "out", "away").
 SIGNAL47_API bool LampNow(const FString& Who, FString* OutWhy = nullptr);
 SIGNAL47_API FString SpotIn(const TArray<FRow>& Rows, double Hour);
 // Whether a spot is somewhere the person is awake at home (the lamp lit).
 SIGNAL47_API bool HomeAwake(const FString& SpotId);
 // CALICHE-HOMES: whose house it is (a S47CalicheAccess room id, "H08" the trailer); empty: no house (the attendant lives at his station).
 SIGNAL47_API FString HomeOf(const FString& Who);

 // ---- the running game ----
 // Each frame from FS47Townsfolk::Step (Freeform only).
 SIGNAL47_API void Step(US47Main* M, double Dt);
 SIGNAL47_API void Stop();
 SIGNAL47_API bool Active();
 // From FS47TripoNpcs::Update: where Role's body is drawn this frame (three-space metres, feet; yaw radians as its Euler(0,yaw,0)),
 // and whether at all. Default: where it would have stood (an Anchor spot is that). False: no day for it now; keep your own.
 // Role is FS47TripoNpcs' ("waitress" is the cook's body); SpotNow takes either.
 // The ground under a place in the town as the town day walks it (three-space metres: world X, Z in; height out). BENCH-FLOAT-20261127.
 SIGNAL47_API double GroundHeight(US47Main* M, double X, double Z);
 SIGNAL47_API bool Pose(const FString& Role, const FVector& DefaultFeet, double DefaultYaw, FVector& OutFeet, double& OutYaw, bool& bOutShow);
 // NPC-ANIM (Tom, 9 November: "så de ikke sklir over bakken"): a body that walks and stands on its own clips (FS47TripoNpcs'
 // rigged figures). Pose then gives it the plain path: no steps' rise and fall, sway or breath (the clips have them), and with
 // bSeatInClip no lowering behind the table either (its sit clip sits). Off again with bRigged false.
 // SitHipsM and StandHipsM: the hips' height over the feet in its sit and idle clips. A sit clip's hips sit higher than the old
 // figure lowered behind the table had them (a seat a few centimetres up); at a table the rigged body is then lowered by the
 // difference, at most .12 m, so it sits on the same seat with its feet out of sight under the table.
 SIGNAL47_API void SetRigged(const FString& Role, bool bRigged, bool bSeatInClip, double SitHipsM = 0, double StandHipsM = 0);
 // How far into a seat Role is now, 0 standing to 1 seated (eased as Pose eases it); false if the day has no place for it now.
 SIGNAL47_API bool SitNow(const FString& Role, double& OutSit);
 // The spot the running plan has Role at now (empty: none).
 SIGNAL47_API FString SpotNow(const FString& Role);
 // NPC-TALK-20261124 (s47.npc.TalkOnBody, S47NpcTalk): a talk with Role's body (FS47TripoNpcs' role: "waitress" is the cook) holds its
 // day: it stops where it is (on its way or at its spot), and unless seated turns to face (FaceX, FaceZ), three-space metres, as it
 // turns into a walk. bHold false lets it go on with its plan. A hold lets go by itself after HoldTalkMax real seconds. False: no day
 // runs for it now.
 SIGNAL47_API bool HoldForTalk(const FString& Role, bool bHold, double FaceX = 0, double FaceZ = 0);
 // N-17 (S47TownAnchors, s47.town.Witness17): Role's day waits while it is held at SpotId (walked there as any change of spot); an
 // empty SpotId lets it go back to its day. StandsAt: Role stands at SpotId now (there, not walking, drawn); OutAt its feet (x, z).
 SIGNAL47_API void HoldAt(const FString& Role, const FString& SpotId);
 SIGNAL47_API FString HeldAt(const FString& Role);
 SIGNAL47_API bool StandsAt(const FString& Role, const FString& SpotId, FVector2D* OutAt = nullptr);
 constexpr double HoldTalkMax = 180;
 // Whether Role's body is on its way somewhere now (a path still to walk, or not yet at its plan's spot).
 SIGNAL47_API bool OnTheWay(const FString& Role);
 SIGNAL47_API FString DevState(US47Main* M);
 // In the running game: every planned standing spot and every path between them against the walk's colliders (diner/road), and
 // inside the rooms against their furniture. Lines: a summary first. Returns how many are in something.
 // NPC-DAY-FOLLOW-20261109 (N1110): the day's hours for the people whose bodies are not drawn here, as a table: where each is by the
 // hour, and one small thing a player who keeps the same hours can notice. Dale (never seen: a voice on the phone and the walkie,
 // DECISIONS) and Eloy Baca (under the east rim, in town at noon) have no plan above; the others' rows follow their plan
 // (self-tested). Day times run 0 to 24, a row does not cross midnight.
 struct FHabit { const TCHAR* Who; double From, To; const TCHAR* Place; const TCHAR* Seen; };
 SIGNAL47_API const TArray<FHabit>& Routine();
 // What Who is doing at Hour that can be noticed ("" if nothing in particular), and the place from the table.
 SIGNAL47_API FString HabitAt(const FString& Who, double Hour, FString* OutPlace = nullptr);
 // NPC-DAY-FOLLOW-20261109 (14 November, Freeform only, never on a Story night). The bodies drawn by others are there only while
 // their own plan has them there: the Mesa's night waitress Marlene (the same figure as Darlene, at the hatch: "diner.night"), Earl in the 1420 studio
 // (FS47TripoNpcs: "radio.air", midnight to four as the studio's card says; from just before eight with s47.town.EarlNightLine) and the woman on the laundromat bench (FS47Town's
 // woman: "bench", not in a shower or blowing sand). A change is held while the player could see it (the walkers' own rule, Seen),
 // so nobody pops in or out in view. Present: false when the day is not running here (Story, -S47TownDayOff): keep your own rule.
 SIGNAL47_API bool Present(const FString& Who, bool& bOut);
 // Pure: whether a plan's spot puts Who's own body where it is drawn.
 SIGNAL47_API bool BodyAt(const FString& Who, const FString& SpotId);
 // Pure: the swap rule for a body that cannot walk off: while it could be seen it stays as it was.
 inline bool HeldShow(bool bWas, bool bWant, bool bSeen) { return bSeen ? bWas : bWant; }
 // Pure: whether the bench is no place to sit at Hour of calendar day Day (TownDay's day, 0 the first): rain or blowing sand.
 SIGNAL47_API bool BenchWeather(int32 Seed, int32 Day, double Hour);
 // Who is behind the Mesa's counter now: "waitress" (her shift), "cook" (by day, through the hatch), "" nobody (before the kitchen
 // opens, the cook's break): then the coffee machine is cold (FS47Fatigue::AtDiner, FS47Townsfolk::OpenDiner). Not running: "waitress".
 SIGNAL47_API FString Counter();
 // SISTERS-20261124 (Tom: the lady in blue has breaks, and "a twin with another name on the night shift"). The same figure (FS47TripoNpcs'
 // "waitress"): DARLENE by day (the key "cook": the kitchen side of the counter, a smoke mid-morning and mid-afternoon, a meal in the
 // second booth, home at dusk), MARLENE on the night shift (the key "mesa_waitress", at the hatch). NightSister: Marlene is the one drawn now.
 SIGNAL47_API bool NightSister();
 inline const TCHAR* SisterName(bool bNight) { return bNight ? TEXT("Marlene") : TEXT("Darlene"); }
 // Pure: the night sister is shown only when her plan has her on and the day sister is not drawn (never both).
 inline bool NightSisterShows(bool bNightPlan, bool bDayDrawn) { return bNightPlan && !bDayDrawn; }
 // WAITRESS-BLUE-20261124: the hours the kitchen's cook (never seen) pours through the hatch when the waitress is not at her counter.
 inline bool KitchenOpen(double Hour) { return Hour >= 6. && Hour < 21.; }
 // Eloy Baca has no body and no plan above: where Routine has him at Hour, "baca" (his porch, his door) or "feed" (noon, in town at
 // the Feed & Seed counter: S47TownUse, S47Visitors::OpenBaca).
 SIGNAL47_API FString EloyAt(double Hour);
 // NPC-DAY-FOLLOW-20261123. Where the night's events find people: by their own plan, never at a place they are not.
 // Pure: the event place (FS47EventPlaces' id) a spot of Who's plan is: "sheriff", "diner", "gas", "souvenir", "radio", "laundry" (the
 // bench in front of it), their house ("h02" to "h08"); "" out on the county roads (the deputy's patrol) or no place.
 SIGNAL47_API FString EventPlaceOf(const FString& Who, const FString& SpotId);
 // The running game: where Who (a day key, or FS47Townsfolk's "waitress", the Mesa's) was by their plan at game clock Clock, the
 // county's rounds and the evening's walks home in it. False when no day runs (out of Freeform, -S47TownDayOff): keep your own rule.
 SIGNAL47_API bool WhereAt(US47Main* M, const FString& Who, double Clock, FString& OutPlace);
 // Whether Earl is at 1420 now by the running day (his plan: in the studio's chair). False when no day runs.
 SIGNAL47_API bool EarlIn(bool& bOut);
 // s47.town.EarlNightLine as it is now.
 SIGNAL47_API bool EarlNightLine();
 // s47.town.DeputyEvening: the deputy at home and up in the evening answers a knock at his own front door (H02) with the day's word
 // the office door used to have. S47CalicheAccess asks these first for a room's door: true when the day has the door's prompt or use.
 SIGNAL47_API bool DoorLabel(const FString& RoomId, FString& OutLabel);
 SIGNAL47_API bool DoorUse(const FString& RoomId);
 // WORLD-LIFE-20261114 (S47TownCars, S47TownHumour): whether a box (three-space x and z, metres) comes within Pad of any path the day's
 // people walk (the graph as it stands now) or of a spot one of them stands or sits at.
 SIGNAL47_API bool InTheWay(const FBox2D& Box, double Pad, AS47Web* Web = nullptr);
 // Three metres along Z, from this Web's V2 site. Schedule and graph stay in export coordinates.
 SIGNAL47_API double MesaShiftZ(AS47Web* Web);
 SIGNAL47_API int32 MeasureSpots(AS47Web* W, TArray<FString>& Lines);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
