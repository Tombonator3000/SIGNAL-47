#include "S47AlienPathWorld.h"
#include "S47Main.h"
#include "S47Props.h"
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
  FVector2D NoneAt=FVector2D::ZeroVector; // REVIEW4-20261125: where the player was when no room was found in reach
  bool bNoReach=false;                    // REVIEW4-20261125: none here because no room under a roof was in reach (looked for again)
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
 // REVIEW4-20261125 (s47.alien.PathRoomAnchor): outside SARO the anchor is the middle of the nearest room under a roof within
 // AnchorSeekM of the player; a room is taken when any of it is within RoomReachM of that, and with it every room of its building (a
 // room under a roof within BuildingGapM of one taken, so long as any of it is within BuildingReachM); none found: looked for again
 // once the player is ReanchorM from where it was looked for
 constexpr double AnchorSeekM=80.,BuildingGapM=1.2,BuildingReachM=RoomReachM*2.,ReanchorM=20.;
 // ROSWELL-HITS-20261125 (s47.alien.PathSaroProps): SARO's solid things with no rect of the walk, three.js x0 x1 z0 z1 (measured from the
 // export's meshes, geo_003.glb of 22 Oct 2026): a Roswell body's capsule meets each, the grid did not know them
 struct FSaroProp { double X0,X1,Z0,Z1; const TCHAR* Id; };
 const FSaroProp SaroProps[]={
  {7.03,8.01,-12.57,-12.52,TEXT("prop:arraySteps:railN")},  // geo 436: post at x 7.05 (-0.61..0.34) and rail (0.30..1.02) over the treads
  {7.03,8.01,-11.48,-11.43,TEXT("prop:arraySteps:railS")},
  {-5.58,-5.42,18.27,18.43,TEXT("prop:southFence:postW")},  // geo 449 (node #652's mesh): 1 m posts just south of the sign's rect
  {-1.78,-1.62,18.27,18.43,TEXT("prop:southFence:postE")},
  {26.10,27.90,6.35,6.55,TEXT("prop:staffLot:stopW")},      // dress/site/props: 0.13 m wheel stops before the wing's south wall
  {30.10,31.90,6.35,6.55,TEXT("prop:staffLot:stopE")},
  {30.04,32.13,10.58,13.18,TEXT("prop:staffLot:table")},    // dress/site/props: a table, top 0.5 m over the lot, its legs
  {0.80,1.07,17.28,17.84,TEXT("prop:south:postBase")},      // dress/site/props: 0.4 m base by the fence
 };
 inline double BoxDist(const FBox2D& B,const FVector2D& P)
 {
  const double Dx=FMath::Max3(0.,B.Min.X-P.X,P.X-B.Max.X),Dz=FMath::Max3(0.,B.Min.Y-P.Y,P.Y-B.Max.Y);
  return FMath::Sqrt(Dx*Dx+Dz*Dz);
 }
 inline double BoxGap(const FBox2D& A,const FBox2D& B)
 {
  const double Dx=FMath::Max3(0.,A.Min.X-B.Max.X,B.Min.X-A.Max.X),Dz=FMath::Max3(0.,A.Min.Y-B.Max.Y,B.Min.Y-A.Max.Y);
  return FMath::Sqrt(Dx*Dx+Dz*Dz);
 }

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
  const bool bLeaves=S47AlienPath::OpenLeavesOn();
  H=HashCombineFast(H,bLeaves?1u:0u);
  H=HashCombineFast(H,uint32(S47AlienPath::StepEdgesMode()*2+(S47AlienPath::SaroPropsOn()?1:0))); // ROSWELL-HITS-20261125
  for(const FS47Rect& C:Web->Colliders())
  {
   if(!C.bEnabled||C.Id.Contains(TEXT("lock-"))||C.Id.Contains(TEXT("leaf"),ESearchCase::IgnoreCase)||C.Id.Contains(TEXT("door"),ESearchCase::IgnoreCase))continue;
   if(bLeaves&&Web->IsOpenDoorLeaf(C))continue; // PATH-TEST2-20261125 (s47.alien.PathOpenLeaves), as Read
   if(bBounds&&(C.MaxX<Lo.X||C.MinX>Hi.X||C.MaxZ<Lo.Y||C.MinZ>Hi.Y))continue;
   Add(C);
  }
  return H;
 }

 // What the grid is read off: the walk's own rects and colliders as they stand now, the rooms under a roof, the walk's land.
 // bSeek: the anchor is looked for now (a new place, or again: REVIEW4-20261125); false when none was found (Anchor unchanged)
 bool Read(US47Main* M,AS47Walker* W,FVector2D& Anchor,bool bSeek,S47AlienPath::FInput& In)
 {
  AS47Web* Web=M->Web.Get();
  UWorld* World=Web->GetWorld();
  const bool bSaro=Web->Area()==TEXT("saro");
  const bool bWhole=!bSaro&&S47AlienPath::RoomAnchorOn(); // REVIEW4-20261125
  bool bFound=true;
  if(bSeek)Anchor=bSaro?FVector2D::ZeroVector:FVector2D(W->Pos.X,W->Pos.Z);
  // (REVIEW4-20261125: the zones that may be rooms, each asked about its roof at most once)
  struct FCand{int32 Zone;FBox2D Box;int8 Roof=-1;};
  TArray<FCand> Cands;
  const auto UnderRoof=[World,W](FCand& K)
  {
   if(K.Roof<0)
   {
    const FVector2D C=K.Box.GetCenter();
    FCollisionQueryParams Up(SCENE_QUERY_STAT(S47AlienPathRoof),true,W);
    FHitResult Roof;
    K.Roof=World->LineTraceSingleByChannel(Roof,S47Three::ToUE(FVector(C.X,W->FloorY+.6,C.Y)),S47Three::ToUE(FVector(C.X,W->FloorY+9.,C.Y)),ECC_Visibility,Up)?1:0;
   }
   return K.Roof==1;
  };
  const TArray<FS47Rect>& Zones=Web->Zones();
  for(int32 Zi=0;Zi<Zones.Num();++Zi)
  {
   const FS47Rect& Z=Zones[Zi];
   const FBox2D Box(FVector2D(Z.MinX,Z.MinZ),FVector2D(Z.MaxX,Z.MaxZ));
   const bool bDoor=Z.Id.EndsWith(TEXT("Door"))||Z.Id==TEXT("gate")||Z.Id.Contains(TEXT("threshold"),ESearchCase::IgnoreCase);
   if(!Z.bEnabled){if(bDoor)In.Shut.Add({Box,Z.Id});continue;} // (a shut door's zone: no way through; PATH-TEST2-20261125: kept for the audit)
   In.Walk.Add({Box,Z.Id});
   if(bDoor){In.Doors.Add({Box,Z.Id});continue;}
   const FVector2D Size=Box.GetSize();
   if(Size.X>30.||Size.Y>30.||!World)continue;
   Cands.Add({Zi,Box});
  }
  TArray<bool> Take;Take.Init(false,Cands.Num());
  if(bWhole)
  {
   // the anchor: the nearest room under a roof to the player (within AnchorSeekM)
   if(bSeek)
   {
    TArray<int32> Order;
    for(int32 K=0;K<Cands.Num();++K)if(BoxDist(Cands[K].Box,Anchor)<=AnchorSeekM)Order.Add(K);
    const FVector2D P=Anchor;
    Order.Sort([&Cands,&P](int32 A,int32 B){return BoxDist(Cands[A].Box,P)<BoxDist(Cands[B].Box,P);});
    bFound=false;
    for(const int32 K:Order)if(UnderRoof(Cands[K])){Anchor=Cands[K].Box.GetCenter();bFound=true;break;}
   }
   if(bFound)
   {
    // whole rooms in reach, then the rest of each building they are in
    for(int32 K=0;K<Cands.Num();++K)Take[K]=BoxDist(Cands[K].Box,Anchor)<=RoomReachM&&UnderRoof(Cands[K]);
    for(bool bMore=true;bMore;)
    {
     bMore=false;
     for(int32 K=0;K<Cands.Num();++K)
     {
      if(Take[K]||BoxDist(Cands[K].Box,Anchor)>BuildingReachM)continue;
      bool bNext=false;
      for(int32 J=0;J<Cands.Num()&&!bNext;++J)bNext=Take[J]&&BoxGap(Cands[J].Box,Cands[K].Box)<=BuildingGapM;
      if(bNext&&UnderRoof(Cands[K])){Take[K]=true;bMore=true;}
     }
    }
   }
  }
  else for(int32 K=0;K<Cands.Num();++K)Take[K]=FVector2D::Distance(Cands[K].Box.GetCenter(),Anchor)<=RoomReachM&&UnderRoof(Cands[K]); // (D209-TESTFIX: another place's room in the same walk)
  for(int32 K=0;K<Cands.Num();++K)
  {
   if(!Take[K])continue;
   // under a roof: a room
   const FS47Rect& Z=Zones[Cands[K].Zone];
   const FBox2D Box=Cands[K].Box;
   const FVector2D Size=Box.GetSize(),C=Box.GetCenter();
   const bool bControl=bSaro&&Z.Id.IsEmpty()&&Z.MinX<0&&Z.MaxX>0&&Z.MinZ<0&&Z.MaxZ>0&&Size.X<14.;
   const FString Name=bControl?FString(TEXT("control room")):Z.Id==TEXT("lab")?FString(TEXT("photo lab")):Z.Id==TEXT("office:roomZone")?FString(TEXT("office")):Z.Id==TEXT("saroToilet:room")?FString(TEXT("toilet"))
    :Z.Id.IsEmpty()?FString::Printf(TEXT("room at %.0f %.0f"),C.X,C.Y):Z.Id;
   In.Hull.Add({Box,Name});
   In.Rooms.Add({Box,Name});
  }
  const bool bLeaves=S47AlienPath::OpenLeavesOn();
  for(const FS47Rect& C:Web->Colliders())
  {
   // (not a door's lock or leaf: the door's own zone says whether it is a way through)
   if(!C.bEnabled||C.Id.Contains(TEXT("lock-"))||C.Id.Contains(TEXT("leaf"),ESearchCase::IgnoreCase)||C.Id.Contains(TEXT("door"),ESearchCase::IgnoreCase))continue;
   // PATH-TEST2-20261125 (s47.alien.PathOpenLeaves): nor an open web door's leaf, which has no id (SetDoor adds it while open)
   if(bLeaves&&Web->IsOpenDoorLeaf(C))continue;
   In.Solid.Add({FBox2D(FVector2D(C.MinX,C.MinZ),FVector2D(C.MaxX,C.MaxZ)),C.Id});
  }
  // ROSWELL-HITS-20261125 (s47.alien.PathSaroProps): and what stands there with no rect
  if(bSaro&&S47AlienPath::SaroPropsOn())for(const FSaroProp& P:SaroProps)In.Solid.Add({FBox2D(FVector2D(P.X0,P.Z0),FVector2D(P.X1,P.Z1)),FString(P.Id)});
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
  // ROSWELL-HITS-20261125 (s47.alien.PathStepEdges): the walk's own floor there, as AS47Walker::FloorAt asks it (a prop's floors, the open
  // land's ground, the area's floor; no ray: NaN where none of them says), and a step over a Roswell body's (FS47RoswellWorld::MaxStep)
  const int32 Edges=S47AlienPath::StepEdgesMode();
  if(Edges==2||(Edges==1&&bSaro))
  {
   In.EdgeM=.24;
   In.Ground=[Walker](double X,double Z)
   {
    const double None=std::numeric_limits<double>::quiet_NaN();
    if(!Walker.IsValid())return None;
    double Y=AS47Props::FloorAt(X,Z);
    if(!FMath::IsNaN(Y))return Y;
    if(Walker->LandFloor){Y=Walker->LandFloor(X,Z);if(!FMath::IsNaN(Y))return Y;}
    if(Walker->Floor){Y=Walker->Floor(X,Z);if(!FMath::IsNaN(Y))return Y;}
    return None;
   };
  }
  return bFound;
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
 // REVIEW4-20261125 (s47.alien.PathRoomAnchor): none here for want of a room in reach: looked for again once the player has gone on
 const bool bAgain=!bNewPlace&&S.bNoReach&&S47AlienPath::RoomAnchorOn()&&GFrameCounter-S.CheckedAt>=15&&FVector2D::Distance(FVector2D(W->Pos.X,W->Pos.Z),S.NoneAt)>ReanchorM;
 // has the walk changed? asked four times a second (and at once in a new place)
 if(bNewPlace||GFrameCounter-S.CheckedAt>=15)
 {
  S.CheckedAt=GFrameCounter;
  const uint32 Sign=Signature(Web,S.Grid);
  if(bNewPlace||bAgain||Sign!=S.Sign)
  {
   S47AlienPath::FInput In;
   const bool bFresh=bNewPlace||bAgain;
   Read(M,W,S.Anchor,bFresh,In);
   S.Sign=Sign;S.Web=Web;S.Area=Web->Area();
   S.bNone=In.Hull.Num()==0;
   if(bFresh)
   {
    S.bNoReach=S.bNone&&Web->Area()!=TEXT("saro")&&S47AlienPath::RoomAnchorOn();
    S.NoneAt=FVector2D(W->Pos.X,W->Pos.Z);
    if(bAgain&&!S.bNone)UE_LOG(LogS47AlienPath,Display,TEXT("S47: alien path: a room under a roof in reach of %s now (the player %.0f m on): the grid is read round %.0f %.0f"),*Web->Area(),ReanchorM,S.Anchor.X,S.Anchor.Y);
   }
   if(bFresh){S.Grid=S47AlienPath::FGrid();S.Grid.Begin(In);S.Frames=0;S.Seconds=0;S.bSaidReady=false;}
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
    if(S.bNone&&In.Hull.Num()==0&&S.bNoReach)UE_LOG(LogS47AlienPath,Display,TEXT("S47: alien path: no room under a roof within %.0f m of the player in %s: the figures move there as before (looked for again %.0f m on)"),AnchorSeekM,*S.Area,ReanchorM)
    else if(S.bNone&&In.Hull.Num()==0)UE_LOG(LogS47AlienPath,Display,TEXT("S47: alien path: no room under a roof found in %s: the figures move there as before"),*S.Area)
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
  // REVIEW4-20261125 (s47.alien.PathSettleSafe): a short rest finished now; and one begun again and again by a moving collider
  // (a cow) finished at once, so the parts are never left stale (bounded: the whole grid's fill at most, a few ms, once)
  if(S.Grid.Settling()&&S47AlienPath::SettleSafeOn()&&(S.Grid.SettleLeft()<=S47AlienPath::FGrid::SettleFinishWork||S.Grid.SettleRestarts()>=S47AlienPath::FGrid::SettleMaxRestarts))
  {
   const int32 Restarts=S.Grid.SettleRestarts();
   const double T1=FPlatformTime::Seconds();
   for(int32 N=0;N<8&&!S.Grid.Settle(1<<20);++N){}
   if(Restarts>=S47AlienPath::FGrid::SettleMaxRestarts)UE_LOG(LogS47AlienPath,Verbose,TEXT("S47: alien path: the parts of %s begun again %d times; finished at once (%.1f ms)"),*S.Area,Restarts,(FPlatformTime::Seconds()-T1)*1000.);
  }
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
