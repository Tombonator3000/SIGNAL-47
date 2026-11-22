#pragma once

#include "CoreMinimal.h"

class US47Main;
class UStaticMeshComponent;
struct FS47MapView;

// SARO-COT (Tom, 9 November): a bed at the station. Until now sleep at SARO was only "REST UNTIL MORNING" on the OPS terminal. An
// army folding cot (canvas on two rails, X legs, a wool blanket folded at the foot, a pillow), built of plain shapes in the game's own
// materials, stands in the first of a few sensible places that is really free: inside a room's walk zone, clear of every walk
// collider, and with nothing of the world (wall, desk, shelf) in the space it takes, measured by traces through that space when it is
// built. It has its own walk collider, so it is walked round and not through.
//
// Lying down on it is the same rest as OPS: FS47FreeformSession::WaitUntil at the station (refused with the same words when something
// is close; woken by the night's own; FS47Fatigue counts it as a night at the station; the standby charge as at OPS), with the screen
// going dark and coming back. Saving is untouched: S47SaroSave saves at SARO as it does after a rest at OPS. Freeform only; nothing of
// the cot itself is saved, it is always there.
class SIGNAL47_API FS47SaroCot
{
public:
	explicit FS47SaroCot(US47Main* Main) : M(Main) {}
	~FS47SaroCot();
	void Begin();
	void Stop();
	void Step(double Dt);

	bool Built() const { return bBuilt && Spot >= 0; }
	/** Where it stands (three-space: the middle of it on the floor) and which way its length runs. */
	FVector Center() const { return At; }
	bool AlongZ() const { return bAlongZ; }
	FString Place() const;
	/** PT159-N2: the room it stands in, as NOW and the night log name it ("the east wing test lab"), and the way there from the control room. */
	FString Room() const;
	FString Way() const;
	/** PT160: the bed as the sleep lines name it: "On the field cot in <room>" ("On the field cot" without a room). */
	static FString BedName(const FString& InRoom);
	/** PT159-N2: the hours the station says to rest (from the night log's "before you sleep" at 00:15 until 07:00). */
	static constexpr double RestFrom = 0.25, RestUntil = 7.0;
	static bool RestDue(double Clock);
	/** "REST / The cot in <room>. <way>. ..." (empty without a room) and, while RestDue and the cot stands, tonight's line of it. */
	static FString RestLine(const FString& InRoom, const FString& InWay);
	FString RestTask(double Clock) const;
	/** PT159-N2: the cot on the survey sheet, road-local; and as a pin on the map view. */
	bool MapSpot(double& OutRoadX, double& OutRoadZ) const;
	void FillMap(FS47MapView& V) const;
	/** What the placement measured, place by place. */
	const TArray<FString>& Checks() const { return Notes; }
	/** Lie down: until 08:00, or for this many hours. False with the reason on the session's feedback, as at OPS. */
	bool Sleep(double Hours);
	void OpenMenu();
	/** Measure a place again now (F10): empty when it is clear, else what is in the way. */
	FString Measure(double X, double Z, bool bAlong) const;

	static constexpr double Length = 1.90, Width = 0.68, Height = 0.42;
	/** The next 08:00 after this world clock (seconds), as OPS's REST UNTIL MORNING has it. */
	static double MorningAfter(double Clock);
	static bool SelfTest(TArray<FString>& Lines);

	/** C4B-FIELD-COT-20261122 (master plan C4b; DECISIONS, Tom's progression: «feltseng og motellrom»). s47.saro.FieldCot, default 1: the
	 *  field cot. The cot stands at SARO, a start item as SARO-COT made it on 9 November (no purchase), and the truck's field cot (the stores'
	 *  "cot", $20 in week 1, put up at a place on the map) rests as this one does: the canvas creaks, the screen goes dark and comes back
	 *  with the night's words. The sleep itself is untouched (FS47FreeformSession::WaitUntil: the night's floor wakes it at 02:00-02:20 on a
	 *  night with nothing noticeable, here, in the field and at the motel alike), and the save stays SARO's. 0: no cot at SARO (rest at OPS,
	 *  as before 9 November) and the truck's cot rests at once, as before. */
	static bool Enabled();
	/** C4B-20261122: a rest away from the station shown as the cot's own, after a rest that was had (FS47FreeformSession::RestAt): the
	 *  truck's field cot (bMotel false, s47.saro.FieldCot) or a room at the motel (bMotel, s47.motel.Room: its door shut behind the player,
	 *  the dark, and let out at the room's door on the walk, FS47MotelNight::RoomDoor). Said: the words after the dark (empty: none). */
	void LieDownAway(bool bMotel, const FString& Said);
	/** Pure: an away rest is shown by its own switch. */
	static bool AwayShown(bool bMotel, bool bFieldCot, bool bMotelRoom) { return bMotel ? bMotelRoom : bFieldCot; }
	/** Pure: let out at the room's door only at SARO's ground and only if the player is still about where they lay down (a test or a
	 *  journey may have moved them in the dark's seconds). */
	static constexpr double PlaceSlack = 1.5;
	static bool LetOut(bool bAtSaro, double MovedM) { return bAtSaro && MovedM < PlaceSlack; }

private:
	US47Main* M = nullptr;
	TSharedPtr<uint8> Life = MakeShared<uint8>(0);
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
	TArray<FString> Notes;
	FVector At = FVector::ZeroVector;
	bool bBuilt = false, bAlongZ = true, bShown = false;
	int32 Spot = -1, Tries = 0;
	double Wait = 0, FadeLeft = -1;
	FString After;
	// C4B-MOTEL-ROOM-20261122: when the dark ends, out at the motel room's door (from where the player lay down)
	bool bLetOut = false;
	FVector LayAt = FVector::ZeroVector;
	bool Live() const;
	void Build();
	void Show(bool bOn);
	void SetCollider(bool bOn);
	void LetOutAtRoom();
};
