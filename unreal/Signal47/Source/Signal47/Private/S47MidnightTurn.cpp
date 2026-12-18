// S1 TRUE FORM (round 3, 8 Dec 2026): see S47MidnightTurn.h.
#include "S47MidnightTurn.h"
#include "S47MidnightDeathAnim.h"
#include "S47MidnightGore.h"
#include "S47Audio.h"
#include "S47CameraMoment.h"
#include "S47CreatureClips.h"
#include "S47FxPass.h"
#include "S47Main.h"
#include "S47Props.h"
#include "S47Three.h"
#include "S47Tripo5.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Camera/CameraComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MidnightTurn, Log, All);

namespace S47MidnightTurnLocal
{
	TAutoConsoleVariable<int32> CVarTrueForm(TEXT("s47.caliche.TrueForm"), 1,
		TEXT("S1 (round 3, 8 Dec): 1 an exposed copy turns into its true form in front of the clerk (a copy refused with two tells proven ")
		TEXT("at the till, a served copy caught on the station watch by the refuse hopper, and a hunt that walks in through the front door), ")
		TEXT("from night 5: the tubes stutter, a scream, the view pulled in, the body twists, dark, and the form stands over the folded skin, ")
		TEXT("which must be carried out to the refuse container. The form is the night's hunter. 0 as D317 (the copy walks; the hunt's Pale One on the pavement)."));
	// Tonight's hunter body, chosen by a turn (static: MakeFigure in the station is a free function).
	struct FHunter { bool bSet = false; S47MidnightTurn::EForm Form = S47MidnightTurn::EForm::PaleOne; };
	FHunter& Hunter() { static FHunter H; return H; }
	uint32 Mix(uint32 V) { V ^= V >> 16; V *= 0x7feb352du; V ^= V >> 15; V *= 0x846ca68bu; return V ^ (V >> 16); }
	const TCHAR* const ShellBag = TEXT("/Game/Free/Town/gas_station/Materials/M_TrashBag.M_TrashBag");
	const TCHAR* const ShadowMan = TEXT("/Game/Licensed/TripoNPC/SM_Tripo_shadow_man_v2.SM_Tripo_shadow_man_v2");
	const TCHAR* const ArcSparks = TEXT("/Game/Signal47/FX/NS_S47_ArcSparks.NS_S47_ArcSparks");
	template<class T> T* Component(AS47Web* W)
	{
		T* C = NewObject<T>(W);
		W->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(W->GetRootComponent());
		C->RegisterComponent();
		return C;
	}
	void Tint(UMeshComponent* C, const FLinearColor& Color)
	{
		if (!C) return;
		for (int32 I = 0; I < C->GetNumMaterials(); ++I)
			if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(I)) D->SetVectorParameterValue(TEXT("TextureTint"), Color);
	}
	const FLinearColor SkinDark(.20f, .17f, .15f);
}

// ---------- pure ----------

bool S47MidnightTurn::On() { return S47MidnightTurnLocal::CVarTrueForm.GetValueOnGameThread() != 0; }

const TCHAR* S47MidnightTurn::RoleId(int32 Role)
{
	static const TCHAR* const Roles[] = { TEXT("attendant"), TEXT("deputy"), TEXT("earl"), TEXT("nora"), TEXT("patron"), TEXT("radio_woman"), TEXT("souvenir_man"), TEXT("waitress") };
	return Roles[FMath::Clamp(Role, 0, 7)];
}

const TCHAR* S47MidnightTurn::FormId(EForm Form)
{
	switch (Form)
	{
	case EForm::PaleOne: return TEXT("paleone");
	case EForm::TallOne: return TEXT("tallone");
	case EForm::Nordic: return TEXT("nordic");
	case EForm::Cosmic: return TEXT("cosmic");
	case EForm::Roswell: return TEXT("roswell");
	case EForm::Pascagoula: return TEXT("pascagoula");
	case EForm::Flatwoods: return TEXT("flatwoods");
	}
	return TEXT("paleone");
}

const TCHAR* S47MidnightTurn::SiteId(ESite Site)
{
	switch (Site)
	{
	case ESite::Till: return TEXT("till");
	case ESite::Bin: return TEXT("bin");
	case ESite::Door: return TEXT("door");
	}
	return TEXT("till");
}

S47MidnightTurn::FBody S47MidnightTurn::BodyOf(EForm Form)
{
	FBody B;
	switch (Form)
	{
	case EForm::PaleOne: B.Skin = S47KindBody::Pale; B.Clips = S47KindBody::PaleOneClips; B.HeightM = 1.95; break;
	case EForm::TallOne: B.Skin = S47KindBody::Tall; B.Clips = S47KindBody::TallOneClips; B.HeightM = 2.30; break;
	case EForm::Nordic: B.Skin = S47KindBody::Nordic; B.Clips = S47KindBody::NordicClips; B.HeightM = 1.96; break;
	case EForm::Cosmic: B.Skin = S47KindBody::Cosmic; B.Clips = S47KindBody::CosmicClips; B.HeightM = 2.30; break;
	case EForm::Roswell: B.Skin = S47KindBody::Roswell; B.Clips = S47KindBody::RoswellClips; B.HeightM = S47Roswell::HeightM; break;
	case EForm::Pascagoula:
	case EForm::Flatwoods:
	{
		const S47Tripo5::FModel* Model = S47Tripo5::Find(Form == EForm::Pascagoula ? TEXT("pascagoula") : TEXT("flatwoods"));
		B.Static = Model ? Model->Path : S47MidnightTurnLocal::ShadowMan;
		B.HeightM = Model ? Model->HeightM : 2.0;
		B.HoverM = Form == EForm::Flatwoods ? S47Tripo5::HoverM : 0.;
		break;
	}
	}
	return B;
}

bool S47MidnightTurn::Rigged(EForm Form) { return BodyOf(Form).Skin != nullptr; }

bool S47MidnightTurn::CanHunt(EForm Form) { return Rigged(Form) && Form != EForm::Roswell; }

void S47MidnightTurn::OnBurst(UWorld* World, const FVector& LocationUE, const FVector& DirectionUE, bool bCopy, double Scale)
{
	S47MidnightGore::Burst(World, LocationUE, DirectionUE, bCopy, Scale);
}

S47MidnightTurn::EForm S47MidnightTurn::FormFor(int32 Role, int32 Night, int32 Seed, bool bMustRun)
{
	if (Night < FirstNight) return EForm::PaleOne;
	if (Night >= FlatwoodsNight && !bMustRun) return EForm::Flatwoods;
	const uint32 Account = S47MidnightTurnLocal::Mix(uint32(FMath::Clamp(Role, 0, 7)) * 7919u ^ uint32(Seed) * 104729u);
	switch (FMath::Clamp(Role, 0, 7))
	{
	case 0: return bMustRun ? EForm::PaleOne : EForm::Pascagoula; // attendant: claws at the counter and the bin, never hunting
	case 1: return EForm::Nordic;                                  // deputy: stands too still
	case 4: return Account % 3 == 0 && !bMustRun ? EForm::Roswell : EForm::TallOne; // patron: by the account's seed, the small one (not a hunter: the station's hunter stands on an idle it has not got)
	case 2:
	case 6: return EForm::TallOne;                                 // earl, souvenir man
	default: return Night >= CosmicNight ? EForm::Cosmic : EForm::PaleOne; // nora, radio woman, waitress
	}
}

bool S47MidnightTurn::TurnsAtTill(int32 Night, int32 Proven) { return On() && Night >= FirstNight && Proven >= MinProven; }

bool S47MidnightTurn::LitAt(double T)
{
	if (T < 0.) return true;
	static const double Out[][2] = { {0., .07}, {.16, .22}, {.40, .47}, {DarkAt, RevealAt} };
	for (const auto& O : Out) if (T >= O[0] && T < O[1]) return false;
	return true;
}

double S47MidnightTurn::TwistAt(double T) { return FMath::SmoothStep(.05, DarkAt, T); }

bool S47MidnightTurn::InPicture(const FVector& LensUE, const FVector& AxisUE, const FVector& AtUE, double FovDegrees)
{
	const FVector To = AtUE - LensUE;
	return To.Size() >= 60. && FVector::DotProduct(To.GetSafeNormal(), AxisUE.GetSafeNormal()) >= FMath::Cos(FMath::DegreesToRadians(FovDegrees * .45));
}

bool S47MidnightTurn::TwistPose(const TArray<int32>& Parents, const TArray<FName>& Names, TArray<FTransform>& Local, double K, double TwistClock)
{
	if (Local.Num() != Parents.Num() || Names.Num() != Parents.Num()) return false;
	const auto Bone = [&Names](const TCHAR* N) { return Names.IndexOfByKey(FName(N)); };
	const int32 Spine = Bone(TEXT("spine_01")), Head = Bone(TEXT("head"));
	const int32 Arms[2] = { Bone(TEXT("upperarm_l")), Bone(TEXT("upperarm_r")) };
	if (Spine < 0 || Head < 0) return false;
	const double T = FMath::Clamp(K, 0., 1.);
	if (T <= 0.) return true;
	// Component space; the body faces +Y, up is +Z (as FS47TripoCreature::CrumplePose).
	TArray<FTransform> P = Local;
	for (int32 I = 0; I < P.Num(); ++I) if (Parents[I] >= 0) P[I] = Local[I] * P[Parents[I]];
	const auto Below = [&Parents](int32 I, int32 A) { for (int32 J = I; J >= 0; J = Parents[J]) if (J == A) return true; return false; };
	const auto Turn = [&](int32 A, const FQuat& Q)
	{
		const FVector Pivot = P[A].GetLocation();
		for (int32 I = 0; I < P.Num(); ++I)
			if (Below(I, A)) { P[I].SetLocation(Pivot + Q.RotateVector(P[I].GetLocation() - Pivot)); P[I].SetRotation((Q * P[I].GetRotation()).GetNormalized()); }
	};
	// Swing the chain from A so that the line to Tip goes Degrees toward Toward.
	const auto Lean = [&](int32 A, int32 Tip, const FVector& Toward, double Degrees)
	{
		if (A < 0 || Tip < 0) return;
		const FVector Dir = (P[Tip].GetLocation() - P[A].GetLocation()).GetSafeNormal();
		const FVector Axis = FVector::CrossProduct(Dir, Toward.GetSafeNormal());
		if (Axis.SizeSquared() < 1e-8) return;
		Turn(A, FQuat(Axis.GetSafeNormal(), FMath::DegreesToRadians(Degrees)));
	};
	const double Tremble = FMath::Sin(TwistClock * 41.) * 4. * T * (1. - T);
	// the back bent over backward, shaking
	Lean(Spine, Head, FVector(0, -1, .25), 38. * T + 6. * Tremble);
	// the upper arms swung out and up, then stretched to 1.6 of their length (the forearms and hands keep their size)
	for (int32 S = 0; S < 2; ++S)
	{
		const int32 A = Arms[S];
		if (A < 0) continue;
		const int32 Tip = Parents.IndexOfByKey(A);
		if (Tip < 0) continue;
		const double Side = P[A].GetLocation().X >= P[Spine].GetLocation().X ? 1. : -1.;
		Lean(A, Tip, FVector(Side, 0, .6), 75. * T + 9. * Tremble);
		const double Stretch = 1. + .6 * T;
		const FVector Pivot = P[A].GetLocation();
		P[A].SetScale3D(P[A].GetScale3D() * Stretch);
		for (int32 I = 0; I < P.Num(); ++I)
			if (I != A && Below(I, A)) P[I].SetLocation(Pivot + (P[I].GetLocation() - Pivot) * Stretch);
	}
	// the head turned round on the neck, in jerks (five steps, each snapped in), last so the lean does not tip its axis
	const double Steps = 5., Stepped = T * Steps;
	const double Jerk = FMath::Min(1., (FMath::FloorToDouble(Stepped) + FMath::SmoothStep(0., 1., FMath::Frac(Stepped) * 3.)) / Steps);
	Turn(Head, FQuat(FVector::UpVector, FMath::DegreesToRadians(150. * Jerk)));
	for (int32 I = 0; I < P.Num(); ++I) Local[I] = Parents[I] >= 0 ? P[I].GetRelativeTransform(P[Parents[I]]) : P[I];
	return true;
}

bool S47MidnightTurn::HunterBody(FString& Skin, FString& Clips)
{
	const auto& H = S47MidnightTurnLocal::Hunter();
	if (!On() || !H.bSet || !CanHunt(H.Form)) return false;
	const FBody B = BodyOf(H.Form);
	Skin = B.Skin; Clips = B.Clips;
	return true;
}

bool S47MidnightTurn::PinHunter(EForm Form) // S6 Glimpses
{
	auto& H = S47MidnightTurnLocal::Hunter();
	if (!On() || H.bSet || !CanHunt(Form)) return false;
	H.bSet = true; H.Form = Form;
	return true;
}

void S47MidnightTurn::SelfTest(TFunctionRef<void(bool, const FString&)> Check)
{
	// the forms: the old Pale One before night 5, the table from night 5, Cosmic from 9, Flatwoods from 11, never a static hunter
	bool Early = true, Runs = true, Paths = true;
	for (int32 Role = 0; Role < 8; ++Role)
		for (int32 Seed = 0; Seed < 40; ++Seed)
			for (int32 N = 1; N <= 16; ++N)
			{
				if (N < FirstNight) Early &= FormFor(Role, N, Seed) == EForm::PaleOne && FormFor(Role, N, Seed, true) == EForm::PaleOne;
				Runs &= Rigged(FormFor(Role, N, Seed, true)) && FormFor(Role, N, Seed, true) != EForm::Roswell;
				Runs &= FormFor(Role, N, Seed) == FormFor(Role, N, Seed);
			}
	for (int32 F = 0; F < FormCount; ++F)
	{
		const FBody B = BodyOf(EForm(F));
		Paths &= B.Skin ? (FString(B.Skin).StartsWith(TEXT("/Game/Licensed/")) && FString(B.Clips).StartsWith(TEXT("/Game/Licensed/")) && !B.Static)
			: (B.Static && FString(B.Static).StartsWith(TEXT("/Game/Licensed/")));
		Paths &= B.HeightM > .8 && B.HeightM < 3.2;
	}
	bool Patron[2] = { false, false };
	for (int32 Seed = 0; Seed < 40; ++Seed) { const EForm F = FormFor(4, 6, Seed); Patron[0] |= F == EForm::TallOne; Patron[1] |= F == EForm::Roswell; }
	Check(!CanHunt(EForm::Roswell) && !CanHunt(EForm::Pascagoula) && !CanHunt(EForm::Flatwoods) && CanHunt(EForm::TallOne),
		TEXT("Caliche true form: the hunter never wears the small one or a static form"));
	Check(Early && Runs && Paths && Patron[0] && Patron[1]
		&& FormFor(0, 5, 47) == EForm::Pascagoula && FormFor(1, 5, 47) == EForm::Nordic && FormFor(2, 5, 47) == EForm::TallOne
		&& FormFor(3, 5, 47) == EForm::PaleOne && FormFor(3, 9, 47) == EForm::Cosmic && FormFor(7, 11, 47) == EForm::Flatwoods
		&& FormFor(7, 11, 47, true) == EForm::Cosmic && FormFor(0, 11, 47, true) == EForm::PaleOne && FString(FormId(FormFor(0, 5, 47))) == TEXT("pascagoula"),
		TEXT("Caliche true form: Pale One before night 5, a form per local body from night 5 (Cosmic 9, Flatwoods 11), hunters always rigged"));
	// the till: from night 5, two tells proven (a local has none)
	if (On())
		Check(!TurnsAtTill(4, 3) && !TurnsAtTill(5, 1) && TurnsAtTill(5, 2) && !TurnsAtTill(5, 0) && TurnsAtTill(13, 4),
			TEXT("Caliche true form: a refused copy turns from night 5 with two tells proven"));
	// the light: three short outages, then 0.15 s of dark, back on at the reveal; the twist done by the dark
	int32 Outages = 0; bool Was = true;
	for (double T = 0.; T < DarkAt - .01; T += 1. / 240.) { const bool L = LitAt(T); Outages += Was && !L; Was = L; }
	Check(Outages == 3 && !LitAt(0.) && LitAt(.1) && !LitAt(DarkAt + .05) && LitAt(RevealAt) && LitAt(RevealAt + 3.) && LitAt(-1.)
		&& TwistAt(0.) == 0. && TwistAt(DarkAt) == 1. && TwistAt(.5) > 0. && TwistAt(.5) < 1. && SnapAt < DarkAt && DarkAt < RevealAt,
		FString::Printf(TEXT("Caliche true form: the tubes stutter %d times, dark from %.2f to %.2f s, the body twisted by the dark"), Outages, DarkAt, RevealAt));
	// the twist on a made-up chain: root, pelvis, spine, neck, head, both arms
	TArray<int32> Parents = { -1, 0, 1, 2, 3, 2, 5, 2, 7 };
	TArray<FName> Names = { TEXT("root"), TEXT("pelvis"), TEXT("spine_01"), TEXT("neck_01"), TEXT("head"), TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("upperarm_r"), TEXT("lowerarm_r") };
	TArray<FTransform> Rest;
	for (const FVector& L : { FVector(0, 0, 0), FVector(0, 0, 100), FVector(0, 0, 10), FVector(0, 0, 50), FVector(0, 0, 10), FVector(-20, 0, 45), FVector(0, 0, -30), FVector(20, 0, 45), FVector(0, 0, -30) })
		Rest.Add(FTransform(L));
	const auto Comp = [&Parents](const TArray<FTransform>& L, int32 B) { FTransform X = L[B]; for (int32 J = Parents[B]; J >= 0; J = Parents[J]) X = X * L[J]; return X; };
	TArray<FTransform> Still = Rest, Full = Rest;
	const bool bStill = TwistPose(Parents, Names, Still, 0., 0.);
	const bool bFull = TwistPose(Parents, Names, Full, 1., 0.);
	bool Same = true;
	for (int32 I = 0; I < Rest.Num(); ++I) Same &= Still[I].Equals(Rest[I], 1e-4);
	const double HeadTurn = FMath::RadiansToDegrees(Full[4].GetRotation().GetAngle());
	double ArmLen[2], ArmOut[2];
	for (int32 S = 0; S < 2; ++S)
	{
		const FVector Shoulder = Comp(Full, 5 + 2 * S).GetLocation(), Elbow = Comp(Full, 6 + 2 * S).GetLocation();
		ArmLen[S] = FVector::Dist(Shoulder, Elbow); ArmOut[S] = Elbow.X - Shoulder.X;
	}
	const FVector HeadAt = Comp(Full, 4).GetLocation();
	Check(bStill && bFull && Same && FMath::Abs(HeadTurn - 150.) < 1. && FMath::Abs(ArmLen[0] - 48.) < .5 && FMath::Abs(ArmLen[1] - 48.) < .5
		&& ArmOut[0] < -30. && ArmOut[1] > 30. && HeadAt.Y < -5. && !TwistPose(Parents, TArray<FName>(), Full, 1., 0.),
		FString::Printf(TEXT("Caliche true form twist: none at 0; at 1 the head round %.0f degrees, upper arms %.1f/%.1f cm of 30 (x1.6) and out, the back bent over"), HeadTurn, ArmLen[0], ArmLen[1]));
	// the station watch's picture
	Check(InPicture(FVector::ZeroVector, FVector(1, 0, 0), FVector(500, 0, 0), 60.) && !InPicture(FVector::ZeroVector, FVector(1, 0, 0), FVector(0, 500, 0), 60.)
		&& !InPicture(FVector::ZeroVector, FVector(1, 0, 0), FVector(30, 0, 0), 60.), TEXT("Caliche true form: the hopper figure turns only inside the watch picture"));
}

// ---------- the moment ----------

FS47MidnightTurn::~FS47MidnightTurn()
{
	// FState is being torn down: its lights and walker may be going too, so nothing is called back.
	Ctx = FContext();
	Clear();
}

void FS47MidnightTurn::Bind(FContext In) { Ctx = MoveTemp(In); }

void FS47MidnightTurn::Clear()
{
	if (!bLitShown && Site != S47MidnightTurn::ESite::Bin && Ctx.Power) Ctx.Power(true);
	bLitShown = true;
	if (Camera) Camera->Stop();
	Camera.Reset();
	RemoveLocal(); RemoveForm(); RemoveShell();
	if (SmokeFx.IsValid()) SmokeFx->DestroyComponent();
	if (SparkFx.IsValid()) SparkFx->DestroyComponent();
	SmokeFx.Reset(); SparkFx.Reset();
	Phase = EPhase::Off; Shell = EShell::None;
	bScreamed = bSnapped = bRevealed = bStruck = bTurnedTonight = bRelease = false;
	bTillOrBinTonight = bHuntWaiting = bHuntBegun = false;
	HoldClock = VanishLeft = RecoilLeft = 0.;
	Route.Reset();
	S47MidnightTurnLocal::Hunter() = S47MidnightTurnLocal::FHunter();
}

double FS47MidnightTurn::GroundAt(const FVector2D& P) const
{
	return Ctx.M && Ctx.M->Player ? Ctx.M->Player->GroundAt(P.X, P.Y, Ctx.Floor) : Ctx.Floor;
}

FVector FS47MidnightTurn::Three(const FVector2D& P, double Up) const { return FVector(P.X, GroundAt(P) + Up, P.Y); }

FVector FS47MidnightTurn::HeadForTest() const
{
	const S47MidnightTurn::FBody B = S47MidnightTurn::BodyOf(Form);
	return S47Three::ToUE(Three(At, bRevealed ? B.HeightM * .9 : 1.62));
}

bool FS47MidnightTurn::Begin(S47MidnightTurn::FTaken&& Body, int32 InRole, int32 InNight, int32 InSeed, S47MidnightTurn::ESite Where, int32 Proven)
{
	using namespace S47MidnightTurn;
	if (!Body.Root.IsValid() && !Body.Static.IsValid()) return false;
	// Integration (D319): one till or bin turn a night (the rest walk, as before); a body handed over and refused is not left standing.
	if (!On() || Busy() || bTillOrBinTonight || Where == ESite::Door || !IsValid(Ctx.M) || !Ctx.M->Player || !Ctx.M->Web)
	{
		if (Body.Rig)
		{
			for (auto& G : Body.Rig->Glints) if (G.IsValid()) G->DestroyComponent();
			if (Body.Rig->Mesh.IsValid()) Body.Rig->Mesh->DestroyComponent();
		}
		if (Body.Root.IsValid()) Body.Root->DestroyComponent();
		if (Body.Static.IsValid()) Body.Static->DestroyComponent();
		return false;
	}
	bTillOrBinTonight = true;
	// A skin still lying (or carried) from the door's turn stays on the morning's account.
	const bool bLeftBefore = ShellLeft();
	Local = MoveTemp(Body);
	// A figure handed over without its role (the hopper's): read it from the body it wears.
	int32 Worn = InRole;
	if (Worn < 0)
	{
		FString Asset;
		if (Local.Rig && Local.Rig->Mesh.IsValid() && Local.Rig->Mesh->GetSkinnedAsset()) Asset = Local.Rig->Mesh->GetSkinnedAsset()->GetName();
		else if (Local.Static.IsValid() && Local.Static->GetStaticMesh()) Asset = Local.Static->GetStaticMesh()->GetName();
		for (int32 R = 7; R >= 0 && Worn < 0; --R) if (Asset.EndsWith(FString(TEXT("_")) + RoleId(R))) Worn = R;
	}
	Role = FMath::Clamp(Worn, 0, 7); Night = InNight; Site = Where;
	Form = FormFor(Role, Night, InSeed);
	At = Local.At; Yaw = Local.Yaw;
	Phase = EPhase::Turning; Age = 0.; bScreamed = bSnapped = bRevealed = bStruck = false;
	bTurnedTonight = true; ++TurnsSeen; // D320: night-all route count
	if (bLeftBefore) Shell = EShell::Lying;
	UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form turning %s at %s, night %d, proven %d, %.2f,%.2f"),
		RoleId(Role), SiteId(Site), Night, Proven, At.X, At.Y);
	return true;
}

bool FS47MidnightTurn::BuildLocal(int32 InRole)
{
	AS47Web* W = Ctx.M ? Ctx.M->Web.Get() : nullptr;
	if (!W) return false;
	const FString Name = S47MidnightTurn::RoleId(InRole);
	const FString Folder = TEXT("/Game/Licensed/TripoNPC/Rigged/");
	const FString Skin = Folder + TEXT("SK_Tripo_") + Name + TEXT(".SK_Tripo_") + Name;
	S47MidnightTurn::FTaken Made;
	if (auto* Mesh = LoadObject<USkeletalMesh>(nullptr, *Skin, nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		Made.Root = S47MidnightTurnLocal::Component<USceneComponent>(W);
		Made.Rig = MakeUnique<FS47TripoCreature>();
		const FName Unique = MakeUniqueObjectName(W, UPoseableMeshComponent::StaticClass(), TEXT("CalicheTurnDriver"));
		if (Made.Rig->Build(W, Made.Root.Get(), Unique.ToString(), *Skin))
		{
			Made.Rig->Mesh->SetRelativeRotation(FRotator::ZeroRotator);
			Made.Rig->Clips = FS47ClipBank::For(Mesh, *Made.Rig, *(Folder + TEXT("A_Tripo_") + Name + TEXT("_")));
		}
		if (!Made.Rig->Ready() || !Made.Rig->Clips)
		{
			if (Made.Rig->Mesh.IsValid()) Made.Rig->Mesh->DestroyComponent();
			Made.Rig.Reset();
			if (Made.Root.IsValid()) Made.Root->DestroyComponent();
			Made.Root.Reset();
		}
	}
	if (!Made.Rig)
	{
		const FString Path = TEXT("/Game/Licensed/TripoNPC/SM_Tripo_") + Name + TEXT(".SM_Tripo_") + Name;
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh) return false;
		auto* C = S47MidnightTurnLocal::Component<UStaticMeshComponent>(W);
		C->SetStaticMesh(Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Made.Static = C;
	}
	Local = MoveTemp(Made);
	return true;
}

bool FS47MidnightTurn::PlanDoorEntry(int32 InRole, int32 InNight, int32 InSeed)
{
	using namespace S47MidnightTurn;
	if (!On() || InNight < FirstNight || Busy() || !IsValid(Ctx.M)) return false;
	auto& H = S47MidnightTurnLocal::Hunter();
	// A form that already turned tonight comes back for the hunt; else the returned copy's face (the last customer's body).
	if (!H.bSet || !CanHunt(H.Form)) { Role = FMath::Clamp(InRole, 0, 7); Form = FormFor(Role, InNight, InSeed, true); }
	else Form = H.Form;
	Night = InNight;
	H.bSet = true; H.Form = Form;
	UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form hunter wears %s (%s), night %d"), FormId(Form), RoleId(Role), Night);
	return true;
}

bool FS47MidnightTurn::BeginDoorEntry()
{
	if (!S47MidnightTurn::On() || Busy() || !AS47Props::IsDoorOpen(TEXT("gasDoor")) || !BuildLocal(Role)) return false;
	Site = S47MidnightTurn::ESite::Door;
	At = Ctx.DoorOutside;
	Route = { Ctx.DoorInside, Ctx.TubeSpot };
	const FVector2D In = Ctx.DoorInside - At;
	Yaw = FMath::RadiansToDegrees(FMath::Atan2(In.Y, In.X));
	Phase = EPhase::Walking; Age = 0.; bScreamed = bSnapped = bRevealed = bStruck = bRelease = false;
	HoldClock = VanishLeft = RecoilLeft = 0.;
	bTurnedTonight = true; ++TurnsSeen; // D320: night-all route count
	DrawLocal(false, 0.);
	UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form hunt walks in at the front door as %s, turns under the tubes at %.2f,%.2f"),
		S47MidnightTurn::RoleId(Role), Ctx.TubeSpot.X, Ctx.TubeSpot.Y);
	return true;
}

bool FS47MidnightTurn::HoldsHunter() const
{
	return (Site == S47MidnightTurn::ESite::Door && (Phase == EPhase::Walking || Phase == EPhase::Turning || Phase == EPhase::Standing))
		|| (bHuntWaiting && Phase != EPhase::Off);
}

bool FS47MidnightTurn::AdoptHunt()
{
	using namespace S47MidnightTurn;
	if (!On() || Phase == EPhase::Off || Site == ESite::Door) return false;
	bHuntBegun = true;
	if (CanHunt(Form))
	{
		bHuntWaiting = true; HoldClock = 0.;
		auto& H = S47MidnightTurnLocal::Hunter(); H.bSet = true; H.Form = Form;
		UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form %s at %s becomes the hunt"), FormId(Form), SiteId(Site));
		return true;
	}
	if (Phase == EPhase::Standing) Leave();
	return false;
}

bool FS47MidnightTurn::Target(FVector2D& OutAt, double& OutHeightM) const
{
	if (Phase == EPhase::Off || VanishLeft > 0.) return false;
	if (bRevealed && !FormRoot.IsValid() && !FormStatic.IsValid()) return false;
	if (!bRevealed && !Local.Root.IsValid() && !Local.Static.IsValid()) return false;
	OutAt = At;
	OutHeightM = bRevealed ? S47MidnightTurn::BodyOf(Form).HeightM : 1.8 * Local.Stature;
	return true;
}

void FS47MidnightTurn::Shot()
{
	using namespace S47MidnightTurn;
	if (Phase == EPhase::Off) return;
	UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form shot while %s at %s"), bRevealed ? FormId(Form) : TEXT("turning"), SiteId(Site));
	if (!bRevealed) return; // the twist goes on; the blood is the station's
	RecoilLeft = Recoil;
	if (Phase == EPhase::Standing && !bHuntWaiting && Site != ESite::Door)
	{
		bStruck = true; // no strike after a shot
		if (Ctx.Say) Ctx.Say(TEXT("It jerks back from the shot, black to the elbows, and goes."));
		Leave();
	}
}

void FS47MidnightTurn::Settle()
{
	if (!bLitShown && Site != S47MidnightTurn::ESite::Bin && Ctx.Power) Ctx.Power(true);
	bLitShown = true;
}

void FS47MidnightTurn::Leave()
{
	using namespace S47MidnightTurn;
	Route.Reset();
	Phase = EPhase::Running; Age = 0.;
	// A static form cannot run (it would slide): it goes in a blink of the tubes. Flatwoods floats, so it drifts out.
	if (!FormRig && FormHover <= 0.)
	{
		VanishLeft = VanishFor; SetLit(false);
		return;
	}
	if (Site == ESite::Till)
	{
		if (Ctx.Path) Route = Ctx.Path(At, Ctx.Pavement);
		if (Route.IsEmpty()) Route.Add(Ctx.Pavement);
		// D320: out past the pavement, round a parked customer's car rather than into it (S4 TRAFFIC; nothing changes without cars)
		FVector2D Away = Ctx.Pavement + (Ctx.Pavement - Ctx.DoorOutside).GetSafeNormal() * 10.;
		TArray<FVector2D> Out;
		if (Ctx.Clear) { Away = Ctx.Clear(Away); if (Ctx.Path) Out = Ctx.Path(Ctx.Pavement, Away); } // (bound only with the cars on)
		if (Out.IsEmpty()) Route.Add(Away); else Route.Append(Out);
		if (!AS47Props::IsDoorOpen(TEXT("gasDoor"))) AS47Props::UseDoor(TEXT("gasDoor"));
		if (Ctx.Say && RecoilLeft <= 0.) Ctx.Say(TEXT("It goes for the door on all its new length."));
	}
	else Route.Add(At + (At - Ctx.DoorOutside).GetSafeNormal() * 9.);
}

void FS47MidnightTurn::Release()
{
	ReleaseAt = At; ReleaseYaw = Yaw; bRelease = true;
	if (!bRevealed) { RemoveLocal(); Settle(); }
	RemoveForm(); Phase = EPhase::Off; bHuntWaiting = false; HoldClock = 0.; VanishLeft = 0.;
	UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form hands over to the hunt at %.2f,%.2f"), At.X, At.Y);
}

bool FS47MidnightTurn::TakeHunterRelease(FVector2D& OutAt, double& OutYaw)
{
	if (!bRelease) return false;
	bRelease = false; OutAt = ReleaseAt; OutYaw = ReleaseYaw;
	return true;
}

bool FS47MidnightTurn::MoveAlong(FVector2D& Where, double& Heading, double Speed, double Dt)
{
	double Remain = Speed * Dt;
	const FVector2D Old = Where;
	while (Remain > 0. && !Route.IsEmpty())
	{
		const FVector2D D = Route[0] - Where;
		const double Dist = D.Size();
		if (Dist > .001) Heading = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
		if (Dist > Remain) { Where += D * (Remain / Dist); break; }
		Where = Route[0]; Route.RemoveAt(0); Remain -= Dist;
	}
	return !Old.Equals(Where, .0002);
}

void FS47MidnightTurn::DrawLocal(bool bMoving, double Twist)
{
	if (!Ctx.M || !Ctx.M->Player) return;
	const double Now = Ctx.M->Player->GetWorld()->GetTimeSeconds();
	// it shakes where it stands while it twists (a centimetre or two)
	const FVector2D Jitter = Twist > 0. ? FVector2D(FMath::Sin(Now * 53.), FMath::Cos(Now * 47.)) * (.018 * Twist) : FVector2D::ZeroVector;
	const FVector World = S47Three::ToUE(Three(At + Jitter, 0.));
	const FRotator Rot(0., Yaw - 90., 0.);
	if (Local.Rig && Local.Root.IsValid())
	{
		Local.Root->SetWorldTransform(FTransform(Rot, World, FVector(Local.Stature)));
		FS47ClipPose Pose;
		Pose.Clock = Now;
		Pose.Stand = ES47Clip::Idle;
		Pose.Move = bMoving ? ES47Clip::Walk : ES47Clip::Idle;
		Local.Rig->PlayClips(Pose);
		UPoseableMeshComponent* C = Local.Rig->Mesh.Get();
		if (C && Twist > 0. && S47MidnightTurn::TwistPose(Local.Rig->Parents, Local.Rig->Names, C->BoneSpaceTransforms, Twist, Now))
		{
			C->MarkRefreshTransformDirty(); C->RefreshBoneTransforms();
		}
	}
	if (Local.Static.IsValid())
	{
		// A static body can only shudder and lean: it tips back as it would twist.
		Local.Static->SetWorldLocationAndRotation(World, FRotator(-14. * Twist, Yaw - 90., 6. * FMath::Sin(Now * 31.) * Twist));
	}
}

void FS47MidnightTurn::SetLit(bool bLit)
{
	if (bLit == bLitShown) return;
	bLitShown = bLit;
	if (Site != S47MidnightTurn::ESite::Bin && Ctx.Power) Ctx.Power(bLit);
	if (!bLit && Ctx.M && Ctx.M->Audio && Age < S47MidnightTurn::DarkAt)
		Ctx.M->Audio->Sfx(TEXT("click"), FS47Sound{ .Gain = .32f, .Rate = .55f, .At = Three(At, 2.7) });
}

void FS47MidnightTurn::Step(double Dt)
{
	using namespace S47MidnightTurn;
	StepEffects(Dt);
	if (Phase == EPhase::Off || Dt <= 0. || !IsValid(Ctx.M) || !Ctx.M->Player) return;
	AS47Walker* Clerk = Ctx.M->Player.Get();
	const FVector2D ClerkAt(Clerk->Pos.X, Clerk->Pos.Z);
	const auto FaceClerk = [&](double Rate)
	{
		const FVector2D To = ClerkAt - At;
		Yaw = FMath::FixedTurn(Yaw, FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)), Rate * Dt);
	};
	Age += Dt;
	// Integration (D319): the hunt's clock waits for the hand-over, never longer than MostHold.
	if (HoldsHunter() && (HoldClock += Dt) > MostHold)
	{
		UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form hold ran out, the hunt goes on"));
		Release();
		return;
	}
	switch (Phase)
	{
	case EPhase::Walking:
	{
		const bool bMoving = MoveAlong(At, Yaw, DoorWalkSpeed, Dt);
		DrawLocal(bMoving, 0.);
		if (Route.IsEmpty()) { Phase = EPhase::Turning; Age = 0.; }
		break;
	}
	case EPhase::Turning:
	{
		if (!bScreamed)
		{
			bScreamed = true;
			if (US47Audio* A = Ctx.M->Audio.Get())
			{
				// a bought scream if this build has one (Horror Screamers, cut as lic:scare_hard_* / lic:pool_hard_*), else the radio shriek
				TArray<FString> Takes;
				for (const TCHAR* Id : { TEXT("lic:scare_hard_1"), TEXT("lic:scare_hard_2"), TEXT("lic:scare_hard_3"), TEXT("lic:pool_hard_0"), TEXT("lic:pool_hard_1") })
					if (A->Buf.Contains(Id)) Takes.Add(Id);
				const FVector Mouth = Three(At, 1.6);
				if (!Takes.IsEmpty()) A->Sfx(Takes[int32(S47MidnightTurnLocal::Mix(uint32(Night * 31 + Role)) % uint32(Takes.Num()))], FS47Sound{ .Gain = Site == ESite::Bin ? .38f : .7f, .Rate = .9f, .At = Mouth });
				else A->Sfx(TEXT("alienRadio"), FS47Sound{ .Gain = .75f, .Rate = .5f, .At = Mouth, .Dur = 1.3f });
			}
		}
		if (!bSnapped && Age >= SnapAt)
		{
			bSnapped = true;
			// From the clerk's place the view is pulled to its head; on the watch picture (the bin) it is not.
			if (Site != ESite::Bin && FVector2D::Distance(ClerkAt, At) < 14.)
			{
				FS47CameraSnap Snap;
				Snap.At = Three(At, 1.62); Snap.Fov = 38; Snap.In = .2; Snap.Hold = 1.3; Snap.Out = .8; Snap.Shake = .4;
				if (!Camera) Camera = MakeShared<FS47CameraMoment>(Ctx.M);
				FString Why;
				if (!Camera->Start(Snap, Why)) UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form camera moment held back: %s"), *Why);
			}
		}
		SetLit(LitAt(Age));
		const double Twist = TwistAt(Age);
		if (Clerk->bHeadMotion && Site != ESite::Bin) Clerk->Shake = FMath::Max(Clerk->Shake, .12 * Twist);
		DrawLocal(false, Twist);
		if (Age >= RevealAt) { Reveal(); Phase = EPhase::Standing; Age = 0.; }
		break;
	}
	case EPhase::Standing:
	{
		FaceClerk(Form == EForm::Nordic ? 30. : 120.);
		DrawForm(false, Dt);
		// a static form cannot be the hunter: once the hunt has begun it goes
		if (bHuntBegun && !bHuntWaiting && Site != ESite::Door) { Leave(); break; }
		if (Site == ESite::Door || bHuntWaiting)
		{
			// The hunter takes its place, wearing the same body (HunterBody); the station shows it where this one stood.
			if (Age >= DoorHandOver) Release();
			break;
		}
		const bool bReach = FVector2D::Distance(ClerkAt, At) <= AttackReach && Site == ESite::Till;
		if (bReach || Age >= StandFor)
		{
			if (bReach && !bStruck && Ctx.Strike)
			{
				bStruck = true;
				Ctx.Strike(int32(StrikeDamage), TEXT("It is over the counter before you see it move."));
				UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form struck the clerk at the till"));
			}
			Leave();
		}
		break;
	}
	case EPhase::Running:
	{
		if (VanishLeft > 0.)
		{
			if ((VanishLeft -= Dt) <= 0.)
			{
				VanishLeft = 0.; RemoveForm(); SetLit(true); Phase = EPhase::Off;
				UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form %s gone in the dark"), FormId(Form));
			}
			break;
		}
		if (bHuntWaiting) { Release(); break; }
		if (RecoilLeft > 0.) { RecoilLeft -= Dt; DrawForm(false, Dt); break; }
		const bool bMoving = MoveAlong(At, Yaw, RunSpeed, Dt);
		DrawForm(bMoving, Dt);
		if (Route.IsEmpty() || Age > 12.)
		{
			RemoveForm(); Phase = EPhase::Off;
			UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form %s left into the dark"), FormId(Form));
		}
		break;
	}
	case EPhase::Off: break;
	}
}

void FS47MidnightTurn::Reveal()
{
	using namespace S47MidnightTurn;
	bRevealed = true;
	SetLit(true);
	const FVector2D Facing(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
	ShellAt = At - Facing * .92;
	MakeShell();
	BuildForm();
	Effects();
	if (CanHunt(Form)) { auto& H = S47MidnightTurnLocal::Hunter(); H.bSet = true; H.Form = Form; }
	if (Ctx.M && Ctx.M->Audio)
	{
		Ctx.M->Audio->Sfx(TEXT("thudSoft"), FS47Sound{ .Gain = 1.f, .Rate = .55f, .At = Three(ShellAt, .3) });
		Ctx.M->Audio->Sfx(TEXT("thudSoft"), FS47Sound{ .Gain = .6f, .Rate = .8f, .At = Three(ShellAt, .1), .When = .12f });
	}
	if (Ctx.M && Ctx.M->Player && Ctx.M->Player->bHeadMotion && Site != ESite::Bin) Ctx.M->Player->Shake = FMath::Max(Ctx.M->Player->Shake, .4);
	// S2 GORE: the skin splits black-green over the tiles, back toward where it falls (smaller on the watch picture)
	if (Ctx.M && Ctx.M->Web)
		OnBurst(Ctx.M->Web->GetWorld(), S47Three::ToUE(Three(At, 1.3)), S47Three::ToUE(FVector(-Facing.X, .55, -Facing.Y)) - S47Three::ToUE(FVector::ZeroVector),
			true, Site == ESite::Bin ? .8 : 1.5);
	if (Ctx.Say)
	{
		switch (Site)
		{
		case ESite::Till: Ctx.Say(TEXT("The tubes come back. The driver lies folded on the tiles, empty. What wore them is standing at your counter.")); break;
		case ESite::Bin: Ctx.Say(TEXT("On the station watch the figure by the hopper splits and steps out of itself.")); break;
		case ESite::Door: Ctx.Say(TEXT("Under the tubes the customer comes apart. What stood up inside is coming for you.")); break;
		}
	}
	UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form %s %s at %s, night %d, skin at %.2f,%.2f, body %s"),
		RoleId(Role), FormId(Form), SiteId(Site), Night, ShellAt.X, ShellAt.Y,
		FormRig ? TEXT("rigged") : FormStatic.IsValid() ? TEXT("static") : TEXT("none (asset missing)"));
}

void FS47MidnightTurn::MakeShell()
{
	// Integration (D319): the clerk is carrying an earlier skin: this body comes apart with nothing left whole.
	if (Shell == EShell::Carried) { RemoveLocal(); return; }
	RemoveShell();
	ShellSite = Site;
	const double Now = Ctx.M && Ctx.M->Player ? Ctx.M->Player->GetWorld()->GetTimeSeconds() : 0.;
	const FVector World = S47Three::ToUE(Three(ShellAt, 0.));
	if (Local.Rig && Local.Root.IsValid())
	{
		UPoseableMeshComponent* C = Local.Rig->Mesh.Get();
		// Folded from the twisted pose it was in: knees down, the trunk over them; flattened and dark, the glints in its eyes gone.
		if (C)
		{
			// D331: pose shed skin with clean lying/toppled skeleton pose instead of kneeling T-pose crumple.
			const S47MidnightDeathAnim::FBones Bones = S47MidnightDeathAnim::FindBones(Local.Rig->Names);
			if (Bones.bOk && Local.Rig->Rest.Num() == Local.Rig->Parents.Num() && C->BoneSpaceTransforms.Num() == Local.Rig->Rest.Num())
			{
				TArray<FTransform> RestComp, LieLocal, LieComp, OutLocal;
				S47MidnightDeathAnim::ToComponent(Local.Rig->Rest, Local.Rig->Parents, RestComp);
				const FVector FacingC = S47MidnightDeathAnim::RestFacing(RestComp, Bones, Local.Rig->Parents, Local.Rig->Names);
				S47MidnightDeathAnim::LiePose(Local.Rig->Rest, Local.Rig->Parents, Bones, FacingC, FacingC, false, uint32(Night * 97 + Role * 31 + 7), LieLocal);
				S47MidnightDeathAnim::ToComponent(LieLocal, Local.Rig->Parents, LieComp);
				FVector Pivot = (LieComp[Bones.Foot[0]].GetLocation() + LieComp[Bones.Foot[1]].GetLocation()) * 0.5;
				Pivot.Z = 0.;
				S47MidnightDeathAnim::Topple(LieComp, Local.Rig->Parents, Bones, Pivot, -FacingC, 90.);
				const double Gap = S47MidnightDeathAnim::FloorGap(LieComp, Local.Rig->Names, Bones);
				for (int32 I = 0; I < LieComp.Num(); ++I)
					if (I != Bones.Root) LieComp[I].AddToTranslation(FVector(0., 0., -Gap));
				S47MidnightDeathAnim::ToLocal(LieComp, Local.Rig->Parents, OutLocal);
				C->BoneSpaceTransforms = OutLocal;
				C->MarkRefreshTransformDirty();
				C->RefreshBoneTransforms();
				C->SetBoundsScale(2.5f);
			}
			else
			{
				TArray<FTransform> Base = Local.Rig->Rest;
				S47MidnightTurn::TwistPose(Local.Rig->Parents, Local.Rig->Names, Base, .22, Now);
				if (!Local.Rig->Crumple(Base, 1., 1.15)) { C->BoneSpaceTransforms = Base; C->MarkRefreshTransformDirty(); C->RefreshBoneTransforms(); }
			}
			S47MidnightTurnLocal::Tint(C, S47MidnightTurnLocal::SkinDark);
		}
		for (auto& G : Local.Rig->Glints) if (G.IsValid()) G->SetVisibility(false);
		Local.Root->SetWorldTransform(FTransform(FRotator(0., Yaw - 90. + 24., 0.), World, FVector(Local.Stature, Local.Stature * 1.04, Local.Stature * .74)));
		ShellRig = MoveTemp(Local.Rig); ShellRoot = Local.Root;
	}
	else if (Local.Static.IsValid())
	{
		UStaticMeshComponent* C = Local.Static.Get();
		C->SetWorldLocationAndRotation(World + FVector(0, 0, 8.), FRotator(-84., Yaw - 90. + 24., 0.));
		C->SetWorldScale3D(C->GetComponentScale() * FVector(1., 1., .45));
		S47MidnightTurnLocal::Tint(C, S47MidnightTurnLocal::SkinDark);
		ShellStatic = C;
	}
	Local = S47MidnightTurn::FTaken();
	Shell = (ShellRig || ShellStatic.IsValid()) ? EShell::Lying : EShell::None;
}

void FS47MidnightTurn::BuildForm()
{
	using namespace S47MidnightTurn;
	RemoveForm();
	AS47Web* W = Ctx.M ? Ctx.M->Web.Get() : nullptr;
	if (!W) return;
	const FBody B = BodyOf(Form);
	FormScale = 1.; FormHover = B.HoverM;
	if (B.Skin)
	{
		if (auto* Mesh = LoadObject<USkeletalMesh>(nullptr, B.Skin, nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			FormRoot = S47MidnightTurnLocal::Component<USceneComponent>(W);
			FormRig = MakeUnique<FS47TripoCreature>();
			const FName Unique = MakeUniqueObjectName(W, UPoseableMeshComponent::StaticClass(), TEXT("CalicheTrueForm"));
			if (FormRig->Build(W, FormRoot.Get(), Unique.ToString(), B.Skin))
			{
				FormRig->Mesh->SetRelativeRotation(FRotator::ZeroRotator);
				FormRig->Clips = FS47ClipBank::For(Mesh, *FormRig, B.Clips);
				if (Form == EForm::Cosmic)
					if (UPoseableMeshComponent* C = FormRig->Mesh.Get())
						for (int32 I = 0; I < C->GetNumMaterials(); ++I)
							if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(I)) FormGlow.Add(D);
				if (FormRig->Clips) return;
			}
			if (FormRig->Mesh.IsValid()) FormRig->Mesh->DestroyComponent();
			FormRig.Reset();
			if (FormRoot.IsValid()) FormRoot->DestroyComponent();
			FormRoot.Reset(); FormGlow.Reset();
		}
	}
	// Static forms (and a build without the rigged ones): the Tripo5 figure, else the shadow man, scaled to the form's height.
	UStaticMesh* Mesh = B.Static ? LoadObject<UStaticMesh>(nullptr, B.Static, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
	if (!Mesh) Mesh = LoadObject<UStaticMesh>(nullptr, S47MidnightTurnLocal::ShadowMan, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Mesh) return;
	auto* C = S47MidnightTurnLocal::Component<UStaticMeshComponent>(W);
	C->SetStaticMesh(Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FormScale = B.HeightM * 100. / FMath::Max(1., Mesh->GetBoundingBox().GetSize().Z);
	C->SetWorldScale3D(FVector(FormScale));
	FormStatic = C;
}

void FS47MidnightTurn::DrawForm(bool bMoving, double Dt)
{
	using namespace S47MidnightTurn;
	if (!Ctx.M || !Ctx.M->Player) return;
	const double Now = Ctx.M->Player->GetWorld()->GetTimeSeconds();
	Clock += Dt;
	const double Hover = FormHover > 0. ? FormHover + .05 * FMath::Sin(Now * 1.7) : 0.;
	const FVector World = S47Three::ToUE(Three(At, Hover));
	const FRotator Rot(0., Yaw - 90., 0.);
	if (FormRig && FormRoot.IsValid())
	{
		FormRoot->SetWorldTransform(FTransform(Rot, World, FVector(FormScale)));
		FS47ClipPose Pose;
		// The Nordic stands too still: its clock held while it stands.
		Pose.Clock = Form == EForm::Nordic && !bMoving ? 0. : Now;
		Pose.Stand = Form == EForm::TallOne ? ES47Clip::Observe : Form == EForm::Roswell ? ES47Clip::Listen : ES47Clip::Idle;
		Pose.Move = bMoving ? (FormRig->Clips && FormRig->Clips->Has(ES47Clip::Run) ? ES47Clip::Run : ES47Clip::Walk) : Pose.Stand;
		if (Form == EForm::PaleOne && Phase == EPhase::Standing && Age < 2.5) Pose.Act = ES47Clip::Angry;
		FormRig->PlayClips(Pose);
		const FLinearColor Glow = S47TripoNew::CosmicSkinEmissive(Clock);
		for (const auto& D : FormGlow) if (D.IsValid()) D->SetVectorParameterValue(TEXT("EmissiveFactor"), Glow);
	}
	if (FormStatic.IsValid()) FormStatic->SetWorldLocationAndRotation(World, Rot);
}

void FS47MidnightTurn::Effects()
{
	AS47Web* W = Ctx.M ? Ctx.M->Web.Get() : nullptr;
	if (!W) return;
	const auto Fx = [W](const TCHAR* Path, const TCHAR* Name)
	{
		return S47FxPass::Make(W, W->GetRootComponent(), Path, *MakeUniqueObjectName(W, UNiagaraComponent::StaticClass(), FName(Name)).ToString());
	};
	const S47FxPass::ETier Tier = S47FxPass::Tier(Ctx.M);
	if (UNiagaraComponent* C = Fx(S47FxPass::Smoke, TEXT("S47TurnSmoke")))
	{
		S47FxPass::FSmoke S;
		S.Rate = float(80. * S47FxPass::Share(Tier)); S.Rise = 55; S.Spread = 70; S.Size = 45; S.Grow = 240; S.Life = 2.4f;
		S.Color = FLinearColor(.07f, .07f, .06f, .5f);
		C->SetWorldLocation(S47Three::ToUE(Three(At, .05)));
		S47FxPass::Apply(C, S47FxPass::SmokeFrame(S));
		C->SetVisibility(true); C->Activate(true);
		SmokeFx = C; SmokeLeft = .9;
	}
	// Sparks from the tube overhead (indoors only: the hopper has a yard lamp, not tubes).
	if (Site != S47MidnightTurn::ESite::Bin && S47FxPass::Has(S47MidnightTurnLocal::ArcSparks))
		if (UNiagaraComponent* C = Fx(S47MidnightTurnLocal::ArcSparks, TEXT("S47TurnSparks")))
		{
			C->SetWorldLocation(S47Three::ToUE(Three(At, 2.75)));
			C->SetVariableInt(TEXT("User.SparkCount"), Tier == S47FxPass::ETier::Low ? 24 : 70);
			C->SetVariableLinearColor(TEXT("User.SparkColor"), FLinearColor(1.f, .82f, .5f));
			C->SetVariableVec3(TEXT("User.Direction"), FVector(.2, -.1, -1.));
			C->SetVariableFloat(TEXT("User.GroundZ"), -270.f);
			C->SetVisibility(true); C->Activate(true);
			SparkFx = C;
		}
	FxLeft = 5.;
}

void FS47MidnightTurn::StepEffects(double Dt)
{
	if (SmokeLeft > 0. && (SmokeLeft -= Dt) <= 0. && SmokeFx.IsValid())
	{
		S47FxPass::FSmoke S; S.Rate = 0;
		S47FxPass::Apply(SmokeFx.Get(), S47FxPass::SmokeFrame(S));
	}
	if (FxLeft > 0. && (FxLeft -= Dt) <= 0.)
	{
		if (SmokeFx.IsValid()) SmokeFx->DestroyComponent();
		if (SparkFx.IsValid()) SparkFx->DestroyComponent();
		SmokeFx.Reset(); SparkFx.Reset();
	}
}

void FS47MidnightTurn::RemoveLocal()
{
	if (Local.Rig)
	{
		for (auto& G : Local.Rig->Glints) if (G.IsValid()) G->DestroyComponent();
		if (Local.Rig->Mesh.IsValid()) Local.Rig->Mesh->DestroyComponent();
		Local.Rig.Reset();
	}
	if (Local.Root.IsValid()) Local.Root->DestroyComponent();
	if (Local.Static.IsValid()) Local.Static->DestroyComponent();
	Local = S47MidnightTurn::FTaken();
}

void FS47MidnightTurn::RemoveForm()
{
	if (FormRig)
	{
		for (auto& G : FormRig->Glints) if (G.IsValid()) G->DestroyComponent();
		if (FormRig->Mesh.IsValid()) FormRig->Mesh->DestroyComponent();
		FormRig.Reset();
	}
	if (FormRoot.IsValid()) FormRoot->DestroyComponent();
	if (FormStatic.IsValid()) FormStatic->DestroyComponent();
	FormRoot.Reset(); FormStatic.Reset(); FormGlow.Reset();
}

void FS47MidnightTurn::RemoveShell()
{
	if (ShellRig)
	{
		for (auto& G : ShellRig->Glints) if (G.IsValid()) G->DestroyComponent();
		if (ShellRig->Mesh.IsValid()) ShellRig->Mesh->DestroyComponent();
		ShellRig.Reset();
	}
	if (ShellRoot.IsValid()) ShellRoot->DestroyComponent();
	if (ShellStatic.IsValid()) ShellStatic->DestroyComponent();
	if (Bundle.IsValid()) Bundle->DestroyComponent();
	ShellRoot.Reset(); ShellStatic.Reset(); Bundle.Reset();
}

// ---------- the skin ----------

FString FS47MidnightTurn::ShellPrompt() const
{
	if (!IsValid(Ctx.M) || !Ctx.M->Player || Phase == EPhase::Turning) return {};
	const AS47Walker* Clerk = Ctx.M->Player.Get();
	const FVector2D ClerkAt(Clerk->Pos.X, Clerk->Pos.Z);
	const auto Facing = [&](const FVector& Point, double Dot) { return (S47Three::ToUE(Point) - Clerk->EyeUE()).GetSafeNormal().Dot(Clerk->ForwardUE()) >= Dot; };
	if (Shell == EShell::Carried)
	{
		const bool bAtBin = FVector2D::Distance(ClerkAt, FVector2D(Ctx.BinAim.X, Ctx.BinAim.Z)) < 2.4 && Facing(Ctx.BinAim, .7);
		return bAtBin ? TEXT("Throw the skin into the refuse container") : TEXT("Put the skin down");
	}
	if (Shell == EShell::Lying && FVector2D::Distance(ClerkAt, ShellAt) < 1.7 && Facing(Three(ShellAt, .2), .55) && (!Ctx.HandsFree || Ctx.HandsFree()))
		return TEXT("Roll up the empty skin");
	return {};
}

bool FS47MidnightTurn::UseShell()
{
	const FString Action = ShellPrompt();
	if (Action.IsEmpty()) return false;
	AS47Web* W = Ctx.M->Web.Get();
	AS47Walker* Clerk = Ctx.M->Player.Get();
	if (Shell == EShell::Lying)
	{
		// Rolled up into a bundle the size of a sack and carried like one.
		if (ShellRig || ShellRoot.IsValid() || ShellStatic.IsValid())
		{
			if (Bundle.IsValid()) Bundle->DestroyComponent();
			Bundle.Reset();
			if (ShellRig) { if (ShellRig->Mesh.IsValid()) ShellRig->Mesh->DestroyComponent(); ShellRig.Reset(); }
			if (ShellRoot.IsValid()) ShellRoot->DestroyComponent();
			if (ShellStatic.IsValid()) ShellStatic->DestroyComponent();
			ShellRoot.Reset(); ShellStatic.Reset();
		}
		if (!Bundle.IsValid() && W)
		{
			auto* C = S47MidnightTurnLocal::Component<UStaticMeshComponent>(W);
			if (UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"), nullptr, LOAD_NoWarn | LOAD_Quiet)) C->SetStaticMesh(Sphere);
			if (UMaterialInterface* Bag = LoadObject<UMaterialInterface>(nullptr, S47MidnightTurnLocal::ShellBag, nullptr, LOAD_NoWarn | LOAD_Quiet)) C->SetMaterial(0, Bag);
			S47MidnightTurnLocal::Tint(C, FLinearColor(.42f, .30f, .26f));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false);
			C->SetWorldScale3D(FVector(.38, .30, .46));
			Bundle = C;
		}
		if (UCameraComponent* Cam = Clerk->FindComponentByClass<UCameraComponent>())
			if (Bundle.IsValid())
			{
				Bundle->AttachToComponent(Cam, FAttachmentTransformRules::KeepWorldTransform);
				Bundle->SetRelativeLocationAndRotation(FVector(60, -30, -34), FRotator(0, 0, -18));
			}
		Shell = EShell::Carried;
		if (Ctx.M->Audio) Ctx.M->Audio->Sfx(TEXT("paper0"), FS47Sound{ .Gain = .4f, .Rate = .5f, .At = Clerk->Pos });
		if (Ctx.Say) Ctx.Say(TEXT("You roll it up. It is warm, and lighter than a coat. Out to the refuse container on the pump side."));
		UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form skin rolled up and carried"));
		return true;
	}
	if (Action.StartsWith(TEXT("Throw")))
	{
		if (Bundle.IsValid()) Bundle->DestroyComponent();
		Bundle.Reset();
		Shell = EShell::Disposed;
		if (Ctx.M->Audio) Ctx.M->Audio->Sfx(TEXT("metalTap"), FS47Sound{ .Gain = .45f, .Rate = .5f, .At = Ctx.BinAim });
		const bool bPiled = Ctx.Binned && Ctx.Binned(); // BINPILE: it stays in the bin, and the heap says its own line
		if (Ctx.Say && !bPiled) Ctx.Say(TEXT("It goes into the refuse container. The lid barely closes on it."));
		UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form skin carried out to the refuse container"));
		return true;
	}
	// Put down where the clerk stands, a little ahead.
	const FVector Ahead = Clerk->ForwardUE();
	ShellAt = FVector2D(Clerk->Pos.X, Clerk->Pos.Z) + FVector2D(Ahead.X, Ahead.Y).GetSafeNormal() * .6;
	if (Bundle.IsValid())
	{
		Bundle->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Bundle->SetWorldLocationAndRotation(S47Three::ToUE(Three(ShellAt, .14)), FRotator(0, 0, 90));
	}
	Shell = EShell::Lying;
	UE_LOG(LogS47MidnightTurn, Display, TEXT("S47 Midnight: true form skin set down at %.2f,%.2f"), ShellAt.X, ShellAt.Y);
	return true;
}

FString FS47MidnightTurn::ReportLine() const
{
	if (!bTurnedTonight) return {};
	if (Shell == EShell::Disposed) return TEXT("Closing cleanup: the empty skin went into the refuse container.");
	if (ShellLeft()) return ShellSite == S47MidnightTurn::ESite::Bin && Shell == EShell::Lying && FVector2D::Distance(ShellAt, FVector2D(Ctx.BinAim.X, Ctx.BinAim.Z)) < 6.
		? TEXT("Morning audit: an empty skin found by the refuse hopper. The day manager wants it explained.")
		: TEXT("Morning audit: an empty skin found on the shop floor. The day manager wants it explained.");
	return {};
}
