#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

class US47Main;
class FS47RoswellGroup;
class UPrimitiveComponent;

// ALIEN-AI-20261120 (-S47EastWingAiTest=<dir>, bare: Saved/EastWingAiTest):
// Live East Wing AI & escape-route verification in an isolated Freeform /tmp run at SARO:
//   Scenario A (two real sounds across the real lab/garage partition wall):
//     Spawns a real small figure inside East Wing (Room 1 parts store / Room 2 calibration) with doors in a logged known state,
//     fires two S47Noise::Make sounds (louder occluded inside Room 0 test lab, clearer unoccluded in Room 3 garage via open doorway),
//     verifies real UWorld ECC_Visibility line traces block across the solid partition wall and clear through the doorway, and verifies
//     the live figure's sensory/routing target selects the unoccluded garage sound without ghosting through the solid partition wall.
//   Scenario B (alternative escape route walkability):
//     With the personnel door (LeafOpen[0]) closed/blocked from Room 0 (test lab), verifies the blocked personnel exit refuses passage,
//     and verifies an unobstructed player-capsule-sized path (both UWorld capsule sweep and live AS47Walker step-walk) exists from
//     Room 0 through Room 2 (calibration) and Room 3 (garage) to the alternative exits (open service door LeafOpen[1] and raised
//     roll-up garage door).
//   Writes screenshots to <dir>/*.png and JSON evidence to <dir>/result.json ("status": "PASS" | "FAIL").
class FS47EastWingAiTest
{
public:
	explicit FS47EastWingAiTest(US47Main* Main);
	static void Start(US47Main* Main);
	bool Step(double Dt);

private:
	enum class EStage : uint8
	{
		Wait,
		SetupDoors,
		Spawn,
		ObserveSound,
		WalkSetup,
		WalkTest,
		ShotWait,
		Done
	};

	US47Main* M = nullptr;
	bool bEnabled = false;
	bool bStartedFreeform = false;
	bool bDone = false;
	bool bOk = true;
	EStage Stage = EStage::Wait;
	FString Root;
	FString LastShotPath;
	double Started = 0.0;
	double At = 0.0;
	double Clock = 0.0;

	// Door states captured on entry so Finish restores them cleanly.
	bool bDoorsSaved = false;
	bool bPersonnelWasOpen = true;
	bool bServiceWasOpen = true;
	bool bGarageWasShut = false;

	// Scenario A state.
	int32 AlienId = 0;
	int32 StartRoom = -1;
	int32 SpotTry = 0;
	int32 ObserveSub = 0;
	bool bSoundHeard = false;
	double MinAlienX = 1e9;
	double StartSound2Dist = 0.0;
	FVector AlienStart = FVector::ZeroVector;
	FVector Sound1 = FVector::ZeroVector;
	FVector Sound2 = FVector::ZeroVector;

	// Scenario B state.
	int32 WalkSub = 0;
	int32 WalkLeg = 0;
	double ProgressAt = 0.0;
	FVector ProgressPos = FVector::ZeroVector;
	TArray<FVector> WalkRoute;

	TArray<TSharedPtr<FJsonValue>> Evidence;

	FS47RoswellGroup* Group() const;
	void Line(bool bGood, const FString& Case, const FString& Text);
	void Shot(const TCHAR* Name);
	void Finish(const FString& Why);
	void LookAt(const FVector& TargetThree);
	void CollectAlienIgnore(TArray<const UPrimitiveComponent*>& OutIgnore) const;
	bool TraceClear(const FVector& FromThree, const FVector& ToThree, const TArray<const UPrimitiveComponent*>& Ignore, FString* OutHit = nullptr) const;
	bool CapsuleClear(const FVector& FromThree, const FVector& ToThree, const TArray<const UPrimitiveComponent*>& Ignore, FString* OutHit = nullptr) const;
};
