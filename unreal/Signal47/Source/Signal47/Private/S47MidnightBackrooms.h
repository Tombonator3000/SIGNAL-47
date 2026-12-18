#pragma once
#include "CoreMinimal.h"
#include "S47Web.h"
#include "S47MidnightDressing.h"

class US47Main;
class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class ULocalLightComponent;
class UMaterialInterface;

class FS47MidnightBackrooms
{
public:
	void SetEasyHands(bool bOn) { bEasyHands=bOn; } // PLAY-1208: Night Shift only (see bEasyHands)
	void Start(US47Main* Owner);
	void Stop();
	static constexpr int32 DoorCount=7;
	static FString DoorAction(int32 Index,bool Open);
	void Power(bool On);
	// BACKROOMS-3A E2: the five battery emergency lights (S47MidnightBackroomsEmergency.cpp), in every mode. Power drives them; the
	// Night Shift's turn flickers them alone through FS47MidnightStoreLook::SetPower. bPowered: cones off, the unit's charge lamp lit.
	void SetEmergency(bool bPowered);
	bool EmergencyMatches(bool bPowered) const;
	int32 EmergencyUnitCount() const;
	FString LightPrompt() const;
	FString LightPrompt(const FVector& Eye,const FVector& Forward) const;
	bool UseLightSwitch();
	bool UseLightSwitch(const FVector& Eye,const FVector& Forward);
	int32 FixtureAtView(const FVector& Eye,const FVector& Forward) const;
	FString FixturePrompt(int32 Index) const;
	bool RunFixture(int32 Index);
	int32 RunningFixtures() const;
	void MirrorFixtures(int32 Mask);
	void StepFixtures(double Dt);
	/** MODELS5 review: a carryable mop (Night Shift's) owns the tool rack's middle clip: the closet's own hung mop hides */
	void SetRackMopTaken(bool bTaken) { bRackMopTaken=bTaken; }
	// EASY-USE (s47.caliche.EasyUse, 8 Dec, Tom: "problems opening and closing doors"). bWide: the forgiving look (EasyUseReach and
	// EasyUseDot, the leaf and the handle where they are now, both jambs); the station asks for it only after everything else. Off (0):
	// bWide finds nothing and a door refuses whenever someone stands in its old opening box, exactly as d319.
	static bool EasyUse();
	static constexpr double EasyUseReach=2.10, EasyUseAlong=.60, EasyUseDot=.90, EasyUseSlackCm=20.;
	// A body (the clerk's 0.27 m and a hand) that stops a door the clerk swings by hand: only one standing where the leaf ends up.
	static constexpr double DoorBodyClearance=.30;
	// The tag on each back door's cubes (leaf, grip, jambs, liners): a prompt trace still stops on them under the model lift (they
	// turn with the modelled leaf), where it passes the other hidden old parts (FS47MidnightStation::FUseTrace).
	static FName DoorPartTag();
	FString DoorPrompt(bool bWide=false) const;
	bool UseDoor(const TOptional<FVector2D>& Partner,bool bWide=false);
	int32 FacingDoor(const FVector& Eye,const FVector& Forward,bool bWide=false) const;
	// bByHand: the clerk's own use (UseDoor); with s47.caliche.EasyUse a door then refuses only for a body where its leaf ends up, and
	// says so. The hunter and the routes (bByHand false) keep the d319 opening box.
	bool SetDoor(int32 Index,bool Open,const FVector2D& Clerk,const TOptional<FVector2D>& Partner,bool bByHand=false);
	// The walk block DoorState gives a leaf (three-space x and z), and whether a body of Radius at At stands in it (pure).
	static FS47Rect LeafRect(int32 Index,bool Open);
	static bool BodyInLeaf(int32 Index,bool Open,const FVector2D& At,double Radius);
	static void EasyUseSelfTest(TFunctionRef<void(bool,const FString&)> Check);
	static bool InWorkArea(const FVector2D& At);
	bool InWorkAreaWorld(const FVector2D& WorldThreeXZ) const;
	int32 DoorBits() const { return OpenDoors; }
	void MirrorDoors(int32 Bits);
	static double LowerShelfOffset();
	static bool Anchor(FName Key,FVector& Stand,FVector& Aim);
	// BACKROOMS-3A tests (Freeform's and Dead Air's scripted checks): dressed, the five emergency lamps there and following the power,
	// every walk point clear of the new walk blocks; one PASS/FAIL line each, prefixed with Mode
	bool DressCheck(const TCHAR* Mode,TArray<FString>& Lines) const;
	// MODELS5 (s47.look.GasModels.Emergency, exit_light.json heads): a lamp head on a unit whose front (Unreal +Y local) is turned by
	// UnitYaw (Unreal degrees), aimed along Dir (Unreal): the yaw from the unit's front (+ toward Unreal +X->+Y) and the pitch down,
	// clamped to the modeller's limits (yaw within 70, pitch 15 up to 55 down); false when it had to clamp. Pure.
	static constexpr double HeadYawLimit=70., HeadPitchUp=15., HeadPitchDown=55.;
	static bool EmergencyHeadAim(double UnitYaw,const FVector& Dir,double& YawRel,double& PitchDown);
	/** The head's world rotation for that aim: its rest +Y turned by the yaw, then tipped down by the pitch */
	static FQuat EmergencyHeadQuat(double UnitYaw,double YawRel,double PitchDown);
	// s47.caliche.HideRooms (8 Dec). The two washrooms (doors 0 and 1) latch from inside; the janitor closet (door 6) only shuts.
	// A latch holds only while the clerk is in that washroom, so the clerk can always leave and a stale latch never locks anyone out.
	static bool Latchable(int32 Index) { return Index==0 || Index==1; }
	// The hiding room that holds P: 0 or 1 for a washroom, 6 for the janitor closet, INDEX_NONE elsewhere.
	static int32 HideRoomAt(const FVector2D& P);
	// Where the hunter stands at a door: Out on the shop, hall, stockroom or yard side, In on the far side (inside a hiding room).
	static void HunterStands(int32 Index,FVector2D& Out,FVector2D& In);
	static FVector2D DoorCentre(int32 Index);
	static FString DoorName(int32 Index);
	bool Latched(int32 Index,const FVector2D& Clerk) const;
	// s47.caliche.HideRooms: whether the straight line A..B crosses a shut back door's leaf (the walk block DoorState gives it).
	// The hunter's sight uses it: with the modelled doors (s47.look.GasModels .Doors) the traceable cube leaf is hidden in game and
	// the shown leaf has no collision, so a visibility trace passes through a shut door (hide routes, d318).
	bool ShutDoorBetween(const FVector2D& A,const FVector2D& B) const;
	// Off (the switch at 0, a shared shift) clears every latch and gives the d316 prompts.
	void SetLatchAllowed(bool bAllowed);
	// The hunter forces a latch: it is gone either way; the door opens unless someone stands in its swing. True if it opened.
	bool BreakLatch(int32 Index,const FVector2D& Clerk);
	bool IsOpen(int32 Index) const { return Index>=0 && Index<DoorCount && (OpenDoors&(1<<Index))!=0; }
	// TAKE-FX (S47MidnightTakeFx.h, s47.caliche.TakeFx): the taking's hold on the back rooms' own light, inert until asked. K under 1: every
	// back-room lamp (hall, stockroom, parts room, closet, both washrooms, receiving) at that share of its own intensity, the tube glass dead
	// under .2; bBattery: the emergency heads on as in a power cut. TakeLights(1,false) gives each lamp back what it had (unless something
	// else changed it since), the glass to ApplyLights and the heads to the mains. Stop gives everything back first.
	void TakeLights(double K,bool bBattery);
	bool TakeLightsHeld() const { return bTakeHeld; }
	// The back-room lamp nearest AtUE (UE cm): its world place; false with none.
	bool TakeTubeNear(const FVector& AtUE,FVector& OutUE) const;
	// Small loose dressing within RadiusCm of AtUE (visible movable meshes no bigger than MaxRadiusCm, between the floor and two metres
	// over it; never a door, a jamb, a fixture, a lamp, a switch, an emergency unit or a shelf the closet swaps), nearest first.
	void TakeLoose(const FVector& AtUE,double RadiusCm,double MaxRadiusCm,int32 Max,TArray<TWeakObjectPtr<UStaticMeshComponent>>& Out) const;

private:
	void DoorState(int32 Index,bool Open);
	int32 FacingDoor(bool bWide=false) const;
	enum ERoom : uint8 { Shop, Workshop, Hall, Stock, PartsRoom, Janitor, Wash1, Wash2, RoomCount };
	struct FCircuit
	{
		TWeakObjectPtr<UStaticMeshComponent> Switch, Toggle;
		TArray<TWeakObjectPtr<ULocalLightComponent>> Lamps;
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Lenses;
		bool On=true;
	};
	void AddSwitch(ERoom Room,FVector Plate,FVector Facing);
	int32 FacingSwitch(const FVector& Eye,const FVector& Forward) const;
	void AddTube(ERoom Room,FVector At,double Reach,float Lumens);
	void OriginalTubes();
	void DressJanitor();
	void DressParts();
	void ApplyLights();
	void Cubicle(int32 Index);
	void BuildRear();
	void FinishExterior();
	bool OpenOriginalWall();
	void RestoreOriginalWall();
	void ClearGroundCover();
	void RestoreGroundCover();
	struct FIndoorPlant
	{
		TWeakObjectPtr<class UHierarchicalInstancedStaticMeshComponent> Batch;
		int32 Index;
		FTransform Original;
	};
	TArray<FIndoorPlant> IndoorPlants;
	TWeakPtr<class FS47Flora> RoadFlora;
	UPointLightComponent* Light(double X,double Z,double Ceiling,double Radius,float Lumens);
	void Wall(double X0,double X1,double Z0,double Z1,double Bottom,double Top);
	void Floor(double X0,double X1,double Z0,double Z1,double Y0,double Y1,bool AlongX=false);
	void Block(double X0,double X1,double Z0,double Z1,const FString& Id);
	class UTextRenderComponent* Sign(const TCHAR* Words,FVector At,double Yaw,float Cm);
	UStaticMeshComponent* Box(FVector Centre,FVector Size,const TCHAR* Material,bool Solid=false);
	template<class T> T* Part();
	FVector ToWorldUE(const FVector& LocalThree) const;
	FVector FromWorldUE(const FVector& WorldUE) const;
	FVector2D ToWorldXZ(double X,double Z) const;
	FVector2D FromWorldXZ(double WorldX,double WorldZ) const;
	struct FS47Rect ToWorldRect(double X0,double X1,double Z0,double Z1,const FString& Id,bool bEnabled=true) const;

	TWeakObjectPtr<US47Main> M;
	TWeakObjectPtr<USceneComponent> BackRoot;
	FTransform Frame = FTransform::Identity;
	FString WalkArea = TEXT("road");
	TWeakObjectPtr<UStaticMeshComponent> Station;
	TStrongObjectPtr<class UStaticMesh> OriginalStation;
	TArray<TStrongObjectPtr<UMaterialInterface>> OriginalMaterials;
	TArray<FS47Rect> ReplacedWalls;
	TArray<TWeakObjectPtr<USceneComponent>> Parts;
	FCircuit Circuits[RoomCount];
	TWeakObjectPtr<UPointLightComponent> ReceivingLamp;
	bool HasPower=true;
	bool bStaffRoomLook=false; // D320: BuildRear built the staff room (s47.look.StaffRoom): its table lamp is the parts room's third tube
	TWeakObjectPtr<UStaticMeshComponent> Leaves[DoorCount], Grips[DoorCount];
	// MODEL-LIFT wave 2 (s47.look.GasModels.Doors): each door's modelled leaf (turned by DoorState with the cube) and the cubes it stands in
	// for besides the leaf and grip (the two Galv jambs, and the brown liners at doors 3, 4 and 6)
	TWeakObjectPtr<UStaticMeshComponent> LiftLeaves[DoorCount];
	TArray<TWeakObjectPtr<UStaticMeshComponent>> DoorCubes[DoorCount];
	TWeakObjectPtr<UStaticMeshComponent> Fixtures[4], Water[4];
	double FlowTime[4]={};
	int32 MirroredWater=0, OpenDoors=0, LatchedDoors=0;
	bool bLatchAllowed=false;
	// PLAY-1208: the forgiving doors by hand (s47.caliche.EasyUse) are the Night Shift station's only (FS47MidnightStation::Start sets it);
	// the base game's Caliche rear rooms (S47FreeformWorld) and Dead Air's store rooms (S47BroadcastErrand) leave it false.
	bool bEasyHands=false;
	bool ClerkInside(int32 Index) const;
	// BACKROOMS-3A (S47MidnightDressing, s47.look.GasModels.Backroom): the dressing in every mode, swapped live with d319's parts
	S47MidnightDressing::FSwap Dress{S47MidnightDressing::EPart::Backroom};
	int32 SurfaceGroup=INDEX_NONE;
	TMap<FName,bool> TiledMaterials;
	// A1: the swap keeps its surfaces' materials weakly; the one not on the face would be collected (a tiled MID while the switch is 0,
	// the d319 material while it is 1), so the back rooms hold both until Stop
	TArray<TStrongObjectPtr<UMaterialInterface>> SurfaceMaterials;
	TWeakObjectPtr<UPointLightComponent> ReceivingLampNew;
	UStaticMeshComponent* PlaceItems(const TCHAR* Prefix,int32 Group,int32& Made);
	// BACKROOMS-3A: the parts room's items both layouts keep (pshared-), placed as new parts of Group in Dress; DressParts (d319's layout)
	// and the staff room's (claude/staffroom-20261208) both call it; returns the key (the north shelving) or null when nothing was placed
	UStaticMeshComponent* DressPartsShared(int32 Group,int32& Made);
	void DressTube(ERoom Room,const FVector& At,double Reach,UStaticMeshComponent* OldBox,UStaticMeshComponent* OldLens,UPointLightComponent* OldLight);
	void DressSurface(UStaticMeshComponent* C,const FVector& At,const FVector& Size,const TCHAR* Material);
	void Dress3A(UStaticMeshComponent* DoorBox);
	void BuildEmergency();
	void StopEmergency();
	TArray<TWeakObjectPtr<USceneComponent>> EmergencyFixtures, EmergencyParts, EmergencyLights;
	TWeakObjectPtr<class UMaterialInstanceDynamic> EmergencyLens, ChargeLamp;
	S47MidnightDressing::FSwap EmergencySwap{S47MidnightDressing::EPart::Emergency};
	// MODELS5: the modelled units' and EXIT signs' glow slots (exit_light.json: M_ExitFace, M_LampLens, M_Pilot), driven by SetEmergency
	TArray<TWeakObjectPtr<class UMaterialInstanceDynamic>> ExitFaces, LampLenses, Pilots;
	// MODELS5 (s47.look.GasModels.Janitor): the closet's modelled sink, shelf and bottles, tool rack, broom and wet-floor sign against its
	// cubes. The shelf replaces both d319's planks and 3A's shelving (.Backroom): StepJanitor keeps those two hidden while the modelled
	// shelf shows, and as the Dress swap has them otherwise.
	S47MidnightDressing::FSwap JanitorSwap{S47MidnightDressing::EPart::Janitor};
	TArray<TWeakObjectPtr<UStaticMeshComponent>> JanShelf319, JanShelf3A;
	TArray<uint8> JanShelf3ACollision;
	FString JanShelfRect;
	bool bJanShelfNew=false;
	int8 JanApplied=-1;
	TWeakObjectPtr<UStaticMeshComponent> RackMop; // MODELS5 review: the hung mop in every mode
	bool bRackMopTaken=false;
	void StepJanitor();
	// TAKE-FX: the lamps the taking holds (their own intensity, and what it last set), the battery heads and the dead glass
	struct FTakeLamp { TWeakObjectPtr<ULocalLightComponent> Lamp; float Was=0.f, Set=0.f; };
	TArray<FTakeLamp> TakeLamps;
	bool bTakeHeld=false, bTakeBattery=false, bTakeDead=false;
	UStaticMeshComponent* JanitorModel(const TCHAR* Mesh,const FVector& Three,double Yaw);
};
