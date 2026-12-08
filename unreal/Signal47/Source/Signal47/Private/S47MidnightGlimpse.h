#pragma once
// S6 GLIMPSES (round 3, 8 Dec 2026; s47.caliche.Glimpses, default 1; 0 is D319 exactly: nothing here acts).
//
// Creatures seen in ordinary play, a few a night, by the card's seed. Far away on nights 1 and 2 (a figure crossing the road), at the
// till window from night 3 (it watches, and walks off once it has been looked at), near from night 5 (a customer standing at the end
// of the aisles who is only on the sales-floor camera, something crawling between the pumps, something under the parked sedan), and
// from night 9 something standing behind the clerk, only on the sales-floor camera. Each is brief and fair: seen from where the clerk
// works (the till, the pump, the forecourt) or on the station watch the shift already teaches. A glimpse that was seen is logged, told
// in one quiet line once it is gone, and the night's hunt starts where it was (the G-05 pattern); from night 5 it also names the
// hunter's body (S1's form table: the thing glimpsed is the thing that hunts). An unseen glimpse costs nothing.
//
// Never stacked: not during a hunt or its warning, a turn (S1), a power cut, the tall clerk, the relief sign-in, the payroll visit,
// the closing, the finale, a shared shift, the driver interview or a paper on screen, and not in the first CalmBefore seconds after
// one of them; a glimpse in the open is taken away unseen when one begins. At most MaxPerNight.
// Nothing here touches the sky, the stars or the global fog.
//
// Hooks (all marked "S6 Glimpses"): S47MidnightStation.cpp (bind and plan at StartShiftEvents, Step, Paused, TearDown, the station
// watch's frames, StartHunt's start, the closing report, the probe), S47MidnightTest.cpp (switch, route), caliche-shift-test.py.
// S4 (S47MidnightTraffic) optional call point: FS47MidnightGlimpse::HeadlightsSweep, "a car's headlights are sweeping here now".
#include "CoreMinimal.h"
#include "S47MidnightTurn.h"

class US47Main;
class USceneComponent;
class UStaticMeshComponent;
struct FS47TripoCreature;

namespace S47MidnightGlimpse
{
	bool On();
	enum class EKind : uint8 { Road, Window, Aisle, Pumps, UnderCar, Behind };
	inline constexpr int32 KindCount = 6;
	inline constexpr int32 MaxPerNight = 2;
	// First night of each: the road from 1, the window from 3, near contact from 5 (two near ones from 7), behind the clerk from 9.
	inline constexpr int32 WindowFrom = 3, NearFrom = 5, TwoNearFrom = 7, BehindFrom = 9;
	// Seconds: calm needed before one shows; the first due after FirstDue..+FirstSpread of the shift, the second Gap..+GapSpread after;
	// one that could not show within Expire of its time is dropped (under the car waits for a car, the camera ones for the watch).
	inline constexpr double CalmBefore = 8., FirstDue = 75., FirstSpread = 60., Gap = 150., GapSpread = 120., Expire = 240.;
	// How long a seen one stays: in sight before it counts, and after it counts; one that walked off stands at the end of its way
	// (Linger) until the clerk looks away.
	inline constexpr double SeenAfter = .25, CameraHold = 1.6, WindowHold = 1.0, RoadPause = 1.6, CarHold = .35, Linger = 6.;
	// Review 8 Dec: a hunt that would start inside the shop closer than this to the clerk keeps its own start (no warning there),
	// and no glimpse shows within TakenReach of another figure (the G-05 eyes outside the till window share its spot).
	inline constexpr double MinInsideGap = 3.5, TakenReach = 2.5;
	const TCHAR* KindId(EKind Kind);
	bool CameraOnly(EKind Kind);   // only the station watch shows it
	bool Inside(EKind Kind);       // the hunt it starts begins inside the shop
	bool Near(EKind Kind);         // close contact
	int32 FirstNight(EKind Kind);
	struct FPlan
	{
		int32 Num = 0, Role = 0;
		EKind Kind[MaxPerNight] = { EKind::Road, EKind::Road };
		double Due[MaxPerNight] = { 0., 0. };
	};
	FPlan PlanNight(int32 Seed, int32 Night);
	// S1's table: the hunter's body (rigged, one that runs) and the body that stands still at a window or behind the clerk (may be static).
	// With TrueForm off the hunt is D317's Pale One, so both are the Pale One. The crawler between the pumps: the Tall One sneaking if
	// that is tonight's hunter, else the small one (Roswell).
	S47MidnightTurn::EForm HuntForm(int32 Role, int32 Night, int32 Seed, bool bTrueForm);
	S47MidnightTurn::EForm StandForm(int32 Role, int32 Night, int32 Seed, bool bTrueForm);
	S47MidnightTurn::EForm CrawlForm(S47MidnightTurn::EForm Hunter);
	// The quiet line once it is gone, and the hunt's opening cause.
	FString Told(EKind Kind);
	FString Cause(EKind Kind);
	FString ReportOf(EKind Kind);
	void SelfTest(TFunctionRef<void(bool, const FString&)> Check);
}

class FS47MidnightGlimpse
{
public:
	struct FContext
	{
		US47Main* M = nullptr;
		double Floor = 0;                            // the shop floor, scene metres
		// Web metres (x, z): the till window (outside), the end of the aisles under the sales-floor camera, behind the counter,
		// the terminal's stand, the service bay inside, the front door outside, the till.
		FVector2D WindowSpot = FVector2D::ZeroVector, AisleSpot = FVector2D::ZeroVector, BehindSpot = FVector2D::ZeroVector;
		FVector2D TerminalStand = FVector2D::ZeroVector, BayInside = FVector2D::ZeroVector, DoorOutside = FVector2D::ZeroVector, AtTill = FVector2D::ZeroVector;
		FVector SalesCamera = FVector::ZeroVector;    // the sales-floor camera's mount (the aisle customer faces it)
		double IslandX = 0, ParkZ = 0;               // the pump island and where the sedan parks
		TFunction<bool()> Calm;                      // no hunt or its warning, turn, power cut, clerk down, shared shift, tall clerk, relief
		                                             // sign-in, payroll visit, closing or finale
		TFunction<bool(const FVector2D&)> Taken;     // another figure (the G-05 eyes) stands within TakenReach of this spot
		TFunction<bool(FVector2D&, int32&)> ParkedCar; // the sedan standing at a pump: its middle and the pump (1 road side, 2 shop side)
		TFunction<bool()> ForecourtBusy;              // D321: a car is driving on the forecourt (no crawler at the pumps or under a car then)
		TFunction<void(const FString&)> Say;
		TFunction<TArray<FVector2D>(const FVector2D&, const FVector2D&)> Path;
	};
	FS47MidnightGlimpse() = default;
	~FS47MidnightGlimpse();
	FS47MidnightGlimpse(const FS47MidnightGlimpse&) = delete;
	FS47MidnightGlimpse& operator=(const FS47MidnightGlimpse&) = delete;

	void Bind(FContext In);
	// A new night: tonight's plan (Seed: the card's; Punch: the seed S1's forms use).
	void Begin(int32 Seed, int32 Night, int32 Punch);
	void Clear();
	void Step(double Dt);
	// A paper or the closing sheet is up: a glimpse in the open goes unseen, and the calm starts again after it.
	void Settle();
	// Each station-watch picture (Mount and Aim in web metres, as S47MidnightWatch::Cameras).
	void CameraFrame(const FVector& Mount, const FVector& Aim, double FovDegrees);
	// S4 call point: a car's headlights sweep from From along Dir (web metres) now. On a road night the crossing waits for this
	// (up to Expire), and walks through the beam.
	void HeadlightsSweep(const FVector2D& From, const FVector2D& Dir);
	bool SeenTonight() const { return bSeen; }
	bool Busy() const { return Phase == EPhase::Showing || Phase == EPhase::Leaving; } // S3 Odd: a glimpse is out now (no odd visitor then)
	int32 ShownTonight() const { return Shown; } // D321: glimpses put up tonight (seen or not)
	// The hunt starts: where the last seen glimpse was (false: none seen, bMayStart false (another start stands: G-07, G-05, G-03, the
	// finale, a shared shift), no path from there, or an inside start within MinInsideGap of Clerk). Nothing more shows tonight.
	bool HuntStart(bool bMayStart, const FVector2D& Clerk, FVector2D& OutAt, bool& bOutInside, FString& OutCause);
	FString ReportLine() const;
#if !UE_BUILD_SHIPPING
	// -S47MidnightGlimpseTest: force one glimpse now; then aim the clerk, feed the watch, and read back.
	void ForceForTest(S47MidnightGlimpse::EKind Kind);
	bool ShowingForTest() const { return Phase != EPhase::Off && HasBody(); }
	bool GoneForTest() const { return Phase == EPhase::Off && bForcedDone; }
	FVector HeadForTest() const;
	FVector2D AtForTest() const { return At; }
	S47MidnightGlimpse::EKind KindForTest() const { return Kind; }
	S47MidnightTurn::EForm HunterForTest() const;
	void RevealForTest(bool bReveal);
	bool ToldForTest() const { return bToldTonight; }
	// The route itself (glimpses-*): the kind by night (1-2 road, 3-4 window, 5-8 aisle, 9+ behind) or -S47MidnightGlimpseKind=<id>.
	struct FProbe
	{
		FVector2D Till = FVector2D::ZeroVector, Terminal = FVector2D::ZeroVector, Forecourt = FVector2D::ZeroVector;
		FVector2D PumpStand[2] = { FVector2D::ZeroVector, FVector2D::ZeroVector };
		TFunction<void()> CarVisit, StartHunt;
		TFunction<FVector2D()> HunterAt;
	};
	void ProbeForTest(const FProbe& P);
#endif

private:
	enum class EPhase : uint8 { Off, Armed, Showing, Leaving };
	enum class EBody : uint8 { Form, Local, Crab };
	FContext Ctx;
	S47MidnightGlimpse::FPlan Plan;
	int32 Next = 0, Night = 0, Punch = 0;
	double Clock = 0, CalmFor = 0, Age = 0, Hold = 0, LastFrame = -1., SeenAt = -1., InSight = 0, Speed = 0, Stood = 0;
	bool bSeen = false, bSeenThis = false, bHuntBegun = false, bToldPending = false, bToldTonight = false, bForcedDone = false, bForced = false;
	EPhase Phase = EPhase::Off;
	S47MidnightGlimpse::EKind Kind = S47MidnightGlimpse::EKind::Road;
	S47MidnightGlimpse::EKind SeenKind = S47MidnightGlimpse::EKind::Road;
	FVector2D SeenStart = FVector2D::ZeroVector;
	TArray<FString> Report;
	// The body on show
	EBody Body = EBody::Form;
	S47MidnightTurn::EForm Form = S47MidnightTurn::EForm::PaleOne;
	TWeakObjectPtr<USceneComponent> Root;
	TUniquePtr<FS47TripoCreature> Rig;
	TWeakObjectPtr<UStaticMeshComponent> Static;
	double Scale = 1, Hover = 0;
	bool bCameraOnly = false, bMoving = false;
	FVector2D At = FVector2D::ZeroVector;
	double Yaw = 0;
	TArray<FVector2D> Route;
	// The road crossing (S4's headlights move it into their beam)
	FVector2D RoadFrom = FVector2D::ZeroVector, RoadTo = FVector2D::ZeroVector;
	bool bHeadlightsTonight = false;
	int32 Shown = 0;
#if !UE_BUILD_SHIPPING
	int32 ProbeStage = 0;
	double ProbeBegan = -1., ProbeMark = 0.;
#endif

	bool Start(S47MidnightGlimpse::EKind What);
	bool Build(EBody What, S47MidnightTurn::EForm WhatForm, bool bOnCameraOnly);
	bool HasBody() const;
	void Draw(double Dt);
	void Remove();
	void Gone();
	void Seen(bool bOnCamera);
	bool InView(double Reach, double MinDot) const;
	double HeadHeight() const;
	double GroundAt(const FVector2D& P) const;
	void Face(const FVector2D& Toward);
	bool Walk(double Dt);
	FVector2D HuntSpot(S47MidnightGlimpse::EKind What) const;
	bool StandAtEnd(double Dt);
	bool CanHuntFrom(const FVector2D& Spot, bool bInside) const;
	void StepShown(double Dt);
};
