#include "S47TakenPrint.h"
#include "S47Aftermath.h"
#include "S47Album.h"
#include "S47Audio.h"
#include "S47Darkroom.h"
#include "S47DarkroomWall.h"
#include "S47Dread30.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Inter.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Places.h"
#include "S47SaroSave.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/GarbageCollection.h"

// PRINT-TAKEN-20261205: see S47TakenPrint.h.
namespace S47TakenPrintLocal
{
	TAutoConsoleVariable<int32> TpCvPrintTaken(TEXT("s47.dread.PrintTaken"), 1, TEXT("PRINT-TAKEN-20261205 (N-18): 1 once in week 4 (nights 23-27, 01:00-05:30, the player out of the SARO building 30 game minutes) one of the player's pinned prints (SEEN first) is taken off the wall, leaving a pale square and its pin; the next night (never 25-27: then 28) from 22:00 it lies face down in the ring at Saucer Rock, E picks it up (the album keeps it all along); 0 never, as before (no patch, nothing at the rock)."));
	const TCHAR* const TpUseId = TEXT("ff:takenprint");
	const TCHAR* const TpRoadRoot = TEXT("world.legs.road.area.group");
	const TCHAR* const TpCube = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const TpBase = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
	constexpr double TpDay = 86400.;
	// The back of a print in the sand: photographic paper, a little warm, a faint light of its own so the lamp finds it (as the wall's)
	const FLinearColor TpPaper(.86f, .83f, .76f);
}
using namespace S47TakenPrintLocal;

FS47TakenPrint::~FS47TakenPrint() { Life.Reset(); }
bool FS47TakenPrint::On() { return TpCvPrintTaken.GetValueOnAnyThread() != 0; }

// ---------- pure ----------

bool FS47TakenPrint::Due(bool bOn, bool bDone, bool bHasPrint, int32 Night, double NightHour, double AwayMins, int32 TakenOn, bool bSaroScene)
{
	if (!bOn || bDone || !bHasPrint || bSaroScene) return false;
	if (Night < FirstNight || Night > LastNight) return false;
	if (!(NightHour >= FromHour && NightHour < UntilHour)) return false;
	if (!(AwayMins >= AwayMinutes)) return false;
	if (TakenOn > 0 && (Night == TakenOn || Night == TakenOn + 1)) return false;
	return true;
}
int32 FS47TakenPrint::FindNightFor(int32 TakenNight)
{
	int32 N = FMath::Max(1, TakenNight + 1);
	while (N >= FindBarFrom && N <= FindBarTo) ++N;
	return N;
}
double FS47TakenPrint::LayClock(int32 Night) { return double(FMath::Max(1, Night) - 1) * TpDay + LayHour * 3600.; }
bool FS47TakenPrint::IsSaroBeat(FName Beat)
{
	for (const TCHAR* B : { TEXT("NightOperator"), TEXT("EmptyChair"), TEXT("LightsFail"), TEXT("LampsDie"), TEXT("WrongCall") })
		if (Beat == FName(B)) return true;
	return false;
}
int32 FS47TakenPrint::Pick(const TArray<FCand>& Cands)
{
	int32 Best = INDEX_NONE, BestScore = -1;
	for (int32 I = 0; I < Cands.Num(); ++I)
	{
		if (Cands[I].Id.IsEmpty()) continue;
		const int32 Score = (Cands[I].bSeen ? 2 : 0) + (Cands[I].bLab ? 1 : 0);
		if (Score >= BestScore) { Best = I; BestScore = Score; } // (>=: the newest of the best)
	}
	return Best;
}
FString FS47TakenPrint::FoundLine(int32 FoundNight)
{
	return FoundNight > 0 ? FString::Printf(TEXT("Found face down in the ring of stones, night %d."), FoundNight == 47 ? 48 : FoundNight) : FString();
}
bool FS47TakenPrint::ReleaseDue(int32 Night, int32 FindNight, double FailedFor)
{
	return (FindNight > 0 && Night >= FindNight + ReleaseNights) || FailedFor >= FailSecs;
}
void FS47TakenPrint::Release(const TCHAR* Why)
{
	if (!St.Away()) return;
	St.FoundNight = M && M->Freeform ? FMath::Max(1, FS47FreeformSession::NightOf(M->Freeform->Clock())) : FMath::Max(1, St.FindNight);
	St.bReleased = true;
	FailFrom = -1;
	Show(false);
	UE_LOG(LogTemp, Display, TEXT("S47: print taken: %s released quietly (%s); it may be pinned again"), *St.Id, Why);
	if (M) M->RequestAutosave();
}
S47J::FObj FS47TakenPrint::SaveState(const FState& S)
{
	if (!S.Taken()) return S47J::FObj();
	const S47J::FObj O = S47J::New();
	S47J::Set(O, TEXT("id"), S.Id);
	S47J::Set(O, TEXT("night"), S.Night);
	S47J::Set(O, TEXT("find"), S.FindNight);
	S47J::Set(O, TEXT("lay"), S.LayFrom);
	if (S.FoundNight > 0) S47J::Set(O, TEXT("found"), S.FoundNight);
	if (S.bReleased) S47J::Set(O, TEXT("released"), true);
	return O;
}
FS47TakenPrint::FState FS47TakenPrint::ReadState(const S47J::FObj& O)
{
	FState S;
	if (!O.IsValid()) return S;
	S.Id = S47J::Str(O, TEXT("id")).Left(64);
	S.Night = FMath::Clamp(S47J::Int(O, TEXT("night")), 0, 1000);
	S.FindNight = FMath::Clamp(S47J::Int(O, TEXT("find")), 0, 1000);
	S.LayFrom = S47J::Num(O, TEXT("lay"), -1);
	if (!FMath::IsFinite(S.LayFrom)) S.LayFrom = -1;
	S.FoundNight = FMath::Clamp(S47J::Int(O, TEXT("found")), 0, 1000);
	S.bReleased = S47J::Bool(O, TEXT("released"), false) && S.FoundNight > 0;
	return S;
}

// ---------- the game ----------

FS47TakenPrint* FS47TakenPrint::Of(US47Main* M)
{
	FS47DarkroomWall* W = M && M->Freeform && M->Freeform->Darkroom ? M->Freeform->Darkroom->Wall() : nullptr;
	return W ? W->Taken() : nullptr;
}
void FS47TakenPrint::StepFor(US47Main* M, double Dt)
{
	if (FS47TakenPrint* T = Of(M)) T->Step(Dt);
}
void FS47TakenPrint::Begin(const S47J::FObj& Saved)
{
	St = ReadState(Saved);
	AwaySince = -1;
	bShown = false;
	Show(false);
}
void FS47TakenPrint::Stop()
{
	AwaySince = -1;
	if (IsEngineExitRequested() || IsGarbageCollecting()) return;
	Show(false);
}
TArray<FS47TakenPrint::FCand> FS47TakenPrint::Candidates() const
{
	TArray<FCand> Out;
	if (!Wall || !M || !M->Night || !M->Night->Album) return Out;
	const TArray<FS47AlbumShot>& Shots = M->Night->Album->Shots();
	for (const FS47DarkroomWall::FPin& P : Wall->Pins())
	{
		if (FS47DarkroomWall::IsPoster(P.Id) || !Wall->ShownPin(P)) continue; // (REVIEW: only one the player can see is up)
		const FS47AlbumShot* S = Shots.FindByPredicate([&P](const FS47AlbumShot& X) { return X.Id == P.Id; });
		if (!S || !S->IsDeveloped()) continue; // (only the player's own prints, as the album has them)
		FCand C; C.Id = P.Id; C.bSeen = !S->GazeSeen.IsEmpty(); C.bLab = Wall->PinInLab(P);
		Out.Add(C);
	}
	return Out;
}
bool FS47TakenPrint::SaroSceneTonight(int32 Night) const
{
	const S47Dread30::FLedger& L = S47Dread30::Live();
	for (const S47Dread30::FDone& D : L.Done) if (D.Night == Night && IsSaroBeat(D.Beat)) return true;
	for (const S47Dread30::FDone& D : L.Holds) if (D.Night == Night && IsSaroBeat(D.Beat)) return true;
	return false;
}
void FS47TakenPrint::Step(double /*Dt*/)
{
	if (!M || !Wall || !M->IsFreeform() || !M->Freeform || !M->Freeform->Active()) return;
	if (!On()) { if (bShown) Show(false); return; }
	const double Clock = M->Freeform->Clock();
	// Out of the building since when (not saved: a Continue starts at SARO)
	if (S47SaroSave::InStation(M) || AwaySince < 0 || Clock < AwaySince) AwaySince = Clock;
	if (!St.Taken())
	{
		const int32 Night = FS47FreeformSession::NightOf(Clock);
		const double Hour = FS47Happenings::NightHour(Clock);
		// (cheap gates first: the candidates and the ledger are looked at only inside the window)
		if (Night >= FirstNight && Night <= LastNight && Hour >= FromHour && Hour < UntilHour && (Clock - AwaySince) / 60. >= AwayMinutes)
		{
			const int32 TakenOn = M->Freeform->Aftermath ? M->Freeform->Aftermath->TakenOn() : 0;
			if (Due(true, false, Candidates().Num() > 0, Night, Hour, (Clock - AwaySince) / 60., TakenOn, SaroSceneTonight(Night))) Take(false);
		}
		return;
	}
	if (!St.Away()) { Show(false); FailFrom = -1; return; }
	const bool bWant = Clock >= St.LayFrom;
	Show(bWant);
	// REVIEW-20261205: the safety release (ReleaseDue): it should lie there, the player is out on the land, and it has not shown
	const double Now = FPlatformTime::Seconds();
	if (bWant && !bShown && M->Web && M->Web->Area() == TEXT("road")) { if (FailFrom < 0) FailFrom = Now; }
	else FailFrom = -1;
	const int32 Night = FS47FreeformSession::NightOf(Clock);
	if (ReleaseDue(Night, St.FindNight, FailFrom < 0 ? 0. : Now - FailFrom))
		Release(FailFrom >= 0 && Now - FailFrom >= FailSecs ? TEXT("it could not be laid at the rock") : TEXT("not picked up in three nights"));
}
bool FS47TakenPrint::Take(bool bForced)
{
	if (St.Taken() || !Wall || !M || !M->Freeform) return false;
	const TArray<FCand> Cands = Candidates();
	const int32 I = Pick(Cands);
	if (!Cands.IsValidIndex(I) || !Wall->TakeOff(Cands[I].Id)) return false;
	const double Clock = M->Freeform->Clock();
	St.Id = Cands[I].Id;
	St.Night = FS47FreeformSession::NightOf(Clock);
	St.FindNight = bForced ? St.Night : FindNightFor(St.Night);
	St.LayFrom = bForced ? Clock : LayClock(St.FindNight);
	St.FoundNight = 0; St.bReleased = false;
	S47Dread30::Record(St.Night, LedgerBeat, 0); // REVIEW-20261205: the night's slot is spent (nothing with s47.dread.Ledger 0)
	UE_LOG(LogTemp, Display, TEXT("S47: print taken: %s off the %s wall (%s), laid at %s for night %d%s"), *St.Id, Cands[I].bLab ? TEXT("darkroom") : TEXT("SARO"),
		Cands[I].bSeen ? TEXT("seen back") : TEXT("plain back"), Place, St.FindNight, bForced ? TEXT(" (F10, now)") : TEXT(""));
	M->RequestAutosave();
	return true;
}
bool FS47TakenPrint::Force()
{
	if (!On() || St.Taken()) return false;
	return Take(true);
}
bool FS47TakenPrint::Lying() const
{
	return On() && St.Away() && St.LayFrom >= 0;
}
bool FS47TakenPrint::Build()
{
	if (Paper.IsValid() && Box.IsValid()) return true;
	if (!M || !IsValid(M->Web.Get()) || !IsValid(M->Inter)) return false;
	const int32 Root = M->Web->Handle(TpRoadRoot);
	if (Root < 0) return false;
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TpCube);
	UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TpBase);
	if (!Mesh || !Mat) return false;
	// The print: a sheet of paper, its back up. Drawn; no collision of its own.
	auto* C = NewObject<UStaticMeshComponent>(M->Web.Get(), MakeUniqueObjectName(M->Web.Get(), UStaticMeshComponent::StaticClass(), FName(TEXT("S47TakenPrint"))));
	C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(M->Web->GetRootComponent()); C->SetStaticMesh(Mesh); C->SetCastShadow(false);
	auto* Mi = UMaterialInstanceDynamic::Create(Mat, M->Web.Get());
	Mi->SetVectorParameterValue(TEXT("Color"), TpPaper); Mi->SetScalarParameterValue(TEXT("Roughness"), .6f); Mi->SetScalarParameterValue(TEXT("NativeLighting"), 1);
	Mi->SetVectorParameterValue(TEXT("Emissive"), FLinearColor(.12f, .115f, .105f)); // REVIEW: theatrical enough to be found in the lamp
	C->SetMaterial(0, Mi);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetHiddenInGame(true); C->RegisterComponent();
	M->Web->AdoptNode(C, Root, TEXT("S47TakenPrint"));
	// The use ray's box over it, never drawn (as the wall's pick boxes): a print flat in the sand is hard to aim at
	auto* B = NewObject<UStaticMeshComponent>(M->Web.Get(), MakeUniqueObjectName(M->Web.Get(), UStaticMeshComponent::StaticClass(), FName(TEXT("S47TakenPrintPick"))));
	B->SetMobility(EComponentMobility::Movable); B->SetupAttachment(M->Web->GetRootComponent()); B->SetStaticMesh(Mesh); B->SetCastShadow(false);
	B->SetCollisionEnabled(ECollisionEnabled::NoCollision); B->SetCollisionResponseToAllChannels(ECR_Ignore); B->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
	B->SetHiddenInGame(true); B->RegisterComponent();
	const FS47Obj O = M->Web->ObjAt(M->Web->AdoptNode(B, Root, TEXT("S47TakenPrint:pick")));
	B->SetHiddenInGame(true);
	Paper = C; Box = B;
	if (!bItem)
	{
		bItem = true;
		const TWeakPtr<uint8> Guard = Life;
		FS47Interactable It; It.Id = TpUseId; It.Object = O; It.Range = Reach;
		It.Label = [this, Guard] { return Guard.IsValid() && bShown ? FString(TEXT("A print, face down in the sand / pick it up")) : FString(); };
		It.Use = [this, Guard] { if (Guard.IsValid() && bShown) PickUp(); };
		It.Examine = [this, Guard] { return Guard.IsValid() && bShown ? FString(TEXT("Photographic paper, the back of a print. Nothing has walked here but you.")) : FString(); };
		M->Inter->Add(It);
	}
	if (O) M->Web->MarkUsable(O.I, TpUseId);
	return true;
}
bool FS47TakenPrint::PlaceIt()
{
	UStaticMeshComponent* C = Paper.Get(); UStaticMeshComponent* B = Box.Get();
	if (!C || !B || !M || !M->Freeform || !M->Freeform->Places) return false;
	FVector Rock; bool bSeated = false;
	if (!M->Freeform->Places->Stand(Place, Rock, bSeated)) return false;
	// Inside the ring (the stones at 4.2 m), RingOff from the pillar's middle on the side toward SARO (three-space 0, 0)
	FVector2D Toward(-Rock.X, -Rock.Z);
	Toward = Toward.IsNearlyZero() ? FVector2D(1, 0) : Toward.GetSafeNormal();
	FVector At(Rock.X + Toward.X * RingOff, Rock.Y, Rock.Z + Toward.Y * RingOff);
	// The sand's own height there (under the cap's rim: the ray starts below it)
	if (UWorld* W = M->Web->GetWorld())
	{
		FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(S47TakenPrint), true);
		if (M->Player) Q.AddIgnoredActor(M->Player);
		Q.AddIgnoredComponent(C); Q.AddIgnoredComponent(B);
		if (W->LineTraceSingleByChannel(Hit, S47Three::ToUE(At + FVector(0, 1.2, 0)), S47Three::ToUE(At - FVector(0, 1.5, 0)), ECC_Visibility, Q))
		{
			const double Y = S47Three::ToThree(Hit.ImpactPoint).Y;
			if (FMath::Abs(Y - Rock.Y) < .8) At.Y = Y;
		}
	}
	// Its long side a little off square (the same each time), tipped about ten degrees with one corner lifted off the sand (REVIEW-20261205:
	// larger than a print really is, 30 x 22 cm, so it reads in the lamp)
	const double Yaw = 23. + double(GetTypeHash(St.Id) % 40u);
	const FRotator R(7., Yaw, 7.);
	C->SetWorldLocationAndRotation(S47Three::ToUE(At + FVector(0, .032, 0)), R);
	C->SetWorldScale3D(FVector(.30, .22, .003));
	B->SetWorldLocationAndRotation(S47Three::ToUE(At + FVector(0, .1, 0)), R);
	B->SetWorldScale3D(FVector(.5, .4, .2));
	return true;
}
void FS47TakenPrint::Show(bool bOn)
{
	if (bOn)
	{
		// (placed when it comes, and again every few seconds while it lies there: the place may have been seated or moved since)
		const double Now = FPlatformTime::Seconds();
		if (bShown && Now - PlacedAt < 5.) return;
		if (!Build() || !PlaceIt()) bOn = false;
		else PlacedAt = Now;
	}
	if (bOn == bShown) return;
	bShown = bOn;
	if (UStaticMeshComponent* C = Paper.Get()) { C->SetHiddenInGame(!bOn); if (bOn) C->SetVisibility(true); }
	if (UStaticMeshComponent* B = Box.Get()) { B->SetHiddenInGame(true); B->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); }
	if (bOn) UE_LOG(LogTemp, Display, TEXT("S47: print taken: %s lies at %s (night %d)"), *St.Id, Place, St.FindNight);
}
void FS47TakenPrint::PickUp()
{
	if (!St.Away() || !M || !M->Freeform) return;
	St.FoundNight = FMath::Max(1, FS47FreeformSession::NightOf(M->Freeform->Clock()));
	FVector At = FVector::ZeroVector;
	if (const UStaticMeshComponent* C = Paper.Get()) At = S47Three::ToThree(C->GetComponentLocation());
	Show(false);
	const bool bInAlbum = M->Night && M->Night->Album && M->Night->Album->Shots().ContainsByPredicate([this](const FS47AlbumShot& S) { return S.Id == St.Id; });
	if (M->Audio) { FS47Sound S; S.At = At; S.Gain = .35f; S.Rate = .9f; M->Audio->Sfx(TEXT("paper0"), S); }
	if (M->UI) M->UI->Toast(bInAlbum ? TEXT("One of yours. The one from the wall. It goes back with the others.") : TEXT("One of yours. The one from the wall."), 4.f);
	UE_LOG(LogTemp, Display, TEXT("S47: print taken: found at %s, back in the album%s (night %d)"), Place, bInAlbum ? TEXT("") : TEXT(" (it had been thrown away from it)"), St.FoundNight);
	M->RequestAutosave();
}

// ---------- tests ----------

bool FS47TakenPrint::SelfTest(TArray<FString>& Lines)
{
	bool OK = true;
	auto Check = [&](bool Good, const FString& Message) { OK &= Good; Lines.Add(FString(Good ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("print taken: ") + Message); };
	Check(On(), TEXT("s47.dread.PrintTaken is 1 as shipped"));
	// the gates
	{
		const bool bBase = Due(true, false, true, 23, 25.5, 40, 0, false);
		const bool bNever = !Due(false, false, true, 23, 25.5, 40, 0, false) && !Due(true, true, true, 23, 25.5, 40, 0, false) && !Due(true, false, false, 23, 25.5, 40, 0, false);
		const bool bNights = !Due(true, false, true, 22, 25.5, 40, 0, false) && Due(true, false, true, 27, 25.5, 40, 0, false) && !Due(true, false, true, 28, 25.5, 40, 0, false);
		const bool bHours = !Due(true, false, true, 23, 24.9, 40, 0, false) && !Due(true, false, true, 23, 29.6, 40, 0, false) && Due(true, false, true, 23, 29.4, 40, 0, false);
		const bool bAway = !Due(true, false, true, 23, 25.5, 29.9, 0, false) && Due(true, false, true, 23, 25.5, 30, 0, false);
		const bool bTaking = !Due(true, false, true, 23, 25.5, 40, 23, false) && !Due(true, false, true, 23, 25.5, 40, 22, false) && Due(true, false, true, 23, 25.5, 40, 21, false);
		const bool bScene = !Due(true, false, true, 23, 25.5, 40, 0, true);
		Check(bBase && bNever, TEXT("night 23 at 01:30, 40 minutes away, a print up: taken; never with the switch off, a second time, or with no print on the wall"));
		Check(bNights && bHours, TEXT("only nights 23 to 27, 01:00 to 05:30"));
		Check(bAway, TEXT("only after 30 game minutes out of the SARO building"));
		Check(bTaking && bScene, TEXT("never the night of or after a taking, never with a SARO scene from the ledger the same night"));
		Check(IsSaroBeat(TEXT("NightOperator")) && IsSaroBeat(TEXT("EmptyChair")) && IsSaroBeat(TEXT("wrongcall")) && !IsSaroBeat(TEXT("Blink")) && !IsSaroBeat(TEXT("TruckPulse")),
			TEXT("the ledger's SARO scenes are the night operator, the empty chair, the lights, the lamps and the wrong call"));
	}
	// REVIEW-20261205: the safety release, and never the digits 47 on its back
	{
		Check(!ReleaseDue(24, 24, 0) && !ReleaseDue(26, 24, 0) && ReleaseDue(27, 24, 0) && !ReleaseDue(24, 24, FailSecs - .1) && ReleaseDue(24, 24, FailSecs) && !ReleaseDue(3, 0, 0),
			TEXT("given back quietly three nights after its find night, or when it should lie at the rock and has not shown for 30 s out on the land"));
		FState S; S.Id = TEXT("free2@2"); S.Night = 23; S.FindNight = 24; S.LayFrom = LayClock(24); S.FoundNight = 27; S.bReleased = true;
		const FState B = ReadState(S47J::Read(S47J::Write(SaveState(S))));
		Check(B.bReleased && !B.Away() && B.Taken() && !ReadState(S47J::Read(TEXT("{\"id\":\"x\",\"released\":true}"))).bReleased,
			TEXT("a release survives Continue and the print is no longer away (the album's PIN offered again)"));
		Check(!FoundLine(47).Contains(TEXT("47")) && FoundLine(47).Contains(TEXT("48")), TEXT("its back never says 47 (48, as the clocks)"));
	}
	// where and when it lies
	{
		Check(FindNightFor(23) == 24 && FindNightFor(24) == 28 && FindNightFor(25) == 28 && FindNightFor(27) == 28 && FindNightFor(22) == 23,
			TEXT("at the rock the next night, never 25, 26 or 27 (then 28): 23 gives 24, 24 gives 28"));
		const double L = LayClock(24);
		Check(FS47FreeformSession::NightOf(L) == 24 && FMath::IsNearlyEqual(FS47Happenings::NightHour(L), 22.) && FS47FreeformSession::NightOf(LayClock(24) - 1) == 24,
			TEXT("it lies there from 22:00 of its night"));
	}
	// which
	{
		TArray<FCand> C;
		auto Add = [&C](const TCHAR* Id, bool bSeen, bool bLab) { FCand X; X.Id = Id; X.bSeen = bSeen; X.bLab = bLab; C.Add(X); };
		Add(TEXT("free1@1"), false, true); Add(TEXT("free2@2"), true, false); Add(TEXT("free3@3"), false, true); Add(TEXT("free4@4"), false, false);
		const bool bSeen = Pick(C) == 1;
		C[1].bSeen = false;
		const bool bLab = Pick(C) == 2;
		C[0].bLab = C[2].bLab = false;
		const bool bNew = Pick(C) == 3;
		Add(TEXT("free5@5"), true, true); Add(TEXT("free6@6"), true, false);
		const bool bBoth = Pick(C) == 4;
		Check(bSeen && bLab && bNew && bBoth && Pick(TArray<FCand>()) == INDEX_NONE,
			TEXT("a print with SEEN on its back first, then one in the darkroom, then the newest; none without prints"));
	}
	// kept
	{
		FState S; S.Id = TEXT("free14@84211"); S.Night = 23; S.FindNight = 24; S.LayFrom = LayClock(24);
		const FState B = ReadState(S47J::Read(S47J::Write(SaveState(S))));
		Check(B.Id == S.Id && B.Night == 23 && B.FindNight == 24 && FMath::IsNearlyEqual(B.LayFrom, S.LayFrom) && B.Away() && B.FoundNight == 0
			&& !SaveState(FState()).IsValid() && !ReadState(S47J::FObj()).Taken(),
			TEXT("the taking survives Continue; nothing taken saves nothing; an older save has none"));
		S.FoundNight = 24;
		const FState F = ReadState(S47J::Read(S47J::Write(SaveState(S))));
		Check(F.Taken() && !F.Away() && F.FoundNight == 24 && FoundLine(24).Contains(TEXT("night 24")) && FoundLine(0).IsEmpty(),
			TEXT("picked up: no longer away, and its back says the night it was found"));
		bool bWords = true;
		for (const FString& T : { FoundLine(24), FString(TEXT("A print, face down in the sand / pick it up")), FString(TEXT("Photographic paper, the back of a print. Nothing has walked here but you.")),
			FString(TEXT("One of yours. The one from the wall. It goes back with the others.")) })
			for (const TCHAR* Bad : { TEXT("saucer"), TEXT("alien"), TEXT("ufo"), TEXT("dale"), TEXT("47") }) bWords &= !T.Contains(Bad);
		Check(bWords, TEXT("the player's words name nothing they must not"));
	}
	return OK;
}
