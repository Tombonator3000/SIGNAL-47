#include "S47Places.h"
#include "S47CountyMap.h"
#include "Engine/Level.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "S47UfoTropes.h" // STUDY-20261205 (N-74a)
#include "S47ReadableFar.h"
#include "S47FieldRadio.h"
#include "S47TextCritic.h"
#include "S47Crosstalk.h"
#include "S47Hive.h"
#include "S47Attention.h"
#include "S47SaroDisturbed.h"
#include "S47Thoughts.h"
#include "S47UfoTropes.h"
#include "S47SaroSurfaces.h"
#include "S47SaroNight.h"
#include "S47DishArray.h"
#include "S47DishesFollow.h"
#include "S47Truck.h"
#include "S47PlasterCast.h"
#include "S47Rumble.h"
#include "S47EventPlaces.h"
#include "S47GearEdge.h"
#include "S47FieldQuestions.h"
#include "S47Openings.h"
#include "S47AlienAgenda.h"
#include "S47PhotoLoop.h"
#include "S47Album.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47Seen.h"
#include "S47LoopLedger.h"
#include "S47ArrayWork.h"
#include "S47FreeformWorld.h"
#include "S47LandWindmill.h"
#include "S47LandLineShack.h"
#include "S47LandMine.h"
#include "S47LandCairn.h"
#include "S47Audio.h"
#include "S47Calm.h"
#include "S47Balloon.h"
#include "S47FarmHouse.h"
#include "S47FarmHouseV2.h"
#include "S47FarmSite.h"
#include "S47FarmWorld.h"
#include "S47Freeform.h"
#include "S47FreeformCases.h"
#include "S47FreeformDirector.h"
#include "S47FreeformObservation.h"
#include "S47FreeformWorld.h"
#include "S47Happenings.h"
#include "S47Inter.h"
#include "S47Keys.h"
#include "S47Kit.h"
#include "S47LeftGear.h"
#include "S47Geo.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47Predecessor.h"
#include "S47OpenLand.h"
#include "S47Relief.h"
#include "S47Script.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47TownUse.h"
#include "S47MotelNight.h"
#include "S47UI.h"
#include "S47FieldLife.h"
#include "S47TrailCamera.h"
#include "S47Walker.h"
#include "SS47FieldMap.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/GarbageCollection.h"
#include "S47StrikeField.h"
#include "S47Dossier.h"
#include "S47FieldPay.h"
#include "S47RoomDecor.h"

namespace S47CountyPlaces
{
 // Map owner, existing evidence identity, and the actual part reached by the use ray.
 struct FSite { const TCHAR* Site; const TCHAR* Id; const TCHAR* Part; };
 static constexpr FSite Sites[] = {
  {TEXT("mine"), TEXT("mine"), TEXT("Adit.South")},
  {TEXT("loneTrailer"), TEXT("shack"), TEXT("Shed.Cabinet")},
  {TEXT("oldPump"), TEXT("windmill"), TEXT("Windmill.Mast")},
  {TEXT("testSite"), TEXT("testSite"), TEXT("Control.Cabinet")}
 };
 static bool Active(const US47Main* Main)
 {
  return Main && Main->IsFreeform() && IsValid(Main->Web.Get()) && S47CountyMap::IsCountyE(Main->Web->GetWorld());
 }
 static bool Mapped(const FString& Id)
 {
  for(const auto& Site:Sites)if(Id==Site.Id)return true;
  return false;
 }
 static FString Key(const FString& Id)
 {
  for (const auto& Site : Sites) if (Id == Site.Site) return Site.Id;
  return Id;
 }
 static const FS47Places::FDef* Definition(const US47Main* Main, const FString& Id)
 {
  // No entry in the old random draw or legacy coordinates for the test compound.
  static const FS47Places::FDef Test = {TEXT("testSite"), TEXT("the fenced test site"), TEXT("test site"), 0, 0,
   TEXT("A fenced concrete pad with a control hut. Two gates face each other across the slab."),
   TEXT("The needle swings near the fence.")};
  return Id == Test.Id && Active(Main) ? &Test : FS47Places::Def(Id);
 }
}

// CRIT9: the key that opens the notebook at its map, as the player has it (the pad's button with a gamepad, a rebound key), never a
// fixed one; the notebook's own key when the map has none.
static FString FS47PlacesLocalMapKey()
{
 const FString Map=S47Keys::Said(TEXT("map"));
 return Map.IsEmpty()?S47Keys::Said(TEXT("notebook")):Map;
}
// MAP-D62-20261112 (Tom, d62: a slip printed at 11:36 had its circle gone from the map at 12:00, when its line went cold): a slip's circle
// that has not been stood in stays on the sheet a day past the line's noon, so it is there every time the map opens until it is looked
// at. Its line still goes at noon, as the slip says. A slip with no time (an older save's) is never cold anyway.
// R9A-20261117 (review): "looked at" is the slip checked (FS47Places::CheckedBy: a place's slip once the place is found), not the circle
// stood in, so a circle stood in with nothing found stays on the sheet while NOW still has its row open.
// GEAR-EDGE-20261124 (s47.gear.Edge, S47GearEdge's table): with the magnetometer in hand a slip's circle is drawn and walked smaller
// about what it points at (S47GearEdge::ShrinkRing: the target stays inside); the saved circle is as it was. Without it, as before.
static void FS47PlacesLocalEdgeRing(const US47Main* Main,const FS47Places::FBearing& B,double& X,double& Z,double& R)
{
 X=B.RingX;Z=B.RingZ;R=B.RingR;
 const double Cut=B.bTo&&Main?S47GearEdge::Held(Main->Freeform.Get(),TEXT("magnetometer")):0.;
 if(Cut>0)S47GearEdge::ShrinkRing(B.ToX,B.ToZ,X,Z,R,1.-Cut);
 // READABLE-FAR-20261127 (PLAY-1126-05, Tom 26 Nov: the farm's circle r240 covered SARO, «You are inside the circle» at the farm):
 // drawn and walked off SARO, its target inside
 if(S47ReadableFar::On()){double Sx=0,Sz=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,Sx,Sz);S47ReadableFar::CapRing(true,Sx,Sz,B.bTo,B.ToX,B.ToZ,X,Z,R);}
}
// READABLE-FAR-20261127: a circle's name on the sheet by what pencilled it, and when («Day 5 call-in, 23:39»)
static FString S47PlacesLocalCircleName(const FS47Places::FBearing& B)
{
 if(B.Why==FS47Places::NoteXCross)return FS47Places::CrossLabel(B.WedgeDay,B.Day); // FELT-0212 (s47.signal.CrosstalkCross)
 const TCHAR* What=B.Why==FS47Places::NoteCall?TEXT("call-in"):B.Why==FS47Places::NoteCare?TEXT("careful take"):B.Why==FS47Places::NoteFile||B.Why==FS47Places::NoteSide?TEXT("note"):B.Why==FS47Places::NoteLog?TEXT("array log"):TEXT("slip");
 FString Out=FString::Printf(TEXT("Day %d %s"),B.Day,What);
 if(B.Clock>=0)Out+=TEXT(", ")+FS47Places::SlipClock(B.Clock);
 return Out;
}
static bool FS47PlacesLocalCircleOnSheet(const FS47Places::FBearing& B,double Now,bool bChecked)
{
 if(B.bCar||!B.bRing)return false;
 if(FS47Places::Live(B,Now))return true;
 return !bChecked&&B.Until>=0&&Now<B.Until+86400.;
}

namespace
{
 // Offset and size in metres on the place's own ground: x east, y up, z south. A part's centre, as the basic shapes have it.
 struct FPart{const TCHAR* Mesh;FVector At,Size;uint32 Colour;float Yaw,Roll;};
 const TCHAR* const Cube=TEXT("/Engine/BasicShapes/Cube.Cube");
 const TCHAR* const Cyl=TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
 const TCHAR* const Ball=TEXT("/Engine/BasicShapes/Sphere.Sphere");
 const TCHAR* const Cone=TEXT("/Engine/BasicShapes/Cone.Cone");
 const TCHAR* const CowBody=TEXT("/Game/Signal47/Art/Cows/SM_Cow_Alive_Body.SM_Cow_Alive_Body");
 const TCHAR* const CowHead=TEXT("/Game/Signal47/Art/Cows/SM_Cow_Alive_Head.SM_Cow_Alive_Head");
 // PT-SAUCER-ROCK-20261109: Poly Haven's boulders (CC0, Tools/freemodels, cooked with /Game/Free): pivot at the middle of the base,
 // in centimetres, so a scale of 1 is the rock as it was scanned and the part's height is where its base sits.
 const TCHAR* const RockA=TEXT("/Game/Free/Desert/namaqualand_boulder_04/StaticMeshes/namaqualand_boulder_04.namaqualand_boulder_04"); // 2.5 x 2.5 x 1.9 m
 const TCHAR* const RockB=TEXT("/Game/Free/Desert/namaqualand_boulder_02/StaticMeshes/namaqualand_boulder_02.namaqualand_boulder_02"); // 2.5 x 1.2 x .9 m
 const TCHAR* const RockC=TEXT("/Game/Free/Desert/namaqualand_boulder_03/StaticMeshes/namaqualand_boulder_03.namaqualand_boulder_03"); // 2.4 x 3.1 x 1.5 m
 const TCHAR* const RockD=TEXT("/Game/Free/Desert/namaqualand_boulder_05/StaticMeshes/namaqualand_boulder_05.namaqualand_boulder_05"); // 1.4 x .7 x .5 m
 const TCHAR* const RockE=TEXT("/Game/Free/Desert/namaqualand_rocks_01/StaticMeshes/namaqualand_rocks_01.namaqualand_rocks_01");     // a spill of stones
 // SCEN-JN-LOOK-20261122 (d173, K's pictures: «a plain white box by the trough»): the trough's block of stock salt is the farm yard's own
 // salt lick (ArtSource/Lived/farmyard yard_props.salt_lick: the block on an old tyre, a mineral tub a metre off; its foot on the ground
 // at its origin, true size at a scale of 1, its own materials; cooked with the farm, S47FarmDressing's lick_tank and lick_pen).
 const TCHAR* const SaltLick=TEXT("/Game/Lived/Farmyard/SM_Yard_SaltLick.SM_Yard_SaltLick");
 const TCHAR* const FeedBunk=TEXT("/Game/Lived/Farmyard/SM_Yard_FeedBunk.SM_Yard_FeedBunk");
 const TCHAR* const FencePost=TEXT("/Game/Lived/Farmyard/SM_Yard_FencePost.SM_Yard_FencePost");
 const TCHAR* const CrushedCan=TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CrushedCan.SM_Fab1123_CrushedCan");
 const TCHAR* const ChairMesh=TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_Chair.SM_Fab1123_Chair");
 const TCHAR* const RingBoulder=TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_Boulder_A.SM_RN_Boulder_A");
 bool Have(const TCHAR* Path){return FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path)));}
 TArray<FPart> PartsOf(const FString& Kind)
 {
  const uint32 Steel=0x8b8e8a,Rust=0x7a4b2e,Wood=0x5b4733,Dark=0x151311,Pale=0xd8d4c6,Flag=0xd0641e,Stone=0x8f8778,Dirt=0x7c6348;
  if(Kind==TEXT("windmill"))return {{Cyl,{2.8,.4,1.2},{1.8,.8,1.8},Rust,0,0},{Cube,{-1.1,4.5,-1.1},{.09,9,.09},Steel,0,7},{Cube,{1.1,4.5,-1.1},{.09,9,.09},Steel,0,-7},{Cube,{-1.1,4.5,1.1},{.09,9,.09},Steel,0,7},{Cube,{1.1,4.5,1.1},{.09,9,.09},Steel,0,-7},{Cube,{0,9,0},{.9,.08,.9},Wood,0,0},{Cyl,{0,9.9,-.2},{2.6,.1,2.6},Rust,0,90},{Cube,{0,9.9,.9},{.05,.7,1.5},Steel,0,0}};
  if(Kind==TEXT("tank"))return {{Cyl,{0,1.3,0},{7,2.6,7},Steel,0,0},{Cube,{4,.3,0},{1.4,.6,.5},Rust,0,0},{Cube,{0,2.7,0},{7.2,.05,.3},Rust,30,0}};
  if(Kind==TEXT("mine"))return {{Cube,{-1,1.2,0},{.25,2.4,.25},Wood,0,0},{Cube,{1,1.2,0},{.25,2.4,.25},Wood,0,0},{Cube,{0,2.45,0},{2.5,.28,.28},Wood,0,0},{Cube,{0,1.1,.5},{1.8,2.2,1},Dark,0,0},{Cone,{-4.5,.7,2.5},{6.5,1.4,5},Dirt,0,0},{Cone,{4.5,.9,2},{7.5,1.8,6},Dirt,0,0},{Cube,{0,.1,-1.5},{.9,.1,3},Rust,0,0}};
  // D48-20261110: the balloon's model where Tools/balloon imported it (FS47Balloon draws every piece then, and the place's "look closer"
  // with it); otherwise the rubber, the chute and the cord as basic shapes. The instrument box with its beacon is always FS47Balloon's.
  if(Kind==TEXT("balloon"))return FS47Balloon::HaveModel()?TArray<FPart>{}:TArray<FPart>{{Ball,{0,.1,0},{3,.16,2.2},Pale,20,0},{Ball,{1.8,.08,1.2},{1.6,.1,.9},Pale,70,0},{Cube,{-.8,.02,-.6},{1.9,.015,.015},Dark,38,0}};
  // PT-COWTAG-20261117 (Tom, d98: "a signal leads to a dead cow and Reyes marked it long ago?"): she is tonight's, fresh, with no tag.
  // Ten yards up the fence lies what is left of the one Reyes found on April 7 (tag_cow stands at its head, S47PredecessorText::Tags):
  // a hide gone to leather, the skull, the ribs fallen in, two leg bones. The place repeats; nothing has eaten either of them.
  if(Kind==TEXT("cow"))
  {
   const uint32 Bone=0xcfc6ad,Hide=0x5a4632;
   TArray<FPart> P={{CowBody,{0,.42,0},{1,1,1},0,30,86},{CowHead,{0,.42,0},{1,1,1},0,30,86},
    {Ball,{-10.2,.04,3.},{2.4,.08,1.1},Hide,0,0},{Ball,{-8.75,.12,3.},{.55,.22,.3},Bone,0,0},
    {Cyl,{-11.6,.05,2.5},{.07,.7,.07},Bone,20,90},{Cyl,{-9.6,.05,3.7},{.07,.6,.07},Bone,-15,90}};
   for(int32 I=0;I<5;++I)P.Add({Cyl,{-10.9+I*.32,.1,3.},{.05,.85,.05},Bone,float(90+(I%2?8:-6)),90});
   return P;
  }
  if(Kind==TEXT("stake"))return {{Cube,{0,.65,0},{.05,1.3,.05},Wood,0,2},{Cube,{.13,1.15,0},{.26,.13,.012},Flag,0,0},{Cube,{.6,.04,.3},{.04,.08,.04},Wood,0,0}};
  if(Kind==TEXT("shack"))return {{Cube,{0,1.2,0},{4.5,2.4,3.2},Wood,0,0},{Cube,{0,2.6,0},{5,.12,3.8},Rust,0,8},{Cube,{2.26,1,.2},{.05,2,.9},Dark,0,0},{Cube,{-2.265,1.3,0},{.03,1,1.2},Dark,0,0}}; // LAND-PLACES-FIXES-20261114: the window on the west wall (toward the highway and SARO), where shack_lamp lights it
  // (the salt: the yard's model where the build has it, else a block of trace-mineral salt, rust-brown, not the white box it was)
  if(Kind==TEXT("trough"))
  {
   TArray<FPart> P;
   if(Have(FeedBunk))P.Add({FeedBunk,{0,0,0},{1,1,1},0,0,0});
   else P.Append({{Cube,{0,.32,0},{3.2,.64,.9},Rust,0,0},{Cube,{0,.62,0},{3,.03,.7},Dark,0,0}});
   P.Add(Have(SaltLick)?FPart{SaltLick,{2.6,0,.8},{1,1,1},0,12,0}:FPart{Cube,{2.6,.2,.8},{.4,.4,.4},0x8a5e46,12,0});
   P.Add(Have(FencePost)?FPart{FencePost,{-3,0,-1},{.9,.9,.9},0,0,5}:FPart{Cube,{-3,.6,-1},{.1,1.2,.1},Wood,0,5});
   return P;
  }
  if(Kind==TEXT("cairn"))return {{Ball,{0,.3,0},{1.5,.7,1.3},Stone,0,0},{Ball,{.2,.8,.1},{1,.55,.9},Stone,40,0},{Ball,{0,1.2,0},{.6,.4,.6},Stone,10,0},{Cube,{.05,1.65,0},{.05,.7,.05},Wood,0,6}};
  // PT-SAUCER-ROCK-20261109 (Tom: at Saucer Rock and nothing there). A pillar of pale rock with a wide flat cap balanced on it, a
  // cup and saucer, seen from the track by day and as a shape against the sky at night; a ring of stones round its foot with the
  // sand swept smooth inside it, a fire ring, cans, and the hand-lettered board the tourists come for. The scanned boulders where
  // the free models are in, basic shapes where they are not. The first part is the one that is used.
  if(Kind==TEXT("saucer rock"))
  {
   const uint32 Sand=0xb9a27f,Can=0xa8a39a,Ash=0x2a2622;
   TArray<FPart> P;
   if(Have(RockA)&&Have(RockB))P={{RockA,{0,-.3,0},{.85,1.75,.85},0,20,0},{RockB,{.25,2.75,-.1},{2.3,.8,3.8},0,35,4}};
   else P={{Cyl,{0,1.45,0},{2.1,3.3,2.1},Stone,0,0},{Ball,{.25,3.2,-.1},{5.8,.75,4.8},Stone,35,4}};
   P.Append({{Cyl,{0,.0,0},{8.2,.03,8.2},Sand,0,0},
    {RockC,{-5.6,-.2,2.8},{.55,.5,.55},0,70,0},{RockD,{4.6,0,-3.4},{1,1,1},0,140,0},{RockE,{-2.8,0,-4.9},{1,1,1},0,15,0},
    {Cube,{6.8,.7,-1.2},{.08,1.4,.08},Wood,0,3},{Cube,{6.8,1.25,-1.17},{.7,.28,.03},Pale,0,3},
    {Cyl,{6,.01,3.8},{1,.02,1},Ash,0,0},
    Have(CrushedCan)?FPart{CrushedCan,{6.3,0,4.6},{1,1,1},0,25,0}:FPart{Cyl,{6.3,.06,4.6},{.066,.12,.066},Can,0,0},
    Have(CrushedCan)?FPart{CrushedCan,{5.2,0,3.1},{1,1,1},0,140,0}:FPart{Cyl,{5.2,.035,3.1},{.066,.12,.066},Can,0,90}});
   // the ring round its foot: twelve stones, set by hand
   const bool bRingRock=Have(RingBoulder);
   for(int32 I=0;I<12;++I){const double A=I*UE_DOUBLE_PI/6;P.Add(bRingRock?FPart{RingBoulder,{4.2*FMath::Cos(A),0,4.2*FMath::Sin(A)},{.40,.46,.36},0,float(I*37%180),0}:FPart{Ball,{4.2*FMath::Cos(A),.1,4.2*FMath::Sin(A)},{.38,.24,.32},Stone,float(I*37%180),0});}
   return P;
  }
  // The Sierra Motor Court's office, as far as a player needs it: the night bell on its front wall beside the door.
  // PT-D74-MOTEL-20261115: no longer a board and a box on a post out on the lot (Tom: «placeholder»). The first part is the reach of
  // the bell (a plate flat on the wall, on the walk's side of it), not drawn (Build hides it); the second is the bell's brass push.
  if(Kind==TEXT("motel"))return {{Cube,{0,1.15,0},{.06,1.3,.7},Dark,0,0},{Cube,{.04,1.3,0},{.03,.09,.09},0x9a7b3c,0,0}};
  // T16-17 (→ M1): the old house's two things, on its own floor (S47FarmHouse::PadY), x east and z south as ever: the plan's x runs
  // west and its y north (S47FarmHouse.cpp). The tally book on the kitchen table where the imported house has its table (build_house.py:
  // plan 1.55 to 2.55 by 6.75 to 7.75, top at .76), clear of its cup and paper; the block house has no table, so one in basic shapes.
  if(Kind==TEXT("tally book"))
  {
   TArray<FPart> P={{Cube,{-.2,.775,.25},{.3,.03,.22},0x2f3a2c,8,0},{Cube,{-.21,.792,.25},{.27,.004,.19},Pale,8,0},{Cube,{-.02,.766,.34},{.14,.008,.008},Flag,32,0}};
   if(!S47FarmHouse::HasModel()){P.Add({Cube,{0,.74,0},{1,.04,1},Wood,0,0});for(int32 I=0;I<4;++I)P.Add({Cube,{(I&1)?.45:-.45,.36,(I&2)?.45:-.45},{.045,.72,.045},Wood,0,0});}
   return P;
  }
  // A kitchen chair carried into the back room and set square to the north window (road +z), between the steel shelves and clear of
  // the hall door's swing; a coffee can beside it; a strip of pencilled times on the window ledge (the sill at .9, plan 8.0 by .35).
  if(Kind==TEXT("chair at the window"))
  {
   if(Have(ChairMesh))return {{ChairMesh,{0,0,0},{1,1,1},0,0,0},{Cyl,{.4,.09,-.1},{.16,.18,.16},Rust,0,0},{Cube,{.3,.905,.65},{.3,.01,.06},Dark,0,0}};
   TArray<FPart> P={{Cube,{0,.45,0},{.42,.04,.42},Wood,0,0},{Cube,{0,.72,-.2},{.42,.5,.04},Wood,0,0},{Cyl,{.4,.09,-.1},{.16,.18,.16},Rust,0,0},{Cube,{.3,.905,.65},{.3,.01,.06},Dark,0,0}};
   for(int32 I=0;I<4;++I)P.Add({Cube,{(I&1)?.18:-.18,.22,(I&2)?.18:-.18},{.035,.44,.035},Wood,0,0});
   return P;
  }
  return {};
 }
 // D48-20261110 (D46-18, Tom: at the windmill and "nothing there"): what the first day shows there, from shapes the place already
 // uses. The head turned toward the bearing Az (compass degrees; the wheel and the vane are the parts 6 and 7 of the windmill), a bright
 // new wire down from the vane, two tyre tracks that stop short of the tower, a ring of flattened brush. Returns where the traces begin.
 int32 MillTraces(TArray<FPart>& P,double Az)
 {
  const uint32 Wire=0xe9e4d2,Track=0x3b3126,Flat=0xa89868,Bare=0x9c8b66;
  const double Rad=FMath::DegreesToRadians(Az),Sx=FMath::Sin(Rad),Sz=-FMath::Cos(Rad); // d: toward the bearing, x east and z south
  const auto Along=[Sx,Sz](double Out,double Side,double Y,const FVector& Size,uint32 Colour,float Yaw)->FPart{return {Cube,{Sx*Out+Sz*-Side,Y,Sz*Out+Sx*Side},Size,Colour,Yaw,0};};
  if(P.Num()>7)
  {
   P[6].At=FVector(Sx*.2,9.9,Sz*.2);P[6].Yaw=float(Az);
   P[7].At=FVector(-Sx*.9,9.9,-Sz*.9);P[7].Yaw=float(Az);
  }
  const int32 From=P.Num();
  // the new wire: a bright line down from the tail to the tower leg, and bright turns round the vane's root and the leg
  P.Add(Along(-1.6,0,7.9,{.03,4.1,.03},Wire,float(Az)));
  P.Add(Along(-.5,0,10.3,{.035,.035,1.7},Wire,float(Az)));
  P.Add(Along(-.2,0,9.9,{.16,.16,.16},Wire,float(Az)));
  P.Add({Cube,{-1.1,6.6,-1.1},{.2,.1,.2},Wire,0,0});
  // a ring of flattened brush round the tower, laid all one way, and the bare ground it left
  P.Add({Cyl,{0,.03,0},{16,.06,16},Bare,0,0});
  for(int32 I=0;I<18;++I){const double A=I*UE_DOUBLE_PI/9;P.Add({Cube,{8.2*FMath::Cos(A),.07,8.2*FMath::Sin(A)},{2.2,.07,.55},Flat,float(FMath::RadiansToDegrees(A)+90.),0});}
  // two tyre tracks coming in from the SARO side, stopping all at once about eight metres short of the tower
  for(int32 Side=-1;Side<=1;Side+=2)P.Add(Along(-17,Side*.95,.05,{.28,.1,18},Track,float(Az)));
  P.Add(Along(-8,0,.04,{3.2,.08,.5},Track,float(Az)));
  return From;
 }
 // FIELD-SOURCES-20261114 trinn 2: a small rig in the brush off to one side of a place: a pipe mast with a wire across its top, an
 // unmarked grey box at its foot, a car battery with its clip lead, a coil of coax. Drawn only while a transmitter stands there.
 TArray<FPart> RigParts()
 {
  const uint32 Steel=0x8b8e8a,Dark=0x151311,Grey=0x6d706b,Red=0xa8321e,Wire=0xe9e4d2;
  // north-west of the place's middle, clear of every place's own shapes (the mine's spoil, the windmill's tracks from the SARO side)
  return {{Cyl,{-7.,1.6,-6.},{.06,3.2,.06},Steel,0,0},{Cube,{-7.,3.22,-6.},{1.1,.025,.025},Wire,25,0},{Cube,{-7.,2.9,-6.},{.12,.12,.12},Grey,0,0},
   {Cube,{-6.5,.15,-5.7},{.36,.3,.26},Grey,15,0},{Cube,{-7.5,.12,-5.4},{.33,.23,.18},Dark,-10,0},{Cube,{-7.05,.2,-5.55},{.55,.015,.015},Red,30,0},
   {Cyl,{-6.2,.03,-6.6},{.55,.05,.55},Dark,0,0},{Cube,{-6.6,.04,-6.3},{.9,.02,.02},Dark,60,0}};
 }
 FLinearColor Tone(uint32 Hex){return S47Three::Hex(Hex);}
 const TCHAR* const Motel=TEXT("motel");
}

const TArray<FS47Places::FDef>& FS47Places::Defs()
{
 static const TArray<FDef> Table={
  {TEXT("windmill"),TEXT("the windmill on the Baca lease"),TEXT("windmill"),170,720,TEXT("A stock windmill with its brake on and no stock near it. Someone has wired the tail vane so the wheel faces a little east of north-northeast. The wire is new. The pump rod is rusted solid."),TEXT("All steel; the needle follows the tower and nothing else.")},
  {TEXT("tank"),TEXT("the water tank on the old grade"),TEXT("tank"),-190,1010,TEXT("A corrugated stock tank, a third full. The water has a skin on it and nothing drinks here: no prints at the rim in any direction, and it is the only water for miles. Rivets on the old riser carry a railroad's initials and an 1890s date. The rails were never laid; the grade runs west and stops."),TEXT("The needle swings as you walk around the tank, as it should. It takes longer to settle on the far side.")},
  {TEXT("mine"),TEXT("the Esperanza mine on the west side"),TEXT("mine"),-560,1340,TEXT("The Esperanza mine, the deepest working of the silver years. An adit with its boards pulled off and laid in a neat stack. Cold air comes out of it at a steady rate. Old survey tags on the timbers, the dates weathered off. Nobody has mined anything here since."),TEXT("Ore in the tailings pulls the needle; the heading wanders. It wanders less at the mouth than it should.")},
  {TEXT("balloon"),TEXT("the balloon remains east of the highway"),TEXT("balloon"),300,1270,TEXT("Neoprene and a parachute of orange cloth, and a cardboard instrument box with a weather service return label. It has been out here a while. Ordinary, as far as it goes. The label asks the finder to mail it in, and the box is empty."),TEXT("Nothing. A cardboard box, a wire and some rubber.")},
  {TEXT("cow"),TEXT("the dead cow by the fence"),TEXT("cow"),110,1590,TEXT("A dead cow with a brand from the Alderete place, a long way from it. Not long dead, by the smell. Nothing has touched her, not even the flies. The ground under her is dry. Ten yards up the fence lies what is left of another, hide gone to leather over the bones, and a SARO survey lath by its head."),TEXT("The needle dips over her, about as much as for a belt buckle. There is a tag in her ear and that may be all it is.")},
  {TEXT("stake"),TEXT("the survey stake off the track"),TEXT("stake"),-130,650,TEXT("A hub stake with orange flagging, freshly driven, and a witness stake beside it. Written on it in grease pencil: an arrow, and a bearing of 026. The arrow points the other way from the number, as if the line was shot from somewhere out there back to this stake. There is no line of stakes. There is just this one."),TEXT("A nail in the hub moves the needle a hair. Nothing else.")},
  {TEXT("shack"),TEXT("the line shack"),TEXT("shack"),440,930,TEXT("A line camp, one room, with a cot frame and a calendar for 1971. Coffee in a can, gone solid. Someone has been keeping a tally on the door frame in pencil, in fours and a stroke. The last group stops at three."),TEXT("Stove, nails, a bed frame. The needle has plenty to say and none of it is anything.")},
  {TEXT("trough"),TEXT("the salt lick and trough"),TEXT("trough"),240,1740,TEXT("A rusted trough and a block of stock salt, licked hollow on one side only. The hoof prints all stop about ten feet short of the trough, and go back the way they came."),TEXT("Iron in the trough. The needle settles on it from any side.")},
  {TEXT("cairn"),TEXT("the cairn on the rise"),TEXT("cairn"),-320,430,TEXT("A stack of stones with a post in the top, the kind a survey party leaves. From here you can see SARO and the farm both. The stones are newer than the post. Someone has rebuilt it recently, carefully, facing the array."),TEXT("A steady reading, nothing to speak of. It stays steady for longer than you would think a needle could.")},
  // PT-SAUCER-ROCK-20261109: on the souvenir man's map, and now on the land too, where he drew it (FS47TownUse::SaucerMap).
  {TEXT("saucer_rock"),TEXT("Saucer Rock"),TEXT("saucer rock"),-760,2240,TEXT("A pillar of pale rock taller than two men with a wide flat cap on it, a cup and saucer. Initials cut in the stem back to 1951, a fire ring, cans. Round its foot someone has set a ring of stones and swept the sand inside it smooth. Nothing has crossed it."),TEXT("The cap pulls the needle a few degrees. Walk round it and the pull follows the rock, as it should.")},
  // T16-17 (→ M1, "the farmhouse is an empty shell"): two things inside the old house, at the plan's (2.05, 7.25) and (8.3, 1.0) in
  // the land's metres (S47FarmHouse::Point; the self-test holds them to it). The kitchen near the front door, the back room by the back
  // door: neither is a dead end with one way out (AGENTS.md, «Fast regel: undersøkelse, sniking, jakt og flukt i bygg»).
  {TEXT("kitchen"),TEXT("the kitchen of the old house"),TEXT("tally book"),101.95,217.75,TEXT("A ranch tally book on the kitchen table, years of mornings in one careful hand: the windmill pumping or not, the level in the stock tank. In the last pages the hand gets smaller and the water is gone from them. Only the line shack and the tank, each with a clock time after dark, and nothing said of why."),TEXT("The stove and the icebox pull it about. Nothing of its own.")},
  {TEXT("backroom"),TEXT("the back room of the old house"),TEXT("chair at the window"),95.7,224,TEXT("Someone carried a kitchen chair in here and set it square to the north window, looking out over the pasture. The seat has less dust on it than the shelves. Pencilled on the sill, a column of clock times, every one after midnight. Beside the chair, a coffee can of cigarette ends."),TEXT("Steel shelves on both walls. The needle sits between them and says nothing of its own.")},
  {Motel,TEXT("the Sierra Motor Court"),Motel,0,0,TEXT("Sierra Motor Court office. The night bell works and the key rack has more keys than the lot has cars. The card on the counter says rooms are eight dollars, and quiet."),TEXT("Nothing but the bell.")},
 };
 return Table;
}
const FS47Places::FDef* FS47Places::Def(const FString& Id){return Defs().FindByPredicate([&](const FDef& D){return Id==D.Id;});}
bool FS47Places::bHasFound(const FString& Id) const{return M&&M->Freeform&&M->Freeform->HasFinding(TEXT("place_")+Id);}
bool FS47Places::Followed(const FBearing& B) const
{
 if(B.bCar||!M||!M->Freeform||!M->Freeform->Director)return false;
 if(M->Freeform->Director->MissionFollowed(B.Target,B.Clock))return true;
 // LOOP-R1-20261116: an open circle round the windmill, from a slip toward some other place there, goes with the windmill's own
 double X=0,Z=0;
 return B.Target!=TEXT("windmill")&&B.bRing&&Spot(TEXT("windmill"),X,Z)&&NearMill(B,FVector2D(X,Z))&&M->Freeform->Director->MissionFollowed(TEXT("windmill"),B.Clock);
}
bool FS47Places::CheckedBy(const FBearing& B,bool bFollowed,bool bFound,bool bTraceDue,bool bTraceKept)
{
 if(bFollowed||B.bResolved)return true; // TOM-SLIPFINDS-20261117: its place looked at while it was live
 if(!B.Why.IsEmpty())return B.bVisited; // LOOP-R2-NOTE-20261116: a pencilled circle is looked at by standing in it, whatever was found there before
 if(!Def(B.Target))return B.bVisited;   // R9A-20261117: an event's place, a source's: what is there is found by standing in its circle
 if(!bFound)return false;                // R9A-20261117: a place's slip is checked by finding the place, not by entering the circle
 // T16-17 (→ M1): a place already found, pointed at for the trace the next morning leaves there: checked once that trace is kept
 return !bTraceDue||bTraceKept;
}
// TOM-SLIP-20261117 (Tom, d98: «den røde sirkelen fjernes ikke selv om jeg fant det som var der (tok rør-mast-greia)»): a slip toward a
// field source whose cause the player has put right (the rig's battery unclipped, the patch seated: FSource::Settled) is done with:
// its circle and wedge leave the map, its notebook row is ticked.
static bool S47SlipSettled(const US47Main* Main,const FS47Places::FBearing& B)
{
 if(B.SourceId.IsEmpty()||!Main||!Main->Freeform)return false;
 const FS47FieldSources::FSource* Src=Main->Freeform->FieldSources.Find(B.SourceId);
 return Src&&Src->Settled>=0;
}
bool FS47Places::Checked(const FBearing& B) const
{
 if(S47SlipSettled(M,B))return true; // TOM-SLIP-20261117
 // READABLE-FAR-20261127 (PLAY-1126-04/05): a call's circle is done when its lights were seen, not by standing in it
 if(B.Why==NoteCall&&S47ReadableFar::On()&&!B.bResolved)return S47ReadableFar::CallChecked(true,M&&M->Freeform&&M->Freeform->HasFinding(FString::Printf(TEXT("%s%d"),S47PhotoLoop::RecordKey,B.Day)),B.bVisited);
 const bool bFound=Def(B.Target)&&bHasFound(B.Target);
 const bool bTraceDue=bFound&&M&&M->Freeform&&!DayTrace(B.Target,M->Freeform->Seed(),B.Day+1).IsEmpty();
 return CheckedBy(B,Followed(B),bFound,bTraceDue,bTraceDue&&M->Freeform->HasFinding(FString::Printf(TEXT("place_trace_d%d"),B.Day+1)));
}
bool FS47Places::LiveSlipAt(const FString& Id,double Now) const
{
 for(const FBearing& B:Fixes)if(!B.bCar&&!B.bResolved&&B.Why.IsEmpty()&&B.Until>=0&&B.Target==Id&&Live(B,Now)&&!Followed(B))return true;
 return false;
}
int32 FS47Places::TraceSlipDay(const FString& Id,int32 Seed,double Now,FString* OutWhen) const
{
 for(int32 I=Fixes.Num()-1;I>=0;--I)
 {
  const FBearing& B=Fixes[I];
  if(!B.bCar&&B.Why.IsEmpty()&&B.Until>=0&&B.Target==Id&&Live(B,Now)&&!Followed(B)&&!DayTrace(Id,Seed,B.Day+1).IsEmpty()){if(OutWhen)*OutWhen=NoonWords(B.Until,Now);return B.Day+1;}
 }
 return 0;
}
bool FS47Places::DarkAtTrace(double Hour,int32 TraceDay,bool bKept){return FMath::IsFinite(Hour)&&(Hour<6.||Hour>=19.)&&TraceDay>0&&!bKept;}
FString FS47Places::TooDark(const FString& When)
{
 return FString::Printf(TEXT("Too dark to read the ground. Come back by daylight %s."),When.IsEmpty()?TEXT("before noon"):*When);
}
FString FS47Places::FoundToast(const FString& Id,bool bFirst,double Now) const{return bFirst&&LiveSlipAt(Id,Now)?FString(SlipFoundToast()):FString();}
FString FS47Places::WideKeyOf(const FBearing& B){return FString::Printf(TEXT("%d|%.1f|%.1f|%s|%s"),B.Day,B.Clock,B.Az,*B.Target,*B.Why);}
FString FS47Places::ShackFinding(bool bTallyUp)
{
 const FDef* D=Def(TEXT("shack"));FString T=D?FString(D->Finding):FString();
 if(bTallyUp)T.ReplaceInline(TEXT("The last group stops at three."),TEXT("The last group has four now."));
 return T;
}
FString FS47Places::PointsOnTo(const FString& Id)
{
 // the stake's arrow, read backwards (026 + 180 = 206 from the stake: south-southwest, toward Saucer Rock at about 202, a mile off);
 // the trough's prints, back toward the fence where the dead cow lies (north-west of it, about 319)
 if(Id==TEXT("stake"))return TEXT("saucer_rock");
 if(Id==TEXT("trough"))return TEXT("cow");
 return FString();
}
FString FS47Places::PointsOnLine(const FString& Id,const FString& MapKey)
{
 if(Id==TEXT("stake"))return FString::Printf(TEXT("Read backwards, the arrow's bearing is 206 from here, south-southwest. Something lies out on that line. You pencil it on your map (%s) with a question mark."),*MapKey);
 if(Id==TEXT("trough"))return FString::Printf(TEXT("The prints go back toward the fence, to the northwest. You pencil where they lead on your map (%s) with a question mark."),*MapKey);
 return FString();
}
FString FS47Places::FoundFooter(const FString& Id,bool bFirst)
{
 // R9A-20261117 (critic 6: "Kept as a field record" led nowhere): what the find does. It is on the map (the land's places: FillMapAt)
 // and in the field records, and places seen count toward the town's trust (FS47FreeformSession::TownTrust: "place_" findings).
 if(!bFirst)return TEXT("Already in your field records.");
 return AtSaro(Id)?FString(TEXT("In your field records now. People in town talk more easily to somebody who has been out looking."))
  :FString(TEXT("On your map now, and in your field records. People in town talk more easily to somebody who has been out there."));
}
// TOM-SLIPFINDS-20261117 (Tom, d99: a long drive on a bearing slip to Saucer Rock, and nothing there to do or find; the dead cow the
// same): what the night a slip was pointed out leaves at the place. Each is one of the things the land already shows (the pressed
// ground and scorch of a landing's marks, the rig's battery and coax, a tape, a survey tag, a carrier on the walkie as at a rig), set
// down as a find of its own. Places: the ids it fits (empty: every place of the land but Saucer Rock). Causes: bits of the slip's cause
// it fits (1 none, 2 equipment, 4 transmitter, 8 the unknown).
namespace S47SlipFindLocal
{
 struct FFind{FS47Places::ESlipFind Kind;const TCHAR* Tag;const TCHAR* Places;uint8 Causes;const TCHAR* Words;const TCHAR* Button;};
 using EK=FS47Places::ESlipFind;
 const FFind Finds[]={
  {EK::Trace,TEXT("pressed"),TEXT("windmill tank balloon cow stake trough"),1|8,TEXT("A few paces off, three shallow marks are pressed into the ground in a triangle, each about the size of a dinner plate. The dirt in them is packed hard; the dirt around them is loose. They are not in your record of this place."),TEXT("Note the marks in the ground")},
  {EK::Trace,TEXT("scorch"),TEXT("balloon stake trough cairn tank"),1|8,TEXT("Off to one side, a patch of ground no bigger than your hand is scorched black. No ash, no match, no glass, nothing that could have burned. The brush around it is green."),TEXT("Note the scorched patch")},
  {EK::Trace,TEXT("birds"),TEXT("cow trough tank windmill"),8,TEXT("In the grass a few paces off, five small birds lie dead in a rough ring, heads in. There is not a mark on any of them."),TEXT("Note the dead birds")},
  {EK::Trace,TEXT("pebbles"),TEXT("saucer_rock"),1|2|4|8,TEXT("At the foot of the stem, outside the ring of stones, five pebbles are set in a short straight line on the sand. It points back toward SARO. Your own prints are the only ones near it."),TEXT("Note the line of pebbles")},
  {EK::Object,TEXT("tag"),TEXT("mine stake cairn windmill shack"),1|4|8,TEXT("Hung on a nail where nobody could miss it: an aluminum survey tag on a loop of new wire, stamped with a number and nothing else. Every other tag here is weathered. This one is bright."),TEXT("Take the tag")},
  {EK::Object,TEXT("battery"),TEXT(""),1|2|4,TEXT("Standing upright in the dirt, as if set down with care: a nine-volt battery, new, its terminals still bright. No wire, no box, nothing it could have been for."),TEXT("Take the battery")},
  {EK::Object,TEXT("cassette"),TEXT("shack tank windmill balloon"),1|4|8,TEXT("Wedged where the wind cannot take it: a cassette with no label and no case, the tape wound all to one side. Nobody leaves a tape out here by accident."),TEXT("Take the cassette")},
  {EK::Object,TEXT("coax"),TEXT("windmill tank trough mine"),1|2|4,TEXT("A length of coaxial cable lies coiled in the brush, the kind SARO runs out to its dishes. Both ends are cut clean, and the cuts are new."),TEXT("Take the cable")},
  {EK::Recording,TEXT("carrier"),TEXT(""),1|2|4,TEXT("On the walkie, between the channels, there is a carrier here with nothing on it: a flat hiss that thins as you walk away and comes back as you return. It is strongest where you stand."),TEXT("")},
  {EK::Recording,TEXT("tick"),TEXT("windmill cairn mine shack tank cow"),1|8,TEXT("On the walkie, under the hiss, a slow tick, about one a second, steady as a clock. It is only here. A hundred paces off it is gone."),TEXT("")},
 };
 bool Fits(const FFind& F,const FString& Id)
 {
  if(!FS47Places::Def(Id)||FS47Places::AtSaro(Id))return false;
  if(!*F.Places)return Id!=TEXT("saucer_rock");
  TArray<FString> Ids;FString(F.Places).ParseIntoArrayWS(Ids);return Ids.Contains(Id);
 }
 uint8 Bit(FS47FieldSources::ECause C){using EC=FS47FieldSources::ECause;return C==EC::Equipment?2:C==EC::Transmitter?4:C==EC::Unknown?8:1;}
 const FFind* ByTag(const FString& Tag){for(const FFind& F:Finds)if(Tag==F.Tag)return &F;return nullptr;}
}
TArray<FString> FS47Places::SlipFindTags(const FString& Id,FS47FieldSources::ECause Cause)
{
 TArray<FString> Any,Caused;
 for(const S47SlipFindLocal::FFind& F:S47SlipFindLocal::Finds)if(S47SlipFindLocal::Fits(F,Id)){Any.Add(F.Tag);if(F.Causes&S47SlipFindLocal::Bit(Cause))Caused.Add(F.Tag);}
 return Caused.IsEmpty()?Any:Caused;
}
FS47Places::FSlipFind FS47Places::SlipFindFor(const FString& Id,int32 Seed,int32 Day,FS47FieldSources::ECause Cause)
{
 FSlipFind S;
 if(Day<2)return S; // the first day's find is authored (the windmill's traces: MillTraces)
 const TArray<FString> Tags=SlipFindTags(Id,Cause);if(Tags.IsEmpty())return S;
 const int32 Pick=int32(FS47NightRhythm::Roll(Seed,Day,0x534c4946u^FCrc::StrCrc32(*Id))*Tags.Num())%Tags.Num();
 const S47SlipFindLocal::FFind* F=S47SlipFindLocal::ByTag(Tags[Pick]);if(!F)return S;
 S.Kind=F->Kind;S.Id=Id;S.Tag=F->Tag;S.Day=Day;S.Key=SlipFindKey(Id,Day);S.Words=F->Words;S.Button=F->Button;
 return S;
}
FString FS47Places::SlipFindButton(const FSlipFind& S,bool bRecorder)
{
 if(S.Kind==ESlipFind::Recording)return bRecorder?FString(TEXT("Record it on the field recorder")):FString(TEXT("Listen on the walkie"));
 return S.Button;
}
FString FS47Places::SlipFindRecord(const FSlipFind& S,const FString& Title)
{
 const FString At=FString::Printf(TEXT("At %s, where the bearing slip of day %d pointed. "),*Title,S.Day);
 switch(S.Kind)
 {
  case ESlipFind::Object:return At+S.Words+TEXT(" I took it. It is in the truck.");
  case ESlipFind::Recording:return At+S.Words+TEXT(" On the field recorder's tape now.");
  case ESlipFind::Trace:return At+S.Words;
  default:return FString();
 }
}
FString FS47Places::ResolvedToast(const FSlipFind& S)
{
 const FString Head=SlipFoundToast();
 switch(S.Kind)
 {
  case ESlipFind::Trace:return Head+TEXT(" Something in the ground near here. Look closer.");
  case ESlipFind::Object:return Head+TEXT(" Something has been left here. Look closer.");
  case ESlipFind::Recording:return Head+TEXT(" The walkie hisses differently here. Look closer.");
  default:return Head;
 }
}
TArray<FString> FS47Places::SlipFindWords()
{
 TArray<FString> Out;
 for(const S47SlipFindLocal::FFind& F:S47SlipFindLocal::Finds){Out.Add(F.Words);if(*F.Button)Out.Add(F.Button);}
 FSlipFind S;S.Day=4;S.Words=TEXT("x");
 for(const ESlipFind K:{ESlipFind::Trace,ESlipFind::Object,ESlipFind::Recording}){S.Kind=K;Out.Add(ResolvedToast(S));Out.Add(SlipFindRecord(S,TEXT("the line shack")));if(K==ESlipFind::Recording){Out.Add(SlipFindButton(S,true));Out.Add(SlipFindButton(S,false));}} // (a trace's or object's button is its find's own, above: here it would be empty)
 Out.Add(TEXT("Noted in your field records. On the field recorder's tape it would go to OPS."));
 Out.Add(TEXT("In your field records now."));
 return Out;
}
FString FS47Places::PlaceOfClaim(const FString& ClaimId)
{
 static const FString Head(TEXT("strange.place.n"));
 if(!ClaimId.StartsWith(Head))return FString();
 int32 Dot=INDEX_NONE;const FString Rest=ClaimId.Mid(Head.Len());
 if(!Rest.FindChar(TEXT('.'),Dot)||Dot<1)return FString();
 const FString Id=Rest.Mid(Dot+1);
 return Def(Id)&&!AtSaro(Id)?Id:FString();
}
FString FS47Places::FramePlace(const TArray<TPair<FString,FVector2D>>& Targets,const FString& ClaimId)
{
 if(const FString Claimed=PlaceOfClaim(ClaimId);!Claimed.IsEmpty())return Claimed;
 for(const TPair<FString,FVector2D>& T:Targets)if(T.Key.StartsWith(TEXT("freeform:")))if(const FString Claimed=PlaceOfClaim(T.Key.Mid(9));!Claimed.IsEmpty())return Claimed;
 for(const TPair<FString,FVector2D>& T:Targets)if(T.Key.StartsWith(FramePlaceTarget))
 {
  const FString Id=T.Key.Mid(FCString::Strlen(FramePlaceTarget));
  if(Def(Id)&&!AtSaro(Id))return Id;
 }
 return FString();
}
FString FS47Places::PhotoPlaceLine(const FString& AlbumPlace,const FString& Text,bool bRead,const FString& PlaceId)
{
 if(const FDef* D=PlaceId.IsEmpty()?nullptr:Def(PlaceId)){FString Title(D->Title);if(!Title.IsEmpty())Title[0]=FChar::ToUpper(Title[0]);return Title;}
 // the place in plain words: the album writes "DAY 2 / Service yard"; a frame of one named thing ("Alderete farm.") puts its name first
 FString Where=AlbumPlace;int32 Slash=INDEX_NONE;
 if(Where.StartsWith(TEXT("DAY "))&&Where.FindChar(TEXT('/'),Slash))Where=Where.Mid(Slash+1).TrimStartAndEnd();
 FString Named=Text;if(Named.EndsWith(TEXT(".")))Named.LeftChopInline(1);
 const bool bOneName=bRead&&!Named.IsEmpty()&&Named.Len()<=24&&!Named.Contains(TEXT(" and "))&&!Named.Contains(TEXT(","))&&!Named.StartsWith(TEXT("Trip camera"))&&!Named.StartsWith(TEXT("Too dark"))&&!Named.StartsWith(TEXT("Nothing came out"));
 if(bOneName&&!Where.Equals(Named,ESearchCase::IgnoreCase))
 {
  if(Where.Len()>1&&FChar::IsLower(Where[1]))Where[0]=FChar::ToLower(Where[0]);
  Where=Where.IsEmpty()?Named:Named+TEXT(", ")+Where;
 }
 return Where.IsEmpty()?FString(TEXT("Not recorded")):Where;
}
bool FS47Places::OnSheet(const FBearing& B,double Now){return Live(B,Now)||(B.Until>=0&&Now<B.Until+86400.);}
bool FS47Places::ResolvesAt(const FBearing& B,const FString& Id,double Now,bool bFollowed,bool bTraceOpen)
{
 // (review: a slip first looked at after its noon resolves too, while its circle is still on the sheet: MAP-D62's day)
 return !B.bCar&&!B.bResolved&&B.Target==Id&&Def(Id)&&!AtSaro(Id)&&OnSheet(B,Now)&&!bFollowed&&!bTraceOpen;
}
bool FS47Places::TraceOpen(const FBearing& B,const FString& Id,const FS47FreeformSession* F)
{
 // a trace slip waits for the next morning's trace there, kept (CheckedBy's rule): that trace is its find
 return F&&!DayTrace(Id,F->Seed(),B.Day+1).IsEmpty()&&!F->HasFinding(FString::Printf(TEXT("place_trace_d%d"),B.Day+1));
}
int32 FS47Places::ResolveWith(const FString& Id,double Now,const FS47FreeformSession* F,int32* OutWaiting)
{
 int32 N=0;if(OutWaiting)*OutWaiting=0;
 for(FBearing& B:Fixes)
 {
  const bool bTraceOpen=TraceOpen(B,Id,F);
  if(!ResolvesAt(B,Id,Now,Followed(B),bTraceOpen)){if(OutWaiting&&bTraceOpen&&ResolvesAt(B,Id,Now,Followed(B),false))++*OutWaiting;continue;}
  B.bResolved=B.bVisited=true;++N;
  if(B.VisitAt<0&&!B.bCar)B.VisitAt=Now; // PHOTO-LOOP-20261122: a trip to its place, judged when it is over (StepSlips)
  UE_LOG(LogTemp,Display,TEXT("S47: slip of day %d resolved at %s"),B.Day,*Id);
 }
 return N;
}
int32 FS47Places::ResolveAt(const FString& Id,double Now,int32* OutWaiting)
{
 const int32 N=ResolveWith(Id,Now,M?M->Freeform.Get():nullptr,OutWaiting);
 if(N>0&&M)M->RequestAutosave();
 return N;
}
FS47Places::FSlipFind FS47Places::SlipFindWith(const FString& Id,const FS47FreeformSession& F) const
{
 // a mission holding the place tonight keeps it its own (MISSION-PLACES-20261116)
 if(F.Director&&F.Director->MissionHolds(Id,FS47FreeformSession::NightOf(F.Clock())))return FSlipFind();
 for(int32 I=Fixes.Num()-1;I>=0;--I)
 {
  const FBearing& B=Fixes[I];
  if(B.bCar||!B.bResolved||B.Target!=Id)continue;
  const FS47FieldSources::FSource* Src=B.SourceId.IsEmpty()?nullptr:F.FieldSources.Find(B.SourceId);
  const FSlipFind S=SlipFindFor(Id,F.Seed(),B.Day,Src?FS47FieldSources::CauseOf(Src->Cause):FS47FieldSources::ECause::None);
  if(S.Kind!=ESlipFind::None&&!F.HasFinding(S.Key))return S;
 }
 return FSlipFind();
}
FS47Places::FSlipFind FS47Places::SlipFindAt(const FString& Id) const{return M&&M->Freeform?SlipFindWith(Id,*M->Freeform):FSlipFind();}
bool FS47Places::TakeWith(const FString& Id,bool bRecorder,FS47FreeformSession& F,FString& OutSaid)
{
 const FSlipFind S=SlipFindWith(Id,F);const FDef* D=Def(Id);
 if(S.Kind==ESlipFind::None||!D)return false;
 if(S.Kind==ESlipFind::Recording&&!bRecorder)
 {
  // heard, not taped: in the records, and still there for the field recorder
  F.RecordEvidence(S.Key+TEXT("_heard"),FString::Printf(TEXT("At %s, where the bearing slip of day %d pointed. "),D->Title,S.Day)+S.Words);
  OutSaid=TEXT("Noted in your field records. On the field recorder's tape it would go to OPS.");
  return true;
 }
 F.RecordEvidence(S.Key,SlipFindRecord(S,D->Title));
 OutSaid=TEXT("In your field records now.");
 // a tape of it is a field recording: once (the key is the Ref), under the week's cap, at the logger's rate
 if(S.Kind==ESlipFind::Recording)
 {
  FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
  const int32 Paid=F.EarnFieldFor(FS47FreeformSession::LoggerPay,TEXT("slip recording"),S.Key,TEXT("recording"),&Why,F.Clock());
  OutSaid+=TEXT(" ")+FS47FreeformSession::FieldPayLine(Paid,Why);
 }
 UE_LOG(LogTemp,Display,TEXT("S47: slip find taken at %s: %s (day %d)"),*Id,*S.Tag,S.Day);
 return true;
}
bool FS47Places::TakeSlipFind(const FString& Id,bool bRecorder)
{
 if(!M||!M->Freeform)return false;
 FString Said;if(!TakeWith(Id,bRecorder,*M->Freeform,Said))return false;
 if(M->UI)M->UI->Toast(Said,5);
 M->RequestAutosave();
 return true;
}
FString FS47Places::TraceWaitToast(const FString& When)
{
 return FString(SlipFoundToast())+FString::Printf(TEXT(" The ground here reads by daylight: come back %s."),When.IsEmpty()?TEXT("before noon"):*When);
}
TArray<FString> FS47Places::SlipPlaces(double Now) const
{
 // (review: a slip never looked at whose circle has gone off the sheet offers no photograph)
 TArray<FString> Out;
 for(const FBearing& B:Fixes)if(!B.bCar&&Def(B.Target)&&!AtSaro(B.Target)&&(B.bResolved||OnSheet(B,Now)))Out.AddUnique(B.Target);
 return Out;
}
bool FS47Places::PhotoBody(const FString& Id,FBox& OutBox,TArray<const UPrimitiveComponent*>& OutParts) const
{
 OutBox=FBox(ForceInit);OutParts.Reset();
 const FBuilt* B=Built.FindByPredicate([&Id](const FBuilt& X){return X.Id==Id;});if(!B)return false;
 for(const TWeakObjectPtr<UStaticMeshComponent>& W:B->Parts)if(const UStaticMeshComponent* C=W.Get())if(C->IsVisible()){OutBox+=C->Bounds.GetBox();OutParts.Add(C);}
 return OutParts.Num()>0;
}
FString FS47Places::TracePlace(int32 Seed,int32 Day)
{
 for(const FDef& D:Defs())if(FString(D.Id)!=Motel&&!DayTrace(D.Id,Seed,Day).IsEmpty())return D.Id;
 return FString();
}
double FS47Places::AzimuthOf(double FromX,double FromZ,double ToX,double ToZ)
{
 const double A=FMath::RadiansToDegrees(FMath::Atan2(ToX-FromX,-(ToZ-FromZ)));
 return A<0?A+360:A;
}
bool FS47Places::ReadFix(const S47J::FObj& O,FBearing& B)
{
 if(!O.IsValid())return false;
 B=FBearing();
 B.Day=FMath::Max(0,S47J::Int(O,TEXT("day")));B.Az=S47J::Num(O,TEXT("az"));B.Spread=S47J::Num(O,TEXT("spread"));B.Target=S47J::Str(O,TEXT("target"));
 // LOOP-1-20261109: when it was taken, when it goes cold, and from where; an older save has none of them (no time, never cold,
 // from SARO), so the save needs no new version.
 B.Clock=S47J::Num(O,TEXT("clock"),-1);B.Until=S47J::Num(O,TEXT("until"),-1);
 if(!FMath::IsFinite(B.Clock)||B.Clock<0)B.Clock=-1;
 if(!FMath::IsFinite(B.Until)||B.Until<0||(B.Clock>=0&&B.Until<=B.Clock))B.Until=-1;
 B.bCar=S47J::Bool(O,TEXT("car"));SaroRoad(B.FromX,B.FromZ);
 B.SourceId=S47J::Str(O,TEXT("src")).Left(FS47FieldSources::MaxIdLen); // FIELD-SOURCES-20261114 trinn 1 (absent: none)
 {const FString Why=S47J::Str(O,TEXT("why"));if(Why==NoteFile||Why==NoteSide||Why==NoteCare||Why==NoteCall||Why==NoteCrosstalk||Why==NoteLog||Why==NoteXWedge||Why==NoteXCross||Why==NoteExt05)B.Why=Why;} // (FELT-0212: the crossing's three)
 B.XState=uint8(FMath::Clamp(S47J::Int(O,TEXT("x")),0,3));B.WedgeDay=FMath::Clamp(S47J::Int(O,TEXT("wday")),0,100000); // FELT-0212 (absent: none) // LOOP-R2-NOTE-20261116 (absent: a slip) (PHOTO-LOOP-20261122: NoteCall)
 // PHOTO-LOOP-20261122 (all optional: an older save has none)
 {const double V=S47J::Num(O,TEXT("visitAt"),-1);B.VisitAt=FMath::IsFinite(V)&&V>=0?V:-1;B.bJudged=B.VisitAt>=0&&S47J::Bool(O,TEXT("judged"));B.bNarrowed=S47J::Bool(O,TEXT("narrowed"));}
 B.bResolved=!B.bCar&&S47J::Bool(O,TEXT("resolved")); // TOM-SLIPFINDS-20261117 (absent: not yet)
 if(B.bCar)
 {
  const TArray<double> From=S47J::Nums(O,TEXT("from"));
  if(From.Num()!=2||!FMath::IsFinite(From[0])||!FMath::IsFinite(From[1])||!S47OpenLand::InRim(From[0],From[1]))return false;
  B.FromX=From[0];B.FromZ=From[1];
 }
 else
 {
  // D45-20261110: what the slip points at and its circle, both on the land; an older save has neither (the wedge alone).
  const TArray<double> To=S47J::Nums(O,TEXT("to")),Ring=S47J::Nums(O,TEXT("ring"));
  if(To.Num()==2&&FMath::IsFinite(To[0])&&FMath::IsFinite(To[1])&&S47OpenLand::InRim(To[0],To[1])){B.bTo=true;B.ToX=To[0];B.ToZ=To[1];}
  if(Ring.Num()==3&&FMath::IsFinite(Ring[0])&&FMath::IsFinite(Ring[1])&&FMath::IsFinite(Ring[2])&&S47OpenLand::InRim(Ring[0],Ring[1])&&Ring[2]>50&&Ring[2]<=600)
  {B.bRing=true;B.RingX=Ring[0];B.RingZ=Ring[1];B.RingR=Ring[2];B.bVisited=S47J::Bool(O,TEXT("visited"));}
 }
 return FMath::IsFinite(B.Az)&&FMath::IsFinite(B.Spread)&&B.Az>=0&&B.Az<=360&&B.Spread>0&&B.Spread<=45;
}
S47J::FObj FS47Places::WriteFix(const FBearing& B)
{
 auto X=S47J::New();S47J::Set(X,TEXT("day"),B.Day);S47J::Set(X,TEXT("az"),B.Az);S47J::Set(X,TEXT("spread"),B.Spread);S47J::Set(X,TEXT("target"),B.Target);
 if(B.Clock>=0)S47J::Set(X,TEXT("clock"),B.Clock);
 if(B.Until>=0)S47J::Set(X,TEXT("until"),B.Until);
 if(!B.SourceId.IsEmpty())S47J::Set(X,TEXT("src"),B.SourceId); // FIELD-SOURCES-20261114 trinn 1 (optional)
 if(!B.Why.IsEmpty())S47J::Set(X,TEXT("why"),B.Why); // LOOP-R2-NOTE-20261116 (optional)
 if(B.bResolved)S47J::Set(X,TEXT("resolved"),true); // TOM-SLIPFINDS-20261117 (optional)
 if(B.VisitAt>=0)S47J::Set(X,TEXT("visitAt"),FMath::RoundToDouble(B.VisitAt)); // PHOTO-LOOP-20261122 (optional)
 if(B.bJudged)S47J::Set(X,TEXT("judged"),true);
 if(B.bNarrowed)S47J::Set(X,TEXT("narrowed"),true);
 if(B.XState)S47J::Set(X,TEXT("x"),int32(B.XState)); // FELT-0212 (optional)
 if(B.WedgeDay>0)S47J::Set(X,TEXT("wday"),B.WedgeDay);
 if(B.bCar){S47J::Set(X,TEXT("car"),true);S47J::Set(X,TEXT("from"),TArray<double>{FMath::RoundToDouble(B.FromX*10)/10,FMath::RoundToDouble(B.FromZ*10)/10});}
 // D45-20261110: new keys, written only when there is something (an older save reads as before)
 if(B.bTo)S47J::Set(X,TEXT("to"),TArray<double>{FMath::RoundToDouble(B.ToX*10)/10,FMath::RoundToDouble(B.ToZ*10)/10});
 if(B.bRing){S47J::Set(X,TEXT("ring"),TArray<double>{FMath::RoundToDouble(B.RingX*10)/10,FMath::RoundToDouble(B.RingZ*10)/10,FMath::RoundToDouble(B.RingR*10)/10});if(B.bVisited)S47J::Set(X,TEXT("visited"),true);}
 return X;
}
void FS47Places::Begin(const S47J::FObj& Saved)
{
 Stop();Life=MakeShared<uint8>(0);HeardOf.Reset();Fixes.Reset();LastFixDay=0;NeedleIn=0;Marks.Reset();MarkNights.Reset();PencilNight=0;PencilAct.Reset();PencilPlace.Reset();Reads.Reset();ReadsIn=0;SeenNight=0;
 bWideSaid=S47J::Bool(Saved,TEXT("wideSaid"));WideKey.Reset();WideIn=0; // PLAYTEST-20261115
 MissCount=FMath::Clamp(S47J::Int(Saved,TEXT("misses")),0,S47PhotoLoop::MostMisses); // PHOTO-LOOP-20261122 (an older save: none)
 bXCircled=S47J::Bool(Saved,TEXT("xcircled")); // FELT-0212 (an older save: from its bearings, below)
 { // LOOP-ARRAYPULLS-20261124 (an older save: none)
  DeafJob.Reset();DeafBranch.Reset();DeafAz=0;DeafWeek=FMath::Clamp(S47J::Int(Saved,TEXT("deafWeek")),0,99);
  if(const auto Deaf=S47J::Obj(Saved,TEXT("deaf"));Deaf.IsValid())
  {
   const FString Job=S47J::Str(Deaf,TEXT("job")).Left(64),Br=S47J::Str(Deaf,TEXT("branch"));const double Az=S47J::Num(Deaf,TEXT("az"));
   if(!Job.IsEmpty()&&FS47ArrayWear::Branch(Br)&&FMath::IsFinite(Az)){DeafJob=Job;DeafBranch=Br;DeafAz=FMath::Fmod(FMath::Fmod(Az,360.)+360.,360.);}
  }
 }
 for(const FString& H:S47J::Strs(Saved,TEXT("heard")))if(S47CountyPlaces::Definition(M,H))HeardOf.Add(H);
 DecodeReads(S47J::Nums(Saved,TEXT("rdN")),S47J::Nums(Saved,TEXT("rdXZ")),S47J::Nums(Saved,TEXT("rdF")),Reads); // N-78 (optional)
 {
  // The player's own marks on the map: x and z, two numbers each, inside the rim.
  PencilNight=FMath::Clamp(S47J::Int(Saved,TEXT("preadN")),0,9999);PencilAct=S47J::Str(Saved,TEXT("preadA")).Left(64);PencilPlace=S47J::Str(Saved,TEXT("preadP")).Left(64);if(PencilNight<=0||PencilAct.IsEmpty()||PencilPlace.IsEmpty()){PencilNight=0;PencilAct.Reset();PencilPlace.Reset();} // N-67 (optional)
  const TArray<double> Xz=S47J::Nums(Saved,TEXT("marks")),Nn=S47J::Nums(Saved,TEXT("marksN")); // N-67: marksN is optional, an older save reads 0 (old)
  for(int32 I=0;I+1<Xz.Num()&&Marks.Num()<MaxMarks;I+=2)if(FMath::IsFinite(Xz[I])&&FMath::IsFinite(Xz[I+1])&&S47OpenLand::InRim(Xz[I],Xz[I+1])){Marks.Add(FVector2D(Xz[I],Xz[I+1]));const int32 K=I/2;MarkNights.Add(Nn.IsValidIndex(K)&&FMath::IsFinite(Nn[K])?int32(FMath::Clamp(Nn[K],0.,9999.)):0);}
 }
 for(const auto& V:S47J::Arr(Saved,TEXT("fixes")))
 {
  if(!V||V->Type!=EJson::Object)continue;FBearing B;
  if(ReadFix(V->AsObject(),B)&&Fixes.Num()<MaxFixes){Fixes.Add(B);if(!B.bCar)LastFixDay=FMath::Max(LastFixDay,B.Day);}
 }
 bXCircled|=HasNote(NoteCrosstalk); // FELT-0212
 // LOOP-SLIP-IN-PACKET-20261113: a discrepancy's bearing waiting for its packet (an older save has none: its slip is on the printer)
 Held.Reset();
 for(const auto& V:S47J::Arr(Saved,TEXT("held")))
 {
  if(!V||V->Type!=EJson::Object||Held.Num()>=MaxHeld)continue;const auto O=V->AsObject();FHeldFix H;
  const auto Fix=S47J::Obj(O,TEXT("fix"));H.Info.Job=S47J::Str(O,TEXT("job")).Left(64);
  if(H.Info.Job.IsEmpty()||!Fix.IsValid()||!ReadFix(Fix,H.B)||H.B.bCar)continue;
  H.Info.Branches=FMath::Clamp(S47J::Int(O,TEXT("branches")),0,27);H.Info.Steps=FMath::Clamp(S47J::Int(O,TEXT("steps")),0,2);H.Info.Why=uint8(FMath::Clamp(S47J::Int(O,TEXT("why")),0,7));
  H.Info.bExtra=S47J::Bool(O,TEXT("extra"));H.Info.bSame=S47J::Bool(O,TEXT("same"));H.Info.bOwnMarks=S47J::Bool(O,TEXT("own"));
  const TArray<double> Mk=S47J::Nums(O,TEXT("marks"));
  if(H.Info.bOwnMarks&&Mk.Num()==2&&FMath::IsFinite(Mk[0])&&FMath::IsFinite(Mk[1])&&Mk[0]>=0&&Mk[1]>Mk[0]&&Mk[1]<=18){H.Info.MarkIn=Mk[0];H.Info.MarkOut=Mk[1];}else H.Info.bOwnMarks=false;
  Held.Add(H);LastFixDay=FMath::Max(LastFixDay,H.B.Day);
 }
 if(!M||!IsValid(M->Web.Get()))return;
 // A new Freeform session on the same E level also needs fresh weak callback guards.
 if(Scene.Get()!=M->Web.Get()){bBuilt=false;Built.Reset();}
 else if(S47CountyPlaces::Active(M))bBuilt=false;
 Scene=M->Web;Build();
}
void FS47Places::Stop()
{
 Life.Reset();
}
S47J::FObj FS47Places::Save() const
{
 auto O=S47J::New();
 if(!HeardOf.IsEmpty()){TArray<FString> H=HeardOf.Array();H.Sort();S47J::Set(O,TEXT("heard"),H);}
 if(!Fixes.IsEmpty())
 {
  TArray<TSharedPtr<FJsonValue>> List;
  for(const FBearing& B:Fixes)List.Add(MakeShared<FJsonValueObject>(WriteFix(B)));
  O->SetArrayField(TEXT("fixes"),List);
 }
 if(!Held.IsEmpty())
 {
  // LOOP-SLIP-IN-PACKET-20261113 (optional; an older build ignores it)
  TArray<TSharedPtr<FJsonValue>> List;
  for(const FHeldFix& H:Held)
  {
   auto X=S47J::New();S47J::Set(X,TEXT("job"),H.Info.Job);X->SetObjectField(TEXT("fix"),WriteFix(H.B));S47J::Set(X,TEXT("branches"),H.Info.Branches);
   if(H.Info.Steps>0)S47J::Set(X,TEXT("steps"),H.Info.Steps);
   if(H.Info.Why)S47J::Set(X,TEXT("why"),int32(H.Info.Why));
   if(H.Info.bExtra)S47J::Set(X,TEXT("extra"),true);
   if(H.Info.bSame)S47J::Set(X,TEXT("same"),true);
   if(H.Info.bOwnMarks){S47J::Set(X,TEXT("own"),true);S47J::Set(X,TEXT("marks"),TArray<double>{H.Info.MarkIn,H.Info.MarkOut});}
   List.Add(MakeShared<FJsonValueObject>(X));
  }
  O->SetArrayField(TEXT("held"),List);
 }
 if(bWideSaid)S47J::Set(O,TEXT("wideSaid"),true); // PLAYTEST-20261115
 if(MissCount>0)S47J::Set(O,TEXT("misses"),MissCount); // PHOTO-LOOP-20261122 (optional)
 if(bXCircled)S47J::Set(O,TEXT("xcircled"),true); // FELT-0212 (optional)
 if(!DeafJob.IsEmpty()){auto D=S47J::New();S47J::Set(D,TEXT("job"),DeafJob);S47J::Set(D,TEXT("branch"),DeafBranch);S47J::Set(D,TEXT("az"),FMath::RoundToDouble(DeafAz));O->SetObjectField(TEXT("deaf"),D);} // LOOP-ARRAYPULLS-20261124 (optional)
 if(DeafWeek>0)S47J::Set(O,TEXT("deafWeek"),DeafWeek);
 if(!Reads.IsEmpty()){TArray<double> Rn,Rx,Rf;EncodeReads(Reads,Rn,Rx,Rf);S47J::Set(O,TEXT("rdN"),Rn);S47J::Set(O,TEXT("rdXZ"),Rx);S47J::Set(O,TEXT("rdF"),Rf);} // N-78 (optional)
 if(PencilNight>0){S47J::Set(O,TEXT("preadN"),PencilNight);S47J::Set(O,TEXT("preadA"),PencilAct);S47J::Set(O,TEXT("preadP"),PencilPlace);} // N-67 (optional)
 if(!Marks.IsEmpty()){TArray<double> Xz;for(const FVector2D& Mk:Marks){Xz.Add(FMath::RoundToDouble(Mk.X*10)/10);Xz.Add(FMath::RoundToDouble(Mk.Y*10)/10);}S47J::Set(O,TEXT("marks"),Xz);
  bool bAny=false;TArray<double> Nn;for(int32 I=0;I<Marks.Num();++I){const int32 N=MarkNights.IsValidIndex(I)?MarkNights[I]:0;bAny|=N>0;Nn.Add(N);}
  if(bAny)S47J::Set(O,TEXT("marksN"),Nn);} // N-67 (optional)
 return O;
}
bool FS47Places::ToggleMark(double X,double Z,double Within,bool bAuto)
{
 if(!FMath::IsFinite(X)||!FMath::IsFinite(Z)||!S47OpenLand::InRim(X,Z))return false;
 // On one already there: rubbed out. Otherwise a new one, the last number.
 int32 Near=INDEX_NONE;double Best=FMath::Max(1.,Within);
 for(int32 I=0;I<Marks.Num();++I){const double D=FVector2D::Distance(Marks[I],FVector2D(X,Z));if(D<=Best){Best=D;Near=I;}}
 if(Near!=INDEX_NONE){Marks.RemoveAt(Near);if(MarkNights.IsValidIndex(Near))MarkNights.RemoveAt(Near);UE_LOG(LogTemp,Display,TEXT("S47: map mark rubbed out at %.0f %.0f, %d left"),X,Z,Marks.Num());}
 else
 {
  if(Marks.Num()>=MaxMarks)return false;
  Marks.Add(FVector2D(X,Z));MarkNights.Add(MarkNightFor(bAuto,M&&M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):0)); // N-67
  UE_LOG(LogTemp,Display,TEXT("S47: map mark %d at %.0f %.0f"),Marks.Num(),X,Z);
 }
 if(M)M->RequestAutosave();
 return true;
}
void FS47Places::EncodeReads(const TArray<FRead>& R,TArray<double>& N,TArray<double>& Xz,TArray<double>& F)
{
 for(const FRead& X:R){N.Add(X.Night);Xz.Add(FMath::RoundToDouble(X.At.X*10)/10);Xz.Add(FMath::RoundToDouble(X.At.Y*10)/10);F.Add((X.bVisited?1:0)|(X.bOwn?2:0));}
}
void FS47Places::DecodeReads(const TArray<double>& N,const TArray<double>& Xz,const TArray<double>& F,TArray<FRead>& Out)
{
 Out.Reset();
 for(int32 I=0;I<N.Num()&&2*I+1<Xz.Num()&&Out.Num()<MaxReads;++I)
 {
  if(!FMath::IsFinite(N[I])||!FMath::IsFinite(Xz[2*I])||!FMath::IsFinite(Xz[2*I+1])||N[I]<1)continue;
  FRead R;R.Night=int32(FMath::Clamp(N[I],1.,9999.));R.At=FVector2D(Xz[2*I],Xz[2*I+1]);
  const int32 Fl=F.IsValidIndex(I)&&FMath::IsFinite(F[I])?int32(F[I]):0;R.bVisited=(Fl&1)!=0;R.bOwn=(Fl&2)!=0;Out.Add(R);
 }
}
bool FS47Places::NoteRead(int32 Night,const FVector2D& At,bool bOwn)
{
 if(Night<1||!FMath::IsFinite(At.X)||!FMath::IsFinite(At.Y))return false;
 for(const FRead& R:Reads)if(R.Night==Night&&R.bOwn==bOwn)return false;
 FRead R;R.Night=Night;R.At=At;R.bOwn=bOwn;
 if(!bOwn&&SeenNight==Night&&FVector2D::Distance(SeenAt,At)<1.)R.bVisited=true; // N-78: the visit came before the read was noted
 if(Reads.Num()>=MaxReads)Reads.RemoveAt(0);
 Reads.Add(R);
 if(M)M->RequestAutosave();
 return true;
}
void FS47Places::MarkDots(TArray<FS47MapNote>& Notes,int32 Night,double Hour) const
{
 for(const FRead& R:Reads)
 {
  if(!DotShown(R.Night,Night,Hour))continue;
  if(R.bOwn){FS47MapNote N;N.X=R.At.X;N.Z=R.At.Y;N.N=0;N.bRead=true;Notes.Add(N);continue;}
  for(FS47MapNote& N:Notes)if(N.N>0&&Marks.IsValidIndex(N.N-1)&&FVector2D::Distance(Marks[N.N-1],R.At)<1.)N.bRead=true;
 }
}
void FS47Places::StepReads(double Dt)
{
 // N-78: once a second, from 19:00, the player within VisitM of a mark of tonight that is (or is to be) read: remembered as a visit, so one made before the read was noted counts
 ReadsIn-=Dt;if(ReadsIn>0||!M||!M->Freeform||!S47Crosstalk::MapDotOn())return;ReadsIn=1.;
 const double Clock=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(FS47Happenings::NightHour(Clock)<19.)return;
 double Px=0,Pz=0,Hd=0;FString Area;bool bWheel=false;
 if(!S47FieldMap::Me(M,Px,Pz,Hd,Area,bWheel))return;
 const FVector2D Me(Px,Pz);
 for(FRead& R:Reads)
 {
  if(R.bOwn||R.bVisited||R.Night!=Night)continue;
  if(FVector2D::Distance(Me,R.At)<=VisitM){R.bVisited=true;UE_LOG(LogTemp,Display,TEXT("S47: crosstalk: the player came within %.0f m of a read mark (night %d)"),VisitM,Night);M->RequestAutosave();}
 }
 // a mark not yet read tonight: a visit before the read is noted is kept (Seen), applied by NoteRead
 FVector2D Newest;int32 MarkNight=0;
 if(LatestPencil(Newest,MarkNight)&&FVector2D::Distance(Me,Newest)<=VisitM){SeenNight=Night;SeenAt=Newest;}
}
bool FS47Places::LatestPencil(FVector2D& At,int32& Night) const
{
 for(int32 I=Marks.Num()-1;I>=0;--I)if(MarkNights.IsValidIndex(I)&&MarkNights[I]>0){At=Marks[I];Night=MarkNights[I];return true;}
 return false;
}
int32 FS47Places::NearestMark(double X,double Z) const
{
 int32 Near=INDEX_NONE;double Best=TNumericLimits<double>::Max();
 for(int32 I=0;I<Marks.Num();++I){const double D=FVector2D::Distance(Marks[I],FVector2D(X,Z));if(D<Best){Best=D;Near=I;}}
 return Near;
}
bool FS47Places::MoveMark(int32 Index,FVector2D Road)
{
 if(!Marks.IsValidIndex(Index)||!FMath::IsFinite(Road.X)||!FMath::IsFinite(Road.Y)||!S47OpenLand::InRim(Road.X,Road.Y))return false;
 for(FRead& R:Reads)if(!R.bOwn&&FVector2D::Distance(R.At,Marks[Index])<1.)R.At=Road; // N-78: the dot follows the mark that moved
 Marks[Index]=Road;if(MarkNights.IsValidIndex(Index))MarkNights[Index]=0; // N-67: a mark carried off is no longer the player's hand
 UE_LOG(LogTemp,Display,TEXT("S47: map mark %d moved to %.0f %.0f"),Index+1,Road.X,Road.Y);
 if(M)M->RequestAutosave();
 return true;
}
void FS47Places::Hear(const FString& Id)
{
 if(!S47CountyPlaces::Definition(M,Id)||HeardOf.Contains(Id))return;
 HeardOf.Add(Id);if(M)M->RequestAutosave();
 UE_LOG(LogTemp,Display,TEXT("S47: heard about %s: on the map with a question mark"),*Id);
}
FString FS47Places::NextUnknown(int32 Salt) const
{
 TArray<FString> Left;
 const bool County=S47CountyPlaces::Active(M);
 for(const FDef& D:Defs())
  if(!AtSaro(D.Id)&&!bHasFound(D.Id)&&!HeardOf.Contains(D.Id)&&
    (!County||Built.ContainsByPredicate([&D](const FBuilt& B){return B.Id==D.Id;})))Left.Add(D.Id);
 if(Left.IsEmpty())return FString();
 const int32 Seed=M&&M->Freeform?M->Freeform->Seed():47;
 return Left[int32(FS47NightRhythm::Roll(Seed,Salt,0x504c4143u)*Left.Num())%Left.Num()];
}
FString FS47Places::ArcPlace(int32 Seed)
{
 // D45-20261110 (D45-26): the windmill while it stands on the land; else one with a survey tag, by the seed (Saucer Rock has none).
 TArray<FString> Fit;
 for(const FDef& D:Defs())
 {
  const FString Id=D.Id;
  if(AtSaro(Id)||Id==TEXT("cairn")||Id==TEXT("saucer_rock")||!S47OpenLand::InRim(D.X,D.Z,60))continue;
  if(Id==TEXT("windmill"))return Id;
  Fit.Add(Id);
 }
 if(Fit.IsEmpty())return FString();
 return Fit[int32(FS47NightRhythm::Roll(Seed,1,0x41524350u)*Fit.Num())%Fit.Num()];
}
double FS47Places::ArcBearing(int32 Seed,double FromX,double FromZ,double ToX,double ToZ,double Spread)
{
 const double Most=FMath::Max(0.,.45*Spread);
 const double Off=FMath::Clamp((double(FS47NightRhythm::Roll(Seed,1,0x41524342u))-.5)*10.,-Most,Most);
 return Whole(AzimuthOf(FromX,FromZ,ToX,ToZ)+Off);
}
bool FS47Places::Spot(const FString& Id,double& OutX,double& OutZ) const
{
 const bool County=S47CountyPlaces::Active(M);
 const FString Key=County?S47CountyPlaces::Key(Id):Id;
 const FBuilt* B=Built.FindByPredicate([&](const FBuilt& X){return X.Id==Key;});
 if(B){OutX=B->X;OutZ=B->Z;return true;}
 if(County&&S47CountyPlaces::Mapped(Key))return false;
 const FDef* D=Def(Id);if(!D)return false;OutX=D->X;OutZ=D->Z;return true;
}
bool FS47Places::Stand(const FString& Id,FVector& OutWorld,bool& bOutSeated) const
{
 // D48-20261110: where a built place stands with its ground (Seat), for what else is drawn there (FS47Balloon).
 const bool County=S47CountyPlaces::Active(M);
 const FString Key=County?S47CountyPlaces::Key(Id):Id;
 const FBuilt* B=Built.FindByPredicate([&](const FBuilt& X){return X.Id==Key;});if(!B)return false;
 if(County&&S47CountyPlaces::Mapped(Key))
 {
  OutWorld=S47OpenLand::FromRoad(TEXT("saro"),B->X,B->Z);
  OutWorld.Y=B->Y;bOutSeated=B->bSeated;return true;
 }
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 if(InOldHouse(B->Id)){OutWorld=S47OpenLand::FromRoad(TEXT("saro"),B->X,B->Z);OutWorld.Y=B->Y;bOutSeated=B->bSeated;return true;} // T16-17: the land's metres on SARO's ground
 OutWorld=B->Id==Motel?FVector(B->X,B->Y,B->Z):FVector(Road.X+B->X,B->Y,Road.Z+B->Z);bOutSeated=B->bSeated;return true;
}
FVector2D FS47Places::MotelDesk()
{
 // PT-D74-MOTEL-20261115: the office door (main.ts officeDoor, -41.1 and 24.1 in the court's frame; the reception floor ends at its
 // threshold, x -43.7) is in V2's front wall (x -43.5). The bell is on that wall, on the walk's side, a step south of the door.
 const S47Geo::FAt& At=S47Geo::MOTEL_AT();
 return FVector2D(-40.9+At.X,24.1+At.Z+.95);
}
FString FS47Places::MotelLabel(bool bPaid,int32 Price)
{
 return bPaid?FString(TEXT("Sierra Motor Court office / back to your room")):FString::Printf(TEXT("Sierra Motor Court office / ring for a room, $%d"),Price);
}
bool FS47Places::MillHead(double& OutAz,bool& bOutTraces) const
{
 // LAND-PLACES-WINDMILL-20261114: the compass way the windmill's wheel faces (north as it was built; the bearing from SARO on the
 // first days), and whether the first days' traces show now.
 const FBuilt* B=Built.FindByPredicate([](const FBuilt& X){return X.Id==TEXT("windmill");});
 OutAz=B?B->HeadAz:0.;bOutTraces=B&&B->TraceFrom>=0&&B->bTraceOn;
 return B!=nullptr;
}
bool FS47Places::Build()
{
 if(bBuilt)return true;
 if(!M||!IsValid(M->Web.Get())||!IsValid(M->Inter))return false;
 const int32 RoadRoot=M->Web->Handle(TEXT("world.legs.road.area.group")),SaroRoot=M->Web->Handle(TEXT("ext.group"));if(RoadRoot<0||SaroRoot<0)return false;
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));if(!Base)return false;
 if(S47CountyPlaces::Active(M))
 {
  // E is a single rebased SARO leg. Keep Spot in the same road sheet as
  // S47FieldMap::Me, and Stand in the actual game world, including altitude.
  ULevel* Level=M->Web->GetWorld()->PersistentLevel;
  if(!Level)return false;
  TArray<FBuilt> Ready;
  for(const auto& Site:S47CountyPlaces::Sites)
  {
   const FString Prefix=FString(TEXT("S47County."))+Site.Site+TEXT(".");
   const FName AnchorTag(*(Prefix+TEXT("Anchor"))),PartTag(*(Prefix+Site.Part));
   ATargetPoint* Anchor=nullptr;
   UStaticMeshComponent* Part=nullptr;
   for(AActor* A:Level->Actors)
   {
    if(!IsValid(A))continue;
    if(A->ActorHasTag(AnchorTag))
    {
     if(Anchor||!A->IsA<ATargetPoint>())return false;
     Anchor=CastChecked<ATargetPoint>(A);
    }
    if(A->ActorHasTag(PartTag))
    {
     auto* Mesh=Cast<AStaticMeshActor>(A);
     if(Part||!Mesh||!Mesh->GetStaticMeshComponent())return false;
     Part=Mesh->GetStaticMeshComponent();
    }
   }
   if(!Anchor||!Anchor->GetRootComponent()||!Anchor->GetActorTransform().IsValid()||
      !IsValid(Part)||!Part->IsRegistered()||!Part->GetStaticMesh()||!Part->IsQueryCollisionEnabled()||
      !Part->IsVisible()||Part->GetOwner()->IsHidden()||Part->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block)return false;
   const FString Prior=M->Web->UsableAt(Part);
   if(!Prior.IsEmpty()&&Prior!=UseId(Site.Id))return false;
   const FVector At=S47Three::ToThree(Anchor->GetActorLocation());
   FBuilt B;B.Id=Site.Id;B.Y=At.Y;B.bSeated=true;B.Parts.Add(Part);B.Local.Add(FVector::ZeroVector);
   if(!S47CountyPlaces::Definition(M,B.Id)||!S47OpenLand::RoadOf(TEXT("saro"),At.X,At.Z,B.X,B.Z))return false;
   Ready.Add(MoveTemp(B));
  }
  // No partial bindings if an owner was lost or duplicated in the editor.
  // Reusing a Web keeps generated components, but each Begin needs new callbacks.
  for(FBuilt& Entry:Ready)
  {
   FBuilt* Old=Built.FindByPredicate([&Entry](const FBuilt& Prior){return Prior.Id==Entry.Id;});
   if(Old){if(Old->Parts.IsEmpty())return false;Old->Parts[0]=Entry.Parts[0];Old->X=Entry.X;Old->Y=Entry.Y;Old->Z=Entry.Z;}
   else Built.Add(MoveTemp(Entry));
  }
  const TWeakPtr<uint8> Guard=Life;
  for(const FBuilt& B:Built)
  {
   const FString Id=B.Id;
   if(!S47CountyPlaces::Mapped(Id))continue;
   FS47Interactable I;I.Id=UseId(Id);I.Range=3.;
   I.Label=[this,Guard,Id]{
    if(!Guard.IsValid()||!S47CountyPlaces::Active(M))return FString();
    return FString::Printf(TEXT("%s / look closer"),S47CountyPlaces::Definition(M,Id)->Title);
   };
   I.Examine=I.Label;
   I.Use=[this,Guard,Id]{if(Guard.IsValid()&&S47CountyPlaces::Active(M))Use(Id);};
   M->Inter->Add(I);
   M->Web->MarkBakedUsable(B.Parts[0].Get(),I.Id);
   UE_LOG(LogTemp,Display,TEXT("S47 County place %s anchored at sheet %.2f %.2f height %.2f"),*Id,B.X,B.Z,B.Y);
  }
 }
 const bool County=S47CountyPlaces::Active(M);
 const TWeakPtr<uint8> Guard=Life;
 for(const FDef& D:Defs())
 {
  FBuilt* Prior=County?Built.FindByPredicate([&D](const FBuilt& Entry){return Entry.Id==D.Id;}):nullptr;
  const bool bMapped=Prior&&S47CountyPlaces::Mapped(D.Id);
  FBuilt B;
  if(Prior)B=*Prior;
  else {B.Id=D.Id;B.X=D.X;B.Z=D.Z;}
  const bool bMotel=FString(D.Id)==Motel,bSaro=AtSaro(D.Id);
  // T16-17 (→ M1): the old house's two stand inside it, where the table says (Defs), on SARO's ground: neither branch below
  if(bMotel)
  {
   const FVector2D At=MotelDesk(); // PT-D74-MOTEL-20261115: the office's night bell, not a post on the lot
   B.X=At.X;B.Z=At.Y;
  }
  else if(D.Id==FString(TEXT("kitchen"))&&S47FarmHouseV2::Has()&&S47FarmHouseV2::FurnitureHere())
  {
   // ALDERETE-V2-20261119: in V2 the plan's point is in the living room, by the stair's foot; the tally book lies on the kitchen table.
   const FVector T=S47FarmHouseV2::KitchenTable();B.X=T.X;B.Z=T.Z;
  }
  else if(!Prior&&!InOldHouse(D.Id))
  {
   // Off the slope and out of the sites, as near the planned spot as the land allows.
   bool bClear=false;
   for(double R=0;R<=260&&!bClear;R+=26)for(int32 I=0;I<(R>0?8:1)&&!bClear;++I)
   {
    const double X=D.X+FMath::Cos(I*UE_DOUBLE_PI/4)*R,Z=D.Z+FMath::Sin(I*UE_DOUBLE_PI/4)*R;
    if(!S47OpenLand::InRim(X,Z,20)||S47OpenLand::InSaroCore(X,Z,15)||S47OpenLand::InStationCore(X,Z,15)||FMath::Abs(X)<16||S47Relief::HillStops(X,Z,5))continue;
    B.X=X;B.Z=Z;bClear=true;
   }
   UE_LOG(LogTemp,Display,TEXT("S47: place %s stands at road %.0f %.0f%s"),D.Id,B.X,B.Z,bClear?TEXT(""):TEXT(" (no clear ground found: as planned)"));
  }
  bool bFirst=!Prior;FS47Obj RigObj;
  if(Prior&&B.RigFrom>=0)if(auto* Old=M->Inter->Get(RigUseId(D.Id)))RigObj=Old->Object;
  TArray<FPart> Shapes;
  if(!Prior)Shapes=PartsOf(D.Kind);
  // D48-20261110: on the first days the windmill shows what was done to it, its head turned toward the bearing from SARO
  // On E the baked mast is part zero. Reserve the traces before the rig even on a late
  // load, since a subsequent new game can reuse this Web. Step gates them by day.
  if((!Prior||(bMapped&&B.TraceFrom<0))&&M->Freeform&&Traced(D.Id,M->Freeform->Seed(),bMapped?1:M->Freeform->Day()))
  {
   double Sx=0,Sz=0;SaroRoad(Sx,Sz);
   B.HeadAz=ArcBearing(M->Freeform->Seed(),Sx,Sz,B.X,B.Z,SpreadFor(0));
   B.TraceFrom=B.Parts.Num()+MillTraces(Shapes,B.HeadAz);
  }
  // LAND-PLACES-WINDMILL-20261114: the model (S47LandWindmill) stands in for the windmill's eight basic shapes and the first days'
  // wire and plate of bare ground (the model has its own wire, and trampled ground under it always) while its assets are in the build. The shapes are still built (the place's handle, its node and the order of its parts are
  // what the rest goes by) and are hidden, with nothing left to point at where nothing is drawn; without the assets they show as ever.
  // FIELD-SOURCES-20261114 trinn 2: the transmitter's rig, after every other part (hidden until it stands there)
  const int32 RigAt=Shapes.Num();
  if((RigAt>0||(bMapped&&B.RigFrom<0))&&RigFits(D.Id))Shapes.Append(RigParts());
  const bool bMillModel=!bMapped&&FString(D.Id)==TEXT("windmill")&&S47LandWindmill::Available();
  // LAND-PLACES-LINESHACK-20261114: the same for the line shack's four shapes (S47LandLineShack draws the model and tells
  // S47LandPlaceFixes its box and window, so the lamp, the lights and the walk boxes go by it)
  const bool bShackModel=!bMapped&&FString(D.Id)==TEXT("shack")&&S47LandLineShack::Available();
  const bool bMineModel=!bMapped&&FString(D.Id)==TEXT("mine")&&S47LandMine::Available();   // LAND-PLACES-MINE-20261114: the mine's seven shapes, the same way
  const bool bCairnModel=FString(D.Id)==TEXT("cairn")&&S47LandCairn::Available();   // LAND-PLACES-CAIRN-20261114: the cairn's four shapes, the same way (the model follows its drift)
  for(int32 Index=0;Index<Shapes.Num();++Index)
  {
   const FPart& P=Shapes[Index];
   const bool bRig=Index>=RigAt;
   if(!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(P.Mesh))))continue;
   auto* Mesh=LoadObject<UStaticMesh>(nullptr,P.Mesh);if(!Mesh)continue;
   const FString Name=FString::Printf(TEXT("S47Place_%s_%d"),D.Id,B.Parts.Num());
   auto* C=NewObject<UStaticMeshComponent>(M->Web.Get(),*Name);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());C->SetStaticMesh(Mesh);C->SetCastShadow(true);
   if(P.Colour!=0)
   {
    auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web.Get());Mat->SetVectorParameterValue(TEXT("Color"),Tone(P.Colour));Mat->SetScalarParameterValue(TEXT("Roughness"),.92f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);C->SetMaterial(0,Mat);
   }
   // The cow's own meshes are metres already, in Unreal's terms; basic shapes are a metre to a side.
   C->SetWorldScale3D(FVector(P.Size.X,P.Size.Z,P.Size.Y));
   // The cow is on her side about her own length, which in those meshes is the y axis.
   C->SetWorldRotation(FString(D.Kind)==TEXT("cow")?FRotator(P.Roll,P.Yaw,0):FRotator(0,P.Yaw,P.Roll));
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->RegisterComponent();
   if(bFirst)
   {
    C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
    B.Hit=M->Web->ObjAt(M->Web->AdoptNode(C,bSaro?SaroRoot:RoadRoot,UseId(D.Id)));bFirst=false;
   }
   else if(FString(D.Kind)!=TEXT("cow"))
   {
    // The whole thing can be pointed at, not just its first leg.
    C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
    const FS47Obj More=M->Web->ObjAt(M->Web->AdoptNode(C,(bMapped||bSaro)?SaroRoot:RoadRoot,Name));if(More)M->Web->MarkUsable(More.I,bRig?RigUseId(D.Id):UseId(D.Id));
    if(bRig&&More&&!RigObj)RigObj=More; // trinn 2: the rig's own thing to use
   }
   if(!bRig&&((bMillModel&&(Index<8||(B.TraceFrom>=0&&Index>=B.TraceFrom&&Index<B.TraceFrom+5)))||bShackModel)){C->SetHiddenInGame(true);C->SetCastShadow(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
   if(!bRig&&bMineModel){C->SetHiddenInGame(true);C->SetCastShadow(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
   if(!bRig&&bCairnModel){C->SetHiddenInGame(true);C->SetCastShadow(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
   if(bMotel&&Index==0){C->SetHiddenInGame(true);C->SetCastShadow(false);} // PT-D74-MOTEL-20261115: the bell's reach, not drawn
   if(bRig){C->SetVisibility(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);if(B.RigFrom<0)B.RigFrom=B.Parts.Num();} // trinn 2
   B.Parts.Add(C);B.Local.Add(P.At);
  }
  if(bCairnModel){UE_LOG(LogTemp,Display,TEXT("S47: place cairn: its basic shapes are hidden, the model stands there (S47LandCairn)"));}
  if(bMineModel){UE_LOG(LogTemp,Display,TEXT("S47: place mine: its basic shapes are hidden, the model stands there (S47LandMine)"));}
  if(bMillModel){UE_LOG(LogTemp,Display,TEXT("S47: place windmill: its basic shapes are hidden, the model stands there (S47LandWindmill)"));}
  if(bShackModel){UE_LOG(LogTemp,Display,TEXT("S47: place shack: its basic shapes are hidden, the model stands there (S47LandLineShack)"));}
  if(B.Hit)
  {
   const FString Id=D.Id;
   FS47Interactable I;I.Id=UseId(D.Id);I.Object=B.Hit;I.Range=bSaro?2.6:6;
   // D48-20261110 (D46-18): the windmill on the first days says what to do, and is reached from well off (the whole wheel and tower and
   // the ground round it are the target)
   const bool bMill=Id==TEXT("windmill");if(bMill)I.Range=14;
   I.Label=[this,Guard,Id,bMill]{
    if(!Guard.IsValid())return FString();
    if(bMill&&M&&M->Freeform&&Traced(Id,M->Freeform->Seed(),M->Freeform->Day())&&!bHasFound(Id))return FString(TEXT("Look at the windmill"));
    if(Id==Motel&&M&&M->Freeform){auto* F=M->Freeform.Get();return MotelLabel(F->MotelNight&&F->MotelNight->RoomPaid(F->Clock()),F->MotelPrice());}
    return FString::Printf(TEXT("%s / look closer"),Def(Id)->Title);};
   I.Use=[this,Guard,Id]{if(Guard.IsValid())Use(Id);};
   I.Examine=I.Label;M->Inter->Add(I);M->Web->MarkUsable(B.Hit.I,I.Id);
  }
  if(RigObj)
  {
   // FIELD-SOURCES-20261114 trinn 2: the rig is used by itself, never through the place's middle some metres off
   const FString Id=D.Id;
   FS47Interactable R;R.Id=RigUseId(D.Id);R.Object=RigObj;R.Range=3;
   R.Label=[this,Guard,Id]{return Guard.IsValid()&&M&&M->Freeform&&M->Freeform->PulseRigAt(Id)?FString(TEXT("The mast and the box in the brush / look closer")):FString();};
   R.Use=[this,Guard,Id]{if(Guard.IsValid())UseRig(Id);};
   R.Examine=R.Label;M->Inter->Add(R);
  }
  if(bMapped)
  {
   Seat(B);
   *Prior=MoveTemp(B);
  }
  else if(!Prior){Seat(B);Built.Add(MoveTemp(B));}
 }
 bBuilt=true;return true;
}
void FS47Places::Seat(FBuilt& B)
{
 if(!M||!IsValid(M->Web.Get()))return;
 if(S47CountyPlaces::Active(M)&&S47CountyPlaces::Mapped(B.Id))
 {
  // Never move the baked hit component. The rig follows the site anchor, the
  // first days' traces follow the actual mast, offset from the old pump anchor.
  const FVector At=S47OpenLand::FromRoad(TEXT("saro"),B.X,B.Z);
  if(B.Parts.IsEmpty()||!B.Parts[0].IsValid())return;
  const FVector Mast=S47Three::ToThree(B.Parts[0]->GetComponentLocation());
  if(B.TraceFrom>=0)B.bTraceOn=M->Freeform&&Traced(B.Id,M->Freeform->Seed(),M->Freeform->Day());
  for(int32 K=1;K<B.Parts.Num();++K)if(auto* C=B.Parts[K].Get())
  {
   const bool Trace=B.TraceFrom>=0&&K>=B.TraceFrom&&(B.RigFrom<0||K<B.RigFrom);
   if(Trace)
   {
    C->SetVisibility(B.bTraceOn);
    C->SetCollisionEnabled(B.bTraceOn?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
   }
   FVector Point=(Trace?FVector(Mast.X,0,Mast.Z):At)+B.Local[K];
   const double Floor=M->Player&&M->Player->LandFloor?M->Player->LandFloor(Point.X,Point.Z):B.Y;
   Point.Y+=FMath::IsFinite(Floor)?Floor:B.Y;
   C->SetWorldLocation(S47Three::ToUE(Point));
  }
  B.bSeated=true;
  return;
 }
 // T16-17 (→ M1): the old house's floor is level and known (S47FarmHouse::PadY); its two things stand on it in SARO's area
 if(InOldHouse(B.Id))
 {
  const FVector OnSaro=S47OpenLand::FromRoad(TEXT("saro"),B.X,B.Z);
  B.Y=S47FarmHouse::PadY();B.bSeated=true;
  for(int32 I=0;I<B.Parts.Num();++I)if(auto* C=B.Parts[I].Get())C->SetWorldLocation(S47Three::ToUE(FVector(OnSaro.X,B.Y,OnSaro.Z)+B.Local[I]));
  return;
 }
 const bool bMotel=B.Id==Motel;
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 const FVector World=bMotel?FVector(B.X,0,B.Z):FVector(Road.X+B.X,0,Road.Z+B.Z);
 double Y=bMotel?S47Legs::SaroFloorAt(B.X,B.Z):Road.Y+S47RoadTerrain::SurfaceY(B.X,B.Z);
 // What the player will really stand on, once they are near enough for it to be measured. Not a line trace: that finds the top
 // of a bush as readily as the ground, and the place then hangs in the air.
 const bool bSameLand=M->Player&&M->Player->Floor&&M->Web->Area()==(bMotel?FString(TEXT("saro")):M->Web->Area())&&(bMotel||M->Web->Area()!=TEXT("saro"));
 if(bSameLand)
 {
  const double Floor=M->Player->Floor(World.X,World.Z);
  if(FMath::IsFinite(Floor)){Y=Floor;B.bSeated=true;}
 }
 B.Y=Y;
 for(int32 I=0;I<B.Parts.Num();++I)if(auto* C=B.Parts[I].Get())
 {
  // FIELD-SOURCES-20261114 trinn 2: the rig stands some metres off the place's middle, each part on its own ground (the player's own
  // floor where it is measured, as above, otherwise the road's surface; not a line trace, which finds the top of a bush)
  double PartY=Y;
  // PT-COWTAG-20261117: the old remains lie ten yards up the fence from the cow, each part on its own ground too (as Reyes's tag is)
  const bool bRemains=B.Id==TEXT("cow")&&FVector2D(B.Local[I].X,B.Local[I].Z).Size()>3.;
  if(((B.RigFrom>=0&&I>=B.RigFrom)||bRemains)&&!bMotel)
  {
   const double Px=World.X+B.Local[I].X,Pz=World.Z+B.Local[I].Z;
   const double Floor=bSameLand?M->Player->Floor(Px,Pz):0.;
   PartY=bSameLand&&FMath::IsFinite(Floor)?Floor:Road.Y+S47RoadTerrain::SurfaceY(B.X+B.Local[I].X,B.Z+B.Local[I].Z);
  }
  C->SetWorldLocation(S47Three::ToUE(FVector(World.X,PartY,World.Z)+B.Local[I]));
 }
}
bool FS47Places::Drifts(const FString& Id){return Id==TEXT("stake")||Id==TEXT("cairn")||Id==TEXT("trough");}
bool FS47Places::PartOf(const FString& Kind,int32 Index,FVector& OutAt,FVector& OutSize){const TArray<FPart> P=PartsOf(Kind);if(!P.IsValidIndex(Index))return false;OutAt=P[Index].At;OutSize=P[Index].Size;return true;} // LAND-PLACES-FIXES-20261114
FVector2D FS47Places::DriftOf(const FString& Id,int32 Seed,int32 Day)
{
 if(!Drifts(Id))return FVector2D::ZeroVector;
 FVector2D Sum=FVector2D::ZeroVector;const uint32 Salt=FCrc::StrCrc32(*Id);
 // Every few days, a few metres. It never wanders far from where it stood.
 for(int32 D=2;D<=Day;++D)if(FS47NightRhythm::Roll(Seed,D,Salt)<.2f)
 {
  const float A=FS47NightRhythm::Roll(Seed,D,Salt+1)*6.2831853f,R=2.f+5.f*FS47NightRhythm::Roll(Seed,D,Salt+2);
  Sum+=FVector2D(FMath::Cos(A),FMath::Sin(A))*double(R);
 }
 return Sum.ClampAxes(-18.,18.);
}
void FS47Places::Step(double Dt)
{
 if(!M||!M->Freeform||!M->Player||!M->Web)return;
 if(!bBuilt&&!Build())return;
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 const bool County=S47CountyPlaces::Active(M);
 for(FBuilt& B:Built)
 {
  if(InOldHouse(B.Id))continue; // T16-17: seated once, never moves
  const bool Mapped=County&&S47CountyPlaces::Mapped(B.Id);
  const FVector World=Mapped&&B.TraceFrom>=0&&B.Parts[0].IsValid()?S47Three::ToThree(B.Parts[0]->GetComponentLocation()):
   Mapped?S47OpenLand::FromRoad(TEXT("saro"),B.X,B.Z):B.Id==Motel?FVector(B.X,0,B.Z):FVector(Road.X+B.X,0,Road.Z+B.Z);
  const double Away=FVector2D(M->Player->Pos.X-World.X,M->Player->Pos.Z-World.Z).Size();
  if(!B.bSeated&&Away<300)Seat(B);
  // D48-20261110 (D46-18): the traces are for the first days; after them the windmill stands as it was. The head stays as it is turned.
  if(B.TraceFrom>=0)
  {
   const bool bOn=M->Freeform->Day()<=2;
   if(bOn!=B.bTraceOn)
   {
    B.bTraceOn=bOn;
    for(int32 I=B.TraceFrom;I<(B.RigFrom>=0?B.RigFrom:B.Parts.Num());++I)if(auto* C=B.Parts[I].Get())
    {
     C->SetVisibility(bOn);
     if(Mapped)C->SetCollisionEnabled(bOn?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    }
   }
   // arriving at the first one: a thought of the player's own, once (not once found: then the record has it)
   if(bOn&&!bMillThought&&Away<40&&!bHasFound(B.Id)&&M->UI)
   {
    bMillThought=true;
    M->UI->Thought(TEXT("Why would anyone tie it to point there?"),5.f);
    UE_LOG(LogTemp,Display,TEXT("S47: windmill: the first day's traces, the player is near"));
   }
  }
  // FIELD-SOURCES-20261114 trinn 2: the transmitter's rig stands here while its cause does (FS47FreeformSession::PulseRigAt)
  if(B.RigFrom>=0)
  {
   const bool bRig=M->Freeform->PulseRigAt(B.Id);
   if(bRig!=B.bRigOn)
   {
    B.bRigOn=bRig;
    for(int32 I=B.RigFrom;I<B.Parts.Num();++I)if(auto* C=B.Parts[I].Get()){C->SetVisibility(bRig);C->SetCollisionEnabled(bRig?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);}
    UE_LOG(LogTemp,Display,TEXT("S47: place %s: the rig %s"),*B.Id,bRig?TEXT("stands there"):TEXT("is gone"));
   }
  }
  // Not while anyone is near enough to see it go.
  if(Drifts(B.Id)&&B.ShiftDay!=M->Freeform->Day()&&Away>200)
  {
   const FVector2D Then=B.Shift,Now=DriftOf(B.Id,M->Freeform->Seed(),M->Freeform->Day());
   B.ShiftDay=M->Freeform->Day();
   if(!Now.Equals(Then,.01))
   {
    B.Shift=Now;B.X+=Now.X-Then.X;B.Z+=Now.Y-Then.Y;B.bSeated=false;
    UE_LOG(LogTemp,Display,TEXT("S47: place %s has shifted %.1f m since it first stood there"),*B.Id,Now.Size());
   }
  }
 }
 StepNeedle(Dt);
 StepSlips(Dt);
 StepMemory(Dt); // FELT-0212 (s47.hive.PlaceMemory)
 StepReads(Dt); // N-78
 StepPatch();
}
void FS47Places::StepSlips(double Dt)
{
 // D45-20261110: a live slip's circle is checked once the player (on foot or at the wheel) stands inside it; NOW ticks it off.
 SlipIn-=Dt;if(SlipIn>0)return;SlipIn=.5;
 double Px=0,Pz=0,Facing=0;FString Area;bool bWheel=false;
 if(!S47FieldMap::Me(M,Px,Pz,Facing,Area,bWheel))return;
 const double Now=M->Freeform->Clock();
 // GEAR-EDGE-20261124: the spotlight lit from the cab reaches into a circle from a fifth farther out than its edge
 const double SpotReach=bWheel&&M->Freeform->TruckLamp&&M->Freeform->TruckLamp->On()?S47GearEdge::Held(M->Freeform.Get(),TEXT("spotlight")):0.;
 for(FBearing& B:Fixes)
 {
  double Cx=0,Cz=0,Cr=0;FS47PlacesLocalEdgeRing(M,B,Cx,Cz,Cr);
  const double Off=FVector2D::Distance(FVector2D(Px,Pz),FVector2D(Cx,Cz));
  if(!B.bCar&&B.bRing&&!B.bVisited&&FS47PlacesLocalCircleOnSheet(B,Now,Checked(B))&&!Followed(B)&&Off<Cr*(1.+SpotReach))
  {
   B.bVisited=true;
   if(B.VisitAt<0)B.VisitAt=Now; // PHOTO-LOOP-20261122: the trip into it starts; judged when it is over (below)
   S47Felt::CircleEntry(M); // FELT-0212 (s47.signal.CircleFelt): the map's paper, the pencil, a tick on the pad, a small start of the view
   // CIRCLE-FEEDBACK-20261127 (TOM-1127-12): what to look for, and Dale's one line on the walkie when he can be heard
   if(S47CircleFeedback::On())
   {
    if(M->UI)M->UI->Toast(S47CircleFeedback::EntryToast(B.Why,Def(B.Target)!=nullptr,Def(B.Target)&&bHasFound(B.Target),Off>=Cr),6);
    if(M->FieldRadio&&M->FieldRadio->HearsDaleNow())M->FieldRadio->Message(S47CircleFeedback::DaleLine());
   }
   else if(M->UI)M->UI->Toast(Off<Cr?TEXT("BEARING SLIP / You are inside the circle on your map. Look around here."):TEXT("BEARING SLIP / The spotlight reaches into the circle on your map. Look around here."),5);
   UE_LOG(LogTemp,Display,TEXT("S47: bearing slip day %d: the player is inside its circle at %.0f %.0f"),B.Day,Px,Pz);
   M->RequestAutosave();
   // PLAYTEST-20261115: a wide circle (no branch mended, or one) starts the one search that may end in WideThought
   // R9A-20261117: or, toward a place not found or heard of, in the plotter's guess on the map (WideSays): once per slip, as this is
   if(B.RingR>=WideRing&&B.bTo&&WideSays(Def(B.Target)&&!AtSaro(B.Target)&&!bHasFound(B.Target)&&!HeardOf.Contains(B.Target),bWideSaid)!=0){WideKey=WideKeyOf(B);WideIn=WideSearch;}
  }
 }
 // PHOTO-LOOP-20261122 (s47.photo.NarrowAfterMiss): a trip into a circle is over once the player is back at SARO, its window has gone by
 // or its slip has gone cold (TripOver); then it is set against what came back (JudgeTrip): a miss, or a find that clears them.
 {
  double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
  const bool bBack=FVector2D::Distance(FVector2D(Px,Pz),FVector2D(SaroX,SaroZ))<S47PhotoLoop::BackAtSaroM;
  for(FBearing& B:Fixes)if(!B.bCar&&B.VisitAt>=0&&!B.bJudged&&TripOver(B,Now,bBack)){B.bJudged=true;JudgeTrip(B,Now);}
 }
 // PLAYTEST-20261115 (Tom: nothing tells him the circle shrinks with a better bearing): searched a while inside a wide circle and never
 // near its place, the player thinks it once. Leaving the circle, or coming near the place, ends the search without a word.
 // R9A-20261117 (review): the search follows its slip by what the slip is (WideKeyOf), never by its place in Fixes, which the
 // truck's lines shift; a slip gone from the list ends it. Not saved: after a Continue mid-search it starts again on entering a circle.
 const int32 WideFix=WideKey.IsEmpty()?INDEX_NONE:Fixes.IndexOfByPredicate([this](const FBearing& X){return WideKeyOf(X)==WideKey;});
 if(WideFix==INDEX_NONE)WideKey.Reset();
 else
 {
  const FBearing& B=Fixes[WideFix];const FVector2D P(Px,Pz);
  double Cx=0,Cz=0,Cr=0;FS47PlacesLocalEdgeRing(M,B,Cx,Cz,Cr); // GEAR-EDGE-20261124: the circle as it is drawn
  if(!B.bRing||FVector2D::Distance(P,FVector2D(Cx,Cz))>=Cr||FVector2D::Distance(P,FVector2D(B.ToX,B.ToZ))<WideNear)WideKey.Reset();
  else if((WideIn-=.5)<=0)
  {
   WideKey.Reset();
   const FString Target=B.Target;const int32 Day=B.Day;const double R=B.RingR;
   const int32 Says=WideSays(Def(Target)&&!AtSaro(Target)&&!bHasFound(Target)&&!HeardOf.Contains(Target),bWideSaid);
   if(Says==1){Hear(Target);if(M->UI)M->UI->Thought(WidePinThought(),5.f);} // R9A-20261117: the plotter's guess, a question mark on the map
   else if(Says==2){bWideSaid=true;if(M->UI)M->UI->Thought(WideThought(),5.f,true);}
   UE_LOG(LogTemp,Display,TEXT("S47: bearing slip day %d: a long search in a wide circle (r%.0f), %s"),Day,R,Says==1?TEXT("its place pencilled on the map"):Says==2?TEXT("thought once"):TEXT("nothing said"));
   M->RequestAutosave();
  }
 }
}
void FS47Places::StepNeedle(double Dt)
{
 if(!M||!M->Player||!M->Freeform)return; // FELT-0212 review: the needle's search reads the player every tenth of a second
 auto& F=*M->Freeform;
 // FELT-0212 (s47.field.Needle): held up, the magnetometer is an instrument (its dial, ticks and the fix: S47NeedleInstrument)
 const bool bDial=S47FieldQuestions::NeedleOn();
 if(!F.HasKit(TEXT("magnetometer"))||(M->World&&M->World->bDriving)||M->ModalOpen()||(bDial&&!S47FieldQuestions::InstrumentsLive(M))){if(bDial)S47NeedleInstrument::Rest(M);return;} // (FELT-0212: with the dial, nothing in INVASION, a cinematic or a held night)
 // What a needle on foot can tell: something off the ordinary, and which way. It says nothing of what.
 const bool County=S47CountyPlaces::Active(M);
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 const FVector Saro=County?S47OpenLand::FromRoad(TEXT("saro"),0.,0.):Road;
 const auto Find=[this,&F,&Road,&Saro,County](S47NeedleInstrument::FTarget& T,bool bCircleOwn)
 {
  const FVector Foot=M->Player->Pos;
  FVector Origin=Road;
  double Best=90;FVector Toward=FVector::ZeroVector;FString What;
  for(const FBuilt& B:Built)
  {
   if(bHasFound(B.Id)||AtSaro(B.Id))continue;
   const FVector Base=County&&S47CountyPlaces::Mapped(B.Id)?Saro:Road;
   const FVector At(Base.X+B.X,Foot.Y,Base.Z+B.Z);const double D=FVector2D(At.X-Foot.X,At.Z-Foot.Z).Size();
   if(D<Best){Best=D;Toward=At;What=B.Id;Origin=Base;}
  }
  if(F.FarmSite&&F.FarmSite->Armed()&&!F.FarmSite->Raked()){const FVector C=F.FarmSite->Centre();const double D=FVector2D(C.X-Foot.X,C.Z-Foot.Z).Size();if(D<Best){Best=D;Toward=C;What=TEXT("marks");Origin=Road;}}
  if(F.Gear)for(const auto& L:F.Gear->Items()){const double D=FVector2D(L.At.X-Foot.X,L.At.Z-Foot.Z).Size();if(D<Best){Best=D;Toward=L.At;What=L.Item;Origin=Road;}}
  // CIRCLE-FEEDBACK-20261127 (TOM-1127-12): inside a live circle not yet done the needle pulls toward what it points at, on its own ramp
  // (FELT-0212: the dial and the fix ask the same of a circle, also with that switch off)
  if(S47CircleFeedback::On()||bCircleOwn)
  {
   double Px=0,Pz=0,Facing=0;FString Area;bool bWheel=false;
   const double Now=F.Clock();
   if(S47FieldMap::Me(M,Px,Pz,Facing,Area,bWheel))for(const FBearing& B:Fixes)
   {
    if(B.bCar||!B.bRing||!B.bTo||B.bResolved||!Live(B,Now)||Followed(B))continue;
    const FString Ref=B.SourceId.IsEmpty()?S47NeedleInstrument::OwnRef(B.Target,B.Day):B.SourceId;
    // FELT-GAPS-20261205 (s47.field.NeedleInCircle): a pencilled circle is ticked within half a second of standing in it (StepSlips,
    // CheckedBy); the needle keeps looking into it until the fix is taken, its cause settled or its place found
    if(const bool bChecked=Checked(B))
    {
     const bool bOpenSwitch=S47FieldQuestions::NeedleInCircleOn()&&S47FieldQuestions::NeedleFixOn(); // (no fix to take: dropped as before)
     bool bUnvisited=true,bDone=true;
     if(bOpenSwitch&&B.bVisited)
     {
      FBearing V=B;V.bVisited=false;bUnvisited=Checked(V);
      bDone=F.FieldPay.Has(Ref,TEXT("needle"))||F.HasFinding((TEXT("needle-fix.")+Ref).Left(80))||S47SlipSettled(M,B)||(Def(B.Target)&&bHasFound(B.Target));
     }
     if(!S47NeedleInstrument::CircleOpen(bChecked,bUnvisited,B.bVisited,bDone,bOpenSwitch))continue;
    }
    double Cx=0,Cz=0,Cr=0;FS47PlacesLocalEdgeRing(M,B,Cx,Cz,Cr);
    if(FVector2D::Distance(FVector2D(Px,Pz),FVector2D(Cx,Cz))>=Cr)continue;
    const double In=FVector2D::Distance(FVector2D(Px,Pz),FVector2D(B.ToX,B.ToZ));
    T.bCircle=true;T.CircleBest=In;T.ToX=B.ToX;T.ToZ=B.ToZ;T.Target=B.Target;T.Day=B.Day;
    T.Ref=Ref;
    // FELT-GAPS-20261205 (s47.field.CountAtSource): a circle without a source of its own: the night's source at its place, if any
    if(B.SourceId.IsEmpty()&&S47FieldQuestions::CountAtSourceOn())T.Src=F.SourceNear(B.ToX,B.ToZ,B.Clock>=0?B.Clock:Now);
    if(S47CircleFeedback::On()){Best=In;Origin=County&&S47CountyPlaces::Mapped(B.Target)?Saro:Road;Toward=FVector(Origin.X+B.ToX,Foot.Y,Origin.Z+B.ToZ);What=TEXT("circle");}
    break;
   }
  }
  T.bAny=!What.IsEmpty();T.Best=Best;T.Toward=Toward;T.What=What;T.AtX=Toward.X-Origin.X;T.AtZ=Toward.Z-Origin.Z;
  T.Wander=FS47StrikeField::NeedleWander();
 };
 if(bDial)S47NeedleInstrument::Step(M,Dt,[&Find](S47NeedleInstrument::FTarget& T){Find(T,true);});
 NeedleIn-=Dt;if(NeedleIn>0)return;NeedleIn=5;
 const FVector Foot=M->Player->Pos;
 S47NeedleInstrument::FTarget Got;Find(Got,false);
 const double Best=Got.Best;const FVector Toward=Got.Toward;const FString What=Got.What;
 // STRIKE-FIELD-20261116: out on Tafoya Flat the needle wanders and won't settle, more in a storm, whatever is near
 if(const double Wander=Got.Wander;Wander>4&&(What.IsEmpty()||Best>20))
 {
  if(M->Audio)M->Audio->Beep(500.f+float(FMath::FRand()*600.),.05f,.04f);
  if(M->UI)M->UI->Toast(FString::Printf(TEXT("NEEDLE / %s"),*S47StrikeField::Words()[9]),3);
  UE_LOG(LogTemp,Display,TEXT("S47: magnetometer: Tafoya Flat, wandering %.0f degrees"),Wander);
  return;
 }
 if(What.IsEmpty()){if(bDial)S47NeedleInstrument::Rose(0);return;}
 const int32 Strength=Best<20?3:Best<50?2:1;
 // FELT-0212: with the dial up its ticks are the sound and the words come only as the pull grows
 if(bDial&&!S47NeedleInstrument::Rose(Strength))return;
 if(M->Audio&&!bDial)M->Audio->Beep(600.f+Strength*220.f,.07f,.05f);
 if(M->UI)M->UI->Toast(FString::Printf(TEXT("NEEDLE / %s, %s."),Strength==3?TEXT("hard over"):Strength==2?TEXT("steady pull"):TEXT("a small lean"),*FS47FreeformObservation::Direction(Foot,Toward)),3);
 UE_LOG(LogTemp,Display,TEXT("S47: magnetometer: %s at %.0f m"),*What,Best);
}
void FS47Places::Panel(const FDef& D,bool bFirst,const FString& Extra)
{
 if(!M||!M->UI||!M->Freeform)return;
 TArray<S47Kit::FW> Rows;
 // R9A-20261117 (review): once the Esperanza mission has said the tally went up (its record), the shack's own words say four
 const bool bTallyUp=FString(D.Id)==TEXT("shack")&&M->Freeform->FindingText(TEXT("esperanza-followup")).Contains(ShackTallyUp());
 Rows.Add(S47Kit::Text(bTallyUp?ShackFinding(true):FString(D.Finding)));
 if(!Extra.IsEmpty())Rows.Add(S47Kit::Text(Extra));
 // TOM-SLIPFINDS-20261117: what the night of a slip left here, with its button, until it is taken
 if(const FSlipFind Find=SlipFindAt(D.Id);Find.Kind!=ESlipFind::None)
 {
  const bool bRecorder=M->Freeform->HasKit(TEXT("field_recorder"));const FString PlaceId=D.Id;
  Rows.Add(S47Kit::Text(Find.Words));
  Rows.Add(S47Kit::Button(SlipFindButton(Find,bRecorder),[this,PlaceId,bRecorder]{if(M->UI)M->UI->Close(true);TakeSlipFind(PlaceId,bRecorder);},true));
 }
 Rows.Add(S47Kit::Small(FoundFooter(D.Id,bFirst))); // D45-20261110: plain words (R9A-20261117: what the find does)
 auto* F=M->Freeform.Get();
 // T16-17 (→ M3/M7): a page of Reyes's notebook left here, when its turn has come (S47PredecessorBook.cpp).
 if(F->Predecessor)F->Predecessor->PlaceRows(D.Id,Rows);
 // ROOM-DECOR-20261106-03 (s47.room.Decor): a poster to take home for a frame at SARO (the back room's, by its window)
 if(F->Decor)F->Decor->PlaceRows(D.Id,Rows);
 const double Next=(FMath::FloorToDouble((F->Clock()-8*3600)/86400.)+1)*86400.+8*3600;
 if(FString(D.Id)==Motel)
 {
  Rows.Add(S47Kit::Small(TEXT("A locked door and a bed. What goes on out on the land, you hear about in the morning. A motel has its own nights.")));
  Rows.Add(S47Kit::Small(TEXT("Nothing is saved at the motel. The game saves again once you are back at SARO.")));
  // MOTEL-SLEEP-20261108: the night's own may wake the player at its hour (S47MotelNight). MOTEL-PAY-20261109: woken early (the big
  // night wakes a room too) and back at the desk, it is the room already paid for tonight, not a second one (FS47MotelNight::TakeRoom).
  const bool bPaid=F->MotelNight&&F->MotelNight->RoomPaid(F->Clock());
  Rows.Add(S47Kit::Button(bPaid?FString(TEXT("Back to your room until morning / paid")):FString::Printf(TEXT("Take a room until morning / $%d"),F->MotelPrice()),[this,F,Next]
  {
   if(M->UI)M->UI->Close(true);
   if(F->MotelNight){F->MotelNight->TakeRoom(Next);return;}
   F->RestAt(Next,FS47FreeformSession::ERest::Motel);
  },true,TAttribute<bool>::CreateLambda([F]{return (F->MotelNight&&F->MotelNight->RoomPaid(F->Clock()))||F->Budget()>=F->MotelPrice();})));
 }
 else if(F->HasKit(TEXT("cot"))&&!InOldHouse(D.Id)) // T16-17: no cot, trip camera or salt in the old house
 {
  Rows.Add(S47Kit::Small(TEXT("The cot is in the truck. Out here, anything close by will wake you.")));
  Rows.Add(S47Kit::Button(TEXT("Put up the cot here until morning"),[this,F,Next]{if(M->UI)M->UI->Close(true);F->RestAt(Next,FS47FreeformSession::ERest::Field);},true));
 }
 if(F->TripCamera&&F->TripCamera->CanSet()&&!AtSaro(D.Id))
 {
  const FString Where=D.Title;
  Rows.Add(S47Kit::Button(TEXT("Leave the trip camera here until morning"),[this,F,Where]{F->TripCamera->SetHere(Where,false);if(M->UI)M->UI->Close(true);}));
 }
 // TRAIL-CAM-20261114: the trail camera, once bought, strapped to a post here facing the way the player looks (S47TrailCamera.h).
 if(F->TrailCamera&&F->TrailCamera->Owned()&&!F->TrailCamera->Out()&&!AtSaro(D.Id))
 {
  const FString Where=D.Title;const FString Why=F->TrailCamera->CannotSet();const TSharedPtr<FS47TrailCamera> Trail=F->TrailCamera;
  Rows.Add(S47Kit::Button(FString::Printf(TEXT("Strap the trail camera to a post here, facing the way you look / %d frames, three nights"),FS47TrailCamera::Roll),[this,Trail,Where]{if(Trail->SetHere(Where)&&M->UI)M->UI->Close(true);},false,Why.IsEmpty(),Why));
 }
 // Salt or range cubes from the Feed & Seed, set out here, and what came to them (TOWN-USE-20261108, S47TownUse).
 if(F->TownUse&&!AtSaro(D.Id))F->TownUse->LureRows(D.Id,Rows);
 M->UI->Open(S47Kit::Shell(M->UI,FString(D.Title).ToUpper(),S47Kit::Col(Rows),760));
}
bool FS47Places::Use(const FString& Id)
{
 const FDef* D=S47CountyPlaces::Definition(M,Id);if(!D||!M||!M->UI||!M->Freeform)return false;auto& F=*M->Freeform;
 if(S47CountyPlaces::Active(M)&&!Built.ContainsByPredicate([&Id](const FBuilt& B){return B.Id==Id;}))return false;
 const FString Key=TEXT("place_")+Id;const bool bFirst=!F.HasFinding(Key);
 if(bFirst)
 {
  FString Page=FString(D->Finding);if(!Page.Contains(TEXT("records")))Page+=TEXT(" This records what is here.");
  // D48-20261110 (D46-18): what the first day shows there, in the record: the new wire, tracks that stop, brush laid flat
  if(Traced(Id,F.Seed(),F.Day()))
  {
   // the finding's own words for where the wheel faces are the turned head's: toward the bearing from SARO
   double Sx=0,Sz=0,Mx=0,Mz=0;SaroRoad(Sx,Sz);
   if(Spot(Id,Mx,Mz))Page.ReplaceInline(TEXT("a little east of north-northeast"),*CompassWord(ArcBearing(F.Seed(),Sx,Sz,Mx,Mz,SpreadFor(0))));
   Page+=TEXT(" Tire tracks come in from the array's side and stop all at once, short of the tower. The brush is laid flat in a ring around it, and the wire on the tail is bright and clean.");
   Page+=MillOlderTracks(); // R9A-20261117 (critic 7): the one quiet hint of who drove out here before
  }
  F.RecordEvidence(Key,Page);
  UE_LOG(LogTemp,Display,TEXT("S47: place found: %s"),*Id);
  M->RequestAutosave();
  // R9A-20261117 (critic 1): found where a live slip pointed: that is what ticks its row, and it says so (TOM-SLIPFINDS-20261117:
  // below, on every look while a slip is live there, with what the night left: ResolveAt)
 }
 FString Extra;
 if(!bFirst&&Drifts(Id)&&!DriftOf(Id,F.Seed(),F.Day()).IsNearlyZero(.5))
 {
  // A second visit: it is the player's own record that says it was somewhere else.
  const FString Moved=FString::Printf(TEXT("%s_moved_d%d"),*Key,F.Day());
  Extra=TEXT("It is not where you noted it. Your record puts it some paces from here, and nothing shows it was dragged.");
  F.RecordEvidence(Moved,FString::Printf(TEXT("Not where I recorded it: %s, some paces off. No drag marks that I can see."),D->Title));
 }
// FIELD-SOURCES-20261114 trinn 2: the rig, while it stands here, is seen from the place (it is used by itself: UseRig)
 if(F.PulseRigAt(Id))Extra+=(Extra.IsEmpty()?FString():TEXT("\n"))+RigNearby();
// BURST-FOLLOW-20261115 (Tom: «ingenting skjer videre»): where the array's burst pointed, until the noon after it, a fresh mark to find.
 if(F.Happenings)
 {
  FString BurstPlace,BurstTitle;double BurstAt=0;int32 BurstNight=0;
  if(F.Happenings->BurstLead(F.Clock(),BurstPlace,BurstTitle,BurstAt,BurstNight)&&BurstPlace==Id)
  {
   double Sx=0,Sz=0,Mx=0,Mz=0;SaroRoad(Sx,Sz);const double Az=Spot(Id,Mx,Mz)?AzimuthOf(Sx,Sz,Mx,Mz):0.;
   const FString Mark=FS47Happenings::BurstMark(Az);
   Extra+=(Extra.IsEmpty()?FString():TEXT("\n"))+Mark;
   if(!F.HasFinding(FS47Happenings::BurstMarkKey(BurstNight))){F.RecordEvidence(FS47Happenings::BurstMarkKey(BurstNight),FString::Printf(TEXT("At %s, where the array's burst pointed: %s"),D->Title,*Mark));F.Happenings->BurstMarkFound(BurstNight,F.Clock());} // MAP-DONE-CIRCLES-20261124
  }
 }
// N1110 (rhythm, item 12): by day, the place may carry the night's one unexplained trace; said once a day, kept once.
 bool bNews=!Extra.IsEmpty();
 // FELT-0212 (s47.hive.PlaceMemory): back here on a later night, something was here after the player; once a night in the record
 // HORROR-MEMORY-20261202 (s47.hive.MemoryGrow): not in the panel; the sign is found with the eyes (StepMemory)
 if(!AtSaro(Id)&&!S47Hive::MemoryGrowOn())
 {
  const int32 Night=FS47FreeformSession::NightOf(F.Clock());
  if(const uint8 Sign=S47Hive::PlaceSign(Id,Night);Sign!=S47Hive::SignNone)
  {
   bNews=true;
   Extra+=(Extra.IsEmpty()?FString():TEXT("\n"))+MemoryLine(Sign);
   const FString MemKey=FString::Printf(TEXT("%s_remembers_n%d"),*Key,Night);
   if(!F.HasFinding(MemKey))F.RecordEvidence(MemKey,FString::Printf(TEXT("%s. At %s, where I was on another night. %s"),*S47Script::PlayerClock(F.Clock()),D->Title,*MemoryLine(Sign)));
  }
 }
 {
  const double Hd=FMath::Fmod(F.Clock(),86400.)/3600.;const FString Trace=DayTrace(Id,F.Seed(),F.Day());
  if(!Trace.IsEmpty()&&Hd>=6.&&Hd<19.)
  {
   bNews=true;
   Extra+=(Extra.IsEmpty()?FString():TEXT("\n"))+Trace;
   F.RecordEvidence(FString::Printf(TEXT("place_trace_d%d"),F.Day()),FString::Printf(TEXT("At %s: %s"),D->Title,*Trace));
  }
 }
 // T16-17 (→ M1): the tally book names two places out on the land, and puts them on the map as the radio's would (a question mark)
 if(Id==TEXT("kitchen"))
 {
  int32 Marked=0;
  for(const TCHAR* Named:{TEXT("tank"),TEXT("shack")})if(!bHasFound(Named)&&!HeardOf.Contains(Named)){Hear(Named);++Marked;}
  if(Marked>0)Extra+=(Extra.IsEmpty()?FString():TEXT("\n"))+FString::Printf(TEXT("The book names %s out on the land. %s pencilled on your map (%s) with a question mark."),Marked==1?TEXT("a place"):TEXT("two places"),Marked==1?TEXT("It is"):TEXT("They are"),*FS47PlacesLocalMapKey());
 }
 // R9A-20261117 (critic 4): the stake's arrow read backwards and the trough's prints point on to a place, put on the map as the book's are
 if(const FString On=PointsOnTo(Id);!On.IsEmpty()&&!bHasFound(On)&&!HeardOf.Contains(On))
 {
  Hear(On);bNews=true;
  Extra+=(Extra.IsEmpty()?FString():TEXT("\n"))+PointsOnLine(Id,FS47PlacesLocalMapKey());
 }
 // T16-17 (→ M1): the back room after something was near the farm in the last two nights (FS47Happenings::StirredNear, the needle's
 // own history), by daylight and once looked at before: the dust says somebody sat there again. A record for the visitors' case
 // (its key ends _daylight_dN: FS47FreeformCases::LineForFinding), kept once a day.
 if(Id==TEXT("backroom")&&!bFirst)
 {
  const double Hd=FMath::Fmod(F.Clock(),86400.)/3600.;double Hx=0,Hz=0;
  if(Hd>=6.&&Hd<19.&&F.Happenings&&Spot(Id,Hx,Hz)&&F.Happenings->StirredNear(Hx,Hz))
  {
   bNews=true;
   Extra+=(Extra.IsEmpty()?FString():TEXT("\n"))+BackRoomAgain();
   F.RecordEvidence(FString::Printf(TEXT("%s_daylight_d%d"),*Key,F.Day()),FString::Printf(TEXT("The back room of the old house, by daylight. %s"),*BackRoomAgain()));
  }
 }
 if(F.HasKit(TEXT("magnetometer")))
 {
  // LOOP-4-20261109 (HELHETLIG_LOKKE step 4): the needle has a history. Where something happened near the place in the last two
  // nights it will not settle, whatever any bearing says; otherwise the place's own reading. The unsettled needle is a record of OUT
  // ON THE LAND, once a day a place (FS47FreeformCases::LineForFinding).
  double Px=0,Pz=0;const bool bStirred=F.Happenings&&Spot(Id,Px,Pz)&&F.Happenings->StirredNear(Px,Pz);
  Extra+=(Extra.IsEmpty()?FString():TEXT("\n"))+TEXT("MAGNETOMETER / ")+NeedleReading(D->Needle,bStirred);bNews|=bStirred;
  F.RecordEvidence(Key+TEXT("_needle"),FString::Printf(TEXT("Magnetometer at %s. %s"),D->Title,D->Needle));
  if(bStirred)F.RecordEvidence(FString::Printf(TEXT("%s_unsettled_d%d"),*Key,F.Day()),FString::Printf(TEXT("Magnetometer at %s: the needle will not settle. It keeps swinging slowly across the heading long after I stand still, the way it does in a magnetic storm."),D->Title));
 }
 // PT-SAUCER-ROCK-20261109: Saucer Rock by the hour, as the nights go (18 to 24 a hint that has another reason, after midnight
 // something far off, after two the sign of a visit): what is there when nothing is happening, kept once a night.
 if(Id==TEXT("saucer_rock"))
 {
  const double Hour=FMath::Fmod(F.Clock(),86400.)/3600.;
  const int32 Tier=SaucerTier(Hour);
  const FString Now=SaucerAt(Tier,F.TownUse&&F.TownUse->HasMap());
  if(!Now.IsEmpty())
  {
   Extra+=(Extra.IsEmpty()?FString():TEXT("\n"))+Now;
   if(Tier==2||Tier==3)F.RecordEvidence(FString::Printf(TEXT("%s_night%d_t%d"),*Key,FS47FreeformSession::NightOf(F.Clock()),Tier),FString::Printf(TEXT("Saucer Rock, after midnight. %s"),*Now));
  }
 }
 // T16-17 (→ M1, "the places are reading stations"): a second look with nothing new says so, and what can change that (Saucer Rock
 // always has its hour to tell)
 // T16-17 (→ M3/M7): a page of Reyes's notebook lying here now is something new (FS47Predecessor::PlaceRows shows it).
 bNews|=F.Predecessor&&F.Predecessor->PlaceNews(Id);
 if(!bFirst&&!bNews&&Id!=Motel&&Id!=TEXT("saucer_rock"))
 {
  // R9A-20261117 (critic 8): in the dark, where a slip points for the next morning's trace, it is the ground that cannot be read yet
  FString When;const int32 TraceDay=TraceSlipDay(Id,F.Seed(),F.Clock(),&When);
  const bool bDark=DarkAtTrace(FMath::Fmod(F.Clock(),86400.)/3600.,TraceDay,TraceDay>0&&F.HasFinding(FString::Printf(TEXT("place_trace_d%d"),TraceDay)));
  Extra+=(Extra.IsEmpty()?FString():TEXT("\n"))+(bDark?TooDark(When):NothingNew(InOldHouse(Id)));
 }
 // TOM-SLIPFINDS-20261117: looked at while a slip points here (after the morning's trace is kept, for a trace slip): the slip is done
 // with, off the map and ticked, and the toast points at what its night left here (the panel's own row and button)
 // (review: a trace slip still waiting says so, the first look's toast as before)
 int32 Waiting=0;
 if(ResolveAt(Id,F.Clock(),&Waiting)>0)M->UI->Toast(ResolvedToast(SlipFindAt(Id)),6);
 else if(Waiting>0){FString When;TraceSlipDay(Id,F.Seed(),F.Clock(),&When);M->UI->Toast(TraceWaitToast(When),6);}
 Panel(*D,bFirst,Extra);return true;
}
FString FS47Places::DayTrace(const FString& Id,int32 Seed,int32 Day)
{
 if(Day<2)return FString();
 TArray<const FDef*> Open;
 for(const FDef& D:Defs())if(FCString::Strcmp(D.Id,TEXT("cairn"))!=0&&FCString::Strcmp(D.Id,TEXT("saucer_rock"))!=0&&!InOldHouse(D.Id))Open.Add(&D); // (T16-17: the house's two are not the land's, and the days' picks stay as they were)
 if(Open.IsEmpty())return FString();
 // ALIEN-AGENDA-20261124: the day's trace closes in on the save's place from 1947: the draw keeps the places nearest it, fewer each day
 // (S47AlienAgenda::TrailKeep; all of them with s47.alien.Agenda 0, as before)
 if(const int32 Keep=S47AlienAgenda::TrailKeep(Open.Num(),Day);Keep<Open.Num())
 {
  const FVector2D At=S47AlienAgenda::TrailAt(S47AlienAgenda::TrailOf(Seed));
  Open.StableSort([&At](const FDef& A,const FDef& B){return FVector2D::DistSquared(FVector2D(A.X,A.Z),At)<FVector2D::DistSquared(FVector2D(B.X,B.Z),At);});
  Open.SetNum(Keep);
 }
 const int32 Pick=int32(FS47NightRhythm::Roll(Seed,Day,0x54524331u)*Open.Num())%Open.Num();
 if(Id!=Open[Pick]->Id)return FString();
 switch((Day+int32(FS47NightRhythm::Roll(Seed,0,0x54524332u)*6.f))%6)
 {
 case 0:return TEXT("A line of bare tracks comes across the dirt here and stops in the open. Nothing leads away from the last one.");
 case 1:return TEXT("A circle of grass about the size of a table has died here, brown and dry to the root. The grass around it is green.");
 case 2:return TEXT("The wire of the fence nearby has been cut clean, both ends bright. There are no marks from pliers on either one.");
 case 3:return TEXT("A dozen birds sit on the rail and the wire, and every one of them faces the same way. They do not turn their heads when you come near.");
 case 4:return TEXT("A patch of sand has been fused glassy in a ring about the size of a plate. It is still smooth, and nothing else near it is burned.");
 default:return TEXT("A cow stands alone on the open ground, facing the station. She does not move when you come near.");
 }
}
FString FS47Places::BackRoomAgain()
{
 return TEXT("Since you were last here the dust has been walked through: from the hall door to the chair and back. The chair is turned a little further toward the window, and there is one more time pencilled on the sill.");
}
FString FS47Places::NothingNew(bool bHouse)
{
 return bHouse?TEXT("Nothing has changed here since you last looked. After a night with something near the farm, look again by daylight.")
  :TEXT("Nothing new here since you last looked. A bearing slip, or a night's trace in daylight, can bring you back.");
}
FString FS47Places::NeedleReading(const FString& Needle,bool bStirred)
{
 if(!bStirred)return Needle;
 return Needle+TEXT(" Then it will not settle. Long after you stand still it keeps swinging, slowly, across the heading, the way it does in a magnetic storm.");
}
int32 FS47Places::SaucerTier(double Hour)
{
 if(!FMath::IsFinite(Hour))return 0;
 Hour=FMath::Fmod(FMath::Fmod(Hour,24.)+24.,24.);
 // Critics, round 8: the cap's "last of the light" from just after sunset (18:27) to 19:30 only; the rest of the evening its own
 // (tier 4); before 18:30 still the day's board.
 return Hour>=19.5?4:Hour>=18.5?1:Hour<2?2:Hour<FS47NightRhythm::EndHour?3:0;
}
FString FS47Places::SaucerAt(int32 Tier,bool bMap)
{
 switch(Tier)
 {
  case 1:return TEXT("The cap keeps the last of the light a while after the land has gone dark. Inside the swept ring the sand is colder to the hand than outside it. Shade, most of the day. That would do it.");
  case 2:return TEXT("Low over the ridge to the west, a light that does not move. Look straight at it and it is not there; look a little aside and it is. It is still there when you turn to go.");
  // (critics, round 8: true on a first visit as on a later one: the tracks one has just made coming in)
  case 3:return TEXT("The sand inside the ring is swept smooth. Behind you, the tracks you made coming in are already gone, and there are no others, going in or coming out.");
  case 4:return TEXT("The wind drops off inside the swept ring, as if the stones stood higher than they do. Out of the wind the sand stays cold to the hand. That would do it.");
  default:return bMap?TEXT("The souvenir man's map has it about right, for once. The board on the post says SAUCER ROCK in house paint, and under it, smaller, NO CAMPING."):TEXT("The board on the post says SAUCER ROCK in house paint, and under it, smaller, NO CAMPING.");
 }
}
void FS47Places::SaroRoad(double& X,double& Z){X=0;Z=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,X,Z);}
double FS47Places::Whole(double Az)
{
 // As S47Happenings' Bearing: whole degrees, and never Story's number (47, 147 ...): a degree on is as good a bearing.
 if(!FMath::IsFinite(Az))return 0;
 int32 D=FMath::RoundToInt(FMath::Fmod(FMath::Fmod(Az,360.)+360.,360.))%360;
 if(FString::FromInt(D).Contains(TEXT("47")))D=(D+1)%360;
 return double(D);
}
FString FS47Places::SlipClock(double Clock)
{
 int32 S=FMath::IsFinite(Clock)?int32(FMath::Fmod(FMath::Max(0.,Clock),86400.)):0;
 FString T;
 for(int32 Try=0;Try<4;++Try)
 {
  T=FString::Printf(TEXT("%02d:%02d"),(S/3600)%24,(S/60)%60);
  if(!T.Contains(TEXT("47"))&&T!=TEXT("08:15")&&T!=TEXT("20:15"))break;
  S+=60;
 }
 return T;
}
double FS47Places::ColdAt(double Clock)
{
 const double Noon=12*3600.;
 return (FMath::FloorToDouble((FMath::Max(0.,Clock)-Noon)/86400.)+1)*86400.+Noon;
}
double FS47Places::Freshness(const FBearing& B,double Now)
{
 if(B.Until<0)return 1;
 if(Now>=B.Until)return 0;
 if(B.Clock<0||B.Until<=B.Clock)return 1;
 return FMath::Clamp((B.Until-Now)/(B.Until-B.Clock),0.,1.);
}
FString FS47Places::SlipLine(const FBearing& B)
{
 // D45-20261110 (Tom: "for rart skrevet"): the direction in plain words, its compass point, and when it runs out; no degree sign.
 const FString Az=FString::Printf(TEXT("%03.0f"),Whole(B.Az));
 const FString Spread=FString::Printf(TEXT("%.0f"),FMath::Clamp(FMath::RoundToDouble(B.Spread),1.,45.));
 const FString Way=S47FieldMap::Compass(Whole(B.Az)).ToUpper();
 return B.Clock>=0?FString::Printf(TEXT("DIRECTION %s DEGREES (%s), GIVE OR TAKE %s / LOGGED %s / GOOD UNTIL NOON"),*Az,*Way,*Spread,*SlipClock(B.Clock))
  :FString::Printf(TEXT("DIRECTION %s DEGREES (%s), GIVE OR TAKE %s"),*Az,*Way,*Spread);
}
void FS47Places::RingOf(FBearing& B,float Roll)
{
 // D45-20261110: the circle is where to look, not the spot: the target inside it, off its middle by the roll.
 B.bRing=false;if(!B.bTo)return;
 const double R=RingFor(B.Spread);
 const FVector2D To(B.ToX,B.ToZ);
 const double Turn=double(Roll)*2*UE_DOUBLE_PI,Off=R*.45*FMath::Frac(double(Roll)*7.31);
 FVector2D C=To+FVector2D(FMath::Cos(Turn),FMath::Sin(Turn))*Off;
 const auto Good=[&B,R](const FVector2D& P){return S47OpenLand::InRim(P.X,P.Y,R+20)&&!S47Relief::HillStops(P.X,P.Y,5)&&InSector(B,P.X,P.Y);};
 for(int32 I=0;I<6&&!Good(C);++I)C=FMath::Lerp(C,To,.5);
 B.RingR=R;
 if(!Good(C))
 {
  // the target itself is on the land (the places and event places are, by their own self-tests): a smaller circle there
  C=To;
  const double Room=FMath::Min(FMath::Min(To.X-S47OpenLand::RimX0,S47OpenLand::RimX1-To.X),FMath::Min(To.Y-S47OpenLand::RimZ0,S47OpenLand::RimZ1-To.Y));
  B.RingR=FMath::Clamp(Room-20,60.,R);
 }
 B.RingX=C.X;B.RingZ=C.Y;B.bRing=true;
}
void FS47Places::ArcRing(FBearing& B)
{
 // D48-20261110 (D46-18): the first day's circle is about 150 m and centred on the place; only where the rim leaves no room, smaller
 if(!B.bTo)return;
 const double Room=FMath::Min(FMath::Min(B.ToX-S47OpenLand::RimX0,S47OpenLand::RimX1-B.ToX),FMath::Min(B.ToZ-S47OpenLand::RimZ0,S47OpenLand::RimZ1-B.ToZ));
 B.RingX=B.ToX;B.RingZ=B.ToZ;B.RingR=FMath::Clamp(Room-20,60.,150.);B.bRing=true;
}
FString FS47Places::CompassWord(double Az){return S47FieldMap::Compass(Az);}
FString FS47Places::SlipWhere(const FBearing& B)
{
 double Sx=0,Sz=0;SaroRoad(Sx,Sz);
 if(!B.bRing&&!B.bTo)return S47FieldMap::Compass(B.Az)+TEXT(" of SARO");
 const double X=B.bRing?B.RingX:B.ToX,Z=B.bRing?B.RingZ:B.ToZ;
 const double Metres=FVector2D::Distance(FVector2D(Sx,Sz),FVector2D(X,Z)),Mi=Metres/1609.344;
 // yards under half a mile, in fifties (never a 47); miles to a tenth above it
 const FString Far=Mi<.5?FString::Printf(TEXT("%d yards"),FMath::Max(50,FMath::RoundToInt32(Metres/.9144/50)*50))
  :FString::Printf(TEXT("%.1f"),Mi)==TEXT("1.0")?FString(TEXT("1 mile")):S47Script::TapeSeconds(Mi)+TEXT(" miles"); // (4.7 miles says a 47 too: the shared formatter steps past it)
 return FString::Printf(TEXT("%s %s of SARO"),*Far,*S47FieldMap::Compass(AzimuthOf(Sx,Sz,X,Z)));
}
FString FS47Places::SlipNote(const FBearing& B,int32 Branches)
{
 // D45-20261110: what "a branch mended" means, said once on the paper, and where the circle is
 const FString Arms=Branches<=0?FString(TEXT("NO BRANCH OF THE ARRAY IS REPAIRED YET, SO THE AREA IS WIDE."))
  :Branches==1?FString(TEXT("ONE BRANCH OF THE ARRAY IS REPAIRED, SO THE AREA IS NARROWER."))
  :FString::Printf(TEXT("%d BRANCHES OF THE ARRAY ARE REPAIRED, SO THE AREA IS NARROWER."),Branches);
 const FString Map=FS47PlacesLocalMapKey().ToUpper();
 return Arms+TEXT(" A BRANCH IS ONE ARM OF THE ANTENNA ARRAY. EVERY BRANCH YOU REPAIR MAKES THE AREA SMALLER.\n")
  // PLAYTEST-20261115 (Tom: nothing says the circle shrinks with a better bearing): the circle is drawn from the give or take (RingFor)
  // R8D-20261117: a slip logged after noon says the next day's noon
  +(B.bRing?FString::Printf(TEXT("THE AREA TO SEARCH IS CIRCLED ON YOUR MAP (%s): %s. DRIVE OUT AND LOOK %s.\nTHE CIRCLE IS AS WIDE AS THE BEARING IS UNSURE. A NARROWER BEARING DRAWS A SMALLER CIRCLE."),*Map,*SlipWhere(B).ToUpper(),*NoonWords(B.Until,B.Clock).ToUpper())
   :FString::Printf(TEXT("THE DIRECTION IS PENCILED ON YOUR MAP (%s) UNTIL NOON%s."),*Map,NoonWords(B.Until,B.Clock).EndsWith(TEXT("tomorrow"))?TEXT(" TOMORROW"):TEXT("")))
  +(B.bNarrowed?TEXT("\n")+S47PhotoLoop::NarrowSlipWords(B.Spread):FString()); // PHOTO-LOOP-20261122: given a step narrower after two empty trips
}
FString FS47Places::NoonWords(double Until,double Now)
{
 const bool bTomorrow=Until>=0&&FMath::IsFinite(Until)&&FMath::IsFinite(Now)&&FMath::FloorToDouble(Until/86400.)>FMath::FloorToDouble(FMath::Max(0.,Now)/86400.);
 return bTomorrow?FString(TEXT("by noon tomorrow")):FString(TEXT("before noon"));
}
FString FS47Places::SlipDue(double Now) const
{
 for(int32 I=Fixes.Num()-1;I>=0;--I)
 {
  const FBearing& B=Fixes[I];
  if(!B.bCar&&B.Until>=0&&B.Why.IsEmpty()&&Live(B,Now)&&!Checked(B))return NoonWords(B.Until,Now);
 }
 return FString();
}
TArray<TPair<FString,bool>> FS47Places::SlipRows(double Now) const
{
 // D45-20261110 (D45-7): the slip on the list, the way WORTH A LOOK is (FS47FreeformDirector::MysteryTrailRows). Only a slip with a
 // noon: an older save's bearing (no time) is never cold and would stay on the list for good.
 TArray<TPair<FString,bool>> Out;
 for(int32 I=Fixes.Num()-1;I>=0&&Out.Num()<2;--I)
 {
  const FBearing& B=Fixes[I];if(B.bCar||B.Until<0||!Live(B,Now))continue;
  const bool bDone=Checked(B);
  if(B.Why==NoteLog)continue; // TOM-1127-22: the week's case has its row
  if(!B.Why.IsEmpty()){Out.Add({NoteRow(B),bDone});continue;} // LOOP-R2-NOTE-20261116
  // R8D-20261117: "by noon tomorrow" for a slip logged after noon, from its own logged time (as SlipNote), so the row's words never
  // change while it is live (a pin holds by the row's text: FS47FreeformSession::StepPin)
  const FString When=NoonWords(B.Until,B.Clock);
  Out.Add({B.bRing?FString::Printf(TEXT("BEARING SLIP / New circle on your map, %s. Drive out and look %s."),*SlipWhere(B),*When)
   :FString::Printf(TEXT("BEARING SLIP / New line on your map, %s. Drive out along it and look %s."),*SlipWhere(B),*When),bDone});
 }
 // D48-20261110 (D46-18): the windmill found on the first day: the wire was put there on purpose, and the bearing may come back tonight
 for(const FBearing& B:Fixes)
  if(!B.bCar&&B.Until>=0&&Live(B,Now)&&B.Day==1&&B.Target==TEXT("windmill")&&FreeSlip(1,B.Clock)&&bHasFound(B.Target)&&!Followed(B)) // MISSION-CIRCLE-20261116: the second fix has come
  {Out.Add({TEXT("SARO / Somebody wired that windmill on purpose. The bearing may come back tonight."),false});break;}
 return Out;
}
bool FS47Places::InSector(const FBearing& B,double X,double Z)
{
 if(FVector2D::Distance(FVector2D(B.FromX,B.FromZ),FVector2D(X,Z))<1)return false;
 return FMath::Abs(FMath::FindDeltaAngleDegrees(B.Az,AzimuthOf(B.FromX,B.FromZ,X,Z)))<=B.Spread;
}
bool FS47Places::Cross(const FBearing& A,const FBearing& B,FVector2D& Out)
{
 // From one station two bearings never cross: it has to be two places (the truck and SARO, or the truck twice).
 const FVector2D Pa(A.FromX,A.FromZ),Pb(B.FromX,B.FromZ);
 if(FVector2D::Distance(Pa,Pb)<50)return false;
 const auto Dir=[](double Az){const double R=FMath::DegreesToRadians(Az);return FVector2D(FMath::Sin(R),-FMath::Cos(R));}; // z runs south
 const FVector2D Da=Dir(A.Az),Db=Dir(B.Az);
 const double Den=FVector2D::CrossProduct(Da,Db);
 if(FMath::Abs(Den)<.02)return false; // within a degree or so of parallel: no point to it
 const FVector2D W=Pb-Pa;
 const double Ta=FVector2D::CrossProduct(W,Db)/Den,Tb=FVector2D::CrossProduct(W,Da)/Den;
 if(Ta<=0||Tb<=0||Ta>20000||Tb>20000)return false;
 Out=Pa+Da*Ta;return true;
}
bool FS47Places::AddCarFix(double FromX,double FromZ,double Az,const FString& Target,double Clock,int32 Day)
{
 if(!FMath::IsFinite(FromX)||!FMath::IsFinite(FromZ)||!FMath::IsFinite(Az)||!FMath::IsFinite(Clock)||Target.IsEmpty()||!S47OpenLand::InRim(FromX,FromZ))return false;
 FBearing B;B.Day=FMath::Max(0,Day);B.Az=Whole(Az);B.Spread=CarSpread;B.Target=Target.Left(64);B.Clock=FMath::Max(0.,Clock);B.Until=ColdAt(B.Clock);B.bCar=true;B.FromX=FromX;B.FromZ=FromZ;
 // The newest line from the truck toward the same thing: still near where it was taken, this one goes in its place.
 for(int32 I=Fixes.Num()-1;I>=0;--I)
 {
  const FBearing& Was=Fixes[I];
  if(!Was.bCar||Was.Target!=B.Target||!Live(Was,B.Clock))continue;
  if(FVector2D::Distance(FVector2D(Was.FromX,Was.FromZ),FVector2D(FromX,FromZ))<CarApart){Fixes[I]=B;if(M)M->RequestAutosave();return false;}
  break;
 }
 Fixes.Add(B);
 // Three lines from the truck toward one thing at most, and the list as long as it was: the truck's oldest go first, so that a
 // drive does not push the station's own bearings off.
 int32 Same=0;
 for(int32 I=Fixes.Num()-1;I>=0;--I)if(Fixes[I].bCar&&Fixes[I].Target==B.Target&&++Same>3)Fixes.RemoveAt(I);
 while(Fixes.Num()>MaxFixes){const int32 Car=Fixes.IndexOfByPredicate([](const FBearing& X){return X.bCar;});Fixes.RemoveAt(Car!=INDEX_NONE?Car:0);}
 UE_LOG(LogTemp,Display,TEXT("S47: bearing from the truck at %.0f %.0f: %.0f within %.0f toward %s"),FromX,FromZ,B.Az,B.Spread,*B.Target);
 if(M)M->RequestAutosave();
 return true;
}
// ---- FELT-0212 (s47.signal.CrosstalkCross; six-map E): crossing CROSSTALK bearings ----
bool FS47Places::CrosstalkWedge(const FString& Target,double ToX,double ToZ,double Spread,double Clock,int32 Day)
{
 if(Target.IsEmpty()||!FMath::IsFinite(ToX)||!FMath::IsFinite(ToZ)||!FMath::IsFinite(Clock)||!FMath::IsFinite(Spread)||!S47OpenLand::InRim(ToX,ToZ))return false;
 double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
 // one wedge toward a place a night: a second catch toward it the same day is the same line
 if(Fixes.ContainsByPredicate([&](const FBearing& X){return X.Why==NoteXWedge&&X.Target==Target&&X.Day==FMath::Max(1,Day);}))return false;
 FBearing B;B.Day=FMath::Max(1,Day);B.Spread=FMath::Clamp(Spread,6.,30.);B.Az=Whole(AzimuthOf(SaroX,SaroZ,ToX,ToZ));B.Target=Target.Left(64);B.Why=NoteXWedge;
 B.Clock=FMath::Max(0.,Clock);B.Until=ColdAt(B.Clock)+86400.; // two nights: to the second noon
 B.FromX=SaroX;B.FromZ=SaroZ;B.bTo=true;B.ToX=ToX;B.ToZ=ToZ; // (where it really is, never drawn: the crossing finds it)
 Fixes.Add(B);while(Fixes.Num()>MaxFixes){const int32 Car=Fixes.IndexOfByPredicate([](const FBearing& X){return X.bCar;});Fixes.RemoveAt(Car!=INDEX_NONE?Car:0);}
 UE_LOG(LogTemp,Display,TEXT("S47: crosstalk wedge toward %s, day %d: %03.0f degrees give or take %.0f, on the map to %.1f h"),*B.Target,B.Day,B.Az,B.Spread,(B.Until-B.Clock)/3600.);
 if(M)M->RequestAutosave();
 return true;
}
const FS47Places::FBearing* FS47Places::LiveWedge(const FString& Target,double Now) const
{
 for(int32 I=Fixes.Num()-1;I>=0;--I)if(Fixes[I].Why==NoteXWedge&&Fixes[I].Target==Target&&Live(Fixes[I],Now)&&!Fixes[I].bResolved)return &Fixes[I];
 return nullptr;
}
bool FS47Places::WedgeCross(const FBearing& Wedge,const FBearing& Line,FVector2D& Out)
{
 // the second line's middle across the wedge's middle, ahead of both, on the land (from one station they never cross: Cross)
 return Cross(Wedge,Line,Out)&&InSector(Wedge,Out.X,Out.Y)&&S47OpenLand::InRim(Out.X,Out.Y);
}
double FS47Places::CrossRingR(double LineFromX,double LineFromZ,double LineAz,const FVector2D& At,double WedgeAz)
{
 // what the second line's give or take is worth out there, and how square the two meet: never a pinpoint, never wider than a slip's
 const double Away=FVector2D::Distance(FVector2D(LineFromX,LineFromZ),At);
 const double Sin=FMath::Max(.35,FMath::Abs(FMath::Sin(FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(LineAz,WedgeAz)))));
 return FMath::Clamp(60.+.07*Away/Sin,80.,300.);
}
FString FS47Places::CrossLabel(int32 WedgeDay,int32 Day)
{
 return WedgeDay>0&&WedgeDay!=Day?FString::Printf(TEXT("crossed, day %d / day %d"),WedgeDay,Day):FString::Printf(TEXT("crossed, day %d"),FMath::Max(1,Day));
}
bool FS47Places::Ext05Line(int32 Seed,const FBearing& Wedge,double& OutFromX,double& OutFromZ,double& OutAz)
{
 OutFromX=OutFromZ=OutAz=0;
 if(!Wedge.bTo||!S47OpenLand::InRim(Wedge.ToX,Wedge.ToZ))return false;
 const uint32 Salt=FCrc::StrCrc32(*Wedge.Target)^uint32(Wedge.Day*2654435761u)^0x45585435u;
 // the station is off the sheet, square-ish to SARO's line (60 to 120 degrees off it, either side), thirty kilometres out
 for(int32 Try=0;Try<4;++Try)
 {
  const float R1=FS47NightRhythm::Roll(Seed,Wedge.Day,Salt+uint32(Try)*7u),R2=FS47NightRhythm::Roll(Seed,Wedge.Day,Salt+uint32(Try)*7u+1u),R3=FS47NightRhythm::Roll(Seed,Wedge.Day,Salt+uint32(Try)*7u+2u);
  const double Side=(R1<.5f?-1.:1.)*(60.+60.*double(R2))+(Try>=2?180.:0.);
  const double Out=FMath::DegreesToRadians(Wedge.Az+Side); // from the place toward the station
  const FVector2D Dir(FMath::Sin(Out),-FMath::Cos(Out)),Perp(-Dir.Y,Dir.X);
  // their line misses the place by a little (their array is good, not perfect): a parallel shift of up to 50 metres
  const FVector2D Place=FVector2D(Wedge.ToX,Wedge.ToZ)+Perp*((double(R3)-.5)*100.);
  // where it comes onto the sheet: walked out from the place toward the station until it leaves the rim, then 40 m back in
  double Along=0;
  while(Along<20000.&&S47OpenLand::InRim(Place.X+Dir.X*(Along+20.),Place.Y+Dir.Y*(Along+20.)))Along+=20.;
  if(Along<300.)continue; // (too near the edge to be a line on the sheet)
  const FVector2D Edge=Place+Dir*FMath::Max(0.,Along-40.);
  // the degrees as the station writes them (whole, never a 47), and the line drawn back from the place along those degrees, so the
  // rounding moves where it comes onto the sheet, not where it passes
  const double Az=Whole(AzimuthOf(Edge.X,Edge.Y,Place.X,Place.Y)),Rad=FMath::DegreesToRadians(Az);
  const FVector2D Travel(FMath::Sin(Rad),-FMath::Cos(Rad));
  const FVector2D From=Place-Travel*FMath::Max(0.,Along-40.);
  if(!S47OpenLand::InRim(From.X,From.Y))continue;
  OutFromX=From.X;OutFromZ=From.Y;OutAz=Az;
  return true;
 }
 return false;
}
FS47Places::EXLine FS47Places::CrosstalkLine(const FString& Target,double FromX,double FromZ,double Az,double Clock,int32 Day,bool bTruck,FVector2D* OutAt,int32* OutWedgeDay)
{
 if(Target.IsEmpty()||!FMath::IsFinite(FromX)||!FMath::IsFinite(FromZ)||!FMath::IsFinite(Az)||!FMath::IsFinite(Clock)||!S47OpenLand::InRim(FromX,FromZ))return EXLine::None;
 const FBearing* WedgeNow=LiveWedge(Target,Clock);
 FBearing L;
 if(bTruck)
 {
  // the truck's null, as the direction finder's every line (one near the last toward it replaces it)
  AddCarFix(FromX,FromZ,Az,Target,Clock,Day);
  const FBearing* Had=nullptr;
  for(int32 I=Fixes.Num()-1;I>=0&&!Had;--I)if(Fixes[I].bCar&&Fixes[I].Why.IsEmpty()&&Fixes[I].Target==Target.Left(64))Had=&Fixes[I];
  if(!Had)return EXLine::None;
  L=*Had;
 }
 else
 {
  L.Day=FMath::Max(1,Day);L.Az=Whole(Az);L.Spread=Ext05Spread;L.Target=Target.Left(64);L.Why=NoteExt05;L.bCar=true;L.FromX=FromX;L.FromZ=FromZ;
  L.Clock=FMath::Max(0.,Clock);L.Until=WedgeNow?FMath::Max(WedgeNow->Until,L.Clock+3600.):ColdAt(L.Clock);
  Fixes.Add(L);while(Fixes.Num()>MaxFixes){const int32 Car=Fixes.IndexOfByPredicate([](const FBearing& X){return X.bCar;});Fixes.RemoveAt(Car!=INDEX_NONE?Car:0);}
 }
 // the wedge again (the list may have moved), and whether it is crossed now
 const int32 Wi=Fixes.IndexOfByPredicate([&](const FBearing& X){return X.Why==NoteXWedge&&X.Target==L.Target&&Live(X,Clock)&&!X.bResolved;});
 FVector2D At;
 if(Wi==INDEX_NONE||(Fixes[Wi].XState&XCrossed)||!WedgeCross(Fixes[Wi],L,At)){if(M)M->RequestAutosave();return EXLine::Line;}
 FBearing& W=Fixes[Wi];
 W.XState|=XCrossed;W.bVisited=true; // (its NOW row ticked: the crossing's own row takes over)
 double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
 FBearing C;C.Day=FMath::Max(1,Day);C.WedgeDay=W.Day;C.Why=NoteXCross;C.Target=W.Target;C.Spread=FMath::Max(4.,W.Spread/3.);
 C.Az=Whole(AzimuthOf(SaroX,SaroZ,At.X,At.Y));C.FromX=SaroX;C.FromZ=SaroZ;C.Clock=FMath::Max(0.,Clock);C.Until=FMath::Max(W.Until,C.Clock+3600.);
 C.bTo=W.bTo;C.ToX=W.ToX;C.ToZ=W.ToZ;
 C.bRing=true;C.RingX=At.X;C.RingZ=At.Y;C.RingR=CrossRingR(L.FromX,L.FromZ,L.Az,At,W.Az);
 const int32 WedgeDay=W.Day;
 Fixes.Add(C);while(Fixes.Num()>MaxFixes){const int32 Car=Fixes.IndexOfByPredicate([](const FBearing& X){return X.bCar;});Fixes.RemoveAt(Car!=INDEX_NONE?Car:0);}
 UE_LOG(LogTemp,Display,TEXT("S47: crosstalk bearings cross toward %s (%s): day %d wedge and day %d %s line meet at %.0f %.0f, circle r%.0f (the place %.0f m from it)"),*C.Target,*CrossLabel(WedgeDay,C.Day),WedgeDay,C.Day,bTruck?TEXT("truck"):TEXT("EXT-05"),At.X,At.Y,C.RingR,C.bTo?FVector2D::Distance(At,FVector2D(C.ToX,C.ToZ)):-1.);
 if(OutAt)*OutAt=At;
 if(OutWedgeDay)*OutWedgeDay=WedgeDay;
 if(M)M->RequestAutosave();
 return EXLine::Crossed;
}
double FS47Places::Ext05Delay(int32 Seed,const FBearing& Wedge)
{
 return 1200.+1200.*double(FS47NightRhythm::Roll(Seed,Wedge.Day,FCrc::StrCrc32(*Wedge.Target)^0x45584454u));
}
TArray<FS47Places::FBearing> FS47Places::WedgesForTelex(double Now,int32 Seed) const
{
 // (review: the same night, so a player without the direction finder can still cross it and reach the act while it is held)
 TArray<FBearing> Out;
 for(const FBearing& B:Fixes)
  if(B.Why==NoteXWedge&&!(B.XState&(XCrossed|XTelexed))&&!B.bResolved&&Live(B,Now)&&B.Clock>=0&&Now>=B.Clock+Ext05Delay(Seed,B))Out.Add(B);
 return Out;
}
void FS47Places::MarkTelexed(const FString& Target,int32 Day)
{
 for(FBearing& B:Fixes)if(B.Why==NoteXWedge&&B.Target==Target&&B.Day==Day)B.XState|=XTelexed;
 if(M)M->RequestAutosave();
}
// ---- FELT-0212 (s47.hive.PlaceMemory): the place remembers you ----
FString FS47Places::MemoryLine(uint8 Sign)
{
 switch(Sign)
 {
 case S47Hive::SignCast:return TEXT("Your cast hole from the other night has been dug out wider, the edges clean, the spoil piled neat beside it. As if something wanted the shape of it too.");
 case S47Hive::SignStones:return TEXT("A ring of small stones sits where you stood to take your photographs the other night. You did not put them there.");
 case S47Hive::SignTracks:return TEXT("Your own tire tracks from the other night are still here. Someone has laid small stones all the way round them, a careful ring.");
 // HORROR-MEMORY-20261202 (s47.hive.MemoryGrow)
 case S47Hive::SignLine:return TEXT("A line of small stones runs off across the ground from where you stood the other nights, each one set a pace from the last. It points the way back to the station.");
 case S47Hive::SignTruck:return TEXT("Small stones in a ring round the truck, where you parked it tonight. They were not there when you pulled up.");
 case S47Hive::SignHid:return TEXT("A ring of small stones round the spot where you lay hidden the other night. Exactly there.");
 // N-70 (s47.hive.SurveyCopy)
 case S47Hive::SignSurvey:return TEXT("One small stone lies on every spot where you stopped with the counter the other night, in the same order, as far apart as your own steps. Nobody else was there to see where you went.");
 default:return FString();
 }
}
FString FS47Places::MemoryThought(uint8 Sign)
{
 switch(Sign)
 {
 case S47Hive::SignCast:return TEXT("Somebody has been at my cast hole.");
 case S47Hive::SignStones:return TEXT("Stones. Where I stood with the camera.");
 case S47Hive::SignLine:return TEXT("It points home.");
 case S47Hive::SignTruck:return TEXT("Round the truck. Tonight.");
 case S47Hive::SignHid:return TEXT("That's where I was lying.");
 case S47Hive::SignSurvey:return TEXT("One stone for every reading.");
 default:return TEXT("Something has been here since I was.");
 }
}
bool FS47Places::SignSays(bool bGrow,uint8 Sign,double NearestM,bool bSeenLit,bool bSeenUnlit)
{
 if(Sign==S47Hive::SignNone||!FMath::IsFinite(NearestM))return false;
 if(!bGrow)return NearestM<30.; // as before: near the place
 if(NearestM>SignSeeM)return false;
 return bSeenLit||(Sign==S47Hive::SignHid&&bSeenUnlit);
}
TArray<FVector2D> FS47Places::LineStones(double FromX,double FromZ,double SaroX,double SaroZ,int32 Count,double Step)
{
 TArray<FVector2D> Out;
 FVector2D Dir(SaroX-FromX,SaroZ-FromZ);
 if(!Dir.Normalize())Dir=FVector2D(0,-1);
 for(int32 I=0;I<FMath::Clamp(Count,0,64);++I)Out.Add(FVector2D(FromX,FromZ)+Dir*(Step*double(I)));
 return Out;
}
float FS47Places::SurveyTick(double RoadX,double RoadZ) const
{
 if(!FMath::IsFinite(RoadX)||!FMath::IsFinite(RoadZ))return 0.f;
 float Best=0.f;
 if(StonesSign==S47Hive::SignSurvey&&!StonesAt.IsEmpty()&&S47Hive::SurveyCopyOn())
  for(const FVector2D& P:StonesXZ)Best=FMath::Max(Best,S47Geiger::StoneDose(FVector2D::Distance(P,FVector2D(RoadX,RoadZ))));
 // N-81: the stones laid on SARO's gravel (the hive's own record of them, road-local, while they stand)
 if(bSaroStonesUp&&S47Hive::SaroSurveyOn()&&S47Hive::SaroSurveyNow().Night>0) // (only once they are drawn: nothing ticks over a stone not yet there)
  for(const FVector2D& P:S47Hive::SaroSurveyNow().Pts)Best=FMath::Max(Best,S47Geiger::StoneDose(FVector2D::Distance(P,FVector2D(RoadX,RoadZ))));
 return Best;
}
TArray<FVector2D> FS47Places::ClearPoints(const TArray<FVector2D>& RoadPts,TFunctionRef<bool(double,double)> Blocked)
{
 TArray<FVector2D> Out;
 for(const FVector2D& P:RoadPts)if(FMath::IsFinite(P.X)&&FMath::IsFinite(P.Y)&&!Blocked(P.X,P.Y))Out.Add(P);
 return Out;
}
bool FS47Places::LaySaroSurvey(double Clock,int32 Night)
{
 if(!S47Hive::SaroSurveyOn()||!M||!M->Freeform||!M->Freeform->Happenings||!IsValid(M->Web.Get())||M->Web->Area()!=TEXT("saro"))return false;
 const FS47GeigerSurvey::FWalk* W=M->Freeform->Happenings->NewestSurveyWalk();
 if(!W||W->Pts.Num()<S47Geiger::MinReadings)return false;
 // the control room's service door, and out from the room by 1.6 m: the first stone
 const FS47Obj DoorObj=M->Web->Obj(TEXT("room.objs.doorEast"));
 const FS47Area Room=M->Web->Rect(TEXT("room.bounds"));
 if(!DoorObj.IsValid()||!Room.bValid)return false;
 const FVector D=DoorObj.WorldPosition();
 const double Cx=(Room.MinX+Room.MaxX)*.5,Cz=(Room.MinZ+Room.MaxZ)*.5;
 const double Dx=D.X-Cx,Dz=D.Z-Cz;
 const FVector2D Out=FMath::Abs(Dx)*(Room.MaxZ-Room.MinZ)>=FMath::Abs(Dz)*(Room.MaxX-Room.MinX)?FVector2D(Dx<0?-1.:1.,0.):FVector2D(0.,Dz<0?-1.:1.);
 double Rx=0,Rz=0;
 if(!S47OpenLand::RoadOf(TEXT("saro"),D.X+Out.X*1.6,D.Z+Out.Y*1.6,Rx,Rz))return false;
 const TArray<FVector2D> Moved=S47Hive::PlaceWalkAt(W->Pts,FVector2D(Rx,Rz));
 const TArray<FS47Rect>& Cols=M->Web->Colliders();
 // the antenna field's zones (as FS47SaroNight keeps them), the truck's place and the asphalt: no stone on them
 TArray<FS47Area> Field;
 US47SaroNight* SN=M->SaroNight.Get();
 if(SN&&SN->Dishes.IsValid())
 {
  TArray<FString> Ids={TEXT("fSpine")};
  for(int32 R=1;R<=6;++R)Ids.Add(FString::Printf(TEXT("fRow%d"),R));
  for(const FS47Dish& Dh:SN->Dishes->Dishes){Ids.Add(TEXT("fApron:")+Dh.Id);Ids.Add(TEXT("fSpur:")+Dh.Id);}
  for(const FString& Id:Ids){const FS47Area A=M->Web->Rect(TEXT("world.field.zone.")+Id);if(A.bValid)Field.Add(A);}
 }
 const FS47Truck* Truck=M->World?M->World->SaroTruck():nullptr;
 const FVector2D DoorAt(D.X,D.Z);
 const FS47Area Zones[]={Room,M->Web->Rect(TEXT("annex.zone.southDoor")),M->Web->Rect(TEXT("annex.zone.corridor")),M->Web->Rect(TEXT("annex.zone.recordsDoor")),M->Web->Rect(TEXT("annex.zone.records"))};
 const TArray<FVector2D> Clear=ClearPoints(Moved,[&](double X,double Z)
 {
  const FVector P=S47OpenLand::FromRoad(TEXT("saro"),X,Z);
  if(FVector2D::Distance(FVector2D(P.X,P.Z),DoorAt)>SaroSurveyReachM)return true; // (within 40 m of the door)
  for(const FS47Area& A:Zones)if(A.Contains(P.X,P.Z,.8))return true;
  if(S47SaroSurfaces::OnAsphalt(P.X,P.Z))return true;
  if(Truck&&FVector2D::Distance(FVector2D(P.X,P.Z),FVector2D(Truck->Position.X,Truck->Position.Z))<6.)return true;
  if(SN&&FS47DishesFollow::NearArray(Field,SN->Dishes.Get(),P.X,P.Z))return true;
  for(const FS47Rect& C:Cols)if(C.bEnabled&&P.X>=C.MinX-.5&&P.X<=C.MaxX+.5&&P.Z>=C.MinZ-.5&&P.Z<=C.MaxZ+.5)return true;
  return false;
 });
 if(Clear.Num()<S47Geiger::MinReadings)return false;
 S47Hive::LaySaroSurvey(Night,Clock,Clear);bSaroStonesUp=false; // (drawn again where they now lie)
 if(S47Hive::SaroSurveyNow().Night!=Night)return false; // (no live mind: nothing kept)
 UE_LOG(LogTemp,Display,TEXT("S47: hive: the player's survey laid out on SARO's gravel (%d readings, night %d)"),Clear.Num(),Night);
 return true;
}
void FS47Places::StepSaroSurvey()
{
 const S47Hive::FSaroSurvey& R=S47Hive::SaroSurveyNow();
 const bool bWant=S47Hive::SaroSurveyOn()&&R.Night>0&&!R.Pts.IsEmpty();
 const auto Hide=[this]{for(const TWeakObjectPtr<UStaticMeshComponent>& C:SaroStones)if(UStaticMeshComponent* X=C.Get())X->SetVisibility(false);bSaroStonesUp=false;};
 if(!bWant){if(bSaroStonesUp)Hide();return;}
 if(!M->Freeform)return;
 FS47FreeformSession& F=*M->Freeform;
 const bool bHere=M->Web->Area()==TEXT("saro");
 const FS47Cam Cam=FS47Cam::Of(M->Player.Get());
 const auto StoneAt=[&](const FVector2D& P,double& Wx,double& Wz,double& Y)
 {
  const FVector L=S47OpenLand::FromRoad(TEXT("saro"),P.X,P.Y);Wx=L.X;Wz=L.Z;Y=0;
  if(M->Player->Floor){const double Fl=M->Player->Floor(Wx,Wz);if(FMath::IsFinite(Fl))Y=Fl;}
 };
 // taken away the next evening (SaroDisturbed's rule), and never while it is looked at
 if(F.Clock()>=S47SaroDisturbed::RestoreAt(R.At))
 {
  bool bLooked=false;
  if(bHere&&bSaroStonesUp)for(const FVector2D& P:R.Pts){double Wx,Wz,Y;StoneAt(P,Wx,Wz,Y);if(S47Facing(Cam,FVector(Wx,Y+.1,Wz),70.,75.)){bLooked=true;break;}}
  if(!bLooked){UE_LOG(LogTemp,Display,TEXT("S47: hive: the stones on SARO's gravel are gone (night %d)"),R.Night);S47Hive::ClearSaroSurvey();Hide();M->RequestAutosave();return;}
 }
 if(!bHere){if(bSaroStonesUp)Hide();return;}
 // drawn: one small stone on each point, in SARO's own group, and only on a frame where none of the ground they lie on is in the view
 // (decided at the return, revealed behind the player: nobody sees them come)
 if(!bSaroStonesUp)
 {
  for(const FVector2D& P:R.Pts){double Wx,Wz,Y;StoneAt(P,Wx,Wz,Y);if(S47Facing(Cam,FVector(Wx,Y+.1,Wz),140.,80.))return;}
  SaroStones.RemoveAll([](const TWeakObjectPtr<UStaticMeshComponent>& C){return !C.IsValid();});
  const int32 Root=M->Web->Handle(TEXT("ext.group"));
  auto* StoneMesh=LoadObject<UStaticMesh>(nullptr,Ball);
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  if(!StoneMesh||!Base||Root<0)return;
  while(SaroStones.Num()<R.Pts.Num())
  {
   const FName Unique=MakeUniqueObjectName(M->Web.Get(),UStaticMeshComponent::StaticClass(),FName(TEXT("S47SaroSurvey")));
   auto* C=NewObject<UStaticMeshComponent>(M->Web.Get(),Unique);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());C->SetStaticMesh(StoneMesh);C->SetCastShadow(true);
   auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web.Get());Mat->SetVectorParameterValue(TEXT("Color"),Tone(0x8a8378));Mat->SetScalarParameterValue(TEXT("Roughness"),.95f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);C->SetMaterial(0,Mat);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->RegisterComponent();C->SetVisibility(false);
   M->Web->AdoptNode(C,Root,Unique.ToString());
   SaroStones.Add(C);
  }
  for(int32 I=0;I<SaroStones.Num();++I)
  {
   UStaticMeshComponent* C=SaroStones[I].Get();if(!C)continue;
   if(!R.Pts.IsValidIndex(I)){C->SetVisibility(false);continue;}
   double Wx,Wz,Y;StoneAt(R.Pts[I],Wx,Wz,Y);
   const double Sz=.15+.07*double(FS47NightRhythm::Roll(F.Seed(),R.Night,uint32(I)*31u+7u));
   C->SetWorldScale3D(FVector(Sz,Sz*.8,Sz*.55));C->SetWorldLocation(S47Three::ToUE(FVector(Wx,Y+Sz*.18,Wz)));C->SetVisibility(true);
  }
  bSaroStonesUp=true;
 }
 // found with the eyes, as the grown signs: within 8 m, in view, nothing between, lit by the lamp's beam or by day; told once
 if(R.bSeen||!M->UI)return;
 double Best=1e18,Bx=0,Bz=0,By=0;
 for(const FVector2D& P:R.Pts){double Wx,Wz,Y;StoneAt(P,Wx,Wz,Y);const double Dd=FVector2D::Distance(FVector2D(Wx,Wz),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));if(Dd<Best){Best=Dd;Bx=Wx;Bz=Wz;By=Y;}}
 if(Best>SignSeeM)return;
 const FVector At(Bx,By+.27,Bz);
 bool bSeen=S47Facing(Cam,At,SignSeeM+1.,38.);
 if(bSeen)if(UWorld* W=M->Web->GetWorld())
 {
  FCollisionQueryParams Q(TEXT("S47SaroSurveySight"),true);Q.AddIgnoredActor(M->Player.Get());
  for(const TWeakObjectPtr<UStaticMeshComponent>& C:SaroStones)if(const UStaticMeshComponent* X=C.Get())Q.AddIgnoredComponent(X);
  FHitResult Hit;
  bSeen=!W->LineTraceSingleByChannel(Hit,S47Three::ToUE(Cam.Pos),S47Three::ToUE(At),ECC_Visibility,Q);
 }
 if(!bSeen)return;
 const double Hr=FMath::Fmod(F.Clock(),86400.)/3600.;
 const FS47Flashlight* Lamp=M->Night?M->Night->Flashlight.Get():nullptr;
 const FVector To=At-Cam.Pos;
 float BeamCd=0,BeamM=0,BeamDeg=0;
 if(Lamp)FS47Flashlight::BeamFor(FS47Flashlight::FlashlightOn(),Lamp->Grade,BeamCd,BeamM,BeamDeg);
 const bool bBeam=Lamp&&Lamp->bOn&&!Lamp->Dead()&&(BeamM<=0.f||To.Size()<=double(BeamM))
  &&FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Cam.Forward.GetSafeNormal(),To.GetSafeNormal()),-1.,1.)))<=double(FMath::Max(BeamDeg,8.f));
 if(!(bBeam||(Hr>=6.2&&Hr<19.6)))return;
 S47Hive::NoteSaroSurveySeen();
 M->UI->Thought(TEXT("Stones on the gravel. The same steps as my survey."),5.f);
 S47Rumble::Pulse(M,.3f,.18f,S47Rumble::Tick);
 if(F.Attention)F.Attention->Add(S47SaroDisturbed::AttentionPoints,TEXT("SARO survey laid out"));
 const FString Key=FString::Printf(TEXT("saro_survey_n%d"),R.Night);
 if(!F.HasFinding(Key))F.RecordEvidence(Key,FString::Printf(TEXT("%s. On the gravel by the control room door: small stones, one for each reading of my survey, as far apart as my steps. I was out on the road."),*S47Script::PlayerClock(F.Clock())));
 UE_LOG(LogTemp,Display,TEXT("S47: hive: the stones on SARO's gravel seen at %.1f m (%d readings, night %d)"),Best,R.Pts.Num(),R.Night);
 M->RequestAutosave();
}
static const TCHAR* MemoryGroupForArea(const FString& Area)
{
 if(Area==TEXT("saro")||Area==TEXT("motel"))return TEXT("ext.group");
 if(Area==TEXT("road")||Area==TEXT("diner"))return TEXT("world.legs.road.area.group");
 return nullptr;
}
static bool MemoryNearSaroBase(double RoadX,double RoadZ)
{
 double Sx=0,Sz=0;
 S47OpenLand::RoadOf(TEXT("saro"),9,0,Sx,Sz);
 return FVector2D::Distance(FVector2D(RoadX,RoadZ),FVector2D(Sx,Sz))<90.
  ||(RoadX>=S47Geo::SARO_IN_ROAD.X+S47Legs::ARRAY_FIELD.MinX-10.
   &&RoadX<=S47Geo::SARO_IN_ROAD.X+S47Legs::ARRAY_FIELD.MaxX+10.
   &&RoadZ>=S47Geo::SARO_IN_ROAD.Z+S47Legs::ARRAY_FIELD.MinZ-10.
   &&RoadZ<=S47Geo::SARO_IN_ROAD.Z+S47Legs::ARRAY_FIELD.MaxZ+10.);
}
static bool MemoryEventPlaceOk(const FS47EventPlace& P)
{
 if(P.Has(ES47PlaceTrait::Saro)||P.Has(ES47PlaceTrait::Indoors))return false;
 if(P.Region!=TEXT("farm")&&P.Region!=TEXT("land"))return false;
 return P.Has(ES47PlaceTrait::Open)&&!MemoryNearSaroBase(P.X,P.Z);
}
void FS47Places::StepMemory(double Dt)
{
 if((MemoryIn-=Dt)>0)return;
 MemoryIn=.5;
 if(!M||!M->Freeform||!M->Player||!IsValid(M->Web.Get())||!S47Hive::PlaceMemoryOn())return;
 StepSaroSurvey(); // N-81
 FS47FreeformSession& F=*M->Freeform;
 const int32 Night=FS47FreeformSession::NightOf(F.Clock());
 const FString Area=M->Web->Area();
 const TCHAR* GroupName=MemoryGroupForArea(Area);
 double Px=0,Pz=0;
 const bool bOnLand=GroupName&&S47OpenLand::RoadOf(Area,M->Player->Pos.X,M->Player->Pos.Z,Px,Pz);
 // the nearest exterior non-base place within sight (its sign decided once a night, as the player first comes near)
 struct FMemorySpot{FString Id,Title;double X=0,Z=0,Away=1e18;uint8 Sign=uint8(S47Hive::SignNone);};
 FMemorySpot Near;
 if(bOnLand)
 {
  const auto Consider=[&](const FString& CandId,const FString& CandTitle,double CandX,double CandZ)
  {
   if(MemoryNearSaroBase(CandX,CandZ))return;
   const double Away=FVector2D(Px-CandX,Pz-CandZ).Size();
   if(Away>=220.)return;
   uint8 CandSign=S47Hive::PlaceSign(CandId,Night);
   // N-70: a survey sign with no walk kept to lay (an old save, a walk let go): the hive forgets it and decides the usual sign
   if(CandSign==S47Hive::SignSurvey&&!(F.Happenings&&F.Happenings->SurveyWalk(CandId))){S47Hive::DropSurveyWalk(CandId);CandSign=S47Hive::PlaceSign(CandId,Night);}
   if(CandSign!=S47Hive::SignNone&&Away<Near.Away){Near.Id=CandId;Near.Title=CandTitle;Near.X=CandX;Near.Z=CandZ;Near.Away=Away;Near.Sign=CandSign;}
  };
  TSet<FString> SeenIds;
  for(const FBuilt& B:Built)
  {
   if(AtSaro(B.Id))continue;
   SeenIds.Add(B.Id);
   const FDef* D=Def(B.Id);
   Consider(B.Id,D?FString(D->Title):B.Id,B.X,B.Z);
  }
  if(F.EventPlaces)for(const FS47EventPlace& P:F.EventPlaces->All())
  {
   if(!SeenIds.Contains(P.Id)&&MemoryEventPlaceOk(P))Consider(P.Id,P.Title,P.X,P.Z);
  }
 }
 const uint8 Sign=Near.Sign;
 FString Want=Sign!=S47Hive::SignNone?Near.Id:FString();
 // HORROR-MEMORY-20261202: the ring round the truck is laid where it is parked, unseen: the player out of it, more than 15 m off
 // and not looking toward it ("they were not there when you pulled up")
 double TruckX=0,TruckZ=0;bool bTruckHere=false;
 if(Sign==S47Hive::SignTruck&&M->World)
 {
  if(const FS47Truck* T=M->World->IdleTruckNow())
  {
   if(S47OpenLand::RoadOf(Area,T->Position.X,T->Position.Z,TruckX,TruckZ))
   {
    const double Away=FVector2D::Distance(FVector2D(Px,Pz),FVector2D(TruckX,TruckZ));
    bTruckHere=!MemoryNearSaroBase(TruckX,TruckZ)&&FVector2D::Distance(FVector2D(TruckX,TruckZ),FVector2D(Near.X,Near.Z))<260.&&Away>15.
     &&!S47Facing(FS47Cam::Of(M->Player.Get()),FVector(T->Position.X,T->Position.Y+.8,T->Position.Z),400.,50.);
   }
  }
  if(!bTruckHere&&StonesAt!=Want)Want.Reset(); // (not yet: still driving, too near, watching it, or parked far off)
 }
 const int32 GroupRoot=GroupName?M->Web->Handle(GroupName):-1;
 bool bWrongGroup=false;
 if(GroupRoot>=0&&!Stones.IsEmpty())
 {
  if(const UStaticMeshComponent* First=Stones[0].Get())
  {
   const int32 NodeIdx=M->Web->NodeOf(First);
   const FS47WebNode* NodePtr=NodeIdx>=0?M->Web->Node(NodeIdx):nullptr;
   bWrongGroup=!NodePtr||NodePtr->Parent!=GroupRoot;
  }
 }
 if(Want!=StonesAt||StonesNight!=Night||StonesSign!=Sign||bWrongGroup)
 {
  for(const TWeakObjectPtr<UStaticMeshComponent>& C:Stones)if(UStaticMeshComponent* X=C.Get())
  {
   if(bWrongGroup)X->DestroyComponent();
   else X->SetVisibility(false);
  }
  if(bWrongGroup)Stones.Reset();
  StonesAt=Want;StonesNight=Night;StonesSign=Sign;StonesXZ.Reset();
  if(Want.IsEmpty())return;
  Stones.RemoveAll([](const TWeakObjectPtr<UStaticMeshComponent>& C){return !C.IsValid();}); // (a new scene: built again)
  // the shapes: small grey stones in a ring (round the tracks, wide; round where the camera stood, tight), or the cast hole dug out
  auto* StoneMesh=LoadObject<UStaticMesh>(nullptr,Ball);
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  if(!StoneMesh||!Base||GroupRoot<0)return;
  while(Stones.Num()<(Sign==S47Hive::SignSurvey?1+S47Geiger::MaxWalkPts:14)) // N-70: a stone for every point they measured
  {
   // (review: a unique name on a surviving scene, whatever of an earlier set is still about)
   const FName Unique=MakeUniqueObjectName(M->Web.Get(),UStaticMeshComponent::StaticClass(),FName(TEXT("S47PlaceMemory")));
   const FString Name=Unique.ToString();
   auto* C=NewObject<UStaticMeshComponent>(M->Web.Get(),Unique);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());C->SetStaticMesh(StoneMesh);C->SetCastShadow(true);
   auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web.Get());Mat->SetVectorParameterValue(TEXT("Color"),Tone(Stones.Num()==0?0x2a2018:0x8a8378));Mat->SetScalarParameterValue(TEXT("Roughness"),.95f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);C->SetMaterial(0,Mat);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->RegisterComponent();C->SetVisibility(false);
   M->Web->AdoptNode(C,GroupRoot,Name);
   Stones.Add(C);
  }
  // where: off the place's middle by a few metres (the seed's side), or at the player's own cast there when there is one
  double Cx=Near.X,Cz=Near.Z;
  const float Side=FS47NightRhythm::Roll(F.Seed(),Night,FCrc::StrCrc32(*Want))*6.2831853f;
  if(Sign==S47Hive::SignCast)
  {
   for(const FS47PlasterCasts::FCast& Cast:F.Casts.All())if(FVector2D::Distance(FVector2D(Cast.RoadX,Cast.RoadZ),FVector2D(Near.X,Near.Z))<65.){Cx=Cast.RoadX;Cz=Cast.RoadZ;}
  }
  else if(Sign==S47Hive::SignTruck){Cx=TruckX;Cz=TruckZ;}
  else if(Sign==S47Hive::SignHid){if(const S47Hive::FPlaceMem* L=S47Hive::PlaceLedger(Want);L&&L->HidNight>0){Cx=L->HidX;Cz=L->HidZ;}}
  else{const double Off=Sign==S47Hive::SignTracks?9.:5.;Cx+=FMath::Cos(Side)*Off;Cz+=FMath::Sin(Side)*Off;}
  // N-70: the points of the player's own survey here, in the order walked (none kept: no stones, and nothing said)
  TArray<FVector2D> Walked;
  if(Sign==S47Hive::SignSurvey&&F.Happenings)if(const FS47GeigerSurvey::FWalk* W=F.Happenings->SurveyWalk(Want))Walked=W->Pts;
  const int32 Ring=Sign==S47Hive::SignSurvey?Walked.Num():Sign==S47Hive::SignTracks||Sign==S47Hive::SignTruck?13:Sign==S47Hive::SignStones||Sign==S47Hive::SignHid?9:Sign==S47Hive::SignLine?13:6;
  const double Rx=Sign==S47Hive::SignTruck?3.9:Sign==S47Hive::SignTracks?3.4:Sign==S47Hive::SignStones||Sign==S47Hive::SignHid?1.3:.9,Rz=Sign==S47Hive::SignTracks?1.6:Sign==S47Hive::SignTruck?2.6:Rx;
  // HORROR-MEMORY-20261202: the line runs from where the player stood toward SARO, a pace between stones
  TArray<FVector2D> Line;
  if(Sign==S47Hive::SignLine){double Sx=0,Sz=0;SaroRoad(Sx,Sz);Line=LineStones(Cx,Cz,Sx,Sz,Ring,.95);}
  for(int32 I=0;I<Stones.Num();++I)
  {
   UStaticMeshComponent* C=Stones[I].Get();if(!C)continue;
   // stone 0: the dug hole's dark spoil heap (the cast only); the rest round it
   const bool bHole=I==0;
   if(bHole&&Sign!=S47Hive::SignCast)continue;
   const int32 K=bHole?0:I-1;
   if(!bHole&&K>=Ring)continue;
   const double A=Side+6.2831853*double(K)/double(Ring);
   double X=bHole?Cx+1.1:Cx+FMath::Cos(A)*Rx,Z=bHole?Cz:Cz+FMath::Sin(A)*Rz;
   if(!bHole&&Line.IsValidIndex(K)){X=Line[K].X;Z=Line[K].Y;}
   if(!bHole&&Sign==S47Hive::SignSurvey&&Walked.IsValidIndex(K)){X=Walked[K].X;Z=Walked[K].Y;}
   if(MemoryNearSaroBase(X,Z))continue;
   StonesXZ.Add(FVector2D(X,Z));
   const FVector WPos=S47OpenLand::FromRoad(Area,X,Z);
   const double Wx=WPos.X,Wz=WPos.Z;
   double Y=S47FarmWorld::FloorRoad(X,Z);
   if(M->Player->Floor){const double Fl=M->Player->Floor(Wx,Wz);if(FMath::IsFinite(Fl))Y=Fl;}
   const double Sz=bHole?.9:(Sign==S47Hive::SignSurvey?.15:.22)+(Sign==S47Hive::SignSurvey?.07:.1)*double(FS47NightRhythm::Roll(F.Seed(),Night,uint32(I)*31u+7u));
   C->SetWorldScale3D(bHole?FVector(Sz,Sz*.8,.22):FVector(Sz,Sz*.8,Sz*.55));
   C->SetWorldLocation(S47Three::ToUE(FVector(Wx,Y+(bHole?.02:Sz*.18),Wz)));
   C->SetVisibility(true);
  }
  UE_LOG(LogTemp,Display,TEXT("S47: place memory: %s (%s), night %d: sign %d left at %.0f %.0f"),*Want,*Area,Night,int32(Sign),Cx,Cz);
 }
 // the player comes close to it: their own thought, once a night, and a soft tick on the pad
 const FString SaidKey=FString::Printf(TEXT("%s/%d"),*StonesAt,StonesNight);
 if(StonesAt.IsEmpty()||MemorySaid==SaidKey||Near.Id.IsEmpty()||!M->UI)return;
 const bool bGrow=S47Hive::MemoryGrowOn();
 if(!bGrow)
 {
  if(!SignSays(false,StonesSign,Near.Away,false,false))return;
  MemorySaid=SaidKey;
  M->UI->Thought(MemoryThought(StonesSign),5.f);
  S47Rumble::Pulse(M,.3f,.25f,S47Rumble::Heartbeat);
  return;
 }
 // HORROR-MEMORY-20261202 (s47.hive.MemoryGrow; critique 6, 13): found with the eyes: the nearest stone within reach, in view, lit
 // (the hid ring by any light), nothing between; then the thought, a tick (no heartbeat: nothing is here now) and the record
 double Best=1e18;FVector2D BestXZ=FVector2D::ZeroVector;
 for(int32 I=0;I<StonesXZ.Num();++I){const double D=FVector2D::Distance(StonesXZ[I],FVector2D(Px,Pz));if(D<Best){Best=D;BestXZ=StonesXZ[I];}}
 if(Best>SignSeeM)return;
 const FVector BestWorld=S47OpenLand::FromRoad(Area,BestXZ.X,BestXZ.Y);
 double Y=S47FarmWorld::FloorRoad(BestXZ.X,BestXZ.Y);
 if(M->Player->Floor){const double Fl=M->Player->Floor(BestWorld.X,BestWorld.Z);if(FMath::IsFinite(Fl))Y=Fl;}
 // the stone's top, a little above it (review: a lit stone is not blocked by the ground it sits on)
 const FVector At(BestWorld.X,Y+.12+.15,BestWorld.Z);
 // in view (S47Facing), nothing solid between (the stones themselves left out), and lit: by day, or in the lamp's own beam
 const FS47Cam Cam=FS47Cam::Of(M->Player.Get());
 bool bSeen=S47Facing(Cam,At,SignSeeM+1.,38.);
 if(bSeen)if(UWorld* W=M->Web->GetWorld())
 {
  FCollisionQueryParams Q(TEXT("S47PlaceMemorySight"),true);Q.AddIgnoredActor(M->Player.Get());
  for(const TWeakObjectPtr<UStaticMeshComponent>& C:Stones)if(const UStaticMeshComponent* X=C.Get())Q.AddIgnoredComponent(X);
  FHitResult Hit;
  bSeen=!W->LineTraceSingleByChannel(Hit,S47Three::ToUE(Cam.Pos),S47Three::ToUE(At),ECC_Visibility,Q);
 }
 const double Hr=FMath::Fmod(F.Clock(),86400.)/3600.;
 const FS47Flashlight* Lamp=M->Night?M->Night->Flashlight.Get():nullptr;
 const FVector To=At-Cam.Pos;
 float BeamCd=0,BeamM=0,BeamDeg=0;
 if(Lamp)FS47Flashlight::BeamFor(FS47Flashlight::FlashlightOn(),Lamp->Grade,BeamCd,BeamM,BeamDeg);
 const bool bBeam=Lamp&&Lamp->bOn&&!Lamp->Dead()&&(BeamM<=0.f||To.Size()<=double(BeamM))
  &&FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Cam.Forward.GetSafeNormal(),To.GetSafeNormal()),-1.,1.)))<=double(FMath::Max(BeamDeg,8.f));
 const bool bLit=bSeen&&(bBeam||(Hr>=6.2&&Hr<19.6));
 const bool bUnlit=bSeen&&!bLit;
 if(!SignSays(true,StonesSign,Best,bLit,bUnlit))return;
 // N-70: at most one measured/led thing a night; the night's slot is taken by another place's, the stones lie there unremarked
 if(StonesSign==S47Hive::SignSurvey&&!S47Hive::ThemeFree(StonesNight,StonesAt))return;
 MemorySaid=SaidKey;
 if(StonesSign==S47Hive::SignSurvey)
 {
  S47Hive::NoteSurveySeen(StonesAt,StonesNight);
  S47UfoTropes::NoteStudy(StonesNight,S47Dossier::EStudy::Readings,F.Clock(),&BestXZ,0,FString(),true); // STUDY-20261205 (N-74a): logged where the stones lie, and the night is had
  UE_LOG(LogTemp,Display,TEXT("S47: hive: the player's survey at %s laid out in stones (%d readings)"),*StonesAt,StonesXZ.Num());
 }
 M->UI->Thought(MemoryThought(StonesSign),5.f);
 S47Rumble::Pulse(M,.3f,.18f,S47Rumble::Tick);
 const FString Title=Def(StonesAt)?FString(Def(StonesAt)->Title):Near.Title;
 if(!Title.IsEmpty())
 {
  const FString MemKey=FString::Printf(TEXT("place_%s_remembers_n%d"),*StonesAt,StonesNight);
  if(!F.HasFinding(MemKey))F.RecordEvidence(MemKey,FString::Printf(TEXT("%s. At %s, where I was on another night. %s"),*S47Script::PlayerClock(F.Clock()),*Title,*MemoryLine(StonesSign)));
 }
 UE_LOG(LogTemp,Display,TEXT("S47: place memory: %s, night %d: sign %d seen at %.1f m"),*StonesAt,StonesNight,int32(StonesSign),Best);
}
FS47Places::FBearing FS47Places::StationFix(int32 Day,double Clock,int32 Branches,double FromX,double FromZ,double ToX,double ToZ,float Roll,const FString& Target,float RingRoll)
{
 // Somewhere in the sector, not on its middle line: the roll moves the line up to half the spread either way.
 FBearing B;B.Day=Day;B.Spread=SpreadFor(Branches);B.Az=Whole(AzimuthOf(FromX,FromZ,ToX,ToZ)+(double(Roll)-.5)*B.Spread);B.Target=Target;
 B.Clock=FMath::Max(0.,Clock);B.Until=ColdAt(B.Clock);B.FromX=FromX;B.FromZ=FromZ;
 // D45-20261110: the place itself is kept (never shown exactly) and the circle round it, on the land
 if(FMath::IsFinite(ToX)&&FMath::IsFinite(ToZ)&&S47OpenLand::InRim(ToX,ToZ)){B.bTo=true;B.ToX=ToX;B.ToZ=ToZ;RingOf(B,RingRoll);}
 return B;
}
void FS47Places::FillMap(FS47MapView& View) const{FillMapAt(View,M&&M->Freeform?M->Freeform->Clock():0.);}
void FS47Places::FillMapAt(FS47MapView& View,double Now) const
{
 // The live bearings, newest last, at most six: a cold one is off the map (LOOP-1-20261109: cold by noon).
 TArray<int32> Shown;
 for(int32 I=Fixes.Num()-1;I>=0&&Shown.Num()<6;--I)if(Live(Fixes[I],Now)&&!S47SlipSettled(M,Fixes[I]))Shown.Insert(I,0); // TOM-SLIP-20261117: a settled source's slip is off the map
 double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
 Shown.RemoveAll([this](int32 I){return Fixes[I].bResolved;}); // TOM-SLIPFINDS-20261117: a resolved slip is off the map, wedge and pins
 for(const FBuilt& B:Built)
 {
  if(AtSaro(B.Id))continue;
  const bool bKept=bHasFound(B.Id);
  if(!bKept&&!HeardOf.Contains(B.Id))continue;
  FS47MapPin P;P.East=B.X;P.South=B.Z-SaroZ;const auto* D=S47CountyPlaces::Definition(M,B.Id);P.Label=D?FString(D->Kind):B.Id;P.bHeard=!bKept;
  for(const int32 I:Shown)P.bInSector|=!Followed(Fixes[I])&&InSector(Fixes[I],B.X,B.Z);
  View.Pins.Add(P);
 }
 // MAP-D62-20261112: a slip's circle not yet stood in, its line gone cold, stays on the sheet (FS47PlacesLocalCircleOnSheet), paler,
 // without its wedge; at most two, older than the live ones, so the newest unlooked circle is still the last.
 {
  TArray<int32> Kept;
  for(int32 I=Fixes.Num()-1;I>=0&&Kept.Num()<2;--I)if(!Shown.Contains(I)&&!Live(Fixes[I],Now)&&!S47SlipSettled(M,Fixes[I])&&FS47PlacesLocalCircleOnSheet(Fixes[I],Now,Checked(Fixes[I])))Kept.Insert(I,0);
  for(const int32 I:Kept)
  {
   const FBearing& B=Fixes[I];
   S47FieldMap::FSlipCircle Ring;FS47PlacesLocalEdgeRing(M,B,Ring.X,Ring.Z,Ring.R);Ring.Where=SlipWhere(B);Ring.Fade=.3f; // GEAR-EDGE-20261124
   Ring.Label=FString::Printf(TEXT("Day %d slip"),B.Day);if(B.Clock>=0)Ring.Label+=TEXT(", ")+SlipClock(B.Clock);
   // READABLE-FAR-20261127 (PLAY-1126-05): gone cold unlooked it reads «missed», stood in with nothing come of it «nothing found»
   if(S47ReadableFar::On())
   {
    Ring.Label=S47PlacesLocalCircleName(B);
    const S47ReadableFar::ELook L=S47ReadableFar::Look(false,false,B.bVisited||B.VisitAt>=0);
    Ring.Label+=S47ReadableFar::LabelTail(L,FString());Ring.bEmpty=L==S47ReadableFar::ELook::Empty;Ring.bMissed=L==S47ReadableFar::ELook::Missed;
   }
   S47FieldMap::AddSlipCircle(View,Ring);
  }
 }
 for(const int32 I:Shown)
 {
  const FBearing& B=Fixes[I];
  // D45-20261110: "Day 3 slip, 21:40", not "D3" (it read as a grid square). The pin board leaves out what starts with D: still so.
  // FIX10-9 (→ M3): a line pencilled from a SARO window (FS47Happenings, the figure on the rise; Target WindowTarget) is the eye's, not the truck's.
  FS47MapSector S;S.Az=B.Az;S.Spread=B.Spread;S.Label=!B.bCar?FString::Printf(TEXT("Day %d slip"),B.Day):B.Target==WindowTarget?FString::Printf(TEXT("Day %d window"),B.Day):B.Target.StartsWith(TEXT("note:"))?FString::Printf(TEXT("Day %d: %s"),B.Day,*B.Target.RightChop(5)):FString::Printf(TEXT("Day %d truck"),B.Day); // (UFO-TROPES-20261203: a line with its own words, "note:<words>")
  // FELT-0212 (s47.signal.CrosstalkCross): the wedge is the carrier's, the rim's line EXT-05's, the crossing's circle has its own words
  if(B.Why==NoteXWedge)S.Label=FString::Printf(TEXT("Day %d carrier"),B.Day);
  else if(B.Why==NoteExt05)S.Label=FString::Printf(TEXT("Day %d EXT-05"),B.Day);
  else if(B.Why==NoteXCross)S.Label=CrossLabel(B.WedgeDay,B.Day);
  // NIGHT-20261110: the pencilled wedge carries the hour the slip was taken (as the slip has it); an older bearing has none.
  if(B.Clock>=0)S.Label+=TEXT(", ")+SlipClock(B.Clock);
  S.bFrom=B.bCar;S.FromX=B.FromX;S.FromZ=B.FromZ;
  // The pencil pales as it cools, never quite away while it is live.
  S.Fade=float(.3+.7*Freshness(B,Now));
  // MISSION-CIRCLE-20261116 (Tom, d76: the circle stayed at the windmill after the second fix sent him on): a slip the mission has
  // followed up keeps only its circle, ticked and pale, «followed up»; no wedge to drive along. The farm's circle comes below.
  if(Followed(B))
  {
   if(B.bRing&&!S47FieldMap::DoneCirclesOn()) // MAP-DONE-CIRCLES-20261124: with it on, drawn below with every done circle
   {
    S47FieldMap::FSlipCircle Ring;FS47PlacesLocalEdgeRing(M,B,Ring.X,Ring.Z,Ring.R);Ring.Label=S.Label+TEXT(", followed up");Ring.Where=SlipWhere(B);Ring.Fade=.3f;Ring.bChecked=true;
    S47FieldMap::AddSlipCircle(View,Ring);
   }
   // FIRSTHOUR-20261122: the noon line stays drawn while the first night's burst lies along it (its B1 wedge inside this one)
   if(!B.bCar&&M->Freeform->Happenings&&M->Freeform->Happenings->FirstHourKeepsWedge(B.Day,Now))View.Sectors.Add(S);
   continue;
  }
  // TOM-SLIPFINDS-20261117 (Tom: the red circle stayed after Saucer Rock was found): a slip whose place has been looked at is done with
  if(B.bResolved)continue;
  if(B.Why!=NoteXCross)View.Sectors.Add(S); // FELT-0212: the crossing's circle has no wedge of its own (its two lines are drawn)
  // D45-20261110: the slip's circle on the sheet, with the wedge's own label, ticked once stood in (or its place found)
  if(!B.bCar&&B.bRing)
  {
   S47FieldMap::FSlipCircle Ring;FS47PlacesLocalEdgeRing(M,B,Ring.X,Ring.Z,Ring.R);Ring.Label=S.Label;Ring.Where=SlipWhere(B);Ring.Fade=S.Fade; // GEAR-EDGE-20261124
   Ring.bChecked=Checked(B);
   // READABLE-FAR-20261127 (PLAY-1126-05, Tom: «det er ingen indikasjon»): what it is and till when, «Day 5 call-in, 23:39, good till 02:09»
   if(S47ReadableFar::On()&&!Ring.bChecked)Ring.Label=S47PlacesLocalCircleName(B)+S47ReadableFar::LabelTail(S47ReadableFar::ELook::Open,B.Until>=0?SlipClock(B.Until):FString());
   if(!Ring.bChecked||!S47FieldMap::DoneCirclesOn())S47FieldMap::AddSlipCircle(View,Ring); // MAP-DONE-CIRCLES-20261124: a done one below
  }
 }
 // MAP-DONE-CIRCLES-20261124 (Tom, day 2: «there are still two red circles even though I have taken them?»; s47.map.DoneCircles): a
 // slip's circle whose job is done (its place found, followed up, resolved, its source put right: Checked) is a thin grey ring with its
 // label struck through from then to the next 08:00 (S47FieldMap::CircleState), live or not; the newest four. An older bearing (no
 // time) has none.
 if(S47FieldMap::DoneCirclesOn())
 {
  int32 Grey=0;
  for(int32 I=Fixes.Num()-1;I>=0&&Grey<4;--I)
  {
   const FBearing& B=Fixes[I];
   if(B.bCar||!B.bRing||B.Clock<0||!Checked(B))continue;
   if(S47FieldMap::CircleState(true,FMath::Max(B.Clock,B.VisitAt),Now,B.Until)!=S47FieldMap::ECircleState::Grey)continue;
   S47FieldMap::FSlipCircle Ring;FS47PlacesLocalEdgeRing(M,B,Ring.X,Ring.Z,Ring.R);Ring.Where=SlipWhere(B);Ring.Fade=.3f;Ring.bChecked=true;
   Ring.Label=FString::Printf(TEXT("Day %d slip"),B.Day)+TEXT(", ")+SlipClock(B.Clock);
   if(Followed(B))Ring.Label+=TEXT(", followed up");
   S47FieldMap::AddSlipCircle(View,Ring);++Grey;
  }
 }
 for(int32 A=0;A<Shown.Num();++A)for(int32 C=A+1;C<Shown.Num();++C)
 {
  FVector2D At;
  if(!Followed(Fixes[Shown[A]])&&!Followed(Fixes[Shown[C]])&&Cross(Fixes[Shown[A]],Fixes[Shown[C]],At)&&S47OpenLand::InRim(At.X,At.Y))View.Crossings.Add(At);
 }
 // MISSION-CIRCLE-20261116: where the planned mission's second fix points (the Alderete place), a red circle of its own, the newest
 // on the sheet so the map opens on it; ticked once the player has been at the house or the yard.
 if(M&&M->Freeform&&M->Freeform->Director)
 {
  double Cx=0,Cz=0,Cr=0;FString Label;bool bDone=false;
  if(M->Freeform->Director->MissionCircle(Cx,Cz,Cr,Label,bDone))
  {
   FBearing At;At.bRing=true;At.RingX=Cx;At.RingZ=Cz;At.RingR=Cr;
   S47FieldMap::FSlipCircle Ring;Ring.X=Cx;Ring.Z=Cz;Ring.R=Cr;Ring.Label=Label;Ring.Where=SlipWhere(At);Ring.Fade=1.f;Ring.bChecked=bDone;
   S47FieldMap::AddSlipCircle(View,Ring);
  }
 }
}
// D45-20261110 (Tom: the slip read strangely): the field record and the toast in plain words, the same for a registration and the week's
// case: which way, give or take how much, when, that it is a direction only, and that the circle on the map is where to look.
static FString FS47PlacesLocalSlipRecord(const FString& Lead,const FS47Places::FBearing& B,double Clock)
{
 return FString::Printf(TEXT("%s: about %03.0f degrees from SARO (%s), give or take %.0f, at %s. It only gives a direction; it doesn't say how far out it is or what it is. %s"),
  *Lead,B.Az,*S47FieldMap::Compass(B.Az),B.Spread,*FS47Places::SlipClock(Clock),
  B.bRing?*FString::Printf(TEXT("The area to search is circled on the map, %s, until noon."),*FS47Places::SlipWhere(B)):TEXT("It's pencilled on the map until noon."));
}
static FString FS47PlacesLocalSlipToast(const FS47Places::FBearing& B,bool bSlip)
{
 return FString::Printf(TEXT("%sThe array picked up something about %03.0f degrees from the station (%s), give or take %.0f. %s (%s)."),bSlip?TEXT("PRINTER / Bearing slip printing. "):TEXT(""),
  B.Az,*S47FieldMap::Compass(B.Az),B.Spread,B.bRing?TEXT("It's circled on your map"):TEXT("It's pencilled on your map"),*FS47PlacesLocalMapKey());
}
static FString FS47PlacesLocalMended(int32 Branches)
{
 return Branches<=0?FString(TEXT("With no branch of the array repaired, the array still picked up something away from where the dishes were pointed, though only roughly"))
  :FString::Printf(TEXT("With %d %s of the array repaired, the array picked up something away from where the dishes were pointed"),Branches,Branches==1?TEXT("branch"):TEXT("branches"));
}
FString FS47Places::CarefulLine(const FHeld& H)
{
 // LOOP-CAREFUL-PAYS-20261113: what made the area narrower, in the terminal's words; with neither, how it could have been
 const FString Who=(H.Why&3)==3?FString(TEXT("HAND FIX / MARKS TIGHT")):(H.Why&1)?FString(TEXT("HAND FIX")):(H.Why&2)?FString(TEXT("MARKS TIGHT")):FString();
 if(Who.IsEmpty()&&H.Branches>=4)return FString(); // nothing could have made it narrower
 if(Who.IsEmpty())return (H.Why&4)?FString(TEXT("A SKY FIX MADE BY HAND AND MARKS SET CLOSE ROUND THE EXTRA TICKS EACH MAKE THE AREA ONE STEP NARROWER."))
  :FString(TEXT("A SKY FIX MADE BY HAND MAKES THE AREA ONE STEP NARROWER."));
 if(H.Steps<=0)return Who+TEXT(": THE AREA IS ALREADY AS NARROW AS THE ARRAY GIVES.");
 return Who+(H.Steps>=2?TEXT(": AREA NARROWER BY TWO STEPS."):TEXT(": AREA NARROWER BY ONE STEP."));
}
FString FS47Places::TieLine(const FHeld& H)
{
 // LOOP-SLIP-IN-PACKET-20261113: the bearing and this take. Only when the take was odd because of what is out tonight and the slip
 // points at that same thing does it say they belong together, in the operator's own marks if he set them. Never what it is.
 if(H.bSame&&H.bOwnMarks)
 {
  // (read as digits: 14.7 or 4.7 says a 47 as well as 47.0 does; REVIEW-20261113: the shared rule, S47Script::TapeSeconds)
  const FString In=S47Script::TapeSeconds(H.MarkIn),Out=S47Script::TapeSeconds(H.MarkOut);
  const FString Digits=(In+TEXT(" ")+Out).Replace(TEXT("."),TEXT(""));
  if(!Digits.Contains(TEXT("47"))&&In!=TEXT("8.15")&&Out!=TEXT("8.15"))
   return FString::Printf(TEXT("THE EXTRA TICKS BETWEEN YOUR MARK IN AT %s S AND YOUR MARK OUT AT %s S CAME IN ON THIS BEARING."),*In,*Out);
  return TEXT("THE EXTRA TICKS BETWEEN YOUR MARK IN AND YOUR MARK OUT CAME IN ON THIS BEARING.");
 }
 if(H.bSame)return TEXT("THE EXTRA TICKS ON THIS TAKE CAME IN ON THIS BEARING.");
 return TEXT("LOGGED AS THIS TAKE WAS REGISTERED. IT DOES NOT SAY THE TWO ARE THE SAME.");
}
FString FS47Places::PacketSection(const FBearing& B,const FHeld& H)
{
 // LOOP-SLIP-IN-PACKET-20261113 (→ M3): the slip's own words as the packet's last section, under a plain head
 TArray<FString> L={TEXT("OFF-BEAM BEARING"),SlipLine(B),
  TEXT("THE ARRAY PICKED UP SOMETHING AWAY FROM WHERE THE DISHES WERE POINTED. IT GIVES A DIRECTION ONLY. IT DOES NOT SAY HOW FAR OUT IT IS OR WHAT IT IS.")};
 if(H.bExtra)L.Add(S47Dossier::ExtraSlipWords());
 L.Add(SlipNote(B,H.Branches));
 if(const FString Careful=CarefulLine(H);!Careful.IsEmpty())L.Add(Careful);
 L.Add(TieLine(H));
 return FString::Join(L,TEXT("\n"));
}
FString FS47Places::PacketSection(const FString& Job) const
{
 const FHeldFix* H=Held.FindByPredicate([&Job](const FHeldFix& X){return X.Info.Job==Job;});
 return H?PacketSection(H->B,H->Info):FString();
}
bool FS47Places::ReleasePacket(const FString& Job,FString* OutPage,int32* OutDay,bool* bOutExtra,double AtClock)
{
 const int32 I=Held.IndexOfByPredicate([&Job](const FHeldFix& X){return X.Info.Job==Job;});
 if(I==INDEX_NONE)return false;
 FHeldFix H=Held[I];Held.RemoveAt(I);
 // REVIEW-20261113: a packet fetched after the bearing's noon brings it live until the next noon, not already cold
 const double Now=AtClock>=0?AtClock:M&&M->Freeform?M->Freeform->Clock():-1;
 if(Now>=0&&H.B.Until>=0&&H.B.Until<=Now+3600.)H.B.Until=FMath::Max(H.B.Until,ColdAt(Now));
 if(OutPage)*OutPage=PacketSection(H.B,H.Info);
 if(OutDay)*OutDay=H.B.Day;
 if(bOutExtra)*bOutExtra=H.Info.bExtra;
 // on the map now (as live as its noon allows), and in the field record and the toast as a slip's would have been at the registration
 Fixes.Add(H.B);while(Fixes.Num()>MaxFixes)Fixes.RemoveAt(0);
 if(M&&M->Freeform)
 {
  const FString ExtraWhy=H.Info.bExtra?S47Dossier::ExtraToast()+TEXT(" "):FString();
  M->Freeform->RecordEvidence(FString::Printf(TEXT("bearing_d%d%s"),H.B.Day,H.Info.bExtra?TEXT("_more"):TEXT("")),ExtraWhy+FS47PlacesLocalSlipRecord(FS47PlacesLocalMended(H.Info.Branches),H.B,H.B.Clock>=0?H.B.Clock:M->Freeform->Clock()));
  if(M->UI)M->UI->Toast(ExtraWhy+TEXT("ANOMALY PACKET / Its last page is the bearing. ")+FS47PlacesLocalSlipToast(H.B,false),6);
  // FIRSTHOUR-20261122 (d176): the first day's discrepancy brings the noon line in its packet (FirstPulseDue): the beat as at the printer
  // (AfterRegistered), read on paper
  if(M->Freeform->Happenings&&!H.B.bCar&&H.B.Day==1&&H.B.Target==ArcPlace(M->Freeform->Seed()))M->Freeform->Happenings->FirstHourBeat(TEXT("noon_slip"),FS47Happenings::EFirstHow::Text);
  // HIVE-PLACES-20261201: a leak's bearing, collected with its packet, marks its act's place (nothing for another source)
  if(H.Info.bSame&&!H.B.SourceId.IsEmpty())M->Freeform->CrosstalkLeakTracked(H.B.SourceId);
 }
 UE_LOG(LogTemp,Display,TEXT("S47: bearing held for %s released with its packet: %.0f within %.0f toward %s"),*Job,H.B.Az,H.B.Spread,*H.B.Target);
 if(M)M->RequestAutosave();
 return true;
}
bool FS47Places::AfterRegistered(bool bAnomaly,const FTake* Packet)
{
 if(!M||!M->Freeform||!M->Freeform->RulesLive()||!M->Freeform->Field)return false;
 auto& F=*M->Freeform;
 const auto& Wear=F.Field->ArrayWear();
 const int32 Branches=Wear.bActive?Wear.Restored.Num():0;
 // LOOP-1-20261109: a discrepancy points out even with no branch mended (wide); routine work only through a mended branch.
 if(!Gives(bAnomaly,Branches))return false;
 const double Now=F.Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 // FIELD-SOURCES-20261114 trinn 2: the take's own source. Equipment has no direction to give (the ticks reach every arm at once: the
 // packet says so, FS47FreeformSession::PulsePacketLine) and a source that has had its one bearing gets no other (Tom 14 November,
 // point 8); neither spends the night's pointing-out. A transmitter's bearing points at its rig, first of all.
 using ECause=FS47FieldSources::ECause;
 const FS47FieldSources::FSource* Pulse=Packet&&!Packet->SourceId.IsEmpty()&&F.SourcesLive()?F.FieldSources.Find(Packet->SourceId):nullptr;
 if(Pulse&&Pulse->Kind!=FS47FieldSources::PulseKind)Pulse=nullptr; // the night's lead (the unknown out tonight) goes the old way
 const ECause PulseCause=Pulse?FS47FieldSources::CauseOf(Pulse->Cause):ECause::None;
 if(Pulse&&(PulseCause==ECause::Equipment||F.FieldSources.Pointed(Pulse->Id)))
 {
  UE_LOG(LogTemp,Display,TEXT("S47: bearing: none for %s (source %s, %s)"),*Packet->Job,*Pulse->Id,PulseCause==ECause::Equipment?TEXT("no direction to give"):TEXT("it has had its one"));
  return false;
 }
 // At most the night's cap at SARO points out at the land: the Director holds it (director.json point_out_cap, trinn 2; one per source).
 // D45-20261110 (D45-26): on the first day a slip in daylight (FreeSlip), or any slip on the first night while the array's burst is still
 // to come (FS47Happenings::FirstBurstOwed), is once that day and leaves the night's one pointing-out to the burst.
 const bool bFree=FreeSlip(Night,Now)||(F.Happenings&&F.Happenings->FirstBurstOwed(Night));
 // LOOP-DOSSIER-GIVES-20261113 (→ M3, M4): a file of the unknown brought to MARKS gives one more than that, once (FS47Dossier::Grant):
 // the night's own is spent, and this is the extra. Never on the first day's free slips, never on the big night (DossierExtraOpen, and
 // BigOwns); the tiers and the target order are as ever. Only this slip takes it: the burst and the lights still see the night spent.
 // PT-FEEDER-20261109: the big night's night is its own (FS47Happenings::BigOwns): it points, nothing else does, before it or after.
 const bool bSpent=bFree?LastFixDay==F.Day():(F.Director?!F.Director->MayPointOut(Night):LastFixDay==F.Day());
 const int32 Allowed=SlipAllowed(bFree,bSpent,F.DossierExtraOpen(Night),F.Happenings&&F.Happenings->BigOwns(Night));
 if(Allowed==0)return false;
 const bool bExtra=Allowed==2;
 // The extra slip keeps the same order of what it points at, past whatever tonight's slips from SARO have pointed at already.
 // (LOOP-SLIP-IN-PACKET-20261113: a bearing still held for its packet counts as pointed at)
 const auto Fresh=[this,&F,bExtra](const FString& Name){return !bExtra||(!Fixes.ContainsByPredicate([&F,&Name](const FBearing& Had){return !Had.bCar&&Had.Day==F.Day()&&Had.Target==Name;})
  &&!Held.ContainsByPredicate([&F,&Name](const FHeldFix& Had){return Had.B.Day==F.Day()&&Had.B.Target==Name;}));};
 double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
 // What is off the main beam tonight: the marks, if there are any and their tier allows it at this hour (director.json: before
 // midnight only what can be explained away); otherwise something out on the land nobody has looked at.
 FString Target;double ToX=0,ToZ=0;bool bHave=false;
 // FIELD-SOURCES-20261114 trinn 2: the transmitter's rig, where it stands (its tier is the land's own: it is a thing on the ground)
 bool bPulseAim=false;
 // HIVE-PLACES-20261201 (s47.hive.JobLeak): the hive's leak, where its act will be (an event place of the land)
 {
  FName LeakAct;int32 LeakSlot=-1;
  if(Pulse&&S47Crosstalk::JobLeakOn()&&S47Crosstalk::LeakOf(Pulse->Signature,LeakAct,LeakSlot)&&F.EventPlaces)if(const FS47EventPlace* LeakAt=F.EventPlaces->Find(Pulse->Place))
  {
   Target=LeakAt->Title;ToX=Pulse->X;ToZ=Pulse->Z;bHave=bPulseAim=Fresh(Target);
  }
 }
 if(!bHave&&Pulse&&PulseCause==ECause::Transmitter)if(const FDef* Rig=Def(Pulse->Place))
 {
  Target=Rig->Title;ToX=Pulse->X;ToZ=Pulse->Z;bHave=bPulseAim=Fresh(Target);
 }
 if(!bHave&&F.FarmSite&&F.FarmSite->Armed())
 {
  const FString Why=F.FarmSite->FieldVisit()?TEXT("field_visit"):F.FarmSite->PlaceId()==TEXT("farm")?TEXT("farm_lights"):TEXT("town_lights");
  if((!F.Director||F.Director->MayPointAt(Why,Now,Night))&&Fresh(F.FarmSite->PlaceTitle()))
  {
   const FVector C=F.FarmSite->Centre();const FVector Road=S47Legs::ORIGINS(TEXT("road"));
   Target=F.FarmSite->PlaceTitle();
   if(F.FarmSite->PlaceId()==TEXT("farm"))bHave=S47OpenLand::RoadOf(TEXT("saro"),C.X,C.Z,ToX,ToZ);
   else{ToX=C.X-Road.X;ToZ=C.Z-Road.Z;bHave=true;}
  }
 }
 // CHAIN-1-20261109: then what is really out there tonight (FS47Happenings::OutTonight): what has come and nobody has been out to,
 // or the night's lead at the place drawn for it at dusk, which may be any place on the list of event places. Its tier is asked
 // the same way. Only with neither, as before: a place on the land nobody has looked at. Nothing is made up for a quiet night.
 const bool bMarks=bHave;bool bTonight=false,bAhead=false;FString TonightEvent;double TonightX=0,TonightZ=0;
 if(!bHave&&F.Happenings)
 {
  FString Event,Title;double X=0,Z=0;
  // FIELD-SOURCES-20261114 trinn 2 (point 8): one bearing per source; the lead that has had its own is passed by
  const bool bFits=F.Happenings->OutTonight(Night,Event,Title,X,Z,bAhead)&&(!F.Director||F.Director->MayPointAt(Event,Now,Night))&&Fresh((Title.IsEmpty()?Event:Title).Left(64));
  const FS47FieldSources::FSource* Had=bFits&&F.SourcesLive()?F.FieldSources.FindFor(Night,Event):nullptr;
  if(bFits&&!(Had&&F.FieldSources.Pointed(Had->Id)))
  {
   Target=(Title.IsEmpty()?Event:Title).Left(64);ToX=X;ToZ=Z;bHave=bTonight=true;
   TonightEvent=Event;TonightX=X;TonightZ=Z; // FIELD-SOURCES-20261114 trinn 1
  }
  else bAhead=false;
 }
 // D45-20261110 (D45-26): on the first night the line the night's burst will come back on (ArcPlace), inside the rim.
 bool bArc=false;
 if(!bHave&&Night==1){Target=ArcPlace(F.Seed());bHave=bArc=!Target.IsEmpty()&&Fresh(Target)&&Spot(Target,ToX,ToZ)&&S47OpenLand::InRim(ToX,ToZ);}
 if(!bHave){Target=NextUnknown(F.Day());bHave=!Target.IsEmpty()&&Fresh(Target)&&Spot(Target,ToX,ToZ);}
 // T16-17 (→ M1, "the bearings run out"): every place found or heard of, the slip still points: at the place where the next
 // morning's trace will stand (DayTrace; the day turns at 08:00, so whether it is taken before midnight or after, that is Day+1).
 // The drive is the same as ever: be there by daylight before noon and look closer. Nothing new is saved.
 bool bTrace=false;
 if(!bHave){Target=TracePlace(F.Seed(),F.Day()+1);bHave=bTrace=!Target.IsEmpty()&&Fresh(Target)&&Spot(Target,ToX,ToZ)&&S47OpenLand::InRim(ToX,ToZ);}
 if(!bHave)return false;
 // LOOP-CAREFUL-PAYS-20261113 (→ M3, M2): a discrepancy worked with care (a sky fix by hand, marks tight round the ticks) narrows the
 // search one step each, on the mended branches' own ladder (SpreadFor, and with it RingFor and RingOf), never past the narrowest.
 const bool bPacket=Packet&&!Packet->Job.IsEmpty();
 const int32 Steps=bPacket?StepsTaken(Branches,CarefulSteps(Packet->bHandFix,Packet->bTightMarks)):0;
 // PHOTO-LOOP-20261122 (s47.photo.NarrowAfterMiss): after two trips out that brought nothing back, one step more on the same ladder (never
 // past the narrowest; not the first night's line, which keeps its own); spent below, once the bearing is given
 const int32 Miss=!bArc&&NarrowDue()&&Branches+Steps<4?1:0;
 const double Spread=SpreadFor(Branches+Steps+Miss);
 FBearing B=StationFix(F.Day(),Now,Branches+Steps+Miss,SaroX,SaroZ,ToX,ToZ,FS47NightRhythm::Roll(F.Seed(),F.Day(),bExtra?0x4245415bu:0x4245415au),Target,FS47NightRhythm::Roll(F.Seed(),F.Day(),bExtra?0x52494e48u:0x52494e47u));
 B.bNarrowed=Miss>0;
 // FIELD-SOURCES-20261114 trinn 1: a slip at what is out there tonight names its source (the take's, when it was odd because of it)
 if(bTonight){B.SourceId=F.SourceFor(Night,TonightEvent,Target,TonightX,TonightZ);F.SourceLink(B.SourceId,TEXT("bearing"),Target);
  if(bPacket&&Packet->bOut&&!Packet->SourceId.IsEmpty()&&Packet->SourceId!=B.SourceId)UE_LOG(LogTemp,Display,TEXT("S47: bearing toward %s names source %s, the take of %s had %s"),*Target,*B.SourceId,*Packet->Job,*Packet->SourceId);}
 if(bArc){B.Az=ArcBearing(F.Seed(),SaroX,SaroZ,ToX,ToZ,Spread);RingOf(B,FS47NightRhythm::Roll(F.Seed(),F.Day(),0x52494e47u));ArcRing(B);} // the line's own number; D48-20261110: a small circle on the place
 // FIELD-SOURCES-20261114 trinn 2: a slip at the pulse's own place (the rig, or the first night's line for the unknown) names its source
 if(Pulse&&(bPulseAim||(bArc&&Pulse->Place==ArcPlace(F.Seed())))){B.SourceId=Pulse->Id;F.SourceLink(B.SourceId,TEXT("bearing"),Target);}
 // ARRAY-WORK-20261120 (s47.array.Sectors): a bearing is only fixed from a sector with a working antenna (the core's cone always; the
 // first day's free slips and the first night's line always). Missed, nothing is spent: the night's pointing-out stays for another.
 if(!bFree&&!bArc&&F.Field&&!F.Field->SkyHeard(B.Az))
 {
  const int32 Sector=S47ArrayWork::SectorBranch(B.Az);const TCHAR* Deaf=FS47ArrayWear::Branches().IsValidIndex(Sector)?FS47ArrayWear::Branches()[Sector].Title:TEXT("BRANCH");
  // LOOP-ARRAYPULLS-20261124 (s47.loop.ArrayPulls): the packet names the branch, its fault and its parts (S47LoopLedger::DeafSection, at
  // the collect); the OPS toast, said every night before, once a week of nights. Off: the toast every time, nothing kept, as before.
  const bool bPulls=S47LoopLedger::ArrayPulls();
  // review 1: weekly only when the packet will name the branch; with no packet (a routine card, FirstHourDev/Test) the toast is the only word
  const bool bNamed=bPulls&&bPacket&&FS47ArrayWear::Branches().IsValidIndex(Sector);
  if(bNamed){DeafJob=Packet->Job.Left(64);DeafBranch=FS47ArrayWear::Branches()[Sector].Id;DeafAz=B.Az;}
  const bool bSay=S47LoopLedger::DeafToastDue(bPulls,bNamed,Night,DeafWeek);
  if(bSay&&bNamed)DeafWeek=S47LoopLedger::WeekOf(Night);
  if(bSay&&M->UI)M->UI->Toast(FString::Printf(TEXT("OPS / The take pointed off toward %s, but no antenna there is working to fix a bearing: the %s is out."),*S47ArrayWork::SkyWord(B.Az),Deaf),6);
  UE_LOG(LogTemp,Display,TEXT("S47: bearing: %.0f toward %s not fixed: the %s sector has no working antenna%s%s"),B.Az,*Target,Deaf,bSay?TEXT(""):TEXT(" (toast said this week)"),bNamed?*FString::Printf(TEXT(", packet of %s names it"),*Packet->Job):TEXT(""));
  if(bPulls)M->RequestAutosave();
  return false;
 }
 const FString HeardOn=F.Field?F.Field->HeardBy(B.Az,uint32(F.Seed())^uint32(F.Day())*7919u):FString();
 // The night's pointing-out is spent here, at the registration, as ever (LOOP-SLIP-IN-PACKET-20261113: a slip held for its packet too).
 LastFixDay=F.Day();
 if(Miss>0)NarrowSpent(TEXT("a slip from SARO")); // PHOTO-LOOP-20261122: given, the narrower step is spent
 if(F.Director&&!bFree&&!bExtra)F.Director->NotePointOut(Night);
 if(bExtra)F.DossierSpendExtra(Night); // once: it is printed
 if(bAhead)F.Happenings->PointedTonight(Night);
 if(bPacket)
 {
  // LOOP-SLIP-IN-PACKET-20261113 (→ M3): the last page of the job's packet; the map, the record and the toast when it is collected
  FHeldFix H;H.B=B;H.Info.Job=Packet->Job.Left(64);H.Info.Branches=Branches;H.Info.Steps=Steps;H.Info.Why=uint8((Packet->bHandFix?1:0)|(Packet->bTightMarks?2:0)|(Packet->bTicks?4:0));H.Info.bExtra=bExtra;
  // the take was odd because of what is out tonight, and the slip points at that same thing (not at marks standing somewhere else)
  H.Info.bSame=(Packet->bOut&&bTonight)||bPulseAim;
  H.Info.bOwnMarks=Packet->bOwnMarks&&Packet->MarkIn>=0&&Packet->MarkOut>Packet->MarkIn;H.Info.MarkIn=H.Info.bOwnMarks?Packet->MarkIn:-1;H.Info.MarkOut=H.Info.bOwnMarks?Packet->MarkOut:-1;
  Held.RemoveAll([&H](const FHeldFix& X){return X.Info.Job==H.Info.Job;});
  Held.Add(H);while(Held.Num()>MaxHeld)Held.RemoveAt(0);
  if(DeafJob==H.Info.Job){DeafJob.Reset();DeafBranch.Reset();} // LOOP-ARRAYPULLS-20261124: it got its bearing after all
  UE_LOG(LogTemp,Display,TEXT("S47: bearing: %.0f within %.0f toward %s held for the packet of %s, %d branches, %d careful steps (why %d), same %d, night %d"),B.Az,Spread,*Target,*H.Info.Job,Branches,Steps,int32(H.Info.Why),H.Info.bSame?1:0,Night);
  M->RequestAutosave();
  return true;
 }
 Fixes.Add(B);while(Fixes.Num()>MaxFixes)Fixes.RemoveAt(0);
 if(bPulseAim)F.CrosstalkLeakTracked(B.SourceId); // HIVE-PLACES-20261201: a leak's bearing marks its act's place (nothing for another source)
 // LOOP-DOSSIER-GIVES-20261113: the extra slip is a record and a paper of its own, and says why there is one, in the station's words
 const FString ExtraWhy=bExtra?S47Dossier::ExtraToast()+TEXT(" "):FString();
 F.RecordEvidence(FString::Printf(TEXT("bearing_d%d%s"),F.Day(),bExtra?TEXT("_more"):TEXT("")),ExtraWhy+FS47PlacesLocalSlipRecord(FS47PlacesLocalMended(Branches),B,Now));
 // The slip on the OPS printer, collected there like the result sheets (behind any job's paper).
 const FString Heard=HeardOn.IsEmpty()?FString():FString::Printf(TEXT("\nHEARD ON %s"),*HeardOn); // ARRAY-WORK-20261120: the dish that heard it
 if(!HeardOn.IsEmpty())F.AppendFinding(FString::Printf(TEXT("bearing_d%d%s"),F.Day(),bExtra?TEXT("_more"):TEXT("")),FString::Printf(TEXT(" Heard on %s."),*HeardOn));
 const bool bSlip=F.QueueBearingSlip(B.Day,SlipLine(B),(bExtra?S47Dossier::ExtraSlipWords()+TEXT("\n")+SlipNote(B,Branches):SlipNote(B,Branches))+Heard,bExtra);
 if(M->UI)M->UI->Toast(ExtraWhy+FS47PlacesLocalSlipToast(B,bSlip),6);
 if(bArc&&F.Happenings)F.Happenings->FirstHourBeat(TEXT("noon_slip"),bSlip?FS47Happenings::EFirstHow::Heard:FS47Happenings::EFirstHow::Seen); // FIRSTHOUR-20261122: the line the night comes back on
 UE_LOG(LogTemp,Display,TEXT("S47: bearing: %.0f within %.0f toward %s (%s), %d branches, %s, night %d; circle %.0f %.0f r%.0f, on the land %d%s"),B.Az,Spread,*Target,SlipPoints(bMarks,bTonight,true)==1?TEXT("marks"):SlipPoints(bMarks,bTonight,true)==2?(bAhead?TEXT("tonight's, still to come"):TEXT("tonight's, out there now")):bArc?TEXT("the first night's line"):SlipPoints(false,false,false,bTrace)==4?TEXT("where the morning's trace will be"):TEXT("a place not looked at"),Branches,bAnomaly?TEXT("a discrepancy"):TEXT("routine"),Night,B.RingX,B.RingZ,B.RingR,B.bRing&&S47OpenLand::InRim(B.RingX,B.RingZ,B.RingR)?1:0,bFree?TEXT("; the night's pointing-out left for the burst"):TEXT(""));
 M->RequestAutosave();
 return true;
}
bool FS47Places::PointAt(const FString& Target,double ToX,double ToZ)
{
 if(!M||!M->Freeform||!M->Freeform->RulesLive()||!M->Freeform->Field||Target.IsEmpty())return false;
 auto& F=*M->Freeform;
 const auto& Wear=F.Field->ArrayWear();
 const int32 Branches=Wear.bActive?Wear.Restored.Num():0;
 const double Now=F.Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 if(F.Director?!F.Director->MayPointOut(Night):LastFixDay==F.Day())return false;
 double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
 // PHOTO-LOOP-20261122 (s47.photo.NarrowAfterMiss): after two empty trips, one step more on the same ladder, spent as it is given
 const int32 Miss=NarrowDue()&&Branches<4?1:0;
 const double Spread=SpreadFor(Branches+Miss);
 FBearing B=StationFix(F.Day(),Now,Branches+Miss,SaroX,SaroZ,ToX,ToZ,FS47NightRhythm::Roll(F.Seed(),F.Day(),0x5745454bu),Target,FS47NightRhythm::Roll(F.Seed(),F.Day(),0x52494e47u));
 B.bNarrowed=Miss>0;
 Fixes.Add(B);while(Fixes.Num()>MaxFixes)Fixes.RemoveAt(0);
 LastFixDay=F.Day();
 if(Miss>0)NarrowSpent(TEXT("the week's case"));
 // FIELD-SOURCES-20261114 trinn 2: with a cap of more than one a night, the week's case still has its night to itself (no slip after it)
 if(F.Director)F.Director->FillPointOuts(Night);
 F.RecordEvidence(FString::Printf(TEXT("bearing_d%d"),F.Day()),FS47PlacesLocalSlipRecord(TEXT("Tonight the array picked up something on its own, away from where the dishes were pointed"),B,Now));
 const bool bSlip=F.QueueBearingSlip(B.Day,SlipLine(B),SlipNote(B,Branches));
 if(M->UI)M->UI->Toast(FS47PlacesLocalSlipToast(B,bSlip),6);
 UE_LOG(LogTemp,Display,TEXT("S47: bearing: %.0f within %.0f toward %s, %d branches, the week's case, night %d; circle %.0f %.0f r%.0f"),B.Az,Spread,*Target,Branches,Night,B.RingX,B.RingZ,B.RingR);
 M->RequestAutosave();
 return true;
}
// ---- LOOP-R2-NOTE-20261116: a circle pencilled from a paper, not printed by the array ----
bool FS47Places::NoteCircle(const FString& Why,const FString& Target,double ToX,double ToZ,double Clock,int32 Day,double Spread,double LiveFor)
{
 if((Why!=NoteFile&&Why!=NoteSide&&Why!=NoteCare&&Why!=NoteCrosstalk&&Why!=NoteLog)||Target.IsEmpty()||!FMath::IsFinite(ToX)||!FMath::IsFinite(ToZ)||!FMath::IsFinite(Clock)||!S47OpenLand::InRim(ToX,ToZ)||HasNote(Why,Day))return false;
 double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
 FBearing B;B.Day=FMath::Max(1,Day);B.Spread=FMath::Clamp(Spread,4.,40.);B.Az=Whole(AzimuthOf(SaroX,SaroZ,ToX,ToZ));B.Target=Target;B.Why=Why;
 B.Clock=FMath::Max(0.,Clock);B.Until=B.Clock+FMath::Clamp(LiveFor,3600.,7*86400.);B.FromX=SaroX;B.FromZ=SaroZ;
 B.bTo=true;B.ToX=ToX;B.ToZ=ToZ;
 // the circle on the place, as the first day's is: a paper says where, not roughly which way
 const double Room=FMath::Min(FMath::Min(ToX-S47OpenLand::RimX0,S47OpenLand::RimX1-ToX),FMath::Min(ToZ-S47OpenLand::RimZ0,S47OpenLand::RimZ1-ToZ));
 B.RingX=ToX;B.RingZ=ToZ;B.RingR=FMath::Clamp(Room-20,60.,RingFor(B.Spread));B.bRing=true;
 Fixes.Add(B);while(Fixes.Num()>MaxFixes)Fixes.RemoveAt(0);
 if(Why==NoteCrosstalk)bXCircled=true; // FELT-0212: the circle learned first, then the wedges
 UE_LOG(LogTemp,Display,TEXT("S47: pencilled circle (%s) toward %s, day %d: %03.0f degrees, circle %.0f %.0f r%.0f, live %.1f h"),*Why,*Target,B.Day,B.Az,B.RingX,B.RingZ,B.RingR,(B.Until-B.Clock)/3600.);
 if(M)M->RequestAutosave();
 return true;
}
bool FS47Places::HasNote(const FString& Why,int32 Day) const
{
 return Fixes.ContainsByPredicate([&](const FBearing& B){return B.Why==Why&&(Day<0||B.Day==Day);});
}
// ---- PHOTO-LOOP-20261122 (S47PhotoLoop.h): a circle from a call, and the trips ----
bool FS47Places::CallCircle(const FString& Target,double ToX,double ToZ,double Clock,int32 Day,double Spread,double AzOff,float RingRoll,double LiveFor)
{
 if(Target.IsEmpty()||!FMath::IsFinite(ToX)||!FMath::IsFinite(ToZ)||!FMath::IsFinite(Clock)||!FMath::IsFinite(Spread)||!FMath::IsFinite(AzOff)||!S47OpenLand::InRim(ToX,ToZ)||HasNote(NoteCall,FMath::Max(1,Day)))return false;
 double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
 // ANYWHERE: where he saw it from is not where it is: off the true line (AzOff), the circle round it but not on it (RingOf)
 FBearing B;B.Day=FMath::Max(1,Day);B.Spread=FMath::Clamp(Spread,4.,40.);B.Az=Whole(AzimuthOf(SaroX,SaroZ,ToX,ToZ)+AzOff);B.Target=Target.Left(64);B.Why=NoteCall;
 B.Clock=FMath::Max(0.,Clock);B.Until=B.Clock+FMath::Clamp(LiveFor,1800.,86400.);B.FromX=SaroX;B.FromZ=SaroZ;
 B.bTo=true;B.ToX=ToX;B.ToZ=ToZ;
 RingOf(B,FMath::Clamp(RingRoll,0.f,1.f));
 Fixes.Add(B);while(Fixes.Num()>MaxFixes)Fixes.RemoveAt(0);
 UE_LOG(LogTemp,Display,TEXT("S47: called-in circle toward %s, day %d: %03.0f degrees give or take %.0f, circle %.0f %.0f r%.0f, live %.0f min"),*B.Target,B.Day,B.Az,B.Spread,B.RingX,B.RingZ,B.RingR,(B.Until-B.Clock)/60.);
 if(M)M->RequestAutosave();
 return true;
}
bool FS47Places::NarrowDue() const{return S47PhotoLoop::NarrowAfterMiss()&&MissCount>=S47PhotoLoop::MissesToNarrow;}
void FS47Places::NarrowSpent(const TCHAR* What)
{
 if(MissCount<=0)return;
 UE_LOG(LogTemp,Display,TEXT("S47: bearings: %s given a step narrower after %d empty trips; the misses are spent"),What?What:TEXT("a bearing"),MissCount);
 MissCount=0;
 if(M)M->RequestAutosave();
}
bool FS47Places::TripOver(const FBearing& B,double Now,bool bBackAtSaro)
{
 if(B.bCar||B.VisitAt<0||!FMath::IsFinite(Now))return false;
 return (bBackAtSaro&&Now>B.VisitAt+S47PhotoLoop::TripLeadS)||Now>=B.VisitAt+S47PhotoLoop::TripWindowS||!Live(B,Now);
}
void FS47Places::JudgeTrip(FBearing& B,double Now)
{
 if(!M||!M->Freeform)return;
 const FS47FreeformSession& F=*M->Freeform;
 // what came back: a frame with something on it from the trip, the slip's find at its place, the drive-out's lights seen
 const bool bFrames=M->Night&&M->Night->Album&&S47PhotoLoop::TripFound(M->Night->Album->Shots(),B.VisitAt,Now);
 const FString Find=SlipFindKey(B.Target,B.Day);
 const bool bFind=Def(B.Target)&&(F.HasFinding(Find)||F.HasFinding(Find+TEXT("_heard")));
 const bool bLights=B.Why==NoteCall&&F.HasFinding(FString::Printf(TEXT("%s%d"),S47PhotoLoop::RecordKey,B.Day));
 const bool bFound=bFrames||bFind||bLights;
 const int32 Was=MissCount;
 MissCount=S47PhotoLoop::MissesAfter(MissCount,bFound);
 UE_LOG(LogTemp,Display,TEXT("S47: bearings: the trip into the circle of day %d toward %s is over: %s (misses %d -> %d)"),B.Day,*B.Target,bFound?(bFrames?TEXT("a frame came back"):bFind?TEXT("its find was taken"):TEXT("the lights were seen")):TEXT("nothing came back"),Was,MissCount);
 const bool bNarrowSaid=!bFound&&MissCount==S47PhotoLoop::MissesToNarrow&&Was<MissCount&&S47PhotoLoop::NarrowAfterMiss()&&M->UI;
 if(bNarrowSaid)M->UI->Toast(S47PhotoLoop::MissToast(),6);
 else if(S47CircleFeedback::On()&&M->UI)M->UI->Toast(S47CircleFeedback::TripToast(bFound),5); // CIRCLE-FEEDBACK-20261127 (TOM-1127-12)
 M->RequestAutosave();
}
FString FS47Places::NoteRow(const FBearing& B)
{
 if(B.Why==NoteFile)return FString::Printf(TEXT("APRIL'S FILE / The last line gives a bearing, %03.0f. Circled on your map, %s."),Whole(B.Az),*SlipWhere(B));
 if(B.Why==NoteCare)return S47LoopLedger::CareRow(SlipWhere(B)); // LOOP-LEDGER-20261120
 if(B.Why==NoteCall)return S47PhotoLoop::NowRow(SlipWhere(B)); // PHOTO-LOOP-20261122 (S47DriveOut.cpp)
 if(B.Why==NoteCrosstalk)return S47Crosstalk::NowRow(SlipWhere(B)); // CROSSTALK-20261125
 if(B.Why==NoteXWedge)return S47Crosstalk::WedgeRow(B.XState&XCrossed); // FELT-0212 (s47.signal.CrosstalkCross)
 if(B.Why==NoteXCross)return S47Crosstalk::CrossRow(SlipWhere(B));
 return FString::Printf(TEXT("SIDE LOG / Apart from the ticks, a faint return off the main beam. Circled on your map, %s. Drive out and look."),*SlipWhere(B));
}
FString FS47Places::CareRing(int32 Day,double Clock,int32 Branches,int32 Steps,double RefX,double RefZ,bool bRef,double LeanAz,bool* bOutGuess)
{
 if(bOutGuess)*bOutGuess=false;
 // LOOP-LEDGER-20261120: the nearest place found, never at SARO or the motel, never one inside the old house; on the land
 if(HasNote(NoteCare,Day))return FString();
 if(!bRef)SaroRoad(RefX,RefZ);
 const FDef* Best=nullptr;double BestX=0,BestZ=0,BestD=1e18;
 // LOOP-ARRAYPULLS-20261124: the land's places by whether they are found, for the line the take leaned on
 TArray<const FDef*> FoundDefs,OpenDefs;TArray<FVector2D> FoundAt,OpenAt;
 for(const FDef& D:Defs())
 {
  if(AtSaro(D.Id))continue;
  double X=0,Z=0;if(!Spot(D.Id,X,Z)||!S47OpenLand::InRim(X,Z))continue;
  if(!bHasFound(D.Id)){OpenDefs.Add(&D);OpenAt.Add(FVector2D(X,Z));continue;}
  FoundDefs.Add(&D);FoundAt.Add(FVector2D(X,Z));
  const double Dist=FMath::Square(X-RefX)+FMath::Square(Z-RefZ);
  if(Dist<BestD){BestD=Dist;Best=&D;BestX=X;BestZ=Z;}
 }
 bool bGuess=false;
 if(S47LoopLedger::ArrayPulls())
 {
  double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
  const bool bLine=!bRef&&FMath::IsFinite(LeanAz)&&LeanAz>=0;
  const int32 OnFound=bLine?PickOnLine(FoundAt,SaroX,SaroZ,LeanAz,LineHalf):INDEX_NONE;
  const int32 OnOpen=bLine&&OnFound==INDEX_NONE?PickOnLine(OpenAt,SaroX,SaroZ,LeanAz,LineHalf):INDEX_NONE;
  if(OnFound!=INDEX_NONE){Best=FoundDefs[OnFound];BestX=FoundAt[OnFound].X;BestZ=FoundAt[OnFound].Y;}
  else if(OnOpen!=INDEX_NONE){Best=OpenDefs[OnOpen];BestX=OpenAt[OnOpen].X;BestZ=OpenAt[OnOpen].Y;bGuess=true;}
  else if(!Best)
  {
   double Near=1e18;
   for(int32 I=0;I<OpenDefs.Num();++I){const double Dist=FVector2D::DistSquared(OpenAt[I],FVector2D(RefX,RefZ));if(Dist<Near){Near=Dist;Best=OpenDefs[I];BestX=OpenAt[I].X;BestZ=OpenAt[I].Y;bGuess=true;}}
  }
 }
 if(!Best)return FString();
 const double Spread=SpreadFor(FMath::Clamp(Branches,0,4)+StepsTaken(Branches,Steps));
 // READABLE-FAR-20261127 (PLAY-1126-05, Tom 26 Nov 19:38: a red ring round the transformer, nothing there, then grey): a ring only
 // round something to find (a place not found yet, or tonight's thing inside it), and only while no other circle is open on the map
 // and Dale has no task out (S47EventsWait's one at a time)
 if(S47ReadableFar::On())
 {
  int32 Open=0;
  for(const FBearing& Was:Fixes)if(!Was.bCar&&Was.bRing&&!Was.bResolved&&Live(Was,Clock)&&!Checked(Was)&&!Followed(Was))++Open;
  const FS47Predecessor* Dale=M&&M->Freeform?M->Freeform->Predecessor.Get():nullptr;
  const bool bTask=Dale&&FS47Predecessor::TaskOpenAt(Dale->Ask(),Clock);
  if(!S47ReadableFar::CareRingReal(true,bGuess,bRef,RefX,RefZ,BestX,BestZ,RingFor(Spread))||!S47ReadableFar::MayPencil(true,Open,bTask))
  {
   UE_LOG(LogTemp,Display,TEXT("S47: careful take: no ring round %s (%s)"),Best->Id,Open>0||bTask?TEXT("another circle or Dale's task is open"):TEXT("nothing to find there"));
   return FString();
  }
 }
 if(!NoteCircle(NoteCare,Best->Id,BestX,BestZ,Clock,Day,Spread,ColdAt(Clock)-Clock))return FString();
 if(bGuess)Hear(Best->Id); // the question mark, as the tally book's (T16-17)
 if(bOutGuess)*bOutGuess=bGuess;
 UE_LOG(LogTemp,Display,TEXT("S47: careful take: no bearing, ring round %s (give or take %.0f)%s"),Best->Id,Spread,bGuess?TEXT(", not found yet: a question mark on the map"):TEXT(""));
 return Best->Title;
}
int32 FS47Places::PickOnLine(const TArray<FVector2D>& Spots,double FromX,double FromZ,double Az,double Half)
{
 if(!FMath::IsFinite(Az)||!FMath::IsFinite(Half)||Half<0)return INDEX_NONE;
 int32 Best=INDEX_NONE;double BestOff=1e18,BestD=1e18;
 for(int32 I=0;I<Spots.Num();++I)
 {
  const FVector2D& P=Spots[I];if(!FMath::IsFinite(P.X)||!FMath::IsFinite(P.Y))continue;
  const double D=FMath::Square(P.X-FromX)+FMath::Square(P.Y-FromZ);if(D<1)continue;
  const double Off=FMath::Abs(FMath::FindDeltaAngleDegrees(Az,AzimuthOf(FromX,FromZ,P.X,P.Y)));
  if(Off>Half)continue;
  if(Off<BestOff-.5||(Off<BestOff+.5&&D<BestD)){Best=I;BestOff=FMath::Min(Off,BestOff);BestD=D;}
 }
 return Best;
}
bool FS47Places::DeafFor(const FString& Job,FString& OutBranch,double& OutAz) const
{
 if(Job.IsEmpty()||DeafJob!=Job.Left(64)||DeafBranch.IsEmpty())return false;
 OutBranch=DeafBranch;OutAz=DeafAz;return true;
}
FString FS47Places::SidePlace(const FS47Places* In,int32 Seed,int32 Night,const FString& LeadPlace)
{
 const auto Fits=[](const FString& Id){return Def(Id)&&!AtSaro(Id)&&Id!=Motel&&Id!=TEXT("cairn")&&Id!=TEXT("saucer_rock");};
 if(Fits(LeadPlace))return LeadPlace;
 const FString Trace=TracePlace(Seed,Night+1);
 if(Fits(Trace))return Trace;
 if(In){const FString Unknown=In->NextUnknown(Night);if(Fits(Unknown))return Unknown;}
 return RigPlace(Seed,Night,FString());
}
// ---- FIELD-SOURCES-20261114 trinn 2: where the extra pulse's cause is ----
bool FS47Places::RigFits(const FString& Id)
{
 return Def(Id)&&!AtSaro(Id)&&Id!=Motel&&Id!=TEXT("saucer_rock")&&Id!=TEXT("cairn")&&Id!=TEXT("balloon");
}
FString FS47Places::RigPlace(int32 Seed,int32 Night,const FString& Avoid)
{
 TArray<FString> Fit;
 for(const FDef& D:Defs())if(RigFits(D.Id)&&Avoid!=D.Id)Fit.Add(D.Id);
 if(Fit.IsEmpty())return FString();
 // explicit integer mixing: the same seed and night, the same place, in any Continue
 uint32 V=uint32(Seed)*0x9E3779B1u^(uint32(Night)+0x52494721u)*0x85EBCA77u;V^=V>>15;V*=0x2C1B3C6Du;V^=V>>12;V*=0x297A2D39u;V^=V>>15;
 return Fit[int32(V%uint32(Fit.Num()))];
}
FString FS47Places::PulsePlace(const FS47Places* In,FS47FieldSources::ECause Cause,int32 Seed,int32 Night,const FString& Avoid,double& OutX,double& OutZ)
{
 using ECause=FS47FieldSources::ECause;
 OutX=OutZ=0;
 if(Cause==ECause::Equipment){SaroRoad(OutX,OutZ);return PatchPlace;}
 const FString Id=Cause==ECause::Transmitter?RigPlace(Seed,Night,Avoid):Cause==ECause::Unknown?ArcPlace(Seed):FString();
 const FDef* D=Def(Id);if(!D)return FString();
 if(!In||!In->Spot(Id,OutX,OutZ))
 {
  if(In&&S47CountyPlaces::Active(In->M))return FString();
  OutX=D->X;OutZ=D->Z;
 }
 return Id;
}
FString FS47Places::RigFound()
{
 return S47TextCritic::T(TEXT("Off to one side, in the brush: a length of pipe stood up as a mast with a wire across its top, a coil of coax, a gray box with no markings on it, and a car battery feeding the box through a pair of clips. The box clicks, steady, about once a second. Nobody is about. You lift a clip off the battery post. The clicking stops."),TEXT("Off to one side, in the brush: a length of pipe stood up as a mast with a wire across its top, a coil of coax, a grey box with no markings on it, and a car battery feeding the box through a pair of clips. The box clicks, steady, about once a second. Nobody is about. You lift a clip off the battery post. The clicking stops."));
}
FString FS47Places::RigRecord(const FString& Title)
{
 return FString::Printf(TEXT("At %s, off in the brush: a pipe mast with a wire across the top, coax, an unmarked grey box clicking about once a second, run off a car battery. Nobody about, and no tracks I could follow. I unclipped the battery and the clicking stopped."),*Title);
}
FString FS47Places::RigNearby()
{
 return TEXT("Off in the brush to the north-west, some way from here, something thin stands up against the sky that was not there before.");
}
bool FS47Places::UseRig(const FString& Id)
{
 const FDef* D=Def(Id);if(!D||!M||!M->Freeform||!M->Freeform->PulseRigAt(Id))return false;
 if(!M->Freeform->SettlePulse(FS47FieldSources::ECause::Transmitter,RigRecord(D->Title),Id))return false;
 if(M->Audio){M->Audio->Beep(2100.f,.012f,.05f);M->Audio->Play(TEXT("small_switch"),.5f);}
 {const FString Pay=M->Freeform->TakeSettledLine();if(M->UI)M->UI->Toast(Pay.IsEmpty()?RigFound():RigFound()+TEXT(" ")+Pay,9);} // DISCOVER-20261114: and OPS logs it
 M->RequestAutosave();
 return true;
}
FString FS47Places::PatchFound()
{
 return TEXT("Under the printer the feed cable's connector turns in your fingers: loose, the shield ticking against the chassis whenever it shifts. You seat it and screw the collar down tight. The clicking stops.");
}
void FS47Places::StepPatch()
{
 if(!M||!M->Freeform||!IsValid(M->Web.Get())||!IsValid(M->Inter))return;
 const bool bLoose=M->Freeform->PulsePatchLoose();
 if(auto* Had=Patch.Get()){if(Had->IsVisible()!=bLoose){Had->SetVisibility(bLoose);Had->SetCollisionEnabled(bLoose?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);}return;}
 // built once, the first time SARO's room is there with the printer in it, and only for a loose cable
 if(bPatchTried||!bLoose||M->Web->Area()!=TEXT("saro")||!M->Web->IsLoaded())return;
 const FVector Printer=M->Web->PropLocation(TEXT("printer"));if(Printer.IsNearlyZero())return;
 const int32 SaroRoot=M->Web->Handle(TEXT("ext.group"));if(SaroRoot<0)return;
 auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));if(!Mesh||!Base)return;
 auto* C=NewObject<UStaticMeshComponent>(M->Web.Get(),TEXT("S47PulsePatch"));C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());C->SetStaticMesh(Mesh);C->SetCastShadow(true);
 auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web.Get());Mat->SetVectorParameterValue(TEXT("Color"),Tone(0x151311));Mat->SetScalarParameterValue(TEXT("Roughness"),.6f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);C->SetMaterial(0,Mat);
 // a short black cable hanging under the printer's table, its connector at the top (Unreal: z up, the basic cylinder a metre tall)
 C->SetWorldScale3D(FVector(.04,.04,.32));C->SetWorldLocation(Printer+FVector(0,0,-42));
 C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
 C->RegisterComponent();
 const FS47Obj Obj=M->Web->ObjAt(M->Web->AdoptNode(C,SaroRoot,TEXT("S47PulsePatch")));
 const TWeakPtr<uint8> Guard=Life;const FVector At=Printer+FVector(0,0,-30);
 FS47Interactable I;I.Id=TEXT("ff:pulse-patch");I.Object=Obj;I.Range=2.2;
 I.Label=[this,Guard]{return Guard.IsValid()&&M&&M->Freeform&&M->Freeform->PulsePatchLoose()?FString(TEXT("The cable under the printer / look closer")):FString();};
 I.Use=[this,Guard,At]
 {
  if(!Guard.IsValid()||!M||!M->Freeform||!M->Freeform->PulsePatchLoose())return;
  if(!M->Freeform->SettlePulse(FS47FieldSources::ECause::Equipment,TEXT("Under the printer at the rack, the feed cable's connector was loose and its shield ticked against the chassis whenever it shifted. Seated it and screwed the collar down.")))return;
  if(M->Audio)M->Audio->Play(TEXT("small_switch"),.55f,At);
  {const FString Pay=M->Freeform->TakeSettledLine();if(M->UI)M->UI->Toast(Pay.IsEmpty()?PatchFound():PatchFound()+TEXT(" ")+Pay,8);} // DISCOVER-20261114: and OPS logs it
 };
 I.Examine=I.Label;M->Inter->Add(I);if(Obj)M->Web->MarkUsable(Obj.I,I.Id);
 Patch=C;bPatchTried=true; // built: only now, so that a room not ready yet is tried again
 UE_LOG(LogTemp,Display,TEXT("S47: the loose feed cable is under the printer (%.0f %.0f %.0f)"),At.X,At.Y,At.Z);
}
bool FS47Places::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s places: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 TSet<FString> Ids;bool bWords=true,bParts=true;
 for(const FDef& D:Defs()){Ids.Add(D.Id);bWords&=FCString::Strlen(D.Finding)>40&&FCString::Strlen(D.Finding)<320&&FCString::Strlen(D.Needle)>4&&!FString(D.Finding).Contains(TEXT("alien"));bParts&=PartsOf(D.Kind).Num()>0||(FString(D.Id)==TEXT("balloon")&&FS47Balloon::HaveModel());} // (D48: the balloon's model draws the place itself)
 Check(Ids.Num()==Defs().Num()&&Defs().Num()>=9&&Defs().Num()<=13,TEXT("eight to ten places on the land besides the motel and the old house's two, each once"));
 { // TOM-SLIPFINDS-20261117: every place of the land a slip can lead to has a find for every cause, the same for a seed, none on day 1
  using EC=FS47FieldSources::ECause;
  const EC Causes[]={EC::None,EC::Equipment,EC::Transmitter,EC::Unknown};
  bool bEvery=true,bDiffer=false,bDay1=true,bPlain=true,bRock=true;int32 Places=0;
  for(const FDef& D:Defs())if(!AtSaro(D.Id))
  {
   ++Places;
   for(const EC C:Causes)
   {
    bEvery&=!SlipFindTags(D.Id,C).IsEmpty();
    for(const int32 Seed:{1,77,4242})for(int32 Day=2;Day<16;++Day)
    {
     const FSlipFind A=SlipFindFor(D.Id,Seed,Day,C),Other=SlipFindFor(D.Id,Seed+1000,Day,C);
     bEvery&=A.Kind!=ESlipFind::None&&!A.Words.IsEmpty()&&A.Key==SlipFindKey(D.Id,Day)&&A.Id==D.Id&&A.Day==Day&&!SlipFindButton(A,false).IsEmpty();
     bDiffer|=A.Tag!=Other.Tag; // (two seeds differ somewhere)
    }
   }
   bDay1&=SlipFindFor(D.Id,7,1,EC::Unknown).Kind==ESlipFind::None&&SlipFindFor(D.Id,7,0,EC::None).Kind==ESlipFind::None;
  }
  for(const EC C:Causes){const TArray<FString> Rock=SlipFindTags(TEXT("saucer_rock"),C);bRock&=Rock.Num()==1&&Rock[0]==TEXT("pebbles");}
  bRock&=SlipFindTags(TEXT("motel"),EC::None).IsEmpty()&&SlipFindTags(TEXT("kitchen"),EC::None).IsEmpty()&&SlipFindTags(TEXT("nowhere"),EC::None).IsEmpty();
  TSet<FString> Seen;for(int32 Day=2;Day<40;++Day)Seen.Add(SlipFindFor(TEXT("tank"),Day*31,Day,EC::None).Tag);
  for(const FString& W:SlipFindWords())bPlain&=!W.IsEmpty()&&S47Script::LintText(W).IsEmpty()&&!W.Contains(TEXT("47"))&&!W.Contains(TEXT("alien"));
  bPlain&=ResolvedToast(FSlipFind()).Equals(SlipFoundToast())&&ResolvedToast(SlipFindFor(TEXT("tank"),3,4,EC::None)).StartsWith(SlipFoundToast());
  Check(bEvery&&bDiffer&&bDay1&&bRock&&bPlain&&Places>=9&&Seen.Num()>=3,TEXT("TOM-SLIPFINDS: every place of the land a slip leads to has a find for any cause, two seeds differing somewhere, varied by the day, none on day 1 (authored), Saucer Rock only the pebbles at its foot, plain words"));
 }
 { // TOM-SLIPFINDS-20261117: looking at the place while its slip is live resolves it, find taken or not: off the map, ticked, saved
  FS47Places P(nullptr);const double Now=4*86400.+21*3600.;
  FBearing B;B.Day=5;B.Az=120;B.Spread=12;B.Target=TEXT("tank");B.Clock=Now-3600;B.Until=ColdAt(B.Clock);B.bTo=true;B.ToX=-190;B.ToZ=1010;B.bRing=true;B.RingX=-190;B.RingZ=1010;B.RingR=240;
  P.Fixes.Add(B);
  FS47MapView Before;P.FillMapAt(Before,Now);
  const bool bWas=S47FieldMap::SlipCircles(Before).Num()==1&&Before.Sectors.Num()==1&&!P.Fixes[0].bResolved;
  const bool bRes=P.ResolveAt(TEXT("mine"),Now)==0&&P.ResolveAt(TEXT("tank"),Now)==1&&P.ResolveAt(TEXT("tank"),Now+60)==0&&P.Fixes[0].bResolved&&!P.LiveSlipAt(TEXT("tank"),Now+60);
  FS47MapView After;P.FillMapAt(After,Now+60);
  // MAP-DONE-CIRCLES-20261124: with s47.map.DoneCircles on, a thin grey ring, ticked, stays to the next 08:00, then nothing
  const TArray<S47FieldMap::FSlipCircle> AfterRings=S47FieldMap::SlipCircles(After);
  FS47MapView Morning;P.FillMapAt(Morning,S47FieldMap::NextMorning(Now+60));
  const bool bGone=After.Sectors.IsEmpty()&&(S47FieldMap::DoneCirclesOn()?AfterRings.Num()==1&&AfterRings[0].bChecked&&S47FieldMap::SlipCircles(Morning).IsEmpty():AfterRings.IsEmpty());
  const TArray<TPair<FString,bool>> Rows=P.SlipRows(Now+60);const bool bTick=Rows.Num()==1&&Rows[0].Value;
  FBearing Back;const bool bSave=ReadFix(S47J::Read(S47J::Write(WriteFix(P.Fixes[0]))),Back)&&Back.bResolved&&ReadFix(S47J::Read(S47J::Write(WriteFix(B))),Back)&&!Back.bResolved;
  FBearing Car=B;Car.bCar=true;FBearing Note=B;Note.Why=NoteSide;
  bool bRule=!ResolvesAt(B,TEXT("tank"),B.Until+86400.+1,false,false)&&ResolvesAt(B,TEXT("tank"),B.Until+1,false,false)&&!ResolvesAt(B,TEXT("tank"),Now,true,false)&&!ResolvesAt(B,TEXT("tank"),Now,false,true)
   &&!ResolvesAt(Car,TEXT("tank"),Now,false,false)&&!ResolvesAt(B,TEXT("mine"),Now,false,false)&&ResolvesAt(Note,TEXT("tank"),Now,false,false)&&ResolvesAt(B,TEXT("tank"),Now,false,false);
  // no session here: no find to take (SlipFindAt), and the slip is resolved and checked all the same
  const bool bNoFind=P.SlipFindAt(TEXT("tank")).Kind==ESlipFind::None&&CheckedBy(P.Fixes[0],false,false,true,false)&&P.SlipPlaces(Now+60)==TArray<FString>{TEXT("tank")};
  // review: a slip first looked at after its noon resolves while its circle is on the sheet; one never looked at, gone off it, offers no photograph
  FS47Places Late(nullptr);FBearing L=B;L.Target=TEXT("mine");Late.Fixes.Add(L);
  const bool bLate=Late.SlipPlaces(B.Until+3600)==TArray<FString>{TEXT("mine")}&&Late.SlipPlaces(B.Until+86400.+60).IsEmpty()&&Late.ResolveAt(TEXT("mine"),B.Until+3600)==1&&Late.SlipPlaces(B.Until+86400.+60)==TArray<FString>{TEXT("mine")};
  FS47MapView LateMap;Late.FillMapAt(LateMap,B.Until+3700);const TArray<S47FieldMap::FSlipCircle> LateRings=S47FieldMap::SlipCircles(LateMap);
  const bool bLateGone=S47FieldMap::DoneCirclesOn()?LateRings.Num()==1&&LateRings[0].bChecked:LateRings.IsEmpty();
  FS47Places Gone(nullptr);Gone.Fixes.Add(L);const bool bTooLate=Gone.ResolveAt(TEXT("mine"),B.Until+86400.+60)==0;
  bRule&=bLate&&bLateGone&&bTooLate;
  Check(bWas&&bRes&&bGone&&bTick&&bSave&&bRule&&bNoFind,TEXT("TOM-SLIPFINDS: a slip resolved at its place has no circle or wedge on the map and a ticked row, find taken or not; once, live only, never the mission's or a trace slip still waiting, kept over a save"));
 }
 { // TOM-SLIPFINDS-20261117 (review): from a session's own state: a trace slip waits for its morning's trace kept; a recording is paid once
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  const int32 Seed=S.Seed();int32 TDay=0;FString TPlace;
  for(int32 Day=2;Day<40&&TPlace.IsEmpty();++Day){const FString At=TracePlace(Seed,Day+1);if(!At.IsEmpty()&&At!=TEXT("saucer_rock")){TDay=Day;TPlace=At;}}
  FS47Places P(nullptr);const double Now=TDay*86400.+21*3600.;
  FBearing T;T.Day=TDay;T.Az=90;T.Spread=12;T.Target=TPlace;T.Clock=Now-600;T.Until=ColdAt(T.Clock);P.Fixes.Add(T);
  int32 Waiting=0;const bool bWaits=!TPlace.IsEmpty()&&TraceOpen(T,TPlace,&S)&&P.ResolveWith(TPlace,Now,&S,&Waiting)==0&&Waiting==1&&!TraceWaitToast(TEXT("before noon")).IsEmpty();
  S.RecordEvidence(FString::Printf(TEXT("place_trace_d%d"),TDay+1),TEXT("kept"));
  const bool bKept=P.ResolveWith(TPlace,Now+60,&S,&Waiting)==1&&Waiting==0&&P.Fixes[0].bResolved;
  // a recording at some place and day of this seed: taken on the field recorder, paid LoggerPay once; nothing the second time
  FString RPlace;int32 RDay=0;
  for(int32 Day=2;Day<60&&RPlace.IsEmpty();++Day)for(const FDef& D:Defs())if(!AtSaro(D.Id)&&D.Id!=TPlace&&SlipFindFor(D.Id,Seed,Day,FS47FieldSources::ECause::None).Kind==ESlipFind::Recording){RPlace=D.Id;RDay=Day;break;}
  FBearing R=T;R.Day=RDay;R.Target=RPlace;R.Clock=RDay*86400.+20*3600.;R.Until=ColdAt(R.Clock);P.Fixes.Add(R);
  const bool bRes=!RPlace.IsEmpty()&&P.ResolveWith(RPlace,R.Clock+60,&S)==1&&P.SlipFindWith(RPlace,S).Kind==ESlipFind::Recording;
  const int32 Cash0=S.Budget();FString Said,Again,Heard;
  const bool bHeard=P.TakeWith(RPlace,false,S,Heard)&&S.Budget()==Cash0&&P.SlipFindWith(RPlace,S).Kind==ESlipFind::Recording;
  const bool bTaped=P.TakeWith(RPlace,true,S,Said)&&S.Budget()==Cash0+FS47FreeformSession::LoggerPay&&Said.Contains(FString::Printf(TEXT("$%d"),FS47FreeformSession::LoggerPay))&&S.HasFinding(SlipFindKey(RPlace,RDay));
  const bool bOnce=!P.TakeWith(RPlace,true,S,Again)&&S.EarnFieldFor(FS47FreeformSession::LoggerPay,TEXT("slip recording"),SlipFindKey(RPlace,RDay),TEXT("recording"))==0&&S.Budget()==Cash0+FS47FreeformSession::LoggerPay;
  Check(bWaits&&bKept&&bRes&&bHeard&&bTaped&&bOnce,TEXT("TOM-SLIPFINDS: with a session, a trace slip resolves only once its morning's trace is kept (and says it waits); a slip's recording heard pays nothing, taped pays the logger's rate once, never again"));
  S.Stop();
 }
 { // TOM-SLIPFINDS-20261117: never paid twice; the place's photograph $1 once a place
  FS47FieldPay Pay;const FString Key=SlipFindKey(TEXT("tank"),5),Ref=PlacePhotoRef(TEXT("saucer_rock"));
  const bool bRec=Pay.Note(Key,TEXT("recording"),TEXT("slip recording"),6,6,1,0)&&!Pay.Note(Key,TEXT("recording"),TEXT("slip recording"),6,6,1,10)&&Pay.PaidFor(Key)==6;
  const bool bPhoto=Pay.Note(Ref,TEXT("photo"),TEXT("photo credit"),1,1,1,0)&&!Pay.Note(Ref,TEXT("photo"),TEXT("photo credit"),1,1,2,0)&&Pay.PaidFor(Ref)==1&&Pay.Note(PlacePhotoRef(TEXT("tank")),TEXT("photo"),TEXT("photo credit"),1,1,1,0);
  bool bOne=PlacePhotoPay==1;for(const double Q:{.025,.1,.25,.9})bOne&=FS47FreeformDirector::PhotoReward(PlaceClaimKey(9,TEXT("saucer_rock")),Q)==1;
  FS47FreeformDirector::FPhotoClaim C;C.Id=PlaceClaimKey(9,TEXT("saucer_rock"));C.SourceId=Ref;C.Quality=.5;bOne&=FS47FreeformDirector::ClaimReward(C)==1&&!FS47FreeformDirector::FigureClaim(C.Id);
  const bool bKey=PlaceOfClaim(PlaceClaimKey(9,TEXT("saucer_rock")))==TEXT("saucer_rock")&&PlaceOfClaim(PlaceClaimKey(3,TEXT("tank")))==TEXT("tank")&&PlaceOfClaim(TEXT("strange.scorch.n3")).IsEmpty()
   &&PlaceOfClaim(PlaceClaimKey(3,TEXT("motel"))).IsEmpty()&&PlaceOfClaim(TEXT("strange.place.n3")).IsEmpty();
  Check(bRec&&bPhoto&&bOne&&bKey,TEXT("TOM-SLIPFINDS: a slip's recording and a place's photograph pay once each; the place's photograph is $1 at any quality, once a place, never close work or a figure"));
 }
 { // TOM-PHOTOCLAIM-20261117: PLACE names the place of the land in the frame, the same one its $1 claim names
  using FT=TArray<TPair<FString,FVector2D>>;const FVector2D C(.5,.5);
  const FT Rock={{FString(FramePlaceTarget)+TEXT("saucer_rock"),C}},Both={{FString(FramePlaceTarget)+TEXT("tank"),C},{TEXT("freeform:")+PlaceClaimKey(2,TEXT("saucer_rock")),C}},AtMotel={{FString(FramePlaceTarget)+TEXT("motel"),C}};
  const bool bPick=FramePlace(Rock,FString())==TEXT("saucer_rock")&&FramePlace(Both,FString())==TEXT("saucer_rock")&&FramePlace(Rock,PlaceClaimKey(2,TEXT("tank")))==TEXT("tank")
   &&FramePlace({},TEXT("strange.scorch.n2")).IsEmpty()&&FramePlace(AtMotel,FString()).IsEmpty()&&FramePlace({{TEXT("freeform-night:rabbits"),C}},FString()).IsEmpty();
  const FString Rocked=PhotoPlaceLine(TEXT("DAY 2 / Mesa Diner, the lot"),TEXT("The truck."),true,FramePlace(Rock,FString()));
  const bool bLine=Rocked==TEXT("Saucer Rock")&&PhotoPlaceLine(TEXT("DAY 2 / Mesa Diner, the lot"),TEXT("The truck."),true,FString())==TEXT("The truck, mesa Diner, the lot")
   &&PhotoPlaceLine(TEXT("DAY 2 / Service yard"),FString(),true,FString())==TEXT("Service yard")&&PhotoPlaceLine(FString(),FString(),true,TEXT("tank"))==TEXT("The water tank on the old grade")&&PhotoPlaceLine(FString(),FString(),false,FString())==TEXT("Not recorded");
  Check(bPick&&bLine,TEXT("TOM-PHOTOCLAIM: PLACE names the place of the land in the frame (Saucer Rock, not the truck at the diner), its claim's place first; with none, the area and the one named thing as before"));
 }
 { // LOOP-R2-NOTE-20261116: a pencilled circle: on NOW with its own words, once a Why a day, no pointing-out spent, kept over a save
  FS47Places P(nullptr);const FDef* Mine=Def(TEXT("mine"));const double Now=3*86400.+22*3600.;
  const bool bMade=Mine&&P.NoteCircle(NoteFile,TEXT("mine"),Mine->X,Mine->Z,Now,4,7,2*86400.);
  const bool bOnce=!P.NoteCircle(NoteFile,TEXT("mine"),Mine?Mine->X:0,Mine?Mine->Z:0,Now+60,4,7,2*86400.)&&P.HasNote(NoteFile)&&!P.HasNote(NoteSide)&&P.LastFixDay==0;
  const TArray<TPair<FString,bool>> Rows=P.SlipRows(Now+3600);
  const bool bRow=Rows.Num()==1&&Rows[0].Key.StartsWith(TEXT("APRIL'S FILE / "))&&!Rows[0].Value&&P.SlipRows(Now+3*86400.).IsEmpty();
  const FBearing* B=P.Bearings().Num()?&P.Bearings()[0]:nullptr;
  const bool bRing=B&&B->bRing&&B->Why==NoteFile&&FVector2D::Distance(FVector2D(B->RingX,B->RingZ),FVector2D(B->ToX,B->ToZ))<1&&B->RingR<=RingFor(7)&&!FString::FromInt(int32(B->Az)).Contains(TEXT("47"));
  const FBearing Any=B?*B:FBearing();FBearing Back;const bool bSave=B&&ReadFix(S47J::Read(S47J::Write(WriteFix(Any))),Back)&&Back.Why==NoteFile&&Back.bRing;
  FBearing Plain=Any;Plain.Why.Empty();FBearing PlainBack;const bool bOld=ReadFix(WriteFix(Plain),PlainBack)&&PlainBack.Why.IsEmpty()&&!WriteFix(Plain)->HasField(TEXT("why"));
  const bool bSide=P.NoteCircle(NoteSide,TEXT("shack"),440,930,Now,4,20,86400.)&&P.SlipRows(Now+60).Num()==2&&P.SlipRows(Now+60)[0].Key.StartsWith(TEXT("SIDE LOG / "));
  bool bPlace=true;for(int32 Sd=1;Sd<=40;++Sd)for(int32 N=1;N<=10;++N){const FString Pl=SidePlace(nullptr,Sd,N,FString());bPlace&=Def(Pl)&&!AtSaro(Pl)&&Pl!=TEXT("cairn")&&Pl!=TEXT("saucer_rock");}
  bPlace&=SidePlace(nullptr,3,3,TEXT("tank"))==TEXT("tank")&&SidePlace(nullptr,3,3,TEXT("cairn"))!=TEXT("cairn");
  Check(bMade&&bOnce&&bRow&&bRing&&bSave&&bOld&&bSide&&bPlace,TEXT("LOOP-R2-NOTE: a pencilled circle sits on its place, is on NOW in its own words until stood in or gone, once a kind a day, spends no pointing-out, keeps its kind over a save (a slip writes none); the side log's place is on the land"));
 }
 { // LOOP-R1-20261116: the circles round the windmill go with its follow-up, to about 300 m; one further off stays open
  FBearing A;A.bRing=true;A.RingX=250;A.RingZ=0;FBearing Far=A;Far.RingX=320;FBearing NoRing=A;NoRing.bRing=false;
  Check(NearMill(A,FVector2D(0,0))&&!NearMill(Far,FVector2D(0,0))&&!NearMill(NoRing,FVector2D(0,0))&&MillFollowM>=250&&MillFollowM<=350,
   TEXT("a slip's circle within about 300 m of the windmill is followed up with it; one further off, or with no circle, is not"));
 }
 // PT-D74-MOTEL-20261115: the room is taken at the office's night bell, on its front wall beside the door, not at a post on the lot;
 // nothing of it stands up off the wall, and E says what it is and what it costs
 {
  const S47Geo::FAt& At=S47Geo::MOTEL_AT();const FVector2D Door(-41.1+At.X,24.1+At.Z),Desk=MotelDesk();
  const FS47Box2& Park=S47Legs::MOTEL_PARK();
  const bool bOffice=FVector2D::Distance(Desk,Door)<1.5&&Desk.X>-43.5&&Desk.X<-43.2&&!(Desk.X>=Park.MinX&&Desk.X<=Park.MaxX&&Desk.Y>=Park.MinZ&&Desk.Y<=Park.MaxZ);
  const TArray<FPart> Bell=PartsOf(TEXT("motel"));
  bool bFlat=Bell.Num()==2;for(const FPart& P:Bell)bFlat&=P.Size.X<=.1&&P.At.Y+P.Size.Y*.5<=1.9&&FMath::Abs(P.At.X)<=.1;
  const FString Ask=MotelLabel(false,8),Back=MotelLabel(true,8);
  Check(bOffice&&bFlat&&Ask.StartsWith(TEXT("Sierra Motor Court office / "))&&Ask.Contains(TEXT("ring for a room, $8"))&&Back.Contains(TEXT("back to your room"))&&UseId(TEXT("motel"))==TEXT("ff:place:motel"),
   TEXT("the motel's room is taken at the office's night bell beside its door (not a post on the lot), flat on the wall, its prompt in plain words with the price"));
 }
 // T16-17 (→ M1, "the farmhouse is an empty shell"): two things inside the old house, where the plan has them, inside its walls, the
 // kitchen's by the front door and the back room's by the back door, on SARO's ground; never on the map, never a slip's or a cot's.
 {
  const FDef* Kitchen=Def(TEXT("kitchen"));const FDef* BackRoom=Def(TEXT("backroom"));
  const FVector Kp=S47FarmHouse::Point(2.05,7.25),Bp=S47FarmHouse::Point(8.3,1.);
  bool bHouse=Kitchen&&BackRoom&&FMath::IsNearlyEqual(Kitchen->X,Kp.X,.01)&&FMath::IsNearlyEqual(Kitchen->Z,Kp.Z,.01)&&FMath::IsNearlyEqual(BackRoom->X,Bp.X,.01)&&FMath::IsNearlyEqual(BackRoom->Z,Bp.Z,.01)
   &&S47FarmHouse::Inside(Kp.X,Kp.Z)&&S47FarmHouse::Inside(Bp.X,Bp.Z)&&InOldHouse(TEXT("kitchen"))&&InOldHouse(TEXT("backroom"))&&AtSaro(TEXT("motel"))&&!InOldHouse(TEXT("motel"))&&!AtSaro(TEXT("windmill"));
  bool bOffLand=true;for(int32 Sd=1;Sd<=200;++Sd){const FString A=ArcPlace(Sd);bOffLand&=!AtSaro(A);for(int32 Day=1;Day<=12;++Day)bOffLand&=!InOldHouse(TracePlace(Sd,Day))&&DayTrace(TEXT("kitchen"),Sd,Day).IsEmpty()&&DayTrace(TEXT("backroom"),Sd,Day).IsEmpty();}
  const FString AgainLine=BackRoomAgain(),OnLand=NothingNew(false),AtHome=NothingNew(true);
  bool bHouseWords=true;for(const FString& W:{AgainLine,OnLand,AtHome,FString(Kitchen?Kitchen->Finding:TEXT("")),FString(BackRoom?BackRoom->Finding:TEXT(""))})bHouseWords&=!W.IsEmpty()&&S47Script::LintText(W).IsEmpty()&&!W.Contains(TEXT("47"))&&!W.ToLower().Contains(TEXT("taken"))&&!W.ToLower().Contains(TEXT("alien"));
  Check(bHouse&&bOffLand&&bHouseWords&&OnLand!=AtHome,TEXT("T16-17: the old house has two things to look at, inside its walls where the plan has them, off the land's map and its traces, in plain words"));
 }
 // PT-SAUCER-ROCK-20261109: Saucer Rock is on the land where the souvenir man's map has it, with something to see at any hour.
 {
  const FDef* Rock=Def(TEXT("saucer_rock"));
  bool bTiers=SaucerTier(12)==0&&SaucerTier(18.2)==0&&SaucerTier(19)==1&&SaucerTier(20)==4&&SaucerTier(0.5)==2&&SaucerTier(3)==3&&SaucerTier(7)==0&&SaucerTier(-1)==4;
  for(int32 T=0;T<5;++T)bTiers&=!SaucerAt(T,false).IsEmpty()&&!SaucerAt(T,false).ToLower().Contains(TEXT("alien"))&&!SaucerAt(T,false).ToLower().Contains(TEXT("saucer people"));
  Check(Rock&&FVector2D::Distance(FVector2D(Rock->X,Rock->Z),FVector2D(-760,2240))<1&&PartsOf(Rock->Kind).Num()>=10&&bTiers,TEXT("Saucer Rock stands where the map has it, a rock with a ring and a board, and says something by day, at dusk, in the evening, after midnight and after two"));
 }
 Check(bWords&&bParts,TEXT("each has a prop and one thing to find, and none says what it is"));
 Check(FMath::IsNearlyEqual(AzimuthOf(0,0,0,-10),0.)&&FMath::IsNearlyEqual(AzimuthOf(0,0,10,0),90.)&&FMath::IsNearlyEqual(AzimuthOf(0,0,0,10),180.)&&FMath::IsNearlyEqual(AzimuthOf(0,0,-10,0),270.),TEXT("a bearing is degrees from north; road-local z runs south"));
 // LOOP-1-20261109: with no branch mended the sector is wide (±40), never none; every mended branch narrows it.
 Check(SpreadFor(0)==40&&SpreadFor(0)>SpreadFor(1)&&SpreadFor(1)>SpreadFor(2)&&SpreadFor(2)>SpreadFor(3)&&SpreadFor(3)>SpreadFor(4)&&SpreadFor(4)>0,TEXT("no branch mended is a wide sector, every mended branch narrows it, and none is exact"));
 // LOOP-DOSSIER-GIVES-20261113: MARKS's one more slip comes only once the night's own is spent and an extra is open; never for the first
 // day's free slips, and nothing at all on the big night.
 Check(SlipAllowed(false,false,false,false)==1&&SlipAllowed(false,false,true,false)==1&&SlipAllowed(false,true,false,false)==0&&SlipAllowed(false,true,true,false)==2
  &&SlipAllowed(true,true,true,false)==0&&SlipAllowed(true,false,true,false)==1&&SlipAllowed(false,false,true,true)==0&&SlipAllowed(false,true,true,true)==0&&SlipAllowed(false,false,false,true)==0,
  TEXT("LOOP-DOSSIER-GIVES: one more bearing slip only past the night's own, with a file's extra open; never the first day's free slip, never on the big night"));
 {
  bool bStable=true,bNear=true,bMoves=false,bStill=true;
  for(int32 Day=1;Day<=120;++Day)
  {
   const FVector2D A=DriftOf(TEXT("stake"),47,Day);bStable&=A==DriftOf(TEXT("stake"),47,Day);bNear&=FMath::Abs(A.X)<=18&&FMath::Abs(A.Y)<=18;bMoves|=A.Size()>1;
   bStill&=DriftOf(TEXT("tank"),47,Day).IsZero()&&DriftOf(TEXT("mine"),47,Day).IsZero();
  }
  Check(bStable&&bNear&&bMoves&&bStill,TEXT("small things shift a little over the days, the same way in any Continue; what could not be carried stays"));
 }
 {
  // LOOP-1-20261109: a registered discrepancy gives a bearing and its slip with no branch mended; routine work still needs one.
  double Sx=0,Sz=0;SaroRoad(Sx,Sz);
  const double Clock=3*86400.+19*3600.+52*60.; // day 4, 19:52
  const FBearing B=StationFix(4,Clock,0,Sx,Sz,Sx+500,Sz,.5f,TEXT("windmill"));
  const FString Line=SlipLine(B);
  Check(Gives(true,0)&&!Gives(false,0)&&Gives(false,2)&&B.Spread==40&&B.Az==90&&Line==TEXT("DIRECTION 090 DEGREES (EAST), GIVE OR TAKE 40 / LOGGED 19:52 / GOOD UNTIL NOON")&&InSector(B,Sx+400,Sz+200)&&!InSector(B,Sx,Sz+400),
   TEXT("a discrepancy gives a wide bearing and its slip with no branch mended, routine work needs a mended branch, and a place in the sector is in it"));
  // Cold by noon: the next noon, the pencil paling until then, and off the map once it is cold; an older one (no time) never is.
  FS47Places Map(nullptr);Map.Begin(nullptr);Map.Fixes.Add(B);
  FS47MapView Fresh,Later,Cold;Map.FillMapAt(Fresh,Clock+60);Map.FillMapAt(Later,ColdAt(Clock)-3600);Map.FillMapAt(Cold,ColdAt(Clock)+1);
  FBearing Old=B;Old.Clock=Old.Until=-1;Old.bTo=Old.bRing=false; // (D45-20261110: an older save has no circle either)
  Check(ColdAt(Clock)==4*86400.+12*3600.&&ColdAt(4*86400.+1*3600.)==4*86400.+12*3600.&&Live(B,ColdAt(Clock)-1)&&!Live(B,ColdAt(Clock))&&Live(Old,1e9)
   &&Fresh.Sectors.Num()==1&&Later.Sectors.Num()==1&&Fresh.Sectors[0].Fade>Later.Sectors[0].Fade&&Later.Sectors[0].Fade>=.3f&&Cold.Sectors.IsEmpty(),
   TEXT("a bearing is cold by the next noon: it pales on the map until then and is off it after"));
  // NIGHT-20261110: the wedge on the map carries the hour of its slip; an older bearing (no clock) keeps its bare label.
  FS47MapView Bare;FS47Places Plain(nullptr);Plain.Begin(nullptr);Plain.Fixes.Add(Old);Plain.FillMapAt(Bare,1e6);
  Check(Fresh.Sectors[0].Label.EndsWith(SlipClock(Clock))&&Bare.Sectors.Num()==1&&!Bare.Sectors[0].Label.Contains(TEXT(":")),TEXT("the pencilled wedge carries the hour of its slip, an older one has none"));
  // Story's numbers never on the paper: no 47 in a degree or a clock, no 8.15 or 20.15.
  bool bClean=true;
  for(int32 D=0;D<360;++D){FBearing X=B;X.Az=D;const FString L=SlipLine(X);bClean&=!L.Contains(TEXT("47"))&&Whole(D)!=47&&Whole(D)!=147&&Whole(D)!=247&&Whole(D)!=347;}
  for(int32 Min=0;Min<24*60;++Min){const FString C=SlipClock(Min*60.);bClean&=C.Len()==5&&!C.Contains(TEXT("47"))&&C!=TEXT("08:15")&&C!=TEXT("20:15");}
  Check(bClean&&SlipClock(20*3600.+15*60.)==TEXT("20:16")&&SlipClock(19*3600.+47*60.)==TEXT("19:48"),TEXT("the slip never prints a 47, 08:15 or 20:15: a degree or a minute on"));
  // D45-20261110: the slip in plain words: the compass point, no degree or plus-minus sign (plain ASCII), what a branch is, the circle.
  {
   bool bAscii=true;const FString Paper=Line+SlipLine(Old)+SlipNote(B,0)+SlipNote(B,1)+SlipNote(B,3)+SlipNote(Old,0);
   for(const TCHAR Ch:Paper)bAscii&=Ch>=9&&Ch<127;
   Check(bAscii&&SlipLine(Old)==TEXT("DIRECTION 090 DEGREES (EAST), GIVE OR TAKE 40")&&SlipNote(B,0).Contains(TEXT("A BRANCH IS ONE ARM OF THE ANTENNA ARRAY"))&&SlipNote(B,0).Contains(TEXT("CIRCLED ON YOUR MAP"))
    &&SlipNote(B,0).Contains(TEXT("BY NOON TOMORROW"))&&SlipNote(B,2).Contains(TEXT("2 BRANCHES"))&&!SlipNote(Old,0).Contains(TEXT("CIRCLED"))&&S47Script::LintText(Paper).IsEmpty()&&!Paper.Contains(TEXT("47")),
    TEXT("the slip says the direction and its compass point, give or take, when it was logged and that it is good until noon, what a branch is, and where the circle is, in plain ASCII"));
  }
  // PLAYTEST-20261115: the circled slip says the circle follows the give or take; the wide circle's one thought is clean, and the
  // circles it is said in are the wide ones (no branch mended, or one), never the narrow ones
  Check(SlipNote(B,0).Contains(TEXT("A NARROWER BEARING DRAWS A SMALLER CIRCLE"))&&!SlipNote(Old,0).Contains(TEXT("SMALLER CIRCLE"))&&S47Script::LintText(WideThought()).IsEmpty()&&!FString(WideThought()).Contains(TEXT("47"))
   &&RingFor(SpreadFor(0))>=WideRing&&RingFor(SpreadFor(1))>=WideRing&&RingFor(SpreadFor(2))<WideRing,TEXT("the slip says a narrower bearing draws a smaller circle; the wide circle's thought is lint-clean and only for the wide circles"));
  {
   FS47Places Said(nullptr);Said.Begin(nullptr);Said.bWideSaid=true;FS47Places Back(nullptr);Back.Begin(S47J::Read(S47J::Write(Said.Save())));
   FS47Places Unsaid(nullptr);Unsaid.Begin(nullptr);
   Check(Back.bWideSaid&&!Unsaid.bWideSaid&&!Unsaid.Save()->HasField(TEXT("wideSaid")),TEXT("the wide circle's thought is said once in a game: kept across a Continue"));
   Said.Stop();Back.Stop();Unsaid.Stop();
  }
  // D45-20261110 (Tom's d45 map, the mark far south of the land): every slip from SARO has a circle that holds its target, inside the
  // rim and with its middle in the sector; the more branches, the smaller. For every place, a few far out near the rim, every roll.
  {
   TArray<FVector2D> Targets;for(const FDef& D:Defs())if(!AtSaro(D.Id))Targets.Add(FVector2D(D.X,D.Z));
   Targets.Append({FVector2D(S47OpenLand::RimX0+160,1500),FVector2D(S47OpenLand::RimX1-160,-1200),FVector2D(300,S47OpenLand::RimZ1-160),FVector2D(-560,1340)});
   bool bRinged=true,bHolds=true,bLand=true,bSector=true;
   for(const FVector2D& T:Targets)for(int32 Br=0;Br<=4;++Br)for(int32 K=0;K<=10;++K)
   {
    const FBearing R=StationFix(3,20*3600.,Br,Sx,Sz,T.X,T.Y,float(K)/10.f,TEXT("t"),float(10-K)/10.f);
    bRinged&=R.bTo&&R.bRing&&R.RingR>=60&&R.RingR<=RingFor(R.Spread);
    bHolds&=FVector2D::Distance(FVector2D(R.RingX,R.RingZ),T)<=R.RingR*.45+1;
    bLand&=S47OpenLand::InRim(R.RingX,R.RingZ,R.RingR);
    bSector&=InSector(R,R.RingX,R.RingZ);
   }
   Check(bRinged&&bHolds&&bLand&&bSector&&RingFor(40)==450&&RingFor(4)==140&&RingFor(20)<RingFor(40)&&RingFor(7)<RingFor(12),
    TEXT("a slip's circle holds what it points at, stays on the land inside the rim, has its middle in the sector, and shrinks with every branch"));
   // LOOP-CAREFUL-PAYS-20261113 (→ M3, M2): a hand fix and tight marks take a step each off the same ladder, never past the narrowest,
   // and the narrowed circle still holds its target on the land inside the sector.
   {
    bool bLadder=CarefulSteps(true,true)==2&&CarefulSteps(true,false)==1&&CarefulSteps(false,true)==1&&CarefulSteps(false,false)==0
     &&StepsTaken(0,2)==2&&StepsTaken(3,2)==1&&StepsTaken(4,2)==0&&StepsTaken(9,1)==0&&SpreadFor(0+StepsTaken(0,2))==12&&RingFor(SpreadFor(2))==240&&SpreadFor(0+StepsTaken(0,1))==20;
    bool bNarrowHolds=true;
    for(int32 Br=0;Br<=5;++Br)for(int32 St=0;St<=2;++St)
    {
     const int32 Taken=StepsTaken(Br,St);
     bLadder&=Taken>=0&&Taken<=St&&SpreadFor(Br+Taken)==SpreadFor(FMath::Min(FMath::Min(Br,4)+St,4))&&SpreadFor(Br+Taken)<=SpreadFor(Br);
     for(const FVector2D& T:Targets)for(int32 K=0;K<=10;K+=5)
     {
      const FBearing R=StationFix(3,20*3600.,Br+Taken,Sx,Sz,T.X,T.Y,float(K)/10.f,TEXT("t"),float(10-K)/10.f);
      bNarrowHolds&=R.bRing&&R.RingR<=RingFor(R.Spread)&&FVector2D::Distance(FVector2D(R.RingX,R.RingZ),T)<=R.RingR*.45+1&&S47OpenLand::InRim(R.RingX,R.RingZ,R.RingR)&&InSector(R,R.RingX,R.RingZ);
     }
    }
    Check(bLadder&&bNarrowHolds,TEXT("LOOP-CAREFUL-PAYS: a hand fix and tight marks each take one step off the spread and the circle (40/20/12/7/4, 450 to 140 m), clamped at the narrowest; the target stays inside the circle"));
   }
   // LOOP-SLIP-IN-PACKET-20261113 (→ M3): the packet's last section in the slip's plain words, the reasons and the tie to the take;
   // held for its packet it is off the map and off the slip rows, kept over a Continue, and on the map once the packet is collected.
   {
    const FBearing P=StationFix(4,Clock,2,Sx,Sz,Sx+500,Sz,.5f,TEXT("windmill"));
    FHeld H;H.Job=TEXT("FF-D0004-J2");H.Branches=0;H.Steps=2;H.Why=1|2|4;H.bSame=true;H.bOwnMarks=true;H.MarkIn=9.;H.MarkOut=13.;
    const FString Full=PacketSection(P,H);
    FHeld Loose=H;Loose.MarkOut=14.7;const FString NoNumber=PacketSection(P,Loose); // (REVIEW-20261113: shown as 14.6, the way the deck shows that mark; never 14.7)
    FHeld Other=H;Other.bSame=false;const FString Apart=PacketSection(P,Other);
    FHeld Plain0=H;Plain0.Why=4;Plain0.Steps=0;Plain0.bOwnMarks=false;const FString Teach=PacketSection(P,Plain0);
    FHeld Instr=Plain0;Instr.Why=0;Instr.bSame=false;const FString TeachSky=PacketSection(P,Instr);
    FHeld Full4=H;Full4.Branches=4;Full4.Steps=0;Full4.Why=1|4;const FString Narrowest=PacketSection(P,Full4);
    FHeld None4=Full4;None4.Why=4;const FString Silent=PacketSection(P,None4);
    const FString All=Full+NoNumber+Apart+Teach+TeachSky+Narrowest+Silent;
    bool bPlain=S47Script::LintText(All).IsEmpty()&&!All.Contains(TEXT("47"))&&!All.ToLower().Contains(TEXT("taken"))&&!All.Contains(TEXT(" C "))&&!All.ToLower().Contains(TEXT("alien"));
    for(const TCHAR Ch:All)bPlain&=Ch>=9&&Ch<127;
    const bool bFull=Full.StartsWith(TEXT("OFF-BEAM BEARING\n"))&&Full.Contains(SlipLine(P))&&Full.Contains(TEXT("GOOD UNTIL NOON"))&&Full.Contains(TEXT("CIRCLED ON YOUR MAP"))&&Full.Contains(TEXT("DIRECTION ONLY"))
     &&Full.Contains(TEXT("HAND FIX / MARKS TIGHT: AREA NARROWER BY TWO STEPS."))&&Full.Contains(TEXT("BETWEEN YOUR MARK IN AT 9.0 S AND YOUR MARK OUT AT 13.0 S CAME IN ON THIS BEARING."));
    const bool bSaid=NoNumber.Contains(TEXT("YOUR MARK OUT AT 14.6 S CAME IN ON THIS BEARING."))&&!NoNumber.Contains(TEXT("14.7"))&&Apart.Contains(TEXT("IT DOES NOT SAY THE TWO ARE THE SAME"))&&!Apart.Contains(TEXT("CAME IN ON THIS BEARING"))
     &&Teach.Contains(TEXT("MARKS SET CLOSE ROUND THE EXTRA TICKS"))&&TeachSky.Contains(TEXT("A SKY FIX MADE BY HAND MAKES"))&&!TeachSky.Contains(TEXT("MARKS SET"))
     &&Narrowest.Contains(TEXT("HAND FIX: THE AREA IS ALREADY AS NARROW AS THE ARRAY GIVES."))&&!Silent.Contains(TEXT("HAND FIX"))&&!Silent.Contains(TEXT("A SKY FIX MADE BY HAND"));
    Check(bPlain&&bFull&&bSaid,TEXT("LOOP-SLIP-IN-PACKET: the packet's last page is OFF-BEAM BEARING with the direction, spread, circle and noon, why it is narrower, and the tie to the take in his own marks; never a 47 or what it is"));
    FS47Places Hold(nullptr);Hold.Begin(nullptr);FHeldFix Hf;Hf.B=P;Hf.Info=H;Hold.Held.Add(Hf);
    FS47Places HoldAgain(nullptr);HoldAgain.Begin(S47J::Read(S47J::Write(Hold.Save())));
    FS47MapView Waiting,Out;HoldAgain.FillMapAt(Waiting,Clock+60);
    const bool bWaits=HoldAgain.HeldFor(H.Job)&&!HoldAgain.HeldFor(TEXT("FF-D0004-J1"))&&HoldAgain.Bearings().IsEmpty()&&Waiting.Sectors.IsEmpty()&&S47FieldMap::SlipCircles(Waiting).IsEmpty()&&HoldAgain.SlipRows(Clock+60).IsEmpty()
     &&HoldAgain.PacketSection(H.Job).StartsWith(TEXT("OFF-BEAM BEARING"))&&HoldAgain.PacketSection(H.Job).Contains(SlipLine(P))&&HoldAgain.PacketSection(TEXT("FF-D0004-J1")).IsEmpty();
    FString Page;int32 PageDay=0;bool bPageExtra=true;
    const bool bOut=HoldAgain.ReleasePacket(H.Job,&Page,&PageDay,&bPageExtra)&&!HoldAgain.ReleasePacket(H.Job);
    HoldAgain.FillMapAt(Out,Clock+60);
    const bool bShown=bOut&&Page.StartsWith(TEXT("OFF-BEAM BEARING"))&&PageDay==4&&!bPageExtra&&!HoldAgain.HeldFor(H.Job)&&HoldAgain.Bearings().Num()==1&&Out.Sectors.Num()==1&&S47FieldMap::SlipCircles(Out).Num()==1
     &&HoldAgain.SlipRows(Clock+60).Num()==1&&FS47Places(nullptr).HeldCount()==0;
    {
     // REVIEW-20261113: the packet left on the printer past the bearing's noon: collected at 14:00, the bearing is live (to the next
     // noon), on the map and on NOW, not cold as it arrives
     FS47Places Late(nullptr);Late.Begin(nullptr);FHeldFix Lf=Hf;Late.Held.Add(Lf);
     const double After=P.Until+2*3600.;
     FS47MapView LateMap;const bool bLateOut=Late.ReleasePacket(H.Job,nullptr,nullptr,nullptr,After);Late.FillMapAt(LateMap,After+60);
     Check(bLateOut&&Late.Bearings().Num()==1&&Late.Bearings()[0].Until>After&&Late.Bearings()[0].Until==ColdAt(After)&&LateMap.Sectors.Num()==1&&Late.SlipRows(After+60).Num()==1,
      TEXT("REVIEW: a packet collected after its bearing's noon brings the bearing live to the next noon: on the map and on NOW, never cold on arrival"));
    }
    FS47Places OldSave(nullptr);OldSave.Begin(S47J::Read(S47J::Write(Map.Save())));
    Check(bWaits&&bShown&&OldSave.HeldCount()==0&&!Map.Save()->HasField(TEXT("held")),TEXT("LOOP-SLIP-IN-PACKET: held for its packet the bearing is off the map and NOW, kept over a Continue, then on the map with its circle once the packet is collected; an older save has none"));
   }
   // The circle on the sheet with the wedge's label; the old sheet's label is "Day 4 slip, 19:52", never "D4" (read as a grid square).
   const TArray<S47FieldMap::FSlipCircle> Circles=S47FieldMap::SlipCircles(Fresh);
   // READABLE-FAR-20261127: with s47.events.ReadableFar on the circle's label carries its time after the wedge's («, good till 12:00»)
   Check(B.bRing&&Circles.Num()==1&&(S47ReadableFar::On()?Circles[0].Label.StartsWith(Fresh.Sectors[0].Label+TEXT(", good till ")):Circles[0].Label==Fresh.Sectors[0].Label)&&Fresh.Sectors[0].Label==TEXT("Day 4 slip, 19:52")&&FMath::IsNearlyEqual(Circles[0].R,B.RingR)&&!Circles[0].bChecked&&Circles[0].Where.EndsWith(TEXT("of SARO"))
    &&S47FieldMap::SlipCircles(Bare).IsEmpty(),TEXT("the map carries the live slip's circle with its day and hour; an older bearing has none"));
   // MAP-D62-20261112 (Tom, d62: the circle gone when the map was opened again after noon): the circle not yet stood in stays on the
   // sheet without its wedge, paler, for a day past the line's noon, and every opening builds it again; stood in, it goes with the line.
   {
    const TArray<S47FieldMap::FSlipCircle> Stays=S47FieldMap::SlipCircles(Cold);
    FS47MapView Again,Gone,Done;Map.FillMapAt(Again,ColdAt(Clock)+3600);Map.FillMapAt(Gone,ColdAt(Clock)+86400+1);
    // R9A-20261117 (review): "looked at" is checked: an event's circle stood in goes with the line; a place's circle stood in with the
    // place not found stays (NOW still has its row open)
    FS47Places Looked(nullptr);Looked.Begin(nullptr);FBearing Seen=B;Seen.bVisited=true;Seen.Target=TEXT("event:test");Looked.Fixes.Add(Seen);Looked.FillMapAt(Done,ColdAt(Clock)+1);
    FS47MapView StoodIn;FS47Places Unfound(nullptr);Unfound.Begin(nullptr);FBearing InNoFind=B;InNoFind.bVisited=true;Unfound.Fixes.Add(InNoFind);Unfound.FillMapAt(StoodIn,ColdAt(Clock)+1);
    Check(Cold.Sectors.IsEmpty()&&Stays.Num()==1&&(S47ReadableFar::On()?Stays[0].Label==TEXT("Day 4 slip, 19:52, missed")&&Stays[0].bMissed:Stays[0].Label==Circles[0].Label)&&!Stays[0].bChecked&&Stays[0].Fade<Circles[0].Fade&&FMath::IsNearlyEqual(Stays[0].R,B.RingR)
     &&S47FieldMap::SlipCircles(Again).Num()==1&&S47FieldMap::SlipCircles(Gone).IsEmpty()&&S47FieldMap::SlipCircles(Done).IsEmpty()&&Done.Sectors.IsEmpty()&&S47FieldMap::SlipCircles(StoodIn).Num()==1
     &&!Unfound.SlipRows(Clock+60).IsEmpty()&&!Unfound.SlipRows(Clock+60)[0].Value,
     TEXT("a slip's circle not yet looked at stays on the map after its line goes cold at noon, on every opening, for a day; checked, it goes with the line; a place's circle stood in with nothing found stays, its NOW row open"));
    Looked.Stop();Unfound.Stop();
   }
   // The slip on NOW: one row, plain words, ticked once stood in, the same words either way, gone at noon; the truck's line is no slip.
   FS47Places Rows(nullptr);Rows.Begin(nullptr);Rows.Fixes.Add(B);
   FBearing Truck=B;Truck.bCar=true;Truck.bRing=false;Rows.Fixes.Add(Truck);
   FBearing Ancient=Old;Ancient.bTo=Ancient.bRing=false;Rows.Fixes.Insert(Ancient,0);
   const TArray<TPair<FString,bool>> Open=Rows.SlipRows(Clock+60);
   Rows.Fixes[1].bVisited=true;
   const TArray<TPair<FString,bool>> Seen=Rows.SlipRows(Clock+120);
   // R9A-20261117: toward a place (the windmill), standing in the circle does not tick it: finding the place does (CheckedBy below)
   FS47Places Ev(nullptr);Ev.Begin(nullptr);FBearing Event=B;Event.Target=TEXT("event:test");Event.bVisited=true;Ev.Fixes.Add(Event);
   const TArray<TPair<FString,bool>> EvSeen=Ev.SlipRows(Clock+120);
   Check(Open.Num()==1&&!Open[0].Value&&Open[0].Key.StartsWith(TEXT("BEARING SLIP / New circle on your map, "))&&Open[0].Key.EndsWith(TEXT("of SARO. Drive out and look by noon tomorrow."))&&S47Script::LintText(Open[0].Key).IsEmpty()
    &&Seen.Num()==1&&!Seen[0].Value&&Seen[0].Key==Open[0].Key&&EvSeen.Num()==1&&EvSeen[0].Value&&EvSeen[0].Key==Open[0].Key&&Rows.SlipRows(ColdAt(Clock)+1).IsEmpty(),
    TEXT("NOW has a row for the live slip, in plain words, the words the same; a slip toward a place is not ticked by standing in its circle, one toward an event's place is; gone at noon; none for the truck's line or an older bearing"));
   Ev.Stop();
   // R9A-20261117 (paper-play critic 1): the facts that tick a slip
   {
    FBearing Place=B;Place.bVisited=true;FBearing Note=B;Note.Why=NoteFile;FBearing NoteIn=Note;NoteIn.bVisited=true;FBearing Ghost=B;Ghost.Target=TEXT("event:x");
    Check(!CheckedBy(Place,false,false,false,false)&&CheckedBy(Place,false,true,false,false)&&CheckedBy(B,false,true,false,false)&&!CheckedBy(B,false,true,true,false)&&CheckedBy(B,false,true,true,true)
     &&CheckedBy(B,true,false,false,false)&&!CheckedBy(Note,false,true,false,false)&&CheckedBy(NoteIn,false,false,false,false)&&!CheckedBy(Ghost,false,false,false,false)&&CheckedBy(Event,false,false,false,false),
     TEXT("R9A 1: a place's slip is ticked by finding the place (an older save's stood-in circle stays open until then), by the next morning's trace kept when it was found before, or followed up; a note's or an event's circle by standing in it"));
    FS47Places Lives(nullptr);Lives.Begin(nullptr);Lives.Fixes.Add(B);FBearing Truck2=B;Truck2.bCar=true;Truck2.Target=TEXT("tank");Lives.Fixes.Add(Truck2);
    Check(Lives.LiveSlipAt(TEXT("windmill"),Clock+60)&&!Lives.LiveSlipAt(TEXT("windmill"),ColdAt(Clock)+1)&&!Lives.LiveSlipAt(TEXT("tank"),Clock+60)&&!Lives.LiveSlipAt(TEXT("mine"),Clock+60)
     &&S47Dossier::LintWords({SlipFoundToast(),WidePinThought(),TooDark(TEXT("before noon")),TooDark(TEXT("by noon tomorrow"))}).IsEmpty()&&FString(SlipFoundToast()).StartsWith(TEXT("BEARING SLIP / "))
     &&Lives.FoundToast(TEXT("windmill"),true,Clock+60)==SlipFoundToast()&&Lives.FoundToast(TEXT("windmill"),false,Clock+60).IsEmpty()&&Lives.FoundToast(TEXT("windmill"),true,ColdAt(Clock)+1).IsEmpty()&&Lives.FoundToast(TEXT("tank"),true,Clock+60).IsEmpty(),
     TEXT("R9A 1: the first look at a live slip's place says it is what the array pointed at (never for a cold slip or the truck's line); the words pass LintWords"));
    // R9A-20261117 (review): the wide search follows its slip by identity: the same slip keys the same, another slip (or a truck's line
    // added before it) does not
    FBearing ElseSlip=B;ElseSlip.Target=TEXT("tank");FBearing LaterSlip=B;LaterSlip.Clock=B.Clock+60;
    Check(WideKeyOf(B)==WideKeyOf(Lives.Fixes[0])&&WideKeyOf(B)!=WideKeyOf(ElseSlip)&&WideKeyOf(B)!=WideKeyOf(LaterSlip),TEXT("R9A 2: the wide search's slip is found again by what it is, whatever the truck's lines do to the list"));
    Lives.Stop();
   }
   // R9A-20261117 (critics 2, 4, 6, 7, 8): the wide search's pin, the dead ends that point on, the find's footer, the windmill's older
   // tracks, the dark at a trace's place
   {
    const FDef* Stake=Def(TEXT("stake"));const FDef* Rock=Def(TEXT("saucer_rock"));const FDef* Trough=Def(TEXT("trough"));const FDef* Cow=Def(TEXT("cow"));
    const double Back=Stake&&Rock?AzimuthOf(Stake->X,Stake->Z,Rock->X,Rock->Z):-1,Prints=Trough&&Cow?AzimuthOf(Trough->X,Trough->Z,Cow->X,Cow->Z):-1;
    const FString StakeLine=PointsOnLine(TEXT("stake"),TEXT("M")),TroughLine=PointsOnLine(TEXT("trough"),TEXT("M"));
    Check(Stake&&FString(Stake->Finding).Contains(TEXT("026"))&&FMath::Abs(FMath::FindDeltaAngleDegrees(206.,Back))<8&&CompassWord(206)==TEXT("south-southwest")&&StakeLine.Contains(TEXT("206"))&&StakeLine.Contains(TEXT("south-southwest"))
     &&FMath::Abs(FMath::FindDeltaAngleDegrees(315.,Prints))<20&&TroughLine.Contains(TEXT("fence"))&&TroughLine.Contains(TEXT("northwest"))
     &&PointsOnTo(TEXT("stake"))==TEXT("saucer_rock")&&PointsOnTo(TEXT("trough"))==TEXT("cow")&&Def(PointsOnTo(TEXT("stake")))&&Def(PointsOnTo(TEXT("trough")))&&PointsOnTo(TEXT("cow")).IsEmpty()&&PointsOnLine(TEXT("cow"),TEXT("M")).IsEmpty()
     &&StakeLine.EndsWith(TEXT("(M) with a question mark."))&&S47Dossier::LintWords({StakeLine,TroughLine,Stake->Finding}).IsEmpty(),
     *FString::Printf(TEXT("R9A 4: the stake's 026 read backwards (206, south-southwest) lies on Saucer Rock (%.0f from the stake) and puts it on the map; the trough's prints go back toward the fence and the dead cow (%.0f); the words pass LintWords, never naming the rock"),Back,Prints));
    Check(WideSays(true,false)==1&&WideSays(true,true)==1&&WideSays(false,false)==2&&WideSays(false,true)==0&&S47Script::LintText(WidePinThought()).IsEmpty(),
     TEXT("R9A 2: a long search in a wide circle toward a place not yet on the map pencils the plotter's guess (every slip); otherwise the old thought, once a game"));
    const FString Land=FoundFooter(TEXT("tank"),true),House=FoundFooter(TEXT("kitchen"),true);
    Check(Land.Contains(TEXT("On your map now"))&&Land.Contains(TEXT("People in town"))&&!House.Contains(TEXT("map"))&&House.Contains(TEXT("field records"))&&FoundFooter(TEXT("tank"),false)==TEXT("Already in your field records.")
     &&!Land.Contains(TEXT("Kept as a field record"))&&S47Dossier::LintWords({Land,House}).IsEmpty(),
     TEXT("R9A 6: a first find says what it does: on the map (the land's places), in the field records, and the town talks more easily to somebody who has been out"));
    const FString Older=MillOlderTracks();
    Check(Older.Contains(TEXT("station truck"))&&!Older.Contains(TEXT("Reyes"))&&S47Dossier::LintWords({Older}).IsEmpty(),TEXT("R9A 7: the windmill's first-day record has the one quiet hint, older tracks with the station truck's tread, and no name"));
    bool bDark=false;
    for(int32 Seed=1;Seed<40&&!bDark;++Seed)
    {
     const FString There=TracePlace(Seed,4);if(There.IsEmpty())continue;
     const double At=2*86400.+22*3600.;FS47Places Night(nullptr);Night.Begin(nullptr);Night.Fixes.Add(StationFix(3,At,0,Sx,Sz,Sx+500,Sz,.5f,There));
     FString Other;for(const FDef& D:Defs())if(FString(D.Id)!=There&&!AtSaro(D.Id)){Other=D.Id;break;}
     FString Evening,Morning;
     bDark=Night.TraceSlipDay(There,Seed,At+60,&Evening)==4&&Night.TraceSlipDay(Other,Seed,At+60)==0&&Night.TraceSlipDay(There,Seed,ColdAt(At)+1)==0
      &&Night.TraceSlipDay(There,Seed,ColdAt(At)-10*3600.,&Morning)==4&&Evening==TEXT("by noon tomorrow")&&Morning==TEXT("before noon");
     Night.Stop();
    }
    Check(bDark&&TooDark(TEXT("by noon tomorrow")).EndsWith(TEXT("daylight by noon tomorrow."))&&TooDark(FString()).Contains(TEXT("before noon"))
     &&DarkAtTrace(19.,4,false)&&DarkAtTrace(23.5,4,false)&&DarkAtTrace(2.,4,false)&&DarkAtTrace(5.99,4,false)&&!DarkAtTrace(6.,4,false)&&!DarkAtTrace(18.99,4,false)&&!DarkAtTrace(22.,4,true)&&!DarkAtTrace(22.,0,false),TEXT("R9A 8: a live slip toward the place of the next morning's trace is known there (its day), so the dark says come back by daylight, not nothing new"));
   }
   // R8D-20261117 (first-hour critic 1): logged in the afternoon or evening, the noon is tomorrow's; after midnight it is today's
   {
    const double Day1=0,At1230=Day1+12.5*3600.,At0200=ColdAt(Clock)-10*3600.;
    FS47Places Due(nullptr);Due.Begin(nullptr);FBearing Noonish=StationFix(1,At1230,0,Sx,Sz,Sx+500,Sz,.5f,TEXT("windmill"));Due.Fixes.Add(Noonish);
    FS47Places Early(nullptr);Early.Begin(nullptr);Early.Fixes.Add(StationFix(5,At0200,0,Sx,Sz,Sx+500,Sz,.5f,TEXT("windmill")));
    const TArray<TPair<FString,bool>> Afternoon=Due.SlipRows(At1230+60),AtTwo=Early.SlipRows(At0200+60),Evening=Map.SlipRows(Clock+60),Night=Map.SlipRows(At0200);
    Check(Noonish.Until==ColdAt(At1230)&&Afternoon.Num()==1&&Afternoon[0].Key.Contains(TEXT("TOMORROW"),ESearchCase::IgnoreCase)&&Due.SlipDue(At1230+60)==TEXT("by noon tomorrow")
     &&AtTwo.Num()==1&&!AtTwo[0].Key.Contains(TEXT("TOMORROW"),ESearchCase::IgnoreCase)&&AtTwo[0].Key.EndsWith(TEXT("look before noon."))&&Early.SlipDue(At0200+60)==TEXT("before noon")
     &&Evening.Num()==1&&Night.Num()==1&&Evening[0].Key==Night[0].Key&&Map.SlipDue(At0200)==TEXT("before noon")
     &&NoonWords(ColdAt(At1230),At1230)==TEXT("by noon tomorrow")&&NoonWords(ColdAt(2*3600.),2*3600.)==TEXT("before noon")&&Due.SlipDue(ColdAt(At1230)+1).IsEmpty(),
     TEXT("R8D: a slip logged at 12:30 reads by noon tomorrow, one logged at 02:00 before noon; a row's words hold past midnight (pins), SlipDue follows the clock"));
   }
   // Saved with the bearing and back; a bearing from an older save has no circle and still loads (see the next block).
   FS47Places Again(nullptr);Again.Begin(S47J::Read(S47J::Write(Rows.Save())));
   const FBearing* Kept=Again.Bearings().FindByPredicate([](const FBearing& X){return !X.bCar&&X.bRing;});
   Check(Kept&&Kept->bTo&&Kept->bVisited&&FMath::IsNearlyEqual(Kept->RingX,B.RingX,.11)&&FMath::IsNearlyEqual(Kept->RingZ,B.RingZ,.11)&&FMath::IsNearlyEqual(Kept->RingR,B.RingR,.11)&&FMath::IsNearlyEqual(Kept->ToX,B.ToX,.11)
    &&Again.Bearings().FilterByPredicate([](const FBearing& X){return X.bRing;}).Num()==1,TEXT("a slip's circle, its target and whether it was stood in survive a Continue"));
  }
  // The direction finder: a line from where the truck stands, into Fixes; one near the last toward the same thing replaces it;
  // two from different places cross, and the crossing is on the map. Two from SARO never cross.
  FS47Places Truck(nullptr);Truck.Begin(nullptr);
  const double Tx=Sx+200,Tz=Sz+900;
  const bool bFirst=Truck.AddCarFix(Tx,Tz,45,TEXT("omen:a"),Clock,4);
  const bool bSame=!Truck.AddCarFix(Tx+40,Tz-30,44,TEXT("omen:a"),Clock+120,4)&&Truck.Bearings().Num()==1&&Truck.Bearings()[0].Az==44;
  const bool bSecond=Truck.AddCarFix(Tx+1000,Tz,315,TEXT("omen:a"),Clock+600,4)&&Truck.Bearings().Num()==2;
  FVector2D At;const bool bCross=Cross(Truck.Bearings()[0],Truck.Bearings()[1],At);
  FS47MapView Two;Truck.FillMapAt(Two,Clock+700);
  const FBearing SaroA=StationFix(4,Clock,2,Sx,Sz,Sx+500,Sz,.5f,TEXT("mine")),SaroB=StationFix(5,Clock+86400,2,Sx,Sz,Sx,Sz+500,.5f,TEXT("mine"));
  FVector2D Never;
  Check(bFirst&&bSame&&bSecond&&Truck.Bearings()[0].bCar&&Truck.Bearings()[0].FromX==Tx+40&&bCross&&FVector2D::Distance(At,FVector2D(Tx+520,Tz-520))<60
   &&Two.Sectors.Num()==2&&Two.Sectors[0].bFrom&&Two.Crossings.Num()==1&&!Cross(SaroA,SaroB,Never),
   TEXT("the direction finder's bearing is from the truck, in the fixes, and two from different places cross on the map; two from SARO never do"));
  // A save keeps the new fields; an older bearing (no clock, from SARO) reads as before.
  FS47Places Kept(nullptr);Kept.Begin(S47J::Read(S47J::Write(Truck.Save())));
  const FBearing& K=Kept.Bearings()[0];
  // LOOP-4-20261109: the counter ticks at a bearing's place only while it is live; cold by noon, no dose. An older bearing (never
  // cold) still gives one; a target that is no place gives none.
  FBearing ToWindmill=B;ToWindmill.Target=TEXT("windmill");FBearing Nowhere=ToWindmill;Nowhere.Target=TEXT("omen:a");FBearing Older=ToWindmill;Older.Clock=Older.Until=-1;
  Check(Dosed(ToWindmill,Clock+60)&&!Dosed(ToWindmill,ColdAt(Clock))&&!Dosed(ToWindmill,ColdAt(Clock)+86400)&&Dosed(Older,1e9)&&!Dosed(Nowhere,Clock+60),
   TEXT("a cold bearing gives the counter no dose at its place; a live one does"));
  // The needle: the place's own reading when nothing happened near it, and one that will not settle when something did.
  const FString Calm=NeedleReading(TEXT("All steel; the needle follows the tower and nothing else."),false),Stirred=NeedleReading(TEXT("All steel; the needle follows the tower and nothing else."),true);
  Check(Calm==TEXT("All steel; the needle follows the tower and nothing else.")&&!Calm.Contains(TEXT("settle"))&&Stirred.StartsWith(Calm)&&Stirred.Contains(TEXT("will not settle"))&&!Stirred.ToLower().Contains(TEXT("alien")),
   TEXT("the needle is calm with nothing near and will not settle after something happened near"));
  {
   // FIX10-9 (→ M3): a figure seen from a SARO window is a line from SARO on the map, labelled as the window's, and it crosses a truck's.
   FS47Places Pane(nullptr);Pane.Begin(nullptr);
   const bool bPane=Pane.AddCarFix(Sx,Sz,110,WindowTarget,Clock,4)&&Pane.AddCarFix(Tx,Tz,45,TEXT("omen:a"),Clock+60,4);
   FS47MapView PaneView;Pane.FillMapAt(PaneView,Clock+120);
   const bool bLabel=PaneView.Sectors.ContainsByPredicate([](const FS47MapSector& X){return X.Label.StartsWith(TEXT("Day 4 window"));})&&PaneView.Sectors.ContainsByPredicate([](const FS47MapSector& X){return X.Label.StartsWith(TEXT("Day 4 truck"));});
   Check(bPane&&bLabel&&Pane.Bearings()[0].bCar&&FMath::IsNearlyEqual(Pane.Bearings()[0].FromX,Sx,.11)&&!Dosed(Pane.Bearings()[0],Clock+60),
    TEXT("FIX10-9: a figure seen from a SARO window is a line from SARO on the map, \"Day N window\", beside a truck's (no dose: no place)"));
  }
  Check(Kept.Bearings().Num()==2&&K.bCar&&FMath::IsNearlyEqual(K.FromX,Tx+40,.11)&&FMath::IsNearlyEqual(K.FromZ,Tz-30,.11)&&FMath::IsNearlyEqual(K.Clock,Clock+120,.5)&&FMath::IsNearlyEqual(K.Until,ColdAt(Clock),.5),
   TEXT("a bearing's clock, its noon and the truck's place survive a Continue"));
 }
 FS47Places None(nullptr);None.Begin(nullptr);Check(None.Save()->Values.Num()==0&&None.Bearings().IsEmpty(),TEXT("an older save has none of it and writes nothing"));
 { // FELT-0212 (s47.signal.CrosstalkCross): a SARO wedge and a truck's line cross at the place; EXT-05's from the rim too; two from SARO never
  double Sx=0,Sz=0;SaroRoad(Sx,Sz);
  const double Clock=4*86400.+22*3600.,ToX=Sx+900,ToZ=Sz+1100,TrX=Sx+1500,TrZ=Sz+150;
  FS47Places X(nullptr);X.Begin(nullptr);
  const bool bWedge=X.CrosstalkWedge(TEXT("windmill"),ToX,ToZ,25,Clock,5)&&!X.CrosstalkWedge(TEXT("windmill"),ToX,ToZ,25,Clock+60,5);
  const FBearing* W=X.LiveWedge(TEXT("windmill"),Clock+60);
  const bool bShape=W&&!W->bCar&&!W->bRing&&W->bTo&&W->Spread==25&&W->Until==ColdAt(Clock)+86400.&&X.LiveWedge(TEXT("windmill"),ColdAt(Clock)+3600.)&&!X.LiveWedge(TEXT("windmill"),ColdAt(Clock)+86400.+1);
  FS47MapView Before;X.FillMapAt(Before,Clock+60);
  const bool bNoCircle=S47FieldMap::SlipCircles(Before).IsEmpty()&&Before.Sectors.Num()==1&&Before.Sectors[0].Label.StartsWith(TEXT("Day 5 carrier"));
  FVector2D At;int32 WDay=0;
  const EXLine R=X.CrosstalkLine(TEXT("windmill"),TrX,TrZ,AzimuthOf(TrX,TrZ,ToX,ToZ),Clock+900,5,true,&At,&WDay);
  const FBearing* Ring=X.Bearings().FindByPredicate([](const FBearing& B){return B.Why==NoteXCross;});
  FS47MapView After;X.FillMapAt(After,Clock+960);
  const TArray<S47FieldMap::FSlipCircle> Circles=S47FieldMap::SlipCircles(After);
  const bool bCrossed=R==EXLine::Crossed&&WDay==5&&FVector2D::Distance(At,FVector2D(ToX,ToZ))<60.&&Ring&&Ring->bRing&&Ring->RingR>=80&&Ring->RingR<=300&&Ring->Spread<25
   &&FVector2D::Distance(FVector2D(Ring->RingX,Ring->RingZ),FVector2D(ToX,ToZ))<Ring->RingR&&Circles.Num()==1&&(Circles[0].Label==TEXT("crossed, day 5")||Circles[0].Label.StartsWith(TEXT("crossed, day 5")))
   &&(X.LiveWedge(TEXT("windmill"),Clock+960)->XState&XCrossed)&&X.CrosstalkLine(TEXT("windmill"),TrX+300,TrZ-200,AzimuthOf(TrX+300,TrZ-200,ToX,ToZ),Clock+1200,5,true)==EXLine::Line;
  Check(bWedge&&bShape&&bNoCircle&&bCrossed,*FString::Printf(TEXT("FELT crosstalk cross: a catch gives a wedge from SARO (no circle, two nights); the truck's null on the carrier crosses it %.0f m from the place, a narrower circle there labelled \"crossed, day N\" (once)"),FVector2D::Distance(At,FVector2D(ToX,ToZ))));
  // EXT-05's line the same night, from the rim, crosses a wedge of day 6
  FS47Places E(nullptr);E.Begin(nullptr);
  const double E6=5*86400.+23*3600.;
  E.CrosstalkWedge(TEXT("mine"),Sx-600,Sz+1500,25,E6,6);
  const TArray<FBearing> Due=E.WedgesForTelex(E6+600,1234),Morning=E.WedgesForTelex(E6+2401,1234);
  double Fx=0,Fz=0,Az=0;bool bExt=Morning.Num()==1&&Due.IsEmpty()&&Ext05Line(1234,Morning[0],Fx,Fz,Az)&&S47OpenLand::InRim(Fx,Fz);
  double Fx2=0,Fz2=0,Az2=0;bExt&=Ext05Line(1234,Morning[0],Fx2,Fz2,Az2)&&Fx2==Fx&&Az2==Az; // (the same every time)
  FVector2D EAt;int32 EDay=0;
  bExt&=E.CrosstalkLine(TEXT("mine"),Fx,Fz,Az,E6+2700.,6,false,&EAt,&EDay)==EXLine::Crossed&&EDay==6&&FVector2D::Distance(EAt,FVector2D(Sx-600,Sz+1500))<150.;
  E.MarkTelexed(TEXT("mine"),6);bExt&=E.WedgesForTelex(E6+2800.,1234).IsEmpty()&&Ext05Delay(1234,Morning.Num()?Morning[0]:FBearing())>=1200.&&Ext05Delay(1234,Morning.Num()?Morning[0]:FBearing())<=2400.;
  { // a CROSSTALK circle learned first: pencilled, saved; an older save has none (or finds one among its bearings)
   FS47Places Learn(nullptr);Learn.Begin(nullptr);const bool bNot=!Learn.CrosstalkCircled();
   Learn.NoteCircle(NoteCrosstalk,TEXT("mine"),Sx-600,Sz+1500,E6,6,25,3600);
   FS47Places LearnBack(nullptr);LearnBack.Begin(S47J::Read(S47J::Write(Learn.Save())));
   bExt&=bNot&&Learn.CrosstalkCircled()&&LearnBack.CrosstalkCircled()&&!E.CrosstalkCircled();
  }
  const FBearing* ERing=E.Bearings().FindByPredicate([](const FBearing& B){return B.Why==NoteXCross;});
  bExt&=ERing&&CrossLabel(ERing->WedgeDay,ERing->Day)==TEXT("crossed, day 6")&&CrossLabel(6,7)==TEXT("crossed, day 6 / day 7");
  Check(bExt,*FString::Printf(TEXT("FELT crosstalk cross: EXT-05's telex the same night (20 to 40 minutes after the catch) is a line from the rim (the same for the seed) that crosses a live wedge %.0f m from the place; the wedges wait for a CROSSTALK circle pencilled first (saved)"),FVector2D::Distance(EAt,FVector2D(Sx-600,Sz+1500))));
  // two wedges from SARO never cross; a wedge round trip keeps its state
  FBearing A2=*X.LiveWedge(TEXT("windmill"),Clock+60),B2=A2;B2.Az=Whole(A2.Az+70);FVector2D Nope;
  FS47Places Back(nullptr);Back.Begin(S47J::Read(S47J::Write(X.Save())));
  const FBearing* Wb=Back.LiveWedge(TEXT("windmill"),Clock+960);const FBearing* Rb=Back.Bearings().FindByPredicate([](const FBearing& B){return B.Why==NoteXCross;});
  const FBearing* Eb=nullptr;{FS47Places EB(nullptr);EB.Begin(S47J::Read(S47J::Write(E.Save())));Eb=EB.Bearings().FindByPredicate([](const FBearing& B){return B.Why==NoteExt05;});bExt=Eb&&Eb->bCar&&FMath::IsNearlyEqual(Eb->FromX,Fx,.11);}
  Check(!WedgeCross(A2,B2,Nope)&&!Cross(A2,B2,Nope)&&Wb&&(Wb->XState&XCrossed)&&Wb->bTo&&Rb&&Rb->WedgeDay==5&&Rb->bRing&&bExt&&!WriteFix(StationFix(4,Clock,2,Sx,Sz,Sx+500,Sz,.5f,TEXT("mine")))->HasField(TEXT("x")),
   TEXT("FELT crosstalk cross: two bearings from SARO never cross; the wedge, its crossing and EXT-05's line survive a Continue; an older bearing writes none of it"));
 }
 { // FELT-0212 (s47.hive.PlaceMemory): the sign's words, plain
  bool bMemWords=MemoryLine(S47Hive::SignNone).IsEmpty();
  for(const uint8 Sg:{uint8(S47Hive::SignTracks),uint8(S47Hive::SignStones),uint8(S47Hive::SignCast)})
  {
   const FString L=(MemoryLine(Sg)+TEXT(" ")+MemoryThought(Sg)).ToLower();
   bMemWords&=MemoryLine(Sg).Len()>30&&!L.Contains(TEXT("alien"))&&!L.Contains(TEXT("47"))&&!L.Contains(TEXT("ufo"))&&!L.Contains(TEXT("saucer"));
  }
  Check(bMemWords,TEXT("FELT place memory: the sign at a place the player came back to is said in plain words (tracks ringed, a stone circle, the cast hole dug out)"));
  // HORROR-MEMORY-20261202 (s47.hive.MemoryGrow): the grown signs in plain words; found only by sight within 8 m and lit (the hid ring
  // by any light); the switch off: at 30 m as before; the line points at SARO
  bool bGrowWords=true;
  for(const uint8 Sg:{uint8(S47Hive::SignLine),uint8(S47Hive::SignTruck),uint8(S47Hive::SignHid),uint8(S47Hive::SignSurvey)})
  {
   const FString L=(MemoryLine(Sg)+TEXT(" ")+MemoryThought(Sg)).ToLower();
   bGrowWords&=MemoryLine(Sg).Len()>30&&!MemoryThought(Sg).IsEmpty()&&!L.Contains(TEXT("alien"))&&!L.Contains(TEXT("47"))&&!L.Contains(TEXT("ufo"))&&!L.Contains(TEXT("saucer"))&&!L.Contains(TEXT("jeep"))&&!L.Contains(TEXT("abduct"));
  }
  const bool bSays=!SignSays(true,S47Hive::SignStones,7.,false,true)&&SignSays(true,S47Hive::SignStones,7.,true,false)&&!SignSays(true,S47Hive::SignStones,12.,true,false)
   &&SignSays(true,S47Hive::SignHid,6.,false,true)&&!SignSays(true,S47Hive::SignHid,6.,false,false)&&!SignSays(true,S47Hive::SignNone,1.,true,true)
   &&SignSays(false,S47Hive::SignTracks,25.,false,false)&&!SignSays(false,S47Hive::SignTracks,31.,true,true);
  double Sx=0,Sz=0;SaroRoad(Sx,Sz);
  const TArray<FVector2D> Ln=LineStones(Sx+300.,Sz+400.,Sx,Sz,13,.95);
  const bool bLine=Ln.Num()==13&&FVector2D::Distance(Ln[0],FVector2D(Sx+300.,Sz+400.))<1e-6&&FVector2D::Distance(Ln[12],FVector2D(Sx,Sz))<FVector2D::Distance(Ln[0],FVector2D(Sx,Sz))-11.&&FMath::IsNearlyEqual(FVector2D::Distance(Ln[1],Ln[0]),.95,1e-6)
   &&LineStones(5,5,5,5,3,1.).Num()==3;
  Check(bGrowWords&&bSays&&bLine,TEXT("HORROR memory: the line at SARO, the ring round the truck and round the hiding spot in plain words; said only when seen within 8 m and lit (the hid ring by any light), at 30 m with s47.hive.MemoryGrow 0; the line's stones step toward SARO"));
 }
 { // N-70 (s47.hive.SurveyCopy): the counter ticks over a laid stone and nowhere else; the words are plain
  FS47Places T(nullptr);
  const bool bOn=S47Hive::SurveyCopyOn(); // (with the switch or PlaceMemory off the tick is 0 everywhere)
  const bool bNoneLaid=T.SurveyTick(10,10)==0.f;
  T.StonesSign=S47Hive::SignSurvey;T.StonesAt=TEXT("x");T.StonesXZ={FVector2D(10,10),FVector2D(13.1,10)};
  const float On=T.SurveyTick(10.1,10),Between=T.SurveyTick(11.6,10),Far=T.SurveyTick(14.,10),Second=T.SurveyTick(13.1,10.2);
  T.StonesSign=S47Hive::SignStones;const float OtherSign=T.SurveyTick(10,10);
  const FString W=(MemoryLine(S47Hive::SignSurvey)+TEXT(" ")+MemoryThought(S47Hive::SignSurvey)).ToLower();
  Check(bNoneLaid&&(bOn?On>.03f&&Second>.02f:On==0.f&&Second==0.f)&&On<S47Geiger::StoneTickMax+1e-6f&&Between==0.f&&Far==0.f&&OtherSign==0.f&&!W.Contains(TEXT("47"))&&!W.Contains(TEXT("alien")),
   TEXT("N-70 the counter ticks over a stone laid on a measured point (within 0.6 m), nothing between or beyond, nothing with another sign laid"));
 }
 { // N-81 (s47.hive.SaroSurvey): blocked points left out, the tick over SARO's stones never leaks (sound only: the clean dose is the same)
  const TArray<FVector2D> Walk={FVector2D(0,0),FVector2D(3,0),FVector2D(6,0),FVector2D(9,0),FVector2D(12,0)};
  const TArray<FVector2D> Clear=ClearPoints(Walk,[](double X,double){return X>=5.&&X<=7.;});
  bool bClear=Clear.Num()==4&&Clear[2].X==9.&&ClearPoints(TArray<FVector2D>{FVector2D(NAN,0)},[](double,double){return false;}).IsEmpty();
  FS47Places T(nullptr);
  const bool bNone=T.SurveyTick(5,5)==0.f; // nothing laid (no live mind, or the switch at 0): nothing ticks
  Check(bClear&&bNone,TEXT("N-81 points on a wall or in a room are left out of SARO's stones; nothing ticks where none lies"));
 }
 { // FIELD-SOURCES-20261114 trinn 1: a slip's source id is an optional key of its own
  FBearing Src;Src.Day=3;Src.Az=120;Src.Spread=20;Src.Target=TEXT("The dry wash");Src.Clock=3*86400.;Src.Until=Src.Clock+3600;FBearing Plain=Src;Src.SourceId=TEXT("src.n3.1");
  FBearing SrcBack,PlainBack;
  Check(ReadFix(S47J::Read(S47J::Write(WriteFix(Src))),SrcBack)&&SrcBack.SourceId==Src.SourceId&&ReadFix(WriteFix(Plain),PlainBack)&&PlainBack.SourceId.IsEmpty()&&!WriteFix(Plain)->HasField(TEXT("src")),
   TEXT("FIELD-SOURCES: a bearing keeps its SourceId over a save; one without reads and writes as before"));
 }
 { // LOOP-ARRAYPULLS-20261124 (s47.loop.ArrayPulls): the line a deaf take leaned on, the question mark, the deaf take over a save
  double Sx=0,Sz=0;SaroRoad(Sx,Sz);
  const TArray<FVector2D> Spots={FVector2D(Sx+100,Sz+1000),FVector2D(Sx-30,Sz+300),FVector2D(Sx+800,Sz),FVector2D(Sx,Sz)};
  const int32 South=PickOnLine(Spots,Sx,Sz,180,LineHalf),East=PickOnLine(Spots,Sx,Sz,90,LineHalf),North=PickOnLine(Spots,Sx,Sz,0,LineHalf);
  Check(South==1&&East==2&&North==INDEX_NONE&&PickOnLine(Spots,Sx,Sz,FMath::Sqrt(-1.),LineHalf)==INDEX_NONE&&PickOnLine({},Sx,Sz,180,LineHalf)==INDEX_NONE,
   TEXT("ARRAY-PULLS: the place nearest the line a take leaned on, within the branch's quarter of the sky, never SARO itself"));
  const double Clock=5*86400.+2*3600.;
  const double ToShack=Whole(AzimuthOf(Sx,Sz,440,930));
  FS47Places Lean(nullptr);Lean.Begin(nullptr);bool bGuess=false;
  const FString Ringed=Lean.CareRing(5,Clock,0,1,0,0,false,ToShack,&bGuess);
  if(S47LoopLedger::ArrayPulls())
   Check(Ringed==FString(Def(TEXT("shack"))->Title)&&bGuess&&Lean.Heard(TEXT("shack"))&&Lean.HasNote(NoteCare,5)&&Lean.Bearings().Num()==1&&Lean.Bearings()[0].Target==TEXT("shack")
    &&Lean.CareRing(5,Clock+60,0,1,0,0,false,ToShack).IsEmpty(),
    TEXT("ARRAY-PULLS: a careful take with nothing found rings the place nearest its line (the line shack) with a question mark, once a day"));
  FS47Places Old(nullptr);Old.Begin(nullptr);bool bOldGuess=true;
  const bool bOldRing=!Old.CareRing(5,Clock,0,1,0,0,false,-1,&bOldGuess).IsEmpty();
  Check(S47LoopLedger::ArrayPulls()?(bOldRing&&bOldGuess&&Old.HeardOf.Num()==1):(!bOldRing&&!bOldGuess&&Old.HeardOf.IsEmpty()),
   TEXT("ARRAY-PULLS: with no line known and nothing found, the nearest place not looked at is ringed with a question mark (off: none, as before)"));
  FS47Places Deaf(nullptr);Deaf.Begin(nullptr);Deaf.DeafJob=TEXT("D05-PSR");Deaf.DeafBranch=TEXT("far");Deaf.DeafAz=165;Deaf.DeafWeek=1;
  FS47Places DeafBack(nullptr);DeafBack.Begin(S47J::Read(S47J::Write(Deaf.Save())));
  FString Br;double Az=0,Az2=0;FString Br2;
  Check(DeafBack.DeafFor(TEXT("D05-PSR"),Br,Az)&&Br==TEXT("far")&&Az==165.&&DeafBack.DeafWeek==1&&!DeafBack.DeafFor(TEXT("D06-PSR"),Br2,Az2)&&!Lean.DeafFor(TEXT("D05-PSR"),Br2,Az2),
   TEXT("ARRAY-PULLS: the take that leaned toward a branch that was out, and the week its toast was said, survive a Continue (optional keys)"));
 }
 auto O=S47J::New();S47J::Set(O,TEXT("heard"),TArray<FString>{TEXT("mine"),TEXT("nowhere")});
 auto Fix=S47J::New();S47J::Set(Fix,TEXT("day"),3);S47J::Set(Fix,TEXT("az"),31.);S47J::Set(Fix,TEXT("spread"),12.);S47J::Set(Fix,TEXT("target"),TEXT("mine"));
 TArray<TSharedPtr<FJsonValue>> List;List.Add(MakeShared<FJsonValueObject>(Fix));O->SetArrayField(TEXT("fixes"),List);
 FS47Places Back(nullptr);Back.Begin(S47J::Read(S47J::Write(O)));
 {
  double Sx=0,Sz=0;SaroRoad(Sx,Sz);const FBearing& Was=Back.Bearings()[0];
  Check(Back.Heard(TEXT("mine"))&&!Back.Heard(TEXT("nowhere"))&&Back.Bearings().Num()==1&&Was.Az==31.&&Was.Clock<0&&Was.Until<0&&!Was.bCar&&Was.FromX==Sx&&Was.FromZ==Sz&&Live(Was,1e9)&&!Was.bRing&&!Was.bTo&&Back.SlipRows(1e9).IsEmpty(),
   TEXT("heard and bearings survive a Continue, an older bearing is from SARO and never cold, and nonsense is dropped"));
  // A bearing from the truck with no place to stand on is nonsense too.
  auto Bad=S47J::Clone(O);auto Car=S47J::Clone(Fix);S47J::Set(Car,TEXT("car"),true);TArray<TSharedPtr<FJsonValue>> L2;L2.Add(MakeShared<FJsonValueObject>(Car));Bad->SetArrayField(TEXT("fixes"),L2);
  FS47Places Dropped(nullptr);Dropped.Begin(S47J::Read(S47J::Write(Bad)));
  Check(Dropped.Bearings().IsEmpty(),TEXT("a bearing from the truck without where it stood is dropped"));
 }
 {
  // CHAIN-1-20261109: what the slip points at: marks first, then what is out there tonight, then a place nobody has looked at.
  Check(SlipPoints(true,true,true)==1&&SlipPoints(false,true,true)==2&&SlipPoints(false,false,true)==3&&SlipPoints(false,false,false)==0,
   TEXT("the bearing slip points at tonight's own thing before a place nobody has looked at, and at nothing when there is neither"));
  // T16-17 (→ M1, "the bearings run out"): with every place known, the slip points where the next morning's trace stands: one place a
  // day from day 2, the one DayTrace names, never the motel, the cairn or Saucer Rock; last in line, after a place nobody has looked at.
  {
   bool bOne=true,bSome=false;
   for(int32 Sd=1;Sd<=60;++Sd)for(int32 Day=2;Day<=30;++Day)
   {
    const FString P=TracePlace(Sd,Day);
    if(P.IsEmpty())continue;
    bSome=true;bOne&=!DayTrace(P,Sd,Day).IsEmpty()&&P!=TEXT("motel")&&P!=TEXT("cairn")&&P!=TEXT("saucer_rock")&&Def(P)!=nullptr;
   }
   Check(bOne&&bSome&&TracePlace(5,1).IsEmpty()&&SlipPoints(false,false,false,true)==4&&SlipPoints(false,false,true,true)==3&&SlipPoints(false,true,false,true)==2,
    TEXT("T16-17: once every place is known, the slip points at where the next morning's trace will be, after any place nobody has looked at"));
  }
  // A slip toward an event place is a bearing like any other (its target a title, not one of the ten): it is kept over a Continue,
  // goes cold by noon, and gives the counter no dose of its own.
  double Sx=0,Sz=0;SaroRoad(Sx,Sz);
  const FBearing Out=StationFix(5,19.5*3600.,0,Sx,Sz,Sx+900,Sz-1200,.5f,TEXT("the dry wash"));
  Check(Out.Target==TEXT("the dry wash")&&InSector(Out,Sx+900,Sz-1200)&&!Dosed(Out,Out.Clock)&&Live(Out,Out.Clock)&&!Live(Out,Out.Until+1),
   TEXT("a slip toward tonight's place holds the place in its sector, is live until noon, and is not one of the ten for the counter"));
 }
 {
  // The player's own marks on the map: one down, another, the first rubbed out by a touch near it, and the rest kept over a Continue.
  FS47Places Pencil(nullptr);Pencil.Begin(nullptr);
  const bool bDown=Pencil.ToggleMark(120,640,10)&&Pencil.ToggleMark(-300,900,10)&&Pencil.MapMarks().Num()==2;
  const bool bRubbed=Pencil.ToggleMark(124,643,10)&&Pencil.MapMarks().Num()==1&&Pencil.MapMarks()[0].Equals(FVector2D(-300,900));
  const bool bOff=!Pencil.ToggleMark(99999,0,10);
  FS47Places Kept(nullptr);Kept.Begin(S47J::Read(S47J::Write(Pencil.Save())));
  Check(bDown&&bRubbed&&bOff&&Kept.MapMarks().Num()==1&&Kept.MapMarks()[0].Equals(FVector2D(-300,900),.11),TEXT("pencil marks go down, rub out where they are touched, stay on the land and survive a Continue"));
  // N-34 (s47.dread.MarkMoved): the nearest mark is carried to where they were taken, keeps its number, a point off the land is refused, and it survives a Continue
  FS47Places Hand(nullptr);Hand.Begin(nullptr);
  const bool bThree=Hand.ToggleMark(120,640,10)&&Hand.ToggleMark(-300,900,10)&&Hand.ToggleMark(500,-200,10);
  const int32 Nearest=Hand.NearestMark(-250,880);
  const bool bMoved=bThree&&Nearest==1&&Hand.MoveMark(Nearest,FVector2D(400,-88))&&Hand.MapMarks().Num()==3&&Hand.MapMarks()[1].Equals(FVector2D(400,-88))&&Hand.MapMarks()[0].Equals(FVector2D(120,640))&&Hand.MapMarks()[2].Equals(FVector2D(500,-200));
  const bool bRefused=!Hand.MoveMark(1,FVector2D(99999,0))&&!Hand.MoveMark(7,FVector2D(400,-88))&&!Hand.MoveMark(-1,FVector2D(400,-88))&&Hand.MapMarks()[1].Equals(FVector2D(400,-88))&&FS47Places(nullptr).NearestMark(0,0)==INDEX_NONE;
  FS47Places Held(nullptr);Held.Begin(S47J::Read(S47J::Write(Hand.Save())));
  Check(bMoved,TEXT("N-34 the mark nearest the place is carried there and keeps its number, the others stay"));
  Check(bRefused&&Held.MapMarks().Num()==3&&Held.MapMarks()[1].Equals(FVector2D(400,-88),.11),TEXT("N-34 a point off the land or a bad number is refused, and the moved mark survives a Continue"));
 }
 {
  // D45-20261110 (D45-26): the first night's line. The windmill, on the land, never the cairn; one bearing to it for the noon slip and
  // the burst whatever their spread (no branch to two mended), the same for a seed, inside each sector, never Story's number.
  double Sx=0,Sz=0;SaroRoad(Sx,Sz);
  const FDef* Mill=Def(TEXT("windmill"));
  bool bPlace=Mill!=nullptr,bOne=true,bInside=true,bNumber=true;
  for(int32 Sd=1;Sd<=400&&Mill;++Sd)
  {
   const FString P=ArcPlace(Sd);
   bPlace&=P==TEXT("windmill")&&S47OpenLand::InRim(Mill->X,Mill->Z,60);
   const double Slip=ArcBearing(Sd,Sx,Sz,Mill->X,Mill->Z,SpreadFor(0)),Burst=ArcBearing(Sd,Sx,Sz,Mill->X,Mill->Z,18.);
   bOne&=Slip==Burst&&Slip==ArcBearing(Sd,Sx,Sz,Mill->X,Mill->Z,SpreadFor(1))&&Slip==ArcBearing(Sd,Sx,Sz,Mill->X,Mill->Z,SpreadFor(2));
   FBearing Line;Line.Az=Slip;Line.Spread=SpreadFor(2);Line.FromX=Sx;Line.FromZ=Sz;
   bInside&=InSector(Line,Mill->X,Mill->Z);
   const FString Said=FString::Printf(TEXT("%03.0f"),Slip);
   bNumber&=!Said.Contains(TEXT("47"))&&Slip>=0&&Slip<360;
  }
  Check(bPlace&&bOne&&bInside&&bNumber,TEXT("the first night's line: the windmill, on the land, one bearing for the slip and the burst that holds it, and no 47"));
  // In daylight on the first day a slip leaves the night's pointing-out for the dark; at dusk, after midnight, or another day it does not.
  Check(FreeSlip(1,12.5*3600.)&&FreeSlip(1,8*3600.)&&!FreeSlip(1,18*3600.)&&!FreeSlip(1,22*3600.)&&!FreeSlip(1,86400.+7*3600.)&&!FreeSlip(2,86400.+12*3600.),
   TEXT("only the first day's daylight slip is free of the night's one pointing-out"));
  // D48-20261110 (D46-18): day 1 at the windmill. The circle is small (150 m at most) and on the place whatever the roll or the branches;
  // the traces are there on the first two days and not after; the head is turned toward the bearing; the NOW line comes with the
  // finding, only for the first day's slip, and is plain.
  if(Mill)
  {
   bool bRing=true;
   for(int32 Br=0;Br<=4;++Br)for(int32 K=0;K<=10;++K)
   {
    FBearing R=StationFix(1,12.5*3600.,Br,Sx,Sz,Mill->X,Mill->Z,float(K)/10.f,TEXT("windmill"),float(10-K)/10.f);
    ArcRing(R);
    bRing&=R.bRing&&R.RingR>=60&&R.RingR<=150&&FMath::IsNearlyEqual(R.RingX,Mill->X)&&FMath::IsNearlyEqual(R.RingZ,Mill->Z)&&S47OpenLand::InRim(R.RingX,R.RingZ,R.RingR)&&InSector(R,R.RingX,R.RingZ);
   }
   TArray<FPart> Mine=PartsOf(Mill->Kind);const int32 Plain=Mine.Num();const int32 From=MillTraces(Mine,90.);
   bool bHead=Plain>7&&From==Plain&&Mine.Num()>Plain+20&&FMath::IsNearlyEqual(Mine[6].At.X,.2,.001)&&FMath::IsNearlyEqual(Mine[7].At.X,-.9,.001)&&FMath::IsNearlyEqual(Mine[7].Yaw,90.f);
   Check(bRing&&bHead&&Traced(TEXT("windmill"),47,1)&&Traced(TEXT("windmill"),47,2)&&!Traced(TEXT("windmill"),47,3)&&!Traced(TEXT("tank"),47,1),
    TEXT("day 1 at the windmill: a small circle on the place, the head turned toward the bearing, wire and tracks and flattened brush there for the first two days only"));
   FBearing Slip=StationFix(1,12.5*3600.,0,Sx,Sz,Mill->X,Mill->Z,.5f,TEXT("windmill"));ArcRing(Slip);
   FS47Places Quiet(nullptr);Quiet.Begin(nullptr);Quiet.Fixes.Add(Slip);
   const FString Line=TEXT("SARO / Somebody wired that windmill on purpose. The bearing may come back tonight.");
   Check(Quiet.SlipRows(12.6*3600.).Num()==1&&S47Script::LintText(Line).IsEmpty()&&!Line.Contains(TEXT("47")),
    TEXT("the slip is the only NOW row until the windmill is found, and the line that follows the finding is plain"));
  }
 }
 // N1110 (rhythm, item 12): one place a day, none on day 1, plain words, the four kinds all come, the same each time it is asked
 {
  int32 Days=0;bool bOne=true,bPlain=true;TSet<FString> Kinds;
  for(int32 Day=2;Day<=60;++Day)
  {
   int32 Here=0;
   for(const FDef& D:Defs()){const FString T=DayTrace(D.Id,47,Day);if(!T.IsEmpty()){++Here;Kinds.Add(T);bPlain&=S47Script::LintText(T).IsEmpty()&&!T.Contains(TEXT("taken"))&&T==DayTrace(D.Id,47,Day);}}
   bOne&=Here==1;Days+=Here;
  }
  bool bDayOne=true;for(const FDef& D:Defs())bDayOne&=DayTrace(D.Id,47,1).IsEmpty();
  Check(bOne&&Days==59&&bDayOne&&bPlain&&Kinds.Num()==6,TEXT("N1110: from day 2 one place a day carries one unexplained trace in plain words, six kinds, none on day 1"));
 }
 {
  // PlaceMemory on SARO/farm exterior places: group selection, farm/barn eligible, SARO base/indoor excluded, SARO<->road transform
  const bool bMemGroups=FString(MemoryGroupForArea(TEXT("saro")))==TEXT("ext.group")&&FString(MemoryGroupForArea(TEXT("motel")))==TEXT("ext.group")
   &&FString(MemoryGroupForArea(TEXT("road")))==TEXT("world.legs.road.area.group")&&FString(MemoryGroupForArea(TEXT("diner")))==TEXT("world.legs.road.area.group")
   &&MemoryGroupForArea(TEXT("station01"))==nullptr&&MemoryGroupForArea(TEXT("roswell"))==nullptr;
  FS47EventPlaces Ep(nullptr);
  bool bFarm=false,bBarn=false,bBaseSkipped=true,bIndoorSkipped=true;
  for(const FS47EventPlace& P:Ep.All())
  {
   if(P.Id==TEXT("farm"))bFarm=MemoryEventPlaceOk(P);
   else if(P.Id==TEXT("barn"))bBarn=MemoryEventPlaceOk(P);
   else if(P.Id==TEXT("saro")||P.Id==TEXT("saro_yard")||P.Id==TEXT("array"))bBaseSkipped&=!MemoryEventPlaceOk(P);
   else if(P.Id==TEXT("oldhouse")||P.Id==TEXT("motel"))bIndoorSkipped&=!MemoryEventPlaceOk(P);
  }
  const FVector FarmSaro=S47OpenLand::FromRoad(TEXT("saro"),60.,240.);
  double FarmRx=0,FarmRz=0;
  const bool bFarmCoords=S47OpenLand::RoadOf(TEXT("saro"),FarmSaro.X,FarmSaro.Z,FarmRx,FarmRz)
   &&FMath::IsNearlyEqual(FarmRx,60.,1e-6)&&FMath::IsNearlyEqual(FarmRz,240.,1e-6);
  const bool bPadGuarded=MemoryNearSaroBase(33.,-300.)&&!MemoryNearSaroBase(60.,240.);
  Check(bMemGroups&&bFarm&&bBarn&&bBaseSkipped&&bIndoorSkipped&&bFarmCoords&&bPadGuarded,
   TEXT("PlaceMemory enables farm/barn exterior places with ext.group in SARO/motel and excludes SARO base/pad and indoor rooms"));
 }
 OK&=FS47Calm::SelfTest(Lines);
 return OK;
}
