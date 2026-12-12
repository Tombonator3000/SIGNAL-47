#pragma once

#include "CoreMinimal.h"
#include "S47Obj.h"
#include "S47Seen.h"
#include "S47TripoCreature.h"
#include "S47RoswellGroup.h"

class AS47Web;
class US47Main;

// web/src/core/glimpses.ts. The original distant silhouette remains the asset-missing fallback.
// Tom, 31 October: the actual small Roswell body now peeks at nearby windows/corners,
// takes a moment to notice the observer, then ducks or withdraws behind the real cover.
// The quiet opening, encounter guards and maximum eight appearances are preserved.
// Historical fallback: Them, in the background (HENDELSER.md, section 7; Tom, 16 October:
// always there, something that could happen at any time). One figure, about 1.2 m, black with a
// faint rim, stands still somewhere 40 to 300 m off, at the edge of the view. It is there only
// while it is more than 25 degrees from the middle of the view: looked at, zoomed at, lit by the
// flashlight, or come closer than 40 m, and it was not there. No effect, no sound. It never moves
// and never comes nearer (the rules in HENDELSER.md, section 4).
//
// Where: behind the far antennas at SARO, out in the dark round Caliche and the diner, and on the
// highway's shoulder ahead of the truck at the far end of the headlights. When: now and then,
// rarely at first and more often towards morning, at most eight in a night. main.ts decides when
// it may run (not in the prologue, not in a cinematic, not once THE EVENT has the night).
//
// The figure is the web version's Silhouette('glimpse') (core/roadside.ts): a group under the scene
// named 'glimpse' with the body and its rim (the shell, drawn from behind) as built in code. The
// export has it as it was built, hidden; this moves it, turns it and colours its rim. (Round 14's
// painted outlines, which the web version swaps in once their pictures have loaded, are not in the
// export: the figure here is always the one in code, and its poses look the same.)

struct FS47GlimpsesIn
{
	bool bOk = false;
	bool bHeld = false;
	/** 'saro' | 'road' | empty (null). */
	FString Scene;
	FS47Cam Cam;
	double Clock = 0;
	/** The ground's height under a point of this scene. */
	TFunction<double(double, double)> Ground;
	/** Driving the highway: the truck's position and its heading (for the spot ahead). */
	struct FTruck { FVector Pos = FVector::ZeroVector, Dir = FVector::ZeroVector; };
	TOptional<FTruck> Truck;
	bool bFlashlight = false;
	double Zoom = 0;
	/** PHOTO-SNEAK-20261130: how low the player keeps (AS47Walker::Sneak(): 0 standing, 1 crouched, 2 hidden; S47Sneak.h). */
	double Lowness = 0;
	/** The night's curve lets one stand now (its peak); unset, it may. */
	TOptional<bool> May;
	/** How much sooner one comes than its own pace (the curve's peak). */
	TOptional<double> Pace;
};

class SIGNAL47_API FS47Glimpses
{
public:
	explicit FS47Glimpses(AS47Web* InWeb);

	/** Where it stands now ('S-11', 'town-south', 'shoulder' ...), empty when it does not. */
	FString Up;
	int32 Count = 0;

	/** Where its head is while it stands somewhere (story/seen.ts), or unset. */
	TOptional<FVector> Where() const;
	/** The figure (the album's frames find it by its name, as the web version's scene does). */
	FS47Obj Figure() const { return Fig; }
	FVector Position() const { return FigPos; }
	bool Visible() const { return bVisible; }
	bool HasNativeBody() const { return bRoswell; }
	/** The two control-room windows it can look in at, ground-level point outside each (Three metres, X and Z). */
	static TArray<FVector2D> SaroWindowSpots();

	void Attach(US47Main* Main);
	int32 DevSpawn(int32 Number, FS47RoswellBrain::EMode Mode, bool bRoof=false);
	int32 ControlledSpawn(int32 Number, FS47RoswellBrain::EMode Mode, bool bRoof=false, const TOptional<FVector>& Near=TOptional<FVector>()); // LOOP-R10B: Near, its way in
	int32 ExpandControlled(int32 Wanted);
	void ControlledStep(double Dt, const FS47GlimpsesIn& Input);
	void ControlledRelease();
	bool ControlledPending() const; // a controlled group's restore waits for its area
	void ControlledShape(bool bOn); // VISIT-SHAPE-20261117: the controlled visit's body leaves once it has run or its time is up (S47VisitShape)
	S47J::FObj SaveControlled() const;
	bool RestoreControlled(const S47J::FObj& Saved);
	void DevMode(FS47RoswellBrain::EMode Mode, double SearchFor = 0, double SearchRadius = 3.5); // FIELD-CHASE-20261114: FS47RoswellGroup::SetMode
	void DevClear();
	// A visit's attention on the small ones: stop and face this, easing back. Unset lets go.
	void HoldAttention(const TOptional<FVector>& Look, double Back, bool bHeard, int32 OnlyId = INDEX_NONE);
	void DevStep(double Dt,const FS47GlimpsesIn& Input);
	TArray<FS47RoswellGroup::FView> Individuals() const;
 UPrimitiveComponent* ControlledPhotoBody(int32 Id) const;
	bool DoorOccupied(const FBox& DoorwayUE) const;
	FS47RoswellGroup* RoswellGroup() const { return Group.Get(); } // PLAY-31-19: for -S47AlienDoorTest's probes
	void Update(double Dt, const FS47GlimpsesIn& S);
	/** Put it at a named place now if it can stand there (the developer menu, the tests). */
	bool Now(const FS47GlimpsesIn& S, const FString& Id);
	/** A new night, the title, a save opened. */
	void Reset();
	/** PHOTO-SNEAK-20261130 (Gruppe 2, 4): s47.photo.SecondLook (1). A figure that was seen and went comes back once for a second
	 *  look, from another side, within SecondLookFrom to SecondLookTo seconds (the next one here: another place than the one it left;
	 *  FS47Happenings figure_near: once a night, off to another side of the player). 0: as before. */
	static bool SecondLook();
	static constexpr double SecondLookFrom = 30, SecondLookTo = 90;
	/** Pure: the wait before the next one after one went (Roll 0 to 1): the second look's once a night, else Normal. */
	static double WaitAfter(bool bSeenAndGone, bool bUsed, bool bRule, double Roll, double Normal);
	/** Pure, for FS47Happenings' figure_near: whether its second look set for DueAt (the night's pace seconds) is due at PacedNow,
	 *  still waits (false, bLapsed false) or has lapsed (a minute past it, another night, a clock gone back: a Continue). */
	static constexpr double BackLapse = 60;
	/** PHOTO-SNEAK-20261130 (review): the one second look of a night, shared by the glimpse, the live small ones (FS47RoswellGroup)
	 *  and the figure on the open ground (FS47Happenings): the night it was spent (FS47FreeformSession::NightOf; Reset forgets it). */
	static bool SecondLookFree(int32 Night) { return BackNightUsed != Night; }
	static void SpendSecondLook(int32 Night) { BackNightUsed = Night; }
	/** Pure: whether the figure's second look may stand now (the night's rhythm and tiers: FS47Happenings::MayStart; nothing else on
	 *  the ground; on foot outdoors; no scenario, week's case or big night holding the night; the hour's tier a glimpse at least). */
	static bool BackMay(bool bMayStart, bool bGroundFree, bool bOnFoot, bool bHeld, bool bBigNight, bool bTier) { return bMayStart && bGroundFree && bOnFoot && !bHeld && !bBigNight && bTier; }
	static bool BackDue(double PacedNow, double DueAt, double ClockNow, double SetClock, int32 NightNow, int32 SetNight, bool& bLapsed);

	static bool SelfTest(TArray<FString>& Lines);

private:
	void SyncGroup();
	TSharedPtr<FS47RoswellGroup> Group;
	friend struct FS47RoswellPoseDriver;
	bool bPreviewDriver = false;
	TWeakObjectPtr<AS47Web> Web;
	FS47Obj Fig;
	FVector FigPos = FVector::ZeroVector;
	bool bVisible = false;
	bool bRoswell = false;
	TWeakObjectPtr<USceneComponent> BodyRoot;
	FS47TripoCreature Body;
	FString ActiveScene;
	FVector BasePos = FVector::ZeroVector, Cover = FVector::ZeroVector;
	double Facing = 0, Noticed = 0, Withdraw = -1, ExposureNow = 1;
	bool bWindow = false;
	double Wait = 0;
	double T = 0;
	// PHOTO-SNEAK-20261130 (4): whether the one up now has been looked at; where the last seen one stood; the second look spent tonight
	bool bLookedAt = false, bBackUsed = false, bBackPending = false;
	FString LeftId;
	void Went(int32 Night);
	static int32 BackNightUsed;

	struct FSight { double Off = 0, Dist = 0; bool bInView = false; };
	static FSight Sight(const FS47Cam& Cam, const FVector& At, double HeadY = .6);
	struct FAt
	{
		FString Id; FVector P = FVector::ZeroVector; uint32 Rim = 0;
		FVector Cover = FVector::ZeroVector; bool bWindow = false; FString Scene;
	};
	TOptional<FAt> Pick(const FS47GlimpsesIn& S, const FString& Only = FString()) const;
	bool ClearLine(const FVector& Eye, const FVector& Head, FString* BlockedBy = nullptr) const;
	void UpdateRoswell(double Dt, const FS47GlimpsesIn& S);
	void DrawRoswell(double Exposure, double Clock);
	void Place(const FAt& At, const FVector& Cam);
	void Stand(const FAt& At, const FVector& Cam);
	void SetVisible(bool bOn);
	void Hide();
};
