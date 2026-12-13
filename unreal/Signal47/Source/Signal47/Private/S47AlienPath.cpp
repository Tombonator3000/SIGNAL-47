#include "S47AlienPath.h"
#include "Algo/Reverse.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace S47AlienPathLocal
{
 TAutoConsoleVariable<int32> CVarPathing(TEXT("s47.invasion.Pathing"),1,
  TEXT("INVASION-PATH-20261124: 1 (the default): INVASION's figures find their way over a grid of the arena's real walk (rooms, doors, thresholds, furniture), slide along walls, keep room between them, wait at a narrow place, and are freed when held. 0: as it was (room boxes, one probe ahead, through whatever holds it)."));
 TAutoConsoleVariable<int32> CVarPathDebug(TEXT("s47.invasion.PathDebug"),0,
  TEXT("INVASION-PATH-20261124: 1: each figure's state in the log every 2 s (S47: inv ai: id, room, target, path length, stuck time, replans) and its way drawn. 0 (the default): nothing."));
 constexpr uint16 DistCap=3000;
 inline bool InBox(const FBox2D& B,double X,double Z,double Grow=0){return X>=B.Min.X-Grow&&X<=B.Max.X+Grow&&Z>=B.Min.Y-Grow&&Z<=B.Max.Y+Grow;}
 // How far apart two boxes are (0: they touch or overlap).
 inline double BoxGap(const FBox2D& A,const FBox2D& B)
 {
  const double Dx=FMath::Max3(0.,A.Min.X-B.Max.X,B.Min.X-A.Max.X),Dz=FMath::Max3(0.,A.Min.Y-B.Max.Y,B.Min.Y-A.Max.Y);
  return FMath::Sqrt(Dx*Dx+Dz*Dz);
 }
 // The cells a span A..B covers along one side of the grid (false: none). (PATH-TILES-20261125: one rule for Finish and the tiles.)
 inline bool SpanCells(double A,double B,double Origin,int32 N,int32& I0,int32& I1)
 {
  I0=FMath::Clamp(FMath::FloorToInt32((A-Origin)/S47AlienPath::CellM),0,N-1);I1=FMath::Clamp(FMath::FloorToInt32((B-Origin)/S47AlienPath::CellM),0,N-1);
  return B>Origin&&A<Origin+N*S47AlienPath::CellM&&B>A;
 }
 // A collider's own hash, mixed so that a sum of them is a fair signature of a tile whatever the order.
 inline uint32 BoxHash(const FBox2D& B)
 {
  uint32 K=HashCombineFast(HashCombineFast(GetTypeHash(B.Min.X),GetTypeHash(B.Min.Y)),HashCombineFast(GetTypeHash(B.Max.X),GetTypeHash(B.Max.Y)));
  K^=K>>16;K*=0x85ebca6bu;K^=K>>13;K*=0xc2b2ae35u;K^=K>>16;
  return K;
 }
 inline bool SameBoxes(const TArray<S47AlienPath::FBoxId>& A,const TArray<S47AlienPath::FBoxId>& B)
 {
  if(A.Num()!=B.Num())return false;
  for(int32 I=0;I<A.Num();++I)if(!(A[I].Box==B[I].Box)||A[I].Id!=B[I].Id)return false;
  return true;
 }
 struct FOpenNode{float F;int32 I;};
 struct FOpenLess{bool operator()(const FOpenNode& A,const FOpenNode& B)const{return A.F<B.F;}};
}

bool S47AlienPath::On(){return S47AlienPathLocal::CVarPathing.GetValueOnAnyThread()!=0;}
namespace S47AlienPathLocal
{
 TAutoConsoleVariable<int32> CVarShared(TEXT("s47.alien.SharedPathing"),1,
  TEXT("ALIEN-PATH-20261124: 1 (the default): Freeform's figures use the shared way-finding too (S47AlienPath: the brain's watchers and night-5 encounters slide along walls and go round by the doors; the Roswell bodies are offered its route first, each leg still proved by their own physical test). Only the way from A to B changes. 0: they move as they did."));
}
bool S47AlienPath::SharedOn(){return S47AlienPathLocal::CVarShared.GetValueOnAnyThread()!=0;}
namespace S47AlienPathLocal
{
 TAutoConsoleVariable<int32> CVarTiles(TEXT("s47.alien.PathTiles"),1,
  TEXT("PATH-TILES-20261125: 1 (the default): when only colliders change in the alien path grid (a cow walking at SARO), only the tiles they touch are read again, the room for a body worked out round them, and the connected parts a slice a frame, so nothing hitches. 0: the whole grid worked out again at once, as before."));
}
bool S47AlienPath::TilesOn(){return S47AlienPathLocal::CVarTiles.GetValueOnAnyThread()!=0;}
namespace S47AlienPathLocal
{
 TAutoConsoleVariable<int32> CVarSettleSafe(TEXT("s47.alien.PathSettleSafe"),1,
  TEXT("REVIEW4-20261125: 1 (the default): while the alien path grid's connected parts are worked out again after a collider moved (s47.alien.PathTiles), a way is still looked for where the old parts say none and two open places count as joined (nobody is put back on stale parts); a fill under way goes on through a change that cannot touch what it has read, and a short rest is finished at once. 0: as before."));
 TAutoConsoleVariable<int32> CVarFirmParts(TEXT("s47.alien.PathFirmParts"),1,
  TEXT("REVIEW4-20261125: 1 (the default): a firm way (the Roswell bodies') with no way over firm ground is refused at once by the firm connected parts (or a goal on ground the walk refuses), not after 120000 cells looked at. 0: as before."));
 TAutoConsoleVariable<int32> CVarRoomAnchor(TEXT("s47.alien.PathRoomAnchor"),1,
  TEXT("REVIEW4-20261125: 1 (the default): outside SARO the alien path grid is read round the nearest room under a roof to the player, whole buildings in it; with none in reach it is looked for again once the player has gone 20 m on. 0: as before (the rooms whose middle is within 40 m of where the player stood on arriving)."));
}
bool S47AlienPath::SettleSafeOn(){return S47AlienPathLocal::CVarSettleSafe.GetValueOnAnyThread()!=0;}
bool S47AlienPath::FirmPartsOn(){return S47AlienPathLocal::CVarFirmParts.GetValueOnAnyThread()!=0;}
bool S47AlienPath::RoomAnchorOn(){return S47AlienPathLocal::CVarRoomAnchor.GetValueOnAnyThread()!=0;}
namespace S47AlienPathLocal
{
 TAutoConsoleVariable<int32> CVarOpenLeaves(TEXT("s47.alien.PathOpenLeaves"),1,
  TEXT("PATH-TEST2-20261125: 1 (the default): the leaf of a door that stands open is no wall in the alien path grid, as a named leaf already was not (SARO's open corridor door and the service cabinet cut the corridor east of it off: the passing bay, the Operations office, the restroom). 0: as before (an open web door's leaf, which has no id, a collider)."));
}
bool S47AlienPath::OpenLeavesOn(){return S47AlienPathLocal::CVarOpenLeaves.GetValueOnAnyThread()!=0;}
namespace S47AlienPathLocal
{
 TAutoConsoleVariable<int32> CVarStepEdges(TEXT("s47.alien.PathStepEdges"),1,
  TEXT("ROSWELL-HITS-20261125: where the walk's own floor steps by more than a Roswell body's stair step (0.24 m) between two cells side by ")
  TEXT("side (the raised walk's kerb by the array steps, a stair's open side, a plinth), the ground within 0.2 m of it is Soft in the grid of ")
  TEXT("the place (a firm way goes round it, INVASION's figures cross it at a cost), not in a door's zone: at SARO (1), everywhere (2), ")
  TEXT("nowhere (0, as before: the grid had no heights, and its firm way ran over a kerb the body's physical test then refused)."));
 TAutoConsoleVariable<int32> CVarSaroProps(TEXT("s47.alien.PathSaroProps"),1,
  TEXT("ROSWELL-HITS-20261125: SARO's solid things the walk has no rect for are solids of the grid: the array steps' two handrails (they ")
  TEXT("stand 0.3-1.0 m over the treads at z -12.55 and -11.45), the south fence's end posts at x -5.5 and -1.7 (path4: \"node #652 at -1.76 ")
  TEXT("0.10 18.41\"), the staff lot's wheel stops, the table by the lot and a post base (1); or not (0, as before)."));
}
int32 S47AlienPath::StepEdgesMode(){return FMath::Clamp(S47AlienPathLocal::CVarStepEdges.GetValueOnAnyThread(),0,2);}
bool S47AlienPath::SaroPropsOn(){return S47AlienPathLocal::CVarSaroProps.GetValueOnAnyThread()!=0;}
bool S47AlienPath::DebugOn(){return S47AlienPathLocal::CVarPathDebug.GetValueOnAnyThread()!=0;}
bool S47AlienPath::TestFlag()
{
 static const bool bOn=FParse::Param(FCommandLine::Get(),TEXT("S47InvasionPathTest"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47SelfTest"));
 return bOn;
}
bool S47AlienPath::TestRoswellStrict(){static const bool b=FParse::Param(FCommandLine::Get(),TEXT("S47InvasionPathTestRoswell"));return b;}

// ---------------- the grid ----------------

void S47AlienPath::FGrid::Begin(const FInput& In)
{
 Src=In;bReady=false;Read=0;PartCount=0;W=H=0;
 TW=TH=0;TilesRead=-1;FillI=-1;FillLabel=0;FillPhase=0;FillRestarts=0;FirmCount=0;TileSig.Reset();
 Cell.Reset();Dist.Reset();Part.Reset();FirmPart.Reset();Cost.Reset();Came.Reset();Seen.Reset();Stamp=0;
 FBox2D B(ForceInit);
 for(const FBoxId& R:Src.Hull)B+=R.Box;
 for(const FBoxId& R:Src.Rooms)B+=R.Box;
 if(!B.bIsValid)return;
 for(double Margin=MarginM;Margin>=2.;Margin-=2.)
 {
  Min=B.Min-FVector2D(Margin,Margin);Max=B.Max+FVector2D(Margin,Margin);
  W=FMath::CeilToInt32((Max.X-Min.X)/CellM);H=FMath::CeilToInt32((Max.Y-Min.Y)/CellM);
  if(int64(W)*int64(H)<=int64(MaxCells))break;
 }
 if(int64(W)*int64(H)>int64(MaxCells)){W=H=0;Max=Min;return;}
 Max=Min+FVector2D(W*CellM,H*CellM);
 Cell.Init(uint8(ECell::Soft),W*H);
 Land.Init(0,W*H);
 // ROSWELL-HITS-20261125: the heights (only with a ground and a step to look for)
 Height.Reset();Edge.Reset();Want.Reset();HeightRead=0;
 if(Src.Ground&&Src.EdgeM>0)Height.Init(std::numeric_limits<float>::quiet_NaN(),W*H);
}

bool S47AlienPath::FGrid::Refresh(const FInput& In,int32 Tiles)
{
 FBox2D B(ForceInit);
 for(const FBoxId& R:In.Hull)B+=R.Box;
 for(const FBoxId& R:In.Rooms)B+=R.Box;
 // (the same bounds when the same rooms stand: Begin puts them MarginM round this box)
 FBox2D Was(ForceInit);
 for(const FBoxId& R:Src.Hull)Was+=R.Box;
 for(const FBoxId& R:Src.Rooms)Was+=R.Box;
 if(W<=0||!B.bIsValid||!Was.bIsValid||!B.Min.Equals(Was.Min,1e-6)||!B.Max.Equals(Was.Max,1e-6)){Begin(In);return true;}
 // ROSWELL-HITS-20261125: the step edges turned on or off (or their step changed): the heights read again from the beginning
 if((In.Ground&&In.EdgeM>0)!=(Height.Num()>0)||In.EdgeM!=Src.EdgeM){Begin(In);return true;}
 // PATH-TILES-20261125: read and only colliders changed: the tiles they touch (s47.alien.PathTiles 0: the whole grid, as before)
 if(bReady&&Read>=W*H&&(Tiles<0?TilesOn():Tiles!=0)&&LocalRefresh(In))return false;
 const bool bWalkChanged=!S47AlienPathLocal::SameBoxes(In.Walk,Src.Walk);
 Src=In;
 // REVIEW3-20261125: the land or step-edge heights not all read yet: the new rects only, and Build reads on where it was (Begin again restarted it)
 if(Read<W*H||(Height.Num()==W*H&&HeightRead<W*H))
 {
  if(Read>=W*H&&Height.Num()==W*H&&HeightRead>0&&bWalkChanged)
  {
   HeightRead=0;
   Height.Init(std::numeric_limits<float>::quiet_NaN(),W*H);
   Edge.Reset();
   Want.Reset();
  }
  return false;
 }
 Finish();
 return false;
}

bool S47AlienPath::FGrid::Build(int32 Cells)
{
 using namespace S47AlienPathLocal;
 if(bReady)return true;
 if(W<=0||H<=0)return false;
 // the land: the walk's own answer for ground in no rect (the slow part: asked once a cell, kept through every Refresh)
 for(const int32 End=FMath::Min(W*H,Read+FMath::Max(1,Cells));Read<End;++Read)
 {
  const FVector2D P=Mid(Read);
  Land[Read]=Src.Land&&Src.Land(P.X,P.Y)?1:0;
 }
 if(Read<W*H)return false;
 // ROSWELL-HITS-20261125 (s47.alien.PathStepEdges): then the walk's floor height of each cell a body may stand in (on the land, or the
 // middle in a walk rect), as many a call as the land
 if(Height.Num()==W*H&&HeightRead<W*H)
 {
  if(HeightRead==0)
  {
   Want=Land;
   for(const FBoxId& B:Src.Walk)
   {
    int32 X0,X1,Z0,Z1;
    if(!SpanCells(B.Box.Min.X,B.Box.Max.X,Min.X,W,X0,X1)||!SpanCells(B.Box.Min.Y,B.Box.Max.Y,Min.Y,H,Z0,Z1))continue;
    for(int32 Z=Z0;Z<=Z1;++Z)for(int32 X=X0;X<=X1;++X){const FVector2D P=Mid(X+Z*W);if(InBox(B.Box,P.X,P.Y))Want[X+Z*W]=1;}
   }
  }
  for(const int32 End=FMath::Min(W*H,HeightRead+FMath::Max(1,Cells));HeightRead<End;++HeightRead)
  {
   if(!Want[HeightRead])continue;
   const FVector2D P=Mid(HeightRead);
   Height[HeightRead]=float(Src.Ground(P.X,P.Y));
  }
  if(HeightRead<W*H)return false;
  Want.Empty();
  Edges();
 }
 Finish();
 return true;
}

void S47AlienPath::FGrid::Edges()
{
 using namespace S47AlienPathLocal;
 // a cell is on a step when it and the cell beside it (east or south) both have a floor and the two differ by more than EdgeM; the
 // band: every cell within EdgeBandM of one (a square, two passes)
 TArray<uint8> On;On.Init(0,W*H);
 const float Step=float(Src.EdgeM);
 for(int32 Z=0;Z<H;++Z)for(int32 X=0;X<W;++X)
 {
  const int32 I=X+Z*W;const float Hi=Height[I];
  if(!FMath::IsFinite(Hi))continue;
  if(X<W-1){const float Hn=Height[I+1];if(FMath::IsFinite(Hn)&&FMath::Abs(Hi-Hn)>Step){On[I]=1;On[I+1]=1;}}
  if(Z<H-1){const float Hn=Height[I+W];if(FMath::IsFinite(Hn)&&FMath::Abs(Hi-Hn)>Step){On[I]=1;On[I+W]=1;}}
 }
 const int32 Band=FMath::Max(0,FMath::RoundToInt32(EdgeBandM/CellM));
 TArray<uint8> Row;Row.Init(0,W*H);
 for(int32 Z=0;Z<H;++Z)for(int32 X=0;X<W;++X)if(On[X+Z*W])for(int32 D=FMath::Max(0,X-Band);D<=FMath::Min(W-1,X+Band);++D)Row[D+Z*W]=1;
 Edge.Init(0,W*H);
 int32 Count=0;
 for(int32 Z=0;Z<H;++Z)for(int32 X=0;X<W;++X)if(Row[X+Z*W])for(int32 D=FMath::Max(0,Z-Band);D<=FMath::Min(H-1,Z+Band);++D)if(!Edge[X+D*W]){Edge[X+D*W]=1;++Count;}
 UE_LOG(LogTemp,Display,TEXT("S47: alien path: the walk's floor steps by more than %.2f m at %d cells: %d cells round them are Soft (s47.alien.PathStepEdges)"),Src.EdgeM,On.FilterByPredicate([](uint8 V){return V!=0;}).Num(),Count);
}

void S47AlienPath::FGrid::Finish()
{
 using namespace S47AlienPathLocal;
 FCells All;All.X0=0;All.X1=W-1;All.Z0=0;All.Z1=H-1;
 Raster(All);
 // the room for a body: how far each cell is from the nearest wall (a chamfer, two passes)
 Dist.Init(DistCap,W*H);
 for(int32 I=0;I<W*H;++I)if(Cell[I]==uint8(ECell::Hard))Dist[I]=0;
 const auto Relax=[this](int32 I,int32 X,int32 Z,int32 Dx,int32 Dz,int32 Add)
 {
  const int32 Nx=X+Dx,Nz=Z+Dz;
  if(Nx<0||Nz<0||Nx>=W||Nz>=H)return;
  const int32 V=int32(Dist[Nx+Nz*W])+Add;
  if(V<int32(Dist[I]))Dist[I]=uint16(V);
 };
 for(int32 Z=0;Z<H;++Z)for(int32 X=0;X<W;++X){const int32 I=X+Z*W;Relax(I,X,Z,-1,0,100);Relax(I,X,Z,0,-1,100);Relax(I,X,Z,-1,-1,141);Relax(I,X,Z,1,-1,141);}
 for(int32 Z=H-1;Z>=0;--Z)for(int32 X=W-1;X>=0;--X){const int32 I=X+Z*W;Relax(I,X,Z,1,0,100);Relax(I,X,Z,0,1,100);Relax(I,X,Z,1,1,141);Relax(I,X,Z,-1,1,141);}
 // the connected parts of where a body may stand
 Part.Init(-1,W*H);PartCount=0;
 TArray<int32> Stack;
 for(int32 I=0;I<W*H;++I)
 {
  if(Part[I]>=0||!OpenI(I))continue;
  Part[I]=PartCount;Stack.Reset();Stack.Add(I);
  while(Stack.Num()>0)
  {
   const int32 C=Stack.Pop(EAllowShrinking::No),X=C%W,Z=C/W;
   const int32 Next[4]={X>0?C-1:-1,X<W-1?C+1:-1,Z>0?C-W:-1,Z<H-1?C+W:-1};
   for(const int32 N:Next)if(N>=0&&Part[N]<0&&OpenI(N)){Part[N]=PartCount;Stack.Add(N);}
  }
  ++PartCount;
 }
 FillFirm(FirmPart,FirmCount); // REVIEW4-20261125
 Cost.Init(0.f,W*H);Came.Init(-1,W*H);Seen.Init(0u,W*H);Stamp=0;
 // PATH-TILES-20261125: the tiles and what reaches into each (nothing waiting to be worked out: the parts above are whole)
 TW=(W+TileN-1)/TileN;TH=(H+TileN-1)/TileN;
 Sigs(TileSig);
 FillI=-1;TilesRead=-1;FillPhase=0;FillRestarts=0;
 bReady=true;
}

void S47AlienPath::FGrid::FillFirm(TArray<int32>& Out,int32& Count) const
{
 // REVIEW4-20261125: as Path steps with bFirm: to a cell not Soft that a body may stand in, square or across a corner whose two
 // sides are open (Path's own rule)
 Out.Init(-1,W*H);Count=0;
 TArray<int32> Stack;
 for(int32 I=0;I<W*H;++I)
 {
  if(Out[I]>=0||!OpenFirmI(I))continue;
  Out[I]=Count;Stack.Reset();Stack.Add(I);
  while(Stack.Num()>0)
  {
   const int32 C=Stack.Pop(EAllowShrinking::No),X=C%W,Z=C/W;
   for(int32 Dz=-1;Dz<=1;++Dz)for(int32 Dx=-1;Dx<=1;++Dx)
   {
    if(!Dx&&!Dz)continue;
    const int32 Nx=X+Dx,Nz=Z+Dz;
    if(Nx<0||Nz<0||Nx>=W||Nz>=H)continue;
    const int32 J=Nx+Nz*W;
    if(Out[J]>=0||!OpenFirmI(J))continue;
    if(Dx&&Dz&&(!OpenI(X+Dx+Z*W)||!OpenI(X+Nz*W)))continue;
    Out[J]=Count;Stack.Add(J);
   }
  }
  ++Count;
 }
}

void S47AlienPath::FGrid::Raster(const FCells& R)
{
 using namespace S47AlienPathLocal;
 // (the same as the whole grid was read before PATH-TILES-20261125, only within R: each cell's answer is its own)
 const auto Clip=[&R](int32& X0,int32& X1,int32& Z0,int32& Z1){X0=FMath::Max(X0,R.X0);X1=FMath::Min(X1,R.X1);Z0=FMath::Max(Z0,R.Z0);Z1=FMath::Min(Z1,R.Z1);return X0<=X1&&Z0<=Z1;};
 // the ground: on the walk's land, or in a walk rect (its middle in it), a body's feet may stand; else Soft
 for(int32 Z=R.Z0;Z<=R.Z1;++Z)for(int32 X=R.X0;X<=R.X1;++X)Cell[X+Z*W]=uint8(Land[X+Z*W]?ECell::Free:ECell::Soft);
 for(const FBoxId& B:Src.Walk)
 {
  int32 X0,X1,Z0,Z1;
  if(!SpanCells(B.Box.Min.X,B.Box.Max.X,Min.X,W,X0,X1)||!SpanCells(B.Box.Min.Y,B.Box.Max.Y,Min.Y,H,Z0,Z1)||!Clip(X0,X1,Z0,Z1))continue;
  for(int32 Z=Z0;Z<=Z1;++Z)for(int32 X=X0;X<=X1;++X)
  {
   const FVector2D P=Mid(X+Z*W);
   if(InBox(B.Box,P.X,P.Y))Cell[X+Z*W]=uint8(ECell::Free);
  }
 }
 // walls: unwalkable ground within HullM of a room under a roof
 for(const FBoxId& B:Src.Hull)
 {
  int32 X0,X1,Z0,Z1;
  if(!SpanCells(B.Box.Min.X-HullM,B.Box.Max.X+HullM,Min.X,W,X0,X1)||!SpanCells(B.Box.Min.Y-HullM,B.Box.Max.Y+HullM,Min.Y,H,Z0,Z1)||!Clip(X0,X1,Z0,Z1))continue;
  for(int32 Z=Z0;Z<=Z1;++Z)for(int32 X=X0;X<=X1;++X)if(Cell[X+Z*W]==uint8(ECell::Soft))Cell[X+Z*W]=uint8(ECell::Hard);
 }
 // ROSWELL-HITS-20261125 (s47.alien.PathStepEdges): ground round a step of the walk's floor is Soft (after the walls: it is no wall),
 // but not in a door's zone (EdgeBandM round it: a threshold's step is the door's)
 if(Edge.Num()==W*H)
 {
  for(int32 Z=R.Z0;Z<=R.Z1;++Z)for(int32 X=R.X0;X<=R.X1;++X)
  {
   const int32 I=X+Z*W;
   if(!Edge[I]||Cell[I]!=uint8(ECell::Free))continue;
   const FVector2D P=Mid(I);
   if(Src.Doors.ContainsByPredicate([&P](const FBoxId& D){return InBox(D.Box,P.X,P.Y,EdgeBandM);}))continue;
   Cell[I]=uint8(ECell::Soft);
  }
 }
 // what stands in the way: every cell a collider reaches into (by more than 2 cm: its face on a cell's edge is not in the cell)
 for(const FBoxId& B:Src.Solid)
 {
  int32 X0,X1,Z0,Z1;
  if(!SpanCells(B.Box.Min.X+.02,B.Box.Max.X-.02,Min.X,W,X0,X1)||!SpanCells(B.Box.Min.Y+.02,B.Box.Max.Y-.02,Min.Y,H,Z0,Z1)||!Clip(X0,X1,Z0,Z1))continue;
  for(int32 Z=Z0;Z<=Z1;++Z)for(int32 X=X0;X<=X1;++X)Cell[X+Z*W]=uint8(ECell::Hard);
 }
}

// ---------------- PATH-TILES-20261125: a change of colliders by tiles ----------------

void S47AlienPath::FGrid::Sigs(TArray<uint32>& Out) const
{
 using namespace S47AlienPathLocal;
 Out.SetNumUninitialized(TW*TH,EAllowShrinking::No);
 if(Out.Num()>0)FMemory::Memzero(Out.GetData(),Out.Num()*sizeof(uint32));
 // (the cells a collider makes Hard, as Raster reads them: a tile it does not reach into does not change with it)
 for(const FBoxId& B:Src.Solid)
 {
  int32 X0,X1,Z0,Z1;
  if(!SpanCells(B.Box.Min.X+.02,B.Box.Max.X-.02,Min.X,W,X0,X1)||!SpanCells(B.Box.Min.Y+.02,B.Box.Max.Y-.02,Min.Y,H,Z0,Z1))continue;
  const uint32 K=BoxHash(B.Box);
  for(int32 Tz=Z0/TileN;Tz<=Z1/TileN;++Tz)for(int32 Tx=X0/TileN;Tx<=X1/TileN;++Tx)Out[Tx+Tz*TW]+=K;
 }
}

void S47AlienPath::FGrid::LocalDist(const FCells& D)
{
 using namespace S47AlienPathLocal;
 // A cell's room is min(DistCap, the chamfer to the nearest Hard cell); a way under DistCap is under R steps, so it lies within R
 // cells of it. The cells it can change for are within R of D (A), and theirs is read off the cells within R of those (S): worked
 // out on S alone (the two passes are exact on a rectangle), written back on A only, it is the whole grid's very value.
 constexpr int32 R=DistCap/100;
 const int32 Ax0=FMath::Max(0,D.X0-R),Ax1=FMath::Min(W-1,D.X1+R),Az0=FMath::Max(0,D.Z0-R),Az1=FMath::Min(H-1,D.Z1+R);
 const int32 Sx0=FMath::Max(0,Ax0-R),Sx1=FMath::Min(W-1,Ax1+R),Sz0=FMath::Max(0,Az0-R),Sz1=FMath::Min(H-1,Az1+R);
 const int32 Sw=Sx1-Sx0+1,Sh=Sz1-Sz0+1;
 if(Sw<=0||Sh<=0)return;
 Win.SetNumUninitialized(Sw*Sh,EAllowShrinking::No);
 for(int32 Z=0;Z<Sh;++Z)for(int32 X=0;X<Sw;++X)Win[X+Z*Sw]=Cell[Sx0+X+(Sz0+Z)*W]==uint8(ECell::Hard)?0:DistCap;
 const auto Relax=[this,Sw,Sh](int32 I,int32 X,int32 Z,int32 Dx,int32 Dz,int32 Add)
 {
  const int32 Nx=X+Dx,Nz=Z+Dz;
  if(Nx<0||Nz<0||Nx>=Sw||Nz>=Sh)return;
  const int32 V=int32(Win[Nx+Nz*Sw])+Add;
  if(V<int32(Win[I]))Win[I]=uint16(V);
 };
 for(int32 Z=0;Z<Sh;++Z)for(int32 X=0;X<Sw;++X){const int32 I=X+Z*Sw;Relax(I,X,Z,-1,0,100);Relax(I,X,Z,0,-1,100);Relax(I,X,Z,-1,-1,141);Relax(I,X,Z,1,-1,141);}
 for(int32 Z=Sh-1;Z>=0;--Z)for(int32 X=Sw-1;X>=0;--X){const int32 I=X+Z*Sw;Relax(I,X,Z,1,0,100);Relax(I,X,Z,0,1,100);Relax(I,X,Z,1,1,141);Relax(I,X,Z,-1,1,141);}
 for(int32 Z=Az0;Z<=Az1;++Z)for(int32 X=Ax0;X<=Ax1;++X)Dist[X+Z*W]=Win[X-Sx0+(Z-Sz0)*Sw];
}

bool S47AlienPath::FGrid::LocalRefresh(const FInput& In)
{
 using namespace S47AlienPathLocal;
 // only when nothing but the colliders changed (the land is the same, as Refresh has it; the named rooms and the doors mark no cell)
 if(!bReady||W<=0||H<=0||TileSig.Num()!=TW*TH||TW*TH<=0||Dist.Num()!=W*H||Part.Num()!=W*H)return false;
 if(!SameBoxes(In.Walk,Src.Walk)||!SameBoxes(In.Hull,Src.Hull))return false;
 Src=In;
 Sigs(TileNew);
 Swap(TileSig,TileNew);
 // the tiles that changed, and the windows round each group of them that touch (each its own window, so two cows far apart are two)
 TileMark.SetNumUninitialized(TW*TH,EAllowShrinking::No);
 int32 Dirty=0;
 for(int32 T=0;T<TW*TH;++T){TileMark[T]=TileSig[T]!=TileNew[T]?1:0;Dirty+=TileMark[T];}
 TilesRead=Dirty;
 if(Dirty==0)return true;
 Windows.Reset();
 for(int32 T=0;T<TW*TH;++T)
 {
  if(TileMark[T]!=1)continue;
  int32 Tx0=T%TW,Tx1=Tx0,Tz0=T/TW,Tz1=Tz0;
  TileMark[T]=2;TileStack.Reset();TileStack.Add(T);
  while(TileStack.Num()>0)
  {
   const int32 C=TileStack.Pop(EAllowShrinking::No),Cx=C%TW,Cz=C/TW;
   Tx0=FMath::Min(Tx0,Cx);Tx1=FMath::Max(Tx1,Cx);Tz0=FMath::Min(Tz0,Cz);Tz1=FMath::Max(Tz1,Cz);
   for(int32 Dz=-1;Dz<=1;++Dz)for(int32 Dx=-1;Dx<=1;++Dx)
   {
    const int32 Nx=Cx+Dx,Nz=Cz+Dz;
    if(Nx<0||Nz<0||Nx>=TW||Nz>=TH||TileMark[Nx+Nz*TW]!=1)continue;
    TileMark[Nx+Nz*TW]=2;TileStack.Add(Nx+Nz*TW);
   }
  }
  FCells D;D.X0=Tx0*TileN;D.X1=FMath::Min(W-1,(Tx1+1)*TileN-1);D.Z0=Tz0*TileN;D.Z1=FMath::Min(H-1,(Tz1+1)*TileN-1);
  Windows.Add(D);
 }
 // REVIEW4-20261125 (s47.alien.PathSettleSafe): which cells round the windows a body could stand in before, to tell what changed
 constexpr int32 R=DistCap/100;
 const bool bSafe=SettleSafeOn();
 if(bSafe)
 {
  WasOpen.Reset();
  for(const FCells& D:Windows)
  {
   const int32 Ax0=FMath::Max(0,D.X0-R),Ax1=FMath::Min(W-1,D.X1+R),Az0=FMath::Max(0,D.Z0-R),Az1=FMath::Min(H-1,D.Z1+R);
   for(int32 Z=Az0;Z<=Az1;++Z)for(int32 X=Ax0;X<=Ax1;++X)WasOpen.Add(OpenI(X+Z*W)?1:0);
  }
 }
 // every changed tile read again first (a window's room may be read off another's tiles), then the room round each window
 for(int32 T=0;T<TW*TH;++T)if(TileMark[T])
 {
  FCells D;D.X0=(T%TW)*TileN;D.X1=FMath::Min(W-1,D.X0+TileN-1);D.Z0=(T/TW)*TileN;D.Z1=FMath::Min(H-1,D.Z0+TileN-1);
  Raster(D);
 }
 for(const FCells& D:Windows)LocalDist(D);
 // the connected parts: where a cell's openness changed they may join or split anywhere, so they are worked out again a slice a
 // frame (Settle); meanwhile the parts kept say none for a cell now shut, and a cell now open takes a neighbour's
 // REVIEW4-20261125: with s47.alien.PathSettleSafe a fill is begun (again) only where a cell's openness really changed, and a fill
 // of the parts under way goes on when the change cannot touch what it has read: every changed cell not yet reached, a cell now
 // open not yet passed by the scan and with no reached neighbour (it is reached, or seeded, as a whole fill would); else it begins again
 const bool bWasFilling=Settling();
 bool bChanged=bSafe?false:bWasFilling;
 bool bGoOn=bSafe&&bWasFilling&&FillPhase==0&&PartNext.Num()==W*H&&FillI>=0;
 int32 K=0;
 for(const FCells& D:Windows)
 {
  const int32 Ax0=FMath::Max(0,D.X0-R),Ax1=FMath::Min(W-1,D.X1+R),Az0=FMath::Max(0,D.Z0-R),Az1=FMath::Min(H-1,D.Z1+R);
  for(int32 Z=Az0;Z<=Az1;++Z)for(int32 X=Ax0;X<=Ax1;++X)
  {
   const int32 I=X+Z*W;const bool bOpen=OpenI(I);
   if(bSafe&&WasOpen.IsValidIndex(K)&&(WasOpen[K++]!=0)!=bOpen)
   {
    bChanged=true;
    if(bGoOn)
    {
     if(PartNext[I]>=0)bGoOn=false;
     else if(bOpen)
     {
      if(I<FillI)bGoOn=false;
      const int32 Nb[4]={X>0?I-1:-1,Z>0?I-W:-1,X<W-1?I+1:-1,Z<H-1?I+W:-1};
      for(const int32 N:Nb)if(N>=0&&PartNext[N]>=0)bGoOn=false;
     }
    }
   }
   if(bOpen==(Part[I]>=0))continue;
   if(!bSafe)bChanged=true;
   if(!bOpen){Part[I]=-1;continue;}
   const int32 Next[4]={X>0?I-1:-1,Z>0?I-W:-1,X<W-1?I+1:-1,Z<H-1?I+W:-1};
   for(const int32 N:Next)if(N>=0&&Part[N]>=0&&OpenI(N)){Part[I]=Part[N];break;}
  }
 }
 if(bChanged&&!bGoOn)
 {
  PartNext.SetNumUninitialized(W*H,EAllowShrinking::No);
  for(int32 I=0;I<W*H;++I)PartNext[I]=-1;
  FillStack.Reset();FillI=0;FillLabel=0;FillPhase=0;
  if(bWasFilling)++FillRestarts;
 }
 return true;
}

bool S47AlienPath::FGrid::Settle(int32 Cells)
{
 // (the very fill Finish does, in its order, so the parts are numbered as the whole grid's would be)
 if(FillI<0)return true;
 if(!bReady||PartNext.Num()!=W*H){FillI=-1;FillPhase=0;return true;}
 // REVIEW4-20261125: then the firm parts the same way (FillFirm's fill, in its order)
 const bool bFirmFill=FillPhase==1;
 for(int32 Work=0;Work<FMath::Max(1,Cells);++Work)
 {
  if(FillStack.Num()>0)
  {
   const int32 C=FillStack.Pop(EAllowShrinking::No),X=C%W,Z=C/W;
   if(!bFirmFill)
   {
    const int32 Next[4]={X>0?C-1:-1,X<W-1?C+1:-1,Z>0?C-W:-1,Z<H-1?C+W:-1};
    for(const int32 N:Next)if(N>=0&&PartNext[N]<0&&OpenI(N)){PartNext[N]=FillLabel-1;FillStack.Add(N);}
   }
   else for(int32 Dz=-1;Dz<=1;++Dz)for(int32 Dx=-1;Dx<=1;++Dx)
   {
    if(!Dx&&!Dz)continue;
    const int32 Nx=X+Dx,Nz=Z+Dz;
    if(Nx<0||Nz<0||Nx>=W||Nz>=H)continue;
    const int32 J=Nx+Nz*W;
    if(PartNext[J]>=0||!OpenFirmI(J))continue;
    if(Dx&&Dz&&(!OpenI(X+Dx+Z*W)||!OpenI(X+Nz*W)))continue;
    PartNext[J]=FillLabel-1;FillStack.Add(J);
   }
   continue;
  }
  while(FillI<W*H&&(PartNext[FillI]>=0||!(bFirmFill?OpenFirmI(FillI):OpenI(FillI)))){++FillI;++Work;}
  if(FillI>=W*H)
  {
   if(!bFirmFill)
   {
    Swap(Part,PartNext);PartCount=FillLabel;
    for(int32 I=0;I<W*H;++I)PartNext[I]=-1;
    FillStack.Reset();FillI=0;FillLabel=0;FillPhase=1;
    return false;
   }
   Swap(FirmPart,PartNext);FirmCount=FillLabel;FillI=-1;FillPhase=0;FillRestarts=0;
   return true;
  }
  PartNext[FillI]=FillLabel++;FillStack.Add(FillI);
 }
 return false;
}

bool S47AlienPath::FGrid::SameAs(const FGrid& O) const
{
 return bReady==O.bReady&&W==O.W&&H==O.H&&Min.Equals(O.Min,1e-9)&&PartCount==O.PartCount&&Cell==O.Cell&&Dist==O.Dist&&Part==O.Part
  &&FirmCount==O.FirmCount&&FirmPart==O.FirmPart; // (REVIEW4-20261125: the firm parts too)
}

S47AlienPath::ECell S47AlienPath::FGrid::At(const FVector2D& P) const { return In(P)?ECell(Cell[Ix(P)]):ECell::Soft; }
bool S47AlienPath::FGrid::Open(const FVector2D& P) const { return !In(P)||OpenI(Ix(P)); }
double S47AlienPath::FGrid::Clear(const FVector2D& P) const { return In(P)?Dist[Ix(P)]*.01*CellM:3.; }
bool S47AlienPath::FGrid::Same(const FVector2D& A,const FVector2D& B) const
{
 if(!In(A)||!In(B))return false;
 const int32 Pa=Part[Ix(A)],Pb=Part[Ix(B)];
 if(Pa>=0&&Pa==Pb)return true;
 // REVIEW4-20261125 (s47.alien.PathSettleSafe): the parts are the old ones while they are worked out again: two open places may be joined
 return PartsStale()&&SettleSafeOn()&&OpenI(Ix(A))&&OpenI(Ix(B));
}
bool S47AlienPath::FGrid::FirmSame(const FVector2D& A,const FVector2D& B) const
{
 if(!In(A)||!In(B)||Settling()||FirmPart.Num()!=W*H)return false;
 const int32 Pa=FirmPart[Ix(A)],Pb=FirmPart[Ix(B)];
 return Pa>=0&&Pa==Pb;
}

bool S47AlienPath::FGrid::Nearest(const FVector2D& P,double MaxM,FVector2D& Out) const
{
 if(!bReady)return false;
 if(!In(P)){Out=P;return true;}
 const int32 I0=Ix(P);
 if(OpenI(I0)){Out=P;return true;}
 const int32 X0=I0%W,Z0=I0/W,Rings=FMath::CeilToInt32(MaxM/CellM);
 double Best=1e18;int32 BestI=-1;
 for(int32 R=1;R<=Rings&&(BestI<0||double(R-1)*CellM<Best);++R)
  for(int32 Dz=-R;Dz<=R;++Dz)for(int32 Dx=-R;Dx<=R;Dx+=(FMath::Abs(Dz)==R?1:2*R))
  {
   const int32 X=X0+Dx,Z=Z0+Dz;
   if(X<0||Z<0||X>=W||Z>=H||!OpenI(X+Z*W))continue;
   const double D=FVector2D::Distance(Mid(X+Z*W),P);
   if(D<Best){Best=D;BestI=X+Z*W;}
  }
 if(BestI<0||Best>MaxM)return false;
 Out=Mid(BestI);
 return true;
}

bool S47AlienPath::FGrid::Line(const FVector2D& A,const FVector2D& B,const TArray<FAvoid>* Avoid,bool bFirm) const
{
 if(!bReady)return true;
 const double Len=FVector2D::Distance(A,B);
 if(Len<1e-6)return true;
 const FVector2D Dir=(B-A)/Len;
 // ground the walk refuses is crossed only when the walk begins or ends on it (a way round it is not cut short across it); a firm
 // walk never (STALL-ROUTES-20261125)
 const bool bSoftOk=!bFirm&&(At(A)==ECell::Soft||At(B)==ECell::Soft);
 const bool bCheckSoftEarly=bFirm&&(!In(A)||Cell[Ix(A)]!=uint8(ECell::Soft));
 const double StartT=bCheckSoftEarly?FMath::Min(CellM*.5,Len):FMath::Min(AgentM,Len);
 for(double T=StartT;;T+=CellM*.5)
 {
  const bool bLast=T>=Len;
  const FVector2D P=bLast?B:A+Dir*T;
  if(In(P))
  {
   const int32 I=Ix(P);
   if((T>=AgentM-1e-6||bLast)&&!OpenI(I))return false;
   if(!bSoftOk&&Cell[I]==uint8(ECell::Soft))return false;
   if(Avoid&&(T>=AgentM-1e-6||bLast))for(const FAvoid& V:*Avoid)if(FVector2D::DistSquared(P,V.At)<V.Radius*V.Radius&&FVector2D::DistSquared(A,V.At)>=V.Radius*V.Radius)return false;
  }
  if(bLast)break;
 }
 return true;
}

bool S47AlienPath::FGrid::Wall(const FVector2D& A,const FVector2D& B) const
{
 if(!bReady)return false;
 const double Len=FVector2D::Distance(A,B);
 for(double T=0;T<=Len;T+=CellM*.5)
 {
  const FVector2D P=Len>1e-6?A+(B-A)*(T/Len):A;
  if(In(P)&&Cell[Ix(P)]==uint8(ECell::Hard))return true;
 }
 return false;
}

bool S47AlienPath::FGrid::Path(const FVector2D& From,const FVector2D& To,TArray<FVector2D>& Out,const TArray<FAvoid>* Avoid,bool bFirm) const
{
 using namespace S47AlienPathLocal;
 Out.Reset();
 if(!bReady)return false;
 // the ends: inside the bounds, where a body may stand
 const FVector2D Lo=Min+FVector2D(CellM,CellM),Hi=Max-FVector2D(CellM,CellM);
 FVector2D A,B;
 if(!Nearest(FVector2D(FMath::Clamp(From.X,Lo.X,Hi.X),FMath::Clamp(From.Y,Lo.Y,Hi.Y)),3.,A))return false;
 if(!Nearest(FVector2D(FMath::Clamp(To.X,Lo.X,Hi.X),FMath::Clamp(To.Y,Lo.Y,Hi.Y)),3.,B))return false;
 const int32 Start=Ix(A),Goal=Ix(B);
 Expands=0;
 // REVIEW4-20261125 (s47.alien.PathSettleSafe): while the parts are worked out again they may say two parts where there is one now
 if(!(PartsStale()&&SettleSafeOn())&&(Part[Start]<0||Part[Start]!=Part[Goal]))return false;
 if(Start==Goal){Out.Add(B);return true;}
 // REVIEW4-20261125 (s47.alien.PathFirmParts): a firm way never ends on Soft ground, and none joins two firm parts (from a start on
 // Soft ground: none of the firm cells it may step to is in the goal's)
 if(bFirm&&FirmPartsOn())
 {
  if(Cell[Goal]==uint8(ECell::Soft))return false;
  if(!Settling()&&FirmPart.Num()==W*H)
  {
   const int32 Fg=FirmPart[Goal];
   bool bMay=Fg>=0&&FirmPart[Start]==Fg;
   if(!bMay&&Cell[Start]==uint8(ECell::Soft)&&Fg>=0)
   {
    const int32 X=Start%W,Z=Start/W;
    for(int32 Dz=-1;Dz<=1&&!bMay;++Dz)for(int32 Dx=-1;Dx<=1&&!bMay;++Dx)
    {
     const int32 Nx=X+Dx,Nz=Z+Dz;
     if((!Dx&&!Dz)||Nx<0||Nz<0||Nx>=W||Nz>=H)continue;
     if(Dx&&Dz&&(!OpenI(X+Dx+Z*W)||!OpenI(X+Nz*W)))continue;
     bMay=FirmPart[Nx+Nz*W]==Fg;
    }
   }
   if(!bMay)return false;
  }
 }
 if(++Stamp==0){FMemory::Memzero(Seen.GetData(),Seen.Num()*sizeof(uint32));Stamp=1;}
 const int32 Gx=Goal%W,Gz=Goal/W;
 const auto Guess=[this,Gx,Gz](int32 I){const int32 Dx=FMath::Abs(I%W-Gx),Dz=FMath::Abs(I/W-Gz);return float((FMath::Max(Dx,Dz)+.4142*FMath::Min(Dx,Dz))*CellM);};
 const double Narrow=NarrowM/CellM*100.;
 const auto StepCost=[&](int32 I,double Metres)
 {
  double K=1.;
  if(Cell[I]==uint8(ECell::Soft))K+=SoftTimes-1.;
  if(double(Dist[I])<Narrow)K+=(Narrow-double(Dist[I]))/Narrow*1.5; // keeps to the middle of a doorway and off the walls
  if(Avoid){const FVector2D P=Mid(I);for(const FAvoid& V:*Avoid)if(FVector2D::DistSquared(P,V.At)<V.Radius*V.Radius)K+=8.;}
  return float(Metres*K);
 };
 TArray<FOpenNode> Heap;
 Heap.Reserve(4096);
 Seen[Start]=Stamp;Cost[Start]=0;Came[Start]=-1;
 Heap.HeapPush(FOpenNode{Guess(Start),Start},FOpenLess());
 int32 Expanded=0;bool bFound=false;
 while(Heap.Num()>0)
 {
  FOpenNode N;Heap.HeapPop(N,FOpenLess(),EAllowShrinking::No);
  if(N.I==Goal){bFound=true;break;}
  if(N.F>Cost[N.I]+Guess(N.I)+1e-4f)continue; // (an older, dearer entry of a cell since reached cheaper)
  if(++Expanded>(bFirm?MaxExpandFirm:MaxExpand))break;
  const int32 X=N.I%W,Z=N.I/W;
  for(int32 Dz=-1;Dz<=1;++Dz)for(int32 Dx=-1;Dx<=1;++Dx)
  {
   if(!Dx&&!Dz)continue;
   const int32 Nx=X+Dx,Nz=Z+Dz;
   if(Nx<0||Nz<0||Nx>=W||Nz>=H)continue;
   const int32 J=Nx+Nz*W;
   if(!OpenI(J)||(bFirm&&Cell[J]==uint8(ECell::Soft)))continue;
   if(Dx&&Dz&&(!OpenI(X+Dx+Z*W)||!OpenI(X+Nz*W)))continue; // never across a corner
   const float G=Cost[N.I]+StepCost(J,(Dx&&Dz?1.4142:1.)*CellM);
   if(Seen[J]==Stamp&&G>=Cost[J])continue;
   Seen[J]=Stamp;Cost[J]=G;Came[J]=N.I;
   Heap.HeapPush(FOpenNode{G+Guess(J),J},FOpenLess());
  }
 }
 Expands=Expanded;
 if(!bFound)return false;
 // back along it; only the cells where it turns are kept, then pulled straight where a straight walk has room
 TArray<FVector2D> Raw;
 int32 PrevStep=0;
 for(int32 I=Goal;I>=0;I=Came[I])
 {
  const int32 Next=Came[I],Step=Next>=0?Next-I:0;
  if(I==Goal||Next<0||Step!=PrevStep)Raw.Add(I==Goal?B:Mid(I));
  PrevStep=Step;
 }
 Algo::Reverse(Raw);
 FVector2D Anchor=A;
 for(int32 K=0;K<Raw.Num();)
 {
  int32 J=K;
  while(J+1<Raw.Num()&&Line(Anchor,Raw[J+1],Avoid,bFirm))++J;
  Out.Add(Raw[J]);Anchor=Raw[J];K=J+1;
 }
 return true;
}

FVector2D S47AlienPath::FGrid::Slide(const FVector2D& From,const FVector2D& To) const
{
 if(!bReady||(!In(To)&&!In(From)))return To;
 const auto May=[this,&From](const FVector2D& P)
 {
  if(!In(P))return true;
  const int32 I=Ix(P);
  if(OpenI(I))return true;
  // in a wall already (put there, or pushed): any step that leads out of it
  return In(From)&&!OpenI(Ix(From))&&Dist[I]>=Dist[Ix(From)];
 };
 // (a step is short, but never longer than a wall is thick without being asked half way)
 const bool bLong=FVector2D::DistSquared(From,To)>FMath::Square(CellM*1.5);
 if(May(To)&&(!bLong||May((From+To)*.5)))return To;
 const FVector2D AlongX(To.X,From.Y),AlongZ(From.X,To.Y);
 const bool bX=FMath::Abs(To.X-From.X)>=FMath::Abs(To.Y-From.Y);
 for(const FVector2D& P:{bX?AlongX:AlongZ,bX?AlongZ:AlongX})if(!P.Equals(From,1e-9)&&May(P))return P;
 return From;
}

int32 S47AlienPath::FGrid::Room(const FVector2D& P) const
{
 for(int32 I=0;I<Src.Rooms.Num();++I)if(S47AlienPathLocal::InBox(Src.Rooms[I].Box,P.X,P.Y))return I;
 return -1;
}

const TCHAR* S47AlienPath::FGrid::Where(const FVector2D& P) const
{
 if(!In(P))return TEXT("far");
 const int32 R=Room(P);
 return R>=0?*Src.Rooms[R].Id:TEXT("yard");
}

double S47AlienPath::Length(const TArray<FVector2D>& Path,int32 From,const FVector2D& At)
{
 double L=0;FVector2D P=At;
 for(int32 I=FMath::Max(0,From);I<Path.Num();++I){L+=FVector2D::Distance(P,Path[I]);P=Path[I];}
 return L;
}

// ---------------- held ----------------

void S47AlienPath::Free(FStuck& S,const FVector2D& At){S=FStuck();S.Mark=At;S.bBegun=true;}

S47AlienPath::EStuck S47AlienPath::StepStuck(FStuck& S,const FVector2D& At,bool bTrying,double Dt)
{
 if(!S.bBegun){S.bBegun=true;S.Mark=At;}
 if(S.Replans>0&&FVector2D::Distance(At,S.HeldAt)>=StuckFreeM)S.Replans=0; // on its way again
 if(!bTrying){S.Mark=At;S.Since=0;S.Still=0;return EStuck::None;}
 const double D=FMath::Clamp(Dt,0.,.25);
 S.Since+=D;S.Still+=D;
 if(FVector2D::Distance(At,S.Mark)>=StuckMoveM){S.Mark=At;S.Since=0;S.Still=0;return EStuck::None;}
 if(S.Since<StuckSeconds)return EStuck::None;
 S.Since=0;S.Mark=At;S.HeldAt=At;++S.Events;++S.Replans;
 return S.Replans<=StuckReplans?EStuck::Replan:S.Replans==StuckReplans+1?EStuck::BackOff:EStuck::Respawn;
}

// ---------------- room between bodies ----------------

FVector2D S47AlienPath::Push(const FVector2D& Me,double R,const FVector2D& Other,double Ro,int32 Serial)
{
 const double Keep=R+Ro+.15;
 const FVector2D Off=Me-Other;
 const double D=Off.Size();
 if(D>=Keep)return FVector2D::ZeroVector;
 // (on the very same spot: each its own way, by its serial)
 const FVector2D Dir=D>1e-4?Off/D:FVector2D(FMath::Cos(Serial*2.4),FMath::Sin(Serial*2.4));
 return Dir*((Keep-D)/Keep);
}

bool S47AlienPath::WaitsFor(const FVector2D& Me,const FVector2D& Dir,int32 Serial,const FVector2D& Other,const FVector2D& OtherDir,int32 OtherSerial)
{
 const FVector2D Off=Other-Me;
 const double Ahead=FVector2D::DotProduct(Off,Dir),Aside=FMath::Abs(FVector2D::CrossProduct(Dir,Off));
 if(Ahead<=.05||Ahead>1.||Aside>.6)return false;
 // going the same way: the one behind waits; meeting head on: the higher serial waits
 return FVector2D::DotProduct(Dir,OtherDir)>0||OtherSerial<Serial;
}

// ---------------- the audit ----------------

double S47AlienPath::DoorWidth(const FGrid& G,const FBoxId& Door)
{
 const FVector2D Size=Door.Box.GetSize();
 const bool bAlongX=Size.X>=Size.Y; // the way through is its long side
 double Narrowest=1e9;
 const double Long=bAlongX?Size.X:Size.Y,Short=bAlongX?Size.Y:Size.X;
 for(double T=CellM*.5;T<Long;T+=CellM)
 {
  double Run=0,Best=0;
  for(double U=CellM*.5;U<Short+CellM*.49;U+=CellM)
  {
   const double V=FMath::Min(U,Short-1e-6);
   const FVector2D P=bAlongX?FVector2D(Door.Box.Min.X+T,Door.Box.Min.Y+V):FVector2D(Door.Box.Min.X+V,Door.Box.Min.Y+T);
   if(G.At(P)!=ECell::Hard){Run+=CellM;Best=FMath::Max(Best,Run);}else Run=0;
  }
  Narrowest=FMath::Min(Narrowest,FMath::Min(Best,Short));
 }
 return Narrowest>1e8?0.:Narrowest;
}

S47AlienPath::FGrid S47AlienPath::FGrid::RouteSnapshot() const
{
 check(Ready()&&!Settling());
 FGrid R;
 R.Min=Min;R.Max=Max;R.W=W;R.H=H;R.PartCount=PartCount;
 R.Cell=Cell;R.Dist=Dist;R.Part=Part;
 R.Src.Rooms=Src.Rooms;R.Src.Solid=Src.Solid;R.Src.Shut=Src.Shut;
 R.Cost.Init(0.f,W*H);R.Came.Init(-1,W*H);R.Seen.Init(0u,W*H);
 R.bReady=true;
 return R;
}

bool S47AlienPath::Audit(const FGrid& G,const TArray<FVector2D>& Spawns,TArray<FString>& Lines)
{
 FAuditCounts Counts;
 const bool bRoutes=AuditRoutes(G,Spawns,Lines,Counts);
 return G.Ready()&&AuditDoors(G,Lines)&&bRoutes;
}

bool S47AlienPath::AuditRoutes(const FGrid& G,const TArray<FVector2D>& Spawns,TArray<FString>& Lines,FAuditCounts& Counts)
{
 using namespace S47AlienPathLocal;
 bool bOk=true;
 const FInput& In=G.Input();
 const auto Fail=[&](const FString& S){bOk=false;Lines.Add(TEXT("FAIL ")+S);};
 if(!G.Ready()){Fail(TEXT("the grid is not built"));return false;}
 // a place to stand in every room
 TArray<FVector2D> Stand;TArray<bool> Has;
 for(const FBoxId& R:In.Rooms)
 {
  FVector2D P=R.Box.GetCenter();
  const bool bHas=G.Nearest(P,FMath::Max(R.Box.GetSize().X,R.Box.GetSize().Y)*.5,P)&&InBox(R.Box,P.X,P.Y,.3);
  Stand.Add(P);Has.Add(bHas);
  if(!bHas)Fail(FString::Printf(TEXT("room %s: nowhere in it a body may stand"),*R.Id));
 }
 // PATH-TEST2-20261125: where one could walk were the shut doors open (In.Shut): the connected parts over the open cells and the
 // cells of a shut door's zone that no collider stands in (bounded: one fill of the grid, worked out only when a way is not found)
 const FVector2D Lo=G.BoundsMin();
 const int32 GW=FMath::Max(0,FMath::RoundToInt32((G.BoundsMax().X-Lo.X)/CellM)),GH=FMath::Max(0,FMath::RoundToInt32((G.BoundsMax().Y-Lo.Y)/CellM));
 TArray<int32> Through;
 const auto ThroughAt=[&](const FVector2D& P)->int32
 {
  if(In.Shut.Num()==0||GW<=0||GH<=0||int64(GW)*int64(GH)>int64(MaxCells)||!G.In(P))return -1;
  if(Through.Num()!=GW*GH)
  {
   TArray<uint8> Pass;Pass.Init(0,GW*GH);
   for(int32 I=0;I<GW*GH;++I)
   {
    const FVector2D C(Lo.X+(I%GW+.5)*CellM,Lo.Y+(I/GW+.5)*CellM);
    if(G.Open(C)){Pass[I]=1;continue;}
    bool bShut=false;
    for(const FBoxId& D:In.Shut)if(InBox(D.Box,C.X,C.Y)){bShut=true;break;}
    if(!bShut)continue;
    bool bSolid=false;
    for(const FBoxId& B:In.Solid)if(C.X>B.Box.Min.X+.02&&C.X<B.Box.Max.X-.02&&C.Y>B.Box.Min.Y+.02&&C.Y<B.Box.Max.Y-.02){bSolid=true;break;}
    Pass[I]=bSolid?0:1;
   }
   Through.Init(-1,GW*GH);
   TArray<int32> Stack;int32 Label=0;
   for(int32 I=0;I<GW*GH;++I)
   {
    if(!Pass[I]||Through[I]>=0)continue;
    Through[I]=Label;Stack.Reset();Stack.Add(I);
    while(Stack.Num()>0)
    {
     const int32 C=Stack.Pop(EAllowShrinking::No),X=C%GW,Z=C/GW;
     const int32 Next[4]={X>0?C-1:-1,X<GW-1?C+1:-1,Z>0?C-GW:-1,Z<GH-1?C+GW:-1};
     for(const int32 N:Next)if(N>=0&&Pass[N]&&Through[N]<0){Through[N]=Label;Stack.Add(N);}
    }
    ++Label;
   }
  }
  const int32 X=FMath::Clamp(int32((P.X-Lo.X)/CellM),0,GW-1),Z=FMath::Clamp(int32((P.Y-Lo.Y)/CellM),0,GH-1);
  return Through[X+Z*GW];
 };
 // the shut doors at a room (within HullM of its box), by name
 const auto ShutAt=[&In](const FBox2D& Room)
 {
  FString Ids;
  for(const FBoxId& D:In.Shut)if(BoxGap(D.Box,Room)<=HullM)Ids+=(Ids.IsEmpty()?TEXT(""):TEXT(", "))+D.Id;
  return Ids.IsEmpty()?FString(TEXT("a shut door on the way")):Ids;
 };
 // every room from every way in, and from the first room
 const auto Query=[&](const FVector2D& A,const FVector2D& B,TArray<FVector2D>& P){++Counts.Paths;return G.Path(A,B,P);};
 int32 Ways=0,Reached=0,Behind=0;
 for(int32 R=0;R<In.Rooms.Num();++R)
 {
  if(!Has[R])continue;
  TArray<FVector2D> P;
  int32 Shut=0,ShutFrom0=0;
  for(int32 S=0;S<Spawns.Num();++S)
  {
   ++Ways;
   if(Query(Spawns[S],Stand[R],P)&&Query(Stand[R],Spawns[S],P)){++Reached;continue;}
   FVector2D From;
   const int32 T=G.Nearest(Spawns[S],3.,From)?ThroughAt(From):-1;
   if(T>=0&&T==ThroughAt(Stand[R]))++Shut;
   else Fail(FString::Printf(TEXT("room %s cannot be reached from the way in %d (%.1f %.1f)"),*In.Rooms[R].Id,S,Spawns[S].X,Spawns[S].Y));
  }
  if(R>0&&Has[0])
  {
   ++Ways;
   ++Counts.Same;
   if(G.Same(Stand[0],Stand[R]))++Reached;
   else if(const int32 T=ThroughAt(Stand[0]);T>=0&&T==ThroughAt(Stand[R]))ShutFrom0=1;
   else Fail(FString::Printf(TEXT("room %s cannot be reached from room %s"),*In.Rooms[R].Id,*In.Rooms[0].Id));
  }
  if(Shut+ShutFrom0>0)
  {
   Behind+=Shut+ShutFrom0;
   Lines.Add(FString::Printf(TEXT("room %s is behind a shut door (%s): not reached from %d way(s) in%s while it is shut, as the door rules say; reached through it when it is open"),
    *In.Rooms[R].Id,*ShutAt(In.Rooms[R].Box),Shut,ShutFrom0?*FString::Printf(TEXT(" nor from room %s"),*In.Rooms[0].Id):TEXT("")));
  }
 }
 Lines.Add(FString::Printf(TEXT("%d rooms, %d ways in: %d of %d ways through found, %d behind a shut door; %d connected parts"),In.Rooms.Num(),Spawns.Num(),Reached,Ways,Behind,G.Parts()));
 return bOk;
}

bool S47AlienPath::AuditDoors(const FGrid& G,TArray<FString>& Lines)
{
 using namespace S47AlienPathLocal;
 bool bOk=true;
 const FInput& In=G.Input();
 const auto Fail=[&](const FString& S){bOk=false;Lines.Add(TEXT("FAIL ")+S);};
 // every door: wide enough for a body, and joined to walk on both sides with no gap
 for(const FBoxId& D:In.Doors)
 {
  const double Wide=DoorWidth(G,D);
  if(Wide<AgentM*2.-1e-6)Fail(FString::Printf(TEXT("door %s: %.2f m at its narrowest, a body needs %.2f"),*D.Id,Wide,AgentM*2.));
  int32 Joined=0;double Nearest=1e9;FString NearestId;
  for(const FBoxId& Wk:In.Walk)
  {
   if(Wk.Id==D.Id&&Wk.Box==D.Box)continue;
   const double Gap=BoxGap(D.Box,Wk.Box);
   if(Gap<=GapM)++Joined;
   else if(Gap<Nearest){Nearest=Gap;NearestId=Wk.Id;}
  }
  // (a door out of a building may lead onto the open land, which is no rect: one walk rect and the land beyond is joined too)
  bool bLand=false;
  if(Joined<2&&In.Land)
  {
   const FVector2D C=D.Box.GetCenter();
   for(const FVector2D& P:{FVector2D(D.Box.Min.X-GapM,C.Y),FVector2D(D.Box.Max.X+GapM,C.Y),FVector2D(C.X,D.Box.Min.Y-GapM),FVector2D(C.X,D.Box.Max.Y+GapM)})bLand|=In.Land(P.X,P.Y);
  }
  if(Joined+(bLand?1:0)<2)Fail(FString::Printf(TEXT("door %s joins %d walk rect(s): the next nearest (%s) is %.2f m off, over %.2f"),*D.Id,Joined,*NearestId,Nearest>1e8?-1.:Nearest,GapM));
  else Lines.Add(FString::Printf(TEXT("door %s: %.2f m wide, joined"),*D.Id,Wide));
 }
 return bOk;
}

// ---------------- the rules, held by -S47SelfTest ----------------

bool S47AlienPath::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool bCond,const TCHAR* What){if(!bCond){bOk=false;Lines.Add(FString::Printf(TEXT("alienPath: FAIL %s"),What));}};
 const auto Box=[](double X0,double X1,double Z0,double Z1,const TCHAR* Id){return FBoxId{FBox2D(FVector2D(X0,Z0),FVector2D(X1,Z1)),FString(Id)};};
 // A small station as SARO is made: a hall, a corridor south of it that begins .8 m after the hall ends (the wall between), a door
 // zone across the threshold, a store off the corridor through a .9 m door, a table in the hall, the yard as open land round it.
 FInput In;
 In.Walk={Box(-5,5,-4,4,TEXT("hall")),Box(-5,2,4.8,6.2,TEXT("corridor")),Box(-2.9,-1.9,3.5,5.5,TEXT("southDoor")),Box(-5,-1,7,10,TEXT("store")),Box(-4.4,-3.5,5.6,7.6,TEXT("storeDoor")),Box(5.6,8,-1,3,TEXT("landing")),Box(4.6,6,.5,1.5,TEXT("eastDoor"))};
 In.Hull={In.Walk[0],In.Walk[1],In.Walk[3]};
 In.Rooms=In.Hull;
 In.Doors={In.Walk[2],In.Walk[4],In.Walk[6]};
 In.Solid={Box(-1,1,-1,1,TEXT("table"))};
 In.Land=[](double X,double Z){return FMath::Abs(X)>7.5||Z<-6.||Z>12.;};
 FGrid G;G.Begin(In);
 int32 Calls=0;while(!G.Build(20000)&&++Calls<400){}
 Check(G.Ready()&&Calls>1,TEXT("the grid is read a slice at a time and finishes"));
 if(!G.Ready())return false;
 Check(G.At(FVector2D(0,0))==ECell::Hard&&G.At(FVector2D(3,3))==ECell::Free&&G.At(FVector2D(0,4.4))==ECell::Hard&&G.At(FVector2D(-2.4,4.4))==ECell::Free&&G.At(FVector2D(0,-5.5))==ECell::Soft,
  TEXT("a collider and the wall between two rooms are Hard, the threshold under a door's zone Free, ground the walk refuses out of doors Soft"));
 Check(!G.Open(FVector2D(3,3.95))&&G.Open(FVector2D(3,3.5))&&G.Open(FVector2D(-2.4,4.4))&&G.Open(FVector2D(40,40)),TEXT("a body may not stand against a wall, may stand in a doorway's middle, and anywhere outside the bounds"));
 TArray<FVector2D> P;
 // from the yard to the store: in by the east door, through the hall, the south door, the corridor, the store's door
 const FVector2D Yard(11,2),Store(-2,8.5);
 Check(G.Path(Yard,Store,P)&&P.Num()>=4&&P.Num()<=20&&FVector2D::Distance(P.Last(),Store)<.2,TEXT("a way from the yard into the store through three doors, in a few straight legs"));
 bool bWalk=true;FVector2D At=Yard;
 for(const FVector2D& Q:P){bWalk&=G.Line(At,Q);At=Q;}
 Check(bWalk,TEXT("every leg of the way has room for a body"));
 const double Len=Length(P,0,Yard);
 Check(Len>18.&&Len<32.,TEXT("the way is the short one (18 to 32 m)"));
 Check(G.Wall(FVector2D(3,3),FVector2D(3,5.5))&&!G.Wall(FVector2D(3,3),FVector2D(3,3.98))&&G.Wall(FVector2D(-1.5,0),FVector2D(-.5,0)),TEXT("a wall or a table is between; a player against the wall can still be reached"));
 Check(!G.Line(FVector2D(3,3),FVector2D(3,5.5))&&G.Line(FVector2D(3,3),FVector2D(3,-3))&&!G.Line(FVector2D(-3,0),FVector2D(3,0)),TEXT("no straight walk through a wall or a table; one across the open floor"));
 // walking it: a body stepped along the way arrives, never in a wall, and a step into a wall slides along it
 {
  FVector2D Me=Yard;int32 K=0,Steps=0;bool bIn=true;
  for(;K<P.Num()&&Steps<4000;++Steps)
  {
   const FVector2D To=P[K]-Me;
   if(To.Size()<.2){++K;continue;}
   Me=G.Slide(Me,Me+To.GetSafeNormal()*.06);
   bIn&=G.Open(Me);
  }
  Check(K==P.Num()&&bIn,TEXT("a body stepped along the way arrives and is never in a wall"));
  const FVector2D Wall=G.Slide(FVector2D(3,3.7),FVector2D(3.05,3.85));
  Check(G.Open(Wall)&&Wall.Y<3.8&&Wall.X>3.,TEXT("a step into a wall slides along it"));
  Check(G.Slide(FVector2D(3,3.7),FVector2D(3,3.85)).Equals(FVector2D(3,3.7)),TEXT("a step straight into a wall is not taken"));
 }
 // a place gone round for a while: the way is another, or longer
 {
  TArray<FAvoid> Avoid;Avoid.Add({FVector2D(5.3,1.),1.2});
  TArray<FVector2D> Q;
  Check(G.Path(Yard,FVector2D(3,-3),Q,&Avoid)&&Length(Q,0,Yard)>8.,TEXT("a way is still found with a place to go round"));
 }
 // STALL-ROUTES-20261125: a firm way (the Roswell bodies' walk) keeps off the ground the walk refuses; without, the same two ends are
 // joined too (the yard south of the hall is Soft between the landing and the land beyond z -6)
 {
  const FVector2D A(11,2),B(0,-7);
  TArray<FVector2D> Firm,Any;
  const bool bFirm=G.Path(A,B,Firm,nullptr,true),bAny=G.Path(A,B,Any);
  bool bNoSoft=bFirm&&Firm.Num()>0;FVector2D From=A;
  for(const FVector2D& Q:Firm)
  {
   const double L=FVector2D::Distance(From,Q);
   for(int32 K=0;bNoSoft&&K<=FMath::Min(4000,FMath::CeilToInt32(L/(CellM*.5)));++K){const FVector2D S=L>1e-6?From+(Q-From)*FMath::Min(1.,K*CellM*.5/L):From;bNoSoft&=G.At(S)!=ECell::Soft;}
   From=Q;
  }
  Check(bAny&&bNoSoft&&FVector2D::Distance(Firm.Last(),B)<.2,TEXT("a firm way from the yard round the hall keeps to ground the walk may stand on, and arrives"));
 }
 // the audit: this station passes; with the door zone taken out the corridor and the store are cut off and it says so; a door made
 // .4 m wide is refused; a door that ends .25 m short of the room it leads to is reported as a gap
 {
  TArray<FString> L;
  const TArray<FVector2D> Spawns={Yard,FVector2D(-12,-9),FVector2D(0,15)};
  Check(Audit(G,Spawns,L),TEXT("the audit passes the station as built"));
  {
   const FGrid Copy=G.RouteSnapshot();
   TArray<FString> Split,Doors;FAuditCounts Counts;
   const bool bDoors=AuditDoors(G,Doors);
   const bool bRoutes=AuditRoutes(Copy,Spawns,Split,Counts);
   Split.Append(Doors);
   Check(!Copy.Input().Land&&!Copy.Input().Ground&&bDoors&&bRoutes&&Split==L
    &&Counts.Paths==2*Spawns.Num()*In.Rooms.Num()&&Counts.Same==In.Rooms.Num()-1,
    TEXT("isolated audit preserves all station routes in both directions, door findings and room links"));
  }
  FInput Cut=In;Cut.Walk.RemoveAt(2);Cut.Doors.RemoveAt(0);
  // (REVIEW3-20261125: bounded like the grid above, and said if it never got read)
  FGrid Gc;Gc.Begin(Cut);{int32 N=0;while(!Gc.Build(1<<20)&&++N<400){}}
  Check(Gc.Ready(),TEXT("the grid with the south door cut is read"));
  L.Reset();
  Check(!Audit(Gc,Spawns,L)&&L.ContainsByPredicate([](const FString& S){return S.Contains(TEXT("corridor cannot be reached"));}),TEXT("the audit finds rooms cut off when a threshold has no walk across it"));
  // PATH-TEST2-20261125: the same door shut (its zone in Shut, as FS47AlienPathWorld reads a disabled door zone): no finding, the
  // corridor and the store said to be behind it; and with a crate standing in the shut doorway they are cut off again
  {
   FInput Shut=Cut;Shut.Shut={In.Walk[2]};
   FGrid Gs;Gs.Begin(Shut);{int32 N=0;while(!Gs.Build(1<<20)&&++N<400){}}
   L.Reset();
   Check(Gs.Ready()&&Audit(Gs,Spawns,L)&&L.ContainsByPredicate([](const FString& S){return S.Contains(TEXT("corridor is behind a shut door (southDoor)"));})
    &&L.ContainsByPredicate([](const FString& S){return S.Contains(TEXT("store is behind a shut door"));}),TEXT("a room behind a shut door is said to be, and is no finding"));
   FInput Blocked=Shut;Blocked.Solid.Add(FBoxId{FBox2D(FVector2D(-3.,3.4),FVector2D(-1.8,5.6)),FString(TEXT("crate across the shut door"))});
   FGrid Gb;Gb.Begin(Blocked);{int32 N=0;while(!Gb.Build(1<<20)&&++N<400){}}
   L.Reset();
   Check(Gb.Ready()&&!Audit(Gb,Spawns,L)&&L.ContainsByPredicate([](const FString& S){return S.Contains(TEXT("corridor cannot be reached"));}),TEXT("a room behind a shut door that something stands in is still a finding"));
  }
  FInput Thin=In;Thin.Solid.Add(FBoxId{FBox2D(FVector2D(-2.9,4.),FVector2D(-2.3,4.8)),FString(TEXT("crate in the doorway"))});
  FGrid Gt;Gt.Begin(Thin);{int32 N=0;while(!Gt.Build(1<<20)&&++N<400){}}
  Check(Gt.Ready(),TEXT("the grid with a crate in the doorway is read"));
  L.Reset();
  Check(!Audit(Gt,Spawns,L)&&L.ContainsByPredicate([](const FString& S){return S.Contains(TEXT("door southDoor"))&&S.Contains(TEXT("narrowest"));}),TEXT("the audit refuses a door narrower than a body"));
  FInput Gap=In;Gap.Walk[4].Box.Max.Y=6.75;Gap.Doors[1]=Gap.Walk[4];
  FGrid Gg;Gg.Begin(Gap);{int32 N=0;while(!Gg.Build(1<<20)&&++N<400){}}
  Check(Gg.Ready(),TEXT("the grid with a door short of its room is read"));
  L.Reset();
  Check(!Audit(Gg,Spawns,L)&&L.ContainsByPredicate([](const FString& S){return S.Contains(TEXT("door storeDoor joins 1"));}),TEXT("the audit reports a door that ends short of the room it leads to (a gap over 5 cm)"));
 }
 // a door shut and opened again (Refresh: the same land, the rest worked out again): the way is gone, and back
 {
  FInput Shut=In;Shut.Walk.RemoveAt(2);Shut.Doors.RemoveAt(0);
  TArray<FVector2D> Q;
  G.Refresh(Shut);
  Check(G.Ready()&&!G.Path(Yard,Store,Q),TEXT("with the south door shut there is no way into the store"));
  G.Refresh(In);
  Check(G.Ready()&&G.Path(Yard,Store,Q)&&FMath::IsNearlyEqual(Length(Q,0,Yard),Len,.01),TEXT("opened again, the same way as before"));
 }
 // PATH-TILES-20261125: a cow (a collider 2.3 m across) walks the yard, then stands in the store's doorway, then is gone: each
 // time the grid worked out by tiles (s47.alien.PathTiles 1) is, cell for cell, room for room and part for part, the grid read
 // whole from the same rects; it stays in use while its parts are worked out a slice at a time; 0 reads the whole grid again
 {
  const auto Cow=[](double X,double Z){return FBoxId{FBox2D(FVector2D(X-1.15,Z-1.15),FVector2D(X+1.15,Z+1.15)),FString(TEXT("cow"))};};
  const auto Whole=[](const FInput& I,FGrid& Out){Out=FGrid();Out.Begin(I);int32 N=0;while(!Out.Build(1<<20)&&++N<400){}return Out.Ready();};
  FInput Herd=In;Herd.Solid.Add(Cow(9.,-4.8));
  FGrid Gl;
  Check(Whole(Herd,Gl),TEXT("tiles: the grid with a cow in the yard is read"));
  const int32 PartsAtFirst=Gl.Parts();
  FGrid Gw;
  const FVector2D Steps[3]={FVector2D(9.4,-4.8),FVector2D(-3.95,6.6),FVector2D(9.4,-4.6)};
  for(int32 K=0;K<4;++K)
  {
   FInput Next=Herd;
   if(K<3)Next.Solid.Last()=Cow(Steps[K].X,Steps[K].Y);else Next.Solid.Pop();
   const bool bAgain=Gl.Refresh(Next,1);
   Check(!bAgain&&Gl.Ready()&&Gl.LastTiles()>0&&Gl.LastTiles()<Gl.TileCount()/4,TEXT("tiles: a cow that moved reads only the tiles it touches, and the grid stays in use"));
   // REVIEW4-20261125 (s47.alien.PathSettleSafe): the cow gone from the doorway, the old parts still say the store is cut off; it is
   // reached at once all the same, and nobody would be put back for going there
   if(K==2&&SettleSafeOn()){TArray<FVector2D> Q2;Check(Gl.PartsStale()&&Gl.Same(Yard,Store)&&Gl.Path(Yard,Store,Q2),TEXT("settle safe: while the parts are worked out again, a way the old parts say is cut is found, and the two places count as joined"));}
   int32 Slices=0;while(!Gl.Settle(5000)&&++Slices<1000){}
   Check(!Gl.Settling()&&(K==0?Slices>1:true),TEXT("tiles: the connected parts are worked out a slice at a time and finish"));
   Check(Whole(Next,Gw)&&Gl.SameAs(Gw),K==0?TEXT("tiles: a cow moved .4 m in the yard: the same grid as read whole"):K==1?TEXT("tiles: a cow in the store's doorway: the same grid as read whole"):K==2?TEXT("tiles: the cow back in the yard: the same grid as read whole"):TEXT("tiles: the cow gone: the same grid as read whole"));
   if(K==1)Check(Gl.Parts()>PartsAtFirst&&!Gl.Same(Yard,Store),TEXT("tiles: the cow in the doorway cuts the store off, and the parts say so"));
   if(K==2)Check(Gl.Parts()==PartsAtFirst&&Gl.Same(Yard,Store),TEXT("tiles: the cow gone from the doorway, the store is joined again"));
   Herd=Next;
  }
  // REVIEW4-20261125: a fill under way goes on through a change it has not read yet (the cow moved again in the yard, the fill only at
  // its first cell) and still ends as the whole grid; it never begins again for nothing
  if(SettleSafeOn())
  {
   FInput C1=Herd;C1.Solid.Add(Cow(9.,-4.8));
   Gl.Refresh(C1,1);
   const bool bBegan=Gl.Settling();
   Gl.Settle(1);
   const int32 Was=Gl.SettleRestarts();
   FInput C2=Herd;C2.Solid.Add(Cow(9.4,-4.6));
   Gl.Refresh(C2,1);
   Check(bBegan&&Gl.PartsStale()&&Gl.SettleRestarts()==Was,TEXT("settle safe: a fill under way goes on through a change it has not reached"));
   Check(Gl.SettleLeft()>0&&Gl.SettleLeft()<=Gl.TileCount()*FGrid::TileN*FGrid::TileN*2+64,TEXT("settle safe: the work left is counted"));
   int32 Slices=0;while(!Gl.Settle(5000)&&++Slices<1000){}
   Check(!Gl.Settling()&&Gl.SettleRestarts()==0&&Whole(C2,Gw)&&Gl.SameAs(Gw),TEXT("settle safe: the fill gone on with ends as the whole grid, firm parts too"));
   Herd=C2;
  }
  // nothing changed: nothing read; s47.alien.PathTiles 0: the whole grid at once, the same
  Check(!Gl.Refresh(Herd,1)&&Gl.LastTiles()==0&&!Gl.Settling(),TEXT("tiles: the same colliders again read no tile"));
  FInput Back=Herd;Back.Solid.Add(Cow(9.,-4.8));
  Check(!Gl.Refresh(Back,0)&&Gl.LastTiles()==-1&&!Gl.Settling()&&Whole(Back,Gw)&&Gl.SameAs(Gw),TEXT("tiles off: the whole grid worked out again at once, as before"));
  // a door opened is no collider: the whole grid, as before
  FInput Shut=Back;Shut.Walk.RemoveAt(2);Shut.Doors.RemoveAt(0);
  Check(!Gl.Refresh(Shut,1)&&Gl.LastTiles()==-1&&Whole(Shut,Gw)&&Gl.SameAs(Gw),TEXT("tiles: a walk rect changed reads the whole grid"));
 }
 // REVIEW4-20261125 (s47.alien.PathFirmParts): a room with a door onto ground the walk refuses, and a patch of walk out in it: a
 // firm way there is refused at once (no cell looked at), any way is found; a firm way to Soft ground too
 if(FirmPartsOn())
 {
  FInput Is;
  Is.Walk={Box(0,4,0,4,TEXT("room")),Box(3.6,5.4,1.4,2.6,TEXT("roomDoor")),Box(8,10,0,2,TEXT("patch"))};
  Is.Hull={Is.Walk[0]};Is.Rooms=Is.Hull;Is.Doors={Is.Walk[1]};
  FGrid Gi;Gi.Begin(Is);{int32 N=0;while(!Gi.Build(1<<20)&&++N<400){}}
  TArray<FVector2D> Q;
  const FVector2D In0(2,2),Patch(9,1),SoftAt(7,-3);
  const bool bFirm=Gi.Ready()&&Gi.Path(In0,Patch,Q,nullptr,true);const int32 Looked=Gi.LastExpanded();
  const bool bAny=Gi.Ready()&&Gi.Path(In0,Patch,Q);
  Check(Gi.Ready()&&!bFirm&&Looked==0&&bAny&&Gi.Same(In0,Patch)&&!Gi.FirmSame(In0,Patch),TEXT("firm parts: no firm way to a patch of walk across refused ground: refused at once; any way is found"));
  const bool bSoft=Gi.At(SoftAt)==ECell::Soft&&!Gi.Path(In0,SoftAt,Q,nullptr,true)&&Gi.LastExpanded()==0&&Gi.Path(In0,SoftAt,Q);
  Check(bSoft,TEXT("firm parts: a firm way onto refused ground is refused at once; any way still goes there"));
  Check(G.FirmSame(FVector2D(11,2),FVector2D(0,-7)),TEXT("firm parts: the station's firm way round the hall is one firm part"));
 }
 // held: under .3 m in 2 s while trying: three new ways, then back off, then out and in again; free again 2 m on
 {
  FStuck S;int32 Replan=0,Back=0,Out=0;
  for(int32 I=0;I<int32(12./.05);++I)switch(StepStuck(S,FVector2D(1+.0002*I,1),true,.05)){case EStuck::Replan:++Replan;break;case EStuck::BackOff:++Back;break;case EStuck::Respawn:++Out;break;default:break;}
  Check(Replan==3&&Back==1&&Out>=1&&S.Still>11.,TEXT("held: three new ways, then it backs off, then it is to be put in again"));
  FStuck T;bool bAny=false;
  for(int32 I=0;I<200;++I)bAny|=StepStuck(T,FVector2D(I*.05,0),true,.05)!=EStuck::None;
  for(int32 I=0;I<200;++I)bAny|=StepStuck(T,FVector2D(0,0),false,.05)!=EStuck::None;
  Check(!bAny,TEXT("one that walks on, or does not try to move, is never held"));
  FStuck U;
  for(int32 I=0;I<45;++I)StepStuck(U,FVector2D(0,0),true,.05);
  Check(U.Replans==1,TEXT("held once after 2 s"));
  for(int32 I=0;I<60;++I)StepStuck(U,FVector2D(I*.05,0),true,.05);
  Check(U.Replans==0&&U.Events==1,TEXT("2 m on it is free again"));
 }
 // room between bodies, and the wait at a narrow place
 {
  const FVector2D A(0,0),B(.3,0);
  Check(Push(A,.3,B,.3,1).X<0&&Push(A,.3,FVector2D(2,0),.3,1).IsZero()&&!Push(A,.3,A,.3,1).IsZero()&&!Push(A,.3,A,.3,1).Equals(Push(A,.3,A,.3,2)),TEXT("two too near are pushed apart, two far apart are not, two on one spot each their own way"));
  Check(WaitsFor(A,FVector2D(1,0),5,FVector2D(.6,0),FVector2D(1,0),9)&&!WaitsFor(FVector2D(.6,0),FVector2D(1,0),9,A,FVector2D(1,0),5),TEXT("in a line the one behind waits, the one ahead does not"));
  Check(WaitsFor(A,FVector2D(1,0),5,FVector2D(.6,0),FVector2D(-1,0),2)&&!WaitsFor(FVector2D(.6,0),FVector2D(-1,0),2,A,FVector2D(1,0),5),TEXT("meeting head on, the lower serial goes first"));
  Check(!WaitsFor(A,FVector2D(1,0),5,FVector2D(.6,1.),FVector2D(1,0),2),TEXT("one beside it is not waited for"));
 }
 Check(CellM*2.5<=AgentM+1e-9&&AgentM*2.<=.8,TEXT("a body fits a door of .8 m"));
 // PLAY-31-19: bidirectional doorway traversal on the station (Store -> Yard matches Yard -> Store, firm both ways, Slide never hangs on threshold or wall)
 {
  TArray<FVector2D> POut,PFirmIn,PFirmOut;
  const bool bOut=G.Path(Store,Yard,POut);
  const bool bFirmIn=G.Path(Yard,Store,PFirmIn,nullptr,true);
  const bool bFirmOut=G.Path(Store,Yard,PFirmOut,nullptr,true);
  bool bFirmLegs=bFirmIn&&bFirmOut;
  FVector2D PrevLeg=Yard;
  for(const FVector2D& Wp:PFirmIn){bFirmLegs&=G.Line(PrevLeg,Wp,nullptr,true);PrevLeg=Wp;}
  PrevLeg=Store;
  for(const FVector2D& Wp:PFirmOut){bFirmLegs&=G.Line(PrevLeg,Wp,nullptr,true);PrevLeg=Wp;}
  FVector2D BackMe=Store;int32 BackK=0,BackSteps=0;bool bBackOpen=true;
  for(;BackK<POut.Num()&&BackSteps<4000;++BackSteps)
  {
   const FVector2D StepTo=POut[BackK]-BackMe;
   if(StepTo.Size()<.2){++BackK;continue;}
   BackMe=G.Slide(BackMe,BackMe+StepTo.GetSafeNormal()*.06);
   bBackOpen&=G.Open(BackMe);
  }
  Check(bOut&&POut.Num()>=4&&FVector2D::Distance(POut.Last(),Yard)<.2&&bFirmLegs&&BackK==POut.Num()&&bBackOpen,
   TEXT("PLAY-31-19: a body walks cleanly both in and out through three doors without snagging on threshold or wall"));
 }
 // PLAY-31-19: actual 0.80 m doorway with threshold step-edge (doorway exempts step edge; kerb outside is Soft and firm Line never jumps a 0.1 m Soft strip; mid-Height Refresh keeps Edges)
 {
  FInput StepIn;
  StepIn.Walk={Box(-3.,3.,-3.,3.,TEXT("inRoom")),Box(-4.,4.,3.8,7.,TEXT("outApron")),Box(-.40,.40,2.5,4.5,TEXT("door80"))};
  StepIn.Hull={StepIn.Walk[0]};
  StepIn.Rooms={StepIn.Walk[0],StepIn.Walk[1]};
  StepIn.Doors={StepIn.Walk[2]};
  StepIn.Land=[](double X,double Z){return Z>=3.8&&Z<=7.&&FMath::Abs(X)<=4.;};
  StepIn.EdgeM=.24;
  // Upper apron (-0.60) drops 0.40 m onto lower apron (-1.00) at z 5.5 for x < 2, while x >= 2 ramps smoothly over 0.80 m (0.05 m/cell <= 0.24).
  StepIn.Ground=[](double X,double Z){
   if(Z<3.4)return 0.;
   if(Z<5.5)return -.60;
   if(X>=2.)return Z<6.3?-.60-.40*((Z-5.5)/.80):-1.00;
   return -1.00;
  };
  FGrid Gs;Gs.Begin(StepIn);
  int32 HCells=0;
  // Read Land completely, advance partway into Height, then Refresh with Walk changed: must not finish prematurely with empty Edges.
  FGrid Gm;Gm.Begin(StepIn);
  const int32 TotalCells=FMath::CeilToInt32((Gm.BoundsMax().X-Gm.BoundsMin().X)/CellM)*FMath::CeilToInt32((Gm.BoundsMax().Y-Gm.BoundsMin().Y)/CellM);
  Gm.Build(TotalCells-1);
  Gm.Build(11); // finishes Land and reads partway into Height
  FInput StepIn2=StepIn;
  StepIn2.Walk.Add(Box(1.8,2.7,2.5,4.5,TEXT("doorSide")));
  StepIn2.Doors.Add(StepIn2.Walk.Last());
  Gm.Refresh(StepIn2);
  const bool bStillReading=!Gm.Ready();
  while(!Gm.Build(1<<20)&&++HCells<400){}
  HCells=0;
  while(!Gs.Build(1<<20)&&++HCells<400){}
  const FVector2D InsidePt(0.,0.),ApronPt(0.,4.2),LowerPt(0.,6.4);
  TArray<FVector2D> OutWay,InWay,RoundKerbOut,RoundKerbIn;
  const bool bOutDoor=Gs.Ready()&&Gs.Path(InsidePt,ApronPt,OutWay,nullptr,true)&&OutWay.Num()>0;
  const bool bInDoor=Gs.Ready()&&Gs.Path(ApronPt,InsidePt,InWay,nullptr,true)&&InWay.Num()>0;
  const bool bRoundOut=Gs.Ready()&&Gs.Path(InsidePt,LowerPt,RoundKerbOut,nullptr,true);
  const bool bRoundIn=Gs.Ready()&&Gs.Path(LowerPt,InsidePt,RoundKerbIn,nullptr,true);
  bool bNoKerbCross=bRoundOut&&bRoundIn;
  for(const FVector2D& Wp:RoundKerbOut)bNoKerbCross&=Gs.At(Wp)!=ECell::Soft;
  for(const FVector2D& Wp:RoundKerbIn)bNoKerbCross&=Gs.At(Wp)!=ECell::Soft;
  const double W80=DoorWidth(Gs,StepIn.Doors[0]);
  Check(bStillReading&&Gm.Ready()&&Gm.At(FVector2D(0.,5.55))==ECell::Soft&&Gs.At(FVector2D(0.,3.4))==ECell::Free
   &&Gs.At(FVector2D(0.,5.55))==ECell::Soft&&W80>=AgentM*2.-1e-6&&W80<=.81
   &&bOutDoor&&bInDoor&&bNoKerbCross,
   TEXT("PLAY-31-19: 0.80 m doorway threshold exempts step-edge both ways, kerb outside forces detour, and mid-height Refresh preserves step edges"));
  // Narrow 0.10 m Soft strip 0.15 m ahead of a Free start must not be skipped by Line(..., true).
  // (No Hull over x 2.0..2.1, otherwise Hull marks unwalkable room ground as Hard rather than Soft.)
  FInput StripIn;
  StripIn.Walk={Box(0.,1.99,0.,2.,TEXT("west")),Box(2.11,4.,0.,2.,TEXT("east"))};
  StripIn.Rooms={Box(0.,4.,0.,2.,TEXT("room"))};
  StripIn.Land=[](double,double){return false;};
  FGrid GStrip;GStrip.Begin(StripIn);{int32 N=0;while(!GStrip.Build(1<<20)&&++N<400){}}
  Check(GStrip.Ready()&&GStrip.At(FVector2D(1.85,1.05))==ECell::Free&&GStrip.At(FVector2D(2.05,1.05))==ECell::Soft
   &&GStrip.At(FVector2D(2.15,1.05))==ECell::Free&&!GStrip.Line(FVector2D(1.85,1.05),FVector2D(2.15,1.05),nullptr,true),
   TEXT("PLAY-31-19: firm Line refuses a narrow 0.10 m Soft strip within the first 0.25 m of a Free start"));
 }
 // ALIEN-AI-20261120: East Wing rooms, partition doorways, exterior doors and corridor/yard connected cleanly both ways
 {
  FInput Ew;
  Ew.Rooms={
   Box(20.85,26.0,-5.25,5.25,TEXT("wing lab")),
   Box(26.0,31.6,-5.25,0.5,TEXT("wing parts")),
   Box(26.0,31.6,0.5,5.25,TEXT("wing calibration")),
   Box(31.6,38.35,-5.25,5.25,TEXT("garage"))
  };
  const FBoxId LockPersonnel=Box(21.3,22.4,5.25,5.5,TEXT("eastwing:lock-personnel"));
  const FBoxId LockService=Box(38.35,38.6,1.2,2.3,TEXT("eastwing:lock-service"));
  const FBoxId LockGarage=Box(33.2,37.6,5.25,5.5,TEXT("eastwing:lock-garage"));
  Ew.Solid={
   Box(20.6,20.85,-5.5,5.5,TEXT("eastwing:w")),
   Box(20.6,38.6,-5.5,-5.25,TEXT("eastwing:n")),
   Box(20.6,21.3,5.25,5.5,TEXT("eastwing:s0")),
   Box(22.4,33.2,5.25,5.5,TEXT("eastwing:s1")),
   Box(37.6,38.6,5.25,5.5,TEXT("eastwing:s2")),
   Box(38.35,38.6,-5.5,1.2,TEXT("eastwing:e0")),
   Box(38.35,38.6,2.3,5.5,TEXT("eastwing:e1")),
   Box(25.92,26.08,-5.5,2.4,TEXT("eastwing:lab0")),
   Box(25.92,26.08,3.4,5.5,TEXT("eastwing:lab1")),
   Box(26.0,28.3,0.42,0.58,TEXT("eastwing:st0")),
   Box(29.3,31.6,0.42,0.58,TEXT("eastwing:st1")),
   Box(31.52,31.68,-5.5,-3.0,TEXT("eastwing:g0")),
   Box(31.52,31.68,-2.0,2.9,TEXT("eastwing:g1")),
   Box(31.52,31.68,3.9,5.5,TEXT("eastwing:g2"))
  };
  Ew.Land=[](double X,double Z){return X>=17.&&X<=42.&&Z>=-8.&&Z<=9.;};
  FGrid Gew;Gew.Begin(Ew);{int32 N=0;while(!Gew.Build(1<<20)&&++N<400){}}
  Check(Gew.Ready(),TEXT("ALIEN-AI-20261120: East Wing grid built without Hull"));
  const FVector2D LabPt(23.4,0.),PartsPt(28.8,-2.3),CalPt(28.8,3.0),GaragePt(35.0,0.);
  const FVector2D ExtPers(21.85,7.5),ExtServ(40.5,1.75),ExtGar(35.4,7.5),ExtNorth(29.0,-7.0);
  TArray<FString> EwAudit;
  Check(Audit(Gew,{ExtPers,ExtServ,ExtGar,ExtNorth},EwAudit),TEXT("ALIEN-AI-20261120: East Wing passes Audit bidirectionally across all rooms and exterior doors"));
  const TArray<FVector2D> AllPts={LabPt,PartsPt,CalPt,GaragePt,ExtPers,ExtServ,ExtGar};
  bool bAllPairs=true;
  for(int32 Ia=0;Ia<AllPts.Num();++Ia)for(int32 Ib=0;Ib<AllPts.Num();++Ib)if(Ia!=Ib)
  {
   TArray<FVector2D> Route;
   bAllPairs&=Gew.Path(AllPts[Ia],AllPts[Ib],Route,nullptr,true)&&Route.Num()>0&&FVector2D::Distance(Route.Last(),AllPts[Ib])<.2;
  }
  // Walk full chain both ways via Slide across personnel door, lab/cal/parts/garage partitions, and service door.
  const auto WalkChain=[&Gew](TConstArrayView<FVector2D> Stops)
  {
   FVector2D Cur=Stops[0];bool bChainOk=Gew.Open(Cur);
   for(int32 S=1;S<Stops.Num()&&bChainOk;++S)
   {
    TArray<FVector2D> Leg;
    if(!Gew.Path(Cur,Stops[S],Leg,nullptr,true)||Leg.IsEmpty()){bChainOk=false;break;}
    int32 LegIdx=0,Lim=0;
    for(;LegIdx<Leg.Num()&&Lim<4000;++Lim)
    {
     const FVector2D D=Leg[LegIdx]-Cur;
     if(D.Size()<.2){++LegIdx;continue;}
     Cur=Gew.Slide(Cur,Cur+D.GetSafeNormal()*.06);
     bChainOk&=Gew.Open(Cur);
    }
    bChainOk&=(LegIdx==Leg.Num()&&FVector2D::Distance(Cur,Stops[S])<.25);
   }
   return bChainOk;
  };
  const TArray<FVector2D> ForwardChain={ExtPers,LabPt,CalPt,PartsPt,GaragePt,ExtServ};
  const TArray<FVector2D> ReverseChain={ExtServ,GaragePt,PartsPt,CalPt,LabPt,ExtPers};
  Check(bAllPairs&&WalkChain(ForwardChain)&&WalkChain(ReverseChain),
   TEXT("ALIEN-AI-20261120: all East Wing rooms and exterior doors connect and Slide cleanly both ways"));
  // Personnel door closed: wing lab still escapes and re-enters both ways via calibration -> garage -> service/garage doors.
  FInput EwNoPers=Ew;EwNoPers.Solid.Add(LockPersonnel);
  Gew.Refresh(EwNoPers,0);
  TArray<FVector2D> EscOut,EscIn,ToPers;
  const bool bEscOut=Gew.Ready()&&Gew.Path(LabPt,ExtServ,EscOut,nullptr,true)&&Length(EscOut,0,LabPt)>12.;
  const bool bEscIn=Gew.Ready()&&Gew.Path(ExtServ,LabPt,EscIn,nullptr,true)&&Length(EscIn,0,ExtServ)>12.;
  const bool bRoundPers=Gew.Ready()&&Gew.Path(LabPt,ExtPers,ToPers,nullptr,true)&&Length(ToPers,0,LabPt)>22.;
  Check(bEscOut&&bEscIn&&bRoundPers&&WalkChain({LabPt,CalPt,GaragePt,ExtServ})&&WalkChain({ExtServ,GaragePt,CalPt,LabPt}),
   TEXT("ALIEN-AI-20261120: personnel door closed reroutes wing lab <-> exterior both ways via calibration and garage"));
  // Personnel + garage doors closed: service door alone still links wing lab <-> exterior both ways.
  FInput EwServOnly=EwNoPers;EwServOnly.Solid.Add(LockGarage);
  Gew.Refresh(EwServOnly,0);
  TArray<FVector2D> SrvOut,SrvIn;
  Check(Gew.Ready()&&Gew.Path(LabPt,ExtServ,SrvOut,nullptr,true)&&Gew.Path(ExtServ,LabPt,SrvIn,nullptr,true),
   TEXT("ALIEN-AI-20261120: personnel and garage doors closed still link wing lab <-> service door both ways"));
  // All three exterior doors closed: exterior isolated both ways, while all four interior rooms stay connected both ways.
  FInput EwSealed=EwServOnly;EwSealed.Solid.Add(LockService);
  Gew.Refresh(EwSealed,0);
  bool bInteriorConnected=Gew.Ready();
  const TArray<FVector2D> InnerPts={LabPt,PartsPt,CalPt,GaragePt};
  for(int32 Ia=0;Ia<InnerPts.Num();++Ia)for(int32 Ib=0;Ib<InnerPts.Num();++Ib)if(Ia!=Ib)
  {
   TArray<FVector2D> Route;
   bInteriorConnected&=Gew.Path(InnerPts[Ia],InnerPts[Ib],Route,nullptr,true);
  }
  TArray<FVector2D> SealedOut,SealedIn;
  Check(bInteriorConnected&&!Gew.Path(LabPt,ExtServ,SealedOut,nullptr,true)&&!Gew.Path(ExtServ,LabPt,SealedIn,nullptr,true)
   &&!Gew.Same(LabPt,ExtPers),
   TEXT("ALIEN-AI-20261120: all exterior East Wing locks closed isolate yard both ways while interior 4 rooms stay connected"));
  // Reopening personnel door restores short bidirectional route.
  Gew.Refresh(Ew,0);
  TArray<FVector2D> ReopenOut,ReopenIn;
  Check(Gew.Ready()&&Gew.Path(LabPt,ExtPers,ReopenOut,nullptr,true)&&Length(ReopenOut,0,LabPt)<10.
   &&Gew.Path(ExtPers,LabPt,ReopenIn,nullptr,true)&&Length(ReopenIn,0,ExtPers)<10.,
   TEXT("ALIEN-AI-20261120: reopening East Wing personnel door restores direct bidirectional route"));
 }
 return bOk;
}
