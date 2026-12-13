#pragma once
#include "CoreMinimal.h"
#include "S47ExteriorFixtures.h"
class AS47Web;
class UPrimitiveComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class URectLightComponent;
class UMaterialBillboardComponent;

// Native visitor arrival dressing; story/vehicle ownership stays with World/Evening.
class FS47SaroArrival
{
public:
 static TSharedPtr<FS47SaroArrival> Build(AS47Web* W);
 bool SyncMonumentLook(struct FS47WebItem& Look) const;
 void Update();
 bool Audit(TArray<FString>& Lines) const;
 void RetireCanopyLight(); // Detailed entrance uses the existing FireExit feed and one emitter.
private:
 TWeakObjectPtr<AS47Web> Web;
 TArray<TWeakObjectPtr<UPrimitiveComponent>> Parts, FloorQueries;
 TWeakObjectPtr<UStaticMeshComponent> Parking,WalkPaving;
 TArray<int32> RetiredSurfaces;
 TWeakObjectPtr<UStaticMeshComponent> Entrance, EntranceDoor;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> VisitorSigns;
 TWeakObjectPtr<UStaticMeshComponent> OldConcrete;
 TWeakObjectPtr<UStaticMeshComponent> OldSignFace;
 TWeakObjectPtr<UMaterialInstanceDynamic> WindowGlass;
 TArray<TWeakObjectPtr<URectLightComponent>> ArrivalLights;
 TArray<float> ArrivalLightLumens;
 // SARO-ENTRANCE-20261203 (s47.look.SaroLight): the annex parking wall pack's light down its wall (its rotation as built, and down)
 int32 ParkingLight=INDEX_NONE;
 FQuat ParkingBuilt=FQuat::Identity,ParkingDown=FQuat::Identity;
 // SARO-PACK-20261203 (s47.look.SaroLightHaze, SaroLightHaloLens, SaroLightHaloFace): the parking pack is a rect light of this class, not
 // one of S47ExteriorLighting's packs, so it had neither their night-air glow nor their lens halo; its own (lens and normal in UE space)
 TWeakObjectPtr<UMaterialBillboardComponent> ParkingHalo;
 TWeakObjectPtr<UMaterialInstanceDynamic> ParkingHaloMid;
 FVector ParkingLensUE=FVector::ZeroVector,ParkingNormalUE=FVector::ZeroVector;
 float ParkingHazeSet=-1.f,ParkingHaloAcross=0.f,ParkingHaloUp=0.f;
 // SARO-ENTRANCE-20261203: the export's square ramp handrails (g427), hidden under the entrance's own round rails
 int32 OldRampRails=INDEX_NONE;
 // SARO-DOOR-20261203 (s47.look.SaroLightDoorPaint): the entrance leaf (g404 under annex.exitHinge), its export material and the painted one
 TWeakObjectPtr<UStaticMeshComponent> DoorLeaf;
 TWeakObjectPtr<UMaterialInterface> LeafWas;
 TWeakObjectPtr<UMaterialInstanceDynamic> LeafPaint;
 TArray<S47ExteriorFixtures::FFixture> LightFixtures;
 int32 WalkMoved=0,DriveMoved=0,RemovedTriangles=0;
 bool bLastShown=false;
};
