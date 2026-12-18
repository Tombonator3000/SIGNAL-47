#pragma once

#include "S47World.h"
#include "S47CountyMap.h"
#include "S47SaroSave.h"
#include "Engine/Level.h"
#include "Engine/OverlapResult.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "S47FarmWindmill.h"
#include "S47FarmDressing.h"
#include "S47Relief.h"
#include "S47FarmHouse.h"
#include "S47FarmHouseV2.h"
#include "S47FarmBuildings.h"
#include "S47SaroSeam.h"
#include "S47StationSeam.h"
#include "S47SaroSite.h"
#include "S47EastWing.h"
#include "S47FarmWorld.h"
#include "S47Freeform.h"
#include "S47FieldLife.h"
#include "S47Predecessor.h"
#include "S47FreeformWorld.h"
#include "S47MessageQueue.h"
#include "S47Gamepad.h"
#include "S47ArrivalArea.h"
#include "S47Timeline.h"
#include "S47CalicheAccess.h"
#include "S47CB.h"
#include "S47Keys.h"
#include "S47FieldRadio.h"

#include "Engine/TextureRenderTarget2D.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "S47Audio.h"
#include "S47FieldCamera.h"
#include "S47Flow.h"
#include "S47TripoFleet.h"
#include "S47FreeModels.h"
#include "S47Props.h"
#include "S47Geo.h"
#include "S47GroundCover.h"
#include "S47HUD.h"
#include "S47Happenings.h"
#include "S47GearFlicker.h"
#include "S47Substation.h"
#include "S47Inter.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Obj.h"
#include "S47OldRoad.h"
#include "S47TownSites.h"
#include "S47LandLineShack.h"
#include "S47OpenLand.h"
#include "S47RoadArea.h"
#include "S47RoadShape.h"
#include "S47RoadTerrain.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47HighwayLandscape.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "TimerManager.h"
#include "UnrealClient.h"

#include <limits>
#include "S47PlaylogFixes.h"
#include "S47DreadArray.h"

DECLARE_LOG_CATEGORY_EXTERN(LogS47World, Log, All);

namespace S47WorldLocal
{
 // County E roads are editable planes without physics bodies. Resolve their live
 // footprint only over a real Landscape hit. All input and output are Three metres.
 struct FCountyGround
 {
  TWeakObjectPtr<UWorld> Scene;
  TArray<TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Bands;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> Spurs;
  struct FSample
  {
   double Height = 0.;
   double Up = 0.;
   FS47Surface Surface{ES47SurfaceKind::Dirt, .55, 10., .8};
   bool bPavement = false;
   bool bApproach = false;
  };

  void Bind(UWorld* World)
  {
   if (!S47CountyMap::IsCountyE(World) || !World->PersistentLevel) return;
   Scene = World;
   Bands.Reset();
   Spurs.Reset();
   for (AActor* Actor : World->PersistentLevel->Actors)
   {
    if (!IsValid(Actor)) continue;
    if (IsSite(Actor) && Actor->Tags.ContainsByPredicate([](FName Tag){return Tag.ToString().EndsWith(TEXT(".Access.Gravel"));}))
    {
     if (auto* Spur=Actor->FindComponentByClass<UStaticMeshComponent>()) Spurs.Add(Spur);
     continue;
    }
    const bool bGarage=Actor->ActorHasTag(TEXT("Caliche6B.SARO_GarageApproach"));
    if (!bGarage && !Actor->Tags.ContainsByPredicate([](FName Tag){return Tag.ToString().StartsWith(TEXT("Caliche6B.Road_"));})) continue;
    TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Parts(Actor);
    for (auto* Part : Parts)
     if (Part->GetFName() == TEXT("PilotPavement") || Part->GetFName() == TEXT("CountyBandShoulder") || (bGarage && Part->GetFName()==TEXT("GarageGravel"))) Bands.Add(Part);
   }
  }

  static bool IsSite(const AActor* A)
  {
   return A && A->Tags.ContainsByPredicate([](FName Id) { return Id.ToString().StartsWith(TEXT("S47County.")); });
  }

  bool SiteBlocked(double X, double Z, double Floor, double Radius, double Head, double Yaw = 0., double Length = 0.) const
  {
   UWorld* World = Scene.Get();
   if (!World) return true;
   // Probe above a single step. Narrow stairs should not be blocked by the next riser.
   const double Lower = Length > 0. ? .28 : .3;
   const double HalfZ = .5 * (Head - Lower);
   const FCollisionShape Shape = Length > 0.
    ? FCollisionShape::MakeBox(FVector(Radius,Length,HalfZ)*100.)
    : FCollisionShape::MakeCapsule(float(Radius*100.), float(HalfZ*100.));
   TArray<FOverlapResult> Over;
   World->OverlapMultiByChannel(Over, S47Three::ToUE(X, Floor+HalfZ+Lower, Z),
    FQuat(FVector::UpVector,-Yaw), ECC_Visibility, Shape, FCollisionQueryParams(SCENE_QUERY_STAT(S47CountyBody), false));
   return Over.ContainsByPredicate([](const FOverlapResult& Hit){return Hit.bBlockingHit && IsSite(Hit.GetActor());});
  }

  bool Sample(double X, double Z, FSample& Out, TOptional<double> Feet = {}) const
  {
   UWorld* World = Scene.Get();
   if (!World || !FMath::IsFinite(X) || !FMath::IsFinite(Z)) return false;
   TArray<FHitResult> Hits;
   World->LineTraceMultiByObjectType(Hits, S47Three::ToUE(X, 500., Z), S47Three::ToUE(X, -500., Z),
    FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(S47CountyGround), true));
   const FHitResult* Land = Hits.FindByPredicate([](const FHitResult& Hit)
   {
    const AActor* Owner = Hit.GetActor();
    return Owner && !Hit.bStartPenetrating && (Owner->GetClass()->GetFName() == TEXT("Landscape")
     || Owner->GetClass()->GetFName() == TEXT("LandscapeStreamingProxy"));
   });
   if (!Land) return false;
   const FVector At = Land->ImpactPoint;
   Out = FSample{};
   Out.Height = At.Z / 100.;
   Out.Up = Land->ImpactNormal.Z;
   // Reject separated road artwork. Never bridge a missing hillside or a hole.
   const FVector Margin(1., 1., 65.);
   const FBox Search(At - Margin, At + Margin);
   int32 Priority = 0;
   for (const auto& Ref : Bands)
   {
    const auto* Band = Ref.Get();
    if (!Band || !Band->IsRegistered() || !Band->IsVisible() || !Band->GetStaticMesh() ||
        !Band->Bounds.GetBox().Intersect(Search)) continue;
    const bool bLane = Band->GetFName() == TEXT("PilotPavement");
    const int32 Rank = Band->GetFName()==TEXT("GarageGravel") ? 3 : bLane ? 2 : 1;
    if (Rank < Priority) continue;
    for (const int32 Index : Band->GetInstancesOverlappingBox(Search, true))
    {
     FTransform Transform;
     if (!Band->GetInstanceTransform(Index, Transform, true) || !Transform.IsValid() ||
         Transform.GetScale3D().GetMin() <= 0.) continue;
     const FVector Normal = Transform.GetUnitAxis(EAxis::Z);
     if (Normal.Z < .8) continue;
     const double DZ = FVector::DotProduct(Transform.GetLocation() - At, Normal) / Normal.Z;
     if (FMath::Abs(DZ) > Margin.Z) continue;
     const FVector Local = Transform.InverseTransformPosition(At + FVector(0.,0.,DZ));
     const FBox Bounds = Band->GetStaticMesh()->GetBoundingBox();
     if (Local.X < Bounds.Min.X || Local.X > Bounds.Max.X || Local.Y < Bounds.Min.Y || Local.Y > Bounds.Max.Y) continue;
     const double Y = (At.Z + DZ) / 100.;
     if (Rank == Priority && Y <= Out.Height) continue;
     Priority = Rank;
     Out.Height = FMath::Max(At.Z / 100., Y);
     Out.bPavement = bLane;
     Out.bApproach = Band->GetFName()==TEXT("GarageGravel");
     const auto* Material = Band->GetMaterial(0);
     // County E road art can be reskinned without changing grip or rolling resistance.
     // Older maps predate the surface tag and still use the original asphalt material.
     static const FName AsphaltTag(TEXT("Caliche6B.Surface.Asphalt"));
     const bool bAsphalt = Band->ComponentHasTag(AsphaltTag) ||
      (Material && Material->GetFName() == TEXT("M_Fab1116_Asphalt"));
     Out.Surface = !bLane ? FS47Surface{ES47SurfaceKind::Gravel, .85, 22., .3}
      : bAsphalt ? FS47Surface{ES47SurfaceKind::Asphalt, 1., 30., .05}
      : FS47Surface{ES47SurfaceKind::Gravel, .75, 18., .4};
    }
   }
   // The four short, editable gravel planes deliberately have no UE collision.
   // Use their live top face only where the Landscape physically supports it.
   if (!Priority)
   {
    for (const auto& Ref : Spurs)
    {
     const auto* Spur=Ref.Get();
     if (!Spur || !Spur->IsRegistered() || !Spur->IsVisible() || Spur->bHiddenInGame ||
         !Spur->GetStaticMesh() || !Spur->Bounds.GetBox().Intersect(Search)) continue;
     const FTransform& T=Spur->GetComponentTransform();
     const FVector N=T.GetUnitAxis(EAxis::Z);
     if (N.Z<.85) continue;
     const double DZ=FVector::DotProduct(T.GetLocation()-At,N)/N.Z;
     if (FMath::Abs(DZ)>10.) continue;
     const FVector Local=T.InverseTransformPosition(At+FVector(0,0,DZ));
     const FBox B=Spur->GetStaticMesh()->GetBoundingBox();
     // The ramp and the plane have a shared edge. Round-trip error at the
     // outermost vertex must not open a hairline hole down to Landscape.
     const FVector Scale=T.GetScale3D();
     if (Scale.GetMin()<=0.) continue;
     if (FMath::Abs(Local.X-FMath::Clamp(Local.X,B.Min.X,B.Max.X))*Scale.X>.1 ||
         FMath::Abs(Local.Y-FMath::Clamp(Local.Y,B.Min.Y,B.Max.Y))*Scale.Y>.1) continue;
     Out.Height=FMath::Max(Out.Height,(At.Z+DZ)*.01);
     Out.Up=N.Z;
     Out.Surface=FS47Surface{ES47SurfaceKind::Gravel,.75,18.,.4};
    }
   }
   // Only the two intentional vehicle ramps and their concrete deck are drivable.
   for (const auto& Hit : Hits)
   {
    const auto* A=Hit.GetActor();
    if (!A || Hit.bStartPenetrating || Hit.ImpactNormal.Z<.85 || Hit.ImpactPoint.Z-At.Z>140.
        || Hit.ImpactPoint.Z<=Out.Height*100.) continue;
    if (!A->ActorHasTag(TEXT("S47County.testSite.Access.West")) && !A->ActorHasTag(TEXT("S47County.testSite.Access.East"))
        && !A->ActorHasTag(TEXT("S47County.testSite.Pad.Slab"))) continue;
    Out.Height=Hit.ImpactPoint.Z*.01;
    Out.Up=Hit.ImpactNormal.Z;
    Out.Surface=FS47Surface{ES47SurfaceKind::Asphalt,.95,10.,.08};
   }
   if (Feet.IsSet() && FMath::Abs(Feet.GetValue()-Out.Height)<5.)
   {
    // Select the highest accessible tread, not the roof or the storey above.
    const double Reference = Feet.GetValue();
    for (const auto& Hit : Hits)
    {
     if (!IsSite(Hit.GetActor()) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < .8) continue;
     const double Floor = Hit.ImpactPoint.Z*.01;
     if (Floor <= Reference+.301 && Floor > Out.Height)
     {
      Out.Height = Floor;
      Out.Up = Hit.ImpactNormal.Z;
     }
    }
   }
   return true;
  }
 };

 // Native extensions leave the original road, visitor lot and Story routes intact.
 class FArrivalSaroDrive final : public FS47SaroDrive
 {
 public:
  using FS47SaroDrive::FS47SaroDrive;
  bool bVisitorLot = false;
  FCountyGround County;
  bool CountyActive() const { return County.Scene.IsValid() && ArrayFieldOpen(); }
  bool StationPaving(double X, double Z) const
  {
   return OnNativePaving(X,Z) || S47Legs::SARO_PAD.Contains(X,Z)
    || (X >= 6.6 && X <= 13. && Z >= 12.4 && Z <= 16.7);
  }
  TWeakObjectPtr<US47Main> Owner;
  TArray<int32> WingObstacleSlots;
  static FS47Box2 GarageBox() { return {31.85,38.35,-5.25,5.5}; }
  static FS47Box2 GarageParking(double Heading,double HalfW,double HalfL)
  {
   const double C=FMath::Abs(FMath::Cos(Heading)),S=FMath::Abs(FMath::Sin(Heading));
   const double X=HalfW*C+HalfL*S,Z=HalfW*S+HalfL*C;const FS47Box2 B=GarageBox();
   return {B.MinX+X,B.MaxX-X,B.MinZ+Z,B.MaxZ-Z};
  }
  static bool OnForecourt(double X,double Z)
  {
   using namespace S47SaroForecourt;
   return FS47Box2{X0,X1,Z0,Z1}.Contains(X,Z)
    || FS47Box2{AccessX0,AccessX1,AccessZ0,AccessZ1}.Contains(X,Z);
  }
  bool ForecourtEnabled() const
  {
   const US47Main* Main=Owner.Get();
   return Main&&Main->Web&&Main->Web->Site();
  }
  static bool InGarageCorridor(double X,double Z)
  {
   return FS47Box2{32.6,38.2,5.5,18.0}.Contains(X,Z) || GarageBox().Contains(X,Z);
  }
  bool OnNativePaving(double X,double Z) const
  {
   // The exterior parking area is usable in Story too. Only the garage interior
   // and its ramp depend on the real native wing and Freeform access.
   return (ForecourtEnabled()&&OnForecourt(X,Z))||(GarageEnabled()&&InGarageCorridor(X,Z));
  }
  static FS47Box2 ForecourtParking(double Heading,double HalfW,double HalfL)
  {
   using namespace S47SaroForecourt;
   const double C=FMath::Abs(FMath::Cos(Heading)),S=FMath::Abs(FMath::Sin(Heading));
   const double X=HalfW*C+HalfL*S,Z=HalfW*S+HalfL*C;
   return {X0+X,X1-X,Z0+Z,Z1-Z};
  }
  bool GarageEnabled() const
  {
   const US47Main* Main=Owner.Get();
   if(!Main||!Main->IsFreeform()||!Main->EastWing||!Main->EastWing->Built()||!Main->Web)return false;
   // Built can also mean a failed replacement; never open the retired footprint without its floor/walls.
   return FMath::IsFinite(AS47Props::FloorAt(35.4,0))&&Main->Web->CollidersMutable(TEXT("saro")).ContainsByPredicate(
    [](const FS47Rect& R){return R.bEnabled&&R.Id==TEXT("eastwing:n");});
  }
  // The antennas lie up to 420 m out with nothing between them but desert; in Freeform the truck may go there from the
  // road along the west side. Only what stands there stops it (the site's own yard keeps its ways).
  static bool InArrayField(double X,double Z){return X>=S47Legs::ARRAY_FIELD.MinX&&X<=S47Legs::ARRAY_FIELD.MaxX&&Z>=S47Legs::ARRAY_FIELD.MinZ&&Z<=S47Legs::ARRAY_FIELD.MaxZ;}
  bool ArrayFieldOpen() const{const US47Main* Main=Owner.Get();return Main&&Main->IsFreeform();}
  bool OnVisitorLot(double X,double Z) const
  {
   return bVisitorLot&&((X>=-18.2&&X<=-7.8&&Z>=10.5&&Z<=20.5)
    ||(X>=-16.5&&X<=-9.5&&Z>=20.5&&Z<=23.5));
  }
  void SyncWingObstacles()
  {
   // Walls/door leaves appear after EnsureLegs; colliders can still change during native setup (no staff cars since D37-SARO-EMPTY).
   // Reuse our slots instead of removing entries owned by arrival, farm or other systems.
   int32 Used=0;
   if(ForecourtEnabled()||GarageEnabled())for(const FS47Rect& R:Owner->Web->CollidersMutable(TEXT("saro")))
   {
    if(!R.bEnabled)continue;
    const bool NearAccess=R.MaxX>8&&R.MinX<42&&R.MaxZ>16&&R.MinZ<25;
    const bool NearForecourt=R.MaxX>18&&R.MinX<42&&R.MaxZ>4&&R.MinZ<20;
    const bool NearGarage=R.MaxX>29&&R.MinX<41&&R.MaxZ>-7&&R.MinZ<20;
    if(!R.Id.StartsWith(TEXT("eastwing:"))&&!NearAccess&&!NearForecourt&&!NearGarage)continue;
    // The player's moving truck has its walking collider parked off-world by ParkAt.
    // Static staff vehicles and the other owned vehicle remain real obstacles here.
    if(!WingObstacleSlots.IsValidIndex(Used))WingObstacleSlots.Add(Obstacles.Add(FS47Obstacle()));
    Obstacles[WingObstacleSlots[Used++]]=FS47Obstacle::Box(R.MinX,R.MaxX,R.MinZ,R.MaxZ);
   }
   for(int32 I=Used;I<WingObstacleSlots.Num();++I)Obstacles[WingObstacleSlots[I]]=FS47Obstacle::Box(1e9,1e9,1e9,1e9);
  }
  virtual bool Blocked(double X,double Z) override
  {
   SyncWingObstacles();
   if (CountyActive() && !StationPaving(X,Z))
   {
    FCountyGround::FSample Ground;
    if (!County.Sample(X,Z,Ground) || Ground.Up < .85) return true;
    const US47Main* Main = Owner.Get();
    const auto* Cab = Main && Main->World ? Main->World->CabDrive() : nullptr;
    const auto* Vehicle = Main && Main->World ? Main->World->SaroTruck() : nullptr;
    if (Cab && Vehicle ? County.SiteBlocked(X,Z,Ground.Height,Vehicle->HalfWidth(),1.96,Cab->Heading,Vehicle->HalfLength())
                       : County.SiteBlocked(X,Z,Ground.Height,.9,2.1)) return true;
    // Keep the wheelbase on the Landscape at its outer edge and at holes.
    for (const FVector2D Offset : {FVector2D(2.,0.), FVector2D(-2.,0.), FVector2D(0.,2.), FVector2D(0.,-2.)})
    {
     FCountyGround::FSample Side;
     if (!County.Sample(X+Offset.X,Z+Offset.Y,Side) || FMath::Abs(Side.Height-Ground.Height)>1.2) return true;
    }
    return false;
   }
   return OnVisitorLot(X,Z)||OnNativePaving(X,Z)||(ArrayFieldOpen()&&InArrayField(X,Z))?false:FS47SaroDrive::Blocked(X,Z);
  }
  virtual double Height(double X,double Z) const override
  {
   if(OnNativePaving(X,Z))
   {
    FCountyGround::FSample At;
    if (CountyActive() && County.Sample(X,Z,At) && At.bApproach) return At.Height;
    const double Floor=AS47Props::FloorAt(X,Z);
    return FMath::IsFinite(Floor)?Floor:-.576; // native forecourt asphalt top, joined to the authored ramp
   }
   if (CountyActive() && !StationPaving(X,Z))
   {
    FCountyGround::FSample Ground;
    if (County.Sample(X,Z,Ground)) return Ground.Height;
    // Blocked rejects the footprint before motion. Keep the last vehicle elevation if a probe still misses.
    const auto* Main = Owner.Get();
    const auto* Truck = Main && Main->World ? Main->World->SaroTruck() : nullptr;
    return Truck ? Truck->Position.Y : 0.;
   }
   return FS47SaroDrive::Height(X,Z);
  }
  virtual FS47Surface Surface(double X,double Z) const override
  {
   if (CountyActive())
   {
    FCountyGround::FSample Ground;
    if (County.Sample(X,Z,Ground) && (Ground.bApproach || !StationPaving(X,Z))) return Ground.Surface;
   }
   return OnVisitorLot(X,Z)||OnNativePaving(X,Z)?FS47SaroDrive::Surface(8.9,8):FS47SaroDrive::Surface(X,Z);
  }
 };

	inline constexpr float FOG = 0.0021f, FOG_OLDROAD = 0.00055f;
	inline const FVector ROAD_ORIGIN(8000, 0, 0);
	inline const FVector STATION_ORIGIN(0, 0, 8000);
	inline const TCHAR* const PLACES[4] = { TEXT("saro"), TEXT("motel"), TEXT("station01"), TEXT("diner") };
	inline const TCHAR* const TRUCKS[4] = { TEXT("saro"), TEXT("station01"), TEXT("diner"), TEXT("roswell") };
	inline constexpr double GROUND_R = 30;
	inline constexpr double LAND_KEEP = 0.4;
	inline constexpr double LowRockM = .45;
	inline const TCHAR* const EXAMINE_TRUCK = TEXT("The service truck: a white pickup with tired paint and a toolbox in the bed. The keys are in it, like always.");

	FS47Obstacle ClosedRanchGate(const FVector& RoadToArea);
	FVector DINER_ORIGIN();
	FString AreaOf(const FString& L);
	bool InBox(const TOptional<FS47Box2>& B, const FVector& P);
	bool Same(const FS47Rect& R, const FS47Area& A);
	FVector AboutUp(const FVector& V, double H);
	FVector EulerYXZ(const FQuat& Q);
	TSharedPtr<FJsonObject> JObj(const TSharedPtr<FJsonObject>& O, const TCHAR* K);
	TArray<FS47Obstacle> ObstaclesOf(const TSharedPtr<FJsonObject>& Leg);
}
