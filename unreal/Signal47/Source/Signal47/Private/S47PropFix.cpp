// PROP-FIX-20261124 (Tom's pictures of 0.9.203 from his TV: "graphics errors: things that go into each other. A radio in a place
// where it says radios are forbidden? Something stuck into the radio and the box.").
//
// What stood wrong on the control room's west wall and console, each measured in the sources (three metres: x, height y, z):
//  - the dented lunch pail of the lived-in dressing (ArtSource/Lived/control_dressing.py, LX0 -5.68, LY0 1.40, LZ0 -.72: x -5.775..
//    -5.585, y 1.40..1.65, z -.865..-.575, baked into SM_Lived_ControlDressing) was put 8 cm over the filing cabinets' top (1.32)
//    and into the export's archive carton (lic:archive_box, instance 0 at (-5.70, 1.32, -.62): x -5.907..-5.493, y 1.32..1.56,
//    z -.776..-.464; its typed card "RX LOGS 1979 - 1980" is clutter:control:labels). The pail cannot move without a new mesh, so the
//    carton does: 27.5 cm south into the free top between the pail and the fan, with its card and the papers on its lid; the
//    retained file, pages and notebook that lay under the radio (Config/Props/control-detail.json, at z -1.21 where the radio
//    stands at z -1.15) go under the pail, and a ledger takes up what is left of the 8 cm.
//  - the keepsake shelf (S47RoomDecor: z -1.2..-.4, board at 1.775..1.80) crossed the LISTEN poster (export node 163: y 1.66..2.58,
//    z -.91..-.29), and the cable tray's wall bracket at z -.6 (y 2.455..2.565) stood over its top word. The shelf is where the
//    game uses it, so the poster moves: 65 cm south, between the shelf's end and the first picture frame (from z .47), clear of
//    the brackets at z -.6 and .6.
//  - the printout hanging off the console's front (export clutter, x -.745..-.495, y .36..78, z -3.455..-3.429) began inside the
//    new rolled edge (ArtSource/SaroInteriors/control_finishes.py: z -3.452..-3.442, y .7375..7725), so it was seen only from under
//    the edge, loose in the air. It comes 1.6 cm out, over the edge, with a strip of masking tape across the bend.
//  - the radio: a receiver, which the station's rule never forbade (the sign said NO TRANSMITTERS; it was taken down on 16 November,
//    D76-QUIET, because the game runs on the walkie and the CB; a strip of it is still on Dale's research wall). The set is used by
//    the game (on and off, the far station, the knock at the door, the album), so it stays, with a typed card on the wall over it.
//
// PROP-FIX-R2-20261125, two things left over from the audit of the pictures of d208:
//  - the control room's wall calendar (S47EastWingProps: SM_EW_Calendar1986 at (-5.990, 1.40, -1.90), 30.4 x 51.6 cm) hung behind
//    the lived-in dressing's tape shelf (z -2.40..-1.56, to y 1.92), which came later: all of it covered. It goes to the one free
//    strip of the west wall, between the tape shelf's end and the keepsake shelf (z -1.56..-1.20), over the radio's card: its
//    bottom at 1.83, its top (2.346) under the cable tray (from 2.455). Its printed sheet hangs on the blade and goes with it.
//  - the radio's telescopic aerial is part of the set's mesh (Desktop source build_props.py: from the set's north end up to its
//    tip 41.75 cm over the cabinet at the south end), so it cannot be lowered or turned by itself. Its tip stood at
//    (-5.71, 1.7375, -.974): under the keepsake shelf (board from 1.775, its bracket arm at 1.738 at z -1.12), 7 cm in front of
//    the board, and from the room it read as touching the bracket. Nothing lower or further along the cabinets is free (the tape
//    shelf north, the pail's stack south), so the set is turned 55 degrees towards the console (its face to the operator's chair)
//    and moved 19 cm north and 2.5 cm out: the tip now stands 1.6 cm north of the shelf's end and 46 cm out from the wall (25 cm
//    in front of the board), the set's four feet on the cabinets' top, its north corner 4 cm over their end and 4 cm short of
//    the tape shelf.
//
// Nothing here is new geometry in a file: instances and nodes moved, triangles of the export's clutter batch relocated
// (S47SaroLegacyCleanup; g219 keeps its CPU copy, Tools/saro1986/import_assets.py), engine cubes and one typed card. The four empty
// frames south of the cabinets are the album's (FS47RoomDecor: E on a frame hangs a photograph or a poster); they stay.
//
// s47.look.PropFix 1 (the default); 0 puts every piece back where it stood in 0.9.203, at once (the calendar and the radio too). -S47PropFixOff: as 0.
//
// NO-RADIO-20261125 (Tom 24 Nov: "The radio must of course be removed... the ban on radios"; S47SaroNoRadio.h): with
// s47.saro.NoRadio 1 (the default, whatever s47.look.PropFix says) the radio's node (room.objs.radio: the KELVORA set and the
// export's old set under it) is hidden with no collision, its RECEIVE ONLY card is down, and a printed RADIO QUIET ZONE notice of
// the station hangs on the wall where the card was, over the bare cabinet top (25 x 16.5 cm, under the calendar). 0: as before.
#include "S47PropFix.h"

#include "S47Canvas.h"
#include "S47Main.h"
#include "S47Props.h"
#include "S47SaroClip.h"
#include "S47SaroLegacyCleanup.h"
#include "S47SaroNoRadio.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "TextureResource.h"
#include "UObject/SoftObjectPath.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47PropFix, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47PropFixLocal
{
 TAutoConsoleVariable<int32> CvFix(TEXT("s47.look.PropFix"), 1,
  TEXT("PROP-FIX-20261124 (Tom's pictures of 0.9.203): 1 (the default) on the control room's west wall the archive carton stands clear of the lunch pail, the pail on a file and a ledger, the LISTEN poster south of the keepsake shelf and the tray bracket, a typed card over the radio, and the printout at the console hangs over the desk's edge with tape; 0 everything where it stood in 0.9.203. At once."),
  ECVF_Default);
 TAutoConsoleVariable<int32> CvWalk(TEXT("s47.dev.PropClash"), 0,
  TEXT("PROP-FIX-20261124: set to 1 at SARO to walk the props of the control room and the annex once: \"S47: prop clash: A x B overlap ... cm\" for boxes more than 1 cm into each other on all three axes, \"S47: prop float\" for a bottom more than 2 cm over what is under it (not for what hangs on a wall), \"S47: prop cover\" for a thing on the wall over a print. Goes back to 0."),
  ECVF_Default);

 TAutoConsoleVariable<int32> CvNoPail(TEXT("s47.look.NoLunchPail"), 1,
  TEXT("PAIL-RAIN-20261125 (Tom 25 Nov: the food box is deleted from the game): 1 (the default) the dented lunch pail on the control room's west cabinets is cut out of the lived-in dressing's mesh (its triangles, no model) and the file/ledger that filled the gap under it is not made; 0 as before. At once. Needs the dressing mesh's CPU data (import_lived.py sets it); without it the log says so and the pail stays. The townsperson's lunch box (S47TownDay) is another object."),
  ECVF_Default);
 constexpr int32 PosterNode = 163, PosterGeo = 65, CartonNode = 373, CartonGeo = 229, LidNode = 374, LidGeo = 230, LabelNode = 365, LabelGeo = 222, ClutterGeo = 219;
 constexpr double PosterShift = .65, CartonShift = .275, SheetShift = .016, CabinetTop = 1.32, PailBottom = 1.40;
 const FVector CartonAt(-5.70, 1.32, -.62), PailMiddle(-5.68, 0, -.72);
 const FBox PailBox(FVector(-5.775, 1.40, -.865), FVector(-5.585, 1.65, -.575));   // the pail as the prop walk measures it (0.9.203)
 const FBox PailCutBox(FVector(-5.78, 1.395, -.87), FVector(-5.58, 1.67, -.57));   // PAIL-FIX2 (cut only): the whole pail (body +-.09 x .28, lid, handle to 1.656) + 1 cm; the cabinet top is at 1.32
 const FBox CabinetsBox(FVector(-5.975, 0, -1.48), FVector(-5.425, 1.32, .28)), ConsoleBox(FVector(-3.45, .73, -4.35), FVector(3.45, .78, -3.45));
 const FBox TapeShelfBox(FVector(-5.975, 0, -2.40), FVector(-5.50, 1.92, -1.56));
 // the folder and the sheet on the carton's lid, and the printout's hanging half (export g219)
 const FBox PapersBox(FVector(-5.885, 1.555, -.775), FVector(-5.57, 1.572, -.42)), SheetBox(FVector(-.75, .355, -3.46), FVector(-.49, .781, -3.425));
 // PROP-FIX-R2-20261125: the calendar's new place (its blade's bottom middle; the same wall, the same 1 mm off the paint), and the
 // radio's (the set's bottom middle) with its turn about the vertical, the south end out into the room. The set in its own terms
 // (metres): Wide to the reader's right as the set is faced (north before the turn), Deep towards its back, High over its foot.
 const FVector CalendarWas3(-5.990, 1.40, -1.90), CalendarAt(-5.990, 1.83, -1.38), RadioWas3(-5.68, 1.32, -1.15), RadioAt(-5.655, 1.32, -1.342);
 constexpr double CalendarHalf = .152, CalendarTall = .516, RadioTurn = 55.0, RadioHalfWide = .215, RadioHalfDeep = .068, ShelfNorth = -1.2, BoardFront = -5.783;
 const FVector AerialTip(-.176, .030, .4175);
 FVector RadioPoint(bool bFix, double Wide, double Deep, double High)
 {
  if (!bFix) return RadioWas3 + FVector(-Deep, High, -Wide);
  const double A = FMath::DegreesToRadians(RadioTurn), X = -Deep, Z = -Wide;
  return RadioAt + FVector(X * FMath::Cos(A) + Z * FMath::Sin(A), High, -X * FMath::Sin(A) + Z * FMath::Cos(A));
 }
 FBox RadioBox(bool bFix)
 {
  FBox B(ForceInit);
  for (const double W : { -1., 1. }) for (const double D : { -1., 1. }) { B += RadioPoint(bFix, W * RadioHalfWide, D * RadioHalfDeep, 0); B += RadioPoint(bFix, W * RadioHalfWide, D * RadioHalfDeep, .28); }
  return B;
 }
 FBox CalendarBox(bool bFix)
 {
  const FVector At = bFix ? CalendarAt : CalendarWas3;
  return FBox(FVector(At.X - .0021, At.Y, At.Z - CalendarHalf), FVector(At.X + .0131, At.Y + CalendarTall, At.Z + CalendarHalf));
 }
 const TCHAR* const StackIds[] = { TEXT("control-detail-cabinet-retained-file"), TEXT("control-detail-cabinet-retained-pages"), TEXT("control-detail-cabinet-retained-notebook") };
 const TCHAR* const LivedPackage = TEXT("/Game/Lived/Control/SM_Lived_ControlDressing");
 // REVIEW2-20261124: whether the lived-in dressing is in the build, asked once (Step and Wanted ran it every frame in SARO); a cooked
 // build's packages do not come and go while it runs
 bool LivedThere()
 {
  static const bool bThere = FPackageName::DoesPackageExist(LivedPackage);
  return bThere;
 }
 const TCHAR* const BasePath = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");

 // ---------- the rules ----------
 // bWall: hangs on or stands against a wall (never said to float; may cover a print). bSurface: only something to stand on.
 struct FItem { FString Name; FBox B = FBox(ForceInit); int32 Object = -1; bool bWall = false, bSurface = false; const UPrimitiveComponent* Comp = nullptr; };

 int32 Judge(const TArray<FItem>& Items, TArray<FString>& Lines, TFunctionRef<bool(const FItem&)> Held)
 {
  int32 Found = 0;
  const auto Thin = [](const FBox& B) { return B.GetSize().GetMin() < .008; };
  const auto Same = [](const FItem& A, const FItem& B) { return A.Object >= 0 && A.Object == B.Object; };
  // into each other: more than 1 cm on all three axes (a thing resting on another meets it on the vertical axis only)
  for (int32 I = 0; I < Items.Num(); ++I) for (int32 J = I + 1; J < Items.Num(); ++J)
  {
   const FItem& A = Items[I]; const FItem& B = Items[J];
   if (A.bSurface || B.bSurface || Same(A, B) || Thin(A.B) || Thin(B.B) || !A.B.Intersect(B.B)) continue;
   const FVector S = A.B.Overlap(B.B).GetSize();
   if (S.GetMin() <= .01) continue;
   Lines.Add(FString::Printf(TEXT("S47: prop clash: %s x %s overlap %.1f x %.1f x %.1f cm"), *A.Name, *B.Name, S.X * 100, S.Y * 100, S.Z * 100));
   ++Found;
  }
  // over a print: a flat thing on the wall with another wall thing in front of it
  for (const FItem& A : Items)
  {
   const FVector SA = A.B.GetSize();
   const int32 N = SA.X < SA.Z ? 0 : 2, U = 2 - N;
   if (!A.bWall || SA[N] >= .02 || SA.Y * SA[U] < .05) continue;
   for (const FItem& B : Items)
   {
    if (&B == &A || B.bSurface || !B.bWall || Same(A, B) || B.B.GetSize().GetMin() < .015) continue;
    const double Ou = FMath::Min(A.B.Max[U], B.B.Max[U]) - FMath::Max(A.B.Min[U], B.B.Min[U]), Oy = FMath::Min(A.B.Max.Y, B.B.Max.Y) - FMath::Max(A.B.Min.Y, B.B.Min.Y);
    if (Ou <= .01 || Oy <= .01 || B.B.Max[N] < A.B.Min[N] - .30 || B.B.Min[N] > A.B.Max[N] + .30) continue;
    Lines.Add(FString::Printf(TEXT("S47: prop cover: %s over %s by %.1f x %.1f cm"), *B.Name, *A.Name, Ou * 100, Oy * 100));
    ++Found;
   }
  }
  // in the air: the bottom more than 2 cm over the highest thing under its footprint
  for (const FItem& A : Items)
  {
   if (A.bSurface || A.bWall || A.B.Min.Y <= .02) continue;
   double Best = 0; FString On = TEXT("the floor");
   for (const FItem& B : Items)
   {
    if (&B == &A || Same(A, B)) continue;
    if (FMath::Min(A.B.Max.X, B.B.Max.X) <= FMath::Max(A.B.Min.X, B.B.Min.X) || FMath::Min(A.B.Max.Z, B.B.Max.Z) <= FMath::Max(A.B.Min.Z, B.B.Min.Z)) continue;
    if (B.B.Max.Y <= A.B.Min.Y + .01 && B.B.Max.Y > Best) { Best = B.B.Max.Y; On = B.Name; }
   }
   if (A.B.Min.Y - Best <= .02 || Held(A)) continue;
   Lines.Add(FString::Printf(TEXT("S47: prop float: %s bottom %.1f cm above %s"), *A.Name, (A.B.Min.Y - Best) * 100, *On));
   ++Found;
  }
  return Found;
 }

 FBox ThreeBox(const FBox& U) { return FBox(FVector(U.Min.X, U.Min.Z, U.Min.Y) / 100.0, FVector(U.Max.X, U.Max.Z, U.Max.Y) / 100.0); }
 FItem Fixed(const TCHAR* Name, const FBox& B, bool bWall = false, bool bSurface = false) { FItem I; I.Name = Name; I.B = B; I.bWall = bWall; I.bSurface = bSurface; return I; }

 // ---------- the room ----------
 struct FState
 {
  TWeakObjectPtr<AS47Web> Web;
  double Retry = 0;
  int32 Seq = 0, Tries = 0, Said = -1;
  bool bWas = true, bNoRadioWas = true;
  bool bPoster = false, bCarton = false, bPapers = false, bStack = false, bSheet = false, bNote = false, bNoteTried = false, bCalendar = false, bRadio = false;
  bool bPail = false, bPailFailed = false, bPailSaid = false;   // PAIL-RAIN-20261125: the lunch pail's triangles cut out of the dressing mesh
  // REVIEW5-20261125: FState lives in a plain map the GC does not see: the mesh and materials as they were are held weakly with their asset
  // paths, so a restore loads one again by path if it was collected meanwhile (a TObjectPtr here kept nothing alive)
  TWeakObjectPtr<UStaticMeshComponent> PailComp; TWeakObjectPtr<UStaticMesh> PailMeshWas; FSoftObjectPath PailMeshPath;
  TArray<TWeakObjectPtr<UMaterialInterface>> PailMats; TArray<FSoftObjectPath> PailMatPaths;
  bool bGone = false, bNotice = false, bNoticeTried = false; // NO-RADIO-20261125: the radio's node hidden, the station's notice up
  TArray<TWeakObjectPtr<UPrimitiveComponent>> GoneParts; TArray<ECollisionEnabled::Type> GoneWas;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> Notice;
  TWeakObjectPtr<UTexture2D> NoticeTex;
  TWeakObjectPtr<UStaticMeshComponent> CalendarBlade, RadioSet;
  FVector CalendarWas = FVector::ZeroVector; FTransform RadioWas;
  FVector PosterWas = FVector::ZeroVector, LabelWas = FVector::ZeroVector;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> Stack, Under, Tape, Note;
  TArray<FVector> StackWas;
  TWeakObjectPtr<UTexture2D> NoteTex;
  FString Why;
 };
 TMap<TWeakObjectPtr<US47Main>, FState> States;

 UMaterialInstanceDynamic* Paint(AS47Web* W, uint32 Hex, float Rough)
 {
  UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, BasePath);
  UMaterialInstanceDynamic* Mat = Base ? UMaterialInstanceDynamic::Create(Base, W) : nullptr;
  if (!Mat) return nullptr;
  Mat->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Hex)); Mat->SetScalarParameterValue(TEXT("NativeLighting"), 1);
  Mat->SetScalarParameterValue(TEXT("Roughness"), Rough); Mat->SetScalarParameterValue(TEXT("Metalness"), 0);
  Mat->SetScalarParameterValue(TEXT("EmissivePower"), 0);
  return Mat;
 }
 // A mesh under the control room's group, so it shows and hides with the room; hidden and shown by SetHiddenInGame only (the
 // room's own showing puts back whatever SetVisibility took away).
 UStaticMeshComponent* Put(AS47Web* W, const TCHAR* Name, const TCHAR* MeshPath, const FTransform& T, UMaterialInterface* Mat)
 {
  const int32 Room = W->Handle(TEXT("room.group"));
  const FS47WebNode* N = W->Node(Room);
  UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath);
  if (!N || !N->Comp.IsValid() || !Mesh || !Mat) return nullptr;
  UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(Name)));
  C->SetupAttachment(N->Comp.Get()); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetMaterial(0, Mat);
  C->SetCollisionProfileName(TEXT("NoCollision")); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false);
  W->AddInstanceComponent(C); C->RegisterComponent();
  C->SetWorldTransform(T);
  W->AdoptNode(C, Room, FString(TEXT("propfix:")) + Name);
  return C;
 }
 // An engine cube of a three size (x, height, z) round its middle.
 UStaticMeshComponent* Cube(AS47Web* W, const TCHAR* Name, const FVector& Middle, const FVector& Size, uint32 Hex, float Rough)
 {
  return Put(W, Name, TEXT("/Engine/BasicShapes/Cube.Cube"), FTransform(FQuat::Identity, S47Three::ToUE(Middle), FVector(Size.X, Size.Z, Size.Y)), Paint(W, Hex, Rough));
 }
 void Show(const TArray<TWeakObjectPtr<UStaticMeshComponent>>& Parts, bool bShow) { for (const auto& P : Parts) if (UStaticMeshComponent* C = P.Get()) C->SetHiddenInGame(!bShow); }
 bool Any(const TArray<TWeakObjectPtr<UStaticMeshComponent>>& Parts) { for (const auto& P : Parts) if (P.IsValid()) return true; return false; }

 bool Poster(FState& S, AS47Web* W, bool bOn)
 {
  const FS47WebNode* N = W->Node(PosterNode);
  if (!N || N->Geo != PosterGeo || !N->Comp.IsValid()) { S.Why = TEXT("the export's LISTEN poster (node 163, geo 65) differs"); return false; }
  if (bOn) { S.PosterWas = N->P; W->SetPosition(PosterNode, N->P + FVector(0, 0, PosterShift)); }
  else W->SetPosition(PosterNode, S.PosterWas);
  return true;
 }

 int32 InstanceAt(const UInstancedStaticMeshComponent* I, const FVector& At)
 {
  for (int32 K = 0; I && K < I->GetInstanceCount(); ++K)
  {
   FTransform T;
   if (I->GetInstanceTransform(K, T, true) && FVector::Dist(S47Three::ToThree(T.GetLocation()), At) < .03) return K;
  }
  return INDEX_NONE;
 }
 bool Carton(FState& S, AS47Web* W, bool bOn)
 {
  const FS47WebNode* Body = W->Node(CartonNode); const FS47WebNode* Lid = W->Node(LidNode); const FS47WebNode* Label = W->Node(LabelNode);
  UInstancedStaticMeshComponent* B = Body && Body->Geo == CartonGeo ? Cast<UInstancedStaticMeshComponent>(Body->Comp.Get()) : nullptr;
  UInstancedStaticMeshComponent* L = Lid && Lid->Geo == LidGeo ? Cast<UInstancedStaticMeshComponent>(Lid->Comp.Get()) : nullptr;
  const FVector Move(0, 0, bOn ? CartonShift : -CartonShift), From = bOn ? CartonAt : CartonAt + FVector(0, 0, CartonShift);
  const int32 Kb = InstanceAt(B, From), Kl = InstanceAt(L, From);
  if (Kb == INDEX_NONE || Kl == INDEX_NONE || !Label || Label->Geo != LabelGeo)
  { S.Why = TEXT("the export's archive carton on the cabinets (lic:archive_box and its lid, an instance at -5.70 1.32 -0.62; its card, node 365) differs"); return false; }
  for (const TPair<UInstancedStaticMeshComponent*, int32>& P : { TPair<UInstancedStaticMeshComponent*, int32>(B, Kb), TPair<UInstancedStaticMeshComponent*, int32>(L, Kl) })
  {
   FTransform T; P.Key->GetInstanceTransform(P.Value, T, true);
   T.AddToTranslation(S47Three::DirToUE(Move) * 100.0);
   P.Key->UpdateInstanceTransform(P.Value, T, true, true, true);
  }
  if (bOn) { S.LabelWas = Label->P; W->SetPosition(LabelNode, Label->P + Move); }
  else W->SetPosition(LabelNode, S.LabelWas);
  return true;
 }

 // Triangles of the export's clutter batch, there and back (S47SaroLegacyCleanup: all three corners in the box, the count as measured).
 bool Relocate(FState& S, AS47Web* W, const TCHAR* What, const FBox& Box, const FVector& Shift, bool bOn, int32 Least, int32 Most)
 {
  S47SaroLegacyCleanup::FEdit E;
  E.Id = FString::Printf(TEXT("propfix-%s-%d"), What, S.Seq); E.RootPath = TEXT("room.group"); E.GeometryIds = { ClutterGeo };
  E.ThreeBounds = bOn ? Box : Box.ShiftBy(Shift); E.OffsetThree = bOn ? Shift : -Shift; E.bRemove = false; E.MinTriangles = Least; E.MaxTriangles = Most;
  FString Why;
  if (!S47SaroLegacyCleanup::Apply(W, { E }, &Why)) { S.Why = FString(What) + TEXT(": ") + Why; return false; }
  ++S.Seq;
  return true;
 }

 // The file, the pages and the notebook from under the radio to under the pail; a ledger (or, without them, a stack of fan-fold)
 // for what is left up to the pail's bottom.
 bool Stack(FState& S, AS47Web* W, bool bOn)
 {
  if (!bOn)
  {
   for (int32 I = 0; I < S.Stack.Num(); ++I) if (UStaticMeshComponent* C = S.Stack[I].Get()) C->SetWorldLocation(S.StackWas[I]);
   S.Stack.Reset(); S.StackWas.Reset(); Show(S.Under, false);
   return true;
  }
  TArray<UStaticMeshComponent*> Parts; FBox All(ForceInit);
  for (const TCHAR* Id : StackIds) if (UStaticMeshComponent* C = AS47Props::PlacedMesh(Id)) { Parts.Add(C); All += ThreeBox(C->Bounds.GetBox()); }
  // the props come a little after the room: wait for them a while, then go on without (the pail must not stay in the air)
  if (Parts.Num() < int32(UE_ARRAY_COUNT(StackIds)) && S.Tries < 8) { S.Why = TEXT("waiting for the retained file, pages and notebook (Config/Props/control-detail.json)"); return false; }
  double Top = CabinetTop;
  if (Parts.Num() && All.IsValid && All.Min.Y < CabinetTop + .03 && All.Max.Y < PailBottom)
  {
   const FVector Mid = All.GetCenter(), Move = S47Three::DirToUE(FVector(PailMiddle.X - Mid.X, 0, PailMiddle.Z - Mid.Z)) * 100.0;
   for (UStaticMeshComponent* C : Parts) { S.Stack.Add(C); S.StackWas.Add(C->GetComponentLocation()); C->AddWorldOffset(Move); }
   Top = All.Max.Y;
  }
  const double Left = PailBottom - .0005 - Top;
  if (Left > .003 && !Any(S.Under) && !S.bPail)
  {
   const bool bBook = Left < .03;
   if (UStaticMeshComponent* C = Cube(W, bBook ? TEXT("PailLedger") : TEXT("PailFanfold"), FVector(PailMiddle.X, Top + Left * .5, PailMiddle.Z), FVector(bBook ? .20 : .24, Left, bBook ? .29 : .30), bBook ? 0x2f4a3a : 0xe4dfcc, .88f))
    S.Under.Add(C);
  }
  Show(S.Under, !S.bPail);
  return true;
 }

 bool Sheet(FState& S, AS47Web* W, bool bOn)
 {
  if (!Relocate(S, W, TEXT("console-printout"), SheetBox, FVector(0, 0, SheetShift), bOn, 2, 2)) return false;
  if (bOn && !Any(S.Tape))
  {
   // one strip of masking tape over the bend: on the desk's top across the sheet lying there (y .782), and down the hanging half
   if (UStaticMeshComponent* C = Cube(W, TEXT("PrintoutTapeTop"), FVector(-.62, .7828, -3.4475), FVector(.055, .0012, .03), 0xd9c9a0, .9f)) S.Tape.Add(C);
   if (UStaticMeshComponent* C = Cube(W, TEXT("PrintoutTapeFront"), FVector(-.62, .769, -3.4366), FVector(.055, .026, .0012), 0xd9c9a0, .9f)) S.Tape.Add(C);
  }
  Show(S.Tape, bOn);
  return true;
 }

 // The card on the wall over the radio, typed with the project's own fonts (as the records room's carton cards).
 UTexture2D* NoteTexture()
 {
  constexpr int32 Wd = 256, Ht = 160;
  FS47Canvas G(Wd, Ht);
  G.SetFill(0xe9e2cc); G.FillRect(0, 0, Wd, Ht);
  G.SetStroke(0x8f866f, .7); G.LineWidth = 2; G.StrokeRect(5, 5, Wd - 10, Ht - 10);
  G.TextAlign = FS47Canvas::EAlign::Center; G.SetFill(0x24221d);
  G.SetFont(TEXT("SpecialElite-Regular.ttf"), 25); bool bText = G.FillText(TEXT("RECEIVE ONLY."), Wd * .5, 50, Wd - 26);
  G.SetFont(TEXT("SpecialElite-Regular.ttf"), 18); bText &= G.FillText(TEXT("OFF DURING CALIBRATION."), Wd * .5, 86, Wd - 26);
  G.SetFont(TEXT("ReenieBeanie-Regular.ttf"), 42); G.SetFill(0x30303a); bText &= G.FillText(TEXT("D."), Wd * .76, 136, 80);
  if (!bText || G.Px.Num() != Wd * Ht) return nullptr;
  UTexture2D* Tex = UTexture2D::CreateTransient(Wd, Ht, PF_B8G8R8A8);
  if (!Tex) return nullptr;
  Tex->SRGB = true; Tex->Filter = TF_Bilinear;
  void* Data = Tex->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
  FMemory::Memcpy(Data, G.Px.GetData(), G.Px.Num() * sizeof(FColor));
  Tex->GetPlatformData()->Mips[0].BulkData.Unlock();
  Tex->UpdateResource();
  return Tex;
 }
 bool Note(FState& S, AS47Web* W, bool bOn)
 {
  if (bOn && !Any(S.Note) && !S.bNoteTried)
  {
   S.bNoteTried = true;
   // On the painted face of the west wall (x -5.993), north of the keepsake shelf (from z -1.2), south of the tape shelf (to -1.56).
   const FVector Middle(-5.9915, 1.72, -1.34), Normal(1, 0, 0), Right(0, 0, -1);
   UTexture2D* Tex = NoteTexture();
   UMaterialInstanceDynamic* Mat = Tex ? Paint(W, 0xe6e6e6, .9f) : nullptr;
   if (Mat)
   {
    S.NoteTex = Tex;
    Mat->SetScalarParameterValue(TEXT("UseMap"), 1); Mat->SetScalarParameterValue(TEXT("MapIsLinear"), 0); Mat->SetTextureParameterValue(TEXT("Map"), Tex);
    Mat->SetVectorParameterValue(TEXT("MapU"), FLinearColor(1, 0, 0, 0)); Mat->SetVectorParameterValue(TEXT("MapV"), FLinearColor(0, 1, 0, 0));
    // the engine plane: +X along the text, +Y down the card, its face +Z (as the records room's labels)
    const FQuat Q = FRotationMatrix::MakeFromXZ(S47Three::DirToUE(Right), S47Three::DirToUE(Normal)).ToQuat();
    if (UStaticMeshComponent* C = Put(W, TEXT("RadioCard"), TEXT("/Engine/BasicShapes/Plane.Plane"), FTransform(Q, S47Three::ToUE(Middle), FVector(.16, .10, 1)), Mat))
    {
     C->SetCastShadow(false); S.Note.Add(C);
     for (const double Side : { -1., 1. })
      if (UStaticMeshComponent* T = Cube(W, TEXT("RadioCardTape"), Middle + FVector(.0006, .046, Side * .066), FVector(.0006, .022, .04), 0xd9c9a0, .9f)) { T->SetCastShadow(false); S.Note.Add(T); }
    }
   }
   else S.Why = TEXT("the radio's card could not be typed here (no font renderer); no card");
  }
  Show(S.Note, bOn);
  return true;
 }

 // NO-RADIO-20261125: the station's printed notice (S47SaroNoRadio::NoticeLines): a red band, the rule in a condensed face, the office.
 UTexture2D* NoticeTexture()
 {
  constexpr int32 Wd = 512, Ht = 338;
  const TArray<FString>& L = S47SaroNoRadio::NoticeLines();
  if (L.Num() != 6) return nullptr;
  FS47Canvas G(Wd, Ht);
  G.SetFill(0xeeeadf); G.FillRect(0, 0, Wd, Ht);
  G.SetFill(0xa3211b); G.FillRect(14, 14, Wd - 28, 74);
  G.SetStroke(0x2a2724, 1); G.LineWidth = 3; G.StrokeRect(8, 8, Wd - 16, Ht - 16);
  G.TextAlign = FS47Canvas::EAlign::Center;
  G.SetFill(0xf4f0e6); G.SetFont(TEXT("Oswald-Medium.ttf"), 52); bool bText = G.FillText(L[0], Wd * .5, 70, Wd - 60);
  G.SetFill(0x1f1d1a); G.SetFont(TEXT("Oswald-Regular.ttf"), 31);
  bText &= G.FillText(L[1], Wd * .5, 134, Wd - 50);
  bText &= G.FillText(L[2], Wd * .5, 172, Wd - 50);
  bText &= G.FillText(L[3], Wd * .5, 210, Wd - 50);
  G.SetFont(TEXT("Oswald-Medium.ttf"), 34); bText &= G.FillText(L[4], Wd * .5, 262, Wd - 50);
  G.SetFill(0x4a4640); G.SetFont(TEXT("Oswald-Regular.ttf"), 19); bText &= G.FillText(L[5], Wd * .5, 308, Wd - 60);
  if (!bText || G.Px.Num() != Wd * Ht) return nullptr;
  UTexture2D* Tex = UTexture2D::CreateTransient(Wd, Ht, PF_B8G8R8A8);
  if (!Tex) return nullptr;
  Tex->SRGB = true; Tex->Filter = TF_Bilinear;
  void* Data = Tex->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
  FMemory::Memcpy(Data, G.Px.GetData(), G.Px.Num() * sizeof(FColor));
  Tex->GetPlatformData()->Mips[0].BulkData.Unlock();
  Tex->UpdateResource();
  return Tex;
 }
 // Where the radio's card was, on the paint of the west wall (x -5.993) between the tape shelf's end (z -1.56) and the keepsake
 // shelf (from -1.2): its middle under the calendar's (z -1.38), 25 x 16.5 cm, y 1.5375..1.7025 (the calendar from 1.83 with the
 // fix, the cabinets' top at 1.32 with nothing on it now). Four pins of tape at its corners.
 const FVector NoticeMiddle(-5.9915, 1.62, -1.38);
 constexpr double NoticeWide = .25, NoticeTall = .165;
 bool Notice(FState& S, AS47Web* W, bool bOn)
 {
  if (bOn && !Any(S.Notice) && !S.bNoticeTried)
  {
   S.bNoticeTried = true;
   const FVector Normal(1, 0, 0), Right(0, 0, -1);
   UTexture2D* Tex = NoticeTexture();
   UMaterialInstanceDynamic* Mat = Tex ? Paint(W, 0xe6e6e6, .85f) : nullptr;
   if (Mat)
   {
    S.NoticeTex = Tex;
    Mat->SetScalarParameterValue(TEXT("UseMap"), 1); Mat->SetScalarParameterValue(TEXT("MapIsLinear"), 0); Mat->SetTextureParameterValue(TEXT("Map"), Tex);
    Mat->SetVectorParameterValue(TEXT("MapU"), FLinearColor(1, 0, 0, 0)); Mat->SetVectorParameterValue(TEXT("MapV"), FLinearColor(0, 1, 0, 0));
    const FQuat Q = FRotationMatrix::MakeFromXZ(S47Three::DirToUE(Right), S47Three::DirToUE(Normal)).ToQuat();
    // the engine plane is 1 m: its scale is the card's size in metres (x along the text, y down the card)
    if (UStaticMeshComponent* C = Put(W, TEXT("RadioQuietNotice"), TEXT("/Engine/BasicShapes/Plane.Plane"), FTransform(Q, S47Three::ToUE(NoticeMiddle), FVector(NoticeWide, NoticeTall, 1)), Mat))
    {
     C->SetCastShadow(false); S.Notice.Add(C);
     for (const double Up : { -1., 1. }) for (const double Side : { -1., 1. })
      if (UStaticMeshComponent* T = Cube(W, TEXT("RadioQuietNoticeTape"), NoticeMiddle + FVector(.0006, Up * (NoticeTall * .5 - .008), Side * (NoticeWide * .5 - .012)), FVector(.0006, .016, .03), 0xd9c9a0, .9f))
      { T->SetCastShadow(false); S.Notice.Add(T); }
    }
   }
   else S.Why = TEXT("the radio quiet notice could not be printed here (no font renderer); no notice");
  }
  Show(S.Notice, bOn);
  return true;
 }
 // The radio's node (S47RetroProps: Kelvora_SaroRadio and the export's old set, already hidden, under room.objs.radio) out of the
 // room and out of the use ray's reach, and back with its collision as it was.
 bool Gone(FState& S, AS47Web* W, bool bOn)
 {
  const int32 Node = W->Handle(TEXT("room.objs.radio"));
  const FS47WebNode* N = W->Node(Node);
  if (!N) { S.Why = TEXT("the radio's node (room.objs.radio) is not in this export"); return false; }
  if (bOn && S.GoneParts.Num() == 0)
  {
   W->ObjAt(Node).Traverse([&S](FS47Obj O)
   {
    if (const FS47WebNode* Part = O.W->Node(O.I))
     if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(Part->Comp.Get())) { S.GoneParts.Add(P); S.GoneWas.Add(P->GetCollisionEnabled()); }
   });
   // the KELVORA set comes a little after the room (S47RetroProps): wait for it, so it is not left standing
   bool bSet = false;
   for (const auto& P : S.GoneParts) bSet |= P.IsValid() && P->GetName() == TEXT("Kelvora_SaroRadio");
   // (a build without the KELVORA assets has only the export's old set there: after a few tries that is hidden on its own)
   if (!bSet && S.Tries < 6) { S.GoneParts.Reset(); S.GoneWas.Reset(); S.Why = TEXT("waiting for the radio set (Kelvora_SaroRadio under room.objs.radio) to hide it"); return false; }
  }
  W->SetVisible(Node, !bOn);
  for (int32 K = 0; K < S.GoneParts.Num(); ++K)
   if (UPrimitiveComponent* P = S.GoneParts[K].Get()) P->SetCollisionEnabled(bOn ? ECollisionEnabled::NoCollision : S.GoneWas[K]);
  if (!bOn) { S.GoneParts.Reset(); S.GoneWas.Reset(); }
  else
  {
   // the live check: nothing of it left to hit or see, and what stands in for it in the door loop (the rack's monitor) is there
   int32 Hit = 0, Shown = 0;
   for (const auto& P : S.GoneParts) if (const UPrimitiveComponent* C = P.Get()) { Hit += C->GetCollisionEnabled() != ECollisionEnabled::NoCollision; Shown += C->IsVisible() && !C->bHiddenInGame; }
   const bool bRack = W->Obj(TEXT("room.objs.rack")).IsValid();
   UE_LOG(LogS47PropFix, Display, TEXT("S47: no radio %s: room.objs.radio hidden, %d parts, %d with collision, %d drawn; the door loop's stand-in (room.objs.rack) %s"),
    Hit == 0 && Shown == 0 && bRack ? TEXT("OK") : TEXT("FAIL"), S.GoneParts.Num(), Hit, Shown, bRack ? TEXT("found") : TEXT("missing"));
  }
  return true;
 }

 // PROP-FIX-R2-20261125: the control room's calendar blade (the wing's furnishing makes it, a little after the room) to the free
 // strip of the wall and back.
 bool Calendar(FState& S, AS47Web* W, bool bOn)
 {
  UStaticMeshComponent* Blade = S.CalendarBlade.Get();
  if (!Blade)
  {
   TInlineComponentArray<UStaticMeshComponent*> All(W);
   for (UStaticMeshComponent* C : All)
   {
    const FString Name = C ? C->GetName() : FString();
    if (!Name.StartsWith(TEXT("EastWingProp_")) || !Name.EndsWith(TEXT("SM_EW_Calendar1986"))) continue;
    if (FVector::Dist(S47Three::ToThree(C->GetComponentLocation()), bOn ? CalendarWas3 : CalendarAt) < .05) { Blade = C; break; }
   }
   if (!Blade) { S.Why = TEXT("waiting for the control room's wall calendar (the east wing's furnishing, SM_EW_Calendar1986 at -5.99 1.40 -1.90)"); return false; }
   S.CalendarBlade = Blade;
  }
  if (bOn) { S.CalendarWas = Blade->GetComponentLocation(); Blade->SetWorldLocation(S47Three::ToUE(CalendarAt)); }
  else Blade->SetWorldLocation(S.CalendarWas);
  return true;
 }
 // The radio set (S47RetroProps: Kelvora_SaroRadio under room.objs.radio) turned and moved, and back. Its use and its sound go
 // with the mesh and the node as before.
 bool Radio(FState& S, AS47Web* W, bool bOn)
 {
  UStaticMeshComponent* Set = S.RadioSet.Get();
  if (!Set)
  {
   const FS47WebNode* N = W->Node(W->Handle(TEXT("room.objs.radio")));
   for (int32 K = 0; N && K < N->Children.Num(); ++K)
    if (const FS47WebNode* Child = W->Node(N->Children[K]))
     if (UStaticMeshComponent* C = Cast<UStaticMeshComponent>(Child->Comp.Get()))
      if (C->GetName() == TEXT("Kelvora_SaroRadio")) { Set = C; break; }
   if (!Set) { S.Why = TEXT("the radio set (Kelvora_SaroRadio under room.objs.radio) is not there"); return false; }
   S.RadioSet = Set;
  }
  if (bOn)
  {
   S.RadioWas = Set->GetComponentTransform();
   if (FVector::Dist(S47Three::ToThree(S.RadioWas.GetLocation()), RadioWas3) > .05) { S.Why = TEXT("the radio set does not stand where it was measured (-5.68 1.32 -1.15)"); return false; }
   // three's x and z are Unreal's X and Y: the south end (+z) out into the room (+x) is a negative yaw
   Set->SetWorldLocationAndRotation(S47Three::ToUE(RadioAt), FQuat(FRotator(0, -RadioTurn, 0)) * S.RadioWas.GetRotation());
  }
  else Set->SetWorldLocationAndRotation(S.RadioWas.GetLocation(), S.RadioWas.GetRotation());
  return true;
 }

 bool PailWanted() { return CvNoPail.GetValueOnGameThread() != 0 && LivedThere(); }

 // PAIL-RAIN-20261125: the pail (M_Lived_TrayGalv body and lid, M_Lived_Chrome handle, inside PailBox) out of LivedControlDressing.
 bool Pail(FState& S, AS47Web* W, bool bOn)
 {
  UStaticMeshComponent* C = S.PailComp.Get();
  if (!C) { TArray<UStaticMeshComponent*> All; W->GetComponents(All); for (UStaticMeshComponent* P : All) if (P && P->GetName() == TEXT("LivedControlDressing")) { C = P; break; } }
  if (!C || !C->GetStaticMesh()) { S.Why = TEXT("waiting for the lived-in control room dressing (LivedControlDressing)"); return false; }
  if (!bOn)
  {
   UStaticMesh* Was = S.PailMeshWas.Get();
   if (!Was && S.PailMeshPath.IsValid()) Was = Cast<UStaticMesh>(S.PailMeshPath.TryLoad());   // REVIEW5-20261125: collected meanwhile: by its path
   if (!Was && (S.PailMeshWas.IsValid() || S.PailMeshPath.IsValid())) { S.Why = TEXT("the lived-in dressing's own mesh could not be loaded again"); return false; }
   if (Was)
   {
    C->SetStaticMesh(Was);
    for (int32 I = 0; I < S.PailMats.Num(); ++I)
    {
     UMaterialInterface* Mat = S.PailMats[I].Get();
     if (!Mat && S.PailMatPaths.IsValidIndex(I) && S.PailMatPaths[I].IsValid()) Mat = Cast<UMaterialInterface>(S.PailMatPaths[I].TryLoad());
     if (Mat) C->SetMaterial(I, Mat);
    }
   }
   S.PailMeshWas.Reset(); S.PailMeshPath.Reset(); S.PailMats.Reset(); S.PailMatPaths.Reset();
   return true;
  }
  if (C->GetStaticMesh()->IsCompiling()) { S.Why = TEXT("the lived-in dressing mesh is compiling"); return false; }
  UStaticMesh* Was = C->GetStaticMesh(); TArray<TWeakObjectPtr<UMaterialInterface>> Mats; TArray<FSoftObjectPath> MatPaths;
  for (UMaterialInterface* M : C->GetMaterials()) { Mats.Add(M); MatPaths.Add(M && M->IsAsset() ? FSoftObjectPath(M) : FSoftObjectPath()); }
  S47SaroLegacyCleanup::FEdit E;
  E.Id = FString::Printf(TEXT("propfix-pail-%d"), S.Seq); E.ThreeBounds = PailCutBox; E.bRemove = true; E.MinTriangles = 4; E.MaxTriangles = 4000;
  for (const FStaticMaterial& SM : Was->GetStaticMaterials()) E.MaterialSlotNames.AddUnique(SM.MaterialSlotName);   // PAIL-FIX2: every slot, all triangles inside the pail's box
  FString Why;
  if (!S47SaroLegacyCleanup::ApplyToComponent(W, C, { E }, &Why))
  {
   S.Why = FString(TEXT("lunch pail: ")) + Why;
   if (!S.bPailSaid) { S.bPailSaid = true; UE_LOG(LogS47PropFix, Warning, TEXT("S47: lunch pail stays: %s (reimport the control dressing with CPU access: ArtSource/Lived/import_lived.py)"), *Why); }
   S.Tries = FMath::Max(S.Tries, 12);   // not worth a retry every second: this does not come by waiting
   return false;
  }
  ++S.Seq; S.PailComp = C; S.PailMeshWas = Was; S.PailMeshPath = Was->IsAsset() ? FSoftObjectPath(Was) : FSoftObjectPath(); S.PailMats = MoveTemp(Mats); S.PailMatPaths = MoveTemp(MatPaths);
  return true;
 }

 void Step(FState& S, AS47Web* W, bool bWant)
 {
  const bool bLived = LivedThere();   // without the lived-in dressing there is no pail to make room for
  const auto Turn = [](bool& bIs, bool bTo, TFunctionRef<bool(bool)> Do) { if (bIs != bTo && Do(bTo)) bIs = bTo; };
  S.Why.Reset();
  if (!S.bPailFailed) { Turn(S.bPail, PailWanted(), [&](bool b) { return Pail(S, W, b); }); S.bPailFailed = !S.Why.IsEmpty() && S.Why.StartsWith(TEXT("lunch pail")); }
  else if (!PailWanted()) S.bPailFailed = false;
  Turn(S.bPoster, bWant, [&](bool b) { return Poster(S, W, b); });
  Turn(S.bCarton, bWant && bLived, [&](bool b) { return Carton(S, W, b); });
  Turn(S.bPapers, S.bCarton, [&](bool b) { return Relocate(S, W, TEXT("carton-papers"), PapersBox, FVector(0, 0, CartonShift), b, 2, 40); });
  Turn(S.bStack, S.bCarton && !S.bPail, [&](bool b) { return Stack(S, W, b); });
  Show(S.Under, S.bStack && !S.bPail);   // no ledger under a pail that is gone
  Turn(S.bSheet, bWant, [&](bool b) { return Sheet(S, W, b); });
  const bool bNoRadio = S47SaroNoRadio::On();
  Turn(S.bNote, bWant && !bNoRadio, [&](bool b) { return Note(S, W, b); });
  Turn(S.bGone, bNoRadio, [&](bool b) { return Gone(S, W, b); });
  Turn(S.bNotice, bNoRadio, [&](bool b) { return Notice(S, W, b); });
  Turn(S.bCalendar, bWant, [&](bool b) { return Calendar(S, W, b); });
  Turn(S.bRadio, bWant, [&](bool b) { return Radio(S, W, b); });
  ++S.Tries;
  const int32 Now = int32(S.bPoster) | int32(S.bCarton) << 1 | int32(S.bPapers) << 2 | int32(S.bStack) << 3 | int32(S.bSheet) << 4 | int32(S.bNote) << 5 | (S.Why.IsEmpty() ? 0 : 64) | (bWant ? 128 : 0) | int32(S.bCalendar) << 8 | int32(S.bRadio) << 9 | int32(S.bGone) << 10 | int32(S.bNotice) << 11;
  if (Now != S.Said && (S.Why.IsEmpty() || S.Tries == 1 || S.Tries == 12))
  {
   S.Said = Now;
   UE_LOG(LogS47PropFix, Display, TEXT("S47: prop fix %s: poster %d, carton %d, its papers %d, pail's stack %d, console printout %d, radio card %d, calendar %d, radio turned %d, radio gone %d, quiet notice %d%s%s"), bWant ? TEXT("on") : TEXT("off"),
    S.bPoster, S.bCarton, S.bPapers, S.bStack, S.bSheet, S.bNote, S.bCalendar, S.bRadio, S.bGone, S.bNotice, S.Why.IsEmpty() ? TEXT("") : TEXT("; not yet: "), *S.Why);
  }
 }
 bool Wanted(const FState& S, bool bWant)
 {
  const bool bLived = LivedThere();
  if (S.bPail != PailWanted() && !S.bPailFailed) return false;
  return S.bPoster == bWant && S.bCarton == (bWant && bLived) && S.bPapers == S.bCarton && S.bStack == S.bCarton && S.bSheet == bWant && S.bNote == (bWant && !S47SaroNoRadio::On()) && S.bCalendar == bWant && S.bRadio == bWant
   && S.bGone == S47SaroNoRadio::On() && S.bNotice == S47SaroNoRadio::On();
 }
}

bool S47PropFix::On()
{
 static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("S47PropFixOff"));
 return !bOff && S47PropFixLocal::CvFix.GetValueOnGameThread() != 0;
}

void S47PropFix::Update(US47Main* M, double Dt)
{
 using namespace S47PropFixLocal;
 if (!M) return;
 for (auto It = States.CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
 AS47Web* W = M->Web.Get();
 if (!W || !W->IsLoaded() || !M->World || M->World->Area != TEXT("saro") || W->Area() != TEXT("saro")) return;
 FState& S = States.FindOrAdd(TWeakObjectPtr<US47Main>(M));
 if (S.Web.Get() != W) { S = FState(); S.Web = W; }
 const bool bWant = On();
 S.Retry -= Dt;
 // at once when the switch is thrown; once a second while something waits (the props, a mesh still compiling), then seldom
 if (bWant != S.bWas) { S.bWas = bWant; S.Retry = 0; S.Tries = 0; }
 if (S47SaroNoRadio::On() != S.bNoRadioWas) { S.bNoRadioWas = S47SaroNoRadio::On(); S.Retry = 0; S.Tries = 0; } // NO-RADIO-20261125: at once too
 if (!Wanted(S, bWant) && S.Retry <= 0) { S.Retry = S.Tries < 12 ? 1 : 15; Step(S, W, bWant); }
 if (CvWalk.GetValueOnGameThread() != 0 && M->Mode == US47Main::EMode::Play)
 {
  TArray<FString> Lines; Walk(M, Lines);
  CvWalk.AsVariable()->SetWithCurrentPriority(0);
 }
}

bool S47PropFix::Settled(US47Main* M)
{
 using namespace S47PropFixLocal;
 const FState* S = M ? States.Find(TWeakObjectPtr<US47Main>(M)) : nullptr;
 return S && (Wanted(*S, On()) || S->Tries >= 12);
}

int32 S47PropFix::Walk(US47Main* M, TArray<FString>& Lines)
{
 using namespace S47PropFixLocal;
 AS47Web* W = M ? M->Web.Get() : nullptr;
 if (!W || !W->IsLoaded() || W->Area() != TEXT("saro")) { Lines.Add(TEXT("S47: prop check: not at SARO")); return 0; }
 const int32 Room = W->Handle(TEXT("room.group")), Annex = W->Handle(TEXT("annex.group"));
 TArray<TPair<FString, FBox>> Walls; S47SaroClip::Walls(Walls);
 TArray<FItem> Items;
 int32 Batches = 0, Measured = 0;
 const auto Add = [&](const FString& Name, const FBox& B, int32 Object, const UPrimitiveComponent* Comp)
 {
  const FVector Size = B.GetSize();
  if (Size.GetMax() < .01) return;
  // a merged batch or a piece of the building is no single prop: its box says nothing
  if (Size.GetMax() > 1.6) { ++Batches; return; }
  FItem I; I.B = B; I.Object = Object; I.Comp = Comp;
  const FVector Mid = B.GetCenter();
  I.Name = FString::Printf(TEXT("%s (%.2f %.2f %.2f)"), *Name, Mid.X, Mid.Y, Mid.Z);
  for (const TPair<FString, FBox>& Wall : Walls) if (Wall.Value.ExpandBy(.03).Intersect(B)) { I.bWall = true; break; }
  Items.Add(MoveTemp(I));
 };
 for (int32 I = 0; I < W->PartCount(); ++I)
 {
  const FS47WebNode* N = W->Node(I);
  const UStaticMeshComponent* C = N ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
  if (!C || !C->IsRegistered() || !C->IsVisible() || C->bHiddenInGame || !C->GetStaticMesh()) continue;
  // under the control room or the annex; one object is a node with its small group (a set's knobs, a phone's handset)
  int32 Object = I, Cur = I; bool bHere = false;
  for (int32 Guard = 0; Guard < 64; ++Guard)
  {
   const FS47WebNode* At = W->Node(Cur);
   if (!At || At->Parent < 0) break;
   if (At->Parent == Room || At->Parent == Annex) { bHere = true; break; }
   const FS47WebNode* Up = W->Node(At->Parent);
   if (Up && Up->Children.Num() <= 6) Object = At->Parent;
   Cur = At->Parent;
  }
  if (!bHere || I == Room || I == Annex) continue;
  const FString Name = N->Name.IsEmpty() ? FString::Printf(TEXT("node %d g%d"), I, N->Geo) : N->Name;
  if (const UInstancedStaticMeshComponent* Inst = Cast<UInstancedStaticMeshComponent>(C))
  {
   for (int32 K = 0; K < Inst->GetInstanceCount(); ++K)
   {
    FTransform T;
    if (Inst->GetInstanceTransform(K, T, true)) Add(FString::Printf(TEXT("%s #%d"), *Name, K), ThreeBox(C->GetStaticMesh()->GetBoundingBox().TransformBy(T)), I * 64 + K + 100000, C);
   }
   continue;
  }
  Add(Name, ThreeBox(C->Bounds.GetBox()), Object, C);
 }
 // what is baked into a batch and so has no box of its own, by its measures; and the tops things stand on
 if (LivedThere())
 {
  { const FState* St = States.Find(TWeakObjectPtr<US47Main>(M)); if (!St || !St->bPail) Items.Add(Fixed(TEXT("lived: lunch pail on the cabinets"), PailBox)); }   // PAIL-RAIN-20261125: not when it is cut out
  Items.Add(Fixed(TEXT("lived: tape shelf"), TapeShelfBox, true));
  for (const double Z : { -1.8, -.6, .6 }) Items.Add(Fixed(TEXT("lived: cable tray bracket"), FBox(FVector(-5.99, 2.54, Z - .015), FVector(-5.78, 2.56, Z + .015)), true));
 }
 Items.Add(Fixed(TEXT("the filing cabinets' top"), CabinetsBox, false, true));
 Items.Add(Fixed(TEXT("the console's top"), ConsoleBox, false, true));
 for (const FItem& I : Items) Measured += I.Comp == nullptr;
 UWorld* World = W->GetWorld();
 // held by something with no box here (a desk in a batch, a shelf): a look straight down finds it within 3 cm
 const int32 Found = Judge(Items, Lines, [World](const FItem& I)
 {
  if (!World || !I.Comp) return false;
  FCollisionQueryParams Q(FName(TEXT("S47PropFloat")), true); Q.AddIgnoredComponent(I.Comp);
  const FVector Foot(I.B.GetCenter().X, I.B.Min.Y, I.B.GetCenter().Z);
  FHitResult Hit;
  return World->LineTraceSingleByChannel(Hit, S47Three::ToUE(Foot + FVector(0, .01, 0)), S47Three::ToUE(Foot - FVector(0, .03, 0)), ECC_Visibility, Q);
 });
 Lines.Add(FString::Printf(TEXT("S47: prop check: %d props and %d measured pieces in the control room and the annex, %d batches left out, %d findings (boxes, not shapes: a chair under a desk counts); s47.look.PropFix %d"),
  Items.Num() - Measured, Measured, Batches, Found, int32(On())));
 for (const FString& L : Lines) UE_LOG(LogS47PropFix, Display, TEXT("%s"), *L);
 return Found;
}

bool S47PropFix::SelfTest(TArray<FString>& Lines)
{
 using namespace S47PropFixLocal;
 // The west wall over the cabinets as measured in the sources (S47PropFix.cpp's head), in 0.9.203 and with the fix.
 const auto Wall = [](bool bFix, bool bPail = true)
 {
  const FVector CartonMove(0, 0, bFix ? CartonShift : 0), PrintMove(0, 0, bFix ? PosterShift : 0);
  TArray<FItem> A;
  A.Add(Fixed(TEXT("cabinets"), CabinetsBox, false, true));
  A.Add(Fixed(TEXT("radio"), bFix ? RadioBox(true) : FBox(FVector(-5.84, 1.32, -1.375), FVector(-5.52, 1.60, -.925))));
  A.Add(Fixed(TEXT("tape shelf"), TapeShelfBox, true));
  A.Add(Fixed(TEXT("calendar"), CalendarBox(bFix), true));
  if (bPail) A.Add(Fixed(TEXT("lunch pail"), PailBox));
  A.Add(Fixed(TEXT("carton"), FBox(FVector(-5.907, 1.32, -.776), FVector(-5.493, 1.562, -.464)).ShiftBy(CartonMove)));
  A.Add(Fixed(TEXT("fan"), FBox(FVector(-5.754, 1.32, -.115), FVector(-5.60, 1.745, .115))));
  A.Add(Fixed(TEXT("poster"), FBox(FVector(-5.981, 1.66, -.91), FVector(-5.979, 2.58, -.29)).ShiftBy(PrintMove), true));
  A.Add(Fixed(TEXT("keepsake shelf"), FBox(FVector(-5.993, 1.775, -1.2), FVector(-5.783, 1.80, -.4)), true));
  A.Add(Fixed(TEXT("first frame"), FBox(FVector(-5.993, 1.53, .47), FVector(-5.96, 2.11, 1.23)), true));
  for (const double Z : { -1.8, -.6, .6 }) A.Add(Fixed(TEXT("tray bracket"), FBox(FVector(-5.99, 2.54, Z - .015), FVector(-5.78, 2.56, Z + .015)), true));
  if (bFix && bPail) A.Add(Fixed(TEXT("file and ledger"), FBox(FVector(-5.78, 1.32, -.865), FVector(-5.58, 1.3995, -.575))));
  return A;
 };
 const auto None = [](const FItem&) { return false; };
 TArray<FString> Before, After;
 Judge(Wall(false), Before, None);
 const int32 Left = Judge(Wall(true), After, None);
 const auto Has = [&Before](const TCHAR* A, const TCHAR* B) { return Before.ContainsByPredicate([A, B](const FString& L) { return L.Contains(A) && L.Contains(B); }); };
 const bool bFound = Has(TEXT("prop clash: lunch pail x carton"), TEXT("overlap")) && Has(TEXT("prop float: lunch pail"), TEXT("8.0 cm above cabinets"))
  && Has(TEXT("prop cover: keepsake shelf over poster"), TEXT("cm")) && Has(TEXT("prop cover: tray bracket over poster"), TEXT("cm")) && Has(TEXT("prop cover: tape shelf over calendar"), TEXT("30.4 x 51.6 cm")) && Before.Num() == 5;
 Lines.Add(FString::Printf(TEXT("%s / PROP-FIX: 0.9.203's west wall is found out (%d of 5 lines: the pail in the carton, the pail 8 cm in the air, the shelf and the tray bracket over the poster, the tape shelf over all of the calendar)"), bFound ? TEXT("PASS") : TEXT("FAIL"), Before.Num()));
 Lines.Add(FString::Printf(TEXT("%s / PROP-FIX: with the fix nothing goes into another, nothing is in the air, nothing is over the poster (%d lines%s%s)"), Left == 0 ? TEXT("PASS") : TEXT("FAIL"), Left, After.Num() ? TEXT(": ") : TEXT(""), After.Num() ? *After[0] : TEXT("")));
 // PAIL-RAIN-20261125: with the pail cut out (s47.look.NoLunchPail 1) the wall stays clean, and no pail line is found in the old one
 TArray<FString> NoPail;
 const int32 LeftNoPail = Judge(Wall(true, false), NoPail, None);
 TArray<FString> OldNoPail; Judge(Wall(false, false), OldNoPail, None);
 const bool bNoPail = LeftNoPail == 0 && !OldNoPail.ContainsByPredicate([](const FString& L) { return L.Contains(TEXT("lunch pail")); });
 Lines.Add(FString::Printf(TEXT("%s / PROP-FIX: with the lunch pail cut out of the dressing the west wall has no line about it (%d lines left, %d lines in 0.9.203's wall)"), bNoPail ? TEXT("PASS") : TEXT("FAIL"), LeftNoPail, OldNoPail.Num()));
 // the printout's hanging half comes out past the rolled edge's face (-3.442), the carton fits the free top between pail and fan
 const bool bSheetOut = SheetBox.Min.Z + .005 + SheetShift > -3.442 && CartonAt.Z + CartonShift - .156 > PailBox.Max.Z + .05 && CartonAt.Z + CartonShift + .156 < -.115 - .05;
 Lines.Add(FString::Printf(TEXT("%s / PROP-FIX: the printout's top stands %.1f mm in front of the desk's rolled edge; the carton 5 cm or more from the pail and the fan"), bSheetOut ? TEXT("PASS") : TEXT("FAIL"), (SheetBox.Min.Z + .005 + SheetShift + 3.442) * 1000));
 // PROP-FIX-R2-20261125: the calendar's new place is on the paint between the two shelves, over the radio's card and under the
 // tray; the turned radio stands on the cabinets clear of its neighbours, and its aerial's tip is out from under the keepsake shelf.
 const FBox Cal = CalendarBox(true);
 const bool bCal = Cal.Min.X > -5.993 && Cal.Min.Z > TapeShelfBox.Max.Z + .02 && Cal.Max.Z < ShelfNorth - .02 && Cal.Min.Y > 1.72 + .046 + .011 + .03 && Cal.Max.Y < 2.455 - .05;
 Lines.Add(FString::Printf(TEXT("%s / PROP-FIX: the calendar hangs free at z %.3f..%.3f, y %.2f..%.3f: %.1f cm from the tape shelf, %.1f cm from the keepsake shelf, over the radio's card, under the cable tray"),
  bCal ? TEXT("PASS") : TEXT("FAIL"), Cal.Min.Z, Cal.Max.Z, Cal.Min.Y, Cal.Max.Y, (Cal.Min.Z - TapeShelfBox.Max.Z) * 100, (ShelfNorth - Cal.Max.Z) * 100));
 const FVector TipWas = RadioPoint(false, AerialTip.X, AerialTip.Y, AerialTip.Z), Tip = RadioPoint(true, AerialTip.X, AerialTip.Y, AerialTip.Z);
 const FBox Set = RadioBox(true);
 bool bFeet = true;
 for (const double W : { -.185, .185 }) for (const double D : { -.0245, .0525 }) { const FVector P = RadioPoint(true, W, D, 0); bFeet &= P.Z > CabinetsBox.Min.Z && P.Z < CabinetsBox.Max.Z && P.X > CabinetsBox.Min.X && P.X < CabinetsBox.Max.X; }
 const bool bWasUnder = TipWas.Z > ShelfNorth && TipWas.Z < -.4 && TipWas.Y > 1.775 - .05 && TipWas.Y < 1.775;
 const bool bRadioNow = Tip.Z < ShelfNorth - .01 && Tip.X > BoardFront + .15 && bFeet && Set.Min.Z > TapeShelfBox.Max.Z + .02 && Set.Max.Z < PailBox.Min.Z - .05 && Set.Min.X > CabinetsBox.Min.X + .05 && Set.Max.X < CabinetsBox.Max.X
  && Set.Min.Z > CabinetsBox.Min.Z - .06;
 Lines.Add(FString::Printf(TEXT("%s / PROP-FIX: the radio's aerial tip stood under the keepsake shelf (z %.3f, %.1f cm under the board); turned %.0f degrees it stands at z %.3f, north of the shelf's end, %.0f cm in front of the board; the set's feet on the cabinets, %.1f cm from the tape shelf"),
  bWasUnder && bRadioNow ? TEXT("PASS") : TEXT("FAIL"), TipWas.Z, (1.775 - TipWas.Y) * 100, RadioTurn, Tip.Z, (Tip.X - BoardFront) * 100, (Set.Min.Z - TapeShelfBox.Max.Z) * 100));
 // NO-RADIO-20261125: the radio quiet notice on the paint where the radio's card was: clear of both shelves, under the calendar (both
 // places), over the cabinets' bare top and over where the radio stood (both places), under the keepsake shelf's board height
 const FBox NoticeBox(FVector(-5.993, NoticeMiddle.Y - NoticeTall * .5, NoticeMiddle.Z - NoticeWide * .5), FVector(-5.990, NoticeMiddle.Y + NoticeTall * .5, NoticeMiddle.Z + NoticeWide * .5));
 const FBox CalWas = CalendarBox(false), RadioWasBox(FVector(-5.84, 1.32, -1.375), FVector(-5.52, 1.60, -.925));
 const bool bNotice = NoticeBox.Min.Z > TapeShelfBox.Max.Z + .03 && NoticeBox.Max.Z < ShelfNorth - .03 && NoticeBox.Max.Y < Cal.Min.Y - .05 && !NoticeBox.Intersect(CalWas)
  && NoticeBox.Min.Y > CabinetTop + .15 && NoticeBox.Max.Y < 1.775 && NoticeBox.Min.Z < RadioBox(true).Max.Z && NoticeBox.Max.Z > RadioBox(true).Min.Z && NoticeBox.Min.Z < RadioWasBox.Max.Z && NoticeBox.Max.Z > RadioWasBox.Min.Z;
 Lines.Add(FString::Printf(TEXT("%s / NO-RADIO: the radio quiet notice hangs at z %.3f..%.3f, y %.3f..%.3f: %.1f cm from the tape shelf, %.1f cm from the keepsake shelf, %.1f cm under the calendar, over where the radio stood"),
  bNotice ? TEXT("PASS") : TEXT("FAIL"), NoticeBox.Min.Z, NoticeBox.Max.Z, NoticeBox.Min.Y, NoticeBox.Max.Y, (NoticeBox.Min.Z - TapeShelfBox.Max.Z) * 100, (ShelfNorth - NoticeBox.Max.Z) * 100, (Cal.Min.Y - NoticeBox.Max.Y) * 100));
 return bFound && Left == 0 && bNoPail && bSheetOut && bCal && bRadioNow && bWasUnder && bNotice;
}
