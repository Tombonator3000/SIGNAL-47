#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47NpcPanel.h"
class US47Main;
class SWidget;

// TOWNSFOLK-20261108 (Tom, 8 November): Caliche's regular people, Freeform only: the attendant at the gas station, the waitress at the
// Mesa Diner, the deputy at the substation and the souvenir man. They remember what the player has done (places found, tips on 1420,
// what was bought in town, help given, a night lost), they talk about it and about what has gone on at places on the catalogue
// (S47EventPlaces), one new thing a day each, and the town notices when one of them is gone.
//
// Gone: the night's events take someone through Vanish() (an API for FS47Happenings and the F10 menu; Happenings itself is not
// changed here), and Step takes one of them of its own accord after a night's event at the place they are that night, now and then. While
// someone is gone their place is empty (the deputy's car and lit window, and the souvenir man on his stoop: FS47Town's own switches,
// which nothing else moves in Freeform),
// the others talk of nothing else, callers on 1420 ask after them (FS47RadioTips' "town:" lines), and asking about it keeps a field
// record. They come back after a few days and will not say where they were.
class FS47Townsfolk
{
public:
	explicit FS47Townsfolk(US47Main* Main) : M(Main) {}
	void Begin(const S47J::FObj& Saved);
	void Stop();
	// At exit or in the purge (FS47FreeformSession::Stop without bCanRestore): only the plain list of who is away, no figures.
	void ResetAway();
	void Step(double Dt);
	S47J::FObj Save() const;

	// "attendant", "waitress", "deputy", "souvenir_man"; and how the others speak of them ("the attendant at the gas station").
	static const TArray<FString>& People();
	static FString Called(const FString& Who);
	static FString Speaker(const FString& Who); // "THE ATTENDANT"
	// The place on the catalogue each one works at (S47EventPlaces): "gas", "diner", "sheriff", "souvenir".
	static FString WorksAt(const FString& Who);
	// Where each one is in the hours a night's events come (S47TownDay's day: from dusk on): the deputy and the souvenir man at home
	// ("h02", "h03"), the attendant (the night man) at the gas station, the waitress at the diner's counter. With -S47TownDayOff:
	// WorksAt, as before.
	static FString NightPlaceOf(const FString& Who);

	// One thing this person says today, as "THE DEPUTY: ...": the newest that has not been said by them, else the last one again.
	// Empty: they have nothing to say (or are gone).
	FString Gossip(const FString& Who);
	// Every line this person could say now, newest first (for the tests and F10).
	TArray<FString> Candidates(const FString& Who) const;

	// ---------- gone ----------
	// The night's events took Who (last seen at a catalogue place, may be empty). False: not one of them, or someone is already gone.
	// N-17 (s47.town.Witness17): BackDay > 0 sets the day they are back (else DaysAway), OnDay > 0 the day they went (else today);
	// bUnderLight: taken under the light in front of the player (the counter's line the day after says so: a note on the door).
	bool Vanish(const FString& Who, const FString& Place, int32 BackDay = 0, int32 OnDay = 0, bool bUnderLight = false);
	bool Away(const FString& Who) const;
	// The day Who went (0: not gone). M7-SPREAD-20261113: the late case's rack log the day after (FS47Predecessor::LateRackDue).
	int32 GoneDay(const FString& Who) const { const FGone* G = Gone.FindByPredicate([&Who](const FGone& Each) { return Each.Who == Who; }); return G ? G->Day : 0; }
	// WEEK3-CASE-20261117: the day Who is back, from 08:00 (0: not gone). The week-three case's night is before it (FS47WeekCasePost).
	int32 BackDay(const FString& Who) const { const FGone* G = Gone.FindByPredicate([&Who](const FGone& Each) { return Each.Who == Who; }); return G ? G->Back : 0; }
	// Whoever is gone in the running game (one game at a time).
	static bool AwayNow(const FString& Who);
	// What the town has seen, for FS47RadioTips' "town:" lines: "away_deputy" while the deputy is gone, "back_deputy" for three
	// days after he is back.
	bool Has(const FString& Key) const;
	// Their post with nobody at it: the panel instead of a talk. True when Who is gone and the panel was shown.
	bool ShowAway(const FString& Who);
	// The waitress has no talk of her own in Freeform: the diner's counter (FS47FreeformSession::Use, "diner:waitress").
	bool Use(const FString& Id);
	void OpenDiner();
	// SISTERS-20261124: the counter's talk of the sister on shift (Darlene by day, Marlene at night); bAskedSister: Marlene asked about the
	// one who works days. MarleneLines: what she knows of the player's day, one a day.
	void OpenSister(bool bAskedSister);
	static TArray<FString> MarleneLines();
	// TIP-TRUE-20261124: the counter's "Leave a quarter and go" as the cash stands, taking it when chosen (FS47Fatigue::LeaveTip)
	S47NpcPanel::FChoice TipChoice();

	// NPC-DAY-FOLLOW-20261109: the counter's panel when she is not on her shift (S47TownDay::Counter): Behind "cook" (by day,
	// through the hatch), else nobody (before the kitchen opens, Hour before noon, or the cook's break).
	static FString DinerLine(const FString& Behind, double Hour);
	// For a counter's panel: a line of the attendant's or the souvenir man's, or who is minding it while they are gone.
	// N-17: the attendant taken under the light (s47.town.Witness17): nobody minds it, a note on the door (WitnessNote).
	FString CounterLine(const FString& Who);
	static const TCHAR* WitnessNote();
	// The odds and the wait, worked out from the game's seed: whether a night's event at their place takes them, how long they stay away.
	static bool TakenBy(int32 Seed, int32 Night, const FString& Who);
	static int32 DaysAway(int32 Seed, const FString& Who, int32 Day);
	static constexpr int32 RestDays = 7; // at least this many days between one going and the next
	// Who a night's events took (empty: nobody): the first of the four whose place that night (NightPlaceOf) was used that night and
	// whose roll says so.
	// LastNightOf: the night a catalogue place was last used (FS47EventPlaces::LastNight).
	static FString TakenAfter(int32 Seed, int32 Night, TFunctionRef<int32(const FString&)> LastNightOf);
	// NPC-DAY-FOLLOW-20261123 (s47.town.TakenByPlan): the same by the hour of the event. A place of theirs (where they work, their
	// house) used that night takes them only if their day had them there at the clock it was used at (PlaceAt: S47TownDay::WhereAt;
	// false, no day running). A place whose clock is not known (LastClockOf -1: an older save) goes by NightPlaceOf as before.
	// OutPlace: where it took them.
	static FString TakenWhere(int32 Seed, int32 Night, TFunctionRef<int32(const FString&)> LastNightOf, TFunctionRef<double(const FString&)> LastClockOf,
		TFunctionRef<bool(const FString& Who, double Clock, FString& OutPlace)> PlaceAt, FString* OutPlace = nullptr);
	// s47.town.TakenByPlan as it is now (FS47Visitors asks it for Eloy Baca too).
	static bool TakenByPlan();
	// What the town makes of a night's event by its kind (FS47EventPlaces::LastKind), for talk: "lights" (seen from far off),
	// "doors" (somebody at a door or a window), "figure" (somebody out walking), "stock" (cattle). Empty: nothing anybody talks of.
	static FString Talk(const FString& Kind);

	// PT-NOTEBOOK-20261109: the notebook's WHO & WHAT, one box for each of them the player has talked to or found gone: who they are,
	// and one plain line in the player's pencil from what they have told (Told), or how long their place has been empty. It says that
	// someone is gone and nothing of why.
	struct FCard { FString Who, Name, Role, Line; bool bGone = false; };
	TArray<FCard> Cards() const;
	// The line, from what Who has told (Told's keys without "who:"), the day, and the day they went (0: here). TitleOf names a place.
	static FString CardLine(const FString& Who, const TArray<FString>& Keys, int32 Today, int32 GoneDay, TFunctionRef<FString(const FString&)> TitleOf);
	static FString RoleOf(const FString& Who); const TSet<FString>& ToldKeys() const { return Told; } // MARGINALIA-20261109: what they have told, "who:key" (S47Marginalia::FactsOf)
	// Where someone gone was last seen, pencilled on the survey sheet (US47Flow::MapView).
	void FillMap(struct FS47MapView& V) const;
	// F10
	void DevReturnAll();
	static bool SelfTest(TArray<FString>& Lines);

private:
	US47Main* M = nullptr;
	struct FGone { FString Who, Place; int32 Day = 0, Back = 0; bool bLight = false; };
	TArray<FGone> Gone;      // gone now
	TArray<FGone> Returned;  // came back (the town still talks of it for a while)
	TSet<FString> Told;      // "who:key": said once
	TMap<FString, int32> SaidDay; TMap<FString, FString> LastSaid;
	int32 LastVanishDay = -100, CheckedNight = 0;
	double StepIn = 0;
	void Publish();
	void StepGrave(); // M4: the cemetery behind the church, once the waitress has told of it
	// The town's own figures as who is gone says: the deputy's car and window, the man on the stoop. bAll: everyone back (Stop).
	void ShowPosts(bool bAll);
	struct FLine { FString Key, Text; int32 Rank = 0; };
	TArray<FLine> Lines(const FString& Who) const;
};
