// 1420 AM: the web export's old station cut out of the town's shared meshes, under the rebuilt station (S47TownRemodel "radio").
// REFACTOR-C-20261119 (Tom 19 Nov: «Fjern de gamle byggene»): the old station's own patching went (its studio photograph moved to
// the old rear wall, its lobby door's use, the buzzer on the old jamb); the rebuilt station hides the photograph, has its own doors
// and hangs the buzzer (Earl's amDoor) on its own jamb. The cut and the two archival glow sprites stay: the new building needs both.
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "StaticMeshResources.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47RadioStation, Log, All);

void AS47Web::BuildRadioStation()
{
	bool bHaveShell = false;
	for (const FS47WebNode& N : Nodes) bHaveShell |= N.Name == TEXT("prop:radioStationShell");
	if (!bHaveShell) return; // Missing native assets or -S47PropsOff: keep the complete old station.
	// Props has already placed the authored station and applied the gas-station trim. This trim
	// composes both buildings' cuts: the meshes share town materials, so a radio-only cut would
	// otherwise bring part of the old gas station back. Never hide the town's entire merged mesh.
	FString Text;
	TSharedPtr<FJsonObject> Patches;
	if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("RadioArray/Station/station-patches.json"))) ||
		!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Patches) || !Patches.IsValid())
	{
		UE_LOG(LogS47RadioStation, Warning, TEXT("S47: 1420 AM station trim unavailable"));
		return;
	}
	const TSharedPtr<FJsonObject>* Meshes = nullptr;
	FString GroupPath;
	if (!Patches->TryGetStringField(TEXT("group"), GroupPath) || !Patches->TryGetObjectField(TEXT("meshes"), Meshes)) return;
	const int32 Group = Handle(GroupPath);
	if (!Nodes.IsValidIndex(Group)) return;
	struct FPatch { UStaticMeshComponent* Comp; UStaticMesh* Mesh; int32 Node; bool bHide; };
	TArray<FPatch> Ready;
	int32 Matched = 0;
	for (int32 I = 0; I < Nodes.Num(); ++I)
	{
		const FS47WebNode& N = Nodes[I];
		if (N.Parent != Group || N.Geo < 0) continue;
		const FString Name = FString::Printf(TEXT("g%d"), N.Geo);
		const TSharedPtr<FJsonObject>* Patch = nullptr;
		if (!(*Meshes)->TryGetObjectField(Name, Patch)) continue;
		++Matched;
		UStaticMeshComponent* C = Cast<UStaticMeshComponent>(N.Comp.Get());
		const UStaticMesh* Previous = C ? C->GetStaticMesh() : nullptr;
		const int32 Tris = Previous && Previous->GetRenderData() && Previous->GetRenderData()->LODResources.Num() ?
			Previous->GetRenderData()->LODResources[0].GetNumTriangles() : -1;
		const int32 Original = (*Patch)->GetIntegerField(TEXT("tris"));
		const int32 GasRemoved = (*Patch)->GetIntegerField(TEXT("gasRemoved"));
		const int32 Result = (*Patch)->GetIntegerField(TEXT("resultTris"));
		if (Tris == Result) continue; // Already applied; do not accumulate scene changes.
		const bool bHide = (*Patch)->GetBoolField(TEXT("hidden"));
		UStaticMesh* Cut = bHide ? nullptr : LoadObject<UStaticMesh>(nullptr, *(*Patch)->GetStringField(TEXT("asset")));
		if (!C || (Tris != Original && Tris != Original - GasRemoved) || (!bHide && !Cut))
		{
			UE_LOG(LogS47RadioStation, Error, TEXT("S47: 1420 AM trim %s stale or missing (triangles %d, expected %d or %d); no partial patch applied"),
				*Name, Tris, Original, Original - GasRemoved);
			return;
		}
		// Material slots are held on the existing component: the town's original materials and
		// flood/state bindings remain intact even though the imported patch has default materials.
		Ready.Add({ C, Cut, I, bHide });
	}
	if (Matched != (*Meshes)->Values.Num())
	{
		UE_LOG(LogS47RadioStation, Error, TEXT("S47: 1420 AM trim group changed; refusing a partial patch"));
		return;
	}
	for (const FPatch& P : Ready)
	{
		if (P.bHide)
		{
			SetVisible(P.Node, false);
			P.Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		else
		{
			// Preserve even materials supplied by the original mesh rather than an override.
			TArray<UMaterialInterface*> Materials;
			for (int32 Slot = 0; Slot < P.Comp->GetNumMaterials(); ++Slot) Materials.Add(P.Comp->GetMaterial(Slot));
			P.Comp->SetStaticMesh(P.Mesh);
			for (int32 Slot = 0; Slot < Materials.Num(); ++Slot) P.Comp->SetMaterial(Slot, Materials[Slot]);
		}
	}
	// These two giant archival sprites stood in for a lit window and rooftop board.
	// Real room/facade fixtures now supply their light; a sprite would float in the glass.
	if (FS47GlowPoints* G = Glow(TEXT("world.town.glow.points")))
		for (int32 I = 0; I < G->Pos.Num(); ++I)
		{
			const FVector P = G->Pos[I];
			if ((FMath::Abs(P.X - 19.6) < .02 && FMath::Abs(P.Z - 2037.2) < .02) ||
				(FMath::Abs(P.X - 19.7) < .02 && FMath::Abs(P.Z - 2036.1) < .02)) G->SetSize(I, 0.f);
		}
	UE_LOG(LogS47RadioStation, Display, TEXT("S47: 1420 AM: the web export's old station cut out of %d shared meshes for the rebuilt station"), Ready.Num());
}
