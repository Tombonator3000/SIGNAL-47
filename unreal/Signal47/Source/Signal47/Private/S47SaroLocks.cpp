// TOM-LOCKS-20261117: SARO's outside doors lock at the keyhole itself (S47SaroLocks.h).
#include "S47SaroLocks.h"
#include "S47Main.h"
#include "S47Web.h"
#include "S47Inter.h"
#include "S47Freeform.h"
#include "S47Walker.h"
#include "S47Audio.h"
#include "S47UI.h"
#include "S47Three.h"
#include "S47Dossier.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroLocks, Log, All);

namespace S47SaroLocksLocal
{
 using namespace S47SaroLocks;
 // The planes are the door loop's and the east wing's own (FS47DoorLoop's doors, FS47EastWing's leaves at their hinges).
 const FDoorSpec Specs[] = {
  {TEXT("exitDoor"), TEXT("entrance door"), true, -6.27, -1., true},
  {TEXT("doorEast"), TEXT("service door"), true, 6.06, 1., true},
  {TEXT("eastwing:personnel-door"), TEXT("east wing door"), false, 5.5, 1., false},
  {TEXT("eastwing:service-door"), TEXT("east wing service door"), true, 38.6, 1., false}
 };
 constexpr double Reach = 1.5;
 // ENTRANCE-USABLE-20261204 (S47SaroLocks.h, LockSafeOn)
 TAutoConsoleVariable<int32> CVarLockSafe(TEXT("s47.saro.LockSafe"), 1,
  TEXT("ENTRANCE-USABLE-20261204: 1 SARO's outside doors are one thing to E (open, close, and on a locked door unlock and open in one go); the keyhole and the thumb-turn no longer take E, and locking is the second choice (Q) on the shut door, once the keys are out and the first OPS step is done. 0 = as before (E on the keyhole or the thumb-turn locks and unlocks; the handle of a locked door rattles)."));
 const TCHAR* const PartPrefix = TEXT("S47SaroLock_");

 FString PartId(int32 Di, EPart Part) { return FString::Printf(TEXT("lock:%s:%s"), Specs[Di].Id, Part == EPart::Cylinder ? TEXT("out") : TEXT("in")); }

 struct FBuilt
 {
  bool bBuilt = false, bGaveUp = false;
  TWeakObjectPtr<UStaticMeshComponent> Pick[2], Turn;
  FQuat TurnOpen = FQuat::Identity, TurnShut = FQuat::Identity;
  bool bTurnShown = false;
  double Unbuilt = 0; // seconds without a usable keyhole on it
  bool bAuthoredKey = false; // SARO-ENTRANCE-20261203: the key goes in the door's own authored lock (the arrival's door hardware), none drawn here
 };
 struct FState
 {
  TSet<FString> Locked;
  TWeakObjectPtr<AS47Web> Scene;
  FBuilt Built[UE_ARRAY_COUNT(Specs)];
  double Retry = 0;
  TWeakObjectPtr<US47Main> AltFor; // ENTRANCE-USABLE-20261204: the game Q (lock the door) is registered with
 };
 FState& State() { static FState S; return S; }

 FS47FreeformSession* Session(const US47Main* M) { return M && M->IsFreeform() && M->Freeform && M->Freeform->Active() ? M->Freeform.Get() : nullptr; }
 bool HasKeys(const US47Main* M) { const FS47FreeformSession* F = Session(M); return F && !F->bStationLocked; }
 bool Shut(const US47Main* M, int32 Di)
 {
  if (!M || !M->Web) return false;
  if (Specs[Di].bWeb) return !M->Web->IsDoorOpen(Specs[Di].Id) && !M->Web->IsDoorSwinging(Specs[Di].Id);
  // The east wing's leaves: their own prompt says which way the next use goes ("Open ..." while shut).
  if (!M->Inter) return false;
  const FS47Interactable* It = M->Inter->Get(Specs[Di].Id);
  return It && It->Label && It->Label().StartsWith(TEXT("Open "));
 }
 bool PlayerOutside(const US47Main* M, int32 Di) { return M && M->Player && OutsideOf(Specs[Di], M->Player->Pos.X, M->Player->Pos.Z); }

 void Sfx(US47Main* M, const FString& Name, const TOptional<FVector>& At, float Gain, float Rate, float When = 0.f)
 {
  if (!M || !M->Audio) return;
  FS47Sound O; O.At = At; O.Gain = Gain; O.Rate = Rate; O.When = When;
  M->Audio->Sfx(Name, O);
 }
 TOptional<FVector> PartAt(const US47Main* M, int32 Di)
 {
  const FBuilt& B = State().Built[Di];
  for (const auto& P : B.Pick) if (P.IsValid()) return S47Three::ToThree(P->GetComponentLocation());
  if (M && M->Web && Specs[Di].bWeb) if (const FS47WebItem* It = M->Web->Item(Specs[Di].Id)) return M->Web->ObjAt(It->Node).WorldPosition();
  return TOptional<FVector>();
 }
 // The latch against the keeper, the leaf in its frame: the handle of a locked door (as the restroom's and the night's own).
 void Rattle(US47Main* M, int32 Di)
 {
  const TOptional<FVector> At = PartAt(M, Di);
  const FString Latch = M && M->Audio ? M->Audio->Or(TEXT("door_latch"), TEXT("switch")) : FString(TEXT("switch"));
  Sfx(M, Latch, At, .5f, .85f);
  Sfx(M, Latch, At, .42f, .95f, .22f);
  Sfx(M, TEXT("thudSoft"), At, .2f, 1.35f, .05f);
 }
 void Turned(US47Main* M, int32 Di, EPart Part, bool bLock)
 {
  const TOptional<FVector> At = PartAt(M, Di);
  if (Part == EPart::Cylinder) Sfx(M, TEXT("metalTap"), At, .18f, 1.9f); // the key into the cylinder
  Sfx(M, TEXT("click"), At, .45f, bLock ? .62f : .75f, Part == EPart::Cylinder ? .18f : 0.f);
  Sfx(M, TEXT("metalTap"), At, .12f, 1.6f, Part == EPart::Cylinder ? .21f : .03f);
 }

 void Toggle(US47Main* M, int32 Di, EPart Part)
 {
  if (!Session(M) || !Shut(M, Di)) return;
  const bool bKeys = HasKeys(M);
  if (!MayTurn(Part, bKeys, true))
  {
   if (M->UI) M->UI->Toast(TEXT("No key for this lock. The station's keys are in Dr. Ward's envelope, in the box at the road."), 4.f);
   return;
  }
  FState& S = State();
  const bool bLock = !S.Locked.Contains(Specs[Di].Id);
  if (bLock) S.Locked.Add(Specs[Di].Id); else S.Locked.Remove(Specs[Di].Id);
  Turned(M, Di, Part, bLock);
  UE_LOG(LogS47SaroLocks, Display, TEXT("S47: saro locks: %s %s from %s"), Specs[Di].Id, bLock ? TEXT("locked") : TEXT("unlocked"), Part == EPart::Cylinder ? TEXT("outside, with the key") : TEXT("inside, by the thumb-turn"));
 }

 // ---------------------------------------------------------------- the parts on the leaf ----------------------------------------------------------------
 UMaterialInterface* LoadMat(const FString& Package)
 {
  if (!FPackageName::DoesPackageExist(Package)) return nullptr;
  return LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + FPaths::GetBaseFilename(Package)), nullptr, LOAD_NoWarn | LOAD_Quiet);
 }
 UMaterialInterface* Flat(AS47Web* W, uint32 Color, float Rough, float Metal)
 {
  UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  if (!Base) return nullptr;
  UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, W);
  Mid->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Color)); Mid->SetScalarParameterValue(TEXT("NativeLighting"), 1);
  Mid->SetScalarParameterValue(TEXT("Roughness"), Rough); Mid->SetScalarParameterValue(TEXT("Metalness"), Metal); Mid->SetScalarParameterValue(TEXT("EmissivePower"), 0);
  return Mid;
 }
 UStaticMeshComponent* Piece(AS47Web* W, USceneComponent* Frame, int32 FrameNode, const FString& Name, UStaticMesh* Mesh, UMaterialInterface* Mat,
  const FVector& AtUE, const FQuat& Rot, const FVector& ScaleUE, bool bPick)
 {
  auto* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(*(PartPrefix + Name))));
  C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Frame); C->SetStaticMesh(Mesh);
  if (Mat) C->SetMaterial(0, Mat);
  C->SetCollisionResponseToAllChannels(ECR_Ignore);
  if (bPick) { C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block); C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetVisibility(false); C->SetHiddenInGame(true); }
  else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetCastShadow(false);
  W->AddInstanceComponent(C); C->RegisterComponent();
  C->SetWorldLocationAndRotation(AtUE, Rot); C->SetWorldScale3D(ScaleUE);
  W->AdoptNode(C, FrameNode, TEXT("saroLock:") + Name);
  return C;
 }
 // The leaf in the frame's own space: the tallest, widest mesh moving with it (its handle and the pick proxy are smaller or the same).
 bool LeafBox(USceneComponent* Frame, FBox& Out)
 {
  TArray<USceneComponent*> Kids; Frame->GetChildrenComponents(true, Kids); Kids.Add(Frame);
  const FTransform FrameT = Frame->GetComponentTransform();
  double Best = 0;
  for (USceneComponent* K : Kids)
  {
   const UStaticMeshComponent* SM = Cast<UStaticMeshComponent>(K);
   if (!SM || !SM->GetStaticMesh() || SM->GetName().StartsWith(PartPrefix)) continue;
   const FBox Mesh = SM->GetStaticMesh()->GetBoundingBox();
   const FTransform Rel = SM->GetComponentTransform().GetRelativeTransform(FrameT);
   FBox B(ForceInit);
   for (int32 I = 0; I < 8; ++I) B += Rel.TransformPosition(FVector(I & 1 ? Mesh.Max.X : Mesh.Min.X, I & 2 ? Mesh.Max.Y : Mesh.Min.Y, I & 4 ? Mesh.Max.Z : Mesh.Min.Z));
   const FVector Sz = B.GetSize();
   const double Area = FMath::Max(Sz.X, Sz.Y) * Sz.Z;
   if (Area > Best) { Best = Area; Out = B; }
  }
  return Best > 0;
 }
 // The two parts are things of their own to use (US47Inter): the key outside, the turn inside.
 void AddItems(US47Main* M, int32 Di, const FBuilt& B)
 {
  AS47Web* W = M->Web.Get();
  if (!W || !M->Inter) return;
  for (int32 Side = 0; Side < 2; ++Side) if (B.Pick[Side].IsValid())
  {
   const int32 Node = W->NodeOf(B.Pick[Side].Get());
   if (Node < 0) continue;
   const EPart Part = Side == 0 ? EPart::Cylinder : EPart::ThumbTurn;
   FS47Interactable It; It.Id = PartId(Di, Part); It.Object = W->ObjAt(Node); It.Range = Reach;
   It.Label = [M, Di, Part]() -> FString
   {
    if (!Session(M) || M->Mode != US47Main::EMode::Play || LockSafeOn()) return FString(); // ENTRANCE-USABLE-20261204: the door's own E
    return PartLabel(Part, IsLocked(Specs[Di].Id), Part == EPart::ThumbTurn || HasKeys(M), Shut(M, Di));
   };
   It.Use = [M, Di, Part] { if (Session(M) && M->Mode == US47Main::EMode::Play && !LockSafeOn()) Toggle(M, Di, Part); };
   It.Examine = [Di, Part]() -> FString
   {
    const bool bL = IsLocked(Specs[Di].Id);
    if (Part == EPart::ThumbTurn) return bL ? FString(TEXT("A thumb-turn over the handle. Across: locked.")) : FString(TEXT("A thumb-turn over the handle. Upright: open."));
    if (State().Built[Di].bAuthoredKey) return bL ? FString(TEXT("A lock under the pull handle. Locked from this side with the station key.")) : FString(TEXT("A lock under the pull handle. The station key fits it."));
    return bL ? FString(TEXT("A brass lock over the handle. Locked from this side with the station key.")) : FString(TEXT("A brass lock over the handle. The station key fits it."));
   };
   M->Inter->Add(It);
  }
 }
 // Returns false to try again later (the door not shut yet); bGaveUp when the leaf is not where a door of this spec stands.
 bool Build(US47Main* M, int32 Di, FBuilt& B)
 {
  AS47Web* W = M->Web.Get();
  const FDoorSpec& D = Specs[Di];
  USceneComponent* Frame = nullptr; int32 FrameNode = -1;
  if (D.bWeb) { FrameNode = W->DoorHingeNode(D.Id); if (const FS47WebNode* N = W->Node(FrameNode)) Frame = N->Comp.Get(); }
  else if (const FS47Interactable* It = M->Inter ? M->Inter->Get(D.Id) : nullptr) { FrameNode = It->Object.I; if (const FS47WebNode* N = W->Node(FrameNode)) Frame = N->Comp.Get(); }
  if (!Frame || !Shut(M, Di)) return false;
  FBox Box(ForceInit);
  if (!LeafBox(Frame, Box)) return false;
  // Width along the longer horizontal axis; the hinge is the frame's origin, so the latch is the far end.
  const FVector Sz = Box.GetSize();
  const int32 Wd = Sz.X >= Sz.Y ? 0 : 1, Th = 1 - Wd;
  const double Lo = Box.Min[Wd], Hi = Box.Max[Wd], Inset = .095 * (Hi - Lo);
  FVector Local = Box.GetCenter();
  Local[Wd] = FMath::Abs(Hi) >= FMath::Abs(Lo) ? Hi - Inset : Lo + Inset;
  Local.Z = Box.Min.Z + .57 * Sz.Z;
  FVector FaceA = Local, FaceB = Local; FaceA[Th] = Box.Max[Th]; FaceB[Th] = Box.Min[Th];
  const FTransform FrameT = Frame->GetComponentTransform();
  const FVector A = FrameT.TransformPosition(FaceA), Bw = FrameT.TransformPosition(FaceB);
  const FVector NA = (A - Bw).GetSafeNormal();
  const FVector Wall = D.bPlaneX ? FVector(1, 0, 0) : FVector(0, 1, 0); // the plane's normal, Unreal axes (three x -> X, three z -> Y)
  if (FMath::Abs(FVector::DotProduct(NA, Wall)) < .985) return false; // still swinging, or not yet seen shut
  const FVector ThreeA = S47Three::ToThree(A);
  const double Off = (D.bPlaneX ? ThreeA.X : ThreeA.Z) - D.Plane;
  if (FMath::Abs(Off) > .35 || Sz.Z < 150.)
  {
   B.bGaveUp = true;
   UE_LOG(LogS47SaroLocks, Warning, TEXT("S47: saro locks: %s leaf not where its door is (%.2f m off the plane, %.0f cm tall); no keyhole drawn, the lock still holds"), D.Id, Off, Sz.Z);
   return false;
  }
  const bool bAOut = FVector::DotProduct(NA, Wall) * D.Out > 0; // NA points from face B to face A: A is the outer face when it points outside
  // Faces: outside (the key) and inside (the turn), each with its normal pointing away from the leaf.
  const FVector OutP = bAOut ? A : Bw, InP = bAOut ? Bw : A;
  const FVector OutN = bAOut ? NA : -NA, InN = -OutN;
  UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
  if (!Cyl || !Cube) { B.bGaveUp = true; return false; }
  UMaterialInterface* Metal = LoadMat(TEXT("/Game/Signal47/Art/Office/Materials/M_Office_BrushedMetal"));
  if (!Metal) Metal = Flat(W, 0xb8bcbe, .3f, 1.f);
  UMaterialInterface* Brass = Flat(W, 0xa88a55, .32f, 1.f);
  UMaterialInterface* Dark = Flat(W, 0x161514, .6f, .2f);
  const FVector Up(0, 0, 1);
  const FString Base = FString(D.Id).Replace(TEXT(":"), TEXT("_"));
  // SARO-ENTRANCE-20261203 (the owner: two keyholes on the entrance door): the arrival's door hardware (SM_Arrival_DoorDetails, on
  // this hinge) has its own lock under the pull (build_entrance.py: key_escutcheon at (-.045..-.058, .85, .80) of the root
  // (-6.27, 0, 5.22), its keyway at x -.059). There the key goes in: no second rose and cylinder drawn, the pick on that lock.
  TOptional<FVector> AuthoredKey;
  if (D.bWeb && FCString::Strcmp(D.Id, TEXT("exitDoor")) == 0)
  {
   TArray<USceneComponent*> Kids; Frame->GetChildrenComponents(true, Kids);
   for (USceneComponent* K : Kids)
   {
    const UStaticMeshComponent* SM = Cast<UStaticMeshComponent>(K);
    const FS47WebNode* KN = SM ? W->Node(W->NodeOf(SM)) : nullptr;
    if (KN && KN->Name == TEXT("arrival:entranceDoorDetails") && SM->GetStaticMesh())
    { AuthoredKey = SM->GetComponentTransform().TransformPosition(S47Three::ToUE(FVector(-.059, .85, .80))); break; }
   }
  }
  B.bAuthoredKey = AuthoredKey.IsSet();
  for (int32 Side = 0; Side < 2; ++Side)
  {
   const bool bOwnLock = Side == 0 && AuthoredKey.IsSet();
   const FVector P = bOwnLock ? AuthoredKey.GetValue() : Side == 0 ? OutP : InP, N = Side == 0 ? OutN : InN;
   const FQuat Face = FRotationMatrix::MakeFromZX(N, Up).ToQuat(); // Z out of the leaf, X up
   const FString Name = Base + (Side == 0 ? TEXT("_out") : TEXT("_in"));
   // The rose: a round plate, 56 mm across, a centimetre proud of the leaf (none outside where the door has its own lock).
   if (!bOwnLock) Piece(W, Frame, FrameNode, Name + TEXT("_rose"), Cyl, Metal, P + N * .5, Face, FVector(.056, .056, .01), false);
   if (bOwnLock) {} // (the authored escutcheon and keyway are the cylinder)
   else if (Side == 0)
   {
    Piece(W, Frame, FrameNode, Name + TEXT("_cylinder"), Cyl, Brass, P + N * 1.2, Face, FVector(.026, .026, .006), false);
    Piece(W, Frame, FrameNode, Name + TEXT("_keyway"), Cube, Dark, P + N * 1.5, Face, FVector(.014, .0032, .002), false);
   }
   else
   {
    B.Turn = Piece(W, Frame, FrameNode, Name + TEXT("_turn"), Cube, Metal, P + N * 1.75, Face, FVector(.046, .012, .016), false);
    if (B.Turn.IsValid())
    {
     B.TurnOpen = B.Turn->GetRelativeRotation().Quaternion();
     const FVector NLocal = FrameT.InverseTransformVectorNoScale(N).GetSafeNormal();
     B.TurnShut = FQuat(NLocal, HALF_PI) * B.TurnOpen; // across: locked
    }
   }
   B.Pick[Side] = Piece(W, Frame, FrameNode, Name + TEXT("_pick"), Cube, nullptr, P + N * 1.6, Face, FVector(.11, .11, .035), true);
  }
  AddItems(M, Di, B);
  B.bTurnShown = true; // built upright (open); the first update turns it across if the door is locked
  UE_LOG(LogS47SaroLocks, Display, TEXT("S47: saro locks: keyhole and thumb-turn on the %s (%s), %.0f cm up%s"), D.Name, D.Id, Local.Z - Box.Min.Z,
   AuthoredKey.IsSet() ? TEXT(" (outside: the key in the door's own lock under the pull, 85 cm up; none drawn)") : TEXT(""));
  return true;
 }
}

namespace S47SaroLocks
{
using namespace S47SaroLocksLocal;

int32 DoorCount() { return UE_ARRAY_COUNT(Specs); }
const FDoorSpec& Door(int32 I) { return Specs[FMath::Clamp(I, 0, DoorCount() - 1)]; }
int32 Find(const FString& Id) { for (int32 I = 0; I < DoorCount(); ++I) if (Id == Specs[I].Id) return I; return INDEX_NONE; }

bool OutsideOf(const FDoorSpec& D, double X, double Z) { return ((D.bPlaneX ? X : Z) - D.Plane) * D.Out > 0; }
bool LockHolds(bool bLive, bool bLocked, bool bShut) { return bLive && bLocked && bShut; }
bool DropUnusable(bool bLocked, bool bGaveUp, double UnbuiltFor) { return bLocked && (bGaveUp || UnbuiltFor >= GraceSeconds); }
bool MayTurn(EPart Part, bool bKeys, bool bShut) { return bShut && (Part == EPart::ThumbTurn || bKeys); }
bool HandleOpens(bool bLocked, bool bOpen) { return bOpen || !bLocked; }
bool VisitorMayOpen(bool bLocked) { return !bLocked; }
FString PartLabel(EPart Part, bool bLocked, bool bKeys, bool bShut)
{
 if (!bShut) return FString(); // an open door is closed by its handle first
 if (!MayTurn(Part, bKeys, bShut)) return TEXT("Keyhole (no key)");
 return bLocked ? TEXT("Unlock the door") : TEXT("Lock the door");
}
FString LockedHandleLabel(bool bOutside)
{
 return bOutside ? TEXT("Locked. The key goes in the lock above the handle") : TEXT("Locked. Turn the thumb-turn above the handle");
}
// ENTRANCE-USABLE-20261204 (S47SaroLocks.h)
bool LockSafeOn() { return CVarLockSafe.GetValueOnGameThread() != 0; }
bool LockOffered(bool bOn, bool bKeys, int32 Day, int32 TutorialStep, bool bShut, bool bLocked, bool bKeyhole)
{
 return bOn && bKeys && (Day > 1 || TutorialStep != 1) && bShut && !bLocked && bKeyhole;
}
FString SafeHandleLabel(bool bOutside, bool bKeys, const TCHAR* DoorName)
{
 if (bOutside && !bKeys) return TEXT("Locked. No key for it");
 return FString::Printf(TEXT("Unlock and open the %s"), DoorName ? DoorName : TEXT("door"));
}
FString LockAltLabel() { return TEXT("Lock the door"); }
FString AltLabel(const US47Main* M, const FString& FocusId)
{
 const FS47FreeformSession* F = Session(M);
 if (!F || M->Mode != US47Main::EMode::Play || FocusId.IsEmpty()) return FString();
 const int32 D = Find(FocusId);
 if (D == INDEX_NONE) return FString();
 const FBuilt& B = State().Built[D];
 const bool bKeyhole = B.bBuilt && !B.bGaveUp && (B.Pick[0].IsValid() || B.Pick[1].IsValid());
 return LockOffered(LockSafeOn(), HasKeys(M), F->Day(), F->TutorialStep(), Shut(M, D), IsLocked(Specs[D].Id), bKeyhole) ? LockAltLabel() : FString();
}
void Write(const TSet<FString>& Locked, const S47J::FObj& O)
{
 TArray<FString> Ids;
 for (const FString& Id : Locked) if (Find(Id) != INDEX_NONE) Ids.Add(Id);
 if (Ids.IsEmpty() || !O.IsValid()) return;
 Ids.Sort();
 S47J::Set(O, TEXT("doorLocks"), Ids);
}
TSet<FString> Read(const S47J::FObj& Saved)
{
 TSet<FString> Out;
 for (const FString& Id : S47J::Strs(Saved, TEXT("doorLocks"))) if (Find(Id) != INDEX_NONE) Out.Add(Id);
 return Out;
}

bool IsLocked(const FString& DoorId) { return State().Locked.Contains(DoorId); }
bool LockedNow(const US47Main* M, const FString& DoorId)
{
 const int32 D = Find(DoorId);
 return D != INDEX_NONE && LockHolds(Session(M) != nullptr, IsLocked(DoorId), Shut(M, D));
}
bool RefuseHandle(US47Main* M, const FString& DoorId)
{
 const int32 D = Find(DoorId);
 if (D == INDEX_NONE || !LockedNow(M, DoorId)) return false; // LockHolds: the handle does not open it (HandleOpens)
 const bool bOut = PlayerOutside(M, D);
 // ENTRANCE-USABLE-20261204 (s47.saro.LockSafe): the door's E unlocks it (the key outside, the thumb-turn inside) and it opens as an
 // unlocked door does (false: the use goes on to the door)
 if (LockSafeOn())
 {
  const EPart Part = bOut ? EPart::Cylinder : EPart::ThumbTurn;
  if (MayTurn(Part, HasKeys(M), true))
  {
   State().Locked.Remove(Specs[D].Id);
   Turned(M, D, Part, false);
   UE_LOG(LogS47SaroLocks, Display, TEXT("S47: saro locks: %s unlocked and opened by its handle from %s"), Specs[D].Id, bOut ? TEXT("outside, with the key") : TEXT("inside, by the thumb-turn"));
   return false;
  }
 }
 Rattle(M, D);
 if (M->UI) M->UI->Toast(bOut ? FString(State().Built[D].bAuthoredKey ? TEXT("Locked. The key goes in the lock under the handle.") : TEXT("Locked. The key goes in the lock above the handle."))
  : FString(TEXT("Locked. The thumb-turn above the handle opens it.")), 3.f);
 UE_LOG(LogS47SaroLocks, Display, TEXT("S47: saro locks: the handle of the locked %s tried from %s"), Specs[D].Id, bOut ? TEXT("outside") : TEXT("inside"));
 return true;
}
void LoopReleases(US47Main* M, const FString& DoorId)
{
 const int32 D = Find(DoorId);
 // Only the loop's own two doors of the station building (FS47DoorLoop's gates), and only from inside.
 if (D == INDEX_NONE || !Specs[D].bWeb || !IsLocked(DoorId) || PlayerOutside(M, D)) return;
 State().Locked.Remove(DoorId);
 UE_LOG(LogS47SaroLocks, Display, TEXT("S47: saro locks: the door loop's way out: %s opens, locked or not"), Specs[D].Id);
}
bool SetLocked(const FString& DoorId, bool bLock)
{
 const int32 D = Find(DoorId);
 if (D == INDEX_NONE) return false;
 if (bLock) State().Locked.Add(Specs[D].Id); else State().Locked.Remove(Specs[D].Id);
 UE_LOG(LogS47SaroLocks, Display, TEXT("S47: saro locks: %s %s by a world command"), Specs[D].Id, bLock ? TEXT("locked") : TEXT("unlocked"));
 return true;
}
FString HandleLabel(const US47Main* M, const FString& DoorId)
{
 const int32 D = Find(DoorId);
 if (D == INDEX_NONE || !LockedNow(M, DoorId)) return FString();
 const bool bOut = PlayerOutside(M, D);
 if (LockSafeOn()) return SafeHandleLabel(bOut, HasKeys(M), Specs[D].Name); // ENTRANCE-USABLE-20261204
 if (bOut && State().Built[D].bAuthoredKey) return TEXT("Locked. The key goes in the lock under the handle"); // (SARO-ENTRANCE-20261203: the door's own lock)
 return LockedHandleLabel(bOut);
}
void LoadState(const S47J::FObj& Saved) { State().Locked = Read(Saved); }
void Load(const US47Main* M, const S47J::FObj& Saved)
{
 if (!M) return;
 LoadState(Saved);
 if (State().Locked.Num()) UE_LOG(LogS47SaroLocks, Display, TEXT("S47: saro locks: %d door(s) locked in the save"), State().Locked.Num());
}
void Save(const S47J::FObj& O) { Write(State().Locked, O); }

void Update(US47Main* M, double Dt)
{
 if (!M || !M->IsFreeform() || !M->Web || !M->Web->IsLoaded() || !M->Inter) return;
 FState& S = State();
 // ENTRANCE-USABLE-20261204 (s47.saro.LockSafe): Q on a shut outside door locks it (AltLabel says so beside the prompt)
 if (S.AltFor.Get() != M)
 {
  S.AltFor = M;
  const TWeakObjectPtr<US47Main> Weak = M;
  // first in the list (before the takeaway's food menu and the cab's choices, registered earlier): it takes Q only while the prompt
  // beside it says "Lock the door", and passes it on otherwise
  M->Keys.Insert(US47Main::FKeyHandler{ FKey(), [Weak]
  {
   US47Main* Mm = Weak.Get();
   if (!Mm || !Mm->Player || !LockSafeOn()) return false;
   const FString Focus = Mm->Player->FocusedId();
   if (AltLabel(Mm, Focus).IsEmpty()) return false;
   const int32 Di = Find(Focus);
   Toggle(Mm, Di, PlayerOutside(Mm, Di) ? EPart::Cylinder : EPart::ThumbTurn);
   if (Mm->UI && IsLocked(Specs[Di].Id)) Mm->UI->Toast(TEXT("Locked. Use the door to unlock it."), 3.f);
   return true;
  }, false, FName(TEXT("alt")) }, 0);
 }
 if (S.Scene.Get() != M->Web.Get())
 {
  S.Scene = M->Web.Get();
  for (FBuilt& B : S.Built) B = FBuilt();
 }
 S.Retry -= Dt;
 const bool bTry = S.Retry <= 0;
 if (bTry) S.Retry = .5;
 for (int32 I = 0; I < DoorCount(); ++I)
 {
  FBuilt& B = S.Built[I];
  if (B.bBuilt && !B.Pick[0].IsValid() && !B.Pick[1].IsValid()) B = FBuilt();
  if (bTry)
  {
   if (B.bBuilt && !M->Inter->Get(PartId(I, EPart::Cylinder))) AddItems(M, I, B); // a new interaction list: the parts again
   if (!B.bBuilt && !B.bGaveUp) B.bBuilt = Build(M, I, B);
  }
  // Never a trap: a lock with no keyhole to turn it by does not stay locked.
  const bool bUsable = B.bBuilt && (B.Pick[0].IsValid() || B.Pick[1].IsValid());
  B.Unbuilt = bUsable ? 0. : B.Unbuilt + Dt;
  if (DropUnusable(IsLocked(Specs[I].Id), B.bGaveUp, B.Unbuilt))
  {
   S.Locked.Remove(Specs[I].Id);
   UE_LOG(LogS47SaroLocks, Warning, TEXT("S47: saro locks: %s unlocked: no keyhole could be put on it (%s), and a lock nobody can turn is not kept"), Specs[I].Id, B.bGaveUp ? TEXT("given up") : TEXT("not built in time"));
  }
  // the thumb-turn: upright open, across locked
  const bool bOpenTurn = !IsLocked(Specs[I].Id);
  if (B.Turn.IsValid() && B.bTurnShown != bOpenTurn) { B.bTurnShown = bOpenTurn; B.Turn->SetRelativeRotation(bOpenTurn ? B.TurnOpen : B.TurnShut); }
 }
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bOk = true;
 auto Check = [&](bool b, const TCHAR* What) { bOk &= b; Lines.Add(FString::Printf(TEXT("%s saro locks: %s"), b ? TEXT("PASS") : TEXT("FAIL"), What)); };
 // The rule as a door would live it: a set of locks, the parts and the handle.
 TSet<FString> Book;
 auto TurnAt = [&Book](const FString& Id, EPart Part, bool bKeys, bool bShut) { if (!MayTurn(Part, bKeys, bShut)) return false; if (Book.Contains(Id)) Book.Remove(Id); else Book.Add(Id); return true; };
 auto HandleAt = [&Book](const FString& Id, bool bOpen) { return HandleOpens(Book.Contains(Id), bOpen); }; // never touches Book
 const FString Front = TEXT("exitDoor");
 Check(HandleAt(Front, false) && Book.IsEmpty(), TEXT("nothing locks by itself: an unlocked door opens by its handle, and the handle locks nothing"));
 Check(TurnAt(Front, EPart::ThumbTurn, false, true) && Book.Contains(Front) && !HandleAt(Front, false) && !HandleAt(Front, false) && Book.Contains(Front),
  TEXT("the thumb-turn locks it; then the handle rattles and does not open, and it does not unlock it either"));
 Check(HandleAt(Front, true), TEXT("closing is never refused"));
 Check(!TurnAt(Front, EPart::Cylinder, false, true) && Book.Contains(Front), TEXT("from outside without the keys the lock does not turn"));
 Check(TurnAt(Front, EPart::Cylinder, true, true) && !Book.Contains(Front) && HandleAt(Front, false), TEXT("from outside with the keys it unlocks, and the handle opens it"));
 Check(TurnAt(Front, EPart::Cylinder, true, true) && Book.Contains(Front) && TurnAt(Front, EPart::ThumbTurn, false, true) && !Book.Contains(Front),
  TEXT("locked from outside with the key, the thumb-turn inside opens it without one: never a trap"));
 Check(!TurnAt(Front, EPart::ThumbTurn, true, false) && !TurnAt(Front, EPart::Cylinder, true, false) && !Book.Contains(Front), TEXT("an open door is not locked from either side"));
 Check(PartLabel(EPart::ThumbTurn, false, false, true) == TEXT("Lock the door") && PartLabel(EPart::ThumbTurn, true, false, true) == TEXT("Unlock the door")
  && PartLabel(EPart::Cylinder, true, true, true) == TEXT("Unlock the door") && PartLabel(EPart::Cylinder, false, false, true) == TEXT("Keyhole (no key)") && PartLabel(EPart::Cylinder, false, true, false).IsEmpty(),
  TEXT("the prompts: Lock the door, Unlock the door; no key, no turn; nothing on an open door"));
 // The save: per door, only the known ones, nothing written when none.
 {
  TSet<FString> Two = { TEXT("doorEast"), TEXT("eastwing:service-door"), TEXT("notADoor") };
  const S47J::FObj O = S47J::New(); Write(Two, O);
  const TSet<FString> Back = Read(S47J::Read(S47J::Write(O)));
  const S47J::FObj None = S47J::New(); Write(TSet<FString>(), None);
  Check(Back.Num() == 2 && Back.Contains(TEXT("doorEast")) && Back.Contains(TEXT("eastwing:service-door")) && !None->HasField(TEXT("doorLocks")) && Read(S47J::FObj()).IsEmpty(),
   TEXT("the locks round-trip through the save per door; an unknown id is dropped; none locked writes nothing, an older save reads all unlocked"));
 }
 // The real state: Load, IsLocked, Save, and the rule LockedNow/RefuseHandle decide by; put back as it was afterwards.
 {
  const TSet<FString> Was = State().Locked;
  const S47J::FObj In = S47J::New(); S47J::Set(In, TEXT("doorLocks"), TArray<FString>{ TEXT("exitDoor"), TEXT("bogus") });
  LoadState(S47J::Read(S47J::Write(In)));
  const bool bLoaded = IsLocked(TEXT("exitDoor")) && !IsLocked(TEXT("doorEast")) && !IsLocked(TEXT("bogus"));
  const S47J::FObj Out = S47J::New(); Save(Out);
  const bool bSaved = S47J::Strs(Out, TEXT("doorLocks")) == TArray<FString>{ TEXT("exitDoor") };
  LoadState(S47J::FObj());
  const bool bCleared = !IsLocked(TEXT("exitDoor")) && State().Locked.IsEmpty();
  State().Locked = Was;
  Check(bLoaded && bSaved && bCleared, TEXT("the live lock state loads from a save, writes back per door, and a new game (no save) clears it"));
  Check(LockHolds(true, true, true) && !LockHolds(false, true, true) && !LockHolds(true, false, true) && !LockHolds(true, true, false)
   && LockHolds(true, true, true) == !HandleOpens(true, false) && !LockHolds(true, true, false) == HandleOpens(true, true),
   TEXT("the handle is refused, and a visitor kept out, only in a live game, locked and shut (the same rule as HandleOpens)"));
  Check(!DropUnusable(true, false, GraceSeconds * .5) && DropUnusable(true, true, 0) && DropUnusable(true, false, GraceSeconds) && !DropUnusable(false, true, 99),
   TEXT("never a trap: a locked door with no keyhole (given up, or none after the grace) is unlocked; a working one is not"));
 }
 Check(!VisitorMayOpen(true) && VisitorMayOpen(false), TEXT("what comes to a door at night does not open a locked one (it may try the handle)"));
 // ENTRANCE-USABLE-20261204 (s47.saro.LockSafe)
 Check(LockOffered(true, true, 1, 0, true, false, true) && LockOffered(true, true, 2, 1, true, false, true) && !LockOffered(true, true, 1, 1, true, false, true)
  && !LockOffered(true, false, 3, 0, true, false, true) && !LockOffered(false, true, 3, 0, true, false, true) && !LockOffered(true, true, 3, 0, false, false, true)
  && !LockOffered(true, true, 3, 0, true, true, true) && !LockOffered(true, true, 3, 0, true, false, false),
  TEXT("Q locks only a shut, unlocked door with a keyhole on it, with the keys out of the box, once the first OPS step is done or from day 2; never with the switch off"));
 Check(SafeHandleLabel(true, true, TEXT("entrance door")) == TEXT("Unlock and open the entrance door") && SafeHandleLabel(false, false, TEXT("service door")) == TEXT("Unlock and open the service door")
  && SafeHandleLabel(true, false, TEXT("entrance door")) == TEXT("Locked. No key for it") && LockAltLabel() == TEXT("Lock the door"),
  TEXT("a locked door's prompt says E unlocks and opens it (inside always, outside with the keys); the lock is its own labelled choice"));
 {
  bool bSides = true;
  for (int32 I = 0; I < DoorCount(); ++I)
  {
   const FDoorSpec& D = Door(I);
   const double In = D.Plane - D.Out * .6, Out = D.Plane + D.Out * .6;
   bSides &= D.bPlaneX ? (OutsideOf(D, Out, 0) && !OutsideOf(D, In, 0)) : (OutsideOf(D, 0, Out) && !OutsideOf(D, 0, In));
   bSides &= Find(D.Id) == I;
  }
  bSides &= !OutsideOf(Door(0), -5.5, 5.7) && OutsideOf(Door(0), -7.4, 5.7) && !OutsideOf(Door(1), 3.0, 1.6) && OutsideOf(Door(3), 42.0, 1.8) && !OutsideOf(Door(2), 25.0, 1.0);
  Check(bSides, TEXT("each door knows its outside: the ramp west of the entrance, the landing past the service door, the yard round the east wing"));
 }
 const FString Bad = S47Dossier::LintWords({ PartLabel(EPart::ThumbTurn, false, false, true), PartLabel(EPart::ThumbTurn, true, false, true), PartLabel(EPart::Cylinder, false, false, true),
  LockedHandleLabel(true), LockedHandleLabel(false), TEXT("Locked. The key goes in the lock above the handle."), TEXT("Locked. The thumb-turn above the handle opens it."),
  TEXT("No key for this lock. The station's keys are in Dr. Ward's envelope, in the box at the road."), TEXT("A thumb-turn over the handle. Across: locked."),
  TEXT("A thumb-turn over the handle. Upright: open."), TEXT("A brass lock over the handle. Locked from this side with the station key."), TEXT("A brass lock over the handle. The station key fits it."),
  TEXT("Locked. The key goes in the lock under the handle."), TEXT("A lock under the pull handle. Locked from this side with the station key."), TEXT("A lock under the pull handle. The station key fits it."),
  SafeHandleLabel(true, true, TEXT("entrance door")), SafeHandleLabel(true, false, TEXT("entrance door")), LockAltLabel(), TEXT("Locked. Use the door to unlock it.") });
 Check(Bad.IsEmpty(), *(FString(TEXT("the words on screen pass the design's word check")) + (Bad.IsEmpty() ? FString() : TEXT(": ") + Bad)));
 return bOk;
}
}
