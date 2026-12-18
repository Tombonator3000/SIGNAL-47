#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Weather.h"
#include "S47RainCover.h"

class US47Main;
class AActor;
class UStaticMeshComponent;
class UPointLightComponent;
class UPrimitiveComponent;
class UMaterialInstanceDynamic;
class UNiagaraComponent;
class FS47GainNode;
struct FS47MapView;

// STRIKE-FIELD-20261116 (Tom 16 November, Docs/Design/World/LynFeltet/DESIGN.md): Tafoya Flat, a bounded piece of flat sagebrush
// west of the cairn where storms gather more often than anywhere else and the lightning comes down in it, in runs, many strokes in a
// few minutes, and almost never outside it. Nothing stands there that would explain it; the game never says why. Between storms the
// instruments notice (the counter ticks a little, the walkie and CB crackle, the needle wanders), and a strike leaves scorched brush
// and now and then a fulgurite, a tube of fused sand, that the sample kit takes. Standing in it on foot in a storm is dangerous, with
// warnings first (the hair, the buzz); the truck is safe. Freeform only, and only with -S47StrikeField until Tom has seen it.
namespace S47StrikeField
{
	// ---------- the place (road-local metres) ----------
	inline constexpr double X0 = -2150, X1 = -1250, Z0 = -250, Z1 = 1150, CX = -1700, CZ = 450;
	inline constexpr double GateX = -1235, GateZ = 450; // the old gate post and its tin sign, on the east edge
	inline const TCHAR* Title() { return TEXT("Tafoya Flat"); }
	inline constexpr double SaroX = 24, SaroZ = -300, TownX = 30, TownZ = 2200, KeepAwayM = 1200; // never a strike nearer these
	SIGNAL47_API bool On();                                       // -S47StrikeField
	SIGNAL47_API bool InField(double X, double Z, double Grow = 0);
	/** 1 inside the field, easing to 0 at Reach metres outside it (what the instruments feel). */
	SIGNAL47_API double FieldK(double X, double Z, double Reach = 700);

	// ---------- the storms (pure, from the seed and the calendar day) ----------
	/** A storm over the field: Start (absolute game seconds), then Build game seconds of gathering, Peak of strikes, Fade of it moving
	 *  off. The game's clock runs 15 to 26 times faster than the player's (FS47FreeformSession::AdvanceClock): an hour and a half of
	 *  peak is four to six minutes at the table. The strikes in it are timed in the player's seconds (Strikes). */
	struct FStorm { int32 Day = 0, Index = 0; double Start = 0, Build = 1800, Peak = 4800, Fade = 1200; bool bForced = false;
		double PeakAt() const { return Start + Build; } double PeakEnd() const { return Start + Build + Peak; } double End() const { return PeakEnd() + Fade; } };
	/** 0 to 2 storms a day, most in the afternoon and evening, never two at once. */
	SIGNAL47_API TArray<FStorm> Plan(int32 Seed, int32 CalendarDay);
	enum class EPhase : uint8 { None, Build, Peak, Fade };
	/** Where a storm is at Clock, and how much of it there is (0 to 1: the cloud over the field). */
	SIGNAL47_API EPhase PhaseAt(const FStorm& S, double Clock, double& OutK);
	/** Phase: which part of the storm it comes in (Build, Peak, Fade); At: real seconds after that part began. */
	struct FStrike { EPhase Phase = EPhase::Peak; double At = 0, X = 0, Z = 0, Power = 1; int32 Branches = 3; uint32 Shape = 0; };
	/** Every strike a storm brings, in order: one or two in the build, then in the peak runs of 3 to 7 a moment apart and a pause of 15
	 *  to 40 s between runs (planned for PeakRealS of the player's seconds; the peak ends when the clock says), one or two moving off.
	 *  All in the field but a few just past its edge. Never within KeepAwayM of SARO or the town. */
	inline constexpr double PeakRealS = 900;
	SIGNAL47_API TArray<FStrike> Strikes(const FStorm& S, int32 Seed);
	/** Ordinary weather elsewhere: how many strokes reach the ground on a square kilometre of open land per storm-hour (the rare one). */
	inline constexpr double ElsewherePerKm2Hour = .02;
	/** Thunder reaches the ear after the light: metres over the speed of sound. */
	inline constexpr double SoundMps = 343;
	inline double ThunderDelay(double Metres) { return FMath::Max(0.0, Metres) / SoundMps; }
	/** How loud it is at that distance (1 at the foot of it, 0.25 floor at the edge of hearing). */
	SIGNAL47_API double ThunderLoud(double Metres);

	// ---------- the danger (pure): warnings always come before harm ----------
	/** Stage: 0 nothing, 1 the hair stands up (a thought), 2 the buzz (rising, the needle spins), 3 drawn: a strike may come within
	 *  NearM. bExposed: on foot inside the field (the truck is safe). Charge climbs while exposed at the peak, falls fast otherwise. */
	struct FDanger { int32 Stage = 0; double Charge = 0, Buzz = 0; bool bWarnedHair = false, bWarnedBuzz = false; };
	inline constexpr double HairAt = 3, BuzzAt = 7, DrawnAt = 13, NearM = 18;
	/** the charge stops just past DrawnAt: however long one stands out there, it is gone in under five seconds after leaving */
	inline constexpr double ChargeCap = DrawnAt + 1;
	SIGNAL47_API void StepDanger(FDanger& D, bool bExposed, EPhase Phase, double Dt);
	/** True only at stage 3, after both warnings were given. */
	inline bool MayStrikeNear(const FDanger& D) { return D.Stage >= 3 && D.bWarnedHair && D.bWarnedBuzz; }

	// ---------- the words (checked by S47Dossier::LintWords in the self-test) ----------
	SIGNAL47_API TArray<FString> Words();
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}


// The field on the world: the storm over it (its cell on the sky, the cover over the player near it, the wind turning in toward it,
// rain), the strikes (a branched bolt of emissive segments, a short hard light at its foot and a softer one up in the cloud, a flash on
// the dome and the land, thunder after the distance, a crack when near), the fulgurites and burns they leave, the instruments, the
// danger and the map mark. Saved as "strike" in the Freeform save. Owned by FS47FreeformSession (StrikeField), only with the flag.
class SIGNAL47_API FS47StrikeField
{
public:
	explicit FS47StrikeField(US47Main* Main) : M(Main) {}
	~FS47StrikeField();
	void Begin(const S47J::FObj& Saved);
	void Stop();
	void Step(double Dt);
	S47J::FObj Save() const;
	void FillMap(FS47MapView& View) const;

	// ---------- what others read (all 0 with the flag off or no game) ----------
	/** How much storm there is over the field now, 0 to 1. */
	static double StormK();
	/** What the instruments feel where the player is, 0 to 1 (the field near, much more in a storm): the walkie's and CB's crackle. */
	static double Interference();
	/** The walkie's break (FS47FieldRadio::SetGearNoise): its crackle in the field, 1 once a strike near has killed it. */
	static double RadioNoise();
	/** The needle's wander now, degrees, where the player is (FS47Places' magnetometer says it won't settle). */
	static double NeedleWander();
	/** FS47WeatherLive: the storm in the weather where the player is (wind, rain, cloud, the wind turned in toward the field). */
	static void AddWeather(S47Weather::FNow& Want);

	/** Developer: a storm over the field now, its build shortened to BuildS seconds. */
	void ForceStorm(double BuildS = 40);
	S47StrikeField::EPhase Phase() const { return CurPhase; }
	/** The field camera's exposure (FS47FreeformDirector's OnExposure): the segments behind a Niagara bolt show for the film only. */
	void Exposure(bool bOn);
	/** Read back (tests): strike systems made, busy, and the rain's. */
	int32 FxMade() const { return FxPool.Num(); }
	int32 StrikesSeen() const { return Seen; }

	struct FFulgurite { FString Id; double X = 0, Z = 0, At = 0; bool bTaken = false; };
	struct FBurn { FString Id; double X = 0, Z = 0, At = 0, R = 2; };
	const TArray<FFulgurite>& Fulgurites() const { return Fulg; }
	/** The sample kit (FS47FreeformSession::TakeSampleAt): the nearest fulgurite still standing within Reach of X, Z (road-local) and
	 *  its id, else the nearest fresh burn's; false when none. bOutFulgurite: which. */
	bool SampleHere(double X, double Z, double Reach, FString& OutRef, double& OutAway, bool& bOutFulgurite) const;
	/** The kit took Kind from Ref: a fulgurite's soil lifts it out of the ground. */
	void Sampled(const FString& Ref, bool bSoil);
	/** For the camera (FS47FreeformDirector::TagPhoto): a bolt lit now, a fulgurite or a burn near. Group "strike" or "fulgurite". */
	struct FPhotoSubject { FString Group; FBox Box = FBox(ForceInit); TArray<const UPrimitiveComponent*> Parts; bool bLamps = false; };
	void PhotoSubjects(TArray<FPhotoSubject>& Out) const;
	/** The field's source in the register, once a storm was seen from near (empty until then). */
	const FString& SourceId() const { return Source; }

private:
	US47Main* M = nullptr;
	TSharedPtr<uint8> Life;
	bool bBuilt = false, bTest = false;
	// the storm now
	S47StrikeField::FStorm Cur; bool bHaveStorm = false; S47StrikeField::EPhase CurPhase = S47StrikeField::EPhase::None; double CurK = 0;
	double PhaseReal = 0, RealT = 0, TruckNearIn = 30; // the player's seconds into this part of the storm, in all, and to the next strike at the truck
	TArray<S47StrikeField::FStrike> Queue; int32 NextStrike = 0;
	TOptional<S47StrikeField::FStorm> Forced;
	// a bolt on the world: its segments (three-space ends, radius share), its lights and its life
	struct FSeg { FVector A, B; double R = 1; };
	// NIAGARA-PASS-20261116: with NS_S47_Strike the bolt is drawn by Fx and the segments stay for the field camera only (Exposure).
	struct FBolt { TArray<FSeg> Segs; TArray<TWeakObjectPtr<UStaticMeshComponent>> Comps; TWeakObjectPtr<UPointLightComponent> Foot, High;
		TWeakObjectPtr<UNiagaraComponent> Fx; FVector Base, Top; double Age = 0, Life = .7, Power = 1; double X = 0, Z = 0; };
	TArray<FBolt> Bolts;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Pool;
	TArray<TWeakObjectPtr<UPointLightComponent>> LightPool;
	// NIAGARA-PASS-20261116: the strikes' systems (made in Build; a busy one is free again once its embers and steam are done) and
	// the rain round the player in the field. Without the assets both stay empty and the field draws as before.
	struct FFxSlot { TWeakObjectPtr<UNiagaraComponent> C; double FreeAt = 0; };
	TArray<FFxSlot> FxPool;
	TWeakObjectPtr<UNiagaraComponent> RainFx;
	double FxT = 0, RainIdle = 0;
	S47RainCover::FState RainCover; // RAIN-INDOOR-20261124: no rain under a roof, faded out indoors
	bool bExposing = false;
	TWeakObjectPtr<UMaterialInstanceDynamic> BoltMat, GlassMat, BurnMat, PostMat;
	// the ground's marks
	TArray<FFulgurite> Fulg;
	TArray<FBurn> Burns;
	TMap<FString, TWeakObjectPtr<UStaticMeshComponent>> Marks;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> GateParts;
	int32 MarkSerial = 0;
	// the danger, the buzz and what died
	S47StrikeField::FDanger Danger;
	TSharedPtr<FS47GainNode> BuzzGain;
	double NearDue = -1, GearDeadUntil = -1;
	int32 Seen = 0, HairSaid = -1, BuzzSaid = -1, GlintSaid = 0;
	FString Source, LastStorm;
	double LastClock = -1;
	// the test (-S47StrikeFieldTest)
	int32 TestStage = 0; double TestT = 0, TestWait = 0; bool bTestOk = true, bTestDone = false; int32 TestShots = 0;

	bool Build();
	void ClearWorld();
	void StepStorm(double Dt, double Clock);
	void Fire(const S47StrikeField::FStrike& S, bool bNear);
	void LeaveMarks(const S47StrikeField::FStrike& S, double Clock);
	void StepBolts(double Dt);
	void StepRain(double Dt);
	UNiagaraComponent* StrikeFx();
	void FreeFx(FBolt& B);
	void StepDanger(double Dt, double Clock);
	void StepShared(double Clock);
	void SeatMark(const FString& Id, double X, double Z, bool bGlass, double R);
	void SeatGate();
	UStaticMeshComponent* Seg();
	UPointLightComponent* Light();
	bool PlayerRoad(double& OutX, double& OutZ, bool& bOutInTruck) const;
	bool World(double X, double Z, FVector& OutThree) const;
	double ClockNow() const;
	void Hit(bool bInTruck, double Clock);
	void EnsureSource(double Clock, const FString& What, const FString& Ref);
	void Crack(double Strength, double When);
	void TestStep(double Dt);
	bool TestCheck(bool bOk, const FString& What);
};
