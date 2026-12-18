#pragma once
// S1 TRUE FORM (round 3, 8 Dec 2026; s47.caliche.TrueForm, default 1; 0 is D317 exactly: nothing here acts).
//
// An exposed copy turns into what it is, in front of the clerk: the tubes over the till stutter three times, a scream, the view is
// pulled to its head, the body twists (head round 150 degrees, the upper arms stretched to 1.6, the back bent over), 0.15 s of full
// dark, and when the light comes back the true form stands where the driver stood and the driver's body lies folded on the tiles,
// empty and dark. Smoke at its feet, sparks from the tube. Eight seconds later it runs out (or strikes, if the clerk is within a
// metre). The skin must be carried out to the refuse container, or the morning audit finds it. If a hunt comes tonight, the hunter
// wears the form (S47MidnightTurn::HunterBody, read by the station's MakeFigure).
//
// Where it happens (hooks in S47MidnightStation.cpp / S47MidnightShift.cpp, all marked "S1 TrueForm"):
//   Till: a copy refused with at least two of its tells proven, from night 5 (before night 5 it walks, as today).
//   Bin:  a served copy standing by the refuse hopper (G-01) caught on the station watch, from night 5.
//   Door: the hunt begins with a customer walking in through the open front door, turning under the tubes; the hunter is held
//         inside it until the light comes back (HoldsHunter, TakeHunterRelease).
//
// The form per local body (pure, FormFor): deputy Nordic; earl and souvenir man Tall One; patron Tall One or, by the account's seed,
// the small Roswell; nora, radio woman and waitress Pale One (Cosmic from night 9); attendant Pascagoula (static, kept to the counter
// and the bin); everyone Flatwoods from night 11 (static, hovering). Before night 5 only the Pale One. A hunter must run: statics give
// way to the Pale One there.
#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "S47TripoCreature.h"
#include "S47TripoNew.h"

class US47Main;
class UWorld;
class UNiagaraComponent;
class UMaterialInstanceDynamic;
class FS47CameraMoment;

namespace S47MidnightTurn
{
	bool On();
	enum class EForm : uint8 { PaleOne, TallOne, Nordic, Cosmic, Roswell, Pascagoula, Flatwoods };
	inline constexpr int32 FormCount = 7;
	enum class ESite : uint8 { Till, Bin, Door };
	inline constexpr int32 FirstNight = 5, MinProven = 2, CosmicNight = 9, FlatwoodsNight = 11;
	// Seconds from the first flicker: the view pulled in, the dark, the light back on the true form; then how long it stands.
	inline constexpr double SnapAt = .30, DarkAt = 1.10, RevealAt = 1.25, StandFor = 8., DoorHandOver = 1.0;
	inline constexpr double AttackReach = 1.0, RunSpeed = 3.4, DoorWalkSpeed = 1.35, StrikeDamage = 35;
	const TCHAR* RoleId(int32 Role);
	const TCHAR* FormId(EForm Form);
	const TCHAR* SiteId(ESite Site);
	struct FBody { const TCHAR* Skin = nullptr; const TCHAR* Clips = nullptr; const TCHAR* Static = nullptr; double HeightM = 1.9, HoverM = 0; };
	FBody BodyOf(EForm Form);
	bool Rigged(EForm Form);
	// A form the station's hunter can wear (rigged, with the idle and walk the hunt plays: not the small Roswell).
	bool CanHunt(EForm Form);
	// The form a local body turns into on this night; bMustRun: a hunter (no statics).
	EForm FormFor(int32 Role, int32 Night, int32 Seed, bool bMustRun = false);
	// A refusal at the till turns the copy: Proven is how many of its tells the clerk checked (0 for a local).
	bool TurnsAtTill(int32 Night, int32 Proven);
	// The tubes during the turn (three short outages, then the dark), and how far the body has twisted (0..1).
	bool LitAt(double T);
	double TwistAt(double T);
	// A point inside the watch camera's picture (UE space), with the margin the eyes use.
	bool InPicture(const FVector& LensUE, const FVector& AxisUE, const FVector& AtUE, double FovDegrees);
	// The twist on a clip pose (bone space in, bone space out; parents before children), as CrumplePose does it. K 0: untouched.
	bool TwistPose(const TArray<int32>& Parents, const TArray<FName>& Names, TArray<FTransform>& Local, double K, double Clock);
	// Tonight's hunter body if a turn chose one (full object paths); false: the station's own Pale One.
	bool HunterBody(FString& Skin, FString& Clips);
	// S6 Glimpses (S47MidnightGlimpse): a creature seen tonight names the hunter, unless a turn already has. False: the switch off,
	// a hunter already chosen, or a form that cannot hunt.
	bool PinHunter(EForm Form);
	void SelfTest(TFunctionRef<void(bool, const FString&)> Check);

	// S2 (S47MidnightGore) call point: the moment the body splits; sprays through S47MidnightGore::Burst (nothing with s47.caliche.Gore 0).
	// Direction in UE space; Scale 1 is a body's worth.
	void OnBurst(UWorld* World, const FVector& LocationUE, const FVector& DirectionUE, bool bCopy, double Scale);
	// Integration (D319): a held hunter is let go after this long whatever happens; a shot form stands still this long before it runs.
	inline constexpr double MostHold = 12., Recoil = .45, VanishFor = .18;

	// A station figure handed over (FFigure's parts): the turn owns them from here.
	struct FTaken
	{
		TWeakObjectPtr<USceneComponent> Root;
		TUniquePtr<FS47TripoCreature> Rig;
		TWeakObjectPtr<UStaticMeshComponent> Static;
		FVector2D At = FVector2D::ZeroVector;
		double Yaw = 0, Stature = 1;
	};
	template<class TFigure> FTaken TakeFigure(TFigure& Fig)
	{
		FTaken Out;
		Out.Root = Fig.Root; Out.Rig = MoveTemp(Fig.Rig); Out.Static = Fig.Static;
		Out.At = Fig.At; Out.Yaw = Fig.Yaw; Out.Stature = Fig.Stature;
		for (auto& Eye : Fig.DistantEyes) if (Eye.IsValid()) Eye->DestroyComponent();
		Fig = TFigure();
		return Out;
	}
	template<class TFigure> void Show(TFigure& Fig, bool bShow)
	{
		if (Fig.Root.IsValid()) Fig.Root->SetVisibility(bShow, true);
		if (Fig.Static.IsValid()) Fig.Static->SetVisibility(bShow, true);
	}
}

class FS47MidnightTurn
{
public:
	struct FContext
	{
		US47Main* M = nullptr;
		double Floor = 0;                         // the shop floor, scene metres (the ground under a point is asked of the walker)
		FVector2D DoorOutside = FVector2D::ZeroVector, DoorInside = FVector2D::ZeroVector, Pavement = FVector2D::ZeroVector;
		FVector2D TubeSpot = FVector2D::ZeroVector; // inside the front door, under the tubes, where the door entry turns
		FVector BinAim = FVector::ZeroVector;       // the refuse container's mouth, three-space metres
		TFunction<void(bool)> Power;              // the tubes and the shop lights (never touching the breaker)
		TFunction<void(int32, const TCHAR*)> Strike;
		TFunction<void(const FString&)> Say;
		TFunction<TArray<FVector2D>(const FVector2D&, const FVector2D&)> Path;
		TFunction<bool()> HandsFree;
		// D320: a point moved out of any parked customer's car (S4 TRAFFIC's walk blocks), so the run out never ends inside one.
		TFunction<FVector2D(const FVector2D&)> Clear;
		// BINPILE (S47MidnightBinPile): the skin thrown into the refuse container stays there; true when the heap took it and said its line.
		TFunction<bool()> Binned;
	};
	FS47MidnightTurn() = default;
	~FS47MidnightTurn();
	FS47MidnightTurn(const FS47MidnightTurn&) = delete;
	FS47MidnightTurn& operator=(const FS47MidnightTurn&) = delete;

	void Bind(FContext In);
	// The night is over (or a new one begins): everything gone, the lights as they were, tonight's hunter body forgotten.
	void Clear();
	bool Busy() const { return Phase != EPhase::Off; }
	// Integration (D319): a till or bin turn may start (the switch on, nothing in the shop, none yet tonight). Checked before a figure is handed over.
	bool CanBegin() const { return S47MidnightTurn::On() && !Busy() && !bTillOrBinTonight; }
	// The till's queue waits while a form is in the shop.
	bool HoldsQueue() const { return Busy() && Site != S47MidnightTurn::ESite::Door; }
	bool Begin(S47MidnightTurn::FTaken&& Body, int32 InRole, int32 InNight, int32 InSeed, S47MidnightTurn::ESite Where, int32 Proven);
	// Hunt start: choose the form the hunter wears (before the station makes it); then, with the front door open, a customer walks in.
	bool PlanDoorEntry(int32 InRole, int32 InNight, int32 InSeed);
	bool BeginDoorEntry();
	bool HoldsHunter() const;
	bool TakeHunterRelease(FVector2D& OutAt, double& OutYaw);
	// Integration (D319): a hunt begins while a till or bin turn is still in the shop. A form the hunter can wear becomes the hunter
	// (true: hide the station's hunter until TakeHunterRelease); a static one leaves in a blink of the tubes.
	bool AdoptHunt();
	// Where the last hand-over happened (the door and the till are inside the shop, the bin is not).
	S47MidnightTurn::ESite ReleasedFrom() const { return Site; }
	// What a pistol can hit: the customer walking in at the door, the body twisting, the form (three-space xz, height in metres).
	bool Target(FVector2D& OutAt, double& OutHeightM) const;
	// Hit by the clerk's pistol (the blood is the station's S2 call): a form recoils and goes, without its strike.
	void Shot();
	// The shift is paused (a paper, the closing sheet) or the clerk is down: the tubes on until the moment steps again.
	void Settle();
	void Step(double Dt);
	// The skin left on the floor: picked up rolled, dropped, thrown into the refuse container.
	bool Carrying() const { return Shell == EShell::Carried; }
	FString ShellPrompt() const;
	bool UseShell();
	bool ShellLeft() const { return Shell == EShell::Lying || Shell == EShell::Carried; }
	FString ReportLine() const;
	// Test: the stage of the moment and the form it chose.
	bool RevealedForTest() const { return bRevealed; }
	int32 TurnsForTest() const { return TurnsSeen; } // D320: turns begun (till, bin and door) since the station was built
	double AgeForTest() const { return Age; }
	S47MidnightTurn::EForm FormForTest() const { return Form; }
	bool ShellForTest() const { return Shell == EShell::Lying && (ShellRig.IsValid() || ShellStatic.IsValid() || Bundle.IsValid()); }
	bool FormShownForTest() const { return FormRoot.IsValid() || FormStatic.IsValid(); }
	FVector HeadForTest() const;

private:
	enum class EPhase : uint8 { Off, Walking, Turning, Standing, Running };
	enum class EShell : uint8 { None, Lying, Carried, Disposed };
	FContext Ctx;
	EPhase Phase = EPhase::Off;
	EShell Shell = EShell::None;
	S47MidnightTurn::ESite Site = S47MidnightTurn::ESite::Till;
	S47MidnightTurn::EForm Form = S47MidnightTurn::EForm::PaleOne;
	int32 Role = 0, Night = 0;
	double Age = 0, Clock = 0;
	bool bLitShown = true, bScreamed = false, bSnapped = false, bRevealed = false, bStruck = false, bTurnedTonight = false;
	bool bRelease = false;
	bool bTillOrBinTonight = false, bHuntWaiting = false, bHuntBegun = false;
	int32 TurnsSeen = 0;
	double HoldClock = 0, VanishLeft = 0, RecoilLeft = 0;
	S47MidnightTurn::ESite ShellSite = S47MidnightTurn::ESite::Till;
	FVector2D At = FVector2D::ZeroVector, ReleaseAt = FVector2D::ZeroVector;
	double Yaw = 0, ReleaseYaw = 0;
	TArray<FVector2D> Route;
	// The driver's body while it turns, then the skin
	S47MidnightTurn::FTaken Local;
	TUniquePtr<FS47TripoCreature> ShellRig;
	TWeakObjectPtr<USceneComponent> ShellRoot;
	TWeakObjectPtr<UStaticMeshComponent> ShellStatic, Bundle;
	FVector2D ShellAt = FVector2D::ZeroVector;
	// The true form
	TWeakObjectPtr<USceneComponent> FormRoot;
	TUniquePtr<FS47TripoCreature> FormRig;
	TWeakObjectPtr<UStaticMeshComponent> FormStatic;
	TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> FormGlow;
	double FormScale = 1, FormHover = 0;
	// Effects
	TWeakObjectPtr<UNiagaraComponent> SmokeFx, SparkFx;
	double SmokeLeft = 0, FxLeft = 0;
	TSharedPtr<FS47CameraMoment> Camera;

	bool BuildLocal(int32 InRole);
	void BuildForm();
	void Reveal();
	void MakeShell();
	void DrawLocal(bool bMoving, double Twist);
	void DrawForm(bool bMoving, double Dt);
	void RemoveForm();
	void RemoveLocal();
	void RemoveShell();
	void Leave();
	void Release();
	void Effects();
	void StepEffects(double Dt);
	void SetLit(bool bLit);
	bool MoveAlong(FVector2D& Where, double& Heading, double Speed, double Dt);
	double GroundAt(const FVector2D& P) const;
	FVector Three(const FVector2D& P, double Up) const;
};
