#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class AS47Web;
class US47Main;
class UStaticMesh;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UMaterialBillboardComponent;

// UFO-BODIES-20261203 (Tom 3 Dec: «Make some procedural UFOs with lights around them so they get more weight and are not pure light»).
// s47.craft.Bodies 1 (default): a craft that was only lights (sky lights, formations, the big night's head, the dusk orb, the drones over
// the road ...) carries a dark, opaque body made here in code: four original shapes, built once per web as transient static meshes
// (as S47FarmWorld/S47TownWalls build theirs), two detail levels. Near-black satin metal with panel bands by geometry, a darker seam slot,
// rim studs that pulse slowly and an underside glow; within NearM two small shadowless point lights light the hull from its own lamps.
// The act keeps its own lights, timing, path, photo and gaze points: the body only follows the transform it is given. 0: no body
// component is ever created (exactly as before). The star sky and fog are never read or written.
namespace S47CraftBody
{
	enum class EKind : uint8 { Disc, Triangle, Cigar, Cluster, Num };
	SIGNAL47_API bool On();
	SIGNAL47_API EKind Pick(uint32 Seed);
	SIGNAL47_API const TCHAR* Name(EKind Kind);
	// The built mesh's longest horizontal extent is 1 m (100 uu); the component is scaled by the act's size in metres.
	SIGNAL47_API UStaticMesh* Mesh(AS47Web* W, EKind Kind, bool bLow);
	// Body components alive (all acts): for tests and readbacks.
	SIGNAL47_API int32 LiveBodies();
	// Where the body's centre goes so that every light (xyz UE cm, w its radius in cm) is clear of the hull: under its belly by ClearM,
	// or outside its footprint; never lower than with its belly at the lights' mean height. Rot and SizeM as the body is drawn; the
	// centre's X and Y are kept. From the built geometry (a belly height grid per kind).
	SIGNAL47_API FVector FitCentre(EKind Kind, const FQuat& Rot, double SizeM, const FVector& CentreUE, const TArray<FVector4>& Lights, double ClearM);
	// The exact check (every triangle of the detailed mesh): each light's sphere is below every face over it, by at least MinGapM.
	SIGNAL47_API bool LightsClear(EKind Kind, const FQuat& Rot, double SizeM, const FVector& BodyCentreUE, const TArray<FVector4>& Lights, double MinGapM, FString* Why = nullptr);
	// Body point lights allowed in one frame (all acts together): the belly lights, then the sheen lights
	constexpr int32 MaxUnderLightsPerFrame = 4, MaxSheenLightsPerFrame = 2;
	// A test's hold on s47.craft.Bodies (On() reads the hold, whatever set the cvar)
	struct SIGNAL47_API FTestHold { explicit FTestHold(int32 Value); ~FTestHold(); int32 Old; };
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines, AS47Web* W);
	// -S47CraftLineup=<dir>: at night at SARO the four bodies at 40, 150 and 600 m with their lights; lineup_near/mid/far.png, then quit.
	// Only when the flag is given (called from AS47HUD; does nothing without it).
	SIGNAL47_API void StartLineup(US47Main* M);
}

// One body for one act. Created lazily on the first Show while s47.craft.Bodies is 1; Hide/Drop as the act's own lights.
class SIGNAL47_API FS47CraftBody
{
public:
	struct FFrame
	{
		FVector CentreUE = FVector::ZeroVector;   // where the act's lights are (their centre); the body sits on them
		FVector ForwardUE = FVector::ForwardVector; // heading (only its horizontal part is used)
		double SizeM = 12;      // longest extent, clamped 6..40
		double Opacity = 1;     // the act's fade; the body hides under .02 (an opaque body cannot fade)
		double Glow = 1;        // lamp/underside emissive 0..1
		double Seconds = 0;     // pulses
		double LiftK = .3;      // body centre above the lights, in body heights (lights sit at its belly/rim)
		double LiftM = 0;       // and this many metres more (over glow balls of their own size)
		double BankDeg = 0;     // small roll for drift
		FLinearColor Lamp = FLinearColor(1.f, .55f, .22f); // warm amber (1986: incandescent, not neon)
		bool bNearLights = true; // the act allows the two small point lights when near
		// The act's lights (xyz UE cm, w radius cm). Given, the body is lifted from them (S47CraftBody::FitCentre: CentreUE's X and Y,
		// every light ClearM under the belly or outside the footprint) and LiftK/LiftM are not used.
		TArray<FVector4> Lights;
		double ClearM = .45;
	};
	FS47CraftBody() = default;
	~FS47CraftBody();
	FS47CraftBody(const FS47CraftBody&) = delete;
	FS47CraftBody& operator=(const FS47CraftBody&) = delete;
	// Seed picks the body once (by the act's seed); a new seed later re-picks.
	void Show(AS47Web* W, uint32 Seed, const FFrame& Frame);
	void Hide();
	void Drop();
	bool Shown() const { return bShown; }
	S47CraftBody::EKind Kind() const { return Picked; }
	UStaticMeshComponent* Component() const;
	int32 LightsOn() const { return NearLightsOn; }
	static constexpr double NearM = 300;    // point lights only nearer than this
	static constexpr double LowLodInM = 480, LowLodOutM = 420; // low detail beyond 480 m, detailed again within 420 m
	static constexpr double ShowAt = .5, HideBelow = .45;     // the hull comes with the lights at half strength (no black pop from nothing)

private:
	TWeakObjectPtr<AS47Web> Web;
	TWeakObjectPtr<UStaticMeshComponent> Body;
	TWeakObjectPtr<UMaterialInstanceDynamic> Mids[5];
	// UFO-BODIES2: a soft glow on each of its lamps (one billboard a lamp, at the mesh's lamp sockets; one material for the amber, one for the white)
	TArray<TWeakObjectPtr<UMaterialBillboardComponent>> Halos;
	TArray<float> HaloSize;
	TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> HaloMids; // UFO-BODIES3: one a lamp (each its own strength, pulse and lapses)
	TWeakObjectPtr<UPointLightComponent> Under, Side;
	TStrongObjectPtr<UStaticMesh> HiMesh, LoMesh; // both detail levels held while the body lives
	S47CraftBody::EKind Picked = S47CraftBody::EKind::Disc;
	uint32 Seeded = 0;
	bool bSeeded = false, bShown = false, bLowMesh = false, bHullOn = false;
	int32 NearLightsOn = 0;
	bool Build(AS47Web* W);
};
