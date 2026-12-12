#pragma once

#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"

// Stable component keys, independent of actor labels and of the order in the Outliner.
// Only the road instance owns land sites. The SARO instance contains a hidden copy.
namespace S47BakedLand
{
	inline UStaticMeshComponent* Find(const AS47Web* Web, const FString& Key)
	{
		ULevel* Level = Web->BakedOutpostsMainLevel();
		if (!Level) return nullptr;
		const FName Tag(*(TEXT("S47LandPart.") + Key));
		for (AActor* Actor : Level->Actors)
		{
			if (!IsValid(Actor) || !Actor->ActorHasTag(Tag) || !Actor->ActorHasTag(TEXT("S47Scope.LandRoad"))) continue;
			auto* Part = Actor->FindComponentByClass<UStaticMeshComponent>();
			if (Part && Part->GetStaticMesh()) return Part;
		}
		return nullptr;
	}
}
