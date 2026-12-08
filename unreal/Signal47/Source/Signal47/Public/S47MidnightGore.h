#pragma once
#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "UObject/StrongObjectPtr.h"

class US47Main;
class UWorld;
class USceneComponent;
class UStaticMeshComponent;
class UDecalComponent;
class UNiagaraComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTexture2D;
class FS47CameraMoment;

// S2 GORE (round 3, 8 Dec; Tom: "absurd amounts of blood and gore (Niagara fx and Unreal fx)"). s47.caliche.Gore 1 on, 0 exactly d318;
// s47.caliche.GoreLevel 1 tame, 2 full, 3 absurd (tonight's default). Both are read each time they are used.
//
// What it draws and what follows (FState in S47MidnightStation.cpp calls the hooks marked "S2 GORE"):
//  * a shot at the till, a hit on the hunter, the clerk struck and the transformation (S1 calls Burst) throw blood: code droplets that fly
//    and land where a line trace finds the floor, a wall, the counter, the till or the goods, plus up to 16 instant traces from the wound;
//    NS_S47_BloodBurst on top when Tools/fx/import_gore.py has made it. Red for a local or the clerk, black-green for a copy or the hunter.
//  * every mark is pooled (MaxMarks) and stays the whole night. Marks gather into clusters (ClusterRadius); a cluster is what the mop cleans
//    (MopSeconds within MopReach, the d318 wipe generalised) and what the closing sheet charges (CleanupCentsPerCluster each).
//  * the clerk struck: lens spatter, a red edge, a shake and a snap toward the attacker. Below BleedBelow health the clerk drips a trail
//    every TrailStep metres; the hunter follows the newest drop it can smell (ScentRange) when it has lost the clerk.
//  * a shot local stays on the tile till morning. A local who reaches the door with blood in the shop stops and half turns away
//    (DoorHoldSeconds) and the shop review counts the counter as dirty; a copy walks straight through and leaves prints to the till.
//  * the hunter treads in blood and leaves prints every PrintStep metres for a while: where it went, and where it hid.
class SIGNAL47_API FS47MidnightGore
{
public:
	FS47MidnightGore();
	~FS47MidnightGore();
	FS47MidnightGore(const FS47MidnightGore&)=delete;
	FS47MidnightGore& operator=(const FS47MidnightGore&)=delete;

	// ---------- switches ----------
	static bool On();
	// 0 with the switch off, else 1..3.
	static int32 Level();

	// ---------- the budget (named so Tom can turn it) ----------
	static constexpr int32 MaxMarks=64, MaxClusters=32, MaxLiveBursts=3, MaxFlying=48, MaxLensDrops=10, MaxBodies=6;
	// Niagara particles in one burst, per level (spray + drops + mist + chunks never exceeds this); the Low preset halves it.
	static constexpr int32 MaxParticles[4]={0,80,600,1200};
	static constexpr double ClusterRadius=1.2, TrailClusterRadius=3.0, MopReach=2.15, MopSeconds=3.0;
	static constexpr int32 CleanupCentsPerCluster=150;
	// Integration (D319): only the patches from a customer shot at the till are charged (the clerk's own blood, the hunter's and the
	// turn's are not the clerk's doing), and never more than this a night: a mess must not fail a night's target by itself.
	static constexpr int32 MaxCleanupCents=450;
	static constexpr int32 BleedBelow=50;
	static constexpr double TrailStep=1.5, PrintStep=.7, ScentRange=7.0, ScentFresh=90.0;
	static constexpr int32 PrintsPerSoak=10;
	static constexpr double DoorHoldSeconds=2.6, DoorSight=9.0;
	static constexpr double FlightSeconds=1.4, Gravity=9.8;

	// ---------- pure ----------
	struct FPlan
	{
		int32 Spray=0, Drops=0, Mist=0, Chunks=0; // Niagara counts
		int32 Traces=0, Flying=0;                 // code: instant traces and droplets that fly and land
		double MinCm=0, MaxCm=0;                  // mark size range
		double SpeedMs=0;                         // droplet speed
		double ConeDeg=35;
		bool bLens=false, bBody=false, bSnap=false;
	};
	static FPlan Plan(int32 InLevel,bool bLowTier,double Scale);
	// Fresh to dried over the night: AgeK 0..1. Level 1 is a small brown stain whatever it came from.
	static FLinearColor MarkColor(bool bCopy,double AgeK,int32 InLevel);
	static int32 CleanupCents(int32 Clusters) { return FMath::Min(MaxCleanupCents,FMath::Max(0,Clusters)*CleanupCentsPerCluster); }
	// A drop is due every TrailStep metres walked while health is under BleedBelow.
	static bool Bleeding(int32 Health,int32 InLevel) { return InLevel>0 && Health>0 && Health<BleedBelow; }
	// A cone direction for droplet I of N (deterministic from Seed), unit, about Dir.
	static FVector ConeDir(const FVector& Dir,double ConeDeg,uint32 Seed,int32 I);
	// Where a flying droplet is after T seconds (UE cm, z up).
	static FVector Ballistic(const FVector& From,const FVector& VelocityCm,double T) { return From+VelocityCm*T+FVector(0,0,-.5*Gravity*100.*T*T); }
	static void SelfTest(TFunctionRef<void(bool,const FString&)> Check);

	// ---------- the transformation slice (S1) calls this ----------
	// Location and Direction in UE world space (cm); Scale 1 is a body's worth. Nothing with the switch off or no shift running.
	static void Burst(UWorld* World,const FVector& Location,const FVector& Direction,bool bCopy,double Scale);

	// ---------- the station's hooks ----------
	void Begin(US47Main* InMain,TFunction<void(const FString&)> InSay);
	void End();
	// A shot at the till (Depart ShotLocal/ShotCopy): At is the customer's place (three-space xz), Role their body, From the clerk's eye (three).
	void CustomerShot(bool bCopy,const FVector2D& At,double FloorY,double Yaw,int32 Role,const FVector& From);
	// A hit on a figure (the hunter recoiling, the low one tumbling): black-green from about chest height.
	void FigureHit(const FVector2D& At,double FloorY,double HeightM,const FVector& From);
	// The clerk struck (Strike): Attackers are the figures near enough to have done it (three-space xz); the nearest is used.
	void ClerkStruck(int32 Damage,int32 Health,TConstArrayView<FVector2D> Attackers);
	// Set by the shift just before Arrive (the counter knows; the station does not), latched when the visitor actually arrives.
	void NextVisitor(bool bCopy) { bPendingCopy=bCopy; }
	void VisitorArrives() { bVisitorCopy=bPendingCopy; bDoorDone=false; DoorHold=0.; VisitorSoak=0; VisitorWalked=0.; }
	// D320 (with S5 Restless): a local is stopped in the doorway by the blood right now (the restless clocks stand still).
	bool HoldingAtDoor() const { return DoorHold>0.; }
	// True while a local stands in the doorway at the sight of blood; Yaw is turned half back to the road for the middle of it.
	bool HoldAtDoor(double Dt,const FVector2D& At,bool bEntering,const FVector2D& DoorOutside,const FVector2D& DoorInside,double& Yaw);
	void VisitorStep(const FVector2D& Before,const FVector2D& After,double FloorY);
	void HunterStep(const FVector2D& Before,const FVector2D& After,double FloorY);
	// The newest trail drop within ScentRange of From, younger than ScentFresh. False with no trail (or the switch off). A drop the
	// hunter has reached is spent: the trail is followed to its end once, and again only when the clerk lays new drops.
	bool Scent(const FVector2D& From,FVector2D& Out);
	// The shift is paused (a paper, the closing sheet): the red edge and the lens spatter off; the trail and the marks stay.
	void Quiet();
	// Each frame: the trail, the flying droplets, the screen, the mop. Mop is the carried mop (null when not held).
	void Step(double Dt,const FVector& ClerkPos,double FloorY,int32 Health,USceneComponent* Mop);
	// The mop held at a cluster: starts a MopSeconds wipe; true when one started (or is running).
	bool StartMop(const FVector2D& ClerkXZ);
	FString MopPrompt(const FVector2D& ClerkXZ) const;
	// PLAY-1208 (s47.caliche.MopWater; Tom 8 Dec: «la vaskebøtta stå der … men må bytte vann innimellom på vaskerommet»): after
	// PatchesPerBucket patches the water is dirty and a patch takes DirtyMopFactor times as long until it is changed at a washroom sink.
	static bool MopWaterOn();
	static constexpr int32 PatchesPerBucket=3;
	static constexpr double DirtyMopFactor=2.;
	static double MopTime(bool bDirty,bool bSwitch) { return bSwitch && bDirty ? MopSeconds*DirtyMopFactor : MopSeconds; } // pure
	bool MopWaterDirty() const { return MopWaterOn() && bDirtyWater; }
	int32 PatchesOnWaterForTest() const { return PatchesOnWater; }
	bool MoppingForTest() const { return MopLeft>0.; }
	void FreshWater();
	static void MopWaterSelfTest(TFunctionRef<void(bool,const FString&)> Check);
	FString WorkHint() const;
	// Clusters within Radius of At are cleaned at once (the d318 checkout wipe finishing clears the blood at the till too).
	void CleanNear(const FVector2D& At,double Radius);
	int32 ClustersLeft() const;
	int32 BodiesLeft() const;
	// bPoolsOnly: only splashes and pools, not trail drops or prints (feet soak in a pool, never in their own prints).
	bool DirtyNear(const FVector2D& At,double Radius,bool bPoolsOnly=false) const;
	// Patches left that were charged (a customer shot at the till).
	int32 ChargedLeft() const;
	int32 CleanupCents() const { return On() ? CleanupCents(ChargedLeft()) : 0; }
	// The closing sheet's line; empty when nothing was spilt or the switch is off.
	FString Report() const;
	// ---------- PLAY-1208 (s47.caliche.CarryBodies, Tom 8 Dec: shot bodies can be carried out) ----------
	// A body left on the tile is rolled up, carried and thrown into the refuse container on the pump side, the way the turned one's
	// skin is (FS47MidnightTurn::UseShell): the same reach, the same hold in front of the camera, the same throw at the container. One
	// still in the shop at closing (lying, rolled up or carried) counts as today. BinAim: the container's throw point (three-space).
	static bool CarryBodiesOn();
	static constexpr double BodyReach=1.7, BodyDot=.55, BinReach=2.4, BinDot=.7;
	FString BodyPrompt(const FVector& BinAim,bool bHandsFree) const;
	bool UseBody(const FVector& BinAim,bool bHandsFree);
	bool CarryingBody() const { return CarriedBody!=INDEX_NONE; }
	int32 BodiesCarriedOut() const { return BodiesOut; }
	// BINPILE (S47MidnightBinPile, s47.caliche.BinPile): told of each body thrown into the refuse container (bCopy); true when the heap
	// took it and said its own line (then the old line is not said). Unset or false: as before.
	TFunction<bool(bool)> OnBinned;
	// BINPILE: one of these marks (the decal, or the flattened drop without it) laid on any surface and handed to the caller, who destroys
	// it: never a cluster, so never mopped, charged, smelt or seen from the door. SizeCm: across, and along the surface's up (a streak);
	// AgeK 0 fresh .. 1 dried; SpinDeg about the normal. Null with the switch off or no shift.
	USceneComponent* LooseMark(const FVector& PointUE,const FVector& NormalUE,const FVector2D& SizeCm,bool bCopy,double AgeK,uint32 Seed,double SpinDeg);
	// DEATHANIM (S47MidnightDeathAnim, s47.caliche.DeathAnims): the body the last CustomerShot left on the tile (null: none), which the
	// falling figure hides and lies in place of; FellAt moves that body to where the figure's hips came to rest (so whatever reads where
	// the body is finds it there) and lays a pool under them, charged as the shot's own patches are.
	UStaticMeshComponent* LastShotBody() const { return LastShotBodyPtr.Get(); }
	// While it falls it cannot be rolled up (BodyFacing skips it); FellAt clears that. bLanded false: a fall cut short, only cleared.
	void Falling(UStaticMeshComponent* Body) { FallPending=Body; }
	void FellAt(UStaticMeshComponent* Body,const FVector& HipsUE,bool bCopy,bool bLanded=true);
#if !UE_BUILD_SHIPPING
	int32 FellPoolsForTest() const { return FellPools; }
#endif
#if !UE_BUILD_SHIPPING
	int32 MarksForTest() const;
	int32 TrailDropsForTest() const { return TrailDrops; }
	bool CleanOneForTest();
#endif

private:
	struct FMark
	{
		TWeakObjectPtr<UStaticMeshComponent> Blob;
		TWeakObjectPtr<UDecalComponent> Decal;
		TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
		FVector At=FVector::ZeroVector; // UE cm
		int32 Cluster=INDEX_NONE;
		double Born=0;
		bool bCopy=false, bTrail=false;
	};
	struct FCluster
	{
		FVector2D At=FVector2D::ZeroVector; // three-space xz
		int32 Marks=0;
		bool bCopy=false, bTrail=false, bLive=false, bCharged=false;
	};
	struct FFlying
	{
		TWeakObjectPtr<UStaticMeshComponent> Drop;
		FVector From=FVector::ZeroVector, Velocity=FVector::ZeroVector, Last=FVector::ZeroVector;
		double T=0, SizeCm=0;
		bool bCopy=false, bCharged=false;
	};
	struct FLens
	{
		TWeakObjectPtr<UStaticMeshComponent> Drop;
		FVector Rel=FVector::ZeroVector;
		double Life=0, Size=0;
	};
	US47Main* M=nullptr;
	TFunction<void(const FString&)> Say;
	bool bLive=false;
	double Now=0;
	TArray<FMark> Marks;
	TArray<FCluster> Clusters;
	TArray<FFlying> Flying;
	TArray<FLens> Lens;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Bodies;
	TWeakObjectPtr<UStaticMeshComponent> LastShotBodyPtr, FallPending; // DEATHANIM
	int32 FellPools=0; // DEATHANIM
	int32 BodiesLocal=0, BodiesCopy=0;
	// PLAY-1208: each body's state (0 on the tile, 1 rolled up on the floor, 2 carried, 3 in the container), whose, where (three xz, floor)
	TArray<uint8> BodyState;
	TArray<bool> BodyCopy;
	TArray<FVector> BodyAt;
	int32 CarriedBody=INDEX_NONE, BodiesOut=0;
	int32 BodyFacing(bool bHandsFree) const;
	TWeakObjectPtr<UNiagaraComponent> Bursts[MaxLiveBursts];
	int32 NextBurst=0;
	TWeakObjectPtr<UNiagaraComponent> Drip;
	TStrongObjectPtr<UMaterialInterface> DecalMat;
	bool bDecalLooked=false;
	TStrongObjectPtr<UTexture2D> Masks[4];
	TStrongObjectPtr<UMaterialInstanceDynamic> BlobMid[3]; // fresh red, copy, level-1 brown
	TSharedPtr<FS47CameraMoment> Snap;
	double HurtK=0, LowK=0;
	bool bPostSaved=false, bPostTouched=false;
	bool bSavedVignette=false, bSavedTint=false;
	float SavedVignette=0;
	FLinearColor SavedTint=FLinearColor::White;
	// the trail
	FVector2D LastDropAt=FVector2D::ZeroVector;
	bool bHasDrop=false;
	double Walked=0;
	int32 TrailDrops=0;
	TArray<FVector> ScentDrops; // the clerk's drops for the hunter's nose: x, z (three-space) and when
	double ScentSpent=-1.;      // the newest drop the hunter has stood on
	bool bCharging=false;       // marks made now are charged at closing (a customer shot at the till)
	static constexpr int32 MaxScent=64;
	// the hunter's and the visitor's feet
	int32 HunterSoak=0, VisitorSoak=0;
	double HunterWalked=0, VisitorWalked=0;
	int32 HunterPrints=0, VisitorPrints=0;
	bool bPendingCopy=false, bVisitorCopy=false, bDoorDone=false;
	double DoorHold=0;
	int32 DoorHolds=0;
	// the mop
	double MopLeft=0;
	int32 PatchesOnWater=0; bool bDirtyWater=false; // PLAY-1208
	int32 MopCluster=INDEX_NONE;
	int32 Mopped=0;
	int32 Spilt=0; // clusters ever made tonight

	void Splash(const FVector& WoundUE,const FVector& DirUE,bool bCopy,double Scale,bool bWithFx);
	void FireFx(const FVector& WoundUE,const FVector& DirUE,bool bCopy,const FPlan& P,uint32 Seed);
	bool Trace(const FVector& From,const FVector& To,FVector& Point,FVector& Normal) const;
	void AddMark(const FVector& PointUE,const FVector& NormalUE,double SizeCm,bool bCopy,bool bTrail,uint32 Seed);
	int32 ClusterFor(const FVector2D& At,bool bCopy,bool bTrail);
	void RemoveMark(int32 Index);
	void Print(const FVector2D& At,double FloorY,double Yaw,bool bCopy,int32 Side);
	void Lay(const FVector2D& At,double FloorY,double SizeCm,bool bCopy,bool bTrail,uint32 Seed);
	void LeaveBody(const FVector2D& At,double FloorY,double Yaw,int32 Role,bool bCopy);
	void Hurt(double K,const FVector* Toward);
	void StepScreen(double Dt,int32 Health);
	void RestorePost();
	UMaterialInterface* DecalMaterial();
	UTexture2D* Mask(uint32 Seed);
	UMaterialInstanceDynamic* BlobMaterial(bool bCopy);
	UStaticMeshComponent* Blob(const FVector& At,const FRotator& Rot,const FVector& SizeCm,bool bCopy);
	static FS47MidnightGore*& Active();
};

// The name the plan gives the transformation slice: S47MidnightGore::Burst(World, Location, Direction, bCopy, Scale).
namespace S47MidnightGore
{
	inline void Burst(UWorld* World,const FVector& Location,const FVector& Direction,bool bCopy,double Scale)
	{
		FS47MidnightGore::Burst(World,Location,Direction,bCopy,Scale);
	}
}
