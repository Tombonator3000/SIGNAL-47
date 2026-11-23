#include "S47Hide.h"
#include "S47Freeform.h"
#include "S47DoorLoop.h"
#include "S47Inter.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47Predecessor.h"
#include "S47Sneak.h"
#include "S47Stress.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Hide, Log, All);

namespace S47HideLocal
{
	// A11 (Tom 22 November: "ny dør til Dale ikke lag den"): no new door out of the records room; its hiding place moves out of the
	// line from its one door instead. The space under the archive table was in that line (1.41 m from the doorway, open on its north
	// side: Docs/Design/World/RecordsRoom); the nook behind the card index and the short second shelving, under the wall phone, is not
	// (S47RecordsRoom's self test: the second shelving cuts all three lines from the doorway to it, and it is 3.5 m off).
	TAutoConsoleVariable<int32> CvRecordsNook(TEXT("s47.hide.RecordsNook"), 1, TEXT("A11 (Tom 22 November): 1 the records room's hiding place is the nook behind the card index, under the wall phone, out of the line from the door; 0 under the archive table as before (seen from the doorway). Read when SARO's hiding places are built (a new night or a load)."));

	// Three-space centres under the tops (x, z) and half the room under them. The control-room desk is the one the takeaway is set
	// down on (S47Takeaway: 2.05, 2.19); the archive table is the annex work table (-3.70, 8.30). Sizes are a plain desk's and are
	// not yet measured in the engine: the query box is the knee space, a little proud of the top's footprint on each side. The nook
	// (A11) is the floor behind the card index (x -1.8..-1.0, z 7.5..8.4) and the second shelving (z 8.48..8.97) on the east wall,
	// under the wall phone (S47RecordsRoom's Lay::Nook, -1.27, 9.25): its box is the space a crouching body takes there.
	// Parent: the scene group the box is made under (it is shown and hidden with that area). At: where the spot really is, read off that
	// proxy's centre when the places are made (null: X and Z as written). Toast: what the player is told on going in.
	struct FSpot { const TCHAR* Id; const TCHAR* Area; const TCHAR* Parent; const TCHAR* At; double X, Z, HalfX, HalfZ; const TCHAR* Label; const TCHAR* Look; const TCHAR* Toast; };
	const FSpot Spots[] = {
		{ TEXT("ff:hide:desk"), TEXT("saro"), TEXT("room.group"), nullptr, 2.05, 2.19, 0.60, 0.40, TEXT("Hide under the desk"),
			TEXT("Dark under the desk, the space where your knees go. Enough room to sit with your back to the panel and be still."),
			TEXT("Under the desk. Be still. Press E to come out.") },
		{ TEXT("ff:hide:annex"), TEXT("saro"), TEXT("room.group"), nullptr, -3.70, 8.30, 0.80, 0.45, TEXT("Hide under the table"),
			TEXT("The archive table has a shelf of dust and a crate under it, and room beside the crate for a person who does not want to be seen."),
			TEXT("Under the table. Be still. Press E to come out.") },
		// ROOM6-FREEFORM-20261122 (A9, the building rule: a place to hide; s47.motel.Room6): room 6 at the Sierra, the table by its window
		// (Room6.ts: the table's proxy at x .7, z 1.45 in the room's terms, the room at z -8000), offered only in the room and with the room on.
		{ TEXT("ff:hide:room6"), TEXT("room6"), TEXT("world.room6.group"), TEXT("world.room6.proxies.table"), 0.70, -7998.55, 0.55, 0.38, TEXT("Hide under the table"),
			TEXT("Under the table by the window, in behind the chair: room for somebody who keeps still, out of the light from the door."),
			TEXT("Under the table by the window. Be still. Press E to come out.") },
	};
	// The same place's other spot (one id, one interactable): A11's nook in place of the table while s47.hide.RecordsNook is 1.
	const FSpot Nook = { TEXT("ff:hide:annex"), TEXT("saro"), TEXT("room.group"), nullptr, -1.27, 9.25, 0.22, 0.22, TEXT("Hide behind the card index"),
		TEXT("Behind the card index and the short shelf, under the wall phone. Half dark, and the shelf stands between this corner and the door. Room to crouch with your back to the wall and be still."),
		TEXT("Down behind the card index. Be still. Press E to come out.") };
	constexpr int32 SpotNum = UE_ARRAY_COUNT(Spots);
	// The records room's spot as the night has it (bNook: as it was when the places were built).
	const FSpot& SpotAt(int32 I, bool bNook) { return I == 1 && bNook ? Nook : Spots[FMath::Clamp(I, 0, SpotNum - 1)]; }
	// The room 6 spot is the room's (FS47Predecessor::Room6On); the others (SARO's desk and records room) are always offered.
	bool SpotOn(int32 I) { return I >= 0 && I < SpotNum && (FCString::Strcmp(Spots[I].Area, TEXT("room6")) != 0 || FS47Predecessor::Room6On()); }
}

bool FS47Hide::RecordsNook() { return S47HideLocal::CvRecordsNook.GetValueOnAnyThread() != 0; }

FS47Hide::~FS47Hide() {}

int32 FS47Hide::SpotCount() { return S47HideLocal::SpotNum; }

double FS47Hide::Frame() const
{
	return (M && M->Player) ? LidOf(M->Player->HideK) : 0.0;
}

bool FS47Hide::MayHide(bool bFreeformOn, bool bHeld, bool bDriving, bool bDoorLoop, bool bTaken, bool bModal)
{
	return bFreeformOn && !bHeld && !bDriving && !bDoorLoop && !bTaken && !bModal;
}

bool FS47Hide::InsideSpot(int32 Spot, double X, double Z, FString& OutArea)
{
	if (Spot < 0 || Spot >= S47HideLocal::SpotNum) return false;
	const S47HideLocal::FSpot& S = S47HideLocal::SpotAt(Spot, RecordsNook());
	OutArea = S.Area;
	return FMath::Abs(X - S.X) <= S.HalfX + 0.6 && FMath::Abs(Z - S.Z) <= S.HalfZ + 0.6;
}

bool FS47Hide::Live() const { return M && M->Player && M->Web && M->World && M->Inter && M->IsFreeform() && M->Freeform; }

FString FS47Hide::WhyNot() const
{
	if (!Live()) return TEXT("no Freeform night");
	FS47FreeformSession& F = *M->Freeform;
	if (!F.Active()) return TEXT("session not active");
	if (F.Held()) return TEXT("the session is held");
	if (M->World->bDriving) return TEXT("in the truck");
	if (F.DoorLoop && F.DoorLoop->Active()) return TEXT("the door loop runs");
	if (F.Taken && F.Taken->Busy()) return TEXT("being taken");
	if (M->ModalOpen()) return TEXT("a menu or paper is open");
	return FString();
}

void FS47Hide::Build()
{
	if (bBuilt || !Live() || !M->Web->IsLoaded()) return;
	AS47Web* W = M->Web;
	const FS47Obj Saro = W->Obj(TEXT("room.group"));
	const auto* Parent = W->Node(Saro.I);
	if (!Parent || !Parent->Comp.IsValid()) return;
	bBuilt = true;
	bNook = RecordsNook(); // A11: the records room's spot for this world (its box stands where it was built)
	const TWeakPtr<uint8> Guard = Life;
	Pos.SetNum(S47HideLocal::SpotNum);
	int32 Made = 0;
	for (int32 I = 0; I < S47HideLocal::SpotNum; ++I)
	{
		const S47HideLocal::FSpot& S = S47HideLocal::SpotAt(I, bNook);
		Pos[I] = FVector2D(S.X, S.Z);
		// ROOM6-FREEFORM-20261122: each spot under its own scene group (SARO's room, or room 6's), where its proxy really stands
		const FS47Obj Group = W->Obj(S.Parent);
		const auto* GroupNode = W->Node(Group.I);
		if (!GroupNode || !GroupNode->Comp.IsValid()) continue;
		if (S.At) if (const FS47Obj Where = W->Obj(S.At)) { const FVector P = Where.WorldPosition(); if (FMath::IsFinite(P.X) && FMath::IsFinite(P.Z)) Pos[I] = FVector2D(P.X, P.Z); }
		// an invisible box over the space under the top, for the line of sight to pick (as the takeaway's targets are)
		const FVector Size(S.HalfX * 2, 0.55, S.HalfZ * 2);
		auto* C = NewObject<UStaticMeshComponent>(W);
		C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		C->SetupAttachment(GroupNode->Comp.Get()); C->SetMobility(EComponentMobility::Movable);
		C->SetRelativeScale3D(S47Three::DirToUE(Size)); C->SetCastShadow(false);
		C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
		// Hidden in game as well as not visible: the web shows a node's component again whenever its area comes back into view
		// (AS47Web::ApplyVisibility), and the box then stood under the desk in the engine's grey checker (Tom, d67).
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetVisibility(false); C->SetHiddenInGame(true);
		C->RegisterComponent(); Targets.Add(C);
		FS47Obj O = W->ObjAt(W->AdoptNode(C, Group.I, FString(S.Id)));
		O.SetScale(Size);
		O.SetPosition(Group.WorldToLocal(FVector(Pos[I].X, 0.30, Pos[I].Y)));
		FS47Interactable It;
		It.Id = S.Id; It.Object = O; It.Range = Reach;
		It.Label = [this, Guard, I]() -> FString
		{
			if (!Guard.IsValid() || bIn || !WhyNot().IsEmpty() || M->World->Area != S47HideLocal::SpotAt(I, bNook).Area || !S47HideLocal::SpotOn(I)) return FString();
			return S47HideLocal::SpotAt(I, bNook).Label;
		};
		It.Use = [this, Guard, I] { if (Guard.IsValid() && !bIn && WhyNot().IsEmpty() && S47HideLocal::SpotOn(I)) Enter(I); };
		It.Examine = [this, Guard, I]() -> FString { return Guard.IsValid() && S47HideLocal::SpotOn(I) ? FString(S47HideLocal::SpotAt(I, bNook).Look) : FString(); };
		M->Inter->Add(It);
		++Made;
	}
	// nothing else is picked or used while the player is under there; E comes out (polled in Step)
	M->Inter->Holds.Add([this, Guard] { return Guard.IsValid() && bIn; });
	UE_LOG(LogS47Hide, Display, TEXT("S47: hide: %d places (the records room's %s)"), Made, bNook ? TEXT("behind the card index, A11") : TEXT("under the table"));
}

void FS47Hide::Enter(int32 Spot)
{
	if (!Live() || Spot < 0 || Spot >= S47HideLocal::SpotNum) return;
	const S47HideLocal::FSpot& S = S47HideLocal::SpotAt(Spot, bNook);
	AS47Walker* P = M->Player;
	Back = FVector2D(P->Pos.X, P->Pos.Z); BackYaw = P->Yaw;
	// in under the top and facing out, the way the player was looking (they crept in backwards, as it were)
	const FVector2D Under = Pos.IsValidIndex(Spot) ? Pos[Spot] : FVector2D(S.X, S.Z);
	P->Pos.X = Under.X; P->Pos.Z = Under.Y; P->MoveFrom = P->Pos;
	P->SetCrouch(true); P->bHideLock = true;
	At = Spot; bIn = true; Age = 0;
	if (M->Stress) M->Stress->Startle(Strain);
	if (M->UI) M->UI->Toast(S.Toast, 4.f);
	UE_LOG(LogS47Hide, Display, TEXT("S47: hide: in under %s"), S.Id);
}

void FS47Hide::Leave(const TCHAR* Why)
{
	if (!bIn) return;
	bIn = false;
	if (Live())
	{
		AS47Walker* P = M->Player;
		P->bHideLock = false;
		// back where they went in from, if that is still clear, else stay on the spot they are on
		if (P->Walkable(Back.X, Back.Y)) { P->Pos.X = Back.X; P->Pos.Z = Back.Y; P->MoveFrom = P->Pos; }
		P->SetCrouch(false);
	}
	At = -1;
	UE_LOG(LogS47Hide, Display, TEXT("S47: hide: out (%s)"), Why);
}

void FS47Hide::Begin()
{
	bIn = false; At = -1; Age = 0; Tries = 0;
	// a new world: the old targets went with it
	if (bBuilt && Targets.ContainsByPredicate([](const TWeakObjectPtr<UStaticMeshComponent>& T) { return !T.IsValid(); })) { Targets.Reset(); bBuilt = false; }
}

void FS47Hide::Stop()
{
	Leave(TEXT("stop"));
	if (M && M->Player) { M->Player->bHideLock = false; }
}

void FS47Hide::Step(double Dt)
{
	if (!Live()) { if (bIn) Leave(TEXT("no session")); return; }
	if (!bBuilt)
	{
		Tries += Dt;
		if (Tries > 1.0) { Tries = 0; Build(); }
		return;
	}
	if (!bIn) return;
	Age += Dt;
	const FString Why = WhyNot();
	if (!Why.IsEmpty() || M->World->Area != S47HideLocal::SpotAt(At, bNook).Area) { Leave(*Why); return; }
	// the breath: held a little heavy for as long as they are in there
	if (M->Stress) M->Stress->Startle(Strain);
	if (Age < LeaveLock) return;
	const APlayerController* PC = M->Web->GetWorld() ? M->Web->GetWorld()->GetFirstPlayerController() : nullptr;
	if (PC && (S47Keys::Pressed(PC, TEXT("use")) || S47Keys::Pressed(PC, TEXT("jump")))) Leave(TEXT("E"));
}

bool FS47Hide::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s hide: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= bCond; };
	Check(MayHide(true, false, false, false, false, false) && !MayHide(false, false, false, false, false, false) && !MayHide(true, true, false, false, false, false)
		&& !MayHide(true, false, true, false, false, false) && !MayHide(true, false, false, true, false, false) && !MayHide(true, false, false, false, true, false)
		&& !MayHide(true, false, false, false, false, true),
		TEXT("allowed in a Freeform night only: never held, driving, in the door loop or its chase, being taken or in a menu"));
	using namespace S47Sneak;
	Check(FMath::IsNearlyEqual(SightReach(2), HiddenSight, 1e-6) && SightReach(1) > 12.0 && SightReach(1.5) < SightReach(1) && SightReach(1.5) > SightReach(2) && HiddenSight >= 2.0 && HiddenSight <= 4.0,
		TEXT("hidden, seen from three metres: not invisible, and the way in is a slope from crouching"));
	Check(StepReach(1.9, 2) <= HiddenSteps + 1e-9 && StepReach(1.9, 2) > 0.5 && StepReach(4.0, 2) <= HiddenSteps + 1e-9 && StepReach(0.2, 2) == 0.0 && StepReach(1.9, 1) > StepReach(1.9, 2),
		TEXT("feet heard from about a metre hidden, and still heard close by"));
	Check(FMath::IsNearlyEqual(HuntPace(2, false), HiddenHuntPace, 1e-6) && HuntPace(2, true) == 1.0 && HuntPace(1.5, false) < HuntPace(1, false) && HuntPace(1.5, false) > HuntPace(2, false),
		TEXT("a visit's interest grows slowly under a table, a lamp gives the player away"));
	Check(ChestHeight(2) == HiddenChest && ChestHeight(2) < ChestHeight(1) && ApproachPace(2, false) == ApproachPace(1, false) && TrackPace(2) == TrackPace(1),
		TEXT("the light looks near the floor; the approach and the light's pace are as when crouching"));
	Check(StillInRoom(2, false, 0) && !StillInRoom(2, true, 0) && HiddenOf(-1) == 0.0 && HiddenOf(0.5) == 0.0 && HiddenOf(9) == 1.0,
		TEXT("a hidden player counts as still in a room, and a lamp ends it"));
	Check(LidOf(0) == 0.0 && LidOf(1) == LidShare && LidOf(2) == LidShare && LidOf(0.5) < LidShare && LidShare > 0.2 && LidShare < 0.6 && HideEyeDrop > 0.3 && HideEyeDrop < 0.6,
		TEXT("the table's edge comes down over the view with the body, and the eye drops further"));
	FString Area;
	const bool bNookNow = RecordsNook();
	Check(SpotCount() == 3 && InsideSpot(0, 2.05, 2.19, Area) && Area == TEXT("saro") && !InsideSpot(0, 8, 8, Area) && !InsideSpot(7, 0, 0, Area)
		&& InsideSpot(1, bNookNow ? -1.27 : -3.7, bNookNow ? 9.25 : 8.3, Area) && Area == TEXT("saro") && InsideSpot(1, -3.7, 8.3, Area) != bNookNow,
		bNookNow ? TEXT("SARO's two places, the control-room desk and the records room's nook behind the card index (A11, s47.hide.RecordsNook 1), found by where they stand; not under the archive table")
			: TEXT("SARO's two places, the control-room desk and the archive table (s47.hide.RecordsNook 0), found by where they stand"));
	// A11: the nook stays behind the card index and the second shelving on the east wall, under the wall phone, inside the room
	const S47HideLocal::FSpot& N = S47HideLocal::Nook;
	Check(N.X - N.HalfX > -1.82 && N.X + N.HalfX < -1.0 && N.Z - N.HalfZ > 8.97 && N.Z + N.HalfZ < 10.1 && FCString::Strcmp(N.Id, S47HideLocal::Spots[1].Id) == 0
		&& FCString::Strcmp(N.Parent, S47HideLocal::Spots[1].Parent) == 0 && !N.At && N.Toast,
		TEXT("the nook (A11): east of the second shelving's west edge, south of it (8.97), north of the bookcase (10.1), inside the east wall; the same place id and scene group as the table's"));
	// ROOM6-FREEFORM-20261122 (A9, the building rule): room 6 at the Sierra has its own place, under the table by the window, offered
	// in that room only and only with the room on (s47.motel.Room6); the station's two are offered whatever the room does.
	Check(InsideSpot(2, 0.7, -7998.55, Area) && Area == TEXT("room6") && !InsideSpot(2, 2.05, 2.19, Area) && S47HideLocal::SpotOn(0) && S47HideLocal::SpotOn(1)
		&& S47HideLocal::SpotOn(2) == FS47Predecessor::Room6On() && !S47HideLocal::SpotOn(3) && S47HideLocal::Spots[2].At && S47HideLocal::Spots[2].Toast && S47HideLocal::Spots[0].Toast
		&& &S47HideLocal::SpotAt(2, true) == &S47HideLocal::Spots[2] && &S47HideLocal::SpotAt(2, false) == &S47HideLocal::Spots[2],
		TEXT("ROOM6: room 6's table by the window is a place to hide, in that room only and with the room on; the records room's nook does not take its place"));
	return bOk;
}
