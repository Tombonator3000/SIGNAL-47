#pragma once
// S3 ODD VISITORS (round 3, 8 Dec 2026; s47.caliche.OddVisitors, default 1; 0 is D321 exactly: nothing here acts).
//
// The owner: "we have many cryptids and creatures from the base game plus the singer who looks like a king of rock and roll, the one
// that looks like Bigfoot, and the small visitor in a Hawaiian shirt". At most one odd visitor a night from night 3 (each guest from
// its own first night), each at most MostPerContract times in the contract (carried on the timecard). Never a hunter, never a copy, no
// county file, never named in what is said. Three guests, all three static bodies without a rig: they only stand, are put down where
// the clerk is not looking, and go the same way; the hairy one may step back a little into the dark, only while nobody sees it.
//
//  - The small one in the flowered shirt and straw hat (from night 3): the desk bell, and he waits at the till with a bottle of water
//    and a ten-dollar bill so new it creaks. No card, no sale is the rule. Take his bill: cash in the till, an audit mark for a sale
//    without a card, and a small tin pin left on the counter that stays there every night after (the keepsake). Push the water back:
//    he goes without a word and the closing sheet carries a complaint. Ignore him and he is gone; the water stands on the counter.
//  - The singer in the white suit (from night 5, only with S4's cars): the pink convertible turns in to a pump, he gets out (where the
//    clerk is not looking), fills it himself and sings at the pumps (told in text: the period record in the game is catalogued for the
//    far station only and its performer is unchecked, so PlayRecord stays false). While he is there nothing scary starts: no glimpse,
//    no restless customer, no turn, and the hunt's warning countdown holds (at most HuntHoldMost in all). He leaves a five-dollar tip
//    under the nozzle; it is the clerk's if fetched before closing.
//  - The big hairy one (from night 7, never on a knock night): a heavy tread behind the building, standing at the edge of the rear
//    yard light, on the rear-door camera. Then a crash on the pump side: the refuse container's lid thrown back, its bags torn open on
//    the ground (a cleanup job: three piles; left, it costs SpillCents and an audit note), and it stands past the container at the
//    edge of the forecourt light. Shot at, it bellows and goes; the next local at the till heard the shot and walks out.
//  - Shot at, the small one or the singer is not hurt (never killed, no blood): a line, and he is gone at the next look away.
//  - Statics: put down and taken away only where neither the clerk's eye nor a station-watch picture shows the spot; one stared at
//    goes once the eye is off it (StareSoft), and past StareHard it is gone anyway, told as a blink.
//
// Never stacked: not during a hunt, a turn (S1), a glimpse (S6), a roaming copy or thief (S5), a power cut, the tall clerk, the relief
// sign-in, the payroll visit, the closing, the finale, a shared shift; the singer alone may come when the hunt's warning is up. Both
// ways: those modules check Busy() (S1's till and bin turns, S5's calm, S6's calm), the hunt's warning holds on HoldsHunt().
//
// Hooks (all marked "S3 Odd"): S47MidnightStation.cpp (bind and plan at StartShiftEvents, Step, TearDown, the prompt and Use, the pistol,
// the station watch, StartHunt, the closing report, extra duty, the probe, S1/S5/S6 calm), S47MidnightStation.h, S47MidnightShift.cpp
// (timecard, the warning's hold, the walkout, the cleanup charge), S47MidnightTraffic.h/.cpp (the guest car), S47MidnightGlimpse.h
// (Busy), S47MidnightTest.cpp (switch, route), caliche-shift-test.py.
#include "CoreMinimal.h"

class US47Main;
class FJsonObject;
class UStaticMeshComponent;
class UTextRenderComponent;
class FS47MidnightTraffic;
class FS47MediaSource;
class FS47GainNode;
class FS47AudioNode;

namespace S47MidnightOdd
{
	bool On();
	enum class EGuest : uint8 { None, Shirt, Singer, Hairy };
	inline constexpr int32 GuestCount = 3; // Shirt, Singer, Hairy (None is not counted)
	inline constexpr int32 FirstNight = 3, MostPerContract = 2, ChancePercent = 55;
	// Seconds into the shift: the guest is due FirstDue..+DueSpread; one that never found its calm within Expire of that is dropped.
	inline constexpr double FirstDue = 95., DueSpread = 170., Expire = 420., CalmBefore = 10.;
	// The small one waits this long at the till; the singer sings SingFor; the hairy one stands in the rear yard YardFor (less once
	// seen), waits at most BinWaitMost for the container to be out of sight, lingers past it BinLinger, and steps back at most
	// DriftMost into the dark, only while nobody sees it.
	inline constexpr double ShirtWait = 75., SingFor = 38., YardFor = 24., YardAfterSeen = 6., BinWaitMost = 60., BinLinger = 28.;
	inline constexpr double Drift = .32, DriftMost = 1.4;
	// Review 8 Dec: the singer holds the hunt's warning at most this long in all (then it runs on and the hunt sends him off); a guest
	// stared at goes once the clerk's eye is off it after StareSoft, and after StareHard whatever the clerk does (a blink).
	inline constexpr double HuntHoldMost = 75., StareSoft = 12., StareHard = 45.;
	// The period record is catalogued for the far station only and its performer is unchecked (FREE_ASSET_CATALOG, MUSIC-20261113).
	inline constexpr bool PlayRecord = false;
	inline constexpr int32 WaterCents = 100, TipCents = 500, SpillCents = 150, SpillPiles = 3;
	// The pink convertible in S4's model table (FS47MidnightTraffic, "Only passing by (and for S3 to borrow)").
	inline constexpr int32 ConvertibleModel = 9;
	const TCHAR* GuestId(EGuest Guest);
	int32 GuestFrom(EGuest Guest);
	double HeightOf(EGuest Guest);
	const TCHAR* BodyPath(EGuest Guest);

	// Carried on the timecard (caliche-night-shift.json, "oddVisitors"); a card without it reads as this default.
	struct FCard
	{
		int32 Seen[GuestCount] = { 0, 0, 0 }; // visits in this contract, by guest (Shirt, Singer, Hairy)
		bool bPin = false;                     // the small one's tin pin lies on the counter
		bool IsDefault() const { return !bPin && Seen[0] == 0 && Seen[1] == 0 && Seen[2] == 0; }
	};
	FCard& Signed();
	void ReadCard(const TSharedPtr<FJsonObject>& Card, FCard& Out);
	void WriteCard(const TSharedPtr<FJsonObject>& Card, const FCard& In);

	struct FPlan { EGuest Guest = EGuest::None; double Due = 0.; };
	// Tonight's guest (pure): none before FirstNight, on a quiet night (bQuiet: the finale, night 14's return, a shared shift), or by the
	// seed; never one already seen MostPerContract times; the singer only with cars (bCars), the hairy one never on a knock night (bKnock).
	FPlan PlanNight(int32 Seed, int32 Night, const FCard& Card, bool bCars, bool bKnock, bool bQuiet);
	FString Arrival(EGuest Guest);
	void SelfTest(TFunctionRef<void(bool, const FString&)> Check);
}

class FS47MidnightOdd
{
public:
	struct FContext
	{
		US47Main* M = nullptr;
		double Floor = 0;                                   // the shop floor, scene metres
		// Web metres (x, z): where the small one stands at the counter, the clerk's till stand, the refuse container's middle, the rear
		// yard at the edge of its light (and a step further), past the container at the edge of the forecourt light (and a step further).
		FVector2D ShirtSpot = FVector2D::ZeroVector, TillStand = FVector2D::ZeroVector, Bin = FVector2D::ZeroVector;
		FVector2D Yard[2] = { FVector2D::ZeroVector, FVector2D::ZeroVector }, Beyond[2] = { FVector2D::ZeroVector, FVector2D::ZeroVector };
		FVector CounterTop = FVector::ZeroVector;           // three metres: the counter top in front of the small one
		FVector PumpNozzle[2] = { FVector::ZeroVector, FVector::ZeroVector }; // pump 1 (road side) and 2: the tip's place
		FVector2D PumpStand[2] = { FVector2D::ZeroVector, FVector2D::ZeroVector }; // where the singer stands by each pump
		TFunction<bool(bool)> Calm;                         // nothing else on (bWarningOk: the hunt's warning may be up)
		TFunction<bool()> Warning;                          // the hunt's warning is up (no hunt yet)
		TFunction<bool()> TillFree;                         // no customer in the shop or at the till
		TFunction<bool()> BinFree;                          // the refuse container holds nothing of its own tonight (knock, eyes, copy)
		TFunction<void(double)> Lid;                        // the container's lid, degrees
		TFunction<void()> Bell;
		TFunction<bool(const FVector2D&, double)> AimHits;  // the pistol's line meets a figure standing there this tall
		TFunction<FS47MidnightTraffic*()> Traffic;
		TFunction<void(const FString&)> Say;
	};
	FS47MidnightOdd() = default;
	~FS47MidnightOdd();
	FS47MidnightOdd(const FS47MidnightOdd&) = delete;
	FS47MidnightOdd& operator=(const FS47MidnightOdd&) = delete;

	void Bind(FContext In);
	// A new night (the station's clock-in): the plan, and the pin on the counter if the card has it.
	void Begin(int32 Seed, int32 Night, const S47MidnightOdd::FCard& Card, bool bCars, bool bKnock, bool bQuiet);
	void Clear();
	void Step(double Dt);
	// Each station-watch picture (Mount and Aim in web metres): the hairy one is on the rear-door camera.
	void CameraFrame(const FVector& Mount, const FVector& Aim, double FovDegrees);
	// A guest is here (or the singer's car is on the forecourt): nothing else starts.
	bool Busy() const;
	// The singer is here: the hunt does not start (the warning's countdown holds).
	bool HoldsHunt() const;
	// The small one is at the till: the next customer waits until he is gone (at most ShirtWait).
	bool HoldsQueue() const;
	// The hunt begins anyway (a shared shift's hunt, a test): every guest is gone.
	void HuntBegins();
	FString Prompt() const;
	bool Use();
	// A pistol shot: true when it was aimed at a guest (the hairy one bellows and goes, the next local walks out; the small one and the
	// singer are not hurt and go at the next look away). Never blood, never a body.
	bool Shot();
	// The next local to reach the till after the shot heard it: due once; the shift closes that visit as a walkout (bLeft). A copy
	// arriving does not care and does not take it (bLeft false only logs).
	bool SpookPending() const { return bSpook && !bSpookTaken; }
	void TakeSpook(bool bLeft);
	// A figure standing outside (for S4's cars to stop for).
	bool FigureAt(FVector2D& Out) const;
	int32 CreditCents() const;
	int32 CleanupCents() const;
	TArray<FString> ReportLines() const;
	S47MidnightOdd::FCard SignedCard() const;
	S47MidnightOdd::EGuest Tonight() const { return Plan.Guest; }
#if !UE_BUILD_SHIPPING
	// -S47MidnightOddTest: force tonight's guest now and read back.
	void ForceForTest(S47MidnightOdd::EGuest Guest);
	struct FProbe
	{
		FVector2D Till = FVector2D::ZeroVector, Forecourt = FVector2D::ZeroVector, Pump[2] = { FVector2D::ZeroVector, FVector2D::ZeroVector };
		TFunction<bool()> HuntHeld;   // the shift's warning would hold now (the station's OddHoldsHunt)
		TFunction<bool()> OthersCalm; // S6's calm and S5's calm as the station reads them (false while a guest is here)
	};
	void ProbeForTest(const FProbe& P);
#endif

private:
	using EGuest = S47MidnightOdd::EGuest;
	enum class EPhase : uint8 { Off, Armed, Coming, Here, Yard, Bin, Leaving, Done };
	FContext Ctx;
	S47MidnightOdd::FPlan Plan;
	S47MidnightOdd::FCard Card;
	int32 Night = 0;
	EPhase Phase = EPhase::Off;
	double Clock = 0, CalmFor = 0, Age = 0, Held = 0, LastRearFrame = -1., Drifted = 0, Wait = 0, HuntHeld = 0;
	// The last station-watch picture (UE): nothing is put down or taken away where it shows within .6 s.
	FVector CamLens = FVector::ZeroVector, CamAxis = FVector::ZeroVector;
	double CamFov = 0, CamAt = -1.;
	bool bForced = false; // the route's guest: comes and stays whatever else is on (ForceForTest)
	bool bShown = false, bSeen = false, bSeenOnCamera = false, bWarnSaid = false, bShotAt = false, bSpook = false, bSpookTaken = false, bSpookLeft = false;
	// The body
	TWeakObjectPtr<UStaticMeshComponent> Body;
	FVector2D At = FVector2D::ZeroVector, DriftTo = FVector2D::ZeroVector;
	double Yaw = 0, BodyHeight = 1.8;
	// The small one: his bottle and bill, the outcome, the pin
	TWeakObjectPtr<UStaticMeshComponent> Bottle, Bill, Pin;
	TWeakObjectPtr<UTextRenderComponent> BillText;
	enum class EDeal : uint8 { None, Sold, Refused, Ignored, Shot };
	EDeal Deal = EDeal::None;
	// The singer: his car (S4's id), the pump, the song, the tip
	int32 CarId = INDEX_NONE, Pump = 0;
	double Parked = 0;
	TSharedPtr<FS47MediaSource> Song;
	TSharedPtr<FS47GainNode> SongGain;
	TSharedPtr<FS47AudioNode> SongPan;
	TSharedPtr<FS47MediaSource> Fading; // the song fading out, stopped at the end of its fade
	double FadingLeft = 0.;
	TWeakObjectPtr<UStaticMeshComponent> Tip;
	TWeakObjectPtr<UTextRenderComponent> TipText;
	bool bTipTaken = false, bTipLeft = false, bSang = false, bSingerShot = false;
	// The hairy one: the spilled bags
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Piles;
	bool bTipped = false;
	int32 PilesLeft = 0;
	int32 Credit = 0;
#if !UE_BUILD_SHIPPING
	int32 ProbeStage = 0;
	double ProbeBegan = -1., ProbeMark = 0.;
	int32 ProbeCredit = 0;
#endif

	bool Start();
	bool CalmNow(bool bWarningOk) const { return bForced || (Ctx.Calm && Ctx.Calm(bWarningOk)); }
	bool TillFreeNow() const { return bForced || (Ctx.TillFree && Ctx.TillFree()); }
	bool Build(EGuest Guest, const FVector2D& Spot, const FVector2D& FaceTo);
	void RemoveBody();
	void Draw();
	double GroundAt(const FVector2D& P) const;
	FVector HeadUE(const FVector2D& P, double Height) const;
	// The clerk could see this spot (the head or the feet; by eye or on the station watch), or is looking right at it (Reach cm, MinDot).
	bool Visible(const FVector2D& P, double Height) const;
	bool SeenPoint(const FVector& Three) const;   // by eye or on the last station-watch picture
	bool OnCamera(const FVector& Three) const;
	double Now() const;
	// A guest waiting Waited seconds to go may go now (see StareSoft, StareHard).
	bool MayGo(const FVector2D& P, double Height, double Waited);
	bool Looking(const FVector2D& P, double Height, double ReachCm, double MinDot) const;
	bool Facing(const FVector& Target) const;
	UStaticMeshComponent* Part(const TCHAR* Mesh, const FVector& Bottom, const FVector& SizeCm, const TCHAR* Material, const FColor* Tint = nullptr);
	UTextRenderComponent* Label(const FString& Text, const FVector& At, double Yaw, float Size, const FColor& Color);
	void Sound(const TCHAR* Prefix, const FVector& At, float Gain, float Rate);
	void StartSong(const FVector2D& Where);
	void StopSong(double Fade);
	void StepShirt(double Dt);
	void StepSinger(double Dt);
	void StepHairy(double Dt);
	void TipBin();
	void PlacePin();
	void Finish(const TCHAR* Why);
};
