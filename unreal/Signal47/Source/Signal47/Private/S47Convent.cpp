#include "S47Convent.h"
#include "S47ConventPart.h"
#include "S47TownLevel.h"
#include "S47Audio.h"
#include "S47CalicheAccess.h"
#include "S47FreeformTerrain.h"
#include "S47GroundEdits.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47PropCatalogue.h"
#include "S47Props.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47TownSites.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Convent, Log, All);

// CHURCH-COLONIAL-20261113. See S47Convent.h.
namespace S47Convent
{
namespace
{
	const TCHAR* const BackUse = TEXT("access:ChurchBack");
	const TCHAR* const BackRect = TEXT("convent:door:back");
	const TCHAR* const FloorTag = TEXT("convent");
	const TCHAR* const PadId = TEXT("church");
	constexpr double Swing = .45;      // seconds, the back door by hand
	constexpr double HalfWall = .2;

	struct FLandPiece { TWeakObjectPtr<USceneComponent> C; double X = 0, Z = 0, Up = 0; };
	struct FNightLamp { TWeakObjectPtr<UPointLightComponent> L; float Lumens = 0; };
	struct FState
	{
		TWeakObjectPtr<US47Main> Main;
		TWeakObjectPtr<UStaticMeshComponent> Leaf;
		FVector Root = FVector::ZeroVector, Origin = FVector::ZeroVector;
		bool bBuilt = false, bOpen = false;
		double K = 0, Last = -1, SeatIn = 0, Age = 0;
		double BackDepthM = 0;
		bool bGroundSaid = false;
		int32 Applied = -1, Up = 0;
		TArray<FLandPiece> Land;
		TArray<FNightLamp> Night;
		float LastMask = -1.f;
	};
	FState S;
	bool bWantOpen = false, bWantSet = false;   // a load's state, come before the church is built

	FVector Vec3(const TArray<TSharedPtr<FJsonValue>>& A, const FVector& Else = FVector::ZeroVector)
	{
		return A.Num() >= 3 ? FVector(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber()) : Else;
	}
	FPlan ReadPlan()
	{
		FPlan P;
		const FString Path = FPaths::ProjectConfigDir() / TEXT("Props/church_convent.json");
		FString Text; TSharedPtr<FJsonObject> J;
		if (!FFileHelper::LoadFileToString(Text, *Path)) { P.Error = TEXT("no Config/Props/church_convent.json"); return P; }
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J) { P.Error = TEXT("church_convent.json is not JSON"); return P; }
		J->TryGetStringField(TEXT("meshes"), P.MeshRoot); J->TryGetStringField(TEXT("room"), P.Room);
		const TSharedPtr<FJsonObject>* O = nullptr;
		if (J->TryGetObjectField(TEXT("doors"), O) && O && O->IsValid())
		{
			(*O)->TryGetNumberField(TEXT("width"), P.DoorWidth); (*O)->TryGetNumberField(TEXT("height"), P.DoorHeight);
			const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
			if ((*O)->TryGetArrayField(TEXT("front"), A) && A->Num() >= 2) P.Front = FVector2D((*A)[0]->AsNumber(), (*A)[1]->AsNumber());
			if ((*O)->TryGetArrayField(TEXT("back"), A) && A->Num() >= 2) P.Back = FVector2D((*A)[0]->AsNumber(), (*A)[1]->AsNumber());
		}
		if (J->TryGetObjectField(TEXT("pad"), O) && O && O->IsValid())
		{
			(*O)->TryGetNumberField(TEXT("x0"), P.PadX0); (*O)->TryGetNumberField(TEXT("x1"), P.PadX1); (*O)->TryGetNumberField(TEXT("z0"), P.PadZ0); (*O)->TryGetNumberField(TEXT("z1"), P.PadZ1);
			(*O)->TryGetNumberField(TEXT("under"), P.PadUnder); (*O)->TryGetNumberField(TEXT("bank"), P.PadBank);
		}
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (J->TryGetArrayField(TEXT("pieces"), List)) for (const TSharedPtr<FJsonValue>& V : *List)
		{
			const TSharedPtr<FJsonObject> E = V->AsObject(); if (!E) continue;
			FPiece Q; E->TryGetStringField(TEXT("id"), Q.Id); E->TryGetStringField(TEXT("mesh"), Q.Mesh);
			const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
			if (E->TryGetArrayField(TEXT("at"), A)) Q.At = Vec3(*A);
			if (E->TryGetArrayField(TEXT("scale"), A)) Q.Scale = Vec3(*A, FVector::OneVector);
			E->TryGetNumberField(TEXT("yaw"), Q.Yaw); E->TryGetBoolField(TEXT("land"), Q.bLand); E->TryGetBoolField(TEXT("shadow"), Q.bShadow);
			P.Pieces.Add(Q);
		}
		if (J->TryGetArrayField(TEXT("boxes"), List)) for (const TSharedPtr<FJsonValue>& V : *List)
		{
			const TSharedPtr<FJsonObject> E = V->AsObject(); if (!E) continue;
			FBoxPart Q; E->TryGetStringField(TEXT("id"), Q.Id);
			const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
			if (E->TryGetArrayField(TEXT("at"), A)) Q.At = Vec3(*A);
			if (E->TryGetArrayField(TEXT("size"), A)) Q.Size = Vec3(*A, FVector::OneVector);
			FString Hex; if (E->TryGetStringField(TEXT("colour"), Hex)) Q.Colour = uint32(FCString::Strtoui64(*Hex, nullptr, 16));
			E->TryGetBoolField(TEXT("shadow"), Q.bShadow); E->TryGetBoolField(TEXT("land"), Q.bLand);
			P.Boxes.Add(Q);
		}
		if (J->TryGetArrayField(TEXT("words"), List)) for (const TSharedPtr<FJsonValue>& V : *List)
		{
			const TSharedPtr<FJsonObject> E = V->AsObject(); if (!E) continue;
			FWordsL Q; E->TryGetStringField(TEXT("text"), Q.Text);
			const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
			if (E->TryGetArrayField(TEXT("at"), A)) Q.At = Vec3(*A);
			E->TryGetNumberField(TEXT("yaw"), Q.Yaw); E->TryGetNumberField(TEXT("size"), Q.Size); E->TryGetBoolField(TEXT("land"), Q.bLand);
			P.Words.Add(Q);
		}
		const auto Rects = [&J](const TCHAR* Key, TArray<FRectL>& Out)
		{
			const TArray<TSharedPtr<FJsonValue>>* L = nullptr;
			if (J->TryGetArrayField(Key, L)) for (const TSharedPtr<FJsonValue>& V : *L)
			{
				const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray();
				if (A.Num() < 4) continue;
				FRectL R; R.X0 = A[0]->AsNumber(); R.X1 = A[1]->AsNumber(); R.Z0 = A[2]->AsNumber(); R.Z1 = A[3]->AsNumber();
				if (A.Num() > 4) R.Id = A[4]->AsString();
				Out.Add(R);
			}
		};
		Rects(TEXT("walls"), P.Walls); Rects(TEXT("blocks"), P.Blocks);
		if (J->TryGetArrayField(TEXT("lights"), List)) for (const TSharedPtr<FJsonValue>& V : *List)
		{
			const TSharedPtr<FJsonObject> E = V->AsObject(); if (!E) continue;
			FLightL Q; E->TryGetStringField(TEXT("id"), Q.Id);
			const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
			if (E->TryGetArrayField(TEXT("at"), A)) Q.At = Vec3(*A);
			if (E->TryGetArrayField(TEXT("colour"), A)) { const FVector C = Vec3(*A, FVector::OneVector); Q.Colour = FLinearColor(float(C.X), float(C.Y), float(C.Z)); }
			double N = 0; if (E->TryGetNumberField(TEXT("lumens"), N)) Q.Lumens = float(N);
			E->TryGetNumberField(TEXT("reach"), Q.Reach); E->TryGetBoolField(TEXT("shadows"), Q.bShadows); E->TryGetBoolField(TEXT("night"), Q.bNight);
			P.Lights.Add(Q);
		}
		if (P.MeshRoot.IsEmpty() || P.Pieces.IsEmpty() || P.Walls.IsEmpty()) { P.Error = TEXT("church_convent.json has no meshes root, pieces or walls"); return P; }
		P.bRead = true;
		return P;
	}
	FS47Rect WalkRect(const FVector& Root, double X0, double X1, double Z0, double Z1, const FString& Id)
	{
		FS47Rect R; R.MinX = Root.X + FMath::Min(X0, X1); R.MaxX = Root.X + FMath::Max(X0, X1); R.MinZ = Root.Z + FMath::Min(Z0, Z1); R.MaxZ = Root.Z + FMath::Max(Z0, Z1); R.Id = Id;
		return R;
	}
	FName BoxKey(const FBoxPart& B) { return FS47TownLevel::RemodelKey(TEXT("convent.box"), B.Id); }

	const FBoxPart* FixedBox(const AS47ConventPart* Part)
	{
		return Plan().Boxes.FindByPredicate([Part](const FBoxPart& B) { return !B.bLand && Part->ActorHasTag(BoxKey(B)); });
	}

	UMaterialInstanceDynamic* BoxFinish(UStaticMeshComponent* C, UMaterialInterface* Plain, const FLinearColor& Color)
	{
		auto* Mid = UMaterialInstanceDynamic::Create(Plain, C);
		Mid->SetVectorParameterValue(TEXT("Color"), Color);
		Mid->SetScalarParameterValue(TEXT("Roughness"), .95f);
		return Mid;
	}

	void Prim(UStaticMeshComponent* C, bool bShadow)
	{
		C->SetMobility(EComponentMobility::Movable);
		C->SetCastShadow(bShadow);
		// sight, the camera and the use ray stop at it; the walker is held by the plan's own rectangles
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
	double LandY(const FVector& Origin, double WorldX, double WorldZ) { return Origin.Y + S47RoadTerrain::SurfaceY(WorldX - Origin.X, WorldZ - Origin.Z); }
	// Optional scene marker on sacArch's permanent Placement, never the transient mesh.
	// Only jamb depth changes. Leave both wall edges, threshold, path and floor intact.
	double BackMount(const UStaticMeshComponent* Arch, const FVector& Hinge)
	{
		const auto* Owner = Arch ? Cast<AS47ConventPart>(Arch->GetOwner()) : nullptr;
		if (!IsValid(Owner)) return 0.;
		const auto Marks = Owner->GetComponentsByTag(USceneComponent::StaticClass(), TEXT("S47Hinge.ChurchBack"));
		if (Marks.IsEmpty()) return 0.;
		const auto* M = Marks.Num() == 1 ? Cast<USceneComponent>(Marks[0]) : nullptr;
		if (IsValid(M) && M->GetClass() == USceneComponent::StaticClass() && M->IsRegistered()
			&& M->GetOwner() == Owner && M->GetAttachParent() == Owner->GetRootComponent()
			&& !M->IsUsingAbsoluteLocation() && !M->IsUsingAbsoluteRotation() && !M->IsUsingAbsoluteScale()
#if WITH_EDITORONLY_DATA
			&& !M->IsEditorOnly()
#endif
			&& Owner->StaticMeshComponent.Get() == Arch && Owner->ActorHasTag(TEXT("S47TownPart.convent.sacArch"))
			&& !Owner->GetAttachParentActor() && !M->GetComponentTransform().ContainsNaN()
			&& M->GetRelativeTransform().GetRotation().Equals(FQuat::Identity, .00001)
			&& M->GetComponentScale().Equals(FVector::OneVector, .00001))
		{
			const FVector Delta = M->GetComponentLocation() - S47Three::ToUE(Hinge);
			const double Cm = FMath::RoundToDouble(Delta.X);
			if (Cm >= 0. && Cm <= 5. && Delta.Equals(FVector(Cm, 0, 0), .001))
			{
				UE_LOG(LogS47Convent, Display, TEXT("S47 church back marker depth_cm=%.0f"), Cm);
				return Cm * .01;
			}
		}
		UE_LOG(LogS47Convent, Warning, TEXT("S47 church: invalid rear hinge marker, using original jamb"));
		return 0.;
	}
	void PoseLeaf()
	{
		UStaticMeshComponent* C = S.Leaf.Get(); if (!C) return;
		const FPlan& P = Plan();
		// hung on the north jamb, its outside to the east; it swings in to the west
		C->SetWorldLocation(S47Three::ToUE(S.Root + FVector(P.Back.X + S.BackDepthM, 0, P.Back.Y - P.DoorWidth * .5)));
		C->SetWorldRotation(FRotator(0, 180.0 + 95.0 * FMath::Clamp(S.K, 0.0, 1.0), 0));
	}
	void ApplyWalk(US47Main* M)
	{
		if (!M || !M->Web) return;
		const bool bShut = !S.bOpen;
		if (S.Applied == int32(bShut)) return;
		S.Applied = int32(bShut);
		for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) for (FS47Rect& C : M->Web->CollidersMutable(Area)) if (C.Id == BackRect) C.bEnabled = bShut;
	}
	void UseBack()
	{
		US47Main* M = S.Main.Get(); if (!M || !M->Web) return;
		// (shut only when nobody stands in the doorway, as the town's other doors)
		if (S.bOpen && M->Player && M->World && !M->World->bDriving)
		{
			const double R = M->Player->Radius, X = M->Player->Pos.X, Z = M->Player->Pos.Z;
			for (const FS47Rect& C : M->Web->CollidersMutable(TEXT("road"))) if (C.Id == BackRect && X + R > C.MinX && X - R < C.MaxX && Z + R > C.MinZ && Z - R < C.MaxZ)
			{
				if (M->UI) M->UI->Toast(TEXT("Step clear of the doorway before closing it."), 3);
				return;
			}
		}
		S.bOpen = !S.bOpen; ApplyWalk(M);
		if (M->Audio) M->Audio->Sfx(M->Audio->Or(TEXT("door_latch"), TEXT("switch")), FS47Sound());
		M->RequestAutosave(false);
		UE_LOG(LogS47Convent, Display, TEXT("S47: church: the sacristy's back door %s by hand"), S.bOpen ? TEXT("opened") : TEXT("shut"));
	}
}
	const FPlan& Plan() { static const FPlan P = ReadPlan(); return P; }
	bool Present()
	{
		static const bool bHere = []
		{
			const FPlan& P = Plan();
			if (FParse::Param(FCommandLine::Get(), TEXT("S47NoConvent"))) { UE_LOG(LogS47Convent, Display, TEXT("S47: church: -S47NoConvent, the white board church stands")); return false; }
			if (!P.bRead) { UE_LOG(LogS47Convent, Warning, TEXT("S47: church: %s; the white board church stands"), *P.Error); return false; }
			TSet<FString> Missing;
			for (const FPiece& Q : P.Pieces) if (!S47PropCatalogue::Here(P.AssetOf(Q))) Missing.Add(Q.Mesh);
			if (Missing.Num()) { UE_LOG(LogS47Convent, Display, TEXT("S47: church: %d Cosmos meshes of the mission church are not here (Tools/cosmosconvent), the white board church stands: %s"), Missing.Num(), *FString::Join(Missing.Array(), TEXT(", "))); return false; }
			return true;
		}();
		return bHere;
	}
	bool Standing() { return S.bBuilt && S.Main.IsValid(); }
	bool BackOpen() { return Standing() ? S.bOpen : bWantOpen; }
	void SetBackOpen(bool bOpen, bool bQuiet)
	{
		bWantOpen = bOpen; bWantSet = true;
		if (!Standing()) return;
		S.bOpen = bOpen; S.Applied = -1;
		if (bQuiet) { S.K = bOpen ? 1 : 0; PoseLeaf(); }
		ApplyWalk(S.Main.Get());
	}

	// Shared with the ordinary load path. Restoring the whole town in a probe can
	// call AS47Props::UseDoor and request a save for an unrelated door.
	void RestoreBack(const TSharedPtr<FJsonObject>& Doors)
	{
		SetBackOpen(S47J::Bool(Doors, TEXT("churchBack"), false), true);
	}

	bool AuditAccess(US47Main* M, TArray<FString>& Lines)
	{
		AS47Web* W = M->Web.Get(); // isolated AccessAudit, already in diner
		UWorld* World = W->GetWorld();
		if (!World || !M->Player || !M->Inter || W->Area() != TEXT("diner")) return false;
		const bool Disabled = FParse::Param(FCommandLine::Get(), TEXT("S47NoConvent"));
		const bool ExpectMissing = FParse::Param(FCommandLine::Get(), TEXT("S47ExpectConventMissing"));
		const FPlan& P = Plan();
		if (ExpectMissing)
		{
			// This probe hides the whole pack, independently of the explicit legacy switch.
			TSet<FName> Models, Missing;
			for (const FPiece& Q : P.Pieces)
			{
				const FString Path = P.AssetOf(Q);
				const FName Key(*Path);
				Models.Add(Key);
				if (!S47PropCatalogue::Here(Path)) Missing.Add(Key);
			}
			const bool Absent = FParse::Param(FCommandLine::Get(), TEXT("S47ConventBoxAudit"))
				&& !Disabled && P.bRead && P.MeshRoot == TEXT("/Game/Licensed/CosmosConvent/Convent/Meshes")
				&& P.Pieces.Num() == 125 && Models.Num() == 28 && Missing.Num() == Models.Num() && !Present();
			Lines.Add(FString::Printf(TEXT("%s convent missing unique=%d"), Absent ? TEXT("PASS") : TEXT("FAIL"), Missing.Num()));
			if (!Absent) return false;
		}
		const bool Off = Disabled || ExpectMissing;
		FCollisionResponseContainer Sight(ECR_Ignore);
		Sight.SetResponse(ECC_Visibility, ECR_Block);
		auto Live = [&](UStaticMeshComponent* C, const FCollisionResponseContainer& Channels)
		{
			return IsValid(C) && C->GetWorld() == World && C->IsRegistered() && C->IsVisible() && !C->bHiddenInGame
				&& IsValid(C->GetOwner()) && !C->GetOwner()->IsHidden() && C->GetOwner()->GetActorEnableCollision()
				&& C->GetStaticMesh() && C->GetCollisionEnabled() == ECollisionEnabled::QueryOnly
				&& C->GetCollisionResponseToChannels() == Channels;
		};
		int32 Slots = 0, Bound = 0, BoxSlots = 0, BoxBound = 0;
		TSet<FName> BoxIds;
		TSet<FString> Seen;
		for (TActorIterator<AS47ConventPart> It(World); It; ++It)
		{
			const auto* Box = FixedBox(*It);
			if (Box)
			{
				if (BoxIds.Contains(BoxKey(*Box))) return false;
				BoxIds.Add(BoxKey(*Box));
				++BoxSlots;
			}
			else ++Slots;
			auto* C = It->StaticMeshComponent.Get();
			if (Off)
			{
				if (C || It->FindComponentByClass<UStaticMeshComponent>() || !It->IsHidden() || It->GetActorEnableCollision()) return false;
				continue;
			}
			if (!Live(C, Sight) || C->GetOwner() != *It) return false;
			const auto* N = W->Node(W->NodeOf(C));
			if (Box)
			{
				if (!N || N->Comp.Get() != C || N->Name != TEXT("caliche-convent:box:") + Box->Id
					|| C->GetStaticMesh()->GetPathName() != TEXT("/Engine/BasicShapes/Cube.Cube")
					|| bool(C->CastShadow) != It->bCastShadow || !C->GetMaterial(0)) return false;
				if (It->Materials.Num() && !It->Materials[0].IsNull())
				{
					if (C->GetMaterial(0) != It->Materials[0].Get()) return false;
				}
				else
				{
					const auto* Mid = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0));
					FLinearColor Color; float Roughness = 0;
					if (!Mid || Mid->GetOuter() != C || !Mid->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")), Color)
						|| !Color.Equals(It->BoxColor, 1.e-5f) || !Mid->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Roughness")), Roughness)
						|| !FMath::IsNearlyEqual(Roughness, .95f)) return false;
				}
				Seen.Add(N->Name);
				++BoxBound;
				continue;
			}
			const FPiece* Piece = P.Pieces.FindByPredicate([&](const FPiece& Q)
			{
				return !Q.bLand && It->ActorHasTag(FS47TownLevel::RemodelKey(TEXT("convent"), Q.Id));
			});
			if (!Piece || Seen.Contains(TEXT("caliche-convent:") + Piece->Id) || !N || N->Comp.Get() != C || N->Name != TEXT("caliche-convent:") + Piece->Id
				|| C->GetStaticMesh()->GetPathName() != P.AssetOf(*Piece)) return false;
			Seen.Add(N->Name);
			++Bound;
		}
		bool Ok = Slots == 105 && Bound == (Off ? 0 : 105) && Present() == !Off && Standing() == !Off;
		Ok &= (Off ? S47CalicheAccess::OldChurchParts() > 0 : S47CalicheAccess::OldChurchParts() == 0);
		Lines.Add(FString::Printf(TEXT("%s convent bindings slots=%d active=%d"), Ok ? TEXT("PASS") : TEXT("FAIL"), Slots, Bound));
		if (BoxSlots || FParse::Param(FCommandLine::Get(), TEXT("S47ConventBoxAudit")))
		{
			const bool BoxesOk = BoxSlots == 33 && BoxBound == (Off ? 0 : 33);
			Lines.Add(FString::Printf(TEXT("%s convent boxes slots=%d active=%d"), BoxesOk ? TEXT("PASS") : TEXT("FAIL"), BoxSlots, BoxBound));
			Ok &= BoxesOk;
		}
		int32 Nodes = 0;
		for (int32 I = 0; I < W->PartCount(); ++I)
			if (const auto* N = W->Node(I); N && N->Name.StartsWith(TEXT("caliche-convent:")))
			{
				if (Off) return false;
				if (Seen.Contains(N->Name)) ++Nodes;
			}
		if (Off) return Ok && !M->Inter->Get(BackUse) && !S.Leaf.IsValid();
		if (Nodes != Bound + BoxBound) return false;

		auto* Leaf = S.Leaf.Get();
		auto* Use = M->Inter->Get(BackUse);
		Sight.SetResponse(ECC_GameTraceChannel1, ECR_Block);
		if (!Ok || S.Main.Get() != M || !Live(Leaf, Sight) || Leaf->GetOwner() != W || W->UsableAt(Leaf) != BackUse
			|| !Use || !Use->Use || !Use->Label || Use->Object.W != W || Use->Object.I != W->NodeOf(Leaf)
			|| Leaf->GetStaticMesh()->GetPathName() != TEXT("/Game/CalicheAccess/SM_Access_Church_Door.SM_Access_Church_Door")) return false;
		const FVector Mid = S.Root + FVector(P.Back.X + S.BackDepthM, 0, P.Back.Y);
		const FVector Hinge = S47Three::ToUE(Mid - FVector(0, 0, P.DoorWidth * .5));
		const double R = M->Player->Radius;
		// Check both collision lists against an actual booth component, independently of
		// the temporary plan that created them. Legacy levels have no booth box actors.
		const bool bCheckBooth = W->TownLevel && W->TownLevel->HasConventBoxes();
		FS47Rect Booth;
		if (bCheckBooth)
		{
			const FRectL* Block = P.Blocks.FindByPredicate([](const FRectL& B) { return B.Id == TEXT("confessional"); });
			const FPiece* Anchor = P.Pieces.FindByPredicate([](const FPiece& Q) { return Q.Id.StartsWith(TEXT("conf")); });
			if (!Block || !Anchor || Anchor->bLand) return false;
			const auto* Component = W->TownLevel->PeekPart(FS47TownLevel::RemodelKey(TEXT("convent"), Anchor->Id));
			if (!IsValid(Component) || !Component->IsRegistered()) return false;
			const double Shift = S47Three::ToThree(Component->GetComponentLocation()).Z - S.Root.Z - Anchor->At.Z;
			Booth = WalkRect(S.Root, Block->X0, Block->X1, Block->Z0 + Shift, Block->Z1 + Shift, TEXT("convent:block:confessional"));
		}
		TArray<FS47Rect*> Doors;
		for (const TCHAR* Area : { TEXT("road"), TEXT("diner") })
		{
			int32 Count = Doors.Num(), BoothCount = 0;
			for (FS47Rect& B : W->CollidersMutable(Area))
			{
				if (bCheckBooth && B.Id == Booth.Id)
				{
					if (++BoothCount != 1 || !B.bEnabled || !FMath::IsNearlyEqual(B.MinX, Booth.MinX, .0001)
						|| !FMath::IsNearlyEqual(B.MaxX, Booth.MaxX, .0001) || !FMath::IsNearlyEqual(B.MinZ, Booth.MinZ, .0001)
						|| !FMath::IsNearlyEqual(B.MaxZ, Booth.MaxZ, .0001)) return false;
					UE_LOG(LogS47Convent, Display, TEXT("S47: church booth collision %s x=%.4f..%.4f z=%.4f..%.4f"),
						Area, B.MinX, B.MaxX, B.MinZ, B.MaxZ);
				}
				if (B.Id == BackRect) Doors.Add(&B);
				else if (B.bEnabled && Mid.Y >= B.MinY && Mid.Y <= B.MaxY && Mid.Z > B.MinZ - R && Mid.Z < B.MaxZ + R
					&& B.MinX - R < Mid.X + .55 && B.MaxX + R > Mid.X - .55) return false;
			}
			if (Doors.Num() != Count + 1 || (bCheckBooth && BoothCount != 1)) return false;
		}
		const FTransform Before = Leaf->GetComponentTransform();
		const bool Open = S.bOpen, Wanted = bWantOpen, Pending = bWantSet;
		const bool Road = Doors[0]->bEnabled, Diner = Doors[1]->bEnabled;
		const double K = S.K;
		const int32 Applied = S.Applied;
		// No early return between first change and restoration. Never invoke UseBack.
		for (bool Target : { false, true, false })
		{
			SetBackOpen(Target, true);
			const auto State = S47J::New();
			S47CalicheAccess::Save(State);
			const auto Saved = S47J::Obj(State, TEXT("calicheAccessDoors"));
			bool Pass = S47J::Bool(Saved, TEXT("churchBack"), !Target) == Target;
			SetBackOpen(!Target, true);
			Pass &= BackOpen() != Target;
			RestoreBack(Saved);
			Pass &= BackOpen() == Target && Use->Label() == (Target ? TEXT("Close door") : TEXT("Open door"))
				&& Leaf->GetComponentLocation().Equals(Hinge, .1) && Leaf->GetComponentScale().Equals(Before.GetScale3D(), .001)
				&& Leaf->GetComponentQuat().Equals(FRotator(0, Target ? 275. : 180., 0).Quaternion(), .0001);
			for (const FS47Rect* B : Doors)
				Pass &= B->bEnabled != Target && B->MinY <= Mid.Y && B->MaxY >= Mid.Y
					&& FMath::Abs(B->MinX - Mid.X + .11) < .001 && FMath::Abs(B->MaxX - Mid.X - .11) < .001
					&& B->MinZ < Mid.Z - R && B->MaxZ > Mid.Z + R;
			const FVector Eye = S47Three::ToUE(Mid + FVector(0, 1.4, 0));
			for (double X : { -55., 55. }) for (auto Channel : { ECC_Visibility, ECC_GameTraceChannel1 })
			{
				FHitResult Hit;
				const FVector Delta(X, 0, 0);
				const bool Block = World->LineTraceSingleByChannel(Hit, Eye - Delta, Eye + Delta, Channel);
				if (Target ? Block : (!Block || Hit.bStartPenetrating || Hit.GetComponent() != Leaf))
				{
					Lines.Add(FString::Printf(TEXT("FAIL convent back open=%d X=%g channel=%d hit=%s"), int32(Target), X,
						int32(Channel), *GetNameSafe(Hit.GetComponent())));
					Pass = false;
				}
			}
			Lines.Add(FString::Printf(TEXT("%s convent back door restore open=%d both directions"), Pass ? TEXT("PASS") : TEXT("FAIL"), int32(Target)));
			Ok &= Pass;
		}
		S.bOpen = Open; S.K = K; S.Applied = Applied; bWantOpen = Wanted; bWantSet = Pending;
		Doors[0]->bEnabled = Road; Doors[1]->bEnabled = Diner;
		Leaf->SetWorldTransform(Before);
		return Ok && BackOpen() == Open && Leaf->GetComponentTransform().Equals(Before, .001)
			&& Doors[0]->bEnabled == Road && Doors[1]->bEnabled == Diner;
	}
	FVector2D BackDoorRoad()
	{
		// (the room's root is fixed by the town's assembly: world x 8021, z 2095.5; the road's metres are the world's less 8000)
		const FPlan& P = Plan();
		return FVector2D(21.0 + P.Back.X + .3, 2095.5 + P.Back.Y);   // (the arch piece's outer face stands 0.3 m out from the wall's middle plane)
	}

	void LevelGround(US47Main* M, const FVector& Root)
	{
		// Level with the floor under the church and its forecourt, a soft bank down to the land round it (the ground mesh holds the
		// same since Tools/freeformterrain/site_ground.py cut it in; the walls' feet go a metre down for a ground that does not).
		const FPlan& P = Plan();
		if (!M || !M->Web || !P.bRead || P.PadX1 <= P.PadX0) return;
		FVector Origin = FVector::ZeroVector;
		if (const FS47Obj G = M->Web->Obj(TEXT("world.town.group"))) Origin = G.WorldPosition();
		S47GroundEdits::FPad Pad;
		Pad.R.X = Root.X - Origin.X + (P.PadX0 + P.PadX1) * .5; Pad.R.Z = Root.Z - Origin.Z + (P.PadZ0 + P.PadZ1) * .5;
		Pad.R.HalfX = (P.PadX1 - P.PadX0) * .5; Pad.R.HalfZ = (P.PadZ1 - P.PadZ0) * .5;
		Pad.Y = Root.Y - Origin.Y - P.PadUnder; Pad.Bank = P.PadBank;
		S47GroundEdits::Set(PadId, { Pad }, {});
		S47FreeformTerrain::SitesChanged(M->Web);
	}
	// The booth is a rigid assembly against the west wall. Only a common slide north
	// keeps both the front door and the metre of aisle before the first pew clear.
	// Inspect the actual level slots before claiming anything or moving the walker block.
	static bool AlignBooth(const FS47TownLevel& Town, const FVector& Root, FPlan& Local)
	{
		auto* Block = Local.Blocks.FindByPredicate([](const FRectL& R) { return R.Id == TEXT("confessional"); });
		if (!Block || Local.Blocks.FilterByPredicate([](const FRectL& R) { return R.Id == TEXT("confessional"); }).Num() != 1) return false;
		TSet<FName> Keys;
		double Slide = 0;
		auto Match = [&](FName Key, const FVector& At, double Yaw, const FVector& Scale, const FString& Path)
		{
			const auto* C = Town.PeekPart(Key);
			const auto* A = C ? Cast<AS47ConventPart>(C->GetOwner()) : nullptr;
			if (!IsValid(A) || Keys.Contains(Key) || !A->ActorHasTag(Key) || A->StaticMeshComponent.Get() != C
				|| !C->IsRegistered() || C->Mobility != EComponentMobility::Movable || !C->GetStaticMesh()
				|| C->GetStaticMesh()->GetPathName() != Path || C->GetAttachParent() != A->GetRootComponent()
				|| C->GetComponentTransform().ContainsNaN() || !C->GetRelativeTransform().Equals(FTransform::Identity, 1.e-5)
				|| !C->GetComponentQuat().Equals(FRotator(0, Yaw, 0).Quaternion(), 1.e-5)
				|| !C->GetComponentScale().Equals(Scale, 1.e-5)) return false;
			const FVector Delta = C->GetComponentLocation() - S47Three::ToUE(Root + At);
			if (!Keys.Num()) Slide = FMath::RoundToDouble(Delta.Y);
			Keys.Add(Key);
			return Slide >= -50 && Slide <= 0 && Delta.Equals(FVector(0, Slide, 0), .01);
		};
		for (const auto& Q : Local.Pieces)
			if (Q.Id.StartsWith(TEXT("conf")) && (Q.bLand || !Match(FS47TownLevel::RemodelKey(TEXT("convent"), Q.Id),
				Q.At, Q.Yaw, Q.Scale, Local.AssetOf(Q)))) return false;
		if (Keys.Num() != 6) return false;
		for (const auto& B : Local.Boxes)
			if (B.Id.StartsWith(TEXT("conf")) && (B.bLand || !Match(BoxKey(B), B.At, 0,
				FVector(B.Size.X, B.Size.Z, B.Size.Y), TEXT("/Engine/BasicShapes/Cube.Cube")))) return false;
		if (Keys.Num() != 25) return false;
		if (Slide != 0)
		{
			Block->Z0 += Slide * .01; Block->Z1 += Slide * .01;
			int32 Pocket = -1;
			if (!WayOut(Local, true, true, &Pocket) || Pocket != 0 || !WayOut(Local, false, true)
				|| !WayOut(Local, true, false) || WayOut(Local, false, false)) return false;
			for (auto& Q : Local.Pieces) if (Q.Id.StartsWith(TEXT("conf"))) Q.At.Z += Slide * .01;
			for (auto& B : Local.Boxes) if (B.Id.StartsWith(TEXT("conf"))) B.At.Z += Slide * .01;
		}
		UE_LOG(LogS47Convent, Display, TEXT("S47: church booth group=25 slide_cm=%.0f block_z=%.3f..%.3f"), Slide, Block->Z0, Block->Z1);
		return true;
	}

	void Build(US47Main* M, const FVector& Root, USceneComponent* Parent, int32 ParentNode, UStaticMesh* DoorLeaf)
	{
		S = FState();
		if (!M || !M->Web || !Parent || !Present()) return;
		AS47Web* W = M->Web;
		// Before box actors existed the original six soft parts still had valid
		// individual claims. Retain that exact path on legacy levels only.
		FPlan Local = Plan();
		if (W->TownLevel && W->TownLevel->HasConventBoxes() && !AlignBooth(*W->TownLevel.Get(), Root, Local))
		{
			// All level parts remain masked. Omit their runtime replacements and
			// the walk block in both frames, including after a failed WayOut.
			Local.Pieces.RemoveAll([](const FPiece& Q) { return Q.Id.StartsWith(TEXT("conf")); });
			Local.Boxes.RemoveAll([](const FBoxPart& B) { return B.Id.StartsWith(TEXT("conf")); });
			Local.Blocks.RemoveAll([](const FRectL& R) { return R.Id == TEXT("confessional"); });
			UE_LOG(LogS47Convent, Error, TEXT("S47: invalid church booth group or blocked exit, omitted all 25 parts and walk block"));
		}
		const FPlan& P = Local;
		S.Main = M; S.Root = Root;
		if (const FS47Obj G = W->Obj(TEXT("world.town.group"))) S.Origin = G.WorldPosition();
		LevelGround(M, Root);
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		UMaterialInterface* Plain = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
		TMap<FString, UStaticMesh*> Meshes;
		int32 Tris = 0, Bound = 0, Fixed = 0;
		for (const FPiece& Q : P.Pieces)
		{
			UStaticMesh*& Mesh = Meshes.FindOrAdd(Q.Mesh);
			if (!Mesh) Mesh = S47PropCatalogue::LoadIfHere(P.AssetOf(Q));
			if (!Mesh) continue;
			const double WX = Root.X + Q.At.X, WZ = Root.Z + Q.At.Z;
			const double Y = Q.bLand ? LandY(S.Origin, WX, WZ) + Q.At.Y : Root.Y + Q.At.Y;
			const FTransform Pose(FRotator(0, Q.Yaw, 0), S47Three::ToUE(WX, Y, WZ), Q.Scale);
			UStaticMeshComponent* C = nullptr;
			if (!Q.bLand)
			{
				++Fixed;
				if (W->TownLevel)
					C = W->TownLevel->Claim(FS47TownLevel::RemodelKey(TEXT("convent"), Q.Id), &Pose, Mesh, FS47TownLevel::EProp::Access);
			}
			if (C)
			{
				++Bound;
				if (Q.Id == TEXT("sacArch"))
					S.BackDepthM = BackMount(C, Root + FVector(P.Back.X, 0, P.Back.Y - P.DoorWidth * .5));
			}
			else
			{
				C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(*(TEXT("S47Convent_") + Q.Id))));
				C->SetupAttachment(Parent); C->SetStaticMesh(Mesh); Prim(C, Q.bShadow);
				C->RegisterComponent();
				C->SetWorldTransform(Pose);
			}
			W->AdoptNode(C, ParentNode, TEXT("caliche-convent:") + Q.Id);
			if (Q.bLand) S.Land.Add({ C, WX, WZ, Q.At.Y });
			Tris += Mesh->GetNumTriangles(0);
			++S.Up;
		}
		UE_LOG(LogS47Convent, Display, TEXT("S47: church ownership level=%d fixedRuntime=%d ground=%d"), Bound, Fixed - Bound, S.Land.Num());
		int32 BoxBound = 0, BoxRuntime = 0, BoxGround = 0;
		if (Cube && Plain) for (const FBoxPart& B : P.Boxes)
		{
			const double BX = Root.X + B.At.X, BZ = Root.Z + B.At.Z;
			const double Y = (B.bLand ? LandY(S.Origin, BX, BZ) : Root.Y) + B.At.Y;
			const FTransform Pose(FQuat::Identity, S47Three::ToUE(BX, Y, BZ), FVector(B.Size.X, B.Size.Z, B.Size.Y));
			UStaticMeshComponent* C = nullptr;
			if (!B.bLand && W->TownLevel)
				C = W->TownLevel->Claim(BoxKey(B), &Pose, Cube, FS47TownLevel::EProp::Access);
			if (C) ++BoxBound;
			else
			{
				if (B.bLand) ++BoxGround; else ++BoxRuntime;
				C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(*(TEXT("S47ConventBox_") + B.Id))));
				C->SetupAttachment(Parent); C->SetStaticMesh(Cube); Prim(C, B.bShadow);
				C->SetMaterial(0, BoxFinish(C, Plain, S47Three::Hex(B.Colour)));
				C->RegisterComponent();
				C->SetWorldLocation(Pose.GetLocation()); C->SetWorldScale3D(Pose.GetScale3D());
			}
			W->AdoptNode(C, ParentNode, TEXT("caliche-convent:box:") + B.Id);
			if (B.bLand) S.Land.Add({ C, BX, BZ, B.At.Y });
		}
		UE_LOG(LogS47Convent, Display, TEXT("S47: church boxes level=%d fixedRuntime=%d ground=%d"), BoxBound, BoxRuntime, BoxGround);
		// Words on a board (the letter board by the street), pale paint; TextRender faces its own +X.
		for (const FWordsL& Wd : P.Words)
		{
			UTextRenderComponent* T = NewObject<UTextRenderComponent>(W);
			T->SetMobility(EComponentMobility::Movable); T->SetupAttachment(Parent);
			T->SetText(FText::FromString(Wd.Text.Replace(TEXT("|"), TEXT("\n")))); T->SetWorldSize(float(Wd.Size * 100.0));
			T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
			T->SetTextRenderColor(FColor(236, 232, 214)); T->SetCollisionEnabled(ECollisionEnabled::NoCollision); T->SetCastShadow(false);
			T->RegisterComponent();
			const double TX = Root.X + Wd.At.X, TZ = Root.Z + Wd.At.Z;
			T->SetWorldLocationAndRotation(S47Three::ToUE(TX, Wd.bLand ? LandY(S.Origin, TX, TZ) + Wd.At.Y : Root.Y + Wd.At.Y, TZ), FRotator(0, Wd.Yaw, 0));
			if (Wd.bLand) S.Land.Add({ T, TX, TZ, Wd.At.Y });
		}
		// What the walker meets: the plan's walls and furniture, and the back door's own piece.
		for (const TCHAR* Area : { TEXT("road"), TEXT("diner") })
		{
			TArray<FS47Rect>& Cs = W->CollidersMutable(Area);
			for (const FRectL& R : P.Walls) Cs.Add(WalkRect(Root, R.X0, R.X1, R.Z0, R.Z1, TEXT("convent:wall:") + R.Id));
			for (const FRectL& R : P.Blocks) Cs.Add(WalkRect(Root, R.X0, R.X1, R.Z0, R.Z1, TEXT("convent:block:") + R.Id));
			FS47Rect Door = WalkRect(Root, P.Back.X + S.BackDepthM - .11, P.Back.X + S.BackDepthM + .11, P.Back.Y - P.DoorWidth * .5 + .04, P.Back.Y + P.DoorWidth * .5 - .04, BackRect);
			Door.bEnabled = true;
			Cs.Add(Door);
			// The room zone ends before the sacristy. Give the rear arch the
			// same kind of continuous walk zone as the front entrance. Otherwise
			// OnLand tests the truck's static obstacle even after the leaf opens.
			// The actual walls, furniture and dynamic door still clip each step.
			W->ZonesMutable(Area).Add(WalkRect(Root, 13.9 - .7, P.Back.X + 1.,
				P.Back.Y - P.DoorWidth * .5, P.Back.Y + P.DoorWidth * .5, TEXT("convent:entry:back")));
		}
		// The sacristy's floor past the room's own footprint (CalicheAccess gives the room's), level with it.
		AS47Props::RemoveFloors(FloorTag);
		AS47Props::AddFloor(Root.X + 13.9, Root.X + P.Back.X + HalfWall, Root.Z - 2.45, Root.Z + 2.45, Root.Y, Root.Y, TEXT("x"), true, FloorTag);
		// The back door: the church's own door leaf, made to fit the arch.
		if (DoorLeaf && M->Inter)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(TEXT("S47ConventBackDoor"))));
			C->SetupAttachment(Parent); C->SetStaticMesh(DoorLeaf); Prim(C, true);
			C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
			C->RegisterComponent();
			const FVector Size = DoorLeaf->GetBounds().BoxExtent * 2.0;
			C->SetWorldScale3D(FVector(1, Size.Y > 1 ? P.DoorWidth * 100.0 / Size.Y : 1.0, Size.Z > 1 ? P.DoorHeight * 100.0 / Size.Z : 1.0));
			S.Leaf = C;
			const int32 Node = W->AdoptNode(C, ParentNode, TEXT("caliche-convent:backDoor"));
			FS47Interactable It;
			It.Id = BackUse; It.Object = W->ObjAt(Node); It.Range = 2.7;
			It.Label = [] { return S.bOpen ? FString(TEXT("Close door")) : FString(TEXT("Open door")); };
			It.Use = [] { UseBack(); };
			It.Examine = [] { return FString(TEXT("The sacristy's back door, old planks on iron straps. It gives on the cemetery gate.")); };
			M->Inter->Add(It);
			W->MarkUsable(Node, BackUse);
		}
		// Light: a few warm lamps of the game's own; the inside ones under the town's switch (a blackout), the outside ones only by night.
		for (const FLightL& L : P.Lights)
		{
			UPointLightComponent* C = NewObject<UPointLightComponent>(W);
			C->SetupAttachment(Parent); C->SetMobility(EComponentMobility::Movable);
			C->SetIntensityUnits(ELightUnits::Lumens); C->SetIntensity(L.Lumens); C->SetLightColor(L.Colour);
			C->SetAttenuationRadius(float(L.Reach * 100.0)); C->SetCastShadows(L.bShadows); C->SetSourceRadius(4.f);
			C->RegisterComponent();
			C->SetWorldLocation(S47Three::ToUE(Root + L.At));
			if (L.bNight) S.Night.Add({ C, L.Lumens });
			else S47CalicheAccess::AddLamp(TEXT("Church:") + L.Id, C, L.Lumens);
		}
		S.bBuilt = true;
		S.bOpen = bWantSet ? bWantOpen : false; S.K = S.bOpen ? 1 : 0;
		PoseLeaf(); ApplyWalk(M);
		const double Before = LandY(S.Origin, Root.X - 3, Root.Z), Rear = LandY(S.Origin, Root.X + P.Back.X + 1, Root.Z), North = LandY(S.Origin, Root.X + 6, Root.Z - 5.5), South = LandY(S.Origin, Root.X + 6, Root.Z + 5.5);
		UE_LOG(LogS47Convent, Display, TEXT("S47: church: San Isidro stands as the mission church: %d pieces of %d meshes (%d triangles), %d boxes, %d walls, %d blocks, %d lamps; floor %.2f, the land before the door %+.2f, behind %+.2f, north %+.2f, south %+.2f; ground pad %s"),
			S.Up, Meshes.Num(), Tris, P.Boxes.Num(), P.Walls.Num(), P.Blocks.Num(), P.Lights.Num(), Root.Y, Before - Root.Y, Rear - Root.Y, North - Root.Y, South - Root.Y, S47GroundEdits::Baked(PadId) ? TEXT("baked") : TEXT("NOT in the ground mesh"));
	}

	void Update(US47Main* M)
	{
		if (!M || !M->Web || !S.bBuilt || S.Main.Get() != M) return;
		const UWorld* World = M->Web->GetWorld();
		const double Now = World ? World->GetTimeSeconds() : 0.0;
		const double Dt = S.Last < 0 ? 0.0 : FMath::Clamp(Now - S.Last, 0.0, .1);
		S.Last = Now;
		const double Target = S.bOpen ? 1.0 : 0.0;
		if (S.K != Target && Dt > 0) { S.K = FMath::Clamp(S.K + (S.bOpen ? 1.0 : -1.0) * Dt / Swing, 0.0, 1.0); PoseLeaf(); }
		ApplyWalk(M);
		// the pieces on the land follow it (the relief may come after the town; a second is soon enough)
		S.SeatIn -= Dt;
		if (S.SeatIn <= 0)
		{
			S.SeatIn = 1.0;
			for (const FLandPiece& L : S.Land) if (USceneComponent* C = L.C.Get())
			{
				FVector At = C->GetComponentLocation();
				const double Z = (LandY(S.Origin, L.X, L.Z) + L.Up) * 100.0;
				if (FMath::Abs(At.Z - Z) > .5) { At.Z = Z; C->SetWorldLocation(At); }
			}
		}
		// (the town is built before Freeform's relief comes on: what the ground really does is said once, a little later)
		S.Age += Dt;
		if (!S.bGroundSaid && S.Age > 4)
		{
			S.bGroundSaid = true;
			const FPlan& P = Plan();
			UE_LOG(LogS47Convent, Display, TEXT("S47: church: the ground at the mission church: pad %s; under the floor's level before the door %+.2f, behind the back door %+.2f, north %+.2f, south %+.2f m"),
				S47GroundEdits::Baked(PadId) ? TEXT("baked into the ground mesh") : TEXT("NOT in the ground mesh"), LandY(S.Origin, S.Root.X - 3, S.Root.Z) - S.Root.Y, LandY(S.Origin, S.Root.X + P.Back.X + 1, S.Root.Z) - S.Root.Y,
				LandY(S.Origin, S.Root.X + 6, S.Root.Z - 5.5) - S.Root.Y, LandY(S.Origin, S.Root.X + 6, S.Root.Z + 5.5) - S.Root.Y);
		}
		const float Mask = M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1);
		if (Mask != S.LastMask)
		{
			S.LastMask = Mask;
			for (const FNightLamp& L : S.Night) if (UPointLightComponent* C = L.L.Get()) { C->SetIntensity(L.Lumens * Mask); C->SetVisibility(Mask > .01f); }
		}
	}

	bool WayOut(const FPlan& P, bool bFront, bool bBack, int32* OutPocket)
	{
		// A grid of 0.1 m over the plan and 3 m of ground round it; a cell is shut when a wall or a block comes within 0.3 m of it.
		constexpr double Cell = .1, Fat = .3;
		double X0 = 1e9, X1 = -1e9, Z0 = 1e9, Z1 = -1e9;
		for (const FRectL& R : P.Walls) { X0 = FMath::Min(X0, R.X0); X1 = FMath::Max(X1, R.X1); Z0 = FMath::Min(Z0, R.Z0); Z1 = FMath::Max(Z1, R.Z1); }
		if (X1 <= X0) return false;
		X0 -= 3; X1 += 3; Z0 -= 3; Z1 += 3;
		const int32 NX = FMath::CeilToInt((X1 - X0) / Cell), NZ = FMath::CeilToInt((Z1 - Z0) / Cell);
		TArray<uint8> Shut; Shut.SetNumZeroed(NX * NZ);
		const auto Close = [&](double AX0, double AX1, double AZ0, double AZ1)
		{
			const int32 I0 = FMath::Max(0, FMath::FloorToInt((AX0 - Fat - X0) / Cell)), I1 = FMath::Min(NX - 1, FMath::FloorToInt((AX1 + Fat - X0) / Cell));
			const int32 K0 = FMath::Max(0, FMath::FloorToInt((AZ0 - Fat - Z0) / Cell)), K1 = FMath::Min(NZ - 1, FMath::FloorToInt((AZ1 + Fat - Z0) / Cell));
			for (int32 K = K0; K <= K1; ++K) for (int32 I = I0; I <= I1; ++I) Shut[K * NX + I] = 1;
		};
		for (const FRectL& R : P.Walls) Close(R.X0, R.X1, R.Z0, R.Z1);
		for (const FRectL& R : P.Blocks) Close(R.X0, R.X1, R.Z0, R.Z1);
		if (!bFront) Close(P.Front.X - .11, P.Front.X + .11, P.Front.Y - P.DoorWidth * .5, P.Front.Y + P.DoorWidth * .5);
		if (!bBack) Close(P.Back.X - .11, P.Back.X + .11, P.Back.Y - P.DoorWidth * .5, P.Back.Y + P.DoorWidth * .5);
		TArray<uint8> Seen; Seen.SetNumZeroed(NX * NZ);
		TArray<int32> Todo;
		// the middle of the nave's aisle, a third of the way in
		const int32 Start = FMath::FloorToInt((P.Front.Y - Z0) / Cell) * NX + FMath::FloorToInt((P.Front.X + 1.2 - X0) / Cell);
		if (!Shut.IsValidIndex(Start) || Shut[Start]) return false;
		Todo.Add(Start); Seen[Start] = 1;
		bool bOut = false;
		while (Todo.Num())
		{
			const int32 At = Todo.Pop(EAllowShrinking::No), I = At % NX, K = At / NX;
			if (I == 0 || K == 0 || I == NX - 1 || K == NZ - 1) bOut = true;
			for (const int32 N : { At - 1, At + 1, At - NX, At + NX })
			{
				if (N < 0 || N >= NX * NZ || Seen[N] || Shut[N]) continue;
				if ((N == At - 1 && I == 0) || (N == At + 1 && I == NX - 1)) continue;
				Seen[N] = 1; Todo.Add(N);
			}
		}
		if (OutPocket)
		{
			// free floor inside the building's own walls (the nave and the sacristy) the flood did not come to
			*OutPocket = 0;
			for (int32 K = 0; K < NZ; ++K) for (int32 I = 0; I < NX; ++I)
			{
				const double X = X0 + (I + .5) * Cell, Z = Z0 + (K + .5) * Cell;
				const bool bInside = (X > P.Front.X && X < P.Back.X && FMath::Abs(Z - P.Front.Y) < 2.0) || (X > P.Front.X && X < P.Back.X - 3.2 && FMath::Abs(Z - P.Front.Y) < 4.2);
				if (bInside && !Shut[K * NX + I] && !Seen[K * NX + I]) ++*OutPocket;
			}
		}
		return bOut;
	}

	bool SelfTest(TArray<FString>& Lines)
	{
		bool bOk = true;
		auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s church site: %s"), bCond ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= bCond; };
		const FPlan& P = Plan();
		TSet<FString> Meshes; int32 Here = 0, Licensed = 0;
		for (const FPiece& Q : P.Pieces) Meshes.Add(Q.Mesh);
		for (const FString& N : Meshes) { FPiece Q; Q.Mesh = N; Here += S47PropCatalogue::Here(P.AssetOf(Q)) ? 1 : 0; Licensed += P.AssetOf(Q).StartsWith(TEXT("/Game/Licensed/")) ? 1 : 0; }
		Check(P.bRead && P.Room == TEXT("Church") && Licensed == Meshes.Num() && P.Pieces.Num() > 60 && P.Lights.Num() >= 3,
			FString::Printf(TEXT("church_convent.json reads%s: %d pieces of %d meshes, all under /Game/Licensed (bought, not in Git), %d walls, %d blocks, %d lamps; %d of the meshes are here"),
				P.bRead ? TEXT("") : *(TEXT(" NOT (") + P.Error + TEXT(")")), P.Pieces.Num(), Meshes.Num(), P.Walls.Num(), P.Blocks.Num(), P.Lights.Num(), Here));
		// with the pack or without it: exactly one church
		const bool bNew = Present();
		const bool bRule = S47CalicheAccess::OldChurchStands(true) == false && S47CalicheAccess::OldChurchStands(false) == true && (Here == Meshes.Num() || !bNew);
		const int32 Old = S47CalicheAccess::OldChurchParts();
		const bool bWorld = S47CalicheAccess::HasDoor(TEXT("Church"));
		Check(bRule && (!bWorld || ((Standing() ? 1 : 0) + (Old > 0 ? 1 : 0) == 1 && Standing() == bNew)),
			FString::Printf(TEXT("with the pack the mission church and without it the white board church, exactly one: the pack is %s; %s"), bNew ? TEXT("here") : TEXT("not here"),
				bWorld ? *FString::Printf(TEXT("in this world the mission church %s, %d parts of the old one"), Standing() ? TEXT("stands") : TEXT("does not stand"), Old) : TEXT("no town in this world")));
		if (!P.bRead) return bOk;
		int32 Pocket = -1;
		const bool bBoth = WayOut(P, true, true, &Pocket), bByBack = WayOut(P, false, true), bByFront = WayOut(P, true, false), bNone = WayOut(P, false, false);
		Check(bByBack && bByFront && !bNone, TEXT("two ways out: with the front door blocked one leaves by the sacristy's back door, with the back door blocked by the front; with both shut the walls hold"));
		Check(bBoth && Pocket == 0, FString::Printf(TEXT("no collider seals the nave: from the aisle past the pews, round the altar screen and through the sacristy to the open ground; %d cells of floor cut off"), Pocket));
		{
			const auto HasPiece = [&P](const TCHAR* Id, const TCHAR* Mesh) { return P.Pieces.ContainsByPredicate([Id, Mesh](const FPiece& Q) { return Q.Id == Id && Q.Mesh == Mesh; }); };
			const auto HasBox = [&P](const TCHAR* Id) { return P.Boxes.ContainsByPredicate([Id](const FBoxPart& B) { return B.Id == Id; }); };
			const FRectL* ConfBlock = P.Blocks.FindByPredicate([](const FRectL& R) { return R.Id == TEXT("confessional"); });
			const FRectL* CabBlock = P.Blocks.FindByPredicate([](const FRectL& R) { return R.Id == TEXT("vestmentCabinet"); });
			const bool bConfPieces = HasPiece(TEXT("confChair"), TEXT("SM_Chair")) && HasPiece(TEXT("confCross"), TEXT("SM_ChurchTableCross"))
				&& HasPiece(TEXT("confCurtainNE"), TEXT("SM_ChurchCurtain")) && HasPiece(TEXT("confCurtainNW"), TEXT("SM_ChurchCurtain"))
				&& HasPiece(TEXT("confCurtainSE"), TEXT("SM_ChurchCurtain")) && HasPiece(TEXT("confCurtainSW"), TEXT("SM_ChurchCurtain"));
			const bool bConfBoxes = HasBox(TEXT("confBack")) && HasBox(TEXT("confWallN")) && HasBox(TEXT("confWallS")) && HasBox(TEXT("confRoof"))
				&& HasBox(TEXT("sacCabinetBody")) && HasBox(TEXT("sacCabinetCap"));
			const bool bConfClear = ConfBlock && ConfBlock->X0 >= 0.2 - 1e-3 && ConfBlock->X1 <= 1.00 + 1e-3 && ConfBlock->Z0 >= 2.50 - 1e-3 && ConfBlock->Z1 <= 4.30 + 1e-3;
			const bool bCabClear = CabBlock && CabBlock->X0 >= 12.2 - 1e-3 && CabBlock->X1 <= 12.80 + 1e-3 && CabBlock->Z0 >= 1.60 - 1e-3 && CabBlock->Z1 <= 2.05 + 1e-3;
			Check(bConfPieces && bConfBoxes && bConfClear && bCabClear,
				TEXT("confessional booth (southwest nave, 1.0 m clear of front pew) and sacristy vestment cabinet have their pieces, boxes and colliders clear of doors and hide spots"));
		}
		// the cemetery's path starts at the back door
		bool bPath = false; double PathX = 0, PathZ = 0;
		if (const S47TownSites::FSite* C = S47TownSites::Find(TEXT("cemetery")))
		{
			double West = 1e9;
			for (const S47TownSites::FPart& Part : C->Parts) if (Part.bGround && FMath::Abs(Part.Z) < .5)
			{
				const FVector2D At = S47TownSites::ToRoad(*C, Part.X - Part.W * .5, Part.Z);
				if (At.X < West) { West = At.X; PathX = At.X; PathZ = At.Y; }
			}
			const FVector2D Door = BackDoorRoad();
			bPath = bNew ? FMath::Abs(PathX - Door.X) < .35 && FMath::Abs(PathZ - Door.Y) < P.DoorWidth * .5 : PathX < Door.X;
		}
		Check(bPath, FString::Printf(TEXT("the cemetery path starts at a door: its west end at road x %.2f, z %.1f; the sacristy's back door at x %.2f, z %.1f (%s)"), PathX, PathZ, BackDoorRoad().X, BackDoorRoad().Y,
			bNew ? TEXT("the mission church") : TEXT("the old church has no back door: the path runs round its corner")));
		return bOk;
	}
}

AS47ConventPart::AS47ConventPart()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Placement")));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

void AS47ConventPart::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();
	RefreshPart();
}

void AS47ConventPart::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshPart();
}

bool AS47ConventPart::UsesMissionChurch() const
{
	return S47Convent::Present();
}

FString AS47ConventPart::GetPlacementMaterialPath(int32 Index) const
{
	if (!Materials.IsValidIndex(Index) || Materials[Index].IsNull()) return FString();
	return Materials[Index].ToSoftObjectPath().ToString();
}

void AS47ConventPart::RefreshPart()
{
	if (IsTemplate() || !GetWorld() || !RootComponent || !RootComponent->IsRegistered()) return;
	const S47Convent::FPlan& Plan = S47Convent::Plan();
	const bool bActive = UsesMissionChurch()
		&& Tags.FilterByPredicate([](FName Tag) { return Tag.ToString().StartsWith(TEXT("S47TownPart.")); }).Num() == 1;
	const S47Convent::FPiece* Piece = bActive ? Plan.Pieces.FindByPredicate(
		[this](const S47Convent::FPiece& Q)
		{
			return !Q.bLand && ActorHasTag(FS47TownLevel::RemodelKey(TEXT("convent"), Q.Id));
		}) : nullptr;
	UStaticMesh* Mesh = Piece ? S47PropCatalogue::LoadIfHere(Plan.AssetOf(*Piece)) : nullptr;
	// The optional actor owns its finish throughout Web loans. A missing mission
	// pack or an unresolved override must never produce a bare engine cube.
	const bool bBox = bActive && !Piece && S47Convent::FixedBox(this);
	UMaterialInterface* Finish = nullptr;
	UMaterialInterface* Plain = nullptr;
	if (bBox && Materials.Num() <= 1)
	{
		if (!Materials.IsEmpty() && !Materials[0].IsNull()) Finish = Materials[0].LoadSynchronous();
		else Plain = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
		if (Plain || Finish) Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	}
	if (!Mesh)
	{
		if (IsValid(StaticMeshComponent)) StaticMeshComponent->DestroyComponent();
		StaticMeshComponent = nullptr;
		return;
	}
	if (!IsValid(StaticMeshComponent))
	{
		StaticMeshComponent = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient | RF_DuplicateTransient);
		StaticMeshComponent->SetupAttachment(RootComponent);
	}
	UStaticMeshComponent* C = StaticMeshComponent.Get();
	C->SetStaticMesh(Mesh);
	S47Convent::Prim(C, bCastShadow);
	C->EmptyOverrideMaterials();
	if (bBox)
	{
		// Actor collision starts disabled on the new slots, including before registration.
		C->SetCollisionObjectType(ECC_WorldDynamic);
		if (!GetActorEnableCollision()) C->BodyInstance.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->SetMaterial(0, Finish ? Finish : S47Convent::BoxFinish(C, Plain, BoxColor));
	}
	else for (int32 I = 0; I < FMath::Min(C->GetNumMaterials(), Materials.Num()); ++I)
	{
		if (!Materials[I].IsNull())
			if (auto* Material = Materials[I].LoadSynchronous()) C->SetMaterial(I, Material);
	}
	if (!C->IsRegistered()) C->RegisterComponent();
}
