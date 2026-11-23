#include "S47Fab1123B.h"
// FAB-1123B: Tom's Fab/Megascans of 23 November 2026, list B (S47Fab1123B.h has what and where).
#include "S47PropCatalogue.h"
#include "S47Props.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Fab1123B, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47Fab1123BLocal
{
	// Tom's Tripo pump stays the pump (USE_PLAN: the FAB pump behind a switch that is off until Tom has seen the pictures side by side).
	constexpr int32 PumpDefault = 0;
	TAutoConsoleVariable<int32> CvLook(TEXT("s47.look.Fab1123B"), 1,
		TEXT("FAB 23 Nov B (Tom's Megascans, list B, M6): 1 the office kit and the dressing stand where Config/Props/fab1123b_*.json place them (the sheriff's dispatch, lobby, corridor, stoop, sidewalk and back yard; the Feed & Seed's office, packing table, bay, store, veranda, street and back wall; the substation's yard; behind the gas station; SARO's corridor), each where /Game/Licensed/Fab20261123 has it, with its walk box; 0 all hidden and out of the walk, as before. At once, either way. -S47Fab1123Off: as if nothing were imported."),
		ECVF_Default);
	TAutoConsoleVariable<int32> CvPump(TEXT("s47.look.Fab1123Pump"), PumpDefault,
		TEXT("FAB 23 Nov B: 1 the weathered FAB pump stands on the gas station's REGULAR pump island in place of Tom's Tripo pump (its foot, its side, its height; the meters, the use and the sale as they are); 0 (the default, Tom's choice) Tom's Tripo pump. At once."),
		ECVF_Default);

	const TCHAR* const PumpMeshPath = TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_GasPump.SM_Fab1123_GasPump");
	// List B's roles (Tools/fab20261123/prepare.py USE_B, import_assets.py B_ROLES): SM_Fab1123_<Role> and, but for the pump, the
	// catalogue row fab1123b<Role>.
	const TCHAR* const Roles[] = { TEXT("Desk"), TEXT("FilingCabinet"), TEXT("Chair"), TEXT("DrawerUnit"), TEXT("MapRoll"), TEXT("Pinboard"),
		TEXT("Shelf"), TEXT("Calendar"), TEXT("FilePapers"), TEXT("Fan"), TEXT("Lamp"), TEXT("Radiator"), TEXT("ElectricalBox"),
		TEXT("ElectricalCabinet"), TEXT("PowerCable"), TEXT("RadioCable"), TEXT("FireAlarmBox"), TEXT("HandTools"), TEXT("MetalTable"),
		TEXT("Toolbox"), TEXT("CementBags"), TEXT("TrashCan"), TEXT("Mailbox"), TEXT("Newspaper"), TEXT("CrushedCan"), TEXT("Tarp"),
		TEXT("WireSpool"), TEXT("RustyWheel"), TEXT("GasPump") };
	constexpr int32 RoleCount = UE_ARRAY_COUNT(Roles);
	// Waiting for Tom (USE_PLAN, RECORDS-ROOM-LIFT): the records room's cabinet and drawer unit stand nowhere until he has tried the
	// hide behind the card index, so the measures there hold.
	const TCHAR* const Waiting[] = { TEXT("fab1123bFilingCabinet"), TEXT("fab1123bDrawerUnit") };

	// The placements (Config/Props/fab1123b_*.json, by their ids), and the walk their box is in where the file says "collide".
	struct FPlace { const TCHAR* Id; const TCHAR* Role; const TCHAR* Walk; };
	const FPlace Places[] = {
		{ TEXT("fab1123bDispatchChair"), TEXT("Chair"), TEXT("road") },
		{ TEXT("fab1123bDispatchFan"), TEXT("Fan"), nullptr },
		{ TEXT("fab1123bDispatchCable"), TEXT("RadioCable"), nullptr },
		{ TEXT("fab1123bCorridorRadiator"), TEXT("Radiator"), nullptr },
		{ TEXT("fab1123bClerkLamp"), TEXT("Lamp"), nullptr },
		{ TEXT("fab1123bClerkPapers"), TEXT("FilePapers"), nullptr },
		{ TEXT("fab1123bLobbyMapRoll"), TEXT("MapRoll"), nullptr },
		{ TEXT("fab1123bLobbyCalendar"), TEXT("Calendar"), nullptr },
		{ TEXT("fab1123bSheriffPinboard"), TEXT("Pinboard"), nullptr },
		{ TEXT("fab1123bStoopTrashCan"), TEXT("TrashCan"), TEXT("road") },
		{ TEXT("fab1123bYardTarp"), TEXT("Tarp"), nullptr },
		{ TEXT("fab1123bStreetCallBox"), TEXT("FireAlarmBox"), TEXT("road") },
		{ TEXT("fab1123bFeedOfficeRadiator"), TEXT("Radiator"), nullptr },
		{ TEXT("fab1123bFeedOfficeChair"), TEXT("Chair"), TEXT("road") },
		{ TEXT("fab1123bStoreCement"), TEXT("CementBags"), TEXT("road") },
		{ TEXT("fab1123bPackToolbox"), TEXT("Toolbox"), nullptr },
		{ TEXT("fab1123bPackHandTools"), TEXT("HandTools"), nullptr },
		{ TEXT("fab1123bPackWireSpool"), TEXT("WireSpool"), nullptr },
		{ TEXT("fab1123bBayPowerCable"), TEXT("PowerCable"), nullptr },
		{ TEXT("fab1123bVerandaNewspaper"), TEXT("Newspaper"), nullptr },
		{ TEXT("fab1123bVerandaCan"), TEXT("CrushedCan"), nullptr },
		{ TEXT("fab1123bStreetMailbox"), TEXT("Mailbox"), TEXT("road") },
		{ TEXT("fab1123bFeedBackBox"), TEXT("ElectricalBox"), nullptr },
		{ TEXT("fab1123bGasBackWheel"), TEXT("RustyWheel"), nullptr },
		{ TEXT("fab1123bSubstationCabinet"), TEXT("ElectricalCabinet"), nullptr },
		{ TEXT("fab1123bSaroPinboard"), TEXT("Pinboard"), nullptr },
	};
	constexpr int32 PlaceCount = UE_ARRAY_COUNT(Places);
	static_assert(PlaceCount <= 64, "the found mask is 64 bits");
	constexpr uint64 AllPlaces = PlaceCount >= 64 ? ~uint64(0) : (uint64(1) << PlaceCount) - 1;

	bool bDevBefore = false, bDevPump = false;
	bool OffFlag() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("S47Fab1123Off")); return b; }

	// The ids as strings, and the walk boxes S47Props makes for them ("prop:<id>", AS47Props::AddCollider): made once.
	const TArray<FString>& IdStrings()
	{
		static const TArray<FString> A = [] { TArray<FString> Out; for (const FPlace& P : Places) Out.Add(P.Id); return Out; }();
		return A;
	}
	const TArray<FString>& BoxIds()
	{
		static const TArray<FString> A = [] { TArray<FString> Out; for (const FPlace& P : Places) Out.Add(FString(TEXT("prop:")) + P.Id); return Out; }();
		return A;
	}

	// A mesh the game can draw: a triangle and a material in every slot.
	bool Whole(const UStaticMesh* M)
	{
		if (!M || M->GetNumLODs() < 1 || M->GetNumTriangles(0) <= 0 || M->GetStaticMaterials().IsEmpty()) return false;
		for (const FStaticMaterial& Slot : M->GetStaticMaterials()) if (!Slot.MaterialInterface || !Slot.MaterialInterface->GetMaterial()) return false;
		return true;
	}
	bool Here(const FString& Path) { return FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)); }
	// Loaded only when its package is here (no load warning without the pack), and only when whole; never with -S47Fab1123Off.
	UStaticMesh* LoadWhole(const FString& Path)
	{
		if (OffFlag() || !Here(Path)) return nullptr;
		UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (M && !Whole(M)) { UE_LOG(LogS47Fab1123B, Warning, TEXT("S47: Fab 23 Nov B: %s is incomplete; what stood there before stays"), *Path); return nullptr; }
		return M;
	}

	struct FHeld { TWeakObjectPtr<UStaticMeshComponent> C; int32 Place = -1; ECollisionEnabled::Type Collision = ECollisionEnabled::NoCollision; };
	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		double Born = 0, NextFind = 0, NextPump = 0;
		int32 Applied = -1;                     // On() as last applied to what is held
		uint64 Found = 0;                       // which of Places are held in this world (bit I)
		TArray<FHeld> Held;
		// the pump: Tom's Tripo pump (FS47FreeformWorld's "FreeformTripoRegularPump") and ours on its foot
		TWeakObjectPtr<UStaticMeshComponent> Tripo, FabPump;
		TWeakObjectPtr<UStaticMesh> PumpMesh;   // asked once each time the pump is wanted (not kept over a time off: FS47 notes in A)
		bool bPumpMeshAsked = false, bTripoHidden = false;
		int32 PumpApplied = -1;
		double PumpScale = 0;
	};
	FState& State() { static FState S; return S; }

	void Show(const FHeld& H, bool bOn)
	{
		UStaticMeshComponent* C = H.C.Get();
		if (!C) return;
		C->SetHiddenInGame(!bOn);
		// (hidden, it must not stop a sight ray either)
		if (H.Collision != ECollisionEnabled::NoCollision) C->SetCollisionEnabled(bOn ? H.Collision : ECollisionEnabled::NoCollision);
	}
	// The walk boxes of the colliding pieces among Which, on or off with them. When the look changes only, never per frame.
	int32 WalkBoxes(AS47Web* W, bool bOn, uint64 Which)
	{
		int32 N = 0;
		for (int32 I = 0; I < PlaceCount; ++I)
		{
			if (!Places[I].Walk || !(Which & (uint64(1) << I))) continue;
			for (FS47Rect& R : W->CollidersMutable(FString(Places[I].Walk)))
				if (R.Id == BoxIds()[I]) { R.bEnabled = bOn; ++N; }
		}
		return N;
	}

	void Pump(AS47Web* W, FState& S, double Now)
	{
		UStaticMeshComponent* Tripo = S.Tripo.Get();
		if (!Tripo && Now >= S.NextPump)
		{
			// FS47FreeformWorld::InstallPumpModel names it so on the web actor (a hash lookup, every 4 s until it is there)
			S.NextPump = Now + 4.;
			static const FName TripoName(TEXT("FreeformTripoRegularPump"));
			Tripo = FindObjectFast<UStaticMeshComponent>(W, TripoName);
			S.Tripo = Tripo;
		}
		if (!Tripo) return;
		const bool bWant = S47Fab1123B::PumpOn();
		if (bWant && !S.bPumpMeshAsked) { S.bPumpMeshAsked = true; S.PumpMesh = LoadWhole(PumpMeshPath); }
		if (!bWant && S.bPumpMeshAsked) { S.bPumpMeshAsked = false; S.PumpMesh.Reset(); }
		UStaticMesh* Fab = bWant ? S.PumpMesh.Get() : nullptr;
		const int32 Want = Fab ? 1 : 0;
		if (Want != S.PumpApplied)
		{
			S.PumpApplied = Want;
			UStaticMeshComponent* Ours = S.FabPump.Get();
			if (Want)
			{
				if (!Ours)
				{
					Ours = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(TEXT("Fab1123BPump"))));
					Ours->SetMobility(EComponentMobility::Movable);
					// (the Tripo pump's own collision stays for sight and the use: this one is only seen)
					Ours->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					Ours->SetCollisionResponseToAllChannels(ECR_Ignore);
					Ours->SetCastShadow(true);
					if (USceneComponent* Parent = Tripo->GetAttachParent()) Ours->SetupAttachment(Parent);
					Ours->RegisterComponent();
					S.FabPump = Ours;
				}
				Ours->SetStaticMesh(Fab);
				// (the meter plates FS47FreeformWorld puts on the Tripo pump's +X side: the FAB pump's face stays 3 mm behind them)
				static const FName PlateName(TEXT("FreeformRegularMeterEast"));
				const UStaticMeshComponent* Plate = FindObjectFast<UStaticMeshComponent>(W, PlateName);
				double K = 1;
				Ours->SetWorldTransform(S47Fab1123B::PumpFit(Tripo->Bounds.GetBox(), Fab->GetBoundingBox(), Plate ? Plate->Bounds.GetBox().Min.X - .3 : 1e30, K));
				S.PumpScale = K;
				Ours->SetHiddenInGame(false);
				Tripo->SetHiddenInGame(true);
				S.bTripoHidden = true;
			}
			else
			{
				if (Ours) Ours->SetHiddenInGame(true);
				// (only what this hid comes back: nobody else hides the Tripo pump in game, FS47FreeformWorld shows and hides its node)
				if (S.bTripoHidden) { Tripo->SetHiddenInGame(false); S.bTripoHidden = false; }
			}
			UE_LOG(LogS47Fab1123B, Display, TEXT("S47: Fab 23 Nov B: the gas station's pump: %s"), Want ? *FString::Printf(TEXT("the FAB pump on the Tripo pump's foot, scale %.2f"), S.PumpScale)
				: bWant ? TEXT("Tom's Tripo pump (the FAB pump is not in this build)") : TEXT("Tom's Tripo pump"));
		}
		// The Tripo pump's node is shown and hidden with the Freeform's parts (FS47FreeformWorld::Apply): ours follows it.
		if (UStaticMeshComponent* Ours = S.FabPump.Get())
			if (Ours->IsVisible() != Tripo->IsVisible()) Ours->SetVisibility(Tripo->IsVisible());
	}

	// ---- the self test's readers (Config only: in Git, here with or without the pack) ----
	struct FFilePlace { FString File, Id, Row, Walk; FVector At = FVector::ZeroVector; bool bAtY = true, bCollide = false; double Yaw = 0; };
	TArray<FFilePlace> ReadPlaces()
	{
		TArray<FFilePlace> Out;
		const FString Dir = FPaths::ProjectConfigDir() / TEXT("Props");
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *(Dir / TEXT("*.json")), true, false);
		Files.Sort();
		for (const FString& F : Files)
		{
			FString Text;
			TSharedPtr<FJsonObject> J;
			// (a file that does not read is S47Props' and the catalogue's own tests' to say)
			if (!FFileHelper::LoadFileToString(Text, *(Dir / F)) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) continue;
			FString Area, Walk;
			J->TryGetStringField(TEXT("area"), Area);
			if (!J->TryGetStringField(TEXT("walk"), Walk)) Walk = Area;
			const TArray<TSharedPtr<FJsonValue>>* Props = nullptr;
			if (!J->TryGetArrayField(TEXT("props"), Props)) continue;
			for (const TSharedPtr<FJsonValue>& V : *Props)
			{
				const TSharedPtr<FJsonObject> P = V.IsValid() ? V->AsObject() : nullptr;
				FString Model;
				if (!P.IsValid() || !P->TryGetStringField(TEXT("model"), Model) || !Model.StartsWith(TEXT("cat:fab1123b"))) continue;
				FFilePlace X;
				X.File = F; X.Row = Model.Mid(4); X.Walk = Walk;
				P->TryGetStringField(TEXT("id"), X.Id);
				const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
				if (P->TryGetArrayField(TEXT("at"), A) && A->Num() == 3)
				{
					X.bAtY = !(*A)[1]->IsNull();
					X.At = FVector((*A)[0]->AsNumber(), X.bAtY ? (*A)[1]->AsNumber() : 0., (*A)[2]->AsNumber());
				}
				P->TryGetNumberField(TEXT("yaw"), X.Yaw);
				P->TryGetBoolField(TEXT("collide"), X.bCollide);
				Out.Add(X);
			}
		}
		return Out;
	}
	// A TownRemodel contract as the building rule needs it (Config/TownRemodel/<id>.json; frame: three = root + (bx, bz, -by)).
	struct FContract
	{
		FString Id;
		FVector Root = FVector::ZeroVector;
		FBox2D Foot = FBox2D(ForceInit);
		TArray<TPair<FString, FBox2D>> Furniture, Doors;
		TArray<TPair<FString, FVector2D>> Hides, Spots;
		TArray<TArray<FVector2D>> Loops;
	};
	bool Num2(const TSharedPtr<FJsonObject>& O, const TCHAR* Field, FVector2D& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!O.IsValid() || !O->TryGetArrayField(Field, A) || A->Num() < 2) return false;
		Out = FVector2D((*A)[0]->AsNumber(), (*A)[1]->AsNumber());
		return true;
	}
	bool Rect4(const TSharedPtr<FJsonObject>& O, const TCHAR* Field, FBox2D& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!O.IsValid() || !O->TryGetArrayField(Field, A) || A->Num() != 4) return false;
		Out = FBox2D(FVector2D((*A)[0]->AsNumber(), (*A)[2]->AsNumber()), FVector2D((*A)[1]->AsNumber(), (*A)[3]->AsNumber()));
		return true;
	}
	bool ReadContract(const FString& Id, FContract& C)
	{
		FString Text;
		TSharedPtr<FJsonObject> J;
		if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectConfigDir() / TEXT("TownRemodel") / (Id + TEXT(".json"))))
			|| !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) return false;
		C.Id = Id;
		const TSharedPtr<FJsonObject>* Frame = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* R = nullptr;
		if (!J->TryGetObjectField(TEXT("frame"), Frame) || !(*Frame)->TryGetArrayField(TEXT("root_world_three_m"), R) || R->Num() != 3 || !Rect4(J, TEXT("footprint"), C.Foot)) return false;
		C.Root = FVector((*R)[0]->AsNumber(), (*R)[1]->AsNumber(), (*R)[2]->AsNumber());
		const auto Each = [&J](const TCHAR* Field, TFunctionRef<void(const TSharedPtr<FJsonObject>&)> Do)
		{
			const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
			if (J->TryGetArrayField(Field, A)) for (const TSharedPtr<FJsonValue>& V : *A) if (V.IsValid() && V->AsObject().IsValid()) Do(V->AsObject());
		};
		Each(TEXT("furniture"), [&C](const TSharedPtr<FJsonObject>& O) { FBox2D B; if (Rect4(O, TEXT("rect"), B)) C.Furniture.Add({ O->GetStringField(TEXT("id")), B }); });
		// a door's way: its clear width and a margin along the wall, 0.8 m out on either side of it
		Each(TEXT("doors"), [&C](const TSharedPtr<FJsonObject>& O)
		{
			FVector2D At;
			if (!Num2(O, TEXT("at"), At)) return;
			const double Half = O->GetNumberField(TEXT("width")) * .5 + .1;
			const bool bAlongY = O->GetStringField(TEXT("axis")) == TEXT("y");
			C.Doors.Add({ O->GetStringField(TEXT("id")), bAlongY ? FBox2D(At - FVector2D(.8, Half), At + FVector2D(.8, Half)) : FBox2D(At - FVector2D(Half, .8), At + FVector2D(Half, .8)) });
		});
		Each(TEXT("hides"), [&C](const TSharedPtr<FJsonObject>& O) { FVector2D P; if (Num2(O, TEXT("at"), P)) C.Hides.Add({ O->GetStringField(TEXT("id")), P }); });
		Each(TEXT("use_spots"), [&C](const TSharedPtr<FJsonObject>& O) { FVector2D P; if (Num2(O, TEXT("stand"), P)) C.Spots.Add({ TEXT("use ") + O->GetStringField(TEXT("id")), P }); });
		Each(TEXT("npc_spots"), [&C](const TSharedPtr<FJsonObject>& O) { FVector2D P; if (Num2(O, TEXT("at"), P)) C.Spots.Add({ TEXT("npc ") + O->GetStringField(TEXT("id")), P }); });
		Each(TEXT("inner_loops"), [&C](const TSharedPtr<FJsonObject>& O)
		{
			const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
			TArray<FVector2D> Pts;
			if (O->TryGetArrayField(TEXT("waypoints"), A)) for (const TSharedPtr<FJsonValue>& V : *A)
			{
				const TArray<TSharedPtr<FJsonValue>>& Q = V->AsArray();
				if (Q.Num() >= 2) Pts.Add(FVector2D(Q[0]->AsNumber(), Q[1]->AsNumber()));
			}
			if (Pts.Num() >= 2) C.Loops.Add(Pts);
		});
		return true;
	}
	double Gap(const FBox2D& B, const FVector2D& P)
	{
		const double Dx = FMath::Max3(B.Min.X - P.X, 0., P.X - B.Max.X), Dy = FMath::Max3(B.Min.Y - P.Y, 0., P.Y - B.Max.Y);
		return FMath::Sqrt(Dx * Dx + Dy * Dy);
	}
	// A piece's footprint in the building's frame: its pivot and the catalogue's size turned by its yaw (the box round it), 4 cm in
	// on each side (the pivot is not every mesh's middle).
	FBox2D Footprint(const FContract& C, const FFilePlace& P, const FVector& SizeCm)
	{
		const double T = FMath::DegreesToRadians(P.Yaw), Sx = SizeCm.X * .005, Sy = SizeCm.Y * .005;
		const double Hx = FMath::Abs(FMath::Cos(T)) * Sx + FMath::Abs(FMath::Sin(T)) * Sy - .04, Hy = FMath::Abs(FMath::Sin(T)) * Sx + FMath::Abs(FMath::Cos(T)) * Sy - .04;
		const FVector2D B(P.At.X - C.Root.X, C.Root.Z - P.At.Z);
		return FBox2D(B - FVector2D(FMath::Max(Hx, .01), FMath::Max(Hy, .01)), B + FVector2D(FMath::Max(Hx, .01), FMath::Max(Hy, .01)));
	}
}

const TCHAR* S47Fab1123B::PumpPath() { return S47Fab1123BLocal::PumpMeshPath; }

FString S47Fab1123B::MeshPath(const TCHAR* Role)
{
	FString R(Role ? Role : TEXT(""));
	R.RemoveFromStart(TEXT("fab1123b"));
	return FString::Printf(TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_%s.SM_Fab1123_%s"), *R, *R);
}

bool S47Fab1123B::Off() { return S47Fab1123BLocal::OffFlag(); }

bool S47Fab1123B::On()
{
	return !S47Fab1123BLocal::OffFlag() && !S47Fab1123BLocal::bDevBefore && S47Fab1123BLocal::CvLook.GetValueOnGameThread() != 0;
}

bool S47Fab1123B::PumpOn()
{
	return !S47Fab1123BLocal::OffFlag() && (S47Fab1123BLocal::bDevPump || S47Fab1123BLocal::CvPump.GetValueOnGameThread() != 0);
}

void S47Fab1123B::DevBefore(bool bBefore) { S47Fab1123BLocal::bDevBefore = bBefore; }
void S47Fab1123B::DevPump(bool bPump) { S47Fab1123BLocal::bDevPump = bPump; }

void S47Fab1123B::Reconcile(AS47Web* W)
{
	using namespace S47Fab1123BLocal;
	UWorld* World = W ? W->GetWorld() : nullptr;
	// (-S47Fab1123Off is no reason to stop here: S47Props stands every catalogue row whose mesh is here, Off or not, so only this hides
	// them and takes their walk boxes out. On() is false with it, so they go as with s47.look.Fab1123B 0; PumpOn() is false too and
	// LoadWhole gives nothing, so the pump stays Tom's Tripo pump, found all the same for F10's aim.)
	if (!World) return;
	FState& S = State();
	const double Now = FPlatformTime::Seconds();
	if (S.World.Get() != World)
	{
		// (a new world: what the old one held went with it; its pump component too)
		S = FState();
		S.World = World;
		S.Born = Now;
	}
	const bool bOn = On();
	const int32 OnNow = bOn ? 1 : 0;
	if (OnNow != S.Applied)
	{
		S.Applied = OnNow;
		for (const FHeld& H : S.Held) Show(H, bOn);
		const int32 Boxes = WalkBoxes(W, bOn, S.Found);
		UE_LOG(LogS47Fab1123B, Display, TEXT("S47: Fab 23 Nov B: %s (%d pieces held, %d walk boxes %s)"), bOn ? TEXT("on") : OffFlag() ? TEXT("off, -S47Fab1123Off: as if never imported") : TEXT("off, as before"), S.Held.Num(), Boxes, bOn ? TEXT("in") : TEXT("out"));
	}
	// The pieces: S47Props stands them as the world begins; asked of its list every 4 s in a world's first ten minutes until all are
	// held, then never again (none in a build without the pack).
	if (S.Found != AllPlaces && Now >= S.NextFind && Now - S.Born <= 600.)
	{
		S.NextFind = Now + 4.;
		uint64 Got = 0;
		for (int32 I = 0; I < PlaceCount; ++I)
		{
			const uint64 Bit = uint64(1) << I;
			if (S.Found & Bit) continue;
			UStaticMeshComponent* C = AS47Props::PlacedMesh(IdStrings()[I]);
			if (!C || C->GetWorld() != World) continue;
			FHeld H;
			H.C = C; H.Place = I; H.Collision = C->GetCollisionEnabled();
			Show(H, bOn);
			S.Held.Add(H);
			S.Found |= Bit; Got |= Bit;
		}
		if (Got && !bOn) WalkBoxes(W, false, Got);
	}
	Pump(W, S, Now);
}

bool S47Fab1123B::PumpPoint(FVector& OutThree)
{
	const UStaticMeshComponent* Tripo = S47Fab1123BLocal::State().Tripo.Get();
	if (!Tripo) return false;
	const FBox B = Tripo->Bounds.GetBox();
	OutThree = S47Three::ToThree(FVector(B.GetCenter().X, B.GetCenter().Y, B.Max.Z));
	return true;
}

FTransform S47Fab1123B::PumpFit(const FBox& Tripo, const FBox& FabLocal, double MaxFrontX, double& OutScale)
{
	// (yaw -90: the FAB pump's front, +Y with its window, looks along Unreal's +X, where the Tripo pump's two meters face; its local +Y
	// goes to world +X, so its front face stands (Max.Y - the pivot's Y) times the scale out from the foot)
	const FRotator Turn(0., -90., 0.);
	const FVector Foot((Tripo.Min.X + Tripo.Max.X) * .5, (Tripo.Min.Y + Tripo.Max.Y) * .5, Tripo.Min.Z);
	const FVector Pivot((FabLocal.Min.X + FabLocal.Max.X) * .5, (FabLocal.Min.Y + FabLocal.Max.Y) * .5, FabLocal.Min.Z);
	const double TripoH = Tripo.Max.Z - Tripo.Min.Z, FabH = FabLocal.Max.Z - FabLocal.Min.Z, Depth = FabLocal.Max.Y - Pivot.Y;
	double K = FabH > 1. ? TripoH / FabH : 1.;
	if (Depth > 1. && MaxFrontX > Foot.X) K = FMath::Min(K, (MaxFrontX - Foot.X) / Depth);
	OutScale = FMath::Clamp(K, .9, 1.45);
	return FTransform(Turn, Foot - Turn.RotateVector(Pivot * OutScale), FVector(OutScale));
}

void S47Fab1123B::Report(TArray<FString>& Lines)
{
	using namespace S47Fab1123BLocal;
	const FState& S = State();
	int32 HereN = 0;
	for (const TCHAR* Role : Roles) HereN += Here(MeshPath(Role)) ? 1 : 0;
	int32 Shown = 0;
	for (const FHeld& H : S.Held) Shown += H.C.IsValid() && S.Applied == 1 ? 1 : 0;
	Lines.Add(FString::Printf(TEXT("FAB 23 Nov B (s47.look.Fab1123B %d, s47.look.Fab1123Pump %d%s%s): %d of %d meshes in this build; %d of %d placements held in this world, %d shown"),
		CvLook.GetValueOnGameThread(), CvPump.GetValueOnGameThread(), OffFlag() ? TEXT(", -S47Fab1123Off") : TEXT(""), bDevBefore ? TEXT(", F10 before") : TEXT(""),
		HereN, RoleCount, S.Held.Num(), PlaceCount, Shown));
	Lines.Add(FString::Printf(TEXT("  pump: %s"), !S.Tripo.IsValid() ? TEXT("Tom's Tripo pump not found yet (the Freeform's parts are built at its start)")
		: S.PumpApplied == 1 ? *FString::Printf(TEXT("the FAB pump on the Tripo pump's foot (scale %.2f)"), S.PumpScale) : TEXT("Tom's Tripo pump")));
	for (int32 I = 0; I < PlaceCount; ++I)
		if (!(S.Found & (uint64(1) << I))) Lines.Add(FString::Printf(TEXT("  not standing: %s (%s)"), Places[I].Id, Places[I].Role));
}

bool S47Fab1123B::SelfTest(TArray<FString>& Lines)
{
	using namespace S47Fab1123BLocal;
	bool bAll = true;
	const auto Check = [&Lines, &bAll](bool bOk, const FString& What) { Lines.Add(FString::Printf(TEXT("%s Fab 23 Nov B: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What)); bAll &= bOk; };
	// Every mesh private, under the one folder, its object named as its package.
	bool bPaths = true;
	for (const TCHAR* Role : Roles)
	{
		const FString Path = MeshPath(Role);
		FString Package, Object;
		bPaths &= Path.StartsWith(TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_")) && Path.Split(TEXT("."), &Package, &Object) && Package.EndsWith(TEXT("/") + Object);
	}
	Check(bPaths && RoleCount == 29 && MeshPath(TEXT("GasPump")) == PumpPath() && MeshPath(TEXT("fab1123bChair")) == MeshPath(TEXT("Chair")),
		TEXT("29 private meshes under /Game/Licensed/Fab20261123/Meshes, each named as its package"));
	Reconcile(nullptr);
	// The catalogue: a row fab1123b<Role> for every one but the pump, at the mesh's path, bought, sized, with a front.
	TArray<FString> BadRows;
	for (const TCHAR* Role : Roles)
	{
		if (FCString::Strcmp(Role, TEXT("GasPump")) == 0) continue;
		const S47PropCatalogue::FEntry* E = S47PropCatalogue::Find(FString(TEXT("fab1123b")) + Role);
		const bool bGood = E && E->Asset == MeshPath(Role) && E->bLicensed && E->SizeCm.GetMin() > 0 && E->SizeCm.GetMax() < 400
			&& (E->Front == TEXT("+X") || E->Front == TEXT("-X") || E->Front == TEXT("+Y") || E->Front == TEXT("-Y"));
		if (!bGood) BadRows.Add(Role);
	}
	Check(BadRows.IsEmpty(), BadRows.IsEmpty() ? TEXT("28 catalogue rows fab1123b<Role> at the meshes' paths, bought, sized, each with its front (the pump has none: swapped here)")
		: TEXT("catalogue rows wrong or missing: ") + FString::Join(BadRows, TEXT(", ")));
	// The placements: the files and the switch agree, every one is a known row, none twice, none of the records room's two.
	const TArray<FFilePlace> Files = ReadPlaces();
	TArray<FString> Agree;
	for (int32 I = 0; I < PlaceCount; ++I)
	{
		int32 N = 0;
		for (const FFilePlace& F : Files)
		{
			if (F.Id != Places[I].Id) continue;
			++N;
			const bool bRow = F.Row == FString(TEXT("fab1123b")) + Places[I].Role;
			const bool bWalk = F.bCollide == (Places[I].Walk != nullptr) && (!F.bCollide || F.Walk == Places[I].Walk);
			if (!bRow || !bWalk) Agree.Add(FString::Printf(TEXT("%s (%s%s)"), Places[I].Id, bRow ? TEXT("") : TEXT("its row"), bWalk ? TEXT("") : TEXT(" its walk box")));
		}
		if (N != 1) Agree.Add(FString::Printf(TEXT("%s placed %d times"), Places[I].Id, N));
	}
	for (const FFilePlace& F : Files)
	{
		bool bKnown = false;
		for (const FPlace& P : Places) bKnown |= F.Id == P.Id;
		if (!bKnown) Agree.Add(FString::Printf(TEXT("%s in %s is not known to the switch"), *F.Id, *F.File));
		if (!S47PropCatalogue::Find(F.Row)) Agree.Add(FString::Printf(TEXT("%s: no row %s"), *F.Id, *F.Row));
	}
	Check(Agree.IsEmpty(), Agree.IsEmpty() ? FString::Printf(TEXT("%d placements in Config/Props/fab1123b_*.json, each once, each a catalogue row, each known to s47.look.Fab1123B with its walk box"), PlaceCount)
		: TEXT("placements and the switch disagree: ") + FString::Join(Agree, TEXT("; ")));
	TArray<FString> Early;
	for (const FFilePlace& F : Files) for (const TCHAR* Row : Waiting) if (F.Row == Row) Early.Add(F.Id);
	Check(Early.IsEmpty(), Early.IsEmpty() ? TEXT("the filing cabinet and the drawer unit stand nowhere yet (they wait until Tom has tried the records room's hide)")
		: TEXT("placed before Tom has tried the records room's hide: ") + FString::Join(Early, TEXT(", ")));
	// The building rule (Tom 12 November: every building is for searching, sneaking, hiding and getting away by another way): no piece
	// in a door's way, on a loop round furniture, on the building's furniture, at a hiding place, or where a use spot or an NPC stands,
	// by the contracts the buildings stand from. Things on a desk or a wall are held only to the hides.
	TArray<FString> Rule;
	int32 Checked = 0;
	for (const TCHAR* Id : { TEXT("sheriff"), TEXT("feed") })
	{
		FContract C;
		if (!ReadContract(Id, C)) { Rule.Add(FString::Printf(TEXT("Config/TownRemodel/%s.json does not read"), Id)); continue; }
		const FBox2D Lot(C.Foot.Min - FVector2D(4, 4), C.Foot.Max + FVector2D(4, 4));
		for (const FFilePlace& F : Files)
		{
			const FVector2D B(F.At.X - C.Root.X, C.Root.Z - F.At.Z);
			const S47PropCatalogue::FEntry* E = S47PropCatalogue::Find(F.Row);
			if (!E || !Lot.IsInside(B)) continue;
			++Checked;
			const FBox2D R = Footprint(C, F, E->SizeCm);
			const bool bFloor = !F.bAtY || F.At.Y - C.Root.Y < .3;
			for (const TPair<FString, FVector2D>& H : C.Hides) if (Gap(R, H.Value) < .5) Rule.Add(FString::Printf(TEXT("%s at the hide %s"), *F.Id, *H.Key));
			if (!bFloor) continue;
			for (const TPair<FString, FBox2D>& U : C.Furniture) if (R.Intersect(U.Value)) Rule.Add(FString::Printf(TEXT("%s on %s's %s"), *F.Id, Id, *U.Key));
			for (const TPair<FString, FBox2D>& D : C.Doors) if (R.Intersect(D.Value)) Rule.Add(FString::Printf(TEXT("%s in the way of door %s"), *F.Id, *D.Key));
			for (const TPair<FString, FVector2D>& Sp : C.Spots) if (Gap(R, Sp.Value) < .35) Rule.Add(FString::Printf(TEXT("%s where the %s stands"), *F.Id, *Sp.Key));
			for (const TArray<FVector2D>& L : C.Loops)
				for (int32 K = 0; K < L.Num(); ++K)
				{
					const FVector2D A = L[K], Bk = L[(K + 1) % L.Num()];
					double Least = 1e9;
					for (int32 T = 0; T <= 20; ++T) Least = FMath::Min(Least, Gap(R, A + (Bk - A) * (T / 20.)));
					if (Least < .25) { Rule.Add(FString::Printf(TEXT("%s on a loop in %s"), *F.Id, Id)); break; }
				}
		}
	}
	Check(Rule.IsEmpty() && Checked >= 20, Rule.IsEmpty() ? FString::Printf(TEXT("the building rule: %d pieces at the sheriff's and the Feed & Seed, none in a door's way, on a loop, on furniture, at a hide, or where a use spot or an NPC stands"), Checked)
		: TEXT("the building rule broken: ") + FString::Join(Rule, TEXT("; ")));
	// The switch: an F10 before picture is the old look whatever the cvar says; the pump is Tom's Tripo pump by default.
	const bool bWas = bDevBefore, bWasPump = bDevPump;
	DevBefore(true);
	const bool bBefore = !On();
	DevBefore(bWas);
	DevPump(false);
	const bool bPumpOff = PumpDefault == 0 && (CvPump.GetValueOnGameThread() != 0 || !PumpOn());
	DevPump(bWasPump);
	Check(bBefore && bPumpOff, TEXT("an F10 before picture hides list B (s47.look.Fab1123B 0); the pump is Tom's Tripo pump unless s47.look.Fab1123Pump is 1 (default 0)"));
	// The pump's fit, on stand-ins: on the Tripo pump's foot, its front along +X, scaled to its height within 1 and 1.45.
	{
		const FBox FabLocal(FVector(-28.05, -20.32, -.02), FVector(28.04, 20.27, 122.38));
		double K1 = 0, K2 = 0, K3 = 0, K4 = 0;
		const FBox Tripo(FVector(100, 200, 50), FVector(160, 260, 215));
		const FTransform T1 = PumpFit(Tripo, FabLocal, 1e30, K1);
		PumpFit(FBox(FVector(0, 0, 0), FVector(60, 60, 400)), FabLocal, 1e30, K2);
		PumpFit(FBox(FVector(0, 0, 0), FVector(60, 60, 90)), FabLocal, 1e30, K3);
		// the meter plates' back 26.4 cm out from the foot (FS47FreeformWorld: the plates 27 cm out, 1.2 cm thick), less 3 mm
		const FTransform T4 = PumpFit(Tripo, FabLocal, 130. + 26.4 - .3, K4);
		const FVector Foot = T1.TransformPosition(FVector((FabLocal.Min.X + FabLocal.Max.X) * .5, (FabLocal.Min.Y + FabLocal.Max.Y) * .5, FabLocal.Min.Z));
		const FVector Front = T1.TransformVectorNoScale(FVector(0, 1, 0));
		const double Face4 = T4.TransformPosition(FVector(0, FabLocal.Max.Y, 60)).X;
		const bool bFit = Foot.Equals(FVector(130, 230, 50), .01) && Front.Equals(FVector(1, 0, 0), .001) && FMath::IsNearlyEqual(K1, 165. / 122.4, .01)
			&& FMath::IsNearlyEqual(K2, 1.45, 1e-6) && FMath::IsNearlyEqual(K3, .9, 1e-6) && K4 < K1 && Face4 <= 130. + 26.4 - .3 + .01 && Face4 > 130. + 20.;
		Check(bFit, FString::Printf(TEXT("the FAB pump stands on the Tripo pump's foot, its window to +X where the meters are, scaled to its height but kept behind the meter plates (%.2f, %.2f there; 0.9 to 1.45)"), K1, K4));
	}
	// Here or not: either way a pass, the line says which. What is here must be whole (the game refuses a half import and stands as
	// before, which only the log would say). Not asked with -S47Fab1123Off.
	int32 HereN = 0;
	TArray<FString> Refused;
	for (const TCHAR* Role : Roles)
	{
		const FString Path = MeshPath(Role);
		if (!Here(Path)) continue;
		++HereN;
		if (!OffFlag() && !LoadWhole(Path)) Refused.Add(FString(TEXT("SM_Fab1123_")) + Role);
	}
	Check(Refused.IsEmpty(), FString::Printf(TEXT("%d of %d meshes in this build%s%s"), HereN, RoleCount,
		HereN ? (OffFlag() ? TEXT(" (-S47Fab1123Off: none used)") : TEXT(", every one whole")) : TEXT(" (none: nothing of list B stands, the pump is Tom's)"),
		Refused.IsEmpty() ? TEXT("") : *(TEXT("; refused by the game (Tools/fab20261123 run_import.sh B again): ") + FString::Join(Refused, TEXT(", ")))));
	return bAll;
}
