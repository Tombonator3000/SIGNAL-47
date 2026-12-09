// Original roadside composition using a private, bounded native nature kit.
#include "S47RouteNature.h"
#include "S47Fab1116.h"
#include "S47Fab1123.h"
#include "S47GroundEdits.h"
#include "S47SaroClip.h"
#include "S47Web.h"
#include "S47Geo.h"
#include "S47GroundCover.h"
#include "S47MotelV2.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "StaticMeshResources.h"

namespace
{
 using namespace S47RoadTerrain;
 const FVector SiteToCanonical(8024,0,-300);
#include "S47RouteNatureSeam.inl"
 struct FFamily { const TCHAR* Name; int32 Cull; bool Rock; UStaticMesh* Mesh=nullptr; TArray<FTransform> Instances; TArray<FTransform> Before; };
 // PT-ROCKS-20261109 (Tom, d36: "store steiner i ørkenen er bare delvis modellert (avkuttet side)"): the scanned rocks of the private kit
 // are open or cut flat where the scan ended (Megascans: a cliff's back, a boulder's underside), and through the opening one sees the
 // inside of the far wall, black. Each family's largest cut, measured in its own axes by Tools/routenature/cut_faces.py (the drawn
 // LOD0, welded: open boundaries and flat patches): its outward normal, and how high its top edge stands over the mesh's lowest point
 // (metres at scale 1). A cut that faces sideways is turned away from the road, where nobody stands; one that faces down is sunk
 // under the ground to its top edge. A family not listed here stands as authored.
 struct FCut { const TCHAR* Name; double Nx,Ny,Nz,Rise; };
 const FCut Cuts[]={
  // Measured 9 November 13:30 (cut_faces.json, the drawn LOD0 welded; none of the four materials two-sided, their LODs in one frame).
  // Every one is an open shell: what showed black through the opening was the inside of the far wall.
  {TEXT("Cliff_A"),.003,-.996,-.094,7.23},   // the whole back open, top to foot: 28 % of the surface
  {TEXT("Boulder_A"),0,0,-1,.01},            // the underside open, at the base
  {TEXT("Boulder_B"),.001,-.002,-1,.04},     // the underside open, at the base
  {TEXT("Outcrop_A"),-.002,-.517,-.856,.76}, // open behind and under, the whole height: turned away, not sunk
 };
 const FCut* CutOf(const TCHAR* Name)
 {
  for(const FCut& C:Cuts)if(*C.Name&&FCString::Strcmp(C.Name,Name)==0)return &C;
  return nullptr;
 }
 // The turn that sets the cut's outward side away from the road (Side: -1 the rock stands west of it, +1 east), within +-12 degrees of
 // straight out by the authored turn, so that the group does not line up. Unreal's yaw turns +X toward +Y; road-local X is Unreal's X.
 double FaceAway(const FFamily& F,double Yaw,double Side)
 {
  const FCut* C=CutOf(F.Name);
  if(!C||FMath::Square(C->Nx)+FMath::Square(C->Ny)<.09)return Yaw; // none, or one that faces down: the sink hides it
  const double Out=Side<0?180.:0.,Cut=FMath::RadiansToDegrees(FMath::Atan2(C->Ny,C->Nx));
  return Out-Cut+(FMath::Fmod(FMath::Abs(Yaw),24.)-12.);
 }
 // How much deeper than the old tenth of a metre: a cut straight down to its top edge, and 4 cm more.
 double CutSink(const FFamily& F,double Scale)
 {
  const FCut* C=CutOf(F.Name);
  return C&&C->Nz<-.95?(C->Rise+.04)*Scale:0.; // (straight down only: the outcrop's open back-and-under is turned; sinking it would bury it)
 }
 struct FCluster { double X,Z,Scale; int32 Seed; };
 // Road-local metres: four distinct outcrops on the SARO approach, two on the
 // middle highway and one south of Caliche. The road and its long sightline stay open.
 constexpr FCluster Clusters[]={{-43,-170,.78,4701},{39,-100,.62,4702},{-48,-12,.95,4703},{43,58,.72,4704},
  {-52,900,1.05,4705},{58,1320,.95,4706},{-48,2360,.72,4707}};
 struct FKeep { double X0,X1,Z0,Z1; };
 bool In(const FKeep& B,double X,double Z,double R)
 {return X>=B.X0-R&&X<=B.X1+R&&Z>=B.Z0-R&&Z<=B.Z1+R;}

 bool Clear(double X,double Z,double Radius,bool Rock,bool Gravel)
 {
  // Native pool, deck and rear paths supersede the old fixed motel footprint.
  // This generator uses road-local metres; the installed footprint uses SARO.
  for(const FVector4& B:FS47MotelV2::LandscapeFootprints())
   if(X-24>=B.X-Radius&&X-24<=B.Y+Radius&&Z+300>=B.Z-Radius&&Z+300<=B.W+Radius)return false;
  // The complete transformed footprint must clear the road, its 16.5m flat
  // verge (large rocks additionally clear the 20.4m driving boundary), and walks.
  const double Lane=Rock?20.4:Gravel?6.3:Z<100?10.0:7.5;
  const double HOff=FMath::Abs(S47RoadTerrain::HighwaySignedOffset(X,Z));
  if(HOff<Lane+Radius)return false;
  if(Z<-264+Radius || (Z<100 && Z>80-Radius))return false;
  if(Z<100 && (X-Radius<-100 || X+Radius>100))return false;
  if(Z<100 && FMath::Abs(Z+200)<1.6+Radius)return false; // measured patch front; skirt owns it
  // Existing fences, including the original near-SARO prop rows; do not bury
  // their posts or let plants grow through wire. The native power pass runs first.
  if(Z>=-200-Radius&&Z<=2900+Radius&&FMath::Abs(HOff-21)<.8+Radius)return false;
  if(Z>=-230-Radius&&Z<=340+Radius)
   for(double Fx:{-16.5,13.5})if(FMath::Abs(X-Fx)<.7+Radius)return false;
  if(Z<100)
  {
   if(FMath::Abs(X+13)<1.2+Radius)return false; // west power-line foundations
   if(FMath::Abs(Z+254)<1.4+Radius)return false; // SARO spur at site z46
  }
  const FNear Track=TrackNearest(X,Z);
  if(Track.D<TrackHalf(Track.S)+TRK.Soft+2+Radius)return false;
  if(S47GroundEdits::Clears(X,Z,Radius))return false; // CALICHE-GROUND: a site's pad, bank or cut
  if(OldNearest(X,Z).D<17+Radius || OnRanchRoad(X,Z))return false;
  // Story footprints and their views/approaches. These are deliberately wider
  // than the small meshes: cattle, wreck, motel, deputy, diner and all Caliche doors.
  constexpr FKeep Keep[]={ {-160,24,440,720}, {-40,-10,130,190}, {-38,5,335,430},
   {-18,22,1645,1740}, {-49,24,1965,2024}, {-48,56,2012,2310} };
  for(const FKeep& B:Keep)if(In(B,X,Z,Radius))return false;
  return true;
 }

 double Ground(double X,double Z)
 {
  // Same surface selection as SaroFlora/World::MakeLands. Do not extend the
  // Caliche-only authoring helper here: it omits this northern join and the motel.
  if(Z>=-200)return SurfaceY(X,Z);
  double Y=S47GroundCover::SaroLand(X-24,Z+300);
  if(Z>-264&&FMath::Abs(X)<HWY.Flat)Y=FMath::Max(Y,S47RoadShape::HLow(X,Z));
  return Y;
 }

 bool Place(FFamily& Family,double X,double Z,double Scale,double Yaw,const FFamily* RockFamilies=nullptr,double Side=0)
 {
  if(!Family.Mesh)return false;
  // (PT-ROCKS-20261109: turned so the cut faces away from the road; the authored turn kept for F10's before picture)
  const double Authored=Yaw;
  if(Family.Rock&&Side!=0)Yaw=FaceAway(Family,Yaw,Side);
  const FBox Bounds=Family.Mesh->GetBoundingBox();
  FTransform T(FRotator(0,Yaw,0),FVector::ZeroVector,FVector(Scale));
  const FBox Rotated=Bounds.TransformBy(T);
  const double Radius=FMath::Sqrt(FMath::Square(FMath::Max(FMath::Abs(Rotated.Min.X),FMath::Abs(Rotated.Max.X)))+
   FMath::Square(FMath::Max(FMath::Abs(Rotated.Min.Y),FMath::Abs(Rotated.Max.Y))))/100.;
  const bool Gravel=FString(Family.Name).StartsWith(TEXT("Pebble"));
  if(!FMath::IsFinite(Radius)||Radius<=0||Radius>18||!Clear(X,Z,Radius,Family.Rock,Gravel))return false;
  // Vegetation/debris belongs beside the buried rock base, never growing through
  // the opaque body. All four solid families are populated before each lee drift.
  if(RockFamilies)for(int32 I=0;I<4;++I)for(const auto& Rock:RockFamilies[I].Instances)
  {
   const FBox B=RockFamilies[I].Mesh->GetBoundingBox().TransformBy(Rock);
   if(8000+X>=B.Min.X/100.-Radius-.08&&8000+X<=B.Max.X/100.+Radius+.08&&
      Z>=B.Min.Y/100.-Radius-.08&&Z<=B.Max.Y/100.+Radius+.08)return false;
  }
  double Y=Ground(X,Z);
  // Lowest sampled support buries the irregular base, so a low corner cannot
  // float on the higher centre sample. Native pivots may lie below/above their base.
  for(double Dx:{Rotated.Min.X,Rotated.Max.X})for(double Dz:{Rotated.Min.Y,Rotated.Max.Y})
   Y=FMath::Min(Y,Ground(X+Dx/100.,Z+Dz/100.));
  const double Sink=Family.Rock?.10*Scale+CutSink(Family,Scale):Gravel?.006:.015;
  T.SetTranslation(S47Three::ToUE(8000+X,Y-Rotated.Min.Z/100.-Sink,Z));
  Family.Instances.Add(T);
  if(Family.Rock)
  {
   // as it stood before 9 November at the same place: the authored turn, a tenth of a metre down from its own lowest corner
   FTransform B(FRotator(0,Authored,0),FVector::ZeroVector,FVector(Scale));
   const FBox RB=Family.Mesh->GetBoundingBox().TransformBy(B);
   double YB=Ground(X,Z);
   for(double Dx:{RB.Min.X,RB.Max.X})for(double Dz:{RB.Min.Y,RB.Max.Y})YB=FMath::Min(YB,Ground(X+Dx/100.,Z+Dz/100.));
   B.SetTranslation(S47Three::ToUE(8000+X,YB-RB.Min.Z/100.-.10*Scale,Z));
   Family.Before.Add(B);
  }
  return true;
 }

 void AddBlock(AS47Web* W,const FBox& B,const FString& Area,const FString& Id)
 {
  FS47Rect R;R.MinX=B.Min.X/100.;R.MaxX=B.Max.X/100.;R.MinZ=B.Min.Y/100.;R.MaxZ=B.Max.Y/100.;R.Id=Id;
  W->CollidersMutable(Area).Add(R);
  // EnsureLegs replaces its provisional obstacles with DriveData. Publish both
  // lists before world creation, as the established Props::AddCollider does.
  const auto& Data=W->DriveData();const TSharedPtr<FJsonObject>* Legs=nullptr,*Leg=nullptr;
  const TArray<TSharedPtr<FJsonValue>>* Old=nullptr;
  if(!Data.IsValid()||!Data->TryGetObjectField(TEXT("legs"),Legs)||!(*Legs)->TryGetObjectField(Area,Leg)||!(*Leg)->TryGetArrayField(TEXT("obstacles"),Old))return;
  TArray<TSharedPtr<FJsonValue>> All=*Old;
  TArray<TSharedPtr<FJsonValue>> Box={MakeShared<FJsonValueNumber>(R.MinX),MakeShared<FJsonValueNumber>(R.MaxX),
   MakeShared<FJsonValueNumber>(R.MinZ),MakeShared<FJsonValueNumber>(R.MaxZ)};
  All.Add(MakeShared<FJsonValueArray>(Box));(*Leg)->SetArrayField(TEXT("obstacles"),All);
 }

 // BLOCKERS-20261109: the strips a big rock's foot is held by (Unreal centimetres; Ground the foot's points, Foot their box, In how far
 // in from the outline). None for a foot under Big (2.5 m) either way: there one box is close enough, and the walk keeps few boxes.
 void SliceFoot(const TArray<FVector2D>& Ground,const FBox& Foot,const FVector& In,double Z0,double Z1,TArray<FBox>& Out,double Big=250)
 {
  constexpr double Strip=60;
  const FVector Size=Foot.GetSize();
  if(Ground.Num()<3||Size.X<Big||Size.Y<Big)return;
  // The convex hull of the foot (Andrew's monotone chain), anticlockwise.
  TArray<FVector2D> P=Ground;
  P.Sort([](const FVector2D& A,const FVector2D& B){return A.X<B.X||(A.X==B.X&&A.Y<B.Y);});
  const auto Turn=[](const FVector2D& O,const FVector2D& A,const FVector2D& B){return (A.X-O.X)*(B.Y-O.Y)-(A.Y-O.Y)*(B.X-O.X);};
  TArray<FVector2D> Hull;Hull.SetNum(2*P.Num());int32 K=0;
  for(int32 I=0;I<P.Num();++I){while(K>=2&&Turn(Hull[K-2],Hull[K-1],P[I])<=0)--K;Hull[K++]=P[I];}
  for(int32 I=P.Num()-2,Lower=K+1;I>=0;--I){while(K>=Lower&&Turn(Hull[K-2],Hull[K-1],P[I])<=0)--K;Hull[K++]=P[I];}
  Hull.SetNum(FMath::Max(K-1,0));
  if(Hull.Num()<3)return;
  // Cut across the longer side: Along is that axis (0 x, 1 y), Across the other.
  const int32 Along=Size.X>=Size.Y?0:1,Across=1-Along;
  const double A0=Foot.Min[Along],A1=Foot.Max[Along];
  const int32 N=FMath::CeilToInt((A1-A0)/Strip);
  for(int32 S=0;S<N;++S)
  {
   const double S0=A0+(A1-A0)*S/N,S1=A0+(A1-A0)*(S+1)/N,Mid=(S0+S1)*.5;
   double C0=1e18,C1=-1e18;
   for(int32 I=0;I<Hull.Num();++I)
   {
    const FVector2D& Pa=Hull[I];const FVector2D& Pb=Hull[(I+1)%Hull.Num()];
    const double Ha=Pa[Along]-Mid,Hb=Pb[Along]-Mid;
    if(Ha*Hb>0||Ha==Hb)continue;
    const double C=Pa[Across]+(Pb[Across]-Pa[Across])*(Ha/(Ha-Hb));
    C0=FMath::Min(C0,C);C1=FMath::Max(C1,C);
   }
   C0+=In[Across];C1-=In[Across];
   if(C1-C0<10)continue; // a sliver at a tip: the walker's radius covers it
   FVector Lo(0,0,Z0),Hi(0,0,Z1);
   Lo[Along]=S==0?S0+In[Along]:S0;Hi[Along]=S==N-1?S1-In[Along]:S1;Lo[Across]=C0;Hi[Across]=C1;
   Out.Add(FBox(Lo,Hi));
  }
 }

 // ROCK-STRIPS-BAKED-20261125 (Looks M6: SARO walks 468 boxes in the editor, 417 in the package): a cooked mesh without CPU access
 // gives S47SaroClip::Vertices only its box, so in the shipped game every kit rock kept its one coarse box, an invisible wall round
 // it, and the strips of BLOCKERS-20261109 were the editor's alone. Tools/routenature/bake_rock_strips.py reads each rock in the
 // editor and writes Config/Walk/rock_strips.json: in the mesh's own centimetres, for heights over its lowest point in steps, the
 // outline (convex hull) of every vertex at or under that height. The rocks are turned only about the vertical and scaled evenly
 // (Place), so the outline of the foot at walking height is that outline turned and scaled, and SliceFoot cuts it as before.
 TAutoConsoleVariable<int32> CvRockStripsBaked(TEXT("s47.walk.RockStripsBaked"),1,
  TEXT("ROCK-STRIPS-BAKED-20261125: 1 a rock's foot at walking height comes from its own vertices where they can be read (the editor), else from the outlines baked by Tools/routenature/bake_rock_strips.py (Config/Walk/rock_strips.json, the package), and is cut into strips of at most 60 cm (the kit's rocks over 2.5 m, the Fab cluster rock over 1.5 m), each held a little in from the outline; 0 as before: the package keeps one box round each kit rock, and the Fab cluster rock one box a tenth in from its bounds. Read as the roadside nature is built."));
 struct FBakedBand { double Z=0; TArray<FVector2D> Hull; };
 struct FBakedFoot { FBox Bounds=FBox(ForceInit); TArray<FBakedBand> Bands; };
 const FString& BakedFeetPath(){static const FString P=FPaths::ProjectConfigDir()/TEXT("Walk/rock_strips.json");return P;}
 const TMap<FString,FBakedFoot>& BakedFeet()
 {
  static const TMap<FString,FBakedFoot> Data=[]
  {
   TMap<FString,FBakedFoot> Out;FString Text;TSharedPtr<FJsonObject> Root;const TSharedPtr<FJsonObject>* Meshes=nullptr;
   if(!FFileHelper::LoadFileToString(Text,*BakedFeetPath())||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root)||!Root.IsValid()||
      !Root->TryGetObjectField(TEXT("meshes"),Meshes))
   {
    UE_LOG(LogTemp,Display,TEXT("S47: RouteNature: no baked rock feet at %s (Tools/routenature/bake_rock_strips.py); a rock that cannot be read keeps its box"),*BakedFeetPath());
    return Out;
   }
   for(const auto& Pair:(*Meshes)->Values)
   {
    const TSharedPtr<FJsonObject>* M=nullptr;if(!Pair.Value.IsValid()||!Pair.Value->TryGetObject(M))continue;
    const TArray<TSharedPtr<FJsonValue>>* Lo=nullptr,*Hi=nullptr,*Bands=nullptr;
    if(!(*M)->TryGetArrayField(TEXT("bounds_min"),Lo)||!(*M)->TryGetArrayField(TEXT("bounds_max"),Hi)||Lo->Num()!=3||Hi->Num()!=3||
       !(*M)->TryGetArrayField(TEXT("bands"),Bands))continue;
    FBakedFoot F;
    F.Bounds=FBox(FVector((*Lo)[0]->AsNumber(),(*Lo)[1]->AsNumber(),(*Lo)[2]->AsNumber()),FVector((*Hi)[0]->AsNumber(),(*Hi)[1]->AsNumber(),(*Hi)[2]->AsNumber()));
    for(const TSharedPtr<FJsonValue>& V:*Bands)
    {
     const TSharedPtr<FJsonObject>* B=nullptr;const TArray<TSharedPtr<FJsonValue>>* H=nullptr;double Z=0;
     if(!V.IsValid()||!V->TryGetObject(B)||!(*B)->TryGetNumberField(TEXT("z"),Z)||!(*B)->TryGetArrayField(TEXT("hull"),H)||H->Num()<6||H->Num()%2)continue;
     FBakedBand Band;Band.Z=Z;
     for(int32 I=0;I+1<H->Num();I+=2)Band.Hull.Add(FVector2D((*H)[I]->AsNumber(),(*H)[I+1]->AsNumber()));
     F.Bands.Add(MoveTemp(Band));
    }
    F.Bands.Sort([](const FBakedBand& A,const FBakedBand& B){return A.Z<B.Z;});
    if(!F.Bands.IsEmpty())Out.Add(FString(Pair.Key.ToView()),MoveTemp(F));
   }
   UE_LOG(LogTemp,Display,TEXT("S47: RouteNature: baked rock feet for %d meshes from %s"),Out.Num(),*BakedFeetPath());
   return Out;
  }();
  return Data;
 }
 enum class EFoot:uint8{Box,Baked,Exact};
 // A rock's walk block at walking height (Unreal centimetres, world): B its box (the foot's box, a little in, when the foot is known),
 // Parts the strips (none: B alone); Big: the least foot that is cut into strips; bBaked: the baked outlines may stand in for vertices.
 // Box: neither could be had, and B is the rock's whole box.
 EFoot RockFoot(UStaticMesh* Mesh,const FTransform& T,double Big,bool bBaked,FBox& B,TArray<FBox>& Parts)
 {
  B=Mesh->GetBoundingBox().TransformBy(T);
  FBox Foot(ForceInit);const double Low=B.Min.Z+150;TArray<FVector2D> Ground;EFoot Source=EFoot::Box;
  bool bExact=false;const TArray<FVector3f>& V=S47SaroClip::Vertices(Mesh,bExact);
  if(bExact)
  {
   for(const FVector3f& Corner:V){const FVector At=T.TransformPosition(FVector(Corner));if(At.Z<=Low){Foot+=At;Ground.Add(FVector2D(At.X,At.Y));}}
   Source=EFoot::Exact;
  }
  else if(bBaked)if(const FBakedFoot* Baked=BakedFeet().Find(Mesh->GetName()))
  {
   // (a mesh imported again since the bake has other bounds: its outlines are not this mesh's; it keeps its box and says so)
   const FBox Local=Mesh->GetBoundingBox();
   if(Local.Min.Equals(Baked->Bounds.Min,2.)&&Local.Max.Equals(Baked->Bounds.Max,2.))
   {
    // The lowest metre and a half of the turned rock is, in its own frame, every vertex under Local.Min.Z + 150 / scale: the
    // outline baked at the step at or just under that (one step low: a little less foot, never more).
    const double Scale=FMath::Max(T.GetMaximumAxisScale(),1e-3),Under=Local.Min.Z+150./Scale;
    const FBakedBand* Band=&Baked->Bands[0];
    for(const FBakedBand& Each:Baked->Bands)if(Each.Z<=Under+.01)Band=&Each;
    for(const FVector2D& P:Band->Hull){const FVector At=T.TransformPosition(FVector(P.X,P.Y,Band->Z));Foot+=At;Ground.Add(FVector2D(At.X,At.Y));}
    Source=EFoot::Baked;
   }
   else
   {
    static TSet<FString> Told;
    if(!Told.Contains(Mesh->GetName())){Told.Add(Mesh->GetName());UE_LOG(LogTemp,Warning,TEXT("S47: RouteNature: %s bounds %s are not the baked %s: run Tools/routenature/bake_rock_strips.py again; it keeps its box"),*Mesh->GetName(),*Local.ToString(),*Baked->Bounds.ToString());}
   }
  }
  if(!Foot.IsValid)return EFoot::Box;
  // (critic round 4: a tenth of a cliff's width is half a metre and more, past the walker's 0.27 m radius: one walked into its corners;
  // at most 15 cm in, which the radius covers)
  const FVector In(FMath::Min((Foot.Max.X-Foot.Min.X)*.1,15.),FMath::Min((Foot.Max.Y-Foot.Min.Y)*.1,15.),0.);
  // BLOCKERS-20261109: even so the one square box round a turned cliff stood out past its foot at the corners (F10 "Looks (M6)":
  // routeNature:Cliff_A:0 and :1, 28 % of the edge bare). A big rock's foot is cut across its long side into strips of at most
  // 60 cm, each as deep as the outline of the foot (its convex hull) at the strip's middle, the same distance in from that outline.
  SliceFoot(Ground,Foot,In,B.Min.Z,B.Max.Z,Parts,Big);
  Foot.Min+=FVector(In.X,In.Y,0);Foot.Max-=FVector(In.X,In.Y,0);
  B=FBox(FVector(Foot.Min.X,Foot.Min.Y,B.Min.Z),FVector(Foot.Max.X,Foot.Max.Y,B.Max.Z));
  return Source;
 }

 bool LegacyNature(const FString& Name)
 {
  for(const TCHAR* Prefix:{TEXT("props:rocksWest"),TEXT("props:rocksEast"),TEXT("props:rocksSaro"),TEXT("props:sage"),TEXT("props:yucca"),TEXT("props:tumbleweed")})
   if(Name.StartsWith(Prefix))return true;
  return false;
 }

 int32 BuildSeam(AS47Web* W,int32 Parent)
 {
  // The original g4 ring was sunk below the corridor's rectangular front by
  // ~0.7m. These measured endpoints bridge only the existing non-walkable
  // front band; neither original ground mesh nor any height query is replaced.
  UMaterialInterface* Material=W->SharedMid(416);
  if(!Material)return 0;
  TArray<FVector3f> Positions,Normals;TArray<FVector2f> UVs;TArray<uint32> Indices;
  auto Strip=[&](const FSeamSample* Samples,int32 Num)
  {
   const uint32 Base=Positions.Num();
   for(int32 I=0;I<Num;++I)
   {
    const auto& S=Samples[I];const double J=FMath::Sin(S.X*.73)*FMath::Sin(S.X*.19);
    const double Z[]={S.Toe,98.65+.10*J,99.28+.09*J,99.98,100.48};
    const double Y[]={S.Low-.012,FMath::Lerp(S.Low,S.High,.24)+.035*J,FMath::Lerp(S.Low,S.High,.61)+.026*J,S.High+.012,S.High-.012};
    for(int32 K=0;K<5;++K)
    {
     Positions.Add(FVector3f(S47Three::ToUE(S.X,Y[K],Z[K]-100)));
     UVs.Add(FVector2f(S.X/5,(Z[K]-300)/5));
    }
   }
   for(int32 I=0;I+1<Num;++I)for(int32 K=0;K<4;++K)
   {
    const uint32 A=Base+I*5+K,B=A+5,C=A+1,D=B+1;
    Indices.Append({A,B,C,B,D,C});
   }
  };
  Strip(Seam0,UE_ARRAY_COUNT(Seam0));Strip(Seam1,UE_ARRAY_COUNT(Seam1));
  Normals.SetNumZeroed(Positions.Num());
  for(int32 I=0;I<Indices.Num();I+=3)
  {
   const uint32 A=Indices[I],B=Indices[I+1],C=Indices[I+2];
   const FVector3f N=FVector3f::CrossProduct(Positions[B]-Positions[A],Positions[C]-Positions[A]);
   Normals[A]+=N;Normals[B]+=N;Normals[C]+=N;
  }
  FBox Bounds(ForceInit);for(const auto& P:Positions)Bounds+=FVector(P);
  auto* Mesh=NewObject<UStaticMesh>(W,NAME_None,RF_Transient);
  Mesh->bAllowCPUAccess=true;Mesh->NeverStream=true;Mesh->bSupportRayTracing=false;
  FStaticMaterial StaticMaterial(Material);
  StaticMaterial.UVChannelData=FMeshUVChannelInfo(500.f); // UV0 repeats every 5m (500 Unreal units).
  Mesh->GetStaticMaterials().Add(StaticMaterial);
  auto Data=MakeUnique<FStaticMeshRenderData>();Data->AllocateLODResources(1);
  Data->Bounds=FBoxSphereBounds(Bounds);Data->ScreenSize[0].Default=1;Data->NumInlinedLODs=1;
  Data->CurrentFirstLODIdx=0;Data->bReadyForStreaming=false;
  auto& L=Data->LODResources[0];FStaticMeshSection Section;Section.MaterialIndex=0;Section.FirstIndex=0;
  Section.NumTriangles=Indices.Num()/3;Section.MinVertexIndex=0;Section.MaxVertexIndex=Positions.Num()-1;
  Section.bEnableCollision=false;Section.bCastShadow=false;L.Sections.Add(Section);
  L.VertexBuffers.PositionVertexBuffer.Init(Positions,true);
  auto& Tangents=L.VertexBuffers.StaticMeshVertexBuffer;Tangents.SetUseFullPrecisionUVs(true);Tangents.Init(Positions.Num(),1,true);
  L.VertexBuffers.ColorVertexBuffer.Init(Positions.Num(),true);
  for(int32 I=0;I<Positions.Num();++I)
  {
   const FVector3f N=Normals[I].GetSafeNormal();
   const FVector3f T=(FVector3f(1,0,0)-N*N.X).GetSafeNormal();
   Tangents.SetVertexTangents(I,T,FVector3f::CrossProduct(N,T),N);Tangents.SetVertexUV(I,0,UVs[I]);
   L.VertexBuffers.ColorVertexBuffer.VertexColor(I)=FColor(222,222,222,255);
  }
  L.bHasColorVertexData=true;L.bBuffersInlined=true;L.bIsOptionalLOD=false;L.SourceMeshBounds=Data->Bounds;
  L.MaxDeviation=0;L.IndexBuffer.SetIndices(Indices,EIndexBufferStride::Force32Bit);
  Mesh->SetRenderData(MoveTemp(Data));Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds));Mesh->InitResources();
  auto* C=NewObject<UStaticMeshComponent>(W,TEXT("RouteNature_SaroSeam"));C->SetMobility(EComponentMobility::Movable);
  C->SetupAttachment(W->GetRootComponent());C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetCastShadow(false);C->SetVisibleInRayTracing(false);C->bAffectDistanceFieldLighting=false;
  C->RegisterComponent();C->SetWorldLocation(S47Three::ToUE(8000,0,-200));
  W->AdoptNode(C,Parent,TEXT("highway:routeNature:seam"));
  return Indices.Num()/3;
 }
}

namespace { TWeakPtr<FS47RouteNature>& LiveRouteNature() { static TWeakPtr<FS47RouteNature> P; return P; } }

FS47RouteNature* FS47RouteNature::Live() { return LiveRouteNature().Pin().Get(); }

TArray<FS47RouteNature::FRock> FS47RouteNature::Rocks() const
{
 TArray<FRock> Out;
 for(const FRockSet& S:RockSets)
 {
  const UInstancedStaticMeshComponent* C=S.C.Get();if(!C)continue;
  for(int32 I=0;I<C->GetInstanceCount();++I)
  {
   FTransform T;if(!C->GetInstanceTransform(I,T,true))continue;
   FRock R;R.Family=S.Family;R.UE=C->Bounds.Origin;
   if(const UStaticMesh* Mesh=C->GetStaticMesh())R.UE=Mesh->GetBoundingBox().TransformBy(T).GetCenter();
   // road-local metres from the component's own frame (it stood at road x 8000 when built; the shared root moves it between areas)
   FTransform L;C->GetInstanceTransform(I,L,false);
   const FVector Road=S47Three::ToThree(L.GetLocation());
   R.Road=Road;R.Side=Road.X<0?-1:1;
   double Best=1e18;
   for(int32 K=0;K<UE_ARRAY_COUNT(Clusters);++K){const double D=FMath::Square(Road.X-Clusters[K].X)+FMath::Square(Road.Z-Clusters[K].Z);if(D<Best){Best=D;R.Cluster=K;}}
   Out.Add(R);
  }
 }
 return Out;
}

void FS47RouteNature::DevBefore(bool bBefore)
{
 if(bDevBefore==bBefore)return;
 bDevBefore=bBefore;
 for(FRockSet& S:RockSets)if(UInstancedStaticMeshComponent* C=S.C.Get())
 {
  const TArray<FTransform>& Want=bBefore?S.Before:S.Now;
  if(Want.Num()!=C->GetInstanceCount())continue;
  C->BatchUpdateInstancesTransforms(0,Want,false,true,true); // (local: Build keeps them in the component's frame)
  if(auto* H=Cast<UHierarchicalInstancedStaticMeshComponent>(C))H->BuildTreeIfOutdated(false,true);
 }
}

void FS47RouteNature::DevRayTracing(bool bOn)
{
 for(FRockSet& S:RockSets)if(UInstancedStaticMeshComponent* C=S.C.Get())C->SetVisibleInRayTracing(bOn);
}

FString FS47RouteNature::CutNote() const
{
 FString Out;
 for(const FRockSet& S:RockSets)
 {
  const FCut* C=CutOf(*S.Family);
  Out+=FString::Printf(TEXT("%s%s %s"),Out.IsEmpty()?TEXT(""):TEXT(", "),*S.Family,!C?TEXT("as authored"):C->Nz<-.95?TEXT("sunk"):TEXT("turned away"));
 }
 return Out;
}

TSharedPtr<FS47RouteNature> FS47RouteNature::Build(AS47Web* W)
{
 if(!W||FParse::Param(FCommandLine::Get(),TEXT("S47RouteNatureOff"))||FParse::Param(FCommandLine::Get(),TEXT("S47LegacyHighway"))||
  FParse::Param(FCommandLine::Get(),TEXT("S47PropsOff"))||FParse::Param(FCommandLine::Get(),TEXT("S47LegacyCalicheStreet")))return {};
 const int32 Parent=W->Handle(TEXT("world.legs.road.area.group"));
 const auto* P=W->Node(Parent);if(!P||!P->Comp.IsValid())return {};
 USceneComponent* ParentComponent=P->Comp.Get();
 bool Backdrop=false;
 for(int32 I=0;I<W->PartCount();++I)if(const auto* N=W->Node(I);N&&N->Name==TEXT("prop:streetGroundMesas")&&N->bVis)
  if(const auto* C=Cast<UStaticMeshComponent>(N->Comp.Get());C&&C->GetStaticMesh())Backdrop=true;
 if(!Backdrop)return {}; // shared highway will be unavailable; preserve the original scene
 const auto& Drive=W->DriveData();const TSharedPtr<FJsonObject>* Legs=nullptr,*Leg=nullptr;
 const TArray<TSharedPtr<FJsonValue>>* Obstacles=nullptr;
 for(const TCHAR* Area:{TEXT("saro"),TEXT("road")})
  if(!Drive.IsValid()||!Drive->TryGetObjectField(TEXT("legs"),Legs)||!(*Legs)->TryGetObjectField(Area,Leg)||!(*Leg)->TryGetArrayField(TEXT("obstacles"),Obstacles))return {};

 FFamily Families[]={{TEXT("Cliff_A"),55000,true},{TEXT("Boulder_A"),30000,true},{TEXT("Boulder_B"),40000,true},{TEXT("Outcrop_A"),30000,true},
  {TEXT("Pebble_A"),11000,false},{TEXT("Pebble_B"),11000,false},{TEXT("DryGrass_A"),8000,false},{TEXT("DryScrub_A"),10000,false}};
 for(FFamily& F:Families)
 {
  const FString Name=FString(TEXT("SM_RN_"))+F.Name;
  F.Mesh=LoadObject<UStaticMesh>(nullptr,*(TEXT("/Game/Licensed/RouteNature/Meshes/")+Name+TEXT(".")+Name));
  bool Valid=F.Mesh&&F.Mesh->GetRenderData()&&F.Mesh->GetNumLODs()>0&&!F.Mesh->GetStaticMaterials().IsEmpty();
  if(Valid)for(const auto& Slot:F.Mesh->GetStaticMaterials())
   Valid&=Slot.MaterialInterface&&Slot.MaterialInterface->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes)&&Slot.MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes);
  if(!Valid){UE_LOG(LogTemp,Warning,TEXT("S47: RouteNature optional kit unavailable (%s); legacy nature retained"),*Name);return {};}
 }
 // Authored silhouettes: rear cliff, asymmetric lower boulders, smaller outcrop
 // and mineral fragments. Yaw/scale deliberately vary by group rather than mirror.
 for(int32 I=0;I<UE_ARRAY_COUNT(Clusters);++I)
 {
  const auto& C=Clusters[I];const double Side=C.X<0?-1:1;FRandomStream R(C.Seed);
  if(Place(Families[0],C.X+Side*5.2,C.Z+2.2,C.Scale,18+I*47,nullptr,Side))
  {
   const FBox Cliff=Families[0].Mesh->GetBoundingBox().TransformBy(Families[0].Instances.Last());
   // Nest the descending rocks into the actual road-facing foot, accounting for
   // native pivots, scale and yaw. A small overlap joins their irregular surfaces.
   auto AtFoot=[&](FFamily& F,const FBox& Support,double Scale,double Yaw,double Along,double Overlap)
   {
    // (PT-ROCKS: the nest is worked out for the turn Place will give it from the same authored turn)
    const FBox Local=F.Mesh->GetBoundingBox().TransformBy(FTransform(FRotator(0,FaceAway(F,Yaw,Side),0),FVector::ZeroVector,FVector(Scale)));
    const double Edge=Side<0?Support.Max.X:Support.Min.X;
    const double Back=Side<0?Local.Min.X:Local.Max.X;
    const double X=(Edge+Side*Overlap*100-Back)/100.-8000;
    const double Z=(Support.GetCenter().Y-Local.GetCenter().Y)/100.+Along;
    return Place(F,X,Z,Scale,Yaw,nullptr,Side);
   };
   const bool Boulder=AtFoot(Families[2],Cliff,C.Scale*.95,133+I*31,-1.4*C.Scale,.65*C.Scale);
   const FBox Foot=Boulder?Families[2].Mesh->GetBoundingBox().TransformBy(Families[2].Instances.Last()):Cliff;
   AtFoot(Families[3],Foot,C.Scale*1.25,59-I*28,1.0*C.Scale,.35*C.Scale);
  }
  else
  {
   Place(Families[2],C.X-Side*1.7,C.Z-4.1,C.Scale*.95,133+I*31,nullptr,Side);
   Place(Families[3],C.X-Side*5.2,C.Z+2.7,C.Scale*1.25,59-I*28,nullptr,Side);
  }
  for(int32 K=0;K<9;++K)
  {
   const double A=R.FRandRange(0.f,2*PI),D=R.FRandRange(2.f,10.f);
   const double Sx=C.X+FMath::Cos(A)*D,Sz=C.Z+FMath::Sin(A)*D,Ss=C.Scale*R.FRandRange(.65f,1.5f),Sy=R.FRandRange(0.f,360.f);
   Place(Families[1],Sx,Sz,Ss,Sy,nullptr,Sx<0?-1.:1.);
  }
  for(int32 K=0;K<150;++K)
  {
   const int32 Kind=K%5<3?4+K%2:K%5==3?6:7;
   const double A=R.FRandRange(0.f,2*PI),D=FMath::Sqrt(R.FRand())*(Kind>=6?5.5:13);
   // Small plants form two sheltered pockets along the lower outcrop's feet;
   // mineral debris spreads farther down the toe. Avoid the actual rock bodies.
   const double X=C.X+(Kind>=6?-Side*3.5:0)+FMath::Cos(A)*D;
   const double Z=C.Z+(Kind>=6?(K%2?7.5:-8):0)+FMath::Sin(A)*D;
   Place(Families[Kind],X,Z,R.FRandRange(.7f,1.4f),R.FRandRange(0.f,360.f),Families);
  }
 }
 // Contact gravel and low drifts connect the four main compositions. Staggered
 // curved bands and patch gaps break the straight verge without moving its floor.
 FRandomStream R(47261037),GravelR(47261091);
 for(double Z=-260;Z<=76;Z+=1.6)for(double Side:{-1.,1.})
 {
  const double Drift=.5+.5*FMath::Sin(Z*.053+Side*1.7+FMath::Sin(Z*.017));
  // Preserve the existing plant stream exactly: the old gravel row consumed
  // one centre draw and three draws for each of its three stones.
  for(int32 K=0;K<10;++K)R.FRand();
  // Short asymmetric pockets, with broad bare gaps between the strongest drifts.
  // A separate stream keeps this gravel edit independent of all vegetation.
  if(Drift>.66&&GravelR.FRand()<.45f)
  {
   const double X=Side*(7.1+GravelR.FRandRange(0.f,2.2f));
   const double CentreZ=Z+GravelR.FRandRange(-1.4f,1.4f);
   const int32 Count=GravelR.RandRange(2,4);
   for(int32 K=0;K<Count;++K)
   {
    const double A=GravelR.FRandRange(0.f,2*PI),D=FMath::Sqrt(GravelR.FRand())*.95;
    Place(Families[4+GravelR.RandRange(0,1)],X+FMath::Cos(A)*D,CentreZ+FMath::Sin(A)*D,
     GravelR.FRandRange(.7f,1.3f),GravelR.FRandRange(0.f,360.f),Families);
   }
  }
  if(Drift>.34)
  {
   const double Px=Side*(11.2+2.4*FMath::Sin(Z*.039)+R.FRandRange(0.f,2.5f));
   Place(Families[6],Px,Z+R.FRandRange(-1.f,1.f),R.FRandRange(.65f,1.2f),R.FRandRange(0.f,360.f),Families);
   if(Drift>.8)Place(Families[7],Side*(24+3*FMath::Sin(Z*.031)),Z,R.FRandRange(.65f,1.f),R.FRandRange(0.f,360.f),Families);
  }
 }
 for(const auto& F:Families)if(F.Instances.IsEmpty())return {};
 // FAB-1116 (Tom, 16 November: «spesielt asfalt og natur bør brukes»): his Megascans cluster rock, rock pile, mud mound and low
 // cactus round the same seven outcrops, from their own streams, so nothing above moves. Each goes through the same Clear and the
 // same rule against standing in a rock; a family that is not imported places nothing. The cluster rock (0.7 m) holds the walker as
 // the kit's rocks do; the rest are low enough to walk over. The 68 m formation is imported but not placed (a backdrop job).
 FFamily Fab[]={{TEXT("Fab1116_ClusterRock"),30000,true},{TEXT("Fab1116_PileRock"),20000,false},{TEXT("Fab1116_Mound"),25000,false},{TEXT("Fab1116_Cactus"),9000,false}};
 {
  const S47Fab1116::EMesh Kinds[]={S47Fab1116::EMesh::ClusterRock,S47Fab1116::EMesh::PileRock,S47Fab1116::EMesh::Mound,S47Fab1116::EMesh::Cactus};
  for(int32 K=0;K<UE_ARRAY_COUNT(Fab);++K)Fab[K].Mesh=S47Fab1116::Mesh(Kinds[K]);
  // (family, how many round each outcrop, from and to how far from its middle in metres)
  const struct { int32 Family,Count; float From,To; } Plan[]={{0,2,7.f,15.f},{1,3,4.f,12.f},{2,1,9.f,17.f},{3,4,5.f,15.f}};
  for(int32 I=0;I<UE_ARRAY_COUNT(Clusters);++I)
  {
   const auto& C=Clusters[I];FRandomStream FabR(47261116+I*977);
   for(const auto& Step:Plan)for(int32 N=0;N<Step.Count;++N)
   {
    const double A=FabR.FRandRange(0.f,2*PI),D=FabR.FRandRange(Step.From,Step.To),S=FabR.FRandRange(.85f,1.15f),Yaw=FabR.FRandRange(0.f,360.f);
    const double X=C.X+FMath::Cos(A)*D,Z=C.Z+FMath::Sin(A)*D;
    Place(Fab[Step.Family],X,Z,S,Yaw,Families,X<0?-1.:1.);
   }
  }
 }
 // FAB-1123 (Tom, 23 November: «bruk dem»): cactus medium 11 again, as the 16 Nov plan had it, while the 16 Nov mesh is missing (Megascans
 // give a plant's depth as its "height", and that import threw the mesh out), and his large branch cactus, from a stream of their own and
 // after everything above, so nothing above moves. No collision (sight goes through a plant, so no hiding place comes of them, and no way
 // is shut); drawn only with s47.look.Fab1123 1 (S47Fab1123::Hold). None without the pack.
 // F10 of d188 (Tom's «teatralsk»): at their scanned size (1 m and 1.2 m) anywhere round the outcrop, 40 to 60 m off the road, they were
 // ten pixels in a picture from the road. Now on the outcrop's side toward the road (within 75 degrees of it), cactus 11 at 1.1 to 1.5
 // times its size (1.1 to 1.5 m), the branch cactus at 1.4 to 1.9 (1.6 to 2.2 m), five and three round each, 4 to 12 m out.
 // F10 of d190 (Tom's pictures): the branch cactus is a saguaro, which grows only in the Sonoran desert (Arizona), not in New Mexico, as
 // no Joshua tree (MODELLER.md). It is not loaded or stood unless s47.look.Fab1123Saguaro is 1 as the world begins; its three spots round
 // each outcrop go to cactus 11 at cactus 11's size (S47Fab1123::OutcropCactus), from the same draws, so nothing else moves.
 FFamily Fab23[]={{TEXT("Fab1123_Cactus11"),9000,false},{TEXT("Fab1123_BranchCactus"),9000,false}};
 {
  const bool bSaguaro=S47Fab1123::Saguaro();
  Fab23[0].Mesh=S47Fab1116::Mesh(S47Fab1116::EMesh::Cactus)?nullptr:S47Fab1123::Mesh(S47Fab1123::EMesh::Cactus11);
  Fab23[1].Mesh=bSaguaro?S47Fab1123::Mesh(S47Fab1123::EMesh::BranchCactus):nullptr;
  const struct { S47Fab1123::EMesh Plant; int32 Count; float From,To,Small,Large; } Plan23[]={
   {S47Fab1123::EMesh::Cactus11,5,4.f,11.f,1.1f,1.5f},{S47Fab1123::EMesh::BranchCactus,3,5.f,12.f,1.4f,1.9f}};
  for(int32 I=0;I<UE_ARRAY_COUNT(Clusters);++I)
  {
   const auto& C=Clusters[I];FRandomStream FabR(47261123+I*977);
   const double Toward=C.X<0?0.:PI; // the road (x 0) as seen from the outcrop
   for(const auto& Step:Plan23)
   {
    // (the plant that stands in this row's spots, at the size of its own row)
    const int32 Kind=S47Fab1123::OutcropCactus(Step.Plant,bSaguaro)==S47Fab1123::EMesh::BranchCactus?1:0;
    const auto& Sized=Plan23[Kind];
    for(int32 N=0;N<Step.Count;++N)
    {
     const double A=Toward+FabR.FRandRange(-1.3f,1.3f),D=FabR.FRandRange(Step.From,Step.To),S=FabR.FRandRange(Sized.Small,Sized.Large),Yaw=FabR.FRandRange(0.f,360.f);
     const double X=C.X+FMath::Cos(A)*D,Z=C.Z+FMath::Sin(A)*D;
     Place(Fab23[Kind],X,Z,S,Yaw,Families,X<0?-1.:1.);
    }
   }
  }
 }
 auto Result=MakeShared<FS47RouteNature>();Result->W=W;
 const bool bBaked=CvRockStripsBaked.GetValueOnAnyThread()!=0;Result->bFeetBaked=bBaked;Result->bFeetFile=!BakedFeet().IsEmpty();
 auto Block=[&](const FBox& B,const TCHAR* Area,const FString& Id)
 {
  AddBlock(W,B,Area,Id);Result->Blocks.Add({Area,Id,FVector4(B.Min.X/100.,B.Max.X/100.,B.Min.Y/100.,B.Max.Y/100.)});
 };
 for(FFamily& F:Families)
 {
  auto* C=NewObject<UHierarchicalInstancedStaticMeshComponent>(W,*FString::Printf(TEXT("RouteNature_%s"),F.Name));
  C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(F.Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  // The dry grass's own texture is a strong yellow: in the sun at 11:01 (relief-11-road) its lit blades read 232,211,141 and the Flora's grass beside it
  // 185,159,115, and it takes no colour from Flora's palette. This is that ratio through the picture's tone curve, in scene light (film_tone.hlsl).
  const bool bPebble=FString(F.Name).StartsWith(TEXT("Pebble")),bDryGrass=FString(F.Name).StartsWith(TEXT("DryGrass"));
  if(bPebble||bDryGrass)for(int32 Slot=0;Slot<F.Mesh->GetStaticMaterials().Num();++Slot)
   if(auto* Tint=UMaterialInstanceDynamic::Create(F.Mesh->GetStaticMaterials()[Slot].MaterialInterface,C))
   {
    Tint->SetVectorParameterValue(TEXT("TextureTint"),bPebble?FLinearColor(.50f,.43f,.33f,1.f):FLinearColor(.38f,.42f,.90f,1.f));
    C->SetMaterial(Slot,Tint);
   }
  C->SetCastShadow(F.Rock);C->SetVisibleInRayTracing(F.Rock);C->bAffectDistanceFieldLighting=F.Rock;
  C->SetCullDistances(FMath::RoundToInt(F.Cull*.82),F.Cull);C->bAutoRebuildTreeOnInstanceChanges=false;
  C->SetupAttachment(ParentComponent);C->RegisterComponent();C->SetWorldTransform(FTransform(S47Three::ToUE(8000,0,0)));
  for(int32 I=0;I<F.Instances.Num();++I)
  {
   const FTransform& T=F.Instances[I];C->AddInstance(T,true);
   if(F.Rock)
   {
    // FENCES-INVISIBLE-20261108: the turned rock's whole box held one off half a metre and more of bare ground at its corners.
    // The block is what the rock stands on at walking height: its vertices in the lowest metre and a half, a tenth in from them
    // (RockFoot: read, or baked for the package, ROCK-STRIPS-BAKED-20261125).
    FBox B;TArray<FBox> Parts;
    ++Result->Feet[int32(RockFoot(F.Mesh,T,250,bBaked,B,Parts))];
    if(Parts.IsEmpty())Parts.Add(B);
    const FString Id=FString::Printf(TEXT("routeNature:%s:%d"),F.Name,I);
    const FVector Pos=S47Three::ToThree(T.GetLocation());
    for(const FBox& Part:Parts)
    {
     Block(Part,TEXT("road"),Id);
     if(Pos.Z<600)
     {
      const FVector Delta=S47Three::ToUE(SiteToCanonical);Block(FBox(Part.Min-Delta,Part.Max-Delta),TEXT("saro"),Id);
     }
    }
    ++Result->RockColliders;
   }
  }
  C->BuildTreeIfOutdated(false,true);
  // Kept in the component's own frame (critic round 7): the shared root moves it between areas, so F10's before/now must not put
  // back where the instances stood in the world when they were built.
  if(F.Rock)
  {
   const FTransform CT=C->GetComponentTransform();
   const auto Local=[&CT](const TArray<FTransform>& In){TArray<FTransform> Out;Out.Reserve(In.Num());for(const FTransform& T:In)Out.Add(T.GetRelativeTransform(CT));return Out;};
   Result->RockSets.Add({F.Name,C,Local(F.Instances),Local(F.Before)});
  }
  Result->Nodes.Add(W->AdoptNode(C,Parent,FString(TEXT("highway:routeNature:"))+F.Name));Result->Counts.Add(F.Instances.Num());
  UE_LOG(LogTemp,Display,TEXT("S47: RouteNature %s instances=%d nativeBounds_cm=%s LODs=%d cull=%dm shadowRT=%d"),
   F.Name,F.Instances.Num(),*F.Mesh->GetBoundingBox().ToString(),F.Mesh->GetNumLODs(),F.Cull/100,F.Rock);
 }
 // FAB-1116: the Megascans additions, outside the eight families the audit counts (Nodes, Counts, RockSets stay the kit's).
 for(FFamily& F:Fab)
 {
  if(!F.Mesh||F.Instances.IsEmpty())continue;
  auto* C=NewObject<UHierarchicalInstancedStaticMeshComponent>(W,*FString::Printf(TEXT("RouteNature_%s"),F.Name));
  C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(F.Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetCastShadow(true);C->SetVisibleInRayTracing(F.Rock);C->bAffectDistanceFieldLighting=F.Rock;
  C->SetCullDistances(FMath::RoundToInt(F.Cull*.82),F.Cull);C->bAutoRebuildTreeOnInstanceChanges=false;
  C->SetupAttachment(ParentComponent);C->RegisterComponent();C->SetWorldTransform(FTransform(S47Three::ToUE(8000,0,0)));
  for(int32 I=0;I<F.Instances.Num();++I)
  {
   const FTransform& T=F.Instances[I];C->AddInstance(T,true);
   if(!F.Rock)continue;
   // One box at walking height, a tenth in from its corners (as the kit's small rocks before BLOCKERS-20261109).
   // ROCK-STRIPS-BAKED-20261125 (Looks M6: SARO's routeNature:Fab1116_ClusterRock:1, 3.3 x 3.3 m, 50 % of its edge bare): with the
   // cvar its foot as the kit's rocks', cut into strips from 1.5 m (it is low and wide: 3 x 2.4 m at scale 1, 0.7 m high).
   FBox B;TArray<FBox> Parts;const EFoot Source=bBaked?RockFoot(F.Mesh,T,150,true,B,Parts):EFoot::Box;
   if(bBaked)++Result->Feet[int32(Source)];
   if(Source==EFoot::Box){B=F.Mesh->GetBoundingBox().TransformBy(T);const FVector In=B.GetSize()*.1;B.Min+=FVector(In.X,In.Y,0);B.Max-=FVector(In.X,In.Y,0);}
   if(Parts.IsEmpty())Parts.Add(B);
   const FString Id=FString::Printf(TEXT("routeNature:%s:%d"),F.Name,I);
   for(const FBox& Part:Parts)
   {
    Block(Part,TEXT("road"),Id);
    if(S47Three::ToThree(T.GetLocation()).Z<600){const FVector Delta=S47Three::ToUE(SiteToCanonical);Block(FBox(Part.Min-Delta,Part.Max-Delta),TEXT("saro"),Id);}
   }
  }
  C->BuildTreeIfOutdated(false,true);
  W->AdoptNode(C,Parent,FString(TEXT("highway:routeNature:"))+F.Name);
  UE_LOG(LogTemp,Display,TEXT("S47: RouteNature %s instances=%d (Fab 16 Nov) nativeBounds_cm=%s LODs=%d"),F.Name,F.Instances.Num(),*F.Mesh->GetBoundingBox().ToString(),F.Mesh->GetNumLODs());
 }
 // FAB-1123: the two cacti, as the 16 Nov plants are drawn (no collision, no block), shown with the look.
 for(FFamily& F:Fab23)
 {
  if(!F.Mesh||F.Instances.IsEmpty())continue;
  auto* C=NewObject<UHierarchicalInstancedStaticMeshComponent>(W,*FString::Printf(TEXT("RouteNature_%s"),F.Name));
  C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(F.Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetCastShadow(true);C->SetVisibleInRayTracing(false);C->bAffectDistanceFieldLighting=false;
  C->SetCullDistances(FMath::RoundToInt(F.Cull*.82),F.Cull);C->bAutoRebuildTreeOnInstanceChanges=false;
  C->SetupAttachment(ParentComponent);C->RegisterComponent();C->SetWorldTransform(FTransform(S47Three::ToUE(8000,0,0)));
  for(const FTransform& T:F.Instances)C->AddInstance(T,true);
  C->BuildTreeIfOutdated(false,true);
  W->AdoptNode(C,Parent,FString(TEXT("highway:routeNature:"))+F.Name);
  S47Fab1123::Hold(C);
  UE_LOG(LogTemp,Display,TEXT("S47: RouteNature %s instances=%d (Fab 23 Nov) nativeBounds_cm=%s LODs=%d"),F.Name,F.Instances.Num(),*F.Mesh->GetBoundingBox().ToString(),F.Mesh->GetNumLODs());
 }
 UE_LOG(LogTemp,Display,TEXT("S47: RouteNature rock feet: %d from their vertices, %d baked, %d their box alone (s47.walk.RockStripsBaked %d, %s)"),
  Result->Feet[int32(EFoot::Exact)],Result->Feet[int32(EFoot::Baked)],Result->Feet[int32(EFoot::Box)],bBaked?1:0,Result->bFeetFile?TEXT("baked file read"):TEXT("no baked file"));
 Result->SeamTriangles=BuildSeam(W,Parent);
 // Only superseded old prop instances inside the new composed footprints retire.
 // Never hide entire merged terrain/fence nodes or the existing Caliche HISM kit.
 const int32 Ext=W->Handle(TEXT("ext.group"));
 for(int32 I=0;I<W->PartCount();++I)
 {
  const auto* N=W->Node(I);if(!N||!LegacyNature(N->Name))continue;
  auto* C=Cast<UInstancedStaticMeshComponent>(N->Comp.Get());if(!C)continue;
  bool Site=false;for(int32 J=I;J>=0;){const auto* A=W->Node(J);if(!A)break;if(J==Ext){Site=true;break;}J=A->Parent;}
  for(int32 K=C->GetInstanceCount()-1;K>=0;--K)
  {
   FTransform T;if(!C->GetInstanceTransform(K,T,true))continue;
   FVector At=S47Three::ToThree(T.GetLocation());if(Site)At+=SiteToCanonical;
   bool Replace=false;for(const auto& B:Clusters)if(FMath::Square(At.X-8000-B.X)+FMath::Square(At.Z-B.Z)<13*13){Replace=true;break;}
   // Preserve natural dressing everywhere else, but clear an intersecting
   // original instance's complete visible footprint from actual native slabs.
   if(C->GetStaticMesh())
   {
    const FBox Bounds=C->GetStaticMesh()->GetBoundingBox().TransformBy(T);
    FVector Low=S47Three::ToThree(Bounds.Min),High=S47Three::ToThree(Bounds.Max);
    if(!Site){Low-=SiteToCanonical;High-=SiteToCanonical;}
    for(const FVector4& B:FS47MotelV2::LandscapeFootprints())
     if(High.X>B.X-.12&&Low.X<B.Y+.12&&High.Z>B.Z-.12&&Low.Z<B.W+.12){Replace=true;break;}
   }
   if(Replace&&C->RemoveInstance(K))++Result->RetiredInstances;
  }
 }
 LiveRouteNature()=Result;
 UE_LOG(LogTemp,Display,TEXT("S47: RouteNature ready: 7 composed groups, 8 native families, %d solid rock footprints, %d superseded instances, %d seam triangles; shared highway coordinates, original floors and routes retained"),Result->RockColliders,Result->RetiredInstances,Result->SeamTriangles);
 return Result;
}

bool FS47RouteNature::Audit(TArray<FString>& Lines)const
{
 if(!W.IsValid())return false;
 bool OK=Nodes.Num()==8&&Counts.Num()==8&&RockColliders>0&&SeamTriangles==552;
 for(int32 I=0;I<Nodes.Num();++I)
 {
  const auto* N=W->Node(Nodes[I]);const auto* C=N?Cast<UInstancedStaticMeshComponent>(N->Comp.Get()):nullptr;
  OK&=C&&Counts.IsValidIndex(I)&&C->GetInstanceCount()==Counts[I]&&C->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
 }
 for(const FBlock& B:Blocks)
 {
  OK&=W->CollidersMutable(B.Area).ContainsByPredicate([&](const FS47Rect& R){return R.Id==B.Id&&R.bEnabled&&
   FMath::IsNearlyEqual(R.MinX,B.Limits.X,.001)&&FMath::IsNearlyEqual(R.MaxX,B.Limits.Y,.001)&&
   FMath::IsNearlyEqual(R.MinZ,B.Limits.Z,.001)&&FMath::IsNearlyEqual(R.MaxZ,B.Limits.W,.001);});
  const auto& D=W->DriveData();const TSharedPtr<FJsonObject>* Legs=nullptr,*Leg=nullptr;const TArray<TSharedPtr<FJsonValue>>* Obs=nullptr;
  bool Driving=false;
  if(D.IsValid()&&D->TryGetObjectField(TEXT("legs"),Legs)&&(*Legs)->TryGetObjectField(B.Area,Leg)&&(*Leg)->TryGetArrayField(TEXT("obstacles"),Obs))
   for(const auto& O:*Obs)
   {
    const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if(!O->TryGetArray(A)||A->Num()!=4)continue;
    Driving|=FMath::IsNearlyEqual((*A)[0]->AsNumber(),B.Limits.X,.001)&&FMath::IsNearlyEqual((*A)[1]->AsNumber(),B.Limits.Y,.001)&&
     FMath::IsNearlyEqual((*A)[2]->AsNumber(),B.Limits.Z,.001)&&FMath::IsNearlyEqual((*A)[3]->AsNumber(),B.Limits.W,.001);
   }
  OK&=Driving;
 }
 // ROCK-STRIPS-BAKED-20261125: with the cvar and the baked file, no rock may be left with its box alone (a mesh imported again since
 // the bake: run Tools/routenature/bake_rock_strips.py again). Without the file it is said, not failed.
 const bool bFeetOk=!bFeetBaked||!bFeetFile||Feet[0]==0;OK&=bFeetOk;
 Lines.Add(FString::Printf(TEXT("RouteNature families=%d solidRockFootprints=%d retired=%d seamTriangles=%d feet exact=%d baked=%d box=%d%s %s"),Nodes.Num(),RockColliders,RetiredInstances,SeamTriangles,
  Feet[2],Feet[1],Feet[0],bFeetBaked&&!bFeetFile?TEXT(" (INFO no Config/Walk/rock_strips.json)"):TEXT(""),OK?TEXT("PASS"):TEXT("FAIL")));
 return OK;
}
