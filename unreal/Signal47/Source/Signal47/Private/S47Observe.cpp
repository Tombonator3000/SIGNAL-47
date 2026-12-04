#include "S47Observe.h"
#include "S47Sneak.h"
#include "HAL/IConsoleManager.h"

// ALIEN-AI-CONTRACT-20261122: see the header.
namespace S47ObserveLocal
{
	TAutoConsoleVariable<int32> CvContract(TEXT("s47.alien.Contract"), 1, TEXT("ALIEN-AI-CONTRACT-20261122: 1 a figure's brain knows the player only by what it saw, heard or was told (S47Observe.h): a leaving small one goes away from where it last saw or heard the player, not from where the player truly stands, and the field chase is given its sightings, never the player's feet (the arroyo's low one, coming on within 6 m after its rule break, has the player only where its own eye finds them); 0 the old reads (FS47RoswellBrain::Leave from the true feet, FS47FieldChase::Step handed them, the arroyo's spot by the true distance alone, the Tall One's and the Pale One's owners on the true reading, FS47TallOne::TrueReading and FS47PaleOne::TrueReading). INVASION and the stillness rule's break (FS47RuleBreak, A17, Tom 22 November) are the named exceptions either way."));

	bool Finite(const FVector& P) { return FMath::IsFinite(P.X) && FMath::IsFinite(P.Y) && FMath::IsFinite(P.Z); }
	bool SameClue(const TOptional<FS47Clue>& A, const TOptional<FS47Clue>& B)
	{
		if (A.IsSet() != B.IsSet()) return false;
		return !A.IsSet() || (A->At == B->At && A->Eye == B->Eye && A->Age == B->Age && A->From == B->From);
	}
}

namespace S47ObserveLocal
{
	TAutoConsoleVariable<int32> CvSneakStaged(TEXT("s47.scen.SneakStaged"), 1, TEXT("SNEAK-STAGED-20261202 (FELT-0212): 1 with s47.scen.Sneak, the staged scenes K, M and I read a player crouched with the lamp off at a creep as made out less plainly where they have a distance or a time of noticing: K the pump (in its way only nearer, its steps slower, it catches only nearer and gives up sooner), M the red light (its look drains the colour from less far, the middle counts slower), I the Shadow Man (hidden low and dark among the rows for 3 s in the chase, he loses the player and steps back into the dark). 0: as before."));
}
bool S47Sneak::StagedOn() { return S47ObserveLocal::CvSneakStaged.GetValueOnGameThread() != 0; }
namespace S47ObserveLocal
{
	TAutoConsoleVariable<int32> CvSneakRest(TEXT("s47.scen.SneakRest"), 1, TEXT("SNEAK-REST-20261204 (N-14, FELT-0212): 1 with s47.scen.Sneak, the scenes A, B and D read a player crouched with the lamp off at a creep as made out less plainly (S47Sneak::ScenSeen): A the lights over the dishes go up from a person nearer (4.2 m, not 7), B the cattle guard's beat swells later for a body out by the idling truck (about 33 s, not 20), D the schoolyard's swing stops for a step nearer (4.8 m, not 8). Each logs 'S47: scen <X> seen late (low, dark)'. 0: as before."));
}
bool S47Sneak::RestOn() { return S47ObserveLocal::CvSneakRest.GetValueOnAnyThread() != 0; }

bool S47Observe::Contract() { return S47ObserveLocal::CvContract.GetValueOnGameThread() != 0; }

const TCHAR* S47Observe::FromName(ES47From From)
{
	switch (From)
	{
	case ES47From::Sight: return TEXT("sight");
	case ES47From::Feet: return TEXT("feet");
	case ES47From::Own: return TEXT("own sound");
	case ES47From::Thing: return TEXT("a thing");
	case ES47From::Sound: return TEXT("a sound");
	case ES47From::Lamp: return TEXT("lamp");
	case ES47From::Visit: return TEXT("the visit");
	case ES47From::Radio: return TEXT("radio");
	case ES47From::Scanner: return TEXT("scanner");
	case ES47From::Door: return TEXT("a door");
	case ES47From::Invasion: return TEXT("INVASION");
	default: return TEXT("unknown");
	}
}

ES47Knew S47Observe::KnewOf(ES47From From)
{
	switch (From)
	{
	case ES47From::Sight: case ES47From::Invasion: return ES47Knew::Seen;
	case ES47From::Feet: case ES47From::Own: case ES47From::Thing: case ES47From::Sound: return ES47Knew::Heard;
	default: return ES47Knew::Told;
	}
}

FS47Clue S47Observe::Clue(ES47From From, const FVector& At, double Age, const FVector* Eye)
{
	FS47Clue C;
	C.From = From;
	C.At = S47ObserveLocal::Finite(At) ? At : FVector::ZeroVector;
	C.Eye = Eye && S47ObserveLocal::Finite(*Eye) ? *Eye : C.At + FVector(0, 1.5, 0);
	C.Age = FMath::IsFinite(Age) ? FMath::Max(0., Age) : 0.;
	return C;
}

bool S47Observe::Same(const FS47Observed& A, const FS47Observed& B)
{
	using namespace S47ObserveLocal;
	return SameClue(A.Seen, B.Seen) && SameClue(A.Heard, B.Heard) && SameClue(A.Held, B.Held) && SameClue(A.Told, B.Told)
		&& A.bWatched == B.bWatched && A.bLampOnMe == B.bLampOnMe;
}

const TCHAR* S47Observe::PathName(EPath Path)
{
	switch (Path) { case EPath::Contract: return TEXT("contract"); case EPath::Named: return TEXT("named exception"); default: return TEXT("old path"); }
}

TConstArrayView<S47Observe::FOwner> S47Observe::Owners()
{
	// One row a figure, one owner a row (S47AlienAIRisk holds that no figure is listed twice and that the named exceptions are INVASION
	// and the stillness rule's break, A17, Tom 22 November). ALIEN-OWNER-20261123: a figure moved to its one decision owner has a row for
	// each of its roles, every one the same owner's (the Tall One: FS47TallOne; the Pale One: FS47PaleOne; the small ones: FS47SmallOne);
	// its staged scenes stand on the old path.
	static const FOwner Rows[] =
	{
		{ TEXT("the small ones (Roswell): SARO's shy ones, the director's watcher and yard hunt, a site visit's, F10's"), TEXT("FS47SmallOne (Roswell: FS47RoswellBrain, FS47RoswellGroup feeds it)"), EPath::Contract,
			TEXT("ALIEN-OWNER-20261123: FS47SmallOne::Tick, its brain's own step (s47.alien.SmallOwner 0: the group ticks the brain itself; the same answers). Sense makes the clues, Decide reads only them; Leave goes from what it knows (s47.alien.Contract 0: from the true feet). The visit only sets its mode and holds its attention (Held), and teaches the lesson \"lamp off and still, and they pass\" only while none of them sees the player with its own eyes (FS47SmallOne::PassesStill; s47.alien.SmallOwner 0: by the player's stillness alone). Old, kept as the visit's: the light over a roof at a small ones' visit comes for a player under a roof (the ship's, not the small ones'; moving it is a decision).") },
		{ TEXT("the small ones as Freeform's watchers in normal play or F10's (FS47DevWaves, s47.alien.InPlay, -S47AlienAI)"), TEXT("FS47SmallOne (watcher: S47AlienAI::Think, Freeform use)"), EPath::Contract,
			TEXT("ALIEN-OWNER-20261123: FS47SmallOne::Think, through S47AlienAI::Observed as before: unseen and unheard it goes by where it last perceived the player and cannot tell the look. s47.alien.SmallOwner 0: FS47DevWaves calls the brain itself (the same answers). Where it comes out is FS47DevWaves's placing.") },
		{ TEXT("the small ones in INVASION (FS47DevWaves)"), TEXT("FS47SmallOne (INVASION: S47AlienAI::Think, INVASION use)"), EPath::Named,
			TEXT("ALIEN-OWNER-20261123: FS47SmallOne::Think, through S47AlienAI::Observed, which gives INVASION the true reading (S47AlienAI::InvasionTrueReading, the named exception: they came for the player and know where he is, seen or not). INV-SNEAK-20261202 (s47.inv.Sneak): that reading is what S47InvasionSneak gives it: the player's true place while it perceives them (or they stand lit), else where it last did, and lost low and dark it searches.") },
		{ TEXT("the Pale One at a site or field visit (FS47FarmSite kind 1: the low one, in the crab's body)"), TEXT("FS47PaleOne (visit; its chase, FS47FieldChase on FS47Observed, is its legs)"), EPath::Contract,
			TEXT("ALIEN-OWNER-20261123: its light over a roof (within 14 m) and its reach to take (within 1.9 m), from what it knows (FS47PaleOne::Know: seen, or the lamp held on it; a sound heard only sends its chase and ends a listen); the distance its chase's rush reads (FS47FieldChase::Speed, only while it sees the player); a camera flash's hold on it, which lets it go again; unaware it walks to where the player stood as the visit began (what the visit was told; a planned visit, SCEN-ARROYO's, is told where the player stands as it comes out, its mission's staging); come to the place it last knew of the player and finding nobody there it stops dead, holds its breath and turns its head before its search (s47.alien.PaleListen; not on a planned visit). Its chase Steps on FS47Observed; coming on within 6 m after the arroyo's rule break it Spots the chase only where its own eye finds the player (FS47FieldChase::Sees; s47.alien.Contract 0: by the true distance alone). s47.alien.PaleOwner 0: the site's old reads by the true distance, and the walk to where the player stands as it comes out. Old, lenient or visual only, in FS47FarmSite (none of them takes: a take needs MayTake, a real sighting): the stillness rule's break (FS47RuleBreak, N1110-6, SCEN-ARROYO) starts by the true distance (designed: standing still is not enough; the named exception below, A17); the arroyo's settling pace and its stop below a player up high (lenient: it holds back); its slower approach while the player keeps low (S47Sneak::ApproachPace, lenient); where it comes out (PutBody: out of the player's view, facing them: the owner's placing); the music's being come at within 13 m (heard only); its head and its walk by the true feet only under the menu test's held hunt (TestHoldHunt, the chase off; in play it faces the chase's goal).") },
		{ TEXT("the Tall One at a site or field visit (FS47FarmSite kind 2)"), TEXT("FS47TallOne (visit; its chase, FS47FieldChase on FS47Observed, is its legs)"), EPath::Contract,
			TEXT("ALIEN-OWNER-20261123: its waits, its seat (SCEN-WATERTANK's too), its freeze in the first lamp, its finger, its light (FS47Taken::Begin), its light over a roof and its reach to take within 1.5 m, all from what it knows (FS47TallOne::Know: seen, or the lamp held on it; a sound heard only gets a sitter up); unaware it walks to where the player stood as the visit began (what the visit was told). s47.alien.TallOwner 0: the site's old reads by the true distance, and the walk to where the player stands as it comes out. Old, lenient or visual only, in FS47FarmSite (none of them takes: a take needs MayTake, a real sighting): the stillness rule's break as the low one's (the named exception below, A17); its slower approach while the player keeps low (S47Sneak::ApproachPace, lenient); where it comes out (PutBody: out of the player's view, facing them: the owner's placing); the music's being come at within 13 m (heard only); its head and its walk by the true feet only under the menu test's held hunt (TestHoldHunt, the chase off).") },
		{ TEXT("the Tall One as Freeform's watcher in normal play or F10's (FS47DevWaves, s47.alien.InPlay, -S47AlienAI)"), TEXT("FS47TallOne (watcher: S47AlienAI::Think, Freeform use)"), EPath::Contract,
			TEXT("ALIEN-OWNER-20261123: FS47TallOne::Think, through S47AlienAI::Observed as before: unseen and unheard it goes by where it last perceived the player and cannot tell the look. s47.alien.TallOwner 0: FS47DevWaves calls the brain itself (the same answers). Where it comes out is FS47DevWaves's placing.") },
		{ TEXT("the Tall One in INVASION (FS47DevWaves)"), TEXT("FS47TallOne (INVASION: S47AlienAI::Think, INVASION use)"), EPath::Named,
			TEXT("ALIEN-OWNER-20261123: FS47TallOne::Think, through S47AlienAI::Observed, which gives INVASION the true reading (S47AlienAI::InvasionTrueReading, the named exception: they came for the player and know where he is, seen or not). INV-SNEAK-20261202 (s47.inv.Sneak): that reading is what S47InvasionSneak gives it: the player's true place while it perceives them (or they stand lit), else where it last did, and lost low and dark it searches.") },
		{ TEXT("the Pale One as Freeform's watcher (FS47DevWaves: F10's -S47AlienAI, and the stand-in for a figure whose own body was not there)"), TEXT("FS47PaleOne (watcher: S47AlienAI::Think, Freeform use)"), EPath::Contract,
			TEXT("ALIEN-OWNER-20261123: FS47PaleOne::Think, through S47AlienAI::Observed as before: unseen and unheard it goes by where it last perceived the player and cannot tell the look. s47.alien.PaleOwner 0: FS47DevWaves calls the brain itself (the same answers). Where it comes out is FS47DevWaves's placing.") },
		{ TEXT("the Pale One in INVASION (FS47DevWaves)"), TEXT("FS47PaleOne (INVASION: S47AlienAI::Think, INVASION use)"), EPath::Named,
			TEXT("ALIEN-OWNER-20261123: FS47PaleOne::Think, through S47AlienAI::Observed, which gives INVASION the true reading (S47AlienAI::InvasionTrueReading, the named exception: they came for the player and know where he is, seen or not). INV-SNEAK-20261202 (s47.inv.Sneak): that reading is what S47InvasionSneak gives it: the player's true place while it perceives them (or they stand lit), else where it last did, and lost low and dark it searches.") },
		{ TEXT("Freeform's watchers and the figures in normal play, all kinds but the Tall One, the Pale One and the small ones (F10's -S47AlienAI, s47.alien.InPlay)"), TEXT("S47AlienAI::Think (FS47DevWaves feeds it)"), EPath::Contract,
			TEXT("Through S47AlienAI::Observed since d151: unseen and unheard it goes by where it last perceived the player and cannot tell the look. Where it comes out and its cover search (FS47DevWaves) are the owner's placing.") },
		{ TEXT("INVASION's figures, all kinds but the Tall One, the Pale One and the small ones"), TEXT("S47AlienAI::Think (FS47DevWaves feeds it)"), EPath::Named,
			TEXT("S47AlienAI::InvasionTrueReading: they came for the player and know where he is, seen or not. INV-SNEAK-20261202 (s47.inv.Sneak): the reading is what S47InvasionSneak gives it (the true place while perceived or lit, else the last; lost low and dark it searches).") },
		{ TEXT("the stillness rule's break: the low one or the tall one on a visit that does not pass a player standing still in the dark (FS47RuleBreak)"), TEXT("FS47RuleBreak (FS47FarmSite measures it)"), EPath::Named,
			TEXT("A17, Tom 22 November: a named exception to the senses' rules (\"innenfor 6 m merker de deg\"). Lamp off and still is not enough against this one, once in the game from night 4 after two, and every time at the arroyo (SCEN-ARROYO): FS47RuleBreak reads the true distance (FIn::Dist) to start 8 to 30 m off, stops, turns its head and comes on at a walk; at the arroyo within 6 m the true distance asks the chase's own eye (s47.alien.Contract 1, FS47FieldChase::Sees) before it Spots. It never takes by it: a take needs MayTake, a real sighting.") },
		{ TEXT("the week case's searcher at the Alderete farm (phase three of the shed, S47FarmHides.h)"), TEXT("FS47FarmSearcher (S47WeekCaseSearch.cpp senses it)"), EPath::Contract,
			TEXT("PLAN-CHECK-1 (UKESAKER patch 4, s47.week.Searcher): its brain steps on FS47Observed only: what its eye saw (FS47FieldChase::Sees, the Tall One's temper, real lines of sight), what it heard (FS47FieldChase::Hears: feet, things that fell, the flash) and a lamp held on it (FS47VisitAttention). It goes to the last sound, then the farm's hiding places in an order from the seed, and takes only a player it sees, on foot, after its sign. Where the player is goes in only through its senses; a hiding place, crouched with the lamp off, is read by them as hidden (S47FarmHides::SenseLowness). The thoughts that tell the player it went past are the world's, not its brain's.") },
		{ TEXT("J the grade (FS47Grade)"), TEXT("FS47Grade (S47GradePlay)"), EPath::Old, TEXT("A scripted meeting staged by the player's road metres and distances (FIn::PlaceM, FigureM), not a brain. SCEN-SNEAK-20261201 (s47.scen.Sneak): it reads the player's posture, lamp and pace only as a sight or hearing factor (physical visibility: S47Sneak::ScenSeen, ScenHeard), as the shared sense does.") },
		{ TEXT("K the pump at the water (FS47Pump)"), TEXT("FS47Pump (S47PumpPlay)"), EPath::Old, TEXT("Staged by the player's road-local place (FIn::Player). SNEAK-STAGED-20261202 (s47.scen.SneakStaged): in its way, its steps, its catch and how long it keeps coming read the player's posture, lamp and pace only as a sight factor (S47Sneak::ScenSeen, FIn::SeenK).") },
		{ TEXT("L the siege at Baca (FS47Siege)"), TEXT("FS47Siege (S47SiegePlay)"), EPath::Old, TEXT("Staged by the player's road metres, shelter and the opening looked at. SCEN-SNEAK-20261201 (s47.scen.Sneak): it reads the player's posture, lamp and pace only as a sight or hearing factor (physical visibility: S47Sneak::ScenSeen, ScenHeard), as the shared sense does.") },
		{ TEXT("M the red light on the ridge (FS47RedHill)"), TEXT("FS47RedHill (S47RedHillPlay)"), EPath::Old, TEXT("Staged by the player's road-local place (FIn::Player, TopM, FigureM). SNEAK-STAGED-20261202 (s47.scen.SneakStaged): the reach of its look and the middle's count read the player's posture, lamp and pace only as a sight factor (S47Sneak::ScenSeen, FIn::SeenK); the mist's sickness is the air's and unchanged.") },
		{ TEXT("N the haul road (FS47Haulroad)"), TEXT("FS47Haulroad (S47HaulroadPlay)"), EPath::Old, TEXT("Staged by the player's road-local place (FIn::Player). SCEN-SNEAK-20261201 (s47.scen.Sneak): it reads the player's posture, lamp and pace only as a sight or hearing factor (physical visibility: S47Sneak::ScenSeen, ScenHeard), as the shared sense does.") },
		{ TEXT("the crawler on the road (road_glimpse, S47RoadGlimpse)"), TEXT("FS47Happenings (road_glimpse, S47RoadGlimpse::PlanFor)"), EPath::Old, TEXT("A fixed crossing, asked by the night; it decides nothing from the player.") },
		{ TEXT("the Shadow Man (FS47ShadowMan)"), TEXT("FS47ShadowMan (S47ShadowManPlay)"), EPath::Old, TEXT("Its rule is the player's look itself (it freezes while observed): kept on purpose, as the design bible has it. SNEAK-PLAZA-20261201 and SNEAK-STAGED-20261202 (s47.scen.SneakPlaza, s47.scen.SneakStaged): the player's posture, lamp and pace read only as a sight factor (S47Sneak::ScenSeen); hidden low and dark among the rows in the chase he loses them, looked at or not (he does not move while looked at either way).") },
		{ TEXT("the Tall One at the farm's night scares (FS47FarmScares: tall, tall_again)"), TEXT("FS47FarmScares"), EPath::Old, TEXT("Staged by the player's walk toward it and the lamp on it: it only stands, watches and goes; not FS47TallOne's yet.") },
		{ TEXT("the Tall One at the edge of a SARO screen (SCREEN-TALL, FS47IndoorDread)"), TEXT("FS47IndoorDread (S47ScreenTall)"), EPath::Old, TEXT("Staged in a screen's view by where the player looks: a picture, not a figure that decides.") },
		{ TEXT("the small one at a door the player is behind (FS47DoorVisit)"), TEXT("FS47DoorVisit (FS47IndoorDread)"), EPath::Old, TEXT("A staged scene of its own, by where the player is (indoors, a door near them): not FS47SmallOne's yet; moving it is a decision.") },
		{ TEXT("the small ones on their errand round SARO (GREY-ERRAND, FS47GreyErrand)"), TEXT("FS47GreyErrand"), EPath::Old, TEXT("A staged round of its own (an antenna, the gate, the windows, the pickup, the garage door) that reads where the player is: not FS47SmallOne's yet; moving it is a decision.") },
		{ TEXT("the small one that looks in at a window (FS47IndoorDread's peek)"), TEXT("FS47IndoorDread"), EPath::Old, TEXT("A staged look in, by where the player is inside: not FS47SmallOne's yet; moving it is a decision.") },
		{ TEXT("the Pale One at the feed store (SCEN-FEEDSTORE, FS47MissionFeed)"), TEXT("FS47MissionFeed"), EPath::Old, TEXT("A mission's own Pale One, upright: its own hunt, room by room and door by door, on its own sight and hearing (it knows the player where it last saw or heard them; drawn first to where the player stands as it comes in), its own listen at each shut door, any taking through FS47Taken::Gate. Not FS47PaleOne's yet: moving it is a decision. SCEN-SNEAK-20261201 (s47.scen.Sneak): it reads the player's posture, lamp and pace only as a sight or hearing factor (physical visibility: S47Sneak::ScenSeen, ScenHeard), as the shared sense does.") },
		{ TEXT("the director's scripted figures, the Tall One among them (FS47ScriptPlayer)"), TEXT("FS47ScriptPlayer (Figure acts)"), EPath::Old, TEXT("A script's path, pace and stand: the author decides, not the figure.") },
	};
	return TConstArrayView<FOwner>(Rows, UE_ARRAY_COUNT(Rows));
}
