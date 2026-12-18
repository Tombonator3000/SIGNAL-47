#include "S47StrikeField.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "S47Album.h"
#include "S47Audio.h"
#include "S47PhotoLab.h"
#include "S47FieldCamera.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FxPass.h"
#include "S47SkyFlicker.h"
#include "NiagaraComponent.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47RoadTerrain.h"
#include "S47Sky.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "S47World.h"
#include "S47WorldLife.h"
#include "SS47FieldMap.h"

// STRIKE-FIELD-20261116: Tafoya Flat on the world (S47StrikeField.h; the pure rules in S47StrikeFieldRules.cpp). Stand-ins: the bolt is
// engine cylinders with the web export's additive material, the fulgurite a short crooked glassy cylinder, a burn a flat dark disc, the
// gate a post and a tin plate; the crack and the buzz are made from noise here, the thunder is the game's own (US47Audio::Thunder).

namespace S47StrikeFieldLocal
{
	using namespace S47StrikeField;
	// what the rest of the game reads (FS47StrikeField's statics), written by Step
	struct FShared { bool bLive = false; double StormK = 0, Interf = 0, Radio = 0, Wander = 0, PlayerK = 0, Rain = 0; FVector2D Player = FVector2D(CX, CZ); };
	FShared G;
	const TCHAR* const AddBase = TEXT("/Game/Web/Base/M_Web_Unlit_Add.M_Web_Unlit_Add");
	const TCHAR* const LitBase = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
	const TCHAR* const CylPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* const CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
	constexpr double CloudBase = 1300;   // metres over the ground the channel comes out of
	constexpr int32 MaxFulgurites = 24, MaxBurns = 48;
	constexpr double SaroZ_Fallback = -300;
	double Smooth01(double V) { const double K = FMath::Clamp(V, 0.0, 1.0); return K * K * (3 - 2 * K); }
	bool TestFlag() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("S47StrikeFieldTest")); return b; }
	FString Root() { return FPaths::ProjectSavedDir() / TEXT("StrikeFieldTest"); }
}
using namespace S47StrikeFieldLocal;

// ---------- the statics ----------

double FS47StrikeField::StormK() { return G.bLive ? G.StormK : 0.0; }
double FS47StrikeField::Interference() { return G.bLive ? G.Interf : 0.0; }
double FS47StrikeField::RadioNoise() { return G.bLive ? G.Radio : 0.0; }
double FS47StrikeField::NeedleWander() { return G.bLive ? G.Wander : 0.0; }

void FS47StrikeField::AddWeather(S47Weather::FNow& Want)
{
	if (!G.bLive) return;
	// the storm where the player is: all of it in the field, easing out over a couple of kilometres
	const double K = G.StormK * G.PlayerK;
	if (K <= .01) return;
	Want.Wind = FMath::Max(Want.Wind, .85 * K);
	Want.Mph = FMath::Max(Want.Mph, 8 + 26 * .85 * K);
	Want.Rain = FMath::Max(Want.Rain, G.Rain);
	Want.CloudBias = FMath::Max(Want.CloudBias, .3 * K);
	// the wind turns in toward the field as the cell draws it (DirX, DirZ: the way it blows, x east, z south)
	const FVector2D To = FVector2D(CX, CZ) - G.Player;
	if (To.SizeSquared() > 100 && K > .2)
	{
		const FVector2D D = To.GetSafeNormal(), Was(Want.DirX, Want.DirZ);
		const FVector2D Mix = (Was * (1 - K) + D * K).GetSafeNormal();
		if (!Mix.IsNearlyZero()) { Want.DirX = Mix.X; Want.DirZ = Mix.Y; }
	}
}

// ---------- life ----------

FS47StrikeField::~FS47StrikeField() { ClearWorld(); }

void FS47StrikeField::Begin(const S47J::FObj& Saved)
{
	Stop();
	Life = MakeShared<uint8>(0);
	bTest = TestFlag();
	Fulg.Reset(); Burns.Reset();
	for (const TSharedPtr<FJsonValue>& V : S47J::Arr(Saved, TEXT("fulgurites")))
	{
		const S47J::FObj O = V.IsValid() ? V->AsObject() : nullptr;
		if (!O.IsValid()) continue;
		FFulgurite F; F.Id = S47J::Str(O, TEXT("id")).Left(32); F.X = S47J::Num(O, TEXT("x")); F.Z = S47J::Num(O, TEXT("z")); F.At = S47J::Num(O, TEXT("at")); F.bTaken = S47J::Bool(O, TEXT("taken"));
		if (!F.Id.IsEmpty() && FMath::IsFinite(F.X) && FMath::IsFinite(F.Z) && Fulg.Num() < MaxFulgurites) Fulg.Add(F);
	}
	for (const TSharedPtr<FJsonValue>& V : S47J::Arr(Saved, TEXT("burns")))
	{
		const S47J::FObj O = V.IsValid() ? V->AsObject() : nullptr;
		if (!O.IsValid()) continue;
		FBurn B; B.Id = S47J::Str(O, TEXT("id")).Left(32); B.X = S47J::Num(O, TEXT("x")); B.Z = S47J::Num(O, TEXT("z")); B.At = S47J::Num(O, TEXT("at")); B.R = FMath::Clamp(S47J::Num(O, TEXT("r"), 2), .5, 5.0);
		if (!B.Id.IsEmpty() && FMath::IsFinite(B.X) && FMath::IsFinite(B.Z) && Burns.Num() < MaxBurns) Burns.Add(B);
	}
	MarkSerial = FMath::Max(0, S47J::Int(Saved, TEXT("serial")));
	Seen = FMath::Max(0, S47J::Int(Saved, TEXT("seen")));
	GearDeadUntil = S47J::Num(Saved, TEXT("gearDeadUntil"), -1);
	Source = S47J::Str(Saved, TEXT("source")).Left(40);
	Forced.Reset();
	if (const S47J::FObj F = S47J::Obj(Saved, TEXT("forced")); F.IsValid())
	{
		S47StrikeField::FStorm S; S.bForced = true; S.Day = S47J::Int(F, TEXT("day")); S.Index = 9;
		S.Start = S47J::Num(F, TEXT("start")); S.Build = FMath::Max(1.0, S47J::Num(F, TEXT("build"), 40)); S.Peak = FMath::Max(1.0, S47J::Num(F, TEXT("peak"), 4800)); S.Fade = FMath::Max(1.0, S47J::Num(F, TEXT("fade"), 1200));
		if (FMath::IsFinite(S.Start)) Forced = S;
	}
	// the storm and the danger start again from the clock; nothing near can be owed across a load
	bHaveStorm = false; LastStorm.Empty(); Queue.Reset(); NextStrike = 0; CurPhase = S47StrikeField::EPhase::None; CurK = 0;
	Danger = S47StrikeField::FDanger(); NearDue = -1; LastClock = -1;
	UE_LOG(LogTemp, Display, TEXT("S47: strike field: begun, %d fulgurites (%d standing), %d burns, %d strikes seen%s"), Fulg.Num(),
		Fulg.FilterByPredicate([](const FFulgurite& F) { return !F.bTaken; }).Num(), Burns.Num(), Seen, Forced ? TEXT(", a storm forced") : TEXT(""));
}

void FS47StrikeField::Stop()
{
	Life.Reset();
	G = FShared();
	FS47Sky::Strike = FS47Sky::FStrikeSky();
	if (BuzzGain.IsValid() && M && M->Audio && M->Audio->Ctx.IsValid()) BuzzGain->Gain.SetTargetAtTime(0, M->Audio->Ctx->CurrentTime(), .05);
	ClearWorld();
}

void FS47StrikeField::ClearWorld()
{
	auto Kill = [](UActorComponent* C) { if (IsValid(C)) C->DestroyComponent(); };
	for (FBolt& B : Bolts) { for (auto& C : B.Comps) Kill(C.Get()); Kill(B.Foot.Get()); Kill(B.High.Get()); }
	Bolts.Reset();
	for (auto& C : Pool) Kill(C.Get());
	Pool.Reset();
	for (auto& L : LightPool) Kill(L.Get());
	LightPool.Reset();
	for (FFxSlot& F : FxPool) Kill(F.C.Get());
	FxPool.Reset();
	Kill(RainFx.Get()); RainFx.Reset(); RainIdle = 0; RainCover = S47RainCover::FState();
	for (auto& P : Marks) Kill(P.Value.Get());
	Marks.Reset();
	for (auto& C : GateParts) Kill(C.Get());
	GateParts.Reset();
	bBuilt = false;
}

S47J::FObj FS47StrikeField::Save() const
{
	const S47J::FObj O = S47J::New();
	TArray<TSharedPtr<FJsonValue>> Fs, Bs;
	for (const FFulgurite& F : Fulg)
	{
		const S47J::FObj J = S47J::New();
		S47J::Set(J, TEXT("id"), F.Id); S47J::Set(J, TEXT("x"), F.X); S47J::Set(J, TEXT("z"), F.Z); S47J::Set(J, TEXT("at"), F.At);
		if (F.bTaken) S47J::Set(J, TEXT("taken"), true);
		Fs.Add(MakeShared<FJsonValueObject>(J));
	}
	for (const FBurn& B : Burns)
	{
		const S47J::FObj J = S47J::New();
		S47J::Set(J, TEXT("id"), B.Id); S47J::Set(J, TEXT("x"), B.X); S47J::Set(J, TEXT("z"), B.Z); S47J::Set(J, TEXT("at"), B.At); S47J::Set(J, TEXT("r"), B.R);
		Bs.Add(MakeShared<FJsonValueObject>(J));
	}
	if (Fs.Num()) O->SetArrayField(TEXT("fulgurites"), Fs);
	if (Bs.Num()) O->SetArrayField(TEXT("burns"), Bs);
	if (MarkSerial > 0) S47J::Set(O, TEXT("serial"), MarkSerial);
	if (Seen > 0) S47J::Set(O, TEXT("seen"), Seen);
	if (GearDeadUntil > 0) S47J::Set(O, TEXT("gearDeadUntil"), GearDeadUntil);
	if (!Source.IsEmpty()) S47J::Set(O, TEXT("source"), Source);
	if (Forced)
	{
		const S47J::FObj F = S47J::New();
		S47J::Set(F, TEXT("day"), Forced->Day); S47J::Set(F, TEXT("start"), Forced->Start); S47J::Set(F, TEXT("build"), Forced->Build); S47J::Set(F, TEXT("peak"), Forced->Peak); S47J::Set(F, TEXT("fade"), Forced->Fade);
		S47J::Set(O, TEXT("forced"), F);
	}
	return O;
}

void FS47StrikeField::FillMap(FS47MapView& View) const
{
	if (!S47StrikeField::On()) return;
	double OnSaroX = 0, OnSaroZ = 0;
	if (!S47OpenLand::RoadOf(TEXT("saro"), 9, 0, OnSaroX, OnSaroZ)) OnSaroZ = SaroZ_Fallback;
	FS47MapPin P; P.East = CX; P.South = CZ - OnSaroZ; P.Label = Title(); P.bHeard = Seen == 0;
	View.Pins.Add(P);
}

double FS47StrikeField::ClockNow() const { return M && M->Freeform ? M->Freeform->Clock() : 0.0; }

bool FS47StrikeField::PlayerRoad(double& OutX, double& OutZ, bool& bOutInTruck) const
{
	double Heading = 0; FString Area;
	bOutInTruck = false;
	return M && S47FieldMap::Me(M, OutX, OutZ, Heading, Area, bOutInTruck);
}

bool FS47StrikeField::World(double X, double Z, FVector& OutThree) const
{
	if (!M || !M->Web) return false;
	const FString Leg = M->Web->Area();
	if (Leg.IsEmpty() || Leg == TEXT("roswell") || Leg == TEXT("room6")) return false;
	const FVector At = S47OpenLand::FromRoad(Leg, X, Z);
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	OutThree = FVector(At.X, Road.Y + S47RoadTerrain::SurfaceY(X, Z), At.Z);
	return true;
}

// ---------- the world's pieces ----------

bool FS47StrikeField::Build()
{
	if (bBuilt) return true;
	if (!M || !IsValid(M->Web.Get())) return false;
	UMaterialInterface* Add = LoadObject<UMaterialInterface>(nullptr, AddBase);
	UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, LitBase);
	if (!Add || !Lit) return false;
	UMaterialInstanceDynamic* B = UMaterialInstanceDynamic::Create(Add, M->Web.Get());
	B->SetVectorParameterValue(TEXT("Color"), FLinearColor(2.6f, 2.5f, 3.4f)); // violet-white, the reference's colour
	BoltMat = B;
	UMaterialInstanceDynamic* Gl = UMaterialInstanceDynamic::Create(Lit, M->Web.Get());
	Gl->SetVectorParameterValue(TEXT("Color"), FLinearColor(.42f, .40f, .34f)); Gl->SetScalarParameterValue(TEXT("Roughness"), .18f); Gl->SetScalarParameterValue(TEXT("NativeLighting"), 1);
	GlassMat = Gl;
	UMaterialInstanceDynamic* Bu = UMaterialInstanceDynamic::Create(Lit, M->Web.Get());
	Bu->SetVectorParameterValue(TEXT("Color"), FLinearColor(.035f, .03f, .025f)); Bu->SetScalarParameterValue(TEXT("Roughness"), .95f); Bu->SetScalarParameterValue(TEXT("NativeLighting"), 1);
	BurnMat = Bu;
	UMaterialInstanceDynamic* Po = UMaterialInstanceDynamic::Create(Lit, M->Web.Get());
	Po->SetVectorParameterValue(TEXT("Color"), FLinearColor(.30f, .24f, .17f)); Po->SetScalarParameterValue(TEXT("Roughness"), .9f); Po->SetScalarParameterValue(TEXT("NativeLighting"), 1);
	PostMat = Po;
	bBuilt = true;
	// NIAGARA-PASS-20261116: four strikes' systems at once is more than a run ever overlaps (a fifth falls back to the segments)
	for (int32 I = 0; I < 4; ++I)
		if (UNiagaraComponent* C = S47FxPass::Make(M->Web.Get(), M->Web->GetRootComponent(), S47FxPass::Strike, *FString::Printf(TEXT("S47StrikeFx%d"), I))) FxPool.Add({ C, 0 });
	if (FxPool.Num()) RainFx = S47FxPass::Make(M->Web.Get(), M->Web->GetRootComponent(), S47FxPass::Rain, TEXT("S47StrikeRainFx"));
	SeatGate();
	for (const FFulgurite& F : Fulg) if (!F.bTaken) SeatMark(F.Id, F.X, F.Z, true, .05);
	for (const FBurn& Bn : Burns) SeatMark(Bn.Id, Bn.X, Bn.Z, false, Bn.R);
	UE_LOG(LogTemp, Display, TEXT("S47: strike field: built at road %.0f %.0f (%.0f x %.0f m), the gate at %.0f %.0f"), CX, CZ, X1 - X0, Z1 - Z0, GateX, GateZ);
	return true;
}

UStaticMeshComponent* FS47StrikeField::Seg()
{
	while (Pool.Num()) { UStaticMeshComponent* C = Pool.Pop().Get(); if (IsValid(C)) return C; }
	if (!M || !IsValid(M->Web.Get()) || !BoltMat.IsValid()) return nullptr;
	static int32 Serial = 0;
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(M->Web.Get(), *FString::Printf(TEXT("S47StrikeBolt%d"), ++Serial));
	C->SetupAttachment(M->Web->GetRootComponent());
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, CylPath));
	C->SetMaterial(0, BoltMat.Get());
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	C->bVisibleInReflectionCaptures = false;
	C->SetVisibleInRayTracing(false);
	C->RegisterComponent();
	return C;
}

UPointLightComponent* FS47StrikeField::Light()
{
	while (LightPool.Num()) { UPointLightComponent* L = LightPool.Pop().Get(); if (IsValid(L)) return L; }
	if (!M || !IsValid(M->Web.Get())) return nullptr;
	static int32 Serial = 0;
	UPointLightComponent* L = NewObject<UPointLightComponent>(M->Web.Get(), *FString::Printf(TEXT("S47StrikeLight%d"), ++Serial));
	L->SetupAttachment(M->Web->GetRootComponent());
	L->SetMobility(EComponentMobility::Movable);
	L->SetIntensityUnits(ELightUnits::Lumens);
	L->SetIntensity(0);
	L->SetLightColor(FLinearColor(.82f, .8f, 1.f));
	L->SetCastShadows(false);
	L->RegisterComponent();
	return L;
}

void FS47StrikeField::SeatMark(const FString& Id, double X, double Z, bool bGlass, double R)
{
	if (!bBuilt || !M || !IsValid(M->Web.Get())) return;
	FVector At;
	if (!World(X, Z, At)) return;
	UStaticMeshComponent* C = nullptr;
	if (TWeakObjectPtr<UStaticMeshComponent>* Have = Marks.Find(Id)) C = Have->Get();
	if (!C)
	{
		C = NewObject<UStaticMeshComponent>(M->Web.Get(), *FString::Printf(TEXT("S47StrikeMark_%s"), *Id.Replace(TEXT("."), TEXT("_"))));
		C->SetupAttachment(M->Web->GetRootComponent());
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, CylPath));
		C->SetMaterial(0, bGlass ? GlassMat.Get() : BurnMat.Get());
		C->SetCollisionEnabled(bGlass ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		C->SetCastShadow(bGlass);
		C->RegisterComponent();
		Marks.Add(Id, C);
	}
	// a fulgurite: a crooked tube a finger thick standing a hand out of the sand, leaning; a burn: a dark disc flush with the ground
	const uint32 H = GetTypeHash(Id);
	if (bGlass)
	{
		const double Lean = 8 + (H % 17), Turn = double(H % 360);
		C->SetWorldLocationAndRotation(S47Three::ToUE(At + FVector(0, .06, 0)), FRotator(Lean, Turn, 0));
		C->SetWorldScale3D(FVector(.025, .025, .16));
	}
	else
	{
		C->SetWorldLocationAndRotation(S47Three::ToUE(At + FVector(0, .012, 0)), FRotator(0, double(H % 360), 0));
		C->SetWorldScale3D(FVector(R * 2, R * 2 * (.75 + .25 * ((H >> 8) % 100) / 100.), .002));
	}
}

void FS47StrikeField::SeatGate()
{
	// the old gate post on the east edge and a tin plate on it (the only made thing there is, and it explains nothing)
	if (!bBuilt || !M || !IsValid(M->Web.Get()) || GateParts.Num()) return;
	FVector At;
	if (!World(GateX, GateZ, At)) return;
	struct FPart { const TCHAR* Mesh; FVector Local, Size; double Yaw; UMaterialInstanceDynamic* Mat; };
	const FPart Parts[] = {
		{ CylPath, FVector(0, .7, 0), FVector(.14, .14, 1.4), 0, PostMat.Get() },           // the post
		{ CylPath, FVector(0, .7, 3.4), FVector(.12, .12, 1.4), 0, PostMat.Get() },         // the far post
		{ CubePath, FVector(0, .62, 1.7), FVector(.04, .9, 3.2), 0, PostMat.Get() },        // the gate, hanging off one hinge, shut
		{ CubePath, FVector(.09, 1.15, 0), FVector(.005, .3, .45), 0, GlassMat.Get() },     // the tin sign
	};
	int32 I = 0;
	for (const FPart& P : Parts)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(M->Web.Get(), *FString::Printf(TEXT("S47StrikeGate%d"), I++));
		C->SetupAttachment(M->Web->GetRootComponent());
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, P.Mesh));
		C->SetMaterial(0, P.Mat);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->RegisterComponent();
		const FVector Three = At + FVector(P.Local.X, P.Local.Y, P.Local.Z);
		C->SetWorldLocationAndRotation(S47Three::ToUE(Three), FRotator(I == 3 ? 6 : 0, P.Yaw, 0));
		C->SetWorldScale3D(P.Size);
		GateParts.Add(C);
	}
}

// ---------- every frame ----------

void FS47StrikeField::Step(double Dt)
{
	if (!S47StrikeField::On() || !M || !M->Freeform || !M->Web || !M->Player || !Life.IsValid())
	{
		G.bLive = false; FS47Sky::Strike = FS47Sky::FStrikeSky();
		return;
	}
	if (!bBuilt) Build();
	const double Clock = ClockNow();
	StepStorm(Dt, Clock);
	StepBolts(Dt);
	StepDanger(Dt, Clock);
	StepShared(Clock);
	StepRain(Dt);
	LastClock = Clock;
	if (bTest) TestStep(Dt);
}

void FS47StrikeField::StepStorm(double Dt, double Clock)
{
	using namespace S47StrikeField;
	const int32 Seed = M->Freeform->Seed();
	const int32 CalDay = int32(FMath::FloorToDouble(Clock / 86400.0)) + 1;
	TArray<FStorm> Cands;
	if (Forced) Cands.Add(*Forced);
	Cands.Append(Plan(Seed, CalDay - 1));
	Cands.Append(Plan(Seed, CalDay));
	const FStorm* Now = nullptr; double K = 0; EPhase Ph = EPhase::None;
	for (const FStorm& S : Cands) { double Kk = 0; const EPhase P = PhaseAt(S, Clock, Kk); if (P != EPhase::None) { Now = &S; K = Kk; Ph = P; break; } }
	if (Forced && Clock >= Forced->End()) Forced.Reset();
	if (!Now)
	{
		if (bHaveStorm) UE_LOG(LogTemp, Display, TEXT("S47: strike field: the storm %s has passed, %d strikes"), *LastStorm, NextStrike);
		bHaveStorm = false; CurPhase = EPhase::None; CurK = 0; LastStorm.Empty();
		return;
	}
	const FString Key = FString::Printf(TEXT("%d.%d%s"), Now->Day, Now->Index, Now->bForced ? TEXT("f") : TEXT(""));
	const bool bJumped = LastClock >= 0 && FMath::Abs(Clock - LastClock) > 120;
	if (Key != LastStorm)
	{
		LastStorm = Key; Cur = *Now; bHaveStorm = true; Queue = Strikes(Cur, Seed); NextStrike = 0; PhaseReal = 0; CurPhase = EPhase::None;
		UE_LOG(LogTemp, Display, TEXT("S47: strike field: storm %s over Tafoya Flat, %s to %s, %d strikes planned"), *Key,
			*S47Weather::ClockWords(FMath::Fmod(Cur.Start, 86400.)), *S47Weather::ClockWords(FMath::Fmod(Cur.End(), 86400.)), Queue.Num());
		// heard about from anywhere on the land within a few miles: the sky going dark over there
		double Px = 0, Pz = 0; bool bTruck = false;
		if (Ph == EPhase::Build && M->UI && PlayerRoad(Px, Pz, bTruck) && FieldK(Px, Pz, 6000) > 0) M->UI->Toast(Words()[10], 4.f);
		// arrived into it by a rest or a test's jump: what fell meanwhile is on the ground
		if (bJumped && Ph != EPhase::Build) for (int32 I = 0; I < Queue.Num() && I < 8; I += 2) LeaveMarks(Queue[I], Clock);
	}
	if (Ph != CurPhase) { CurPhase = Ph; PhaseReal = 0; while (NextStrike < Queue.Num() && int32(Queue[NextStrike].Phase) < int32(Ph)) ++NextStrike; }
	else PhaseReal += FMath::Max(0.0, Dt);
	CurK = K;
	// the strikes of this part of the storm, on the player's seconds
	while (NextStrike < Queue.Num() && Queue[NextStrike].Phase == Ph && Queue[NextStrike].At <= PhaseReal)
	{
		Fire(Queue[NextStrike], false);
		++NextStrike;
	}
}

void FS47StrikeField::Fire(const S47StrikeField::FStrike& S, bool bNear)
{
	const double Clock = ClockNow();
	++Seen;
	LeaveMarks(S, Clock);
	double Px = 0, Pz = 0; bool bTruck = false;
	const bool bMe = PlayerRoad(Px, Pz, bTruck);
	const double Away = bMe ? FVector2D(S.X - Px, S.Z - Pz).Size() : 1e5;
	// the bolt and its lights, drawn where there is a world to draw it in
	FVector Base;
	if (bBuilt && World(S.X, S.Z, Base))
	{
		FBolt Bolt; Bolt.Base = Base; Bolt.Top = Base + FVector(0, CloudBase, 0); Bolt.Power = S.Power; Bolt.X = S.X; Bolt.Z = S.Z;
		Bolt.Life = .55 + .35 * S.Power;
		FRandomStream Rs(int32(S.Shape & 0x7fffffff));
		// the main channel: down from the cloud in steps that wander, to the strike point
		const int32 Steps = 16;
		FVector Prev = Bolt.Top + FVector(Rs.FRandRange(-90, 90), 0, Rs.FRandRange(-90, 90));
		TArray<FVector> Main; Main.Add(Prev);
		for (int32 I = 1; I <= Steps; ++I)
		{
			const double T = double(I) / Steps;
			FVector Next = FMath::Lerp(Prev, Base, 1.0 / (Steps - I + 1));
			if (I < Steps) Next += FVector(Rs.FRandRange(-1, 1), 0, Rs.FRandRange(-1, 1)) * (CloudBase / Steps) * .55 * (1 - .5 * T);
			else Next = Base;
			Bolt.Segs.Add({ Prev, Next, 1.0 });
			Main.Add(Next); Prev = Next;
		}
		// the branches: off the upper two thirds, out and down, thinning, each a few steps
		for (int32 Br = 0; Br < S.Branches; ++Br)
		{
			int32 From = Rs.RandRange(1, Steps * 2 / 3);
			FVector P = Main[From];
			const FVector2D Out = FVector2D(Rs.FRandRange(-1, 1), Rs.FRandRange(-1, 1)).GetSafeNormal();
			const int32 Len = Rs.RandRange(3, 6);
			for (int32 I = 0; I < Len; ++I)
			{
				const double L = CloudBase / Steps * Rs.FRandRange(.7, 1.2);
				const FVector N = P + FVector(Out.X * L * .8 + Rs.FRandRange(-.3, .3) * L, -L * Rs.FRandRange(.5, .9), Out.Y * L * .8 + Rs.FRandRange(-.3, .3) * L);
				Bolt.Segs.Add({ P, N, .45 * (1 - double(I) / Len) + .12 });
				P = N;
			}
		}
		// NIAGARA-PASS-20261116: the channel, its branches, the embers and the steam from NS_S47_Strike, seeded by the strike's shape
		// (its top is the first step of the same wandering channel); the segments stay for the field camera, which Niagara does not reach
		if (UNiagaraComponent* Fx = StrikeFx())
		{
			Fx->SetWorldLocation(S47Three::ToUE(Base));
			S47FxPass::Apply(Fx, S47FxPass::StrikeStart(S47Three::ToUE(Main[0]) - S47Three::ToUE(Base), S.Shape, S.Branches, S.Power, S47FxPass::Tier(M), M->Flow && M->Flow->bCalmFlash));
			S47FxPass::Apply(Fx, S47FxPass::StrikeFrame(1, S47FxPass::StrikeWidthCm(1000, 1)));
			Fx->Activate(true);
			Bolt.Fx = Fx;
		}
		for (int32 I = 0; I < Bolt.Segs.Num(); ++I) if (UStaticMeshComponent* C = Seg()) { C->SetVisibility(true); S47SkyFlicker::FilmOnly(C, !Bolt.Fx.IsValid() || bExposing); Bolt.Comps.Add(C); } // (SKY-FLICKER-20261125: out of the depth pass too, else a black line through the Niagara bolt)
		if (UPointLightComponent* L = Light()) { L->SetWorldLocation(S47Three::ToUE(Base + FVector(0, 4, 0))); L->SetAttenuationRadius(140000); Bolt.Foot = L; }
		if (UPointLightComponent* L = Light()) { L->SetWorldLocation(S47Three::ToUE(Base + FVector(0, CloudBase * .55, 0))); L->SetAttenuationRadius(600000); Bolt.High = L; }
		Bolts.Add(MoveTemp(Bolt));
		while (Bolts.Num() > 6) { FBolt Old = Bolts[0]; Bolts.RemoveAt(0); FreeFx(Old); for (auto& C : Old.Comps) if (C.IsValid()) { C->SetVisibility(false); S47SkyFlicker::FilmOnly(C.Get(), true); Pool.Add(C); } if (Old.Foot.IsValid()) { Old.Foot->SetIntensity(0); LightPool.Add(Old.Foot); } if (Old.High.IsValid()) { Old.High->SetIntensity(0); LightPool.Add(Old.High); } }
	}
	// the thunder after the light: one second for every 343 metres; near, a crack first
	const double Delay = S47StrikeField::ThunderDelay(Away), Loud = S47StrikeField::ThunderLoud(Away) * S.Power;
	if (M->Audio && M->Audio->Ctx.IsValid())
	{
		TWeakObjectPtr<US47Audio> Au = M->Audio.Get();
		const float Strength = float(FMath::Clamp(Loud, .2, 1.0));
		M->Audio->Ctx->SetTimeout(Delay + .15, [Au, Strength] { if (Au.IsValid()) Au->Thunder(Strength); });
		if (Away < 600) Crack(FMath::Clamp(1.0 - Away / 600.0, .2, 1.0) * S.Power, Delay);
	}
	if (bNear) Hit(bTruck, Clock);
	else if (bMe && Away < 900) EnsureSource(Clock, TEXT("light"), FString::Printf(TEXT("strike.%d"), Seen));
	UE_LOG(LogTemp, Display, TEXT("S47: strike field: strike %d at road %.0f %.0f (%s), %.0f m from the player, thunder after %.1f s"), Seen, S.X, S.Z,
		S.Phase == S47StrikeField::EPhase::Build ? TEXT("build") : S.Phase == S47StrikeField::EPhase::Peak ? TEXT("peak") : TEXT("fade"), Away, Delay);
}

void FS47StrikeField::LeaveMarks(const S47StrikeField::FStrike& S, double Clock)
{
	// every strike on open ground scorches the brush; about one in three leaves a fulgurite in it
	const FString BurnId = FString::Printf(TEXT("burn.%d"), ++MarkSerial);
	FBurn B; B.Id = BurnId; B.X = S.X; B.Z = S.Z; B.At = Clock; B.R = 1.4 + 1.8 * S.Power;
	Burns.Add(B);
	SeatMark(B.Id, B.X, B.Z, false, B.R);
	while (Burns.Num() > MaxBurns) { const FString Old = Burns[0].Id; Burns.RemoveAt(0); if (auto* C = Marks.FindRef(Old).Get()) C->DestroyComponent(); Marks.Remove(Old); }
	if ((S.Shape >> 4) % 3 == 0 && S47StrikeField::InField(S.X, S.Z))
	{
		FFulgurite F; F.Id = FString::Printf(TEXT("fulg.%d"), MarkSerial); F.X = S.X + .4; F.Z = S.Z - .3; F.At = Clock;
		Fulg.Add(F);
		SeatMark(F.Id, F.X, F.Z, true, .05);
		// the oldest taken ones go first, then the oldest standing
		while (Fulg.Num() > MaxFulgurites)
		{
			int32 Drop = Fulg.IndexOfByPredicate([](const FFulgurite& X) { return X.bTaken; });
			if (Drop == INDEX_NONE) Drop = 0;
			const FString Old = Fulg[Drop].Id; Fulg.RemoveAt(Drop);
			if (auto* C = Marks.FindRef(Old).Get()) C->DestroyComponent(); Marks.Remove(Old);
		}
	}
}

void FS47StrikeField::StepBolts(double Dt)
{
	FVector Eye = M->Player->Pos + FVector(0, M->Player->Eye, 0);
	double Flash = 0; FVector FlashDir(0, 1, 0);
	FxT += FMath::Max(0.0, Dt);
	// a strike's system with nothing left in the air sleeps until the next strike takes it
	for (FFxSlot& F : FxPool) if (UNiagaraComponent* C = F.C.Get()) if (F.FreeAt > 0 && FxT >= F.FreeAt && C->IsActive()) C->DeactivateImmediate();
	for (int32 I = Bolts.Num() - 1; I >= 0; --I)
	{
		FBolt& B = Bolts[I];
		B.Age += Dt;
		// a return stroke or two: the channel flickers out, comes back, goes
		const double T = B.Age / B.Life;
		const double Flick = T < .12 ? 1.0 : T < .22 ? .25 : T < .34 ? .9 : T < .45 ? .2 : T < .6 ? .6 * (1 - (T - .45) / .15) : 0.0;
		const double Lit = Flick * B.Power;
		const double Dist = FVector::Dist(Eye, (B.Base + B.Top) * .5);
		for (int32 S = 0; S < B.Comps.Num() && S < B.Segs.Num(); ++S)
		{
			UStaticMeshComponent* C = B.Comps[S].Get();
			if (!C) continue;
			const bool bShow = Lit > .05;
			if (C->IsVisible() != bShow) C->SetVisibility(bShow);
			if (!bShow) continue;
			const FSeg& Sg = B.Segs[S];
			const FVector Mid = (Sg.A + Sg.B) * .5, Dir = Sg.B - Sg.A;
			// at least a pixel or two wide however far off: the channel is a line of light, not a rope
			const double SegDist = FVector::Dist(Eye, Mid);
			const double R = FMath::Max(.25, SegDist * .0014) * Sg.R * (.6 + .4 * Lit);
			C->SetWorldLocationAndRotation(S47Three::ToUE(Mid), FRotationMatrix::MakeFromZ(S47Three::DirToUE(Dir.GetSafeNormal())).Rotator());
			C->SetWorldScale3D(FVector(R * 2, R * 2, Dir.Size()));
		}
		if (UNiagaraComponent* Fx = B.Fx.Get()) S47FxPass::Apply(Fx, S47FxPass::StrikeFrame(Lit, S47FxPass::StrikeWidthCm(Dist, Lit)));
		if (B.Foot.IsValid()) B.Foot->SetIntensity(float(4.0e7 * Lit));
		if (B.High.IsValid()) B.High->SetIntensity(float(2.5e8 * Lit));
		// the flash on the dome and the land: all of it within two kilometres, a quarter at eight
		const double K = Lit * FMath::Lerp(1.0, .25, Smooth01((Dist - 2000) / 6000));
		if (K > Flash) { Flash = K; FlashDir = ((B.Base + B.Top) * .5 - Eye).GetSafeNormal(); }
		if (B.Age >= B.Life)
		{
			FreeFx(B);
			for (auto& C : B.Comps) if (C.IsValid()) { C->SetVisibility(false); S47SkyFlicker::FilmOnly(C.Get(), true); Pool.Add(C); }
			if (B.Foot.IsValid()) { B.Foot->SetIntensity(0); LightPool.Add(B.Foot); }
			if (B.High.IsValid()) { B.High->SetIntensity(0); LightPool.Add(B.High); }
			Bolts.RemoveAt(I);
		}
	}
	FS47Sky::Strike.Flash = Flash;
	FS47Sky::Strike.FlashDir = FlashDir;
}

// ---------- NIAGARA-PASS-20261116: the strike's and the rain's systems ----------

UNiagaraComponent* FS47StrikeField::StrikeFx()
{
	for (FFxSlot& F : FxPool)
		if (UNiagaraComponent* C = F.C.Get(); C && F.FreeAt >= 0 && FxT >= F.FreeAt) { F.FreeAt = -1; return C; }
	return nullptr;
}

void FS47StrikeField::FreeFx(FBolt& B)
{
	UNiagaraComponent* C = B.Fx.Get();
	B.Fx.Reset();
	if (!C) return;
	S47FxPass::Apply(C, S47FxPass::StrikeFrame(0, 10));
	// the channel is dark now; the embers land and cool and the steam thins out over the next six seconds
	for (FFxSlot& F : FxPool) if (F.C.Get() == C) F.FreeAt = FxT + 6.5;
}

void FS47StrikeField::Exposure(bool bOn)
{
	bExposing = bOn;
	for (const FBolt& B : Bolts) if (B.Fx.IsValid()) for (const auto& W : B.Comps) if (UStaticMeshComponent* C = W.Get()) S47SkyFlicker::FilmOnly(C, bOn);
}

void FS47StrikeField::StepRain(double Dt)
{
	UNiagaraComponent* C = RainFx.Get();
	if (!C || !M || !M->Player) return;
	const S47FxPass::FRain R = S47FxPass::RainRates(G.Rain, S47FxPass::Tier(M));
	const bool bWant = R.Cpu + R.Gpu > 0;
	if (!bWant)
	{
		// the drops in the air fall out, then it sleeps
		if (C->IsActive()) { S47FxPass::Apply(C, S47FxPass::RainFrame(R, FVector::ZeroVector, 0)); if ((RainIdle += Dt) > 2.5) C->DeactivateImmediate(); }
		return;
	}
	RainIdle = 0;
	S47RainCover::Claim(); // SHOWER-RAIN-20261125: the weather's shower rain stands aside here
	// at the player's feet (the streaks are short-lived, so they keep up with a walk; in the truck the cab keeps them out anyway);
	// RAIN-INDOOR-20261124: only where the sky is open over the ground, and faded out inside a building (S47RainCover)
	const S47Weather::FLive& Wx = S47Weather::Live();
	const FVector Wind = Wx.bOn ? S47Three::DirToUE(FVector(Wx.DirX, 0, Wx.DirZ)).GetSafeNormal2D() * (Wx.Mph * 44.7 * .5) : FVector::ZeroVector;
	// (REVIEW3-20261125: s47.weather.RainOcclusion 0 is the old box at the player's own point, as before)
	const FVector RainFeet = S47RainCover::Enabled() ? FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z) : M->Player->Pos;
	S47RainCover::Drive(RainCover, M, C, RainFeet, Dt, R.Cpu, R.Gpu, R.Splash, Wind, FMath::Max(FS47Sky::Strike.Flash, .0));
	if (!C->IsActive()) C->Activate(true);
}

void FS47StrikeField::StepDanger(double Dt, double Clock)
{
	using namespace S47StrikeField;
	RealT += FMath::Max(0.0, Dt);
	double Px = 0, Pz = 0; bool bTruck = false;
	const bool bMe = PlayerRoad(Px, Pz, bTruck);
	const bool bPlay = M->Mode == US47Main::EMode::Play && !M->ModalOpen();
	const bool bExposed = bMe && bPlay && !bTruck && InField(Px, Pz);
	S47StrikeField::StepDanger(Danger, bExposed, CurPhase, Dt);
	const TArray<FString> W = Words();
	const int32 StormId = int32(GetTypeHash(LastStorm));
	// the warnings, each once a storm (again after a strike near): the hair, then the buzz
	if (Danger.Stage >= 1 && HairSaid != StormId && M->UI) { HairSaid = StormId; M->UI->Thought(W[2], 5.f); UE_LOG(LogTemp, Display, TEXT("S47: strike field: warning 1, the hair (charge %.1f)"), Danger.Charge); }
	if (Danger.Stage >= 2 && BuzzSaid != StormId && M->UI) { BuzzSaid = StormId; M->UI->Thought(W[3], 5.f); UE_LOG(LogTemp, Display, TEXT("S47: strike field: warning 2, the buzz (charge %.1f)"), Danger.Charge); }
	// the buzz: a hum with a hiss in it, rising with the charge, only out in it on foot
	if (US47Audio* Audio = M->Audio.Get(); Audio && Audio->Ctx.IsValid() && Audio->SfxBus.IsValid() && Audio->NoiseBuffer())
	{
		const double Want = bExposed ? .075 * Danger.Buzz : 0.0;
		const TSharedRef<FS47AudioContext> Ctx = Audio->Ctx.ToSharedRef();
		FS47AudioContext::FBatch Batch(*Ctx);
		if (!BuzzGain.IsValid() && Want > 0)
		{
			auto Src = Ctx->CreateBufferSource(); Src->Buffer = Audio->NoiseBuffer(); Src->bLoop = true;
			auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Q.SetValue(5); Bp->Frequency.SetValue(3200);
			auto O = Ctx->CreateOscillator(); O->SetType(TEXT("sawtooth")); O->Frequency.SetValue(120);
			auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(900);
			auto Og = Ctx->CreateGain(); Og->Gain.SetValue(.5);
			BuzzGain = Ctx->CreateGain(); BuzzGain->Gain.SetValue(0);
			Src->Connect(Bp); Bp->Connect(BuzzGain); O->Connect(Lp); Lp->Connect(Og); Og->Connect(BuzzGain); BuzzGain->Connect(Audio->SfxBus);
			Src->Start(Ctx->CurrentTime(), FMath::FRand()); O->Start(Ctx->CurrentTime());
		}
		if (BuzzGain.IsValid()) BuzzGain->Gain.SetTargetAtTime(Want, Ctx->CurrentTime(), .2);
	}
	// drawn: a strike comes down beside the one standing in it, a moment after (never before both warnings: MayStrikeNear)
	if (MayStrikeNear(Danger) && CurPhase == EPhase::Peak && NearDue < 0) NearDue = RealT + 1.5 + FMath::FRand() * 3;
	if (NearDue >= 0 && RealT >= NearDue)
	{
		NearDue = -1;
		if (bExposed && MayStrikeNear(Danger))
		{
			FStrike K; K.Phase = CurPhase; K.Power = 1; K.Branches = 2; K.Shape = uint32(FMath::Rand()) << 4; // (Shape >> 4 is the roll for a fulgurite)
			const double A = FMath::FRand() * UE_DOUBLE_TWO_PI, R = 6 + FMath::FRand() * (NearM - 6);
			K.X = Px + FMath::Cos(A) * R; K.Z = Pz + FMath::Sin(A) * R;
			Fire(K, true);
		}
	}
	// in the truck at the peak, now and then one comes down on it: the light and the noise and nothing else
	if (bMe && bTruck && InField(Px, Pz) && CurPhase == EPhase::Peak && bPlay)
	{
		if ((TruckNearIn -= Dt) <= 0)
		{
			TruckNearIn = 25 + FMath::FRand() * 30;
			if (FMath::FRand() < .4) { FStrike K; K.Phase = CurPhase; K.X = Px + 3; K.Z = Pz - 2; K.Power = 1; K.Branches = 2; K.Shape = uint32(FMath::Rand()) * 3 + 1; Fire(K, true); }
		}
	}
	// a fulgurite catches the eye from close, on foot
	if (bMe && !bTruck && bPlay)
		for (const FFulgurite& F : Fulg)
			if (!F.bTaken && FVector2D(F.X - Px, F.Z - Pz).Size() < 14)
			{
				const int32 Serial = FCString::Atoi(*F.Id.RightChop(5));
				if (Serial > GlintSaid && M->UI) { GlintSaid = Serial; M->UI->Thought(W[15], 4.f); }
				break;
			}
	(void)Clock;
}

void FS47StrikeField::Hit(bool bInTruck, double Clock)
{
	const TArray<FString> W = S47StrikeField::Words();
	const bool bCalm = M->Flow && M->Flow->bCalmFlash;
	if (M->UI && !bCalm) M->UI->ShutterFlash();
	if (M->Player) M->Player->Shake = FMath::Max(M->Player->Shake, bInTruck ? .5 : 1.0);
	if (M->Audio) M->Audio->Beep(3900.f, 4.5f, bInTruck ? .008f : .03f, .25f, TEXT("sine")); // the ears ring
	if (bInTruck)
	{
		if (M->UI) M->UI->Thought(W[6], 5.f);
	}
	else
	{
		if (M->UI) M->UI->Alert(W[4], 5.f);
		// half the time it kills what is battery and wire on you until the morning (the next 08:00)
		if (FMath::FRand() < .5)
		{
			GearDeadUntil = (FMath::FloorToDouble((Clock - 8 * 3600.) / 86400.) + 1) * 86400. + 8 * 3600.;
			TWeakObjectPtr<US47UI> Ui = M->UI.Get();
			const FString Said = W[5];
			if (M->Audio && M->Audio->Ctx.IsValid()) M->Audio->Ctx->SetTimeout(4.0, [Ui, Said] { if (Ui.IsValid()) Ui->Thought(Said, 5.f); });
		}
		EnsureSource(Clock, TEXT("trace"), FString::Printf(TEXT("strike-near.%d"), Seen));
	}
	UE_LOG(LogTemp, Display, TEXT("S47: strike field: a strike near the player (%s)%s"), bInTruck ? TEXT("in the truck") : TEXT("on foot"), GearDeadUntil > Clock ? TEXT(", the lamp and the walkie dead till morning") : TEXT(""));
	// the warnings again before another
	Danger = S47StrikeField::FDanger(); HairSaid = BuzzSaid = -1;
	M->RequestAutosave();
}

void FS47StrikeField::Crack(double Strength, double When)
{
	// near, the strike itself: a hard tearing crack (white noise, high, very short) and a boom under it, before the thunder rolls
	US47Audio* Audio = M ? M->Audio.Get() : nullptr;
	if (!Audio || !Audio->Ctx.IsValid() || !Audio->SfxBus.IsValid() || !Audio->NoiseBuffer()) return;
	const TSharedRef<FS47AudioContext> Ctx = Audio->Ctx.ToSharedRef();
	{
		FS47AudioContext::FBatch Batch(*Ctx);
		const double T = Ctx->CurrentTime() + FMath::Max(0.0, When);
		auto Src = Ctx->CreateBufferSource(); Src->Buffer = Audio->NoiseBuffer();
		auto Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValueAtTime(2400, T); Hp->Frequency.ExponentialRampToValueAtTime(500, T + .4);
		auto Gn = Ctx->CreateGain(); Gn->Gain.SetValueAtTime(0, T); Gn->Gain.LinearRampToValueAtTime(1.1 * Strength, T + .003); Gn->Gain.ExponentialRampToValueAtTime(.001, T + .45);
		Src->Connect(Hp); Hp->Connect(Gn); Gn->Connect(Audio->SfxBus); Src->Start(T, FMath::FRand()); Src->Stop(T + .5);
	}
	Audio->Boom(float(FMath::Clamp(Strength, .2, 1.0)), nullptr, float(FMath::Max(0.0, When) + .02));
}

void FS47StrikeField::EnsureSource(double Clock, const FString& What, const FString& Ref)
{
	FS47FreeformSession& F = *M->Freeform;
	if (!F.SourcesLive()) return;
	bool bNew = false;
	const FString Id = F.FieldSources.Ensure(FS47FreeformSession::NightOf(Clock), TEXT("strike_field"), S47StrikeField::Title(), CX, CZ,
		bHaveStorm ? Cur.Start : Clock, bHaveStorm ? Cur.End() : Clock, &bNew);
	if (Id.IsEmpty()) return;
	Source = Id;
	F.FieldSources.Link(Id, What, Ref, Clock, true);
	if (bNew) UE_LOG(LogTemp, Display, TEXT("S47: strike field: a field source %s (%s)"), *Id, *What);
}

void FS47StrikeField::StepShared(double Clock)
{
	using namespace S47StrikeField;
	double Px = 0, Pz = 0; bool bTruck = false;
	const bool bMe = PlayerRoad(Px, Pz, bTruck);
	if (GearDeadUntil > 0 && Clock >= GearDeadUntil) { GearDeadUntil = -1; UE_LOG(LogTemp, Display, TEXT("S47: strike field: the lamp and the walkie work again")); }
	const bool bDead = GearDeadUntil > Clock;
	G.bLive = true;
	G.StormK = CurK;
	if (bMe) G.Player = FVector2D(Px, Pz);
	G.PlayerK = bMe ? FieldK(Px, Pz, 2500) : 0.0;
	const double Near = bMe ? FieldK(Px, Pz, 700) : 0.0;
	// between storms a little (the counter, a crackle now and then), in one a lot
	G.Interf = FMath::Clamp(Near * (.12 + .88 * CurK), 0.0, 1.0);
	G.Radio = bDead ? 1.0 : G.Interf * .7;
	G.Wander = Near * (5 + 55 * CurK);
	G.Rain = (CurPhase == EPhase::Peak || CurPhase == EPhase::Fade) && bMe ? CurK * FieldK(Px, Pz, 500) * .8 : 0.0;
	// the sky: the cell over the field, the cover over the player near it
	FS47Sky::FStrikeSky& Sky = FS47Sky::Strike;
	FVector Centre = FVector::ZeroVector;
	Sky.CellK = World(CX, CZ, Centre) ? CurK : 0.0;
	Sky.CentreThree = Centre;
	Sky.Cover = CurK * (bMe ? FieldK(Px, Pz, 1600) : 0.0) * .9;
	// the lamp: it stutters in the field in a storm, and is dead after a strike near
	if (M->Night && M->Night->Flashlight.IsValid())
	{
		FS47Flashlight& Lamp = *M->Night->Flashlight;
		Lamp.Sag(bDead ? 1.0 : 0.0, TEXT("strike"));
		Lamp.Flicker(Near * CurK * .45, TEXT("strike"));
	}
}

// ---------- the sample kit and the camera ----------

bool FS47StrikeField::SampleHere(double X, double Z, double Reach, FString& OutRef, double& OutAway, bool& bOutFulgurite) const
{
	OutRef.Empty(); OutAway = Reach; bOutFulgurite = false;
	for (const FFulgurite& F : Fulg)
	{
		const double D = FVector2D(F.X - X, F.Z - Z).Size();
		if (!F.bTaken && D <= OutAway) { OutRef = F.Id; OutAway = D; bOutFulgurite = true; }
	}
	if (bOutFulgurite) return true;
	const double Now = ClockNow();
	double Best = 1e9;
	for (const FBurn& B : Burns)
	{
		const double D = FVector2D(B.X - X, B.Z - Z).Size();
		if (D <= Reach + B.R && D < Best && Now - B.At < S47Samples::FreshFor) { OutRef = B.Id; OutAway = D; Best = D; }
	}
	return !OutRef.IsEmpty();
}

void FS47StrikeField::Sampled(const FString& Ref, bool bSoil)
{
	if (!bSoil || !Ref.StartsWith(TEXT("fulg."))) return;
	for (FFulgurite& F : Fulg)
		if (F.Id == Ref && !F.bTaken)
		{
			F.bTaken = true;
			if (UStaticMeshComponent* C = Marks.FindRef(Ref).Get()) C->SetVisibility(false);
			EnsureSource(ClockNow(), TEXT("trace"), Ref);
			UE_LOG(LogTemp, Display, TEXT("S47: strike field: fulgurite %s lifted into a jar"), *Ref);
		}
}

void FS47StrikeField::PhotoSubjects(TArray<FPhotoSubject>& Out) const
{
	for (const FBolt& B : Bolts)
	{
		if (B.Age > B.Life * .6) continue;
		// the whole bolt, for a picture from far off; its foot, for one from near (the lowest hundred metres)
		FPhotoSubject All, Foot; All.Group = Foot.Group = TEXT("strike"); All.bLamps = Foot.bLamps = true;
		for (int32 I = 0; I < B.Segs.Num() && I < B.Comps.Num(); ++I)
		{
			const FSeg& S = B.Segs[I];
			All.Box += S47Three::ToUE(S.A); All.Box += S47Three::ToUE(S.B);
			if (const UStaticMeshComponent* C = B.Comps[I].Get()) All.Parts.Add(C);
			if (S.A.Y < B.Base.Y + 100 && S.B.Y < B.Base.Y + 100)
			{
				Foot.Box += S47Three::ToUE(S.A); Foot.Box += S47Three::ToUE(S.B);
				if (const UStaticMeshComponent* C = B.Comps[I].Get()) Foot.Parts.Add(C);
			}
		}
		if (All.Box.IsValid) Out.Add(All);
		if (Foot.Box.IsValid) Out.Add(Foot);
	}
	double Px = 0, Pz = 0; bool bTruck = false;
	if (!PlayerRoad(Px, Pz, bTruck)) return;
	for (const FFulgurite& F : Fulg)
	{
		if (F.bTaken || FVector2D(F.X - Px, F.Z - Pz).Size() > 30) continue;
		const UStaticMeshComponent* C = Marks.FindRef(F.Id).Get();
		if (!C) continue;
		FPhotoSubject P; P.Group = TEXT("fulgurite"); P.Box = C->Bounds.GetBox().ExpandBy(4); P.Parts.Add(C);
		Out.Add(P);
	}
}

// ---------- developer ----------

void FS47StrikeField::ForceStorm(double BuildS)
{
	S47StrikeField::FStorm S; S.bForced = true; S.Index = 9;
	S.Start = ClockNow(); S.Day = int32(FMath::FloorToDouble(S.Start / 86400.0)) + 1;
	S.Build = FMath::Max(1.0, BuildS); S.Peak = 4800; S.Fade = 1200;
	Forced = S;
	UE_LOG(LogTemp, Display, TEXT("S47: strike field: a storm forced, building for %.0f game seconds"), S.Build);
}

// ---------- the test (-S47Freeform -S47StrikeField -S47StrikeFieldTest) ----------

bool FS47StrikeField::TestCheck(bool bOk, const FString& What)
{
	UE_LOG(LogTemp, Display, TEXT("S47 StrikeField %s stage%d: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), TestStage, *What);
	bTestOk &= bOk;
	return bOk;
}

void FS47StrikeField::TestStep(double Dt)
{
	if (bTestDone || !M->Freeform->Active() || M->Mode != US47Main::EMode::Play || !M->World) return;
	TestT += Dt;
	if (TestT < TestWait) return;
	US47World& Wd = *M->World;
	AS47Walker& P = *M->Player;
	// stand at a road-local point on foot, facing another, the eye's line LookUp metres up over that distance
	auto StandAt = [&](double X, double Z, double LookX, double LookZ, double LookUp)
	{
		const FString Leg = S47OpenLand::LegFor(TEXT("road"), X, Z);
		const FString Want = Leg == TEXT("road") ? FString(TEXT("diner")) : Leg;
		if (Wd.bDriving) Wd.bDriving = false;
		if (Wd.Area != Want) { if (Want == TEXT("diner")) Wd.PlaceTruck(Want); Wd.Enter(Want); }
		const FVector Spot = S47OpenLand::FromRoad(Leg, X, Z);
		P.bHeadMotion = false; P.Place(Spot.X, Spot.Z, 0); P.SettleOnFloor();
		const double DX = LookX - X, DZ = LookZ - Z;
		P.Yaw = S47OpenLand::Turned(TEXT("road"), Leg, FMath::Atan2(-DX, -DZ));
		P.Pitch = FMath::Clamp(FMath::Atan2(LookUp, FVector2D(DX, DZ).Size()), -1.3, 1.3);
	};
	auto Photo = [&](const TCHAR* Name, const TCHAR* Group) -> bool
	{
		FS47PhotoLab* C1 = M->PhotoLab.Get(); // the camera in hand (was chapter one)
		if (!C1 || !M->FieldCamera || !M->Night || !M->Night->Album.IsValid()) return TestCheck(false, TEXT("the camera is there"));
		M->FieldCamera->bHave = true;
		if (M->Night->Album->Left() <= 0) M->Night->Album->AddFilm();
		const int32 Before = M->Night->Album->Shots().Num();
		if (!M->FieldCamera->bRaised) C1->Toggle();
		C1->Shutter();
		const bool bShot = M->Night->Album->Shots().Num() == Before + 1;
		FString Tag;
		const bool bTagged = bShot && M->Freeform->Director && M->Freeform->Director->TaggedFor(M->Night->Album->Shots().Last().Id, Tag) && Tag.StartsWith(FString::Printf(TEXT("strange.%s."), Group));
		M->FieldCamera->Raise(false);
		if (M->UI) { M->UI->Viewfinder(false); M->UI->Close(true); }
		FScreenshotRequest::RequestScreenshot(Root() / FString::Printf(TEXT("%s.png"), Name), true, false);
		return TestCheck(bShot && bTagged, FString::Printf(TEXT("photo %s: a frame exposed%s (tag %s)"), Name, bTagged ? TEXT(" and it counts") : TEXT(""), Tag.IsEmpty() ? TEXT("none") : *Tag));
	};
	auto Next = [&](int32 Stage, double Wait) { TestStage = Stage; TestT = 0; TestWait = Wait; };
	switch (TestStage)
	{
	case 0:
	{
		IFileManager::Get().MakeDirectory(*Root(), true);
		TArray<FString> Lines; const bool bSelf = S47StrikeField::SelfTest(Lines);
		for (const FString& L : Lines) UE_LOG(LogTemp, Display, TEXT("%s"), *L);
		TestCheck(bSelf, TEXT("the field's self-test"));
		// far off, east of the field on the open land, looking west at it: two and a half kilometres to its middle
		StandAt(CX + 2500, CZ, CX, CZ, 300);
		ForceStorm(40);
		Next(1, 2);
		break;
	}
	case 1:
		if (CurPhase == S47StrikeField::EPhase::Peak) { TestCheck(FS47Sky::Strike.CellK > .9, FString::Printf(TEXT("the storm stands over the field (cell %.2f)"), FS47Sky::Strike.CellK)); Next(2, 0); }
		else if (TestT > 90) { TestCheck(false, TEXT("the forced storm reaches its peak")); Next(9, 0); }
		break;
	case 2:
		// a bolt lit now: the picture from far off
		if (Bolts.Num() && Bolts.Last().Age < .12)
		{
			const FBolt& B = Bolts.Last();
			StandAt(CX + 2500, CZ, B.X, B.Z, CloudBase * .45);
			Photo(TEXT("strike_far"), TEXT("strike"));
			Next(3, 1);
		}
		else if (TestT > 120) { TestCheck(false, TEXT("a strike comes down within two minutes of the peak")); Next(9, 0); }
		break;
	case 3:
	{
		// near: standing 120 m from where one comes down (the test calls it down: the field's own would be luck), looking at its foot
		const double Sx = CX + 300, Sz = CZ;
		StandAt(Sx, Sz - 120, Sx, Sz, 30);
		S47StrikeField::FStrike K; K.Phase = CurPhase; K.X = Sx; K.Z = Sz; K.Power = 1; K.Branches = 4; K.Shape = 3u << 4; // (Shape >> 4 divides by three: a fulgurite)
		const int32 FulgBefore = Fulg.Num();
		Fire(K, false);
		Photo(TEXT("strike_near"), TEXT("strike"));
		TestCheck(Fulg.Num() == FulgBefore + 1, TEXT("the strike left a fulgurite in its burn"));
		Next(4, 0);
		break;
	}
	case 4:
		// the danger: out in it on foot at the peak, the hair, then the buzz, and only then one near
		if (Danger.Stage >= 1 && HairSaid == -1) TestCheck(false, TEXT("the hair's warning is said with the first stage"));
		if (Danger.Stage >= 3 || TestT > 25)
		{
			TestCheck(Danger.bWarnedHair && Danger.bWarnedBuzz && HairSaid != -1 && BuzzSaid != -1,
				FString::Printf(TEXT("danger: stage %d after %.0f s on foot in the field, both warnings given first"), Danger.Stage, TestT));
			Next(5, 0);
		}
		break;
	case 5:
	{
		// the fulgurite: stand over it, photograph it, take it with the kit
		const FFulgurite* F = Fulg.FindByPredicate([](const FFulgurite& X) { return !X.bTaken; });
		if (!TestCheck(F != nullptr, TEXT("a fulgurite stands"))) { Next(9, 0); break; }
		const double Fx = F->X, Fz = F->Z; const FString Id = F->Id;
		StandAt(Fx + 1.2, Fz, Fx, Fz, -1.5);
		Photo(TEXT("fulgurite"), TEXT("fulgurite"));
		FString Ref; double Away = 0; bool bF = false;
		TestCheck(SampleHere(Fx + 1.2, Fz, 4, Ref, Away, bF) && bF && Ref == Id, TEXT("the kit finds the fulgurite within reach"));
		auto Lifted = [this, &Id] { const FFulgurite* X = Fulg.FindByPredicate([&Id](const FFulgurite& Y) { return Y.Id == Id; }); return X && X->bTaken; };
		if (M->Freeform->SourcesLive())
		{
			FString Said;
			const int32 Jar = M->Freeform->TakeSampleAt(Fx + 1.2, Fz, Said);
			TestCheck(Jar > 0 && Lifted(), FString::Printf(TEXT("the kit takes it: jar %d, \"%s\""), Jar, *Said));
		}
		else
		{
			UE_LOG(LogTemp, Display, TEXT("S47 StrikeField note: the field rules are not live in this run; the fulgurite is lifted without a jar"));
			Sampled(Id, true);
			TestCheck(Lifted(), TEXT("the fulgurite is lifted"));
		}
		Next(6, .5);
		break;
	}
	case 6:
	{
		// saving and loading: the same fulgurites, taken or not, the same storm forced, the same count
		const S47J::FObj Saved = Save();
		const S47J::FObj Whole = M->Freeform->Save();
		FS47StrikeField Back(M);
		Back.Begin(S47J::Read(S47J::Write(Saved)));
		bool bSame = Back.Fulg.Num() == Fulg.Num() && Back.Burns.Num() == Burns.Num() && Back.Seen == Seen && Back.Forced.IsSet() == Forced.IsSet() && Back.MarkSerial == MarkSerial;
		for (int32 I = 0; bSame && I < Fulg.Num(); ++I) bSame = Back.Fulg[I].Id == Fulg[I].Id && Back.Fulg[I].bTaken == Fulg[I].bTaken && FMath::IsNearlyEqual(Back.Fulg[I].X, Fulg[I].X);
		TestCheck(bSame, FString::Printf(TEXT("saved and loaded: %d fulgurites, %d burns, %d strikes seen, storm forced %s"), Back.Fulg.Num(), Back.Burns.Num(), Back.Seen, Back.Forced ? TEXT("yes") : TEXT("no")));
		TestCheck(S47J::Obj(Whole, TEXT("strike")).IsValid(), TEXT("the Freeform save carries \"strike\""));
		Back.Life.Reset(); // (its Stop in the destructor clears only its own pieces; the shared state is written again next frame)
		Next(9, 0);
		break;
	}
	default:
		bTestDone = true;
		UE_LOG(LogTemp, Display, TEXT("S47 StrikeField result %s: %d strikes seen, %d fulgurites"), bTestOk ? TEXT("PASS") : TEXT("FAIL"), Seen, Fulg.Num());
		FPlatformMisc::RequestExitWithStatus(false, bTestOk ? 0 : 1);
		break;
	}
}
