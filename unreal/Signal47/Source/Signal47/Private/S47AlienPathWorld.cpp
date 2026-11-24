#include "S47AlienPathWorld.h"
#include "S47Main.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47AlienPath,Log,All);

namespace S47AlienPathWorldLocal
{
 struct FState
 {
  S47AlienPath::FGrid Grid;
  TWeakObjectPtr<AS47Web> Web;
  FString Area,Said;
  TArray<FVector2D> Ways;
  FVector2D Anchor=FVector2D::ZeroVector; // D209-TESTFIX: the rooms are taken within RoomReachM of this (see Read)
  uint32 Sign=0;
  uint64 Frame=0,CheckedAt=0;
  int32 Frames=0;
  double Seconds=0;
  bool bBegun=false,bSaidReady=false,bAuditOk=false,bNone=false;
 };
 FState& State(){static FState S;return S;}
 // D209-TESTFIX: SARO's walk (and so its zones) holds far more than SARO: the motel's lot and office 650-720 m south, the antenna
 // field's aprons under their dishes 40-430 m north (each "under a roof" to the roof ray). Their bounds round all of it were far
 // past MaxCells (0.1 m cells), so FGrid::Begin left the grid empty ("reading the grid of saro: 0 by 0 m", then "still not read after
 // 1800 frames") and nothing ever pathed: INVASION's bodies moved as before and -S47InvasionPathTest never began. Only the rooms
 // within RoomReachM of the place's anchor make the grid (at SARO the control room's middle, 0 0; elsewhere where the player was
 // when the place was entered); the walk rects and colliders are all still read.
 constexpr double RoomReachM=40.;

 // What the walk's rects say now: every rect's place and whether it is on (a door opened, a leaf swung, a thing moved changes it).
 // PATH-TILES-20261125: a cow walking inside the bounds (S47Herd MoveObstacle at SARO) still changes it; FGrid::Refresh then reads
 // only the tiles its collider touches (s47.alien.PathTiles), so it is no longer the whole grid four times a second.
 // REVIEW3-20261125: only what Read takes (an enabled zone; an enabled collider not a door's lock or leaf) and, once the grid has
 // bounds, only colliders that reach into them (a cow walking the pasture outside SARO's grid read it all again four times a second)
 uint32 Signature(const AS47Web* Web,const S47AlienPath::FGrid& Grid)
 {
  const FVector2D Lo=Grid.BoundsMin(),Hi=Grid.BoundsMax();
  const bool bBounds=Hi.X>Lo.X&&Hi.Y>Lo.Y;
  uint32 H=GetTypeHash(Web->Area());
  const auto Add=[&H](const FS47Rect& R)
  {
   H=HashCombineFast(H,GetTypeHash(R.MinX));H=HashCombineFast(H,GetTypeHash(R.MaxX));H=HashCombineFast(H,GetTypeHash(R.MinZ));H=HashCombineFast(H,GetTypeHash(R.MaxZ));
   H=HashCombineFast(H,R.bEnabled?1u:0u);
  };
  for(const FS47Rect& Z:Web->Zones())if(Z.bEnabled)Add(Z);
  H=HashCombineFast(H,0x5eedu);
  for(const FS47Rect& C:Web->Colliders())
  {
   if(!C.bEnabled||C.Id.Contains(TEXT("lock-"))||C.Id.Contains(TEXT("leaf"),ESearchCase::IgnoreCase)||C.Id.Contains(TEXT("door"),ESearchCase::IgnoreCase))continue;
   if(bBounds&&(C.MaxX<Lo.X||C.MinX>Hi.X||C.MaxZ<Lo.Y||C.MinZ>Hi.Y))continue;
   Add(C);
  }
  return H;
 }

 // What the grid is read off: the walk's own rects and colliders as they stand now, the rooms under a roof, the walk's land.
 void Read(US47Main* M,AS47Walker* W,const FVector2D& Anchor,S47AlienPath::FInput& In)
 {
  AS47Web* Web=M->Web.Get();
  UWorld* World=Web->GetWorld();
  const bool bSaro=Web->Area()==TEXT("saro");
  for(const FS47Rect& Z:Web->Zones())
  {
   if(!Z.bEnabled)continue; // (a shut door's zone: no way through)
   const FBox2D Box(FVector2D(Z.MinX,Z.MinZ),FVector2D(Z.MaxX,Z.MaxZ));
   In.Walk.Add({Box,Z.Id});
   if(Z.Id.EndsWith(TEXT("Door"))||Z.Id==TEXT("gate")||Z.Id.Contains(TEXT("threshold"),ESearchCase::IgnoreCase)){In.Doors.Add({Box,Z.Id});continue;}
   const FVector2D Size=Box.GetSize(),C=Box.GetCenter();
   if(Size.X>30.||Size.Y>30.||!World)continue;
   if(FVector2D::Distance(C,Anchor)>RoomReachM)continue; // (D209-TESTFIX: another place's room in the same walk)
   // under a roof: a room
   FCollisionQueryParams Up(SCENE_QUERY_STAT(S47AlienPathRoof),true,W);
   FHitResult Roof;
   if(!World->LineTraceSingleByChannel(Roof,S47Three::ToUE(FVector(C.X,W->FloorY+.6,C.Y)),S47Three::ToUE(FVector(C.X,W->FloorY+9.,C.Y)),ECC_Visibility,Up))continue;
   const bool bControl=bSaro&&Z.Id.IsEmpty()&&Z.MinX<0&&Z.MaxX>0&&Z.MinZ<0&&Z.MaxZ>0&&Size.X<14.;
   const FString Name=bControl?FString(TEXT("control room")):Z.Id==TEXT("lab")?FString(TEXT("photo lab")):Z.Id==TEXT("office:roomZone")?FString(TEXT("office")):Z.Id==TEXT("saroToilet:room")?FString(TEXT("toilet"))
    :Z.Id.IsEmpty()?FString::Printf(TEXT("room at %.0f %.0f"),C.X,C.Y):Z.Id;
   In.Hull.Add({Box,Name});
   In.Rooms.Add({Box,Name});
  }
  for(const FS47Rect& C:Web->Colliders())
  {
   // (not a door's lock or leaf: the door's own zone says whether it is a way through)
   if(!C.bEnabled||C.Id.Contains(TEXT("lock-"))||C.Id.Contains(TEXT("leaf"),ESearchCase::IgnoreCase)||C.Id.Contains(TEXT("door"),ESearchCase::IgnoreCase))continue;
   In.Solid.Add({FBox2D(FVector2D(C.MinX,C.MinZ),FVector2D(C.MaxX,C.MaxZ)),C.Id});
  }
  // the east wing at SARO has no walk zones (its floor is the land, its walls colliders): its four rooms by their walls, named,
  // no hull. Wing lab, parts, calibration, garage: between the colliders eastwing:w, lab0, g0, e0 and n, s0, st0.
  if(bSaro)
  {
   const auto Find=[&In](const TCHAR* Id)->const S47AlienPath::FBoxId*{return In.Solid.FindByPredicate([Id](const S47AlienPath::FBoxId& R){return R.Id==Id;});};
   const S47AlienPath::FBoxId* Wl=Find(TEXT("eastwing:w"));const S47AlienPath::FBoxId* Lab=Find(TEXT("eastwing:lab0"));const S47AlienPath::FBoxId* Gar=Find(TEXT("eastwing:g0"));
   const S47AlienPath::FBoxId* N=Find(TEXT("eastwing:n"));const S47AlienPath::FBoxId* S0=Find(TEXT("eastwing:s0"));const S47AlienPath::FBoxId* St=Find(TEXT("eastwing:st0"));
   if(Wl&&Lab&&Gar&&N&&S0&&St)
   {
    const double X0=Wl->Box.Max.X,LabX=Lab->Box.GetCenter().X,GarX=Gar->Box.GetCenter().X,X1=N->Box.Max.X-(Wl->Box.Max.X-Wl->Box.Min.X);
    const double Z0=N->Box.Max.Y,Z1=S0->Box.Min.Y,StoreZ=St->Box.GetCenter().Y;
    In.Rooms.Add({FBox2D(FVector2D(X0,Z0),FVector2D(LabX,Z1)),FString(TEXT("wing lab"))});
    In.Rooms.Add({FBox2D(FVector2D(LabX,Z0),FVector2D(GarX,StoreZ)),FString(TEXT("wing parts"))});
    In.Rooms.Add({FBox2D(FVector2D(LabX,StoreZ),FVector2D(GarX,Z1)),FString(TEXT("wing calibration"))});
    In.Rooms.Add({FBox2D(FVector2D(GarX,Z0),FVector2D(X1,Z1)),FString(TEXT("garage"))});
   }
  }
  // the land: the walk's own open land (AS47Walker::Walkable's second answer; its zones are the rects above)
  const TWeakObjectPtr<AS47Walker> Walker=W;
  In.Land=[Walker](double X,double Z){return Walker.IsValid()&&Walker->OpenLand&&Walker->OpenLand(X,Z);};
 }
}

const TArray<FVector2D>& FS47AlienPathWorld::Ways(){return S47AlienPathWorldLocal::State().Ways;}
bool FS47AlienPathWorld::AuditOk(){return S47AlienPathWorldLocal::State().bAuditOk;}
FString FS47AlienPathWorld::Said(){return S47AlienPathWorldLocal::State().Said;}

const S47AlienPath::FGrid* FS47AlienPathWorld::Use(US47Main* M)
{
 using namespace S47AlienPathWorldLocal;
 FState& S=State();
 AS47Web* Web=M?M->Web.Get():nullptr;
 AS47Walker* W=M?M->Player.Get():nullptr;
 if(!Web||!W||!Web->IsLoaded())return nullptr;
 // once a frame, whoever asks
 if(S.Frame==GFrameCounter&&S.bBegun)return S.Grid.Ready()&&!S.bNone?&S.Grid:nullptr;
 S.Frame=GFrameCounter;
 const bool bNewPlace=!S.bBegun||S.Web.Get()!=Web||S.Area!=Web->Area();
 // has the walk changed? asked four times a second (and at once in a new place)
 if(bNewPlace||GFrameCounter-S.CheckedAt>=15)
 {
  S.CheckedAt=GFrameCounter;
  const uint32 Sign=Signature(Web,S.Grid);
  if(bNewPlace||Sign!=S.Sign)
  {
   S47AlienPath::FInput In;
   if(bNewPlace)S.Anchor=Web->Area()==TEXT("saro")?FVector2D::ZeroVector:FVector2D(W->Pos.X,W->Pos.Z);
   Read(M,W,S.Anchor,In);
   S.Sign=Sign;S.Web=Web;S.Area=Web->Area();
   S.bNone=In.Hull.Num()==0;
   if(bNewPlace){S.Grid=S47AlienPath::FGrid();S.Grid.Begin(In);S.Frames=0;S.Seconds=0;S.bSaidReady=false;}
   else{const double T0=FPlatformTime::Seconds();if(S.Grid.Refresh(In)){S.Frames=0;S.Seconds=0;S.bSaidReady=false;}if(S.Grid.Ready())UE_LOG(LogS47AlienPath,Verbose,TEXT("S47: alien path: the walk of %s changed, the grid worked out again in %.1f ms (%s)"),*S.Area,(FPlatformTime::Seconds()-T0)*1000.,
    S.Grid.LastTiles()<0?TEXT("whole"):*FString::Printf(TEXT("%d of %d tiles"),S.Grid.LastTiles(),S.Grid.TileCount()));}
   // D209-TESTFIX: rooms whose bounds are more than MaxCells (Begin leaves no cells): said at once, and none, as with no room
   if(!S.bNone&&!(S.Grid.BoundsMax().X>S.Grid.BoundsMin().X&&S.Grid.BoundsMax().Y>S.Grid.BoundsMin().Y))
   {
    S.bNone=true;
    UE_LOG(LogS47AlienPath,Warning,TEXT("S47: alien path: the rooms of %s within %.0f m span more than %d cells of %.1f m: no grid, the figures move as before"),*Web->Area(),RoomReachM,S47AlienPath::MaxCells,S47AlienPath::CellM);
   }
   S.bBegun=true;
   S.Sign=Signature(Web,S.Grid); // (REVIEW3-20261125: by the bounds it now has)
   const FVector2D Size=S.Grid.BoundsMax()-S.Grid.BoundsMin();
   S.Said=FString::Printf(TEXT("%s: %.0f by %.0f m, %d walk rects, %d colliders, %d rooms under a roof, %d rooms named, %d doors open"),*S.Area,Size.X,Size.Y,In.Walk.Num(),In.Solid.Num(),In.Hull.Num(),In.Rooms.Num(),In.Doors.Num());
   if(bNewPlace)
   {
    if(S.bNone&&In.Hull.Num()==0)UE_LOG(LogS47AlienPath,Display,TEXT("S47: alien path: no room under a roof found in %s: the figures move there as before"),*S.Area)
    else if(S.bNone){}
    else UE_LOG(LogS47AlienPath,Display,TEXT("S47: alien path: reading the grid of %s"),*S.Said);
   }
  }
 }
 if(S.bNone)return nullptr;
 if(!S.Grid.Ready())
 {
  // a slice a frame (3 ms), so nothing hitches; until it is read the figures move as before
  const double T0=FPlatformTime::Seconds();
  bool bDone=false;
  while(!bDone&&FPlatformTime::Seconds()-T0<.003){bDone=S.Grid.Build(1000);if(S.Grid.BoundsMax().X<=S.Grid.BoundsMin().X)break;}
  S.Seconds+=FPlatformTime::Seconds()-T0;++S.Frames;
  if(!bDone)
  {
   if(S.Frames==1800)UE_LOG(LogS47AlienPath,Warning,TEXT("S47: alien path: the grid of %s is still not read after %d frames (%.1f s of work); the figures move as before"),*S.Area,S.Frames,S.Seconds);
   return nullptr;
  }
 }
 // PATH-TILES-20261125: after colliders changed by tiles, the connected parts a slice a frame (2 ms), the grid in use meanwhile
 if(S.Grid.Settling())
 {
  const double T0=FPlatformTime::Seconds();
  while(!S.Grid.Settle(20000)&&FPlatformTime::Seconds()-T0<.002){}
 }
 if(!S.bSaidReady)
 {
  // read: the ways in (twelve places round its edge where a body may stand) and the audit, said once for the place
  S.bSaidReady=true;
  S.Ways.Reset();
  const FVector2D Lo=S.Grid.BoundsMin()+FVector2D(1.5,1.5),Hi=S.Grid.BoundsMax()-FVector2D(1.5,1.5);
  for(int32 I=0;I<12;++I)
  {
   const double T=(I%3+.5)/3.;
   FVector2D At=I<3?FVector2D(FMath::Lerp(Lo.X,Hi.X,T),Lo.Y):I<6?FVector2D(Hi.X,FMath::Lerp(Lo.Y,Hi.Y,T)):I<9?FVector2D(FMath::Lerp(Hi.X,Lo.X,T),Hi.Y):FVector2D(Lo.X,FMath::Lerp(Hi.Y,Lo.Y,T));
   if(S.Grid.Nearest(At,6.,At))S.Ways.Add(At);
  }
  TArray<FString> Lines;
  S.bAuditOk=S47AlienPath::Audit(S.Grid,S.Ways,Lines);
  UE_LOG(LogS47AlienPath,Display,TEXT("S47: alien path: grid of %s ready in %d frames (%.0f ms of work), %d ways in, %d connected parts; s47.invasion.Pathing %d, s47.alien.SharedPathing %d; audit %s"),*S.Area,S.Frames,S.Seconds*1000.,S.Ways.Num(),S.Grid.Parts(),
   int32(S47AlienPath::On()),int32(S47AlienPath::SharedOn()),S.bAuditOk?TEXT("ok"):TEXT("found something (the lines below; a shut door is one; where no way is found the figures move as before)"));
  for(const FString& L:Lines)
  {
   if(L.StartsWith(TEXT("FAIL")))UE_LOG(LogS47AlienPath,Display,TEXT("S47: alien path: audit: NOT OK %s"),*L.RightChop(5))
   else UE_LOG(LogS47AlienPath,Display,TEXT("S47: alien path: audit: %s"),*L);
  }
 }
 return &S.Grid;
}
