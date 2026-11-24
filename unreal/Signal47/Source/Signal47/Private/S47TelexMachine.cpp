#include "S47TelexMachine.h"
#include "S47Obj.h"
#include "S47SaroLegacyCleanup.h"
#include "S47Three.h"
#include "S47Web.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"

// TELEX-V2-20261124: the control room's teleprinter and the paper on it (S47TelexMachine.h has the why, the switch and the measures).

namespace S47TelexMachineLocal
{
 TAutoConsoleVariable<int32> CvLook(TEXT("s47.look.TelexV2"),1,TEXT("TELEX-V2-20261124: 1 (default) the control room's telex is a 1980s office teleprinter on the old cabinet (sloped keyboard with keys, printer section with a smoked hood, tear bar, paper roll on a spindle, POWER and LINE lamps, a cable to the wall), its paper a sheet that curls back over the hood; 0 the boxes as before with the flat paper. The use, the walk box and where one stands are the same in both. At once."));
 TAutoConsoleVariable<int32> CvTest(TEXT("s47.look.TelexV2Test"),-1,TEXT("TELEX-V2-20261124, for a look: -1 (default) the session decides; 0..8 the paper on the telex is drawn as with that many printed papers waiting. The look only: nothing is queued, nothing can be torn off."));
 TAutoConsoleVariable<int32> CvLitter(TEXT("s47.look.TelexFloorSheet"),-1,TEXT("TELEX-V2-20261124: -1 (default, REVIEW2-20261124) as s47.look.TelexV2: with the new telex (1) the loose printout and its roll on the floor in front of it (the web scene's clutter) are taken out, so paper at the telex means a paper waits; with the old one (0) they lie there as before; 0 always taken out; 1 always there. Read when the session's room is first stepped."));

 // The old machine's meshes by their geometry in the export (Content/WebData/manifest.json, node 327's children): the cabinet, the
 // head, the keyboard slab, its key picture, the roll, the Story's sheet. By their order when the export is another.
 TAutoConsoleVariable<int32> CvPlain(TEXT("s47.look.TelexPlainPaint"),0,TEXT("TELEX-R2-20261125: 0 (default) the telex's single parts wear the control room's own materials (/Game/Lived/Control: beige and black plastic, rack steel, chrome, ceramic; the archive props' rubber); 1 the web scene's lit material in a colour everywhere, if those sit badly on the engine's shapes. Read when the machine is made."));

 constexpr int32 GeoCabinet=194,GeoSheet=199,OldMeshes=6;

 struct FState
 {
  int32 Wait=0,LitterTries=0;
  bool bTried=false,bMade=false,bOld=false,bLitterDone=false,bJack=false;
  int32 Look=-1;            // -1 not set yet; 0 the old boxes shown; 1 the new machine shown
  double Length=-1;         // the paper as last drawn
  int32 Segs=0;
  TWeakObjectPtr<UPrimitiveComponent> StorySheet;
  TArray<TWeakObjectPtr<UPrimitiveComponent>> OldParts;  // the head, the slab, the keys, the roll (never the cabinet)
  TArray<TWeakObjectPtr<UPrimitiveComponent>> Machine;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> Paper;
  TWeakObjectPtr<UMaterialInstanceDynamic> Power,Line;
  FBox Body=FBox(ForceInit); // the made machine's own box, three.js world
 };
 TMap<TWeakObjectPtr<AS47Web>,FState> States;
 FState& StateOf(AS47Web* W)
 {
  for(auto It=States.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
  return States.FindOrAdd(W);
 }

 FQuat AboutX(double Angle){return FQuat(FVector(1,0,0),Angle);}
 // a flat piece whose own z runs along Dir (in the y-z plane)
 FQuat Along(const FVector& Dir){return AboutX(FMath::Atan2(-Dir.Y,Dir.Z));}

 struct FLook{uint32 Colour;float Rough,Metal,Specular,Opacity;const TCHAR* Asset;};
 // TELEX-R2-20261125, in EMat's order: the shell's beige plastic, the base's dark painted steel, black plastic, a function key's
 // grey, a letter key's light grey-beige, the red key, bright steel, the smoked hood (a third opaque: the platen and its paper are
 // seen through it), the roll's yellowish paper (the web version's telexPaperTex), the cable, the jack's and the rocker's ivory, the
 // three lamps' dark lenses, a key's darker cap, rubber. Asset: the control room's own material for the single parts (colour and
 // roughness maps; S47Lived's dressing wears the same); the colour stands in where there is none, and on everything instanced.
 const FLook Looks[int32(S47TelexMachine::EMat::Count)]={
  {0xb5ad97,.55f,0.f,.4f,1.f,TEXT("/Game/Lived/Control/Materials/M_Lived_Beige.M_Lived_Beige")},
  {0x505654,.5f,0.f,.45f,1.f,TEXT("/Game/Lived/Control/Materials/M_Lived_RackSteel.M_Lived_RackSteel")},
  {0x262624,.6f,0.f,.4f,1.f,TEXT("/Game/Lived/Control/Materials/M_Lived_BlackPlastic.M_Lived_BlackPlastic")},
  {0x6b6a63,.5f,0.f,.4f,1.f,nullptr},{0xcfc9b8,.42f,0.f,.45f,1.f,nullptr},{0x9a2e22,.45f,0.f,.45f,1.f,nullptr},
  {0xb5b5ae,.3f,.9f,.5f,1.f,TEXT("/Game/Lived/Control/Materials/M_Lived_Chrome.M_Lived_Chrome")},
  {0x33261c,.08f,0.f,.6f,.34f,nullptr},{0xebe3c8,.9f,0.f,.3f,1.f,nullptr},
  {0x0b0b0b,.6f,0.f,.4f,1.f,TEXT("/Game/Lived/Control/Materials/M_Lived_CableBlack.M_Lived_CableBlack")},
  {0xd6d0bb,.5f,0.f,.45f,1.f,TEXT("/Game/Lived/Control/Materials/M_Lived_Ceramic.M_Lived_Ceramic")},
  {0x12300f,.25f,0.f,.5f,1.f,nullptr},{0x3a2806,.25f,0.f,.5f,1.f,nullptr},{0x300a08,.25f,0.f,.5f,1.f,nullptr},
  {0xa9a391,.62f,0.f,.35f,1.f,nullptr},
  {0x161615,.85f,0.f,.3f,1.f,TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Rubber.M_ArchiveProps_Rubber")}};
 // the lamps lit: dim on purpose (ALARM-LAMP-20261124: what looks small in code burns out at arm's length). No light of their own.
 const FLinearColor PowerLit(.10f,.85f,.16f),LineLit(1.f,.55f,.08f);
 constexpr float LampOff=.02f,LampOn=.8f;

 // The old meshes under the telex's group: the Story's sheet, the cabinet, and the four that the new machine stands in for.
 bool FindOld(AS47Web* W,int32 Node,FState& S)
 {
  const FS47WebNode* G=W->Node(Node);if(!G)return false;
  TArray<int32> Meshes;
  for(const int32 Child:G->Children)if(const FS47WebNode* N=W->Node(Child))if(N->Geo>=0&&Cast<UPrimitiveComponent>(N->Comp.Get()))Meshes.Add(Child);
  int32 Sheet=INDEX_NONE,Cabinet=INDEX_NONE;
  for(const int32 I:Meshes){const int32 Geo=W->Node(I)->Geo;if(Geo==GeoSheet)Sheet=I;if(Geo==GeoCabinet)Cabinet=I;}
  if((Sheet==INDEX_NONE||Cabinet==INDEX_NONE)&&Meshes.Num()==OldMeshes){Cabinet=Meshes[0];Sheet=Meshes.Last();}
  if(Sheet==INDEX_NONE||Cabinet==INDEX_NONE)return false;
  S.StorySheet=Cast<UPrimitiveComponent>(W->Node(Sheet)->Comp.Get());
  S.OldParts.Reset();
  for(const int32 I:Meshes)if(I!=Sheet&&I!=Cabinet)S.OldParts.Add(Cast<UPrimitiveComponent>(W->Node(I)->Comp.Get()));
  return true;
 }

 // The wall's face behind the machine, in the machine's own z: a line from behind the cabinet's back towards +z, 30 cm over the floor,
 // through the telex's own parts. 0: nothing there within 25 cm (or too near for a cable to pass).
 double WallBehind(AS47Web* W,int32 Node,const FTransform& Machine)
 {
  UWorld* World=W->GetWorld();if(!World)return 0;
  const FVector From=S47Three::ToUE(Machine.TransformPosition(FVector(.25,.30,.262))),To=S47Three::ToUE(Machine.TransformPosition(FVector(.25,.30,.51)));
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47TelexWall),true);
  FS47Obj(W,Node).Traverse([&Q,W](FS47Obj O){if(const FS47WebNode* N=W->Node(O.I))if(const auto* C=Cast<UPrimitiveComponent>(N->Comp.Get()))Q.AddIgnoredComponent(C);});
  FHitResult Hit;if(!World->LineTraceSingleByChannel(Hit,From,To,ECC_Visibility,Q))return 0;
  const double Z=Machine.InverseTransformPosition(S47Three::ToThree(Hit.ImpactPoint)).Z;
  return Z>=.285&&Z<=.51?Z:0.;
 }

 void Place(USceneComponent* C,const FTransform& Machine,const FVector& At,const FQuat& Rot,const FVector& Size)
 {
  double E[16];S47Three::Compose(Machine.TransformPosition(At),Machine.GetRotation()*Rot,Size,E);
  C->SetWorldTransform(S47Three::MatToUE(E));
 }
 void Quiet(UPrimitiveComponent* C)
 {
  // seen, never touched: the old cabinet's own box keeps the use and the walk
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCastShadow(false);
 }

 bool Make(AS47Web* W,int32 Node,FState& S)
 {
  using namespace S47TelexMachine;
  const int32 Root=W->Handle(TEXT("room.group"));if(Root<0||!S.bOld)return false;
  UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
  UStaticMesh* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  UMaterialInterface* Clear=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Trans.M_Web_Lit_Trans"));
  if(!Cube||!Cylinder||!Base)return false;
  const FTransform Machine=W->NodeWorldThree(Node);
  const FLayout L=Layout(WallBehind(W,Node,Machine));
  // TELEX-R2-20261125: a colour of the lit material for every kind (the instanced parts, the paper, the hood, the lamps), and the
  // control room's own material over it for the single parts where there is one
  UMaterialInstanceDynamic* Mids[int32(EMat::Count)];
  UMaterialInterface* Own[int32(EMat::Count)];int32 Owned=0;
  const bool bPlain=CvPlain.GetValueOnAnyThread()!=0;
  for(int32 K=0;K<int32(EMat::Count);++K)
  {
   Own[K]=Looks[K].Asset&&!bPlain?LoadObject<UMaterialInterface>(nullptr,Looks[K].Asset,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
   if(Own[K])++Owned;
   const bool bClear=Looks[K].Opacity<1.f&&Clear;
   UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(bClear?Clear:Base,W);
   Mid->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Looks[K].Colour));Mid->SetScalarParameterValue(TEXT("Roughness"),Looks[K].Rough);
   Mid->SetScalarParameterValue(TEXT("Metalness"),Looks[K].Metal);Mid->SetScalarParameterValue(TEXT("Metallic"),Looks[K].Metal);Mid->SetScalarParameterValue(TEXT("Specular"),Looks[K].Specular);
   Mid->SetScalarParameterValue(TEXT("NativeLighting"),1);Mid->SetScalarParameterValue(TEXT("UseMap"),0);
   if(bClear)Mid->SetScalarParameterValue(TEXT("Opacity"),Looks[K].Opacity);
   Mids[K]=Mid;
  }
  S.Power=Mids[int32(EMat::LampPower)];S.Line=Mids[int32(EMat::LampLine)];
  S.Power->SetVectorParameterValue(TEXT("Emissive"),PowerLit*LampOff);S.Line->SetVectorParameterValue(TEXT("Emissive"),LineLit*LampOff);
  S.Machine.Reset();S.Paper.Reset();
  USceneComponent* Parent=W->GetRootComponent();
  // the single parts
  for(const FPart& P:L.Parts)if(!P.bMany)
  {
   const FString Name=FString(TEXT("ff_telexV2_"))+P.Name;
   auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),*Name));
   C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Parent);C->SetStaticMesh(P.Shape==EShape::Box?Cube:Cylinder);C->SetMaterial(0,Own[int32(P.Mat)]?Own[int32(P.Mat)]:static_cast<UMaterialInterface*>(Mids[int32(P.Mat)]));
   Quiet(C);C->RegisterComponent();
   // the engine's cylinder: a metre across and long along its own Z, which is three's y here
   Place(C,Machine,P.At,P.Rot,P.Shape==EShape::Box?P.Size:FVector(P.Size.X,P.Size.Y,P.Size.X));
   if(W->AdoptNode(C,Root,Name)<0){C->DestroyComponent();continue;}
   S.Machine.Add(C);
  }
  // the many alike (the keys, the tear bar's teeth, the vents): one instanced mesh for each material
  for(int32 K=0;K<int32(EMat::Count);++K)
  {
   UInstancedStaticMeshComponent* I=nullptr;
   for(const FPart& P:L.Parts)if(P.bMany&&int32(P.Mat)==K&&P.Shape==EShape::Box)
   {
    if(!I)
    {
     const FString Name=FString::Printf(TEXT("ff_telexV2_many%d"),K);
     I=NewObject<UInstancedStaticMeshComponent>(W,MakeUniqueObjectName(W,UInstancedStaticMeshComponent::StaticClass(),*Name));
     I->SetMobility(EComponentMobility::Movable);I->SetupAttachment(Parent);I->SetStaticMesh(Cube);I->SetMaterial(0,Mids[K]);
     Quiet(I);I->RegisterComponent();
     Place(I,Machine,FVector::ZeroVector,FQuat::Identity,FVector::OneVector);
     if(W->AdoptNode(I,Root,Name)<0){I->DestroyComponent();I=nullptr;break;}
     S.Machine.Add(I);
    }
    double E[16];S47Three::Compose(P.At,P.Rot,P.Size,E);
    I->AddInstance(S47Three::MatToUE(E));
   }
  }
  // the paper's pieces: made once, put away, placed and shown as the paper grows
  for(int32 K=0;K<MostSegs;++K)
  {
   const FString Name=FString::Printf(TEXT("ff_telexV2_paper%02d"),K);
   auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),*Name));
   C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Parent);C->SetStaticMesh(Cube);C->SetMaterial(0,Mids[int32(EMat::Paper)]);
   Quiet(C);C->RegisterComponent();
   Place(C,Machine,FVector(0,SlotY,SlotZ),FQuat::Identity,FVector(SheetWide,SheetThin,SegLong));
   if(W->AdoptNode(C,Root,Name)<0){C->DestroyComponent();continue;}
   C->SetHiddenInGame(true);
   S.Paper.Add(C);
  }
  FBox Body(ForceInit);
  for(const FVector& Corner:{FVector(L.Body.Min.X,L.Body.Min.Y,L.Body.Min.Z),FVector(L.Body.Max.X,L.Body.Min.Y,L.Body.Min.Z),FVector(L.Body.Min.X,L.Body.Max.Y,L.Body.Min.Z),FVector(L.Body.Max.X,L.Body.Max.Y,L.Body.Min.Z),
   FVector(L.Body.Min.X,L.Body.Min.Y,L.Body.Max.Z),FVector(L.Body.Max.X,L.Body.Min.Y,L.Body.Max.Z),FVector(L.Body.Min.X,L.Body.Max.Y,L.Body.Max.Z),FVector(L.Body.Max.X,L.Body.Max.Y,L.Body.Max.Z)})
   Body+=Machine.TransformPosition(Corner);
  S.Body=Body;S.bJack=L.bJack;S.Length=-1;S.Segs=0;S.Look=-1;
  UE_LOG(LogTemp,Display,TEXT("S47: telex V2 made: %d parts and instanced sets (%d kinds in the control room's own materials), %d keys, %d paper pieces, its box x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f (three.js world), %s"),
   S.Machine.Num(),Owned,L.Keys,S.Paper.Num(),Body.Min.X,Body.Max.X,Body.Min.Y,Body.Max.Y,Body.Min.Z,Body.Max.Z,L.bJack?TEXT("a jack on the wall behind"):TEXT("no wall found behind: the cable drops to the floor"));
  return S.Machine.Num()>0&&S.Paper.Num()==MostSegs;
 }

 // The loose printout and its roll on the floor (ControlRoomDetail: sheet .24 x .34 at (-4.2, .003, 3.74) turned .2, a roll 22 cm long
 // at (-4.15, .03, 3.62)): cut out of the room's clutter mesh (geometry 219, as the cardigan on the middle chair was). The box is in
 // the room's terms; the count is a plane and an eight-sided closed roll (34) with room for another tessellation.
 bool CutLitter(AS47Web* W,FString& Why)
 {
  S47SaroLegacyCleanup::FEdit E;E.Id=TEXT("telex_floor_printout");E.RootPath=TEXT("room.group");E.GeometryIds={219};
  E.ThreeBounds=FBox(FVector(-4.37,-.01,3.52),FVector(-4.02,.08,3.95));E.MinTriangles=2;E.MaxTriangles=96;E.bRemove=true;
  return S47SaroLegacyCleanup::Apply(W,{E},&Why);
 }

 void DrawPaper(AS47Web* W,int32 Node,FState& S,double Length)
 {
  using namespace S47TelexMachine;
  if(FMath::IsNearlyEqual(Length,S.Length,1e-6))return;
  S.Length=Length;
  TArray<FVector> Pts;SheetPath(Length,Pts);
  const int32 Segs=FMath::Min(FMath::Max(0,Pts.Num()-1),S.Paper.Num());
  const FTransform Machine=W->NodeWorldThree(Node);
  for(int32 K=0;K<S.Paper.Num();++K)
  {
   UStaticMeshComponent* C=S.Paper[K].Get();if(!C)continue;
   if(K>=Segs){if(!C->bHiddenInGame)C->SetHiddenInGame(true);continue;}
   const FVector D=Pts[K+1]-Pts[K];const double Len=D.Size();
   if(Len<1e-5){if(!C->bHiddenInGame)C->SetHiddenInGame(true);continue;}
   // a hair longer than the step, so the pieces close at the curl's outside
   Place(C,Machine,(Pts[K]+Pts[K+1])*.5,Along(D/Len),FVector(SheetWide,SheetThin,Len+.0015));
   if(C->bHiddenInGame)C->SetHiddenInGame(false);
  }
  S.Segs=Segs;
 }
}

bool S47TelexMachine::On(){return S47TelexMachineLocal::CvLook.GetValueOnAnyThread()!=0;}
int32 S47TelexMachine::Forced(){return FMath::Clamp(S47TelexMachineLocal::CvTest.GetValueOnAnyThread(),-1,MostSheets);}
bool S47TelexMachine::KeepLitter(){const int32 V=S47TelexMachineLocal::CvLitter.GetValueOnAnyThread();return V<0?!On():V!=0;} // REVIEW2-20261124: 0 = old (TelexV2 0 keeps the floor sheet)

// ---------- the paper ----------

bool S47TelexMachine::SheetShown(int32 Waiting){return Waiting>0;}

double S47TelexMachine::SheetLength(int32 Waiting,int32 Printed,double Share)
{
 if(!SheetShown(Waiting))return 0;
 const int32 Done=FMath::Clamp(Printed,0,Waiting);
 // the paper being printed comes out a line's feed at a time
 const double Part=Done<Waiting?FMath::FloorToDouble(FMath::Clamp(Share,0.,1.)*FeedSteps+1e-9)/FeedSteps:0.;
 return FMath::Min(SheetMost,SheetStub+SheetEach*(Done+Part));
}

void S47TelexMachine::SheetPath(double Length,TArray<FVector>& Out)
{
 Out.Reset();
 const double Total=FMath::Clamp(Length,0.,SheetMost);
 if(Total<=0)return;
 // Up out of the slot leaning back; past SheetRise it bends back with a curvature that grows with the way gone, so a long paper
 // rolls into a scroll over the hood and never crosses itself. Walked in 2 mm steps, a point kept every SegLong.
 constexpr double Fine=.002;
 double Y=SlotY,Z=SlotZ,Gone=0,Since=0;
 Out.Add(FVector(0,Y,Z));
 while(Gone<Total-1e-9)
 {
  const double D=FMath::Min(Fine,Total-Gone),U=FMath::Max(0.,Gone+D*.5-SheetRise);
  const double Angle=SheetLean+(U+CurlTighten*U*U*.5)/CurlRadius; // from upright, towards the back
  Y+=FMath::Cos(Angle)*D;Z+=FMath::Sin(Angle)*D;Gone+=D;Since+=D;
  if(Since>=SegLong-1e-9||Gone>=Total-1e-9){Out.Add(FVector(0,Y,Z));Since=0;}
 }
}

// ---------- the machine ----------

FBox S47TelexMachine::FPart::Bounds() const
{
 // a box's own corners turned; a cylinder as the box around it (its length along its own y)
 const FVector Half=(Shape==EShape::Box?Size:FVector(Size.X,Size.Y,Size.X))*.5;
 FBox B(ForceInit);
 for(const double X:{-1.,1.})for(const double Y:{-1.,1.})for(const double Z:{-1.,1.})B+=At+Rot.RotateVector(FVector(Half.X*X,Half.Y*Y,Half.Z*Z));
 return B;
}

S47TelexMachine::FLayout S47TelexMachine::Layout(double WallZ)
{
 using namespace S47TelexMachineLocal;
 FLayout L;
 auto Add=[&L](const TCHAR* Name,EShape Shape,EMat Mat,const FVector& At,const FVector& Size,const FQuat& Rot=FQuat::Identity,bool bMany=false,bool bWire=false)
 {
  FPart P;P.Name=Name;P.Shape=Shape;P.Mat=Mat;P.At=At;P.Size=Size;P.Rot=Rot;P.bMany=bMany;P.bWire=bWire;L.Parts.Add(P);
 };
 const FQuat AxisX=FQuat(FVector(0,0,1),-UE_DOUBLE_HALF_PI); // a cylinder's own y laid along x
 // TELEX-R2-20261125. Where coplanar faces of one material would lie in each other the widths differ by a millimetre or two.
 // Four rubber feet on the cabinet's top, the base on them (dark painted steel, 61 x 2.5 x 46.5 cm), set 1.5 cm in under the shell.
 {
  static const TCHAR* const Feet[]={TEXT("FootA"),TEXT("FootB"),TEXT("FootC"),TEXT("FootD")};int32 N=0;
  for(const double Side:{-1.,1.})for(const double End:{-.21,.185})Add(Feet[N++],EShape::Cylinder,EMat::Rubber,FVector(Side*.26,.726,End),FVector(.034,.012,0));
 }
 Add(TEXT("Base"),EShape::Box,EMat::Trim,FVector(0,.7445,-.01),FVector(.61,.025,.465));
 // The keyboard's deck: a slab sloped KeyTilt towards the operator, 17 cm along the slope, its top's front edge 7 cm over the
 // cabinet and its back edge 11.7 cm; a round nose along its front, a rail along each side.
 constexpr double DeckLong=.17,DeckThick=.035,DeckHalf=DeckLong*.5;
 const FQuat Tilt=AboutX(-KeyTilt);
 const FVector Up=Tilt.RotateVector(FVector(0,1,0)),In=Tilt.RotateVector(FVector(0,0,1));
 const FVector DeckFront(0,.790,-.258),DeckTop=DeckFront+In*DeckHalf,DeckBack=DeckFront+In*DeckLong;
 auto OnDeck=[&](double X,double Over,double Towards){return DeckTop+FVector(X,0,0)+Up*Over+In*Towards;};
 Add(TEXT("KeyDeck"),EShape::Box,EMat::Beige,OnDeck(0,-DeckThick*.5,0),FVector(Wide,DeckThick,DeckLong),Tilt);
 Add(TEXT("Nose"),EShape::Cylinder,EMat::Beige,OnDeck(0,-.012,-DeckHalf),FVector(.024,Wide-.001,0),AxisX);
 for(const double Side:{-1.,1.})Add(Side<0?TEXT("CheekA"):TEXT("CheekB"),EShape::Box,EMat::Beige,OnDeck(Side*.3125,-.003,0),FVector(.0155,.03,DeckLong-.002),Tilt);
 // The keys stand on a dark bed that lies on the deck (no well: nothing round them is higher than they are), so the gaps between
 // them are dark and the keys are light. Four rows (12, 12, 11, 10 keys, each a quarter key further right than the one above,
 // 19 mm apart), a space bar, a darker cap on every letter key.
 constexpr double BedThick=.003,Pitch=.019,KeyWide=.0155,KeyTall=.011,CapWide=.0112,CapThick=.001;
 Add(TEXT("KeyBed"),EShape::Box,EMat::Dark,OnDeck(0,BedThick*.5,.007),FVector(.47,BedThick,.112),Tilt);
 double TopRowY=0,TopRowZ=0;
 {
  const int32 Count[]={12,12,11,10};const double Shift[]={0.,.0045,.009,.0135};
  for(int32 Row=0;Row<4;++Row)for(int32 K=0;K<Count[Row];++K)
  {
   const double X=(K-(Count[Row]-1)*.5)*Pitch+Shift[Row]-.005,Towards=.045-Row*Pitch;
   Add(TEXT("Key"),EShape::Box,EMat::KeyLight,OnDeck(X,BedThick+KeyTall*.5,Towards),FVector(KeyWide,KeyTall,KeyWide),Tilt,true);++L.Keys;
   Add(TEXT("Cap"),EShape::Box,EMat::KeyCap,OnDeck(X,BedThick+KeyTall+CapThick*.5,Towards),FVector(CapWide,CapThick,CapWide),Tilt,true);
  }
  Add(TEXT("Space"),EShape::Box,EMat::KeyLight,OnDeck(0,BedThick+KeyTall*.5,.045-4*Pitch),FVector(.125,KeyTall,KeyWide),Tilt,true);++L.Keys;
  // two blocks of function keys, grey, the one nearest the operator on the right red (BREAK)
  for(const double Side:{-1.,1.})for(int32 Row=0;Row<3;++Row)for(int32 K=0;K<2;++K)
  {
   const bool bRed=Side>0&&Row==2&&K==1;
   Add(TEXT("Function"),EShape::Box,bRed?EMat::KeyRed:EMat::KeyDark,OnDeck(Side*(.196+K*Pitch),BedThick+KeyTall*.5,.045-Row*Pitch),FVector(KeyWide,KeyTall,KeyWide),Tilt,!bRed);++L.Keys;
  }
  const FVector TopRow=OnDeck(0,BedThick+KeyTall,.045);TopRowY=TopRow.Y;TopRowZ=TopRow.Z;
 }
 // The shell behind the keyboard (63.4 cm wide, to 16.7 cm over the cabinet, from 5 cm behind the middle to the back): a skirt
 // and a step under the deck's back, the housing, and its top a centimetre in from the edges, which are rounded (a cylinder
 // along each, 2 cm across).
 constexpr double HouseFront=-.05,HouseBack=.225,HouseTop=.887,ShellFoot=.757,Round=.01;
 const double HouseMid=(HouseFront+HouseBack)*.5,HouseLong=HouseBack-HouseFront;
 Add(TEXT("Skirt"),EShape::Box,EMat::Beige,FVector(0,(ShellFoot+.803)*.5,-.1275),FVector(Wide-.002,.803-ShellFoot,.155));
 Add(TEXT("Step"),EShape::Box,EMat::Beige,FVector(0,(ShellFoot+.833)*.5,-.074),FVector(Wide-.004,.833-ShellFoot,.048));
 Add(TEXT("Housing"),EShape::Box,EMat::Beige,FVector(0,(ShellFoot+HouseTop-Round)*.5,HouseMid),FVector(Wide-.006,HouseTop-Round-ShellFoot,HouseLong));
 Add(TEXT("HousingTop"),EShape::Box,EMat::Beige,FVector(0,HouseTop-Round*.5,HouseMid),FVector(Wide-.006-Round*2,Round,HouseLong-Round*2));
 Add(TEXT("EdgeFront"),EShape::Cylinder,EMat::Beige,FVector(0,HouseTop-Round,HouseFront+Round),FVector(Round*2,Wide-.006,0),AxisX);
 Add(TEXT("EdgeBack"),EShape::Cylinder,EMat::Beige,FVector(0,HouseTop-Round,HouseBack-Round),FVector(Round*2,Wide-.006,0),AxisX);
 for(const double Side:{-1.,1.})Add(Side<0?TEXT("EdgeA"):TEXT("EdgeB"),EShape::Cylinder,EMat::Beige,FVector(Side*((Wide-.006)*.5-Round),HouseTop-Round,HouseMid),FVector(Round*2,HouseLong,0),AboutX(UE_DOUBLE_HALF_PI));
 // The brow: a sloped face from the deck's back edge up to the housing's front top edge (48 degrees), in place of an upright wall
 // over the keys. On it the dark strip with the maker's plate (blank) on the left, and a rocker switch and three lamps on the right.
 {
  const FVector From=DeckBack,To(0,HouseTop-.005,HouseFront+.002);
  const FVector Dir=(To-From).GetSafeNormal(),Mid=(From+To)*.5;const double Long=FVector::Dist(From,To);
  const FQuat Slope=Along(Dir);const FVector Out=Slope.RotateVector(FVector(0,1,0));
  Add(TEXT("Brow"),EShape::Box,EMat::Beige,Mid-Out*.015,FVector(Wide-.008,.03,Long+.004),Slope);
  Add(TEXT("Strip"),EShape::Box,EMat::Dark,Mid+Out*.0015,FVector(.56,.003,.036),Slope);
  Add(TEXT("Plate"),EShape::Box,EMat::Metal,Mid+FVector(-.215,0,0)+Out*.00375,FVector(.075,.0015,.018),Slope);
  Add(TEXT("SwitchBezel"),EShape::Box,EMat::Metal,Mid+FVector(.105,0,0)+Out*.0035,FVector(.024,.001,.03),Slope);
  Add(TEXT("Switch"),EShape::Box,EMat::Ivory,Mid+FVector(.105,0,0)+Out*.0055,FVector(.015,.006,.021),Slope*AboutX(.16));
  Add(TEXT("LampPower"),EShape::Cylinder,EMat::LampPower,Mid+FVector(.17,0,0)+Out*.004,FVector(.009,.004,0),Slope);
  Add(TEXT("LampLine"),EShape::Cylinder,EMat::LampLine,Mid+FVector(.20,0,0)+Out*.004,FVector(.009,.004,0),Slope);
  Add(TEXT("LampPaper"),EShape::Cylinder,EMat::LampPaper,Mid+FVector(.23,0,0)+Out*.004,FVector(.009,.004,0),Slope);
  L.KeyShade=(HouseTop-TopRowY)/FMath::Max(.001,HouseFront-TopRowZ);
 }
 // the paper's slot in the top, and the tear bar in front of it: a steel strip with 24 teeth
 Add(TEXT("Slot"),EShape::Box,EMat::Dark,FVector(0,.8882,SlotZ),FVector(.235,.003,.022));
 Add(TEXT("TearBar"),EShape::Box,EMat::Metal,FVector(0,.894,SlotZ-.013),FVector(.24,.014,.0015));
 for(int32 K=0;K<24;++K)Add(TEXT("Tooth"),EShape::Box,EMat::Metal,FVector((K-11.5)*.01,.901,SlotZ-.013),FVector(.007,.007,.0015),FQuat(FVector(0,0,1),UE_DOUBLE_PI*.25),true);
 // The smoked hood behind the slot: a half-round cover (a cylinder 8 cm across and 30 cm long, its lower half in the housing)
 // over a dark opening; under it the platen with the paper round it, the print head on its rail. The platen's shaft comes out
 // of both ends of the hood with a black knob on each.
 {
  const FVector HoodAt(0,HouseTop,.035),PlatenAt(0,.903,.04);
  Add(TEXT("Well"),EShape::Box,EMat::Dark,FVector(0,HouseTop+.001,.035),FVector(.29,.002,.074));
  Add(TEXT("Platen"),EShape::Cylinder,EMat::Rubber,PlatenAt,FVector(.032,.262,0),AxisX);
  Add(TEXT("PlatenPaper"),EShape::Cylinder,EMat::Paper,PlatenAt,FVector(.034,.212,0),AxisX);
  Add(TEXT("Shaft"),EShape::Cylinder,EMat::Metal,PlatenAt,FVector(.008,.372,0),AxisX);
  for(const double Side:{-1.,1.})Add(Side<0?TEXT("KnobA"):TEXT("KnobB"),EShape::Cylinder,EMat::Dark,PlatenAt+FVector(Side*.174,0,0),FVector(.036,.018,0),AxisX);
  Add(TEXT("Rail"),EShape::Cylinder,EMat::Metal,FVector(0,.895,.012),FVector(.006,.27,0),AxisX);
  Add(TEXT("Head"),EShape::Box,EMat::Metal,FVector(-.05,.897,.012),FVector(.03,.014,.014));
  Add(TEXT("Hood"),EShape::Cylinder,EMat::Hood,HoodAt,FVector(.08,.30,0),AxisX);
 }
 // vents in the top beside the hood, six slots a side
 for(const double Side:{-1.,1.})for(int32 K=0;K<6;++K)Add(TEXT("Vent"),EShape::Box,EMat::Dark,FVector(Side*.245,HouseTop+.0005,.02+K*.014),FVector(.08,.0012,.005),FQuat::Identity,true);
 // the paper roll at the back (8 cm across, 21.5 cm wide) on a steel spindle between two brackets, its paper running low over the
 // top into the hood's back (under where the printed paper curls)
 for(const double Side:{-1.,1.})Add(Side<0?TEXT("BracketA"):TEXT("BracketB"),EShape::Box,EMat::Beige,FVector(Side*.125,.922,.19),FVector(.01,.07,.06));
 Add(TEXT("Spindle"),EShape::Cylinder,EMat::Metal,FVector(0,.935,.19),FVector(.012,.27,0),AxisX);
 Add(TEXT("Core"),EShape::Cylinder,EMat::Dark,FVector(0,.935,.19),FVector(.028,.219,0),AxisX);
 Add(TEXT("Roll"),EShape::Cylinder,EMat::Paper,FVector(0,.935,.19),FVector(.08,.215,0),AxisX);
 {
  const FVector From(0,.905,.163),To(0,.905,.071);const FVector D=To-From;
  Add(TEXT("Web"),EShape::Box,EMat::Paper,(From+To)*.5,FVector(SheetWide,.001,D.Size()),Along(D.GetSafeNormal()));
 }
 for(const FPart& P:L.Parts)L.Body+=P.Bounds();
 // the cable: out of the back, down behind the cabinet, to the jack on the wall 30 cm up (a wall found at least 3.5 cm behind the
 // cabinet); with no wall found it drops to the floor
 {
  constexpr double X=.25,Thick=.007;
  L.bJack=WallZ>=.285;
  TArray<FVector> Way={FVector(X,.775,.228),FVector(X,.755,.262),FVector(X,.30,.262)};
  if(L.bJack)Way.Add(FVector(X,.30,WallZ-.008));else{Way.Last().Y=.012;}
  static const TCHAR* const Names[]={TEXT("Cable0"),TEXT("Cable1"),TEXT("Cable2")};
  for(int32 K=0;K+1<Way.Num()&&K<int32(UE_ARRAY_COUNT(Names));++K)
  {
   const FVector D=Way[K+1]-Way[K];const double Len=D.Size();if(Len<.002)continue;
   Add(Names[K],EShape::Cylinder,EMat::Cable,(Way[K]+Way[K+1])*.5,FVector(Thick,Len+.004,0),FQuat::FindBetweenNormals(FVector(0,1,0),D/Len),false,true);
  }
  if(L.bJack)
  {
   Add(TEXT("JackPlate"),EShape::Box,EMat::Ivory,FVector(X,.30,WallZ-.003),FVector(.07,.11,.006),FQuat::Identity,false,true);
   Add(TEXT("JackPlug"),EShape::Box,EMat::Dark,FVector(X,.30,WallZ-.012),FVector(.024,.02,.012),FQuat::Identity,false,true);
  }
 }
 return L;
}

bool S47TelexMachine::SelfTest(TArray<FString>& Lines)
{
 using namespace S47TelexMachineLocal;
 bool Good=true;auto C=[&](bool Ok,const FString& Text){Lines.Add(FString(Ok?TEXT("PASS "):TEXT("FAIL "))+TEXT("telex: ")+Text);Good&=Ok;};
 // the paper
 {
  bool bIff=!SheetShown(0)&&!SheetShown(-1)&&SheetLength(0,0,0)==0&&SheetLength(0,3,.5)==0;
  for(int32 N=1;N<=MostSheets;++N)bIff&=SheetShown(N)&&SheetLength(N,N,0)>0&&SheetLength(N,0,0)>0;
  C(bIff,TEXT("a sheet is on the machine exactly when something waits: none with nothing (whatever was printed before), one from the first line of the first paper"));
  bool bGrows=true;
  for(int32 N=1;N<4;++N)bGrows&=SheetLength(N+1,N+1,0)>SheetLength(N,N,0)+.05;
  for(int32 N=4;N<MostSheets;++N)bGrows&=SheetLength(N+1,N+1,0)>=SheetLength(N,N,0);
  C(bGrows&&SheetLength(1,1,0)<.15&&SheetLength(3,3,0)>.30&&SheetLength(MostSheets,MostSheets,0)<=SheetMost,TEXT("its length grows with the papers waiting: a short sheet for one (13.5 cm), a curl for three (35.5 cm), never past 47 cm"));
  // torn off (all printed papers go together): what is left is the paper still printing, or nothing
  C(SheetLength(0,0,0)==0&&SheetLength(1,0,.5)<SheetLength(3,2,.5)&&SheetLength(1,0,.5)>0,TEXT("torn off it is gone (or only the paper still printing stands); a new one brings it back"));
  bool bSteps=true;int32 Changes=0;double Last=SheetLength(1,0,0);
  for(int32 K=1;K<=240;++K){const double Now=SheetLength(1,0,K/240.);if(Now<Last-1e-9)bSteps=false;if(Now>Last+1e-9){++Changes;if(Now-Last>SheetEach/FeedSteps+1e-6)bSteps=false;}Last=Now;}
  C(bSteps&&Changes==FeedSteps&&FMath::IsNearlyEqual(SheetLength(1,0,1.),SheetLength(1,1,0),1e-9),TEXT("a printing paper comes out in twelve line feeds, never back, and ends as long as a printed one"));
 }
 const FLayout Jack=Layout(.318),Bare=Layout(0);
 {
  // the curl: over the slot and the hood, never down into the hood, never further back than the roll or higher than the old sheet stood
  bool bClear=true,bPieces=true,bApart=true;double High=0,Far=0;
  const FPart* Hood=Jack.Parts.FindByPredicate([](const FPart& P){return FCString::Strcmp(P.Name,TEXT("Hood"))==0;});
  // TELEX-R2-20261125: the hood is a half-round one: the paper keeps off its round, measured from its axis
  const double HoodY=Hood?Hood->At.Y:0,HoodZ=Hood?Hood->At.Z:0,HoodRound=Hood?Hood->Size.X*.5:1e9;double Near=1e9;
  for(int32 N=1;N<=MostSheets;++N)
  {
   TArray<FVector> Pts;SheetPath(SheetLength(N,N,0),Pts);
   bPieces&=Pts.Num()>=2&&Pts.Num()-1<=MostSegs&&Pts[0].Equals(FVector(0,SlotY,SlotZ),1e-9);
   for(int32 K=1;K<Pts.Num();++K)
   {
    const FVector& P=Pts[K];High=FMath::Max(High,P.Y);Far=FMath::Max(Far,P.Z);
    const FVector Half=(Pts[K-1]+P)*.5;
    Near=FMath::Min3(Near,FMath::Sqrt(FMath::Square(P.Y-HoodY)+FMath::Square(P.Z-HoodZ))-HoodRound,FMath::Sqrt(FMath::Square(Half.Y-HoodY)+FMath::Square(Half.Z-HoodZ))-HoodRound);
    if(P.Y<SlotY+.005||P.Z<SlotZ-1e-9)bClear=false;
    bPieces&=FVector::Dist(Pts[K-1],P)<=SegLong+.0005;
   }
   for(int32 A=0;A<Pts.Num();++A)for(int32 B=A+4;B<Pts.Num();++B)if(FVector::Dist(Pts[A],Pts[B])<.012)bApart=false;
  }
  C(Hood&&Hood->Shape==EShape::Cylinder&&bClear&&Near>=.008&&High<=OldTop-.2&&Far<=Back-.08,FString::Printf(TEXT("the paper stands out of the slot and curls back over the half-round hood: never under 8 mm from it (%.1f mm), at most %.1f cm up and %.1f cm back"),Near*1000,High*100,Far*100));
  C(bPieces&&bApart,TEXT("it is drawn of at most 27 flat pieces of 1.8 cm, and the scroll never lies on itself (12 mm between its turns)"));
 }
 // the machine
 {
  const FBox B=Jack.Body;
  C(Jack.Parts.Num()>0&&B.IsValid&&B.GetSize().X>=.60&&B.GetSize().X<=.70&&B.GetSize().Z>=.45&&B.GetSize().Z<=.55&&FMath::Abs(B.Min.Y-CabinetTop)<1e-6&&B.Max.Y<=Top+1e-6,
   FString::Printf(TEXT("a desk teleprinter on the cabinet's top: %.1f cm wide, %.1f cm deep, %.1f cm tall with its roll"),B.GetSize().X*100,B.GetSize().Z*100,(B.Max.Y-B.Min.Y)*100));
  C(B.Min.X>=-OldHalfWide&&B.Max.X<=OldHalfWide&&B.Min.Z>=OldFront&&B.Max.Z<=OldBack&&B.Max.Y<=OldTop&&B.Min.Z>=Front-1e-6&&B.Max.Z<=Back+1e-6,
   TEXT("nothing of it stands outside the old machine's own box (the cabinet's sides and back, the old keyboard's front, the old sheet's top): where one stands to use it and what it cleared are as they were"));
  // the neighbours in the room's terms (ControlRoom.ts, ControlRoomDetail): the pot plant in the corner (its leaves to x -5.20), the
  // extinguisher on the wall (x -3.28..-3.12), the wall's face at z 4.498; the machine's group stands at (-4.2, 0, 4.18)
  const FVector Home(-4.2,0,4.18);const FBox World=B.ShiftBy(Home);
  const FBox Plant(FVector(-6.,0,3.55),FVector(-5.20,1.,4.5)),Extinguisher(FVector(-3.28,.30,4.31),FVector(-3.12,.82,4.5));
  C(!World.Intersect(Plant)&&!World.Intersect(Extinguisher)&&World.Min.X-Plant.Max.X>.5&&Extinguisher.Min.X-World.Max.X>.5&&World.Max.Z<4.498-.05,
   FString::Printf(TEXT("its box keeps clear of the pot plant (%.0f cm), the fire extinguisher (%.0f cm) and the wall behind (%.1f cm)"),(World.Min.X-Plant.Max.X)*100,(Extinguisher.Min.X-World.Max.X)*100,(4.498-World.Max.Z)*100));
  bool bWire=Jack.bJack&&!Bare.bJack,bWall=true;int32 Wires=0;
  for(const FPart& P:Jack.Parts)if(P.bWire){++Wires;const FBox W=P.Bounds();if(W.Max.Z>.318+1e-6||(W.Min.Y<CabinetTop&&W.Min.Z<OldBack+.004)||W.Min.Y<0)bWall=false;}
  for(const FPart& P:Bare.Parts)if(P.bWire&&(P.Bounds().Max.Z>OldBack+.02||P.Bounds().Min.Y<0))bWall=false;
  C(bWire&&bWall&&Wires==5&&!Layout(.27).bJack,TEXT("the cable runs down behind the cabinet to a jack plate on the wall's face (never into the wall or the cabinet); with no wall found, or one too near, it drops to the floor and there is no jack"));
  const FPart* Hood=Jack.Parts.FindByPredicate([](const FPart& P){return FCString::Strcmp(P.Name,TEXT("Hood"))==0;});
  int32 Letters=0,Grey=0,Red=0,Caps=0,Teeth=0,Lamps=0,Feet=0,Knobs=0,Rounds=0;bool bKeys=true,bHood=false,bRoll=false,bBar=false,bSwitch=false,bPlate=false,bPlaten=false,bBed=false;
  double BaseWide=0,ShellWide=0,BedTop=-1e9,KeyFoot=1e9,HighShell=0,HighKey=0;
  for(const FPart& P:Jack.Parts)
  {
   const FString Name(P.Name);
   if(Name==TEXT("Key")||Name==TEXT("Space")){++Letters;bKeys&=P.bMany&&P.Mat==EMat::KeyLight;HighKey=FMath::Max(HighKey,P.Bounds().Max.Y);KeyFoot=FMath::Min(KeyFoot,FVector::DotProduct(P.At,P.Rot.RotateVector(FVector(0,1,0)))-P.Size.Y*.5);}
   if(Name==TEXT("Function")){if(P.Mat==EMat::KeyRed)++Red;else{++Grey;bKeys&=P.bMany&&P.Mat==EMat::KeyDark;}}
   if(Name==TEXT("Cap")){++Caps;bKeys&=P.bMany&&P.Mat==EMat::KeyCap&&P.Size.X<.0155;}
   if(Name==TEXT("KeyBed")){bBed=P.Mat==EMat::Dark;BedTop=FVector::DotProduct(P.At,P.Rot.RotateVector(FVector(0,1,0)))+P.Size.Y*.5;}
   if(Name.StartsWith(TEXT("Foot"))&&P.Mat==EMat::Rubber&&FMath::Abs(P.Bounds().Min.Y-CabinetTop)<1e-6)++Feet;
   if(Name.StartsWith(TEXT("Knob"))&&P.Shape==EShape::Cylinder&&Hood&&FMath::Abs(P.At.X)-P.Size.Y*.5>Hood->Size.Y*.5)++Knobs;
   if(Name.StartsWith(TEXT("Edge"))&&P.Shape==EShape::Cylinder&&P.Mat==EMat::Beige)++Rounds;
   if(Name==TEXT("Nose")&&P.Shape==EShape::Cylinder)++Rounds;
   if(Name==TEXT("Base")&&P.Mat==EMat::Trim)BaseWide=P.Size.X;
   if(Name==TEXT("Housing")&&P.Mat==EMat::Beige){ShellWide=P.Size.X;HighShell=P.Bounds().Max.Y;}
   bSwitch|=Name==TEXT("Switch");bPlate|=Name==TEXT("Plate")&&P.Mat==EMat::Metal;
   bPlaten|=Name==TEXT("Platen")&&P.Mat==EMat::Rubber&&Hood&&FMath::Sqrt(FMath::Square(P.At.Y-Hood->At.Y)+FMath::Square(P.At.Z-Hood->At.Z))+P.Size.X*.5<Hood->Size.X*.5;
   if(Name==TEXT("Tooth"))++Teeth;
   if(Name.StartsWith(TEXT("Lamp")))++Lamps;
   bHood|=P.Mat==EMat::Hood;bRoll|=Name==TEXT("Roll")&&P.Mat==EMat::Paper&&P.Bounds().Max.Z<=Back+1e-6;bBar|=Name==TEXT("TearBar")&&P.At.Z<SlotZ;
   // every key stands on the sloped deck, inside the well's width
   if(Name==TEXT("Key")||Name==TEXT("Space")||Name==TEXT("Function"))bKeys&=FMath::Abs(P.At.X)+P.Size.X*.5<=.26&&P.Bounds().Min.Z>=Front&&P.Bounds().Max.Z<-.07;
  }
  C(bKeys&&Letters==46&&Caps==45&&Grey==11&&Red==1&&Jack.Keys==58,TEXT("the keyboard is keys, not a slab: four rows and a space bar (46, light, a darker cap on each letter key) and two blocks of grey function keys (12, one red), instanced, on the sloped deck"));
  // TELEX-R2-20261125: the keys are not in a well and not under a wall: they stand on a dark bed on the deck, and from the top
  // row's keys the housing's front top edge is under 30 degrees up
  C(bBed&&FMath::Abs(KeyFoot-BedTop)<1e-6&&Jack.KeyShade>0&&Jack.KeyShade<.58&&HighKey<HighShell+.02,FString::Printf(TEXT("the keys stand on a dark bed on the deck (dark between them, no well round them), and the housing behind rises %.0f degrees over the top row"),FMath::RadiansToDegrees(FMath::Atan(Jack.KeyShade))));
  C(Feet==4&&BaseWide>0&&BaseWide<ShellWide-.015&&Rounds==5,FString::Printf(TEXT("four rubber feet on the cabinet, a dark base %.1f cm narrower than the lighter shell over it, the deck's nose and the housing's four top edges rounded"),(ShellWide-BaseWide)*100));
  C(bHood&&bRoll&&bBar&&Teeth==24&&Lamps==3&&bPlaten&&Knobs==2&&bSwitch&&bPlate,TEXT("a smoked hood with the platen under it and a knob on the shaft's each end outside it, a paper roll at the back, a tear bar with 24 teeth in front of the slot, three lamps, a rocker switch and a blank plate on the brow"));
  C(Looks[int32(EMat::Hood)].Opacity<=.4f&&Looks[int32(EMat::Trim)].Asset&&Looks[int32(EMat::Beige)].Asset&&Looks[int32(EMat::Rubber)].Asset&&!Looks[int32(EMat::KeyLight)].Asset&&!Looks[int32(EMat::Hood)].Asset&&!Looks[int32(EMat::LampPower)].Asset,TEXT("the hood is at most 40 per cent opaque; shell, base and rubber have a material of the control room's, the instanced keys, the hood and the lamps the lit colour"));
  C(LampOn<=1.f&&LampOff<.05f,TEXT("the lamps are dim (emissive under 1) and have no light of their own"));
 }
 {
  IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.TelexV2"));
  IConsoleVariable* T=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.TelexV2Test"));
  C(V&&T&&On()==(V->GetInt()!=0)&&Forced()>=-1&&Forced()<=MostSheets&&FCString::Atoi(*V->GetDefaultValue())==1&&FCString::Atoi(*T->GetDefaultValue())==-1,
   TEXT("s47.look.TelexV2 is the switch (default 1): 0 hands the telex back to the old boxes and their flat paper (Step answers false and shows them again)"));
 }
 return Good;
}

// ---------- in the world ----------

bool S47TelexMachine::Step(AS47Web* W,int32 Waiting,int32 Printed,double Share,bool bPower,bool bPrinting)
{
 using namespace S47TelexMachineLocal;
 if(!W||!W->IsLoaded())return false;
 const int32 Node=W->Handle(TEXT("room.objs.telex"));if(Node<0)return false;
 FState& S=StateOf(W);
 if(!S.bOld)S.bOld=FindOld(W,Node,S);
 // the Story's sheet with its text: never Freeform's paper. Put away in game too, whatever shows the room's parts again.
 if(UPrimitiveComponent* Sheet=S.StorySheet.Get())if(!Sheet->bHiddenInGame)Sheet->SetHiddenInGame(true);
 // the loose printout on the floor: once, a few frames in, when the room's meshes are ready (tried twelve times, ten frames apart, then left lying)
 if(!S.bLitterDone&&++S.Wait>=3)
 {
  if(KeepLitter())S.bLitterDone=true;
  else if(S.Wait%10==3)
  {
   FString Why;
   if(CutLitter(W,Why))S.bLitterDone=true;
   else if(++S.LitterTries>=12){S.bLitterDone=true;UE_LOG(LogTemp,Warning,TEXT("S47: telex: the loose printout on the floor stays: %s"),*Why);}
  }
 }
 const bool bWant=On();
 if(bWant&&!S.bTried&&S.Wait>=3){S.bTried=true;S.bMade=Make(W,Node,S);if(!S.bMade)UE_LOG(LogTemp,Warning,TEXT("S47: telex V2 could not be made; the old boxes stay"));}
 const bool bNew=bWant&&S.bMade;
 if(S.Look!=int32(bNew)&&(S.bMade||S.bTried||!bWant))
 {
  S.Look=int32(bNew);
  for(const auto& Old:S.OldParts)if(UPrimitiveComponent* C=Old.Get())C->SetHiddenInGame(bNew);
  for(const auto& Part:S.Machine)if(UPrimitiveComponent* C=Part.Get())C->SetHiddenInGame(!bNew);
  if(!bNew){for(const auto& Piece:S.Paper)if(UStaticMeshComponent* C=Piece.Get())C->SetHiddenInGame(true);S.Length=-1;S.Segs=0;}
 }
 if(!bNew)return false;
 DrawPaper(W,Node,S,SheetLength(Waiting,Printed,Share));
 // POWER: lit while the station has power. LINE: steady while it prints, a slow blink while a printed paper waits.
 const bool bWaits=Printed>0&&Waiting>0;
 const bool bLine=bPower&&(bPrinting||(bWaits&&FMath::Fmod(FPlatformTime::Seconds(),1.2)<.6));
 if(UMaterialInstanceDynamic* Mid=S.Power.Get())Mid->SetVectorParameterValue(TEXT("Emissive"),PowerLit*(bPower?LampOn:LampOff));
 if(UMaterialInstanceDynamic* Mid=S.Line.Get())Mid->SetVectorParameterValue(TEXT("Emissive"),LineLit*(bLine?LampOn:LampOff));
 return true;
}

void S47TelexMachine::Stop(AS47Web* W)
{
 using namespace S47TelexMachineLocal;
 if(!W)return;
 FState* S=States.Find(W);if(!S)return;
 for(const auto& Piece:S->Paper)if(UStaticMeshComponent* C=Piece.Get())C->SetHiddenInGame(true);
 S->Length=-1;S->Segs=0;
}

bool S47TelexMachine::WorldCheck(AS47Web* W,bool bNew,int32 Waiting,TArray<FString>& Lines)
{
 using namespace S47TelexMachineLocal;
 bool Good=true;auto C=[&](bool Ok,const FString& Text){Lines.Add(FString(Ok?TEXT("PASS "):TEXT("FAIL "))+Text);Good&=Ok;};
 FState* S=W?States.Find(W):nullptr;
 if(!S||!S->bOld){C(false,TEXT("the telex's old meshes were found under room.objs.telex (the cabinet and the Story's sheet)"));return false;}
 const UPrimitiveComponent* Sheet=S->StorySheet.Get();
 C(Sheet&&Sheet->bHiddenInGame,TEXT("the Story's sheet with its text is put away: no sheet stands on the machine by itself"));
 bool bOldAway=S->OldParts.Num()==OldMeshes-2,bOldShown=bOldAway;
 for(const auto& Old:S->OldParts){const UPrimitiveComponent* P=Old.Get();bOldAway&=P&&P->bHiddenInGame;bOldShown&=P&&!P->bHiddenInGame;}
 int32 Shown=0;for(const auto& Piece:S->Paper)if(const UStaticMeshComponent* P=Piece.Get())if(!P->bHiddenInGame)++Shown;
 if(!bNew)
 {
  bool bAway=true;for(const auto& Part:S->Machine)if(const UPrimitiveComponent* P=Part.Get())bAway&=P->bHiddenInGame;
  C(bOldShown&&bAway&&Shown==0,TEXT("s47.look.TelexV2 0: the old head, keyboard, keys and roll stand again, the new machine and its paper are away"));
  return Good;
 }
 bool bShown=S->bMade&&S->Machine.Num()>0;for(const auto& Part:S->Machine){const UPrimitiveComponent* P=Part.Get();bShown&=P&&!P->bHiddenInGame;}
 C(bOldAway&&bShown,FString::Printf(TEXT("s47.look.TelexV2 1: the new machine stands (%d parts), the old head, keyboard, keys and roll are away, the cabinet stays"),S->Machine.Num()));
 TArray<FVector> Pts;SheetPath(SheetLength(Waiting,Waiting,0),Pts);
 C((Shown>0)==SheetShown(Waiting)&&Shown==FMath::Max(0,Pts.Num()-1),FString::Printf(TEXT("with %d waiting the paper is %d pieces (%.1f cm)"),Waiting,Shown,SheetLength(Waiting,Waiting,0)*100));
 // nothing else of the room inside the machine's own box (over the cabinet's top, a centimetre in from its faces)
 if(UWorld* World=W->GetWorld();World&&S->Body.IsValid)
 {
  const FBox In(S->Body.Min+FVector(.01,.02,.01),S->Body.Max-FVector(.01));
  const FVector Mid=S47Three::ToUE(In.GetCenter()),Half=S47Three::DirToUE(In.GetExtent())*100.;
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47TelexClear),false);
  FS47Obj(W,W->Handle(TEXT("room.objs.telex"))).Traverse([&Q,W](FS47Obj O){if(const FS47WebNode* N=W->Node(O.I))if(const auto* P=Cast<UPrimitiveComponent>(N->Comp.Get()))Q.AddIgnoredComponent(P);});
  TArray<FOverlapResult> Over;World->OverlapMultiByChannel(Over,Mid,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeBox(Half),Q);
  FString Names;for(const FOverlapResult& O:Over)if(const UPrimitiveComponent* P=O.GetComponent())if(!P->bHiddenInGame&&P->IsVisible())Names+=(Names.IsEmpty()?TEXT(""):TEXT(", "))+P->GetName();
  C(Names.IsEmpty(),Names.IsEmpty()?FString(TEXT("nothing else of the room that answers a query stands inside the machine's box")):TEXT("inside the machine's box: ")+Names);
 }
 Lines.Add(FString::Printf(TEXT("NOTE the machine's box x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f, %s"),S->Body.Min.X,S->Body.Max.X,S->Body.Min.Y,S->Body.Max.Y,S->Body.Min.Z,S->Body.Max.Z,S->bJack?TEXT("jack on the wall"):TEXT("no wall found behind (no jack)")));
 return Good;
}
