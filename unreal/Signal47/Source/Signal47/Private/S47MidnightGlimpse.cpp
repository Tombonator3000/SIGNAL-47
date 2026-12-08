// S6 GLIMPSES (round 3, 8 Dec 2026): see S47MidnightGlimpse.h.
#include "S47MidnightGlimpse.h"
#include "S47CreatureClips.h"
#include "S47Main.h"
#include "S47MidnightStation.h"
#include "S47MidnightStaffRoom.h" // STAFF ROOM
#include "S47MidnightWatch.h"
#include "S47Three.h"
#include "S47TripoCreature.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MidnightGlimpse, Log, All);

namespace S47MidnightGlimpseLocal
{
	TAutoConsoleVariable<int32> CVarGlimpses(TEXT("s47.caliche.Glimpses"), 1,
		TEXT("S6 (round 3, 8 Dec): 1 creatures are glimpsed in ordinary play, at most two a night by the card's seed: a figure crossing the road ")
		TEXT("(nights 1 and 2), a face at the till window that walks off once looked at (from 3), and from 5 a customer at the end of the aisles ")
		TEXT("only on the sales-floor camera, something crawling between the pumps, something under the parked sedan, and from 9 somebody behind ")
		TEXT("the clerk on the sales-floor camera. One that was seen is told in one quiet line, and the night's hunt starts where it was (from ")
		TEXT("night 5 wearing its body); an unseen one costs nothing. Never during a hunt, a turn, a power cut or a paper. 0 as D319 (none)."));
	uint32 Mix(uint32 V) { V ^= V >> 16; V *= 0x7feb352du; V ^= V >> 15; V *= 0x846ca68bu; return V ^ (V >> 16); }
	template<class T> T* Component(AS47Web* W)
	{
		T* C = NewObject<T>(W);
		W->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(W->GetRootComponent());
		C->RegisterComponent();
		return C;
	}
	// Only the station watch shows it (and it throws no shadow the clerk could see).
	void CaptureOnly(UPrimitiveComponent* C, bool bOnly)
	{
		if (!C || C->bVisibleInSceneCaptureOnly == bOnly) return;
		C->SetVisibleInSceneCaptureOnly(bOnly);
		if (bOnly) C->SetCastShadow(false);
	}
	const TCHAR* const ShadowMan = TEXT("/Game/Licensed/TripoNPC/SM_Tripo_shadow_man_v2.SM_Tripo_shadow_man_v2");
	const TCHAR* const Crawler = TEXT("/Game/Licensed/TripoNPC/SM_Tripo_crawler.SM_Tripo_crawler");
	// The road in front of the station (the souvenir shop is across it at x 8025): from the station's side to the far verge, past
	// the souvenir porch lamps. The hunt from a road glimpse starts at the forecourt's road edge.
	const FVector2D RoadA(8003.5, 2061.0), RoadB(8021.5, 2063.5), RoadHunt(7997.5, 2062.0);
	// How far and how squarely the clerk must look (cm, cosine): far things need a straight look, near ones less.
	double Reach(S47MidnightGlimpse::EKind Kind)
	{
		using S47MidnightGlimpse::EKind;
		switch (Kind)
		{
		case EKind::Road: return 4500.;
		case EKind::Window: return 1500.;
		case EKind::Pumps: return 3000.;
		case EKind::UnderCar: return 800.;
		case EKind::Aisle:
		case EKind::Behind: return 0.;
		}
		return 0.;
	}
	double MinDot(S47MidnightGlimpse::EKind Kind)
	{
		using S47MidnightGlimpse::EKind;
		switch (Kind)
		{
		case EKind::Road: return .94;
		case EKind::Window: return .85;
		case EKind::Pumps: return .90;
		case EKind::UnderCar: return .80;
		case EKind::Aisle:
		case EKind::Behind: return 1.1;
		}
		return 1.1;
	}
	const TCHAR* const Banned[] = { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("alien"),
		TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("cable"), TEXT("thermos"), TEXT("47") };
}

// ---------- pure ----------

bool S47MidnightGlimpse::On() { return S47MidnightGlimpseLocal::CVarGlimpses.GetValueOnGameThread() != 0; }

const TCHAR* S47MidnightGlimpse::KindId(EKind Kind)
{
	switch (Kind)
	{
	case EKind::Road: return TEXT("road");
	case EKind::Window: return TEXT("window");
	case EKind::Aisle: return TEXT("aisle");
	case EKind::Pumps: return TEXT("pumps");
	case EKind::UnderCar: return TEXT("undercar");
	case EKind::Behind: return TEXT("behind");
	}
	return TEXT("road");
}

bool S47MidnightGlimpse::CameraOnly(EKind Kind) { return Kind == EKind::Aisle || Kind == EKind::Behind; }
bool S47MidnightGlimpse::Inside(EKind Kind) { return Kind == EKind::Aisle || Kind == EKind::Behind; }
bool S47MidnightGlimpse::Near(EKind Kind) { return Kind != EKind::Road && Kind != EKind::Window; }

int32 S47MidnightGlimpse::FirstNight(EKind Kind)
{
	switch (Kind)
	{
	case EKind::Road: return 1;
	case EKind::Window: return WindowFrom;
	case EKind::Aisle:
	case EKind::Pumps:
	case EKind::UnderCar: return NearFrom;
	case EKind::Behind: return BehindFrom;
	}
	return 1;
}

S47MidnightGlimpse::FPlan S47MidnightGlimpse::PlanNight(int32 Seed, int32 InNight)
{
	FPlan P;
	const int32 N = FMath::Max(1, InNight);
	uint32 H = S47MidnightGlimpseLocal::Mix(uint32(Seed) * 2654435761u ^ uint32(N) * 40503u ^ 0x53364c47u);
	const auto Roll = [&H](int32 Range) { H = S47MidnightGlimpseLocal::Mix(H + 0x9e3779b9u); return int32(H % uint32(FMath::Max(1, Range))); };
	const auto Add = [&P](EKind K) { if (P.Num < MaxPerNight) P.Kind[P.Num++] = K; };
	P.Role = Roll(8);
	if (N < WindowFrom) Add(EKind::Road);
	else if (N < NearFrom) { if (Roll(2) == 0) Add(EKind::Road); Add(EKind::Window); }
	else
	{
		// The near ones; behind the clerk only from night 9, and then on at least half the nights.
		const EKind Pool[] = { EKind::Aisle, EKind::Pumps, EKind::UnderCar, EKind::Behind };
		const int32 Count = N >= BehindFrom ? 4 : 3;
		const int32 First = Roll(Count);
		if (N < TwoNearFrom) { Add(Roll(3) == 0 ? EKind::Road : EKind::Window); Add(Pool[First]); }
		else
		{
			int32 Second = Roll(Count - 1);
			if (Second >= First) ++Second;
			if (N >= BehindFrom && First != 3 && Second != 3 && Roll(2) == 0) Second = 3;
			Add(Pool[First]); Add(Pool[Second]);
		}
	}
	P.Due[0] = FirstDue + Roll(int32(FirstSpread));
	P.Due[1] = P.Due[0] + Gap + Roll(int32(GapSpread));
	return P;
}

S47MidnightTurn::EForm S47MidnightGlimpse::HuntForm(int32 Role, int32 InNight, int32 Seed, bool bTrueForm)
{
	return bTrueForm ? S47MidnightTurn::FormFor(Role, InNight, Seed, true) : S47MidnightTurn::EForm::PaleOne;
}

S47MidnightTurn::EForm S47MidnightGlimpse::StandForm(int32 Role, int32 InNight, int32 Seed, bool bTrueForm)
{
	return bTrueForm ? S47MidnightTurn::FormFor(Role, InNight, Seed, false) : S47MidnightTurn::EForm::PaleOne;
}

S47MidnightTurn::EForm S47MidnightGlimpse::CrawlForm(S47MidnightTurn::EForm Hunter)
{
	return Hunter == S47MidnightTurn::EForm::TallOne ? S47MidnightTurn::EForm::TallOne : S47MidnightTurn::EForm::Roswell;
}

FString S47MidnightGlimpse::Told(EKind Kind)
{
	switch (Kind)
	{
	case EKind::Road: return TEXT("Something crossed the road out past the pumps. It stopped to look at the shop.");
	case EKind::Window: return TEXT("The face at the till window is gone. Breath on the glass, outside.");
	case EKind::Aisle: return TEXT("CAM 01 had a customer at the end of the aisles. Nobody came in.");
	case EKind::Pumps: return TEXT("Something low went between the pumps, on all fours.");
	case EKind::UnderCar: return TEXT("Something under the sedan pulled itself back out of sight.");
	case EKind::Behind: return TEXT("On CAM 01, somebody stood behind you at the terminal.");
	}
	return {};
}

FString S47MidnightGlimpse::Cause(EKind Kind)
{
	switch (Kind)
	{
	case EKind::Road: return TEXT("Footsteps coming in off the road, where it crossed.");
	case EKind::Window: return TEXT("Footsteps outside the till window, where the face was.");
	case EKind::Aisle: return TEXT("Something is already standing in the aisles.");
	case EKind::Pumps: return TEXT("Something low comes out from between the pumps.");
	case EKind::UnderCar: return TEXT("Footsteps from where the sedan was parked.");
	case EKind::Behind: return TEXT("Footsteps in the service bay, behind the counter.");
	}
	return {};
}

FString S47MidnightGlimpse::ReportOf(EKind Kind)
{
	switch (Kind)
	{
	case EKind::Road: return TEXT("a figure crossing the road");
	case EKind::Window: return TEXT("a face at the till window");
	case EKind::Aisle: return TEXT("a customer on CAM 01 who never came in");
	case EKind::Pumps: return TEXT("something low between the pumps");
	case EKind::UnderCar: return TEXT("something under the sedan");
	case EKind::Behind: return TEXT("somebody behind the clerk on CAM 01");
	}
	return {};
}

void S47MidnightGlimpse::SelfTest(TFunctionRef<void(bool, const FString&)> Check)
{
	// The plan: at most MaxPerNight, never empty, far only on nights 1 and 2, nothing near before 5, behind only from 9, two near from 7,
	// no kind twice, times in order; the same card and night always give the same plan.
	bool Plans = true, Ramp = true, Same = true;
	int32 NearBy[3] = { 0, 0, 0 }, BehindSeen = 0;
	for (int32 Seed = 0; Seed < 300; ++Seed)
		for (int32 N = 1; N <= 16; ++N)
		{
			const FPlan P = PlanNight(Seed, N);
			const FPlan Q = PlanNight(Seed, N);
			Same &= P.Num == Q.Num && P.Role == Q.Role && P.Due[0] == Q.Due[0] && (P.Num < 1 || P.Kind[0] == Q.Kind[0]) && (P.Num < 2 || P.Kind[1] == Q.Kind[1]);
			Plans &= P.Num >= 1 && P.Num <= MaxPerNight && P.Role >= 0 && P.Role < 8 && P.Due[0] >= FirstDue && P.Due[1] > P.Due[0] + Gap - 1.;
			int32 NearHere = 0;
			for (int32 I = 0; I < P.Num; ++I)
			{
				Plans &= FirstNight(P.Kind[I]) <= N;
				if (N < WindowFrom) Plans &= P.Kind[I] == EKind::Road;
				NearHere += Near(P.Kind[I]) ? 1 : 0;
				BehindSeen += P.Kind[I] == EKind::Behind ? 1 : 0;
				if (I > 0) Plans &= P.Kind[I] != P.Kind[0];
			}
			Ramp &= N < NearFrom ? NearHere == 0 : N < TwoNearFrom ? NearHere == 1 : NearHere == 2;
			NearBy[N < NearFrom ? 0 : N < BehindFrom ? 1 : 2] += NearHere;
		}
	Check(Plans && Same, TEXT("Caliche glimpses: one or two a night by seed, the road on 1 and 2, the window from 3, near from 5, behind from 9, never twice"));
	Check(Ramp && NearBy[0] == 0 && BehindSeen > 300 * 8 / 2 - 1,
		FString::Printf(TEXT("Caliche glimpses: close contact none before night 5, one on 5 and 6, two from 7 (behind the clerk %d times over nights 9 to 16)"), BehindSeen));
	// The bodies: S1's table, so the thing glimpsed is the thing that hunts; every crawler and hunter has its own clips.
	bool Bodies = true;
	for (int32 Role = 0; Role < 8; ++Role)
		for (int32 N = 1; N <= 16; ++N)
			for (int32 Seed : { 3, 47, 512 })
			{
				const S47MidnightTurn::EForm H = HuntForm(Role, N, Seed, true);
				Bodies &= S47MidnightTurn::CanHunt(H) && H == S47MidnightTurn::FormFor(Role, N, Seed, true);
				Bodies &= S47MidnightTurn::Rigged(CrawlForm(H)) && StandForm(Role, N, Seed, true) == S47MidnightTurn::FormFor(Role, N, Seed, false);
				Bodies &= HuntForm(Role, N, Seed, false) == S47MidnightTurn::EForm::PaleOne && StandForm(Role, N, Seed, false) == S47MidnightTurn::EForm::PaleOne;
				if (N < S47MidnightTurn::FirstNight) Bodies &= H == S47MidnightTurn::EForm::PaleOne;
			}
	Check(Bodies, TEXT("Caliche glimpses: the glimpsed body is S1's hunter for the role and night (the Pale One with TrueForm off or before night 5)"));
	// What is said: short, every kind, none of the banned words; camera ones are exactly the inside ones.
	bool Words = true;
	for (int32 K = 0; K < KindCount; ++K)
	{
		const EKind Kind = EKind(K);
		for (const FString& Line : { Told(Kind), Cause(Kind), ReportOf(Kind) })
		{
			Words &= !Line.IsEmpty() && Line.Len() <= 90;
			for (const TCHAR* Word : S47MidnightGlimpseLocal::Banned) Words &= !Line.Contains(Word);
		}
		Words &= CameraOnly(Kind) == Inside(Kind) && FString(KindId(Kind)).Len() > 0;
		Words &= S47MidnightGlimpseLocal::Reach(Kind) > 0. || CameraOnly(Kind);
	}
	Check(Words, TEXT("Caliche glimpses: a quiet line, a cause and a report entry for every kind, short and without banned words"));
}

// ---------- the glimpse ----------

FS47MidnightGlimpse::~FS47MidnightGlimpse() { Remove(); }

void FS47MidnightGlimpse::Bind(FContext In) { Ctx = MoveTemp(In); }

void FS47MidnightGlimpse::Clear()
{
	Remove();
	Plan = S47MidnightGlimpse::FPlan();
	Next = Night = Punch = 0;
	Clock = CalmFor = Age = Hold = InSight = Speed = Stood = 0.;
	LastFrame = SeenAt = -1.;
	bSeen = bSeenThis = bHuntBegun = bToldPending = bToldTonight = bForcedDone = bForced = bHeadlightsTonight = false;
	Shown = 0;
	Phase = EPhase::Off;
	Report.Reset();
	Route.Reset();
}

void FS47MidnightGlimpse::Begin(int32 Seed, int32 InNight, int32 InPunch)
{
	Clear();
	Night = FMath::Max(1, InNight); Punch = InPunch;
	if (!S47MidnightGlimpse::On()) return;
	Plan = S47MidnightGlimpse::PlanNight(Seed, Night);
	UE_LOG(LogS47MidnightGlimpse, Display, TEXT("S47 Midnight: glimpse plan night=%d %s%s%s at %.0f s, role %s, hunter %s"), Night,
		S47MidnightGlimpse::KindId(Plan.Kind[0]), Plan.Num > 1 ? TEXT(", then ") : TEXT(""), Plan.Num > 1 ? S47MidnightGlimpse::KindId(Plan.Kind[1]) : TEXT(""),
		Plan.Due[0], S47MidnightTurn::RoleId(Plan.Role),
		S47MidnightTurn::FormId(S47MidnightGlimpse::HuntForm(Plan.Role, Night, Punch, S47MidnightTurn::On())));
}

double FS47MidnightGlimpse::GroundAt(const FVector2D& P) const
{
	return Ctx.M && Ctx.M->Player ? Ctx.M->Player->GroundAt(P.X, P.Y, Ctx.Floor) : Ctx.Floor;
}

bool FS47MidnightGlimpse::HasBody() const { return Root.IsValid() || Static.IsValid(); }

void FS47MidnightGlimpse::Remove()
{
	if (Rig)
	{
		for (auto& G : Rig->Glints) if (G.IsValid()) G->DestroyComponent();
		if (Rig->Mesh.IsValid()) Rig->Mesh->DestroyComponent();
		Rig.Reset();
	}
	if (Root.IsValid()) Root->DestroyComponent();
	if (Static.IsValid()) Static->DestroyComponent();
	Root.Reset(); Static.Reset();
	bMoving = false;
}

bool FS47MidnightGlimpse::Build(EBody What, S47MidnightTurn::EForm WhatForm, bool bOnCameraOnly)
{
	Remove();
	AS47Web* W = Ctx.M ? Ctx.M->Web.Get() : nullptr;
	if (!W) return false;
	Body = What; Form = WhatForm; Scale = 1.; Hover = 0.; bCameraOnly = bOnCameraOnly;
	FString Skin, Clips, StaticPath = S47MidnightGlimpseLocal::ShadowMan;
	double HeightM = 0.;
	switch (What)
	{
	case EBody::Form:
	{
		const S47MidnightTurn::FBody B = S47MidnightTurn::BodyOf(WhatForm);
		if (B.Skin) { Skin = B.Skin; Clips = B.Clips; }
		if (B.Static) StaticPath = B.Static;
		HeightM = B.HeightM; Hover = B.HoverM;
		break;
	}
	case EBody::Local:
	{
		// The customer it wore: one of the eight locals, with their own clips (the static figure in a build without them).
		const FString Name = S47MidnightTurn::RoleId(Plan.Role);
		Skin = FString(TEXT("/Game/Licensed/TripoNPC/Rigged/SK_Tripo_")) + Name + TEXT(".SK_Tripo_") + Name;
		Clips = FString(TEXT("/Game/Licensed/TripoNPC/Rigged/A_Tripo_")) + Name + TEXT("_");
		StaticPath = FString(TEXT("/Game/Licensed/TripoNPC/SM_Tripo_")) + Name + TEXT(".SM_Tripo_") + Name;
		break;
	}
	case EBody::Crab:
		Skin = S47KindBody::Old; StaticPath = S47MidnightGlimpseLocal::Crawler; HeightM = .72;
		break;
	}
	if (!Skin.IsEmpty())
		if (USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *Skin, nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			Root = S47MidnightGlimpseLocal::Component<USceneComponent>(W);
			Rig = MakeUnique<FS47TripoCreature>();
			const FName Unique = MakeUniqueObjectName(W, UPoseableMeshComponent::StaticClass(), TEXT("CalicheGlimpse"));
			bool bReady = false;
			if (Rig->Build(W, Root.Get(), Unique.ToString(), *Skin))
			{
				Rig->Mesh->SetRelativeRotation(FRotator::ZeroRotator);
				if (What == EBody::Crab) { Scale = .72; bReady = true; }
				else
				{
					if (!Rig->Clips) Rig->Clips = FS47ClipBank::For(Mesh, *Rig, *Clips);
					bReady = Rig->Clips.IsValid();
				}
			}
			if (bReady)
			{
				S47MidnightGlimpseLocal::CaptureOnly(Rig->Mesh.Get(), bCameraOnly);
				for (auto& G : Rig->Glints) S47MidnightGlimpseLocal::CaptureOnly(G.Get(), bCameraOnly);
				return true;
			}
			Remove();
		}
	// Static: stands still only (the caller refuses one for a glimpse that moves).
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *StaticPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Mesh) Mesh = LoadObject<UStaticMesh>(nullptr, S47MidnightGlimpseLocal::ShadowMan, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Mesh) return false;
	auto* C = S47MidnightGlimpseLocal::Component<UStaticMeshComponent>(W);
	C->SetStaticMesh(Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (HeightM > 0.) C->SetWorldScale3D(FVector(HeightM * 100. / FMath::Max(1., Mesh->GetBoundingBox().GetSize().Z)));
	S47MidnightGlimpseLocal::CaptureOnly(C, bCameraOnly);
	Static = C;
	return true;
}

double FS47MidnightGlimpse::HeadHeight() const
{
	if (Body == EBody::Crab) return .35;
	if (Body == EBody::Local) return 1.55;
	const double Tall = S47MidnightTurn::BodyOf(Form).HeightM;
	return Hover + Tall * (Kind == S47MidnightGlimpse::EKind::Pumps ? .55 : .88);
}

void FS47MidnightGlimpse::Face(const FVector2D& Toward)
{
	const FVector2D D = Toward - At;
	if (D.SizeSquared() > 1e-6) Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
}

bool FS47MidnightGlimpse::Walk(double Dt)
{
	double Remain = Speed * Dt;
	const FVector2D Old = At;
	while (Remain > 0. && !Route.IsEmpty())
	{
		const FVector2D D = Route[0] - At;
		const double Dist = D.Size();
		if (Dist > .001) Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
		if (Dist > Remain) { At += D * (Remain / Dist); break; }
		At = Route[0]; Route.RemoveAt(0, 1, EAllowShrinking::No); Remain -= Dist;
	}
	bMoving = !Old.Equals(At, .0002);
	return bMoving;
}

void FS47MidnightGlimpse::Draw(double)
{
	if (!Ctx.M || !Ctx.M->Player) return;
	const double Now = Ctx.M->Player->GetWorld()->GetTimeSeconds();
	const double Lift = Hover > 0. ? Hover + .05 * FMath::Sin(Now * 1.7) : 0.;
	const FVector World = S47Three::ToUE(At.X, GroundAt(At) + Lift, At.Y);
	const FRotator Rot(0., Yaw - 90., 0.);
	if (Rig && Root.IsValid())
	{
		Root->SetWorldTransform(FTransform(Rot, World, FVector(Scale)));
		if (Body == EBody::Crab)
		{
			FS47CrabPose Pose;
			Pose.Clock = Now;
			Pose.Mode = bMoving ? (Speed > 1.2 ? ES47CrabMode::Run : ES47CrabMode::Walk) : ES47CrabMode::Idle;
			Rig->ApplyCrab(Pose);
		}
		else if (Rig->Clips)
		{
			const FS47ClipBank& Bank = *Rig->Clips;
			FS47ClipPose Pose;
			Pose.Clock = Now;
			// Watching: the Tall One's observe; the customer at the end of the aisles looks round; else what it stands in.
			Pose.Stand = Bank.Has(ES47Clip::Observe) ? ES47Clip::Observe
				: Kind == S47MidnightGlimpse::EKind::Aisle && Bank.Has(ES47Clip::LookAround) ? ES47Clip::LookAround : Bank.Standing();
			ES47Clip Move = ES47Clip::Walk;
			if (Kind == S47MidnightGlimpse::EKind::Pumps && Bank.Has(ES47Clip::Sneak)) Move = ES47Clip::Sneak;
			if (Speed > 2. && Bank.Has(ES47Clip::Run)) Move = ES47Clip::Run;
			Pose.Move = bMoving ? Move : Pose.Stand;
			Rig->PlayClips(Pose);
		}
		for (auto& G : Rig->Glints) S47MidnightGlimpseLocal::CaptureOnly(G.Get(), bCameraOnly);
	}
	if (Static.IsValid()) Static->SetWorldLocationAndRotation(World, Rot);
}

bool FS47MidnightGlimpse::InView(double ReachCm, double Dot) const
{
	if (!Ctx.M || !Ctx.M->Player || !HasBody() || bCameraOnly) return false;
	const FVector Eye = Ctx.M->Player->EyeUE();
	const FVector Head = S47Three::ToUE(At.X, GroundAt(At) + HeadHeight(), At.Y);
	const FVector To = Head - Eye;
	if (To.SizeSquared() > FMath::Square(ReachCm) || To.GetSafeNormal().Dot(Ctx.M->Player->ForwardUE()) < Dot) return false;
	FHitResult Block;
	return !FS47MidnightStation::VisibleSurface(Ctx.M, Eye, Head, Block, true);
}

FVector2D FS47MidnightGlimpse::HuntSpot(S47MidnightGlimpse::EKind What) const
{
	using S47MidnightGlimpse::EKind;
	switch (What)
	{
	case EKind::Road: return S47MidnightGlimpseLocal::RoadHunt;
	case EKind::Window: return S47MidnightStaffRoom::IsWindowSpot(At) ? At : Ctx.WindowSpot; // STAFF ROOM: the hunt starts where the face was
	case EKind::Aisle: return Ctx.AisleSpot;
	case EKind::Pumps: return At;
	case EKind::UnderCar:
	{
		// The far side of the sedan from the island, where it came out.
		FVector2D Car; int32 Pump = 0;
		if (Ctx.ParkedCar && Ctx.ParkedCar(Car, Pump)) return { Car.X + (Pump == 2 ? -1.5 : 1.5), Car.Y };
		return At;
	}
	case EKind::Behind: return Ctx.BayInside;
	}
	return At;
}

bool FS47MidnightGlimpse::CanHuntFrom(const FVector2D& Spot, bool bInside) const
{
	return !Ctx.Path || !Ctx.Path(Spot, bInside ? Ctx.AtTill : Ctx.DoorOutside).IsEmpty();
}

bool FS47MidnightGlimpse::StandAtEnd(double Dt)
{
	// Review 8 Dec: at the end of its way it stands and looks back instead of vanishing in plain sight; gone once the clerk looks
	// away, or after Linger. True: still here.
	bMoving = false;
	if (Ctx.M && Ctx.M->Player) Face(FVector2D(Ctx.M->Player->Pos.X, Ctx.M->Player->Pos.Z));
	Stood += Dt;
	if (Stood < S47MidnightGlimpse::Linger && InView(S47MidnightGlimpseLocal::Reach(Kind) * 1.5, .5)) return true;
	Gone();
	return false;
}

bool FS47MidnightGlimpse::Start(S47MidnightGlimpse::EKind What)
{
	using S47MidnightGlimpse::EKind;
	if (!Ctx.M || !Ctx.M->Player) return false;
	Kind = What; bSeenThis = false; InSight = Age = Hold = Stood = 0.; SeenAt = -1.; Route.Reset(); bMoving = false; Speed = 0.;
	const bool bTrueForm = S47MidnightTurn::On();
	const S47MidnightTurn::EForm Hunter = S47MidnightGlimpse::HuntForm(Plan.Role, Night, Punch, bTrueForm);
	const S47MidnightTurn::EForm Stander = S47MidnightGlimpse::StandForm(Plan.Role, Night, Punch, bTrueForm);
	const FVector2D Clerk(Ctx.M->Player->Pos.X, Ctx.M->Player->Pos.Z);
	bool bBuilt = false, bMoves = false;
	switch (What)
	{
	case EKind::Road:
		bBuilt = Build(EBody::Form, Hunter, false); bMoves = true;
		At = RoadFrom.IsZero() ? S47MidnightGlimpseLocal::RoadA : RoadFrom;
		Route = { RoadTo.IsZero() ? S47MidnightGlimpseLocal::RoadB : RoadTo };
		Speed = 1.25; Face(Route[0]);
		break;
	case EKind::Window:
		bBuilt = Build(EBody::Form, Stander, false);
		At = Ctx.WindowSpot; S47MidnightStaffRoom::WindowGlimpseSpot(Clerk, At); Face(Clerk); // STAFF ROOM: in the staff room, at its window
		break;
	case EKind::Aisle:
		bBuilt = Build(EBody::Local, Hunter, true);
		At = Ctx.AisleSpot; Face(FVector2D(Ctx.SalesCamera.X, Ctx.SalesCamera.Z));
		break;
	case EKind::Pumps:
	{
		FVector2D Car; int32 Pump = 0;
		const bool bCar = Ctx.ParkedCar && Ctx.ParkedCar(Car, Pump);
		// Along the island on the side the sedan is not, from the south end of the canopy light to the north end of the island.
		const double Lane = bCar && Pump == 2 ? Ctx.IslandX + 1.85 : Ctx.IslandX - 1.85;
		bBuilt = Build(EBody::Form, S47MidnightGlimpse::CrawlForm(Hunter), false); bMoves = true;
		At = { Lane, Ctx.ParkZ - 4.2 }; Route = { FVector2D(Lane, Ctx.ParkZ + 4.6) };
		Speed = .8; Face(Route[0]);
		break;
	}
	case EKind::UnderCar:
	{
		FVector2D Car; int32 Pump = 0;
		if (!Ctx.ParkedCar || !Ctx.ParkedCar(Car, Pump)) return false;
		// Half under the sedan on the island's side, by the front wheel, facing out toward the pump.
		const double Side = Pump == 2 ? -1. : 1.;
		bBuilt = Build(EBody::Crab, Hunter, false);
		At = { Car.X - Side * 1.0, Car.Y + 1.25 }; Face(FVector2D(At.X - Side, At.Y));
		break;
	}
	case EKind::Behind:
		bBuilt = Build(EBody::Form, Stander, true);
		At = Ctx.BehindSpot; Face(Clerk);
		break;
	}
	// Static figures only stand still; never on top of another figure (review 8 Dec: the G-05 eyes at the till window).
	if (!bBuilt || (bMoves && !Rig) || (Ctx.Taken && Ctx.Taken(At))) { Remove(); return false; }
	Phase = EPhase::Showing; ++Shown;
	Draw(0.);
	UE_LOG(LogS47MidnightGlimpse, Display, TEXT("S47 Midnight: glimpse shows %s night=%d body=%s at=%.2f,%.2f cameraOnly=%d"), S47MidnightGlimpse::KindId(Kind), Night,
		Body == EBody::Local ? S47MidnightTurn::RoleId(Plan.Role) : Body == EBody::Crab ? TEXT("crawler") : S47MidnightTurn::FormId(Form), At.X, At.Y, bCameraOnly);
	return true;
}

void FS47MidnightGlimpse::Seen(bool bOnCamera)
{
	if (bSeenThis) return;
	bSeenThis = bSeen = true;
	SeenKind = Kind;
	SeenStart = HuntSpot(Kind);
	SeenAt = Ctx.M && Ctx.M->Player ? Ctx.M->Player->GetWorld()->GetTimeSeconds() : 0.;
	Report.AddUnique(S47MidnightGlimpse::ReportOf(Kind));
	// From night 5 it names the hunter's body (S1), unless a turn already has.
	bool bPinned = false;
	if (Night >= S47MidnightTurn::FirstNight)
		bPinned = S47MidnightTurn::PinHunter(S47MidnightGlimpse::HuntForm(Plan.Role, Night, Punch, S47MidnightTurn::On()));
	UE_LOG(LogS47MidnightGlimpse, Display, TEXT("S47 Midnight: glimpse seen %s night=%d onCamera=%d at=%.2f,%.2f hunt from %.2f,%.2f hunter %s%s"),
		S47MidnightGlimpse::KindId(Kind), Night, bOnCamera, At.X, At.Y, SeenStart.X, SeenStart.Y,
		S47MidnightTurn::FormId(S47MidnightGlimpse::HuntForm(Plan.Role, Night, Punch, S47MidnightTurn::On())), bPinned ? TEXT(" (named)") : TEXT(""));
}

void FS47MidnightGlimpse::Gone()
{
	const bool bWas = bSeenThis;
	Remove();
	Phase = EPhase::Off;
	++Next;
	if (bWas) bToldPending = true;
	if (bForced) bForcedDone = true;
	bSeenThis = false;
	UE_LOG(LogS47MidnightGlimpse, Display, TEXT("S47 Midnight: glimpse gone %s seen=%d"), S47MidnightGlimpse::KindId(Kind), bWas);
}

void FS47MidnightGlimpse::Settle()
{
	CalmFor = 0.;
	// A paper is up: one in the open is taken away (unseen it comes again after the calm). The station watch is not a paper.
	if ((Phase == EPhase::Showing || Phase == EPhase::Leaving) && !bCameraOnly)
	{
		if (bSeenThis) Gone();
		else { Remove(); Phase = EPhase::Off; }
	}
}

void FS47MidnightGlimpse::StepShown(double Dt)
{
	using S47MidnightGlimpse::EKind;
	Age += Dt;
	const FVector2D Clerk = Ctx.M && Ctx.M->Player ? FVector2D(Ctx.M->Player->Pos.X, Ctx.M->Player->Pos.Z) : At;
	if (!bSeenThis)
	{
		InSight = InView(S47MidnightGlimpseLocal::Reach(Kind), S47MidnightGlimpseLocal::MinDot(Kind)) ? InSight + Dt : 0.;
		if (InSight >= S47MidnightGlimpse::SeenAfter)
		{
			Seen(false);
			switch (Kind)
			{
			case EKind::Road: Hold = S47MidnightGlimpse::RoadPause; break;
			case EKind::Window: Hold = S47MidnightGlimpse::WindowHold; break;
			case EKind::Pumps: Speed = 2.6; break;
			case EKind::UnderCar: Hold = S47MidnightGlimpse::CarHold; break;
			case EKind::Aisle:
			case EKind::Behind: break;
			}
		}
	}
	switch (Kind)
	{
	case EKind::Road:
		// Seen: it stops in the road and turns to the shop, then walks on into the dark.
		if (Hold > 0.) { Hold -= Dt; bMoving = false; Face(Clerk); return; }
		Walk(Dt);
		if (Route.IsEmpty()) Gone();
		return;
	case EKind::Window:
		if (!bSeenThis) { Face(Clerk); bMoving = false; if (Age > 25.) Gone(); return; }
		if (Hold > 0.) { Hold -= Dt; return; }
		if (Rig)
		{
			// Looked at: it turns and walks off out of the window into the forecourt dark; gone once the clerk looks away
			// (review 8 Dec: it no longer vanishes mid-stride in plain sight).
			if (Phase == EPhase::Showing) { Phase = EPhase::Leaving; Age = 0.; Route = { At + FVector2D(5., -.8) }; Speed = 1.4; }
			Walk(Dt);
			if (Route.IsEmpty()) StandAtEnd(Dt);
			else if (Age > 1. && !InView(S47MidnightGlimpseLocal::Reach(Kind) * 1.5, .5)) Gone();
		}
		// A figure that cannot walk is gone the moment the clerk looks away (or after six seconds of staring).
		else if (!InView(S47MidnightGlimpseLocal::Reach(Kind) * 1.5, .5) || Age > 6.) Gone();
		return;
	case EKind::Pumps:
		Walk(Dt);
		if (Route.IsEmpty()) { if (bSeenThis) StandAtEnd(Dt); else Gone(); }
		return;
	case EKind::UnderCar:
	{
		FVector2D Car; int32 Pump = 0;
		const bool bCar = Ctx.ParkedCar && Ctx.ParkedCar(Car, Pump);
		if (!bSeenThis) { bMoving = false; if (!bCar || Age > 60.) Gone(); return; }
		if (Hold > 0.) { Hold -= Dt; return; }
		// Seen: it pulls itself back under the sedan.
		if (Phase == EPhase::Showing) { Phase = EPhase::Leaving; Age = 0.; Route = { bCar ? Car : At }; Speed = 1.6; }
		// Review 8 Dec: the static crawler (a build without the rig) never slides; it is gone once the clerk looks away.
		if (!Rig) { if (!bCar || Age > S47MidnightGlimpse::Linger || !InView(S47MidnightGlimpseLocal::Reach(Kind) * 1.5, .5)) Gone(); return; }
		Walk(Dt);
		if (Age > .7 || Route.IsEmpty()) Gone();
		return;
	}
	case EKind::Aisle:
	case EKind::Behind:
		return;
	}
}

void FS47MidnightGlimpse::Step(double Dt)
{
	using S47MidnightGlimpse::EKind;
	if (!S47MidnightGlimpse::On())
	{
		if (Phase != EPhase::Off) { Remove(); Phase = EPhase::Off; }
		return;
	}
	if (Dt <= 0. || !Ctx.M || !Ctx.M->Player) return;
	Clock += Dt;
	const bool bCalm = !bHuntBegun && (!Ctx.Calm || Ctx.Calm());
	CalmFor = bCalm ? CalmFor + Dt : 0.;
	// Told quietly once it is gone (after the watch is closed for the camera ones).
	if (bToldPending && bCalm)
	{
		bToldPending = false; bToldTonight = true;
		if (Ctx.Say) Ctx.Say(S47MidnightGlimpse::Told(SeenKind));
	}
	if (Phase == EPhase::Showing || Phase == EPhase::Leaving)
	{
		if (!bCalm)
		{
			// Something else began: never stacked on it. Unseen, it comes again after the calm.
			if (bSeenThis) Gone(); else { Remove(); Phase = EPhase::Off; }
			return;
		}
		// D321 (S4): a car driving on the forecourt takes the crawler at the pumps and the one under a car away first (never run over,
		// never under a car pulling out); unseen, it comes again after.
		if ((Kind == EKind::Pumps || Kind == EKind::UnderCar) && Ctx.ForecourtBusy && Ctx.ForecourtBusy())
		{
			if (bSeenThis) Gone(); else { Remove(); Phase = EPhase::Off; }
			return;
		}
		if (bCameraOnly)
		{
			// The station watch closed (or the clerk left the terminal): gone from the picture.
			const double Now = Ctx.M->Player->GetWorld()->GetTimeSeconds();
			const bool bLeft = Kind == EKind::Behind && FVector2D::Distance(FVector2D(Ctx.M->Player->Pos.X, Ctx.M->Player->Pos.Z), Ctx.TerminalStand) > 1.6;
			if (Now - LastFrame > .6 || bLeft) { if (bSeenThis) Gone(); else { Remove(); Phase = EPhase::Armed; } }
			return;
		}
		StepShown(Dt);
		if (HasBody()) Draw(Dt);
		return;
	}
	if (Next >= Plan.Num) return;
	const EKind Due = Plan.Kind[Next];
	const double DueAt = Plan.Due[Next];
	if (Clock < DueAt) return;
	// Dropped if it never found its moment (under the car waits for a car all night).
	if (Due != EKind::UnderCar && Clock > DueAt + S47MidnightGlimpse::Expire)
	{
		UE_LOG(LogS47MidnightGlimpse, Display, TEXT("S47 Midnight: glimpse %s dropped, no moment for it"), S47MidnightGlimpse::KindId(Due));
		Phase = EPhase::Off; ++Next; return;
	}
	if (Phase == EPhase::Armed || CalmFor < S47MidnightGlimpse::CalmBefore) return;
	// S4: on a night with headlights the crossing waits for the next car (HeadlightsSweep).
	if (Due == EKind::Road && bHeadlightsTonight) return;
	if ((Due == EKind::Pumps || Due == EKind::UnderCar) && Ctx.ForecourtBusy && Ctx.ForecourtBusy()) return; // D321 (S4)
	// Under the car waits for a parked car (cheaply: nothing is loaded until there is one); a body that cannot be made is dropped
	// at once, never tried again every frame (review 8 Dec).
	if (Due == EKind::UnderCar)
	{
		FVector2D Car; int32 Pump = 0;
		if (!Ctx.ParkedCar || !Ctx.ParkedCar(Car, Pump)) return;
	}
	if (S47MidnightGlimpse::CameraOnly(Due)) { Kind = Due; Phase = EPhase::Armed; return; }
	if (!Start(Due)) { Phase = EPhase::Off; ++Next; }
}

void FS47MidnightGlimpse::HeadlightsSweep(const FVector2D& From, const FVector2D& Dir)
{
	if (!S47MidnightGlimpse::On()) return;
	bHeadlightsTonight = true;
	if (Phase != EPhase::Off || Next >= Plan.Num || Plan.Kind[Next] != S47MidnightGlimpse::EKind::Road || bHuntBegun) return;
	if (Clock < Plan.Due[Next] || CalmFor < S47MidnightGlimpse::CalmBefore || Dir.IsNearlyZero()) return;
	// Through the beam, 24 m ahead of the car, across its path.
	const FVector2D Ahead = Dir.GetSafeNormal(), Across(-Ahead.Y, Ahead.X), Centre = From + Ahead * 24.;
	RoadFrom = Centre - Across * 7.; RoadTo = Centre + Across * 7.;
	if (!Start(S47MidnightGlimpse::EKind::Road)) ++Next;
	RoadFrom = RoadTo = FVector2D::ZeroVector;
}

void FS47MidnightGlimpse::CameraFrame(const FVector& Mount, const FVector& Aim, double FovDegrees)
{
	using S47MidnightGlimpse::EKind;
	if (!S47MidnightGlimpse::On() || !Ctx.M || !Ctx.M->Player) return;
	const double Now = Ctx.M->Player->GetWorld()->GetTimeSeconds();
	LastFrame = Now;
	if (bHuntBegun || (Ctx.Calm && !Ctx.Calm())) return;
	const FVector Lens = S47Three::ToUE(Mount);
	const auto InPicture = [&](const FVector& Head)
	{
		if (!S47MidnightTurn::InPicture(Lens, S47Three::ToUE(Aim) - Lens, Head, FovDegrees)) return false;
		FHitResult Block;
		return !FS47MidnightStation::VisibleSurface(Ctx.M, Lens + (Head - Lens).GetSafeNormal() * 50., Head, Block, true);
	};
	// A camera glimpse takes its place when the watch is on (behind the clerk: only with the clerk at the terminal).
	if (Phase == EPhase::Armed && S47MidnightGlimpse::CameraOnly(Kind))
	{
		if (Kind == EKind::Behind && FVector2D::Distance(FVector2D(Ctx.M->Player->Pos.X, Ctx.M->Player->Pos.Z), Ctx.TerminalStand) > 1.6) return;
		if (!Start(Kind)) { Phase = EPhase::Off; ++Next; return; }
	}
	if (Phase != EPhase::Showing && Phase != EPhase::Leaving) return;
	const FVector Head = S47Three::ToUE(At.X, GroundAt(At) + HeadHeight(), At.Y);
	if (bCameraOnly)
	{
		Draw(0.);
		// D319 fix: behind the counter the cigarette canopy hides every head above about 1.85 m from CAM 01 (Cosmic 2.3 m, Flatwoods
		// 3 m); the picture still shows the body under it, so its upper chest (at most 1.6 m up) counts there too.
		const FVector Chest = S47Three::ToUE(At.X, GroundAt(At) + FMath::Min(HeadHeight() * .78, 1.6), At.Y);
		if (!bSeenThis) { if (InPicture(Head) || (Kind == EKind::Behind && InPicture(Chest))) Seen(true); }
		else if (Now - SeenAt >= S47MidnightGlimpse::CameraHold) Gone(); // the next picture shows the place empty
		return;
	}
	// The ones in the open count on the pump and sales-floor cameras too.
	if (!bSeenThis && InPicture(Head))
	{
		Seen(true);
		if (Kind == EKind::Pumps) Speed = 2.6;
		if (Kind == EKind::UnderCar) Hold = S47MidnightGlimpse::CarHold;
		if (Kind == EKind::Window) Hold = S47MidnightGlimpse::WindowHold;
		if (Kind == EKind::Road) Hold = S47MidnightGlimpse::RoadPause;
	}
}

bool FS47MidnightGlimpse::HuntStart(bool bMayStart, const FVector2D& Clerk, FVector2D& OutAt, bool& bOutInside, FString& OutCause)
{
	const bool bWasBegun = bHuntBegun;
	bHuntBegun = true;
	if (Phase != EPhase::Off) { Remove(); Phase = EPhase::Off; }
	if (bWasBegun || !S47MidnightGlimpse::On() || !bSeen) return false;
	const bool bIn = S47MidnightGlimpse::Inside(SeenKind);
	if (!bMayStart)
	{
		UE_LOG(LogS47MidnightGlimpse, Display, TEXT("S47 Midnight: glimpse %s seen, another start stands (relief, watcher, returned driver, finale or shared shift)"),
			S47MidnightGlimpse::KindId(SeenKind));
		return false;
	}
	if (bIn && FVector2D::Distance(Clerk, SeenStart) < S47MidnightGlimpse::MinInsideGap)
	{
		UE_LOG(LogS47MidnightGlimpse, Display, TEXT("S47 Midnight: glimpse %s seen, the clerk stands %.2f m from %.2f,%.2f, the hunt keeps its own start"),
			S47MidnightGlimpse::KindId(SeenKind), FVector2D::Distance(Clerk, SeenStart), SeenStart.X, SeenStart.Y);
		return false;
	}
	if (!CanHuntFrom(SeenStart, bIn))
	{
		UE_LOG(LogS47MidnightGlimpse, Display, TEXT("S47 Midnight: glimpse %s seen, no path from %.2f,%.2f, the hunt keeps its own start"),
			S47MidnightGlimpse::KindId(SeenKind), SeenStart.X, SeenStart.Y);
		return false;
	}
	OutAt = SeenStart; bOutInside = bIn; OutCause = S47MidnightGlimpse::Cause(SeenKind);
	UE_LOG(LogS47MidnightGlimpse, Display, TEXT("S47 Midnight: glimpse hunt start %s at=%.2f,%.2f inside=%d"), S47MidnightGlimpse::KindId(SeenKind), OutAt.X, OutAt.Y, bIn);
	return true;
}

FString FS47MidnightGlimpse::ReportLine() const
{
	if (!S47MidnightGlimpse::On() || Report.IsEmpty()) return {};
	return FString(TEXT("Seen on shift: ")) + FString::Join(Report, TEXT("; ")) + TEXT(".");
}

#if !UE_BUILD_SHIPPING
void FS47MidnightGlimpse::ForceForTest(S47MidnightGlimpse::EKind What)
{
	Remove();
	Phase = EPhase::Off;
	Plan.Num = 1; Plan.Kind[0] = What; Plan.Due[0] = Clock; Next = 0;
	CalmFor = S47MidnightGlimpse::CalmBefore; bHuntBegun = false; bForced = true; bForcedDone = false;
}

FVector FS47MidnightGlimpse::HeadForTest() const { return FVector(At.X, GroundAt(At) + HeadHeight(), At.Y); }

S47MidnightTurn::EForm FS47MidnightGlimpse::HunterForTest() const
{
	return S47MidnightGlimpse::HuntForm(Plan.Role, Night, Punch, S47MidnightTurn::On());
}

void FS47MidnightGlimpse::RevealForTest(bool bReveal)
{
	if (!bCameraOnly) return;
	if (Rig)
	{
		S47MidnightGlimpseLocal::CaptureOnly(Rig->Mesh.Get(), !bReveal);
		for (auto& G : Rig->Glints) S47MidnightGlimpseLocal::CaptureOnly(G.Get(), !bReveal);
	}
	S47MidnightGlimpseLocal::CaptureOnly(Static.Get(), !bReveal);
}

void FS47MidnightGlimpse::ProbeForTest(const FProbe& P)
{
	// glimpses-* routes: force tonight's kind, look at it the way a clerk would (from the till, the forecourt, the pump, or on CAM 01),
	// wait until it is gone and told, then start the hunt and read where the hunter stands and what it wears.
	using S47MidnightGlimpse::EKind;
	AS47Walker* Clerk = Ctx.M ? Ctx.M->Player.Get() : nullptr;
	if (!Clerk || ProbeStage < 0) return;
	const double Now = FPlatformTime::Seconds();
	if (ProbeBegan < 0.) ProbeBegan = Now;
	const auto End = [&](bool bOk, const FString& Detail)
	{
		ProbeStage = -1;
		if (bOk) UE_LOG(LogTemp, Display, TEXT("S47 Midnight glimpses PASS: %s"), *Detail);
		if (!bOk) UE_LOG(LogTemp, Error, TEXT("S47 Midnight glimpses FAIL: %s"), *Detail);
		FPlatformMisc::RequestExitWithStatus(false, bOk ? 0 : 1);
	};
	const auto Shot = [](const FString& Name)
	{
		FString Dir;
		if (FParse::Value(FCommandLine::Get(), TEXT("S47MidnightShots="), Dir)) FScreenshotRequest::RequestScreenshot(Dir / (Name + TEXT(".png")), true, false);
	};
	const auto Look = [&](const FVector2D& Stand, const FVector& Target)
	{
		if (FVector2D::Distance(FVector2D(Clerk->Pos.X, Clerk->Pos.Z), Stand) > .045) Clerk->Place(Stand.X, Stand.Y, 0.);
		const FVector D = S47Three::ToUE(Target) - Clerk->EyeUE();
		Clerk->Yaw = FMath::Atan2(-D.X, -D.Y); Clerk->Pitch = FMath::Atan2(D.Z, FVector2D(D.X, D.Y).Size());
	};
	if (Now - ProbeBegan > 80.) { End(false, FString::Printf(TEXT("timed out at stage %d"), ProbeStage)); return; }
	EKind Want = Night >= S47MidnightGlimpse::BehindFrom ? EKind::Behind : Night >= S47MidnightGlimpse::NearFrom ? EKind::Aisle
		: Night >= S47MidnightGlimpse::WindowFrom ? EKind::Window : EKind::Road;
	FString Named;
	if (FParse::Value(FCommandLine::Get(), TEXT("S47MidnightGlimpseKind="), Named))
		for (int32 K = 0; K < S47MidnightGlimpse::KindCount; ++K) if (Named == S47MidnightGlimpse::KindId(EKind(K))) Want = EKind(K);
	const FString Id = S47MidnightGlimpse::KindId(Want);
	const auto& Sales = S47MidnightWatch::Cameras[0];
	const FVector2D Stand = Want == EKind::Behind ? P.Terminal : Want == EKind::Road || Want == EKind::Pumps ? P.Forecourt
		: Want == EKind::UnderCar ? P.PumpStand[0] : P.Till;
	switch (ProbeStage)
	{
	case 0:
	{
		if (!S47MidnightGlimpse::On()) { End(false, TEXT("needs s47.caliche.Glimpses 1")); return; }
		if (S47MidnightGlimpse::FirstNight(Want) > Night) { End(false, FString::Printf(TEXT("%s is not shown before night %d"), *Id, S47MidnightGlimpse::FirstNight(Want))); return; }
		Clerk->Place(Stand.X, Stand.Y, 0.);
		if (Want == EKind::UnderCar && P.CarVisit) P.CarVisit();
		ForceForTest(Want);
		ProbeStage = 1; ProbeMark = Now;
		return;
	}
	case 1:
		// Showing (the camera ones once the watch sends its pictures).
		if (S47MidnightGlimpse::CameraOnly(Want))
		{
			Look(Stand, FVector(Stand.X, Ctx.Floor + 1.4, Stand.Y - 1.));
			CameraFrame(Sales.Mount, Sales.Aim, 78.);
		}
		if (!ShowingForTest()) { if (Now - ProbeMark > 40.) End(false, TEXT("never showed")); return; }
		if (S47MidnightGlimpse::CameraOnly(Want))
		{
			// A picture of what CAM 01 holds: shown in the main view for this one picture only.
			RevealForTest(true);
			Look(P.Till, HeadForTest());
			Shot(TEXT("glimpse-") + Id + TEXT("-revealed"));
			ProbeStage = 2; ProbeMark = Now;
			return;
		}
		ProbeStage = 3; ProbeMark = Now;
		return;
	case 2:
		if (Now - ProbeMark < .5) { Look(P.Till, HeadForTest()); CameraFrame(Sales.Mount, Sales.Aim, 78.); return; }
		RevealForTest(false);
		Look(Stand, FVector(Stand.X, Ctx.Floor + 1.4, Stand.Y - 1.));
		ProbeStage = 3; ProbeMark = Now;
		return;
	case 3:
		// Seen: looked at from where the clerk works, or on CAM 01.
		if (S47MidnightGlimpse::CameraOnly(Want)) CameraFrame(Sales.Mount, Sales.Aim, 78.);
		else if (ShowingForTest()) Look(Stand, HeadForTest());
		if (!bSeen) { if (Now - ProbeMark > 30.) End(false, TEXT("shown but never counted as seen")); return; }
		if (!S47MidnightGlimpse::CameraOnly(Want)) Shot(TEXT("glimpse-") + Id + TEXT("-seen"));
		ProbeStage = 4; ProbeMark = Now;
		return;
	case 4:
		if (S47MidnightGlimpse::CameraOnly(Want)) CameraFrame(Sales.Mount, Sales.Aim, 78.);
		else if (ShowingForTest()) Look(Stand, HeadForTest());
		if (!GoneForTest()) { if (Now - ProbeMark > 30.) End(false, TEXT("seen but never left")); return; }
		ProbeStage = 5; ProbeMark = Now;
		return;
	case 5:
	{
		// Told once gone, then the hunt starts where it was.
		if (!bToldTonight) { if (Now - ProbeMark > 20.) End(false, TEXT("gone but never told")); return; }
		const FVector2D Expect = SeenStart;
		const bool bInside = S47MidnightGlimpse::Inside(Want);
		if (P.StartHunt) P.StartHunt();
		const FVector2D Hunter = P.HunterAt ? P.HunterAt() : FVector2D::ZeroVector;
		if (!Hunter.Equals(Expect, .05)) { End(false, FString::Printf(TEXT("hunter at %.2f,%.2f, the glimpse was seen to start it at %.2f,%.2f"), Hunter.X, Hunter.Y, Expect.X, Expect.Y)); return; }
		FString Skin, Clips, Wears = TEXT("the Pale One");
		if (Night >= S47MidnightTurn::FirstNight && S47MidnightTurn::On())
		{
			const S47MidnightTurn::EForm Form0 = HunterForTest();
			if (!S47MidnightTurn::HunterBody(Skin, Clips) || Skin != S47MidnightTurn::BodyOf(Form0).Skin)
				{ End(false, FString::Printf(TEXT("the hunter does not wear the glimpsed %s"), S47MidnightTurn::FormId(Form0))); return; }
			Wears = S47MidnightTurn::FormId(Form0);
		}
		End(true, FString::Printf(TEXT("night %d %s seen, gone, told; hunt starts at %.2f,%.2f%s wearing %s; report \"%s\""),
			Night, *Id, Hunter.X, Hunter.Y, bInside ? TEXT(" inside") : TEXT(""), *Wears, *ReportLine()));
		return;
	}
	default: return;
	}
}
#endif
