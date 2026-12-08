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
	// bNightShift: only S47MidnightStation says so; the base game and Dead Air County build the rooms exactly as d319 (BACKROOMS-3A)
	void Start(US47Main* Owner,bool bNightShift=false);
	void Stop();
	static constexpr int32 DoorCount=7;
	static FString DoorAction(int32 Index,bool Open);
	void Power(bool On);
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
	FString DoorPrompt() const;
	bool UseDoor(const TOptional<FVector2D>& Partner);
	int32 FacingDoor(const FVector& Eye,const FVector& Forward) const;
	bool SetDoor(int32 Index,bool Open,const FVector2D& Clerk,const TOptional<FVector2D>& Partner);
	static bool InWorkArea(const FVector2D& At);
	int32 DoorBits() const { return OpenDoors; }
	void MirrorDoors(int32 Bits);
	static double LowerShelfOffset();
	static bool Anchor(FName Key,FVector& Stand,FVector& Aim);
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

private:
	void DoorState(int32 Index,bool Open);
	int32 FacingDoor() const;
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
	void Sign(const TCHAR* Words,FVector At,double Yaw,float Cm);
	UStaticMeshComponent* Box(FVector Centre,FVector Size,const TCHAR* Material,bool Solid=false);
	template<class T> T* Part();

	TWeakObjectPtr<US47Main> M;
	TWeakObjectPtr<UStaticMeshComponent> Station;
	TStrongObjectPtr<class UStaticMesh> OriginalStation;
	TArray<TStrongObjectPtr<UMaterialInterface>> OriginalMaterials;
	TArray<FS47Rect> ReplacedWalls;
	TArray<TWeakObjectPtr<USceneComponent>> Parts;
	FCircuit Circuits[RoomCount];
	TWeakObjectPtr<UPointLightComponent> ReceivingLamp;
	bool HasPower=true;
	TWeakObjectPtr<UStaticMeshComponent> Leaves[DoorCount], Grips[DoorCount];
	// MODEL-LIFT wave 2 (s47.look.GasModels.Doors): each door's modelled leaf (turned by DoorState with the cube) and the cubes it stands in
	// for besides the leaf and grip (the two Galv jambs, and the brown liners at doors 3, 4 and 6)
	TWeakObjectPtr<UStaticMeshComponent> LiftLeaves[DoorCount];
	TArray<TWeakObjectPtr<UStaticMeshComponent>> DoorCubes[DoorCount];
	TWeakObjectPtr<UStaticMeshComponent> Fixtures[4], Water[4];
	double FlowTime[4]={};
	int32 MirroredWater=0, OpenDoors=0, LatchedDoors=0;
	bool bLatchAllowed=false;
	bool ClerkInside(int32 Index) const;
	// BACKROOMS-3A (S47MidnightDressing, s47.look.GasModels.Backroom): Night Shift's dressing, swapped live with d319's parts
	bool bNight=false;
	S47MidnightDressing::FSwap Dress{S47MidnightDressing::EPart::Backroom};
	int32 SurfaceGroup=INDEX_NONE;
	TMap<FName,bool> TiledMaterials;
	TWeakObjectPtr<UPointLightComponent> ReceivingLampNew;
	UStaticMeshComponent* PlaceItems(const TCHAR* Prefix,int32 Group,int32& Made);
	void NightTube(ERoom Room,const FVector& At,double Reach,UStaticMeshComponent* OldBox,UStaticMeshComponent* OldLens,UPointLightComponent* OldLight);
	void NightSurface(UStaticMeshComponent* C,const FVector& At,const FVector& Size,const TCHAR* Material);
	void Dress3A(UStaticMeshComponent* DoorBox);
};
