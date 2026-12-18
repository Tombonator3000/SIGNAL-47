#pragma once

#include "S47CalicheLift.h"
#include "S47CountyMap.h"
#include "S47OneStation.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Engine/World.h"
#include "StaticMeshResources.h"
#include "S47FxPass.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47MidnightShift.h"
#include "S47MidnightStaffRoom.h" // SIGNS: the neon clock keeps the staff room clock's time
#include "S47MidnightStation.h" // MODELS5 review: VisibleSurface for the ice box's handle
#include "S47Props.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include <limits>

DECLARE_LOG_CATEGORY_EXTERN(LogS47CalicheLift, Log, All);

namespace S47CalicheLiftLocal
{
	using S47CalicheLift::EObject;
	inline constexpr int32 NumObjects = int32(EObject::Count);
	inline const TCHAR* const MasterName = TEXT("s47.look.GasModels");
	inline const TCHAR* const StationId = TEXT("gasStation");
	inline const TCHAR* const TubesId = TEXT("gasInsideTubes");
	inline const TCHAR* const CanopyTubesId = TEXT("gasCanopyTubes");
	inline const TCHAR* const FrontDoorId = TEXT("gasDoor");
	inline const TCHAR* const OldSignId = TEXT("gasSignFaces");
	inline const TCHAR* const LiftRoot = TEXT("/Game/CalicheService/Lift");
	inline const TCHAR* const StationRoot = TEXT("/Game/CalicheService");

	inline const FVector2D ArmPin[4] = { { .19, 1.725 }, { -.19, 1.725 }, { -.19, -1.725 }, { .19, -1.725 } };
	inline const double ArmHomeYaw[4] = { 20.0, 160.0, -160.0, -20.0 };
	inline constexpr double LiftOriginX = 7977.4, LiftOriginZ = 2083.0, BayFloor = 6.158, PadTop = .140, PadReach0 = .95, PadReach1 = 1.50, ArmExtMax = .55, RaiseMax = 1.80;
	inline constexpr float IceFull = 105.f, IceSpeed = 170.f;
	inline constexpr double SashHandWidth = .12, SashTravel = .44, SashSpeed = .25;
	extern const FVector IceAxis;

	struct FRow { const TCHAR* Name; const TCHAR* Config; const TCHAR* Folder; bool bBaked; bool bWave2 = false; bool bNew = false; bool bOptionalOld = false; };
	const FRow& RowOf(EObject O);

	TAutoConsoleVariable<float>& SwitchOf(EObject O);
	IConsoleVariable* Master();
	double Unit(float V);
	FString ConfigPath(EObject O);
	TSharedPtr<FJsonObject> ReadJson(EObject O, FString& Error);
	const TSharedPtr<FJsonObject>& Config(EObject O, FString* Error = nullptr);
	bool Nums(const TSharedPtr<FJsonObject>& J, const TCHAR* Key, int32 N, double* Out);
	bool Vec(const TSharedPtr<FJsonObject>& J, const TCHAR* Key, FVector& Out);
	double Num(const TSharedPtr<FJsonObject>& J, const TCHAR* Key, double Default);
	FString Str(const TSharedPtr<FJsonObject>& J, const TCHAR* Key);
	TSharedPtr<FJsonObject> Obj(const TSharedPtr<FJsonObject>& J, const TCHAR* Key);
	TArray<TSharedPtr<FJsonObject>> Objs(const TSharedPtr<FJsonObject>& J, const TCHAR* Key);

	struct FPlace
	{
		FString Mesh, Id, Glass; // Glass: the lamp's glow slot (M_InTube, M_InTubeDead, M_InTubeFlicker), empty for any other part
		FTransform World = FTransform::Identity;
		FVector Three = FVector::ZeroVector; // the pivot in three metres (for the log and the self-test)
		bool bCollide = false, bTint = false;
		FLinearColor Tint = FLinearColor::White;
		// wave 2: what the part is beyond a placed mesh
		// MODELS5: the car lift's moving parts (carriage and ram follow the raise, arm and its extension swing to the car's points: Index
		// the arm 0..3 AE, AW, BW, BE), the soda machine's lit panel, the bucket's water, the ice box's doors (Index 0 left, 1 right)
		enum class ERole : uint8 { Mesh, NeedOnly, FrontLeaf, CanopyLamp, Hose, AwningStrip, LiftCarriage, LiftRam, LiftArm, LiftArmExt, SodaPanel, MopWater, IceDoor,
			// BayKit: an EastWing model placed by its bounds against a wall (Index: 0 free floor, 1 west wall, 2 north, 3 east, 4 on a pegboard's
			// front), and a modelled piece that hangs on a pegboard's face (moved onto the face as measured)
			EastWing, PegHung,
			// MODELS5 review, ShopKit: the extinguisher, its bracket and the FIRE sign, moved off the north wall to the east wall (FitFireKit)
			FireKit,
			// SIGNS-20261208: a neon or lit sign (its tube colours and lit plastic driven per slot; Index the sign), the neon clock's hands
			// (Index 0 hour, 1 minute), a piece that rides the front door's leaf (the stickers, the guard), the pay sash, the pole sign, a
			// gooseneck lamp, a price tile and a letter tile on the pole sign (Index the place in station_signs.json's digits or letters)
			NeonSign, NeonHand, DoorRider, PaySash, PoleSign, GooseLamp, DigitTile, LetterTile };
		ERole Role = ERole::Mesh;
		bool bRegular = false;  // Pumps: the REGULAR pump's (not placed on a _NoRegularPump station)
		int32 HoseSide = 0;     // Pumps: the REGULAR pump's stowed hose or nozzle on this side (+1 east, -1 west)
		int32 Index = 0;        // MODELS5: the car lift's arm (0 AE, 1 AW, 2 BW, 3 BE), the ice box's door (0 L, 1 R), BayKit's wall
		bool bBlock = false;    // MODELS5 BayKit: a walk block (Block, three X and Z) while the lift shows
		FBox2D Block = FBox2D(ForceInit);
		// MODELS5 review, BayKit's EastWing models: the spots tried in order at the fit (pivot three metres, yaw, wall as Index); the first
		// whose fitted footprint keeps every route mark clear wins. bFollow: takes the spot number the model before it took (the hose reel
		// over its compressor)
		struct FSpot { FVector Three; double Yaw = 0; int32 Wall = 0; };
		TArray<FSpot> Spots;
		bool bFollow = false;
		TArray<TPair<FName, FString>> Materials; // slot -> material asset path (the DIESEL dispenser)
		bool bWindow = false;   // SIGNS: a neon sign in the front window (hangs only while StoreFront shows)
		bool bSeat = false;     // SIGNS: set on the ground found under it at the build (the tyre A-frame)
	};
	FTransform Placed(const FVector& Three, double YawUE, const FVector& Scale = FVector::OneVector);
	bool ReadPlaces(EObject O, TArray<FPlace>& Out, FString& Error);

	UStaticMesh* LoadMesh(const FString& Path);
	FString MeshPath(EObject O, const FString& MeshName);
	FString OldPartPath(EObject O);

	struct FSwap { TWeakObjectPtr<USceneComponent> C; bool bLift = false; double RestY = 0.0; FTransform Put; };
	struct FPose { TWeakObjectPtr<USceneComponent> C; FTransform Old, New, LastPut; double RestY = 0.0; };
	struct FCode
	{
		TArray<FSwap> Swaps;
		TArray<FPose> Poses;
		int8 Applied = -1; // -1: never applied, else whether the lift was shown
		int8 AppliedCounter = 0; // Checkout: whether its parts were lowered onto the modelled counter
	};

	// ---- the baked objects: placed here ----
	struct FPart
	{
		TWeakObjectPtr<UStaticMeshComponent> C;
		FString Glass;
		bool bCollide = false;
		FPlace::ERole Role = FPlace::ERole::Mesh;
		bool bRegular = false;
		int32 HoseSide = 0;
		// Canopy: the deck's sign boxes (M_CalicheLift_CanopySignLit) as an instance whose EmissiveFactor follows gasCanopyTubes' level
		TWeakObjectPtr<UMaterialInstanceDynamic> Sign;
		FLinearColor SignBase = FLinearColor::Black;
		float SignApplied = -1.f;
		// MODELS5: the place as read (the car lift's moving parts and the ice box's doors are posed from it), the arm or door index
		FTransform World = FTransform::Identity;
		FVector Three = FVector::ZeroVector;
		int32 Index = 0;
		bool bBlock = false; // BayKit: a walk block while shown (Block, three X and Z; an EastWing model's from its fitted bounds)
		FBox2D Block = FBox2D(ForceInit);
		TArray<FPlace::FSpot> Spots; // BayKit's EastWing: the spots tried (FPlace::Spots)
		bool bFollow = false;
		int32 Spot = INDEX_NONE;     // the spot it took (INDEX_NONE: none clear, the model not drawn)
		FVector Handle = FVector::ZeroVector; // IceDoor: the handle in the door's own frame (ice_box.json marks), read once at the build
		bool bWindow = false; // SIGNS: a neon sign in the front window (hidden while StoreFront does not show)
		bool bBlank = false;  // SIGNS: a letter place with no tile now (hidden while the board shows)
		bool bSeat = false;   // SIGNS: set on the ground found under it at the build
	};
	// an old part (SM_CalicheOld_<Name>; Pumps has a second, SM_CalicheOld_PumpRegular, on a station that has the REGULAR pump)
	struct FOld
	{
		TWeakObjectPtr<UStaticMeshComponent> C;
		TArray<int32> ToStation; // the old part's slot -> the station's slot of the same name (INDEX_NONE: kept as imported)
		FString Name;
	};
	struct FBaked
	{
		bool bRead = false, bReadOk = false, bBuilt = false;
		FString ReadError, Said;
		TArray<FPlace> Places;
		TArray<FPart> Parts;
		TArray<FOld> Olds;
		int8 Shown = -1; // -1: nothing applied yet, 0: the old part, 1: the lift
		int8 Vis = -1;   // the station's own visibility (the web's areas) last given to the parts and old parts
		bool bLiftOk = false;
		bool bOldMissing = false;
		int8 GlowShared = -1; // Canopy: whether the lenses took gasCanopyTubes' glow last frame (-1: not yet; said when it changes)
		// MODELS5: the walk blocks the lift adds while it shows (IceBox, BayKit), in the web's road area
		TArray<FS47Rect> Rects;
		bool bRectsOn = false;
		// SIGNS-20261208: the lit slots as instances the code drives (Group: a neon sign's colour, the pole sign's faces, its bulbs, the
		// goosenecks), the lights beside them (no shadows), the tiles' day (the key their meshes were set for), the clock's hours shown
		struct FGlow { TWeakObjectPtr<UMaterialInstanceDynamic> Mid; FLinearColor Base = FLinearColor::Black; int32 Group = 0; float Applied = -1.f; };
		struct FLamp { TWeakObjectPtr<ULocalLightComponent> Light; float Lumens = 0.f; int32 Group = 0; float Applied = -1.f; };
		TArray<FGlow> Glows;
		TArray<FLamp> Lamps;
		TArray<bool> SignWindow; // NeonSigns: each sign (by its Index) a window sign
		int64 TilesKey = -1;
		double ClockShown = -1.0, SashApplied = -1.0;
		// SIGNS review (OptionalOld): the stripped mesh traced where this object's old faces stood (1 hit, 0 clear, -1 not yet)
		int8 StripTrace = -1;
	};

	struct FState
	{
		FCode Code[NumObjects];
		FBaked Baked[NumObjects];
		TWeakObjectPtr<UStaticMeshComponent> For;
		TWeakObjectPtr<UStaticMesh> ForMesh;
		float CoolerGlow = 1.f, CoolerGlowApplied = -1.f;
		TMap<TWeakObjectPtr<UMaterialInstanceDynamic>, FLinearColor> CoolerBase; // each lift/old M_CoolerLit instance's imported EmissiveFactor
		FString CodeSaid[NumObjects];
		int32 PumpFilling = 0;   // SetPumpFilling: the REGULAR pump's side whose stowed hose and nozzle hide
		bool bNoRegular = false; // the station is a _NoRegularPump one (Freeform's own REGULAR pump stands there)
		bool bGoodsCovered = false; // SetGoodsCovered: the night's drawer stands for every stripped shelf
		// MODELS5
		S47CalicheLift::FCarLiftPlan CarPlan, CarApplied{ -1.0, -2 };
		TWeakObjectPtr<UStaticMeshComponent> Car;
		S47CalicheLift::FCarFit CarFit;
		float MopDirt = 0.f, MopDirtApplied = -1.f;
		float IceOpen[2] = { 0.f, 0.f }, IceWant[2] = { 0.f, 0.f }, IceApplied[2] = { -1.f, -1.f };
		float PanelApplied = -1.f;
		TWeakObjectPtr<AS47Web> IceWeb; // (the web the lift's walk blocks go into: the ice box's, the bay kit's)
		// MODELS5 review
		TWeakObjectPtr<US47Main> Main;  // (VisibleSurface for the ice box's handle)
		int32 HostNight = 0;            // a co-op guest's: the host's night from the floor snapshot (0: none)
		int32 ModeKey = -1;             // the mode the doors were last stepped in (a change shuts the ice box)
		bool bCarMissingSaid = false;   // the plan's car not imported: said once, not posed again each frame
		// SIGNS-20261208: the day or night the pole sign's prices and board are for (Step), the pay sash (a knock's time and its raise),
		// the tired neon tubes (chosen per day) and their stutter (changed only at its own times)
		int32 SignDay = 1;
		bool bSignShift = false;
		double SashUntil = -1.0, SashRaise = 0.0;
		int32 FlickerDay = INT32_MIN;
		TArray<int32> FlickerGroups;
		double FlickerNext = -1.0, FlickerEnd = -1.0, FlickerToggle = -1.0;
		bool bFlickerDim = false;
		FRandomStream FlickerRand;
	};
	FState& State();
	void Say(EObject O, FString& Said, const FString& Reason);
	bool HasLift(const FCode& C);
	FTransform PoseNow(const FPose& P, bool bOn, bool bOnLiftCounter);
	void ApplyCode(EObject O, bool bForce);
	UStaticMeshComponent* NewComponent(AActor* Owner, const TCHAR* Label, UStaticMesh* Mesh, const FTransform& World);
	void ClearBaked(EObject O, FBaked& B);
	TArray<FString> OldNames(EObject O);
	void MakeOld(EObject O, FBaked& B, UStaticMeshComponent* Station);
	void BuildBaked(EObject O, FBaked& B, UStaticMeshComponent* Station);
	void ShowBaked(EObject O, FBaked& B, const UStaticMeshComponent* Station, bool bLift);

	struct FArmPose { double YawUE = 0.0, Ext = 0.0; bool bReach = true; };
	FArmPose ArmTo(int32 Arm, const FVector2D& Target);
	FVector2D CarPoint(int32 Arm, double Along, double Across);
	int8 TraceOldFaces(EObject O, UStaticMeshComponent* Station);
	FString BayKitClash(const FBox2D& Box, const TArray<TPair<FString, FBox2D>>& Others);
	FBox2D FootOf(const UStaticMeshComponent* C);
	FString PartName(const FPart& P);
	bool IsIcePart(const UPrimitiveComponent* C);
	FVector IceHandleLocal(const FPart& P);
	void SyncBaked(EObject O, FBaked& B, UStaticMeshComponent* Station);
	void StepCoolerGlow();
	FString TileSuffix(TCHAR Ch, bool bDigit);
}
namespace SCL = S47CalicheLiftLocal;
