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
#include "S47Evening.h"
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
#include "HAL/IConsoleManager.h"

namespace
{
	// s47.m1.TruckNear (S47Inter.cpp) also words the parked truck's prompt; found once, read as a plain int after.
	bool TruckGetInLabel()
	{
		static IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.m1.TruckNear"));
		return !Cv || Cv->GetInt() != 0;
	}
}

DEFINE_LOG_CATEGORY_STATIC(LogS47World, Log, All);

namespace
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
	// world/World.ts: FOG and FOG_OLDROAD (the old road's air is thinner at dawn)
	constexpr float FOG = 0.0021f, FOG_OLDROAD = 0.00055f;
	const FVector ROAD_ORIGIN(8000, 0, 0);
	const FVector STATION_ORIGIN(0, 0, 8000);
	FS47Obstacle ClosedRanchGate(const FVector& RoadToArea)
	{
		// roadProps.ts ranchRoad: the closed tube gate spans RANCH_GAP (+/-3.4 m)
		// between the exported radius-0.2 posts; its widest tube has radius 0.028 m.
		// Unreal's SARO drive corridor bounds only the centre, so give the existing
		// oriented-footprint collision the physical gate in both coordinate frames.
		const double X = S47RoadTerrain::HWY.Fence + RoadToArea.X;
		const double Z = S47RoadTerrain::RanchZ(S47RoadTerrain::HWY.Fence) + RoadToArea.Z;
		return FS47Obstacle::Box(X - 0.028, X + 0.028, Z - 3.4, Z + 3.4);
	}
	// Mesa Diner stands in the road area, beside the highway 2 km south of the start (roadShape.ts)
	FVector DINER_ORIGIN() { const S47RoadShape::FDinerAt& D = S47RoadShape::DINER(); return FVector(8000 + D.X, D.Y + 0.1, D.Z); }
	/** The places the truck can be left on (a lot with a park box): SARO's pad, the motel's lot,
	 *  the gravel outside STATION 01's gate, the diner's lot. */
	const TCHAR* PLACES[4] = { TEXT("saro"), TEXT("motel"), TEXT("station01"), TEXT("diner") };
	/** The places with a truck of their own (the motel's is SARO's: the same area), and the old road,
	 *  where chapter six's truck is left when the player gets out on it (Tom 22 October 2026). */
	const TCHAR* TRUCKS[4] = { TEXT("saro"), TEXT("station01"), TEXT("diner"), TEXT("roswell") };
	/** How far from the truck the ground round it is walked, where its area has no walk zones by it. */
	constexpr double GROUND_R = 30;
	/** What the open land keeps from a building, a raised slab or a fence line besides the player's
	 *  width: more than any step, so the way in is only by the zones and their gates. */
	constexpr double LAND_KEEP = 0.4;
	// HWY-WALL-20261113: a roadside rock whose top stands less than this over the ground is driven over in Freeform (US47World::ReconcileFarm).
	constexpr double LowRockM = .45;
	/** The area a place is in (the motel's lot is SARO's). */
	FString AreaOf(const FString& L) { return L == TEXT("motel") ? FString(TEXT("saro")) : L; }
	bool InBox(const TOptional<FS47Box2>& B, const FVector& P) { return B && P.X >= B->MinX && P.X <= B->MaxX && P.Z >= B->MinZ && P.Z <= B->MaxZ; }
	bool Same(const FS47Rect& R, const FS47Area& A) { return A.bValid && FMath::Abs(R.MinX - A.MinX) < 1e-3 && FMath::Abs(R.MaxX - A.MaxX) < 1e-3 && FMath::Abs(R.MinZ - A.MinZ) < 1e-3 && FMath::Abs(R.MaxZ - A.MaxZ) < 1e-3; }
	// a point turned about the up axis by h (Vector3.applyAxisAngle(UP, h))
	FVector AboutUp(const FVector& V, double H) { const double C = FMath::Cos(H), S = FMath::Sin(H); return FVector(V.X * C + V.Z * S, V.Y, -V.X * S + V.Z * C); }
	// three's Euler.setFromQuaternion in the YXZ order: (x, y, z)
	FVector EulerYXZ(const FQuat& Q)
	{
		double E[16];
		S47Three::Compose(FVector::ZeroVector, Q, FVector::OneVector, E);
		const double m11 = E[0], m13 = E[8], m21 = E[1], m22 = E[5], m23 = E[9], m31 = E[2], m33 = E[10];
		const double X = FMath::Asin(-FMath::Clamp(m23, -1.0, 1.0));
		if (FMath::Abs(m23) < 0.9999999) return FVector(X, FMath::Atan2(m13, m33), FMath::Atan2(m21, m22));
		return FVector(X, FMath::Atan2(-m31, m11), 0);
	}
	const TCHAR* EXAMINE_TRUCK = TEXT("The service truck: a white pickup with tired paint and a toolbox in the bed. The keys are in it, like always.");

	// the export's run-time data for the drive (export.js extras: drive), and its readers
	TSharedPtr<FJsonObject> JObj(const TSharedPtr<FJsonObject>& O, const TCHAR* K) { const TSharedPtr<FJsonObject>* V = nullptr; return O.IsValid() && O->TryGetObjectField(K, V) ? *V : nullptr; }
	TArray<FS47Obstacle> ObstaclesOf(const TSharedPtr<FJsonObject>& Leg)
	{
		TArray<FS47Obstacle> Out;
		for (const TSharedPtr<FJsonValue>& V : S47J::Arr(Leg, TEXT("obstacles")))
		{
			const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray();
			if (A.Num() == 3) Out.Add(FS47Obstacle::Circle(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber()));
			else if (A.Num() == 4) Out.Add(FS47Obstacle::Box(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber(), A[3]->AsNumber()));
		}
		return Out;
	}
}

// ---------- the deps, the keys, the truck to use ----------

void US47World::Init(US47Main* InM)
{
	M = InM;
	if (!M) return;
	// main.ts truckChoice: the truck any time (Tom 15 October), the night's own drive if a chapter
	// has one from here, otherwise one of the player's own; not while the shift's first hours are
	// still running. (The chapters' truckTrip, ch3, ch4 and ch5, go in front of the player's own
	// drive as they are ported.)
	if (!TruckChoice)
	{
		TruckChoice = [this](const FString& Place) -> FChoice
		{
			// (STORY-OUT-20261123: the Story evening's two authored transports, SC02's run to the Caliche fuel stop and back, went with
			// FS47Horror; the choices below grant no general pre-chapter drive.)
			if (M && M->IsFreeform())
			{
				// SARO closed: the district has tagged the truck for its flatbed and has the keys (FS47Predecessor::Close).
				if (!bDriving && !bBusy && M->Freeform && M->Freeform->Predecessor && M->Freeform->Predecessor->StationClosed())
					return { TEXT("District tag on the windshield"), [this] { Toast(TEXT("The district has the keys. A tag on the windshield says the flatbed will come for it."), 5); } };
				// The parked service vehicle itself accepts a held parcel before offering a drive.
				if (!bDriving && !bBusy && M->Freeform && M->Freeform->Field && M->Freeform->Field->ParcelStage() == 2)
					return { TEXT("Load parcel into vehicle"), [this] { if (M->Freeform && M->Freeform->Field) M->Freeform->Field->Use(TEXT("ff:cargo")); } };
				// Bogged, flat or boiling: the handle opens the truck's own help (spade, jack, water, the county tow), not a drive that
				// would only grind (TRUCK-STRAND-20261108: this menu was reachable only through the cargo rack, which nobody tried).
				if (!bDriving && !bBusy && M->Freeform && M->Freeform->Field && M->Freeform->Care && M->Freeform->Care->NeedsRescue())
					return { TEXT("Truck in trouble / dig out, change the wheel or call the tow"), [this] { if (M->Freeform && M->Freeform->Field) M->Freeform->Field->Use(TEXT("ff:cargo")); } };
				// An empty tank offers the way out instead of a drive that cannot move. This is the jeep's
				// own handle, so it also answers at STATION 01, where the Freeform cargo rack is not drawn.
				if (!bDriving && !bBusy && M->Freeform && M->Freeform->Field && !M->Freeform->Field->HasVehicleFuel())
					return { TEXT("Tank empty / roadside return and cargo rack"), [this] { if (M->Freeform && M->Freeform->Field) M->Freeform->Field->Use(TEXT("ff:cargo")); } };
				// M1-TRUCKNEAR-20261122: the prompt says plainly that you get in (s47.m1.TruckNear 0: the old wording)
				return { TruckGetInLabel() ? TEXT("Get in / SARO service work") : TEXT("Drive / SARO service work"), [this,Place] { Roam(Place); } };
			}
			const bool EarlyReferenceTrip = M && M->Story && M->Story->bEveningTimeline && M->Story->Phase() == ES47Phase::Shift && M->Evening && M->Evening->Pack.Flag(TEXT("handover_done"));
			if (M && M->Story && !M->Story->At(ES47Phase::Ch1) && !EarlyReferenceTrip)
			{
				return { TEXT("Service truck"), [this] { Toast(TEXT("The service truck. Not now: someone has to sit the console tonight."), 3.4f); } };
			}
			return { EarlyReferenceTrip ? TEXT("Drive / optional Caliche reference round") : TEXT("Drive"), [this, Place] { Roam(Place); } };
		};
	}
	// main.ts input.onKey and useCurrent: in the cab Use turns the key, uses the radio or gets out;
	// R is the radio
	// (the keys as bound, S47Keys: Use's and a click, the radio's)
	M->OnAction(TEXT("use"), [this] { return CabUse(); });
	M->OnKey(EKeys::LeftMouseButton, [this] { return CabUse(); });
	M->OnAction(TEXT("radio"), [this] { return CabRadio(); });
	M->OnAction(TEXT("ignition"), [this] { return CabIgnition(); });
	// the truck where it stands: the yard's (Chapter3.bindSaroTruck) and the station's (bindSite);
	// the chapter adds its own with the same ids when it is ported
	if (M->Inter && M->Web)
	{
		FS47Interactable T;
		T.Id = TEXT("truck");
		T.Object = M->Web->Obj(TEXT("yard.objs.truck"));
		T.Range = 3.2;
		T.Label = [this] { return TruckChoice ? TruckChoice(TEXT("saro")).Label : FString(); };
		T.Use = [this] { if (TruckChoice) TruckChoice(TEXT("saro")).Use(); };
		T.Examine = [this] { return ServiceDescription(TEXT("saro")); };
		M->Inter->Add(T);
		FS47Interactable S;
		S.Id = TEXT("s1truck");
		S.Object = M->Web->Obj(TEXT("world.site.proxies.truckSpot"));
		S.Range = 3.2;
		FS47Obj Spot = S.Object;
		S.Label = [this, Spot] { return Area == TEXT("station01") && Spot.Position().Y > -100 && TruckChoice ? TruckChoice(TEXT("station01")).Label : FString(); };
		S.Use = [this] { if (TruckChoice) TruckChoice(TEXT("station01")).Use(); };
		S.Examine = [this, Spot] { return Area == TEXT("station01") && Spot.Position().Y > -100 ? ServiceDescription(TEXT("station01")) : FString(); };
		M->Inter->Add(S);
		// the truck left on the old road (out of it anywhere, Tom 22 October 2026: the web version has no
		// way out there), got into again where it stands; chapter six's drive goes on
		FS47Interactable O;
		O.Id = TEXT("oldTruck");
		O.Object = M->Web->Obj(TEXT("world.oldTruck.group"));
		O.Range = 3.2;
		auto Left = [this] { return Area == TEXT("roswell") && TruckAt == TEXT("roswell") && !bDriving && !bBusy; };
		O.Label = [Left] { return Left() ? FString(TEXT("Drive")) : FString(); };
		O.Use = [this, Left] { if (Left()) DriveOnOldRoad(); };
		O.Examine = [Left] { return Left() ? FString(EXAMINE_TRUCK) : FString(); };
		if (O.Object) M->Inter->Add(O);
	}
	// the view from the cab while the truck is driven
	if (M->Player) M->Player->CameraOverride = [this](double Dt, const FVector2D& Move, const FVector2D& LookIn, FS47View& Out) { return Frame(Dt, Move, LookIn, Out); };
	// the open land of the area the player is in (Tom 22 October 2026: walk round freely there)
	if (M->Player)
	{
		TWeakObjectPtr<US47World> Self = this;
		M->Player->OpenLand = [Self](double X, double Z) { return Self.IsValid() && Self->OnLand(X, Z); };
		// (its ground as it is drawn there; in the zones the area's floor as before: Grounds.floorAt,
		// Town.floorAt, or read off the world at STATION 01)
		M->Player->LandFloor = [Self](double X, double Z) { return Self.IsValid() ? Self->LandY(X, Z) : std::numeric_limits<double>::quiet_NaN(); };
		// SLOPE-STOP-20261123 (s47.drive.SlopeFeel 2): how far the walk goes this way before OnLand's hill stops it (the road's land,
		// Freeform's relief), for the walk's slowing and its slip at the foot. One already standing in a hill walks out, as OnLand lets it.
		M->Player->BankAhead = [Self](double X, double Z, double Dx, double Dz)
		{
			if (!Self.IsValid() || !Self->M || !Self->M->Player || Self->Area != TEXT("diner") || !S47Relief::Active() || !S47Drive::SlopeFeelOnFoot()) return 1e9;
			const double R = Self->M->Player->Radius, Rx = X - ROAD_ORIGIN.X;
			return S47Drive::FirstAlong([R, Rx, Z, Dx, Dz](double At) { return S47Relief::HillStops(Rx + Dx * At, Z + Dz * At, R); }, 3.0, 0.25);
		};
	}
	// a jump on foot (Tom 22 October 2026): not in the truck, not with a panel open or the story holding
	// the player, not with the field camera raised (Space is its shutter then)
	if (M->Player) M->Player->CanJump = [this]
	{
		return M && !bDriving && !bBusy && !M->ModalOpen() && !(M->Story && M->Story->IsCinematic()) && !(M->FieldCamera && M->FieldCamera->bRaised);
	};

	// Tests: -S47Drive=<from>:<to> starts a story trip as soon as the game is in play;
	// -S47Throttle=<0..1> holds the throttle with the autopilot steering (World.testInput, autoInput);
	// -S47Auto=<m/s> drives by itself the whole way (World.autopilot, the developer menu's).
	FString DriveArg;
	if (FParse::Value(FCommandLine::Get(), TEXT("S47Drive="), DriveArg) && M->Web)
	{
		float Throttle = -1.f, AutoSpeed = -1.f;
		FParse::Value(FCommandLine::Get(), TEXT("S47Throttle="), Throttle);
		FParse::Value(FCommandLine::Get(), TEXT("S47Auto="), AutoSpeed);
		FString From, To;
		if (!DriveArg.Split(TEXT(":"), &From, &To)) { From = TruckAt; To = DriveArg; }
		TWeakObjectPtr<US47World> Self = this;
		FTimerHandle H;
		M->Web->GetWorldTimerManager().SetTimer(H, [Self, From, To, Throttle, AutoSpeed]
		{
			if (!Self.IsValid()) return;
			US47World* W = Self.Get();
			W->EnsureLegs();
			// (from 'road': the drive out started on the road, World.driveOut(true))
			const bool bOnRoad = From == TEXT("road");
			if (!bOnRoad && From != W->TruckAt) W->PlaceTruck(From);
			if (Throttle >= 0) W->TestInput = [W, Throttle] { FS47DriveIn A = W->AutoInput(0); A.Throttle = Throttle; return A; };
			if (AutoSpeed > 0) W->Autopilot = AutoSpeed;
			UE_LOG(LogS47World, Display, TEXT("S47: test drive %s -> %s"), *From, *To);
			if (To == TEXT("station01")) W->DriveOut(bOnRoad);
			else if (To == TEXT("saro")) W->DriveBack();
			else if (To == TEXT("motel")) W->DriveToMotel(nullptr);
			else if (To == TEXT("diner")) W->DriveToDiner(nullptr);
			else if (To == TEXT("roswell")) W->DriveOldRoad([] {});
			else W->Roam(From);
		}, 1.0f, false);
	}
	// -S47GetOut[=<s>]: that many seconds into a trip (12 by default) the truck is braked to a stop
	// where it is and the player gets out (with -S47OffRoad=<s>, first that long hard right at half
	// throttle, off the way); the log says where they are put and what they can walk, then they walk
	// away, come back to the truck and get in again (Tom 22 October 2026)
	float GetOutAt = 0;
	if ((FParse::Value(FCommandLine::Get(), TEXT("S47GetOut="), GetOutAt) || FParse::Param(FCommandLine::Get(), TEXT("S47GetOut"))) && M->Web) TestGetOut(GetOutAt > 0 ? GetOutAt : 12);
	// -S47Walk=<s>[,<bearing in degrees>]: from 3 s on the player runs that long straight ahead (or on
	// that bearing, three's yaw), wherever they stand (-S47Face=at:..., or -S47WalkFrom=<area>:<x>;<z>),
	// and the log says how far they got, the floor and whether the area's ground meshes were under
	// every step (the open land's edges)
	FString WalkFrom;
	const bool bWalkFrom = FParse::Value(FCommandLine::Get(), TEXT("S47WalkFrom="), WalkFrom, false);
	FString WalkArg;
	if (FParse::Value(FCommandLine::Get(), TEXT("S47Walk="), WalkArg, false) && M->Web && M->Player)
	{
		FString A, B;
		if (!WalkArg.Split(TEXT(","), &A, &B)) A = WalkArg;
		const double Secs = FMath::Max(1.0, FCString::Atod(*A));
		const TOptional<double> Bearing = B.IsEmpty() ? TOptional<double>() : TOptional<double>(FMath::DegreesToRadians(FCString::Atod(*B)));
		struct FWalkTest { double T = 0, Far = 0, Off = 0; int32 Void = 0, Stuck = 0; FVector Start = FVector::ZeroVector, Last = FVector::ZeroVector; bool bOn = false; };
		TSharedRef<FWalkTest> Wk = MakeShared<FWalkTest>();
		TWeakObjectPtr<US47World> Self = this;
		FTimerHandle H;
		const FString WalkFromArg = bWalkFrom ? WalkFrom : FString();
		M->Web->GetWorldTimerManager().SetTimer(H, [Self, Wk, Secs, Bearing, WalkFromArg]
		{
			if (!Self.IsValid() || !Self->M || !Self->M->Player || Wk->T > Secs + 1) return;
			AS47Walker* P = Self->M->Player;
			if (!Wk->bOn)
			{
				FString FromArea, FromAt, Xs, Zs;
				if (!WalkFromArg.IsEmpty() && WalkFromArg.Split(TEXT(":"), &FromArea, &FromAt) && FromAt.Split(TEXT(";"), &Xs, &Zs))
				{
					Self->Enter(FromArea);
					P->Place(FCString::Atod(*Xs), FCString::Atod(*Zs), P->Yaw);
				}
				Wk->bOn = true; Wk->Start = Wk->Last = P->Pos;
				if (Bearing) P->Yaw = *Bearing;
				P->Pitch = -0.06; P->TestMove = FVector2D(0, -1); P->bTestRun = true;
				UE_LOG(LogS47World, Display, TEXT("S47: walk test from %.1f %.1f in %s, yaw %.2f, floor %.3f, %s"), P->Pos.X, P->Pos.Z, *Self->Area, P->Yaw, P->FloorY, P->Walkable(P->Pos.X, P->Pos.Z) ? TEXT("walkable") : TEXT("NOT WALKABLE"));
				return;
			}
			Wk->T += 0.25;
			FHitResult Hit;
			const FCollisionQueryParams Q(SCENE_QUERY_STAT(S47WalkTest), true);
			UWorld* Wd = Self->M->Web->GetWorld();
			if (!(Wd && Wd->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(P->Pos.X, P->FloorY + 2, P->Pos.Z)), S47Three::ToUE(FVector(P->Pos.X, P->FloorY - 6, P->Pos.Z)), ECC_Visibility, Q)))
				++Wk->Void;
			else Wk->Off = FMath::Max(Wk->Off, FMath::Abs(Hit.ImpactPoint.Z / 100.0 - P->FloorY));
			const double D = FVector2D::Distance(FVector2D(P->Pos.X, P->Pos.Z), FVector2D(Wk->Start.X, Wk->Start.Z));
			Wk->Far = FMath::Max(Wk->Far, D);
			Wk->Stuck = FVector2D::Distance(FVector2D(P->Pos.X, P->Pos.Z), FVector2D(Wk->Last.X, Wk->Last.Z)) < 0.05 ? Wk->Stuck + 1 : 0;
			Wk->Last = P->Pos;
			if (FMath::FloorToInt(Wk->T / 5) != FMath::FloorToInt((Wk->T - 0.25) / 5) || Wk->T >= Secs)
			{
				UE_LOG(LogS47World, Display, TEXT("S47: walk test at %.1f s: %.1f %.1f, %.1f m from the start%s, floor %.3f"), Wk->T, P->Pos.X, P->Pos.Z, D, Wk->Stuck >= 4 ? TEXT(" (held)") : TEXT(""), P->FloorY);
			}
			if (Wk->T >= Secs)
			{
				P->TestMove.Reset(); P->bTestRun = false;
				UE_LOG(LogS47World, Display, TEXT("S47: walk test done: %.1f m at most from the start, ended at %.1f %.1f%s; ground meshes under every step: %s (worst floor off the meshes %.2f m)"),
					Wk->Far, P->Pos.X, P->Pos.Z, Wk->Stuck >= 4 ? TEXT(", held there") : TEXT(""), Wk->Void ? TEXT("NO") : TEXT("yes"), Wk->Off);
			}
		}, 0.25f, true, 3.0f);
	}
	// -S47Hop[=<n>]: the walker jumps n times (3 by default) from 3 s on, 1.6 s apart, the second while
	// walking and the last by the Jump key; then once more with the field camera raised (refused)
	int32 Hops = 0;
	if ((FParse::Value(FCommandLine::Get(), TEXT("S47Hop="), Hops) || FParse::Param(FCommandLine::Get(), TEXT("S47Hop"))) && M->Web && M->Player)
	{
		Hops = Hops > 0 ? Hops : 3;
		TWeakObjectPtr<US47World> Self = this;
		for (int32 i = 0; i <= Hops; ++i)
		{
			FTimerHandle H;
			M->Web->GetWorldTimerManager().SetTimer(H, [Self, i, Hops]
			{
				if (!Self.IsValid() || !Self->M || !Self->M->Player) return;
				AS47Walker* P = Self->M->Player;
				P->TestMove.Reset();
				if (i == Hops)
				{
					// with the camera raised Space is the shutter: no jump
					US47FieldCamera* F = Self->M->FieldCamera;
					if (F) F->Raise(true);
					P->Jump();
					UE_LOG(LogS47World, Display, TEXT("S47: hop with the camera %s: %s"), F && F->bRaised ? TEXT("raised") : TEXT("missing"), P->InAir() ? TEXT("jumped (wrong)") : TEXT("refused"));
					if (F) F->Raise(false);
					return;
				}
				if (i == 1) P->TestMove = FVector2D(0, -1);
				if (i == Hops - 1 && i > 0) { S47Keys::TestPresses(TEXT("SpaceBar"), 0.01f); UE_LOG(LogS47World, Display, TEXT("S47: hop %d by the Jump key (%s)"), i + 1, *S47Keys::Label(TEXT("jump"))); }
				else { P->Jump(); UE_LOG(LogS47World, Display, TEXT("S47: hop %d%s: %s"), i + 1, i == 1 ? TEXT(", walking") : TEXT(""), P->InAir() ? TEXT("up") : TEXT("refused")); }
			}, 3.0f + 1.6f * i, false);
		}
	}
	// -S47FreeModels[=name,...]: the free models in a row in front of the player (Unreal only)
	S47FreeModels::Test(M);
	AS47Props::TestPlace(M); // -S47PropsAt=<area>:x;z;yaw;pitch (Unreal only)
}

void US47World::TestGetOut(double At)
{
	float OffRoad = 0;
	FParse::Value(FCommandLine::Get(), TEXT("S47OffRoad="), OffRoad);
	TWeakObjectPtr<US47World> Self = this;
	struct FTest
	{
		int32 Stage = 0; double T = 0, Since = 0, Last = 1e9; bool bOff = false; FString Id; FVector Truck = FVector::ZeroVector;
		double Wander = 3, Bearing = TNumericLimits<double>::Max(), Far = 0, Off = 0; int32 Void = 0; FString Shot; TArray<FVector2D> Crumbs;
	};
	TSharedRef<FTest> S = MakeShared<FTest>();
	// -S47Wander=<s>[,<bearing in degrees>]: the walk away from the truck that long, running, on that
	// bearing (three's yaw; away from the truck by default); the picture at the far end beside -S47Shot's
	{
		FString Wander;
		if (FParse::Value(FCommandLine::Get(), TEXT("S47Wander="), Wander, false))
		{
			FString A, B;
			if (!Wander.Split(TEXT(","), &A, &B)) A = Wander;
			S->Wander = FMath::Max(1.0, FCString::Atod(*A));
			if (!B.IsEmpty()) S->Bearing = FMath::DegreesToRadians(FCString::Atod(*B));
			FString Shot;
			if (FParse::Value(FCommandLine::Get(), TEXT("S47Shot="), Shot)) S->Shot = FPaths::GetBaseFilename(Shot, false) + TEXT("-far.png");
		}
	}
	FTimerHandle H;
	M->Web->GetWorldTimerManager().SetTimer(H, [Self, S, At, OffRoad]
	{
		if (!Self.IsValid() || !Self->M || !Self->M->Player) return;
		US47World* W = Self.Get();
		AS47Walker* P = W->M->Player;
		S->T += 0.25;
		auto Dist = [&] { return FMath::Sqrt(FMath::Square(P->Pos.X - S->Truck.X) + FMath::Square(P->Pos.Z - S->Truck.Z)); };
		auto Face = [&](bool bAway)
		{
			const double Dx = S->Truck.X - P->Pos.X, Dz = S->Truck.Z - P->Pos.Z;
			P->Yaw = FMath::Atan2(-Dx, -Dz) + (bAway ? UE_DOUBLE_PI : 0);
			P->Pitch = bAway ? -0.06 : FMath::Atan2(S->Truck.Y + 0.9 - (P->FloorY + P->Eye), FMath::Max(0.5, FMath::Sqrt(Dx * Dx + Dz * Dz)));
		};
		switch (S->Stage)
		{
		case 0: // driving: off the way first, then braked to a stop
		{
			const TOptional<double> Secs = W->TripSecs();
			if (!W->bDriving || !Secs) return;
			if (OffRoad > 0 && *Secs >= At - OffRoad && *Secs < At && !S->bOff)
			{
				S->bOff = true; W->Autopilot.Reset();
				W->TestInput = [] { FS47DriveIn A; A.Steer = 1; A.Throttle = 0.5; return A; };
				UE_LOG(LogS47World, Display, TEXT("S47: test get out: off the way for %.1f s"), OffRoad);
			}
			if (*Secs < At) return;
			W->Autopilot.Reset();
			W->TestInput = [W] { FS47DriveIn A; const double V = W->DrivingSpeed(); A.Throttle = V > 0.15 ? -1 : V < -0.15 ? 1 : 0; return A; };
			UE_LOG(LogS47World, Display, TEXT("S47: test get out: braking at %.1f m/s, leg %s"), W->DrivingSpeed(), *W->Leg);
			S->Stage = 1; S->Since = S->T;
			return;
		}
		case 1: // stopped: out
		{
			if (!W->CanGetOut())
			{
				if (S->T - S->Since > 6 && FMath::Abs(W->DrivingSpeed()) < 0.6)
				{
					UE_LOG(LogS47World, Warning, TEXT("S47: test get out: FAILED, refused (busy %d, wants the key %d, chapter six's %d, trip %d)"), W->bBusy, W->Trouble.WantsKey(), W->OldControl.IsSet(), W->Trip.IsSet());
					S->Stage = 9;
				}
				return;
			}
			const FS47Truck* T = W->CabTruck();
			if (T) S->Truck = T->Position;
			const double H = T ? T->Rotation.Y : 0;
			const FString From = W->Leg;
			W->TestInput = nullptr;
			W->GetOutHere();
			UE_LOG(LogS47World, Display, TEXT("S47: test get out: out of the truck in leg %s, truck at %.2f %.2f %.2f heading %.2f"), *From, S->Truck.X, S->Truck.Y, S->Truck.Z, H);
			S->Stage = 2; S->Since = S->T;
			return;
		}
		case 2: // put down: where, on what, and what is walked round them
		{
			if (S->T - S->Since < 1.0 || W->bBusy || (W->M->Story && W->M->Story->IsCinematic())) return;
			auto Round = [&](double R) { int32 N = 0; for (int32 k = 0; k < 16; ++k) { const double A = k * UE_DOUBLE_PI / 8; N += P->Walkable(S->Truck.X + FMath::Sin(A) * R, S->Truck.Z + FMath::Cos(A) * R) ? 1 : 0; } return N; };
			const double Floor = P->Floor ? P->Floor(P->Pos.X, P->Pos.Z) : P->FloorY;
			UE_LOG(LogS47World, Display, TEXT("S47: test get out: put at %s in %s: player %.2f %.2f, %.2f m from the truck's middle, floor %.3f (ground there %.3f, truck %.3f), walkable %s, ground round the truck %s; walkable round it of 16: %d at 3 m, %d at 10 m, %d at 28 m, %d at 33 m"),
				*W->TruckAt, *W->Area, P->Pos.X, P->Pos.Z, Dist(), P->FloorY, Floor, S->Truck.Y, P->Walkable(P->Pos.X, P->Pos.Z) ? TEXT("yes") : TEXT("NO"), P->Ground && P->GroundArea == W->Area ? TEXT("yes") : TEXT("no"), Round(3), Round(10), Round(28), Round(33));
			Face(true);
			if (S->Bearing < TNumericLimits<double>::Max()) P->Yaw = S->Bearing;
			P->TestMove = FVector2D(0, -1);
			P->bTestRun = S->Wander > 3;
			S->Stage = 3; S->Since = S->T;
			return;
		}
		case 3: // away from it (-S47Wander: that long, running, on a bearing), the way taken kept to come back by
		{
			if (P->TestMove) S->Crumbs.Add(FVector2D(P->Pos.X, P->Pos.Z));
			// the floor under the feet, and whether the area's ground meshes are under them (never the void)
			{
				FHitResult Hit;
				const FCollisionQueryParams Q(SCENE_QUERY_STAT(S47Wander), true);
				const bool bGround = W->M->Web && W->M->Web->GetWorld() && W->M->Web->GetWorld()->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(P->Pos.X, P->FloorY + 2, P->Pos.Z)), S47Three::ToUE(FVector(P->Pos.X, P->FloorY - 6, P->Pos.Z)), ECC_Visibility, Q);
				if (!bGround) ++S->Void;
				else S->Off = FMath::Max(S->Off, FMath::Abs(Hit.ImpactPoint.Z / 100.0 - P->FloorY));
				S->Far = FMath::Max(S->Far, Dist());
			}
			if (FMath::FloorToInt(S->T / 5) != FMath::FloorToInt((S->T - 0.25) / 5))
			{
				UE_LOG(LogS47World, Display, TEXT("S47: test get out: wandering, at %.1f %.1f, %.1f m from the truck, floor %.2f, %s"), P->Pos.X, P->Pos.Z, Dist(), P->FloorY, P->Walkable(P->Pos.X, P->Pos.Z) ? TEXT("walkable") : TEXT("NOT WALKABLE"));
			}
			if (S->T - S->Since < S->Wander) return;
			P->TestMove.Reset(); P->bTestRun = false;
			UE_LOG(LogS47World, Display, TEXT("S47: test get out: walked away to %.2f m from the truck (farthest %.1f m), at %.1f %.1f, floor %.3f; ground meshes under every step: %s (worst floor off the meshes %.2f m)"),
				Dist(), S->Far, P->Pos.X, P->Pos.Z, P->FloorY, S->Void ? TEXT("NO") : TEXT("yes"), S->Off);
			if (!S->Shot.IsEmpty()) FScreenshotRequest::RequestScreenshot(S->Shot, true, false);
			S->Stage = 30; S->Since = S->T;
			return;
		}
		case 30: // back the way they came, to the truck
		{
			if (S->T - S->Since < 1.0) return; // (the far picture first)
			while (S->Crumbs.Num() && FVector2D::Distance(S->Crumbs.Last(), FVector2D(P->Pos.X, P->Pos.Z)) < 0.8) S->Crumbs.Pop();
			if (S->Crumbs.Num() && Dist() > 3.5 && S->T - S->Since < S->Wander * 2 + 10)
			{
				const FVector2D C = S->Crumbs.Last();
				P->Yaw = FMath::Atan2(-(C.X - P->Pos.X), -(C.Y - P->Pos.Z)); P->Pitch = -0.06;
				P->TestMove = FVector2D(0, -1); P->bTestRun = S->Wander > 3;
				return;
			}
			P->TestMove.Reset(); P->bTestRun = false;
			Face(false);
			P->TestMove = FVector2D(0, -1);
			S->Stage = 4; S->Since = S->T;
			return;
		}
		case 4: // back to it, until the truck itself stops them (or they are by it)
		{
			const double D = Dist(), Was = S->Last;
			S->Last = D;
			Face(false);
			if (S->T - S->Since < 6.0 && D > 2.0 && (S->T - S->Since < 0.6 || Was - D > 0.04)) return;
			P->TestMove.Reset();
			S->Stage = 5; S->Since = S->T;
			return;
		}
		case 5: // in reach: get in again
		{
			if (S->T - S->Since < 0.5) return;
			S->Id = P->FocusedId();
			const FString Label = S->Id.IsEmpty() || !W->M->Inter ? FString() : W->M->Inter->LabelOf(S->Id);
			UE_LOG(LogS47World, Display, TEXT("S47: test get out: back by the truck, %.2f m from its middle, floor %.3f; looking at '%s' (%s)"), Dist(), P->FloorY, *S->Id, *Label);
			if (S->Id.IsEmpty() || !W->M->Inter) { UE_LOG(LogS47World, Warning, TEXT("S47: test get out: FAILED, the truck is not in reach")); S->Stage = 9; return; }
			W->M->Inter->UseId(S->Id);
			S->Stage = 6; S->Since = S->T;
			return;
		}
		case 6:
			if (W->bDriving) { UE_LOG(LogS47World, Display, TEXT("S47: test get out: back in, driving, leg %s"), *W->Leg); S->Stage = 9; return; }
			if (S->T - S->Since > 4) { UE_LOG(LogS47World, Warning, TEXT("S47: test get out: FAILED, not back in the truck")); S->Stage = 9; }
			return;
		default: return;
		}
	}, 0.25f, true);
}

void US47World::BeginDestroy()
{
	Engine.Reset();
	Legs.Reset();
	SaroTruckP.Reset(); TruckP.Reset(); ParkedP.Reset(); OldTruckP.Reset();
	Super::BeginDestroy();
}

void US47World::Hold(bool bOn) { if (M && M->Story) M->Story->SetCinematic(bOn); }
FString US47World::ServiceDescription(const FString& Place)const
{
 const FS47Truck* Truck=TruckOf(Place);
 return Truck&&Truck->TripoJeep()?FString(TEXT("The observatory's old white four-by-four. Open sides, worn seats, and the service keys where they always are.")):FString(EXAMINE_TRUCK);
}
void US47World::Fade(bool bOn) { if (M && M->UI) M->UI->Fade(bOn, TEXT("")); }
void US47World::Toast(const FString& Text, float Secs) { if (M && M->UI) M->UI->Toast(Text, Secs); }
bool US47World::FirstTime(const FString& Id)
{
	// core/hints.ts: said once (on a device there; once a run here, nothing is kept yet)
	if (Hints.Contains(Id)) return false;
	Hints.Add(Id);
	return true;
}

// ---------- the legs: each area's ground, its copy of the truck and its controller ----------

void US47World::EnsureLegs()
{
	if (bLegsMade || !M || !M->Web) return;
	bLegsMade = true;
	AS47Web* W = M->Web;
	const TSharedPtr<FJsonObject> D = W->DriveData();
	const TSharedPtr<FJsonObject> DLegs = JObj(D, TEXT("legs")), DTrucks = JObj(D, TEXT("trucks"));
	if (!D.IsValid()) UE_LOG(LogS47World, Warning, TEXT("S47: the web manifest has no drive data (export.js extras: drive): posts, poles and rocks do not stop the truck, and the cabs are unlit; re-run Tools/webexport/import.sh"));
	auto CabSet = [&](const TCHAR* Key) { return int32(S47J::Num(JObj(DTrucks, Key), TEXT("cab"), -1)); };
	// the copies of the truck, each lit by its area's floods
	SaroTruckP = MakeUnique<FS47Truck>(); SaroTruckP->Bind(M, TEXT("world.saroTruck"), CabSet(TEXT("saroTruck")), this);
	TruckP = MakeUnique<FS47Truck>(); TruckP->Bind(M, TEXT("world.legs.road.drive.truck"), CabSet(TEXT("truck")), this);
	ParkedP = MakeUnique<FS47Truck>(); ParkedP->Bind(M, TEXT("world.legs.station01.drive.truck"), CabSet(TEXT("parked")), this);
	OldTruckP = MakeUnique<FS47Truck>(); OldTruckP->Bind(M, TEXT("world.oldTruck"), CabSet(TEXT("oldTruck")), this);
	FS47TripoFleet::InstallWorld(W);
	for (FS47Truck* T : { SaroTruckP.Get(), TruckP.Get(), ParkedP.Get(), OldTruckP.Get() }) if (T->DashTarget()) Keep.Add(T->DashTarget());
	// initSaro: SARO's on its pad by the service yard (YARD.truck); ensureStation: the one the
	// player came in, parked outside the gate (Station01 anchors.truck)
	SaroTruckP->SetPose(FVector(8.9, 0, 8.0), FVector(0, UE_DOUBLE_PI, 0));
	ParkedP->SetPose(FVector(S47Geo::STATION_TRUCK.X + STATION_ORIGIN.X, 0, S47Geo::STATION_TRUCK.Z + STATION_ORIGIN.Z), FVector(0, S47Geo::STATION_TRUCK.Heading, 0));
	auto Boxes = [](const TArray<FS47Rect>& Rs, int32 Skip)
	{
		TArray<FS47Box2> Out;
		for (int32 i = 0; i < Rs.Num(); ++i) if (i != Skip) Out.Add({ Rs[i].MinX, Rs[i].MaxX, Rs[i].MinZ, Rs[i].MaxZ });
		return Out;
	};
	// the trucks' own colliders in the walk lists, and their handles (World.parkAt moves them)
	{
		const FS47Area YardCol = W->Rect(TEXT("yard.truckCol")), SiteCol = W->Rect(TEXT("world.site.truckCollider"));
		const TArray<FS47Rect>& Saro = W->CollidersMutable(TEXT("saro"));
		for (int32 i = 0; i < Saro.Num() && SaroCol < 0; ++i) if (Same(Saro[i], YardCol)) SaroCol = i;
		const TArray<FS47Rect>& St = W->CollidersMutable(TEXT("station01"));
		for (int32 i = 0; i < St.Num() && StationCol < 0; ++i) if (Same(St[i], SiteCol)) StationCol = i;
		// (the diner's collider round its parked truck: moved out of the way while the truck is not on the lot)
		const FVector O = DINER_ORIGIN();
		const TArray<FS47Rect>& Di = W->CollidersMutable(TEXT("diner"));
		for (int32 i = 0; i < Di.Num() && DinerCol < 0; ++i) if (Di[i].MinX > 1e8 || (FMath::Abs(Di[i].MinX - (O.X + 7.85)) < 0.01 && FMath::Abs(Di[i].MinZ - (O.Z + 3.2)) < 0.01)) DinerCol = i;
		SaroProxy = W->Obj(TEXT("yard.objs.truck"));
		StationProxy = W->Obj(TEXT("world.site.proxies.truckSpot"));
		DinerProxy = W->Obj(TEXT("world.dinerTruckProxy")); // (an export from before 22 October has none)
		// (the old road's truck, where the player has got out of it on the old road: out of the way until then)
		FS47Rect Old; Old.Id = TEXT("oldTruck"); Old.MinX = Old.MaxX = Old.MinZ = Old.MaxZ = 1e9;
		OldCol = W->CollidersMutable(TEXT("roswell")).Add(Old);
	}
	auto Head = [&](IS47DriveArea& A, const TCHAR* Id, const TCHAR* FallbackSet, const TArray<int32>& FallbackSlots)
	{
		const TSharedPtr<FJsonObject> H = JObj(JObj(DLegs, Id), TEXT("head"));
		IS47DriveArea::FHeadlights L;
		if (H.IsValid())
		{
			L.Set = int32(S47J::Num(H, TEXT("set"), -1));
			for (double V : S47J::Nums(H, TEXT("slots"))) L.Slots.Add(int32(V));
		}
		else if (FallbackSet) { L.Set = W->FloodSet(FallbackSet); L.Slots = FallbackSlots; }
		if (L.Set >= 0 && L.Slots.Num()) A.Headlights = L;
	};
	auto Fill = [&](IS47DriveArea& A, const TCHAR* Id, TFunction<void()> Fallback)
	{
		const TSharedPtr<FJsonObject> L = JObj(DLegs, Id);
		if (L.IsValid()) A.Obstacles = ObstaclesOf(L);
		else if (Fallback) Fallback();
	};
	auto Thud = [this](double Speed)
	{
		// d.thud: audio.play('thudSoft', { gain, rate: 0.8 })
		if (!M || !M->Audio) return;
		FS47Sound S; S.Gain = float(FMath::Min(1.0, Speed / 8)); S.Rate = 0.8f;
		M->Audio->Sfx(TEXT("thudSoft"), S); // the buffer's name, as the web's 'thudSoft' (critic round 5: the file's name played nothing)
	};
	// SARO's own ground (ensureSaroLeg): its colliders without the truck's own, and the posts of
	// the road's stretch (the export's list has both)
	{
		TUniquePtr<FArrivalSaroDrive> A = MakeUnique<FArrivalSaroDrive>(Boxes(W->CollidersMutable(TEXT("saro")), SaroCol), TArray<FS47Obstacle>(), W);
		A->Owner=M;
		A->County.Bind(W->GetWorld());
		for(const FS47Box2& C:Boxes(W->CollidersMutable(TEXT("saro")),SaroCol))
			if(C.MaxX>S47Legs::ARRAY_FIELD.MinX&&C.MinX<S47Legs::ARRAY_FIELD.MaxX&&C.MaxZ>S47Legs::ARRAY_FIELD.MinZ&&C.MinZ<S47Legs::ARRAY_FIELD.MaxZ)
				A->Obstacles.Add(FS47Obstacle::Box(C.MinX,C.MaxX,C.MinZ,C.MaxZ));
		TArray<FString> ArrivalChecks;
		A->bVisitorLot = W->AuditSaroArrival(ArrivalChecks);
		UE_LOG(LogS47World,Display,TEXT("S47: SARO visitor driving corridor ready=%d; original service corridors retained"),A->bVisitorLot);
		Fill(*A, TEXT("saro"), nullptr);
		// Fill replaces the provisional list. The export includes the S-02 and S-06
		// masts at their original positions. Binding already moved the walk aliases.
		for (int32 i = 0; i < 27; ++i)
		{
			const FString Path = FString::Printf(TEXT("s47.web.s%02d.delta"), i + 1);
			if (!W->HasPath(Path)) continue;
			const FVector Delta = W->Vec(Path);
			const FS47Area Mast = W->Rect(FString::Printf(TEXT("world.field.colliders[%d]"), i));
			const auto EnsureFoot = [&](const FS47Area& R)
			{
				if (!R.bValid || !(R.MinX < R.MaxX && R.MinZ < R.MaxZ)) return -1;
				const auto Matches = [&](const FS47Obstacle& O, double Dx, double Dz)
				{
					return !O.bCircle && FMath::IsNearlyEqual(O.MinX + Dx, R.MinX, 1.e-6) && FMath::IsNearlyEqual(O.MaxX + Dx, R.MaxX, 1.e-6)
						&& FMath::IsNearlyEqual(O.MinZ + Dz, R.MinZ, 1.e-6) && FMath::IsNearlyEqual(O.MaxZ + Dz, R.MaxZ, 1.e-6);
				};
				int32 Count = 0;
				const FS47Obstacle Bound = FS47Obstacle::Box(R.MinX, R.MaxX, R.MinZ, R.MaxZ);
				for (FS47Obstacle& O : A->Obstacles)
				{
					if (Matches(O, 0., 0.)) ++Count;
					else if (Matches(O, Delta.X, Delta.Z))
					{
						O = Bound;
						++Count;
					}
				}
				if (!Count) A->Obstacles.Add(Bound);
				return Count;
			};
			// Only S-03 has a movable cabinet. All other cabinets stay on their service pads.
			const int32 HadMast = EnsureFoot(Mast);
			if (i != 2)
			{
				if (HadMast < 0 || HadMast > 1)
					UE_LOG(LogS47World, Error, TEXT("S47 invalid S-%02d driving footprints mast=%d"), i + 1, HadMast);
				continue;
			}
			const FS47Area Cabinet = W->Rect(TEXT("world.field.colliders[45]"));
			const int32 HadCabinet = EnsureFoot(Cabinet);
			if (HadMast < 0 || HadCabinet < 0 || HadMast > 1 || HadCabinet > 1)
				UE_LOG(LogS47World, Error, TEXT("S47 invalid S-03 driving footprints mast=%d cabinet=%d"), HadMast, HadCabinet);
#if !UE_BUILD_SHIPPING
			UE_LOG(LogS47World, Display, TEXT("S47 mounted drive existing=%d,%d mast=%.5f,%.5f,%.5f,%.5f cabinet=%.5f,%.5f,%.5f,%.5f"),
				HadMast, HadCabinet, Mast.MinX, Mast.MaxX, Mast.MinZ, Mast.MaxZ, Cabinet.MinX, Cabinet.MaxX, Cabinet.MinZ, Cabinet.MaxZ);
#endif
		}
		if (!A->County.Scene.IsValid()) A->Obstacles.Add(ClosedRanchGate(FVector(-S47Geo::SARO_IN_ROAD.X, 0, -S47Geo::SARO_IN_ROAD.Z)));
		if (S47CountyMap::IsCountyE(W->GetWorld()))
		{
			A->Obstacles.RemoveAll([](const FS47Obstacle& O)
			{
				return !O.bCircle ? (O.MinZ > 45.) : (O.Z > 45.);
			});
		}
		Head(*A, TEXT("saro"), nullptr, {});
		FLegRec& L = Legs.Add(TEXT("saro"));
		L.Truck = SaroTruckP.Get();
		L.Drive = MakeUnique<FS47DriveController>(L.Truck, A.Get());
		L.Drive->OnBump = Thud;
		L.Area = MoveTemp(A);
	}
	// the road (ensureRoad): the highway and the survey track, the diner's lot and the town on it
	{
		TUniquePtr<FS47RoadArea> A = MakeUnique<FS47RoadArea>(ROAD_ORIGIN);
		A->ClosedGroup = W->Obj(TEXT("world.legs.road.area.closed.group"));
		Fill(*A, TEXT("road"), [&]
		{
			// (an older export: the boxes it named, the diner's walls and the town's)
			for (const FString& P : W->PathsUnder(TEXT("world.legs.road.area.obstacles[")))
			{
				const FS47Area R = W->Rect(P);
				if (R.bValid) A->Obstacles.Add(FS47Obstacle::Box(R.MinX, R.MaxX, R.MinZ, R.MaxZ));
			}
		});
		A->Obstacles.Add(ClosedRanchGate(ROAD_ORIGIN));
		Head(*A, TEXT("road"), TEXT("road"), { 0, 1, 2 });
		// the diner's lot is gravel, its top at the diner's height (ensureDiner: road.addPlace)
		const FVector O = DINER_ORIGIN();
		A->Lots.Add({ { O.X + 3.6, O.X + 16, O.Z - 16, O.Z + 16 }, [] { FS47Surface S; S.Kind = ES47SurfaceKind::Gravel; S.Grip = 0.75; S.Top = 20; S.Rough = 0.4; return S; }(), O.Y });
		DinerPark = { O.X + 5, O.X + 14, O.Z - 4, O.Z + 14 };
		A->OnCattleGuard = [this](double Speed) { if (Engine) Engine->Rattle(Speed); };
		Road = A.Get();
		FLegRec& L = Legs.Add(TEXT("road"));
		L.Truck = TruckP.Get();
		L.Drive = MakeUnique<FS47DriveController>(L.Truck, A.Get());
		L.Drive->OnBump = Thud;
		L.Area = MoveTemp(A);
	}
	// STATION 01 (ensureStation): the last of the track and the pad
	{
		TUniquePtr<FS47StationDrive> A = MakeUnique<FS47StationDrive>(Boxes(W->CollidersMutable(TEXT("station01")), StationCol), TArray<FS47Obstacle>());
		Fill(*A, TEXT("station01"), nullptr);
		Head(*A, TEXT("station01"), nullptr, {});
		FLegRec& L = Legs.Add(TEXT("station01"));
		L.Truck = ParkedP.Get();
		L.Drive = MakeUnique<FS47DriveController>(L.Truck, A.Get());
		L.Drive->OnBump = Thud;
		L.Area = MoveTemp(A);
	}
	// the old road at dawn (ensureOldRoad), with the diner's walls and lot
	{
		TUniquePtr<FS47OldRoad> A = MakeUnique<FS47OldRoad>(ROAD_ORIGIN);
		Fill(*A, TEXT("roswell"), [&]
		{
			for (const FString& P : W->PathsUnder(TEXT("world.oldRoad.obstacles[")))
			{
				const FS47Area R = W->Rect(P);
				if (R.bValid) A->Obstacles.Add(FS47Obstacle::Box(R.MinX, R.MaxX, R.MinZ, R.MaxZ));
			}
		});
		Head(*A, TEXT("roswell"), TEXT("oldroad"), FS47OldRoad::OLD_HEADLIGHTS());
		const FVector O = DINER_ORIGIN();
		A->AddPlace({}, { O.X + 3.6, O.X + 16, O.Z - 16, O.Z + 16 }, O.Y);
		FLegRec& L = Legs.Add(TEXT("roswell"));
		L.Truck = OldTruckP.Get();
		L.Drive = MakeUnique<FS47DriveController>(L.Truck, A.Get());
		L.Drive->OnBump = Thud;
		L.Area = MoveTemp(A);
	}
	// Imported drive lists predate the actual replacement footprints. Add only
	// these explicitly owned static vehicles after those lists are loaded.
	for(auto& Pair:Legs)
	{
		const TCHAR* Walk=Pair.Key==TEXT("saro")?TEXT("saro"):TEXT("road");
		if(Pair.Key!=TEXT("saro")&&Pair.Key!=TEXT("road")&&Pair.Key!=TEXT("roswell"))continue;
		bool Tractor=false;
		for(const auto& R:W->CollidersMutable(Walk))if(R.bEnabled&&R.Id.StartsWith(TEXT("tripo:")))
		{
			Tractor|=R.Id==TEXT("tripo:mesa-tractor");
			const bool Already=Pair.Value.Area->Obstacles.ContainsByPredicate([&](const FS47Obstacle& O){return !O.bCircle&&FMath::IsNearlyEqual(O.MinX,R.MinX,.001)&&FMath::IsNearlyEqual(O.MaxX,R.MaxX,.001)&&FMath::IsNearlyEqual(O.MinZ,R.MinZ,.001)&&FMath::IsNearlyEqual(O.MaxZ,R.MaxZ,.001);});
			if(!Already)Pair.Value.Area->Obstacles.Add(FS47Obstacle::Box(R.MinX,R.MaxX,R.MinZ,R.MaxZ));
		}
		if(Tractor)Pair.Value.Area->Obstacles.RemoveAll([](const FS47Obstacle& O){return !O.bCircle&&FMath::IsNearlyEqual(O.MinX,7983.65,.001)&&FMath::IsNearlyEqual(O.MaxX,7994.8,.001)&&FMath::IsNearlyEqual(O.MinZ,1984.4,.001)&&FMath::IsNearlyEqual(O.MaxZ,1987.2,.001);});
	}
	UE_LOG(LogS47World, Display, TEXT("S47: drive legs: saro %d, road %d, station01 %d, roswell %d obstacles%s"),
		Legs[TEXT("saro")].Area->Obstacles.Num(), Legs[TEXT("road")].Area->Obstacles.Num(), Legs[TEXT("station01")].Area->Obstacles.Num(), Legs[TEXT("roswell")].Area->Obstacles.Num(),
		D.IsValid() ? TEXT("") : TEXT(" (no drive data in the export)"));
	for (const TCHAR* P : TRUCKS) ParkAt(P);
	// WORLD-01: the apron over the trench round the road's piece at STATION 01, before anything stands or drives there
	S47StationSeam::Ensure(W);
}

FS47Truck* US47World::TruckOf(const FString& Id) const
{
	if (Id == TEXT("saro") || Id == TEXT("motel")) return SaroTruckP.Get();
	if (Id == TEXT("station01")) return ParkedP.Get();
	if (Id == TEXT("diner")) return TruckP.Get();
	return nullptr;
}

FS47OldRoad* US47World::OldRoad() const { const FLegRec* L = Legs.Find(TEXT("roswell")); return L ? static_cast<FS47OldRoad*>(L->Area.Get()) : nullptr; }

FS47Truck* US47World::CabTruck() const
{
	const FLegRec* L = bDriving && !Leg.IsEmpty() ? Legs.Find(Leg) : nullptr;
	return L ? L->Truck : nullptr;
}

FS47DriveController* US47World::CabDrive() const
{
	const FLegRec* L = bDriving && !Leg.IsEmpty() ? Legs.Find(Leg) : nullptr;
	return L ? L->Drive.Get() : nullptr;
}

// ---------- areas ----------

void US47World::Enter(const FString& NewArea)
{
	// World.enter: the area shown, the others hidden, the player's zones (AS47Web keeps them by
	// area), the fog; the far plane needs nothing here (Unreal has no far plane to move)
	Area = NewArea;
	if (M && M->Web)
	{
		M->Web->Enter(NewArea);
		if (M->EastWing) M->EastWing->SyncGrimeVisibility();
		M->Web->SetFogDensity(NewArea == TEXT("roswell") ? FOG_OLDROAD : FOG);
	}
	// a truck shows where it stands, or where it is being driven (AS47Web shows every truck with
	// its area; World.enter's rules after it)
	EnsureLegs();
	// BLOCKERS-20261109: in Freeform the three thin walls the web export closes Caliche's ends with (roadProps.ts fences(): west of
	// the town at TOWN.z1 and at DINER.z + 45, east of it at the old road's south edge) are taken out of the road's drive. Nothing
	// is drawn along them (F10 "Looks (M6)": road#18, road#19, road#10, 29-94 % of the edge bare); the drawn fences and the town's
	// own walls still hold the truck. Story keeps them: there the fences keep the truck on the highway until chapter six.
	if (bLegsMade && M && M->IsFreeform())
		if (IS47DriveArea* RoadLeg = LegArea(TEXT("road")))
		{
			static const FS47Box2 TownEnds[] = { { 7958, 7979, 2299.85, 2300.15 }, { 7958, 7979, 2044.8, 2045.1 }, { 8029.85, 8048, 2017.8, 2018.1 } };
			// FARM-GATE-20261109: parked far off in its own slot, not removed: the farm, the east wing, the town's car and the UFO hold
			// slots in this list by index, and a removal shifted them (the closed ranch gate stayed live in the open gate).
			int32 Out = 0;
			for (FS47Obstacle& O : RoadLeg->Obstacles)
			{
				if (O.bCircle) continue;
				for (const FS47Box2& B : TownEnds)
					if (FMath::Abs(O.MinX - B.MinX) < .01 && FMath::Abs(O.MaxX - B.MaxX) < .01 && FMath::Abs(O.MinZ - B.MinZ) < .01 && FMath::Abs(O.MaxZ - B.MaxZ) < .01) { O = FS47Obstacle::Box(1e9, 1e9, 1e9, 1e9); ++Out; break; }
			}
			if (Out) UE_LOG(LogS47World, Display, TEXT("S47: Freeform: %d invisible walls at Caliche's ends taken out of the road's drive (BLOCKERS-20261109)"), Out);
		}
	if (bLegsMade)
	{
		for (FS47Truck* T : {SaroTruckP.Get(), TruckP.Get(), ParkedP.Get()}) if (T) T->SetPersonalVehicle(bCommuteVehicle);
		ShowTrucks();
	}
	if (!(M && M->Web && S47CountyMap::IsCountyE(M->Web->GetWorld()))) S47FarmWorld::Reconcile(M);
	if (OnEnter) OnEnter(NewArea);
	// on foot on the old road (out of the truck anywhere, Tom 22 October 2026): its ground's height,
	// as the truck has it (the web version is never on foot there)
	if (NewArea == TEXT("roswell") && M && M->Player)
	{
		TWeakObjectPtr<US47World> Self = this;
		M->Player->Floor = [Self](double X, double Z) { const FS47OldRoad* R = Self.IsValid() ? Self->OldRoad() : nullptr; return R ? R->Height(X, Z) : 0.0; };
	}
}

double US47World::SkyYaw() const { return Area == TEXT("station01") ? S47Geo::STATION_TURN() : 0; }

void US47World::SetStoryPlaces(bool bStationOpen, bool bOldRoadOpen)
{
	// (the walk gap at STATION 01 is the station's: Station01.setWalkGate, with the station's port)
	(void)bStationOpen;
	EnsureLegs();
	if (Road) Road->SetRoadClosed(!bOldRoadOpen);
}

void US47World::Place(double X, double Z, double Yaw)
{
	if (M && M->Player) M->Player->Place(X, Z, Yaw);
}

void US47World::PlaceAnchor(const FString& Path)
{
	const FS47Pose P = M && M->Web ? M->Web->Pose(Path) : FS47Pose();
	if (P.bValid) Place(P.X, P.Z, P.Yaw);
	else UE_LOG(LogS47World, Warning, TEXT("S47: no anchor %s"), *Path);
}

void US47World::PlaceAtDiner(const FString& At) { PlaceAnchor(TEXT("world.diner.anchors.") + At); }

void US47World::GoRoom6()
{
	// World.goRoom6: through the door of room 6 (a short fade)
	if (bBusy || !M || !M->Story) return;
	bBusy = true;
	Hold(true);
	Fade(true);
	M->Story->After(0.5, [this]
	{
		Enter(TEXT("room6"));
		PlaceAnchor(TEXT("world.room6.anchors.arrive"));
		bBusy = false;
		if (OnEnterRoom6) OnEnterRoom6();
		Hold(false);
		Fade(false);
	});
}

void US47World::LeaveRoom6()
{
	// World.leaveRoom6: out onto the motel's front, back in SARO's scene
	if (bBusy || !M || !M->Story) return;
	Hold(true);
	Fade(true);
	M->Story->After(0.6, [this]
	{
		Enter(TEXT("saro"));
		const FString Path = M->Web->Pose(TEXT("world.court.anchors.fromRoom6")).bValid ? TEXT("world.court.anchors.fromRoom6") : TEXT("world.motel.anchors.fromRoom6");
		PlaceAnchor(Path);
		if (OnLeaveRoom6) OnLeaveRoom6();
		Hold(false);
		Fade(false);
	});
}

void US47World::LeaveRoom6To(double X, double Z, double Yaw)
{
	// ROOM6-FREEFORM-20261122: as LeaveRoom6, to a place of the caller's on SARO's ground (room 6's bathroom window: the back road)
	if (bBusy || !M || !M->Story || !FMath::IsFinite(X) || !FMath::IsFinite(Z) || !FMath::IsFinite(Yaw)) return;
	Hold(true);
	Fade(true);
	M->Story->After(0.6, [this, X, Z, Yaw]
	{
		Enter(TEXT("saro"));
		Place(X, Z, Yaw);
		if (OnLeaveRoom6) OnLeaveRoom6();
		Hold(false);
		Fade(false);
	});
}

// ---------- the drives ----------

void US47World::DriveOut(bool bOnTheRoad)
{
	EnsureLegs();
	FS47TripOpts O;
	if (bOnTheRoad && Road) { O.AtPos = Road->Start.Pos; O.AtHeading = Road->Start.Heading; }
	O.Hint = TEXT("Leave the truck on the gravel outside the gate: stop there.");
	O.OnArrive = [this] { if (OnArriveStation) OnArriveStation(); };
	StartTrip(bOnTheRoad ? FString(TEXT("road")) : TruckAt.IsEmpty() ? FString(TEXT("saro")) : TruckAt, TEXT("station01"), O);
}

void US47World::Roam(const FString& From)
{
	FS47TripOpts O;
	O.Legs = { TEXT("saro"), TEXT("road"), TEXT("station01") };
	O.Places = { TEXT("diner") };
	O.OnStart = [this]
	{
		// the controls the first time on this device, where the truck can be left the first drive of one's own
		TArray<FString> Say;
		if (FirstTime(TEXT("drive"))) Say.Add(FString::Printf(TEXT("%s, %s, %s and %s: drive. %s: radio. Stop and press %s to get out."), *S47Keys::Said(TEXT("forward")), *S47Keys::Said(TEXT("back")), *S47Keys::Said(TEXT("left")), *S47Keys::Said(TEXT("right")), *S47Keys::Said(TEXT("radio")), *S47Keys::Said(TEXT("use"))));
		const bool bFreeform = M && M->IsFreeform();
		// TRUCK-HINT-20261109: not every time in. The first time, and then once for each situation it is about that has come up since
		// the last time in (the tank empty, a parcel on the rack, a fault waiting for a relay); otherwise it is in NOW/TONIGHT.
		bool bTruckHint = false;
		if (bFreeform)
		{
			TArray<FString> Now;
			if (const FS47FreeformWorld* Fw = M->Freeform ? M->Freeform->Field.Get() : nullptr)
			{
				if (!Fw->HasVehicleFuel()) Now.Add(TEXT("tank"));
				if (Fw->ParcelStage() == 3) Now.Add(TEXT("parcel"));
				if (Fw->HasArrayFault() && Fw->InventoryCount(TEXT("relay")) == 0) Now.Add(TEXT("part:") + Fw->ServiceDishId());
			}
			S47TruckHint::FState Hint{ bTruckHintSaid, TruckHintFor };
			bTruckHint = S47TruckHint::Due(Hint, Now);
			bTruckHintSaid = Hint.bIntro; TruckHintFor = MoveTemp(Hint.Shown);
		}
		if (bTruckHint)
		{
			if (S47CountyMap::IsCountyE(M && M->Web ? M->Web->GetWorld() : nullptr))
				Say.Add(TEXT("MESA SERVICE & CALICHE: follow the highway south then west across the ravine to MESA Gas Station, then east past 1420 AM and south into Caliche. GARAGE RECEIVING: unload at the labeled table in the SARO garage, east wing."));
			else
				Say.Add(TEXT("CALICHE GAS STATION: south past the motel, west side of the highway, just past Mesa Diner. Parts 08:00-20:00, essentials after hours. GARAGE RECEIVING: unload at the labeled table in the SARO garage, east wing. Both are on the notebook map."));
		}
		else if (!bFreeform && FirstTime(TEXT("roam"))) Say.Add(TEXT("On the highway, stop at the motel or the diner."));
		if (Say.Num()) Toast(FString::Join(Say, TEXT(" ")), bTruckHint ? 12.f : 5.5f);
	};
	StartTrip(From, FString(), O);
}

void US47World::DriveToDiner(TFunction<void()> OnArrive)
{
	FS47TripOpts O;
	O.PerMetre = 0.19;
	O.OnArrive = MoveTemp(OnArrive);
	O.Hint = TEXT("Mesa Diner is the lit sign on the right. Leave the truck on its lot: stop there.");
	StartTrip(TruckAt.IsEmpty() ? FString(TEXT("saro")) : TruckAt, TEXT("diner"), O);
}

void US47World::DriveToMotel(TFunction<void()> OnArrive)
{
	FS47TripOpts O;
	O.OnArrive = MoveTemp(OnArrive);
	O.Hint = TEXT("Sierra Motor Court is the lit sign on the right. Leave the truck on its lot by the office: stop there.");
	StartTrip(TruckAt.IsEmpty() ? FString(TEXT("saro")) : TruckAt, TEXT("motel"), O);
}

void US47World::DriveBack()
{
	FS47TripOpts O;
	O.Hint = bCommuteVehicle ? TEXT("Park anywhere in the visitor parking area left of the SARO sign. Come to a full stop, then use the entrance by the ramp.") : TEXT("The truck goes back on its pad by the service yard: up the ramp, and stop there.");
	O.OnArrive = [this]
	{
		if (OnArriveSaro) OnArriveSaro();
		// (left on SARO's ground somewhere else, out among the masts say, it is back at SARO but not on its pad)
		// Evening's OnParked starts 18:00 after this callback. Its own arrival card
		// replaces the service return message, which would otherwise quote 17:20.
		if (!bCommuteVehicle && InBox(ParkBox(TEXT("saro")), SaroTruckP->Position) && M && M->Story) Toast(FString::Printf(TEXT("%s. The truck is back on its pad."), *M->Story->ClockText(false)), 3.f);
	};
	StartTrip(TruckAt.IsEmpty() ? FString(TEXT("station01")) : TruckAt, TEXT("saro"), O);
}

void US47World::DriveOldRoad(TFunction<void()> Ready)
{
	EnsureLegs();
	// (a chapter started from the menu has the truck somewhere else, and the player may have left
	// it on the highway or in Caliche's street: the old road goes out from the lot)
	if (TruckAt != TEXT("diner") || !InBox(DinerPark, TruckP->Position)) PlaceTruck(TEXT("diner"));
	FS47TripOpts O;
	O.Leg = TEXT("roswell");
	O.OnStart = [this, Ready]
	{
		if (FS47OldRoad* R = OldRoad()) R->bHitBack = false;
		OldControl.Reset();
		if (Ready) Ready();
		if (FirstTime(TEXT("drive"))) Toast(FString::Printf(TEXT("%s and %s: throttle and brake (%s at a stop: reverse). %s and %s: steer."), *S47Keys::Said(TEXT("forward")), *S47Keys::Said(TEXT("back")), *S47Keys::Said(TEXT("back")), *S47Keys::Said(TEXT("left")), *S47Keys::Said(TEXT("right"))), 4.5f);
	};
	StartTrip(TEXT("diner"), TEXT("roswell"), O);
}

// ---------- trips ----------

void US47World::ParkAt(FString Id)
{
	// The parked truck's collider and its handle for "use" go where the truck stands, or out of
	// the way while it is gone. (At the motel it is SARO's truck, collider and handle; on the old road
	// its truck's collider only: the truck itself is what is used there.)
	if (Id == TEXT("motel")) Id = TEXT("saro");
	FS47Truck* T = TruckAtPlace(Id);
	if (!T || !M || !M->Web) return;
	const bool bHere = TruckAt == Id || (Id == TEXT("saro") && TruckAt == TEXT("motel"));
	const double H = T->Rotation.Y, C = FMath::Abs(FMath::Cos(H)), Sn = FMath::Abs(FMath::Sin(H));
	const double Hx = T->HalfWidth() * C + T->HalfLength() * Sn, Hz = T->HalfWidth() * Sn + T->HalfLength() * C;
	const FVector& G = T->Position;
	auto Put = [&](const TCHAR* WalkArea, int32 Index)
	{
		TArray<FS47Rect>& Cols = M->Web->CollidersMutable(WalkArea);
		if (!Cols.IsValidIndex(Index)) return;
		FS47Rect& R = Cols[Index];
		if (bHere) { R.MinX = G.X - Hx; R.MaxX = G.X + Hx; R.MinZ = G.Z - Hz; R.MaxZ = G.Z + Hz; }
		else { R.MinX = R.MaxX = R.MinZ = R.MaxZ = 1e9; }
		R.Id = TEXT("truck"); // (the walker keeps to the truck itself, AS47Walker::TruckBox)
	};
	// the walker: the truck as it is turned, in its area (its box above is far bigger at an angle)
	if (M->Player)
	{
		const FString A = AreaOf(Id);
		if (bHere) { AS47Walker::FTruckBox B; B.Area = A; B.X = G.X; B.Z = G.Z; B.Heading = H; B.HalfW=T->HalfWidth(); B.HalfL=T->HalfLength(); M->Player->TruckBox = B; }
		else if (M->Player->TruckBox && M->Player->TruckBox->Area == A) M->Player->TruckBox.Reset();
	}
	if (Id == TEXT("saro")) Put(TEXT("saro"), SaroCol);
	else if (Id == TEXT("station01")) Put(TEXT("station01"), StationCol);
	// (the diner's walls are walked in the diner's area and in the road's, World.roadWalk: the same list there)
	else if (Id == TEXT("diner")) { Put(TEXT("diner"), DinerCol); Put(TEXT("road"), DinerCol); }
	else if (Id == TEXT("roswell")) Put(TEXT("roswell"), OldCol);
	FS47Obj Proxy = Id == TEXT("saro") ? SaroProxy : Id == TEXT("station01") ? StationProxy : Id == TEXT("diner") ? DinerProxy : FS47Obj();
	if (Proxy.IsValid())
	{
		const FS47Obj Up = Proxy.Parent();
		const FVector At = Up.IsValid() ? Up.WorldToLocal(G) : G;
		Proxy.SetPosition(FVector(At.X, bHere && !bPersonalTransport ? At.Y + 0.95 : -500, At.Z));   // the diner's lot is 4 m up
		Proxy.SetRotation(FVector(0, H, 0));
	}
}

void US47World::StartTrip(const FString& From, const FString& To, const FS47TripOpts& O)
{
	if (bBusy || bDriving || !M || !M->Story) return;
	if (M->IsFreeform()&&M->Freeform&&M->Freeform->Field&&M->Freeform->Field->ParcelStage()==2)
	{Toast(TEXT("Hold the parcel and use the parked truck to load it before driving."),6);return;}
	// SAVE-SARO-20261108: setting off from the station files the log first, while nothing is moving yet (S47SaroSave.h)
	if (M->IsFreeform() && M->Flow) M->Flow->DepartingByTruck();
	EnsureLegs();
	bBusy = true;
	Hold(true);
	Fade(true);
	UE_LOG(LogS47World, Display, TEXT("S47: trip %s -> %s"), *From, To.IsEmpty() ? TEXT("anywhere") : *To);
	// (the web version loads the ways and waits 0.4 s behind the black; everything is built here)
	M->Story->After(0.4, [this, From, To, O]
	{
		// a place can stand in another's area (the diner in the road's): the trip starts in that leg
		const FString Leg0 = O.Leg.IsEmpty() ? S47Legs::LegOf(From) : O.Leg;
		FLegRec* L = Legs.Find(Leg0);
		if (!L)
		{
			UE_LOG(LogS47World, Warning, TEXT("S47: no way from %s"), *From);
			Toast(TEXT("The way could not be loaded. Check your connection and try the truck again."), 5.f);
			bBusy = false; Hold(false); Fade(false);
			return;
		}
		FS47Truck* G = TruckOf(From) ? TruckOf(From) : L->Truck;
		// where every parked truck stands now, so a trip that is given up puts them back
		TrucksHome.Reset();
		for (const TCHAR* Id : TRUCKS) if (FS47Truck* T = TruckOf(Id)) TrucksHome.Add({ T, T->Position.X, T->Position.Y, T->Position.Z, T->Rotation.Y, T->Rotation.X, T->Rotation.Z });
		FTrip Tr;
		Tr.From = From; Tr.To = To; Tr.PerMetre = O.PerMetre; Tr.OnArrive = O.OnArrive; Tr.Home = TruckAt; Tr.Hint = O.Hint;
		Tr.bFree = O.bFree; Tr.StartPos = O.AtPos ? *O.AtPos : G->Position; Tr.N = ++TripNo;
		Trip = Tr;
		Leg = Leg0;
		if (!O.bFree) { TruckAt.Reset(); for (const TCHAR* Id : TRUCKS) ParkAt(Id); SetGround(FString()); }
		if (!O.bFree && !bCommuteVehicle && From == TEXT("saro")) OdoAtSaro = Odometer();
		L->Drive->Place(O.AtPos ? *O.AtPos : G->Position, O.AtPos ? O.AtHeading : G->Rotation.Y);
		L->Drive->LastStop.Reset(); // JOURNEY-FAIL-FAST-20261117: this trip's own knocks only
		// IGNITION-20261111: back in the truck that was left running (or another one: that one goes dark)
		if (bIdleOut) { if (IdleTruck && IdleTruck != L->Truck) IdleTruck->SetHeadlights(false); bIdleOut = false; IdleTruck = nullptr; if (Engine) Engine->Far(1); }
		L->Drive->bEngine = true;
		LightsOn(*L->Truck);
		Enter(AreaOf(Leg0));
		StartEngine();
		bDriving = true;
		// after a time away (story/abduction.ts) the engine has died where it stood: the key
		if (bKeyStall) { bKeyStall = false; FS47TroubleOpts K; K.bKey = true; Trouble.Start(ES47Trouble::Stall, K); }
		if (OnGetIn) OnGetIn();
		Auto = FAuto();
		if (O.OnStart) O.OnStart();
		else if (From == To && !O.Hint.IsEmpty()) Toast(O.Hint, 5.f);
		// how to drive, the first time on this device (the notebook's Controls tab has it after)
		else if (FirstTime(TEXT("drive"))) Toast(FString::Printf(TEXT("%s and %s: throttle and brake (%s at a stop: reverse). %s and %s: steer. %s: radio. Stopped, %s gets out."), *S47Keys::Said(TEXT("forward")), *S47Keys::Said(TEXT("back")), *S47Keys::Said(TEXT("back")), *S47Keys::Said(TEXT("left")), *S47Keys::Said(TEXT("right")), *S47Keys::Said(TEXT("radio")), *S47Keys::Said(TEXT("use"))), 5.f);
		bBusy = false; Hold(false); Fade(false);
		UE_LOG(LogS47World, Display, TEXT("S47: driving, leg %s, truck at %.1f %.1f"), *Leg, L->Drive->Pos.X, L->Drive->Pos.Z);
	});
}

void US47World::LightsOn(FS47Truck& T)
{
	T.SetDriving(true); T.SetHeadlights(true); T.SetLightLevel(1); T.SetHeadColor({}); T.SetDashLevel({});
}

// Every frame of a trip, after the truck has moved: on into the next area, or arrived.
void US47World::TripStep(double Dt)
{
	const FString Id = Leg;
	FLegRec* L = Legs.Find(Id);
	if (!L) return;
	FS47DriveController& D = *L->Drive;
	// (chapter six's old road is not a trip: there are no ways out of it)
	const TOptional<S47Legs::FExit> Ex = S47OpenLand::Live() ? S47OpenLand::Exit(Id, D.Pos.X, D.Pos.Z, D.Heading) : S47Legs::ExitFrom(Id, D.Pos.X, D.Pos.Z, D.Heading);
	if (Ex && Legs.Contains(Ex->To) && !(Id == TEXT("saro") && static_cast<FArrivalSaroDrive*>(L->Area.Get())->CountyActive()))
	{ Transfer(*Ex); return; }
	if (!Trip) return;
	FTrip& T = *Trip;
	// (a line in the log every five seconds of a trip, for the test runs)
	if (FMath::FloorToInt(T.Secs / 5) != FMath::FloorToInt((T.Secs + Dt) / 5))
	{
		UE_LOG(LogS47World, Display, TEXT("S47: trip %.0f s, leg %s, at %.1f %.1f, %.1f m/s"), T.Secs + Dt, *Id, D.Pos.X, D.Pos.Z, D.Speed);
	}
	T.Secs += Dt;
	T.Metres += FMath::Abs(D.Speed) * Dt;
	if (T.PerMetre && M && !M->IsFreeform() && M->Story) M->Story->SetClock(M->Story->bEveningTimeline ? FMath::Min(S47Timeline::Departure, M->Story->Clock() + FMath::Abs(D.Speed) * Dt * T.PerMetre) : M->Story->Clock() + FMath::Abs(D.Speed) * Dt * T.PerMetre);
	const bool bHere = !T.To.IsEmpty() && S47Legs::LegOf(T.To) == Id;
	const TOptional<FS47Box2> P = !T.To.IsEmpty() ? ParkBox(T.To) : TOptional<FS47Box2>();
	// where to leave the truck, said once it is in sight
	if (!T.Hint.IsEmpty() && bHere && P && FMath::Sqrt(FMath::Square(D.Pos.X - (P->MinX + P->MaxX) / 2) + FMath::Square(D.Pos.Z - (P->MinZ + P->MaxZ) / 2)) < 110)
	{
		Toast(T.Hint, 5.f); T.Hint.Reset();
	}
	// the truck is left where it stops: on the trip's place, or (once it has been driven off the
	// one it stood on) on any place in this area; a free drive on none
	if (!T.bLeft && (Id != S47Legs::LegOf(T.From) || FMath::Sqrt(FMath::Square(D.Pos.X - T.StartPos.X) + FMath::Square(D.Pos.Z - T.StartPos.Z)) > 12)) T.bLeft = true;
	FString Stop;
	if (!T.bFree && FMath::Abs(D.Speed) < 0.35)
	{
		for (const TCHAR* Pl : PLACES)
		{
			if ((Pl == T.To || T.bLeft) && S47Legs::LegOf(Pl) == Id && (bCommuteVehicle && FString(Pl)==TEXT("saro") ? S47ArrivalArea::Fits(D.Pos,D.Heading) : InBox(ParkBox(Pl), D.Pos))) { Stop = Pl; break; }
		}
	}
	if (!Stop.IsEmpty())
	{
		T.Still += Dt;
		if (T.Still > 0.7) Park(Stop);
	}
	else T.Still = 0;
}

TOptional<FS47Box2> US47World::ParkBox(const FString& Place) const
{
	if (Place == TEXT("saro") && bCommuteVehicle) return FS47Box2{S47ArrivalArea::MinX,S47ArrivalArea::MaxX,S47ArrivalArea::MinZ,S47ArrivalArea::MaxZ};
 // Select a bounded parking region only around the actual vehicle. Normal arrivals
 // still target the original pad; parking at the wing requires its full footprint to fit.
 if(Place==TEXT("saro"))if(const FLegRec* Saro=Legs.Find(TEXT("saro")))
 {
  const auto* DriveArea=static_cast<const FArrivalSaroDrive*>(Saro->Area.Get());
  const FVector At=bDriving&&Leg==TEXT("saro")?Saro->Drive->Pos:Saro->Truck->Position;
  const double Heading=bDriving&&Leg==TEXT("saro")?Saro->Drive->Heading:Saro->Truck->Rotation.Y;
  const FS47Box2 Garage=FArrivalSaroDrive::GarageParking(Heading,Saro->Truck->HalfWidth(),Saro->Truck->HalfLength());
  if(DriveArea->GarageEnabled()&&Garage.Contains(At.X,At.Z))return Garage;
  const FS47Box2 Forecourt=FArrivalSaroDrive::ForecourtParking(Heading,Saro->Truck->HalfWidth(),Saro->Truck->HalfLength());
  if(DriveArea->ForecourtEnabled()&&Forecourt.Contains(At.X,At.Z))return Forecourt;
 }
	if (Place == TEXT("diner")) return bLegsMade ? TOptional<FS47Box2>(DinerPark) : TOptional<FS47Box2>();
	if (Place == TEXT("motel") && M && M->IsFreeform() && M->Web && S47CountyMap::IsCountyE(M->Web->GetWorld())) return {};
	if (Place == TEXT("motel")) { const FLegRec* L = Legs.Find(TEXT("saro")); return L ? TOptional<FS47Box2>(static_cast<const FS47SaroDrive*>(L->Area.Get())->MotelPark) : TOptional<FS47Box2>(); }
	const FLegRec* L = Legs.Find(Place);
	return L ? L->Area->Park : TOptional<FS47Box2>();
}

// Into the next area: its truck goes on from here, as fast and as turned as this one.
void US47World::Transfer(const S47Legs::FExit& Ex)
{
	FLegRec& From = Legs[Leg];
	FLegRec& To = Legs[Ex.To];
	Leg = Ex.To;
	To.Drive->Adopt(*From.Drive, Ex.X, Ex.Z, Ex.Heading);
	To.Drive->LastStop.Reset();
	To.Truck->CopyCab(*From.Truck);
	Trouble.HandOver(*From.Truck, *From.Drive);   // the copy left behind is itself again
	DashT = 0;   // the clock on its dash is set this frame
	LightsOn(*To.Truck);
	From.Truck->SetDriving(false);
	Enter(AreaOf(Ex.To));
	UE_LOG(LogS47World, Display, TEXT("S47: leg %s"), *Leg);
}

// Stopped where the truck is left: the engine off, and the player gets out by the door.
void US47World::Park(const FString& Place)
{
	FLegRec& L = Legs[Leg];
	// the trip's place reached; on the highway that is the diner's lot or Caliche's street (the old
	// road is no place to arrive at: the truck is only left there)
	const bool bArrived = Trip && Trip->To == Place && Place != TEXT("roswell") && (Place != TEXT("diner") || AtDiner(L.Drive->Pos));
	TFunction<void()> OnArrive = Trip ? Trip->OnArrive : nullptr;
	Trouble.Reset(L.Truck, L.Drive.Get());
	bDriving = false;
	// IGNITION-20261111: got out by hand with the engine running, it stays running: idling, lights on.
	// Arriving parks it as before (the engine off); the key in the cab turns it off first.
	const bool bKeep = bLeaveRunning && Engine && Engine->On() && !Engine->Stopping() && L.Drive->bEngine;
	bLeaveRunning = false;
	if (Engine && !bKeep) Engine->Stop();
	if (Engine && bKeep) Engine->Set(L.Drive->Rpm, 0);
	L.Truck->SetDriving(false);
	L.Truck->SetHeadlights(bKeep);
	if (bKeep) { bIdleOut = true; IdleTruck = L.Truck; IdleArea = AreaOf(Place); }
	TruckAt = Place; Leg.Reset(); Trip.Reset(); Autopilot.Reset();
	ParkAt(Place);
	if (bPersonalTransport) PersonalVehicle = TruckSave();
	else if (PersonalVehicle) ServiceVehicle = TruckSave();
	Hold(true);
	Fade(true);
	// out by the door at once: from this frame the camera is the player's again; where no walk zone
	// of the area is by a door, onto the ground round the truck
	Enter(AreaOf(Place));
	SetGround(Place);
	GetOut(*L.Truck);
	UE_LOG(LogS47World, Display, TEXT("S47: parked at %s%s"), *Place, bArrived ? TEXT(", arrived") : TEXT(""));
	if (M && M->Story) M->Story->After(0.4, [this, bArrived, OnArrive, Place]
	{
		Hold(false);
		Fade(false);
		if (bArrived && OnArrive) OnArrive();
		if (OnParked) OnParked(Place);
	});
}

void US47World::GetOut(FS47Truck& T)
{
	const double H = T.Rotation.Y;
	TOptional<FVector> Spot = DoorSpot(T);
	// (out anywhere, Tom 22 October 2026: where neither door has room, beside the truck a little
	// further off, or at an end of it)
	if (!Spot) Spot = RoomBy(T);
	const FVector V = Spot ? *Spot : AboutUp(FVector(-1.75, 0, -0.3), H) + T.Position;
	// (on the ground under them: where the area's floor is read off the world, it is read from the
	// truck's ground, not from wherever the walker last stood)
	if (M && M->Player) M->Player->FloorY = T.Position.Y;
	Place(V.X, V.Z, H);
}

/** Ground to stand on by one of the truck's doors, in the given walk (the area's walkable zones
 *  and what stands on them; the player's own by default, with the ground round the truck), clear of
 *  everything in the way, or unset. */
TOptional<FVector> US47World::DoorSpot(const FS47Truck& T, const FString& WalkArea) const
{
	if (!M || !M->Web || !M->Player) return {};
	const double H = T.Rotation.Y, R = M->Player->Radius, E = 1e-6;
	const TArray<FS47Rect>& Zones = WalkArea.IsEmpty() ? M->Web->Zones() : M->Web->ZonesMutable(WalkArea);
	const TArray<FS47Rect>& Cols = WalkArea.IsEmpty() ? M->Web->Colliders() : M->Web->CollidersMutable(WalkArea);
	for (const double Side : { -1.0, 1.0, -1.4, 1.4 })
	{
		const FVector V = AboutUp(FVector(Side * 1.75, 0, -0.3), H) + T.Position;
		bool bWalk = WalkArea.IsEmpty() && M->Player->Walkable(V.X, V.Z);
		if (!WalkArea.IsEmpty()) for (const FS47Rect& B : Zones) if (B.bEnabled && V.X >= B.MinX + R - E && V.X <= B.MaxX - R + E && V.Z >= B.MinZ + R - E && V.Z <= B.MaxZ - R + E) { bWalk = true; break; }
		if (!bWalk) continue;
		// (the box the walk keeps round the truck is passed over: these spots are outside the truck
		// itself, and the box is far bigger than the truck when it stands at an angle)
		bool bHit = false;
		for (const FS47Rect& C : Cols) if (C.Id != TEXT("truck") && V.X + R > C.MinX && V.X - R < C.MaxX && V.Z + R > C.MinZ && V.Z - R < C.MaxZ) { bHit = true; break; }
		if (!bHit) return V;
	}
	return {};
}

/** Room beside the truck where neither door has any (a wall, a fence, a post by it, or the truck
 *  turned across the box the walk keeps round it): further out from each side, then behind it and
 *  in front, in the player's own walk. */
TOptional<FVector> US47World::RoomBy(const FS47Truck& T) const
{
	if (!M || !M->Web || !M->Player) return {};
	const double H = T.Rotation.Y, R = M->Player->Radius;
	TArray<FVector, TInlineAllocator<16>> Tries;
	for (const double D : { 2.4, 3.2, 4.0, 4.8 }) { Tries.Add(FVector(-D, 0, -0.3)); Tries.Add(FVector(D, 0, -0.3)); }
	for (const double D : { 3.6, 4.4 }) { Tries.Add(FVector(0, 0, D)); Tries.Add(FVector(0, 0, -D)); }
	for (const FVector& L : Tries)
	{
		const FVector V = AboutUp(L, H) + T.Position;
		if (!M->Player->Walkable(V.X, V.Z)) continue;
		bool bHit = false;
		for (const FS47Rect& C : M->Web->Colliders()) if (C.Id != TEXT("truck") && V.X + R > C.MinX && V.X - R < C.MaxX && V.Z + R > C.MinZ && V.Z - R < C.MaxZ) { bHit = true; break; }
		if (!bHit) return V;
	}
	return {};
}

// ---------- the ground round the truck where it is left (Tom 22 October 2026) ----------

FS47Truck* US47World::TruckAtPlace(const FString& Place) const
{
	return Place == TEXT("roswell") ? OldTruckP.Get() : TruckOf(Place);
}

/** The walk a place's area has (AS47Web: the diner's area walks the road's). */
FString US47World::WalkOf(const FString& Place) const
{
	if (Place == TEXT("motel")) return TEXT("saro");
	if (Place == TEXT("diner")) return M && M->Web && M->Web->ZonesMutable(TEXT("road")).Num() ? FString(TEXT("road")) : Place;
	return Place;
}

void US47World::SetGround(const FString& Place)
{
	// The web version lets the player out only where the area has walk zones by a door (the lots, the
	// yard and the field, Caliche, the road's stops by the herd and the deputy's car), as nothing else
	// is walked. Here the truck can be left anywhere: where a door has a walk zone by it, that is
	// walked as it is; elsewhere the player walks where the truck itself could stand (its leg's
	// ground, clear of the leg's posts, rocks, walls and fences), within GROUND_R of it, so they can
	// walk away from it and back, and get in again.
	if (!M || !M->Player) return;
	AS47Walker* P = M->Player;
	P->Ground = nullptr;
	P->GroundArea.Reset();
	GroundLeg.Reset();
	if (Place.IsEmpty() || bDriving || !bLegsMade) return;
	const FString LegId = Place == TEXT("roswell") ? Place : S47Legs::LegOf(Place);
	const FS47Truck* T = TruckAtPlace(Place);
	if (!T || !Legs.Contains(LegId)) return;
	// (a walk zone or the open land by a door: the area's own walk will do)
	const FString A = AreaOf(Place);
	if (A == Area ? DoorSpot(*T).IsSet() : DoorSpot(*T, WalkOf(Place)).IsSet()) return;
	if (A != Area) for (const double Side : { -1.0, 1.0 })
	{
		const FVector V = AboutUp(FVector(Side * 1.75, 0, -0.3), T->Rotation.Y) + T->Position;
		if (OnLand(V.X, V.Z, A)) return;
	}
	GroundLeg = LegId;
	GroundAt = T->Position;
	P->GroundArea = AreaOf(Place);
	TWeakObjectPtr<US47World> Self = this;
	P->Ground = [Self](double X, double Z) { return Self.IsValid() && Self->OnGround(X, Z); };
	UE_LOG(LogS47World, Display, TEXT("S47: ground round the truck at %s (leg %s, %.1f %.1f)"), *Place, *LegId, GroundAt.X, GroundAt.Z);
}

bool US47World::OnGround(double X, double Z)
{
	FLegRec* L = GroundLeg.IsEmpty() ? nullptr : Legs.Find(GroundLeg);
	if (!L || !M || !M->Player) return false;
	if (FMath::Square(X - GroundAt.X) + FMath::Square(Z - GroundAt.Z) > GROUND_R * GROUND_R) return false;
	IS47DriveArea& A = *L->Area;
	const double R = M->Player->Radius;
	// where the truck could stand, the player's whole width (the old road's test also notes that the
	// highway was run into, for chapter six's word about it: not for a walk)
	FS47OldRoad* Old = GroundLeg == TEXT("roswell") ? OldRoad() : nullptr;
	const bool bHitBack = Old && Old->bHitBack;
	bool bOff = false;
	for (const FVector2D& D : { FVector2D(0, 0), FVector2D(-R, -R), FVector2D(R, -R), FVector2D(-R, R), FVector2D(R, R) })
	{
		if (A.Blocked(X + D.X, Z + D.Y)) { bOff = true; break; }
	}
	if (Old) Old->bHitBack = bHitBack;
	if (bOff) return false;
	// and clear of what stops the truck there
	for (const FS47Obstacle& O : A.Obstacles)
	{
		if (O.bCircle ? FMath::Square(X - O.X) + FMath::Square(Z - O.Z) < FMath::Square(O.R + R) : X > O.MinX - R && X < O.MaxX + R && Z > O.MinZ - R && Z < O.MaxZ + R) return false;
	}
	return true;
}

// ---------- the open land (Tom 22 October 2026: once out of the truck, walk round freely there) ----------

void US47World::MakeLands()
{
	// Each outdoor area's open land, in world terms, from what the web version's builders draw there
	// (the sources are named at each). The web version walks only its zones; these are walked as well.
	Lands.Reset();
	// ---- SARO, in the site's terms (the control room at the origin, north is -z) ----
	{
		FLand L;
		L.Leg = TEXT("saro");
		L.In = [](double X, double Z)
		{
			// Freeform's open land: up to where the walker goes on over the road's (WalkOver), and a little past it for the frame between.
			if (S47OpenLand::Live()) return S47OpenLand::InSaroCore(X + S47Geo::SARO_IN_ROAD.X, Z + S47Geo::SARO_IN_ROAD.Z, S47OpenLand::HandOverM + 4);
			// Exterior.ts ground: SARO's own land, a ring 1900 m out (flat to 300 m, rolling beyond, the
			// array graded flat: arrayLayout.ts ARRAY_FLAT), walked within 600 m. South of the site the
			// road's piece of ground lies over it (corridors.ts saroCorridorGround, site x -144..83.66,
			// z 100..900, with the ring sunk under it and a little round it): there only that piece, to
			// z 860 (the road's area takes the drive over at 784.8)
			if (X >= -146 && X <= 98 && Z >= 98 && Z <= 902) return X >= -143.5 && X <= 83 && Z >= 100.5 && Z <= 860;
			return X * X + Z * Z <= 600.0 * 600.0 || (X >= -296 && X <= 276 && Z >= -521 && Z <= 0);
		};
		L.Out = {
			// the control room and the annex on their plinths, the fire exit's stoop (ControlRoom.ts,
			// Annex.ts, Grounds.ts RAISED), the photo lab and the east wing (ServiceYard.ts, Exterior.ts):
			// their walls are no colliders, the zones keep the player to the doors
			{ -6.7, 6.7, -5.9, 5.9 }, { -6.6, 2.6, 5.8, 11.1 }, { -7.75, -6.0, 4.75, 6.65 }, { 12.6, 19.2, -6.0, 1.0 }, { 20.2, 39.0, -5.9, 5.9 },
			// the slabs at floor level, 0.6 m over the ground, their edges and rails held by the zones
			// (ServiceYard.ts): the landing, the east walk, the S-03 apron, the lab path, the pad and its ramp
			// The unrailed truck ramp is entered from its sides too. Its old excluded
			// rectangle left an impassable gap between gRamp and the surrounding ground.
			{ 6.3, 11.0, -0.6, 3.4 }, { 8.0, 11.0, -19.6, -0.6 }, { 11.0, 12.6, -13.4, -8.6 }, { 11.0, 12.6, -1.9, -0.6 }, { 6.6, 13.0, 3.4, 12.4 },
			// the array's chain-link fence at z -20 (Exterior.ts), its gate shut unless the gate's own zone
			// is open (Field.ts); the highway's opening through it as it is drawn
			{ -80, -28.6, -20, -20 }, { -19.4, 60, -20, -20 },
			// the site's ranch fence (Grounds.ts)
			{ -18.6, 46.5, 34.5, 34.5 }, { 46.5, 46.5, -19.9, 34.5 },
			// the highway's right-of-way fences on the road's piece (roadProps.ts fences, road x -21 and 21,
			// drawn from site z 100), open at the motel and at the cattle guard; the ranch's gate is shut
			{ -45, -45, 100, 640 }, { -45, -45, 732, 817 }, { -45, -45, 823, 860 }, { -3, -3, 100, 860 },
			// and the pasture's north fence
			{ -143.5, -45.3, 740, 740 },
		};
		L.Y = [](double X, double Z)
		{
			// groundCover.ts saroFlora's ground, in the site's terms: the road's surface on its piece,
			// SARO's land elsewhere, the verge of the road's stretch south of z 36
			const double Rx = X + S47Geo::SARO_IN_ROAD.X, Rz = Z + S47Geo::SARO_IN_ROAD.Z;
			if (Rz >= -200 && S47Geo::InRect(S47Geo::SARO_PATCH, Rx, Rz)) return S47RoadTerrain::SurfaceY(Rx, Rz);
			double Y = S47GroundCover::SaroLand(X, Z);
			if (Z > 36 && FMath::Abs(Rx) < S47RoadTerrain::HWY.Flat) Y = FMath::Max(Y, S47RoadShape::HLow(Rx, Rz));
			return Y;
		};
		Lands.Add(TEXT("saro"), MoveTemp(L));
	}
	// ---- the road, the diner and Caliche (the diner's area walks it; road terms are world x - 8000) ----
	{
		FLand L;
		L.Leg = TEXT("road");
		L.In = [](double X, double Z)
		{
			// roadTerrain.ts groundGeometry: the desert grid, road x -3000..2300, z -2700..4400, less 50 m.
			// North of z 450 this area shows SARO's stretch with its motel and site as far views (their own
			// area has them), and the pasture's west end the far view of STATION 01 (roadPlaces.ts)
			const double Lx = X - ROAD_ORIGIN.X;
			// Freeform's open land: all of it, to the rim's fence (the same grid, its northern half as well).
			if (S47OpenLand::Live()) return S47OpenLand::InRim(Lx, Z);
			if (Lx < -2950 || Lx > 2250 || Z < 450 || Z > 4350) return false;
			return !(Lx < -560 && Z < 730);
		};
		// the barricades across the old road's mouth, until chapter five sends the truck out on it
		// (roadProps.ts roadClosed: their posts at road x 25.5; the wall behind them at x 30 holds always)
		// (Freeform's open land: the barricades themselves, as one can go round them)
		L.Closed = [this](double X, double Z) { return Road && Road->RoadClosed() && X - ROAD_ORIGIN.X > 24.5 && (!S47OpenLand::Live() || X - ROAD_ORIGIN.X < 27) && Z > 1981.95 && Z < 2017.95; };
		Lands.Add(TEXT("diner"), MoveTemp(L));
	}
	// ---- STATION 01 (station terms are world z - 8000) ----
	{
		FLand L;
		L.Leg = TEXT("station01");
		L.In = [](double X, double Z)
		{
			// Station01.ts terrain: its own land runs 2.8 km out, with the last of the track's ground on it
			// (corridors.ts stationCorridorGround); walked within 600 m of the station (the highway, 630 m
			// off, is not drawn here)
			const double Lz = Z - STATION_ORIGIN.Z;
			if (S47OpenLand::Live())
			{
				const S47Geo::FXZ Across = S47Geo::StationToRoad(X, Lz);
				return S47OpenLand::InStationCore(Across.X, Across.Z, S47OpenLand::HandOverM + 4);
			}
			return X * X + Lz * Lz <= 600.0 * 600.0;
		};
		// the compound's fence (stationLayout.ts STATION_FENCE: posts and wire, no colliders): its zones
		// and the walk gap, chained until chapter three, are the only way in
		L.Out = { { S47Geo::STATION_FENCE.X0, S47Geo::STATION_FENCE.X1, S47Geo::STATION_FENCE.Z0 + STATION_ORIGIN.Z, S47Geo::STATION_FENCE.Z1 + STATION_ORIGIN.Z } };
		// (legs.ts StationDrive.height: the track's ground on its piece, the station's own land elsewhere)
		L.Y = [this](double X, double Z) { const FLegRec* G = Legs.Find(TEXT("station01")); return G ? G->Area->Height(X, Z) : 0.0; };
		Lands.Add(TEXT("station01"), MoveTemp(L));
	}
	// ---- the old road at dawn ----
	{
		FLand L;
		L.Leg = TEXT("roswell");
		L.In = [this](double X, double Z)
		{
			// OldRoad.ts blocked: between the old road's fences (17 m out; the truck keeps 14.5 m), and on
			// the highway by the diner. (Its Blocked notes the highway run into, for chapter six's word to
			// the driver: not for a walk.)
			FS47OldRoad* R = OldRoad();
			if (!R) return false;
			const bool bHit = R->bHitBack;
			const bool bOn = !R->Blocked(X, Z);
			R->bHitBack = bHit;
			return bOn;
		};
		// Caliche at dawn is seen from here, but its buildings hold nothing on this road (OldRoad.ts)
		L.Out = { { ROAD_ORIGIN.X - 42, ROAD_ORIGIN.X + 48, 2017.95, 2300 } };
		L.Y = [this](double X, double Z) { const FS47OldRoad* R = OldRoad(); return R ? R->Height(X, Z) : 0.0; };
		Lands.Add(TEXT("roswell"), MoveTemp(L));
	}
}

double US47World::LandY(double X, double Z)
{
 if (Area == TEXT("saro"))
 {
  if (const auto* L = Legs.Find(Area))
  {
   const auto* Drive = static_cast<const FArrivalSaroDrive*>(L->Area.Get());
   if (Drive && Drive->CountyActive())
   {
    // Keep interior and structural floors, not the synthetic desert height of
    // overlapping web walk zones. The visible access crosses the old apron.
    const double Native = std::numeric_limits<double>::quiet_NaN();
    if (S47SaroSave::InStationAt(M,FVector(X,0.,Z))) return Native;
    if (S47CountyMap::StationStructure(X,Z).IsSet())
     return US47Night::SaroFloorAt(M->Web,X,Z);
    FTransform FuelFrame;
    if (S47CountyMap::FindLayerTransform(M->Web->GetWorld(), S47CountyMap::Fuel, FuelFrame))
    {
     const FVector FuelThree = S47Three::ToThree(FuelFrame.InverseTransformPosition(S47Three::ToUE(X, 0., Z)));
     const double Fx = FuelThree.X, Fz = FuelThree.Z, FuelBaseY = FuelFrame.GetLocation().Z / 100.0;
     if (Fx >= 7965.4 && Fx <= 7983.2 && Fz >= 2065.8 && Fz <= 2088.2)
     {
      double LocalY = Fz < 2077.98 ? 5.446 : 6.158;
      if (Fx >= 7967.15 && Fx <= 7968.50 && Fz >= 2077.65 && Fz <= 2078.95)
      {
       const double U = FMath::Clamp((Fz - 2077.65) / (2078.95 - 2077.65), 0.0, 1.0);
       LocalY = FMath::Lerp(5.446, 6.158, U);
      }
      return FuelBaseY + LocalY;
     }
     if (Fx >= 7962.1 && Fx <= 7965.65 && Fz >= 2074.85 && Fz <= 2077.15 && Fx >= 7964.25)
      return FuelBaseY + 5.446;
    }
    FCountyGround::FSample Ground;
    const bool Found=Drive->County.Sample(X,Z,Ground, M && M->Player ? M->Player->FloorY : -500.);
    if (Found && Ground.bApproach) return Ground.Height;
    if (Drive->StationPaving(X,Z)) return Native;
    return Found ? Ground.Height : Native;
   }
  }
 }
 // The whole exposed ramp uses its slope, including the side strips outside gRamp.
 if(Area==TEXT("saro")&&X>=6.6&&X<=13.0&&Z>=12.4&&Z<=16.7)
  return US47Night::SaroFloorAt(M?M->Web:nullptr,X,Z);
 // Open-land walking precedes the legacy zone floor. Use the same activated native seam.
 double SeamY=0;
 if(Area==TEXT("saro")&&M&&S47SaroSeam::Height(M->Web,X,Z,SeamY))return SeamY;
	const double None = std::numeric_limits<double>::quiet_NaN();
 // (ALDERETE-V2-20261115: with the walker's own floor, so the house's two storeys and its stairs give the one the feet are on)
 if(bFarmMode){const FVector O=Area==TEXT("saro")?FVector(-24,0,300):FVector(8000,0,0);if((Area==TEXT("saro")||Area==TEXT("road")||Area==TEXT("diner"))&&S47FarmWorld::InRoadAccess(X-O.X,Z-O.Z))return S47FarmWorld::FloorRoad(X-O.X,Z-O.Z,M&&M->Player?M->Player->FloorY-O.Y:None);}
	if (Area==TEXT("diner") || Area==TEXT("road"))
	{
		const double Access=S47CalicheAccess::FloorAt(X,Z);
		if (FMath::IsFinite(Access)) return Access;
	}
	if (!bLegsMade || InZone(X, Z)) return None;
	if (Area == TEXT("diner"))
	{
		if (const auto* SaroRec = Legs.Find(TEXT("saro")))
		{
			const auto* Drive = static_cast<const FArrivalSaroDrive*>(SaroRec->Area.Get());
			if (Drive && (Drive->CountyActive() || Drive->County.Scene.IsValid()))
			{
				FCountyGround::FSample Ground;
				return Drive->County.Sample(X, Z, Ground, M && M->Player ? M->Player->FloorY : -500.) ? Ground.Height : None;
			}
		}
	}
	if (Lands.IsEmpty()) MakeLands();
	const FLand* L = Lands.Find(Area);
	return L && L->Y && L->In && L->In(X, Z) ? L->Y(X, Z) : None;
}

bool US47World::InZone(double X, double Z) const
{
	if (!M || !M->Web) return false;
	for (const FS47Rect& B : M->Web->Zones()) if (B.bEnabled && X >= B.MinX && X <= B.MaxX && Z >= B.MinZ && Z <= B.MaxZ) return true;
	return false;
}

bool US47World::OnLand(double X, double Z, const FString& InArea)
{
	// On the area's ground, the player's whole width; not into a building, a raised slab, a fenced
	// compound or across a fence (with a margin wider than a step: their own zones and gates lead in);
	// within the story's limits now; clear of what stands there (the drive leg's posts, poles, rocks,
	// fences and walls; the walk's colliders and the truck hold as ever); and with the area's ground
	// meshes under it (never into the void at an area's edge).
	const FString& A = InArea.IsEmpty() ? Area : InArea;
	if (!M || !M->Player || !bLegsMade) return false;
	if ((A == TEXT("saro") && !S47SaroSave::OnStationGround(X,Z)) || A == TEXT("diner"))
	{
		if (const auto* Rec = Legs.Find(TEXT("saro")))
		{
			const auto* Drive = static_cast<const FArrivalSaroDrive*>(Rec->Area.Get());
			const bool bUseCounty = Drive && (Drive->CountyActive() || (A == TEXT("diner") && Drive->County.Scene.IsValid()));
			if (bUseCounty)
			{
				FCountyGround::FSample Ground;
				if (!Drive->County.Sample(X,Z,Ground,M->Player->FloorY) || Ground.Up < .8) return false;
				if (Drive->County.SiteBlocked(X,Z,Ground.Height,M->Player->Radius,M->Player->bCrouch ? 1.25 : 1.80)) return false;
				const double Radius = M->Player->Radius;
				for (const FVector2D D : {FVector2D(-Radius,-Radius), FVector2D(-Radius,Radius), FVector2D(Radius,-Radius), FVector2D(Radius,Radius)})
				{
					FCountyGround::FSample Side;
					if (!Drive->County.Sample(X+D.X,Z+D.Y,Side,Ground.Height) || Side.Up < .8 || FMath::Abs(Side.Height-Ground.Height) > .301) return false;
				}
				const FLegRec* ObsRec = A == TEXT("saro") ? Rec : Legs.Find(TEXT("road"));
				if (ObsRec && ObsRec->Area.IsValid())
				{
					for (const FS47Obstacle& O : ObsRec->Area->Obstacles)
						if (S47OpenLand::ObstacleHoldsOnFoot(A,O,X,Z,Radius,false,FVector::ZeroVector,M->Web.Get())) return false;
				}
				return true;
			}
		}
	}
	if (Lands.IsEmpty()) MakeLands();
	const FLand* L = Lands.Find(A);
	if (!L || !L->In) return false;
	const double R = M->Player->Radius;
 const FVector FarmOrigin=A==TEXT("saro")?FVector(-24,0,300):FVector(8000,0,0);
 const bool Farm=bFarmMode&&(A==TEXT("saro")||A==TEXT("road")||A==TEXT("diner"))&&S47FarmWorld::InRoadAccess(X-FarmOrigin.X,Z-FarmOrigin.Z);
	for (const FVector2D& D : { FVector2D(0, 0), FVector2D(-R, -R), FVector2D(R, -R), FVector2D(-R, R), FVector2D(R, R) })
	{
		if (!(Farm&&S47FarmWorld::InRoadAccess(X+D.X-FarmOrigin.X,Z+D.Y-FarmOrigin.Z))&&!L->In(X + D.X, Z + D.Y)) return false;
	}
	const double K = R + LAND_KEEP;
	// Freeform's open land: the highway's fences and the pasture's (SARO's list, from site z 100 south) are stepped through, as the road's are.
	const bool bFencesOpen = S47OpenLand::Live() && A == TEXT("saro");
	for (const FS47Box2& B : L->Out) if (!(bFencesOpen && S47PlaylogFix::SiteFenceOpen() && S47PlaylogFix::IsRanchFenceBox(B.MinX, B.MaxX, B.MinZ, B.MaxZ))) if (!(bFencesOpen && B.MinZ >= 100 && (B.MinX == B.MaxX || B.MinZ == B.MaxZ))) if (!(Farm&&A==TEXT("saro")&&B.MinX==-3&&B.MaxX==-3&&FMath::Abs(Z-(S47RoadTerrain::RanchZ(21)+300))<3.0)) if (X > B.MinX - K && X < B.MaxX + K && Z > B.MinZ - K && Z < B.MaxZ + K) return false;
	// CRIT-D254 (s47.drive.SiteFenceWalk): SARO's ranch fence holds the walker as it holds the truck, whatever the lists above did
	if (bFencesOpen && !S47PlaylogFix::SiteFenceOpen() && S47PlaylogFix::SiteFenceWalk())
	{
		if (X > -18.6 - K && X < 46.5 + K && Z > 34.5 - K && Z < 34.5 + K) return false;
		if (X > 46.5 - K && X < 46.5 + K && Z > -19.9 - K && Z < 34.5 + K) return false;
	}
	if (L->Closed && L->Closed(X, Z)) return false;
	// Freeform's hills stop where they turn steep (S47Relief, table from build_range.py; SARO's and the station's walks have none in them).
	// One who already stands inside one, an old save on what was open land, walks out.
	if (A == TEXT("diner") && S47Relief::HillStops(X - ROAD_ORIGIN.X, Z, R) && !S47Relief::HillStops(M->Player->MoveFrom.X - ROAD_ORIGIN.X, M->Player->MoveFrom.Z, R)) return false;
	if (const FLegRec* G = Legs.Find(L->Leg))
	{
		for (const FS47Obstacle& O : G->Area->Obstacles) if (S47OpenLand::ObstacleHoldsOnFoot(A, O, X, Z, R, Farm, FarmOrigin, M->Web.Get())) return false;
	}
	return GroundUnder(A, *L, X, Z);
}

bool S47OpenLand::ObstacleHoldsOnFoot(const FString& A, const FS47Obstacle& O, double X, double Z, double R, bool Farm, const FVector& FarmOrigin, const AS47Web* Web)
{
	// Grid construction checks every obstacle for each cell. Only overlapping boxes need the walking exceptions.
	if (O.bCircle) return FMath::Square(X - O.X) + FMath::Square(Z - O.Z) < FMath::Square(O.R + R);
	if (!(X > O.MinX - R && X < O.MaxX + R && Z > O.MinZ - R && Z < O.MaxZ + R)) return false;
	// SARO-GEN-RAMP-20261109: the truck ramp's open sides hold the truck, not one on foot (S47OpenLand::TruckRampSide).
	if (A == TEXT("saro") && S47OpenLand::TruckRampSide(O.MinX, O.MaxX, O.MinZ, O.MaxZ)) return false;
	// SCHOOL-V2 (Tom, d60: "en usynlig vegg rundt hele skolen"): a standing model's pad and yard hold the truck, not one on foot.
	if ((A == TEXT("road") || A == TEXT("diner")) && S47TownSites::WalkOver(O.MinX, O.MaxX, O.MinZ, O.MaxZ, Web)) return false;
	// Tom d98 («Man kan ikke gå inn i line shack»): the line shack's footprint holds the truck; on foot its walls, furniture and shut
	// doorway are walk boxes of their own (S47LandLineShack::WalkBoxes).
	if ((A == TEXT("road") || A == TEXT("diner")) && S47LandLineShack::WalkOver(O.MinX, O.MaxX, O.MinZ, O.MaxZ)) return false;
	// ALDERETE-V2-20261115: the farmhouse's whole footprint holds the truck; on foot in SARO its storeys' walls hold (FS47FarmHouseDoors).
	if (Farm && A == TEXT("saro") && S47FarmHouseV2::WalkOver(O.MinX - FarmOrigin.X, O.MaxX - FarmOrigin.X, O.MinZ - FarmOrigin.Z, O.MaxZ - FarmOrigin.Z)) return false;
	return true;
}

bool US47World::GroundUnder(const FString& InArea, const FLand& L, double X, double Z)
{
	// a ray down through each corner of the player's width onto the ground's height there, found once
	// per half-metre cell (the meshes stand still): none, and it is the edge of the world
	const FLegRec* G = Legs.Find(L.Leg);
	UWorld* W = M && M->Web ? M->Web->GetWorld() : nullptr;
	if (!G || !W || !M->Player) return false;
	TMap<FIntPoint, bool>& Cells = Under.FindOrAdd(InArea);
	const double R = M->Player->Radius;
	for (const FVector2D& D : { FVector2D(-R, -R), FVector2D(R, -R), FVector2D(-R, R), FVector2D(R, R) })
	{
		const FIntPoint C(FMath::FloorToInt((X + D.X) * 2), FMath::FloorToInt((Z + D.Y) * 2));
		if (const bool* Have = Cells.Find(C)) { if (!*Have) return false; continue; }
		const double Cx = (C.X + 0.5) / 2, Cz = (C.Y + 0.5) / 2;
  const FVector O=InArea==TEXT("saro")?FVector(-24,0,300):FVector(8000,0,0);
  const bool Farm=bFarmMode&&(InArea==TEXT("saro")||InArea==TEXT("road")||InArea==TEXT("diner"))&&S47FarmWorld::InRoadAccess(Cx-O.X,Cz-O.Z);
  const double H=Farm?S47FarmWorld::FloorRoad(Cx-O.X,Cz-O.Z):L.Y?L.Y(Cx,Cz):G->Area->Height(Cx,Cz);
		FHitResult Hit;
		const FCollisionQueryParams Q(SCENE_QUERY_STAT(S47Land), true);
		const bool bHit = W->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(Cx, H + 3, Cz)), S47Three::ToUE(FVector(Cx, H - 6, Cz)), ECC_Visibility, Q);
		Cells.Add(C, bHit);
		if (!bHit) return false;
	}
	return true;
}

void US47World::DriveOnOldRoad()
{
	// back in the truck left on the old road: the drive goes on from where it stands (DriveOldRoad's
	// trip, without its start: the clock and chapter six's road are as they were)
	FS47TripOpts O;
	O.Leg = TEXT("roswell");
	StartTrip(TEXT("roswell"), TEXT("roswell"), O);
}

bool US47World::OwnsTruck(const FS47Truck* T) const
{
	if (!T) return false;
	if (T == SaroTruckP.Get() || T == TruckP.Get() || T == ParkedP.Get() || T == OldTruckP.Get()) return true;
	for (const TPair<FString, FLegRec>& L : Legs) if (L.Value.Truck == T) return true;
	return false;
}

FS47Truck* US47World::TruckHere() const
{
	if (Area == TEXT("roswell") || Leg == TEXT("roswell")) return nullptr;
	if (bDriving) { const FLegRec* L = Leg.IsEmpty() ? nullptr : Legs.Find(Leg); return L ? L->Truck : nullptr; }
	const FString& At = TruckAt;
	if ((At == TEXT("saro") || At == TEXT("motel")) && Area == TEXT("saro")) return SaroTruckP.Get();
	if (At == TEXT("station01") && Area == TEXT("station01")) return ParkedP.Get();
	if (At == TEXT("diner") && (Area == TEXT("diner") || Area == TEXT("road"))) return TruckP.Get();
	return nullptr;
}

// ---------- getting out wherever the truck is stopped (Tom, 16 and 19 October) ----------

FString US47World::PlaceOfLeg(const FString& Id) const
{
	// (the old road: its own truck is left where it stands, Tom 22 October 2026)
	return Id == TEXT("saro") || Id == TEXT("station01") || Id == TEXT("roswell") ? Id : Id == TEXT("road") ? FString(TEXT("diner")) : FString();
}

bool US47World::AtDiner(const FVector& Q) const
{
	// by the diner's lot (within 6 m) or on Caliche's street (Town.inTown: its walk zones)
	if (M && M->Web)
	{
		for (const FString& P : M->Web->PathsUnder(TEXT("world.town.zones[")))
		{
			const FS47Area Z = M->Web->Rect(P);
			if (Z.Contains(Q.X, Q.Z)) return true;
		}
	}
	const FS47Box2& B = DinerPark;
	return bLegsMade && Q.X > B.MinX - 6 && Q.X < B.MaxX + 6 && Q.Z > B.MinZ - 6 && Q.Z < B.MaxZ + 6;
}

bool US47World::TruckOnLot() const
{
	const FS47Truck* T = TruckAt.IsEmpty() ? nullptr : TruckOf(TruckAt);
	const TOptional<FS47Box2> B = TruckAt.IsEmpty() ? TOptional<FS47Box2>() : ParkBox(TruckAt);
	if (!T || !B) return false;
	if (bCommuteVehicle && TruckAt==TEXT("saro")) return S47ArrivalArea::Fits(T->Position,T->Rotation.Y);
	const FVector& Q = T->Position;
	return Q.X > B->MinX - 2 && Q.X < B->MaxX + 2 && Q.Z > B->MinZ - 2 && Q.Z < B->MaxZ + 2;
}

bool US47World::CanGetOut(bool bDead) const
{
	const FString& Id = Leg;
	if (!bDriving || bBusy || Id.IsEmpty() || !Trip || Trip->bFree || (Trouble.WantsKey() && !bDead)) return false;
	// (chapter six has the truck: its pedals in THE EVENT, its camera after it)
	if (OldControl) return false;
	const FLegRec* L = Legs.Find(Id);
	const FString Place = PlaceOfLeg(Id);
	if (!L || Place.IsEmpty() || FMath::Abs(L->Drive->Speed) > 0.6) return false;
	// Out wherever it is stopped (Tom 22 October 2026). The web version asks here for walk zones by
	// a door (World.walkOf: SARO's ground, STATION 01's, the diner's and Caliche's, the road's stops)
	// and keeps the player in the cab elsewhere; Park gives the ground round the truck there.
	return true;
}

bool US47World::GetOutHere(bool bDead)
{
	if (!CanGetOut(bDead)) return false;
	const FVector Q = Legs[Leg].Drive->Pos;
	const FString Place = Leg == TEXT("saro") && InBox(ParkBox(TEXT("motel")), Q) ? FString(TEXT("motel")) : PlaceOfLeg(Leg);
	UE_LOG(LogS47World, Display, TEXT("S47: getting out, leg %s at %.1f %.1f"), *Leg, Q.X, Q.Z);
	// (the diner's area is always there: no building it first behind the black)
	Park(Place);
	return true;
}

// The autopilot (tests, the developer menu): along the way to the next area, or to where the
// truck is left. Pure pursuit, slowed in time for the bends ahead; when the way lies behind, a
// turn in three points (forward on full lock, back on the other lock when it can go no further,
// and so on until it faces the way). Dt: the step (the stall timer of the turn); 0 to only look.
FS47DriveIn US47World::AutoInput(double Dt)
{
	FS47DriveIn In;
	FLegRec* L = Legs.Find(Leg);
	if (!L) return In;
	FS47DriveController& D = *L->Drive;
	const FString& Id = Leg;
	FString Next;
	if (Trip && !Trip->To.IsEmpty()) { if (S47Legs::LegOf(Trip->To) == Id) Next = TEXT("park"); else { const TArray<FString> B = S47Legs::LegsBetween(Id, Trip->To); Next = B.IsValidIndex(1) ? B[1] : FString(); } }
	const FString RoadTo = Next == TEXT("park") ? Trip->To : Next;
	// to the motel's lot: from the north, or from the south once past it
	const FString Key = Next == TEXT("park") && Trip->To == TEXT("motel") ? (D.Pos.Z > S47Geo::MOTEL_RECT().MinZ + 20 ? FString(TEXT("motelS")) : FString(TEXT("motel"))) : Next;
	const TArray<FVector>* Route = nullptr;
	if (!Key.IsEmpty()) Route = Id == TEXT("road") ? &S47Legs::RoadRoute(RoadTo, D.Pos.Z - ROAD_ORIGIN.Z) : L->Area->Routes.Find(Key);
	const bool Visitor = bCommuteVehicle && Id==TEXT("saro") && Next==TEXT("park") && Trip->To==TEXT("saro");
	// Personal arrival turns off before the ramp. Service routes remain unchanged.
	static const TArray<FVector> VisitorRoute={FVector(-22.2,-.62,60),FVector(-22.2,-.62,32),FVector(-20,-.62,26),FVector(-16.8,-.62,24),FVector(-13,-.62,22),FVector(-12.8,-.62,18),S47ArrivalArea::Park()};
	if (Visitor) Route=&VisitorRoute;
	// JOURNEY-GARAGE-20261117: a new game's Jeep stands in the east wing's garage (US47Flow::StartGame, 35.4 -0.4, facing the roll-up
	// door). The road route starts on the old pad (9, 9); aimed at from the garage, the autopilot turned into the wing's wall (eastwing:g1/g2).
	// Out through the door (x 33.2..37.6), up the apron on the corridor's middle, a 6 m turn into the access lane and west along it on
	// z 20.5 (the line the self-test "access road drives continuously east" drives), onto the route's own junction arc. Only the autopilot
	// and the test input come here (Frame); a hand-driven trip never reads a route.
	static TArray<FVector> GarageOut;
	if (Route && Id == TEXT("saro") && Key == TEXT("road") && !Visitor && D.Pos.X > 14. && D.Pos.X < 40. && D.Pos.Z > -6. && D.Pos.Z < 23.)
	{
		// built afresh for each trip (and whenever the route it continues on is another one), never a tail left from an earlier trip
		static int32 GarageTrip = -1; static const TArray<FVector>* GarageFrom = nullptr;
		const int32 ThisTrip = Trip ? Trip->N : -1;
		if (GarageOut.IsEmpty() || GarageTrip != ThisTrip || GarageFrom != Route)
		{
			GarageOut.Reset(); GarageTrip = ThisTrip; GarageFrom = Route;
			for (const FVector2D& P : { FVector2D(35.4, 1.), FVector2D(35.4, 5.5), FVector2D(35.4, 9.5), FVector2D(35.4, 14.5), FVector2D(35.2, 16.05),
				FVector2D(34.6, 17.5), FVector2D(33.64, 18.74), FVector2D(32.4, 19.7), FVector2D(30.95, 20.3), FVector2D(29.4, 20.5), FVector2D(25., 20.5),
				FVector2D(20., 20.5), FVector2D(15., 20.5) })
				GarageOut.Add(FVector(P.X, P.Y > 6. ? -.576 : 0., P.Y));
			for (int32 I = 0; I < Route->Num(); ++I) if ((*Route)[I].Z > 19.5 && (*Route)[I].X < 14.) { for (int32 J2 = I; J2 < Route->Num(); ++J2) GarageOut.Add((*Route)[J2]); break; }
		}
		// Once a trip: the least room beside the truck (half width 1.05 m) along the way out, from the obstacles the truck meets now.
		static int32 GarageChecked = -1;
		if (Trip && GarageChecked != Trip->N)
		{
			GarageChecked = Trip->N;
			double Least = TNumericLimits<double>::Max(); int32 Which = INDEX_NONE; FVector Where = FVector::ZeroVector;
			for (int32 S = 0; S + 1 < GarageOut.Num() && GarageOut[S].X > 14.; ++S)
				for (int32 Step = 0; Step < 10; ++Step)
				{
					const FVector P = FMath::Lerp(GarageOut[S], GarageOut[S + 1], Step / 10.);
					for (int32 O = 0; O < L->Area->Obstacles.Num(); ++O)
					{
						const FS47Obstacle& B = L->Area->Obstacles[O];
						const double Gap = B.bCircle ? FVector2D::Distance(FVector2D(P.X, P.Z), FVector2D(B.X, B.Z)) - B.R
							: FVector2D(FMath::Max3(B.MinX - P.X, 0., P.X - B.MaxX), FMath::Max3(B.MinZ - P.Z, 0., P.Z - B.MaxZ)).Size();
						if (Gap - 1.05 < Least) { Least = Gap - 1.05; Which = O; Where = P; }
					}
				}
			if (Which != INDEX_NONE)
			{
				const FS47Obstacle& B = L->Area->Obstacles[Which];
				UE_LOG(LogS47World, Display, TEXT("S47: autopilot garage exit: least room beside the truck %.2f m at %.1f %.1f, obstacle %d (%s)%s"), Least, Where.X, Where.Z, Which,
					*(B.bCircle ? FString::Printf(TEXT("circle r %.2f at %.1f %.1f"), B.R, B.X, B.Z) : FString::Printf(TEXT("box x %.2f..%.2f z %.2f..%.2f"), B.MinX, B.MaxX, B.MinZ, B.MaxZ)),
					Least < 1.1 ? TEXT("; TOO TIGHT (the 4.4 m roll-up door itself leaves 1.15 m a side)") : TEXT(""));
			}
		}
		Route = &GarageOut;
	}
	if (!Route || !Route->Num()) { In.Throttle = D.Speed > 0.2 ? -0.6 : 0; return In; }
	const TArray<FVector>& R = *Route;
	int32 K = 0;
	double Best = TNumericLimits<double>::Max();
	for (int32 i = 0; i < R.Num(); ++i) { const double Dd = FVector::DistSquared(R[i], D.Pos); if (Dd < Best) { Best = Dd; K = i; } }
	const double Sp = FMath::Abs(D.Speed), Look = FMath::Clamp(3.5 + Sp * 0.7, 4.0, 16.0);
	int32 J = K;
	while (J < R.Num() - 1 && FVector::Dist(R[J], D.Pos) < Look) J++;
	const FVector& Tg = R[J];
	double Err = FMath::Atan2(-(Tg.X - D.Pos.X), -(Tg.Z - D.Pos.Z)) - D.Heading;
	Err = FMath::Atan2(FMath::Sin(Err), FMath::Cos(Err));
	FAuto& A = Auto;
	// ---------- stuck against something: back off a little, then on ----------
	if (A.Back > 0)
	{
		A.Back -= Dt;
		if (!D.Reversing()) { In.Throttle = -1; return In; }
		In.Steer = Err > 0 ? 0.6 : -0.6; In.Throttle = Sp < 1.2 ? -0.6 : 0;
		return In;
	}
	// ---------- turning round ----------
	if (FMath::Abs(Err) > 0.9 || A.bRev)
	{
		const double Want = A.bRev ? -1 : 1;
		const bool bMoving = D.Reversing() == A.bRev && Sp > 0.25;
		A.Stall = bMoving ? 0 : A.Stall + Dt;
		if (A.bRev && (FMath::Abs(Err) < 0.6 || A.Stall > 1.2)) { A.bRev = false; A.Stall = 0; }
		else if (!A.bRev && A.Stall > 1.2 && FMath::Abs(Err) > 0.9) { A.bRev = true; A.Stall = 0; }
		const double Lock = Err > 0 ? 1 : -1;
		if (A.bRev) { In.Steer = Lock; In.Throttle = D.Reversing() ? (Sp < 1.8 ? -0.7 : 0) : -1; return In; }
		if (D.Reversing()) { In.Steer = -Lock; In.Throttle = 1; return In; }
		In.Steer = -Lock; In.Throttle = FMath::Clamp((2 * Want - D.Speed) * 0.6, -1.0, 0.7);
		return In;
	}
	A.Stall = 0;
	if (D.Reversing()) { In.Throttle = 1; return In; }
	// ---------- along the way: the speed each bend ahead allows, braked to in time ----------
	double V = FMath::Min(Autopilot.Get(15), D.Surface.Top * 0.7);
	double Dist = FVector::Dist(R[K], D.Pos);
	for (int32 i = K; i < R.Num() - 2 && Dist < 90; ++i)
	{
		const FVector& P0 = R[i];
		const FVector& P1 = R[i + 1];
		const FVector& P2 = R[i + 2];
		const double H1 = FMath::Atan2(P1.X - P0.X, P1.Z - P0.Z), H2 = FMath::Atan2(P2.X - P1.X, P2.Z - P1.Z);
		const double Bend = FMath::Abs(FMath::Atan2(FMath::Sin(H2 - H1), FMath::Cos(H2 - H1)));
		const double Curv = Bend / FMath::Max((FVector::Dist(P1, P0) + FVector::Dist(P2, P1)) / 2, 0.5);
		const double Vb = FMath::Sqrt(2.2 / FMath::Max(Curv, 1e-4));       // about 2.2 m/s² sideways
		V = FMath::Min(V, FMath::Sqrt(Vb * Vb + 2 * 2.5 * Dist));          // braking at 2.5 m/s²
		Dist += FVector::Dist(P1, P0);
	}
	const double End = Next == TEXT("park") ? FVector::Dist(R.Last(), D.Pos) : TNumericLimits<double>::Max();
	const double StopDistance = Visitor ? .12 : 2.2;
	V = FMath::Min(V, FMath::Max(0.0, (End - StopDistance) * 0.6)) * FMath::Clamp(1.15 - FMath::Abs(Err) * 1.4, 0.3, 1.0);
	if (End < StopDistance) V = 0;
	// wanting to go but not going (a post, a kerb): back off for a moment
	A.Stuck = V > 0.8 && Sp < 0.15 ? A.Stuck + Dt : 0;
	if (A.Stuck > 1.5) { A.Stuck = 0; A.Back = 1.4; }
	// pure pursuit: the curvature that reaches the aim point, turned into the wheel the truck has
	// at this speed on this ground (the same lock as the physics, Drive.ts)
	const double Kappa = 2 * FMath::Sin(Err) / Look;
	In.Steer = D.SteerFor(-Kappa);
	In.Throttle = FMath::Clamp((V - D.Speed) * 0.5, -1.0, 1.0);
	return In;
}

void US47World::StartEngine()
{
	if (!M || !M->Audio) return;
	if (!Engine) Engine = MakeUnique<FS47EngineSound>(M->Audio.Get());
	// the keys, left in it, jingle as it is turned (the start's recording is quiet at its head)
	if (!Engine->On()) { FS47Sound S; S.Gain = 0.6f; M->Audio->Sfx(M->Audio->Or(TEXT("keys")), S); }
	Engine->Start();
}

void US47World::StopDriving()
{
	EndIdle();
	const FString Id = Leg;
	FLegRec* L = Id.IsEmpty() ? nullptr : Legs.Find(Id);
	Trouble.Reset(L ? L->Truck : nullptr, L ? L->Drive.Get() : nullptr);
	bDriving = false;
	OldControl.Reset();
	if (Engine) Engine->Stop();
	if (L) { L->Truck->SetDriving(false); L->Truck->SetHeadlights(false); }
	if (Trip)
	{
		for (const FHome& H : TrucksHome) { H.T->SetPose(FVector(H.X, H.Y, H.Z), FVector(H.P, H.H, H.R)); H.T->SetDriving(false); }
		TruckAt = Trip->Home;
	}
	Leg.Reset(); Trip.Reset(); Autopilot.Reset();
	for (const TCHAR* P : TRUCKS) ParkAt(P);
	SetGround(TruckAt);
	Free.Reset(); FreeBack.Reset();
}

TOptional<double> US47World::TripSecs() const
{
	if (!bDriving || !Trip || Trip->bFree) return {};
	return Trip->Secs;
}

double US47World::DrivingSpeed() const
{
	const FLegRec* L = bDriving && !Leg.IsEmpty() ? Legs.Find(Leg) : nullptr;
	return L ? L->Drive->Speed : 0;
}

S47J::FObj US47World::TruckSave() const
{
	const FString At = Trip ? Trip->Home : TruckAt;
	const FS47Truck* T = At.IsEmpty() ? nullptr : TruckOf(At);
	if (At.IsEmpty() || !T) return nullptr;
	const FHome* Home = Trip ? TrucksHome.FindByPredicate([T](const FHome& H) { return H.T == T; }) : nullptr;
	S47J::FObj Pose = S47J::New();
	S47J::Set(Pose, TEXT("at"), At);
	S47J::Set(Pose, TEXT("x"), Home ? Home->X : T->Position.X);
	S47J::Set(Pose, TEXT("y"), Home ? Home->Y : T->Position.Y);
	S47J::Set(Pose, TEXT("z"), Home ? Home->Z : T->Position.Z);
	S47J::Set(Pose, TEXT("h"), Home ? Home->H : T->Rotation.Y);
	S47J::Set(Pose, TEXT("p"), Home ? Home->P : T->Rotation.X);
	S47J::Set(Pose, TEXT("r"), Home ? Home->R : T->Rotation.Z);
	S47J::FObj O = S47J::New();
	S47J::Set(O, TEXT("at"), At);
	S47J::Set(O, TEXT("area"), AreaOf(At));
	S47J::Set(O, TEXT("pose"), Pose);
	return O;
}

void US47World::PlaceTruck(const FString& At, const S47J::FObj& Pose)
{
	EnsureLegs();
	StopDriving();
	TruckAt = At;
	auto Put = [this](FS47Truck* T, double X, double Z, double H, double Y)
	{
		if (!T) return;
		// Canonical lots are level. The commute's last suspension pitch/roll belongs
		// to that road pose, not to SARO 07 waiting on its original concrete pad.
		T->SetParkPose(FVector(X, Y, Z), H);
		T->SetPersonalVehicle(bCommuteVehicle && (T == SaroTruckP.Get() || T == TruckP.Get() || T == ParkedP.Get()));
	};
	// YARD.truck: on its pad by the service yard
	const S47Geo::FAt& MA = S47Geo::MOTEL_AT();
	// on the motel's lot, nosed in towards the office
	if (At == TEXT("motel")) Put(SaroTruckP.Get(), -35.3 + MA.X, 9.5 + MA.Z, UE_DOUBLE_PI / 2, MA.Y);
	else Put(SaroTruckP.Get(), 8.9, 8.0, UE_DOUBLE_PI, 0);
	// the station's truck anchor (Station01 anchors.truck: STATION_TRUCK at its origin)
	Put(ParkedP.Get(), S47Geo::STATION_TRUCK.X + STATION_ORIGIN.X, S47Geo::STATION_TRUCK.Z + STATION_ORIGIN.Z, S47Geo::STATION_TRUCK.Heading, 0);
	// at the diner it is the road's truck that stands on the lot (Diner anchors.truckPark)
	const FVector DO = DINER_ORIGIN();
	if (At == TEXT("diner")) Put(TruckP.Get(), DO.X + 9, DO.Z + 6, 0, DO.Y);
	// a save from 18 October 2026 on knows the very spot: only for the place it is at, and only
	// within reach of that place (the areas lie kilometres apart), or it goes on the place as before
	FS47Truck* T = TruckOf(At);
	auto Ok = [&Pose](const TCHAR* K) { double V = 0; return Pose.IsValid() && Pose->TryGetNumberField(K, V) && FMath::IsFinite(V); };
	if (T && Pose.IsValid() && S47J::Str(Pose, TEXT("at")) == At && Ok(TEXT("x")) && Ok(TEXT("y")) && Ok(TEXT("z")) && Ok(TEXT("h"))
		// (Freeform's open land reaches past that from the diner: 5.6 km to the rim's far corner, and still less than to the next area)
		&& FMath::Sqrt(FMath::Square(S47J::Num(Pose, TEXT("x")) - T->Position.X) + FMath::Square(S47J::Num(Pose, TEXT("z")) - T->Position.Z)) < (At == TEXT("diner") && M && M->IsFreeform() && !S47OpenLand::Off() ? 6000 : 2600))
	{
		T->SetPose(FVector(S47J::Num(Pose, TEXT("x")), S47J::Num(Pose, TEXT("y")), S47J::Num(Pose, TEXT("z"))),
			FVector(Ok(TEXT("p")) ? S47J::Num(Pose, TEXT("p")) : 0, S47J::Num(Pose, TEXT("h")), Ok(TEXT("r")) ? S47J::Num(Pose, TEXT("r")) : 0));
		// Repair old opening saves: the flat original pad cannot inherit ramp tilt.
		if (At == TEXT("saro") && T->Position.Equals(FVector(8.9, 0, 8), 0.01))
			T->SetParkPose(T->Position, T->Rotation.Y);
	}
	for (const TCHAR* P : TRUCKS) ParkAt(P);
	// TOW-SHOW-20261109 (Tom: towed home to SARO, the truck was not there, only its "Drive" in the air): the county tow entered SARO's
	// area while the truck still stood on the road and only then put it on its pad, and the trucks were shown only on entering.
	ShowTrucks();
	// (a save made on foot by the truck left somewhere with no walk of its own: the ground round it again)
	SetGround(At);
}

void US47World::ShowTrucks()
{
	if (!SaroTruckP || !TruckP || !ParkedP || !OldTruckP) return;
	auto Here = [this](const TCHAR* Id) { return Area == Id && (TruckAt == Id || Leg == Id); };
	// (on the motel's lot it is SARO's truck too, in SARO's area)
	SaroTruckP->Group.SetVisible(Here(TEXT("saro")) || (Area == TEXT("saro") && TruckAt == TEXT("motel")));
	const bool bOnRoad = Area == TEXT("road") || Area == TEXT("diner");
	TruckP->Group.SetVisible(bOnRoad && (Leg == TEXT("road") || TruckAt == TEXT("diner")));
	ParkedP->Group.SetVisible(Here(TEXT("station01")));
	OldTruckP->Group.SetVisible(Area == TEXT("roswell"));
	if (bCommuteVehicle) { SaroTruckP->Group.SetVisible(false); TruckP->Group.SetVisible(false); ParkedP->Group.SetVisible(false); }
}

S47J::FObj US47World::OdoSave() const
{
	S47J::FObj O = S47J::New();
	S47J::Set(O, TEXT("m"), double(FMath::RoundToDouble(OdoM)));
	S47J::Set(O, TEXT("x"), FMath::RoundToDouble(OdoX * 1000) / 1000);
	if (OdoAtSaro) S47J::Set(O, TEXT("s"), FMath::RoundToDouble(*OdoAtSaro * 1000) / 1000);
	return O;
}

void US47World::OdoRestore(const S47J::FObj& O)
{
	auto N = [&O](const TCHAR* K) { double V = 0; return O.IsValid() && O->TryGetNumberField(K, V) && FMath::IsFinite(V) && V >= 0 ? V : 0.0; };
	OdoM = N(TEXT("m")); OdoX = N(TEXT("x"));
	double S = 0;
	if (O.IsValid() && O->TryGetNumberField(TEXT("s"), S) && FMath::IsFinite(S)) OdoAtSaro = S; else OdoAtSaro.Reset();
	EnsureLegs();
	for (FS47Truck* T : { SaroTruckP.Get(), TruckP.Get(), ParkedP.Get(), OldTruckP.Get() }) if (T) T->SetOdometer(Odometer());
}

bool US47World::Indoors(const FVector& P) const
{
	if (!M || !M->Web) return false;
	if (Area == TEXT("room6")) return P.Z < -8000.0 + 3.0;  // ROOM6_ORIGIN.z + 3: in the room, not on the walk outside
	if (Area == TEXT("diner"))
	{
		for (const FS47Rect& Z : M->Web->Zones())
		{
			if ((Z.Id == TEXT("inside") || Z.Id == TEXT("phone")) && P.X >= Z.MinX && P.X <= Z.MaxX && P.Z >= Z.MinZ && P.Z <= Z.MaxZ) return true;
		}
		return false;
	}
	if (Area != TEXT("station01")) return false;
	return M->Web->Rect(TEXT("world.site.hutBounds")).Contains(P);
}

bool US47World::MoveDriven(double X, double Z, double Heading)
{
	// World.moveDriven
	FLegRec* L = Leg.IsEmpty() ? nullptr : Legs.Find(Leg);
	if (!bDriving || !L || !Trip) return false;
	L->Drive->Place(FVector(X, 0, Z), Heading);
	L->Drive->bEngine = false;
	if (Engine) Engine->Still();
	const FS47Truck& G = *L->Truck;
	for (FHome& H : TrucksHome) if (H.T == L->Truck) { H.X = G.Position.X; H.Y = G.Position.Y; H.Z = G.Position.Z; H.H = G.Rotation.Y; H.P = G.Rotation.X; H.R = G.Rotation.Z; }
	const FString Place = PlaceOfLeg(Leg);
	if (!Place.IsEmpty()) Trip->Home = Place;
	Trip->StartPos = G.Position; Trip->bLeft = true;
	if (const TOptional<FVector> V = DoorSpot(G, Leg)) this->Place(V->X, V->Z, Heading);
	return true;
}

bool US47World::MoveParked(double X, double Z, double Heading, double Y)
{
	// World.moveParked
	FS47Truck* T = SaroTruckP.Get();
	if (bDriving || !T || (TruckAt != TEXT("saro") && TruckAt != TEXT("motel"))) return false;
	T->SetPose(FVector(X, Y, Z), FVector(0, Heading, 0));
	TruckAt = TEXT("saro");
	ParkAt(TEXT("saro"));
	SetGround(TruckAt);
	return true;
}

void US47World::AddMiles(double Miles)
{
	OdoX += Miles;
	if (FS47Truck* T = TruckHere()) T->SetOdometer(Odometer());
}

// ---------- free drive (the developer menu): the truck on a road, any time, no story ----------

void US47World::FreeDrive(const FString& Which)
{
	if (bBusy || !M || !M->Player) return;
	EnsureLegs();
	const FFreeBack Back = FreeBack ? *FreeBack : FFreeBack{ Area, M->Player->Pos.X, M->Player->Pos.Z, M->Player->Yaw, M->Player->Pitch };
	if (bDriving) StopDriving();
	FreeBack = Back;
	const bool bRoad = Which == TEXT("road");
	FS47TripOpts O;
	if (bRoad && Road) { O.AtPos = Road->Start.Pos; O.AtHeading = Road->Start.Heading; }
	else if (FS47OldRoad* R = OldRoad()) { O.AtPos = R->Start.Pos; O.AtHeading = R->Start.Heading; R->bHitBack = false; }
	O.bFree = true;
	O.Legs = bRoad ? TArray<FString>{ TEXT("saro"), TEXT("road"), TEXT("station01") } : TArray<FString>{ TEXT("roswell") };
	O.OnStart = [this, Which, Back]
	{
		Free = Which == TEXT("road") ? Which : FString(TEXT("oldroad")); FreeBack = Back;
		Toast(TEXT("Free drive. The developer menu takes you back."), 3.5f);
	};
	StartTrip(bRoad ? FString(TEXT("road")) : FString(TEXT("roswell")), FString(), O);
}

// ---------- in the cab ----------

bool US47World::RadioAimed() const
{
	// main.ts radioAimed: a ray from the view's centre to the radio's faceplate, 1.6 m at most
	const FS47Truck* T = bDriving ? TruckHere() : nullptr;
	if (!T || !bHaveView) return false;
	const FQuat Q = S47Three::Euler(LastView.Pitch, LastView.Yaw, LastView.Roll, TEXT("YXZ"));
	return T->RadioHit(LastView.Eye, Q.RotateVector(FVector(0, 0, -1)), 1.6);
}

bool US47World::IgnitionAimed() const
{
	// CAB-CLICK-20261117 (Tom, d98: «tenningen må også kunne brukes med museklikk»): as RadioAimed, on the key
	// (review 17 Nov: not while the cab holds the player at the wheel, keeps him in it, or chapter six has the truck)
	if (OldControl || (CabStay && CabStay()) || (CabHeld && CabHeld())) return false;
	const FS47Truck* T = bDriving ? TruckHere() : nullptr;
	if (!T || !bHaveView) return false;
	const FQuat Q = S47Three::Euler(LastView.Pitch, LastView.Yaw, LastView.Roll, TEXT("YXZ"));
	return T->IgnitionHit(LastView.Eye, Q.RotateVector(FVector(0, 0, -1)), 1.6);
}

bool US47World::CbAimed() const
{
	const FS47Truck* T = bDriving ? TruckHere() : nullptr;
	if (!T || !bHaveView || !T->HasCbSet()) return false;
	const FQuat Q = S47Three::Euler(LastView.Pitch, LastView.Yaw, LastView.Roll, TEXT("YXZ"));
	return T->CbHit(LastView.Eye, Q.RotateVector(FVector(0, 0, -1)), 1.6);
}

bool US47World::CabAimReady() const
{
	if (!M || !bDriving || (M->Story && M->Story->IsCinematic())) return false;
	if (Trouble.WantsKey() && !(CabHeld && CabHeld())) return false; // (the prompt's bKey: Use turns the key wherever one looks)
	return (OnRadio && RadioAimed()) || IgnitionAimed() || CbAimed();
}

bool US47World::EngineOn() const
{
	const FLegRec* L = Leg.IsEmpty() ? nullptr : Legs.Find(Leg);
	return L && L->Drive && L->Drive->bEngine;
}

bool US47World::CabUse()
{
	// main.ts useCurrent, in the truck: Use turns the key when the engine has died and waits for
	// it, uses the radio when it is looked at, or gets out where the truck stands when it is stopped
	if (!M || !bDriving || M->ModalOpen() || (M->Story && M->Story->IsCinematic())) return false;
	if (OnCabUse && OnCabUse()) return true;
	if (S47DreadArray::DeadKey(M)) return true; // DREAD-ARRAY-20261202: the truck pulse holds the key: a dead click, not out of the cab
	if (Trouble.TurnKey()) return true;
	// TRUCK-SWITCHES-20261118: a click on the faceplate turns the radio on or off (R still steps the dial)
	if (OnRadio && RadioAimed()) { if (OnRadioPower) OnRadioPower(); else OnRadio(); return true; }
	// CAB-CLICK-20261117: a click (or Use) on the key turns it, as the ignition key does
	if (IgnitionAimed()) return CabIgnition();
	// CB-IN-CAB-20261117 / TRUCK-SWITCHES-20261118: the CB set under the dash, on 19: a click turns it on or off
	if (CbAimed()) return CabCb();
	// (not out in the middle of the truck's count on B, nor by Use in its warning on B: main.ts useCurrent)
	if (CabStay && CabStay()) return true;
	CabGetOut();
	return true;
}

bool US47World::CabCb()
{
	if (!M || !bDriving || M->ModalOpen() || (M->Story && M->Story->IsCinematic())) return false;
	bCbOn = !bCbOn;
	// a call on the set goes with it; its caller tries again later (CbAtHand is false while it is off)
	if (!bCbOn && M->CB.IsValid() && M->CB->bBusy) M->CB->Stop();
	FS47FieldRadio::CbSwitchSound(M, bCbOn);
	if (FS47Truck* T = TruckHere()) T->SetCbLit(bCbOn);
	Toast(bCbOn ? TEXT("The CB on: channel 19, squelch up. Anyone calling the truck comes in here.") : TEXT("The CB off. Nobody on 19 gets through until it is on again."), 2.5f);
	UE_LOG(LogS47World, Display, TEXT("S47: CB switched %s"), bCbOn ? TEXT("on") : TEXT("off"));
	return true;
}

bool US47World::CabGetOut()
{
	bLeaveRunning = true;
	const bool bOut = GetOutHere();
	bLeaveRunning = false;
	if (bOut && bIdleOut && FirstTime(TEXT("idle")))
		Toast(FString::Printf(TEXT("You leave the engine running: it idles, headlights on, using a little fuel, heard and seen a long way off. %s in the cab turns the key."), *S47Keys::Said(TEXT("ignition"))), 6.f);
	return bOut;
}

double US47World::IdleBeam() const { return bIdleOut && IdleTruck ? IdleTruck->Beam() : 0; }

bool US47World::CabIgnition()
{
	if (!M || !bDriving || M->ModalOpen() || (M->Story && M->Story->IsCinematic())) return false;
	if (S47DreadArray::DeadKey(M)) return true; // DREAD-ARRAY-20261202: the truck pulse holds the key: it does not start the engine
	if (Trouble.TurnKey()) return true;
	FLegRec* L = Leg.IsEmpty() ? nullptr : Legs.Find(Leg);
	if (!L || bBusy) return false;
	if (FMath::Abs(L->Drive->Speed) > 0.6) { Toast(TEXT("Stop first."), 2.f); return true; }
	if (L->Drive->bEngine)
	{
		L->Drive->bEngine = false;
		if (Engine) Engine->Stop();
		L->Truck->SetHeadlights(false); L->Truck->SetDashLevel(0.05);
		UE_LOG(LogS47World, Display, TEXT("S47: ignition off"));
		return true;
	}
	if (M->IsFreeform() && M->Freeform && M->Freeform->Field && !M->Freeform->Field->HasVehicleFuel())
	{
		if (Engine) Engine->Crank(1.0);
		Toast(TEXT("It turns over and will not catch: the tank is empty."), 3.f);
		return true;
	}
	L->Drive->bEngine = true;
	LightsOn(*L->Truck);
	StartEngine();
	UE_LOG(LogS47World, Display, TEXT("S47: ignition on"));
	return true;
}

void US47World::EndIdle(bool bDied)
{
	if (!bIdleOut) return;
	bIdleOut = false;
	if (IdleTruck) IdleTruck->SetHeadlights(false);
	IdleTruck = nullptr;
	if (Engine) { if (bDied) Engine->Stall(); else Engine->Stop(); Engine->Far(1); }
	UE_LOG(LogS47World, Display, TEXT("S47: the idling truck %s"), bDied ? TEXT("ran dry and died") : TEXT("is switched off"));
}

void US47World::IdleStep()
{
	if (!bIdleOut || bDriving || !Engine || !IdleTruck || !M || !M->Player) return;
	// heard from where the player is: full by the door, gone some sixty metres off or in another area
	const FVector P = M->Player->Pos, T = IdleTruck->Position;
	const double D = FMath::Sqrt(FMath::Square(P.X - T.X) + FMath::Square(P.Z - T.Z));
	const double K = Area == IdleArea ? FMath::Clamp(1 - (D - 3) / 55, 0.0, 1.0) : 0;
	Engine->Far(0.8 * K * K);
}

bool US47World::CabRadio()
{
	// main.ts turnRadio: on, then the next station along the dial, and after the last, off
	if (!M || !bDriving || M->ModalOpen() || (M->Story && M->Story->IsCinematic())) return false;
	if (!TruckHere()) { Toast(TEXT("The radio stays on the Roswell station."), 2.5f); return true; }
	if (OnRadio) OnRadio();
	else
	{
		static bool bTold = false;
		if (!bTold) { bTold = true; UE_LOG(LogS47World, Display, TEXT("S47: the truck's radio is not ported yet")); }
	}
	return true;
}

// ---------- per frame ----------

void US47World::Update(double Dt, double T) { (void)Dt; (void)T; if (!(M && M->Web && S47CountyMap::IsCountyE(M->Web->GetWorld()))) S47FarmWorld::Reconcile(M); VehicleChoices(); WalkOver(); }

// ---------- Freeform's open land, on foot: over a line between two areas as the truck goes over (TripStep) ----------

void US47World::WalkOver()
{
	if (M && M->Web && M->IsFreeform() && S47CountyMap::IsCountyE(M->Web->GetWorld())) return;
	if (!S47OpenLand::Live() || bDriving || bBusy || Trip || !bLegsMade || !M || !M->Player || !M->Web || M->ModalOpen()) return;
	if (M->Story && M->Story->IsCinematic()) return;
	if (Area != TEXT("saro") && Area != TEXT("diner") && Area != TEXT("station01")) return;
	AS47Walker* P = M->Player;
	if (!P->IsActive()) return;
	const FString From = Area == TEXT("diner") ? FString(TEXT("road")) : Area;
	double Rx = 0, Rz = 0;
	if (!S47OpenLand::RoadOf(From, P->Pos.X, P->Pos.Z, Rx, Rz)) return;
	// Nobody walks past the rim. Numbers out there mean the walker and the area do not belong together: moving it would add up frame by frame.
	if (Rx < S47OpenLand::RimX0 - 200 || Rx > S47OpenLand::RimX1 + 200 || Rz < S47OpenLand::RimZ0 - 200 || Rz > S47OpenLand::RimZ1 + 200) return;
	const FString To = S47OpenLand::LegFor(From, Rx, Rz);
	if (To == From || !Legs.Contains(To)) return;
	const FVector Across = S47OpenLand::FromRoad(To, Rx, Rz);
	P->Pos.X = Across.X; P->Pos.Z = Across.Z; P->MoveFrom = P->Pos;
	P->Yaw = S47OpenLand::Turned(From, To, P->Yaw);
	BringTruckOver(To);
	Enter(To == TEXT("road") ? FString(TEXT("diner")) : To);
	// Both areas draw their own land under the eye: on the new floor at once, not risen to it, or the eye is in the ground for a moment.
	P->SettleOnFloor();
	SetGround(TruckAt);
	UE_LOG(LogS47World, Display, TEXT("S47: on foot from %s to %s at road %.1f %.1f, floor %.3f"), *From, *To, Rx, Rz, P->FloorY);
}

// Each area has its own copy of the truck. Left somewhere and walked away from, it is seen from the next area as well: the same spot, on that area's ground.
void US47World::BringTruckOver(const FString& ToLeg)
{
	if (TruckAt.IsEmpty() || bCommuteVehicle) return;
	const FString FromLeg = S47Legs::LegOf(TruckAt);
	if (FromLeg == ToLeg) return;
	const FLegRec* FromRec = Legs.Find(FromLeg), * ToRec = Legs.Find(ToLeg);
	const FString NewAt = PlaceOfLeg(ToLeg);
	FS47Truck* A = TruckOf(TruckAt), * B = TruckOf(NewAt);
	double Rx = 0, Rz = 0;
	if (!FromRec || !ToRec || !A || !B || NewAt.IsEmpty() || !S47OpenLand::RoadOf(FromLeg, A->Position.X, A->Position.Z, Rx, Rz)) return;
	const FVector Pos = S47OpenLand::FromRoad(ToLeg, Rx, Rz);
	const double Y = A->Position.Y - FromRec->Area->Height(A->Position.X, A->Position.Z) + ToRec->Area->Height(Pos.X, Pos.Z);
	B->CopyCab(*A);
	B->SetPose(FVector(Pos.X, Y, Pos.Z), FVector(A->Rotation.X, S47OpenLand::Turned(FromLeg, ToLeg, A->Rotation.Y), A->Rotation.Z));
	TruckAt = NewAt;
	for (const TCHAR* Id : TRUCKS) ParkAt(Id);
	if (bPersonalTransport) PersonalVehicle = TruckSave();
	else if (PersonalVehicle) ServiceVehicle = TruckSave();
}

IS47DriveArea* US47World::LegArea(const FString& Id) const
{
	const FLegRec* L = Legs.Find(Id);
	return L ? L->Area.Get() : nullptr;
}

const TArray<FS47Box2>* US47World::LandOut(const FString& InArea) const
{
	const FLand* L = Lands.Find(InArea);
	return L ? &L->Out : nullptr;
}

// What OnLand would say no to here, by name, for the probe of how far one gets (S47ReliefProbe).
FString US47World::WhyNotLand(double X, double Z)
{
	if (!M || !M->Player || !bLegsMade) return TEXT("no game");
	if (Lands.IsEmpty()) MakeLands();
	const FLand* L = Lands.Find(Area);
	if (!L || !L->In) return TEXT("no land in this area");
	const double R = M->Player->Radius, K = R + LAND_KEEP;
	double Rx = 0, Rz = 0;
	S47OpenLand::RoadOf(Area, X, Z, Rx, Rz);
	if (S47OpenLand::Live() && !S47OpenLand::InRim(Rx, Rz, R)) return TEXT("the rim's fence");
	for (const FVector2D& D : { FVector2D(0, 0), FVector2D(-R, -R), FVector2D(R, -R), FVector2D(-R, R), FVector2D(R, R) })
		if (!L->In(X + D.X, Z + D.Y)) return TEXT("the area's land ends (MakeLands In)");
	if (Area == TEXT("diner") && S47Relief::HillStops(Rx, Rz, R)) return TEXT("hill (HillStops)");
	for (const FS47Box2& B : L->Out) if (X > B.MinX - K && X < B.MaxX + K && Z > B.MinZ - K && Z < B.MaxZ + K) return FString::Printf(TEXT("out of bounds box %.1f..%.1f, %.1f..%.1f (MakeLands Out)"), B.MinX, B.MaxX, B.MinZ, B.MaxZ);
	if (L->Closed && L->Closed(X, Z)) return TEXT("the barricades");
	if (const FLegRec* G = Legs.Find(L->Leg))
	{
		for (const FS47Obstacle& O : G->Area->Obstacles)
		{
			if (!O.bCircle && Area == TEXT("saro") && S47OpenLand::TruckRampSide(O.MinX, O.MaxX, O.MinZ, O.MaxZ)) continue; // (as OnLand)
			if (O.bCircle ? FMath::Square(X - O.X) + FMath::Square(Z - O.Z) < FMath::Square(O.R + R) : X > O.MinX - R && X < O.MaxX + R && Z > O.MinZ - R && Z < O.MaxZ + R)
				return O.bCircle ? FString::Printf(TEXT("post or rock r %.2f at %.1f %.1f"), O.R, O.X, O.Z) : FString::Printf(TEXT("obstacle box %.1f..%.1f, %.1f..%.1f"), O.MinX, O.MaxX, O.MinZ, O.MaxZ);
		}
	}
	for (const FS47Rect& C : M->Web->Colliders())
		if (C.bEnabled && C.Id != TEXT("truck") && C.Id != TEXT("personalCar") && X > C.MinX - R && X < C.MaxX + R && Z > C.MinZ - R && Z < C.MaxZ + R)
			return FString::Printf(TEXT("collider %s %.1f..%.1f, %.1f..%.1f"), *C.Id, C.MinX, C.MaxX, C.MinZ, C.MaxZ);
	if (!GroundUnder(Area, *L, X, Z)) return TEXT("no ground under it (GroundUnder)");
	return TEXT("nothing says no here");
}

bool US47World::Frame(double Dt, const FVector2D& Move, const FVector2D& LookIn, FS47View& Out)
{
	if (!M || !bLegsMade) return false;
	if (Engine) Engine->Tick();
	IdleStep();
	const bool bModal = M->ModalOpen();
	// Tom 12 Nov (d60): the key was there (S47Keys "ignition") but nothing in the cab said so. Stopped in the truck for a moment, the
	// cab says once per stop (the first few stops of a session) which key gets out and which turns the engine off or on.
	if (bDriving && !bModal && !bBusy && !(M->Story && M->Story->IsCinematic()))
	{
		const FLegRec* KeyLeg = Leg.IsEmpty() ? nullptr : Legs.Find(Leg);
		// (SLOPE-STOP-20261123: dug in at a bank with the wheels spinning it is still being driven, not stopped)
		const double Spd = KeyLeg && KeyLeg->Drive ? (KeyLeg->Drive->Spin() > .3 ? 99. : FMath::Abs(KeyLeg->Drive->Speed)) : 99.;
		// PLAYLOG-20261124 (s47.ui.StopHintOnce): said again only once the truck has really moved on from where it was said (three
		// times in 22 s parked at the garage in Tom's play: a frame of spinning wheels read as driving off)
		const FVector HintPos = KeyLeg && KeyLeg->Drive ? KeyLeg->Drive->Pos : StopHintAt;
		if (Spd > 2.) { StoppedFor = 0; if (S47PlaylogFix::StopHintRearm(S47PlaylogFix::StopHintOnce(), FMath::Sqrt(FMath::Square(HintPos.X - StopHintAt.X) + FMath::Square(HintPos.Z - StopHintAt.Z)), FPlatformTime::Seconds() - StopHintClock)) bStopHintSaid = false; }
		else if (Spd < .3 && !bStopHintSaid && StopHints < 4 && (StoppedFor += Dt) > 1.5)
		{
			bStopHintSaid = true; ++StopHints; StopHintAt = HintPos; StopHintClock = FPlatformTime::Seconds();
			Toast(FString::Printf(TEXT("Stopped. %s: get out. %s: turn the key, engine %s."), *S47Keys::Said(TEXT("use")), *S47Keys::Said(TEXT("ignition")),
				KeyLeg && KeyLeg->Drive && KeyLeg->Drive->bEngine ? TEXT("off") : TEXT("on")), 4.f);
		}
	}
	else StoppedFor = 0;
	// World.update: the road's cattle guard under the truck driven there (before the step, as there)
	if (!bModal && (Area == TEXT("road") || Area == TEXT("diner")) && Road)
	{
		if (const FLegRec* R = Legs.Find(TEXT("road"))) Road->Update(Dt, M->T, R->Drive->Pos);
	}
	// drivingStep: the truck being driven, by the keys, by chapter six, by the autopilot or by a test
	const FString Id = Leg;
	FLegRec* L = !Id.IsEmpty() && Id == Area ? Legs.Find(Id) : nullptr;
	if (!L) return false;
	// (main.ts: nothing is stepped while a panel is open; the view stays where it was)
	if (bModal) { if (bHaveView) Out = LastView; return bHaveView && (bDriving || (OldControl && OldControl->Camera)); }
	const FOldControl* C = Id == TEXT("roswell") && OldControl ? OldControl.GetPtrOrNull() : nullptr;
	bool bCamera = false;
	if (C && C->Camera) { C->Camera(Dt, Out); bCamera = true; }
	else if (bDriving)
	{
		// main.ts: steer = move.x, throttle = -move.z
		FS47DriveIn In;
		// Xbox uses proportional triggers for throttle/brake; left-stick forward never accelerates.
		In.Steer = FMath::Clamp(Move.X, -1., 1.);
		In.Throttle = FMath::Clamp(-Move.Y, -1., 1.);
		if (C && C->Input) In = C->Input(Dt);
		else if (Autopilot) In = AutoInput(Dt);
		else if (TestInput) In = TestInput();
		// the fuller handling only for the player's own hands on the wheel (not in Drive.ts; the
		// autopilot, tests and chapter input drive as the web version does)
		const bool bOwnHands = !(C && C->Input) && !Autopilot && !TestInput;
		L->Drive->bHandling = bOwnHands && S47Drive::HandlingOn();
		// SLOPE-STOP-20261123 (s47.drive.SlopeFeel 1): with it, a bank too steep to climb bogs the truck down instead of stopping it dead
		L->Drive->bSlopeFeel = L->Drive->bHandling && S47Drive::SlopeFeelTruck();
		// a stick: finer near the centre, full lock at the end (keys give -1, 0 or 1 and are unchanged)
		if (L->Drive->bHandling && S47Gamepad::UsingGamepad()) In.Steer = FMath::Sign(In.Steer) * (0.4 * FMath::Abs(In.Steer) + 0.6 * FMath::Square(In.Steer));
		L->Drive->bCameraMotion = !M->Player || M->Player->bHeadMotion;
		L->Drive->Update(Dt, In, LookIn);
		TripStep(Dt);
	}
	FLegRec* N = (!Leg.IsEmpty() ? Legs.Find(Leg) : nullptr);
	if (!N) N = L;
	FS47DriveController& D = *N->Drive;
	// trouble with the truck, on the story's trips and the player's own (not chapter six's road)
	if (bDriving && Trip && Id != TEXT("roswell")) Trouble.Step(Dt, D, *N->Truck, Engine.Get(), !bCommuteVehicle && TroubleOk ? TroubleOk() : false);
	// (SLOPE-STOP-20261123: wheels spinning on a bank scrabble at the tread's speed; with nothing spinning, as before)
	if (Engine) { Engine->Set(D.Rpm, D.Load); Engine->Tyres(D.Surface.Kind, D.WheelSpeed(), FMath::Max(D.Slip(), D.Spin())); }
	// the odometer turns with the miles driven (not on a free drive)
	if (bDriving && !bCommuteVehicle && !(Trip && Trip->bFree) && Free.IsEmpty()) OdoM += FMath::Abs(D.Speed) * Dt;
	DashT -= Dt;
	if (DashT <= 0)
	{
		DashT = 0.1;
		// (GEAR-FLICKER-20261108: close to something the dash clock jumps with the watch)
		const FString DashSays = M->Story && !bCommuteVehicle ? FS47Happenings::DashClock(M, M->Story->ClockText(false)) : FString();
		N->Truck->SetDash(D.Mph, D.Rpm, M->IsFreeform() && M->Gear.IsValid() ? M->Gear->ClockSays(DashSays, false) : DashSays, M->IsFreeform() && M->Freeform && M->Freeform->Field ? M->Freeform->Field->VehicleFuel()/M->Freeform->Field->TankCap() : Id == TEXT("roswell") ? 0.55 : 0.62);
		// (M2: the temperature needle reads the radiator, FS47TruckCare)
		if (M->IsFreeform() && M->Freeform && M->Freeform->Care && !bCommuteVehicle) N->Truck->SetTempNeedle(M->Freeform->Care->TempNeedle());
		N->Truck->SetOdometer(Odometer());
	}
	// main.ts: the compass on the dash of the truck being driven reads the sky's north here
	if (bDriving) N->Truck->CompassNorth = SkyYaw();
	if (!bCamera)
	{
		const FVector E = EulerYXZ(D.CamQuat);
		Out.Eye = D.CamPos; Out.Pitch = E.X; Out.Yaw = E.Y; Out.Roll = E.Z;
		// WEEKLY-CASE-20261109: rocked from outside, in shoves rather than a hum (three slow beats that only now and then line up)
		if (CabShake > 0 && bDriving)
		{
			if (D.bCameraMotion)
			{
				const double T = M->T, K = FMath::Min(1.0, CabShake);
				const double Shove = FMath::Max(0.0, FMath::Sin(T * 5.3) * FMath::Sin(T * 1.7 + 0.6) + 0.25 * FMath::Sin(T * 11.1));
				Out.Eye += FVector(0.035 * FMath::Sin(T * 7.9), 0.045 * Shove, 0.02 * FMath::Sin(T * 6.1 + 1.3)) * K;
				Out.Roll += 0.03 * K * Shove * FMath::Sin(T * 2.3);
			}
			CabShake = FMath::Max(0.0, CabShake - Dt * 0.9);
		}
	}
	// a camera that has left the cab sees the whole truck in this very frame
	N->Truck->ViewFrom(Out.Eye);
	N->Truck->SetCbLit(bCbOn); // TRUCK-SWITCHES-20261118: its readout dark while it is off (nothing done when unchanged)
	if (bCommuteVehicle) N->Truck->SetPersonalVehicle(true);
	// Unreal only: the Jeep's live mirrors, from the eye as it is in this frame (S47Mirrors)
	if (FS47Mirrors* Mirrors = N->Truck->Mirrors()) Mirrors->Step(*N->Truck, bDriving, Out.Eye, S47Three::Euler(Out.Pitch, Out.Yaw, Out.Roll, TEXT("YXZ")));
	const bool bView = bDriving || bCamera;
	if (bView) { LastView = Out; bHaveView = true; }
	// CRIT-D254 (s47.ui.StopHintClears): in the cab but with no prompt set this frame (a cinematic): nothing is left up from the last one
	if (bDriving && M->UI && M->Story && M->Story->IsCinematic() && S47PlaylogFix::StopHintClears()) M->UI->Prompt(FString(), FString());
	// main.ts: in the cab the prompt is the key, the radio or the way out
	if (bDriving && M->UI && !(M->Story && M->Story->IsCinematic()))
	{
		// (held at the wheel on waking: no key; in the truck's warning on B, Q gets out: story/abduction.ts, truckTaken.ts)
		const bool bKey = Trouble.WantsKey() && !(CabHeld && CabHeld()), bRadio = !bKey && OnRadio && RadioAimed(), bIgn = !bKey && !bRadio && IgnitionAimed(), bCb = !bKey && !bRadio && !bIgn && CbAimed(), bOut = !bKey && !bRadio && !bIgn && !bCb && !(CabStay && CabStay()) && CanGetOut();
		const bool bRun = CabRunOffered && CabRunOffered();
		// FATIGUE-COFFEE-20261114: the second slot is the thermos when the night does not want it (CabSecondLabel)
		const FString Second = bRun ? FString(TEXT("Get out")) : CabSecondLabel ? CabSecondLabel() : FString();
		M->UI->Prompt(bKey ? TEXT("Turn the key") : bRadio ? (!M->CabRadioOn() ? FString(TEXT("Turn the radio on")) : FString::Printf(TEXT("Turn the radio off (%s: next station)"), *S47Keys::Said(TEXT("radio")))) : bIgn ? (EngineOn() ? TEXT("Turn the key off") : TEXT("Start the engine")) : bCb ? (bCbOn ? TEXT("Turn the CB off (channel 19)") : TEXT("Turn the CB on (channel 19)")) : bOut ? TEXT("Get out") : TEXT(""), Second);
	}
	return bView;
}

// World.ts tripNow: only the actual night trip, with the direction inferred on an open drive.
TOptional<FS47TripNow> US47World::TripNow() const
{
	if (!bDriving || !Trip.IsSet() || Trip->bFree || Leg.IsEmpty() || Leg == TEXT("roswell")) return {};
	const FLegRec* L = Legs.Find(Leg); if (!L || !L->Drive) return {};
	const FS47DriveController& D = *L->Drive;
	return FS47TripNow{Trip->N, Trip->From, Trip->To, !Trip->To.IsEmpty() ? Trip->To : S47Legs::BoundOn(Leg, D.Pos.X, D.Pos.Z, D.Heading, D.Reversing()), Trip->Metres};
}
bool US47World::AtMotel(const FVector& P) const
{
	const auto& R = S47Geo::MOTEL_RECT(); return P.X >= R.MinX && P.X <= R.MaxX + 1 && P.Z >= R.MinZ - 4 && P.Z <= R.MaxZ + 4;
}
bool US47World::RoadStopAt(const FVector& P) const
{
	if (Area != TEXT("diner") || !Road || Indoors(P)) return false;
	if (M && M->Web) for (int32 I = 0;; I++)
	{
		const FS47Area Zone = M->Web->Rect(FString::Printf(TEXT("world.town.zones[%d]"), I)); if (!Zone.bValid) break; if (Zone.Contains(P)) return false;
	}
	const double X = P.X - ROAD_ORIGIN.X, Z = P.Z - ROAD_ORIGIN.Z;
	for (const auto& R : S47RoadTerrain::ROAD_STOPS()) if (X >= R.MinX && X <= R.MaxX && Z >= R.MinZ && Z <= R.MaxZ) return true;
	return false;
}

// World.ensureTown: the patrol car's mutable collider also belongs to the road's obstacles.
void US47World::TownCarMoved(const FS47Area& Box)
{
	EnsureLegs(); if (!Road || !M || !M->Web) return;
	if (TownCarObstacle < 0)
	{
		const auto Original = M->Web->Rect(TEXT("world.town.carCol"));
		TownCarObstacle = Road->Obstacles.IndexOfByPredicate([&](const FS47Obstacle& O) { return !O.bCircle && FMath::Abs(O.MinX - Original.MinX) < .01 && FMath::Abs(O.MinZ - Original.MinZ) < .01; });
	}
	if (Road->Obstacles.IsValidIndex(TownCarObstacle)) Road->Obstacles[TownCarObstacle] = FS47Obstacle::Box(Box.MinX, Box.MaxX, Box.MinZ, Box.MaxZ);
}

// Evening opening: drive the existing continuous highway north through Caliche.
void US47World::BeginCommute(const S47J::FObj& SavedCar)
{
 EnsureLegs(); StopDriving(); bPersonalTransport = false; PersonalVehicle.Reset(); ServiceVehicle.Reset(); bCommuteVehicle = true;
 for (FS47Truck* T : {SaroTruckP.Get(),TruckP.Get()}) if (T) T->SetPersonalVehicle(true);
 FS47TripOpts O;
 const bool Saved = SavedCar.IsValid();
 const FString A = Saved ? S47J::Str(SavedCar, TEXT("leg"), TEXT("road")) : FString(TEXT("road"));
 const FString Leg0 = A == TEXT("saro") ? FString(TEXT("saro")) : FString(TEXT("road"));
 O.Leg = Leg0;
 O.AtPos = Saved ? FVector(S47J::Num(SavedCar,TEXT("x")), S47J::Num(SavedCar,TEXT("y")), S47J::Num(SavedCar,TEXT("z"))) : FVector(8001.8,0,S47RoadShape::TOWN().Z1+35);
 O.AtHeading = Saved ? S47J::Num(SavedCar,TEXT("h")) : 0;
 O.Hint = TEXT("SARO: stop anywhere in the visitor parking area left of the sign. Supper at Mesa Diner is optional.");
 O.OnStart = [this] { Toast(S47Gamepad::UsingGamepad() ? FString(TEXT("RT: throttle. LT: brake / reverse. LS: steer. D-pad down: radio. Stop and press A to get out. SARO is north through town; the diner stop is optional.")) : FString::Printf(TEXT("%s/%s: throttle and brake. %s/%s: steer. %s: radio. Stop and press %s to get out. SARO is north through town; the diner stop is optional."), *S47Keys::Said(TEXT("forward")), *S47Keys::Said(TEXT("back")), *S47Keys::Said(TEXT("left")), *S47Keys::Said(TEXT("right")), *S47Keys::Said(TEXT("radio")), *S47Keys::Said(TEXT("use"))),9); };
 TruckAt = TEXT("saro");
 // (STORY-OUT 29: -S47EveningRoute='s autopilot run by the diner went with the -S47Evening start; no script or gate gave it)
 StartTrip(Leg0,TEXT("saro"),O);
}

void US47World::FinishCommute()
{
 StopDriving(); bCommuteVehicle = false;
 for (FS47Truck* T : {SaroTruckP.Get(),TruckP.Get(),ParkedP.Get()}) if (T) T->SetPersonalVehicle(false);
 // SARO 07 has stayed at work. The player's car is retained separately by Evening.
 PlaceTruck(TEXT("saro"));
 if (SaroTruckP) { SaroTruckP->Body.SetVisible(true); SaroTruckP->Shell.SetVisible(true); }
 if (TruckP) { TruckP->Body.SetVisible(true); TruckP->Shell.SetVisible(true); }
 Enter(TEXT("saro"));
 RestoreTransport(nullptr);
}

void US47World::SetPersonalPark(const FVector& Position, double Heading, bool bVisible, const FString& WalkArea, bool bService)
{
 if (!M || !M->Web || !M->Player) return;
 // A parked second vehicle remains solid in its own area, including the shared road/diner walk.
 for (const TCHAR* Other : {TEXT("saro"),TEXT("road"),TEXT("diner"),TEXT("station01")})
  for (FS47Rect& Old : M->Web->CollidersMutable(Other))
   if (Old.Id == TEXT("personalCar")) { Old.bEnabled=false; Old.MinX=Old.MaxX=Old.MinZ=Old.MaxZ=1e9; }
 auto& Cols=M->Web->CollidersMutable(WalkArea);
 // Doors append/remove leaves in this same array. Never retain a stale index.
 PersonalCol=Cols.IndexOfByPredicate([](const FS47Rect& R){return R.Id==TEXT("personalCar");});
 if (PersonalCol<0) {FS47Rect R;R.Id=TEXT("personalCar");PersonalCol=Cols.Add(R);}
 FS47Rect& R=Cols[PersonalCol]; R.bEnabled=bVisible;
 if (!bVisible)
 {
  R.MinX=R.MaxX=R.MinZ=R.MaxZ=1e9;M->Player->PersonalCarBox.Reset();return;
 }
 AS47Walker::FTruckBox B; B.Area=WalkArea; B.X=Position.X; B.Z=Position.Z; B.Heading=Heading;
 B.HalfW=bService?1.05:S47ArrivalArea::PersonalHalfWidth();B.HalfL=bService?2.75:S47ArrivalArea::PersonalHalfLength();
 const double C=FMath::Abs(FMath::Cos(Heading)),S=FMath::Abs(FMath::Sin(Heading));
 const double Hx=B.HalfW*C+B.HalfL*S,Hz=B.HalfW*S+B.HalfL*C;
 R.MinX=B.X-Hx;R.MaxX=B.X+Hx;R.MinZ=B.Z-Hz;R.MaxZ=B.Z+Hz;
 M->Player->PersonalCarBox=B;
}

void US47World::SetArrivalServiceWaiting(bool bVisible)
{
 if (!M || !M->Web) return;
 auto& Cols=M->Web->CollidersMutable(TEXT("saro"));
 int32 Index=Cols.IndexOfByPredicate([](const FS47Rect& R){return R.Id==TEXT("arrivalServicePickup");});
 if(Index<0){if(!bVisible)return;FS47Rect R;R.Id=TEXT("arrivalServicePickup");Index=Cols.Add(R);}
 FS47Rect& R=Cols[Index];R.bEnabled=bVisible;
 // Same original pad as SARO 07; the regular TruckBox takes over after arrival.
 R.MinX=bVisible?7.85:1e9;R.MaxX=bVisible?9.95:1e9;
 R.MinZ=bVisible?5.25:1e9;R.MaxZ=bVisible?10.75:1e9;
 if(FLegRec* L=Legs.Find(TEXT("saro")))
 {
  auto& Obstacles=L->Area->Obstacles;
  if(!Obstacles.IsValidIndex(ArrivalServiceObstacle))
  {
   if(!bVisible)return;
   ArrivalServiceObstacle=Obstacles.Add(FS47Obstacle::Box(1e9,1e9,1e9,1e9));
  }
  Obstacles[ArrivalServiceObstacle]=FS47Obstacle::Box(R.MinX,R.MaxX,R.MinZ,R.MaxZ);
 }
}


// Two owned vehicles share the proven road controller, but never their parked pose or odometer.
S47J::FObj US47World::ParkedVehicle(bool bPersonal) const
{
 if (bPersonal == bPersonalTransport) { const auto Live=TruckSave();if(Live)return Live; }
 return bPersonal ? PersonalVehicle : ServiceVehicle;
}
FString US47World::PersonalPlace() const { return S47J::Str(ParkedVehicle(true),TEXT("at"),TEXT("saro")); }
FVector US47World::PersonalPosition() const
{
 const auto P=S47J::Obj(ParkedVehicle(true),TEXT("pose"));
 return P?FVector(S47J::Num(P,TEXT("x")),S47J::Num(P,TEXT("y")),S47J::Num(P,TEXT("z"))):S47ArrivalArea::Park();
}
double US47World::PersonalHeading() const { return S47J::Num(S47J::Obj(ParkedVehicle(true),TEXT("pose")),TEXT("h")); }
FString US47World::ServicePlace() const { return S47J::Str(ParkedVehicle(false),TEXT("at"),TEXT("saro")); }
FVector US47World::ServicePosition() const
{
 const auto P=S47J::Obj(ParkedVehicle(false),TEXT("pose"));
 return P?FVector(S47J::Num(P,TEXT("x")),S47J::Num(P,TEXT("y")),S47J::Num(P,TEXT("z"))):FVector(8.9,0,8);
}
double US47World::ServiceHeading() const { return S47J::Num(S47J::Obj(ParkedVehicle(false),TEXT("pose")),TEXT("h"),UE_DOUBLE_PI); }
bool US47World::PersonalUnlocked() const
{
 // The personal car opened for the drive home after Story's SC03 (FS47Horror::SC03Complete, a Story evening's night sequence only);
 // STORY-OUT-20261123: SC03 went with FS47Horror, so nothing opens it now.
 return false;
}
S47J::FObj US47World::TransportSave() const
{
 if (!PersonalVehicle) return nullptr;
 auto O=S47J::New(); S47J::Set(O,TEXT("v"),1); S47J::Set(O,TEXT("personalSelected"),bPersonalTransport);
 S47J::Set(O,TEXT("personal"),ParkedVehicle(true)); S47J::Set(O,TEXT("service"),ParkedVehicle(false)); return O;
}
void US47World::RestoreTransport(const S47J::FObj& Saved)
{
 bPersonalTransport=false; bCommuteVehicle=false; PersonalVehicle.Reset(); ServiceVehicle.Reset();
 if (Saved && S47J::Int(Saved,TEXT("v"))==1)
 {
  PersonalVehicle=S47J::Obj(Saved,TEXT("personal")); ServiceVehicle=S47J::Obj(Saved,TEXT("service"));
  bPersonalTransport=S47J::Bool(Saved,TEXT("personalSelected")) && PersonalVehicle && ServiceVehicle;
  bCommuteVehicle=bPersonalTransport;
  const auto Selected=bPersonalTransport?PersonalVehicle:ServiceVehicle;
  if (Selected) PlaceTruck(S47J::Str(Selected,TEXT("at"),TEXT("saro")),S47J::Obj(Selected,TEXT("pose")));
 }
 if (!PersonalVehicle)
 {
  const FVector P=M && M->Evening?M->Evening->PersonalCarPosition():S47ArrivalArea::Park();
  const double H=M && M->Evening?M->Evening->PersonalCarHeading():0;
  PersonalVehicle=S47J::New(); auto Pose=S47J::New(); S47J::Set(Pose,TEXT("at"),TEXT("saro"));
  S47J::Set(Pose,TEXT("x"),P.X); S47J::Set(Pose,TEXT("y"),P.Y); S47J::Set(Pose,TEXT("z"),P.Z); S47J::Set(Pose,TEXT("h"),H);
  S47J::Set(PersonalVehicle,TEXT("at"),TEXT("saro"));S47J::Set(PersonalVehicle,TEXT("pose"),Pose);
  ServiceVehicle=TruckSave();
 }
 Enter(Area);
}
bool US47World::SelectTransport(bool bPersonal)
{
 if (bDriving || bBusy || !PersonalUnlocked() || M->Mode!=US47Main::EMode::Play || M->bPausedByMenu || M->ModalOpen() || M->Story->IsCinematic()) return false;
 if (bPersonal==bPersonalTransport) return true;
 if (bPersonal) ServiceVehicle=TruckSave(); else PersonalVehicle=TruckSave();
 const auto Target=bPersonal?PersonalVehicle:ServiceVehicle;
 if (!Target) return false;
 const FString Here=Area; bPersonalTransport=bPersonal; bCommuteVehicle=bPersonal;
 PlaceTruck(S47J::Str(Target,TEXT("at")),S47J::Obj(Target,TEXT("pose"))); Enter(Here);
 if (M) M->RequestAutosave(false);
 return true;
}
void US47World::VehicleChoices()
{
 if (!M || !M->Web || !M->Inter || !M->Web->IsLoaded()) return;
 const bool bFree=PersonalUnlocked() && M->Mode==US47Main::EMode::Play && !M->bPausedByMenu && !bDriving && !bBusy && !M->ModalOpen() && !M->Story->IsCinematic();
 const auto Bind=[&](TWeakObjectPtr<UBoxComponent>& Box,const TCHAR* Id,bool bPersonal)
 {
  if (!Box.IsValid())
  {
   auto* C=NewObject<UBoxComponent>(M->Web.Get());C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());
   C->SetBoxExtent(FVector(100,100,120));C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Overlap);C->SetHiddenInGame(true);C->SetRelativeLocation(FVector(0,0,-50000));C->RegisterComponent();
   const int32 Node=M->Web->AdoptNode(C,INDEX_NONE,Id);Box=C;
   FS47Interactable I;I.Id=Id;I.Object=FS47Obj(M->Web.Get(),Node);I.Range=3.4;
   I.Label=[this,bPersonal]
   {
    if (!PersonalUnlocked() || M->Mode!=US47Main::EMode::Play || M->bPausedByMenu || bDriving || bBusy || M->ModalOpen() || M->Story->IsCinematic()) return FString();
    if (bPersonal==bPersonalTransport)
    {
     
     const FChoice Choice=TruckChoice?TruckChoice(TruckAt):FChoice();
     if(!Choice.Label.IsEmpty())return Choice.Label;
    }
    return bPersonal?FString(TEXT("Drive your car")):FString(TEXT("Drive the service truck"));
   };
   I.Use=[this,bPersonal]
   {
    if (!SelectTransport(bPersonal)) return;
    
    FChoice Choice=TruckChoice?TruckChoice(TruckAt):FChoice();
    if (Choice.Use) Choice.Use();
   };
   M->Inter->Add(I);
  }
  const FString Place=bPersonal?PersonalPlace():ServicePlace();
  const bool bVisible=bFree && (AreaOf(Place)==Area || (Place==TEXT("diner")&&Area==TEXT("road"))) && (bPersonal || bPersonalTransport);
  const FVector P=bPersonal?PersonalPosition():ServicePosition(); const double H=bPersonal?PersonalHeading():ServiceHeading();
  FS47Obj Proxy(M->Web.Get(),M->Web->NodeOf(Box.Get()));
  const FVector WorldAt=bVisible?P+AboutUp(FVector(-1.2,1,-.3),H):FVector(0,-500,0);
  const FS47Obj Parent=Proxy.Parent();
  Proxy.SetPosition(Parent?Parent.WorldToLocal(WorldAt):WorldAt);
  Proxy.SetRotation(FVector(0,H,0));
 };
 Bind(PersonalUseBox,TEXT("personalVehicle"),true); Bind(ServiceUseBox,TEXT("parkedServiceVehicle"),false);
}

void US47World::MoveHerdObstacle(const FString& HerdArea,const FVector& Old,const FVector& New,double Radius)
{
 if(auto* L=Legs.Find(HerdArea==TEXT("diner")?TEXT("road"):HerdArea))
 {
  bool Found=false;
  for(auto& O:L->Area->Obstacles)if(O.bCircle&&FMath::Abs(O.X-Old.X)<.001&&FMath::Abs(O.Z-Old.Z)<.001)
  {O.X=New.X;O.Z=New.Z;O.R=Radius;Found=true;}
  // The exported SARO copy omits the optional ninth circle. Restore a visible
  // cow's own footprint if the selected mode includes it.
  if(!Found&&Radius>0&&!HasHerdObstacle(HerdArea,New,Radius))L->Area->Obstacles.Add(FS47Obstacle::Circle(New.X,New.Z,Radius));
 }
}
bool US47World::HasHerdObstacle(const FString& HerdArea,const FVector& At,double Radius) const
{
 const auto* L=Legs.Find(HerdArea==TEXT("diner")?TEXT("road"):HerdArea);if(!L)return false;
 if(Radius<=0)return !L->Area->Obstacles.ContainsByPredicate([&](const FS47Obstacle& O){return O.bCircle&&FMath::Abs(O.X-At.X)<.001&&FMath::Abs(O.Z-At.Z)<.001&&O.R>0;});
 return L->Area->Obstacles.ContainsByPredicate([&](const FS47Obstacle& O){return O.bCircle&&FMath::Abs(O.X-At.X)<.001&&FMath::Abs(O.Z-At.Z)<.001&&FMath::Abs(O.R-Radius)<.001;});
}

bool US47World::CopiesToTruck(const FS47Rect& C)
{
 // LAND-PLACES-FIXES-20261114: ReconcileFarm's test, on its own so that the self-test runs it (S47LandPlaceFixes::SelfTest)
 if(!C.bEnabled||C.MinX>=1e8||C.Id==TEXT("truck")||C.Id==TEXT("personalCar"))return false;
 for(const TCHAR* Own:{TEXT("door:"),TEXT("eastwing:"),TEXT("temp:"),TEXT("townuse:"),TEXT("landplace:")})if(C.Id.StartsWith(Own))return false;
 return !S47OpenLand::IsBoundaryLine(C.MinX,C.MaxX,C.MinZ,C.MaxZ);
}

void US47World::ReconcileFarm(bool bEnabled)
{
 EnsureLegs();if(!bLegsMade)return;
 if(auto* L=Legs.Find(TEXT("saro")))static_cast<FS47SaroDrive*>(L->Area.Get())->bFreeformFarm=bEnabled;
 S47OpenLand::SetLive(bEnabled);
 if(M&&M->Web)S47OpenLand::ReconcileFence(M->Web,S47OpenLand::Live(),Area);
 if(!bFarmObstaclesReady)
 {
  for(const FString& Id:{FString(TEXT("saro")),FString(TEXT("road"))})if(auto* L=Legs.Find(Id))
  {
   const FVector O=Id==TEXT("saro")?FVector(-24,0,300):FVector(8000,0,0);auto& Obs=L->Area->Obstacles;auto& Controlled=FarmControlledObstacles.FindOrAdd(Id);
   const double GateZ=S47RoadTerrain::RanchZ(21)+O.Z,G0=GateZ-3.4,G1=GateZ+3.4;const int32 Num=Obs.Num();
   auto Add=[&](FS47Obstacle B){const int32 Index=Obs.Add(B);Controlled.Add({-Index-1,B});};
   for(int32 I=0;I<Num;++I)
   {
    // Freeform's open land: nothing long and thin holds the truck (the highway's fences, their caps across it at z -120 and 2700, the pasture's, the unseen walls behind the town).
    if(!S47OpenLand::Off()&&!Obs[I].bCircle&&S47OpenLand::IsBoundaryLine(Obs[I].MinX,Obs[I].MaxX,Obs[I].MinZ,Obs[I].MaxZ)){Controlled.Add({I,Obs[I]});continue;}
    const auto B=Obs[I];if(B.bCircle||FMath::Abs((B.MinX+B.MaxX)*.5-(21+O.X))>.2||B.MaxX-B.MinX>.5||B.MinZ>=G1||B.MaxZ<=G0)continue;
    Controlled.Add({I,B}); // Retire only this exact gate/fence span in Freeform; preserve its outside spans.
    if(B.MinZ<G0)Add(FS47Obstacle::Box(B.MinX,B.MaxX,B.MinZ,G0));
    if(B.MaxZ>G1)Add(FS47Obstacle::Box(B.MinX,B.MaxX,G1,B.MaxZ));
   }
   auto Box=[&](double X0,double X1,double Z0,double Z1){Add(FS47Obstacle::Box(X0+O.X,X1+O.X,Z0+O.Z,Z1+O.Z));};
   // Solid exteriors stay solid. This delivery opens the farm grounds, not the background shed interiors.
   for(const FBox2D& Wall:S47FarmHouse::Solids())Box(Wall.Min.X,Wall.Max.X,Wall.Min.Y,Wall.Max.Y);
   // The new buildings' real walls with the barn's door left open, or the two old boxes when their meshes are missing.
   if(S47FarmBuildings::Available())for(const FBox2D& Solid:S47FarmBuildings::Obstacles())Box(Solid.Min.X,Solid.Max.X,Solid.Min.Y,Solid.Max.Y);
   else{Box(101,115,187,197);Box(126,146,164,177);}
   // FENCES-INVISIBLE-20261108: the old stock tank's box (Story's, 3 m round road 152,200) held the truck where nothing stands in
   // Freeform; the new tower and tank (S47FarmWindmill) are where they are drawn.
   if(S47FarmWindmill::Available())
   {
    for(const FBox2D& Foot:S47FarmWindmill::Footprints())Box(Foot.Min.X,Foot.Max.X,Foot.Min.Y,Foot.Max.Y);
    const FVector3d Tank=S47FarmWindmill::TankRound();Add(FS47Obstacle::Circle(Tank.X+O.X,Tank.Y+O.Z,Tank.Z));
   }
   else Box(148,156,196,204);
   Box(30,30,215,265);Box(80,80,215,265);Box(30,80,265,265);Box(30,66,215,215);Box(75,80,215,215);
   // FARM-AIR-20261106-13: what stands about the yard and in the barn and the shed now (S47FarmDressing), with the same lists as the fences
   // above: on in Freeform, off in Story. None while its meshes are not imported.
   for(const S47FarmDressing::FSolid& Solid:S47FarmDressing::Solids())
   {
    if(Solid.bCircle)Add(FS47Obstacle::Circle(Solid.X+O.X,Solid.Z+O.Z,Solid.R));else Box(Solid.MinX,Solid.MaxX,Solid.MinZ,Solid.MaxZ);
   }
   // The truck has only ever been able to reach what stood by its roads, and its lists hold no more than that. Off them, all that holds a walker holds it too.
   if(!S47OpenLand::Off()&&M&&M->Web)
   {
    auto Solid=[&](double X0,double X1,double Z0,double Z1)
    {
     for(const FS47Obstacle& Have:Obs)if(!Have.bCircle&&FMath::Abs(Have.MinX-X0)<.01&&FMath::Abs(Have.MaxX-X1)<.01&&FMath::Abs(Have.MinZ-Z0)<.01&&FMath::Abs(Have.MaxZ-Z1)<.01)return;
     Add(FS47Obstacle::Box(X0,X1,Z0,Z1));
    };
    for(const FS47Rect& C:M->Web->CollidersMutable(Id))
    {
     if(!CopiesToTruck(C))continue; // (temp:, townuse: M4's own, S47TownSites puts them in the truck's list itself; landplace: the windmill's, S47LandWindmill puts its own in)
     // FENCES-INVISIBLE-20261108: a cow's walk box has its own circle in the truck's list, which goes with the cow (S47Herd); a copy
     // made here stayed where the cow stood when the farm opened, and held the truck in the empty pasture.
     const double CX=(C.MinX+C.MaxX)*.5,CZ=(C.MinZ+C.MaxZ)*.5,CR=(C.MaxX-C.MinX)*.5;
     if(Obs.ContainsByPredicate([&](const FS47Obstacle& Have){return Have.bCircle&&FMath::Abs(Have.X-CX)<.01&&FMath::Abs(Have.Z-CZ)<.01&&FMath::Abs(Have.R-CR)<.02;}))continue;
     Solid(C.MinX,C.MaxX,C.MinZ,C.MaxZ);
    }
    if(Id==TEXT("saro"))
    {
     // MakeLands' walls with no collider of their own (the zones keep the walker from them), its slabs, the array's and the site's fences; the pad is reached by its ramp only.
     // SARO-GEN-RAMP-20261109: the pad's sides and the ramp's sides are separate lines. The truck keeps to the ramp by all four; one on
     // foot is held by the ramp's two in nothing (OnLand: S47OpenLand::TruckRampSide), they were the invisible wall Tom met at x 6.87.
     for(const FS47Box2& Wall:TArray<FS47Box2>{{-6.7,6.7,-5.9,5.9},{-6.6,2.6,5.8,11.1},{-7.75,-6.0,4.75,6.65},{12.6,19.2,-6.0,1.0},{6.3,11.0,-.6,3.4},{8.0,11.0,-19.6,-.6},{11.0,12.6,-13.4,-8.6},{11.0,12.6,-1.9,-.6},
      {-80,-28.6,-20,-20},{-19.4,60,-20,-20},{-18.6,46.5,34.5,34.5},{46.5,46.5,-19.9,34.5},{6.6,6.6,3.4,12.4},{6.6,6.6,12.4,16.6},{13,13,3.4,12.4},{13,13,12.4,16.6},{6.6,13,3.4,3.4}})
     {
      if(S47PlaylogFix::SiteFenceOpen()&&S47PlaylogFix::IsRanchFenceBox(Wall.MinX,Wall.MaxX,Wall.MinZ,Wall.MaxZ))continue; // CRIT-D254: the walker steps through it, so the truck is not held by it either
      Solid(Wall.MinX,Wall.MaxX,Wall.MinZ,Wall.MaxZ);
     }
    }
   }
  }
  bFarmObstaclesReady=true;
 }
  // Measured in the area whose leg it is, once each (what is drawn is that area's): SARO's in SARO, the road's on the road.
 {
 const FString Id=Area==TEXT("diner")?FString(TEXT("road")):Area;
 if(bEnabled&&bFarmObstaclesReady&&!S47OpenLand::Off()&&M&&M->Web&&M->Web->HighwayLandscapeReady()&&M->Web->Area()==Area&&(Id==TEXT("road")||Id==TEXT("saro"))&&!LowRocksMeasured.Contains(Id))
 {
  LowRocksMeasured.Add(Id);
  // HWY-WALL-20261113 (Tom, d68: off the highway toward the Baca windmill, the truck stopped dead against nothing at road 28 859): the
  // export's roadside rocks hold the truck with a circle each (roadPlaces.ts plants: "the big rocks the truck can hit"), but Freeform's
  // ground has risen round many of them, and that one stands 0.31 m over it, under the bonnet and unseen from the cab, at night not at
  // all. A rock that low is driven over: in Freeform its circle goes (Story keeps it). Measured here, once: each rock that is drawn,
  // its top over the ground the leg drives on. Rocks in road-world terms (the shared highway's canonical frame, S47HighwayLandscape).
  TArray<FVector> RockTops; // x, top y, z: road-world
   for(int32 N=0;N<M->Web->PartCount();++N)
   {
    const FS47WebNode* Node=M->Web->Node(N);
    // (any instanced thing small enough to be a rock: the export's rocks are one merged instance list per stretch, not named as such)
    auto* C=Node?Cast<UInstancedStaticMeshComponent>(Node->Comp.Get()):nullptr;UStaticMesh* Mesh=C?C->GetStaticMesh():nullptr;if(!Mesh||!C->IsVisible())continue;
    const FBox Local=Mesh->GetBoundingBox();if(Local.GetSize().GetMax()>300||C->GetInstanceCount()>5000)continue; // (not the grass)
    for(int32 K=0;K<C->GetInstanceCount();++K)
    {
     FTransform T;if(!C->GetInstanceTransform(K,T,true)||T.GetScale3D().GetMin()<=.01)continue;
     const FBox U=Local.TransformBy(T);
     const FVector Mid=S47HighwayLandscape::ToCanonical(M->Web->Area(),S47Three::ToThree(T.GetLocation()));
     const FVector Top=S47HighwayLandscape::ToCanonical(M->Web->Area(),S47Three::ToThree(FVector(U.GetCenter().X,U.GetCenter().Y,U.Max.Z)));
     RockTops.Add(FVector(Mid.X,Top.Y,Mid.Z));
    }
   }
  int32 LowRocks=0;
  if(auto* L=Legs.Find(Id))
  {
   {
    // (saro's world is the road-world less 8000 + SARO_IN_ROAD in x and less SARO_IN_ROAD in z: S47OpenLand::RoadOf)
    auto& Obs=L->Area->Obstacles;auto& Controlled=FarmControlledObstacles.FindOrAdd(Id);
    for(int32 I=0;I<Obs.Num();++I)
    {
     const FS47Obstacle& O=Obs[I];if(!O.bCircle||O.R<.25||O.R>.6)continue;
     double Rx=0,Rz=0;if(!S47OpenLand::RoadOf(Id,O.X,O.Z,Rx,Rz))continue;
     // the highest thing drawn on its middle: a pole or a post there keeps it
     double Top=-1e9;for(const FVector& P:RockTops)if(FMath::Square(P.X-8000-Rx)+FMath::Square(P.Z-Rz)<.15*.15)Top=FMath::Max(Top,P.Y);
     if(Top<-1e8||Top-L->Area->Height(O.X,O.Z)>=LowRockM)continue;
     Controlled.Add({I,O});++LowRocks;
    }
   }
  }
  UE_LOG(LogS47World,Display,TEXT("S47: Freeform: %d roadside rocks in the %s leg lower than %.2f m over the ground no longer hold the truck (%d small instances measured; HWY-WALL-20261113)"),LowRocks,*Id,LowRockM,RockTops.Num());
 }
 }
 const bool Changed=bFarmMode!=bEnabled;bFarmMode=bEnabled;
 // The road's walk has the same long fences as colliders of its own. Story needs them back.
 if(Changed&&!S47OpenLand::Off()&&M&&M->Web)for(FS47Rect& C:M->Web->CollidersMutable(TEXT("road")))if(S47OpenLand::IsBoundaryLine(C.MinX,C.MaxX,C.MinZ,C.MaxZ))C.bEnabled=!bEnabled;
 // FARM-GATE-20261109: each entry finds its own obstacle again before it is written. The lists' indices moved when something took
 // an obstacle out after they were read (SARO's stop sign, Caliche's ends), and the closed ranch gate stayed live in Freeform at the
 // slot below its own while its retired copy went over a neighbour: an invisible wall in the open gate, on foot and at the wheel.
 for(auto& Pair:FarmControlledObstacles)if(auto* L=Legs.Find(Pair.Key))S47FarmWorld::ApplyControlled(L->Area->Obstacles,Pair.Value,bEnabled); // (a circle by its middle: BLOCKERS-20261109's tank)
 if(Changed)Under.Reset();
}

void US47World::KeepParkedOutOfFarmWalls()
{
 FS47Truck* T=SaroTruckP.Get();
 if(!bFarmMode||bDriving||!T||(TruckAt!=TEXT("saro")&&TruckAt!=TEXT("motel"))||!S47FarmBuildings::Available())return;
 const FVector Origin(-24,0,300); // the saro frame of S47FarmWorld::RoadToArea
 const double RoadX=T->Position.X-Origin.X,RoadZ=T->Position.Z-Origin.Z;
 if(!S47FarmBuildings::OnPlot(RoadX,RoadZ,5))return;
 const FLegRec* L=Legs.Find(TEXT("saro"));if(!L||!L->Area)return;
 double Nx=T->Position.X,Nz=T->Position.Z;
 if(!S47FarmWorld::NearestClearTruckSpot(L->Area->Obstacles,T->Position.X,T->Position.Z,T->Rotation.Y,T->HalfWidth(),T->HalfLength(),Nx,Nz))return;
 if(FMath::IsNearlyEqual(Nx,T->Position.X)&&FMath::IsNearlyEqual(Nz,T->Position.Z))return;
 const double Y=T->Position.Y+S47RoadTerrain::SurfaceY(Nx-Origin.X,Nz-Origin.Z)-S47RoadTerrain::SurfaceY(RoadX,RoadZ);
 UE_LOG(LogTemp,Warning,TEXT("S47: farm buildings: parked truck stood in a wall at road %.2f %.2f, moved to %.2f %.2f"),RoadX,RoadZ,Nx-Origin.X,Nz-Origin.Z);
 MoveParked(Nx,Nz,T->Rotation.Y,Y);
}

void US47World::RefreshWingObstacles()
{
	if (!bLegsMade) return;
	FLegRec* L = Legs.Find(TEXT("saro"));
	if (L && L->Area) static_cast<FArrivalSaroDrive*>(L->Area.Get())->SyncWingObstacles();
}

int32 US47World::RemoveLandOut(const FString& InArea, double MinX, double MaxX, double MinZ, double MaxZ)
{
	if (Lands.IsEmpty()) MakeLands();
	FLand* L = Lands.Find(InArea); if (!L) return 0;
	return L->Out.RemoveAll([&](const FS47Box2& B) { return FMath::IsNearlyEqual(B.MinX, MinX) && FMath::IsNearlyEqual(B.MaxX, MaxX) && FMath::IsNearlyEqual(B.MinZ, MinZ) && FMath::IsNearlyEqual(B.MaxZ, MaxZ); });
}


bool US47World::AuditEastWingDrive(TArray<FString>& Lines)
{
 EnsureLegs();const FLegRec* Saro=Legs.Find(TEXT("saro"));
 bool Good=true;
 auto Check=[&](bool Pass,const TCHAR* What){Good&=Pass;Lines.Add(FString(Pass?TEXT("PASS / East wing drive: "):TEXT("FAIL / East wing drive: "))+What);};
 if(!Saro){Check(false,TEXT("SARO driving leg exists"));return false;}
 auto* DriveArea=static_cast<FArrivalSaroDrive*>(Saro->Area.Get());
 Check(DriveArea->ForecourtEnabled(),TEXT("native exterior parking surface exists"));if(!Good)return false;
 if(M&&M->Player&&Area==TEXT("saro"))
 {
  auto* P=M->Player.Get();const FVector SavedPos=P->Pos;const double SavedFloor=P->FloorY,SavedLift=P->Lift;
  for(bool West:{true,false})
  {
   const double StartX=West?6.0:13.6,Direction=West?1.:-1.;
   P->Pos=FVector(StartX,0,14.);P->FloorY=-.6;P->Lift=0;
   for(int32 I=0;I<30;++I)P->MoveBy(Direction*.02,0);
   Check(West?P->Pos.X<=6.6-P->Radius+.001:P->Pos.X>=13.+P->Radius-.001,TEXT("raised ramp side stops grounded feet at the visible edge"));
   P->Lift=.45; // jump-apex fixture; movement and edge clearance use production code
   for(int32 I=0;I<45;++I)P->MoveBy(Direction*.02,0);
   Check(West?P->Pos.X>6.65:P->Pos.X<12.95,TEXT("jump clearance admits exposed ramp side"));
   Check(FMath::IsNearlyEqual(LandY(West?6.7:12.9,14.),US47Night::SaroFloorAt(M->Web,9.8,14.),.001),TEXT("ramp side uses the same slope as its centre"));
   P->Pos=FVector(StartX,0,14.);P->FloorY=-.6;P->Lift=0;
   for(int32 I=0;I<100;++I)P->MoveBy(0,.02);
   Check(P->Pos.Z>15.95,TEXT("ground beside ramp remains walkable"));
   for(int32 I=0;I<60;++I)P->MoveBy(Direction*.02,0);
   Check(West?P->Pos.X>6.65:P->Pos.X<12.95,TEXT("low ramp side admits an ordinary step"));
  }
  P->Pos=SavedPos;P->FloorY=SavedFloor;P->Lift=SavedLift;
 }
 // Traverse the actual area with the production controller, including full-body obstacle
 // collision. These paths used to stop on the invisible x=32.6 garage-corridor boundary.
 auto Traverse=[&](const FVector& Start,double Heading,double Target,bool AlongX,const TCHAR* Label)
 {
  FS47DriveController P(nullptr,DriveArea);P.Place(Start,Heading);
  const double Begin=AlongX?Start.X:Start.Z;const bool Positive=Target>Begin;
  bool SurfaceOK=true,HeightOK=true;
  auto Reached=[&](){const double V=AlongX?P.Pos.X:P.Pos.Z;return Positive?V>=Target:V<=Target;};
  for(int32 I=0;I<720&&!Reached();++I)
  {
   P.Update(1./60.,{0,.3},FVector2D::ZeroVector);
   SurfaceOK&=DriveArea->Surface(P.Pos.X,P.Pos.Z).Kind==ES47SurfaceKind::Asphalt;
   HeightOK&=FMath::IsNearlyEqual(DriveArea->Height(P.Pos.X,P.Pos.Z),-.576,.005);
  }
  Lines.Add(FString::Printf(TEXT("MEASURE / %s: end=(%.2f,%.2f), asphalt=%d level=%d"),Label,P.Pos.X,P.Pos.Z,SurfaceOK,HeightOK));
  Check(Reached()&&SurfaceOK&&HeightOK,Label);
 };
 Traverse(FVector(14,-.576,20.5),-PI/2,36,true,TEXT("access road drives continuously east to the garage approach"));
 Traverse(FVector(36,-.576,16.2),PI/2,22,true,TEXT("full forecourt aisle drives west across all parking bays"));
 Traverse(FVector(21.5,-.576,16.2),0,9.5,false,TEXT("western paved frontage reaches the personnel entrance approach"));
 FS47DriveController StaffStop(nullptr,DriveArea);StaffStop.Place(FVector(S47SaroForecourt::SedanX,-.576,17.5),0);
 for(int32 I=0;I<480;++I)StaffStop.Update(1./60.,{0,.4},FVector2D::ZeroVector);
 // D37-SARO-EMPTY-20261109: no staff cars any more; the truck drives on into the empty bay past where the sedan's nose stopped it.
 Check(StaffStop.Pos.Z<14.5,TEXT("empty staff bay: no parked car stops the truck"));
 const FS47Box2 LotParking=FArrivalSaroDrive::ForecourtParking(0,1.05,2.75);
 Check(LotParking.Contains(21.5,10)&&!LotParking.Contains(20.5,10)&&!LotParking.Contains(35.4,17),TEXT("forecourt parking requires the full Jeep footprint on the apron"));
 if(!M||!M->IsFreeform())
 {
  Check(!DriveArea->GarageEnabled()&&DriveArea->Blocked(35.4,0),TEXT("Story keeps the garage closed to driving"));
  FS47DriveController ClosedGarage(nullptr,DriveArea);ClosedGarage.Place(FVector(35.4,-.576,15),0);
  for(int32 I=0;I<480;++I)ClosedGarage.Update(1./60.,{0,.4},FVector2D::ZeroVector);
  Check(ClosedGarage.Pos.Z>7.5&&ClosedGarage.Pos.Z<14,TEXT("Story reaches the exterior garage approach but its closed door stops the vehicle"));return Good;
 }
 Check(DriveArea->GarageEnabled(),TEXT("Freeform requires the real native floor and walls"));if(!Good)return false;
 Check(!DriveArea->Blocked(20,20)&&!DriveArea->Blocked(35.4,15)&&!DriveArea->Blocked(35.4,0),TEXT("access strip, forecourt and garage form one open corridor"));
 Check(DriveArea->Blocked(28,0),TEXT("other east-wing rooms remain outside the driving corridor"));
 // T16-10: a leaf opened after the drive leg last synced its obstacles must free the doorway on foot as well.
 if(M&&M->Web)
 {
  FS47Rect* Lock=M->Web->CollidersMutable(TEXT("saro")).FindByPredicate([](const FS47Rect& R){return R.Id==TEXT("eastwing:lock-service");});
  if(Lock)
  {
   auto InDoorway=[&]{for(const FS47Obstacle& O:DriveArea->Obstacles)if(!O.bCircle&&38.5>O.MinX&&38.5<O.MaxX&&1.75>O.MinZ&&1.75<O.MaxZ)return true;return false;};
   const bool WasOn=Lock->bEnabled;
   Lock->bEnabled=true;DriveArea->Blocked(35.4,0);const bool ShutBlocks=InDoorway();
   Lock->bEnabled=false;RefreshWingObstacles();const bool OpenFrees=!InDoorway();
   Lock->bEnabled=WasOn;RefreshWingObstacles();
   Check(ShutBlocks&&OpenFrees,TEXT("the east service doorway is an obstacle while its leaf is shut and clear once the leaf is open, without any driving"));
  }
 }
 Check(FMath::IsNearlyEqual(DriveArea->Height(35.4,0),0.,.001)&&FMath::IsNearlyEqual(DriveArea->Height(35.4,5.5),0.,.001)
  &&FMath::IsNearlyEqual(DriveArea->Height(35.4,7.5),-.288,.001)&&FMath::IsNearlyEqual(DriveArea->Height(35.4,9.5),-.576,.001),TEXT("wheel samples follow the garage floor and both ramp ends"));
 // Uses the production controller with its conservative default footprint, no actor or personal save.
 FS47DriveController Probe(nullptr,DriveArea);Probe.Place(FVector(35.4,0,15),0);
 for(int32 I=0;I<720&&Probe.Pos.Z>0;++I)Probe.Update(1./60.,{0,.28},FVector2D::ZeroVector);
 Check(Probe.Pos.Z<.2,TEXT("production drive controller follows the ramp corridor into the garage"));
 for(int32 I=0;I<480;++I)Probe.Update(1./60.,{0,1},FVector2D::ZeroVector);
 Check(Probe.Pos.Z>-3&&Probe.Pos.Z<0,TEXT("north wall stops the full vehicle footprint"));
 for(int32 I=0;I<1080&&Probe.Pos.Z<13;++I)Probe.Update(1./60.,{0,-1},FVector2D::ZeroVector);
 Check(Probe.Pos.Z>12.8,TEXT("vehicle can reverse out through the same opening"));
 Probe.Place(FVector(32.8,0,12),0);
 for(int32 I=0;I<480;++I)Probe.Update(1./60.,{0,.5},FVector2D::ZeroVector);
 Check(Probe.Pos.Z>7.7,TEXT("door jamb blocks an offset vehicle instead of clipping through the wall"));
 const FS47Box2 GarageParkingBounds=FArrivalSaroDrive::GarageParking(0,1.05,2.75);
 Check(GarageParkingBounds.Contains(35.4,0)&&!GarageParkingBounds.Contains(35.4,4)&&!GarageParkingBounds.Contains(32.2,0),TEXT("garage parking requires the complete Jeep footprint inside, not just its centre"));
 FS47SaroDrive Baseline({},{});
 Check(DriveArea->Blocked(8.9,8)==Baseline.Blocked(8.9,8)&&FMath::IsNearlyEqual(DriveArea->Height(8.9,8),Baseline.Height(8.9,8),.001),TEXT("original service pad remains unchanged"));
 return Good;
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Engine.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FS47CountyGroundTest, "S47.County.Ground",
 EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FS47CountyGroundTest::RunTest(const FString&)
{
 UWorld* Scene = nullptr;
 for (const auto& C : GEngine->GetWorldContexts())
  if (C.WorldType == EWorldType::Game && S47CountyMap::IsCountyE(C.World())) Scene = C.World();
 if (!TestNotNull(TEXT("Caliche_E game"), Scene)) return false;
 US47Main* Main = US47Main::Get(Scene);
 if (!TestTrue(TEXT("Active Freeform"),Main && Main->World && Main->Web && Main->Web->GetWorld()==Scene && Main->IsFreeform())) return false;
 auto* Drive = static_cast<FArrivalSaroDrive*>(Main->World->LegArea(TEXT("saro")));
 if (!TestTrue(TEXT("County leg"),Drive && Drive->CountyActive())) return false;
 AS47Web* Web = Main->Web.Get();
 int32 Hidden = 0, SkyOff = 0, Cross = 0;
 for (AActor* Actor : Scene->PersistentLevel->Actors)
 {
  if (!IsValid(Actor)) continue;
  if (Actor->ActorHasTag(TEXT("Caliche6B.Road_TownCross")))
  {
   ++Cross;
   TestTrue(TEXT("Caliche evening tint at live junction"), S47CountyMap::TownLightWeight(Web, S47Three::ToThree(Actor->GetActorLocation())) > .99);
  }
  if (Actor->ActorHasTag(TEXT("S47Pilot.Pilot.Sky")) && Actor->IsHidden()
      && Actor->GetRootComponent() && !Actor->GetRootComponent()->IsVisible()) ++SkyOff;
  if (Actor->IsHidden() && !Actor->GetActorEnableCollision() && Actor->Tags.ContainsByPredicate([](FName Id){return Id.ToString().StartsWith(TEXT("Caliche6B.Array."));})) ++Hidden;
 }
 TestEqual(TEXT("No town tint at SARO"), S47CountyMap::TownLightWeight(Web, FVector::ZeroVector), 0.);
 TestEqual(TEXT("Unique town marker"), Cross, 1);
 TestEqual(TEXT("Sky preview disabled"), SkyOff, 1);
 TestEqual(TEXT("All preview parts hidden"), Hidden, 108);
 TArray<UPrimitiveComponent*> Parts;
 Web->DishComponents(Parts);
 if (!TestEqual(TEXT("Live antenna groups"), Parts.Num(), 4)) return false;
 for (UPrimitiveComponent* Part : Parts)
 {
  auto* Live = Cast<UInstancedStaticMeshComponent>(Part);
  if (!TestTrue(TEXT("Visible articulated instances"), Live && Live->IsVisible() && !Live->bHiddenInGame && Live->GetInstanceCount()==27)) return false;
 }
 FString Profile;
 if (!TestTrue(TEXT("Isolated array smoke run"), FApp::IsUnattended() && FParse::Param(FCommandLine::Get(), TEXT("S47SmokeTest"))
     && FParse::Value(FCommandLine::Get(), TEXT("UserDir="), Profile) && Profile.StartsWith(TEXT("/tmp/s47-ap2-case-"))
     && !Profile.Contains(TEXT("..")) && FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()), Profile))) return false;
 {
  // Only exercise motion in the disposable smoke process. Read back the actual drawn instances.
  Web->SnapDishes(23., 17.);
  TArray<FTransform> Poses;
  for (auto* Part : Parts)
   for (int32 I=0; I<27; ++I)
    if (!TestTrue(TEXT("Initial pose"), CastChecked<UInstancedStaticMeshComponent>(Part)->GetInstanceTransform(I, Poses.AddDefaulted_GetRef(), true))) return false;
  Web->SnapDishes(117., 58.);
  int32 N = 0, Rotated = 0;
  for (auto* Part : Parts)
  {
   auto* Live = CastChecked<UInstancedStaticMeshComponent>(Part);
   const bool bFixed = Live->GetStaticMesh()->GetName() == TEXT("SM_AnyDish_Base");
   for (int32 I=0; I<27; ++I)
   {
    FTransform Pose;
    if (!TestTrue(TEXT("Live pose"), Live->GetInstanceTransform(I, Pose, true))) return false;
    const auto& Old = Poses[N++];
    TestTrue(TEXT("Stationary axis"), Pose.GetLocation().Equals(Old.GetLocation(), .1));
    const bool bTurn = !Pose.GetRotation().Equals(Old.GetRotation(), .001);
    TestTrue(TEXT("Only moving parts rotate"), bTurn != bFixed);
    Rotated += int32(bTurn);
   }
  }
  TestEqual(TEXT("Turning components"), Rotated, 81);
  UE_LOG(LogS47World, Display, TEXT("S47 County rig test: hidden=%d moved=%d skyOff=%d town=%d"), Hidden, Rotated, SkyOff, Cross);
 }
 TSet<FName> Seen;
 int32 Asphalt = 0, Gravel = 0, Probes = 0;
 double MaxMiss = 0., Low = 1e9, High = -1e9, Moved = 0.;
 for (const auto& BandRef : Drive->County.Bands)
 {
  auto* Band = BandRef.Get();
  if (!Band || Band->GetFName() != TEXT("PilotPavement")) continue;
  const auto* Tag = Band->GetOwner()->Tags.FindByPredicate([](FName Id){return Id.ToString().StartsWith(TEXT("Caliche6B.Road_"));});
  if (!Tag || Seen.Contains(*Tag) || Band->GetInstanceCount()<1) { AddError(TEXT("Missing or repeated lane"));return false; }
  Seen.Add(*Tag);
  const int32 Mid = Band->GetInstanceCount()/2;
  for (int32 Index : {Mid/2, Mid, (Mid+Band->GetInstanceCount())/2})
  {
   FTransform T;
   if (!Band->GetInstanceTransform(Index,T,true)) { AddError(Tag->ToString());return false; }
   const FVector P = S47Three::ToThree(T.GetLocation());
   FCountyGround::FSample Contact;
   const bool bHit = Drive->County.Sample(P.X,P.Z,Contact);
   const double Y = Drive->Height(P.X,P.Z);
   const bool bBlocked = Drive->Blocked(P.X,P.Z);
   if (!bHit || !Contact.bPavement || bBlocked || !FMath::IsFinite(Y) || FMath::Abs(Y-P.Y) > .10)
    AddError(FString::Printf(TEXT("%s index %d: lane %.3f ground %.3f hit=%d road=%d blocked=%d"),
     *Tag->ToString(),Index,P.Y,Y,bHit,Contact.bPavement,bBlocked));
   MaxMiss = FMath::Max(MaxMiss,FMath::Abs(Y-P.Y));
   Low = FMath::Min(Low,Y); High = FMath::Max(High,Y); ++Probes;
   if (Index != Mid) continue;
   const auto Kind = Drive->Surface(P.X,P.Z).Kind;
   if (Kind == ES47SurfaceKind::Asphalt) ++Asphalt;
   if (Kind == ES47SurfaceKind::Gravel) ++Gravel;
   if (*Tag == TEXT("Caliche6B.Road_gate"))
   {
    // Advance the real controller against the live leg without moving the player's parked vehicle.
    const FVector Fwd = T.GetUnitAxis(EAxis::X);
    FS47DriveController Probe(nullptr,Drive);
    Probe.Place(P,FMath::Atan2(-Fwd.X,-Fwd.Y));
    for (int32 I=0;I<180;++I) Probe.Update(1./60.,{0.,.65},FVector2D::ZeroVector);
    Moved = FVector2D(Probe.Pos.X-P.X,Probe.Pos.Z-P.Z).Size();
   }
  }
 }
 UE_LOG(LogS47World,Display,TEXT("S47 County ground: roads=%d asphalt=%d gravel=%d probes=%d low=%.3f high=%.3f max_diff=%.4f moved=%.2f"),
  Seen.Num(),Asphalt,Gravel,Probes,Low,High,MaxMiss,Moved);
 TestEqual(TEXT("Road owners"),Seen.Num(),21);
 TestEqual(TEXT("Asphalt"),Asphalt,8);
 TestEqual(TEXT("Gravel"),Gravel,13);
 TestTrue(TEXT("Elevation span"), High-Low > 80.);
 TestTrue(TEXT("Drive controller moves on gate"), Moved>3.);
 TestTrue(TEXT("Missing ground blocks travel"), Drive->Blocked(10000.,10000.));
 if (FParse::Param(FCommandLine::Get(), TEXT("S47CountySites")))
 {
  AS47Walker* Player = Main->Player.Get();
  if (!TestNotNull(TEXT("Freeform walker"), Player)) return false;
  TMap<FString,AActor*> Sites;
  for (AActor* Actor : Scene->PersistentLevel->Actors)
  {
   if (!IsValid(Actor) || !FCountyGround::IsSite(Actor)) continue;
   for (FName Tag : Actor->Tags)
   {
    FString Name = Tag.ToString();
    if (!Name.RemoveFromStart(TEXT("S47County."))) continue;
    if (Sites.Contains(Name)) { AddError(TEXT("Repeated ID ")+Name); return false; }
    Sites.Add(Name,Actor);
   }
  }
  auto Top = [](const AActor* Part) { return (Part->GetActorLocation().Z + 50.*Part->GetActorScale3D().Z)*.01; };
  int32 Open = 0;
  const double OriginalFloor = Player->FloorY;
  auto Passage = [&](const FString& DoorName, const FString& FloorName)
  {
   auto* Door = Sites.FindRef(DoorName);
   auto* Floor = Sites.FindRef(FloorName);
   if (!Door || !Floor) { AddError(TEXT("No door/floor: ") + DoorName + TEXT("/") + FloorName); return; }
   const FVector At = S47Three::ToThree(Door->GetActorLocation());
   Player->FloorY = Top(Floor);
   const double Surface = Player->GroundAt(At.X,At.Z,Player->FloorY);
   if (!Player->Walkable(At.X,At.Z) || !Main->World->OnLand(At.X,At.Z) || FMath::Abs(Surface-Player->FloorY)>.03)
   {
    AddError(FString::Printf(TEXT("%s blocked or wrong floor at %s expected %.3f measured %.3f"),
     *DoorName,*At.ToString(), Player->FloorY,Surface));
    return;
   }
   ++Open;
  };
  for (auto Id : {TEXT("E1a"),TEXT("E1b"),TEXT("E2"),TEXT("E3"),TEXT("E4")})
   Passage(FString(TEXT("Town.Cinema.Header."))+Id,TEXT("Town.Cinema.Floor"));
  for (auto Id : {TEXT("E1"),TEXT("E2"),TEXT("E3")})
  {
   Passage(FString(TEXT("Town.Sheriff.Header."))+Id,TEXT("Town.Sheriff.Floor"));
   Passage(FString(TEXT("Town.School.Header."))+Id,TEXT("Town.School.Floor"));
  }
  Passage(TEXT("Town.School.Header.E4"),TEXT("Town.School.Basement.Floor"));
  for (auto Id : {TEXT("D01"),TEXT("D02"),TEXT("D03"),TEXT("D04"),TEXT("D05")})
   Passage(FString(TEXT("Town.Diner.Header."))+Id,TEXT("Town.Diner.Floor"));
  for (const FString Place : {TEXT("Town.Church"),TEXT("Ranch.House"),TEXT("TrailerPark.Home01"),TEXT("oldPump.Shed"),
                              TEXT("loneTrailer.Trailer"),TEXT("testSite.Control"),TEXT("Motel.Office")})
   for (auto Side : {TEXT(".North.Header1"),TEXT(".South.Header1")}) Passage(Place+Side, Place+TEXT(".Floor"));
  Passage(TEXT("Motel.Wing.Header.Room06Front"),TEXT("Motel.Wing.Floor"));
  Passage(TEXT("Motel.Wing.Header.Room06Rear"),TEXT("Motel.Wing.Floor"));
  Passage(TEXT("Farm.House.S1_south.Header0"),TEXT("Farm.House.Floor"));
  Passage(TEXT("Farm.House.S1_north.Header0"),TEXT("Farm.House.Floor"));
  int32 Steps = 0;
  if (auto* Bottom = Sites.FindRef(TEXT("Town.School.S2.Landing")))
  {
   Player->FloorY = Top(Bottom);
   for (int32 I=17; I>=1; --I)
   {
    const FString Name = FString::Printf(TEXT("Town.School.S2.Run.%02d"),I);
    AActor* Step = Sites.FindRef(Name);
    if (!Step) { AddError(Name); break; }
    const FVector At = S47Three::ToThree(Step->GetActorLocation());
    const double Actual = Player->GroundAt(At.X,At.Z,Player->FloorY);
    if (!Player->Walkable(At.X,At.Z) || FMath::Abs(Actual-Top(Step))>.02)
    { AddError(FString::Printf(TEXT("%s blocked or wrong floor %.3f vs %.3f"),*Name, Actual, Top(Step))); break; }
    Player->FloorY = Actual;
    ++Steps;
   }
  }
  TestEqual(TEXT("Exterior stair treads"),Steps,17);
  TestEqual(TEXT("Clear thresholds"),Open,35);
  auto* Wall = Sites.FindRef(TEXT("Town.Diner.West.End"));
  auto* Floor = Sites.FindRef(TEXT("Town.Diner.Floor"));
  if (Wall && Floor)
  {
   const FVector At = S47Three::ToThree(Wall->GetActorLocation());
   Player->FloorY = Top(Floor);
   TestFalse(TEXT("Wall blocks feet"),Player->Walkable(At.X,At.Z));
   TestTrue(TEXT("Fallback parking probe blocked"),Drive->Blocked(At.X,At.Z));
   const auto* Vehicle = Main->World->SaroTruck();
   if (TestNotNull(TEXT("Jeep"),Vehicle))
    for (double Heading : {0., .82})
     TestTrue(TEXT("Wall blocks oriented Jeep"), Drive->County.SiteBlocked(At.X,At.Z,Top(Floor), Vehicle->HalfWidth(),1.96,Heading,Vehicle->HalfLength()));
  }
  else AddError(TEXT("Missing diner wall or floor"));
  int32 Tracks=0, Pads=0, Apron=0;
  // Ground contract at the centres of the actual editable pieces from the
  // outer gate to the garage. No movement, save writes or interaction calls.
  for (const auto& Ref : Drive->County.Bands)
  {
   const auto* Band=Ref.Get();
   if (!Band || Band->GetFName()!=TEXT("GarageGravel")) continue;
   FVector Previous=FVector::ZeroVector;
   for (int32 I=0;I<Band->GetInstanceCount();++I)
   {
    FTransform T;
    if (!Band->GetInstanceTransform(I,T,true)) {AddError(TEXT("Lost approach piece"));continue;}
    const FVector V=S47Three::ToThree(T.GetLocation());
    if (I && FVector::Dist(Previous,V)>2.05) AddError(TEXT("Disconnected driveway"));
    Previous=V;
    const double Walk=Player->GroundAt(V.X,V.Z,V.Y), Ride=Drive->Height(V.X,V.Z);
    if (FMath::Abs(V.Y-Walk)>.025 || FMath::Abs(V.Y-Ride)>.025 || Drive->Surface(V.X,V.Z).Kind!=ES47SurfaceKind::Gravel)
     AddError(FString::Printf(TEXT("Approach %d at %s foot=%.3f cab=%.3f"),I,*V.ToString(),Walk,Ride));
    else ++Apron;
   }
  }
  TestEqual(TEXT("Complete driveway from garage to gate"),Apron,69);
  UE_LOG(LogS47World,Display,TEXT("S47 County approach checked=%d"),Apron);
  for (const auto& Track : Drive->County.Spurs)
  {
   if (!Track.IsValid()) { AddError(TEXT("Detached field spur")); continue; }
   for (const double K : {-.4,0.,.4})
   {
    const FVector V=S47Three::ToThree(Track->GetComponentTransform().TransformPosition(FVector(100.*K,0.,0.)));
    FCountyGround::FSample S;
    if (Drive->County.Sample(V.X,V.Z,S) && S.Surface.Kind==ES47SurfaceKind::Gravel && FMath::Abs(S.Height-V.Y)<.012) ++Tracks;
    else AddError(TEXT("No gravel contact at ")+V.ToString());
   }
  }
  if (AActor* Deck=Sites.FindRef(TEXT("testSite.Pad.Slab")))
  {
   const FVector Center=S47Three::ToThree(Deck->GetActorLocation());
   double Last=0;
   for (int32 I=-28;I<=18;++I)
   {
    const double Height=Drive->Height(Center.X+I,Center.Z);
    if ((I>-28 && FMath::Abs(Height-Last)>.18) || (I==0 && FMath::Abs(Height-Top(Deck))>.012)
       || Drive->Blocked(Center.X+I,Center.Z) || !Main->World->SaroTruck()
       || Drive->County.SiteBlocked(Center.X+I,Center.Z,Height,Main->World->SaroTruck()->HalfWidth(),
           1.96,UE_DOUBLE_PI*.5,Main->World->SaroTruck()->HalfLength()))
     AddError(FString::Printf(TEXT("Drive deck x=%d height=%.3f previous=%.3f"),I,Height,Last));
    else ++Pads;
    Last=Height;
   }
  }
  TestEqual(TEXT("All gravel strips"),Tracks,12);
  TestEqual(TEXT("Continuous west to east crossing"),Pads,47);
  UE_LOG(LogS47World,Display,TEXT("S47 County tracks=%d deck=%d"),Tracks,Pads);
  Player->FloorY = OriginalFloor;
  UE_LOG(LogS47World, Display,TEXT("S47 County sites: ids=%d clear=%d stairs=%d"),Sites.Num(),Open,Steps);
  if (!HasAnyErrors() && Floor && FParse::Param(FCommandLine::Get(), TEXT("S47CountyStreetView")))
  {
   const FVector At = S47Three::ToThree(Floor->GetActorLocation());
   Player->FloorY = Top(Floor);
   Player->Place(At.X-11.,At.Z-16.,FMath::Atan2(-11.,-16.));
   TestTrue(TEXT("Street camera on foot"), Player->Walkable(Player->Pos.X, Player->Pos.Z));
  }
 }
 return !HasAnyErrors();
}
#endif
