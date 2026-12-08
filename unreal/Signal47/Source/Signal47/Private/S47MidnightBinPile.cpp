#include "S47MidnightBinPile.h"
#include "S47MidnightGore.h"
#include "S47FxPass.h"
#include "S47Flow.h"
#include "S47Props.h"
#include "S47Soundscape.h"
#include "S47Json.h"
#include "S47Main.h"
#include "S47Moths.h"
#include "S47StationInsects.h"
#include "S47Three.h"
#include "S47Weather.h"
#include "S47Web.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MidnightBinPile, Log, All);

// BINPILE. See S47MidnightBinPile.h for what it does, its numbers and its hooks.
// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47MidnightBinPileLocal
{
	TAutoConsoleVariable<int32> CVarBinPile(TEXT("s47.caliche.BinPile"), 1,
		TEXT("Night Shift, Tom 8 Dec: 1 every body or skin thrown into the yard refuse container stays there as a liner bundle and they pile up ")
		TEXT("(the lid propped further open, limbs over the rim, the overflow against its side, blood down the side, flies); the heap is carried ")
		TEXT("on the timecard, the county truck empties it every third morning, an overflowing bin costs a fee and draws the eyes nearer. ")
		TEXT("0: the day's build, a thrown body is gone. Read at clock-in."));

	const TCHAR* const Sphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* const Cylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* const Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
	// The carried bundle's liner (S47MidnightGore::UseBody, S47MidnightTurn::UseShell) and the lit web material (Color, Roughness ...).
	const TCHAR* const Liner = TEXT("/Game/Free/Town/gas_station/Materials/M_TrashBag.M_TrashBag");
	const TCHAR* const Lit = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
	// S2's drip (Tools/fx/import_gore.py), the same asset S47MidnightGore drips the clerk's blood with.
	const TCHAR* const DripPath = TEXT("/Game/Signal47/FX/NS_S47_BloodDrip.NS_S47_BloodDrip");
	const TCHAR* const BlockId = TEXT("midnight:bin-pile");
	// The skin's liner tint (S47MidnightTurn::UseShell), a local's hand, a copy's, hair, a shoe, the flies.
	const FLinearColor SkinLiner(.42f, .30f, .26f), HandLocal(.50f, .34f, .27f), HandCopy(.30f, .40f, .27f), Hair(.035f, .022f, .015f),
		Shoe(.02f, .02f, .02f), FlyTint(.06f, .07f, .05f), DripColor(.22f, .008f, .006f);
	// The bin's frame (AtBin metres): the four places inside (two on the floor, two on top), then the stack at the west end on the ground.
	const FVector Slots[S47MidnightBinPile::BinHolds + S47MidnightBinPile::MaxBeside] = {
		{ .02, .37, -.37 }, { -.03, .37, .38 }, { .04, .71, -.35 }, { -.02, .73, .36 },
		{ -.20, .20, -1.10 }, { .22, .20, -1.12 }, { -.18, .20, -1.55 }, { .22, .21, -1.56 }, { .02, .55, -1.12 }, { .00, .56, -1.52 } };
	// The walk block for the stack (bin frame): x across, z along the bin past its west end.
	constexpr double BlockMinX = -.50, BlockMaxX = .47, BlockMinZ = -1.85, BlockMaxZ = -.80;
	// A bundle: a sack the size of the carried one (S47MidnightGore: .46 x .36 x .58), lying: long along the bin.
	constexpr double SackLong = 56., SackDeep = 42., SackHigh = 38.;
	enum ESet : int32 { Bag, SkinBag, HandL, HandC, ArmL, ArmC, HairS, ShoeS, SetCount };

	uint32 Hash(uint32 X)
	{
		X ^= X >> 16; X *= 0x7feb352dU; X ^= X >> 15; X *= 0x846ca68bU; X ^= X >> 16;
		return X;
	}
	double Unit(uint32 Seed, int32 I) { return double(Hash(Seed * 7919u + uint32(I) * 104729u + 31u) & 0xFFFFFF) / double(0x1000000); }
	// No printed count reads 47 (the house rule for player text).
	int32 Said(int32 N) { return FString::FromInt(N).Contains(TEXT("47")) ? N - 1 : N; }
	FString Money(int32 Cents) { return FString::Printf(TEXT("$%d.%02d"), Cents / 100, Cents % 100); }
	TCHAR KindChar(S47MidnightBinPile::EKind K)
	{
		switch (K)
		{
		case S47MidnightBinPile::EKind::Local: return TEXT('L');
		case S47MidnightBinPile::EKind::Copy: return TEXT('C');
		case S47MidnightBinPile::EKind::Skin: return TEXT('S');
		}
		return TEXT('L');
	}
	template<class T> T* Load(const TCHAR* Path) { return LoadObject<T>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet); }
}
namespace SBP = S47MidnightBinPileLocal;

// ---------- pure ----------

bool S47MidnightBinPile::On() { return SBP::CVarBinPile.GetValueOnGameThread() != 0; }

double S47MidnightBinPile::LidRest(int32 Count)
{
	if (Count <= 0) return 0.;
	if (Overflowing(Count)) return LidMost;
	return FMath::Min(Count * LidPerBundle, LidMost);
}

int32 S47MidnightBinPile::OverflowCents(int32 Count)
{
	return FMath::Min(OverflowMostCents, FMath::Max(0, Count - BinHolds) * OverflowCentsPerBundle);
}

FString S47MidnightBinPile::TruckLine(int32 Count)
{
	const int32 N = SBP::Said(Count);
	if (Count <= 0) return {};
	if (Count == 1) return TEXT("County refuse truck at six: one liner taken. The driver: \"Heavy.\"");
	if (Count < BinHolds) return FString::Printf(TEXT("County refuse truck at six: %d liners taken. The driver: \"Busy night.\""), N);
	if (Count == BinHolds) return FString::Printf(TEXT("County refuse truck at six: %d liners taken. The driver: \"Don't tell me. Sign here.\""), N);
	if (Count < 8) return FString::Printf(TEXT("County refuse truck at six: %d liners taken, the loose ones from the ground too. The driver: \"In the container. Not next to it.\""), N);
	return FString::Printf(TEXT("County refuse truck at six: %d liners taken, the loose ones from the ground too. The driver put on a second pair of gloves and said nothing."), N);
}

FString S47MidnightBinPile::ThrowLine(int32 CountAfter, EKind Kind, bool bLimbs)
{
	if (Kind == EKind::Skin)
	{
		if (CountAfter <= 1) return TEXT("The skin goes into the refuse container. The lid does not quite shut.");
		if (CountAfter <= BinHolds) return TEXT("The skin goes in on top of the rest. The lid settles on it.");
		return TEXT("The skin will not go in. It slides down onto the heap by the container.");
	}
	if (CountAfter <= 1) return TEXT("It goes into the refuse container. The lid does not quite shut.");
	if (CountAfter == 2) return TEXT("In with the other one. The lid stands open a hand's width.");
	if (CountAfter == LimbsFrom) return bLimbs ? TEXT("In it goes. An arm stays out over the rim. It stays there.") : TEXT("In it goes. The lid rides up on it.");
	if (CountAfter == BinHolds) return bLimbs ? TEXT("The container is full. The lid rests on a shoe.") : TEXT("The container is full. The lid rests on the heap.");
	if (CountAfter == BinHolds + 1) return TEXT("It will not go in. You lean it against the side of the container.");
	return TEXT("It will not go in. You lean it against the others by the container.");
}

S47MidnightBinPile::FCard& S47MidnightBinPile::Signed()
{
	static FCard Card;
	return Card;
}

void S47MidnightBinPile::ReadCard(const TSharedPtr<FJsonObject>& Card, FCard& Out)
{
	Out = FCard();
	const auto Field = S47J::Obj(Card, TEXT("binPile"));
	if (!Field.IsValid() || S47J::Int(Field, TEXT("version")) != 1) return;
	const int32 Count = S47J::Int(Field, TEXT("count"));
	if (Count < 0 || Count > 1000) return; // damaged: an empty bin
	FCard In;
	In.Count = Count;
	const FString Kinds = S47J::Str(Field, TEXT("kinds")).Left(KeepKinds);
	for (const TCHAR C : Kinds)
	{
		if (In.Kinds.Num() >= FMath::Min(Count, KeepKinds)) break;
		In.Kinds.Add(C == TEXT('C') ? EKind::Copy : C == TEXT('S') ? EKind::Skin : EKind::Local);
	}
	Out = MoveTemp(In);
}

void S47MidnightBinPile::WriteCard(const TSharedPtr<FJsonObject>& Card, const FCard& In)
{
	// Written only when something is in the bin, so a card from before it and an emptied bin read the same.
	if (!Card.IsValid() || In.IsDefault()) return;
	auto Field = S47J::New();
	S47J::Set(Field, TEXT("version"), 1);
	S47J::Set(Field, TEXT("count"), In.Count);
	FString Kinds;
	for (int32 I = 0; I < In.Kinds.Num() && I < KeepKinds; ++I) Kinds.AppendChar(SBP::KindChar(In.Kinds[I]));
	S47J::Set(Field, TEXT("kinds"), Kinds);
	S47J::Set(Card, TEXT("binPile"), Field);
}

S47MidnightBinPile::FCard S47MidnightBinPile::Morning(int32 InNight, const FCard& Tonight)
{
	return TruckMorning(InNight) ? FCard() : Tonight;
}

void S47MidnightBinPile::SelfTest(TFunctionRef<void(bool, const FString&)> Check)
{
	bool bRising = LidRest(0) == 0.;
	for (int32 N = 1; N <= BinHolds + 1; ++N) bRising &= LidRest(N) > LidRest(N - 1) && LidRest(N) <= LidMost;
	Check(bRising && LidRest(BinHolds + 1) == LidMost && LidRest(40) == LidMost && LidRest(-3) == 0.,
		TEXT("Caliche bin pile: the lid props further open with each bundle and sticks at its most once the bin overflows"));
	Check(InBin(3) == 3 && InBin(9) == BinHolds && Beside(BinHolds) == 0 && Beside(BinHolds + 1) == 1 && Beside(100) == MaxBeside
		&& !Limbs(LimbsFrom - 1) && Limbs(LimbsFrom) && !Overflowing(BinHolds) && Overflowing(BinHolds + 1),
		TEXT("Caliche bin pile: four inside, the rest beside; limbs over the rim from the third; overflow from the fifth"));
	Check(OverflowCents(0) == 0 && OverflowCents(BinHolds) == 0 && OverflowCents(BinHolds + 1) == OverflowCentsPerBundle
		&& OverflowCents(BinHolds + 3) == 3 * OverflowCentsPerBundle && OverflowCents(1000) == OverflowMostCents,
		TEXT("Caliche bin pile: the overflow charge is per liner outside the bin and capped"));
	Check(TonightCents(BinHolds + 1, 1) == OverflowCentsPerBundle && TonightCents(BinHolds + 3, 0) == 0 && TonightCents(BinHolds + 3, 1) == OverflowCentsPerBundle
		&& TonightCents(BinHolds + 2, 5) == 2 * OverflowCentsPerBundle && TonightCents(BinHolds, 4) == 0 && TonightCents(1000, 1000) == OverflowMostCents
		&& !ThrownOver(BinHolds + 3, 0) && ThrownOver(BinHolds + 1, 1) && !ThrownOver(BinHolds, 4),
		TEXT("Caliche bin pile (review 8 Dec): the overflow is charged once, for the liners that went over tonight; a carried heap costs nothing and draws no eyes"));
	Check(!TruckMorning(0) && !TruckMorning(1) && !TruckMorning(2) && TruckMorning(3) && !TruckMorning(4) && TruckMorning(6) && TruckMorning(12)
		&& AfterMorning(2, 5) == 5 && AfterMorning(3, 5) == 0 && NightsToTruck(1) == 2 && NightsToTruck(2) == 1 && NightsToTruck(3) == 0,
		TEXT("Caliche bin pile: the county truck empties the bin the morning after every third night, the heap carries over otherwise"));
	FCard Tonight; Tonight.Count = 6; Tonight.Kinds = { EKind::Local, EKind::Copy, EKind::Skin, EKind::Local, EKind::Copy, EKind::Local };
	auto Card = S47J::New();
	WriteCard(Card, Tonight);
	FCard Back;
	ReadCard(Card, Back);
	FCard Old;
	Old.Count = 9;
	ReadCard(S47J::New(), Old);
	auto Bad = S47J::New(), BadField = S47J::New();
	S47J::Set(BadField, TEXT("version"), 1); S47J::Set(BadField, TEXT("count"), -4); S47J::Set(Bad, TEXT("binPile"), BadField);
	FCard Damaged;
	ReadCard(Bad, Damaged);
	auto Empty = S47J::New();
	WriteCard(Empty, FCard());
	Check(Back.Count == 6 && Back.Kinds == Tonight.Kinds && Old.Count == 0 && Old.Kinds.IsEmpty() && Damaged.Count == 0 && !Empty->HasField(TEXT("binPile"))
		&& Morning(2, Tonight).Count == 6 && Morning(3, Tonight).Count == 0,
		TEXT("Caliche bin pile: the timecard round trip keeps the count and kinds; an older or damaged card reads as an empty bin; an empty bin writes nothing"));
	bool bWords = TruckLine(0).IsEmpty();
	const TCHAR* Banned[] = { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("alien"), TEXT("ufo"),
		TEXT("saucer"), TEXT("abduct"), TEXT("cable"), TEXT("thermos"), TEXT("47") };
	for (int32 N = 1; N <= 60; ++N)
		for (const FString& Line : { TruckLine(N), ThrowLine(N, EKind::Local), ThrowLine(N, EKind::Local, false), ThrowLine(N, EKind::Skin) })
			for (const TCHAR* Word : Banned) bWords &= !Line.IsEmpty() && !Line.Contains(Word, ESearchCase::IgnoreCase);
	Check(bWords, TEXT("Caliche bin pile: every truck and throw line is said, short, without the banned words or the digits"));
}

// ---------- the heap ----------

FS47MidnightBinPile::~FS47MidnightBinPile() { End(); }

FVector FS47MidnightBinPile::Ue(double X, double Y, double Z) const { return S47Three::ToUE(Ctx.AtBin(X, Y, Z)); }
FVector FS47MidnightBinPile::BinDirUE(double X, double Y, double Z) const { return (Ue(X, Y, Z) - Ue(0, 0, 0)).GetSafeNormal(); }

void FS47MidnightBinPile::Begin(FContext In, int32 InNight, const S47MidnightBinPile::FCard& Carried)
{
	End();
	if (!S47MidnightBinPile::On() || !In.M || !In.M->Web || !In.AtBin) return;
	Ctx = MoveTemp(In);
	bLive = true;
	Night = InNight; Thrown = 0; Seen = 0; bSaidPass = bVisitorSlowed = bMirror = false; Quiet = 0.;
	Card = Carried;
	Card.Count = FMath::Max(0, Card.Count);
	if (Card.Kinds.Num() > S47MidnightBinPile::KeepKinds) Card.Kinds.SetNum(S47MidnightBinPile::KeepKinds);
	Draw();
	UE_LOG(LogS47MidnightBinPile, Display, TEXT("S47 Midnight: bin pile night %d carried %d (in %d, beside %d), lid %.0f"),
		Night, Card.Count, DrawnIn, DrawnOut, LidRest());
}

void FS47MidnightBinPile::Clear()
{
	for (auto& S : Sets) if (S.IsValid()) S->ClearInstances();
	for (auto& K : MarksMade) if (K.IsValid()) K->DestroyComponent();
	MarksMade.Reset();
	DrawnIn = DrawnOut = DrawnLimbs = 0;
}

void FS47MidnightBinPile::End()
{
	Clear();
	for (auto& S : Sets) if (S.IsValid()) S->DestroyComponent();
	Sets.Reset();
	if (Flies.IsValid()) Flies->DestroyComponent();
	if (Drip.IsValid()) Drip->DestroyComponent();
	Flies.Reset(); Drip.Reset();
	if (bLive) SetBlock(false);
	bLive = false; Card = S47MidnightBinPile::FCard(); Thrown = Seen = 0; PassHold = 0.; bPassDone = bVisitorCopy = bPendingCopy = bVisitorSlowed = bSaidPass = bMirror = false;
}

void FS47MidnightBinPile::SetBlock(bool bOn)
{
	AS47Web* W = Ctx.M && Ctx.M->Web ? Ctx.M->Web.Get() : nullptr;
	if (!W) return;
	TArray<FS47Rect>& Road = W->CollidersMutable(TEXT("road"));
	Road.RemoveAll([](const FS47Rect& R) { return R.Id == SBP::BlockId; });
	if (!bOn) return;
	// AtBin(X, Y, Z) is web (Centre.X + Z, Centre.Y - X)
	FS47Rect R; R.Id = SBP::BlockId;
	R.MinX = Ctx.Centre.X + SBP::BlockMinZ; R.MaxX = Ctx.Centre.X + SBP::BlockMaxZ;
	R.MinZ = Ctx.Centre.Y - SBP::BlockMaxX; R.MaxZ = Ctx.Centre.Y - SBP::BlockMinX;
	const bool bNew = !Road.ContainsByPredicate([](const FS47Rect& Old) { return Old.Id == SBP::BlockId; });
	Road.Add(R);
	if (bNew && Ctx.Blocked) Ctx.Blocked(); // review 8 Dec: a copy watcher standing there steps to a free lurk spot
}

const TCHAR* FS47MidnightBinPile::BlockId() { return SBP::BlockId; }

FString FS47MidnightBinPile::KindsText() const
{
	FString Kinds;
	for (int32 I = 0; I < Card.Kinds.Num() && I < S47MidnightBinPile::KeepKinds; ++I) Kinds.AppendChar(SBP::KindChar(Card.Kinds[I]));
	return Kinds;
}

void FS47MidnightBinPile::Mirror(FContext In, int32 InCount, const FString& Kinds)
{
	// Co-op guest: the host's heap as it is now; drawn only when it changes. No blood (the guest's S2 is not live), no truck, no fee.
	const int32 Count = FMath::Clamp(InCount, 0, 1000);
	if (!S47MidnightBinPile::On()) return;
	if (bLive && bMirror && Card.Count == Count && KindsText() == Kinds.Left(S47MidnightBinPile::KeepKinds)) return;
	S47MidnightBinPile::FCard Seen1;
	Seen1.Count = Count;
	for (const TCHAR C : Kinds.Left(S47MidnightBinPile::KeepKinds))
		if (Seen1.Kinds.Num() < FMath::Min(Count, S47MidnightBinPile::KeepKinds)) Seen1.Kinds.Add(C == TEXT('C') ? EKind::Copy : C == TEXT('S') ? EKind::Skin : EKind::Local);
	if (!bLive || !bMirror) { In.Gore = nullptr; Begin(MoveTemp(In), 0, Seen1); bMirror = bLive; return; }
	Card = MoveTemp(Seen1);
	Draw();
}

#if !UE_BUILD_SHIPPING
bool FS47MidnightBinPile::BlockForTest() const
{
	if (!Ctx.M || !Ctx.M->Web) return false;
	for (const FS47Rect& R : Ctx.M->Web->Colliders()) if (R.Id == SBP::BlockId && R.bEnabled) return true;
	return false;
}
#endif

void FS47MidnightBinPile::Draw()
{
	AS47Web* W = Ctx.M && Ctx.M->Web ? Ctx.M->Web.Get() : nullptr;
	if (!bLive || !W) return;
	Clear();
	if (Sets.Num() != SBP::SetCount)
	{
		Sets.Reset();
		UStaticMesh* Ball = SBP::Load<UStaticMesh>(SBP::Sphere);
		UStaticMesh* Rod = SBP::Load<UStaticMesh>(SBP::Cylinder);
		UStaticMesh* Box = SBP::Load<UStaticMesh>(SBP::Cube);
		UMaterialInterface* LinerMat = SBP::Load<UMaterialInterface>(SBP::Liner);
		UMaterialInterface* LitMat = SBP::Load<UMaterialInterface>(SBP::Lit);
		auto LitMid = [&](const FLinearColor& Color, float Rough) -> UMaterialInterface*
		{
			if (!LitMat) return nullptr;
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(LitMat, W);
			if (!Mid) return LitMat;
			Mid->SetVectorParameterValue(TEXT("Color"), Color);
			Mid->SetScalarParameterValue(TEXT("Roughness"), Rough);
			Mid->SetScalarParameterValue(TEXT("Metalness"), 0.f);
			Mid->SetScalarParameterValue(TEXT("Specular"), .35f);
			return Mid;
		};
		UMaterialInterface* SkinLinerMat = LinerMat;
		if (LinerMat)
			if (UMaterialInstanceDynamic* Tinted = UMaterialInstanceDynamic::Create(LinerMat, W))
			{
				Tinted->SetVectorParameterValue(TEXT("TextureTint"), SBP::SkinLiner);
				SkinLinerMat = Tinted;
			}
		struct FMake { UStaticMesh* Mesh; UMaterialInterface* Mat; };
		const FMake Make[SBP::SetCount] = {
			{ Ball, LinerMat }, { Ball, SkinLinerMat }, { Ball, LitMid(SBP::HandLocal, .6f) }, { Ball, LitMid(SBP::HandCopy, .5f) },
			{ Rod, LitMid(SBP::HandLocal, .6f) }, { Rod, LitMid(SBP::HandCopy, .5f) }, { Ball, LitMid(SBP::Hair, .9f) }, { Box, LitMid(SBP::Shoe, .4f) } };
		for (const FMake& One : Make)
		{
			UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(W);
			W->AddInstanceComponent(C);
			C->SetMobility(EComponentMobility::Movable);
			C->SetupAttachment(W->GetRootComponent());
			if (One.Mesh) C->SetStaticMesh(One.Mesh);
			if (One.Mat) C->SetMaterial(0, One.Mat);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
			C->RegisterComponent();
			Sets.Add(C);
		}
	}
	auto Put = [&](int32 Set, const FTransform& T) { if (Sets.IsValidIndex(Set) && Sets[Set].IsValid()) Sets[Set]->AddInstance(T, true); };
	const FVector Along = BinDirUE(0, 0, 1), Across = BinDirUE(1, 0, 0), Up = FVector::UpVector;
	const FRotator Lying = FRotationMatrix::MakeFromXZ(Along, Up).Rotator();
	// A limb (cylinder) between two points of the bin's frame, Thick cm across, and the hand at its far end.
	auto Rod = [&](int32 Set, const FVector& A, const FVector& B, double Thick)
	{
		const FVector P = Ue(A.X, A.Y, A.Z), Q = Ue(B.X, B.Y, B.Z);
		const FVector D = Q - P;
		Put(Set, FTransform(FRotationMatrix::MakeFromZ(D.GetSafeNormal()).Rotator(), (P + Q) * .5, FVector(Thick / 100., Thick / 100., D.Size() / 100.)));
	};
	const int32 Count = Card.Count;
	const int32 InBin = S47MidnightBinPile::InBin(Count), Beside = S47MidnightBinPile::Beside(Count);
	const int32 Drawn = InBin + Beside;
	auto KindOf = [&](int32 I) { return Card.Kinds.IsValidIndex(I) ? Card.Kinds[I] : EKind::Local; };
	for (int32 I = 0; I < Drawn; ++I)
	{
		const int32 SlotIndex = I < InBin ? I : S47MidnightBinPile::BinHolds + (I - InBin);
		const FVector& Slot = SBP::Slots[SlotIndex];
		const uint32 Seed = uint32(I) * 2654435761u + 977u;
		const EKind Kind = KindOf(I);
		const double K = .88 + .26 * SBP::Unit(Seed, 1);
		const FRotator Jitter((SBP::Unit(Seed, 2) - .5) * 16., (SBP::Unit(Seed, 3) - .5) * 50., (SBP::Unit(Seed, 4) - .5) * 20.);
		const FQuat Q = FQuat(Jitter) * FQuat(Lying);
		const FVector At = Ue(Slot.X, Slot.Y, Slot.Z);
		const FVector Size(SBP::SackLong * K, SBP::SackDeep * K * (.92 + .16 * SBP::Unit(Seed, 5)), SBP::SackHigh * K);
		Put(Kind == EKind::Skin ? SBP::SkinBag : SBP::Bag, FTransform(Q, At, Size / 100.));
		// what shows of the body at one end of its liner: a copy's green hand always; a local's hand or hair; a skin nothing more
		const double End = (SBP::Unit(Seed, 6) < .5 ? -1. : 1.) * Size.X * .44;
		const FVector Tip = At + Q.GetAxisX() * End + Q.GetAxisZ() * Size.Z * .18;
		if (Kind == EKind::Copy || (Kind == EKind::Local && SBP::Unit(Seed, 7) < .55))
			Put(Kind == EKind::Copy ? SBP::HandC : SBP::HandL, FTransform(Q, Tip, FVector(.12, .06, .10)));
		else if (Kind == EKind::Local)
			Put(SBP::HairS, FTransform(Q, Tip + Q.GetAxisZ() * 3., FVector(.15, .14, .08)));
	}
	// Limbs over the front rim from the third: an arm from the third bundle (its hand's colour is that bundle's), a shoe from the fourth.
	// Review 8 Dec: a skin has no arm or shoe; the next body bundle in the bin gives them, and none shows while only skins are there.
	auto BodyFrom = [&](int32 First, int32 Last, int32 Skip)
	{
		for (int32 I = First; I < Last; ++I) if (I != Skip && KindOf(I) != EKind::Skin) return I;
		return int32(INDEX_NONE);
	};
	const int32 ArmFrom = S47MidnightBinPile::Limbs(Count) ? BodyFrom(S47MidnightBinPile::LimbsFrom - 1, InBin, INDEX_NONE) : INDEX_NONE;
	if (ArmFrom != INDEX_NONE)
	{
		const bool bCopyArm = KindOf(ArmFrom) == EKind::Copy;
		const int32 Arm = bCopyArm ? SBP::ArmC : SBP::ArmL, Hand = bCopyArm ? SBP::HandC : SBP::HandL;
		const FVector Shoulder(.15, .82, -.33), Elbow(.52, .97, -.32), Wrist(.61, .62, -.30);
		Rod(Arm, Shoulder, Elbow, 8.);
		Rod(Arm, Elbow, Wrist, 7.);
		Put(Hand, FTransform(FRotationMatrix::MakeFromZ(Up).Rotator(), Ue(Wrist.X + .01, Wrist.Y - .07, Wrist.Z), FVector(.06, .11, .13)));
		++DrawnLimbs;
		const int32 ShoeFrom = Count >= S47MidnightBinPile::ShoeFrom ? BodyFrom(S47MidnightBinPile::ShoeFrom - 1, InBin, ArmFrom) : INDEX_NONE;
		if (ShoeFrom != INDEX_NONE)
		{
			const FVector Knee(.20, .90, .38), Ankle(.55, .97, .40);
			Rod(KindOf(ShoeFrom) == EKind::Copy ? SBP::ArmC : SBP::ArmL, Knee, Ankle, 9.);
			Put(SBP::ShoeS, FTransform(FRotationMatrix::MakeFromXZ(Along, Up).Rotator() + FRotator(-25, 0, 0), Ue(.62, .93, .40), FVector(.11, .28, .11)));
			++DrawnLimbs;
		}
		// the heap beside the bin: a leg out of it on the ground toward the forecourt from the second leaned bundle
		const int32 LegFrom = Beside >= 2 ? BodyFrom(InBin, InBin + Beside, INDEX_NONE) : INDEX_NONE;
		if (LegFrom != INDEX_NONE)
		{
			Rod(KindOf(LegFrom) == EKind::Copy ? SBP::ArmC : SBP::ArmL, FVector(.30, .15, -1.12), FVector(.72, .08, -1.05), 9.);
			Put(SBP::ShoeS, FTransform(FRotationMatrix::MakeFromXZ(Across, Up).Rotator(), Ue(.80, .07, -1.04), FVector(.28, .11, .11)));
			++DrawnLimbs;
		}
	}
	DrawnIn = InBin; DrawnOut = Beside;
	SetBlock(Beside > 0);

	// Blood: a streak down the front per bundle (the oldest dried), a pool under the front that grows, one under the leaned stack.
	if (Ctx.Gore && Count > 0)
	{
		const FVector Front = BinDirUE(1, 0, 0);
		const int32 Streaks = FMath::Min(Count, S47MidnightBinPile::MaxStreaks);
		const int32 Old = FMath::Max(0, Count - Thrown);
		for (int32 I = 0; I < Streaks; ++I)
		{
			const uint32 Seed = uint32(I) * 40503u + 7u;
			const double Z = -.62 + 1.24 * (I + .5) / S47MidnightBinPile::MaxStreaks + (SBP::Unit(Seed, 1) - .5) * .12;
			const double H = 40. + 22. * SBP::Unit(Seed, 2);
			const FVector2D Size(9. + 7. * SBP::Unit(Seed, 3), H);
			if (USceneComponent* Mark = Ctx.Gore->LooseMark(Ue(.475, .90 - H * .005, Z), Front, Size, KindOf(I) == EKind::Copy, I < Old ? 1. : 0., Seed, 0.))
				MarksMade.Add(Mark);
		}
		const double Pool = FMath::Min(S47MidnightBinPile::PoolCmFirst + S47MidnightBinPile::PoolCmPerBundle * (InBin - 1), S47MidnightBinPile::PoolCmMost);
		if (USceneComponent* Mark = Ctx.Gore->LooseMark(Ue(.70, 0., -.15), Up, FVector2D(Pool, Pool * .8), false, Thrown > 0 ? 0. : 1., 911u + uint32(Count), 360. * SBP::Unit(uint32(Count), 9)))
			MarksMade.Add(Mark);
		if (Beside > 0)
		{
			const double Under = FMath::Min(60. + 22. * Beside, S47MidnightBinPile::PoolCmMost);
			if (USceneComponent* Mark = Ctx.Gore->LooseMark(Ue(.15, 0., -1.30), Up, FVector2D(Under, Under), false, 0., 313u + uint32(Beside), 40.))
				MarksMade.Add(Mark);
		}
	}

	// The flies: the one swarm (S47Moths) over the heap, its box widened over the leaned stack.
	if (Count > 0 && !Flies.IsValid())
		Flies = S47Moths::Attach(W, W->GetRootComponent(), Ue(0, 1.25, -.2), FVector(95., 60., 70.), TEXT("S47BinPileFlies"));
	if (UNiagaraComponent* C = Flies.Get())
	{
		const double Stretch = Beside > 0 ? .55 : 0.;
		C->SetWorldLocation(Ue(0, 1.25, -.2 - Stretch));
		C->SetVariableVec3(TEXT("User.Extent"), FVector(95. + Stretch * 100., 60., Beside > 0 ? 115. : 70.));
		if (Count <= 0 && C->IsActive()) C->DeactivateImmediate();
	}
	// S2's drip off the front rim under the arm from the third, down to the ground.
	if (DrawnLimbs > 0 && !Drip.IsValid() && S47FxPass::Has(SBP::DripPath))
		Drip = S47FxPass::Make(W, W->GetRootComponent(), SBP::DripPath, TEXT("S47BinPileDrip"));
	if (UNiagaraComponent* C = Drip.Get())
	{
		if (DrawnLimbs > 0)
		{
			C->SetWorldLocation(Ue(.62, .55, -.30));
			C->SetVariableFloat(TEXT("User.Rate"), float(FMath::Min(S47MidnightBinPile::DripRateFirst + S47MidnightBinPile::DripRatePerBundle * (Count - S47MidnightBinPile::LimbsFrom), S47MidnightBinPile::DripRateMost)));
			C->SetVariableFloat(TEXT("User.FloorZ"), -55.f);
			C->SetVariableLinearColor(TEXT("User.Color"), SBP::DripColor);
			if (!C->IsActive()) C->Activate(true);
		}
		else if (C->IsActive()) C->Deactivate();
	}
}

bool FS47MidnightBinPile::Add(EKind Kind)
{
	if (!bLive) return false;
	++Card.Count; ++Thrown;
	if (Card.Kinds.Num() < S47MidnightBinPile::KeepKinds) Card.Kinds.Add(Kind);
	Draw();
	if (Ctx.Say) Ctx.Say(S47MidnightBinPile::ThrowLine(Card.Count, Kind, DrawnLimbs > 0));
	UE_LOG(LogS47MidnightBinPile, Display, TEXT("S47 Midnight: bin pile %s in, %d now (in %d, beside %d, limbs %d), lid %.0f, tonight %d"),
		Kind == EKind::Skin ? TEXT("skin") : Kind == EKind::Copy ? TEXT("copy") : TEXT("local"), Card.Count, DrawnIn, DrawnOut, DrawnLimbs, LidRest(), Thrown);
	return true;
}

void FS47MidnightBinPile::Step(double Dt)
{
	if (!bLive || Card.Count <= 0) return;
	if (UNiagaraComponent* C = Flies.Get())
	{
		// Review 8 Dec: the canopy swarm's rule (FS47StationInsects::Step): the tubes' light, the hush (eased as there), the Low tier
		FS47StationInsects::FIn In;
		const S47Weather::FLive& Live = S47Weather::Live();
		if (Live.bOn) { In.Wind = Live.Wind; In.Rain = Live.Rain; In.Dust = Live.Dust; }
		const bool bHush = Ctx.M && Ctx.M->Soundscape && Ctx.M->Soundscape->Hushed();
		if (FMath::IsFinite(Dt) && Dt > 0) Quiet = bHush ? FMath::Min(1., Quiet + Dt / 1.5) : FMath::Max(0., Quiet - Dt / 10.);
		In.Quiet = Quiet;
		In.Lit = FMath::Max(0.f, AS47Props::LitLevel(TEXT("gasCanopyTubes")));
		In.bLow = Ctx.M && Ctx.M->Flow && (Ctx.M->Flow->Quality == TEXT("low") || Ctx.M->Flow->Graphics.Effects == 0);
		S47Moths::Drive(C, In, FMath::Min(S47MidnightBinPile::FlyPerBundle * Card.Count, S47MidnightBinPile::FlyShareMost));
		C->SetVariableLinearColor(TEXT("User.Tint"), SBP::FlyTint * float(FMath::Clamp(In.Lit, 0., 1.))); // flies, not moths: dark
		if (!C->IsActive()) C->Activate(true);
	}
}

bool FS47MidnightBinPile::HoldPast(double Dt, const FVector2D& At, bool bEntering, double& Yaw)
{
	if (!bLive || DrawnLimbs <= 0) { PassHold = 0.; return false; }
	if (PassHold > 0.)
	{
		PassHold -= Dt;
		const double ToBin = FMath::RadiansToDegrees(FMath::Atan2(Ctx.Centre.Y - At.Y, Ctx.Centre.X - At.X));
		const double ToDoor = FMath::RadiansToDegrees(FMath::Atan2(Ctx.DoorOutside.Y - At.Y, Ctx.DoorOutside.X - At.X));
		const double T = S47MidnightBinPile::PassHoldSeconds - PassHold;
		Yaw = FMath::FixedTurn(Yaw, T > .3 && PassHold > .6 ? ToBin : ToDoor, 180. * Dt);
		if (PassHold <= 0.) { PassHold = 0.; bPassDone = true; return false; }
		return true;
	}
	if (bVisitorCopy || bPassDone || !bEntering) return false;
	if (FVector2D::Distance(At, Ctx.DoorOutside) >= FVector2D::Distance(At, Ctx.DoorInside)) return false; // already in
	if (FVector2D::Distance(At, Ctx.Centre) > S47MidnightBinPile::PassSight) return false;
	PassHold = S47MidnightBinPile::PassHoldSeconds; ++Seen; bVisitorSlowed = true;
	// review 8 Dec: said once a night
	if (Ctx.Say && !bSaidPass) Ctx.Say(TEXT("The customer slows by the refuse container, looks at what hangs over the rim, and comes in anyway."));
	bSaidPass = true;
	UE_LOG(LogS47MidnightBinPile, Display, TEXT("S47 Midnight: bin pile local slows at the limbs over the rim at %.2f,%.2f, %.1f m from the bin, seen %d"),
		At.X, At.Y, FVector2D::Distance(At, Ctx.Centre), Seen);
	return true;
}

FString FS47MidnightBinPile::ReportLine() const
{
	if (!bLive || bMirror || (Card.Count <= 0 && Thrown <= 0)) return {};
	FString Line;
	if (S47MidnightBinPile::TruckMorning(Night)) Line = S47MidnightBinPile::TruckLine(Card.Count);
	else
	{
		const int32 In = S47MidnightBinPile::InBin(Card.Count), Out = FMath::Max(0, Card.Count - S47MidnightBinPile::BinHolds);
		Line = FString::Printf(TEXT("Refuse container: %d %s in it"), SBP::Said(In), In == 1 ? TEXT("liner") : TEXT("liners"));
		if (Out > 0) Line += FString::Printf(TEXT(" and %d against the side"), SBP::Said(Out));
		Line += S47MidnightBinPile::NightsToTruck(Night) <= 1 ? TEXT(". The county truck comes after the next shift.") : TEXT(". The county truck comes after two more shifts.");
	}
	if (const int32 Fee = FeeCents(); Fee > 0) Line += FString::Printf(TEXT(" Overflow charge %s from county sanitation for liners outside the container."), *SBP::Money(Fee));
	if (Seen > 0) Line += FString::Printf(TEXT(" %d %s slowed by it on the way in."), SBP::Said(Seen), Seen == 1 ? TEXT("regular") : TEXT("regulars"));
	return Line;
}

#if !UE_BUILD_SHIPPING
int32 FS47MidnightBinPile::ProbeForTest(const FProbe& P, FString& Line)
{
	using namespace S47MidnightBinPile;
	const double Now = FPlatformTime::Seconds();
	if (!bLive) { Line = TEXT("the bin pile is not live (s47.caliche.BinPile 0 or no yard bin)"); return -1; }
	if (ProbeStep == 0)
	{
		// the gore route's own throw is the first
		if (Card.Count != 1 || DrawnIn != 1) { Line = FString::Printf(TEXT("after the first throw the bin holds %d (drawn %d), not 1"), Card.Count, DrawnIn); return -1; }
		ProbeThrown = 1; ProbeStep = 1; ProbeSince = Now; ProbeLastLid = 0.;
		return 0;
	}
	const bool bPressReady = Now - ProbeUsedAt >= .45;
	switch (ProbeStep)
	{
	case 1: // the lid settles at the rest for the count
		if (P.LidAngle() < S47MidnightBinPile::LidRest(Card.Count) - 1.) { if (Now - ProbeSince > 4.) { Line = FString::Printf(TEXT("lid %.1f, rest %.1f for %d"), P.LidAngle(), S47MidnightBinPile::LidRest(Card.Count), Card.Count); return -1; } return 0; }
		if (P.LidAngle() <= ProbeLastLid + .5) { Line = FString::Printf(TEXT("the lid did not open further with bundle %d (%.1f after %.1f)"), Card.Count, P.LidAngle(), ProbeLastLid); return -1; }
		if (Card.Count == 1) ProbeFirstLid = P.LidAngle();
		ProbeLastLid = P.LidAngle();
		if (Card.Count >= LimbsFrom && DrawnLimbs < 1) { Line = FString::Printf(TEXT("%d bundles and no limb over the rim"), Card.Count); return -1; }
		if (Card.Count < LimbsFrom && DrawnLimbs > 0) { Line = FString::Printf(TEXT("a limb over the rim at only %d"), Card.Count); return -1; }
		if (Card.Count >= BinHolds + 1) { ProbeStep = 5; ProbeSince = Now; return 0; }
		P.LayBody(Card.Count % 2 == 1);
		P.StandAndAim(P.TillStand, P.TillAim);
		ProbeStep = 2; ProbeSince = Now;
		return 0;
	case 2: // roll it up
	{
		const FString Said = P.Prompt();
		if ((Said != TEXT("Roll up the body") && Said != TEXT("Pick up the rolled body")) || !bPressReady)
		{ if (Now - ProbeSince > 4.) { Line = FString::Printf(TEXT("no roll-up prompt for body %d: '%s'"), ProbeThrown + 1, *Said); return -1; } return 0; }
		if (!P.Use()) { Line = TEXT("the body did not come up"); return -1; }
		ProbeUsedAt = Now;
		P.StandAndAim(P.BinStand, P.BinAim);
		ProbeStep = 3; ProbeSince = Now;
		return 0;
	}
	case 3: // throw it in
	{
		const FString Said = P.Prompt();
		if (Said != TEXT("Throw the body into the refuse container") || !bPressReady)
		{ if (Now - ProbeSince > 5.) { Line = FString::Printf(TEXT("no throw prompt for body %d: '%s'"), ProbeThrown + 1, *Said); return -1; } return 0; }
		const int32 Before = Card.Count;
		if (!P.Use() || Card.Count != Before + 1) { Line = FString::Printf(TEXT("the throw did not add to the heap (%d after %d)"), Card.Count, Before); return -1; }
		ProbeUsedAt = Now; ++ProbeThrown;
		if (DrawnIn != InBin(Card.Count) || DrawnOut != Beside(Card.Count))
		{ Line = FString::Printf(TEXT("%d thrown: drawn %d in and %d beside"), Card.Count, DrawnIn, DrawnOut); return -1; }
		UE_LOG(LogS47MidnightBinPile, Display, TEXT("S47 Midnight: bin pile route throw %d: in %d beside %d limbs %d block %d"), Card.Count, DrawnIn, DrawnOut, DrawnLimbs, BlockForTest());
		ProbeStep = 1; ProbeSince = Now;
		return 0;
	}
	case 5: // five thrown: the overflow, the block, the fee; then the card, the next night and the truck
	{
		if (!Overflowing(Card.Count) || DrawnOut != 1 || !BlockForTest() || FeeCents() != OverflowCentsPerBundle || !DrawsWatcher() || !ReportLine().Contains(TEXT("Overflow charge")))
		{ Line = FString::Printf(TEXT("five thrown: overflow %d beside %d block %d fee %d line '%s'"), Overflowing(Card.Count), DrawnOut, BlockForTest(), FeeCents(), *ReportLine()); return -1; }
		const int32 FeeTonight = FeeCents();
		const double LidAtFive = P.LidAngle();
		const FString Tonight = ReportLine();
		// the card as the signature writes it (night 1: no truck), read back as the next night's clock-in would
		const FCard Signed1 = SignedCard();
		auto Json = S47J::New();
		WriteCard(Json, Signed1);
		FCard Carried;
		ReadCard(Json, Carried);
		if (Night != 1 || Carried.Count != Card.Count || Carried.Kinds.Num() != Card.Kinds.Num())
		{ Line = FString::Printf(TEXT("the card did not carry the heap: night %d, %d of %d"), Night, Carried.Count, Card.Count); return -1; }
		const FContext Keep = Ctx;
		Begin(Keep, 2, Carried);
		if (Count() != 5 || DrawnIn != BinHolds || DrawnOut != 1 || !BlockForTest() || LidRest() != LidMost || Tonight.IsEmpty() || FeeCents() != 0 || DrawsWatcher())
		{ Line = FString::Printf(TEXT("night 2 did not show the carried heap (or charged it again): %d, in %d, beside %d, block %d, fee %d, eyes %d"), Count(), DrawnIn, DrawnOut, BlockForTest(), FeeCents(), DrawsWatcher()); return -1; }
		// night 3 closes on a truck morning: the line, the empty card and an empty bin on night 4
		Begin(Keep, 3, SignedCard());
		const FString Truck = ReportLine();
		const FCard After = SignedCard();
		if (!Truck.StartsWith(TEXT("County refuse truck")) || After.Count != 0)
		{ Line = FString::Printf(TEXT("the truck morning after night 3: '%s', card %d"), *Truck, After.Count); return -1; }
		Begin(Keep, 4, After);
		if (Count() != 0 || DrawnIn != 0 || DrawnOut != 0 || BlockForTest() || LidRest() != 0.)
		{ Line = FString::Printf(TEXT("night 4 after the truck: %d, in %d, beside %d, block %d"), Count(), DrawnIn, DrawnOut, BlockForTest()); return -1; }
		Line = FString::Printf(TEXT("5 thrown at the bin, lid %.0f after the first and %.0f at five, limbs from %d, the fifth beside (walk block), overflow charge %d cents; ")
			TEXT("night 2 carried 5 from the card; the truck after night 3: '%s'; night 4 an empty bin. Tonight's line: '%s'"),
			ProbeFirstLid, LidAtFive, LimbsFrom, FeeTonight, *Truck, *Tonight);
		ProbeStep = 6;
		return 1;
	}
	default: Line = TEXT("the route is over"); return -1;
	}
}
#endif
