#pragma once

#include "CoreMinimal.h"
#include "S47Obj.h"
#include "UObject/Object.h"
#include "S47Inter.generated.h"

class AS47Web; class UPrimitiveComponent;

// core/Interaction.ts: the things the player can use or look at closely. A module adds one with
// its object (a scene path or handle), a label (empty: nothing to do with it right now, no
// prompt) and what using it does; the walker's line of sight picks it.
struct SIGNAL47_API FS47Interactable
{
	FString Id;
	FS47Obj Object;
	TFunction<FString()> Label;        // empty hides the prompt (inert right now)
	TFunction<void()> Use;
	double Range = -1;                 // metres; -1: the default (2.4)
	TFunction<FString()> Examine;      // what a closer look says (the zoom), English
	double ExamineRange = 8;
	bool bLook = false;                // only there to be looked at: never used, never in the way
};

// story/looks.ts: what a closer look says about things that carry no Examine of their own
struct FS47Look
{
	TFunction<FString()> Say;
	double Range = -1; // -1: a metre past where it can be used
};

UCLASS()
class SIGNAL47_API US47Inter : public UObject
{
	GENERATED_BODY()

public:
	void Init(AS47Web* InWeb) { Web = InWeb; }

	// Interaction.add: replaces one with the same id
	FS47Interactable& Add(const FS47Interactable& It);
	FS47Interactable* Get(const FString& Id);
	TMap<FString, FS47Look> Looks;

	// The prologue's things are labelled and used by AS47Story by id (its own switch); anything
	// exported but not added here goes to these.
	TFunction<FString(const FString&)> FallbackLabel;
	TFunction<void(const FString&)> FallbackUse;

	// Interaction.pick / examine / update, from the eye along the view (Unreal space)
	FString Pick(const FVector& EyeUE, const FVector& DirUE, double MaxDist = 2.4) const;
	bool ExamineAt(const FVector& EyeUE, const FVector& DirUE, FString& OutId, FString& OutText) const;
	FString Update(const FVector& EyeUE, const FVector& DirUE)
	{
		for (const TFunction<bool()>& H : Holds) if (H && H()) { Current.Reset(); return Current; }
		Current = Pick(EyeUE, DirUE);
		return Current;
	}
	// main.ts step: nothing is picked or offered while one of these holds (the field camera raised, ...)
	TArray<TFunction<bool()>> Holds;
	FString Current;

	FString LabelOf(const FString& Id) const;
	void UseId(const FString& Id);

	// PT159-S4/S7: what may be picked. In sight: nothing shown and solid (ECC_Visibility) on the eye's line more than SlackCm before
	// the target, except usable things, people, see-through materials, what the eye stands in and what is within NearCm of the
	// target's own box. An inert or out-of-reach hit on
	// the use ray is looked past when it is an invisible helper (PassOver). A door (DoorLike) also answers a ball DoorAimCm wide
	// along the ray, its sight checked with DoorSlackCm (the jamb round it).
	static constexpr double SightSlackCm = 10, DoorSlackCm = 20, DoorAimCm = 12, NearCm = 25;
	static bool SightBlockedBy(bool bShown, bool bUsable, bool bSeeThrough, bool bMover, bool bStartInside, bool bAtTarget, double BlockerCm, double TargetCm, double SlackCm);
	static bool PassOver(bool bSolidSight, bool bStartInside);
	enum class EJudge : uint8 { Take, Pass, Stop };
	static EJudge Judge(bool bUsable, bool bInReach, bool bOffers, bool bSolidSight, bool bStartInside, bool bInSight);
	static constexpr double TruckNearM = 2.6;
	static bool TruckAimOk(double EyeX, double EyeZ, double DirX, double DirZ, double BoxX, double BoxZ, double Heading, double HalfW, double HalfL, double ReachM, double& OutDistM, double& OutNearX, double& OutNearZ);
	// PLAY2-TRUCKREAR-20261124 (Tom, 0.9.201: "only a small area at the back can be pressed, or it registers as getting in"): the truck's
	// boarding box covers the whole truck, so only a 62 x 52 cm slab at the bed answered the cargo. Where the aim meets the truck's
	// footprint (metres, three's X/Z) decides: the rear RearShare of the half length and beyond (tailgate, rack, the bed from behind and
	// from its sides) is the cargo, the rest (cab, doors, hood) gets in. RearSign: +1 when the bed is the box's +Z end.
	static constexpr double TruckRearShare = 0.3;
	static bool TruckFootAim(double EyeX, double EyeZ, double DirX, double DirZ, double BoxX, double BoxZ, double Heading, double HalfW, double HalfL, double& OutDistM, double& OutLocalZ);
	static bool TruckRearZone(double LocalZ, double HalfL, double RearSign) { return LocalZ * RearSign >= TruckRearShare * HalfL; }
	static bool DoorLike(const FString& Id, bool bWebDoor);
	// REVIEW2-20261124: a point on a box (Local: in the box's frame, centimetres, from its centre; Half: its half sizes) within Margin of
	// the edge of the face it lies on. A use ray that meets a person's talk box there (npc:*) first asks what is behind it (Pick).
	static bool NearBoxEdge(const FVector& Local, const FVector& Half, double Margin);
	static constexpr double NpcEdgeCm = 10.;
	// ENTRANCE-USABLE-20261204 (critic d255: the spare key, the walkie and the recorder on the hall dresser took twenty tries, the
	// charger beside them took the aim): s47.inter.SmallAim 1 (default) lets these small things answer a ball SmallAimCm wide along
	// the ray when nothing else is picked, and before the charger when the ray meets the charger. SmallThing: the ones that do;
	// LowPick: what gives way to them. 0 = as before.
	static constexpr double SmallAimCm = 9;
	static bool SmallThing(const FString& Id);
	static bool LowPick(const FString& Id);
	// PERF-N37 (s47.perf.SmallAimLazy 1, default): PickSmallNear's ball sweep (up to 6 passes, nearly every frame on foot) only runs when
	// the eye is within SmallReachCm of the box of a small thing (SmallThing); the sweep reaches 280 cm + the ball, so the answer is the
	// same. The nodes are listed again when the web's items or marks change (or every 2 s), so a thing put down is found at once.
	// 0 = the sweep every time, as before.
	static constexpr double SmallReachCm = 300;
	static bool SmallDue(bool bLazy, bool bNearSmall) { return !bLazy || bNearSmall; }
	static bool SmallBoxNear(const FBox& ThreeBox, const FVector& EyeUE, double ReachCm); // ThreeBox in three's metres; invalid: true (unknown, so sweep)
	// ENTRANCE-USABLE-20261204 (critic d255: "OPEN VISITOR ENTRANCE" stood on the screen while looking down the corridor): the eye
	// inside a door's own use box (the visitor entrance's stands 30-50 cm into the hall) offered that door whatever way it looked.
	// s47.inter.DoorInside 1 (default): the visitor entrance's box (exitDoor only) the ray starts inside is looked past; its leaf (and the ball beside the ray)
	// still answer. 0 = as before.
	static bool PassDoorInside(bool bOn, bool bStartInside, bool bWebDoor) { return bOn && bStartInside && bWebDoor; }
	static bool SelfTest(TArray<FString>& Lines);

private:
	UPROPERTY() TObjectPtr<AS47Web> Web;
	TArray<FS47Interactable> Items;
	TMap<FString, int32> ById;
	double RangeOf(const FString& Id) const;
	bool IsLook(const FString& Id) const;
	bool Occluded(const FVector& EyeUE, const FVector& AtUE, double SlackCm, const UPrimitiveComponent* Target) const;
	FString PickDoorNear(const FVector& EyeUE, const FVector& DirUE) const;
	FString PickSmallNear(const FVector& EyeUE, const FVector& DirUE) const;
	bool SmallNearEye(const FVector& EyeUE) const;
	mutable TArray<int32> SmallNodes;
	mutable int32 SmallSig = -1;
	mutable double SmallBuiltAt = 0;
	mutable int32 SmallSwept = 0, SmallSkipped = 0;
	FString PickTruckNear(const FVector& EyeUE, const FVector& DirUE) const;
	FString TruckRearCargo(const FVector& EyeUE, const FVector& DirUE, const double* NearLocalZ = nullptr) const;
};
