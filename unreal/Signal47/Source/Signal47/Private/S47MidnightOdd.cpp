// S3 ODD VISITORS (round 3, 8 Dec 2026): see S47MidnightOdd.h.
#include "S47MidnightOdd.h"
#include "S47Audio.h"
#include "S47Json.h"
#include "S47Main.h"
#include "S47Media.h"
#include "S47MidnightStation.h"
#include "S47MidnightTraffic.h"
#include "S47MidnightTurn.h"
#include "S47MidnightWatch.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MidnightOdd, Log, All);

namespace S47MidnightOddLocal
{
	TAutoConsoleVariable<int32> CVarOddVisitors(TEXT("s47.caliche.OddVisitors"), 1,
		TEXT("S3 (round 3, 8 Dec): 1 at most one odd visitor a night from night 3, each at most twice in the contract, never a hunter or a copy: ")
		TEXT("the small one in the flowered shirt who wants water for a too-new ten-dollar bill (sell it: cash, an audit note and a tin pin on the ")
		TEXT("counter for good; refuse: a complaint), the singer in the white suit whose pink convertible fills up at a pump (while he sings nothing ")
		TEXT("scary starts and the hunt's warning holds; a $5 tip under the nozzle), and the big hairy one in the rear yard on the rear-door camera ")
		TEXT("who knocks the refuse container open (three torn bags to pick up) and goes when shot at (the next local walks out). 0 as D321 (none)."));
	uint32 Mix(uint32 V) { V ^= V >> 16; V *= 0x7feb352du; V ^= V >> 15; V *= 0x846ca68bu; return V ^ (V >> 16); }
	bool Exists(const TCHAR* Path) { return Path && *Path && FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path))); }
	template<class T> T* Load(const TCHAR* Path) { return Exists(Path) ? LoadObject<T>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr; }
	template<class T> T* Component(AS47Web* W)
	{
		T* C = NewObject<T>(W);
		W->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(W->GetRootComponent());
		C->RegisterComponent();
		return C;
	}
	int32 Slot(S47MidnightOdd::EGuest Guest) { return FMath::Clamp(int32(Guest) - 1, 0, S47MidnightOdd::GuestCount - 1); }
	const TCHAR* const Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const Sphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* const Cylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* const Bottle = TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_Bottle01.SM_Bottle01");
	const TCHAR* const Paper = TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper.M_ArchiveProps_Paper");
	const TCHAR* const Brass = TEXT("/Game/Free/Town/gas_station/Materials/M_Brass.M_Brass");
	const TCHAR* const TrashBag = TEXT("/Game/Free/Town/gas_station/Materials/M_TrashBag.M_TrashBag");
	// The singer's record: the far station's period song (Docs/Research/FREE_ASSET_CATALOG.md, MUSIC-20261113: Public Domain Mark).
	const TCHAR* const Record = TEXT("radio/roll_on_silver_moon.mp3");
	const TCHAR* const Banned[] = { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("alien"),
		TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("cable"), TEXT("thermos"), TEXT("47") };
	// What is said (one place, so the self-test reads every line).
	const TCHAR* const ShirtArrives = TEXT("The desk bell. A small customer in a flowered shirt and a straw hat waits at the till with a bottle of water and a ten-dollar bill.");
	const TCHAR* const ShirtSell = TEXT("Take his new ten-dollar bill for the water (no card)");
	const TCHAR* const ShirtRefuse = TEXT("Push the water back: no card, no sale");
	const TCHAR* const ShirtSold = TEXT("The bill creaks like new leather. He bows a little and sets a tin pin on the counter, for you.");
	const TCHAR* const ShirtRefused = TEXT("He nods as if that was the right answer and leaves the water standing on the counter.");
	const TCHAR* const ShirtIgnored = TEXT("Nobody at the till now. The water stands on the counter, square to the edge.");
	const TCHAR* const SingerArrives = TEXT("A big man in a white suit climbs out of the pink convertible, fills it himself and sings at the pumps with the car radio.");
	const TCHAR* const SingerHolds = TEXT("Out past the lights, whatever was coming waits while he sings.");
	const TCHAR* const TipPrompt = TEXT("Take the five dollars tucked under the nozzle");
	const TCHAR* const TipTaken = TEXT("Five dollars, folded around a guitar pick.");
	const TCHAR* const HairyTread = TEXT("A slow, heavy tread out behind the building, past the rear door.");
	const TCHAR* const HairyOnCamera = TEXT("The rear camera: something big at the edge of the yard light, looking at the door.");
	const TCHAR* const HairyCrash = TEXT("A crash on the pump side. The refuse container's lid is thrown back and its bags are torn open on the ground.");
	const TCHAR* const HairyShot = TEXT("A low bellow from the dark, more hurt than angry. It goes.");
	const TCHAR* const PilePrompt = TEXT("Pick up the torn trash bag");
	const TCHAR* const PilesDone = TEXT("The yard is picked up and the lid is shut.");
	const TCHAR* const SpookLeft = TEXT("\"Was that shooting out back? I'm not staying for it.\" The customer leaves the basket and goes.");
	const TCHAR* const ReportSold = TEXT("Audit: one sale without a card (water, $1.00, cash). Noted against the till.");
	const TCHAR* const ReportRefused = TEXT("Complaint on file: a customer turned away at the till for want of a card. Polite about it.");
	const TCHAR* const ReportIgnored = TEXT("Till: a customer left a bottle of water on the counter and was not served.");
	const TCHAR* const ReportTip = TEXT("Forecourt: a customer filled up himself and left a $5.00 tip.");
	const TCHAR* const ReportTipLeft = TEXT("Forecourt: a $5.00 tip under the nozzle was never picked up.");
	const TCHAR* const ReportYard = TEXT("Yard: something big crossed behind the building and knocked the refuse container open.");
	const TCHAR* const ReportSpill = TEXT("Audit note: torn trash left around the yard container. Cleanup $1.50.");
	const TCHAR* const ReportPicked = TEXT("Closing cleanup: the torn bags by the yard container picked up.");
	const TCHAR* const ReportShot = TEXT("Yard: a shot fired at something in the dark. A customer left over it.");
	const TCHAR* const AllLines[] = { ShirtArrives, ShirtSell, ShirtRefuse, ShirtSold, ShirtRefused, ShirtIgnored, SingerArrives, SingerHolds, TipPrompt,
		TipTaken, HairyTread, HairyOnCamera, HairyCrash, HairyShot, PilePrompt, PilesDone, SpookLeft, ReportSold, ReportRefused, ReportIgnored, ReportTip,
		ReportTipLeft, ReportYard, ReportSpill, ReportPicked, ReportShot };
}

// ---------- pure ----------

bool S47MidnightOdd::On() { return S47MidnightOddLocal::CVarOddVisitors.GetValueOnGameThread() != 0; }

const TCHAR* S47MidnightOdd::GuestId(EGuest Guest)
{
	switch (Guest)
	{
	case EGuest::None: return TEXT("none");
	case EGuest::Shirt: return TEXT("shirt");
	case EGuest::Singer: return TEXT("singer");
	case EGuest::Hairy: return TEXT("hairy");
	}
	return TEXT("none");
}

int32 S47MidnightOdd::GuestFrom(EGuest Guest)
{
	switch (Guest)
	{
	case EGuest::None: return 1000;
	case EGuest::Shirt: return 3;
	case EGuest::Singer: return 5;
	case EGuest::Hairy: return 7;
	}
	return 1000;
}

double S47MidnightOdd::HeightOf(EGuest Guest)
{
	switch (Guest)
	{
	case EGuest::None: return 1.8;
	case EGuest::Shirt: return 1.40;
	case EGuest::Singer: return 1.83;
	case EGuest::Hairy: return 2.45;
	}
	return 1.8;
}

const TCHAR* S47MidnightOdd::BodyPath(EGuest Guest)
{
	switch (Guest)
	{
	case EGuest::None: return nullptr;
	case EGuest::Shirt: return TEXT("/Game/Licensed/TripoNew/SM_Tripo_Zet.SM_Tripo_Zet");
	case EGuest::Singer: return TEXT("/Game/Licensed/TripoNew/SM_Tripo_Singer.SM_Tripo_Singer");
	case EGuest::Hairy: return TEXT("/Game/Licensed/TripoNew/SM_Tripo_Bigfoot.SM_Tripo_Bigfoot");
	}
	return nullptr;
}

FString S47MidnightOdd::Arrival(EGuest Guest)
{
	switch (Guest)
	{
	case EGuest::None: return {};
	case EGuest::Shirt: return S47MidnightOddLocal::ShirtArrives;
	case EGuest::Singer: return S47MidnightOddLocal::SingerArrives;
	case EGuest::Hairy: return S47MidnightOddLocal::HairyTread;
	}
	return {};
}

S47MidnightOdd::FCard& S47MidnightOdd::Signed()
{
	static FCard Card;
	return Card;
}

void S47MidnightOdd::ReadCard(const TSharedPtr<FJsonObject>& Card, FCard& Out)
{
	Out = FCard();
	const auto Field = S47J::Obj(Card, TEXT("oddVisitors"));
	if (!Field.IsValid() || S47J::Int(Field, TEXT("version")) != 1) return;
	FCard In;
	const TArray<double> Seen = S47J::Nums(Field, TEXT("seen"));
	if (Seen.Num() != GuestCount) return;
	for (int32 I = 0; I < GuestCount; ++I)
	{
		if (Seen[I] < 0. || Seen[I] > MostPerContract) return; // damaged: nothing carried
		In.Seen[I] = int32(Seen[I]);
	}
	In.bPin = S47J::Bool(Field, TEXT("pin"));
	Out = In;
}

void S47MidnightOdd::WriteCard(const TSharedPtr<FJsonObject>& Card, const FCard& In)
{
	// Written only when something is carried, so a D321 card and a contract without guests read the same.
	if (!Card.IsValid() || In.IsDefault()) return;
	auto Field = S47J::New();
	S47J::Set(Field, TEXT("version"), 1);
	S47J::Set(Field, TEXT("seen"), TArray<double>{ double(In.Seen[0]), double(In.Seen[1]), double(In.Seen[2]) });
	if (In.bPin) S47J::Set(Field, TEXT("pin"), true);
	S47J::Set(Card, TEXT("oddVisitors"), Field);
}

S47MidnightOdd::FPlan S47MidnightOdd::PlanNight(int32 Seed, int32 InNight, const FCard& InCard, bool bCars, bool bKnock, bool bQuiet)
{
	FPlan P;
	if (InNight < FirstNight || bQuiet) return P;
	uint32 H = S47MidnightOddLocal::Mix(uint32(Seed) * 2654435761u ^ uint32(InNight) * 40503u ^ 0x4f444433u);
	const auto Roll = [&H](int32 Range) { H = S47MidnightOddLocal::Mix(H + 0x9e3779b9u); return int32(H % uint32(FMath::Max(1, Range))); };
	if (Roll(100) >= ChancePercent) return P;
	EGuest Pool[GuestCount];
	int32 Count = 0;
	for (const EGuest Guest : { EGuest::Shirt, EGuest::Singer, EGuest::Hairy })
	{
		if (InNight < GuestFrom(Guest) || InCard.Seen[S47MidnightOddLocal::Slot(Guest)] >= MostPerContract) continue;
		if (Guest == EGuest::Singer && !bCars) continue;
		if (Guest == EGuest::Hairy && bKnock) continue;
		Pool[Count++] = Guest;
	}
	if (Count == 0) return P;
	P.Guest = Pool[Roll(Count)];
	P.Due = FirstDue + Roll(int32(DueSpread));
	return P;
}

void S47MidnightOdd::SelfTest(TFunctionRef<void(bool, const FString&)> Check)
{
	// The plan: nothing before night 3 or on a quiet night; each guest from its own night; the singer only with cars, the hairy one never
	// on a knock night; never one seen twice; the same card and night always give the same plan; the due time in its window.
	bool Plans = true, Same = true;
	for (int32 Seed = 0; Seed < 400; ++Seed)
		for (int32 N = 1; N <= 16; ++N)
			for (int32 Flags = 0; Flags < 4; ++Flags)
			{
				const bool bCars = (Flags & 1) != 0, bKnock = (Flags & 2) != 0;
				FCard C; C.Seen[Seed % 3] = 2;
				const FPlan P = PlanNight(Seed, N, C, bCars, bKnock, false);
				const FPlan Q = PlanNight(Seed, N, C, bCars, bKnock, false);
				Same &= P.Guest == Q.Guest && P.Due == Q.Due;
				Plans &= PlanNight(Seed, N, C, bCars, bKnock, true).Guest == EGuest::None;
				if (P.Guest == EGuest::None) continue;
				Plans &= N >= FirstNight && N >= GuestFrom(P.Guest) && C.Seen[S47MidnightOddLocal::Slot(P.Guest)] < MostPerContract;
				Plans &= !(P.Guest == EGuest::Singer && !bCars) && !(P.Guest == EGuest::Hairy && bKnock);
				Plans &= P.Due >= FirstDue && P.Due < FirstDue + DueSpread;
			}
	Check(Plans && Same, TEXT("Caliche odd visitors: none before night 3 or on a quiet night, each from its night, the singer only with cars, never a guest twice over"));
	// A whole contract (nights 1 to 15, the card carried): at most one a night, each at most twice, and across seeds every guest comes.
	bool Contract = true;
	int32 Total[GuestCount] = { 0, 0, 0 };
	for (int32 Seed = 0; Seed < 300; ++Seed)
	{
		FCard C;
		for (int32 N = 1; N <= 15; ++N)
		{
			const bool bKnock = N == 3 || N == 7 || N == 14;
			const FPlan P = PlanNight(Seed, N, C, true, bKnock, N >= 14);
			if (P.Guest == EGuest::None) continue;
			const int32 I = S47MidnightOddLocal::Slot(P.Guest);
			++C.Seen[I]; ++Total[I];
		}
		for (int32 I = 0; I < GuestCount; ++I) Contract &= C.Seen[I] <= MostPerContract;
	}
	Contract &= Total[0] > 100 && Total[1] > 100 && Total[2] > 100;
	Check(Contract, FString::Printf(TEXT("Caliche odd visitors: a contract holds each guest at most twice (over 300 contracts: shirt %d, singer %d, hairy %d)"), Total[0], Total[1], Total[2]));
	// What is said: short, plain, none of the banned words, no guest ever named.
	bool Words = true;
	for (const TCHAR* Line : S47MidnightOddLocal::AllLines)
	{
		const FString S(Line);
		Words &= !S.IsEmpty() && S.Len() <= 140;
		for (const TCHAR* Word : S47MidnightOddLocal::Banned) Words &= !S.Contains(Word);
		for (const TCHAR* Name : { TEXT("elvis"), TEXT("bigfoot"), TEXT("sasquatch"), TEXT(" zet"), TEXT("presley"), TEXT("yeti") }) Words &= !S.Contains(Name);
	}
	Check(Words, TEXT("Caliche odd visitors: every line short, no banned word, nobody named"));
	// The timecard: written only when something is carried; read back; a damaged or old card reads as nothing.
	auto Card = S47J::New();
	FCard Back;
	WriteCard(Card, FCard());
	bool Saved = !S47J::Has(Card, TEXT("oddVisitors"));
	FCard Kept; Kept.Seen[0] = 1; Kept.Seen[2] = 2; Kept.bPin = true;
	WriteCard(Card, Kept); ReadCard(Card, Back);
	Saved &= Back.Seen[0] == 1 && Back.Seen[1] == 0 && Back.Seen[2] == 2 && Back.bPin;
	S47J::Set(S47J::Obj(Card, TEXT("oddVisitors")), TEXT("seen"), TArray<double>{ 1., 9., 0. });
	ReadCard(Card, Back);
	Saved &= Back.IsDefault();
	ReadCard(S47J::New(), Back);
	Saved &= Back.IsDefault();
	Check(Saved, TEXT("Caliche odd visitors: the timecard carries the visits and the pin; an old or damaged card reads as nothing"));
}

// ---------- the visitors ----------

FS47MidnightOdd::~FS47MidnightOdd() { Clear(); }

void FS47MidnightOdd::Bind(FContext In) { Ctx = MoveTemp(In); }

void FS47MidnightOdd::Clear()
{
	RemoveBody();
	StopSong(0.);
	if (Fading) { Fading->Stop(); Fading.Reset(); }
	if (CarId != INDEX_NONE && Ctx.Traffic) if (FS47MidnightTraffic* T = Ctx.Traffic()) T->GuestLeave(CarId);
	for (TWeakObjectPtr<UStaticMeshComponent> C : { Bottle, Bill, Pin, Tip }) if (C.IsValid()) C->DestroyComponent();
	for (TWeakObjectPtr<UTextRenderComponent> C : { BillText, TipText }) if (C.IsValid()) C->DestroyComponent();
	for (auto& C : Piles) if (C.IsValid()) C->DestroyComponent();
	Bottle.Reset(); Bill.Reset(); Pin.Reset(); Tip.Reset(); BillText.Reset(); TipText.Reset(); Piles.Reset();
	Plan = S47MidnightOdd::FPlan(); Card = S47MidnightOdd::FCard();
	Night = 0; Phase = EPhase::Off;
	Clock = CalmFor = Age = Held = Parked = Drifted = 0.; LastRearFrame = -1.;
	bShown = bSeen = bSeenOnCamera = bWarnSaid = bShotAt = bSpook = bSpookTaken = bSpookLeft = false;
	bTipTaken = bTipLeft = bSang = bTipped = bForced = false;
	Deal = EDeal::None; CarId = INDEX_NONE; Pump = 0; PilesLeft = 0; Credit = 0;
}

void FS47MidnightOdd::Begin(int32 Seed, int32 InNight, const S47MidnightOdd::FCard& InCard, bool bCars, bool bKnock, bool bQuiet)
{
	Clear();
	Night = FMath::Max(1, InNight);
	Card = InCard;
	if (!S47MidnightOdd::On()) return;
	if (Card.bPin) PlacePin();
	Plan = S47MidnightOdd::PlanNight(Seed, Night, Card, bCars, bKnock, bQuiet);
	Phase = Plan.Guest == EGuest::None ? EPhase::Done : EPhase::Armed;
	UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd visitor plan night=%d %s at %.0f s (seen %d/%d/%d, pin %d, cars %d, knock %d, quiet %d)"), Night,
		S47MidnightOdd::GuestId(Plan.Guest), Plan.Due, Card.Seen[0], Card.Seen[1], Card.Seen[2], Card.bPin, bCars, bKnock, bQuiet);
}

double FS47MidnightOdd::GroundAt(const FVector2D& P) const
{
	return Ctx.M && Ctx.M->Player ? Ctx.M->Player->GroundAt(P.X, P.Y, Ctx.Floor) : Ctx.Floor;
}

FVector FS47MidnightOdd::HeadUE(const FVector2D& P, double Height) const { return S47Three::ToUE(P.X, GroundAt(P) + Height * .9, P.Y); }

bool FS47MidnightOdd::Visible(const FVector2D& P, double Height) const
{
	if (!Ctx.M || !Ctx.M->Player) return false;
	const FVector Eye = Ctx.M->Player->EyeUE(), Forward = Ctx.M->Player->ForwardUE();
	for (const double Up : { Height * .9, .3 })
	{
		const FVector Target = S47Three::ToUE(P.X, GroundAt(P) + Up, P.Y);
		const FVector To = Target - Eye;
		if (To.SizeSquared() > FMath::Square(6000.) || To.GetSafeNormal().Dot(Forward) < .35) continue;
		FHitResult Block;
		if (!FS47MidnightStation::VisibleSurface(Ctx.M, Eye, Target, Block, true)) return true;
	}
	return false;
}

bool FS47MidnightOdd::Looking(const FVector2D& P, double Height, double ReachCm, double MinDot) const
{
	if (!Ctx.M || !Ctx.M->Player) return false;
	const FVector Eye = Ctx.M->Player->EyeUE(), Head = HeadUE(P, Height * .85);
	const FVector To = Head - Eye;
	if (To.SizeSquared() > FMath::Square(ReachCm) || To.GetSafeNormal().Dot(Ctx.M->Player->ForwardUE()) < MinDot) return false;
	FHitResult Block;
	return !FS47MidnightStation::VisibleSurface(Ctx.M, Eye, Head, Block, true);
}

bool FS47MidnightOdd::Facing(const FVector& Target) const
{
	if (!Ctx.M || !Ctx.M->Player) return false;
	const FVector Eye = Ctx.M->Player->EyeUE(), At3 = S47Three::ToUE(Target);
	const FVector Delta = At3 - Eye;
	if (Delta.SizeSquared() > FMath::Square(245.) || Delta.GetSafeNormal().Dot(Ctx.M->Player->ForwardUE()) < .78) return false;
	FHitResult Hit;
	return !(FS47MidnightStation::VisibleSurface(Ctx.M, Eye, At3, Hit) && Hit.Distance + 38. < Delta.Size());
}

UStaticMeshComponent* FS47MidnightOdd::Part(const TCHAR* MeshPath, const FVector& Bottom, const FVector& SizeCm, const TCHAR* Material, const FColor* Tint)
{
	AS47Web* W = Ctx.M ? Ctx.M->Web.Get() : nullptr;
	UStaticMesh* Mesh = W ? S47MidnightOddLocal::Load<UStaticMesh>(MeshPath) : nullptr;
	if (!Mesh) return nullptr;
	auto* C = S47MidnightOddLocal::Component<UStaticMeshComponent>(W);
	C->SetStaticMesh(Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	const FBox Box = Mesh->GetBoundingBox();
	const FVector Scale = SizeCm / Box.GetSize().ComponentMax(FVector(.01));
	C->SetWorldScale3D(Scale);
	C->SetWorldLocation(S47Three::ToUE(Bottom) - FVector(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z) * Scale);
	if (Material)
		if (UMaterialInterface* Mat = S47MidnightOddLocal::Load<UMaterialInterface>(Material))
		{
			if (Tint)
			{
				UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Mat, C);
				Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(*Tint));
				Mid->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(*Tint));
				C->SetMaterial(0, Mid);
			}
			else C->SetMaterial(0, Mat);
		}
	C->SetCastShadow(false);
	return C;
}

UTextRenderComponent* FS47MidnightOdd::Label(const FString& Text, const FVector& At3, double FaceYaw, float Size, const FColor& Color)
{
	AS47Web* W = Ctx.M ? Ctx.M->Web.Get() : nullptr;
	if (!W) return nullptr;
	auto* T = S47MidnightOddLocal::Component<UTextRenderComponent>(W);
	T->SetText(FText::FromString(Text)); T->SetWorldSize(Size); T->SetTextRenderColor(Color);
	T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
	T->SetCastShadow(false); T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	T->SetWorldLocationAndRotation(S47Three::ToUE(At3), FRotator(90., FaceYaw, 0.));
	return T;
}

void FS47MidnightOdd::Sound(const TCHAR* Prefix, const FVector& At3, float Gain, float Rate)
{
	if (!Ctx.M || !Ctx.M->Audio) return;
	const FString Name = Ctx.M->Audio->Recorded(Prefix);
	if (Name.IsEmpty()) return;
	Ctx.M->Audio->Sfx(Name, FS47Sound{ .Gain = Gain, .Rate = Rate, .At = At3 });
}

bool FS47MidnightOdd::Build(EGuest Guest, const FVector2D& Spot, const FVector2D& FaceTo)
{
	RemoveBody();
	AS47Web* W = Ctx.M ? Ctx.M->Web.Get() : nullptr;
	UStaticMesh* Mesh = W ? S47MidnightOddLocal::Load<UStaticMesh>(S47MidnightOdd::BodyPath(Guest)) : nullptr;
	if (!Mesh)
	{
		UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd %s skipped: no model at %s"), S47MidnightOdd::GuestId(Guest), S47MidnightOdd::BodyPath(Guest));
		return false;
	}
	auto* C = S47MidnightOddLocal::Component<UStaticMeshComponent>(W);
	C->SetStaticMesh(Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(true);
	BodyHeight = S47MidnightOdd::HeightOf(Guest);
	C->SetWorldScale3D(FVector(BodyHeight * 100. / FMath::Max(1., Mesh->GetBoundingBox().GetSize().Z)));
	Body = C;
	At = Spot;
	const FVector2D D = FaceTo - Spot;
	if (D.SizeSquared() > 1e-6) Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
	Draw();
	return true;
}

void FS47MidnightOdd::Draw()
{
	if (!Body.IsValid()) return;
	// Feet on the ground: the mesh's lowest point at the ground under it (Tripo statics have their pivot near the middle of the base).
	const UStaticMesh* Mesh = Body->GetStaticMesh();
	const double Scale = Body->GetComponentScale().Z;
	const double Lowest = Mesh ? Mesh->GetBoundingBox().Min.Z * Scale : 0.;
	const FRotator Rot(0., Yaw - 90., 0.);
	Body->SetWorldLocationAndRotation(S47Three::ToUE(At.X, GroundAt(At), At.Y) - FVector(0, 0, Lowest), Rot);
}

void FS47MidnightOdd::RemoveBody()
{
	if (Body.IsValid()) Body->DestroyComponent();
	Body.Reset();
}

void FS47MidnightOdd::StartSong(const FVector2D& Where)
{
	US47Audio* Audio = Ctx.M ? Ctx.M->Audio.Get() : nullptr;
	if (!Audio || !Audio->Ctx.IsValid()) return;
	if (FS47MediaSource::Resolve(S47MidnightOddLocal::Record).IsEmpty())
	{
		UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd singer: the record is not staged; the moment is told by what is seen"));
		return;
	}
	Song = FS47MediaSource::Open(Audio->Ctx.ToSharedRef(), S47MidnightOddLocal::Record);
	if (!Song) return;
	SongGain = Audio->Ctx->CreateGain();
	SongPan = Audio->Spatial(FVector(Where.X, GroundAt(Where) + 1.1, Where.Y), 4.f);
	const double Now = Audio->Ctx->CurrentTime();
	SongGain->Gain.SetValueAtTime(0., Now).LinearRampToValueAtTime(.62, Now + 1.6);
	Song->Connect(SongGain);
	if (SongPan) SongGain->Connect(SongPan);
	if (!Song->Play()) { StopSong(0.); return; }
	UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd singer: the car radio plays %s (%.1f s)"), S47MidnightOddLocal::Record, Song->Duration());
}

void FS47MidnightOdd::StopSong(double Fade)
{
	US47Audio* Audio = Ctx.M ? Ctx.M->Audio.Get() : nullptr;
	if (Song && SongGain && Fade > 0. && Audio && Audio->Ctx.IsValid())
	{
		// Faded, then let go: the source stops itself at the end of the fade (it is short; the record runs on silently otherwise).
		const double Now = Audio->Ctx->CurrentTime();
		SongGain->Gain.CancelAndHoldAtTime(Now).LinearRampToValueAtTime(0., Now + Fade);
		if (Fading) Fading->Stop();
		Fading = Song; FadingLeft = Fade + .1;
	}
	else if (Song) Song->Stop();
	Song.Reset(); SongGain.Reset(); SongPan.Reset();
}

void FS47MidnightOdd::PlacePin()
{
	if (Pin.IsValid()) return;
	// A tin pin the size of a quarter, flat on the counter by the till.
	const FVector At3 = Ctx.CounterTop + FVector(.30, .004, -.12);
	Pin = Part(S47MidnightOddLocal::Cylinder, At3, FVector(2.4, 2.4, .35), S47MidnightOddLocal::Brass);
}

void FS47MidnightOdd::Finish(const TCHAR* Why)
{
	if (Phase == EPhase::Done) return;
	Phase = EPhase::Done;
	UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd %s done (%s)"), S47MidnightOdd::GuestId(Plan.Guest), Why);
}

bool FS47MidnightOdd::Start()
{
	using S47MidnightOdd::GuestId;
	if (!Ctx.M || !Ctx.M->Player) return false;
	Age = Held = Drifted = 0.;
	switch (Plan.Guest)
	{
	case EGuest::None: return false;
	case EGuest::Shirt:
	{
		if (!TillFreeNow() || Visible(Ctx.ShirtSpot, S47MidnightOdd::HeightOf(EGuest::Shirt))) return false;
		if (!Build(EGuest::Shirt, Ctx.ShirtSpot, Ctx.TillStand)) { Finish(TEXT("no model")); return false; }
		Bottle = Part(S47MidnightOddLocal::Bottle, Ctx.CounterTop, FVector(7., 7., 22.), nullptr);
		if (!Bottle.IsValid()) Bottle = Part(S47MidnightOddLocal::Cylinder, Ctx.CounterTop, FVector(7., 7., 22.), S47MidnightOddLocal::Paper);
		const FVector BillAt = Ctx.CounterTop + FVector(.22, .002, .02);
		const FColor Green(150, 178, 132);
		Bill = Part(S47MidnightOddLocal::Cube, BillAt, FVector(15.6, 6.6, .12), S47MidnightOddLocal::Paper, &Green);
		BillText = Label(TEXT("10"), BillAt + FVector(0., .0025, 0.), 90., 2.6f, FColor(40, 70, 36));
		if (Ctx.Bell) Ctx.Bell();
		if (Ctx.Say) Ctx.Say(S47MidnightOddLocal::ShirtArrives);
		Phase = EPhase::Here;
		break;
	}
	case EGuest::Singer:
	{
		FS47MidnightTraffic* T = Ctx.Traffic ? Ctx.Traffic() : nullptr;
		if (!T) { Finish(TEXT("no cars")); return false; }
		CarId = T->GuestArrive(S47MidnightOdd::ConvertibleModel);
		if (CarId == INDEX_NONE) return false; // no free pump yet (or no car mesh: then Expire drops him)
		Parked = 0.;
		Phase = EPhase::Coming;
		break;
	}
	case EGuest::Hairy:
	{
		if (!(Ctx.BinFree && Ctx.BinFree()) || Visible(Ctx.Yard[0], S47MidnightOdd::HeightOf(EGuest::Hairy))) return false;
		if (!Build(EGuest::Hairy, Ctx.Yard[0], Ctx.Yard[0] + FVector2D(3., .4))) { Finish(TEXT("no model")); return false; }
		Sound(TEXT("shedbreath"), FVector(At.X, GroundAt(At) + 2., At.Y), .55f, .62f);
		Sound(TEXT("knock"), FVector(At.X, GroundAt(At) + .2, At.Y), .4f, .55f);
		if (Ctx.Say) Ctx.Say(S47MidnightOddLocal::HairyTread);
		Phase = EPhase::Yard;
		break;
	}
	}
	if (!bShown)
	{
		bShown = true;
		++Card.Seen[S47MidnightOddLocal::Slot(Plan.Guest)];
	}
	UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd visitor %s arrives night=%d (visit %d of %d this contract)"), GuestId(Plan.Guest), Night,
		Card.Seen[S47MidnightOddLocal::Slot(Plan.Guest)], S47MidnightOdd::MostPerContract);
	return true;
}

void FS47MidnightOdd::Step(double Dt)
{
	if (Fading && (FadingLeft -= Dt) <= 0.) { Fading->Stop(); Fading.Reset(); }
	if (Phase == EPhase::Off || Phase == EPhase::Done || !Ctx.M || !Ctx.M->Player || Dt <= 0.) return;
	Clock += Dt;
	if (Phase == EPhase::Armed)
	{
		// The singer may come while the hunt's warning is up (and comes then, if it is up before his time); the others need the shop calm.
		const bool bSinger = Plan.Guest == EGuest::Singer;
		const bool bWarning = bSinger && Ctx.Warning && Ctx.Warning();
		const bool bCalm = CalmNow(bSinger);
		CalmFor = bCalm ? CalmFor + Dt : 0.;
		const bool bDue = Clock >= Plan.Due || bWarning;
		if (bDue && CalmFor >= (bWarning ? 2. : S47MidnightOdd::CalmBefore) && Start()) return;
		if (Clock > Plan.Due + S47MidnightOdd::Expire) Finish(TEXT("never found the shop calm"));
		return;
	}
	Age += Dt;
	switch (Plan.Guest)
	{
	case EGuest::None: break;
	case EGuest::Shirt: StepShirt(Dt); break;
	case EGuest::Singer: StepSinger(Dt); break;
	case EGuest::Hairy: StepHairy(Dt); break;
	}
}

void FS47MidnightOdd::StepShirt(double)
{
	const double Tall = S47MidnightOdd::HeightOf(EGuest::Shirt);
	if (Phase == EPhase::Here)
	{
		// Something else begins (a customer comes in, the warning, the closing): he does not stay for it.
		const bool bStay = CalmNow(false) && TillFreeNow() && Age < S47MidnightOdd::ShirtWait;
		if (bStay) return;
		Deal = EDeal::Ignored;
		if (Bill.IsValid()) Bill->DestroyComponent();
		if (BillText.IsValid()) BillText->DestroyComponent();
		Phase = EPhase::Leaving; Age = 0.;
		UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd shirt not served, he goes"));
		return;
	}
	if (Phase != EPhase::Leaving) return;
	// He goes the way he came: while nobody looks.
	if (Body.IsValid() && Visible(At, Tall) && Age < 90.) return;
	if (Body.IsValid() && Age >= 90.) UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd shirt gone in view after %.0f s"), Age);
	RemoveBody();
	if (Deal == EDeal::Ignored && Ctx.Say) Ctx.Say(S47MidnightOddLocal::ShirtIgnored);
	Finish(Deal == EDeal::Sold ? TEXT("sold") : Deal == EDeal::Refused ? TEXT("refused") : TEXT("ignored"));
}

void FS47MidnightOdd::StepSinger(double Dt)
{
	FS47MidnightTraffic* T = Ctx.Traffic ? Ctx.Traffic() : nullptr;
	const double Tall = S47MidnightOdd::HeightOf(EGuest::Singer);
	if (!T || CarId == INDEX_NONE) { RemoveBody(); StopSong(0.); Finish(TEXT("the car is gone")); return; }
	if (Phase == EPhase::Coming)
	{
		int32 InPump = 0;
		if (T->GuestGone(CarId)) { CarId = INDEX_NONE; Finish(TEXT("the car never parked")); return; }
		if (Age > 120.) { T->GuestLeave(CarId); Phase = EPhase::Leaving; Age = 0.; return; }
		if (!T->GuestParked(CarId, InPump)) return;
		Pump = FMath::Clamp(InPump, 1, 2);
		Parked += Dt;
		const FVector2D Spot = Ctx.PumpStand[Pump - 1];
		// He gets out while the clerk is not looking at the pump; stared at for a full minute, he never gets out and drives on.
		if (Visible(Spot, Tall))
		{
			if (Parked > 60.) { T->GuestLeave(CarId); Phase = EPhase::Leaving; Age = 0.; UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd singer stayed in the car (watched)")); }
			return;
		}
		if (!Build(EGuest::Singer, Spot, Ctx.TillStand)) { T->GuestLeave(CarId); Phase = EPhase::Leaving; Age = 0.; return; }
		StartSong(Spot);
		bSang = true;
		if (Ctx.Say) Ctx.Say(S47MidnightOddLocal::SingerArrives);
		UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd singer sings at pump %d, nothing scary starts while he is here"), Pump);
		Phase = EPhase::Here; Age = 0.;
		return;
	}
	if (Phase == EPhase::Here)
	{
		Parked += Dt;
		if (!bWarnSaid && Ctx.Warning && Ctx.Warning())
		{
			bWarnSaid = true;
			if (Ctx.Say) Ctx.Say(S47MidnightOddLocal::SingerHolds);
			UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd singer holds the hunt's warning"));
		}
		// The song done, or the night moving on without him (the closing, a hunt from elsewhere): back to the car.
		if (Age < S47MidnightOdd::SingFor && CalmNow(true)) return;
		StopSong(2.5);
		Phase = EPhase::Leaving; Age = 0.;
		return;
	}
	if (Phase != EPhase::Leaving) return;
	Parked += Dt;
	if (Body.IsValid())
	{
		if (Visible(At, Tall) && Parked < S47MidnightOdd::SingerMost) return;
		if (Parked >= S47MidnightOdd::SingerMost) UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd singer put back in his car in view"));
		RemoveBody();
		// The tip under the nozzle of his pump.
		if (!Tip.IsValid() && Pump > 0)
		{
			const FVector Nozzle = Ctx.PumpNozzle[Pump - 1];
			const FColor Green(150, 178, 132);
			Tip = Part(S47MidnightOddLocal::Cube, Nozzle + FVector(0., -.02, 0.), FVector(7.5, 3.2, .5), S47MidnightOddLocal::Paper, &Green);
			TipText = Label(TEXT("5"), Nozzle + FVector(0., .0035, 0.), 90., 2.2f, FColor(40, 70, 36));
			bTipLeft = Tip.IsValid();
		}
		T->GuestLeave(CarId);
		if (Ctx.Say) Ctx.Say(FString::Printf(TEXT("The pink convertible pulls away. Something is tucked under the nozzle at pump %d."), Pump));
		UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd singer drives off, tip left at pump %d"), Pump);
		return;
	}
	if (T->GuestGone(CarId) || Age > 90.) { CarId = INDEX_NONE; Finish(bSang ? TEXT("sang and drove off") : TEXT("drove off")); }
}

void FS47MidnightOdd::TipBin()
{
	if (bTipped) return;
	bTipped = true;
	if (Ctx.Lid) Ctx.Lid(112.);
	// Three torn bags on the ground on the open sides of the container (the shop wall is to its south).
	const FVector2D Offsets[S47MidnightOdd::SpillPiles] = { { .95, -.55 }, { .15, -1.15 }, { -.85, -.75 } };
	for (const FVector2D& O : Offsets)
	{
		const FVector2D P = Ctx.Bin + O;
		const double G = GroundAt(P);
		if (UStaticMeshComponent* Bag = Part(S47MidnightOddLocal::Sphere, FVector(P.X, G, P.Y), FVector(40., 32., 15.), S47MidnightOddLocal::TrashBag))
		{
			Bag->SetWorldRotation(FRotator(0., 37. * Piles.Num(), 0.));
			Piles.Add(Bag);
		}
	}
	PilesLeft = Piles.Num();
	Sound(TEXT("metaltap"), FVector(Ctx.Bin.X, GroundAt(Ctx.Bin) + .9, Ctx.Bin.Y), .9f, .55f);
	if (Ctx.M && Ctx.M->Audio) Ctx.M->Audio->Play(TEXT("door_metal"), .7f, S47Three::ToUE(Ctx.Bin.X, GroundAt(Ctx.Bin) + .9, Ctx.Bin.Y), .62f);
	if (Ctx.Say) Ctx.Say(S47MidnightOddLocal::HairyCrash);
	UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd hairy knocks the refuse container open, %d bags torn on the ground"), PilesLeft);
}

void FS47MidnightOdd::StepHairy(double Dt)
{
	const double Tall = S47MidnightOdd::HeightOf(EGuest::Hairy);
	const double Now = Ctx.M->Player->GetWorld()->GetTimeSeconds();
	if (Body.IsValid() && !bSeen && Looking(At, Tall, 3500., .82)) { bSeen = true; Held = 0.; UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd hairy seen by the clerk")); }
	if (bSeen || bSeenOnCamera) Held += Dt;
	const bool bOnCamera = LastRearFrame >= 0. && Now - LastRearFrame < .6;
	if (Phase == EPhase::Yard)
	{
		const bool bGo = Age >= S47MidnightOdd::YardFor || ((bSeen || bSeenOnCamera) && Held >= S47MidnightOdd::YardAfterSeen);
		if (!bGo || Visible(At, Tall) || bOnCamera) { if (Age < 120.) return; }
		// Round the building in the dark, to the refuse container on the pump side.
		RemoveBody();
		if (!(Ctx.BinFree && Ctx.BinFree())) { Finish(TEXT("the container was taken")); return; }
		TipBin();
		Phase = EPhase::Bin; Age = Held = Drifted = 0.; bSeen = false;
		if (!Visible(Ctx.Beyond[0], Tall)) { Build(EGuest::Hairy, Ctx.Beyond[0], Ctx.Bin); DriftTo = Ctx.Beyond[1]; }
		return;
	}
	if (Phase == EPhase::Bin)
	{
		if (!Body.IsValid()) { if (Age > 2.) Finish(TEXT("already gone from the container")); return; }
		// A step or two back into the half-dark while the clerk looks from a distance.
		if (Looking(At, Tall, 4000., .5) && Drifted < S47MidnightOdd::DriftMost && FVector2D::Distance(At, FVector2D(Ctx.M->Player->Pos.X, Ctx.M->Player->Pos.Z)) > 6.)
		{
			const FVector2D Way = (DriftTo - At).GetSafeNormal();
			const double Step = FMath::Min(S47MidnightOdd::Drift * Dt, S47MidnightOdd::DriftMost - Drifted);
			if (!Way.IsNearlyZero()) { At += Way * Step; Drifted += Step; Draw(); }
		}
		const bool bGo = (bSeen && Held > 3.) || Age > S47MidnightOdd::BinLinger;
		if (!bGo || (Visible(At, Tall) && Age < S47MidnightOdd::BinLinger * 3.)) return;
		RemoveBody();
		Finish(bSeen ? TEXT("seen by the container, gone") : TEXT("gone from the container"));
		return;
	}
	if (Phase != EPhase::Leaving) return;
	// Shot at: it backs off into the dark, then is gone once unseen.
	if (Body.IsValid())
	{
		const FVector2D Away = (At - FVector2D(Ctx.M->Player->Pos.X, Ctx.M->Player->Pos.Z)).GetSafeNormal();
		if (Drifted < S47MidnightOdd::ShotDriftMost && !Away.IsNearlyZero())
		{
			const double Step = FMath::Min(S47MidnightOdd::ShotDrift * Dt, S47MidnightOdd::ShotDriftMost - Drifted);
			At += Away * Step; Drifted += Step; Draw();
		}
		if (Visible(At, Tall) && Age < 40.) return;
		RemoveBody();
	}
	Finish(TEXT("shot at, gone"));
}

void FS47MidnightOdd::CameraFrame(const FVector& Mount, const FVector& Aim, double FovDegrees)
{
	if (Plan.Guest != EGuest::Hairy || Phase != EPhase::Yard || !Body.IsValid() || !Ctx.M || !Ctx.M->Player) return;
	const FVector Lens = S47Three::ToUE(Mount), Head = HeadUE(At, S47MidnightOdd::HeightOf(EGuest::Hairy) * .8);
	FHitResult Block;
	if (!S47MidnightTurn::InPicture(Lens, S47Three::ToUE(Aim) - Lens, Head, FovDegrees) || FS47MidnightStation::VisibleSurface(Ctx.M, Lens + (Head - Lens).GetSafeNormal() * 50., Head, Block, true)) return;
	LastRearFrame = Ctx.M->Player->GetWorld()->GetTimeSeconds();
	if (bSeenOnCamera) return;
	bSeenOnCamera = true; Held = 0.;
	if (Ctx.Say) Ctx.Say(S47MidnightOddLocal::HairyOnCamera);
	UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd hairy seen on the rear camera at %.2f,%.2f"), At.X, At.Y);
}

bool FS47MidnightOdd::Busy() const
{
	return Phase == EPhase::Coming || Phase == EPhase::Here || Phase == EPhase::Yard || Phase == EPhase::Bin || Phase == EPhase::Leaving;
}

bool FS47MidnightOdd::HoldsQueue() const
{
	return Plan.Guest == EGuest::Shirt && Phase == EPhase::Here;
}

bool FS47MidnightOdd::HoldsHunt() const
{
	return Plan.Guest == EGuest::Singer && CarId != INDEX_NONE && (Phase == EPhase::Coming || Phase == EPhase::Here || Phase == EPhase::Leaving);
}

void FS47MidnightOdd::HuntBegins()
{
	if (!Busy()) return;
	RemoveBody();
	StopSong(.4);
	if (CarId != INDEX_NONE && Ctx.Traffic) if (FS47MidnightTraffic* T = Ctx.Traffic()) T->GuestLeave(CarId);
	if (Plan.Guest == EGuest::Shirt && Deal == EDeal::None) Deal = EDeal::Ignored;
	Finish(TEXT("the hunt began"));
}

FString FS47MidnightOdd::Prompt() const
{
	if (!S47MidnightOdd::On() || !Ctx.M || !Ctx.M->Player) return {};
	if (Plan.Guest == EGuest::Shirt && Phase == EPhase::Here && Deal == EDeal::None)
	{
		if (Bill.IsValid() && Facing(Ctx.CounterTop + FVector(.22, .01, .02))) return S47MidnightOddLocal::ShirtSell;
		if (Bottle.IsValid() && (Facing(Ctx.CounterTop + FVector(0., .12, 0.)) || Looking(At, S47MidnightOdd::HeightOf(EGuest::Shirt), 260., .8))) return S47MidnightOddLocal::ShirtRefuse;
	}
	if (Tip.IsValid() && !bTipTaken && Pump > 0 && Facing(Ctx.PumpNozzle[Pump - 1])) return S47MidnightOddLocal::TipPrompt;
	for (const auto& Bag : Piles)
		if (Bag.IsValid() && Facing(S47Three::ToThree(Bag->GetComponentLocation()) + FVector(0., .06, 0.))) return S47MidnightOddLocal::PilePrompt;
	return {};
}

bool FS47MidnightOdd::Use()
{
	const FString Action = Prompt();
	if (Action.IsEmpty()) return false;
	if (Action == S47MidnightOddLocal::ShirtSell)
	{
		Deal = EDeal::Sold; Credit += S47MidnightOdd::WaterCents; Card.bPin = true;
		for (TWeakObjectPtr<UStaticMeshComponent> C : { Bottle, Bill }) if (C.IsValid()) C->DestroyComponent();
		if (BillText.IsValid()) BillText->DestroyComponent();
		PlacePin();
		if (Ctx.M && Ctx.M->Audio) Ctx.M->Audio->Sfx(TEXT("metalTap"), FS47Sound{ .Gain = .35f, .Rate = 1.6f, .At = Ctx.CounterTop });
		if (Ctx.Say) Ctx.Say(S47MidnightOddLocal::ShirtSold);
		UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd shirt water sold for cash without a card, pin on the counter"));
		Phase = EPhase::Leaving; Age = 0.;
		return true;
	}
	if (Action == S47MidnightOddLocal::ShirtRefuse)
	{
		Deal = EDeal::Refused;
		for (TWeakObjectPtr<UStaticMeshComponent> C : { Bill }) if (C.IsValid()) C->DestroyComponent();
		if (BillText.IsValid()) BillText->DestroyComponent();
		if (Ctx.Say) Ctx.Say(S47MidnightOddLocal::ShirtRefused);
		UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd shirt refused, no card no sale"));
		Phase = EPhase::Leaving; Age = 0.;
		return true;
	}
	if (Action == S47MidnightOddLocal::TipPrompt)
	{
		bTipTaken = true; Credit += S47MidnightOdd::TipCents;
		if (Tip.IsValid()) Tip->DestroyComponent();
		if (TipText.IsValid()) TipText->DestroyComponent();
		if (Ctx.Say) Ctx.Say(S47MidnightOddLocal::TipTaken);
		UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd singer tip taken at pump %d, $5.00"), Pump);
		return true;
	}
	if (Action == S47MidnightOddLocal::PilePrompt)
	{
		for (auto& Bag : Piles)
			if (Bag.IsValid() && Facing(S47Three::ToThree(Bag->GetComponentLocation()) + FVector(0., .06, 0.)))
			{
				Bag->DestroyComponent(); Bag.Reset(); --PilesLeft;
				if (Ctx.M && Ctx.M->Audio) Ctx.M->Audio->Sfx(TEXT("thudSoft"), FS47Sound{ .Gain = .3f, .Rate = .8f });
				break;
			}
		UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd yard bag picked up, %d left"), PilesLeft);
		if (PilesLeft <= 0)
		{
			if (Ctx.Lid) Ctx.Lid(0.);
			if (Ctx.Say) Ctx.Say(S47MidnightOddLocal::PilesDone);
		}
		return true;
	}
	return false;
}

bool FS47MidnightOdd::Shot()
{
	if (Plan.Guest != EGuest::Hairy || !Body.IsValid() || (Phase != EPhase::Yard && Phase != EPhase::Bin) || !Ctx.AimHits) return false;
	if (!Ctx.AimHits(At, S47MidnightOdd::HeightOf(EGuest::Hairy))) return false;
	bShotAt = true; bSpook = true;
	// The bellow: the yard's coyote call slowed right down, with the shed's breathing under it (owned recordings, nothing new).
	const FVector Mouth(At.X, GroundAt(At) + 2.1, At.Y);
	Sound(TEXT("coyote"), Mouth, .9f, .42f);
	Sound(TEXT("shedbreath"), Mouth, .7f, .55f);
	if (Ctx.Say) Ctx.Say(S47MidnightOddLocal::HairyShot);
	UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd hairy shot at, it goes; the next local will walk out"));
	Phase = EPhase::Leaving; Age = 0.; Drifted = 0.;
	return true;
}

void FS47MidnightOdd::TakeSpook(bool bLeft)
{
	if (!SpookPending()) return;
	bSpookTaken = true; bSpookLeft = bLeft;
	if (bLeft && Ctx.Say) Ctx.Say(S47MidnightOddLocal::SpookLeft);
	UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd spooked customer %s"), bLeft ? TEXT("walks out over the shot") : TEXT("does not care (not a local)"));
}

bool FS47MidnightOdd::FigureAt(FVector2D& Out) const
{
	if (!Body.IsValid()) return false;
	Out = At;
	return true;
}

int32 FS47MidnightOdd::CreditCents() const { return Credit; }
int32 FS47MidnightOdd::CleanupCents() const { return bTipped && PilesLeft > 0 ? S47MidnightOdd::SpillCents : 0; }

TArray<FString> FS47MidnightOdd::ReportLines() const
{
	TArray<FString> Lines;
	if (!bShown) return Lines;
	switch (Plan.Guest)
	{
	case EGuest::None: break;
	case EGuest::Shirt:
		if (Deal == EDeal::Sold) Lines.Add(S47MidnightOddLocal::ReportSold);
		else if (Deal == EDeal::Refused) Lines.Add(S47MidnightOddLocal::ReportRefused);
		else Lines.Add(S47MidnightOddLocal::ReportIgnored);
		break;
	case EGuest::Singer:
		if (bTipTaken) Lines.Add(S47MidnightOddLocal::ReportTip);
		else if (bTipLeft) Lines.Add(S47MidnightOddLocal::ReportTipLeft);
		break;
	case EGuest::Hairy:
		if (bTipped) Lines.Add(S47MidnightOddLocal::ReportYard);
		if (bTipped) Lines.Add(PilesLeft > 0 ? S47MidnightOddLocal::ReportSpill : S47MidnightOddLocal::ReportPicked);
		if (bShotAt && bSpookLeft) Lines.Add(S47MidnightOddLocal::ReportShot);
		break;
	}
	return Lines;
}

S47MidnightOdd::FCard FS47MidnightOdd::SignedCard() const { return Card; }

#if !UE_BUILD_SHIPPING
void FS47MidnightOdd::ForceForTest(S47MidnightOdd::EGuest Guest)
{
	Plan.Guest = Guest; Plan.Due = 0.; bForced = true;
	Clock = 0.; CalmFor = S47MidnightOdd::CalmBefore;
	Phase = EPhase::Armed;
	UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd visitor %s forced for the route"), S47MidnightOdd::GuestId(Guest));
}

void FS47MidnightOdd::ProbeForTest(const FProbe& P)
{
	// odd-visitors-* routes: force the night's guest (shirt from night 3, the singer from 5, the hairy one from 7), meet it as the clerk
	// would, take the consequence, and read back the money, the report and the hold on the rest of the night.
	AS47Walker* Clerk = Ctx.M ? Ctx.M->Player.Get() : nullptr;
	if (!Clerk || ProbeStage < 0) return;
	const double Now = FPlatformTime::Seconds();
	if (ProbeBegan < 0.) ProbeBegan = Now;
	const auto End = [&](bool bOk, const FString& Detail)
	{
		ProbeStage = -1;
		if (bOk) UE_LOG(LogTemp, Display, TEXT("S47 Midnight odd visitors PASS: %s"), *Detail);
		if (!bOk) UE_LOG(LogTemp, Error, TEXT("S47 Midnight odd visitors FAIL: %s"), *Detail);
		FPlatformMisc::RequestExitWithStatus(false, bOk ? 0 : 1);
	};
	const auto Picture = [](const FString& Name)
	{
		FString Dir;
		if (FParse::Value(FCommandLine::Get(), TEXT("S47MidnightShots="), Dir)) FScreenshotRequest::RequestScreenshot(Dir / (Name + TEXT(".png")), true, false);
	};
	const auto Look = [&](const FVector2D& Stand, const FVector& Target3)
	{
		if (FVector2D::Distance(FVector2D(Clerk->Pos.X, Clerk->Pos.Z), Stand) > .045) Clerk->Place(Stand.X, Stand.Y, 0.);
		const FVector D = S47Three::ToUE(Target3) - Clerk->EyeUE();
		Clerk->Yaw = FMath::Atan2(-D.X, -D.Y); Clerk->Pitch = FMath::Atan2(D.Z, FVector2D(D.X, D.Y).Size());
	};
	// Away from everything: the clerk at the till facing the back wall of the shop.
	const FVector Away3(P.Till.X - 3., Ctx.Floor + 1.4, P.Till.Y + 4.);
	const FVector AwayEast(P.Till.X + 4., Ctx.Floor + 1.4, P.Till.Y - 1.); // (the hairy one is west and north of the shop)
	if (Now - ProbeBegan > 170.) { End(false, FString::Printf(TEXT("timed out at stage %d"), ProbeStage)); return; }
	const EGuest Want = Night >= S47MidnightOdd::GuestFrom(EGuest::Hairy) ? EGuest::Hairy : Night >= S47MidnightOdd::GuestFrom(EGuest::Singer) ? EGuest::Singer : EGuest::Shirt;
	const FString Id = S47MidnightOdd::GuestId(Want);
	switch (ProbeStage)
	{
	case 0:
		if (!S47MidnightOdd::On()) { End(false, TEXT("needs s47.caliche.OddVisitors 1")); return; }
		Look(P.Till, Away3);
		ProbeCredit = Credit;
		ForceForTest(Want);
		ProbeStage = 1; ProbeMark = Now;
		return;
	case 1:
		// Arrived (the singer once he is out of his car); while here, nothing else may start.
		Look(P.Till, Want == EGuest::Hairy ? AwayEast : Away3);
		if (!Body.IsValid() || (Phase != EPhase::Here && Phase != EPhase::Yard)) { if (Now - ProbeMark > 100.) End(false, TEXT("never arrived")); return; }
		if (P.OthersCalm && P.OthersCalm()) { End(false, TEXT("the glimpses or the restless customers would start with a guest in")); return; }
		if (Want == EGuest::Singer && !(P.HuntHeld && P.HuntHeld())) { End(false, TEXT("the hunt's warning would run with the singer here")); return; }
		ProbeStage = 2; ProbeMark = Now;
		return;
	case 2:
		if (Want == EGuest::Shirt)
		{
			Look(P.Till, Ctx.CounterTop + FVector(.22, .01, .02));
			Picture(TEXT("odd-shirt-at-till"));
			if (Prompt() != S47MidnightOddLocal::ShirtSell) { if (Now - ProbeMark > 10.) End(false, FString::Printf(TEXT("the till prompt is \"%s\""), *Prompt())); return; }
			Use();
			if (Deal != EDeal::Sold || !Pin.IsValid() || Credit - ProbeCredit != S47MidnightOdd::WaterCents) { End(false, TEXT("the sale left no pin or no cash")); return; }
			ProbeStage = 3; ProbeMark = Now;
			return;
		}
		if (Want == EGuest::Singer)
		{
			Look(P.Forecourt, FVector(At.X, GroundAt(At) + 1.6, At.Y));
			Picture(TEXT("odd-singer-at-pump"));
			Age = FMath::Max(Age, S47MidnightOdd::SingFor); // the song cut short for the route
			Look(P.Till, Away3);
			ProbeStage = 3; ProbeMark = Now;
			return;
		}
		// The hairy one: on the rear-door camera, then the container, then a shot at it.
		{
			const auto& Rear = S47MidnightWatch::Cameras[1];
			CameraFrame(Rear.Mount, Rear.Aim, 78.);
			if (!bSeenOnCamera) { if (Now - ProbeMark > 10.) End(false, TEXT("not on the rear camera")); return; }
			Look(P.Till, AwayEast);
			ProbeStage = 3; ProbeMark = Now;
			return;
		}
	case 3:
		Look(P.Till, Want == EGuest::Hairy ? AwayEast : Away3);
		if (Want == EGuest::Shirt)
		{
			if (Phase != EPhase::Done) { if (Now - ProbeMark > 20.) End(false, TEXT("he never left")); return; }
			const TArray<FString> Lines = ReportLines();
			if (Lines.IsEmpty() || !Lines[0].Contains(TEXT("without a card")) || !Card.bPin || Card.Seen[0] < 1) { End(false, TEXT("no audit line or no pin on the card")); return; }
			End(true, FString::Printf(TEXT("night %d shirt sold for cash, pin on the counter, till +$%d.%02d; report \"%s\""), Night,
				S47MidnightOdd::WaterCents / 100, S47MidnightOdd::WaterCents % 100, *Lines[0]));
			return;
		}
		if (Want == EGuest::Singer)
		{
			if (!Tip.IsValid()) { if (Now - ProbeMark > 40.) End(false, TEXT("no tip at the pump")); return; }
			ProbeStage = 4; ProbeMark = Now;
			return;
		}
		if (!bTipped || PilesLeft != S47MidnightOdd::SpillPiles) { if (Now - ProbeMark > 60.) End(false, TEXT("the container was never knocked open")); return; }
		if (CleanupCents() != S47MidnightOdd::SpillCents) { End(false, TEXT("no cleanup charge for the torn bags")); return; }
		ProbeStage = 4; ProbeMark = Now;
		return;
	case 4:
		if (Want == EGuest::Singer)
		{
			Look(P.Pump[Pump - 1], Ctx.PumpNozzle[Pump - 1]);
			if (Prompt() != S47MidnightOddLocal::TipPrompt) { if (Now - ProbeMark > 10.) End(false, FString::Printf(TEXT("the pump prompt is \"%s\""), *Prompt())); return; }
			Use();
			if (Credit - ProbeCredit != S47MidnightOdd::TipCents) { End(false, TEXT("the tip paid nothing")); return; }
			ProbeStage = 5; ProbeMark = Now;
			return;
		}
		// The hairy one by the container: a shot, then the bags.
		if (Body.IsValid() && Phase == EPhase::Bin)
		{
			Look(P.Forecourt, FVector(At.X, GroundAt(At) + 1.5, At.Y));
			Picture(TEXT("odd-hairy-at-container"));
			if (!Shot()) { if (Now - ProbeMark > 10.) End(false, TEXT("the shot never met it")); return; }
		}
		else if (!bShotAt) { bSpook = true; UE_LOG(LogS47MidnightOdd, Display, TEXT("S47 Midnight: odd route: nothing to shoot at the container, the spook is set by hand")); }
		ProbeStage = 5; ProbeMark = Now;
		return;
	case 5:
		if (Want == EGuest::Singer)
		{
			Look(P.Till, Away3);
			if (HoldsHunt()) { if (Now - ProbeMark > 40.) End(false, TEXT("the car never left")); return; }
			const TArray<FString> Lines = ReportLines();
			End(true, FString::Printf(TEXT("night %d singer at pump %d sang%s, warning held while here, tip $5.00 taken; report \"%s\""), Night, Pump,
				Song.IsValid() || bSang ? TEXT("") : TEXT(" (no record staged)"), Lines.IsEmpty() ? TEXT("") : *Lines[0]));
			return;
		}
		{
			// Pick up every torn bag from where it lies.
			for (auto& Bag : Piles)
			{
				if (!Bag.IsValid()) continue;
				const FVector Top = S47Three::ToThree(Bag->GetComponentLocation());
				const FVector2D Stand(Top.X + 1.2, Top.Z);
				Clerk->Place(Stand.X, Stand.Y, 0.);
				Look(Stand, Top + FVector(0., .06, 0.));
				if (!Use()) { if (Now - ProbeMark > 20.) End(false, FString::Printf(TEXT("cannot pick up the bag at %.2f,%.2f (prompt \"%s\")"), Top.X, Top.Z, *Prompt())); }
				return;
			}
			if (PilesLeft > 0 || CleanupCents() != 0) { End(false, TEXT("bags still on the ground")); return; }
			if (!SpookPending()) { End(false, TEXT("the shot did not spook the next local")); return; }
			const TArray<FString> Lines = ReportLines();
			End(true, FString::Printf(TEXT("night %d hairy on the rear camera, container knocked open, %s, %d bags picked up, next local spooked; report \"%s\""),
				Night, bShotAt ? TEXT("shot at and gone") : TEXT("gone before the shot"), S47MidnightOdd::SpillPiles, *FString::Join(Lines, TEXT(" / "))));
			return;
		}
	default: return;
	}
}
#endif
