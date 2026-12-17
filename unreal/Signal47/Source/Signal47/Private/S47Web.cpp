#include "S47Web.h"
#include "Engine/StaticMeshActor.h"
#include "S47TownSites.h"
#include "S47TownLevel.h"
#include "S47WorldLayer.h"
#include "S47CountyMap.h"
#include "S47LandLineShack.h"
#include "S47LandMine.h"
#include "S47AnchorRegistry.h"
#include "S47Gaze.h"
#include "Async/Async.h"
#include "S47PlaylogFixes.h"
#include "S47SaroLight.h"
#include "Misc/ScopeExit.h"
#include "S47Atmos.h"
#include "S47Relief.h"
#include "S47SaroSeam.h"
#include "S47SaroYardReadable.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Glimpses.h"
#include "S47UI.h"
#include "S47Audio.h"
#include "Components/BoxComponent.h"
#include "S47GraphicsReview.h"
#include "S47RenderAudit.h"
#include "S47Picture.h"
#include "S47Bodycam.h"
#include "S47Look86.h"
#include "S47VehicleViews.h"
#include "S47NotebookViews.h"
#include "S47TownRemodel.h"
#include "S47Neon.h"
#include "S47Startup.h"
#include "S47Props.h"
#include "S47Office.h"
#include "S47SaroArrival.h"
#include "S47SaroSite.h"
#include "S47SaroLampFeet.h"
#include "S47SaroBatchB.h"
#include "S47RouteLampFeet.h"
#include "S47StreetLamps.h"
#include "S47ArrayFence.h"
#include "S47StationPhone.h"
#include "S47CalicheGround.h"
#include "S47SubstationYard.h"
#include "S47Fleet.h"
#include "S47TownBuildings.h"
#include "S47CalicheHomes.h"
#include "S47MotelV2.h"
#include "S47ExteriorLightTest.h"
#include "S47SubstationLiveTest.h"
#include "S47CalicheAccess.h"
#include "S47PhotoLabDetail.h"
#include "S47SubstationDetail.h"
#include "S47RouteNature.h"
#include "S47VramProbe.h"
#include "S47HighwayLandscape.h"

#include "Components/BillboardComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/LightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/MaterialBillboardComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Level.h"
#include "Engine/TargetPoint.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "S47Three.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Web, Log, All);

// LAG-STARTUP-20261126
static TAutoConsoleVariable<int32> CVarSharedManifest(TEXT("s47.startup.SharedManifest"), 1,
	TEXT("LAG-STARTUP-20261126: 0 reads/parses Content/WebData/manifest.json again per consumer; "
		"1 (default) the KELVORA sets and the SARO door detail reuse the copy AS47Web::Load parsed (read only), let go at the end of the first frame. Read at the map's start."));
bool S47Web::SharedManifestOn() { return CVarSharedManifest.GetValueOnGameThread() != 0; }
static TAutoConsoleVariable<int32> CVarEarlyManifest(TEXT("s47.startup.EarlyManifest"), 1,
	TEXT("LAG-STARTUP-20261126: 0 reads and parses Content/WebData/manifest.json on the game thread in the map's BeginPlay; "
		"1 (default) the same read and parse begin on a worker thread when the map load begins (PreLoadMap) and Load takes the result (waits for it if not done; "
		"on any failure it reads as before). The same file, the same parser. Not in the editor."));
namespace
{
	TFuture<TSharedPtr<FJsonObject>> GEarlyManifest;
	bool bEarlyManifest = false;
}
void S47Web::StartEarlyManifest()
{
	if (bEarlyManifest || GIsEditor || !IsInGameThread() || CVarEarlyManifest.GetValueOnGameThread() == 0) return;
	bEarlyManifest = true;
	const FString Path = FPaths::ProjectContentDir() / TEXT("WebData/manifest.json");
	GEarlyManifest = Async(EAsyncExecution::Thread, [Path]
	{
		FString Text; TSharedPtr<FJsonObject> J;
		if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J)) J.Reset();
		return J;
	});
}
void S47Web::EndEarlyManifest()
{
	if (GEarlyManifest.IsValid()) GEarlyManifest.Wait();
	GEarlyManifest.Reset();
	bEarlyManifest = false;
}

using namespace S47Three;

namespace
{
	constexpr double DEG = PI / 180.0;
	constexpr double SWING = 0.9; // Doors.ts

	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double D = 0) { double V = D; O->TryGetNumberField(K, V); return V; }
	FString Str(const TSharedPtr<FJsonObject>& O, const TCHAR* K) { FString V; O->TryGetStringField(K, V); return V; }
	bool Bool(const TSharedPtr<FJsonObject>& O, const TCHAR* K, bool D = false) { bool V = D; O->TryGetBoolField(K, V); return V; }
	const TArray<TSharedPtr<FJsonValue>>& Arr(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		static const TArray<TSharedPtr<FJsonValue>> Empty;
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		return O->TryGetArrayField(K, A) ? *A : Empty;
	}
	FLinearColor Col(const TArray<TSharedPtr<FJsonValue>>& A) { return A.Num() >= 3 ? FLinearColor(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber()) : FLinearColor::White; }
	FS47Rect ToRect(const TSharedPtr<FJsonObject>& O)
	{
		FS47Rect R;
		R.MinX = Num(O, TEXT("minX")); R.MaxX = Num(O, TEXT("maxX")); R.MinZ = Num(O, TEXT("minZ")); R.MaxZ = Num(O, TEXT("maxZ"));
		R.Id = Str(O, TEXT("id"));
		R.bEnabled = Bool(O, TEXT("enabled"), true);
		return R;
	}
	void Mat16(const TArray<TSharedPtr<FJsonValue>>& A, double* Out)
	{
		for (int32 k = 0; k < 16; ++k) Out[k] = A.IsValidIndex(k) ? A[k]->AsNumber() : (k % 5 == 0 ? 1.0 : 0.0);
	}
	// BLOCKERS-20261109: the propane tank on its saddles south of the annex (web/src/world/Grounds.ts things(), x -3.6 z 17.6, the tank
	// 2.2 m long with its end caps to 1.33 m each way). Its box ran 1.7 m each way, 0.4 m of nothing past each cap (F10 "Looks (M6)":
	// saro#walk48, 30 % of its edge bare). In the walk and in the truck's list it now ends at the caps; the export's other boxes stay.
	void FitPropaneTank(AS47Web* W)
	{
		constexpr double PX = -3.6, Was = 1.7, Now = 1.35;
		const auto Old = [&](double X0, double X1, double Z0, double Z1) { return FMath::Abs(X0 - (PX - Was)) < .001 && FMath::Abs(X1 - (PX + Was)) < .001 && FMath::Abs(Z0 - 17) < .001 && FMath::Abs(Z1 - 18.2) < .001; };
		TArray<FS47Rect>& Walk = W->CollidersMutable(TEXT("saro"));
		const TSharedPtr<FJsonObject>& Drive = W->DriveData(); const TSharedPtr<FJsonObject>* Legs = nullptr, * Leg = nullptr; const TArray<TSharedPtr<FJsonValue>>* Obs = nullptr;
		if (Drive.IsValid() && Drive->TryGetObjectField(TEXT("legs"), Legs) && (*Legs)->TryGetObjectField(TEXT("saro"), Leg)) (*Leg)->TryGetArrayField(TEXT("obstacles"), Obs);
		int32 WalkFound = 0, DriveFound = 0;
		for (const FS47Rect& R : Walk) WalkFound += R.bEnabled && Old(R.MinX, R.MaxX, R.MinZ, R.MaxZ);
		if (Obs) for (const TSharedPtr<FJsonValue>& V : *Obs) { const TArray<TSharedPtr<FJsonValue>>* A = nullptr; DriveFound += V->TryGetArray(A) && A->Num() == 4 && Old((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber(), (*A)[3]->AsNumber()); }
		if (WalkFound != 1 || DriveFound != 1) { UE_LOG(LogS47Web, Warning, TEXT("S47: propane tank's box not found as exported (walk %d, drive %d); left as it is"), WalkFound, DriveFound); return; }
		for (FS47Rect& R : Walk) if (R.bEnabled && Old(R.MinX, R.MaxX, R.MinZ, R.MaxZ)) { R.MinX = PX - Now; R.MaxX = PX + Now; }
		TArray<TSharedPtr<FJsonValue>> NewObs = *Obs;
		for (TSharedPtr<FJsonValue>& V : NewObs)
		{
			const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
			if (!V->TryGetArray(A) || A->Num() != 4 || !Old((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber(), (*A)[3]->AsNumber())) continue;
			TArray<TSharedPtr<FJsonValue>> Box; for (const double D : { PX - Now, PX + Now, 17., 18.2 }) Box.Add(MakeShared<FJsonValueNumber>(D));
			V = MakeShared<FJsonValueArray>(Box);
		}
		(*Leg)->SetArrayField(TEXT("obstacles"), NewObs);
		UE_LOG(LogS47Web, Display, TEXT("S47: propane tank's box at SARO ends at its caps, x %.2f..%.2f (walk and drive; BLOCKERS-20261109)"), PX - Now, PX + Now);
	}

	// BLOCKERS-20261109: town.json's gasStation moved the roadside GAS/DIESEL sign 8.35 m east to x 7993.15, z 2042.00;
	// retire the old 0.50 x 0.50 m sign pole collider left at x 7984.55..7985.05, z 2041.75..2042.25 (road#walk54 / drive).
	void RetireMovedGasSignCollider(AS47Web* W)
	{
		bool bGasStation = false;
		if (W)
		{
			for (int32 I = 0; I < W->PartCount(); ++I)
			{
				const FS47WebNode* N = W->Node(I);
				if (!N || N->Name != TEXT("prop:gasStation")) continue;
				const UStaticMeshComponent* C = Cast<UStaticMeshComponent>(N->Comp.Get());
				if (N->bVis && C && C->GetStaticMesh() && !C->bHiddenInGame) { bGasStation = true; break; }
			}
		}
		if (!bGasStation) return;
		const auto Old = [](double X0, double X1, double Z0, double Z1)
		{
			return FMath::Abs(X0 - 7984.55) < .06 && FMath::Abs(X1 - 7985.05) < .06 && FMath::Abs(Z0 - 2041.75) < .06 && FMath::Abs(Z1 - 2042.25) < .06;
		};
		int32 WalkDisabled = 0, DriveRemoved = 0;
		for (FS47Rect& R : W->CollidersMutable(TEXT("road")))
		{
			if (R.bEnabled && Old(R.MinX, R.MaxX, R.MinZ, R.MaxZ)) { R.bEnabled = false; ++WalkDisabled; }
		}
		const TSharedPtr<FJsonObject>& Drive = W->DriveData();
		const TSharedPtr<FJsonObject>* Legs = nullptr, * Leg = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Obs = nullptr;
		if (Drive.IsValid() && Drive->TryGetObjectField(TEXT("legs"), Legs) && (*Legs)->TryGetObjectField(TEXT("road"), Leg) && (*Leg)->TryGetArrayField(TEXT("obstacles"), Obs))
		{
			TArray<TSharedPtr<FJsonValue>> Kept;
			Kept.Reserve(Obs->Num());
			for (const TSharedPtr<FJsonValue>& V : *Obs)
			{
				const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
				if (V->TryGetArray(A) && A->Num() == 4 && Old((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber(), (*A)[3]->AsNumber()))
				{
					++DriveRemoved;
					continue;
				}
				Kept.Add(V);
			}
			if (DriveRemoved > 0) (*Leg)->SetArrayField(TEXT("obstacles"), Kept);
		}
		if (WalkDisabled || DriveRemoved)
			UE_LOG(LogS47Web, Display, TEXT("S47: retired moved gas sign collider at road 7984.80 2042.00 (walk %d, drive %d; BLOCKERS-20261109)"), WalkDisabled, DriveRemoved);
	}

	void SyncCountyCalichePostVolume(const UWorld* InWorld, FS47TownLevel* InCountyFuel, const TArray<TObjectPtr<UPostProcessComponent>>& InVolumes)
	{
		if (!S47CountyMap::IsCountyE(InWorld) || !InCountyFuel) return;
		UStaticMeshComponent* Station = InCountyFuel->CountyFixture(FS47TownLevel::RemodelKey(TEXT("store"), TEXT("gasStation")));
		if (!Station) return;
		for (UPostProcessComponent* PP : InVolumes)
		{
			if (!PP || PP->GetFName() != TEXT("ZonePP_CalicheMain")) continue;
			if (UBoxComponent* Box = Cast<UBoxComponent>(PP->GetAttachParent()))
			{
				const FVector OffsetUE = S47Three::ToUE(8000.0 - 7983.3441, 15.0 - 3.94, 2070.0 - 2064.9075);
				const FTransform Frame = Station->GetComponentTransform();
				Box->SetWorldLocationAndRotation(Frame.TransformPosition(OffsetUE), Frame.GetRotation());
				Box->RecreatePhysicsState();
			}
			break;
		}
	}
}

AS47Web::AS47Web()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

FQuat AS47Web::S47ThreeEuler(double X, double Y, double Z) { return Euler(X, Y, Z); }

FString AS47Web::Summary() const
{
	int32 Meshes = 0;
	for (const FS47WebNode& N : Nodes) if (N.Geo >= 0) ++Meshes;
	return FString::Printf(TEXT("%d nodes, %d meshes, %d lights, %d items, %d doors, %d dishes"), Nodes.Num(), Meshes, Lights.Num(), ItemList.Num(), Doors.Num(), Dishes.Num());
}

bool AS47Web::CalicheHomeOffset(const FString& Id,FVector& OutThreeMetres) const
{
	OutThreeMetres = FVector::ZeroVector;
	if (CalicheHomes)
		if (const FVector* Delta = CalicheHomes->Offsets.Find(Id))
		{
			OutThreeMetres = *Delta;
			return true;
		}
	return false;
}

bool AS47Web::AuditCalicheHomes(TArray<FString>& Lines) const
{
	if (CalicheHomes) return CalicheHomes->Audit(Lines);
	Lines.Add(TEXT("Caliche homes INACTIVE: complete original homes and signs retained; native assembly unverified or disabled"));
	return false;
}

UMaterialInterface* AS47Web::Mat(int32 Id)
{
	if (Id < 0) return nullptr;
	if (MatCache.Num() <= Id) { MatCache.SetNum(Id + 1); MatLoaded.SetNum(Id + 1); }
	if (!MatLoaded[Id])
	{
		MatLoaded[Id] = true;
		MatCache[Id] = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Web/Mat/MI_W%d.MI_W%d"), Id, Id));
	}
	return MatCache[Id];
}

int32 AS47Web::Handle(const FString& Key) const { const int32* I = Handles.Find(Key); return I ? *I : -1; }
int32 AS47Web::HandleMat(const FString& Key) const { const int32* I = HandleMats.Find(Key); return I ? *I : -1; }
int32 AS47Web::HandleTex(const FString& Key) const { const int32* I = HandleTexs.Find(Key); return I ? *I : -1; }

// ---------- loading ----------

bool AS47Web::Load()
{
	const FString Path = FPaths::ProjectContentDir() / TEXT("WebData/manifest.json");
	FString Text;
	TSharedPtr<FJsonObject> J;
	// LAG-STARTUP-20261126 (s47.startup.EarlyManifest 1): the parse begun on a worker at the map load's start; null: as before
	if (bEarlyManifest) { bEarlyManifest = false; const double T0 = FPlatformTime::Seconds(); J = GEarlyManifest.Get(); GEarlyManifest = {};
		UE_LOG(LogS47Web, Display, TEXT("S47: web manifest parsed early on a worker (s47.startup.EarlyManifest): %s, waited %.3f s"), J.IsValid() ? TEXT("taken") : TEXT("failed, read as before"), FPlatformTime::Seconds() - T0); }
	if (!J.IsValid() && !FFileHelper::LoadFileToString(Text, *Path))
	{
		UE_LOG(LogS47Web, Error, TEXT("S47: no web manifest at %s (run Tools/webexport/import.sh)"), *Path);
		return false;
	}
	if (!J.IsValid() && (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()))
	{
		UE_LOG(LogS47Web, Error, TEXT("S47: the web manifest is not valid JSON"));
		return false;
	}
	if (S47Web::SharedManifestOn()) WebManifest = J; // LAG-STARTUP-20261126 (s47.startup.SharedManifest)
	// the drive's run-time data (export.js extras: drive), kept for US47World
	{
		const TSharedPtr<FJsonObject>* D = nullptr;
		if (J->TryGetObjectField(TEXT("drive"), D)) Drive = *D;
		// and the world's own life's (export.js lifeOf), kept for S47WorldLife
		const TSharedPtr<FJsonObject>* L = nullptr;
		if (J->TryGetObjectField(TEXT("life"), L)) Life = *L;
	}
	// geometry files: which glb holds which geometry
	int32 MaxGeo = 0;
	for (const TSharedPtr<FJsonValue>& V : Arr(J, TEXT("geoFiles"))) MaxGeo = FMath::Max(MaxGeo, int32(Num(V->AsObject(), TEXT("to"))));
	GeoPaths.SetNum(MaxGeo);
	for (const TSharedPtr<FJsonValue>& V : Arr(J, TEXT("geoFiles")))
	{
		const TSharedPtr<FJsonObject> F = V->AsObject();
		const FString Folder = FPaths::GetBaseFilename(Str(F, TEXT("file")));
		for (int32 g = int32(Num(F, TEXT("from"))); g < int32(Num(F, TEXT("to"))); ++g)
		{
			GeoPaths[g] = FString::Printf(TEXT("/Game/Web/Geo/%s/StaticMeshes/g%d.g%d"), *Folder, g, g);
		}
	}
	// materials that must not be drawn as they are (shaders we cannot rebuild, hidden proxies)
	TSet<int32> ShaderMats, HiddenMats, EmissiveMats;
	TMap<int32, int32> MatFlood;
	TMap<int32, float> MatFall;
	// what three draws without fog (fog: false), opaque: the custom depth's stencil for M_WebTone,
	// 1 the near mesas (the dawn's haze only, world/horizon.ts), 2 no fog at all
	TMap<int32, int32> Unfogged;
	for (const TSharedPtr<FJsonValue>& V : Arr(J, TEXT("materials")))
	{
		const TSharedPtr<FJsonObject> M = V->AsObject();
		const int32 Id = int32(Num(M, TEXT("id")));
		if (Bool(M, TEXT("shader"))) ShaderMats.Add(Id);
		const auto& Emission = Arr(M, TEXT("emissive"));
		if ((Emission.Num() >= 3 && FMath::Max3(Col(Emission).R, Col(Emission).G, Col(Emission).B) > 0.001f) || Str(M, TEXT("type")) == TEXT("MeshBasicMaterial")) EmissiveMats.Add(Id);
		if (!Bool(M, TEXT("visible"), true)) HiddenMats.Add(Id);
		const int32 Fs = int32(Num(M, TEXT("floodSet"), -1));
		if (Fs >= 0) { MatFlood.Add(Id, Fs); MatFall.Add(Id, float(Num(M, TEXT("floodFall"), 0.012))); }
		if (!Bool(M, TEXT("fog"), true) && !Bool(M, TEXT("transparent")) && !Bool(M, TEXT("shader"))) Unfogged.Add(Id, Bool(M, TEXT("hazed")) ? 1 : 2);
	}
	// nodes
	const TArray<TSharedPtr<FJsonValue>>& JN = Arr(J, TEXT("nodes"));
	Nodes.SetNum(JN.Num());
	TArray<TSharedPtr<FJsonObject>> Raw;
	Raw.SetNum(JN.Num());
	for (int32 i = 0; i < JN.Num(); ++i)
	{
		const TSharedPtr<FJsonObject> O = JN[i]->AsObject();
		Raw[i] = O;
		FS47WebNode& N = Nodes[i];
		N.Parent = int32(Num(O, TEXT("p"), -1));
		N.Name = Str(O, TEXT("name"));
		Mat16(Arr(O, TEXT("m")), N.Local);
		Decompose(N.Local, N.P, N.Q, N.S);
		N.bVis = Bool(O, TEXT("vis"), true);
		N.Geo = int32(Num(O, TEXT("geo"), -1));
		N.GeoB = int32(Num(O, TEXT("geoB"), -1));
		for (const TSharedPtr<FJsonValue>& M : Arr(O, TEXT("mats"))) N.Mats.Add(int32(M->AsNumber()));
		N.bInstanced = O->HasField(TEXT("inst"));
		N.Root = N.Parent < 0 ? i : Nodes[N.Parent].Root;
		if (N.Parent >= 0) Nodes[N.Parent].Children.Add(i);
	}
	// handles
	const TSharedPtr<FJsonObject>* H = nullptr;
	if (J->TryGetObjectField(TEXT("handles"), H))
	{
		for (const auto& KV : (*H)->Values)
		{
			const TSharedPtr<FJsonObject> O = KV.Value->AsObject();
			if (!O) continue;
			if (O->HasField(TEXT("node"))) Handles.Add(FString(KV.Key.ToView()), int32(Num(O, TEXT("node"))));
			if (O->HasField(TEXT("mat"))) HandleMats.Add(FString(KV.Key.ToView()), int32(Num(O, TEXT("mat"))));
			if (O->HasField(TEXT("tex"))) HandleTexs.Add(FString(KV.Key.ToView()), int32(Num(O, TEXT("tex"))));
			if (O->HasField(TEXT("light"))) HandleLights.Add(FString(KV.Key.ToView()), Str(O, TEXT("light")));
			const TArray<TSharedPtr<FJsonValue>>& Vv = Arr(O, TEXT("vec"));
			if (Vv.Num() == 3) HandleVecs.Add(FString(KV.Key.ToView()), FVector(Vv[0]->AsNumber(), Vv[1]->AsNumber(), Vv[2]->AsNumber()));
			const TArray<TSharedPtr<FJsonValue>>& Rv = Arr(O, TEXT("rect"));
			if (Rv.Num() == 4)
			{
				FS47Area R;
				R.MinX = Rv[0]->AsNumber(); R.MaxX = Rv[1]->AsNumber(); R.MinZ = Rv[2]->AsNumber(); R.MaxZ = Rv[3]->AsNumber(); R.bValid = true;
				HandleRects.Add(FString(KV.Key.ToView()), R);
			}
			const TArray<TSharedPtr<FJsonValue>>& Pv = Arr(O, TEXT("pose"));
			if (Pv.Num() == 3)
			{
				FS47Pose Po;
				Po.X = Pv[0]->AsNumber(); Po.Z = Pv[1]->AsNumber(); Po.Yaw = Pv[2]->AsNumber(); Po.bValid = true;
				HandlePoses.Add(FString(KV.Key.ToView()), Po);
			}
		}
	}
	// areas
	const TSharedPtr<FJsonObject>* A = nullptr;
	if (J->TryGetObjectField(TEXT("areas"), A))
	{
		for (const auto& KV : (*A)->Values)
		{
			for (const TSharedPtr<FJsonValue>& V : KV.Value->AsArray())
			{
				const int32 R = int32(V->AsNumber());
				AreaRoots.FindOrAdd(FString(KV.Key.ToView())).Add(R);
				RootArea.Add(Nodes.IsValidIndex(R) ? Nodes[R].Root : R, FString(KV.Key.ToView()));
			}
		}
	}
	// walks
	const TSharedPtr<FJsonObject>* W = nullptr;
	if (J->TryGetObjectField(TEXT("walks"), W))
	{
		for (const auto& KV : (*W)->Values)
		{
			const TSharedPtr<FJsonObject> O = KV.Value->AsObject();
			auto& P = Walks.FindOrAdd(FString(KV.Key.ToView()));
			for (const TSharedPtr<FJsonValue>& V : Arr(O, TEXT("zones"))) P.Key.Add(ToRect(V->AsObject()));
			for (const TSharedPtr<FJsonValue>& V : Arr(O, TEXT("colliders"))) P.Value.Add(ToRect(V->AsObject()));
		}
	}
	// items
	for (const TSharedPtr<FJsonValue>& V : Arr(J, TEXT("items")))
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		FS47WebItem It;
		It.Id = Str(O, TEXT("id")); It.Node = int32(Num(O, TEXT("node"), -1)); It.Range = Num(O, TEXT("range"), 2.4); It.bLook = Bool(O, TEXT("look"));
		const TArray<TSharedPtr<FJsonValue>>& Mn = Arr(O, TEXT("min"));
		const TArray<TSharedPtr<FJsonValue>>& Mx = Arr(O, TEXT("max"));
		if (Mn.Num() == 3 && Mx.Num() == 3) { It.Min = FVector(Mn[0]->AsNumber(), Mn[1]->AsNumber(), Mn[2]->AsNumber()); It.Max = FVector(Mx[0]->AsNumber(), Mx[1]->AsNumber(), Mx[2]->AsNumber()); It.bBox = true; }
		const int32 Idx = ItemList.Add(It);
		if (It.Node >= 0) NodeItem.Add(It.Node, Idx);
	}
	// dishes
	for (const TSharedPtr<FJsonValue>& V : Arr(J, TEXT("dishes")))
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		FDish D;
		D.Id = Str(O, TEXT("id")); D.X = Num(O, TEXT("x")); D.Z = Num(O, TEXT("z")); D.Scale = Num(O, TEXT("scale"), 1);
		D.CurAz = D.TgtAz = Num(O, TEXT("az"), 18); D.CurEl = D.TgtEl = Num(O, TEXT("el"), 48);
		Dishes.Add(D);
	}
	for (const TSharedPtr<FJsonValue>& V : Arr(J, TEXT("dishParts")))
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		FDishPart P;
		P.Node = int32(Num(O, TEXT("node"), -1)); P.Level = int32(Num(O, TEXT("level")));
		for (const TSharedPtr<FJsonValue>& D : Arr(O, TEXT("dishes"))) P.DishIdx.Add(int32(D->AsNumber()));
		DishParts.Add(P);
	}
	// doors
	for (const TSharedPtr<FJsonValue>& V : Arr(J, TEXT("doors")))
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		FDoor D;
		D.Id = Str(O, TEXT("id")); D.Inter = Str(O, TEXT("inter")); D.Name = Str(O, TEXT("name")); D.Area = Str(O, TEXT("area")); D.Sound = Str(O, TEXT("sound"));
		// The west ramp is SARO's visitor entrance. Keep the old IDs for saved doors/chapter routes.
		if (D.Id == TEXT("exit") && D.Area == TEXT("saro")) D.Name = TEXT("visitor entrance");
		D.Range = Num(O, TEXT("range"), 2.4); D.Proxy = int32(Num(O, TEXT("proxy"), -1));
		for (const TSharedPtr<FJsonValue>& M : Arr(O, TEXT("moved")))
		{
			const TSharedPtr<FJsonObject> MO = M->AsObject();
			D.MovedNodes.Add(int32(Num(MO, TEXT("node"))));
			TArray<double> Sh, Op;
			for (const TSharedPtr<FJsonValue>& X : Arr(MO, TEXT("shut"))) Sh.Add(X->AsNumber());
			for (const TSharedPtr<FJsonValue>& X : Arr(MO, TEXT("open"))) Op.Add(X->AsNumber());
			D.Shut.Add(Sh); D.Open.Add(Op);
		}
		for (const TSharedPtr<FJsonValue>& Z : Arr(O, TEXT("zones"))) D.Zones.Add(int32(Z->AsNumber()));
		const TSharedPtr<FJsonObject>* L = nullptr;
		if (O->TryGetObjectField(TEXT("leaf"), L)) D.Leaf = ToRect(*L);
		// The stoop walk zone ends at -6.00, so its 27 cm margin puts the eye
		// exactly in the closed visitor leaf. Keep the landing and save zones
		// intact and use the walker's usual swept furniture collision.
		if (D.Area == TEXT("saro") && D.Id == TEXT("exit") && D.Inter == TEXT("exitDoor") &&
			D.Shut.Num() == 1 && D.Shut[0].Num() == 16 && D.Zones.Num() == 1)
		{
			auto* Yard = Walks.Find(D.Area);
			if (Yard && Yard->Key.IsValidIndex(D.Zones[0]))
			{
				const FS47Rect& Opening = Yard->Key[D.Zones[0]];
				const double X = D.Shut[0][12];
				FS47Rect Leaf;
				Leaf.Id = TEXT("saro:visitorDoorClosed");
				Leaf.MinX = X - .04; Leaf.MaxX = X + .04;
				Leaf.MinZ = Opening.MinZ; Leaf.MaxZ = Opening.MaxZ;
				Leaf.MinY = -.2; Leaf.MaxY = 2.08;
				Leaf.bEnabled = !D.bOpen;
				Yard->Value.Add(Leaf);
			}
		}
		Doors.Add(D);
	}
	// PLAY2-DOORLEAF-20261124 (Tom, 0.9.201: "the door to SARO: you must stand right inside the door before it can be opened"): the
	// visitor entrance's pick box (exitDoor, node 601) stands 30-50 cm inside the corridor, behind the leaf (hinged at x -6.27); seen from
	// the ramp the leaf hid it, so the prompt came only with the eye in the leaf. A door's leaf is the door: every moved part not already
	// under the door's own item answers the use ray as that door (the others' leaves already hang under their pick box).
	for (const FDoor& D : Doors)
	{
		const int32 Idx = ItemList.IndexOfByPredicate([&](const FS47WebItem& I) { return I.Id == D.Inter; });
		if (Idx < 0) continue;
		for (const int32 Mv : D.MovedNodes)
		{
			if (!Nodes.IsValidIndex(Mv)) continue;
			int32 Owner = -1;
			for (int32 P = Mv; P >= 0 && Owner < 0; P = Nodes[P].Parent) if (const int32* It = NodeItem.Find(P)) Owner = *It;
			if (Owner != Idx) NodeItem.Add(Mv, Idx);
		}
	}
	const TSharedPtr<FJsonObject>* Sp = nullptr;
	if (J->TryGetObjectField(TEXT("spawn"), Sp)) Spawn = FVector(Num(*Sp, TEXT("x")), Num(*Sp, TEXT("yaw")), Num(*Sp, TEXT("z")));
	ToneMappingExposure = Num(J, TEXT("toneMappingExposure"), 1.05);
	const TSharedPtr<FJsonObject>* Fg = nullptr;
	if (J->TryGetObjectField(TEXT("fog"), Fg)) { FogColor = Col(Arr(*Fg, TEXT("color"))); FogDensity = float(Num(*Fg, TEXT("density"), 0.0021)); }
	// skies
	const TSharedPtr<FJsonObject>* Sk = nullptr;
	if (J->TryGetObjectField(TEXT("skies"), Sk)) for (const auto& KV : (*Sk)->Values) { const FString K(KV.Key.ToView()); SkyTex.Add(K, FString::Printf(TEXT("/Game/Web/Tex/Sky_%s.Sky_%s"), *K, *K)); }

	// the fake floodlights (kit.ts floodlit): each set's pools in a small float texture, row 0
	// position and reach, row 1 colour; every material lit by a set reads it in its emissive.
	// Every slot is there, the unused ones too, so a lamp is switched by its index (setFlood).
	{
		for (const TSharedPtr<FJsonValue>& V : Arr(J, TEXT("floods")))
		{
			const TSharedPtr<FJsonObject> F = V->AsObject();
			const TArray<TSharedPtr<FJsonValue>>& Pools = Arr(F, TEXT("pools"));
			FFloodSet Set;
			Set.Key = Str(F, TEXT("key"));
			Set.Scale = float(Num(F, TEXT("scale"), 0.07));
			Set.W = FMath::Clamp(Pools.Num(), 1, 32);
			for (int32 k = 0; k < Set.W; ++k)
			{
				const TSharedPtr<FJsonObject> P = Pools.IsValidIndex(k) ? Pools[k]->AsObject() : nullptr;
				Set.Pos.Add(P ? FLinearColor(Num(P, TEXT("x")), Num(P, TEXT("y")), Num(P, TEXT("z")), Num(P, TEXT("r"))) : FLinearColor(0, -999, 0, 0));
				Set.Col.Add(P ? Col(Arr(P, TEXT("col"))) : FLinearColor::Black);
			}
			// (kit.ts FloodSet's count and skip, in a manifest that has them)
			Set.Count = int32(Num(F, TEXT("count"), Set.W));
			for (const TSharedPtr<FJsonValue>& S : Arr(F, TEXT("skip"))) Set.Skip.Add(int32(S->AsNumber()));
			UTexture2D* T = UTexture2D::CreateTransient(Set.W, 2, PF_A32B32G32R32F);
			T->SRGB = false;
			T->Filter = TF_Nearest;
			T->AddressX = TA_Clamp; T->AddressY = TA_Clamp;
			FloodTex.Add(T);
			FloodSets.Add(Set);
			UploadFlood(FloodSets.Num() - 1);
		}
		int32 Lit = 0;
		for (const auto& KV : MatFlood)
		{
			if (!FloodSets.IsValidIndex(KV.Value)) continue;
			UMaterialInterface* Base = Mat(KV.Key);
			if (!Base) continue;
			const FFloodSet& Set = FloodSets[KV.Value];
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Base, this);
			D->SetTextureParameterValue(TEXT("FloodTex"), FloodTex[KV.Value]);
			D->SetScalarParameterValue(TEXT("FloodCount"), float(Set.W));
			D->SetScalarParameterValue(TEXT("FloodScale"), 0.f);
			D->SetScalarParameterValue(TEXT("FloodFall"), MatFall.FindRef(KV.Key));
			MatCache[KV.Key] = D;
			FloodMids.FindOrAdd(KV.Value).Add(D);
			++Lit;
		}
		MatFloodSet = MatFlood;
		UE_LOG(LogS47Web, Display, TEXT("S47: %d flood sets, %d materials lit by them"), FloodSets.Num(), Lit);
	}

	// ---------- build the components ----------
	USceneComponent* Root = GetRootComponent();
	UMaterialInterface* GlowBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"));
	const int32 SkyRoot = Handle(TEXT("sky.group")), BackRoot = Handle(TEXT("backdrop.group"));
	// which item each node is part of (an item's object and everything under it)
	TArray<int32> ItemOfNode;
	ItemOfNode.Init(-1, Nodes.Num());
	for (int32 i = 0; i < Nodes.Num(); ++i)
	{
		if (const int32* It = NodeItem.Find(i)) ItemOfNode[i] = *It;
		else if (Nodes[i].Parent >= 0) ItemOfNode[i] = ItemOfNode[Nodes[i].Parent];
	}
	int32 Built = 0, Missing = 0;
	for (int32 i = 0; i < Nodes.Num(); ++i)
	{
		FS47WebNode& N = Nodes[i];
		const TSharedPtr<FJsonObject>& O = Raw[i];
		USceneComponent* Parent = N.Parent >= 0 && Nodes[N.Parent].Comp.IsValid() ? Nodes[N.Parent].Comp.Get() : Root;
		USceneComponent* C = nullptr;
		const bool bSky = N.Root == SkyRoot || N.Root == BackRoot;
		if (N.Geo >= 0 && GeoPaths.IsValidIndex(N.Geo) && !bSky)
		{
			UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *GeoPaths[N.Geo]);
			if (!SM) { ++Missing; }
			UStaticMeshComponent* M = nullptr;
			if (N.bInstanced)
			{
				UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this, *FString::Printf(TEXT("N%d"), i));
				M = I;
			}
			else M = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("N%d"), i));
			M->SetMobility(EComponentMobility::Movable);
			M->SetupAttachment(Parent);
			M->SetRelativeTransform(MatToUE(N.Local));
			if (SM) M->SetStaticMesh(SM);
			bool bShader = false, bHidden = false;
			// Three applies one Material to every geometry group. glTF imports those groups
			// as separate slots, including the six faces of a BoxGeometry.
			auto BindMaterial = [M, &N](int32 MaterialIndex, UMaterialInterface* Material)
			{
				if (N.Mats.Num() == 1)
				{
					for (int32 Slot = 0; Slot < M->GetNumMaterials(); ++Slot) M->SetMaterial(Slot, Material);
				}
				else M->SetMaterialByName(FName(*FString::Printf(TEXT("slot%d"), MaterialIndex)), Material);
			};
			for (int32 k = 0; k < N.Mats.Num(); ++k)
			{
				if (ShaderMats.Contains(N.Mats[k])) bShader = true;
				if (HiddenMats.Contains(N.Mats[k])) bHidden = true;
				if (UMaterialInterface* MI = Mat(N.Mats[k])) BindMaterial(k, MI);
			}
			const bool bWire = Bool(O, TEXT("wire"));
			// Exported LineSegments are crossed raster ribbons, not solid cable geometry.
			// Keep their view representation out of RT effects; native cable volumes retain RT.
			if (bWire && Str(O, TEXT("type")) == TEXT("LineSegments")) M->SetVisibleInRayTracing(false);
			M->SetCastShadow(!bWire && !bShader);
			M->SetEmissiveLightSource(N.Mats.ContainsByPredicate([&](int32 Id) { return EmissiveMats.Contains(Id); }));
			M->SetCollisionEnabled(bWire ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
			M->SetCollisionResponseToAllChannels(ECR_Ignore);
			M->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			if (ItemOfNode[i] >= 0) M->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
			// the instances and their colours go in before the component is registered, so its
			// render data is made with them
			if (N.bInstanced)
			{
				UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(M);
				const TArray<TSharedPtr<FJsonValue>>& Inst = Arr(O, TEXT("inst"));
				const TArray<TSharedPtr<FJsonValue>>& IC = Arr(O, TEXT("instColor"));
				if (IC.Num() > 0) I->NumCustomDataFloats = 3;
				for (int32 k = 0; k < Inst.Num(); ++k)
				{
					double E[16];
					Mat16(Inst[k]->AsArray(), E);
					I->AddInstance(MatToUE(E), false);
				}
				if (IC.Num() > 0)
				{
					for (int32 k = 0; k < Inst.Num(); ++k)
					{
						TArray<float> Cd;
						for (int32 c = 0; c < 3; ++c) Cd.Add(IC.IsValidIndex(k * 3 + c) ? float(IC[k * 3 + c]->AsNumber()) : 1.f);
						I->SetCustomData(k, Cd, false);
					}
					for (int32 k = 0; k < N.Mats.Num(); ++k)
					{
						if (UMaterialInterface* MI = Mat(N.Mats[k]))
						{
							// made from the material asset, with the flood's values copied over (a
							// dynamic instance of a dynamic instance did not take the instance colours)
							UMaterialInstanceDynamic* Src = Cast<UMaterialInstanceDynamic>(MI);
							UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Src ? Src->Parent.Get() : MI, this);
							if (Src) D->CopyParameterOverrides(Src);
							if (const int32* Fs = MatFloodSet.Find(N.Mats[k])) FloodMids.FindOrAdd(*Fs).Add(D);
							D->SetScalarParameterValue(TEXT("UseInstanceColor"), 1.f);
							BindMaterial(k, D);
							KeepMids.Add(D);
						}
					}
				}
			}
			for (const int32 Mi : N.Mats)
			{
				if (const int32* St = Unfogged.Find(Mi))
				{
					M->SetRenderCustomDepth(true);
					M->SetCustomDepthStencilValue(*St);
				}
			}
			M->RegisterComponent();
			// shader materials are drawn by other means (sky picture, lights); hidden proxies only collide
			if (bShader || bHidden) M->SetHiddenInGame(true);
			// GAZE-HIDDEN-20261203: a hidden look or pick proxy (an invisible material on a node under a "look:" node, or an item's node):
			// S47Gaze's sight line looks past it (s47.gaze.SkipHidden); every other hidden part keeps stopping it
			if (bHidden)
			{
				bool bLook = ItemOfNode[i] >= 0;
				for (int32 Up = i, Steps = 0; !bLook && Up >= 0 && Steps < 64; Up = Nodes[Up].Parent, ++Steps) bLook = Nodes[Up].Name.StartsWith(TEXT("look:"));
				if (bLook) M->ComponentTags.AddUnique(S47Gaze::LookProxyTag);
			}
			CompNode.Add(M, i);
			C = M;
			++Built;
		}
		else
		{
			C = NewObject<USceneComponent>(this, *FString::Printf(TEXT("N%d"), i));
			C->SetMobility(EComponentMobility::Movable);
			C->SetupAttachment(Parent);
			C->SetRelativeTransform(MatToUE(N.Local));
			C->RegisterComponent();
			// glow points (GlowPoints): a billboard each, of the point's size in metres. A GlowPoints of
			// the web version (its points have aBlink, export.js) is built also when it is hidden at the
			// export (a lamp that comes on later, the far lights); with it, its blinks (S47Glow.h)
			const TArray<TSharedPtr<FJsonValue>>& Pts = Arr(O, TEXT("points"));
			const TArray<TSharedPtr<FJsonValue>>& Bl = Arr(O, TEXT("blink"));
			// every points node's points kept as they are (the sky's stars, S47Sky; the life in the night)
			if (Pts.Num() > 0)
			{
				TArray<float>& Raw7 = PointsRaw.Add(i);
				Raw7.Reserve(Pts.Num() * 7);
				for (const TSharedPtr<FJsonValue>& PV : Pts)
				{
					const TArray<TSharedPtr<FJsonValue>>& P = PV->AsArray();
					for (int32 c = 0; c < 7; ++c) Raw7.Add(P.IsValidIndex(c) ? float(P[c]->AsNumber()) : 0.f);
				}
				const TArray<TSharedPtr<FJsonValue>>& Ph = Arr(O, TEXT("ph"));
				if (Ph.Num() > 0) { TArray<float>& Q = PointsPh.Add(i); for (const TSharedPtr<FJsonValue>& V : Ph) Q.Add(float(V->AsNumber())); }
			}
			const bool bGlowPoints = Bl.Num() >= Pts.Num() * 2 && Pts.Num() > 0;
			if (Pts.Num() > 0 && (bGlowPoints || (Pts.Num() < 2000 && N.bVis)) && !bSky && GlowBase)
			{
				TSharedPtr<FS47GlowPoints> G = MakeShared<FS47GlowPoints>();
				G->Node = i;
				for (int32 k = 0; k < Pts.Num(); ++k)
				{
					const TArray<TSharedPtr<FJsonValue>>& P = Pts[k]->AsArray();
					if (P.Num() < 7) continue;
					UMaterialBillboardComponent* B = NewObject<UMaterialBillboardComponent>(this);
					B->SetupAttachment(C);
					B->SetRelativeLocation(ToUE(P[0]->AsNumber(), P[1]->AsNumber(), P[2]->AsNumber()));
					UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(GlowBase, this);
					D->SetVectorParameterValue(TEXT("Color"), FLinearColor(P[3]->AsNumber(), P[4]->AsNumber(), P[5]->AsNumber()));
					KeepMids.Add(D);
					// aSize is the sprite's width in metres; the element's size is half of it each way
					const float Size = float(P[6]->AsNumber() * 50.0);
					B->AddElement(D, nullptr, false, Size, Size, nullptr);
					B->RegisterComponent();
					G->Bill.Add(B); G->Mid.Add(D);
					G->Pos.Add(FVector(P[0]->AsNumber(), P[1]->AsNumber(), P[2]->AsNumber()));
					G->Col.Add(FLinearColor(P[3]->AsNumber(), P[4]->AsNumber(), P[5]->AsNumber()));
					G->Size.Add(float(P[6]->AsNumber()));
					G->Blink.Add(bGlowPoints ? FVector2D(Bl[k * 2]->AsNumber(), Bl[k * 2 + 1]->AsNumber()) : FVector2D::ZeroVector);
				}
				Glows.Add(i, G);
			}
		}
		N.Comp = C;
	}
	// the sky and the backdrop are the sky picture now
	if (SkyRoot >= 0) SetVisible(SkyRoot, false);
	if (BackRoot >= 0) SetVisible(BackRoot, false);
	for (int32 i = 0; i < Nodes.Num(); ++i) if (Nodes[i].Parent < 0) ApplyVisibility(i, true);
	UE_LOG(LogS47Web, Display, TEXT("S47: web world built, %d meshes, %d missing"), Built, Missing);

	BuildLights(Arr(J, TEXT("lights")));
	// the control room's lights by role (ControlRoom.ts this.lights)
	const TSharedPtr<FJsonObject>* RL = nullptr;
	if (J->TryGetObjectField(TEXT("roomLights"), RL))
	{
		for (const TSharedPtr<FJsonValue>& U : Arr(*RL, TEXT("ceiling")))
			if (UPointLightComponent* P = Cast<UPointLightComponent>(LightByUuid(U->AsString()))) { CeilingLights.Add(P); CeilingBase.Add(P->Intensity); }
		for (const TSharedPtr<FJsonValue>& U : Arr(*RL, TEXT("lamps")))
			if (UPointLightComponent* P = Cast<UPointLightComponent>(LightByUuid(U->AsString()))) { LampLights.Add(P); LampBase.Add(P->Intensity); }
		CrtLight = Cast<UPointLightComponent>(LightByUuid(Str(*RL, TEXT("crt"))));
	}
	UE_LOG(LogS47Web, Display, TEXT("S47: room lights %d ceiling, %d lamps, CRT %s"), CeilingLights.Num(), LampLights.Num(), CrtLight.IsValid() ? TEXT("yes") : TEXT("no"));
	return true;
}

void AS47Web::BuildLights(const TArray<TSharedPtr<FJsonValue>>& JL)
{
	USceneComponent* Root = GetRootComponent();
	for (const TSharedPtr<FJsonValue>& V : JL)
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		const FString Type = Str(O, TEXT("type"));
		const int32 Parent = int32(Num(O, TEXT("parent"), -1));
		const FString* Ar = Parent >= 0 && Nodes.IsValidIndex(Parent) ? RootArea.Find(Nodes[Parent].Root) : nullptr;
		const FString Area = Ar ? *Ar : TEXT("global");
		const TArray<TSharedPtr<FJsonValue>>& P = Arr(O, TEXT("pos"));
		const FVector Pos = P.Num() == 3 ? FVector(P[0]->AsNumber(), P[1]->AsNumber(), P[2]->AsNumber()) : FVector::ZeroVector;
		const FLinearColor C = Col(Arr(O, TEXT("color")));
		const float I = float(Num(O, TEXT("intensity"), 1));
		const FString Uuid = Str(O, TEXT("uuid"));
		if (Type == TEXT("HemisphereLight"))
		{
			Hemis.Add(Area, { C, Col(Arr(O, TEXT("ground"))), I });
			continue;
		}
		if (Type == TEXT("PointLight"))
		{
			UPointLightComponent* L = NewObject<UPointLightComponent>(this);
			L->SetupAttachment(Root);
			L->SetWorldLocation(ToUE(Pos));
			L->SetMobility(EComponentMobility::Movable);
			L->SetIntensityUnits(ELightUnits::Candelas);
			L->SetIntensity(I * 1.5f);
			L->SetLightColor(C);
			const double D = Num(O, TEXT("distance"), 0);
			L->SetAttenuationRadius(float(D > 0 ? D * 100.0 : 3000.0));
			L->SetSourceRadius(8.f);
			L->SetCastShadows(true);
			L->SetCastVolumetricShadow(true);
			L->SetVolumetricScatteringIntensity(0.35f);
			L->SetVisibility(Bool(O, TEXT("vis"), true));
			L->RegisterComponent();
			Lights.Add({ L, Area, I, Uuid });
		}
		else if (Type == TEXT("DirectionalLight"))
		{
			const TArray<TSharedPtr<FJsonValue>>& Tg = Arr(O, TEXT("target"));
			const FVector To = Tg.Num() == 3 ? FVector(Tg[0]->AsNumber(), Tg[1]->AsNumber(), Tg[2]->AsNumber()) : FVector::ZeroVector;
			UDirectionalLightComponent* L = NewObject<UDirectionalLightComponent>(this);
			L->SetupAttachment(Root);
			L->SetWorldRotation(DirToUE(To - Pos).Rotation());
			L->SetMobility(EComponentMobility::Movable);
			L->SetIntensity(I);
			L->SetLightColor(C);
			L->SetCastShadows(true);
			L->LightSourceAngle = 1.2f;
			L->SetAtmosphereSunLight(false);
			L->RegisterComponent();
			Lights.Add({ L, Area, I, Uuid, DirToUE(To - Pos).Rotation().Quaternion(), C });
		}
	}
}

ULightComponent* AS47Web::LightByUuid(const FString& Uuid) const
{
	for (const FLightRef& L : Lights) if (L.Uuid == Uuid && L.L.IsValid()) return L.L.Get();
	return nullptr;
}

void AS47Web::BuildRoom()
{
	// The CRTs: their canvases become render targets the HUD draws into.
	static const TCHAR* Names[4] = { TEXT("crtLeft"), TEXT("crtCenter"), TEXT("crtRight"), TEXT("crtOps") };
	UMaterialInterface* Unlit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Opaque.M_Web_Unlit_Opaque"));
	for (int32 s = 0; s < 4; ++s)
	{
		UTextureRenderTarget2D* RT = NewObject<UTextureRenderTarget2D>(this);
		RT->ClearColor = FLinearColor(0.002f, 0.008f, 0.003f);
		RT->InitCustomFormat(CrtW, CrtH, PF_B8G8R8A8, false);
		RT->UpdateResourceImmediate(true);
		CrtTargets.Add(RT);
		CrtOn.Add(false);
		CrtMat[s] = HandleMat(FString::Printf(TEXT("room.%s.tex"), Names[s]));
		if (CrtMat[s] < 0) CrtMat[s] = HandleMat(FString::Printf(TEXT("room.%s.mat"), Names[s]));
		UMaterialInterface* Base = Mat(CrtMat[s]) ? Mat(CrtMat[s]) : Unlit;
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Base ? Base : Unlit, this);
		D->SetScalarParameterValue(TEXT("UseMap"), 1.f);
		D->SetTextureParameterValue(TEXT("Map"), RT);
		// the canvas is uploaded flipped in three (flipY) and the exported pictures are stored so;
		// the render target is not, so its rows run the other way
		D->SetVectorParameterValue(TEXT("MapU"), FLinearColor(1, 0, 0, 0));
		D->SetVectorParameterValue(TEXT("MapV"), FLinearColor(0, -1, 1, 0));
		D->SetVectorParameterValue(TEXT("Color"), Hex(0x0d1410));
		CrtMids.Add(D);
	}
	UpdateCrtMaterials();
	LeverNode = Handle(TEXT("room.lever"));
	LedNode = Handle(TEXT("room.leds"));
	PaperNode = Handle(TEXT("room.printerPaper"));
	HandsetNode = Handle(TEXT("room.handset"));
	MugNode = Handle(TEXT("room.mug"));
	CoffeeNode = Handle(TEXT("room.coffee"));
	JacketNode = Handle(TEXT("room.objs.jacket"));
	HandH = Handle(TEXT("room.clockHands.h")); HandM = Handle(TEXT("room.clockHands.m")); HandS = Handle(TEXT("room.clockHands.s"));
	for (int32 k = 0; k < 8; ++k) { const int32 T = Handle(FString::Printf(TEXT("room.tubes[%d]"), k)); if (T >= 0) { TubeNodes.Add(T); TubePowered.Add(true); } }
	if (MugNode >= 0) MugHome = Nodes[MugNode].P;
	if (CoffeeNode >= 0) CoffeeY = Nodes[CoffeeNode].P.Y;
	// the room's lights by role (ControlRoom.ts this.lights)
	FString Path = FPaths::ProjectContentDir() / TEXT("WebData/manifest.json");
	(void)Path;
	BuildIndicatorLighting();
}

void AS47Web::UpdateCrtMaterials()
{
	// every slot drawn with a CRT's material gets that screen's render target material
	for (FS47WebNode& N : Nodes)
	{
		UStaticMeshComponent* M = Cast<UStaticMeshComponent>(N.Comp.Get());
		if (!M) continue;
		for (int32 k = 0; k < N.Mats.Num(); ++k)
		{
			for (int32 s = 0; s < 4; ++s)
			{
				if (CrtMat[s] >= 0 && N.Mats[k] == CrtMat[s] && CrtMids.IsValidIndex(s))
				{
					if (N.Mats.Num() == 1) for (int32 Slot = 0; Slot < M->GetNumMaterials(); ++Slot) M->SetMaterial(Slot, CrtMids[s]);
					else M->SetMaterialByName(FName(*FString::Printf(TEXT("slot%d"), k)), CrtMids[s]);
				}
			}
		}
	}
}

// The saved point uses the interior's own UE coordinates, not the exterior facade.
// Only slide along the wall. At scale .92 the bed extends 98.348 cm either side,
// between the nightstand pull (6.7 cm) and the opposite skirting (217 cm).
static bool ApplyRoom6BedPlacement(AS47Web& Web, ULevel& Level)
{
	static const FName Tag(TEXT("S47Placement.Room6Bed"));
	const AActor* Marker = nullptr;
	for (AActor* A : Level.Actors)
	{
		if (!IsValid(A) || !A->ActorHasTag(Tag)) continue;
		if (Marker || A->Tags.Num() != 1 || A->GetClass() != ATargetPoint::StaticClass()
			|| A->GetLevel() != &Level || A->GetAttachParentActor() || A->IsEditorOnly() || !A->IsHidden() || A->GetActorEnableCollision()
			|| !A->GetRootComponent() || A->GetRootComponent()->IsEditorOnly()
			|| A->GetRootComponent()->GetClass() != USceneComponent::StaticClass()
			|| A->FindComponentByClass<UStaticMeshComponent>()) return false;
		Marker = A;
	}
	if (!Marker) return true; // Older maps keep their original walk and model.
	const FTransform Pose = Marker->GetActorTransform();
	const double X = Pose.GetLocation().X;
	if (Pose.ContainsNaN() || X < 108. || X > 115. || !Pose.Equals(FTransform(FVector(X, -800176., 0.)), .0001)) return false;

	FS47Obj Bed = Web.Obj(TEXT("world.room6.objs.bed"));
	FS47Obj Proxy = Web.Obj(TEXT("world.room6.proxies.bed"));
	if (!Bed || !Proxy || !Bed.Position().Equals(FVector(1.12, 0, -1.56), .0001)
		|| !Proxy.Position().Equals(FVector(1.12, .43, -1.56), .0001)) return false;
	const auto* Root = Web.Node(Bed.I);
	const auto* Hit = Web.Node(Proxy.I);
	if (!Root->Comp.IsValid() || !Hit->Comp.IsValid() || !Root->Comp->IsRegistered() || !Hit->Comp->IsRegistered()
		|| Root->Comp->GetMobility() != EComponentMobility::Movable || Hit->Comp->GetMobility() != EComponentMobility::Movable
		|| !Web.WorldUE(Bed.I).Equals(FVector(112,-800156,0), .01)
		|| !Web.WorldUE(Proxy.I).Equals(FVector(112,-800156,43), .01)) return false;

	// AS47Props attaches the optional replacement to the same parent. The four
	// original leaves still participate in traces. Never modify a child alone.
	int32 Leaves = 0, Models = 0, Hidden = 0;
	for (int32 I : Root->Children)
	{
		const auto* N = Web.Node(I);
		const auto* C = N ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
		if (!C || !C->IsRegistered() || !C->GetStaticMesh() || C->GetAttachParent() != Root->Comp.Get()) return false;
		// Check live bounds too, especially when only the four original meshes exist.
		if (!C->bHiddenInGame)
		{
			const FBox Box = C->GetStaticMesh()->GetBoundingBox().TransformBy(C->GetComponentTransform());
			if (!Box.IsValid || Box.Min.ContainsNaN() || Box.Max.ContainsNaN()
				|| Box.Min.X + X - 112. <= 6.7 || Box.Max.X + X - 112. >= 217.) return false;
		}
		if (N->Name == TEXT("prop:bed"))
		{
			if (++Models != 1 || C->bHiddenInGame || C->GetStaticMesh()->GetPathName() != TEXT("/Game/Free/Motel/motel_bed/StaticMeshes/motel_bed.motel_bed")
				|| !C->GetComponentTransform().Equals(FTransform(FQuat::Identity, FVector(112,-800176,0), FVector(.92)), .001)) return false;
		}
		else
		{
			if (N->Geo < 1129 || N->Geo > 1132) return false;
			Leaves |= 1 << (N->Geo - 1129);
			if (C->bHiddenInGame) ++Hidden;
		}
	}
	if (Leaves != 15 || Root->Children.Num() != 4 + Models || Hidden != Models * 4) return false;
	const double DX = (X - 112.) * .01;
	FS47Rect* Block = nullptr;
	for (FS47Rect& B : Web.CollidersMutable(TEXT("room6")))
	{
		if (FMath::Abs(B.MinX - .15) < .0001 && FMath::Abs(B.MaxX - 2.12) < .0001
			&& FMath::Abs(B.MinZ + 8002.98) < .0001 && FMath::Abs(B.MaxZ + 8000.38) < .0001)
		{
			if (Block || !B.bEnabled) return false;
			Block = &B;
		}
		else if (B.bEnabled && B.MaxX > .15 + DX && B.MinX < 2.12 + DX
			&& B.MinZ < -8000.3801 && B.MaxZ > -8002.9799) return false;
	}
	if (!Block) return false;
	// PlaceRoom6Cards uses the bed proxy on the first visit, after this one-time binding.
	Bed.SetX(X * .01);
	Proxy.SetX(X * .01);
	Block->MinX += DX;
	Block->MaxX += DX;
	UE_LOG(LogS47Web, Display, TEXT("S47 Room6Bed placement xcm=%.4f block=%.4f..%.4f model=%d"), X, Block->MinX, Block->MaxX, Models);
	return true;
}

// S-03 ownership. The four originals contain the OTHER 26 cabinets too.
// Prepare the body and leaf hidden, validate the complete set, then publish as one
// unit on this Web. No shared-manifest writes, level edits or global state.
static bool TryS03Web(AS47Web& W, int32& BodyIndex, int32& LidIndex, const FVector& Offset)
{
	const FS47WebNode* Group = W.Node(773);
	USceneComponent* Root773 = Group ? Group->Comp.Get() : nullptr;
	if (!Root773 || !Root773->IsRegistered() || Root773->GetOwner()!=&W || Group->Parent!=772
		|| !Root773->GetComponentTransform().Equals(FTransform::Identity,.0001)
		|| W.DishId(2)!=TEXT("S-03") || W.Handle(TEXT("world.field.cabinets[2].proxy"))!=812
		|| W.Handle(TEXT("world.field.cabinets[2].mast"))!=813) return false;
	UStaticMeshComponent* Source[4]{};
	UStaticMesh* Original[4]{};
	UStaticMesh* Trimmed[4]{};
	UMaterialInterface* Slot[4]{};
	constexpr int32 Ids[]={6,354,355,21};
	for(int32 K=0;K<4;++K)
	{
		const FS47WebNode* N=W.Node(802+K);
		auto* C=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
		if (!C || !C->IsRegistered() || C->GetOwner()!=&W || C->GetAttachParent()!=Root773 || N->Parent!=773
			|| N->Geo!=533+K || N->Mats.Num()!=1 || N->Mats[0]!=Ids[K] || !N->bVis || C->bHiddenInGame
			|| !C->GetRelativeTransform().Equals(FTransform::Identity,.0001)
			|| !C->GetStaticMesh() || C->GetStaticMesh()->GetPathName()!=FString::Printf(TEXT("/Game/Web/Geo/geo_004/StaticMeshes/g%d.g%d"),533+K,533+K)
			|| C->GetNumMaterials()!=1 || !C->GetMaterial(0) || !W.UsableAt(C).IsEmpty()
			|| C->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly || C->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block
			|| C->GetCollisionResponseToChannel(ECC_GameTraceChannel1)!=ECR_Ignore) return false;
		Source[K]=C; Original[K]=C->GetStaticMesh(); Slot[K]=C->GetMaterial(0);
		Trimmed[K]=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/ArrayCabinet/StaticMeshes/g%d.g%d"),533+K,533+K));
		if (!Trimmed[K] || Trimmed[K]->GetStaticMaterials().Num()!=1) return false;
	}
	auto* BodyMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/ArrayCabinet/StaticMeshes/SM_S03CabinetBody.SM_S03CabinetBody"));
	auto* DoorMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/ArrayCabinet/StaticMeshes/SM_S03CabinetDoor.SM_S03CabinetDoor"));
	if (!BodyMesh || !DoorMesh || BodyMesh->GetStaticMaterials().Num()!=3 || DoorMesh->GetStaticMaterials().Num()!=2) return false;
	auto Make=[&](const TCHAR* Id,UStaticMesh* Asset,const FVector& Pos,const TArray<int32>& Slots)
	{
		auto* C=NewObject<UStaticMeshComponent>(&W,Id);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(Root773);
		C->SetStaticMesh(Asset);
		for(int32 K=0;K<Slots.Num();++K) C->SetMaterial(K,Slot[Slots[K]]);
		C->SetRelativeLocation(S47Three::ToUE(Pos+Offset));
		C->SetVisibility(false);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->RegisterComponent();
		return C;
	};
	auto* Body=Make(TEXT("WebS03Body"),BodyMesh,FVector::ZeroVector,{0,1,3});
	auto* Lid=Make(TEXT("WebS03Door"),DoorMesh,FVector(4.647,-.01,-39.72),{1,2});
	int32 Changed=0;
	if (Body->IsRegistered() && Lid->IsRegistered() && Body->GetStaticMesh()==BodyMesh && Lid->GetStaticMesh()==DoorMesh
		&& Body->GetComponentLocation().Equals(S47Three::ToUE(Offset),.001)
		&& Lid->GetComponentLocation().Equals(S47Three::ToUE(FVector(4.647,-.01,-39.72)+Offset),.001))
	{
		for(;Changed<4;++Changed)
		{
			auto* C=Source[Changed];
			if (!C->SetStaticMesh(Trimmed[Changed])) break;
			C->SetMaterial(0,Slot[Changed]);
		}
	}
	if (Changed!=4)
	{
		for(int32 K=0;K<Changed;++K)
		{
			Source[K]->SetStaticMesh(Original[K]);
			Source[K]->SetMaterial(0,Slot[K]);
			ensureAlways(Source[K]->GetStaticMesh()==Original[K]);
		}
		Body->DestroyComponent(); Lid->DestroyComponent();
		return false;
	}
	// AdoptNode may reallocate Nodes. Group is never dereferenced after this point.
	BodyIndex=W.AdoptNode(Body,773,TEXT("WebS03Body"));
	LidIndex=W.AdoptNode(Lid,773,TEXT("WebS03Door"));
	return true;
}

// County E contains editor previews of the four articulated parts per pad.
// The runtime rig owns motion, trace collision, beacons and service controls.
// Validate the entire replacement before hiding anything in the game world.
static bool BindCountyArray(AS47Web& Web)
{
	UWorld* Scene = Web.GetWorld();
	if (!Scene || !Scene->IsGameWorld() || !Scene->PersistentLevel || Web.DishCount() != 27) return false;
	TArray<UPrimitiveComponent*> Parts;
	Web.DishComponents(Parts);
	const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("S47LegacyArray"));
	if (bLegacy ? Parts.Num() != 9 : (Parts.Num() != 4 && Parts.Num() != 3)) return false;
	TMap<FName, AStaticMeshActor*> Preview;
	for (AActor* Actor : Scene->PersistentLevel->Actors)
	{
		if (!IsValid(Actor)) continue;
		for (FName Tag : Actor->Tags)
		{
			if (!Tag.ToString().StartsWith(TEXT("Caliche6B.Array."))) continue;
			auto* Mesh = Cast<AStaticMeshActor>(Actor);
			if (!Mesh || Mesh->GetLevel() != Scene->PersistentLevel || Preview.Contains(Tag)) return false;
			Preview.Add(Tag, Mesh);
		}
	}
	if (Preview.Num() != 108) return false;
	// A different dish size or the original rig can use a different number
	// of parts and pivots. Validate the active instance groups in every case.
	const bool bStandard = Web.DishRig().bHuman && FMath::IsNearlyEqual(Web.DishRig().MeshScale, 15. / 3.4, .0001);
	TMap<FString, UInstancedStaticMeshComponent*> LiveParts;
	for (UPrimitiveComponent* Part : Parts)
	{
		auto* Live = Cast<UInstancedStaticMeshComponent>(Part);
		if (!Live || !Live->IsRegistered() || !Live->GetStaticMesh() || Live->GetInstanceCount() != 27
			|| Live->GetOwner() != &Web || !Live->IsVisible() || Live->bHiddenInGame) return false;
		if (!bStandard) continue;
		FString Role = Live->GetStaticMesh()->GetName();
		if (!Role.RemoveFromStart(TEXT("SM_AnyDish_")) || LiveParts.Contains(Role)) return false;
		LiveParts.Add(Role, Live);
	}
	int32 Visible = 0, Blocking = 0;
	TSet<AActor*> Matched;
	for (int32 I = 0; I < 27; ++I)
	{
		for (const TCHAR* Role : {TEXT("Base"), TEXT("Azimuth"), TEXT("Elevation"), TEXT("Dish")})
		{
			const FString Key = Web.DishId(I) + TEXT(".") + Role;
			auto* Actor = Preview.FindRef(FName(*(TEXT("Caliche6B.Array.") + Key)));
			if (!Actor || Matched.Contains(Actor) || !Actor->ActorHasTag(FName(*(TEXT("S47Pilot.Pilot.") + Key)))) return false;
			const auto* Mesh = Actor->GetStaticMeshComponent();
			const FString Expected = FString::Printf(TEXT("/Game/RadioArray/AnyDish15/SM_AnyDish_%s.SM_AnyDish_%s"),Role,Role);
			if (!Mesh || !Mesh->GetStaticMesh() || Mesh->GetStaticMesh()->GetPathName() != Expected) return false;
			if (bStandard)
			{
				auto* Live = LiveParts.FindRef(Role);
				FTransform Pose;
				if (!Live || Live->GetStaticMesh() != Mesh->GetStaticMesh() || !Live->GetInstanceTransform(I, Pose, true)
					|| !Pose.IsValid() || !Pose.GetLocation().Equals(Mesh->GetComponentLocation(), .2)
					|| (FCString::Strcmp(Role,TEXT("Base")) == 0 && !Pose.GetRotation().Equals(Mesh->GetComponentQuat(), .0001))
					|| !Pose.GetScale3D().Equals(Mesh->GetComponentScale(), .0001))
				{
					UE_LOG(LogS47Web, Error, TEXT("S47 County pivot %s: live %s preview %s"), *Key, *Pose.ToString(), *Mesh->GetComponentTransform().ToString());
					return false;
				}
				for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
					if (Mesh->GetMaterial(Slot) != Live->GetMaterial(Slot)) return false;
			}
			if (!Actor->IsHidden() && Mesh->IsVisible() && !Mesh->bHiddenInGame) ++Visible;
			if (Mesh->GetCollisionEnabled() != ECollisionEnabled::NoCollision) ++Blocking;
			Matched.Add(Actor);
		}
	}
	// On reload UE restores the mesh's BlockAll profile. An invisible dish
	// must never intercept a photo trace after the live reflector has turned.
	for (AActor* Actor : Matched)
	{
		Actor->SetActorEnableCollision(false);
		Actor->SetActorHiddenInGame(true);
	}
	UE_LOG(LogS47Web, Display, TEXT("S47 County rig: visible previews before=%d collision before=%d hidden=%d live=27x%d standard=%d"),
		Visible, Blocking, Matched.Num(), Parts.Num(), int32(bStandard));
	return true;
}

void AS47Web::BeginPlay()
{
	Super::BeginPlay();
	FS47WorldLayer::FlushRetired(GetWorld());
	S47Startup::Mark(TEXT("Web:753 Super::BeginPlay()")); // LAG-STARTUP-20261126 (log only)
	// Everything below is placed and checked against the flat land; Freeform's relief goes on after the mode is chosen.
	S47Relief::SetActive(false);
	S47Startup::Mark(TEXT("Web:755 S47Relief::SetActive(false)")); // LAG-STARTUP-20261126 (log only)
	FParse::Value(FCommandLine::Get(), TEXT("S47Exposure="), ExposureOffset);
	S47Startup::Mark(TEXT("Web:756 FParse::Value(FCommandLine::Get(), TEXT(), ExposureOffset)")); // LAG-STARTUP-20261126 (log only)
	bLoaded = Load();
	S47Startup::Mark(TEXT("Web:757 bLoaded = Load()")); // LAG-STARTUP-20261126 (log only)
	if (!bLoaded) return;
	S47Startup::Mark(TEXT("Web:758 if (bLoaded) return")); // LAG-STARTUP-20261126 (log only)
	BuildRoom();
	S47Startup::Mark(TEXT("Web:759 BuildRoom()")); // LAG-STARTUP-20261126 (log only)
	BuildRetroProps();
	S47Startup::Mark(TEXT("Web:760 BuildRetroProps()")); // LAG-STARTUP-20261126 (log only)
	// Resolve the actual layer (borrowed, PIE or owned) once per Web. Its marker is
	// read-only. Do not assume a level instance has its source package name.
	// The County town is split into two owners. The legacy mask would hide and
	// detach the live radio and service-station parts as unclaimed geometry.
	const bool bCounty = S47CountyMap::IsCountyE(GetWorld());
	if (!bCounty)
	{
		TownLevel = MakeShared<FS47TownLevel>();
		TownLevel->Load(GetWorld());
	}
	else
	{
		CountyRadio = MakeShared<FS47TownLevel>();
		CountyFuel = MakeShared<FS47TownLevel>();
		CountyRadio->BindCountyLights(GetWorld(), false);
		CountyFuel->BindCountyLights(GetWorld(), true);
	}
	SaroLayer = MakeShared<FS47WorldLayer>();
	SaroLayer->Load(GetWorld(), TEXT("SARO_Observatory"));
	ULevel* const SaroMountLevel=SaroLayer->Get();
	const FName Role(TEXT("S47Mount.S03"));
	const FName HostTag(TEXT("S47SaroPart.saro:v2:exteriorArch"));
	const FName MountName(TEXT("S03Assembly"));
	bool HasS03Mount=false;
	if(IsValid(SaroMountLevel))
	{
		for(AActor* A:SaroMountLevel->Actors)
		{
			if(!IsValid(A))continue;
			if(A->ActorHasTag(Role)||!A->GetComponentsByTag(UActorComponent::StaticClass(),Role).IsEmpty())
			{HasS03Mount=true;break;}
			if(A->ActorHasTag(HostTag))
				for(auto* Child:A->GetComponents())
					if(IsValid(Child)&&Child->GetFName()==MountName)HasS03Mount=true;
		}
	}
	const auto SplitS03=[&](const FVector& Offset) -> bool
	{
		int32 BodyIndex=INDEX_NONE,LidIndex=INDEX_NONE;
		if(HasPath(TEXT("s47.web.s03.body"))||HasPath(TEXT("s47.web.s03.door"))
			||!TryS03Web(*this,BodyIndex,LidIndex,Offset))return false;
		Handles.Add(TEXT("s47.web.s03.body"),BodyIndex);
		Handles.Add(TEXT("s47.web.s03.door"),LidIndex);
		UE_LOG(LogS47Web,Display,TEXT("S47 S03Web ready web=%s body=%d door=%d"),*GetName(),BodyIndex,LidIndex);
		return true;
	};
	// The other dishes have fixed, merged service cabinets and concrete pads.
	// Move only the assembly on each pad. Stage the entire set before publishing.
	struct FPadEdit
	{
		int32 Index, Look, Mast;
		FVector Delta;
		FS47Rect* Base;
		TArray<FS47Area*> Aliases;
	};
	TArray<FPadEdit> PadEdits;
	auto BindPads = [&](bool Legacy) -> bool
	{
		if (!IsValid(SaroMountLevel)) return true;
		auto* Walk = Walks.Find(TEXT("saro"));
		TMap<FName,int32> Roles, Names;
		for (int32 I=0; I<27; ++I)
		{
			if (I==2) continue; // S-03 has its own articulated cabinet, below.
			Roles.Add(FName(*FString::Printf(TEXT("S47Mount.S%02d"),I+1)),I);
			Names.Add(FName(*FString::Printf(TEXT("S%02dAssembly"),I+1)),I);
		}
		TSet<int32> Seen;
		int32 Hosts=0;
		for (AActor* A : SaroMountLevel->Actors)
		{
			if (!IsValid(A)) continue;
			const bool Host=A->ActorHasTag(HostTag);
			if (Host) ++Hosts;
			for (FName Tag : A->Tags) if (Roles.Contains(Tag)) return false;
			for (auto* Component : A->GetComponents())
			{
				if (!IsValid(Component)) continue;
				const int32* Idx=Names.Find(Component->GetFName());
				const int32* Tagged=nullptr;
				for (FName Tag : Component->ComponentTags)
					if (Roles.Contains(Tag)) Tagged=Roles.Find(Tag);
				if (!Idx && !Tagged) continue;
				auto* C=Cast<USceneComponent>(Component);
				auto* Arch=Cast<UStaticMeshComponent>(A->GetRootComponent());
				if (!Host || !Idx || !Tagged || *Idx!=*Tagged || Seen.Contains(*Idx) || !Walk
					|| A->Tags.Num()!=1 || A->GetClass()!=AStaticMeshActor::StaticClass() || A->IsEditorOnly()
#if WITH_EDITOR
					|| A->GetActorGuid().ToString()!=TEXT("01A26AB18DBD7082910FB58334EE3C90")
#endif
					|| !Arch || !Arch->GetStaticMesh() || Arch->GetAttachParent() || !Arch->IsRegistered()
					|| Arch->GetStaticMesh()->GetPathName()!=TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_ExteriorArch.SM_SaroV2_ExteriorArch")
					|| !Arch->GetComponentTransform().Equals(FTransform::Identity,.00001)
					|| !C || C->GetClass()!=USceneComponent::StaticClass() || C->GetOwner()!=A || C->GetAttachParent()!=Arch
					|| C->ComponentTags.Num()!=1 || C->IsEditorOnly() || !C->IsRegistered() || !C->GetVisibleFlag()
					|| C->bHiddenInGame || !C->GetAttachSocketName().IsNone() || C->IsUsingAbsoluteLocation()
					|| C->IsUsingAbsoluteScale() || C->IsUsingAbsoluteRotation() || C->GetComponentTransform().ContainsNaN()) return false;
				const int32 I=*Idx;
				Seen.Add(I);
				if (Dishes.Num()!=27 || DishId(I)!=FString::Printf(TEXT("S-%02d"),I+1)) return false;
				const FVector At=C->GetRelativeLocation();
				const FVector Original(DishX(I),0,DishZ(I));
				const FVector Delta(At.X*.01-Original.X,0,At.Y*.01-Original.Z);
				const FTransform Expected(FVector(At.X,At.Y,0));
				if (FMath::Abs(At.X-Original.X*100)>50 || FMath::Abs(At.Y-Original.Z*100)>50
					|| !C->GetComponentTransform().Equals(Expected,.00001) || !C->GetRelativeTransform().Equals(Expected,.00001)) return false;
				if (Delta.IsNearlyZero(1.e-8)) continue;
				const int32 Look=40+3*I, Mast=809+2*I;
				for (int32 N : {Look,Mast})
				{
					const auto* Part=Node(N);
					const auto* Comp=Part?Part->Comp.Get():nullptr;
					const FString Key=(N==Look?TEXT("look:"):TEXT("mast:"))+DishId(I);
					const FVector Start=Original+FVector(0,N==Look?0.:4.9,0);
					const int32* Entry=NodeItem.Find(N);
					if (!Comp || !Comp->IsRegistered() || Comp->GetMobility()!=EComponentMobility::Movable
						|| Part->Parent!=(N==Look?6:772) || Part->Name!=Key || !Part->P.Equals(Start,.00001)
						|| !WorldThree(N).Equals(Start,.00001) || !Entry || !ItemList.IsValidIndex(*Entry)
						|| ItemList[*Entry].Id!=Key || !ItemList[*Entry].bBox || ItemList[*Entry].Node!=N) return false;
				}
				if (!Walk->Value.IsValidIndex(109+I)) return false;
				auto& Base=Walk->Value[109+I];
				if (!Base.bEnabled || !Base.Id.IsEmpty() || FMath::Abs(Base.MinX-Original.X+3.025)>1.e-6
					|| FMath::Abs(Base.MaxX-Original.X-3.025)>1.e-6 || FMath::Abs(Base.MinZ-Original.Z+3.025)>1.e-6
					|| FMath::Abs(Base.MaxZ-Original.Z-3.025)>1.e-6) return false;
				FPadEdit Edit{I,Look,Mast,Delta,&Base,{}};
				TArray<FString> Keys={
					FString::Printf(TEXT("world.d.player.colliders[%d]"),109+I),FString::Printf(TEXT("world.d.saro.colliders[%d]"),109+I),
					FString::Printf(TEXT("world.field.cabinets[%d].a.base"),I),FString::Printf(TEXT("world.field.colliders[%d]"),I)};
				if (I==1 || I==5) Keys.Add(FString::Printf(TEXT("world.legs.saro.area.obstacles[%d]"),I==1?68:69));
				for (const FString& Key : Keys)
				{
					auto* Alias=HandleRects.Find(Key);
					if (!Alias || !Alias->bValid || FMath::Abs(Alias->MinX-Base.MinX)>1.e-6 || FMath::Abs(Alias->MaxX-Base.MaxX)>1.e-6
						|| FMath::Abs(Alias->MinZ-Base.MinZ)>1.e-6 || FMath::Abs(Alias->MaxZ-Base.MaxZ)>1.e-6) return false;
					Edit.Aliases.Add(Alias);
				}
				PadEdits.Add(MoveTemp(Edit));
			}
		}
		if (!Seen.Num()) return true;
		if (Hosts!=1) return false;
		if (Legacy) { PadEdits.Reset(); return true; }
		for (const auto& E : PadEdits)
			for (int32 N : {E.Look,E.Mast}) SetPosition(N,Nodes[N].P+E.Delta);
		for (const auto& E : PadEdits)
		{
			const auto& D=Dishes[E.Index];
			if (!WorldThree(E.Look).Equals(FVector(D.X,0,D.Z)+E.Delta,.00001)
				|| !WorldThree(E.Mast).Equals(FVector(D.X,4.9,D.Z)+E.Delta,.00001))
			{
				for (const auto& Undo : PadEdits)
				{
					const auto& Old=Dishes[Undo.Index];
					SetPosition(Undo.Look,FVector(Old.X,0,Old.Z));
					SetPosition(Undo.Mast,FVector(Old.X,4.9,Old.Z));
				}
				return false;
			}
		}
		for (const auto& E : PadEdits)
		{
			for (int32 N : {E.Look,E.Mast})
			{
				auto& Use=ItemList[NodeItem.FindChecked(N)];
				Use.Min+=E.Delta; Use.Max+=E.Delta;
			}
			auto Shift=[&](auto& R){R.MinX+=E.Delta.X; R.MaxX+=E.Delta.X; R.MinZ+=E.Delta.Z; R.MaxZ+=E.Delta.Z;};
			Shift(*E.Base);
			for (auto* R:E.Aliases) Shift(*R);
			Dishes[E.Index].X+=E.Delta.X;
			Dishes[E.Index].Z+=E.Delta.Z;
			HandleVecs.Add(FString::Printf(TEXT("s47.web.s%02d.delta"),E.Index+1),E.Delta);
		}
		UE_LOG(LogS47Web,Display,TEXT("S47 array mounts=%d moved=%d"),Seen.Num(),PadEdits.Num());
		return true;
	};
	bool ValidS03=false, LegacyS03=false;
	BuildAuthoredArray([&](bool UseLegacyArray)
	{
		if (!BindPads(UseLegacyArray))
		{
			PadEdits.Reset();
			UE_LOG(LogS47Web,Error,TEXT("S47 rejected SARO array mounts. Check the source level and rig before playing."));
		}
		if(!HasS03Mount)return;
		LegacyS03=UseLegacyArray;
		const auto BindS03=[&]() -> bool
		{
			if(HasPath(TEXT("s47.web.s03.delta")) || Dishes.Num()!=27 || DishId(2)!=TEXT("S-03")
				|| DishX(2)!=9.5 || DishZ(2)!=-42. || DishScale(2)!=.9) return false;
			ULevel* L=SaroLayer->Get();
			if(!IsValid(L)||L!=SaroMountLevel||L->GetWorld()!=GetWorld())return false;
			AActor* OwnerActor=nullptr;
			USceneComponent* Marker=nullptr;
			for(AActor* A:L->Actors)
			{
				if(!IsValid(A))continue;
				const auto Matches=A->GetComponentsByTag(UActorComponent::StaticClass(),Role);
				if(A->ActorHasTag(Role))return false;
				if(!A->ActorHasTag(HostTag))
				{
					if(!Matches.IsEmpty())return false;
					continue;
				}
				if(OwnerActor||A->Tags.Num()!=1||Matches.Num()!=1||A->GetLevel()!=L
					||A->GetClass()!=AStaticMeshActor::StaticClass()||A->IsEditorOnly())return false;
				OwnerActor=A;Marker=Cast<USceneComponent>(Matches[0]);
			}
			auto* Arch=OwnerActor?Cast<UStaticMeshComponent>(OwnerActor->GetRootComponent()):nullptr;
			if(!Arch||!Arch->IsRegistered()||Arch->GetAttachParent()||!Arch->GetStaticMesh()||Arch->GetOwner()!=OwnerActor
#if WITH_EDITOR
				||OwnerActor->GetActorGuid().ToString()!=TEXT("01A26AB18DBD7082910FB58334EE3C90")
#endif
				||Arch->GetStaticMesh()->GetPathName()!=TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_ExteriorArch.SM_SaroV2_ExteriorArch")
				||!Arch->GetComponentTransform().Equals(FTransform::Identity,.00001)
				||!IsValid(Marker)||Marker->GetFName()!=MountName||Marker->GetOwner()!=OwnerActor||Marker->GetClass()!=USceneComponent::StaticClass()
				||Marker->ComponentTags.Num()!=1||!Marker->IsRegistered()||!Marker->GetVisibleFlag()||Marker->bHiddenInGame
				||Marker->GetAttachParent()!=Arch||!Marker->GetAttachSocketName().IsNone()
				||Marker->IsUsingAbsoluteLocation()||Marker->IsUsingAbsoluteRotation()||Marker->IsUsingAbsoluteScale()
				||Marker->IsEditorOnly()||Marker->GetComponentTransform().ContainsNaN())return false;
			const FVector Cm=Marker->GetComponentLocation();
			const FTransform Expected(FQuat::Identity,FVector(950.,Cm.Y,0.));
			if(Cm.Y< -4200.||Cm.Y> -4190.||!Marker->GetComponentTransform().Equals(Expected,.00001)
				||!Marker->GetRelativeTransform().Equals(Expected,.00001))return false;
			const FVector Offset(0.,0.,(Cm.Y+4200.)*.01); // UE Y -> Three Z, metres
			const int32 Indices[]={46,812,813,776};
			const int32 Parents[]={6,772,772,773};
			const FVector Before[]={{9.5,0,-42},{4.9,-.01,-39.4},{9.5,4.9,-42},{4.9,-.62,-39.4}};
			const TCHAR* Keys[]={TEXT("look:S-03"),TEXT("field:S-03"),TEXT("mast:S-03")};
			TArray<FS47WebItem*> Uses;
			for(int32 K=0;K<4;++K)
			{
				const int32 N=Indices[K];
				const FS47WebNode* Part=Node(N);
				auto* C=Part?Part->Comp.Get():nullptr;
				if(!C||C->GetOwner()!=this||!C->IsRegistered()||C->GetMobility()!=EComponentMobility::Movable
					||!Nodes.IsValidIndex(Parents[K])||Part->Parent!=Parents[K]||C->GetAttachParent()!=Nodes[Parents[K]].Comp.Get()
					||!Part->P.Equals(Before[K],.00001)||!WorldThree(N).Equals(Before[K],.00001))return false;
				if(K>=3)continue;
				FS47WebItem* It=nullptr;
				for(FS47WebItem& Entry:ItemList)
				{
					if(Entry.Id!=Keys[K]&&Entry.Node!=N)continue;
					if(It||Entry.Id!=Keys[K]||Entry.Node!=N||!Entry.bBox||Entry.Min.ContainsNaN()||Entry.Max.ContainsNaN())return false;
					It=&Entry;
				}
				if(!It||Part->Name!=Keys[K]||!NodeItem.Contains(N)||!ItemList.IsValidIndex(NodeItem.FindChecked(N))||&ItemList[NodeItem.FindChecked(N)]!=It)return false;
				Uses.Add(It);
			}
			if(!Nodes[776].Children.IsEmpty())return false;
			auto* Walk=Walks.Find(TEXT("saro"));
			if(!Walk||!Walk->Key.IsValidIndex(45)||!Walk->Value.IsValidIndex(154))return false;
			FS47Rect* R[]={&Walk->Key[44],&Walk->Key[45],&Walk->Value[111],&Walk->Value[154]};
			const FS47Area Bounds[]={{3.5,15.5,-48,-36,true},{-1,5,-43.6,-40.4,true},{6.3,12.7,-45.2,-38.8,true},{4.55,5.25,-39.82,-38.98,true}};
			const TCHAR* Names[]={TEXT("fApron:S-03"),TEXT("fSpur:S-03"),TEXT(""),TEXT("")};
			auto Same=[](const auto& Rect,const FS47Area& Box)
			{
				return FMath::Abs(Rect.MinX-Box.MinX)<1.e-6&&FMath::Abs(Rect.MaxX-Box.MaxX)<1.e-6
					&&FMath::Abs(Rect.MinZ-Box.MinZ)<1.e-6&&FMath::Abs(Rect.MaxZ-Box.MaxZ)<1.e-6;
			};
			TArray<FS47Area*> Aliases;
			const TArray<FString> ExpectedNames[]={
				{TEXT("world.d.player.zones[44]"),TEXT("world.d.saro.zones[44]"),TEXT("world.field.cabinets[2].a.apron"),TEXT("world.field.zone.fApron:S-03"),TEXT("world.field.zones[11]")},
				{TEXT("world.d.player.zones[45]"),TEXT("world.d.saro.zones[45]"),TEXT("world.field.cabinets[2].a.spur"),TEXT("world.field.zone.fSpur:S-03"),TEXT("world.field.zones[12]")},
				{TEXT("world.d.player.colliders[111]"),TEXT("world.d.saro.colliders[111]"),TEXT("world.field.cabinets[2].a.base"),TEXT("world.field.colliders[2]")},
				{TEXT("world.d.player.colliders[154]"),TEXT("world.d.saro.colliders[154]"),TEXT("world.field.colliders[45]")}
			};
			for(int32 K=0;K<4;++K)
			{
				if(!R[K]->bEnabled||R[K]->Id!=Names[K]||!Same(*R[K],Bounds[K]))return false;
				const auto& Collection=K<2?Walk->Key:Walk->Value;
				for(const auto& Other:Collection)
					if(&Other!=R[K]&&(Same(Other,Bounds[K])||(K<2&&Other.Id==Names[K])))return false;
				for(const auto& Key:ExpectedNames[K])
				{
					FS47Area* Alias=HandleRects.Find(Key);
					if(!Alias||!Alias->bValid||!Same(*Alias,Bounds[K]))return false;
					Aliases.Add(Alias);
				}
				for(const auto& Entry:HandleRects)
					if(Same(Entry.Value,Bounds[K])&&!ExpectedNames[K].Contains(Entry.Key))return false;
			}
			FVector* Window=HandleVecs.Find(TEXT("world.field.cabinets[2].window"));
			if(!Window||!Window->Equals(FVector(4.644,.03375,-39.4),.00001)||Handle(TEXT("world.field.glow.points"))!=867)return false;
			FS47GlowView Pilot(this,TEXT("world.field.glow.points"));
			const FVector PilotAt=Pilot.Pos(2);
			if(!PilotAt.Equals(FVector(4.63,.40,-39.18),.00001))return false;

			if(UseLegacyArray)return true; // explicit comparison, valid marker left dormant

			// Nothing references Nodes across AdoptNode. A failed split restores its
			// original meshes; restore the four independent transforms and pilot too.
			for(int32 K=0;K<4;++K)SetPosition(Indices[K],Before[K]+Offset);
			Pilot.SetPos(2,PilotAt+Offset);
			bool Applied=Pilot.Pos(2).Equals(PilotAt+Offset,.00001);
			for(int32 K=0;K<4;++K)Applied&=WorldThree(Indices[K]).Equals(Before[K]+Offset,.00001);
			if(!Applied||!SplitS03(Offset))
			{
				for(int32 K=0;K<4;++K)SetPosition(Indices[K],Before[K]);
				Pilot.SetPos(2,PilotAt);
				return false;
			}
			for(auto* It:Uses){It->Min+=Offset;It->Max+=Offset;}
			for(auto* Rect:R){Rect->MinZ+=Offset.Z;Rect->MaxZ+=Offset.Z;}
			for(auto* Rect:Aliases){Rect->MinZ+=Offset.Z;Rect->MaxZ+=Offset.Z;}
			*Window+=Offset;
			Dishes[2].Z+=Offset.Z;
			HandleVecs.Add(TEXT("s47.web.s03.delta"),Offset);
			UE_LOG(LogS47Web,Display,TEXT("S47 S03Move ycm=%.4f axis=%.4f field=%.4f hinge=%.4f pilot=%.4f base=%.4f..%.4f box=%.4f..%.4f aliases=%d"),
				Cm.Y,DishZ(2),WorldThree(812).Z,WorldThree(Handle(TEXT("s47.web.s03.door"))).Z,Pilot.Pos(2).Z,R[2]->MinZ,R[2]->MaxZ,R[3]->MinZ,R[3]->MaxZ,Aliases.Num());
			return true;
		};
		ValidS03=BindS03();
	});
	S47Startup::Mark(TEXT("Web:761 BuildAuthoredArray()"));
	if(HasS03Mount)
	{
		if(!ValidS03)
		{
			UE_LOG(LogS47Web,Error,TEXT("S47 S03Move rejected; no offset published"));
		}
		else if(LegacyS03)
		{
			UE_LOG(LogS47Web,Display,TEXT("S47 S03Mount validated but inactive: explicit S47LegacyArray"));
		}
		else
		{
			int32 Confirmed=0;
			for(const FDishPart& Batch:DishParts)
			{
				const FS47WebNode* Part=Node(Batch.Node);
				auto* C=Part?Cast<UInstancedStaticMeshComponent>(Part->Comp.Get()):nullptr;
				FTransform Pose;
				if(!C||!C->IsRegistered()||!C->GetStaticMesh()||C->GetInstanceCount()!=27
					||!Batch.DishIdx.IsValidIndex(2)||Batch.DishIdx[2]!=2||!C->GetInstanceTransform(2,Pose,true)
					||Pose.ContainsNaN()||FMath::Abs(Pose.GetLocation().X-950.)>.01
					||FMath::Abs(Pose.GetLocation().Y-DishZ(2)*100.)>.01)continue;
				++Confirmed;
			}
			UE_LOG(LogS47Web,Display,TEXT("S47 S03Move ISM=%d/%d"),Confirmed,DishParts.Num());
			if(Confirmed!=DishParts.Num()||(Confirmed!=3&&Confirmed!=4))
				UE_LOG(LogS47Web,Error,TEXT("S47 S03Move instance mismatch"));
		}
	}
#if WITH_EDITOR
	else if(FParse::Param(FCommandLine::Get(),TEXT("S47S03Move")))
	{
		UE_LOG(LogS47Web,Error,TEXT("S47 S03Move missing mount"));
	}
#endif
	for (const auto& Edit : PadEdits)
	{
		const int32 I=Edit.Index;
		int32 Count=0;
		for (const auto& Batch : DishParts)
		{
			const auto* Part=Node(Batch.Node);
			auto* C=Part?Cast<UInstancedStaticMeshComponent>(Part->Comp.Get()):nullptr;
			FTransform Pose;
			if (C && C->IsRegistered() && C->GetInstanceCount()==27 && Batch.DishIdx.IsValidIndex(I) && Batch.DishIdx[I]==I
				&& C->GetInstanceTransform(I,Pose,true) && !Pose.ContainsNaN()
				&& FMath::Abs(Pose.GetLocation().X-DishX(I)*100.)<.01 && FMath::Abs(Pose.GetLocation().Y-DishZ(I)*100.)<.01) ++Count;
		}
		UE_LOG(LogS47Web,Display,TEXT("S47 pad S-%02d x=%.3f z=%.3f parts=%d aliases=%d"),I+1,DishX(I),DishZ(I),Count,Edit.Aliases.Num());
		if (Count!=DishParts.Num() || (Count!=3 && Count!=4)) UE_LOG(LogS47Web,Error,TEXT("S47 array pad mismatch S-%02d"),I+1);
	}
	// (Unreal only) the free models in the world, Config/Props (S47Props.h)
	if (AS47Props* Props = GetWorld()->SpawnActor<AS47Props>())
	{
		Props->Tags.Add(TEXT("S47WebRuntimeProps"));
		Props->SetOwner(this);
		Props->Build(this);
	}
	S47Startup::Mark(TEXT("Web:763 if (AS47Props Props = GetWorld()->SpawnActorAS47Props>()) Props->Build")); // LAG-STARTUP-20261126 (log only)
	// The props have acquired their owners. The desk itself stays dormant until Office::Init.
	if (!FS47Office::CheckDeskStartup(this))
	{
		bLoaded = false;
		return;
	}
	if (!bCounty)
	{
		BuildRadioStation();
		S47Startup::Mark(TEXT("Web:764 BuildRadioStation()")); // LAG-STARTUP-20261126 (log only)
		BuildCalicheStreet();
		S47Startup::Mark(TEXT("Web:765 BuildCalicheStreet()")); // LAG-STARTUP-20261126 (log only)
		BuildMesaDiner();
		if (!bLoaded) return; // An edited Mesa site failed before any playable world was published.
		S47Startup::Mark(TEXT("Web:766 BuildMesaDiner()")); // LAG-STARTUP-20261126 (log only)
		BuildCalicheNature();
		S47Startup::Mark(TEXT("Web:767 BuildCalicheNature()")); // LAG-STARTUP-20261126 (log only)
	}
	else
	{
		BuildCalichePilotNature();
		S47Startup::Mark(TEXT("Web:767b BuildCalichePilotNature()")); // LAG-STARTUP-20261126 (log only)
	}
	SaroArrival = FS47SaroArrival::Build(this);
	if (SaroArrival)
	{
		// Per Web, before S47Looks binds. Never edit the shared manifest or a level actor.
		FS47WebItem* SiteLook = ItemList.FindByPredicate([](const FS47WebItem& It) { return It.Id == TEXT("look:siteSign"); });
		if (!SiteLook || !SaroArrival->SyncMonumentLook(*SiteLook))
		{
			UE_LOG(LogS47Web, Display, TEXT("S47 monument: retained independent or unavailable look box"));
		}
	}
	S47Startup::Mark(TEXT("Web:768 SaroArrival = FS47SaroArrival::Build(this)")); // LAG-STARTUP-20261126 (log only)
	BuildHighwayPower();
	S47Startup::Mark(TEXT("Web:769 BuildHighwayPower()")); // LAG-STARTUP-20261126 (log only)
	SaroSite = FS47SaroSite::Build(this);
	S47Startup::Mark(TEXT("Web:770 SaroSite = FS47SaroSite::Build(this)")); // LAG-STARTUP-20261126 (log only)
	S47SaroLampFeet::Build(this);
	S47Startup::Mark(TEXT("Web:771 S47SaroLampFeet::Build(this)")); // LAG-STARTUP-20261126 (log only)
	FleetParked = FS47FleetParked::Build(this,SaroSite.IsValid());
	S47Startup::Mark(TEXT("Web:772 FleetParked = FS47FleetParked::Build(this,SaroSite.IsValid())")); // LAG-STARTUP-20261126 (log only)
	if (!bCounty)
	{
		TownBuildings = FS47TownBuildings::Build(this);
		S47Startup::Mark(TEXT("Web:773 TownBuildings = FS47TownBuildings::Build(this)")); // LAG-STARTUP-20261126 (log only)
		CalicheHomes = FS47CalicheHomes::Build(this,TownBuildings.IsValid());
		S47Startup::Mark(TEXT("Web:774 CalicheHomes = FS47CalicheHomes::Build(this,TownBuildings.IsValid())")); // LAG-STARTUP-20261126 (log only)
	}
	// PAYPHONE-MOVE-20261109: the gas station's one payphone (the blue model at the old call anchor) goes in now, while the
	// CalicheHomes trims it cuts the old exported phone out of still carry their CPU data; S47StreetLamps cuts Caliche's
	// lamps out of the same batch (g999) below, and its runtime copy has no CPU indices in a cooked build.
	S47StationPhone::Update(this);
	S47Startup::Mark(TEXT("Web:778 S47StationPhone::Update(this)")); // LAG-STARTUP-20261126 (log only)
	if (!bCounty)
	{
		// Cinema overlays install after the current CalicheAccess geometry in TownLayer.
		MotelV2 = FS47MotelV2::Build(this);
		S47Startup::Mark(TEXT("Web:780 MotelV2 = FS47MotelV2::Build(this)")); // LAG-STARTUP-20261126 (log only)
	}
	// (METAHUMAN-OUT-20261124: the radio woman's MetaHuman bake prototype is gone; FS47TripoNpcs draws her)
	// Original lab detail meshes preserve all live prints, doors and existing light drivers.
	S47PhotoLabDetail::Build(this);
	S47Startup::Mark(TEXT("Web:783 S47PhotoLabDetail::Build(this)")); // LAG-STARTUP-20261126 (log only)
	if (!bCounty)
	{
		S47SubstationDetail::Build(this);
		S47Startup::Mark(TEXT("Web:784 S47SubstationDetail::Build(this)")); // LAG-STARTUP-20261126 (log only)
		// FENCES-INVISIBLE-20261108: barbed wire on the substation's fence and a second transformer on its own pad.
		S47SubstationYard::Build(this);
		S47Startup::Mark(TEXT("Web:786 S47SubstationYard::Build(this)")); // LAG-STARTUP-20261126 (log only)
		BuildFieldModels();
		S47Startup::Mark(TEXT("Web:787 BuildFieldModels()")); // LAG-STARTUP-20261126 (log only)
		RouteNature = FS47RouteNature::Build(this);
		S47Startup::Mark(TEXT("Web:788 RouteNature = FS47RouteNature::Build(this)")); // LAG-STARTUP-20261126 (log only)
	}
	FitPropaneTank(this);
	RetireMovedGasSignCollider(this);
	S47Startup::Mark(TEXT("Web:789 FitPropaneTank(this)")); // LAG-STARTUP-20261126 (log only)
	// YARD-READABLE-20261121: the truck pad's flights down, railing openings, yellow edges and small lights (playtest N1)
	S47SaroYard::Build(this);
	S47Startup::Mark(TEXT("Web:791 S47SaroYard::Build(this)")); // LAG-STARTUP-20261126 (log only)
	S47SaroBatchB::Build(this); // SARO-BATCHB-20261126: decals, pad slab, kerbs, railings and ground cover in FAB/free assets (s47.saro.BatchB)
	if (!bCounty)
	{
		S47SaroSeam::Build(this);
		S47Startup::Mark(TEXT("Web:792 S47SaroSeam::Build(this)")); // LAG-STARTUP-20261126 (log only)
		S47RouteLampFeet::Build(this);
		S47Startup::Mark(TEXT("Web:793 S47RouteLampFeet::Build(this)")); // LAG-STARTUP-20261126 (log only)
		// STREETLAMPS-20261108: cobra heads on davit arms in place of the highway's old poles, standing on those footings.
		S47StreetLamps::Build(this);
		S47Startup::Mark(TEXT("Web:795 S47StreetLamps::Build(this)")); // LAG-STARTUP-20261126 (log only)
	}
	// D45-20261110 (D45-14): the Military Barriers wired fence in place of the array's chain-link planes; after the lamps (the same pole batch).
	S47ArrayFence::Build(this);
	S47Startup::Mark(TEXT("Web:797 S47ArrayFence::Build(this)")); // LAG-STARTUP-20261126 (log only)
	if (!bCounty)
	{
		BuildHighwayRanch();
		S47Startup::Mark(TEXT("Web:798 BuildHighwayRanch()")); // LAG-STARTUP-20261126 (log only)
	}
	// County E owns its Landscape, pavement and scatter. The legacy shared root
	// would reproject the old highway by 8 km and suspend its hills above MESA.
	if (!bCounty)
	{
		BuildHighwayLandscape();
		S47Startup::Mark(TEXT("Web:799 BuildHighwayLandscape()")); // LAG-STARTUP-20261126 (log only)
		// CALICHE-REAL-20261108: a concrete stem wall under each of Caliche's building walls that measures floating over the land.
		S47CalicheGround::Build(this);
		S47Startup::Mark(TEXT("Web:801 S47CalicheGround::Build(this)")); // LAG-STARTUP-20261126 (log only)
	}
	// the sky picture on a big sphere round the eye, beyond the farthest land (S47Sky draws the sky's
	// group ten times as far as three has it: the dome at 30 km; the tone pass's fog stops at 25 km)
	SkySphere = NewObject<UStaticMeshComponent>(this, TEXT("SkySphere"));
	S47Startup::Mark(TEXT("Web:804 SkySphere = NewObjectUStaticMeshComponent>(this, TEXT())")); // LAG-STARTUP-20261126 (log only)
	SkySphere->SetupAttachment(GetRootComponent());
	S47Startup::Mark(TEXT("Web:805 SkySphere->SetupAttachment(GetRootComponent())")); // LAG-STARTUP-20261126 (log only)
	SkySphere->SetMobility(EComponentMobility::Movable);
	S47Startup::Mark(TEXT("Web:806 SkySphere->SetMobility(EComponentMobility::Movable)")); // LAG-STARTUP-20261126 (log only)
	SkySphere->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
	S47Startup::Mark(TEXT("Web:807 SkySphere->SetStaticMesh(LoadObjectUStaticMesh>(nullptr, TEXT()))")); // LAG-STARTUP-20261126 (log only)
	SkySphere->SetWorldScale3D(FVector(60000.f)); // 30 km radius
	S47Startup::Mark(TEXT("Web:808 SkySphere->SetWorldScale3D(FVector(60000.f))")); // LAG-STARTUP-20261126 (log only)
	SkySphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	S47Startup::Mark(TEXT("Web:809 SkySphere->SetCollisionEnabled(ECollisionEnabled::NoCollision)")); // LAG-STARTUP-20261126 (log only)
	SkySphere->SetCastShadow(false);
	S47Startup::Mark(TEXT("Web:810 SkySphere->SetCastShadow(false)")); // LAG-STARTUP-20261126 (log only)
	SkySphere->bAffectDistanceFieldLighting = false;
	S47Startup::Mark(TEXT("Web:811 SkySphere->bAffectDistanceFieldLighting = false")); // LAG-STARTUP-20261126 (log only)
	SkySphere->SetVisibleInRayTracing(false);
	S47Startup::Mark(TEXT("Web:812 SkySphere->SetVisibleInRayTracing(false)")); // LAG-STARTUP-20261126 (log only)
	SkySphere->RegisterComponent();
	S47Startup::Mark(TEXT("Web:813 SkySphere->RegisterComponent()")); // LAG-STARTUP-20261126 (log only)
	if (UMaterialInterface* SkyBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebSky.M_WebSky")))
	{
		SkyMid = UMaterialInstanceDynamic::Create(SkyBase, this);
		SkySphere->SetMaterial(0, SkyMid);
	}
	// The web version's picture: its fog, ACES curve and exposure in M_WebTone, in place of
	// Unreal's tone mapping; Unreal's exposure held at 1 so the light values are three's.
	FParse::Value(FCommandLine::Get(), TEXT("S47Scene="), SceneScale);
	S47Startup::Mark(TEXT("Web:821 FParse::Value(FCommandLine::Get(), TEXT(), SceneScale)")); // LAG-STARTUP-20261126 (log only)
	Env = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Web/Base/MPC_Web.MPC_Web"));
	S47Startup::Mark(TEXT("Web:822 Env = LoadObjectUMaterialParameterCollection>(nullptr, TEXT())")); // LAG-STARTUP-20261126 (log only)
	APostProcessVolume* V = GetWorld()->SpawnActor<APostProcessVolume>();
	S47Startup::Mark(TEXT("Web:823 APostProcessVolume V = GetWorld()->SpawnActorAPostProcessVolume>()")); // LAG-STARTUP-20261126 (log only)
	V->bUnbound = true;
	S47Startup::Mark(TEXT("Web:824 V->bUnbound = true")); // LAG-STARTUP-20261126 (log only)
	V->SetOwner(this);
	LightingPost = V;
	S47Startup::Mark(TEXT("Web:825 LightingPost = V")); // LAG-STARTUP-20261126 (log only)
	FPostProcessSettings& S = V->Settings;
	S47Startup::Mark(TEXT("Web:826 FPostProcessSettings S = V->Settings")); // LAG-STARTUP-20261126 (log only)
	S.bOverride_AutoExposureMethod = true; S.AutoExposureMethod = AEM_Manual;
	S47Startup::Mark(TEXT("Web:827 S.bOverride_AutoExposureMethod = true S.AutoExposureMethod = AEM_Manua")); // LAG-STARTUP-20261126 (log only)
	S.bOverride_AutoExposureApplyPhysicalCameraExposure = true; S.AutoExposureApplyPhysicalCameraExposure = false;
	S47Startup::Mark(TEXT("Web:828 S.bOverride_AutoExposureApplyPhysicalCameraExposure = true S.AutoExpos")); // LAG-STARTUP-20261126 (log only)
	S.bOverride_AutoExposureBias = true; S.AutoExposureBias = ExposureOffset + BaseACESExposureEV() + BrightnessEV;
	S47Startup::Mark(TEXT("Web:829 S.bOverride_AutoExposureBias = true S.AutoExposureBias = ExposureOffse")); // LAG-STARTUP-20261126 (log only)
	S.bOverride_FilmSlope = true; S.FilmSlope = 0.90f;
	S.bOverride_FilmToe = true; S.FilmToe = 0.55f;
	S.bOverride_FilmShoulder = true; S.FilmShoulder = 0.36f;
	S.bOverride_FilmBlackClip = true; S.FilmBlackClip = 0.0f;
	S.bOverride_FilmWhiteClip = true; S.FilmWhiteClip = 0.02f;
	S.bOverride_BloomMethod = true; S.BloomMethod = BM_SOG;
	S.bOverride_BloomThreshold = true; S.BloomThreshold = 1.18f;
	S.bOverride_BloomIntensity = true; S.BloomIntensity = 0.28f;
	S.bOverride_BloomSizeScale = true; S.BloomSizeScale = 3.5f;
	S47Startup::Mark(TEXT("Web:830 S.bOverride_BloomIntensity = true")); // LAG-STARTUP-20261126 (log only)
	S.bOverride_VignetteIntensity = true; S.VignetteIntensity = 0.14f;
	S47Startup::Mark(TEXT("Web:831 S.bOverride_VignetteIntensity = true")); // LAG-STARTUP-20261126 (log only)
	S.bOverride_MotionBlurAmount = true; S.MotionBlurAmount = 0.f;
	S47Startup::Mark(TEXT("Web:832 S.bOverride_MotionBlurAmount = true S.MotionBlurAmount = 0.f")); // LAG-STARTUP-20261126 (log only)
	S.bOverride_AmbientOcclusionIntensity = true; S.AmbientOcclusionIntensity = 0.35f;
	S.bOverride_AmbientOcclusionRadius = true; S.AmbientOcclusionRadius = 45.f;
	S47Startup::Mark(TEXT("Web:833 S.bOverride_AmbientOcclusionIntensity = true")); // LAG-STARTUP-20261126 (log only)
	S.bOverride_LocalExposureHighlightContrastScale = true; S.LocalExposureHighlightContrastScale = 1.f;
	S47Startup::Mark(TEXT("Web:834 S.bOverride_LocalExposureHighlightContrastScale = true S.LocalExposure")); // LAG-STARTUP-20261126 (log only)
	S.bOverride_LocalExposureShadowContrastScale = true; S.LocalExposureShadowContrastScale = 1.f;
	S47Startup::Mark(TEXT("Web:835 S.bOverride_LocalExposureShadowContrastScale = true S.LocalExposureSha")); // LAG-STARTUP-20261126 (log only)
	if (UMaterialParameterCollectionInstance* E = Env ? GetWorld()->GetParameterCollectionInstance(Env) : nullptr)
	{
		E->SetScalarParameterValue(TEXT("ToneK"), float(ToneMappingExposure / 0.6) * SceneScale);
		E->SetScalarParameterValue(TEXT("FogDensity"), 0.f);
		E->SetScalarParameterValue(TEXT("NativeLighting"), 1.f);
		E->SetVectorParameterValue(TEXT("FogColor"), FogColor);
		// Unreal-only film profiles share the scene curve. Flow restores explicit preferences.
		FString Quality = TEXT("high");
		FParse::Value(FCommandLine::Get(), TEXT("S47Quality="), Quality);
		FString Picture = S47Picture::DefaultForQuality(Quality);
		FParse::Value(FCommandLine::Get(), TEXT("S47Picture="), Picture);
		float Strength = 1.f, Calm = 0.f;
		FParse::Value(FCommandLine::Get(), TEXT("S47PictureStrength="), Strength);
		FParse::Value(FCommandLine::Get(), TEXT("S47PictureCalm="), Calm);
		// D45-20261110 (D45-19): Bodycam 1986 keeps the VHS look until M_WebTone is rebuilt with MPC_Body
		E->SetScalarParameterValue(TEXT("PictureMode"), S47Picture::ShaderMode(S47Picture::Mode(Picture), FS47Bodycam::HasShader()));
		E->SetScalarParameterValue(TEXT("Vhs"), S47Picture::Mode(Picture) == 0 ? 0.f : S47Picture::Strength(Strength));
		E->SetScalarParameterValue(TEXT("PictureStrength"), S47Picture::Strength(Strength));
		E->SetScalarParameterValue(TEXT("PictureCalm"), S47Picture::Strength(Calm));
	}
	BuildNativeLighting();
	S47Startup::Mark(TEXT("Web:860 BuildNativeLighting()")); // LAG-STARTUP-20261126 (log only)
	BuildZonePostVolumes();
	FS47AnchorRegistry::Get().AttachWorldHooks(GetWorld());
	BuildArtSublevel();
	if (!bCounty)
	{
		BuildTerrainRoadsSublevels();
		BuildOutpostsSublevels();
	}
	// Room 6 is its own interior. Apply once per Web, never to the projected farm instance.
	if (ULevel* MainLevel = BakedOutpostsMainLevel(); MainLevel && !ApplyRoom6BedPlacement(*this, *MainLevel))
	{
		UE_LOG(LogS47Web, Error, TEXT("S47 Room6Bed placement rejected in Caliche_Outposts; original group unchanged"));
	}
	Enter(TEXT("saro"));
	S47Startup::Mark(TEXT("Web:861 Enter(TEXT())")); // LAG-STARTUP-20261126 (log only)
	CloseAllDoors();
	S47Startup::Mark(TEXT("Web:862 CloseAllDoors()")); // LAG-STARTUP-20261126 (log only)
#if WITH_EDITOR
	// Keep the pre-marker cabinet-only control available exclusively as an explicit test.
	if(!HasS03Mount && !FParse::Param(FCommandLine::Get(),TEXT("S47S03Move"))
		&& FParse::Param(FCommandLine::Get(),TEXT("S47ServiceArrayTest"))
		&& FParse::Param(FCommandLine::Get(),TEXT("S47S03Web")) && !SplitS03(FVector::ZeroVector))
	{
		UE_LOG(LogS47Web,Error,TEXT("S47 S03Web unavailable; retaining legacy cabinet"));
	}
#endif
	// for finding things in the picture: -S47Hide=870,874 hides those nodes
	FString Hide;
	S47Startup::Mark(TEXT("Web:864 FString Hide")); // LAG-STARTUP-20261126 (log only)
	if (FParse::Value(FCommandLine::Get(), TEXT("S47Hide="), Hide))
	{
		TArray<FString> Ids;
		Hide.ParseIntoArray(Ids, TEXT(","));
		for (const FString& I : Ids) SetVisible(FCString::Atoi(*I), false);
	}
	DrawDishes();
	S47Startup::Mark(TEXT("Web:871 DrawDishes()")); // LAG-STARTUP-20261126 (log only)
	if (bCounty && GetWorld()->IsGameWorld() && !BindCountyArray(*this))
	{
		UE_LOG(LogS47Web, Error, TEXT("S47 County: array identity, material or pose mismatch. No partial replacement."));
		bLoaded = false;
		return;
	}
	BeginHighwayAudit();
	S47Startup::Mark(TEXT("Web:872 BeginHighwayAudit()")); // LAG-STARTUP-20261126 (log only)
	BeginSaroArrivalViews();
	S47Startup::Mark(TEXT("Web:873 BeginSaroArrivalViews()")); // LAG-STARTUP-20261126 (log only)
	BeginProductionViews();
	S47Startup::Mark(TEXT("Web:874 BeginProductionViews()")); // LAG-STARTUP-20261126 (log only)
	S47BeginLook86Views(this); // LOOK86-20261117: -S47Look86Views
	FS47SaroLight::BeginShots(this); // SARO-LIGHT-20261203: -S47SaroLightShots=<dir>
	S47Startup::Mark(TEXT("Web:875 S47BeginLook86Views(this)")); // LAG-STARTUP-20261126 (log only)
	S47Atmos::BeginViews(this); // ATMOS-20261119: -S47AtmosViews
	S47Startup::Mark(TEXT("Web:876 S47Atmos::BeginViews(this)")); // LAG-STARTUP-20261126 (log only)
	S47BeginVehicleViews(this); // VEHICLE-VIEWS-20261118: -S47VehicleViews
	S47Startup::Mark(TEXT("Web:877 S47BeginVehicleViews(this)")); // LAG-STARTUP-20261126 (log only)
	S47BeginNotebookViews(this); // NOTEBOOK-VIEWS-20261118: -S47NotebookViews
	S47Startup::Mark(TEXT("Web:878 S47BeginNotebookViews(this)")); // LAG-STARTUP-20261126 (log only)
	S47BeginTownRemodelViews(this); // TOWN-REMODEL-20261118: -S47TownRemodelViews
	S47Startup::Mark(TEXT("Web:879 S47BeginTownRemodelViews(this)")); // LAG-STARTUP-20261126 (log only)
	S47BeginTownRemodelTest(this); // TOWN-REMODEL-20261118: -S47TownRemodelTest
	S47Startup::Mark(TEXT("Web:880 S47BeginTownRemodelTest(this)")); // LAG-STARTUP-20261126 (log only)
	S47Neon::BeginViews(this); // NEON-20261119: -S47NeonViews
	S47VramProbe::Begin(this); // GRAPHICS-MAX-20261203: -S47VramProbe=<out.json> (nothing without the flag)
	S47Startup::Mark(TEXT("Web:881 S47Neon::BeginViews(this)")); // LAG-STARTUP-20261126 (log only)
	// STORY-OUT-20261123 (slice 4): the ENV02/ENV04/HUM01 contracts (-S47CalicheHomesContract, -S47FarmAccessContract,
	// -S47RadioWomanContract) are gone; each needed the Story evening (-S47Evening=commute) and no script or gate ran them.
	UE_LOG(LogS47Web, Display, TEXT("S47: web world ready, %s"), *Summary());
	S47Startup::Mark(TEXT("Web:884 UE_LOG(LogS47Web, Display, TEXT(), Summary())")); // LAG-STARTUP-20261126 (log only)
}



// ---------- visibility and transforms ----------

void AS47Web::ApplyVisibility(int32 I, bool bParent)
{
	FS47WebNode& N = Nodes[I];
	const bool bHighway = HighwaySharedNodes.Contains(I);
	const bool bExterior = CurrentArea == TEXT("saro") || CurrentArea == TEXT("road") || CurrentArea == TEXT("diner") || CurrentArea == TEXT("station01");
	const bool bOn = N.bVis && (bHighway ? bExterior : bParent);
	const bool bDetached = DetachedBakedTerrainNodes.Contains(I) || DetachedBakedOutpostsNodes.Contains(I);
	const bool bSelfOn = bOn && !bDetached;
	if (USceneComponent* C = N.Comp.Get())
	{
		if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(C))
		{
			// Only these TB2 trim sheets still span the four home entrances.
			// The imported near-dressing group is switched off independently of area
			// visibility. Never turn off a pick proxy or a hidden building collider.
			if (I == 1553 || I == 1554)
			{
				static const FName Mask(TEXT("S47.HiddenTownTrim"));
				const bool Owned = P->ComponentHasTag(Mask);
				auto* Part = Cast<UStaticMeshComponent>(P);
				UStaticMesh* Mesh = Part ? Part->GetStaticMesh() : nullptr;
				const bool HiddenTrim = !Nodes[1550].bVis && Nodes[1550].Parent == 1431
					&& Nodes[1550].Name == TEXT("dress/town:near") && Nodes[1551].Parent == 1550
					&& Nodes[1551].Name == TEXT("dress/town") && N.Parent == 1551
					&& N.Geo == (I == 1553 ? 1069 : 1070) && N.Mats.Num() == 1 && N.Mats[0] == (I == 1553 ? 664 : 665)
					&& P->GetOwner() == this && P->GetAttachParent() == Nodes[1551].Comp.Get()
					&& P->GetCollisionEnabled() == ECollisionEnabled::QueryOnly
					&& P->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Ignore
					&& IsValid(Mesh) && Mesh->GetPathName() == (I == 1553
						? TEXT("/Game/TownBuildings/Trim/StaticMeshes/g1069.g1069")
						: TEXT("/Game/TownBuildings/Trim/StaticMeshes/g1070.g1070"));
				if (HiddenTrim && !Owned && P->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block)
				{
					P->ComponentTags.AddUnique(Mask);
					P->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
				}
				else if (!HiddenTrim && Owned)
				{
					P->ComponentTags.Remove(Mask);
					if (P->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Ignore)
						P->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
				}
			}
			// H02: unlike the conversation volume, the five legacy body pieces
			// are visual only. Restore sight blocking if this figure returns.
			if (I >= 1488 && I <= 1492 && N.Parent == 1487)
			{
				static const FName Mask(TEXT("S47.HiddenPorchFigure"));
				constexpr int32 Materials[] = {658,641,656,657,659};
				const bool Owned = P->ComponentHasTag(Mask);
				const auto* Part = Cast<UStaticMeshComponent>(P);
				const bool Hidden = (!Nodes[1487].bVis || !N.bVis || !P->bRenderInMainPass)
					&& Nodes[1487].Parent == 1431 && Nodes[1487].Children.Num() == 5
					&& Handle(TEXT("world.town.smoker")) == 1487 && N.Geo == 1034 + (I - 1488)
					&& N.Mats.Num() == 1 && N.Mats[0] == Materials[I - 1488]
					&& P->GetOwner() == this && P->GetAttachParent() == Nodes[1487].Comp.Get()
					&& P->GetCollisionEnabled() == ECollisionEnabled::QueryOnly
					&& P->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Ignore
					&& Part && IsValid(Part->GetStaticMesh()) && Part->GetStaticMesh()->GetPathName()
						== FString::Printf(TEXT("/Game/Web/Geo/geo_008/StaticMeshes/g%d.g%d"), N.Geo, N.Geo);
				if (Hidden && !Owned && P->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block)
				{
					P->ComponentTags.AddUnique(Mask);
					P->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
				}
				else if (!Hidden && Owned)
				{
					P->ComponentTags.Remove(Mask);
					if (P->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Ignore)
						P->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
				}
			}
			P->SetVisibility(bSelfOn, false);
			if (bDetached)
			{
				P->SetHiddenInGame(true);
				P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
		}
		for (USceneComponent* Ch : C->GetAttachChildren()) if (Ch && !CompNode.Contains(Cast<UPrimitiveComponent>(Ch)) && Ch->IsA<UMaterialBillboardComponent>()) Ch->SetVisibility(bSelfOn, false);
	}
	for (int32 Ch : N.Children) ApplyVisibility(Ch, bOn);
}

void AS47Web::SetVisible(int32 I, bool bOn)
{
	if (!Nodes.IsValidIndex(I)) return;
	Nodes[I].bVis = bOn;
	bool bParent = true;
	for (int32 P = Nodes[I].Parent; P >= 0; P = Nodes[P].Parent) bParent &= Nodes[P].bVis;
	ApplyVisibility(I, bParent);
}

// SCEN-K-FIX3-20261122 (the d174 Pump test): an area that is not shown keeps its collision (SetVisibility only; every web mesh is
// QueryOnly and blocks Visibility), and areas lie over one another: the old Roswell road's area (oldroad, 'roswell') runs from the
// highway across from Mesa Diner, on the road area's own map (S47OldRoad.h). Its land, N1823, stood about a metre over the road's drawn
// ground by the trough, never drawn in the diner's or the road's area, and stopped the line from the eye to the mud where the figure stood.
// Only what Enter hid with its area counts: a hidden proxy, a retired or a hidden part of a shown area stays as it is.
bool AS47Web::OutOfArea(const UPrimitiveComponent* C) const
{
	if (!C || C->IsVisible() || HiddenAreaRoots.Num() == 0) return false;
	const bool bExterior = CurrentArea == TEXT("saro") || CurrentArea == TEXT("road") || CurrentArea == TEXT("diner") || CurrentArea == TEXT("station01");
	int32 I = NodeOf(C);
	for (int32 Depth = 0; Nodes.IsValidIndex(I) && Depth < 256; ++Depth, I = Nodes[I].Parent)
	{
		if (bExterior && HighwaySharedNodes.Contains(I)) return false; // shown with the highway in every exterior area (ApplyVisibility)
		if (HiddenAreaRoots.Contains(I)) return true;
	}
	return false;
}

void AS47Web::SetLocal(int32 I, const FVector& P, const FQuat& Q, const FVector& S)
{
	if (!Nodes.IsValidIndex(I)) return;
	FS47WebNode& N = Nodes[I];
	N.P = P; N.Q = Q; N.S = S;
	Compose(P, Q, S, N.Local);
	if (USceneComponent* C = N.Comp.Get()) C->SetRelativeTransform(MatToUE(N.Local));
}

FVector AS47Web::WorldThree(int32 I) const
{
	if (!Nodes.IsValidIndex(I) || !Nodes[I].Comp.IsValid()) return FVector::ZeroVector;
	return ToThree(Nodes[I].Comp->GetComponentLocation());
}

FVector AS47Web::WorldUE(int32 I) const
{
	return Nodes.IsValidIndex(I) && Nodes[I].Comp.IsValid() ? Nodes[I].Comp->GetComponentLocation() : FVector::ZeroVector;
}

// ---------- areas ----------

void AS47Web::Enter(const FString& Area)
{
	if (CurrentArea != Area) bSkyCaptured = false;
	CurrentArea = Area;
	UpdateTerrainRoadsSublevels(Area);
	UpdateOutpostsSublevels(Area);
	UpdateHighwayLandscape();
	// the motel's lot is SARO's area, the diner stands in the road's (World.enter)
	auto Shown = [&](const FString& A)
	{
		if (A == Area) return true;
		if ((Area == TEXT("road") && A == TEXT("diner")) || (Area == TEXT("diner") && A == TEXT("road"))) return true;
		if (Area == TEXT("roswell") && A == TEXT("diner")) return true;
		return false;
	};
	if (TownLevel) TownLevel->SetArea(Area, Shown(TEXT("diner")));
	if (CountyFuel) CountyFuel->SetArea(Area, Shown(TEXT("diner")));
	SyncCountyCalichePostVolume(GetWorld(), CountyFuel.Get(), ZonePostVolumes);
	for (const auto& KV : AreaRoots) for (int32 R : KV.Value) SetVisible(R, Shown(KV.Key));
	if (S47CountyMap::IsCountyE(GetWorld()))
	{
		TArray<int32> Stack = { 7, 19, 25, 32, 33, 34, 35, 129, 130, 131, 132, 662, 952 };
		TSet<int32> Seen;
		while (!Stack.IsEmpty())
		{
			const int32 N = Stack.Pop(EAllowShrinking::No);
			if (!Nodes.IsValidIndex(N) || Seen.Contains(N)) continue;
			Seen.Add(N);
			DetachedBakedTerrainNodes.Add(N);
			for (int32 Ch : Nodes[N].Children) Stack.Add(Ch);
		}
		for (int32 Root : { 7, 19, 25, 32, 33, 34, 35, 129, 130, 131, 132, 662, 952 }) SetVisible(Root, false);
	}
	// SCEN-K-FIX3-20261122: the roots this left hidden, for OutOfArea (as the loop left them: a root in two areas' lists is the last one's)
	HiddenAreaRoots.Reset();
	for (const auto& KV : AreaRoots) for (int32 R : KV.Value) if (Nodes.IsValidIndex(R) && !Nodes[R].bVis) HiddenAreaRoots.Add(R);
	// The old Roswell asphalt overlaps the editable road. Hiding it does not stop
	// Visibility traces. Record the override on this runtime component only, so
	// repeated Enter calls and transitions restore only a response we changed.
	if (Nodes.IsValidIndex(1824))
	{
		const FS47WebNode& Asphalt = Nodes[1824];
		auto* Surface = Cast<UStaticMeshComponent>(Asphalt.Comp.Get());
		if (Surface && Surface->GetOwner() == this)
		{
			static const FName MutedAsphalt(TEXT("S47.Runtime.MutedOldRoadVisibility"));
			const bool bUseEditedRoad = (Area == TEXT("road") || Area == TEXT("diner"))
				&& bTerrainRoadsBaked && IsDetachedBakedTerrainNode(1243)
				&& Asphalt.Geo == 1240 && Asphalt.Parent == 1818 && Nodes[1818].Name == TEXT("oldroad")
				&& OutOfArea(Surface);
			const ECollisionResponse Response = Surface->GetCollisionResponseToChannel(ECC_Visibility);
			if (bUseEditedRoad && Response == ECR_Block)
			{
				Surface->ComponentTags.AddUnique(MutedAsphalt);
				Surface->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
			}
			else if (!bUseEditedRoad && Surface->ComponentTags.Remove(MutedAsphalt) && Response == ECR_Ignore)
			{
				Surface->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			}
		}
	}
	for (FLightRef& L : Lights)
	{
		if (!L.L.IsValid()) continue;
		const bool bOn = L.Area == TEXT("global") || Shown(L.Area);
		L.L->SetVisibility(bOn);
	}
	ApplyHemi();
	if (SaroArrival) SaroArrival->Update();
	if (SaroSite) SaroSite->Update();
	S47SaroYard::Update(this);
	S47SaroBatchB::Update(this);
	if (TownBuildings) TownBuildings->Update();
	if (CalicheHomes) CalicheHomes->Update();
	if (Shown(TEXT("diner"))) S47CalicheAccess::OnTownShown(this);
	if (MotelV2) MotelV2->Update();
	// Enter may be synchronous during Continue; a sampled bRestoring edge is insufficient.
	const FString* T = SkyTex.Find(Area);
	if (!T) T = SkyTex.Find(TEXT("saro"));
	if (T && SkyMid)
	{
		if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, **T)) SkyMid->SetTextureParameterValue(TEXT("Sky"), Tex);
	}
	FS47AnchorRegistry::Get().RefreshIfNeeded(GetWorld());
}

void AS47Web::ApplyHemi()
{
	const FHemi* H = Hemis.Find(CurrentArea);

	if (!H) H = Hemis.Find(TEXT("saro"));
	UMaterialParameterCollectionInstance* E = Env && GetWorld() ? GetWorld()->GetParameterCollectionInstance(Env) : nullptr;
	if (H && E)
	{
		// (room.lights.hemi is SARO's: the scale is its own, main.ts saroDark.adapt)

		E->SetVectorParameterValue(TEXT("HemiSky"), FLinearColor::Black);
		E->SetVectorParameterValue(TEXT("HemiGround"), FLinearColor::Black);
	}
}

void AS47Web::SetHemiScale(float K)
{
	if (FMath::IsNearlyEqual(K, HemiK, 1e-4f)) return;
	HemiK = K;
	ApplyHemi();
}

// World.enter: in the diner's area the player walks World.roadWalk (the export's 'road': the diner's
// zones and walls, Caliche's and the road's own stops by the herd and the deputy's car), not the
// diner's alone; an export without it has the diner's
static const FString& WalkKey(const TMap<FString, TPair<TArray<FS47Rect>, TArray<FS47Rect>>>& Walks, const FString& Area)
{
	static const FString Road(TEXT("road"));
	return Area == TEXT("diner") && Walks.Contains(Road) ? Road : Area;
}

const TArray<FS47Rect>& AS47Web::Zones() const
{
	static const TArray<FS47Rect> Empty;
	const auto* P = Walks.Find(WalkKey(Walks, CurrentArea));
	return P ? P->Key : Empty;
}

const TArray<FS47Rect>& AS47Web::Colliders() const
{
	static const TArray<FS47Rect> Empty;
	const auto* P = Walks.Find(WalkKey(Walks, CurrentArea));
	return P ? P->Value : Empty;
}

bool AS47Web::SetWalkZoneBounds(const FString& Area, const FString& Id, const FS47Area& Bounds, const TArray<FString>& RectAliases)
{
	if (!Bounds.bValid || !FMath::IsFinite(Bounds.MinX) || !FMath::IsFinite(Bounds.MaxX) ||
		!FMath::IsFinite(Bounds.MinZ) || !FMath::IsFinite(Bounds.MaxZ) ||
		Bounds.MinX >= Bounds.MaxX || Bounds.MinZ >= Bounds.MaxZ || RectAliases.IsEmpty()) return false;
	auto* Walk = Walks.Find(Area);
	if (!Walk) return false;
	FS47Rect* Zone = nullptr;
	for (FS47Rect& R : Walk->Key) if (R.Id == Id)
	{
		if (Zone) return false; // An ambiguous ID must not change either zone.
		Zone = &R;
	}
	if (!Zone) return false;
	// Validate the complete change before writing. A missing or stale semantic alias
	// must not leave movement and phone/roof/horror room detection disagreeing.
	for (const FString& Path : RectAliases)
	{
		const FS47Area* R = HandleRects.Find(Path);
		if (!R || !R->bValid || !FMath::IsNearlyEqual(R->MinX, Zone->MinX, 1e-6) ||
			!FMath::IsNearlyEqual(R->MaxX, Zone->MaxX, 1e-6) || !FMath::IsNearlyEqual(R->MinZ, Zone->MinZ, 1e-6) ||
			!FMath::IsNearlyEqual(R->MaxZ, Zone->MaxZ, 1e-6)) return false;
	}
	Zone->MinX = Bounds.MinX; Zone->MaxX = Bounds.MaxX; Zone->MinZ = Bounds.MinZ; Zone->MaxZ = Bounds.MaxZ;
	for (const FString& Path : RectAliases) HandleRects.FindChecked(Path) = Bounds;
	return true;
}

bool AS47Web::RecessSaroVending(bool bApply)
{
	// Unreal-only: use the new Operations bay without moving the archive or changing
	// any vending use/album/material identity. Validate every coupled part first.
	const FVector Original(1.35, 0, 6.2), Offset(0, 0, .35);
	const int32 Group = Handle(TEXT("annex.objs.vending")), Parent = Handle(TEXT("annex.interior"));
	if (!Nodes.IsValidIndex(Group) || Nodes[Group].Parent != Parent || !Nodes[Group].Comp.IsValid() ||
		!Nodes[Group].Q.Equals(FQuat::Identity, .0001) || !Nodes[Group].S.Equals(FVector::OneVector, .0001) ||
		!NodeWorldThree(Parent).Equals(FTransform::Identity, .0001)) return false;
	const FVector Current = NodeWorldThree(Group).GetLocation();
	const bool bMoved = Current.Equals(Original + Offset, .0001);
	if (!bMoved && !Current.Equals(Original, .0001)) return false;
	const FVector ExistingOffset = bMoved ? Offset : FVector::ZeroVector;
	const FVector ItemMin = FVector(.95, 0, 5.835) + ExistingOffset;
	const FVector ItemMax = FVector(1.75, 1.8, 6.56) + ExistingOffset;
	FS47WebItem* Item = ItemList.FindByPredicate([](const FS47WebItem& I) { return I.Id == TEXT("vending"); });
	const FBox Actual = ObjAt(Group).WorldBox();
	if (!Item || Item->Node != Group || !Item->bBox || !Item->Min.Equals(ItemMin, .003) ||
		!Item->Max.Equals(ItemMax, .003) || !Actual.IsValid || !Actual.Min.Equals(ItemMin, .003) || !Actual.Max.Equals(ItemMax, .003)) return false;
	// No relocation without the completed native bay. Its east wall and closed leaf
	// leave the original 0.8m-wide machine clear at z=6.185..6.91.
	const FS47Obj Annex = ObjAt(Handle(TEXT("annex.group")));
	const FS47Obj Partition = Annex.Find(TEXT("office:partitionRight"));
	const FS47Obj Hinge = Annex.Find(TEXT("office:doorHinge"));
	if (!Partition || !Hinge || !Partition.WorldPosition().Equals(FVector(1.5, 1.4, 7.2), .0001) ||
		!Hinge.WorldPosition().Equals(FVector(-.03, 0, 7.20), .0001)) return false;
	auto* Walk = Walks.Find(TEXT("saro"));
	FS47Area* Alias = HandleRects.Find(TEXT("annex.colliders[0]"));
	if (!Walk || !Alias || !Alias->bValid) return false;
	const double Front = 5.8 + ExistingOffset.Z, Back = 6.6 + ExistingOffset.Z;
	if (!FMath::IsNearlyEqual(Alias->MinX, .93, 1e-6) || !FMath::IsNearlyEqual(Alias->MaxX, 1.77, 1e-6) ||
		!FMath::IsNearlyEqual(Alias->MinZ, Front, 1e-6) || !FMath::IsNearlyEqual(Alias->MaxZ, Back, 1e-6)) return false;
	const TArray<FString> ColliderAliases = {TEXT("annex.colliders[0]"), TEXT("world.d.player.colliders[32]"), TEXT("world.d.saro.colliders[32]")};
	for (const FString& Path : ColliderAliases)
	{
		const FS47Area* R = HandleRects.Find(Path);
		if (!R || !R->bValid || !FMath::IsNearlyEqual(R->MinX, Alias->MinX, 1e-6) || !FMath::IsNearlyEqual(R->MaxX, Alias->MaxX, 1e-6) ||
			!FMath::IsNearlyEqual(R->MinZ, Alias->MinZ, 1e-6) || !FMath::IsNearlyEqual(R->MaxZ, Alias->MaxZ, 1e-6)) return false;
	}
	FS47Rect* Collider = nullptr;
	for (FS47Rect& R : Walk->Value) if (FMath::IsNearlyEqual(R.MinX, .93, 1e-6) && FMath::IsNearlyEqual(R.MaxX, 1.77, 1e-6) &&
		FMath::IsNearlyEqual(R.MinZ, Front, 1e-6) && FMath::IsNearlyEqual(R.MaxZ, Back, 1e-6))
	{
		if (Collider || !R.bEnabled) return false;
		Collider = &R;
	}
	if (!Collider) return false;
	const int32 ScreenMat = HandleMat(TEXT("annex.screens[0]")), Set = FloodSet(TEXT("annex"));
	if (ScreenMat < 0 || !FloodSets.IsValidIndex(Set) || !FloodSets[Set].Pos.IsValidIndex(2)) return false;
	FScreenLight* Screen = nullptr;
	for (FScreenLight& S : ScreenLights) if (Nodes.IsValidIndex(S.Node) && Nodes[S.Node].Parent == Group && Nodes[S.Node].Mats.Contains(ScreenMat))
	{
		if (Screen || S.Screen != -1 || !S.Light.IsValid()) return false;
		Screen = &S;
	}
	if (!Screen) return false;
	const FBox Pane = ObjAt(Screen->Node).WorldBox();
	if (!Pane.IsValid || FVector::Distance(ToThree(Screen->Light->GetComponentLocation()), Pane.GetCenter()) > .10) return false;
	const FLinearColor Pool = FloodSets[Set].Pos[2];
	if (!FVector(Pool.R, Pool.G, Pool.B).Equals(FVector(1.35, 1.2, 5.6) + ExistingOffset, .0001)) return false;
	FPoolLight* NativePool = nullptr;
	for (FPoolLight& P : PoolLights) if (P.Set == Set && P.Slot == 2)
	{
		if (NativePool || !P.Light.IsValid()) return false;
		NativePool = &P;
	}
	if (!NativePool) return false;
	if (bMoved && !NativePool->Light->GetComponentLocation().Equals(ToUE(FVector(Pool.R, Pool.G, Pool.B)), .1)) return false;
	if (!bApply || bMoved) return true;
	// All references are now proven. SetPosition propagates the original group to its
	// screen and body; world-root-attached native lights must follow explicitly.
	SetPosition(Group, Nodes[Group].P + Offset);
	Item->Min += Offset; Item->Max += Offset;
	Collider->MinZ += Offset.Z; Collider->MaxZ += Offset.Z;
	for (const FString& Path : ColliderAliases)
	{
		FS47Area& R = HandleRects.FindChecked(Path); R.MinZ += Offset.Z; R.MaxZ += Offset.Z;
	}
	Screen->Light->AddWorldOffset(ToUE(Offset));
	FloodSets[Set].Pos[2].B += float(Offset.Z);
	NativePool->Light->SetWorldLocation(ToUE(FVector(Pool.R, Pool.G, Pool.B) + Offset));
	// The existing pool suppression, intensity, colour, power/flicker and screen
	// material remain unchanged; the physical pane continues to drive them.
	UploadFlood(Set);
	return true;
}

bool AS47Web::RehouseSaroCorridorLights(bool bApply)
{
	const int32 Set = FloodSet(TEXT("annex"));
	const FS47Obj Room = ObjAt(Handle(TEXT("annex.group"))).Find(TEXT("office:authoredRoom"));
	const FS47WebNode* RN = Node(Room.I);
	UStaticMeshComponent* Mesh = RN ? Cast<UStaticMeshComponent>(RN->Comp.Get()) : nullptr;
	if (!Mesh || !Mesh->GetStaticMesh() || Set < 0) return false;
	struct FBinding { int32 Node, Geo, Pool; double X; const TCHAR* Material; };
	const FBinding Bindings[] = {{484,316,0,-3.7,TEXT("M_Office_CorridorTubeWest")}, {485,317,1,.2,TEXT("M_Office_CorridorTubeEast")}};
	TArray<FFixtureLight*> Found; TArray<int32> Slots;
	const auto PoolKey = [](int32 Group, int32 Slot) { return (uint64(uint32(Group)) << 32) | uint32(Slot); };
	for (const FBinding& B : Bindings)
	{
		if (!Nodes.IsValidIndex(B.Node) || Nodes[B.Node].Geo != B.Geo || !SuppressedPools.Contains(PoolKey(Set,B.Pool))) return false;
		FFixtureLight* Fixture = nullptr;
		for (FFixtureLight& F : FixtureLights) if (F.Node == B.Node && F.Set == Set && F.Slot == B.Pool)
		{ if (Fixture) return false; Fixture = &F; }
		const int32 Slot = Mesh->GetMaterialIndex(B.Material);
		if (!Fixture || !Fixture->Light.IsValid() || !Fixture->Diffuser.IsValid() || Slot < 0) return false;
		if (!bApply && (!Fixture->NativeDiffuser.IsValid() || Mesh->GetMaterial(Slot) != Fixture->NativeDiffuser.Get() ||
			!Fixture->Light->GetComponentLocation().Equals(ToUE(FVector(B.X,2.696,5.7)), .02) ||
			!FMath::IsNearlyEqual(Fixture->Light->SourceWidth,124.f,.01f) || !FMath::IsNearlyEqual(Fixture->Light->SourceHeight,30.f,.01f))) return false;
		Found.Add(Fixture); Slots.Add(Slot);
	}
	if (!bApply) return true;
	for (int32 I=0; I<UE_ARRAY_COUNT(Bindings); ++I)
	{
		const FBinding& B = Bindings[I]; FFixtureLight& F = *Found[I];
		URectLightComponent* Light = F.Light.Get();
		Light->SetWorldLocation(ToUE(FVector(B.X,2.696,5.7)));
		Light->SetWorldRotation(FRotationMatrix::MakeFromXY(FVector(0,0,-1),FVector(1,0,0)).Rotator());
		Light->SetSourceWidth(124); Light->SetSourceHeight(30);
		// The native SARO room pass keeps these exact drivers while using neutral
		// warm-white tubes; the opt-out retains the earlier cool corridor reference.
		F.Color = Hex(FParse::Param(FCommandLine::Get(), TEXT("S47SaroRoomsOff")) ? 0xeef3ff : 0xfff3df);
		Light->SetLightColor(F.Color); F.LastColor = FLinearColor(-1, -1, -1); // (SARO-INSIDE: its look is laid on again at the next update)
		// Keep the existing 32lm tube, power/dimming/flicker and pool suppression.
		if (!F.NativeDiffuser.IsValid())
		{
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Mesh->GetMaterial(Slots[I]),this);
			D->SetVectorParameterValue(TEXT("TextureTint"),FLinearColor(.55f,.55f,.53f));
			Mesh->SetMaterial(Slots[I],D); F.NativeDiffuser=D; KeepMids.Add(D);
		}
		F.LastK=-1;
		if (UPrimitiveComponent* Old=Cast<UPrimitiveComponent>(Nodes[B.Node].Comp.Get()))
		{ Old->SetHiddenInGame(true); Old->SetCastShadow(false); Old->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
	}
	UpdateFixtureLighting();
	return true;
}

bool AS47Web::RehouseSaroRecordsLights(UStaticMeshComponent* Ceiling, bool bApply)
{
	const int32 Set = FloodSet(TEXT("annex"));
	if (!Ceiling || !Ceiling->GetStaticMesh() || Set < 0) return false;
	// The tired tube (node 490, the flicker's slot 4) stays over the table's west end; the other (491, slot 3) moves from (-2.4, 9.4)
	// into the same row over the east end, so the south third of the room and the nook behind the second shelving stay dim. Two
	// lamps of different age: a cool white that has gone a little green, and a warmer, weaker one.
	struct FBinding { int32 Node, Geo, Pool; FVector At; const TCHAR* Material; uint32 Hex; float Lumens; };
	const FBinding Bindings[] = {{490,321,4,FVector(-4.6,2.688,8.0),TEXT("M_Rec_TrofferLensA"),0xf2f6e4,34.f}, {491,322,3,FVector(-2.2,2.688,8.0),TEXT("M_Rec_TrofferLensB"),0xffefd0,29.f}};
	TArray<FFixtureLight*> Found; TArray<int32> Slots;
	for (const FBinding& B : Bindings)
	{
		if (!Nodes.IsValidIndex(B.Node) || Nodes[B.Node].Geo != B.Geo) return false;
		FFixtureLight* Fixture = nullptr;
		for (FFixtureLight& F : FixtureLights) if (F.Node == B.Node && F.Set == Set && F.Slot == B.Pool)
		{ if (Fixture) return false; Fixture = &F; }
		const int32 Slot = Ceiling->GetMaterialIndex(B.Material);
		if (!Fixture || !Fixture->Light.IsValid() || Slot < 0) return false;
		if (!bApply && (!Fixture->NativeDiffuser.IsValid() || Ceiling->GetMaterial(Slot) != Fixture->NativeDiffuser.Get() ||
			!Fixture->Light->GetComponentLocation().Equals(ToUE(B.At), .02))) return false;
		Found.Add(Fixture); Slots.Add(Slot);
	}
	if (!bApply) return true;
	for (int32 I=0; I<UE_ARRAY_COUNT(Bindings); ++I)
	{
		const FBinding& B = Bindings[I]; FFixtureLight& F = *Found[I];
		URectLightComponent* Light = F.Light.Get();
		Light->SetWorldLocation(ToUE(B.At));
		Light->SetWorldRotation(FRotationMatrix::MakeFromXY(FVector(0,0,-1),FVector(1,0,0)).Rotator());
		// the lens of a 0.6 x 1.2 m troffer: a broad source, so shadows under the shelves and the table are soft at their edges and deep inside
		Light->SetSourceWidth(108); Light->SetSourceHeight(48);
		Light->SetBarnDoorAngle(84.f); Light->SetBarnDoorLength(4.f);
		Light->SetAttenuationRadius(720.f);
		F.Color = Hex(B.Hex); F.Lumens = B.Lumens;
		Light->SetLightColor(F.Color); F.LastColor = FLinearColor(-1, -1, -1); // (SARO-INSIDE: its look is laid on again at the next update)
		if (!F.NativeDiffuser.IsValid())
		{
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Ceiling->GetMaterial(Slots[I]),this);
			Ceiling->SetMaterial(Slots[I],D); F.NativeDiffuser=D; KeepMids.Add(D);
		}
		F.LastK=-1;
		if (UPrimitiveComponent* Old=Cast<UPrimitiveComponent>(Nodes[B.Node].Comp.Get()))
		{ Old->SetHiddenInGame(true); Old->SetCastShadow(false); }
	}
	UpdateFixtureLighting();
	return true;
}

URectLightComponent* AS47Web::RehouseSaroRecordsLamp(const FVector& AtUE, bool bApply)
{
	const int32 Set = FloodSet(TEXT("annex"));
	FFixtureLight* Fixture = nullptr;
	for (FFixtureLight& F : FixtureLights) if (F.Set == Set && F.Slot == 5) { if (Fixture) return nullptr; Fixture = &F; }
	if (Set < 0 || !Fixture || !Fixture->Light.IsValid()) return nullptr;
	URectLightComponent* Light = Fixture->Light.Get();
	if (!bApply) return Light;
	// A small bulb high inside the shade: the shade's own edges shape the pool on the table top (the old source hung under the
	// shade and threw a hard-edged cone past the table onto the floor). A warm 60 W lamp, a third of the tubes' light.
	Light->SetWorldLocation(AtUE);
	Light->SetWorldRotation(FRotationMatrix::MakeFromXY(FVector(0,0,-1),FVector(1,0,0)).Rotator());
	Light->SetSourceWidth(11); Light->SetSourceHeight(2.5f);
	Light->SetBarnDoorAngle(88.f); Light->SetBarnDoorLength(1.f);
	Light->SetAttenuationRadius(260.f);
	Fixture->Color = FLinearColor(1.f,.72f,.42f); Fixture->Lumens = 12.f;
	Light->SetLightColor(Fixture->Color);
	Fixture->LastK = -1;
	UpdateFixtureLighting();
	return Light;
}

// ---------- items ----------

const FS47WebItem* AS47Web::Item(const FString& Id) const
{
	return ItemList.FindByPredicate([&](const FS47WebItem& I) { return I.Id == Id; });
}

const FS47WebItem* AS47Web::ItemOf(const UPrimitiveComponent* C) const
{
	const int32* N = CompNode.Find(C);
	if (!N) return nullptr;
	for (int32 I = *N; I >= 0; I = Nodes[I].Parent)
	{
		if (const int32* It = NodeItem.Find(I)) return &ItemList[*It];
	}
	return nullptr;
}

FVector AS47Web::PropLocation(const FString& Id) const
{
	if (const FS47WebItem* I = Item(Id))
	{
		if (I->bBox) return ToUE((I->Min + I->Max) * 0.5);
		return WorldUE(I->Node);
	}
	const int32 H = Handle(TEXT("room.objs.") + Id);
	return H >= 0 ? WorldUE(H) : FVector::ZeroVector;
}

// ---------- the control room ----------

void AS47Web::SetLever(bool bOn)
{
	// applyK3: open (off) -0.6, closed (on) 0.6 about z
	if (LeverNode < 0) return;
	const FVector E = EulerXYZ(Nodes[LeverNode].Q);
	SetRotation(LeverNode, E.X, E.Y, bOn ? 0.6 : -0.6);
}

void AS47Web::SetLed(int32 Index, bool bOn)
{
	if (!RackLedOn.IsValidIndex(Index)) return;
	RackLedOn[Index] = bOn;
	DrawRackIndicator(Index);
	// A late boot/flicker callback during SARO's cut may change state, never relight the bank.
	UpdateIndicatorLighting(SaroLightingPower());
}

void AS47Web::SetLeds(bool bOn)
{
	for (int32 i = 0; i < LedCount(); ++i) SetLed(i, bOn);
}

void AS47Web::FlickerLed()
{
	const int32 I = FMath::RandRange(0, LedCount() - 1);
	SetLed(I, FMath::FRand() >= 0.3f);
}

void AS47Web::SetCrtPowered(int32 Screen, bool bOn)
{
	if (!CrtOn.IsValidIndex(Screen)) return;
	CrtOn[Screen] = bOn;
	if (CrtMids.IsValidIndex(Screen) && CrtMids[Screen]) CrtMids[Screen]->SetVectorParameterValue(TEXT("Color"), bOn ? FLinearColor::White : Hex(0x0d1410));
}

void AS47Web::SetCrtPicture(int32 Screen, UTexture* Picture)
{
	if (!CrtMids.IsValidIndex(Screen) || !CrtMids[Screen]) return;
	CrtMids[Screen]->SetTextureParameterValue(TEXT("Map"), Picture ? Picture : static_cast<UTexture*>(CrtTarget(Screen)));
	// (a screen in use is lit; after, it is as its power says)
	CrtMids[Screen]->SetVectorParameterValue(TEXT("Color"), Picture || IsCrtPowered(Screen) ? FLinearColor::White : Hex(0x0d1410));
}

bool AS47Web::CrtGlass(int32 Screen, FVector& Centre, FVector& Up, FVector& Across, FVector2D& Size) const
{
	if (Screen < 0 || Screen >= 4 || CrtMat[Screen] < 0) return false;
	// the plane drawn with the screen's material (ControlRoom.ts: plane(g, w, h, crt.mat), fitted to
	// the model's glass): its mesh's flat box, turned and scaled as the component is
	for (const FS47WebNode& N : Nodes)
	{
		const UStaticMeshComponent* M = Cast<UStaticMeshComponent>(N.Comp.Get());
		if (!M || !M->GetStaticMesh() || !N.Mats.Contains(CrtMat[Screen])) continue;
		const FBox B = M->GetStaticMesh()->GetBoundingBox();
		const FTransform& T = M->GetComponentTransform();
		const FVector Ext = B.GetExtent();
		const int32 Thin = Ext.X <= Ext.Y && Ext.X <= Ext.Z ? 0 : Ext.Y <= Ext.Z ? 1 : 2;
		const int32 A0 = Thin == 0 ? 1 : 0, A1 = Thin == 2 ? 1 : 2;
		FVector Axis[3] = { FVector::XAxisVector, FVector::YAxisVector, FVector::ZAxisVector };
		FVector D0 = T.TransformVector(Axis[A0] * Ext[A0] * 2), D1 = T.TransformVector(Axis[A1] * Ext[A1] * 2);
		if (FMath::Abs(D0.GetSafeNormal().Z) > FMath::Abs(D1.GetSafeNormal().Z)) Swap(D0, D1);
		Centre = T.TransformPosition(B.GetCenter());
		Across = D0.GetSafeNormal();
		Up = D1.GetSafeNormal() * (D1.Z < 0 ? -1.0 : 1.0);
		Size = FVector2D(D0.Size(), D1.Size());
		return Size.X > 1.0 && Size.Y > 1.0;
	}
	return false;
}

void AS47Web::SetCrtGlow(float Intensity)
{
	if (CrtLight.IsValid()) CrtLight->SetIntensity(Intensity * 1.5f);
}

void AS47Web::SetPrinterPaper(float Share)
{
	if (PaperNode < 0) return;
	SetVisible(PaperNode, Share >= 0.f);
	if (Share >= 0.f) SetScale(PaperNode, FVector(Nodes[PaperNode].S.X, FMath::Clamp(Share, 0.001f, 1.f), Nodes[PaperNode].S.Z));
}

void AS47Web::SetHandsetVisible(bool bOn) { if (HandsetNode >= 0) SetVisible(HandsetNode, bOn); }
bool AS47Web::IsMugVisible() const { return MugNode >= 0 && Nodes[MugNode].bVis; }
void AS47Web::SetJacketVisible(bool bOn) { if (JacketNode >= 0) SetVisible(JacketNode, bOn); }

void AS47Web::SetCoffeeLevel(double Y) { CoffeeY = Y; ApplyCoffee(); }

void AS47Web::ApplyCoffee()
{
	if (CoffeeNode < 0) return;
	SetVisible(CoffeeNode, CoffeeState > 0 && !bMugAway); // VISIBLE-GEAR-20261114: no coffee left floating where the mug was
	const FS47WebNode& N = Nodes[CoffeeNode];
	SetPosition(CoffeeNode, FVector(N.P.X, CoffeeY, N.P.Z));
}

void AS47Web::DropMug()
{
	if (MugNode < 0 || !Nodes[MugNode].bVis || MugFall) return;
	MugFall = FMugFall{ 0.f, FVector(0, 0, -0.5), 6.f + FMath::FRand() * 3.f, 0, EulerXYZ(Nodes[MugNode].Q) };
}

void AS47Web::SetMugAway(bool bAway)
{
	if (MugNode < 0 || bAway == bMugAway) return;
	bMugAway = bAway;
	SetVisible(MugNode, !bAway);
	ApplyCoffee();
	if (bAway)
	{
		// the mug's parts and its use's own node, and all under them: no ray stops on them while it is away
		TArray<int32> Open = { MugNode };
		if (const FS47WebItem* E = Item(TEXT("mug")); E && E->Node >= 0) Open.Add(E->Node);
		TSet<int32> Seen;
		while (!Open.IsEmpty())
		{
			const int32 N = Open.Pop(EAllowShrinking::No);
			if (!Nodes.IsValidIndex(N) || Seen.Contains(N)) continue;
			Seen.Add(N);
			if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(Nodes[N].Comp.Get()))
			{
				MugAwayCollision.Add({ P, uint8(P->GetCollisionEnabled()) });
				P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
			Open.Append(Nodes[N].Children);
		}
	}
	else
	{
		for (const auto& Was : MugAwayCollision) if (UPrimitiveComponent* P = Was.Key.Get()) P->SetCollisionEnabled(ECollisionEnabled::Type(Was.Value));
		MugAwayCollision.Reset();
	}
}

void AS47Web::ResetMug()
{
	MugFall.Reset();
	if (MugNode < 0) return;
	SetVisible(MugNode, true);
	SetLocal(MugNode, MugHome, FQuat::Identity, Nodes[MugNode].S);
}

void AS47Web::SetClock(double Seconds)
{
	const double S = FMath::Fmod(Seconds, 60.0), M = FMath::Fmod(Seconds / 60.0, 60.0), H = FMath::Fmod(Seconds / 3600.0, 12.0);
	if (HandS >= 0) SetRotation(HandS, 0, 0, -FMath::FloorToDouble(S) / 60.0 * PI * 2);
	if (HandM >= 0) SetRotation(HandM, 0, 0, -M / 60.0 * PI * 2);
	if (HandH >= 0) SetRotation(HandH, 0, 0, -H / 12.0 * PI * 2);
}

void AS47Web::SetLightsScale(float Ceiling, float Lamps)
{
	for (int32 i = 0; i < CeilingLights.Num(); ++i) if (CeilingLights[i].IsValid()) CeilingLights[i]->SetIntensity(CeilingBase[i] * Ceiling);
	for (int32 i = 0; i < LampLights.Num(); ++i) if (LampLights[i].IsValid()) LampLights[i]->SetIntensity(LampBase[i] * Lamps);
}

void AS47Web::SetTubes(bool bOn, int32 KeepOff)
{
	for (int32 K = 0; K < TubeNodes.Num(); ++K) SetTube(K, bOn && K != KeepOff);
}

bool AS47Web::TubeLit(int32 K) const
{
	if (!TubePowered.IsValidIndex(K) || !TubePowered[K]) return false;
	// N1110 (PLAY-31-34): a tube that has gone out for good stays dark through a power return, Continue and a change of area.
	const US47Main* Main = US47Main::Get(this);
	return !(Main && Main->Freeform && Main->Freeform->TubeBroken(K));
}

void AS47Web::SetTube(int32 K, bool bLit)
{
	if (TubePowered.IsValidIndex(K)) TubePowered[K] = bLit;
}

// ---------- the dishes ----------

void AS47Web::SnapDish(int32 I, double Az, double El)
{
	if (!Dishes.IsValidIndex(I)) return;
	FDish& D = Dishes[I];
	D.CurAz = D.TgtAz = Az; D.CurEl = D.TgtEl = El;
	bDishesDirty = true;
}

void AS47Web::PointDishes(double Az, double El, double Slew)
{
	for (int32 I = 0; I < Dishes.Num(); ++I) PointDish(I, Az, El, Slew);
}

bool AS47Web::PointDish(int32 I, double Az, double El, double Slew, bool bLocal)
{
 if (!Dishes.IsValidIndex(I) || !FMath::IsFinite(Az) || !FMath::IsFinite(El)) return false;
 FDish& D = Dishes[I];
 if (!D.bRemoteAvailable && !bLocal) return false;
 D.TgtAz = Az; D.TgtEl = FMath::Clamp(El, -5., 90.);
 if (Slew > 0 && FMath::IsFinite(Slew)) D.Slew = Slew;
 return true;
}

void AS47Web::SetDishRemoteAvailable(int32 I, bool bAvailable)
{
 if (!Dishes.IsValidIndex(I)) return;
 FDish& D = Dishes[I];
 if (D.bRemoteAvailable && !bAvailable) { D.TgtAz = D.CurAz; D.TgtEl = D.CurEl; }
 D.bRemoteAvailable = bAvailable;
}

void AS47Web::SnapDishes(double Az, double El)
{
	for (FDish& D : Dishes) { D.CurAz = D.TgtAz = Az; D.CurEl = D.TgtEl = El; }
	DrawDishes();
}

bool AS47Web::DishMoving(int32 I) const
{
	if (!Dishes.IsValidIndex(I)) return false;
	return FMath::Abs(Dishes[I].CurAz - Dishes[I].TgtAz) > 0.05 || FMath::Abs(Dishes[I].CurEl - Dishes[I].TgtEl) > 0.05;
}

void AS47Web::DishComponents(TArray<UPrimitiveComponent*>& Out) const
{
	for (const FDishPart& P : DishParts)
		if (Nodes.IsValidIndex(P.Node))
			if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(Nodes[P.Node].Comp.Get())) Out.AddUnique(C);
}

bool AS47Web::DishesMoving() const
{
	for (int32 i = 0; i < Dishes.Num(); ++i) if (DishMoving(i)) return true;
	return false;
}

void AS47Web::DrawDishes()
{
	// Dish.matrices: root at (x, 0, z) scaled; az = root * T(0, 7.8, 0) * Ry(-az); el = az * T(0, 4.6, 0) * Rx(-(90 - el))
	// (7.8 and 4.6 are DishRigNow's defaults; the AnyMachine dish brings its own axes and a mesh scale)
	const FDishRig& DishGeo = DishRigNow;
	for (const FDishPart& P : DishParts)
	{
		UInstancedStaticMeshComponent* I = P.Node >= 0 ? Cast<UInstancedStaticMeshComponent>(Nodes[P.Node].Comp.Get()) : nullptr;
		if (!I) continue;
		for (int32 k = 0; k < P.DishIdx.Num() && k < I->GetInstanceCount(); ++k)
		{
			if (!Dishes.IsValidIndex(P.DishIdx[k])) continue;
			const FDish& D = Dishes[P.DishIdx[k]];
			double Root[16], Az[16], El[16], T[16], R[16], Sized[16];
			Compose(FVector(D.X, 0, D.Z), FQuat::Identity, FVector(D.Scale), Root);
			double* Out = Root;
			if (P.Level >= 1)
			{
				Compose(FVector(0, DishGeo.AzY, 0), FQuat::Identity, FVector::OneVector, T);
				Compose(FVector::ZeroVector, Euler(0, -D.CurAz * DEG, 0), FVector::OneVector, R);
				Multiply(Root, T, Az); Multiply(Az, R, Az);
				Out = Az;
			}
			if (P.Level >= 2)
			{
				Compose(FVector(0, DishGeo.ElRise, 0), FQuat::Identity, FVector::OneVector, T);
				Compose(FVector::ZeroVector, Euler(-(90 - D.CurEl) * DEG, 0, 0), FVector::OneVector, R);
				Multiply(Az, T, El); Multiply(El, R, El);
				Out = El;
			}
			if (DishGeo.MeshScale != 1)
			{
				Compose(FVector::ZeroVector, FQuat::Identity, FVector(DishGeo.MeshScale), T);
				Multiply(Out, T, Sized);
				Out = Sized;
			}
			I->UpdateInstanceTransform(k, MatToUE(Out), false, k == P.DishIdx.Num() - 1, true);
		}
	}
	// DishArray.refresh: the red aircraft lamps on top, BEACON (0, APEX_Y + 0.9, 0) in each dish's el
	if (FS47GlowPoints* B = Glow(TEXT("ext.dishArray.beacons.points")))
	{
		for (int32 i = 0; i < Dishes.Num() && i < B->Num(); ++i)
		{
			const FDish& D = Dishes[i];
			double Root[16], T[16], R[16], Az[16], El[16];
			Compose(FVector(D.X, 0, D.Z), FQuat::Identity, FVector(D.Scale), Root);
			Compose(FVector(0, DishGeo.AzY, 0), FQuat::Identity, FVector::OneVector, T);
			Compose(FVector::ZeroVector, Euler(0, -D.CurAz * DEG, 0), FVector::OneVector, R);
			Multiply(Root, T, Az); Multiply(Az, R, Az);
			Compose(FVector(0, DishGeo.ElRise, 0), FQuat::Identity, FVector::OneVector, T);
			Compose(FVector::ZeroVector, Euler(-(90 - D.CurEl) * DEG, 0, 0), FVector::OneVector, R);
			Multiply(Az, T, El); Multiply(El, R, El);
			const double Y = DishGeo.Beacon; // Dish.ts BEACON: APEX_Y + 0.9, APEX_Y = 1.1 + F (the AnyMachine dish: its feed lamp)
			B->SetPosition(i, FVector(El[4] * Y + El[12], El[5] * Y + El[13], El[6] * Y + El[14]));
		}
	}
}

// ---------- the world's own life ----------

FS47GlowPoints* AS47Web::Glow(int32 Node)
{
	TSharedPtr<FS47GlowPoints>* G = Glows.Find(Node);
	return G ? G->Get() : nullptr;
}

void AS47Web::UpdateGlows(double T)
{
	for (auto& KV : Glows) if (KV.Value.IsValid()) KV.Value->Update(T);
}

UMaterialInstanceDynamic* AS47Web::CopyMid(UMaterialInstanceDynamic* Of)
{
	if (!Of) return nullptr;
	UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Of->Parent.Get() ? Of->Parent.Get() : Of, this);
	D->CopyParameterOverrides(Of);
	for (auto& KV : FloodMids)
	{
		if (KV.Value.Contains(Of)) { KV.Value.Add(D); break; }
	}
	KeepMids.Add(D);
	return D;
}

void AS47Web::SetEnvScalar(const FName& Name, float V)
{
	if (UMaterialParameterCollectionInstance* E = Env ? GetWorld()->GetParameterCollectionInstance(Env) : nullptr) E->SetScalarParameterValue(Name, V);
}

UStaticMesh* AS47Web::GeoMesh(int32 Geo) const
{
	return GeoPaths.IsValidIndex(Geo) ? LoadObject<UStaticMesh>(nullptr, *GeoPaths[Geo]) : nullptr;
}

void AS47Web::SetFogColor(const FLinearColor& C)
{
	if (C == FogColor) return;
	FogColor = C;
	if (UMaterialParameterCollectionInstance* E = Env ? GetWorld()->GetParameterCollectionInstance(Env) : nullptr) E->SetVectorParameterValue(TEXT("FogColor"), C);
	UpdateNativeFog();
}

void AS47Web::SetHemiIntensity(float Intensity)
{
	const FHemi* H = Hemis.Find(CurrentArea);
	if (!H) H = Hemis.Find(TEXT("saro"));
	UMaterialParameterCollectionInstance* E = Env ? GetWorld()->GetParameterCollectionInstance(Env) : nullptr;
	if (!H || !E) return;
	E->SetVectorParameterValue(TEXT("HemiSky"), FLinearColor::Black);
	E->SetVectorParameterValue(TEXT("HemiGround"), FLinearColor::Black);
}

// ---------- doors ----------

AS47Web::FDoor* AS47Web::DoorByItem(const FString& ItemId) { return Doors.FindByPredicate([&](const FDoor& D) { return D.Inter == ItemId; }); }
const AS47Web::FDoor* AS47Web::DoorByItem(const FString& ItemId) const { return Doors.FindByPredicate([&](const FDoor& D) { return D.Inter == ItemId; }); }
bool AS47Web::IsDoor(const FString& ItemId) const { return DoorByItem(ItemId) != nullptr; }
bool AS47Web::IsDoorOpen(const FString& ItemId) const { const FDoor* D = DoorByItem(ItemId); return D && D->bOpen; }
FString AS47Web::DoorLabel(const FString& ItemId) const
{
	const FDoor* D = DoorByItem(ItemId);
	return D ? FString::Printf(TEXT("%s %s"), D->bOpen ? TEXT("Close") : TEXT("Open"), *D->Name) : FString();
}

// ENTRANCE-USABLE-20261204 (critic d255, the first minutes of a new game: the visitor entrance swung out onto the ramp's landing, its
// open leaf (x -7.3..-6.3, z 5.12..5.32) 12 cm from the south rail's collider (z 4.7..5.0), so from the landing's south corner and
// along the wall there was no way past it into the doorway; only straight up the ramp). s47.saro.EntranceInward 1 (default): the
// leaf swings into the hall instead (the export's own swing turned the other way about the same hinge, its walk rect mirrored over
// the hinge's plane: x -6.24..-5.24 along the corridor's south side, which leaves the corridor more than a metre), and the landing is
// clear. A leaf opened onto the player is not made a wall under them (it is when the door is next opened). 0 = as before.
static TAutoConsoleVariable<int32> CVarEntranceInward(TEXT("s47.saro.EntranceInward"), 1,
	TEXT("ENTRANCE-USABLE-20261204: 1 SARO's visitor entrance swings into the hall, so the ramp's landing stays clear. 0 = as before (it swings out onto the landing)."), ECVF_Default);

bool AS47Web::InwardDoor(const FDoor& D)
{
	return CVarEntranceInward.GetValueOnGameThread() != 0 && D.Id == TEXT("exit") && D.Area == TEXT("saro") && D.Shut.Num() == 1 && D.Shut[0].Num() >= 16;
}

FS47Rect AS47Web::MirrorLeafX(const FS47Rect& R, double HingeX)
{
	FS47Rect M = R;
	M.MinX = 2 * HingeX - R.MaxX; M.MaxX = 2 * HingeX - R.MinX;
	return M;
}

FQuat AS47Web::SwingTurned(const FQuat& Shut, const FQuat& Open)
{
	// the same turn about the same axis, the other way: Shut * (Shut^-1 * Open)^-1
	return (Shut * (Shut.Inverse() * Open).Inverse()).GetNormalized();
}

void AS47Web::AdoptFloodMid(UMaterialInstanceDynamic* Mid, int32 MatId)
{
	if (!Mid) return;
	KeepMids.AddUnique(Mid);
	if (const int32* Fs = MatFloodSet.Find(MatId)) FloodMids.FindOrAdd(*Fs).AddUnique(Mid);
}

void AS47Web::ApplyDoor(FDoor& D, double K)
{
	D.K = K;
	const bool bInward = InwardDoor(D);
	for (int32 m = 0; m < D.MovedNodes.Num(); ++m)
	{
		if (D.Shut[m].Num() < 16 || D.Open[m].Num() < 16) continue;
		FVector P0, S0, P1, S1; FQuat Q0, Q1;
		Decompose(D.Shut[m].GetData(), P0, Q0, S0);
		Decompose(D.Open[m].GetData(), P1, Q1, S1);
		if (bInward) Q1 = SwingTurned(Q0, Q1); // ENTRANCE-USABLE-20261204
		SetLocal(D.MovedNodes[m], FMath::Lerp(P0, P1, K), FQuat::Slerp(Q0, Q1, K), FMath::Lerp(S0, S1, K));
	}
}

void AS47Web::SetDoor(FDoor& D, bool bOpen, bool bInstant)
{
	const bool bChanged = D.bOpen != bOpen;
	D.bOpen = bOpen;
	auto& W = Walks.FindOrAdd(D.Area);
	for (int32 Z : D.Zones) if (W.Key.IsValidIndex(Z)) W.Key[Z].bEnabled = bOpen;
	if (D.Area == TEXT("saro") && D.Id == TEXT("exit"))
		for (FS47Rect& R : W.Value) if (R.Id == TEXT("saro:visitorDoorClosed")) R.bEnabled = !bOpen;
	if (D.Leaf)
	{
		// ENTRANCE-USABLE-20261204: the leaf's rect as it swings now (mirrored when inward); either one is taken away on closing
		const bool bInward = InwardDoor(D);
		const bool bMirror = D.Id == TEXT("exit") && D.Area == TEXT("saro") && D.Shut.Num() == 1 && D.Shut[0].Num() >= 16;
		const FS47Rect Out = *D.Leaf, In = bMirror ? MirrorLeafX(Out, D.Shut[0][12]) : Out;
		auto Find = [&W](const FS47Rect& L) { return W.Value.IndexOfByPredicate([&](const FS47Rect& R) { return R.MinX == L.MinX && R.MaxX == L.MaxX && R.MinZ == L.MinZ && R.MaxZ == L.MaxZ; }); };
		const FS47Rect& Want = bInward ? In : Out;
		if (bMirror) if (const int32 J = Find(bInward ? Out : In); J >= 0) W.Value.RemoveAt(J); // (the switch turned while it stood open)
		const int32 I = Find(Want);
		bool bOnPlayer = false;
		if (bInward && bOpen && I < 0)
		{
			const FVector P = S47Three::ToThree(Eye);
			constexpr double Radius = 0.27;
			bOnPlayer = P.X + Radius > Want.MinX && P.X - Radius < Want.MaxX && P.Z + Radius > Want.MinZ && P.Z - Radius < Want.MaxZ;
		}
		if (bOpen && I < 0 && !bOnPlayer) W.Value.Add(Want);
		if (!bOpen && I >= 0) W.Value.RemoveAt(I);
	}
	if (bInstant) { D.T0 = -1; ApplyDoor(D, bOpen ? 1 : 0); }
	else if (bChanged) { D.From = D.K; D.T0 = DoorT; }
	DoorwayPick(D);
	if (bChanged && OnDoorChanged) OnDoorChanged(D.Id, bOpen);
}

// An open leaf stands edge-on to one side of its doorway (the corridor door seen from the control
// room is a few centimetres wide), so the closed leaf's own box answers the use ray while the door
// is open: look at the doorway and close it. Pick channel only; it never blocks sight or walking.
void AS47Web::DoorwayPick(FDoor& D)
{
	if (!D.Doorway.IsValid() && D.bOpen)
	{
		const FS47WebItem* I = Item(D.Inter);
		const FS47WebNode* Hinge = Nodes.IsValidIndex(D.Proxy) ? &Nodes[D.Proxy] : nullptr;
		USceneComponent* Parent = Hinge ? Hinge->Comp.Get() : nullptr;
		if (!I || !I->bBox || !Parent || !GetWorld()) return;
		UBoxComponent* B = NewObject<UBoxComponent>(this, *FString::Printf(TEXT("Doorway_%s"), *D.Id));
		B->SetMobility(EComponentMobility::Movable); B->SetupAttachment(Parent);
		B->SetCollisionEnabled(ECollisionEnabled::QueryOnly); B->SetCollisionResponseToAllChannels(ECR_Ignore);
		B->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
		B->SetHiddenInGame(true); B->SetVisibility(false); B->RegisterComponent();
		const FVector Half = (I->Max - I->Min) * .5;
		B->SetWorldLocation(ToUE((I->Min + I->Max) * .5)); B->SetWorldRotation(FRotator::ZeroRotator);
		B->SetBoxExtent(FVector(FMath::Abs(Half.X), FMath::Abs(Half.Z), FMath::Abs(Half.Y)) * 100.0);
		AdoptNode(B, D.Proxy, FString::Printf(TEXT("doorway:%s"), *D.Id));
		D.Doorway = B;
	}
	if (UBoxComponent* B = D.Doorway.Get()) B->SetCollisionEnabled(D.bOpen ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

// PLAY2-DOORLEAF-20261124: every SARO door answers the use ray from 1.5 m in front of its shut leaf, on both sides: from an eye there
// (60 cm above the leaf's middle) toward the leaf's middle, the first thing that would hide it (shown, solid on ECC_Visibility, not
// part of the door, not within US47Inter::NearCm of a use box) lies behind the door's nearest use box (less the 10 cm slack), and that
// box is within the door's reach. Geometry only, from the built components' bounds (the rules of US47Inter::Pick and Occluded).
bool AS47Web::AuditDoorReach(TArray<FString>& Lines) const
{
	auto RayBox = [](const FVector& O, const FVector& Dir, const FBox& B, double& OutT)
	{
		double T0 = 0, T1 = 1e9;
		for (int32 A = 0; A < 3; ++A)
		{
			if (FMath::Abs(Dir[A]) < 1e-9) { if (O[A] < B.Min[A] || O[A] > B.Max[A]) return false; continue; }
			double Ta = (B.Min[A] - O[A]) / Dir[A], Tb = (B.Max[A] - O[A]) / Dir[A];
			if (Ta > Tb) Swap(Ta, Tb);
			T0 = FMath::Max(T0, Ta); T1 = FMath::Min(T1, Tb);
			if (T0 > T1) return false;
		}
		OutT = T0; return true;
	};
	bool bOk = true; int32 Checked = 0;
	for (const FDoor& D : Doors)
	{
		if (D.Area != TEXT("saro")) continue;
		if (D.bOpen || D.T0 >= 0) { Lines.Add(FString::Printf(TEXT("INFO door reach: %s open at the check, not measured"), *D.Inter)); continue; }
		const FS47WebItem* It = Item(D.Inter);
		const double Range = (It && It->Range > 0 ? It->Range : 2.4) * 100.0;
		// the shut leaf: every part under the moved nodes
		FBox Leaf(ForceInit);
		TArray<int32> Stack(D.MovedNodes);
		while (!Stack.IsEmpty())
		{
			const int32 I = Stack.Pop();
			if (!Nodes.IsValidIndex(I)) continue;
			if (const UPrimitiveComponent* P = Cast<UPrimitiveComponent>(Nodes[I].Comp.Get()); P && P->IsRegistered()) Leaf += P->Bounds.GetBox(); // (drawn or not at the check)
			Stack.Append(Nodes[I].Children);
		}
		if (!Leaf.IsValid) { Lines.Add(FString::Printf(TEXT("INFO door reach: %s has no drawn leaf here, not measured"), *D.Inter)); continue; }
		const FVector Ext = Leaf.GetExtent(), Mid = Leaf.GetCenter();
		const FVector N = Ext.X < Ext.Y ? FVector(1, 0, 0) : FVector(0, 1, 0); // the leaf's thin axis (SARO's doors stand square)
		const FBox Near = Leaf.ExpandBy(120.0);
		TArray<FBox> Use, Block;
		for (const FS47WebNode& W : Nodes)
		{
			const UPrimitiveComponent* P = Cast<UPrimitiveComponent>(W.Comp.Get());
			if (!P || !P->IsRegistered() || !P->Bounds.GetBox().Intersect(Near)) continue;
			const bool bDoor = UsableAt(P) == D.Inter;
			if (bDoor && P->IsQueryCollisionEnabled() && P->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Block) Use.Add(P->Bounds.GetBox());
			else if (!bDoor && P->IsVisible() && !P->bHiddenInGame && P->IsQueryCollisionEnabled() && P->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block && UsableAt(P).IsEmpty())
			{
				// (a shell or a long wall's box is no measure of where it stands: only leaf-sized things, 3 m at most, are counted)
				if (P->Bounds.GetBox().GetSize().GetMax() <= 300.0) Block.Add(P->Bounds.GetBox());
			}
		}
		for (const double Side : { 1.0, -1.0 })
		{
			const FVector From = Mid + N * Side * (N.Dot(Ext) + 150.0) + FVector(0, 0, 60.0), Dir = (Mid - From).GetSafeNormal();
			double TUse = 1e9, T = 0;
			for (const FBox& B : Use) if (RayBox(From, Dir, B, T)) TUse = FMath::Min(TUse, T);
			double TBlock = 1e9;
			for (const FBox& B : Block)
				if (!B.IsInside(From) && RayBox(From, Dir, B, T) && T < TBlock) // (a shell the eye stands in is the trace's start inside: looked past)
				{
					const FVector At = From + Dir * T;
					bool bAtUse = false; for (const FBox& U : Use) bAtUse |= U.ExpandBy(25.0).IsInside(At); // US47Inter::NearCm
					if (!bAtUse) TBlock = T;
				}
			const bool bGood = TUse <= Range && TBlock >= TUse - 10.0; // US47Inter::SightSlackCm
			bOk &= bGood; ++Checked;
			Lines.Add(FString::Printf(TEXT("%s door reach: %s from 1.5 m %s its leaf: use box at %.2f m (reach %.1f), first thing in the way at %s"), bGood ? TEXT("PASS") : TEXT("FAIL"),
				*D.Inter, Side > 0 ? TEXT("on the +side of") : TEXT("on the -side of"), TUse < 1e8 ? TUse / 100.0 : -1.0, Range / 100.0, TBlock < 1e8 ? *FString::Printf(TEXT("%.2f m"), TBlock / 100.0) : TEXT("none")));
		}
	}
	if (Checked == 0) Lines.Add(TEXT("INFO door reach: no SARO door measured (the station not built here)"));
	return bOk;
}

TMap<FString, bool> AS47Web::DoorStates() const
{
	TMap<FString, bool> Out;
	for (const FDoor& D : Doors) Out.Add(D.Id, D.bOpen);
	return Out;
}

TArray<FBox> AS47Web::DoorwayBoxes(const FString& Area) const
{
	TArray<FBox> Out;
	for (const FDoor& D : Doors)
		if (D.Area == Area) if (const FS47WebItem* I = Item(D.Inter)) if (I->bBox) Out.Add(FBox(I->Min.ComponentMin(I->Max), I->Min.ComponentMax(I->Max)));
	return Out;
}

TArray<FS47Rect> AS47Web::DoorZoneRects(const FString& Id) const
{
	TArray<FS47Rect> Out;
	const FDoor* D = Doors.FindByPredicate([&](const FDoor& X) { return X.Id == Id; });
	const auto* W = D ? Walks.Find(D->Area) : nullptr;
	if (W) for (int32 Z : D->Zones) if (W->Key.IsValidIndex(Z)) Out.Add(W->Key[Z]);
	return Out;
}

void AS47Web::DoorPickBoxes(const FString& InArea, TArray<UPrimitiveComponent*>& Out) const
{
	// (review: only an undrawn part that does not swing: never the leaf, nor anything under a moved node, which is how the other doors'
	// leaves hang under their pick boxes; a door's blocker is its drawn leaf)
	TSet<FString> Inters;
	TSet<int32> Moving;
	for (const FDoor& D : Doors) if (D.Area == InArea && !D.Inter.IsEmpty())
	{
		Inters.Add(D.Inter);
		TArray<int32> Stack(D.MovedNodes);
		while (!Stack.IsEmpty()) { const int32 I = Stack.Pop(); if (!Nodes.IsValidIndex(I) || Moving.Contains(I)) continue; Moving.Add(I); Stack.Append(Nodes[I].Children); }
	}
	if (Inters.IsEmpty()) return;
	for (const TPair<int32, int32>& NI : NodeItem)
	{
		if (!ItemList.IsValidIndex(NI.Value) || !Inters.Contains(ItemList[NI.Value].Id) || !Nodes.IsValidIndex(NI.Key) || Moving.Contains(NI.Key)) continue;
		UPrimitiveComponent* C = Cast<UPrimitiveComponent>(Nodes[NI.Key].Comp.Get());
		if (C && (!C->IsVisible() || C->bHiddenInGame)) Out.Add(C);
	}
}

FString AS47Web::DoorAreaOf(const FString& Id) const
{
	const FDoor* D = Doors.FindByPredicate([&](const FDoor& X) { return X.Id == Id; });
	return D ? D->Area : FString();
}

FString AS47Web::DoorItemOf(const FString& Id) const
{
	const FDoor* D = Doors.FindByPredicate([&](const FDoor& X) { return X.Id == Id; });
	return D ? D->Inter : FString();
}

void AS47Web::SetDoorById(const FString& Id, bool bOpen, bool bInstant)
{
	if (FDoor* D = Doors.FindByPredicate([&](const FDoor& X) { return X.Id == Id; })) SetDoor(*D, bOpen, bInstant);
}

bool AS47Web::ToggleDoor(const FString& ItemId)
{
	FDoor* D = DoorByItem(ItemId);
	if (!D) return false;
	auto Refuse = [this](const TCHAR* Text)
	{
		if (auto* M=US47Main::Get(this))
		{
			if (M->UI) M->UI->Toast(Text, 3);
			if (M->Audio) M->Audio->Play(TEXT("door_latch"), .25f);
		}
		return false;
	};
	if (D->bOpen && D->Area == Area())
	{
		if (const auto* M=US47Main::Get(this); M && M->IsFreeform() && M->Night && M->Night->Glimpses)
		{
			// The exported box is the closed leaf/threshold in world coordinates,
			// also used by DoorwayPick. Match it against actual native mesh bounds;
			// neither a generic alien radius nor a camera visibility test is used.
			FBox Threshold(ForceInit);
			if (const auto* I=Item(D->Inter); I && I->bBox)
			{ Threshold+=ToUE(I->Min);Threshold+=ToUE(I->Max); }
			else if (const auto* B=D->Doorway.Get()) Threshold=B->Bounds.GetBox();
			if (M->Night->Glimpses->DoorOccupied(Threshold))
				return Refuse(TEXT("The doorway is occupied. Get clear of it before closing the door."));
		}
		// Closing while standing in the threshold disabled the only walk zone
		// under the player. Resolve then had no old zone to slide back into.
		const FVector P = S47Three::ToThree(Eye);
		const auto& W = Walks.FindOrAdd(D->Area);
		constexpr double Radius = 0.27;
		// A point on the landing can still overlap the leaf when it shuts.
		// Check the footprint even though the stoop is an enabled zone.
		if (D->Area == TEXT("saro") && D->Id == TEXT("exit"))
			for (const FS47Rect& R : W.Value)
				if (R.Id == TEXT("saro:visitorDoorClosed") && P.X + Radius > R.MinX && P.X - Radius < R.MaxX &&
					P.Z + Radius > R.MinZ && P.Z - Radius < R.MaxZ)
					return Refuse(TEXT("You are in the doorway. Step clear of the threshold to close the door."));
		// Standing in the room in front of the door is not the threshold: another enabled zone
		// still holds the player, so the door closes (Tom's play test 29 October: ~30 refusals).
		bool bHeldElsewhere = false;
		for (int32 Z = 0; Z < W.Key.Num() && !bHeldElsewhere; ++Z)
		{
			const FS47Rect& R = W.Key[Z];
			bHeldElsewhere = R.bEnabled && !D->Zones.Contains(Z) && P.X >= R.MinX && P.X <= R.MaxX && P.Z >= R.MinZ && P.Z <= R.MaxZ;
		}
		if (!bHeldElsewhere) for (int32 Z : D->Zones) if (W.Key.IsValidIndex(Z))
		{
			const FS47Rect& R = W.Key[Z];
			if (P.X + Radius > R.MinX && P.X - Radius < R.MaxX && P.Z + Radius > R.MinZ && P.Z - Radius < R.MaxZ)
			{
				UE_LOG(LogTemp, Display, TEXT("S47: door %s close held: player occupies threshold %.3f %.3f"), *D->Id, P.X, P.Z);
				return Refuse(TEXT("You are in the doorway. Step clear of the threshold to close the door."));
			}
		}
	}
	SetDoor(*D, !D->bOpen, false);
	if (OnDoor) OnDoor(D->Id, D->bOpen, D->Proxy >= 0 ? WorldUE(D->Proxy) : PropLocation(ItemId), D->Sound != TEXT("light"));
	return true;
}

bool AS47Web::RestoreDoorwayAt(const FVector& P, double Radius)
{
	// An older save can contain the former closed-door softlock. Keep its player
	// pose and clock; reopen only the closed threshold which contains that pose.
	auto& W = Walks.FindOrAdd(CurrentArea);
	for (FDoor& D : Doors) if (!D.bOpen && D.Area == CurrentArea)
	{
		for (int32 Z : D.Zones) if (W.Key.IsValidIndex(Z))
		{
			const FS47Rect& R = W.Key[Z];
			if (P.X >= R.MinX + Radius && P.X <= R.MaxX - Radius && P.Z >= R.MinZ + Radius && P.Z <= R.MaxZ - Radius)
			{
				SetDoor(D, true, true);
				UE_LOG(LogTemp, Warning, TEXT("S47: restored blocked doorway %s at %.3f %.3f; player pose retained"), *D.Id, P.X, P.Z);
				return true;
			}
		}
	}
	return false;
}

void AS47Web::SetDoorOpen(const FString& DoorOrItemId, bool bOpen, bool bInstant)
{
	FDoor* D = Doors.FindByPredicate([&](const FDoor& X) { return X.Id == DoorOrItemId || X.Inter == DoorOrItemId; });
	if (!D) return;
	const bool bChanged = D->bOpen != bOpen;
	SetDoor(*D, bOpen, bInstant);
	if (bChanged && !bInstant && OnDoor) OnDoor(D->Id, D->bOpen, D->Proxy >= 0 ? WorldUE(D->Proxy) : PropLocation(D->Inter), D->Sound != TEXT("light"));
}

void AS47Web::CloseAllDoors()
{
	for (FDoor& D : Doors) SetDoor(D, false, true);
}

bool AS47Web::IsOpenDoorLeaf(const FS47Rect& R) const
{
	// (the very rect SetDoor added: the same four numbers)
	for (const FDoor& D : Doors)
	{
		if (!D.bOpen || !D.Leaf || D.Area != CurrentArea) continue;
		// ENTRANCE-USABLE-20261204: the inward-swinging entrance's rect is its leaf's mirrored over the hinge
		const FS47Rect L = InwardDoor(D) ? MirrorLeafX(*D.Leaf, D.Shut[0][12]) : *D.Leaf;
		if (R.MinX == L.MinX && R.MaxX == L.MaxX && R.MinZ == L.MinZ && R.MaxZ == L.MaxZ) return true;
	}
	return false;
}

// ---------- per frame ----------

void AS47Web::Tick(float Dt)
{
	// STALL-ROUTES-20261125: this actor sits out a pause; its first ticks after one are timed by the resume probe (logging only)
	const double TickFrom = FPlatformTime::Seconds();
	ON_SCOPE_EXIT { S47PlaylogFix::ResumeWeb((FPlatformTime::Seconds() - TickFrom) * 1000.); };
	UpdateFieldModels();
	Super::Tick(Dt);
	if (!bLoaded) return;
	if (SaroArrival) SaroArrival->Update();
	if (SaroSite) SaroSite->Update();
	S47SaroYard::Update(this);
	S47SaroBatchB::Update(this);
	if (TownBuildings) TownBuildings->Update();
	if (CalicheHomes) CalicheHomes->Update();
	if (MotelV2) MotelV2->Update();
	// Story already updates this adapter in TownLayer::WorldStep.
	if (const auto* Main = US47Main::Get(this); Main && Main->IsFreeform()) S47CalicheAccess::Update();
	S47ExteriorLightTest::Update(this);
	S47SubstationLiveTest::Update(this);
	if (S47Startup::Blocking())
	{
		// The complete world must exist before warmup. Keep its rendering and sky capture alive,
		// while dishes, doors, gameplay and review clocks wait behind the loading terminal.
		const double Before = LightingRunTime;
		LightingRunTime = S47Startup::Elapsed();
		UpdateNativeLighting();
		UpdateRetroProps();
		LightingRunTime = Before;
		if (SkySphere) SkySphere->SetWorldLocation(Eye);
		return;
	}
	UpdateNativeLighting();
	ReviewIndicators();
	UpdateRetroProps();
	SampleLightingPerformance(Dt);
	S47GraphicsReview::Tick(this, Dt);
	S47GraphicsTouch::Tick(this);
	S47SlowFrames::Tick(this);
	S47RenderAudit::Tick(this);
	// the sky follows the eye
	if (SkySphere) SkySphere->SetWorldLocation(Eye);
	// dishes slew (Dish.update). Read the current UI hold as well as the work tick
	// cache: a document can open later in the gameplay tick, before this actor ticks.
	const US47Main* Main = US47Main::Get(this);
	const bool bWorkHold = bWorkMotionPaused || (Main && Main->IsFreeform() && Main->Freeform && Main->Freeform->ArrayMotionHeld());
	bool bMoved = false;
	for (FDish& D : Dishes)
	{
		if (bWorkHold) break;
		const double Step = D.Slew * Dt;
		const double DA = D.TgtAz - D.CurAz, DE = D.TgtEl - D.CurEl;
		if (FMath::Abs(DA) < 1e-9 && FMath::Abs(DE) < 1e-9) continue;
		D.CurAz += FMath::Sign(DA) * FMath::Min(FMath::Abs(DA), Step);
		D.CurEl += FMath::Sign(DE) * FMath::Min(FMath::Abs(DE), Step * 0.6);
		bMoved = true;
	}
	if (bMoved || bDishesDirty) DrawDishes();
	bDishesDirty = false;
	// doors swing (Doors.update)
	DoorT += Dt;
	for (FDoor& D : Doors)
	{
		if (D.T0 < 0) continue;
		const double U = FMath::Min(1.0, (DoorT - D.T0) / SWING);
		const double E = 1 - FMath::Pow(1 - U, 3);
		ApplyDoor(D, D.From + ((D.bOpen ? 1 : 0) - D.From) * E);
		if (U >= 1) D.T0 = -1;
	}
	// the handset rattles while it rings
	if (HandsetNode >= 0)
	{
		RattleT += Dt;
		const FVector E = EulerXYZ(Nodes[HandsetNode].Q);
		const double Z = bRattle ? FMath::Sin(RattleT * 70.0) * 0.05 * (FMath::Sin(RattleT * 2.2) > -0.2 ? 1 : 0) : 0;
		if (bRattle || FMath::Abs(E.Z) > 1e-6) SetRotation(HandsetNode, E.X, E.Y, Z);
	}
	// the mug walks off the desk edge, falls, shatters (Prologue.update)
	if (MugFall && MugNode >= 0)
	{
		FMugFall& F = *MugFall;
		F.T += Dt;
		FS47WebNode& N = Nodes[MugNode];
		FVector P = N.P;
		if (F.Stage == 0)
		{
			P.Z = MugHome.Z - FMath::Min(1.f, F.T / 0.55f) * 0.27 + (FMath::FRand() - 0.5f) * 0.006;
			P.X = MugHome.X + (FMath::FRand() - 0.5f) * 0.006;
			F.Rot.Y += (FMath::FRand() - 0.5f) * 0.15f;
			if (F.T >= 0.55f) F.Stage = 1;
		}
		else
		{
			F.V.Y -= 9.8 * Dt;
			P += F.V * Dt;
			F.Rot.X -= F.Spin * Dt;
		}
		SetLocal(MugNode, P, Euler(F.Rot.X, F.Rot.Y, F.Rot.Z), N.S);
		if (F.Stage == 1 && P.Y <= 0.03)
		{
			MugFall.Reset();
			SetVisible(MugNode, false);
			if (OnMugShatter) OnMugShatter(WorldUE(MugNode) * FVector(1, 1, 0) + FVector(0, 0, 20));
		}
	}
}

// ---------- the scene by path (S47Obj.h) ----------

FS47Obj AS47Web::Obj(const FString& Path)
{
	const int32* N = Handles.Find(Path);
	if (!N)
	{
		static TSet<FString> Told;
		if (!Told.Contains(Path)) { Told.Add(Path); UE_LOG(LogS47Web, Warning, TEXT("S47: no object at %s"), *Path); }
		return FS47Obj();
	}
	return FS47Obj(this, *N);
}

FS47Light AS47Web::Light(const FString& PathOrUuid)
{
	FS47Light L;
	L.W = this;
	const FString* U = HandleLights.Find(PathOrUuid);
	L.Uuid = U ? *U : PathOrUuid;
	return L;
}

FS47Mat AS47Web::Material(const FString& Path)
{
	FS47Mat M;
	M.W = this;
	M.Id = HandleMat(Path);
	return M;
}

FVector AS47Web::Vec(const FString& Path, const FVector& Default) const
{
	const FVector* V = HandleVecs.Find(Path);
	if (V) return *V;
	const int32* N = Handles.Find(Path);
	return N ? NodeWorldThree(*N).GetLocation() : Default;
}

FS47Area AS47Web::Rect(const FString& Path) const
{
	const FS47Area* R = HandleRects.Find(Path);
	return R ? *R : FS47Area();
}

void AS47Web::SetFogDensity(float Density)
{
	FogDensity = Density;
	if (UMaterialParameterCollectionInstance* E = Env ? GetWorld()->GetParameterCollectionInstance(Env) : nullptr) E->SetScalarParameterValue(TEXT("FogDensity"), 0.f);
	UpdateNativeFog();
}

FS47Pose AS47Web::Pose(const FString& Path) const
{
	const FS47Pose* P = HandlePoses.Find(Path);
	return P ? *P : FS47Pose();
}

bool AS47Web::HasPath(const FString& Path) const
{
	return Handles.Contains(Path) || HandleLights.Contains(Path) || HandleVecs.Contains(Path) || HandleRects.Contains(Path) || HandleMats.Contains(Path) || HandleTexs.Contains(Path);
}

TArray<FString> AS47Web::PathsUnder(const FString& Prefix) const
{
	TArray<FString> Out;
	for (const auto& KV : Handles) if (KV.Key.StartsWith(Prefix)) Out.Add(KV.Key);
	Out.Sort();
	return Out;
}

FTransform AS47Web::NodeWorldThree(int32 Node) const
{
	// three's matrixWorld, composed up the parents in three's own terms
	FTransform T = FTransform::Identity;
	for (int32 N = Node; N >= 0 && Nodes.IsValidIndex(N); N = Nodes[N].Parent)
	{
		T = T * FTransform(Nodes[N].Q, Nodes[N].P, Nodes[N].S);
	}
	return T;
}

TArray<UMaterialInstanceDynamic*> AS47Web::NodeMids(int32 Node)
{
	TArray<UMaterialInstanceDynamic*> Out;
	if (!Nodes.IsValidIndex(Node)) return Out;
	UMeshComponent* M = Cast<UMeshComponent>(Nodes[Node].Comp.Get());
	if (!M)
	{
		// Points exported as material billboards: the owning three.js node changes their paint too.
		if (USceneComponent* C = Nodes[Node].Comp.Get()) for (USceneComponent* Child : C->GetAttachChildren())
			if (UMaterialBillboardComponent* B = Cast<UMaterialBillboardComponent>(Child))
				for (const FMaterialSpriteElement& E : B->Elements) if (auto* D = Cast<UMaterialInstanceDynamic>(E.Material)) Out.Add(D);
		return Out;
	}
	TArray<TWeakObjectPtr<UMaterialInstanceDynamic>>& Cache = NodeMidCache.FindOrAdd(Node);
	if (Cache.Num() == M->GetNumMaterials())
	{
		for (const auto& D : Cache) if (D.IsValid()) Out.Add(D.Get());
		if (Out.Num() == Cache.Num()) return Out;
		Out.Reset();
	}
	Cache.Reset();
	for (int32 k = 0; k < M->GetNumMaterials(); ++k)
	{
		UMaterialInterface* Cur = M->GetMaterial(k);
		if (!Cur) continue;
		// its own copy, with what the shared one had (flood values, instance colours, a CRT's screen)
		UMaterialInstanceDynamic* Src = Cast<UMaterialInstanceDynamic>(Cur);
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Src ? Src->Parent.Get() : Cur, this);
		if (Src) D->CopyParameterOverrides(Src);
		for (const auto& KV : MatFloodSet)
		{
			if (Mat(KV.Key) == Cur) { FloodMids.FindOrAdd(KV.Value).Add(D); break; }
		}
		M->SetMaterial(k, D);
		KeepMids.Add(D);
		Cache.Add(D);
		Out.Add(D);
	}
	return Out;
}

UMaterialInstanceDynamic* AS47Web::SharedMid(int32 MatId)
{
	if (const TWeakObjectPtr<UMaterialInstanceDynamic>* Have = SharedMidCache.Find(MatId); Have && Have->IsValid()) return Have->Get();
	UMaterialInterface* Base = Mat(MatId);
	if (!Base) return nullptr;
	UMaterialInstanceDynamic* Src = Cast<UMaterialInstanceDynamic>(Base);
	UMaterialInstanceDynamic* D = Src ? Src : UMaterialInstanceDynamic::Create(Base, this);
	if (!Src)
	{
		KeepMids.Add(D);
		MatCache[MatId] = D;
		// every slot drawn with it now draws with the dynamic one
		for (FS47WebNode& N : Nodes)
		{
			UMeshComponent* M = Cast<UMeshComponent>(N.Comp.Get());
			if (!M || !N.Mats.Contains(MatId)) continue;
			// A scalar Three material can occupy every imported geometry-group slot.
			// Keep all of those slots on the shared runtime state, including cab needles.
			for (int32 k = 0; k < M->GetNumMaterials(); ++k)
			{
				if (M->GetMaterial(k) == Base) M->SetMaterial(k, D);
			}
		}
	}
	SharedMidCache.Add(MatId, D);
	return D;
}

void AS47Web::MarkUsable(int32 Node, const FString& Id)
{
	if (!Nodes.IsValidIndex(Node)) return;
	// Only the two explicitly borrowed parts can return this way. The original
	// cabinet is solid to sight but only the existing field proxy answers Use.
	if (Id.IsEmpty() && (Node==Handle(TEXT("s47.web.s03.body")) || Node==Handle(TEXT("s47.web.s03.door"))))
	{
		if (Usable.FindRef(Node)==TEXT("field:S-03"))
		{
			Usable.Remove(Node);
			if (auto* P=Cast<UPrimitiveComponent>(Nodes[Node].Comp.Get()))
				P->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Ignore);
		}
		return;
	}
	Usable.Add(Node, Id);
	ObjAt(Node).Traverse([](FS47Obj O)
	{
		if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(O.W->Nodes[O.I].Comp.Get()))
		{
			if (P->GetCollisionEnabled() == ECollisionEnabled::NoCollision) P->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			P->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
		}
	});
}

int32 AS47Web::AdoptNode(UPrimitiveComponent* C, int32 Parent, const FString& Name)
{
	return AdoptOrientedNode(C, Parent, Name, FQuat::Identity);
}

int32 AS47Web::AdoptOrientedNode(UPrimitiveComponent* C, int32 Parent, const FString& Name, const FQuat& LocalRotation)
{
	// (Unreal only) a node for a part built at run time: where it is in its parent's terms (for its
	// world position), its component, and its place among the parent's children (its visibility)
	if (!C || (Parent != INDEX_NONE && !Nodes.IsValidIndex(Parent))) return -1;
	// Native actor-root proxies (the two parked vehicles) survive area changes.
	// Their caller owns visibility; they must not inherit SARO or Caliche's root.
	const bool bLoose = Parent == INDEX_NONE;
	FS47WebNode N;
	N.Parent = Parent;
	N.Name = Name;
	N.Q = LocalRotation;
	N.P = bLoose ? ToThree(C->GetComponentLocation()) : NodeWorldThree(Parent).InverseTransformPosition(ToThree(C->GetComponentLocation()));
	Compose(N.P, N.Q, N.S, N.Local);
	N.Comp = C;
	N.Root = bLoose ? Nodes.Num() : Nodes[Parent].Root;
	const int32 I = Nodes.Add(N);
	if (!bLoose) Nodes[Parent].Children.Add(I);
	CompNode.Add(C, I);
	bool bParent = true;
	for (int32 P = Parent; P >= 0; P = Nodes[P].Parent) bParent &= Nodes[P].bVis;
	ApplyVisibility(I, bParent);
	return I;
}

void AS47Web::MarkBakedUsable(UPrimitiveComponent* Comp, const FString& Id)
{
	if (!Comp || Id.IsEmpty()) return;
	BakedUsable.Add(Comp, Id);
	if (Comp->GetCollisionEnabled() == ECollisionEnabled::NoCollision) Comp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Comp->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
}

FString AS47Web::UsableAt(const UPrimitiveComponent* C) const
{
	if (C)
	{
		if (const FString* BId = BakedUsable.Find(C)) return *BId;
	}
	const int32* N = CompNode.Find(C);
	if (!N) return FString();
	for (int32 I = *N; I >= 0; I = Nodes[I].Parent)
	{
		if (const FString* Id = Usable.Find(I)) return *Id;
		if (const int32* It = NodeItem.Find(I)) return ItemList[*It].Id;
	}
	return FString();
}

// ---------- the fake floodlights ----------

int32 AS47Web::FloodSet(const FString& Key) const
{
	return FloodSets.IndexOfByPredicate([&](const FFloodSet& S) { return S.Key == Key; });
}

void AS47Web::UploadFlood(int32 Set)
{
	// Only the lamp state is consumed now; native lights read it on the next frame.
	(void)Set;
}

void AS47Web::SetFlood(int32 Set, int32 Index, float Width)
{
	if (!FloodSets.IsValidIndex(Set) || !FloodSets[Set].Pos.IsValidIndex(Index)) return;
	if (FloodSets[Set].Pos[Index].A == Width) return;
	FloodSets[Set].Pos[Index].A = Width;
	UploadFlood(Set);
}

void AS47Web::SetFloodColor(int32 Set, int32 Index, const FLinearColor& C)
{
	if (!FloodSets.IsValidIndex(Set) || !FloodSets[Set].Col.IsValidIndex(Index)) return;
	FloodSets[Set].Col[Index] = C;
	UploadFlood(Set);
}

void AS47Web::SetFloodPool(int32 Set, int32 Index, const FVector& P, float Width, const FLinearColor& C, bool bUpload)
{
	if (!FloodSets.IsValidIndex(Set) || !FloodSets[Set].Pos.IsValidIndex(Index)) return;
	const FLinearColor Pos(float(P.X), float(P.Y), float(P.Z), Width);
	if (FloodSets[Set].Pos[Index] == Pos && FloodSets[Set].Col[Index] == C) return;
	FloodSets[Set].Pos[Index] = Pos;
	FloodSets[Set].Col[Index] = C;
	if (bUpload) UploadFlood(Set); else FloodDirty.Add(Set);
}

void AS47Web::FlushFlood(int32 Set)
{
	if (FloodDirty.Remove(Set) > 0) UploadFlood(Set);
}

bool AS47Web::FloodPool(int32 Set, int32 Index, FVector& P, float& Width, FLinearColor& Color) const
{
	if (!FloodSets.IsValidIndex(Set) || !FloodSets[Set].Pos.IsValidIndex(Index)) return false;
	const auto& V = FloodSets[Set].Pos[Index]; P = FVector(V.R, V.G, V.B); Width = V.A; Color = FloodSets[Set].Col[Index]; return true;
}
void AS47Web::SetHemi(const FString& Area, const FLinearColor& Sky, const FLinearColor& Ground, float Intensity)
{
	Hemis.Add(Area, { Sky, Ground, Intensity });
	if (CurrentArea == Area && Env) if (auto* E = GetWorld()->GetParameterCollectionInstance(Env))
	{
		E->SetVectorParameterValue(TEXT("HemiSky"), FLinearColor::Black);
		E->SetVectorParameterValue(TEXT("HemiGround"), FLinearColor::Black);
	}
}

void AS47Web::UseFlood(const FS47Obj& Object, int32 Set, float Fall)
{
	// core/cutouts.ts litMat: share the area's pools, with the card's original material otherwise.
	const bool bOn = FloodSets.IsValidIndex(Set) && FloodTex.IsValidIndex(Set);
	for (UMaterialInstanceDynamic* Mid : NodeMids(Object.I))
	{
		for (auto& Pair : FloodMids) Pair.Value.RemoveAll([Mid](const auto& P) { return P.Get() == Mid; });
		Mid->SetScalarParameterValue(TEXT("FloodScale"), 0.f);
		if (!bOn) continue;
		Mid->SetTextureParameterValue(TEXT("FloodTex"), FloodTex[Set]);
		Mid->SetScalarParameterValue(TEXT("FloodCount"), FloodSets[Set].Pos.Num());
		Mid->SetScalarParameterValue(TEXT("FloodFall"), Fall);
		FloodMids.FindOrAdd(Set).AddUnique(Mid);
	}
}

void AS47Web::SetFloodScale(int32 Set, float Scale)
{
	if (!FloodSets.IsValidIndex(Set)) return;
	FloodSets[Set].Scale = Scale;
	if (TArray<TWeakObjectPtr<UMaterialInstanceDynamic>>* Ms = FloodMids.Find(Set))
	{
		for (const auto& D : *Ms) if (D.IsValid()) D->SetScalarParameterValue(TEXT("FloodScale"), 0.f);
	}
}

// ---------- Chapter6.ts / main.ts: the pull-out's air and sky overrides ----------

void AS47Web::SetChapter6Fog(TOptional<double> Density)
{
	// main.ts roswell.fog: null restores the area's own density, as World.enter does.
	SetFogDensity(float(Density.Get(CurrentArea == TEXT("roswell") ? 0.00055 : 0.0021)));
}

void AS47Web::SetDawnLift(TOptional<double> K)
{
	// main.ts sky.setDawnLift: the chapter's value, or the area's value supplied by main.
	Chapter6DawnLift = K;
	if (OnDawnLift) OnDawnLift(K);
}

void AS47Web::SetSunElevation(TOptional<double> Degrees)
{
	// main.ts sky.setClock(..., ch6.sunElev): null lets the sun follow the clock.
	Chapter6SunElevation = Degrees;
	if (OnSunElevation) OnSunElevation(Degrees);
}

void AS47Web::RefreshExposure()
{
	if (LightingPost) LightingPost->Settings.AutoExposureBias = CurrentAutoExposureEV();
}

void AS47Web::BuildZonePostVolumes()
{
	auto AddZone = [this](const TCHAR* Name, float Priority, float BlendCm, const FVector& MinThree, const FVector& MaxThree, auto&& Configure)
	{
		const FVector CenterUE = S47Three::ToUE((MinThree + MaxThree) * 0.5);
		const FVector ExtUE = S47Three::ToUE((MaxThree - MinThree) * 0.5).GetAbs();
		UBoxComponent* Box = NewObject<UBoxComponent>(this, *FString::Printf(TEXT("%s_Box"), Name));
		Box->SetupAttachment(GetRootComponent());
		Box->SetMobility(EComponentMobility::Movable);
		Box->SetCanEverAffectNavigation(false);
		Box->SetGenerateOverlapEvents(false);
		Box->SetCollisionResponseToAllChannels(ECR_Ignore);
		Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Box->SetBoxExtent(ExtUE, false);
		Box->RegisterComponent();
		Box->SetWorldLocation(CenterUE);
		Box->RecreatePhysicsState();

		UPostProcessComponent* PP = NewObject<UPostProcessComponent>(this, Name);
		PP->SetupAttachment(Box);
		PP->bUnbound = false;
		PP->Priority = Priority;
		PP->BlendRadius = BlendCm;
		PP->BlendWeight = 1.f;
		Configure(PP->Settings);
		PP->RegisterComponent();
		ZonePostVolumes.Add(PP);
	};

	AddZone(TEXT("ZonePP_SaroIndoor"), 4.f, 150.f, FVector(-6.5, -0.5, -6.5), FVector(22.0, 4.5, 16.5), [](FPostProcessSettings& P)
	{
		P.bOverride_AmbientOcclusionIntensity = true; P.AmbientOcclusionIntensity = 0.45f;
		P.bOverride_AmbientOcclusionRadius = true; P.AmbientOcclusionRadius = 35.f;
		P.bOverride_BloomThreshold = true; P.BloomThreshold = 1.15f;
		P.bOverride_BloomIntensity = true; P.BloomIntensity = 0.32f;
		P.bOverride_WhiteTemp = true; P.WhiteTemp = 6100.f;
	});
	AddZone(TEXT("ZonePP_SaroYard"), 3.f, 600.f, FVector(-70.0, -10.0, -75.0), FVector(70.0, 40.0, 115.0), [](FPostProcessSettings& P)
	{
		P.bOverride_AmbientOcclusionIntensity = true; P.AmbientOcclusionIntensity = 0.38f;
		P.bOverride_BloomThreshold = true; P.BloomThreshold = 1.18f;
		P.bOverride_WhiteTemp = true; P.WhiteTemp = 6700.f;
	});
	AddZone(TEXT("ZonePP_CalicheMain"), 3.f, 1200.f, FVector(7920.0, -15.0, 1920.0), FVector(8080.0, 45.0, 2220.0), [](FPostProcessSettings& P)
	{
		P.bOverride_AmbientOcclusionIntensity = true; P.AmbientOcclusionIntensity = 0.40f;
		P.bOverride_BloomThreshold = true; P.BloomThreshold = 1.16f;
		P.bOverride_BloomIntensity = true; P.BloomIntensity = 0.34f;
	});
	AddZone(TEXT("ZonePP_AldereteFarm"), 3.f, 1000.f, FVector(50.0, -10.0, 445.0), FVector(175.0, 40.0, 560.0), [](FPostProcessSettings& P)
	{
		P.bOverride_AmbientOcclusionIntensity = true; P.AmbientOcclusionIntensity = 0.40f;
		P.bOverride_WhiteTemp = true; P.WhiteTemp = 6800.f;
	});
	SyncCountyCalichePostVolume(GetWorld(), CountyFuel.Get(), ZonePostVolumes);
}

void AS47Web::BuildArtSublevel()
{
	ArtLayer = MakeShared<FS47WorldLayer>();
	if (ArtLayer->Load(GetWorld(), TEXT("CalicheWorld_Art")))
	{
		FS47AnchorRegistry::Get().RefreshFromWorld(GetWorld());
		UE_LOG(LogS47Web, Display, TEXT("S47: CalicheWorld_Art sublevel streamed (PASS)"));
	}
}

void AS47Web::HideRoadOnlyActorsInLevel(ULevelStreamingDynamic* Sublevel)
{
	if (!Sublevel) return;
	if (ULevel* Lvl = Sublevel->GetLoadedLevel())
	{
		for (AActor* A : Lvl->Actors)
		{
			if (!IsValid(A) || !A->ActorHasTag(TEXT("S47Scope.RoadOnly"))) continue;
			A->SetActorHiddenInGame(true);
			A->SetActorEnableCollision(false);
			TInlineComponentArray<USceneComponent*> Comps;
			A->GetComponents(Comps);
			for (USceneComponent* SC : Comps)
			{
				if (!SC) continue;
				SC->SetVisibility(false, true);
				SC->SetHiddenInGame(true);
				if (UPrimitiveComponent* PC = Cast<UPrimitiveComponent>(SC))
				{
					PC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				}
			}
		}
	}
}

namespace
{
	// Props owns the walking boxes and the node used by Yard and FollowupOccluders.
	// Suppress only its duplicate draw, shadow and world visibility hit.
	void SyncJunctionFence(AS47Web* Web, ULevel* Road)
	{
		const int32 Parent = Web->Handle(TEXT("world.legs.road.area.group"));
		const FS47WebNode* Root = Web->Node(Parent);
		if (!Root || !Root->Comp.IsValid()) return;
		UStaticMeshComponent* Live = nullptr;
		for (int32 I : Root->Children)
		{
			const auto* Node = Web->Node(I);
			if (!Node || Node->Name != TEXT("prop:substationFence")) continue;
			if (Live) return;
			Live = Cast<UStaticMeshComponent>(Node->Comp.Get());
			if (!Live || Live->GetOwner() != Web || Live->GetAttachParent() != Root->Comp.Get()) return;
		}
		if (!IsValid(Live) || !Live->IsRegistered()) return;
		static const FName Mask(TEXT("S47.JunctionFenceMasked"));
		const bool Owned = Live->ComponentHasTag(Mask);
		const FTransform Site(FQuat(0, 0, 1, 0), FVector(789000, 53620, -110));
		// Tools/substation/geometry.py: side post (9.2,0), clear of both gate uprights, radius 4.8 cm.
		auto HitsPost = [](UStaticMeshComponent* C)
		{
			FHitResult Hit;
			return C->LineTraceComponent(Hit, FVector(788050, 53621, 10), FVector(788110, 53621, 10),
				FCollisionQueryParams(SCENE_QUERY_STAT(S47JunctionPost), true));
		};
		auto Ready = [&]()
		{
			UStaticMesh* Mesh = Live->GetStaticMesh();
			if (!Road || !Road->bIsVisible || !IsValid(Mesh)
				|| Mesh->GetPathName() != TEXT("/Game/Substation/SM_Substation_Fence.SM_Substation_Fence")
				|| !Live->GetComponentTransform().Equals(Site, .001)) return false;
			UStaticMeshComponent* Part = nullptr;
			for (AActor* A : Road->Actors)
			{
				if (!IsValid(A)) continue;
				auto* C = Cast<UStaticMeshComponent>(A->GetRootComponent());
				if (!C || C->GetStaticMesh() != Mesh) continue;
				if (Part || A->GetClass() != AStaticMeshActor::StaticClass() || C->GetOwner() != A
					|| A->GetLevel() != Road || A->Tags.Num() != 1 || !A->ActorHasTag(TEXT("S47Scope.RoadOnly"))
					|| A->IsHidden() || !A->GetActorEnableCollision() || C->GetAttachParent()
					|| !C->IsRegistered() || !C->IsVisible() || C->bHiddenInGame
					|| !C->GetComponentTransform().Equals(Site, .001)
					|| C->GetCollisionEnabled() != ECollisionEnabled::QueryOnly
					|| C->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Block
					|| C->GetCollisionResponseToChannel(ECC_GameTraceChannel1) != ECR_Ignore
					|| C->GetNumMaterials() != 2 || !C->GetMaterial(0) || !C->GetMaterial(1)) return false;
				Part = C;
			}
			return Part && HitsPost(Part);
		};
		if (Ready())
		{
			if (Owned && Live->bHiddenInGame && !Live->CastShadow
				&& Live->GetCollisionEnabled() == ECollisionEnabled::QueryOnly
				&& Live->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Ignore
				&& Live->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Ignore
				&& HitsPost(Live)) return;
			if (!Owned && !Live->bHiddenInGame && Live->CastShadow
				&& Live->GetCollisionEnabled() == ECollisionEnabled::QueryOnly
				&& Live->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block
				&& Live->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Ignore)
			{
				Live->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
				if (HitsPost(Live))
				{
					Live->SetCastShadow(false);
					Live->SetHiddenInGame(true, false);
					Live->ComponentTags.AddUnique(Mask);
					return;
				}
				Live->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			}
		}
		if (Road && Road->bIsVisible)
		{
			UE_LOG(LogS47Web, Error, TEXT("S47 Junction fence binding rejected: check stock placement, scope, collision and occlusion; Web=%s masked=%d"),
				*Live->GetComponentLocation().ToString(), int32(Owned));
		}
		if (Owned)
		{
			Live->ComponentTags.Remove(Mask);
			Live->SetHiddenInGame(false, false);
			Live->SetCastShadow(true);
			Live->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		}
	}
}

void AS47Web::OnSublevelShown()
{
	FS47AnchorRegistry::Get().RefreshFromWorld(GetWorld());
	if (!bTerrainRoadsBaked) bTerrainRoadsBaked = HasBakedSublevel(TEXT("Caliche_TerrainRoads"));
	HideRoadOnlyActorsInLevel(TerrainRoadsSaro);
	HideRoadOnlyActorsInLevel(TerrainRoadsStation01);
	if (bTerrainRoadsBaked) DetachBakedTerrainRoadsDuplicates();
	if (!bOutpostsBaked) bOutpostsBaked = HasBakedSublevel(TEXT("Caliche_Outposts"));
	ApplyOutpostsActorScopes(CurrentArea);
	if (bOutpostsBaked) DetachBakedOutpostsDuplicates();
	SyncJunctionFence(this, bTerrainRoadsBaked && TerrainRoadsRoad && TerrainRoadsRoad->GetShouldBeVisibleFlag()
		&& HasBakedSublevel(TEXT("Caliche_TerrainRoads")) ? TerrainRoadsRoad->GetLoadedLevel() : nullptr);
}

void AS47Web::BuildTerrainRoadsSublevels()
{
	UWorld* World = GetWorld();
	const TCHAR* MapPackage = TEXT("/Game/Signal47/Maps/Caliche_TerrainRoads");
	if (!World || !FPackageName::DoesPackageExist(MapPackage))
	{
		UE_LOG(LogS47Web, Display, TEXT("S47: Caliche_TerrainRoads sublevel absent; skipped"));
		return;
	}
	const TSoftObjectPtr<UWorld> TerrainLevel(FSoftObjectPath(TEXT("/Game/Signal47/Maps/Caliche_TerrainRoads.Caliche_TerrainRoads")));
	auto LoadInstance = [&](const TCHAR* InstanceName, const FTransform& Transform, bool bStartVisible) -> ULevelStreamingDynamic*
	{
		bool bSuccess = false;
		ULevelStreamingDynamic* LS = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(
			World, TerrainLevel, Transform, bSuccess, InstanceName);
		if (!bSuccess || !LS)
		{
			UE_LOG(LogS47Web, Warning, TEXT("S47: Caliche_TerrainRoads instance %s failed to stream"), InstanceName);
			return nullptr;
		}
		LS->SetShouldBeVisible(bStartVisible);
		LS->OnLevelShown.AddDynamic(this, &AS47Web::OnSublevelShown);
		return LS;
	};
	RoadLayer = MakeShared<FS47WorldLayer>();
	TerrainRoadsRoad = RoadLayer->LoadArea(World, TEXT("Caliche_TerrainRoads"), TEXT("Caliche_TerrainRoads_Road"), false);
	if (!TerrainRoadsRoad) return;
	TerrainRoadsRoad->OnLevelShown.AddDynamic(this, &AS47Web::OnSublevelShown);
	TerrainRoadsSaro = LoadInstance(TEXT("Caliche_TerrainRoads_Saro"), S47HighwayLandscape::AreaTransform(TEXT("saro")), true);
	TerrainRoadsStation01 = LoadInstance(TEXT("Caliche_TerrainRoads_Station01"), S47HighwayLandscape::AreaTransform(TEXT("station01")), false);
	World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
	bTerrainRoadsBaked = HasBakedSublevel(TEXT("Caliche_TerrainRoads"));
	HideRoadOnlyActorsInLevel(TerrainRoadsSaro);
	HideRoadOnlyActorsInLevel(TerrainRoadsStation01);
	if (bTerrainRoadsBaked) DetachBakedTerrainRoadsDuplicates();
	UE_LOG(LogS47Web, Display, TEXT("S47: Caliche_TerrainRoads instances ready (baked=%d, road=%d saro=%d station01=%d)"),
		bTerrainRoadsBaked ? 1 : 0, TerrainRoadsRoad ? 1 : 0, TerrainRoadsSaro ? 1 : 0, TerrainRoadsStation01 ? 1 : 0);
}

void AS47Web::UpdateTerrainRoadsSublevels(const FString& Area, bool bForceFlush)
{
	UWorld* World = GetWorld();
	if (!World || (!TerrainRoadsRoad && !TerrainRoadsSaro && !TerrainRoadsStation01)) return;
	const bool bWantRoad = Area == TEXT("road") || Area == TEXT("diner");
	const bool bWantSaro = Area == TEXT("saro");
	const bool bWantStation = Area == TEXT("station01");
	bool bChanged = false;
	bool bNeedsFullFlush = false;
	auto ApplyWant = [&](ULevelStreamingDynamic* LS, bool bWant)
	{
		if (!LS) return;
		if (LS->GetShouldBeVisibleFlag() != bWant)
		{
			LS->SetShouldBeVisible(bWant);
			bChanged = true;
		}
		if (bWant)
		{
			const ULevel* Loaded = LS->GetLoadedLevel();
			if (!Loaded) { bChanged = true; bNeedsFullFlush = true; }
			else if (!Loaded->bIsVisible) bChanged = true;
		}
	};
	ApplyWant(TerrainRoadsRoad, bWantRoad);
	ApplyWant(TerrainRoadsSaro, bWantSaro);
	ApplyWant(TerrainRoadsStation01, bWantStation);
	if (bChanged || bForceFlush)
	{
		World->FlushLevelStreaming(bNeedsFullFlush ? EFlushLevelStreamingType::Full : EFlushLevelStreamingType::Visibility);
		if (!bTerrainRoadsBaked) bTerrainRoadsBaked = HasBakedSublevel(TEXT("Caliche_TerrainRoads"));
		HideRoadOnlyActorsInLevel(TerrainRoadsSaro);
		HideRoadOnlyActorsInLevel(TerrainRoadsStation01);
		if (bTerrainRoadsBaked) DetachBakedTerrainRoadsDuplicates();
		// Freeform can start at SARO, before the identity road stream registers its plants.
		if (bWantRoad && bTerrainRoadsBaked) S47TownSites::PlantsStale();
	}
	SyncJunctionFence(this, bTerrainRoadsBaked && TerrainRoadsRoad && TerrainRoadsRoad->GetShouldBeVisibleFlag()
		&& HasBakedSublevel(TEXT("Caliche_TerrainRoads")) ? TerrainRoadsRoad->GetLoadedLevel() : nullptr);
}

bool AS47Web::HasBakedSublevel(const TCHAR* SublevelName) const
{
	if (!SublevelName || !*SublevelName) return false;
	const FName SentinelTag(*FString::Printf(TEXT("S47Baked.%s"), SublevelName));
	auto HasSentinel = [&](const ULevel* Level) -> bool
	{
		if (!Level) return false;
		for (const AActor* Actor : Level->Actors)
		{
			if (Actor && Actor->Tags.Contains(SentinelTag)) return true;
		}
		return false;
	};
	// Neither an unrelated map nor a projection may stand in for a rejected identity stream.
	if (FCString::Strcmp(SublevelName, TEXT("Caliche_TerrainRoads")) == 0) return TerrainRoadsRoad && HasSentinel(TerrainRoadsRoad->GetLoadedLevel());
	if (FCString::Strcmp(SublevelName, TEXT("Caliche_Outposts")) == 0) return OutpostsMain && HasSentinel(OutpostsMain->GetLoadedLevel());
	for (const ULevelStreamingDynamic* LS : { TerrainRoadsRoad.Get(), TerrainRoadsSaro.Get(), TerrainRoadsStation01.Get(), OutpostsMain.Get(), OutpostsFarmSaro.Get() })
	{
		if (LS && HasSentinel(LS->GetLoadedLevel())) return true;
	}
	if (const UWorld* World = GetWorld())
	{
		for (const ULevel* Level : World->GetLevels())
		{
			if (HasSentinel(Level)) return true;
		}
	}
	return false;
}

void AS47Web::CollectLoadedTerrainRoadsLevels(TArray<ULevel*>& OutLevels, bool bVisibleOnly) const
{
	OutLevels.Reset();
	for (const ULevelStreamingDynamic* LS : { TerrainRoadsRoad.Get(), TerrainRoadsSaro.Get(), TerrainRoadsStation01.Get() })
	{
		if (!LS) continue;
		ULevel* Level = LS->GetLoadedLevel();
		if (!Level) continue;
		if (bVisibleOnly && !Level->bIsVisible) continue;
		OutLevels.AddUnique(Level);
	}
	if (OutLevels.IsEmpty())
	{
		if (const UWorld* World = GetWorld())
		{
			for (ULevel* Level : World->GetLevels())
			{
				if (!Level) continue;
				if (bVisibleOnly && !Level->bIsVisible) continue;
				for (const AActor* Actor : Level->Actors)
				{
					if (Actor && Actor->Tags.Contains(TEXT("S47Baked.Caliche_TerrainRoads")))
					{
						OutLevels.AddUnique(Level);
						break;
					}
				}
			}
		}
	}
}

UPrimitiveComponent* AS47Web::BakedTerrainGroundForArea(const FString& Area, bool bCorridor) const
{
	TArray<ULevel*> Levels;
	if (Area == TEXT("saro") && TerrainRoadsSaro && TerrainRoadsSaro->GetLoadedLevel()) Levels.Add(TerrainRoadsSaro->GetLoadedLevel());
	else if (Area == TEXT("station01") && TerrainRoadsStation01 && TerrainRoadsStation01->GetLoadedLevel()) Levels.Add(TerrainRoadsStation01->GetLoadedLevel());
	else if ((Area == TEXT("road") || Area == TEXT("diner")) && TerrainRoadsRoad && TerrainRoadsRoad->GetLoadedLevel()) Levels.Add(TerrainRoadsRoad->GetLoadedLevel());
	if (Levels.IsEmpty()) CollectLoadedTerrainRoadsLevels(Levels, true);
	for (ULevel* Level : Levels)
	{
		if (!Level) continue;
		for (AActor* Actor : Level->Actors)
		{
			if (!Actor) continue;
			TInlineComponentArray<UStaticMeshComponent*> Comps;
			Actor->GetComponents(Comps);
			for (UStaticMeshComponent* Comp : Comps)
			{
				if (!Comp || !Comp->GetStaticMesh()) continue;
				const FString MeshName = Comp->GetStaticMesh()->GetName();
				const FString ActorName = Actor->GetName();
				if (bCorridor)
				{
					if (ActorName.Contains(TEXT("saroCorridorGround")) || MeshName.Contains(TEXT("saroCorridorGround")) ||
						ActorName.Contains(TEXT("Corridor")) || MeshName.Contains(TEXT("Corridor")))
					{
						return Comp;
					}
					continue;
				}
				if (Area == TEXT("saro"))
				{
					if (MeshName.Contains(TEXT("SM_FF_Ground_Saro")) || ActorName.Contains(TEXT("SM_FF_Ground_Saro"))) return Comp;
				}
				else
				{
					if (MeshName.Contains(TEXT("SM_FF_Ground_Road")) || ActorName.Contains(TEXT("SM_FF_Ground_Road"))) return Comp;
				}
			}
		}
	}
	return nullptr;
}

void AS47Web::DetachBakedTerrainRoadsDuplicates()
{
	if (!bTerrainRoadsBaked) return;
	auto DetachNode = [&](int32 NodeIdx)
	{
		if (!Nodes.IsValidIndex(NodeIdx)) return;
		DetachedBakedTerrainNodes.Add(NodeIdx);
		if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(Nodes[NodeIdx].Comp.Get()))
		{
			P->SetVisibility(false, false);
			P->SetHiddenInGame(true);
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			for (USceneComponent* Ch : P->GetAttachChildren())
			{
				if (Ch && !CompNode.Contains(Cast<UPrimitiveComponent>(Ch)) && Ch->IsA<UMaterialBillboardComponent>())
				{
					Ch->SetVisibility(false, false);
				}
			}
		}
	};
	for (int32 NodeIdx : HighwaySharedNodes)
	{
		if (Nodes.IsValidIndex(NodeIdx) && Nodes[NodeIdx].Name.StartsWith(TEXT("highway:ranch:"))) continue;
		DetachNode(NodeIdx);
	}
	for (int32 NodeIdx : { 1242, 1243, 1820, 1821 }) DetachNode(NodeIdx);
	// The station and SARO projections mask RoadOnly. Retire the original only for an exact main-layer match.
	for (int32 N : { 1244, 1250 })
		if (RoadLayer && RoadLayer->BindTrack(this, N)) DetachNode(N);
	// The road's pasture posts are baked with their final scales. SARO's
	// separate posts (g667/g668) still need the live OpenLand filter.
	if (Nodes.IsValidIndex(1247) && Nodes[1247].Geo == 878) DetachNode(1247);
	if (Nodes.IsValidIndex(1248) && Nodes[1248].Geo == 879) DetachNode(1248);
	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		if (Nodes[NodeIdx].Geo == 918) DetachNode(NodeIdx);
	}
}

namespace
{
	void ApplyBakedOutpostActorVisibility(AActor* Actor, bool bShow)
	{
		// Scope is an actor-level mask. Keep component visibility and collision profiles intact.
		Actor->SetActorHiddenInGame(!bShow);
		Actor->SetActorEnableCollision(bShow);
	}

	template <typename TLightComp>
	TLightComp* ClaimNearestBakedLight(
		const FVector& TargetWorldLoc,
		const TArray<ULightComponent*>& Candidates,
		TSet<ULightComponent*>& Used)
	{
		TLightComp* Best = nullptr;
		double BestDistSq = 50.0 * 50.0;
		for (ULightComponent* Cand : Candidates)
		{
			if (!Cand || Used.Contains(Cand)) continue;
			TLightComp* Typed = Cast<TLightComp>(Cand);
			if (!Typed) continue;
			const double DistSq = FVector::DistSquared(Typed->GetComponentLocation(), TargetWorldLoc);
			if (DistSq <= BestDistSq)
			{
				BestDistSq = DistSq;
				Best = Typed;
			}
		}
		if (Best) Used.Add(Best);
		return Best;
	}

	void CopySpotLightRuntimeSettings(const USpotLightComponent* Src, USpotLightComponent* Dst)
	{
		if (!Src || !Dst) return;
		Dst->SetMobility(EComponentMobility::Movable);
		Dst->SetIntensityUnits(Src->IntensityUnits);
		Dst->SetInnerConeAngle(Src->InnerConeAngle);
		Dst->SetOuterConeAngle(Src->OuterConeAngle);
		Dst->SetAttenuationRadius(Src->AttenuationRadius);
		Dst->SetSourceRadius(Src->SourceRadius);
		Dst->SetSoftSourceRadius(Src->SoftSourceRadius);
		Dst->SetCastShadows(Src->CastShadows);
		Dst->SetCastVolumetricShadow(Src->bCastVolumetricShadow);
		Dst->ContactShadowLengthInWS = Src->ContactShadowLengthInWS;
		Dst->ContactShadowLength = Src->ContactShadowLength;
		Dst->ContactShadowCastingIntensity = Src->ContactShadowCastingIntensity;
		Dst->SetVolumetricScatteringIntensity(Src->VolumetricScatteringIntensity);
		Dst->SetIndirectLightingIntensity(Src->IndirectLightingIntensity);
		Dst->SetLightColor(Src->GetLightColor());
		Dst->SetIntensity(Src->Intensity);
		Dst->SetVisibility(Src->IsVisible());
	}

	void CopyRectLightRuntimeSettings(const URectLightComponent* Src, URectLightComponent* Dst)
	{
		if (!Src || !Dst) return;
		Dst->SetMobility(EComponentMobility::Movable);
		Dst->SetIntensityUnits(Src->IntensityUnits);
		Dst->SetSourceWidth(Src->SourceWidth);
		Dst->SetSourceHeight(Src->SourceHeight);
		Dst->SetAttenuationRadius(Src->AttenuationRadius);
		Dst->SetBarnDoorAngle(Src->BarnDoorAngle);
		Dst->SetBarnDoorLength(Src->BarnDoorLength);
		Dst->SetCastShadows(Src->CastShadows);
		Dst->SetCastVolumetricShadow(Src->bCastVolumetricShadow);
		Dst->ContactShadowLengthInWS = Src->ContactShadowLengthInWS;
		Dst->ContactShadowLength = Src->ContactShadowLength;
		Dst->ContactShadowCastingIntensity = Src->ContactShadowCastingIntensity;
		Dst->SetShadowBias(Src->ShadowBias);
		Dst->SetShadowSlopeBias(Src->ShadowSlopeBias);
		Dst->SetVolumetricScatteringIntensity(Src->VolumetricScatteringIntensity);
		Dst->SetIndirectLightingIntensity(Src->IndirectLightingIntensity);
		Dst->SetLightColor(Src->GetLightColor());
		Dst->SetIntensity(Src->Intensity);
		Dst->SetVisibility(Src->IsVisible());
	}
}

void AS47Web::BuildOutpostsSublevels()
{
	UWorld* World = GetWorld();
	const TCHAR* MapPackage = TEXT("/Game/Signal47/Maps/Caliche_Outposts");
	if (!World || !FPackageName::DoesPackageExist(MapPackage))
	{
		UE_LOG(LogS47Web, Display, TEXT("S47: Caliche_Outposts sublevel absent; skipped"));
		return;
	}
	const TSoftObjectPtr<UWorld> OutpostsLevel(FSoftObjectPath(TEXT("/Game/Signal47/Maps/Caliche_Outposts.Caliche_Outposts")));
	auto LoadInstance = [&](const TCHAR* InstanceName, const FTransform& Transform, bool bStartVisible) -> ULevelStreamingDynamic*
	{
		bool bSuccess = false;
		ULevelStreamingDynamic* LS = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(
			World, OutpostsLevel, Transform, bSuccess, InstanceName);
		if (!bSuccess || !LS)
		{
			UE_LOG(LogS47Web, Warning, TEXT("S47: Caliche_Outposts instance %s failed to stream"), InstanceName);
			return nullptr;
		}
		LS->SetShouldBeVisible(bStartVisible);
		LS->OnLevelShown.AddDynamic(this, &AS47Web::OnSublevelShown);
		return LS;
	};
	OutpostsLayer = MakeShared<FS47WorldLayer>();
	OutpostsMain = OutpostsLayer->LoadArea(World, TEXT("Caliche_Outposts"), TEXT("Caliche_Outposts_Main"), true);
	if (!OutpostsMain) return;
	OutpostsMain->OnLevelShown.AddDynamic(this, &AS47Web::OnSublevelShown);
	OutpostsFarmSaro = LoadInstance(TEXT("Caliche_Outposts_FarmSaro"), S47HighwayLandscape::AreaTransform(TEXT("saro")), false);
	World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
	bOutpostsBaked = HasBakedSublevel(TEXT("Caliche_Outposts"));
	ApplyOutpostsActorScopes(CurrentArea);
	if (bOutpostsBaked) DetachBakedOutpostsDuplicates();
	UE_LOG(LogS47Web, Display, TEXT("S47: Caliche_Outposts instances ready (baked=%d, main=%d farmsaro=%d)"),
		bOutpostsBaked ? 1 : 0, OutpostsMain ? 1 : 0, OutpostsFarmSaro ? 1 : 0);
}

void AS47Web::UpdateOutpostsSublevels(const FString& Area, bool bForceFlush)
{
	UWorld* World = GetWorld();
	if (!World || (!OutpostsMain && !OutpostsFarmSaro)) return;
	const US47Main* Main = US47Main::Get(this);
	const bool bFreeform = Main && Main->IsFreeform();
	const bool bWantMain = Area == TEXT("road") || Area == TEXT("diner") || Area == TEXT("saro") || Area == TEXT("station01");
	const bool bWantFarmSaro = bFreeform && Area == TEXT("saro");
	bool bChanged = false;
	bool bNeedsFullFlush = false;
	auto ApplyWant = [&](ULevelStreamingDynamic* LS, bool bWant)
	{
		if (!LS) return;
		if (LS->GetShouldBeVisibleFlag() != bWant)
		{
			LS->SetShouldBeVisible(bWant);
			bChanged = true;
		}
		if (bWant)
		{
			const ULevel* Loaded = LS->GetLoadedLevel();
			if (!Loaded) { bChanged = true; bNeedsFullFlush = true; }
			else if (!Loaded->bIsVisible) bChanged = true;
		}
	};
	ApplyWant(OutpostsMain, bWantMain);
	ApplyWant(OutpostsFarmSaro, bWantFarmSaro);
	if (bChanged || bForceFlush)
	{
		World->FlushLevelStreaming(bNeedsFullFlush ? EFlushLevelStreamingType::Full : EFlushLevelStreamingType::Visibility);
		if (!bOutpostsBaked) bOutpostsBaked = HasBakedSublevel(TEXT("Caliche_Outposts"));
		ApplyOutpostsActorScopes(Area);
		if (bOutpostsBaked) DetachBakedOutpostsDuplicates();
	}
	else
	{
		ApplyOutpostsActorScopes(Area);
	}
}

void AS47Web::RefreshOutpostsVisibility()
{
	UpdateOutpostsSublevels(CurrentArea, false);
}

void AS47Web::ApplyOutpostsActorScopes(const FString& Area)
{
	const US47Main* Main = US47Main::Get(this);
	const bool bFreeform = Main && Main->IsFreeform();
	const bool bRoadArea = Area == TEXT("road") || Area == TEXT("diner");
	const bool bSaroArea = Area == TEXT("saro");
	const bool bStationArea = Area == TEXT("station01");
	{
		const ULevel* KeyMain = BakedOutpostsMainLevel();
		const ULevel* KeyFarm = BakedOutpostsFarmSaroLevel();
		const FString Key = FString::Printf(TEXT("%s|%d|%p|%d|%p|%d"), *Area, bFreeform ? 1 : 0,
			KeyMain, KeyMain ? KeyMain->Actors.Num() : 0, KeyFarm, KeyFarm ? KeyFarm->Actors.Num() : 0);
		if (Key == AppliedOutpostsScopeKey) return;
		AppliedOutpostsScopeKey = Key;
	}

	if (ULevel* MainLvl = BakedOutpostsMainLevel())
	{
		for (AActor* A : MainLvl->Actors)
		{
			if (!IsValid(A)) continue;
			const bool bFarm = A->ActorHasTag(TEXT("S47Scope.FarmRoad"));
			const bool bLand = A->ActorHasTag(TEXT("S47Scope.LandRoad"));
			const bool bMotel = A->ActorHasTag(TEXT("S47Scope.MotelSaro"));
			const bool bStation = A->ActorHasTag(TEXT("S47Scope.Station01"));
			if (!bFarm && !bLand && !bMotel && !bStation) continue;
			const bool bLandAvailable = bLand
				&& (!A->ActorHasTag(TEXT("S47Site.Shack")) || S47LandLineShack::Available())
				&& (!A->ActorHasTag(TEXT("S47Site.MineCave")) || S47LandMine::CaveAvailable());
			const bool bShow =
				(bFarm && bFreeform && bRoadArea)
				|| (bLandAvailable && bFreeform && bRoadArea)
				|| (bMotel && bSaroArea)
				|| (bStation && bStationArea);
			OutpostsLayer->Mask(A, !bShow, bShow);
		}
	}
	if (ULevel* FarmLvl = BakedOutpostsFarmSaroLevel())
	{
		for (AActor* A : FarmLvl->Actors)
		{
			if (!IsValid(A)) continue;
			const bool bFarm = A->ActorHasTag(TEXT("S47Scope.FarmRoad"));
			const bool bHasAnyScope = bFarm
				|| A->ActorHasTag(TEXT("S47Scope.LandRoad"))
				|| A->ActorHasTag(TEXT("S47Scope.MotelSaro"))
				|| A->ActorHasTag(TEXT("S47Scope.Station01"));
			if (!bHasAnyScope) continue;
			const bool bShow = bFarm && bFreeform && bSaroArea;
			ApplyBakedOutpostActorVisibility(A, bShow);
		}
	}
}

ULevel* AS47Web::BakedOutpostsMainLevel() const
{
	return OutpostsMain ? OutpostsMain->GetLoadedLevel() : nullptr;
}

ULevel* AS47Web::BakedOutpostsFarmSaroLevel() const
{
	return OutpostsFarmSaro ? OutpostsFarmSaro->GetLoadedLevel() : nullptr;
}

void AS47Web::CollectLoadedOutpostsLevels(TArray<ULevel*>& OutLevels, bool bVisibleOnly) const
{
	OutLevels.Reset();
	for (const ULevelStreamingDynamic* LS : { OutpostsMain.Get(), OutpostsFarmSaro.Get() })
	{
		if (!LS) continue;
		ULevel* Level = LS->GetLoadedLevel();
		if (!Level) continue;
		if (bVisibleOnly && !Level->bIsVisible) continue;
		OutLevels.AddUnique(Level);
	}
	if (OutLevels.IsEmpty())
	{
		if (const UWorld* World = GetWorld())
		{
			for (ULevel* Level : World->GetLevels())
			{
				if (!Level) continue;
				if (bVisibleOnly && !Level->bIsVisible) continue;
				for (const AActor* Actor : Level->Actors)
				{
					if (Actor && Actor->Tags.Contains(TEXT("S47Baked.Caliche_Outposts")))
					{
						OutLevels.AddUnique(Level);
						break;
					}
				}
			}
		}
	}
}

TArray<ULightComponent*> AS47Web::FindBakedLightsByRole(FName RoleTag, bool bIncludeHiddenSublevels) const
{
	TArray<ULightComponent*> Out;
	if (RoleTag.IsNone()) return Out;
	TArray<ULevel*> Levels;
	CollectLoadedOutpostsLevels(Levels, !bIncludeHiddenSublevels);
	for (ULevel* Level : Levels)
	{
		if (!Level) continue;
		for (AActor* Actor : Level->Actors)
		{
			if (!IsValid(Actor)) continue;
			const bool bActorTagged = Actor->ActorHasTag(RoleTag);
			TInlineComponentArray<ULightComponent*> Comps;
			Actor->GetComponents(Comps);
			for (ULightComponent* LC : Comps)
			{
				if (!LC) continue;
				if (bActorTagged || LC->ComponentTags.Contains(RoleTag))
				{
					Out.AddUnique(LC);
				}
			}
		}
	}
	return Out;
}

void AS47Web::DetachBakedOutpostsDuplicates()
{
	if (!bOutpostsBaked) return;
	if (MotelV2)
	{
		MotelV2->DetachBakedDuplicates(Handles,OutpostsLayer.Get());
	}
	DetachBakedFieldModelsDuplicates();

	// Rebind Motel porch & Station01 exterior spot lights to baked actors when present.
	const TArray<ULightComponent*> PorchBaked = FindBakedLightsByRole(TEXT("S47Light.motel.porch"), true);
	const TArray<ULightComponent*> StationBaked = FindBakedLightsByRole(TEXT("S47Light.station01.exterior"), true);
	TSet<ULightComponent*> UsedLights;
	for (FExteriorLight& EL : ExteriorLights)
	{
		USpotLightComponent* Old = EL.Light.Get();
		if (!Old || Old->GetOwner() != this) continue;
		const bool bPorch = Old->ComponentTags.Contains(TEXT("S47Light.motel.porch")) || Old->GetName().StartsWith(TEXT("S47Exterior_CourtPorch"));
		const bool bStation = Old->ComponentTags.Contains(TEXT("S47Light.station01.exterior")) || Old->GetName().StartsWith(TEXT("S47Exterior_Station"));
		if (!bPorch && !bStation) continue;
		const TArray<ULightComponent*>& Candidates = bPorch ? PorchBaked : StationBaked;
		if (USpotLightComponent* Baked = ClaimNearestBakedLight<USpotLightComponent>(Old->GetComponentLocation(), Candidates, UsedLights))
		{
			CopySpotLightRuntimeSettings(Old, Baked);
			EL.Light = Baked;
			EL.LastK = -1.f;
			EL.bWasOn = Baked->IsVisible();
			Old->SetVisibility(false);
			Old->DestroyComponent();
		}
	}

	// Rebind Station01 hut rect lights to baked actors when present.
	const TArray<ULightComponent*> HutBaked = FindBakedLightsByRole(TEXT("S47Light.station01.hut"), true);
	for (FFixtureLight& FL : FixtureLights)
	{
		URectLightComponent* Old = FL.Light.Get();
		if (!Old || Old->GetOwner() != this) continue;
		const bool bHut = Old->ComponentTags.Contains(TEXT("S47Light.station01.hut")) || Old->GetName().StartsWith(TEXT("S47Fixture_Hut"));
		if (!bHut) continue;
		if (URectLightComponent* Baked = ClaimNearestBakedLight<URectLightComponent>(Old->GetComponentLocation(), HutBaked, UsedLights))
		{
			CopyRectLightRuntimeSettings(Old, Baked);
			FL.Light = Baked;
			FL.LastK = -1.f;
			Old->SetVisibility(false);
			Old->DestroyComponent();
		}
	}
}
