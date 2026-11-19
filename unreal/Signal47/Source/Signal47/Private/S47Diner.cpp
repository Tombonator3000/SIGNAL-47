#include "S47Diner.h"

#include "S47Main.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "S47Neon.h"
#include "Materials/MaterialInstanceDynamic.h"
#include <limits>

FS47Diner::FS47Diner(US47Main* InM) : M(InM)
{
	if (!M || !M->Web) return;
	Group = M->Web->Obj(TEXT("world.diner.group")); Interior = M->Web->Obj(TEXT("world.diner.interior"));
	Flood = M->Web->FloodSet(TEXT("diner"));
	BindAuthoredLighting();
	// Diner.ts constructor: geometry, the people and proxies come from the web export.
	SetDawn(0.25);
}
FS47Obj FS47Diner::Obj(const FString& Id) const { return M && M->Web ? M->Web->Obj(TEXT("world.diner.objs.") + Id) : FS47Obj(); }
FS47Obj FS47Diner::Proxy(const FString& Id) const { return M && M->Web ? M->Web->Obj(TEXT("world.diner.proxies.") + Id) : FS47Obj(); }

void FS47Diner::SetSurfaceArt(UTexture* Booth, UTexture* Wall)
{
	if (!M || !M->Web) return;
	M->Web->Material(TEXT("world.diner.m.vinyl")).SetMap(Booth);
	M->Web->Material(TEXT("world.diner.m.panel")).SetMap(Wall);
}

// Diner.ts setSignLit: the same two neon slots and the shared sign paint.
void FS47Diner::SetSignLit(bool bOn)
{
	bSignLit = bOn; if (!M || !M->Web) return;
	M->Web->SetFlood(Flood, 0, bOn ? 8 : 0); M->Web->SetFlood(Flood, 1, bOn ? 4 : 0);
	const FS47Mat Sign = M->Web->Material(TEXT("world.diner.m.sign"));
	Sign.SetEmissive(S47Three::Hex(0xffffff), bOn ? 0.65f : 0); Sign.SetColor(FLinearColor(bOn ? 1.f : 0.32f, bOn ? 1.f : 0.32f, bOn ? 1.f : 0.32f));
	ApplyAuthoredLighting();
}

void FS47Diner::BindAuthoredLighting()
{
	if (!M || !M->Web || !M->Web->MesaDinerReady()) return;
	UStaticMeshComponent* SignComp = nullptr;
	auto Bind = [this, &SignComp](UStaticMeshComponent* C) {
		if (!C) return;
		for (int32 I = 0; I < C->GetNumMaterials(); ++I)
		{
			UMaterialInterface* Material = C->GetMaterial(I); if (!Material) continue;
			const FString Name = Material->GetName();
			const int32 Kind = Name == TEXT("M_Mesa_SignRedGlow") ? 1 : Name == TEXT("M_Mesa_SignCyanGlow") ? 2 : Name == TEXT("M_Mesa_Fluorescent") ? 3 : Name == TEXT("M_Mesa_PendantGlow") ? 4 : 0;
			FLinearColor Base;
			if (!Kind || !Material->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveFactor")), Base)) continue;
			FAuthoredGlow G; G.Mid = C->CreateDynamicMaterialInstance(I, Material); G.Base = Base; G.Kind = Kind; AuthoredGlows.Add(G);
			if (Kind <= 2) SignComp = C;
		}
	};
	// The old kit's parts that stay (prop:mesa*): the neon sign's red and cyan glow. (REFACTOR-C-20261119: the old kit's tubes and
	// pendants went with its interior and fixtures; V2's below are the diner's only ones.)
	Group.Traverse([this, &Bind](FS47Obj O) {
		const FS47WebNode* N = M->Web->Node(O.I);
		Bind(N && N->Name.StartsWith(TEXT("prop:mesa")) ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr);
	});
	// MESA-DINER-V2-20261115: V2's tube diffusers under its ceiling (S47MesaDinerV2::Apply) glow with the tubes' slots.
	{
		TArray<UStaticMeshComponent*> Comps; M->Web->GetComponents(Comps);
		for (UStaticMeshComponent* C : Comps) if (C->GetName().StartsWith(TEXT("MesaDinerV2_TubeDiffuser"))) Bind(C);
		// MESA-DINER-V2-DRESSING: its milk-glass pendants, plafonds, jukebox uprights and D02 lamp (M_Mesa_PendantGlow) glow on the
		// warm pendant slot; no new light sources (the tubes and the hatch strip light the rooms)
		for (UStaticMeshComponent* C : Comps) if (C->GetName().StartsWith(TEXT("MesaDinerV2_Dress"))) Bind(C);
	}
	// The original two state-controlled pools now meet the actual taller neon. Their existing
	// width, colour, sign on/off state and copies into the road/old-road set are retained.
	for (int32 Slot = 0; Slot < 2; ++Slot)
	{
		FVector P; float Width; FLinearColor Color;
		if (M->Web->FloodPool(Flood, Slot, P, Width, Color))
			M->Web->SetFloodPool(Flood, Slot, Group.LocalToWorld(FVector(3.35, Slot == 0 ? 4.8 : 3.65, 6.8)), Width, Color);
	}
	// NEON-20261119: a halo for each colour: the red over, the cyan under (where their pools hang), as wide as the sign
	if (SignComp)
	{
		const FBox Box = SignComp->Bounds.GetBox();
		const double Wide = FMath::Max(Box.GetSize().X, Box.GetSize().Y);
		for (int32 Slot = 0; Slot < 2; ++Slot)
		{
			FVector P; float Width; FLinearColor Color;
			if (!M->Web->FloodPool(Flood, Slot, P, Width, Color)) continue;
			const FVector At = S47Three::ToUE(P);
			S47Neon::FSign& S = NeonHalo[Slot];
			S.Destroy();
			S.Name = Slot == 0 ? TEXT("diner_red") : TEXT("diner_cyan");
			// (the pool hangs 0.7 m out in front of the sign's face, local x 3.35 against the face's 2.65: the face's middle is behind it)
			const FVector Face = S47Three::ToUE(Group.LocalToWorld(FVector(2.65, Slot == 0 ? 4.8 : 3.65, 6.8)));
			FVector Out = At - Face; Out.Z = 0; Out = Out.GetSafeNormal(); if (Out.IsNearlyZero()) Out = FVector::ForwardVector;
			S.Centre = Face + Out * 20.;
			S.Normal = Out; S.Size = FVector2D(Wide * .85 + 80, Box.GetSize().Z * .45 + 80);
			const float Pk = FMath::Max3(Color.R, Color.G, Color.B);
			S.Colour = Pk > 1e-4f ? Color / Pk : (Slot == 0 ? FLinearColor::Red : FLinearColor(0, 1, 1)); S.Colour.A = 1;
			S.HaloShare = 1; S.SpillLumens = 0; S.bTwoSided = false; S.bBillboard = false;
			S.Make(M->Web);
		}
	}
	ApplyAuthoredLighting();
}

void FS47Diner::ApplyAuthoredLighting()
{
	if (!M || !M->Web) return;
	for (const FAuthoredGlow& G : AuthoredGlows) if (UMaterialInstanceDynamic* D = G.Mid.Get())
	{
		const int32 Slot = G.Kind == 1 ? 0 : G.Kind == 2 ? 1 : G.Kind == 3 ? 3 : 6;
		const float Nominal = G.Kind == 1 ? 8.f : G.Kind == 2 ? 4.f : G.Kind == 3 ? 4.5f : 4.f;
		float K = FMath::Clamp(M->Web->FloodPool(Flood, Slot).A / Nominal, 0.f, 2.f);
		if (G.Kind <= 2 && !bSignLit) K = 0;
		// NEON-20261119: the red and cyan as neon (their pools carry the tubes' shimmer and stutter, so K has them)
		D->SetVectorParameterValue(TEXT("EmissiveFactor"), G.Kind <= 2 ? S47Neon::Tone(G.Base * K, false) : G.Base * K);
	}
}

void FS47Diner::SetDawn(double K)
{
	Dawn = FMath::Clamp(FMath::IsFinite(K) ? K : 0.0, 0.0, 1.0); if (!M || !M->Web) return;
	M->Web->SetFlood(Flood, 8, float(Dawn * 8));
	// Unreal represents HemisphereLight through the area's environment parameters.
	M->Web->SetHemi(TEXT("diner"), FMath::Lerp(S47Three::Hex(0x6d87a4), S47Three::Hex(0xb0bbc2), float(Dawn)), S47Three::Hex(0x55402f), float((0.55 + Dawn * 0.3) * Near));
	const FS47Mat Glass = M->Web->Material(TEXT("world.diner.m.glass"));
	Glass.SetColor(FMath::Lerp(S47Three::Hex(0x627584), S47Three::Hex(0xc6c6b6), float(Dawn)));
	Glass.SetEmissive(S47Three::Hex(0x8fabc2), float(Dawn * 0.06));
}

void FS47Diner::SetNear(double W)
{
	Near = FMath::Clamp(W, 0.0, 1.0);
	if (M && M->Web) M->Web->SetHemi(TEXT("diner"), FMath::Lerp(S47Three::Hex(0x6d87a4), S47Three::Hex(0xb0bbc2), float(Dawn)), S47Three::Hex(0x55402f), float((0.55 + Dawn * 0.3) * Near));
}

// Diner.ts shine: the driven truck's three headlight pools, colour scaled by K.
void FS47Diner::Shine(int32 Src, const TArray<int32>& Slots, double K)
{
	if (!M || !M->Web) return;
	for (int32 J = 0; J < 3; ++J)
	{
		M->Web->SuppressFloodLight(Flood, 10 + J);
		FVector P; float W = 0; FLinearColor C;
		if (Src < 0 || !Slots.IsValidIndex(J) || Slots[J] < 0 || !M->Web->FloodPool(Src, Slots[J], P, W, C)) { M->Web->SetFlood(Flood, 10 + J, 0); continue; }
		M->Web->SetFloodPool(Flood, 10 + J, P, W, C * float(K), false);
	}
	M->Web->FlushFlood(Flood);
}

// Diner.ts neon: its red/cyan sign as two lamps in the road's or old road's set.
void FS47Diner::Neon(int32 Out, const TArray<int32>& Slots, double Reach, double K)
{
	if (!M || !M->Web) return;
	for (int32 J = 0; J < 2; ++J)
	{
		if (!Slots.IsValidIndex(J) || Slots[J] < 0) continue;
		M->Web->SuppressFloodLight(Out, Slots[J]);
		FVector P; float W = 0; FLinearColor C; if (!M->Web->FloodPool(Flood, J, P, W, C)) continue;
		M->Web->SetFloodPool(Out, Slots[J], P, float(W * Reach), C * float(K), false);
	}
	M->Web->FlushFlood(Out);
}

void FS47Diner::Update(double Dt, double T)
{
	(void)Dt; if (!M || !M->Web) return;
	// NEON-20261119: the red holds; the cyan is a worn tube that now and then stutters (S47Neon; 1 with s47.neon 0)
	NeonTube[0] = S47Neon::TubeAt(S47Neon::ETube::Steady, T, 0x5ed1);
	NeonTube[1] = S47Neon::TubeAt(S47Neon::ETube::Worn, T, 0xc7a2);
	if (bSignLit)
	{
		M->Web->SetFlood(Flood, 0, float(8 * (0.965 + 0.035 * FMath::Sin(T * 7.3)) * NeonTube[0]));
		M->Web->SetFlood(Flood, 1, float(4 * (0.985 + 0.015 * FMath::Sin(T * 4.7)) * NeonTube[1]));
	}
	const double K = 0.98 + 0.02 * FMath::Sin(T * 8.1) * FMath::Sin(T * 0.9);
	M->Web->SetFlood(Flood, 3, float(4.5 * K));
	M->Web->Material(TEXT("world.diner.m.tube")).SetEmissive(S47Three::Hex(0xddeaff), float(0.75 * K));
	ApplyAuthoredLighting();
	DriveNeonHalos();
}

void FS47Diner::NeonStep(double T, bool bHere)
{
	if (!M || !M->Web) return;
	if (!S47Neon::On() || !bHere)
	{
		// (off: the sign as Freeform had it, SetSignLit's 8 and 4, put back once; the halos out)
		if (bNeonStepped) { bNeonStepped = false; M->Web->SetFlood(Flood, 0, bSignLit ? 8 : 0); M->Web->SetFlood(Flood, 1, bSignLit ? 4 : 0); SignGlows(false); }
		for (S47Neon::FSign& S : NeonHalo) S.Drive(0);
		return;
	}
	if (!bNeonStepped) UE_LOG(LogTemp, Display, TEXT("S47: neon diner: Freeform step on, %d authored glows (%d of the sign)"), AuthoredGlows.Num(), AuthoredGlows.FilterByPredicate([](const FAuthoredGlow& G) { return G.Kind <= 2; }).Num());
	bNeonStepped = true;
	NeonTube[0] = S47Neon::TubeAt(S47Neon::ETube::Steady, T, 0x5ed1);
	NeonTube[1] = S47Neon::TubeAt(S47Neon::ETube::Worn, T, 0xc7a2);
	M->Web->SetFlood(Flood, 0, bSignLit ? float(8 * NeonTube[0]) : 0.f);
	M->Web->SetFlood(Flood, 1, bSignLit ? float(4 * NeonTube[1]) : 0.f);
	SignGlows(true);
	DriveNeonHalos();
}

// (the sign alone, as ApplyAuthoredLighting has it: Freeform keeps its tubes' and pendants' glows as it set them)
void FS47Diner::SignGlows(bool bNeon)
{
	for (const FAuthoredGlow& G : AuthoredGlows) if (UMaterialInstanceDynamic* D = G.Mid.Get(); D && G.Kind <= 2)
	{
		const FLinearColor C = G.Base * FMath::Clamp(M->Web->FloodPool(Flood, G.Kind - 1).A / (G.Kind == 1 ? 8.f : 4.f), 0.f, 2.f) * (bSignLit ? 1.f : 0.f);
		D->SetVectorParameterValue(TEXT("EmissiveFactor"), bNeon ? S47Neon::Tone(C, false) : C);
	}
}

void FS47Diner::DriveNeonHalos()
{
	const double Dark = M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1);
	for (int32 Slot = 0; Slot < 2; ++Slot)
		NeonHalo[Slot].Drive(bSignLit ? FMath::Clamp(M->Web->FloodPool(Flood, Slot).A / (Slot == 0 ? 8.f : 4.f), 0.f, 1.f) : 0., Dark);
}

bool FS47Diner::SelfTest(TArray<FString>& Lines)
{
	FS47Diner D(nullptr); D.SetDawn(-1); bool Ok = D.Dawn == 0; D.SetDawn(2); Ok &= D.Dawn == 1;
	D.SetDawn(std::numeric_limits<double>::quiet_NaN()); Ok &= D.Dawn == 0; D.SetSignLit(false); Ok &= !D.bSignLit;
	Lines.Add(FString::Printf(TEXT("%s Diner: finite/clamped dawn and sign state; geometry requires web export"), Ok ? TEXT("PASS") : TEXT("FAIL"))); return Ok;
}
