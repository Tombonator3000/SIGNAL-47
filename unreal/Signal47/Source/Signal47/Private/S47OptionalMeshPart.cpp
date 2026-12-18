#include "S47OptionalMeshPart.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Misc/PackageName.h"

namespace
{
	template<class T>
	T* ResolveOptionalPart(const TSoftObjectPtr<T>& Ref)
	{
		if (T* Loaded = Ref.Get()) return Loaded;
		if (Ref.IsNull() || !FPackageName::DoesPackageExist(Ref.ToSoftObjectPath().GetLongPackageName())) return nullptr;
		return Ref.LoadSynchronous();
	}
}

AS47OptionalMeshPart::AS47OptionalMeshPart()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Placement")));
	RootComponent->SetMobility(EComponentMobility::Movable);
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
}

void AS47OptionalMeshPart::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();
	RefreshPart();
}

void AS47OptionalMeshPart::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshPart();
}

#if WITH_EDITOR
bool AS47OptionalMeshPart::HasPlacementResponses(UStaticMeshComponent* Component, bool bTraceVisibility)
{
	if (!IsValid(Component)) return false;
	FCollisionResponseContainer Expected(ECR_Ignore);
	if (bTraceVisibility) Expected.SetResponse(ECC_Visibility, ECR_Block);
	return Component->GetCollisionResponseToChannels() == Expected;
}
#endif

FString AS47OptionalMeshPart::GetPlacementMeshPath() const
{
	return Mesh.ToSoftObjectPath().ToString();
}

FString AS47OptionalMeshPart::GetPlacementMaterialPath(int32 Index) const
{
	if (!Materials.IsValidIndex(Index) || Materials[Index].IsNull()) return FString();
	return Materials[Index].ToSoftObjectPath().ToString();
}

void AS47OptionalMeshPart::RefreshPart()
{
	if (IsTemplate() || !GetWorld() || !RootComponent || !RootComponent->IsRegistered()) return;
	// Runtime drivers can hold material and visibility state on a borrowed component.
	if (GetWorld()->IsGameWorld() && HasActorBegunPlay() && IsValid(StaticMeshComponent)) return;

	UStaticMesh* Model = ResolveOptionalPart(Mesh);
	if (!Model)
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
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(Model);
	C->SetCastShadow(bCastShadow);
	// These passive level parts inherit room visibility, never overlaps or navigation.
	if (ActorHasTag(TEXT("S47SaroPart.lived.LivedSaroShell"))
		|| ActorHasTag(TEXT("S47SaroPart.lived.LivedSaroExterior"))
		|| ActorHasTag(TEXT("S47SaroPart.control.LivedControlFloor"))
		|| ActorHasTag(TEXT("S47SaroPart.control.Saro1986_RX3Detail"))
		|| ActorHasTag(TEXT("S47SaroPart.control.Saro1986_ConsoleTrim")))
	{
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
	}
	C->SetCollisionObjectType(ECC_WorldDynamic);
	// The driver masks actor collision until claim. SetCollisionEnabled on the
	// component compares against that masked value, which can hide a mode change.
	const auto Mode = bBlockVisibility ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision;
	if (GetActorEnableCollision()) C->SetCollisionEnabled(Mode);
	else C->BodyInstance.SetCollisionEnabled(Mode);
	C->SetCollisionResponseToAllChannels(ECR_Ignore);
	if (bBlockVisibility) C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	C->EmptyOverrideMaterials();
	const int32 Slots = C->GetNumMaterials();
	for (int32 I = 0; I < FMath::Min(Slots, Materials.Num()); ++I)
		if (UMaterialInterface* Override = ResolveOptionalPart(Materials[I])) C->SetMaterial(I, Override);

	// As in S47Props, use ordinary geometry when a cooked material cannot render Nanite.
	bool bFallback = false;
	if (Model->HasValidNaniteData())
	{
		for (int32 I = 0; I < Slots; ++I)
		{
			const UMaterialInterface* Mat = C->GetMaterial(I);
			const UMaterial* Base = Mat ? Mat->GetMaterial() : nullptr;
			if (Base && !Base->GetUsageByFlag(MATUSAGE_Nanite)) { bFallback = true; break; }
		}
	}
	C->SetForceDisableNanite(bFallback);
	if (!C->IsRegistered()) C->RegisterComponent();
}
