// SARO-INSIDE-20261201: the station's rooms as a 1986 photograph (S47SaroInside.h).
#include "S47SaroInside.h"
#include "S47SaroLight.h"

#include "S47Main.h"
#include "S47Sky.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47WorldLayer.h"
#include "Misc/CommandLine.h"
#include "S47World.h"
#include "S47WorldLife.h"
#include "Components/DecalComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/RectLightComponent.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Misc/CoreDelegates.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/Package.h"
#include "S47Atmos.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroInside, Log, All);

// A named namespace (unity builds).
namespace S47SaroInsideLocal
{
	TAutoConsoleVariable<int32> CvOn(TEXT("s47.look.SaroInside"), 1,
		TEXT("SARO-INSIDE-20261201: SARO's rooms as a 1986 photograph (1, the default): one kind of ceiling tube, the light kept under the fittings, ")
		TEXT("wear at the walls' feet, the floor's edges and the ceiling's corners, a little dust in the air. 0: the rooms exactly as before."));
	TAutoConsoleVariable<int32> CvBounceGain(TEXT("s47.look.SaroInsideBounceGain"), 1,
		TEXT("Integration review 1 Dec: 1 the Low-GI floor bounce under the corridor's and the control room's tubes (S47SaroRooms; Records has none) follows s47.look.SaroInside's night gain on them (its clamp times FS47SaroInside::TubeGain); 0 clamped at the tube's own lumens as before. Nothing with s47.look.SaroInside 0."));
	TAutoConsoleVariable<int32> CvLensTint(TEXT("s47.look.SaroInsideLensTint"), 1,
		TEXT("Integration review 1 Dec: 1 the operations office fitting's opal strips (S47SaroFixes) glow the 1986 tube colour as the office light has it (FS47SaroInside::TubeColor); 0 warm as before. Nothing with s47.look.SaroInside 0."));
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

	// (review 1 Dec: only the barn doors and the contact shadow are this module's; colour and intensity stay with each tube's owner)
	// (re-review: Last* what this module wrote; a value other than both that and the stored original is another owner's new original,
	// e.g. RehouseSaroRecordsLights' 84 / 4 after the first capture)
	struct FTube { float BarnAngle = 0, BarnLength = 0, Contact = 0; bool bContactWS = false; float LastAngle = -1, LastLength = -1, LastContact = -1; };
	struct FDecal { TWeakObjectPtr<UDecalComponent> D; TWeakObjectPtr<UMaterialInstanceDynamic> Mid; int32 Kind = 0; float Base = 1, Set = -1; };
	struct FState
	{
		TWeakObjectPtr<AS47Web> Web;
		TMap<TWeakObjectPtr<URectLightComponent>, FTube> Tubes;
		TArray<FDecal> Decals;
		TArray<TWeakObjectPtr<ULocalFogVolumeComponent>> Fogs;
		bool bBuilt = false, bWasOn = false, bSaid = false;
		// round 4: the web export's dirt films (control room, annex), hidden while the look is on
		TArray<TWeakObjectPtr<UPrimitiveComponent>> Dirt;
		bool bDirtFound = false, bDirtHidden = false;
		double ScanWait = 0;
	};
	FState S;
	// the sky's dark (1 - daylight) as Update last read it, for TubeGain
	float DarkNow = 0.f;
	bool bDarkKnown = false; // (re-review: no gain until Update has read the sky, so a day start never has a frame at x3)
	bool bExitHooked = false;
	// the table, parsed once per Dev string
	FString CachedDev; FS47SaroInside::FTable Cached; bool bCached = false; uint64 CachedFrame = 0;
	// round 4: the Records block's tinted copy, made once per base material
	TWeakObjectPtr<UMaterialInterface> RecBase;
	TStrongObjectPtr<UMaterialInstanceDynamic> RecMid;

	// the tube's room (0 none, 1 control, 2 corridor, 3 records, 4 office); the barn doors are set on 1..3 only
	int32 TubeRoom(const URectLightComponent* L)
	{
		if (!L) return 0;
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
		int32 Count = 0; int32 BoundCount = 0;
		auto Decal = [&](UMaterialInterface* Mt, int32 Kind, const FVector& At, const FRotator& Rot, const FVector& HalfCm, float Opacity)
		{
			if (!Mt) return;
			const FString Name = FString::Printf(TEXT("SaroInsideWear_%03d"), Count++);
			const FName Key(*(FString(TEXT("S47SaroDecal.")) + Name));
			UMaterialInstanceDynamic* I = nullptr;
			UDecalComponent* D = W->SaroLayer ? W->SaroLayer->ClaimDecal(Key, Mt, I) : nullptr;
			if (D) ++BoundCount;
			else
			{
			 D = NewObject<UDecalComponent>(W, *Name);
			 I = UMaterialInstanceDynamic::Create(Mt, D);
			 D->SetDecalMaterial(I); D->DecalSize = HalfCm; D->SetFadeScreenSize(.002f);
			 D->SetupAttachment(W->GetRootComponent()); D->RegisterComponent();
			 D->SetWorldLocationAndRotation(S47Three::ToUE(At), Rot);
			}
			I->SetScalarParameterValue(TEXT("Opacity"), Opacity);
			if (!W->SaroLayer || !W->SaroLayer->SetDecalVisible(D, false)) D->SetVisibility(false);
			if (FParse::Param(FCommandLine::Get(), TEXT("S47SaroDecalAudit")))
			{
			 const FTransform Plan(Rot, S47Three::ToUE(At));
			 const bool bMatches = Plan.Equals(D->GetComponentTransform(), .001) && D->DecalSize.Equals(HalfCm, .001)
			  && D->SortOrder == 0 && FMath::IsNearlyEqual(D->FadeScreenSize, .002f) && D->GetDecalMaterial() == I
			  && I->Parent.Get() == Mt && FMath::IsNearlyEqual(I->K2_GetScalarParameterValue(TEXT("Opacity")), Opacity);
			 UE_LOG(LogTemp, Display, TEXT("S47 SARO decal %s level=%d plan=%d opacity=%.7f"), *Name, int32(D->GetOwner()!=W), int32(bMatches), Opacity);
			}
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
				// the wall's foot, where the mop and the shoes go (review 1 Dec: the box biased into the room, 8 cm in front of the measured
				// face to 4 cm behind it, so a thin annex wall's outer face toward the yard is never reached)
				// (round 5: the box kept 4 cm off the floor; reaching it, the band's streaks lay on the floor as brown board strips)
				Decal(Base, 0, On(Mid, .31, .04), FRotator(0, Yaw, 90), FVector(8, 27, Half), 1.f);
				// the floor's dust along it, 0.22 m into the room
				Decal(Dust, 1, On(Mid, 0, .22), FRotator(-90, Yaw, 90), FVector(8, 22, Half), 1.f);
				// the corner under the ceiling: the same band upside down, a soft dark line where the tubes' light does not reach (round 2:
				// a 26 cm half-height stood as a grey stripe a hand under the restroom's ceiling; 12 cm keeps it in the corner)
				Decal(Base, 2, On(Mid, Rm.Ceil - .10, .04), FRotator(0, Yaw, -90), FVector(8, 12, Half), 1.f);
				// a few hand and chair scuffs at hip height along the longer walls
				for (double At = Wl.A + .6; At < Wl.B - .6 && Wl.B - Wl.A > 2.5; At += R.FRandRange(1.6f, 3.2f))
					Decal(Scuff, 3, On(At, R.FRandRange(.75f, 1.05f), .04), FRotator(0, Yaw, 90), FVector(8, R.FRandRange(26.f, 40.f), R.FRandRange(22.f, 40.f)), R.FRandRange(.5f, 1.f));
			}
		}
		// round 4: a traffic path where people walk: down the corridor's middle, in at the control room's south door and along the
		// operators' chairs under the windows (the scuff decal stretched along the way, projected down; kind 4)
		{
			struct FPath { double X0, Z0, X1, Z1, Half; };
			const FPath Paths[] = { { -5.4, 5.72, 1.5, 5.72, .38 }, { -2.4, 4.3, -2.4, -1.6, .42 }, { -4.9, -2.05, 4.9, -2.05, .45 }, { -2.4, 1.2, 3.6, 1.2, .35 } };
			for (const FPath& Pt : Paths)
			{
				const double Len = FVector2D(Pt.X1 - Pt.X0, Pt.Z1 - Pt.Z0).Size();
				const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Pt.Z1 - Pt.Z0, Pt.X1 - Pt.X0));
				for (double A = .0; A < Len - .2; )
				{
					const double Seg = FMath::Min(Len - A, double(R.FRandRange(1.1f, 1.8f))), K = (A + Seg * .5) / Len;
					const FVector At(FMath::Lerp(Pt.X0, Pt.X1, K) + R.FRandRange(-.06f, .06f), 0, FMath::Lerp(Pt.Z0, Pt.Z1, K) + R.FRandRange(-.06f, .06f));
					// (three's x, z are Unreal's X, Y: the path's direction is the decal's local Z after the pitch down and roll)
					Decal(Scuff, 4, At, FRotator(-90, Yaw + 90 + R.FRandRange(-4.f, 4.f), 90), FVector(8, float(Pt.Half * 100 * R.FRandRange(.8f, 1.1f)), float(Seg * 55)), R.FRandRange(.6f, 1.f));
					A += Seg * R.FRandRange(.8f, 1.f);
				}
			}
		}
		for (const FHaze& H : Hazes)
		{
			ULocalFogVolumeComponent* F = NewObject<ULocalFogVolumeComponent>(W, *FString::Printf(TEXT("SaroInsideHaze%d"), S.Fogs.Num()));
			F->SetupAttachment(W->GetRootComponent()); F->RegisterComponent();
			// (a unit volume is 500 cm across its radius; three's x, z, y are Unreal's X, Y, Z)
			F->SetWorldLocation(S47Three::ToUE(H.At)); F->SetWorldScale3D(FVector(H.Half.X, H.Half.Z, H.Half.Y) / 5.0);
			F->SetRadialFogExtinction(0.f); F->SetFogPhaseG(.6f);
			// FOG-MORE5 (s47.fog.PocketMask): a height mode of 0 made the engine's product of coverages 0 and the volume drew nothing; the height mode is now an even mask.
			{ float He, Fo; S47Atmos::PocketHeightMask(0.f, 1000.f, He, Fo, TEXT("SARO inside haze")); F->SetHeightFogExtinction(He); F->SetHeightFogFalloff(Fo); }
			F->SetFogEmissive(FLinearColor::Black); F->SetVisibility(false);
			S.Fogs.Add(F);
		}
		UE_LOG(LogTemp, Display, TEXT("S47 SARO SaroInsideWear bound %d/%d"), BoundCount, Count);
		UE_LOG(LogS47SaroInside, Display, TEXT("S47: SARO inside wear placed: %d decals, %d dust volumes"), S.Decals.Num(), S.Fogs.Num());
	}
}
namespace SSI = S47SaroInsideLocal;

bool FS47SaroInside::On() { return SSI::CvOn.GetValueOnGameThread() != 0; }

bool FS47SaroInside::BounceGainOn() { return SSI::CvBounceGain.GetValueOnGameThread() != 0; }
bool FS47SaroInside::LensTintOn() { return SSI::CvLensTint.GetValueOnGameThread() != 0; }

FLinearColor FS47SaroInside::TubeColor(const FLinearColor& Own)
{
	if (!On()) return Own;
	const FTable& T = Table();
	return FMath::Lerp(Own, FLinearColor(T.TubeR, T.TubeG, T.TubeB), FMath::Clamp(T.TubeMix, 0.f, 1.f));
}

FS47SaroInside::ETubeRoom FS47SaroInside::TubeRoomOf(const TCHAR* Room)
{
	if (!Room) return ETubeRoom::None;
	return FCString::Strcmp(Room, TEXT("control")) == 0 ? ETubeRoom::Control : FCString::Strcmp(Room, TEXT("corridor")) == 0 ? ETubeRoom::Corridor
		: FCString::Strcmp(Room, TEXT("records")) == 0 ? ETubeRoom::Records : ETubeRoom::None;
}

float FS47SaroInside::TubeGain(const TCHAR* Room, double XUE)
{
	if (!On() || !Room) return 1.f;
	return TubeGain(TubeRoomOf(Room), XUE);
}

float FS47SaroInside::TubeGain(ETubeRoom R, double XUE)
{
	if (!On()) return 1.f;
	const FTable& T = Table();
	const float G = R == ETubeRoom::Control ? T.GainControl : R == ETubeRoom::Corridor ? T.GainCorridor : R == ETubeRoom::Records ? T.GainRecords : 1.f;
	// round 3: the gains are for the dark (by day the windows carry the room); round 4: the corridor's east tube (x over -1.75 m) dimmer
	// than the west one at every hour, so each fitting has its own pool
	const float Alt = R == ETubeRoom::Corridor && XUE > -175. ? FMath::Max(0.f, T.CorridorAlt) : 1.f;
	return Alt * FMath::Lerp(1.f, FMath::Max(0.f, G), SSI::bDarkKnown ? FMath::Clamp(SSI::DarkNow, 0.f, 1.f) : 0.f);
}

UMaterialInterface* FS47SaroInside::RecordsBlock(UMaterialInterface* Block)
{
	if (!Block || !On()) return Block;
	if (!SSI::bExitHooked)
	{
		// (re-review: the static strong pointer let go before the engine's objects are torn down)
		SSI::bExitHooked = true;
		FCoreDelegates::OnEnginePreExit.AddLambda([] { SSI::RecMid.Reset(); SSI::RecBase.Reset(); });
	}
	if (!SSI::RecMid.IsValid() || SSI::RecBase.Get() != Block)
	{
		SSI::RecMid.Reset(UMaterialInstanceDynamic::Create(Block, GetTransientPackage()));
		SSI::RecBase = Block;
	}
	const FTable& T = Table();
	const FLinearColor Tint(T.RecR, T.RecG, T.RecB);
	FLinearColor Was = FLinearColor(-1, -1, -1); float MacroWas = -1;
	SSI::RecMid->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Tint")), Was); SSI::RecMid->GetScalarParameterValue(FMaterialParameterInfo(TEXT("MacroStrength")), MacroWas);
	if (!Was.Equals(Tint)) SSI::RecMid->SetVectorParameterValue(TEXT("Tint"), Tint);
	if (!FMath::IsNearlyEqual(MacroWas, T.RecMacro)) SSI::RecMid->SetScalarParameterValue(TEXT("MacroStrength"), T.RecMacro);
	return SSI::RecMid.Get();
}

const FS47SaroInside::FTable& FS47SaroInside::Table()
{
	// (integration review 1 Dec, perf: the Dev string is read once a frame; the tubes ask this per tube per frame)
	if (SSI::bCached && SSI::CachedFrame == GFrameCounter) return SSI::Cached;
	SSI::CachedFrame = GFrameCounter;
	const FString Dev = SSI::CvDev.GetValueOnGameThread();
	if (SSI::bCached && Dev == SSI::CachedDev) return SSI::Cached;
	FTable T;
	SSI::CachedDev = Dev; SSI::bCached = true;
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
		S47_INSIDE_KEY(CorridorAlt) S47_INSIDE_KEY(RecR) S47_INSIDE_KEY(RecG) S47_INSIDE_KEY(RecB)
		S47_INSIDE_KEY(RecMacro) S47_INSIDE_KEY(HideDirt) S47_INSIDE_KEY(Traffic)
#undef S47_INSIDE_KEY
	}
	SSI::Cached = T;
	return SSI::Cached;
}

void FS47SaroInside::Update(US47Main* M, double Dt)
{
	AS47Web* W = M && M->Web ? M->Web.Get() : nullptr;
	if (!W || !W->IsLoaded()) return;
	if (SSI::S.Web.Get() != W) { SSI::S = SSI::FState(); SSI::S.Web = W; }
	const bool bOn = On();
	const bool bHere = M->World && M->World->Area == TEXT("saro");
	// nothing to do while it is off and was off (0: the rooms exactly as before; nothing is built)
	static const bool bAudit = FParse::Param(FCommandLine::Get(), TEXT("S47SaroDecalAudit"));
	const auto Audit = [&]()
	{
		if (bAudit && W->SaroLayer && M->World) W->SaroLayer->AuditDecals(FName(*M->World->Area), bOn);
	};
	if (!bOn && !SSI::S.bWasOn) { Audit(); return; }
	const FTable& T = Table();
	// (review 1 Dec: when every decal is gone, e.g. the actor's components were cleared, build them again)
	if (SSI::S.bBuilt && SSI::S.Decals.Num() > 0 && !SSI::S.Decals.ContainsByPredicate([](const SSI::FDecal& D) { return D.D.IsValid(); }))
	{ SSI::S.Decals.Reset(); SSI::S.Fogs.Reset(); SSI::S.bBuilt = false; }
	if (bOn && !SSI::S.bBuilt) SSI::Build(W);
	const FS47Sky* Sky = M->Life && M->Life->Sky.IsValid() ? M->Life->Sky.Get() : nullptr;
	const float Dark = 1.f - (Sky ? float(FMath::Clamp(Sky->Daylight(), 0., 1.)) : 0.f);
	SSI::DarkNow = Dark; SSI::bDarkKnown = Sky != nullptr;

	// the tubes: found again every few seconds (the rooms build their fittings over the first frames)
	SSI::S.ScanWait -= FMath::Max(0., Dt);
	if (SSI::S.ScanWait <= 0)
	{
		SSI::S.ScanWait = 2.0;
		TArray<URectLightComponent*> Lights; W->GetComponents(Lights);
		for (URectLightComponent* L : Lights) if (SSI::TubeRoom(L) > 0 && SSI::TubeRoom(L) <= 3 && !SSI::S.Tubes.Contains(L))
		{
			SSI::FTube& Tb = SSI::S.Tubes.Add(L);
			Tb.BarnAngle = L->BarnDoorAngle; Tb.BarnLength = L->BarnDoorLength;
			Tb.Contact = L->ContactShadowLength; Tb.bContactWS = L->ContactShadowLengthInWS;
		}
	}
	for (auto It = SSI::S.Tubes.CreateIterator(); It; ++It)
	{
		URectLightComponent* L = It.Key().Get();
		if (!L) { It.RemoveCurrent(); continue; }
		SSI::FTube& Tb = It.Value();
		if (!FMath::IsNearlyEqual(L->BarnDoorAngle, Tb.LastAngle) && !FMath::IsNearlyEqual(L->BarnDoorAngle, Tb.BarnAngle)) Tb.BarnAngle = L->BarnDoorAngle;
		if (!FMath::IsNearlyEqual(L->BarnDoorLength, Tb.LastLength) && !FMath::IsNearlyEqual(L->BarnDoorLength, Tb.BarnLength)) Tb.BarnLength = L->BarnDoorLength;
		if (!FMath::IsNearlyEqual(L->ContactShadowLength, Tb.LastContact) && !FMath::IsNearlyEqual(L->ContactShadowLength, Tb.Contact)) Tb.Contact = L->ContactShadowLength;
		// (round 3: the long rooms only; in the restroom and the office the tube hangs close to a wall and the cut stood as a hard line)
		const bool bBarn = bOn && T.BarnAngle > 0 && SSI::TubeRoom(L) <= 3;
		// (SARO-LIGHT-20261203, s47.look.SaroLight: the control room's tubes' louvre at least 14 cm when this look leaves it as built; as built with it 0)
		const float Angle = bBarn ? T.BarnAngle : Tb.BarnAngle, Length = bBarn ? T.BarnLength : FS47SaroLight::TubeLouvre(Tb.BarnLength, SSI::TubeRoom(L) == 1);
		if (!FMath::IsNearlyEqual(L->BarnDoorAngle, Angle)) L->SetBarnDoorAngle(Angle);
		if (!FMath::IsNearlyEqual(L->BarnDoorLength, Length)) L->SetBarnDoorLength(Length);
		Tb.LastAngle = Angle; Tb.LastLength = Length;
		const float Contact = bOn && T.Contact > 0 ? T.Contact : Tb.Contact;
		const bool bWS = bOn && T.Contact > 0 ? true : Tb.bContactWS;
		if (!FMath::IsNearlyEqual(L->ContactShadowLength, Contact) || L->ContactShadowLengthInWS != bWS)
		{ L->ContactShadowLength = Contact; L->ContactShadowLengthInWS = bWS; L->MarkRenderStateDirty(); }
		Tb.LastContact = Contact;
	}

	// the wear: shown at SARO only, each kind at its own opacity
	const float Kinds[5] = { T.WallFoot, T.FloorDust, T.CeilCorner, T.Scuffs, T.Traffic };
	for (SSI::FDecal& D : SSI::S.Decals) if (UDecalComponent* C = D.D.Get())
	{
		const float K = Kinds[FMath::Clamp(D.Kind, 0, 4)];
		const bool bShow = bOn && bHere && K > 0;
		if (C->IsVisible() != bShow && (!W->SaroLayer || !W->SaroLayer->SetDecalVisible(C, bShow))) C->SetVisibility(bShow);
		if (bShow && !FMath::IsNearlyEqual(D.Set, D.Base * K)) if (UMaterialInstanceDynamic* I = D.Mid.Get()) { I->SetScalarParameterValue(TEXT("Opacity"), D.Base * K); D.Set = D.Base * K; }
	}
	// the dust in the air: only where the volumetric fog draws it (in its own pass a local volume is a flat veil)
	static IConsoleVariable* VolFog = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog"));
	static IConsoleVariable* Into = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.RenderIntoVolumetricFog"));
	// round 4: the export's floor dirt films (scribbles and burn-like blotches) hidden while the look is on; found once (S47SaroOverlays
	// swaps their meshes but keeps the components)
	if (!SSI::S.bDirtFound && SSI::S.ScanWait >= 1.99)
	{
		for (int32 I = 0; I < W->PartCount(); ++I) if (const FS47WebNode* N = W->Node(I))
			if ((N->Geo == 220 && N->Name == TEXT("clutter:control:dirt")) || (N->Geo == 377 && N->Name == TEXT("clutter:annex:dirt")))
				if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(N->Comp.Get())) SSI::S.Dirt.AddUnique(C);
		SSI::S.bDirtFound = SSI::S.Dirt.Num() == 2;
		SSI::S.bDirtHidden = false; // (a new one is set below)
	}
	const bool bHideDirt = bOn && T.HideDirt > .5f;
	if (bHideDirt != SSI::S.bDirtHidden)
	{
		for (const TWeakObjectPtr<UPrimitiveComponent>& P : SSI::S.Dirt) if (UPrimitiveComponent* C = P.Get()) C->SetHiddenInGame(bHideDirt);
		SSI::S.bDirtHidden = bHideDirt;
	}
	// (round 4: the dust only in the dark; by day it veiled the whole room and cost contrast)
	const float HazeNow = T.Haze * Dark;
	const bool bAir = bOn && bHere && HazeNow > .001f && (!VolFog || VolFog->GetInt() != 0) && (!Into || Into->GetInt() != 0);
	for (const TWeakObjectPtr<ULocalFogVolumeComponent>& P : SSI::S.Fogs) if (ULocalFogVolumeComponent* F = P.Get())
	{
		if (F->IsVisible() != bAir) F->SetVisibility(bAir);
		if (bAir)
		{
			const float HazeG = HazeNow * S47Atmos::PocketMaskGain(); // (FOG-TUNE review: tuned while the engine drew none of it; 1 with s47.fog.PocketMask 0)
			if (!FMath::IsNearlyEqual(F->RadialFogExtinction, HazeG, 1e-3f)) F->SetRadialFogExtinction(HazeG);
			const FLinearColor A(T.HazeAlbedo, T.HazeAlbedo * .97f, T.HazeAlbedo * .9f);
			if (!F->FogAlbedo.Equals(A)) F->SetFogAlbedo(A);
		}
	}
	if (bOn != SSI::S.bWasOn || !SSI::S.bSaid)
	{
		UE_LOG(LogS47SaroInside, Display, TEXT("S47: SARO inside look %s (%d tubes, dev \"%s\")"), bOn ? TEXT("on") : TEXT("off"), SSI::S.Tubes.Num(), *SSI::CvDev.GetValueOnGameThread());
		SSI::S.bSaid = true;
	}
	Audit();
	SSI::S.bWasOn = bOn;
}
