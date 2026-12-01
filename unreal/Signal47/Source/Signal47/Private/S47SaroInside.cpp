// SARO-INSIDE-20261201: the station's rooms as a 1986 photograph (S47SaroInside.h).
#include "S47SaroInside.h"

#include "S47Main.h"
#include "S47Sky.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldLife.h"
#include "Components/DecalComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/RectLightComponent.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroInside, Log, All);

// A named namespace (unity builds).
namespace S47SaroInsideLocal
{
	TAutoConsoleVariable<int32> CvOn(TEXT("s47.look.SaroInside"), 1,
		TEXT("SARO-INSIDE-20261201: SARO's rooms as a 1986 photograph (1, the default): one kind of ceiling tube, the light kept under the fittings, ")
		TEXT("wear at the walls' feet, the floor's edges and the ceiling's corners, a little dust in the air. 0: the rooms exactly as before."));
	TAutoConsoleVariable<FString> CvDev(TEXT("s47.look.SaroInside.Dev"), TEXT(""),
		TEXT("SARO-INSIDE: try values without a rebuild, e.g. \"TubeG=1,BarnAngle=40,Haze=.2\" (the names of FS47SaroInside::FTable)."));

	// A room's inside faces (three.js metres): x X0..X1, z Z0..Z1, its ceiling's height over the floor (0).
	struct FRoom { const TCHAR* Name; double X0, X1, Z0, Z1, Ceil; };
	const FRoom Rooms[] = {
		{ TEXT("control"), -5.78, 5.78, -4.50, 4.475, 2.97 },
		{ TEXT("corridor"), -5.78, 1.78, 4.83, 6.60, 2.74 },
		{ TEXT("records"), -5.7325, -1.10, 6.825, 10.135, 2.74 },
		{ TEXT("office"), -.85, 1.77, 7.30, 10.31, 2.64 },
		{ TEXT("restroom"), 2.32, 4.30, 4.83, 6.85, 2.53 },
	};
	// The dust in the air: the rooms the windows light (centre, half extents; three.js metres).
	struct FHaze { FVector At, Half; };
	const FHaze Hazes[] = {
		{ FVector(0, 1.5, 0), FVector(5.7, 1.45, 4.4) },
		{ FVector(-2.0, 1.35, 5.7), FVector(3.8, 1.3, .85) },
		{ FVector(.47, 1.3, 8.8), FVector(1.25, 1.25, 1.45) },
	};

	struct FTube { FLinearColor Orig = FLinearColor::White, Set = FLinearColor::White; float Base = 0, SetI = -1; int32 Room = 0; float BarnAngle = 0, BarnLength = 0, Contact = 0; bool bContactWS = false; };
	struct FDecal { TWeakObjectPtr<UDecalComponent> D; TWeakObjectPtr<UMaterialInstanceDynamic> Mid; int32 Kind = 0; float Base = 1; };
	struct FState
	{
		TWeakObjectPtr<AS47Web> Web;
		TMap<TWeakObjectPtr<URectLightComponent>, FTube> Tubes;
		TArray<FDecal> Decals;
		TArray<TWeakObjectPtr<ULocalFogVolumeComponent>> Fogs;
		bool bBuilt = false, bWasOn = false, bSaid = false;
		double ScanWait = 0;
	};
	FState S;

	// the tube's room (0 none, 1 control, 2 corridor, 3 records, 4 office, 5 restroom)
	int32 TubeRoom(const URectLightComponent* L)
	{
		if (!L) return 0;
		if (L->GetFName() == TEXT("S47SaroToiletTube")) return 5;
		for (const FName& T : L->ComponentTags)
		{
			FString R = T.ToString();
			if (!R.RemoveFromStart(TEXT("S47RoomCeiling:"))) continue;
			return R == TEXT("control") ? 1 : R == TEXT("corridor") ? 2 : R == TEXT("records") ? 3 : R == TEXT("office") ? 4 : 0;
		}
		return 0;
	}

	void Build(AS47Web* W)
	{
		auto Mat = [](const TCHAR* Name) { return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/EastWing/Decals/%s.%s"), Name, Name)); };
		UMaterialInterface* Base = Mat(TEXT("M_EW_GrimeWallBase")); UMaterialInterface* Dust = Mat(TEXT("M_EW_FloorEdgeDust"));
		UMaterialInterface* Scuff = Mat(TEXT("M_EW_GrimeScuff"));
		S.bBuilt = true;
		if (!Base || !Dust || !Scuff) { UE_LOG(LogS47SaroInside, Warning, TEXT("S47: SARO inside wear decals unavailable; clean surfaces kept")); }
		int32 Count = 0;
		auto Decal = [&](UMaterialInterface* Mt, int32 Kind, const FVector& At, const FRotator& Rot, const FVector& HalfCm, float Opacity)
		{
			if (!Mt) return;
			UDecalComponent* D = NewObject<UDecalComponent>(W, *FString::Printf(TEXT("SaroInsideWear_%03d"), Count++));
			UMaterialInstanceDynamic* I = UMaterialInstanceDynamic::Create(Mt, D); I->SetScalarParameterValue(TEXT("Opacity"), Opacity);
			D->SetDecalMaterial(I); D->DecalSize = HalfCm; D->SetFadeScreenSize(.002f);
			D->SetupAttachment(W->GetRootComponent()); D->RegisterComponent(); D->SetWorldLocationAndRotation(S47Three::ToUE(At), Rot);
			D->SetVisibility(false);
			S.Decals.Add({ D, I, Kind, Opacity });
		};
		FRandomStream R(1986);
		for (const FRoom& Rm : Rooms)
		{
			struct FWall { bool bX; double C, A, B; int32 Dir; };
			const FWall Walls[] = { { true, Rm.X0, Rm.Z0, Rm.Z1, -1 }, { true, Rm.X1, Rm.Z0, Rm.Z1, 1 }, { false, Rm.Z0, Rm.X0, Rm.X1, -1 }, { false, Rm.Z1, Rm.X0, Rm.X1, 1 } };
			for (const FWall& Wl : Walls)
			{
				// (S47EastWing::Grime's recipe: shallow boxes short of the corners; roll 90 puts the texture's up on the world's up)
				const double Mid = (Wl.A + Wl.B) * .5, Half = (Wl.B - Wl.A) * .5 * 100 - 6;
				const double Yaw = Wl.bX ? (Wl.Dir < 0 ? 180. : 0.) : (Wl.Dir < 0 ? -90. : 90.);
				auto On = [&Wl](double Along, double Y, double Out) { return Wl.bX ? FVector(Wl.C - Wl.Dir * Out, Y, Along) : FVector(Along, Y, Wl.C - Wl.Dir * Out); };
				// the wall's foot, where the mop and the shoes go (depth 10 cm either side of the measured face)
				Decal(Base, 0, On(Mid, .28, 0), FRotator(0, Yaw, 90), FVector(10, 28, Half), 1.f);
				// the floor's dust along it, 0.22 m into the room
				Decal(Dust, 1, On(Mid, 0, .22), FRotator(-90, Yaw, 90), FVector(8, 22, Half), 1.f);
				// the corner under the ceiling: the same band upside down, a soft dark line where the tubes' light does not reach (round 2:
				// a 26 cm half-height stood as a grey stripe a hand under the restroom's ceiling; 12 cm keeps it in the corner)
				Decal(Base, 2, On(Mid, Rm.Ceil - .10, 0), FRotator(0, Yaw, -90), FVector(10, 12, Half), 1.f);
				// a few hand and chair scuffs at hip height along the longer walls
				for (double At = Wl.A + .6; At < Wl.B - .6 && Wl.B - Wl.A > 2.5; At += R.FRandRange(1.6f, 3.2f))
					Decal(Scuff, 3, On(At, R.FRandRange(.75f, 1.05f), 0), FRotator(0, Yaw, 90), FVector(10, R.FRandRange(26.f, 40.f), R.FRandRange(22.f, 40.f)), R.FRandRange(.5f, 1.f));
			}
		}
		for (const FHaze& H : Hazes)
		{
			ULocalFogVolumeComponent* F = NewObject<ULocalFogVolumeComponent>(W, *FString::Printf(TEXT("SaroInsideHaze%d"), S.Fogs.Num()));
			F->SetupAttachment(W->GetRootComponent()); F->RegisterComponent();
			// (a unit volume is 500 cm across its radius; three's x, z, y are Unreal's X, Y, Z)
			F->SetWorldLocation(S47Three::ToUE(H.At)); F->SetWorldScale3D(FVector(H.Half.X, H.Half.Z, H.Half.Y) / 5.0);
			F->SetRadialFogExtinction(0.f); F->SetHeightFogExtinction(0.f); F->SetFogPhaseG(.6f);
			F->SetFogEmissive(FLinearColor::Black); F->SetVisibility(false);
			S.Fogs.Add(F);
		}
		UE_LOG(LogS47SaroInside, Display, TEXT("S47: SARO inside wear placed: %d decals, %d dust volumes"), S.Decals.Num(), S.Fogs.Num());
	}
}
namespace SSI = S47SaroInsideLocal;

bool FS47SaroInside::On() { return SSI::CvOn.GetValueOnGameThread() != 0; }

FS47SaroInside::FTable FS47SaroInside::Table()
{
	FTable T;
	const FString Dev = SSI::CvDev.GetValueOnGameThread();
	if (Dev.IsEmpty()) return T;
	TArray<FString> Parts;
	Dev.ParseIntoArray(Parts, TEXT(","));
	for (const FString& Part : Parts)
	{
		FString Key, Value;
		if (!Part.Split(TEXT("="), &Key, &Value)) continue;
		Key.TrimStartAndEndInline();
		const float V = FCString::Atof(*Value);
		if (!FMath::IsFinite(V)) continue;
#define S47_INSIDE_KEY(Name) if (Key == TEXT(#Name)) { T.Name = V; continue; }
		S47_INSIDE_KEY(TubeR) S47_INSIDE_KEY(TubeG) S47_INSIDE_KEY(TubeB) S47_INSIDE_KEY(TubeMix) S47_INSIDE_KEY(BarnAngle) S47_INSIDE_KEY(BarnLength)
		S47_INSIDE_KEY(Contact) S47_INSIDE_KEY(WallFoot) S47_INSIDE_KEY(FloorDust) S47_INSIDE_KEY(CeilCorner) S47_INSIDE_KEY(Scuffs)
		S47_INSIDE_KEY(Haze) S47_INSIDE_KEY(HazeAlbedo) S47_INSIDE_KEY(GainControl) S47_INSIDE_KEY(GainCorridor) S47_INSIDE_KEY(GainRecords)
		S47_INSIDE_KEY(GainOffice) S47_INSIDE_KEY(GainRestroom)
#undef S47_INSIDE_KEY
	}
	return T;
}

void FS47SaroInside::Update(US47Main* M, double Dt)
{
	AS47Web* W = M && M->Web ? M->Web.Get() : nullptr;
	if (!W || !W->IsLoaded()) return;
	if (SSI::S.Web.Get() != W) { SSI::S = SSI::FState(); SSI::S.Web = W; }
	const bool bOn = On();
	const bool bHere = M->World && M->World->Area == TEXT("saro");
	// nothing to do while it is off and was off (0: the rooms exactly as before; nothing is built)
	if (!bOn && !SSI::S.bWasOn) return;
	const FTable T = Table();
	if (bOn && !SSI::S.bBuilt) SSI::Build(W);

	// the tubes: found again every few seconds (the rooms build their fittings over the first frames)
	SSI::S.ScanWait -= FMath::Max(0., Dt);
	if (SSI::S.ScanWait <= 0)
	{
		SSI::S.ScanWait = 2.0;
		TArray<URectLightComponent*> Lights; W->GetComponents(Lights);
		for (URectLightComponent* L : Lights) if (SSI::TubeRoom(L) > 0 && !SSI::S.Tubes.Contains(L))
		{
			SSI::FTube& Tb = SSI::S.Tubes.Add(L);
			Tb.Room = SSI::TubeRoom(L); Tb.Base = L->Intensity;
			Tb.Orig = Tb.Set = L->GetLightColor(); Tb.BarnAngle = L->BarnDoorAngle; Tb.BarnLength = L->BarnDoorLength;
			Tb.Contact = L->ContactShadowLength; Tb.bContactWS = L->ContactShadowLengthInWS;
		}
	}
	const FLinearColor Film(T.TubeR, T.TubeG, T.TubeB);
	// round 3: the gains are for the dark; by day the windows carry the room and more tube light only flattened it
	const FS47Sky* Sky = M->Life && M->Life->Sky.IsValid() ? M->Life->Sky.Get() : nullptr;
	const float Dark = 1.f - (Sky ? float(FMath::Clamp(Sky->Daylight(), 0., 1.)) : 0.f);
	for (auto It = SSI::S.Tubes.CreateIterator(); It; ++It)
	{
		URectLightComponent* L = It.Key().Get();
		if (!L) { It.RemoveCurrent(); continue; }
		SSI::FTube& Tb = It.Value();
		// another part of the game recoloured it (the corridor's rehouse): that is its own colour from now on
		if (!L->GetLightColor().Equals(Tb.Set, .002f)) Tb.Orig = L->GetLightColor();
		const FLinearColor Want = bOn ? FMath::Lerp(Tb.Orig, Film, FMath::Clamp(T.TubeMix, 0.f, 1.f)) : Tb.Orig;
		if (!Want.Equals(L->GetLightColor(), .002f)) L->SetLightColor(Want);
		Tb.Set = Want;
		// the room's gain: the fitting's own driver (power, dimming, flicker) sets the intensity; a value other than ours is its new base
		if (!FMath::IsNearlyEqual(L->Intensity, Tb.SetI, 1e-4f)) Tb.Base = L->Intensity;
		const float Gains[6] = { 1.f, T.GainControl, T.GainCorridor, T.GainRecords, T.GainOffice, T.GainRestroom };
		const float I = bOn ? Tb.Base * FMath::Lerp(1.f, FMath::Max(0.f, Gains[FMath::Clamp(Tb.Room, 0, 5)]), Dark) : Tb.Base;
		if (!FMath::IsNearlyEqual(L->Intensity, I, 1e-4f)) L->SetIntensity(I);
		Tb.SetI = I;
		// (round 3: the long rooms only; in the restroom and the office the tube hangs close to a wall and the cut stood as a hard line)
		const bool bBarn = bOn && T.BarnAngle > 0 && Tb.Room <= 3;
		const float Angle = bBarn ? T.BarnAngle : Tb.BarnAngle, Length = bBarn ? T.BarnLength : Tb.BarnLength;
		if (!FMath::IsNearlyEqual(L->BarnDoorAngle, Angle)) L->SetBarnDoorAngle(Angle);
		if (!FMath::IsNearlyEqual(L->BarnDoorLength, Length)) L->SetBarnDoorLength(Length);
		const float Contact = bOn && T.Contact > 0 ? T.Contact : Tb.Contact;
		const bool bWS = bOn && T.Contact > 0 ? true : Tb.bContactWS;
		if (!FMath::IsNearlyEqual(L->ContactShadowLength, Contact) || L->ContactShadowLengthInWS != bWS)
		{ L->ContactShadowLength = Contact; L->ContactShadowLengthInWS = bWS; L->MarkRenderStateDirty(); }
	}

	// the wear: shown at SARO only, each kind at its own opacity
	const float Kinds[4] = { T.WallFoot, T.FloorDust, T.CeilCorner, T.Scuffs };
	for (SSI::FDecal& D : SSI::S.Decals) if (UDecalComponent* C = D.D.Get())
	{
		const float K = Kinds[FMath::Clamp(D.Kind, 0, 3)];
		const bool bShow = bOn && bHere && K > 0;
		if (C->IsVisible() != bShow) C->SetVisibility(bShow);
		if (bShow) if (UMaterialInstanceDynamic* I = D.Mid.Get()) I->SetScalarParameterValue(TEXT("Opacity"), D.Base * K);
	}
	// the dust in the air: only where the volumetric fog draws it (in its own pass a local volume is a flat veil)
	static IConsoleVariable* VolFog = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog"));
	static IConsoleVariable* Into = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.RenderIntoVolumetricFog"));
	const bool bAir = bOn && bHere && T.Haze > 0 && (!VolFog || VolFog->GetInt() != 0) && (!Into || Into->GetInt() != 0);
	for (const TWeakObjectPtr<ULocalFogVolumeComponent>& P : SSI::S.Fogs) if (ULocalFogVolumeComponent* F = P.Get())
	{
		if (F->IsVisible() != bAir) F->SetVisibility(bAir);
		if (bAir)
		{
			if (!FMath::IsNearlyEqual(F->RadialFogExtinction, T.Haze)) F->SetRadialFogExtinction(T.Haze);
			const FLinearColor A(T.HazeAlbedo, T.HazeAlbedo * .97f, T.HazeAlbedo * .9f);
			if (!F->FogAlbedo.Equals(A)) F->SetFogAlbedo(A);
		}
	}
	if (bOn != SSI::S.bWasOn || !SSI::S.bSaid)
	{
		UE_LOG(LogS47SaroInside, Display, TEXT("S47: SARO inside look %s (%d tubes, dev \"%s\")"), bOn ? TEXT("on") : TEXT("off"), SSI::S.Tubes.Num(), *SSI::CvDev.GetValueOnGameThread());
		SSI::S.bSaid = true;
	}
	SSI::S.bWasOn = bOn;
}
