#pragma once

#include "CoreMinimal.h"
#include "S47Seen.h"

class AS47Web;
class US47Main;
class FJsonObject;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UNiagaraComponent;
class UTexture2D;
struct FS47GlowPoints;

// world/nightlife.ts: life in the night. Moths round the sodium lamps and the porch lights (and a
// few resting on the wall by a porch light), bats at the lamps the player walks under in the early
// night, dust in the flashlight's beam and in the headlights on the survey track, lights far out on
// the land (a car on a county road now and then, ranch and trailer windows that go out and come on, a
// siding's lamps), tumbleweeds caught where the wind left them, and now and then one across the
// highway or the lot in a gust. None of it is the story's. Its own random numbers, so the rest of the
// night goes the same with it or without it.
//
// The moths and bats are one cloud per area that moves in its vertex shader, the dust one cloud per
// beam: here instanced quads with those shaders ported (M_WebMoths, M_WebMotes, import_web.py), each
// copy's attributes as its custom data (the export's: export.js lifeOf). The far lights are a glow
// points node of the export's (S47Glow), the tumbleweeds the export's meshes.
//
// MOTHS-SAME-20261115 (Tom: every light the same moths as the gas station): the moths round the lamps are the canopy's Niagara swarm
// (S47Moths), a small one at each of the nearest lit lamps of the area shown (a pool of SwarmMax, SwarmM metres round the camera); the
// cloud's own moths are left out then (MothK 0), its bats and the moths resting on the walls stay. Without the system (absent, or
// -S47FxOff) the cloud draws its moths as before.

/** activity(clock, dawn): how much is about at this hour: the moths, the bats, the hour. */
struct FS47LifeActivity { double Moth = 1, Bat = 0, Hour = 2; };
SIGNAL47_API FS47LifeActivity S47LifeActivity(double Clock, double Dawn);

class SIGNAL47_API FS47NightLife
{
public:
	/** Tests: the night without its life. */
	bool bOff = false;
	void Build(US47Main* M);
	/** update(dt, t, o) (World.lifeStep): the camera, the sky's dawn, and quiet: one of the night's
	 *  strange things has it, or a cinematic (World.lifeQuiet). */
	void Update(double Dt, double InT, const FS47Cam& Cam, double Dawn, bool bQuiet);
	/** carNow(near): a car on the county road coming past (the tests, the developer menu). */
	bool CarNow(bool bNear = true);
	/** tumbleNow(anywhere): a tumbleweed now, crossing in front of the camera or the highway ahead of the truck. */
	bool TumbleNow(bool bAnywhere = false);
	/** What is drawn now (tests): moths, bats, far lights' car, a tumbleweed rolling, the dust. */
	/** The lamps' strengths as the moths' material reads them (uK): a row of floats, made with them. */
	static UTexture2D* LampRow(const TArray<float>& K);
	/** GAS-STATION-LIFT-01: the hour's activity as last stepped (Moth: how many moths are about, by the night's cooling and the dawn). */
	const FS47LifeActivity& Activity() const { return Act; }
	/** GAS-STATION-LIFT-01: the lamps of an area's cloud within Radius metres of At (three-space, world) go dark for the moths here:
	 *  another system draws the life round them (S47StationInsects under the gas station's canopy). How many lamps were ceded. */
	int32 Cede(const FString& Area, const FVector& At, double Radius);
	/** WORLD-LIFE-20261114 (S47WildLife's bats): the nearest lamp of the area shown that is lit now, within Radius metres of Cam (three-space,
	 *  world): its bowl or bulb, and whether it is a street lamp (bBig) or a porch light. False: none lit near, or the area's cloud is not drawn. */
	bool NearestLit(const FVector& Cam, double Radius, FVector& OutAt, bool& bOutBig) const;
	/** MOTHS-SAME-20261115: the lamp swarms: how many of the pool, how far round the camera (metres). */
	static constexpr int32 SwarmMax = 8, SwarmMaxLow = 4;
	static constexpr double SwarmM = 45;
	/** BAT-SOUNDS-20261127 (Tom 27 Nov: «liker at det er flaggermus noen steder, kanskje litt flaggermus lyder innimellom hvis man er
	 *  nærme? finn gratis lyd»; s47.audio.BatSounds 1, default): now and then, out on foot within BatFarM of a lit lamp of the area shown
	 *  whose cloud has its bats drawn (DrawnBats, the bat hours), a bat is heard at it: a soft wing flutter passing round the lamp
	 *  (Raw/night/batwing<n>, Freesound 437935, craigsmith, CC0) and often a squeak or a short chitter (batsqueak<n>, Freesound 455593,
	 *  coelhoigor, CC0), each at its own place on a panner, through the outdoor bus. One every BatGapMin..BatGapMax seconds at random,
	 *  as loud as BatSoundLevel and the bats' hour (Activity().Bat) have it; never indoors, in the cab, or while the night is hushed.
	 *  Its own random numbers (the life's own stay as they were). Without the recordings, or 0: silent as before. Read each time.
	 *  One log line a bat: "S47: bat heard: ...". */
	static constexpr double BatNearM = 12, BatFarM = 20, BatGapMin = 6, BatGapMax = 25, BatWing = .4, BatSqueak = .2, BatSqueakChance = .6;
	static bool BatSoundsOn();
	/** 1 within BatNearM of the lamp, smoothly to 0 at BatFarM. */
	static double BatSoundLevel(double Dist);
	/** The wait to the next bat for U (0..1 at random): BatGapMin..BatGapMax seconds. */
	static double BatGap(double U);
	/** How many bats heard so far (tests, the developer's line). */
	int32 BatsHeard() const { return BatHeard; }
	/** The lamps' row, the hour's activity (-S47SelfTest). */
	static bool SelfTest(TArray<FString>& Lines);

private:
	struct FLamp { FVector P, W; FLinearColor Col; bool bBig = false; double H = 0; int32 GlowNode = -1, GlowIndex = -1; double K0 = 1; bool bCeded = false; };
	struct FMoths
	{
		int32 Node = -1;
		TArray<FLamp> Lamps;
		int32 Low = 0, Moths = 0, Bats = 0, Resting = 0;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;
		TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
		TWeakObjectPtr<UTexture2D> KTex;
		TArray<float> K;
		FBox Reach = FBox(ForceInit);
		int32 DrawnMoths = 0, DrawnBats = 0;
		bool bSeen = false;
	};
	// MOTHS-SAME-20261115: one of the pool of lamp swarms, and the lamp of which area it hangs at (-1: free)
	struct FSwarm { TWeakObjectPtr<UNiagaraComponent> C; FString Area; int32 Lamp = -1; bool bOn = false, bLogged = false; };
	TArray<FSwarm> Swarms;
	bool bNoSwarm = true, bSwarmSeen = false;
	double SwarmQuiet = 0, SwarmPickT = 0;
	FString SwarmArea;
	void SwarmsBuild(AS47Web* W);
	void SwarmsUpdate(double Dt, const FVector& Cam, bool bLow);
public:
	/** MOTHS-SAME-20261115: which lamps get the pool's swarms: lit (K above 0.02), within Radius of Cam, the nearest N, nearest first. */
	static TArray<int32> SwarmPick(const TArray<FVector>& At, const TArray<float>& K, const FVector& Cam, int32 N, double Radius);
private:
	struct FWin { int32 I = -1; double Ph = 0; FVector P; double X = 0, Z = 0, Y = 0, Size = 1; FLinearColor Col; double On0 = 0, On1 = 0, K = 1; bool bTv = false; };
	struct FFar { int32 Node = -1; TArray<FWin> Win; int32 Car[3] = { -1, -1, -1 }; bool bGone = false; };
	struct FWeed
	{
		int32 Node = -1, BaseMat = -1;
		TArray<int32> FloodMats;
		bool bOn = false;
		FVector From = FVector::ZeroVector, Dir = FVector::ZeroVector, Axis = FVector::ZeroVector;
		double S = 0, Len = 0, Top = 5, Rest = 0, Spin = 0;
		struct FHop { double H = 0, Phase = 0, Next = 3; } Hop;
		FQuat Q = FQuat::Identity;
		FVector At = FVector::ZeroVector;
	};
	struct FResting { int32 Node = -1; FVector Centre; double Radius = 0; };
	struct FArea
	{
		FString Id;
		TOptional<FMoths> Moths;
		TOptional<FFar> Far;
		TOptional<FWeed> Weed;
		TArray<FResting> Resting;
		TArray<FVector> LampsW;
	};
	TArray<FArea> Areas;
	FArea* Find(const FString& Id);

	// the dust in a beam: its cloud (a quad each) and its own values
	struct FMotes
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;
		TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
		int32 N = 0;
		FVector Box = FVector::OneVector, Carried = FVector::ZeroVector;
		void Drift(double Dt, const FVector& V);
		// M5 sweep 2: drawn as short streaks (Group motes in a row along Streak, Step metres apart); the seed the box was made from
		uint32 Seed = 0;
		int32 Group = 1;
		double Step = 0;
		bool bBottom = false;
		FVector Streak = FVector::ZeroVector;
	};
	FMotes Flash, Head;
	// NIAGARA-PASS-20261116: the flashlight's dust as NS_S47_BeamDust (it hangs in the world and the beam sweeps through it; the
	// mote box above is hidden while this is there), the truck's exhaust and the dust it raises on dirt as NS_S47_Smoke. Each is
	// made behind the loading screen with the swarms; absent assets leave the motes as they were and no smoke.
	TWeakObjectPtr<UNiagaraComponent> BeamFx, ExhaustFx, GravelFx, DriftFx;
	bool bExhaustCar = false;
	void PassBuild(AS47Web* W);
	// WEATHER-20261108: the blowing sand round the eye (lit by the day; at night only a little, the lamp's and the headlights' own
	// dust thicken with it instead) and a shower's few drops (S47Weather::Live)
	FMotes Sand, Drops;
	/** M5 sweep 2: lay the motes out again in rows of Mo.Group along Dir (three-space, the way they are carried), so that each row reads
	 *  as one fine streak of sand or a falling drop rather than a round dot; only when the way has turned by more than a few degrees. */
	void Streaks(FMotes& Mo, const FVector& Dir);
	void Weather(double Dt, const FS47Cam& Cam, bool bOn, bool bLow, bool bOut, double Dawn);

	TWeakObjectPtr<AS47Web> Web;
	US47Main* M = nullptr;
	FS47LifeActivity Act;
	double Specks = 0, Cloud = 0, LastSpeed = 0;
	double WeedT = 0, CarT = 0;
	struct FCar { double Z = 0, Dir = 1, End = 0, Speed = 20; };
	TOptional<FCar> Car;
	FString WeedArea, Here;
	double T = 0;
	FS47Cam Last;
	bool bHaveLast = false;
	double Lines = 720;
	// BAT-SOUNDS-20261127: the wait to the next bat heard, its own random numbers
	double BatIn = 8;
	int32 BatHeard = 0;
	FRandomStream BatRng = FRandomStream(0x0ba75);
	void BatSounds(double Dt, const FVector& Cam, bool bCan);

	// the life's own random numbers (core/textures.ts rng, seeded from the clock)
	uint32 Seed = 0;
	double Rand();
	double Rnd(double A, double B) { return A + Rand() * (B - A); }

	void MothsUpdate(FMoths& Mo, double InT, bool bOn, bool bLow, const FVector& Cam);
	void FarUpdate(FFar& F, const FString& Area, bool bOn, double Hour, double Night, const FVector& Cam);
	void CarStep(double Dt, bool bQuiet, bool bCan);
	double CarK() const;
	void WeedStep(double Dt, const FS47Cam& Cam, bool bQuiet, bool bCan, bool bFoot, bool bOut);
	void WeedUpdate(FWeed& W, const FString& Area, double Dt, bool bSeen);
	void WeedPlace(FWeed& W, const FString& Area);
	void WeedStop(FWeed& W);
	void Beams(double Dt, const FS47Cam& Cam, bool bOn, bool bLow, bool bOut);
	bool Blocked(const FString& Area, double X, double Z) const;
	bool OnHighway(const FString& Area, double X, double Z) const;
	double Ground(const FString& Area, double X, double Z) const;
	bool MotesBuild(FMotes& Mo, int32 N, uint32 InSeed, const FVector& Box, bool bBottom);
};
