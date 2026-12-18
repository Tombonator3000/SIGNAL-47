// SARO-HERO-20261126, round 6 (S47SaroHero.h): the lit window, the ground's shade, the asphalt's soft edge and the foreground's pieces.
// Everything here is built when the look is on and the eye is at SARO, and destroyed when it is not (s47.look.SaroHero 0: none of it).
// Round 7: the truck ramp in the pad's own concrete with a patchy wet, the bare ground in ochre, large shrubs in the hero frames.
#include "S47SaroHero.h"
#include "S47Nature.h"

#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/PackageName.h"
#include "RenderUtils.h"
#include "StaticMeshResources.h"
#include "S47Fab1116.h"
#include "S47FreeformTerrain.h"
#include "S47GroundCover.h"
#include "S47SaroSurfaces.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47WorldLayer.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroHeroDress, Log, All);

// A named namespace (unity builds).
namespace S47SaroHeroDressLocal
{
	// The operations room's rear window as S47OfficeWindow opens it (Three metres): x -.55 to 1.30, height 1.08 to 2.40, the wall from
	// z 10.5 (inside) to 10.8 (outside), its glass at 10.65. That glass and its material are not touched (the window's own audit).
	constexpr double WinL = -.55, WinR = 1.30, WinB = 1.08, WinT = 2.40, WinIn = 10.5, WinOut = 10.8;
	// What the asphalt's edge meets that is not bare ground (S47SaroFixes' walks, the yard's slab, the buildings): no dust, no stones there.
	struct FRect { double X0, X1, Z0, Z1; };
	const FRect NotGround[] = { { -20, -9.4, 5.1, 6.3 }, { -12.2, -11, 6.3, 10.5 }, { -8.725, -7.8, 10.5, 20.5 }, { -8.3, 5.95, 11.65, 12.75 },
		{ 4.85, 5.95, 12.75, 17.7 }, { 5.95, 7.3, 16.6, 17.7 }, { 20.1, 39.8, 5.9, 6.5 },
		{ 6.2, 13.2, -20, 16.8 },      // the yard's truck pad and walk (node 385)
		{ -7, 40, -7, 11.3 },          // the buildings
		{ -60, -19.9, -60, 80 } };     // the highway's side (S47RoadEdge dresses that)
	bool OnGround(double X, double Z, double Grow = 0)
	{
		for (const FRect& R : NotGround) if (X > R.X0 - Grow && X < R.X1 + Grow && Z > R.Z0 - Grow && Z < R.Z1 + Grow) return false;
		return !S47SaroSurfaces::OnAsphalt(X, Z);
	}
	constexpr double GroundY = -.62, AsphaltY = S47SaroSurfaces::Height;
	const TCHAR* DecalPath = TEXT("/Game/Signal47/Look/M_SaroHero_GroundDecal.M_SaroHero_GroundDecal");

	struct FState
	{
		TWeakObjectPtr<AS47Web> Web;
		bool bBuilt = false;
		float ShapeKey = -1, ToneKey = -1, WindowKey = -1;
		TArray<TWeakObjectPtr<USceneComponent>> All;   // everything made here, to destroy
		TWeakObjectPtr<UStaticMeshComponent> Pane, Card;
		TWeakObjectPtr<UMaterialInstanceDynamic> PaneMid, CardMid, ShadeMid, ShadeBMid, DustMid, RampDustMid;
		TWeakObjectPtr<USpotLightComponent> Spill;
		// round 8: the annex's front (the lane head's spill before it, the lit ground's bounce on the wall)
		TWeakObjectPtr<USpotLightComponent> Wash, Fill, FillEast, LaneHead;
		float AnnexKey = -1;
		double LaneSeekAt = -100;
		int32 LaneSeeks = 0;
		// round 8: paint dimmed under the lamps (the truck's body, the bollards, the site's props). bOwn: a copy laid on the slot
		// here (Was given back); else the web node's own copy, its Color given back
		struct FPaint { TWeakObjectPtr<UMeshComponent> Comp; int32 Slot = 0; TWeakObjectPtr<UMaterialInterface> Was; TWeakObjectPtr<UMaterialInstanceDynamic> Mid; FLinearColor Colour = FLinearColor::White; bool bOwn = false; FName Param = TEXT("Color"); bool bPad = false; };
		TArray<FPaint> Paints;
		float PaintKey = -1;
		double PaintSeekAt = -100;
		int32 PaintSeeks = 0;
		bool bPaintNodes = false;
		int32 Shades = 0, ShadesOpen = 0, ShadesSmall = 0, Dusts = 0, Stones = 0, Pieces = 0, Shrubs = 0;
		// round 7: the concrete (M_TR_Surface) whose wet is set here: the ramp's own skin and SARO-BATCHB's pad skin (bOwn false: its
		// dry values are given back when this is destroyed)
		struct FTrMat { TWeakObjectPtr<UMaterialInstanceDynamic> Mid; FLinearColor Tint = FLinearColor::White; float Bias = .4f, Scale = .4f, Macro = .08f, MacroColor = .06f; bool bOwn = false; };
		TArray<FTrMat> Tr;
		float TrKey = -1;
		double PadSeekAt = -100;
		int32 PadSeeks = 0;
		bool bPadFound = false, bRamp = false;
		// round 10: the walls' stains and dust, the ramp's tracks and patches, the banks' thinner shade
		TWeakObjectPtr<UMaterialInstanceDynamic> StainMid, DampMid, FootMid, TrackMid, PuddleMid, DryMid, BankShadeMid;
		int32 WallStains = 0, WallFeet = 0, Tracks = 0, Patches = 0, BankStones = 0;
		// round 10: the station's wall parts in the bounce sources' own lighting channel (what they had, to give back)
		struct FChannel { TWeakObjectPtr<UPrimitiveComponent> Comp; FLightingChannels Was; };
		TArray<FChannel> Channels;
		double ChannelSeekAt = -100, ChannelFoundAt = -1;
		int32 ChannelSeeks = 0;
		bool bChannelAgain = false;
		bool bFillOwn = false;
		// round 11: pale runs on the walls, the dark strip on the plinths' ledge, the ramp's bounce on the annex's foot, the sky's light
		TWeakObjectPtr<UMaterialInstanceDynamic> PaleMid, LedgeMid, CrumbMid, SpillMid, RutMid;
		int32 Crumbs = 0, Spills = 0, Ruts = 0;
		TWeakObjectPtr<USpotLightComponent> LowFill, Sky, SkyWall;
		float SkyKey = -1;
		bool bToneAudit = false;
		float SampleWet = -1.f, SampleDim = -1.f;
		int32 WallPales = 0, Fores = 0;
		TArray<TWeakObjectPtr<UDecalComponent>> Arrival; // level-owned, never in All
		// round 32 (NATURE5, s47.look.Nature): the dust's thin veil from the tar into the yard
		TWeakObjectPtr<UMaterialInstanceDynamic> VeilMid;
		int32 Veils = 0, Splits = 0;
		double LandLo = 0, LandHi = 0;
	} St;
	bool bSaidNoDecal = false;

	UMaterialInterface* Load(const TCHAR* Path)
	{
		if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path)))) return nullptr;
		return LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	void Quiet(UPrimitiveComponent* C)
	{
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCanEverAffectNavigation(false);
	}
	void SetTr(const FState::FTrMat& M, float K, const FS47SaroHero::FTable& T)
	{
		UMaterialInstanceDynamic* D = M.Mid.Get();
		if (!D) return;
		const float Dark = FMath::Lerp(1.f, FMath::Clamp(T.RampDark, .2f, 1.f), K);
		D->SetVectorParameterValue(TEXT("Tint"), FLinearColor(M.Tint.R * Dark, M.Tint.G * Dark, M.Tint.B * Dark, M.Tint.A));
		// the scan's own roughness at half its swing round the wet's level, and the macro mask (two scales, metres across) on top:
		// soaked patches that the lamps lie in beside drier, lighter ones
		D->SetScalarParameterValue(TEXT("RoughBias"), FMath::Lerp(M.Bias, FMath::Clamp(T.RampRough, .03f, 1.f), K));
		D->SetScalarParameterValue(TEXT("RoughScale"), FMath::Lerp(M.Scale, M.Scale * .5f, K));
		D->SetScalarParameterValue(TEXT("MacroRough"), FMath::Lerp(M.Macro, FMath::Max(M.Macro, FMath::Clamp(T.RampPatch, 0.f, 1.f)), K));
		D->SetScalarParameterValue(TEXT("MacroColor"), FMath::Lerp(M.MacroColor, FMath::Max(M.MacroColor, FMath::Clamp(T.RampPatch * .7f, 0.f, .6f)), K));
	}
	FState::FTrMat TakeTr(UMaterialInstanceDynamic* D, bool bOwn)
	{
		FState::FTrMat M; M.Mid = D; M.bOwn = bOwn;
		D->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Tint")), M.Tint);
		D->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("RoughBias")), M.Bias);
		D->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("RoughScale")), M.Scale);
		D->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("MacroRough")), M.Macro);
		D->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("MacroColor")), M.MacroColor);
		return M;
	}
	void Destroy()
	{
		// (SARO-BATCHB's pad skin its dry concrete again)
		for (const FState::FTrMat& M : St.Tr) if (!M.bOwn) SetTr(M, 0.f, FS47SaroHero::FTable());
		// (round 8: the paint as it was)
		for (const FState::FPaint& P : St.Paints)
		{
			if (P.bOwn) { if (UMeshComponent* C = P.Comp.Get()) if (UMaterialInterface* Was = P.Was.Get()) if (C->GetMaterial(P.Slot) == P.Mid.Get()) C->SetMaterial(P.Slot, Was); }
			else if (UMaterialInstanceDynamic* D = P.Mid.Get()) D->SetVectorParameterValue(P.Param, P.Colour);
		}
		// (round 10: the walls' lighting channels as they were)
		for (const FState::FChannel& Ch : St.Channels) if (UPrimitiveComponent* P = Ch.Comp.Get()) P->SetLightingChannels(Ch.Was.bChannel0, Ch.Was.bChannel1, Ch.Was.bChannel2);
		if (AS47Web* W = St.Web.Get(); W && W->SaroLayer)
			for (const auto& D : St.Arrival) W->SaroLayer->SetDecalVisible(D.Get(), false);
		for (const TWeakObjectPtr<USceneComponent>& C : St.All) if (USceneComponent* P = C.Get()) P->DestroyComponent();
		const TWeakObjectPtr<AS47Web> Web = St.Web;
		if (St.bBuilt) UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero dress removed (%d components)"), St.All.Num());
		St = FState(); St.Web = Web;
	}

	// ---- the window ----
	void BuildWindow(AS47Web* W)
	{
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		UMaterialInterface* Add = Load(TEXT("/Game/Web/Base/M_Web_Unlit_Add.M_Web_Unlit_Add"));
		UMaterialInterface* Glow = Load(TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"));
		if (!Plane || !Add || !Glow || !W->GetRootComponent()) { UE_LOG(LogS47SaroHeroDress, Warning, TEXT("S47: SARO hero window: the plane or the glow materials did not load, the window stays dark")); return; }
		// (the plane's face, its +Z, to the south: Three +z is the engine's +Y)
		const FQuat Face = FRotationMatrix::MakeFromXZ(FVector::XAxisVector, FVector::YAxisVector).ToQuat();
		auto Sheet = [&](const TCHAR* Name, UMaterialInterface* Mat, double Z, double Grow, TWeakObjectPtr<UMaterialInstanceDynamic>& Mid) -> UStaticMeshComponent*
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, FName(Name));
			C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Plane);
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Mat, C);
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black); D->SetScalarParameterValue(TEXT("Brightness"), 1.f);
			C->SetMaterial(0, D); Mid = D;
			C->SetupAttachment(W->GetRootComponent()); Quiet(C);
			C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false;
			C->SetVisibility(false); C->RegisterComponent();
			C->SetWorldTransform(FTransform(Face, S47Three::ToUE(FVector((WinL + WinR) / 2, (WinB + WinT) / 2, Z)), FVector((WinR - WinL) * Grow, (WinT - WinB) * Grow, 1)));
			St.All.Add(C);
			return C;
		};
		// the pane's glow just inside the glass; the soft heart in the wall's own thickness, a little larger than the opening (the wall cuts it)
		St.Pane = Sheet(TEXT("S47SaroHeroWindowPane"), Add, 10.60, 1.0, St.PaneMid);
		St.Card = Sheet(TEXT("S47SaroHeroWindowHeart"), Glow, 10.56, 1.5, St.CardMid);
		// its light on the ground under it: a shadowless warm cone from the lintel, down and out
		USpotLightComponent* L = NewObject<USpotLightComponent>(W, TEXT("S47SaroHeroWindowSpill"));
		L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(W->GetRootComponent());
		L->SetIntensityUnits(ELightUnits::Candelas); L->bUseInverseSquaredFalloff = true;
		L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(0.f); L->SetIndirectLightingIntensity(0.f);
		L->SetOuterConeAngle(42.f); L->SetInnerConeAngle(14.f); L->SetAttenuationRadius(650.f);
		L->SetSourceRadius(40.f); L->SetSoftSourceRadius(60.f); L->SetSpecularScale(.4f);
		L->SetLightColor(FLinearColor(1.f, .66f, .34f));
		L->SetVisibility(false); L->RegisterComponent();
		L->SetWorldLocationAndRotation(S47Three::ToUE(FVector((WinL + WinR) / 2, WinT - .15, WinOut + .12)), S47Three::DirToUE(FVector(0, -.70, .714)).Rotation()); // (45 degrees out, a 42 degree cone: none of it back through the wall onto the room's floor)
		St.Spill = L; St.All.Add(L);
	}
	void StepWindow(float K, float LampCd, const FVector& Eye, const FS47SaroHero::FTable& T)
	{
		// (not from inside the building: the room keeps its own light)
		// (the buildings stand from x -7 to 40 north of the window's wall)
		const bool bOutside = Eye.Z > WinOut + .05 || Eye.Z < -8. || Eye.X < -8. || Eye.X > 41.;
		const float Level = bOutside ? FMath::Clamp(K, 0.f, 1.f) * FMath::Clamp(T.Window, 0.f, 2.f) : 0.f;
		const bool bShow = Level > .004f;
		for (UStaticMeshComponent* C : { St.Pane.Get(), St.Card.Get() }) if (C && C->IsVisible() != bShow) C->SetVisibility(bShow);
		USpotLightComponent* L = St.Spill.Get();
		const float Cd = Level * LampCd * FMath::Max(0.f, T.WindowSpill);
		if (L && L->IsVisible() != (Cd > .01f)) L->SetVisibility(Cd > .01f);
		const float Key = Level * 100 + T.WindowPane * 7 + T.WindowCard * 13 + Cd * .001f;
		if (!bShow || FMath::Abs(Key - St.WindowKey) < .002f) return;
		St.WindowKey = Key;
		// a tungsten room behind dusty glass ("varmt arbeidslys", FARGEDESIGN)
		const FLinearColor Warm(1.f, .48f, .15f);
		if (UMaterialInstanceDynamic* D = St.PaneMid.Get()) { D->SetVectorParameterValue(TEXT("Color"), Warm); D->SetScalarParameterValue(TEXT("Brightness"), Level * FMath::Max(0.f, T.WindowPane)); }
		if (UMaterialInstanceDynamic* D = St.CardMid.Get()) { D->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, .58f, .24f)); D->SetScalarParameterValue(TEXT("Brightness"), Level * FMath::Max(0.f, T.WindowCard)); }
		if (L) L->SetIntensity(Cd);
	}

	// ---- round 8: the annex's front ----
	// The annex's south wall (z 10.8, x -7 to 6) stood flat black beside its one wall pack, with the lane's cobra head (Yard04, at
	// x 7.8, z 11.6, 4 m up) burning two metres from its east end: that head's cone is aimed up the lane. A cobra head spills all
	// round: a shadowless cone from its bowl, down and west, lays its light on the walk and the ground before the wall (and on the
	// generator), and a wide, soft, low source south of the wall draws that lit ground's bounce on the blocks.
	void BuildAnnex(AS47Web* W)
	{
		if (!W->GetRootComponent()) return;
		auto Make = [&](const TCHAR* Name) -> USpotLightComponent*
		{
			USpotLightComponent* L = NewObject<USpotLightComponent>(W, FName(Name));
			L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(W->GetRootComponent());
			L->SetIntensityUnits(ELightUnits::Candelas); L->bUseInverseSquaredFalloff = true;
			L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(0.f);
			L->SetVisibility(false); L->RegisterComponent();
			St.All.Add(L);
			return L;
		};
		{
			// (placed at the lane's head once that lamp is found: SeekLaneHead, from StepAnnex)
			USpotLightComponent* L = Make(TEXT("S47SaroHeroAnnexWash"));
			L->SetOuterConeAngle(40.f); L->SetInnerConeAngle(12.f); L->SetAttenuationRadius(1500.f);
			L->SetSourceRadius(13.f); L->SetSoftSourceRadius(20.f); L->SetSpecularScale(.5f);
			L->SetIndirectLightingIntensity(2.f);
			L->SetWorldRotation(S47Three::DirToUE(FVector(-7.2, -4.9, 1.7)).Rotation());
			St.Wash = L;
		}
		// (the bounce comes from the ground: each source lies well under it, so the ground and the walk, turned from it, take none of it and
		// only what stands over them does; it ends a metre behind the wall's face)
		{
			USpotLightComponent* L = Make(TEXT("S47SaroHeroAnnexFill"));
			L->SetOuterConeAngle(62.f); L->SetInnerConeAngle(20.f); L->SetAttenuationRadius(740.f);
			L->SetSourceRadius(80.f); L->SetSoftSourceRadius(120.f); L->SetSpecularScale(.1f);
			L->SetIndirectLightingIntensity(0.f);
			L->SetLightColor(FLinearColor(1.f, .43f, .15f));
			L->SetWorldLocationAndRotation(S47Three::ToUE(FVector(2.4, -3.4, 13.4)), S47Three::DirToUE(FVector(0, .88, -.47)).Rotation()); // (deep, so the wall's foot is not much nearer than its top, and close under the walk's south side, which it would else draw as a bright line)
			St.Fill = L;
		}
		{
			// the annex's east face (x 2.3, z 7 to 10.8) and what stands by it, from the lit pad's side
			USpotLightComponent* L = Make(TEXT("S47SaroHeroAnnexFillEast"));
			L->SetOuterConeAngle(58.f); L->SetInnerConeAngle(20.f); L->SetAttenuationRadius(740.f);
			L->SetSourceRadius(80.f); L->SetSoftSourceRadius(120.f); L->SetSpecularScale(.1f);
			L->SetIndirectLightingIntensity(0.f);
			L->SetLightColor(FLinearColor(1.f, .40f, .12f));
			L->SetWorldLocationAndRotation(S47Three::ToUE(FVector(7.9, -2.4, 8.8)), S47Three::DirToUE(FVector(-.8, .58, .08)).Rotation());
			St.FillEast = L;
		}
		{
			// round 11: the lit, wet ramp's bounce on the annex's lower wall, its plinth and the generator before it (black since the
			// two sources above light the walls' own channel alone): from the ramp's east side, half a metre over it, wide and soft
			USpotLightComponent* L = Make(TEXT("S47SaroHeroLowFill"));
			L->SetOuterConeAngle(30.f); L->SetInnerConeAngle(9.f); L->SetAttenuationRadius(1500.f);
			L->SetSourceRadius(70.f); L->SetSoftSourceRadius(110.f); L->SetSpecularScale(.12f);
			L->SetIndirectLightingIntensity(0.f);
			L->SetLightColor(FLinearColor(1.f, .45f, .16f));
			const FVector From(12.6, .55, 15.6), To(2.6, .1, 11.5);
			L->SetWorldLocationAndRotation(S47Three::ToUE(From), S47Three::DirToUE(To - From).Rotation());
			St.LowFill = L;
		}
	}
	// The lane's head (S47Exterior_Yard04) may be built after the dress: looked for a few times, 2 s apart, and said once if it is not there.
	void SeekLaneHead()
	{
		AS47Web* W = St.Web.Get();
		if (St.LaneHead.IsValid() || !W || St.LaneSeeks >= 8) return;
		const double Now = W->GetWorld()->GetTimeSeconds();
		if (Now - St.LaneSeekAt < 2 && Now >= St.LaneSeekAt) return;
		St.LaneSeekAt = Now; ++St.LaneSeeks;
		TInlineComponentArray<USpotLightComponent*> Spots(W);
		for (USpotLightComponent* L : Spots) if (L && L->GetName() == TEXT("S47Exterior_Yard04")) St.LaneHead = L;
		if (const USpotLightComponent* Head = St.LaneHead.Get()) { if (USpotLightComponent* Wash = St.Wash.Get()) Wash->SetWorldLocation(Head->GetComponentLocation()); St.AnnexKey = -1; }
		else if (St.LaneSeeks == 8) UE_LOG(LogS47SaroHeroDress, Warning, TEXT("S47: SARO hero annex: the lane's head S47Exterior_Yard04 was not found, no spill before the annex (AnnexWash)"));
	}
	// Round 10: the two bounce sources lie under the ground and also lit what faces down or south beside the walls: the walk's and
	// the plinth's edges (thin orange lines along them) and the generator (washed pale). They are for the walls: the station's wall
	// parts (LivedSaroExterior, LivedSaroShell) take a lighting channel of their own beside the first, and the two sources light
	// that channel alone. Until the wall parts are found the sources stay as they were.
	void StepFillChannel(const FS47SaroHero::FTable& T)
	{
		AS47Web* W = St.Web.Get();
		if (!W) return;
		const bool bWant = T.FillWalls > 0;
		// (looked for until found, and once more 10 s after: a part built late, or one built again, is taken in; those already taken are skipped)
		const double Now = W->GetWorld()->GetTimeSeconds();
		const bool bFirst = St.Channels.IsEmpty() && St.ChannelSeeks < 6 && (Now - St.ChannelSeekAt >= 3 || Now < St.ChannelSeekAt);
		const bool bAgain = !St.Channels.IsEmpty() && !St.bChannelAgain && Now - St.ChannelFoundAt >= 10;
		if (bWant && (bFirst || bAgain))
		{
			St.ChannelSeekAt = Now; ++St.ChannelSeeks;
			if (bAgain) { St.bChannelAgain = true; St.Channels.RemoveAll([](const FState::FChannel& Ch) { return !Ch.Comp.IsValid(); }); }
			const int32 Had = St.Channels.Num();
			FString Names;
			for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
			{
				UStaticMeshComponent* C = *It;
				if (C->GetWorld() != W->GetWorld() || C->IsTemplate() || !C->IsRegistered()) continue;
				const bool bShell = C->GetOwner() && C->GetOwner()->ActorHasTag(TEXT("S47SaroPart.lived.LivedSaroShell"));
				const bool bExterior = C->GetOwner() && C->GetOwner()->ActorHasTag(TEXT("S47SaroPart.lived.LivedSaroExterior"));
				const TCHAR* Wall = bShell ? TEXT("LivedSaroShell") : bExterior ? TEXT("LivedSaroExterior") : nullptr;
				if (Wall)
				{
					const auto* N = W->Node(W->NodeOf(C));
					if (!N || N->Name != Wall || N->Comp.Get() != C || C->GetOwner()->IsHidden()) continue;
				}
				else if (!C->GetName().StartsWith(TEXT("LivedSaro"))) continue;
				if (St.Channels.ContainsByPredicate([C](const FState::FChannel& Ch) { return Ch.Comp.Get() == C; })) continue;
				FState::FChannel Ch; Ch.Comp = C; Ch.Was = C->LightingChannels;
				C->SetLightingChannels(Ch.Was.bChannel0, Ch.Was.bChannel1, true);
				St.Channels.Add(Ch);
				if (Names.Len() < 400) Names += TEXT(" ") + (Wall ? FString(Wall) : C->GetName());
			}
			if (St.Channels.Num() > Had) { if (Had == 0) St.ChannelFoundAt = Now; UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero annex: %d wall parts in the bounce sources' own lighting channel (%d in all):%s"), St.Channels.Num() - Had, St.Channels.Num(), *Names); }
			else if (bFirst && St.ChannelSeeks == 6) { UE_LOG(LogS47SaroHeroDress, Warning, TEXT("S47: SARO hero annex: no LivedSaro wall part found, the bounce sources light all as in round 9")); }
		}
		const bool bOwn = bWant && St.Channels.Num() > 0;
		if (bOwn == St.bFillOwn) return;
		St.bFillOwn = bOwn;
		for (USpotLightComponent* L : { St.Fill.Get(), St.FillEast.Get() }) if (L) L->SetLightingChannels(!bOwn, false, bOwn);
		if (!bOwn)
		{
			for (const FState::FChannel& Ch : St.Channels) if (UPrimitiveComponent* P = Ch.Comp.Get()) P->SetLightingChannels(Ch.Was.bChannel0, Ch.Was.bChannel1, Ch.Was.bChannel2);
			St.Channels.Reset(); St.ChannelSeeks = 0; St.bChannelAgain = false; St.ChannelFoundAt = -1;
		}
	}
	void StepAnnex(float LampK, float LampCd, const FVector& Eye, const FS47SaroHero::FTable& T)
	{
		SeekLaneHead();
		StepFillChannel(T);
		const USpotLightComponent* Head = St.LaneHead.Get();
		// (none of the three while the eye is in the building: they cast no shadow, and would light the rooms through the wall)
		const bool bOutside = Eye.Z > WinOut + .05 || Eye.Z < -8. || Eye.X < -8. || Eye.X > 41.;
		const float WashCd = bOutside && Head && Head->IsVisible() ? Head->Intensity * FMath::Max(0.f, T.AnnexWash) : 0.f;
		const float FillCd = bOutside ? FMath::Clamp(LampK, 0.f, 1.f) * LampCd * FMath::Max(0.f, T.AnnexFill) : 0.f;
		USpotLightComponent* Wash = St.Wash.Get(); USpotLightComponent* Fill = St.Fill.Get(); USpotLightComponent* East = St.FillEast.Get();
		if (Wash && Wash->IsVisible() != (WashCd > .01f)) Wash->SetVisibility(WashCd > .01f);
		if (Fill && Fill->IsVisible() != (FillCd > .01f)) Fill->SetVisibility(FillCd > .01f);
		if (East && East->IsVisible() != (FillCd > .01f)) East->SetVisibility(FillCd > .01f);
		const float LowCd = bOutside ? FMath::Clamp(LampK, 0.f, 1.f) * LampCd * FMath::Max(0.f, T.LowFill) : 0.f;
		USpotLightComponent* Low = St.LowFill.Get();
		if (Low && Low->IsVisible() != (LowCd > .01f)) Low->SetVisibility(LowCd > .01f);
		const float Key = WashCd * 7 + FillCd * 13 + T.AnnexEast * 3 + LowCd * 17;
		if (FMath::Abs(Key - St.AnnexKey) < .01f) return;
		St.AnnexKey = Key;
		if (Wash && WashCd > .01f) { Wash->SetIntensity(WashCd); Wash->SetLightColor(Head->GetLightColor()); }
		if (Fill && FillCd > .01f) Fill->SetIntensity(FillCd);
		if (East && FillCd > .01f) East->SetIntensity(FillCd * FMath::Max(0.f, T.AnnexEast));
		if (Low && LowCd > .01f) Low->SetIntensity(LowCd);
	}

	// ---- round 11: the sky's light on the yard ----
	// The yard at dusk lay near black under a sky still light, and by night the foreground beyond the lamps' reach was one dark field.
	// A wide, shadowless, highlight-free source 46 m over the yard: at dusk the sky's lilac on the ground and the roofs, by night
	// a little of a deep blue against the lamps' orange. The sky, the stars and the exposure are not touched.
	void BuildSky(AS47Web* W)
	{
		if (!W->GetRootComponent()) return;
		USpotLightComponent* L = NewObject<USpotLightComponent>(W, TEXT("S47SaroHeroSky"));
		L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(W->GetRootComponent());
		L->SetIntensityUnits(ELightUnits::Candelas); L->bUseInverseSquaredFalloff = true;
		L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(0.f); L->SetIndirectLightingIntensity(0.f); L->SetSpecularScale(0.f);
		L->SetOuterConeAngle(58.f); L->SetInnerConeAngle(24.f); L->SetAttenuationRadius(9500.f);
		L->SetSourceRadius(300.f); L->SetSoftSourceRadius(600.f);
		L->SetVisibility(false); L->RegisterComponent();
		L->SetWorldLocationAndRotation(S47Three::ToUE(FVector(16., 46., 19.)), FVector(0, 0, -1).Rotation());
		St.Sky = L; St.All.Add(L);
		// the same sky on what stands up: the walls that look south (both hero frames see those) take about half of what the ground does
		// from a sky dome; a second source of the same kind, 30 degrees up in the south
		USpotLightComponent* S = NewObject<USpotLightComponent>(W, TEXT("S47SaroHeroSkyWall"));
		S->SetMobility(EComponentMobility::Movable); S->SetupAttachment(W->GetRootComponent());
		S->SetIntensityUnits(ELightUnits::Candelas); S->bUseInverseSquaredFalloff = true;
		S->SetCastShadows(false); S->SetVolumetricScatteringIntensity(0.f); S->SetIndirectLightingIntensity(0.f); S->SetSpecularScale(0.f);
		S->SetOuterConeAngle(34.f); S->SetInnerConeAngle(14.f); S->SetAttenuationRadius(14000.f);
		S->SetSourceRadius(300.f); S->SetSoftSourceRadius(600.f);
		S->SetVisibility(false); S->RegisterComponent();
		const FVector From(16., 40., 78.), To(14., 1., 5.);
		S->SetWorldLocationAndRotation(S47Three::ToUE(From), S47Three::DirToUE(To - From).Rotation());
		St.SkyWall = S; St.All.Add(S);
	}
	void StepSky(float Night, const FVector& Eye, const FS47SaroHero::FTable& T)
	{
		USpotLightComponent* L = St.Sky.Get();
		if (!L) return;
		const bool bOutside = Eye.Z > WinOut + .05 || Eye.Z < -8. || Eye.X < -8. || Eye.X > 41.;
		const float Dusk = FS47SaroHero::Dusk();
		const float DuskCd = FMath::Max(0.f, T.DuskSky) * Dusk, NightCd = FMath::Max(0.f, T.NightSky) * Night * (1.f - Dusk);
		const float Cd = bOutside ? DuskCd + NightCd : 0.f;
		if (L->IsVisible() != (Cd > .01f)) L->SetVisibility(Cd > .01f);
		if (!(Cd > .01f)) if (USpotLightComponent* S = St.SkyWall.Get()) if (S->IsVisible()) S->SetVisibility(false);
		const float Key = Cd + DuskCd * .37f + T.SkyWall * 53;
		if (!(Cd > .01f) || FMath::Abs(Key - St.SkyKey) < .01f * FMath::Max(1.f, Cd)) return;
		St.SkyKey = Key;
		L->SetIntensity(Cd);
		const FLinearColor Tone = FMath::Lerp(FLinearColor(.16f, .30f, 1.f), FLinearColor(.62f, .50f, .95f), DuskCd / FMath::Max(.001f, DuskCd + NightCd));
		L->SetLightColor(Tone);
		if (USpotLightComponent* S = St.SkyWall.Get())
		{
			// (83 m off against the first one's 46: 3.2 times the candela for the same light on a face turned to it)
			const float WallCd = Cd * FMath::Clamp(T.SkyWall, 0.f, 2.f) * 3.2f;
			if (S->IsVisible() != (WallCd > .01f)) S->SetVisibility(WallCd > .01f);
			if (WallCd > .01f) { S->SetIntensity(WallCd); S->SetLightColor(Tone); }
		}
	}

	// ---- round 8: paint under the sodium lamps ----
	// The parked truck's white body burnt out under the yard's heads, and the bollards' yellow (web node 652, one flat colour) and
	// the site's props (node 660, dress/site/props: the barrels, in vertex colours) stood too clean and too strong for a yard at
	// night. Their paint a shade down and toward its grey while the lamps burn; nothing else of theirs is touched.
	void SeekPaint(AS47Web* W)
	{
		UWorld* World = W->GetWorld();
		const double Now = World->GetTimeSeconds();
		const bool bLost = St.Paints.RemoveAll([](const FState::FPaint& P) { return !P.Mid.IsValid() || (P.bOwn && !P.Comp.IsValid()); }) > 0;
		if (bLost) { St.PaintSeeks = FMath::Min(St.PaintSeeks, 2); St.PaintKey = -1; }
		if (St.PaintSeeks >= 3 || Now - St.PaintSeekAt < 4) return;
		St.PaintSeekAt = Now; ++St.PaintSeeks;
		int32 Added = 0;
		if (!St.bPaintNodes)
		{
			St.bPaintNodes = true;
			for (const int32 Id : { 652, 660 })
			{
				const FS47WebNode* N = W->Node(Id);
				if (!N || N->Mats.Num() != 1 || (Id == 652 ? N->Mats[0] != 313 : N->Name != TEXT("dress/site/props"))) continue;
				for (UMaterialInstanceDynamic* D : W->NodeMids(Id)) if (D)
				{
					FState::FPaint P; P.Mid = D;
					if (!D->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Color")), P.Colour)) continue;
					St.Paints.Add(P); ++Added;
				}
			}
		}
		for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
		{
			UStaticMeshComponent* C = *It;
			if (C->GetWorld() != World || C->IsTemplate() || !C->IsRegistered()) continue;
			if (FVector::Dist2D(C->Bounds.Origin, S47Three::ToUE(FVector(10, 0, 8))) > 4000.f) continue;
			// round 10: the generator's concrete pad (S47FabFactory: one flat pale colour of its own), dimmed by GenDim
			if (C->GetName() == TEXT("FabGeneratorPad"))
			{
				UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0));
				FState::FPaint P; P.Mid = D; P.bPad = true;
				if (D && !St.Paints.ContainsByPredicate([D](const FState::FPaint& O) { return O.Mid.Get() == D; }) && D->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Color")), P.Colour)) { St.Paints.Add(P); ++Added; }
				continue;
			}
			for (int32 K = 0; K < C->GetNumMaterials(); ++K)
			{
				UMaterialInterface* M = C->GetMaterial(K);
				if (!M || Cast<UMaterialInstanceDynamic>(M) || M->GetName() != TEXT("M_Jeep2_BakedBody")) continue;
				FState::FPaint P; P.Comp = C; P.Slot = K; P.Was = M; P.bOwn = true;
				// (the baked body's texture is times TextureTint; its Color is for what has no texture)
				if (M->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("TextureTint")), P.Colour)) P.Param = TEXT("TextureTint");
				else if (!M->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Color")), P.Colour)) continue;
				UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(M, C);
				C->SetMaterial(K, D); P.Mid = D;
				St.Paints.Add(P); ++Added;
			}
		}
		if (Added) { St.PaintKey = -1; UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero paint: %d more materials dimmed under the lamps (%d in all)"), Added, St.Paints.Num()); }
	}
	void StepPaint(AS47Web* W, float Night, const FS47SaroHero::FTable& T)
	{
		if (!(T.PaintDim > 0) && !(T.PaintGrey > 0) && !(T.GenDim > 0) && St.Paints.IsEmpty()) return;
		SeekPaint(W);
		const float Dim = FMath::Clamp(T.PaintDim, 0.f, .9f) * Night, Grey = FMath::Clamp(T.PaintGrey, 0.f, 1.f) * Night;
		const float PadDim = FMath::Clamp(T.GenDim, 0.f, .9f) * Night;
		const float Key = Dim * 100 + Grey * 7 + St.Paints.Num() * 13 + PadDim * 31;
		if (FMath::Abs(Key - St.PaintKey) < .003f) return;
		St.PaintKey = Key;
		for (const FState::FPaint& P : St.Paints) if (UMaterialInstanceDynamic* D = P.Mid.Get())
		{
			const float L = P.Colour.R * .30f + P.Colour.G * .59f + P.Colour.B * .11f;
			const FLinearColor C = P.bPad ? P.Colour * (1.f - PadDim) : FMath::Lerp(P.Colour, FLinearColor(L, L, L, P.Colour.A), Grey) * (1.f - Dim);
			D->SetVectorParameterValue(P.Param, FLinearColor(C.R, C.G, C.B, P.Colour.A));
		}
	}

	// ---- the ground ----
	UDecalComponent* Lay(AS47Web* W, UMaterialInterface* Mat, double X, double Y, double Z, double HalfM, double DeepCm, double Yaw)
	{
		UDecalComponent* D = NewObject<UDecalComponent>(W);
		D->SetDecalMaterial(Mat);
		// X is the projection (straight down), half sizes in centimetres
		D->DecalSize = FVector(DeepCm, HalfM * 100., HalfM * 100.);
		D->SetFadeScreenSize(.002f);
		D->SetupAttachment(W->GetRootComponent());
		D->RegisterComponent();
		D->SetWorldLocationAndRotation(S47Three::ToUE(FVector(X, Y, Z)), FRotator(-90., Yaw, 0.));
		St.All.Add(D);
		return D;
	}
	struct FEdgePoint { FVector2D At, Out; };
	// The asphalt's edge against bare ground: the paving's own triangles walked on a half-metre grid. The paving is fixed, so the
	// walk is made once (it is some 20 000 triangle tests) and kept; every asking thins the same points.
	const TArray<FEdgePoint>& EdgeAll()
	{
		static TArray<FEdgePoint> Out;
		static bool bMade = false;
		if (bMade) return Out;
		bMade = true;
		constexpr double G = .5;
		for (double Z = 4; Z <= 30; Z += G) for (double X = -22; X <= 42; X += G)
		{
			const bool A = S47SaroSurfaces::OnAsphalt(X, Z);
			for (int32 Dir = 0; Dir < 2; ++Dir)
			{
				const FVector2D N(Dir == 0 ? G : 0, Dir == 0 ? 0 : G);
				const bool B = S47SaroSurfaces::OnAsphalt(X + N.X, Z + N.Y);
				if (A == B) continue;
				// (from the asphalt to the ground)
				const FVector2D ToGround = (A ? N : -N).GetSafeNormal();
				const FVector2D Mid(X + N.X * .5, Z + N.Y * .5);
				const FVector2D Probe = Mid + ToGround * .6;
				if (!OnGround(Probe.X, Probe.Y, .3)) continue;
				Out.Add({ Mid, ToGround });
			}
		}
		return Out;
	}
	// A point every Step metres along it (the first of each neighbourhood, in the walk's order).
	TArray<FEdgePoint> EdgePoints(double Step)
	{
		TArray<FEdgePoint> Out;
		for (const FEdgePoint& E : EdgeAll())
		{
			bool bNear = false;
			for (const FEdgePoint& P : Out) if (FVector2D::DistSquared(P.At, E.At) < Step * Step) { bNear = true; break; }
			if (!bNear) Out.Add(E);
		}
		return Out;
	}
	void BuildGround(AS47Web* W, const FS47SaroHero::FTable& T)
	{
		UMaterialInterface* Base = Load(DecalPath);
		if (!Base)
		{
			if (!bSaidNoDecal) { bSaidNoDecal = true; UE_LOG(LogS47SaroHeroDress, Warning, TEXT("S47: SARO hero dress: %s missing (Tools/sarohero/make_ground_decal.sh): the ground keeps its tone and the asphalt its hard edge"), DecalPath); }
		}
		else
		{
			UMaterialInstanceDynamic* Shade = UMaterialInstanceDynamic::Create(Base, W);
			UMaterialInstanceDynamic* Dust = UMaterialInstanceDynamic::Create(Base, W);
			// (round 7: a second earth for every third patch)
			UMaterialInstanceDynamic* ShadeB = UMaterialInstanceDynamic::Create(Base, W);
			St.ShadeMid = Shade; St.ShadeBMid = ShadeB; St.DustMid = Dust;
			FRandomStream Tone2(7719);
			auto Earth = [&]() -> UMaterialInstanceDynamic* { return T.Ochre > 0 && T.OchreVary > 0 && Tone2.FRand() < .36f ? ShadeB : Shade; };
			// the bare ground's shade: soft patches 13 m across on a 7 m grid, wherever the ground is bare
			// (round 7: in ochre the ground is dressed farther south too, as far as the dusk frame's foreground and middle ground go)
			TArray<FVector2D> OpenAt;
			// Round 32 (NATURE5-20261202, s47.look.Nature; Tom's yard sheet: a diamond tiling from the air): the patches stood on one 7 m
			// grid, all at the yard's height -.62 with 30 cm either way. South of the yard the land rolls (SaroLand), so each patch was cut
			// where the ground left its box, along the relief mesh's triangles: the diamonds. Now (all 0 or 1 while off, the old grid):
			// each patch off its cell by up to Jit, its radius Rad0..Rad1 times, laid at the land's own height under it (Follow), split in
			// four where the land under it spans more than 40 cm; past the old edge they thin out over Fringe m, so it is no ruled line.
			const double JitM = FMath::Clamp(S47Nature::SaroYard(TEXT("SaroJit"), 0.f), 0.f, .6f) * 7.;
			const double Rad0 = FMath::Clamp(S47Nature::SaroYard(TEXT("SaroRadLo"), 1.f), .5f, 2.f), Rad1 = FMath::Max(Rad0, double(FMath::Clamp(S47Nature::SaroYard(TEXT("SaroRadHi"), 1.f), .5f, 2.f)));
			const bool bFollow = S47Nature::SaroYard(TEXT("SaroFollow"), 0.f) > 0;
			const double Fringe = FMath::Clamp(S47Nature::SaroYard(TEXT("SaroFringe"), 0.f), 0.f, 20.f);
			const double ZEnd = T.Ochre > 0 ? 58 : 44, XEnd = 54;
			FRandomStream J(320217);
			St.LandLo = 1e9; St.LandHi = -1e9;
			// (the land under a disc: its lowest and highest at the middle and on two rings)
			auto LandSpan = [](double X, double Z, double Rad, double& Lo, double& Hi)
			{
				Lo = Hi = S47GroundCover::SaroLand(X, Z);
				for (int32 K = 0; K < 16; ++K)
				{
					const double A = K * UE_DOUBLE_PI / 4 + (K < 8 ? 0. : UE_DOUBLE_PI / 8), D = K < 8 ? Rad : Rad * .55;
					const double Y = S47GroundCover::SaroLand(X + FMath::Cos(A) * D, Z + FMath::Sin(A) * D);
					Lo = FMath::Min(Lo, Y); Hi = FMath::Max(Hi, Y);
				}
			};
			TFunction<void(UMaterialInstanceDynamic*, double, double, double, int32)> LayOnLand = [&](UMaterialInstanceDynamic* Mat, double X, double Z, double Rad, int32 Depth)
			{
				double Lo, Hi;
				LandSpan(X, Z, Rad, Lo, Hi);
				St.LandLo = FMath::Min(St.LandLo, Lo); St.LandHi = FMath::Max(St.LandHi, Hi);
				if (Hi - Lo > .4 && Depth < 2 && Rad > 1.5)
				{
					// (four smaller ones, a little over half the radius each and turned off the axes, so the split is not a new grid)
					const double A0 = J.FRandRange(0.f, UE_PI / 2), Sub = Rad * .62;
					for (int32 K = 0; K < 4; ++K) { const double A = A0 + K * UE_DOUBLE_PI / 2; LayOnLand(Mat, X + FMath::Cos(A) * Rad * .45, Z + FMath::Sin(A) * Rad * .45, Sub, Depth + 1); }
					++St.Splits;
					return;
				}
				Lay(W, Mat, X, (Lo + Hi) / 2, Z, Rad, FMath::Clamp((Hi - Lo) * 50. + 30., 30., 60.), 0.);
			};
			for (double Z = 9; Z <= ZEnd + Fringe; Z += 7) for (double X = -24; X <= XEnd + Fringe; X += 7)
			{
				// (the jitter's draws are made for every cell, whether it is laid or not, so a change in one cell moves no other)
				const double Jx = J.FRandRange(-JitM, JitM), Jz = J.FRandRange(-JitM, JitM), Rk = J.FRandRange(Rad0, Rad1), Keep = J.FRand();
				const double Px = X + Jx, Pz = Z + Jz;
				double Rad = 6.5 * Rk;
				const double Past = FMath::Max3(Pz - ZEnd, Px - XEnd, 0.);
				if (Past > 0)
				{
					if (Fringe <= 0 || Keep > 1. - Past / Fringe) continue;
					Rad *= 1. - .45 * Past / Fringe;
				}
				if (!OnGround(Px, Pz)) continue;
				// A patch that reaches paving (asphalt, a walk, the slab) is drawn from 40 cm under the ground up to 3 cm over it only:
				// the bare ground at -.62, never the paving's or a wheel stop's top, which lie at -.576 and higher. One with bare
				// ground all round takes the land's rise and fall, 30 cm either way.
				bool bOpen = true;
				for (int32 K = 0; K < 16 && bOpen; ++K)
				{
					const double A = K * UE_DOUBLE_PI / 4, R2 = K < 8 ? Rad : Rad / 2;
					bOpen = OnGround(Px + FMath::Cos(A) * R2, Pz + FMath::Sin(A) * R2);
				}
				if (bOpen)
				{
					if (bFollow) LayOnLand(Earth(), Px, Pz, Rad, 0); else Lay(W, Earth(), Px, GroundY, Pz, Rad, 30., 0.);
					++St.ShadesOpen; OpenAt.Add(FVector2D(Px, Pz));
				}
				else Lay(W, Shade, Px, GroundY - .185, Pz, Rad, 21.5, 0.);
				++St.Shades;
			}
			// Round 7: the land rises a hand or two within a few metres of the lots, over what the low patches there reach, so a
			// band of the ground along the paving kept its grey (seen at dusk as a pale violet strip). Small patches fill it: each
			// clear of paving all round, so it may take the land's rise as the open ones do; none where an open one already lies.
			if (T.Ochre > 0)
			{
				constexpr double Half = 2.6;
				// (round 32, s47.look.Nature: off their 2.6 m grid by up to SmallJit of it, their size varied, and never the darker,
				// redder earth: in a row along the paving those read as a chain of round dark stamps; 0 and 1 while off)
				const double SmallJit = FMath::Clamp(S47Nature::SaroYard(TEXT("SaroSmallJit"), 0.f), 0.f, .6f) * Half;
				const bool bSmallB = S47Nature::SaroYard(TEXT("SaroSmallB"), 1.f) > 0;
				FRandomStream J2(320218);
				for (double Z = 8; Z <= 58; Z += Half) for (double X0 = -24; X0 <= 56; X0 += Half)
				{
					const double Jx = J2.FRandRange(-SmallJit, SmallJit), Jz = J2.FRandRange(-SmallJit, SmallJit), Sk = SmallJit > 0 ? J2.FRandRange(.8f, 1.2f) : 1.;
					const double X = X0 + Jx, Zp = Z + Jz;
					if (!OnGround(X, Zp, .3)) continue;
					bool bFree = true;
					for (int32 K = 0; K < 8 && bFree; ++K) { const double A = K * UE_DOUBLE_PI / 4; bFree = OnGround(X + FMath::Cos(A) * (Half * Sk + .2), Zp + FMath::Sin(A) * (Half * Sk + .2), .2); }
					if (!bFree) continue;
					bool bHad = false;
					for (const FVector2D& O : OpenAt) if (FVector2D::DistSquared(O, FVector2D(X, Zp)) < 4.2 * 4.2) { bHad = true; break; }
					if (bHad) continue;
					Lay(W, bSmallB ? Earth() : Shade, X, GroundY, Zp, Half * 1.25 * Sk, 30., 0.); ++St.ShadesSmall;
				}
			}
			// the edge: tongues of dust over the tar, their middle a little onto the asphalt
			FRandomStream R(260611);
			const double Size = FMath::Clamp(double(T.EdgeSize), .6, 6.);
			// (round 32, s47.look.Nature, SaroTongue: each tongue long along the edge and short across it, so the edge is a drift of
			// dust and not a chain of round stamps; their own draws, so the old ones stay as they were while off)
			const bool bTongue = S47Nature::SaroYard(TEXT("SaroTongue"), 0.f) > 0;
			FRandomStream J3(320219);
			for (const FEdgePoint& P : EdgePoints(FMath::Clamp(double(T.EdgeStep), .6, 6.)))
			{
				const FVector2D At = P.At - P.Out * R.FRandRange(.1f, .9f) + FVector2D(R.FRandRange(-.2f, .2f), R.FRandRange(-.2f, .2f));
				UDecalComponent* Dc = Lay(W, Dust, At.X, (GroundY + AsphaltY) / 2, At.Y, Size * R.FRandRange(.35f, .6f), 9., R.FRandRange(0.f, 360.f)); ++St.Dusts;
				if (bTongue && Dc)
				{
					// (as the ruts: the box's third half size along the yaw's direction; the edge runs across its outward normal)
					const FVector2D Along(-P.Out.Y, P.Out.X);
					const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)) + J3.FRandRange(-14.f, 14.f);
					const double Half = Dc->DecalSize.Y;
					// (round 43: from above they still read as round puffs; longer and thinner, SaroTongueLong/SaroTongueThin, 1 in round 32-42)
					const double Long = FMath::Clamp(double(S47Nature::SaroYard(TEXT("SaroTongueLong"), 1.f)), .5, 4.), Thin = FMath::Clamp(double(S47Nature::SaroYard(TEXT("SaroTongueThin"), 1.f)), .2, 2.);
					Dc->DecalSize = FVector(9., Half * J3.FRandRange(.55f, .75f) * Thin, Half * J3.FRandRange(1.5f, 2.1f) * Long);
					Dc->SetWorldRotation(FRotator(-90., Yaw, 0.));
				}
			}
			// Round 32 (s47.look.Nature, SaroVeil; Tom: the asphalt's edge and the yard to share their dust): a thin veil of the same dust,
			// long patches from a little over the tar to 4-8 m into the yard, their outline broken by a coarse noise. None while off.
			if (S47Nature::SaroYard(TEXT("SaroVeil"), 0.f) > 0)
			{
				UMaterialInstanceDynamic* Veil = UMaterialInstanceDynamic::Create(Base, W);
				St.VeilMid = Veil;
				for (const FEdgePoint& P : EdgePoints(2.4))
				{
					const double In = J3.FRandRange(1.4f, 3.4f), HalfAlong = J3.FRandRange(2.6f, 4.4f), HalfAcross = J3.FRandRange(1.9f, 3.f);
					const FVector2D Along(-P.Out.Y, P.Out.X);
					const FVector2D At = P.At + P.Out * In + Along * J3.FRandRange(-.8f, .8f);
					if (!OnGround(At.X, At.Y)) continue;
					UDecalComponent* Dc = Lay(W, Veil, At.X, (GroundY + AsphaltY) / 2, At.Y, HalfAlong, 14., 0.);
					Dc->DecalSize = FVector(14., HalfAcross * 100., HalfAlong * 100.);
					Dc->SetWorldRotation(FRotator(-90., FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)) + J3.FRandRange(-10.f, 10.f), 0.));
					++St.Veils;
				}
			}
			UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero ground round 32: jitter %.1f m, radius x%.2f..%.2f, land %d (under the patches %.2f..%.2f m, %d split), fringe %.0f m, small row B %d, tongues %d, veil %d"),
				JitM, Rad0, Rad1, bFollow ? 1 : 0, St.LandLo, St.LandHi, St.Splits, Fringe, S47Nature::SaroYard(TEXT("SaroSmallB"), 1.f) > 0 ? 1 : 0, bTongue ? 1 : 0, St.Veils);
			// round 11 (Tom, 27 Nov: «veiene inn må gli bedre inn i omgivelsene, det ser for rette kanter nå»): the edge broken from
			// both sides. Crumbs: the tar's own dark broken out over the ground beside it (ragged patches whose middle lies on the
			// ground side); Spill: the ground's grit carried farther in over the tar, thin and coarse, a metre or two from the edge.
			// With the dust tongues above the line itself is nowhere left to see. Their own random draws.
			if (T.EdgeBreak > 0)
			{
				UMaterialInstanceDynamic* Crumb = UMaterialInstanceDynamic::Create(Base, W);
				UMaterialInstanceDynamic* Spill = UMaterialInstanceDynamic::Create(Base, W);
				St.CrumbMid = Crumb; St.SpillMid = Spill;
				FRandomStream E(271128);
				const double K = FMath::Clamp(double(T.EdgeBreak), .3, 2.);
				for (const FEdgePoint& P : EdgePoints(1.1))
				{
					const float Pick = E.FRand(), In = E.FRandRange(.15f, .75f), Half = E.FRandRange(.45f, 1.05f), Yaw = E.FRandRange(0.f, 360.f), Far = E.FRandRange(.7f, 2.1f), Half2 = E.FRandRange(.9f, 1.9f), Yaw2 = E.FRandRange(0.f, 360.f);
					const FVector2D Jit(E.FRandRange(-.25f, .25f), E.FRandRange(-.25f, .25f));
					if (Pick < .7f)
					{
						const FVector2D At = P.At + P.Out * In * K + Jit;
						UDecalComponent* Dc = Lay(W, Crumb, At.X, (GroundY + AsphaltY) / 2, At.Y, Half * K, 12., Yaw); ++St.Crumbs;
						// (round 32, s47.look.Nature: smaller and of uneven size, so they are bits of broken tar and not a row of round dark stamps;
						// laid long along the edge they joined into one dark ruled line, r33)
						if (bTongue && Dc) { const double Sc = J3.FRandRange(.45f, .8f); Dc->DecalSize = FVector(12., Dc->DecalSize.Y * Sc, Dc->DecalSize.Z * Sc); }
					}
					if (Pick > .25f) { const FVector2D At = P.At - P.Out * Far * K - Jit; if (S47SaroSurfaces::OnAsphalt(At.X, At.Y))
					{
						UDecalComponent* Dc = Lay(W, Spill, At.X, AsphaltY, At.Y, Half2 * K, 6., Yaw2); ++St.Spills;
						// (round 43, s47.look.Nature: from above these round discs on the tar were the yard's «puffs»; long along the edge and
						// thin across it, as grit the wind has drawn out, SaroSpillLong/SaroSpillThin; their own draws, none while off)
						if (bTongue && Dc)
						{
							const FVector2D Along(-P.Out.Y, P.Out.X);
							const double HalfS = Dc->DecalSize.Y;
							Dc->DecalSize = FVector(6., HalfS * FMath::Clamp(double(S47Nature::SaroYard(TEXT("SaroSpillThin"), 1.f)), .1, 2.) * J3.FRandRange(.75f, 1.25f), HalfS * FMath::Clamp(double(S47Nature::SaroYard(TEXT("SaroSpillLong"), 1.f)), .5, 4.) * J3.FRandRange(.8f, 1.3f));
							Dc->SetWorldRotation(FRotator(-90., FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)) + J3.FRandRange(-12.f, 12.f), 0.));
						}
					}
				}
				}
				// (the night frame's lowest part: where the lane's tar meets the lot's in one ruled diagonal, two patches of the same grit over it)
				if (T.Fore > 0) for (const FVector& Pt : { FVector(10.3, 19.7, 1.7), FVector(8.8, 20.5, 1.3), FVector(11.9, 20.9, 1.5) }) if (S47SaroSurfaces::OnAsphalt(Pt.X, Pt.Y)) { Lay(W, Spill, Pt.X, AsphaltY, Pt.Y, Pt.Z, 6., E.FRandRange(0.f, 360.f)); ++St.Spills; }
			}
			// round 11: the dusk frame's foreground (the eye at 41, 28 looking west): wheel ruts in the bare ground, from the frame's
			// near edge toward the lot's south-east corner (two lines 1.6 m apart in overlapping lengths, the land's rise taken)
			if (T.Fore > 0)
			{
				UMaterialInstanceDynamic* Rut = UMaterialInstanceDynamic::Create(Base, W);
				St.RutMid = Rut;
				FRandomStream U(271129);
				const FVector2D From(40.5, 30.6), To(27.5, 24.4);
				const FVector2D Dir = (To - From).GetSafeNormal(), Side(-Dir.Y, Dir.X);
				const double Len = (To - From).Size(), YawRut = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
				for (const double Off : { -.8, .8 }) for (double D = .8; D < Len; D += 1.9)
				{
					const FVector2D At = From + Dir * (D + U.FRandRange(-.2f, .2f)) + Side * (Off + .25 * FMath::Sin(D * .35) + U.FRandRange(-.04f, .04f));
					if (!OnGround(At.X, At.Y, .1)) continue;
					UDecalComponent* Dc = Lay(W, Rut, At.X, GroundY, At.Y, 1.4, 30., 0.);
					// (Lay's box at yaw 0: its second half size along Three z, its third along x; turned so its length lies along the ruts)
					Dc->DecalSize = FVector(30., 17., U.FRandRange(125.f, 165.f));
					Dc->SetWorldRotation(FRotator(-90., YawRut, 0.));
					++St.Ruts;
				}
			}
		}
	}
	void StepWallGrime(float Wet, float Night, const FS47SaroHero::FTable& T);
	void StepGround(float Wet, float Night, const FS47SaroHero::FTable& T)
	{
		const float Key = Wet * 100 + T.SandShade * 3 + T.SandWet * 7 + T.SandRough * 11 + T.EdgeDust * 17 + T.DustTone * 23 + T.Ochre * 29 + T.OchreTone * 31 + T.OchreShade * 37 + Night * T.Ochre * (1 - T.OchreNight) * 41 + T.OchreVary * 43
			+ T.WallStain * 47 + T.WallFoot * 53 + T.RampTracks * 59 + T.RampWetPatch * 61 + T.RampDry * 67 + T.SoilTex * 71 + Night * 3.7f
			+ T.WallStreak * 79 + T.TrackMud * 83 + T.LedgeDim * 89 + FS47SaroHero::Dusk() * T.DuskGround * 97 + T.EdgeBreak * 101 + T.Fore * 103 + S47Nature::SaroOchre() * 107
			+ S47Nature::SaroTint().G * 109 + S47Nature::SaroTint().B * 113 + S47Nature::SaroSoft() * 127 + S47Nature::SaroDustTint().B * 131 + S47Nature::SaroDustOpacity() * 137
			+ S47Nature::SaroYard(TEXT("SaroBOp"), 1.f) * 139 + S47Nature::SaroYard(TEXT("SaroVeil"), 0.f) * 149
			+ S47Nature::SaroYard(TEXT("SaroBreak"), .35f) * 151 + S47Nature::SaroYard(TEXT("SaroSize"), 420.f) * .157f + S47Nature::SaroYard(TEXT("SaroBBreak"), .6f) * 163
			+ S47Nature::SaroYard(TEXT("SaroBSize"), 260.f) * .167f + S47Nature::SaroYard(TEXT("SaroVeilBreak"), .3f) * 173 + S47Nature::SaroYard(TEXT("SaroCrumb"), 1.f) * 179 + S47Nature::SaroYard(TEXT("SaroDustBreak"), 1.f) * 181 + S47Nature::SaroYard(TEXT("SaroDustSize"), 55.f) * .191f + S47Nature::SaroYard(TEXT("SaroVeilSize"), 900.f) * .193f + S47Nature::SaroYard(TEXT("SaroSpillOp"), 1.f) * 197;
		if (FMath::Abs(Key - St.ToneKey) < .002f) return;
		St.ToneKey = Key;
		StepWallGrime(Wet, Night, T);
		if (UMaterialInstanceDynamic* D = St.ShadeMid.Get())
		{
			// damp earth, a shade under the ground's own colour; matte, so the dusk sky does not lie in it as a sheen
			// round 7: toward ochre (a dry caliche sand's own colour, darker when wet), and enough of it to carry the hue under a violet sky
			// (round 11: at dusk the sky still lights the ground: less of the night's dimming then)
			// (NATURE-20261201, s47.look.Nature: the yard's ochre toward the one plain round it, S47Nature::SaroOchre; 1 while off)
			const float O = FMath::Clamp(T.Ochre, 0.f, 1.f), Tone = FMath::Clamp(T.OchreTone * S47Nature::SaroOchre(), .1f, 6.f) * FMath::Lerp(1.f, .72f, Wet) * FMath::Lerp(1.f, FMath::Clamp(T.OchreNight, .1f, 2.f), Night * (1.f - FMath::Clamp(T.DuskGround, 0.f, 1.f) * FS47SaroHero::Dusk()));
			// (NATURE round 21: by day the ochre in the desert's own hue, S47Nature::SaroTint, and its edges softer, SaroSoft; both 1 while off)
			const FLinearColor Tint = S47Nature::SaroTint();
			const float Soft = S47Nature::SaroSoft();
			const FLinearColor Damp(.075f, .052f, .034f), Ochre = FLinearColor(.200f * Tone, .112f * Tone, .038f * Tone) * Tint;
			D->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(Damp, Ochre, O));
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(FMath::Lerp(T.SandShade, T.OchreShade, O) + T.SandWet * Wet, 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), FMath::Clamp(T.SandRough, .05f, 1.f));
			// (round 32, s47.look.Nature: the decal's outline noise is a value noise on a world grid, and its threshold (Break) cut each patch
			// along that grid's contours: the diamonds in Tom's yard sheet, where the patches were and wherever they were moved (s47.look.SaroHero.Dev
			// OchreShade=0 takes them away). Less of that threshold and a coarser noise, SaroBreak and SaroSize; .35 and 420 while off.)
			D->SetScalarParameterValue(TEXT("Break"), FMath::Clamp(S47Nature::SaroYard(TEXT("SaroBreak"), .35f), 0.f, 1.f)); D->SetScalarParameterValue(TEXT("Size"), FMath::Clamp(S47Nature::SaroYard(TEXT("SaroSize"), 420.f), 50.f, 5000.f)); D->SetScalarParameterValue(TEXT("Soft"), FMath::Min(.15f * Soft, .9f));
			if (UMaterialInstanceDynamic* B = St.BankShadeMid.Get())
			{
				// round 10: the same earth over the banks, thinner and broken, so the soil's own scan shows through it
				B->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(Damp, Ochre, O));
				B->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp((FMath::Lerp(T.SandShade, T.OchreShade, O) + T.SandWet * Wet) * FMath::Lerp(1.f, .55f, FMath::Clamp(T.SoilTex, 0.f, 1.f)), 0.f, 1.f));
				B->SetScalarParameterValue(TEXT("Roughness"), FMath::Clamp(T.SandRough, .05f, 1.f));
				B->SetScalarParameterValue(TEXT("Break"), .7f); B->SetScalarParameterValue(TEXT("Size"), 60.f); B->SetScalarParameterValue(TEXT("Soft"), FMath::Min(.1f * Soft, .9f));
			}
			if (UMaterialInstanceDynamic* B = St.ShadeBMid.Get())
			{
				// a darker, redder earth (iron in the caliche), its outline more broken, so the two tones run into each other
				const FLinearColor Red = FLinearColor(.135f * Tone, .066f * Tone, .026f * Tone) * Tint;
				B->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(FMath::Lerp(Damp, Ochre, O), Red, FMath::Clamp(T.OchreVary, 0.f, 1.f)));
				// (round 32, s47.look.Nature: thinner, SaroBOp, so the redder patches are a mottle in the earth and not discs on it; 1 while off)
				B->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp((FMath::Lerp(T.SandShade, T.OchreShade, O) + T.SandWet * Wet) * FMath::Clamp(S47Nature::SaroYard(TEXT("SaroBOp"), 1.f), 0.f, 1.f), 0.f, 1.f));
				B->SetScalarParameterValue(TEXT("Roughness"), FMath::Clamp(T.SandRough, .05f, 1.f));
				B->SetScalarParameterValue(TEXT("Break"), FMath::Clamp(S47Nature::SaroYard(TEXT("SaroBBreak"), .6f), 0.f, 1.f)); B->SetScalarParameterValue(TEXT("Size"), FMath::Clamp(S47Nature::SaroYard(TEXT("SaroBSize"), 260.f), 50.f, 5000.f)); B->SetScalarParameterValue(TEXT("Soft"), FMath::Min(.1f * Soft, .9f));
			}
		}
		if (UMaterialInstanceDynamic* D = St.DustMid.Get())
		{
			// the ground's own dust (darker when wet), in ragged tongues
			const float Tone = FMath::Clamp(T.DustTone, .1f, 3.f) * FMath::Lerp(1.f, .6f, Wet);
			// (round 7: the dust the ground's ochre too; NATURE round 21: that ochre in the desert's hue by day, SaroTint)
			D->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(FLinearColor(.185f * Tone, .150f * Tone, .115f * Tone), FLinearColor(.215f * Tone, .140f * Tone, .068f * Tone) * S47Nature::SaroDustTint(), FMath::Clamp(T.Ochre, 0.f, 1.f)));
			// (NATURE round 21: by day less of it, S47Nature::SaroDustOpacity: its round tongues read as a pale chain of stamps round the yard)
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(T.EdgeDust * S47Nature::SaroDustOpacity(), 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), .93f);
			// (NATURE round 21: softer by SaroSoft, so the yard's edge is not a row of round stamps; .05 while off)
			// (round 32, s47.look.Nature: the tongues' outline on a fine noise read as cauliflower puffs; SaroDustBreak/SaroDustSize, 1 and 55 while off)
			D->SetScalarParameterValue(TEXT("Break"), FMath::Clamp(S47Nature::SaroYard(TEXT("SaroDustBreak"), 1.f), 0.f, 1.f)); D->SetScalarParameterValue(TEXT("Size"), FMath::Clamp(S47Nature::SaroYard(TEXT("SaroDustSize"), 55.f), 20.f, 2000.f)); D->SetScalarParameterValue(TEXT("Soft"), FMath::Min(.05f * S47Nature::SaroSoft(), .9f));
			// (round 32: the veil, the same dust thin and coarse, its outline eaten by a noise of a few metres; made only while nature is on)
			if (UMaterialInstanceDynamic* V = St.VeilMid.Get())
			{
				V->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(FLinearColor(.185f * Tone, .150f * Tone, .115f * Tone), FLinearColor(.215f * Tone, .140f * Tone, .068f * Tone) * S47Nature::SaroDustTint(), FMath::Clamp(T.Ochre, 0.f, 1.f)));
				V->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(S47Nature::SaroYard(TEXT("SaroVeil"), 0.f), 0.f, 1.f));
				V->SetScalarParameterValue(TEXT("Roughness"), .93f);
				V->SetScalarParameterValue(TEXT("Break"), FMath::Clamp(S47Nature::SaroYard(TEXT("SaroVeilBreak"), .3f), 0.f, 1.f)); V->SetScalarParameterValue(TEXT("Size"), FMath::Clamp(S47Nature::SaroYard(TEXT("SaroVeilSize"), 900.f), 20.f, 2000.f)); V->SetScalarParameterValue(TEXT("Soft"), .05f);
			}
		}
		if (UMaterialInstanceDynamic* D = St.CrumbMid.Get())
		{
			// broken tar and its fines on the ground: the wet asphalt's own dark, matte
			const float Tone = FMath::Lerp(1.f, .7f, Wet);
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(.050f * Tone, .047f * Tone, .045f * Tone));
			// (round 32, s47.look.Nature: thinner, SaroCrumb; 1 while off)
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(.8f * FMath::Min(T.EdgeBreak, 1.f) * S47Nature::SaroYard(TEXT("SaroCrumb"), 1.f), 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), FMath::Lerp(.9f, .6f, Wet));
			D->SetScalarParameterValue(TEXT("Break"), 1.f); D->SetScalarParameterValue(TEXT("Size"), 26.f); D->SetScalarParameterValue(TEXT("Soft"), 0.f);
		}
		if (UMaterialInstanceDynamic* D = St.SpillMid.Get())
		{
			const float Tone = FMath::Clamp(T.DustTone, .1f, 3.f) * FMath::Lerp(1.f, .6f, Wet);
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(.200f * Tone, .135f * Tone, .070f * Tone));
			// (round 43, s47.look.Nature: thinner, SaroSpillOp; 1 while off)
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(.42f * FMath::Min(T.EdgeBreak, 1.f) * S47Nature::SaroYard(TEXT("SaroSpillOp"), 1.f), 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), .92f);
			D->SetScalarParameterValue(TEXT("Break"), 1.f); D->SetScalarParameterValue(TEXT("Size"), 70.f); D->SetScalarParameterValue(TEXT("Soft"), 0.f);
		}
		if (UMaterialInstanceDynamic* D = St.RutMid.Get())
		{
			// pressed, damp earth: a shade under the ground's, matte
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(.060f, .040f, .024f));
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(.5f * FMath::Min(T.Fore, 1.f), 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), .95f);
			D->SetScalarParameterValue(TEXT("Break"), .55f); D->SetScalarParameterValue(TEXT("Size"), 30.f); D->SetScalarParameterValue(TEXT("Soft"), .1f);
		}
		if (UMaterialInstanceDynamic* D = St.RampDustMid.Get())
		{
			const float Tone = FMath::Clamp(T.DustTone, .1f, 3.f) * FMath::Lerp(1.f, .6f, Wet);
			D->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(FLinearColor(.185f * Tone, .150f * Tone, .115f * Tone), FLinearColor(.215f * Tone, .140f * Tone, .068f * Tone) * S47Nature::SaroDustTint(), FMath::Clamp(T.Ochre, 0.f, 1.f)));
			// (thin and ragged: at .7 and a soft outline it lay on the wet tar at the ramp's foot as smooth spilled blobs)
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(T.EdgeDust * .5f * S47Nature::SaroDustOpacity(), 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), .9f);
			D->SetScalarParameterValue(TEXT("Break"), 1.f); D->SetScalarParameterValue(TEXT("Size"), 38.f); D->SetScalarParameterValue(TEXT("Soft"), 0.f);
		}
	}

	// ---- round 10: the walls' stains and dust ----
	// The block walls stood clean from coping to foot. The ground decal's outline noise runs in the world's horizontal plane, so laid
	// on a wall (projected into it) it is drawn out in vertical streaks: hung from the coping it is rain's dark run-off, stood at
	// the foot it is the yard's dust thrown up the blocks, and under a downspout's foot a damp patch. The walls' outer faces
	// (ArtSource/Lived/saro/build_saro.py, Three metres): bAlongX: a wall at z = At running in x from A0 to A1 (else at x = At
	// running in z), Out: the side its face looks to, Top: its coping, Foot: the ground before it, Reach: how far the streaks run down.
	struct FWallFace { bool bAlongX; double At, A0, A1, Out, Top, Foot, Reach; };
	const FWallFace WallFaces[] = {
		{ true, 10.8, -6.3, 2.3, 1, 3.2, 0., 2.2 },      // the annex's south wall (the night picture's left building), on its plinth
		{ false, 2.3, 5.0, 10.8, 1, 3.2, 0., 2.2 },      // the annex's east face
		{ false, 6.3, -4.8, 4.8, 1, 3.6, 0., 2.2 },      // the control room's east wall, on the pad
		{ true, 4.8, 2.4, 6.3, 1, 3.6, 0., 2.0 },        // the control room's south wall east of the annex
		{ true, 1.0, 12.6, 19.2, 1, 3.0, -.3, 2.0 },     // the photo lab's south wall
		{ false, 12.6, -6.0, 1.0, -1, 3.0, 0., 2.0 },    // the photo lab's west wall, on the pad (the night picture's right building)
		{ true, 5.5, 20.6, 38.6, 1, 3.66, -.5, .5 },     // the wing's south wall (short streaks: the station's sign hangs there)
		{ false, 20.6, -5.5, 5.5, -1, 3.66, -.5, 1.0 } }; // the wing's west wall
	// the skin's downspouts on those faces (x, z of the pipe; the face's index above)
	const struct { double X, Z; int32 Face; } WallSpouts[] = { { 2.3, 10.5, 1 }, { 23., 5.5, 6 }, { 32.4, 5.5, 6 }, { 38.2, 5.5, 6 }, { 6.3, -4.5, 2 }, { 12.6, -5.6, 5 } };
	// A decal on a wall's face: At along the wall, Y its middle's height, half sizes in metres; it reaches 18 cm either side of the face.
	UDecalComponent* LayWall(AS47Web* W, UMaterialInterface* Mat, const FWallFace& F, double Along, double Y, double HalfWide, double HalfHigh)
	{
		UDecalComponent* D = NewObject<UDecalComponent>(W);
		D->SetDecalMaterial(Mat);
		D->DecalSize = FVector(18., HalfWide * 100., HalfHigh * 100.);
		D->SetFadeScreenSize(.002f);
		D->SetupAttachment(W->GetRootComponent());
		D->RegisterComponent();
		const FVector At = F.bAlongX ? FVector(Along, Y, F.At) : FVector(F.At, Y, Along);
		const FVector Into = S47Three::DirToUE(F.bAlongX ? FVector(0, 0, -F.Out) : FVector(-F.Out, 0, 0));
		D->SetWorldLocationAndRotation(S47Three::ToUE(At), FRotationMatrix::MakeFromXZ(Into, FVector::UpVector).Rotator());
		St.All.Add(D);
		return D;
	}
	// Only these two deterministic groups have stable indices. The level owns the
	// projection, while one MID per group still drives both level and fallback decals.
	void Arrival(AS47Web* W, UMaterialInterface* Base, UMaterialInstanceDynamic* Shared, const TCHAR* Group, int32 Index,
		const FVector& At, const FRotator& Rot, const FVector& Size)
	{
		const FString Key = FString::Printf(TEXT("S47SaroDecal.Arrival%s_%03d"), Group, Index);
		if (!IsValid(Base) || !IsValid(Shared) || Shared->Parent.Get() != Base)
		{
			UE_LOG(LogS47SaroHeroDress, Error, TEXT("S47: invalid arrival material driver for %s"), *Key);
			return;
		}
		const FName Tag(*Key);
		UMaterialInstanceDynamic* Bound = nullptr;
		UDecalComponent* D = W->SaroLayer ? W->SaroLayer->ClaimDecal(Tag, Base, Bound, Shared) : nullptr;
		// Old levels have no key. A present key that fails validation can still be visible,
		// including after a material was changed while the previous lease was live.
		if (!D && W->SaroLayer && W->SaroLayer->HasDecalKey(Tag))
		{
			UE_LOG(LogS47SaroHeroDress, Error, TEXT("S47: arrival binding rejected for %s, level decal left intact"), *Key);
			return;
		}
		const bool bLevel = D != nullptr;
		if (D)
		{
			St.Arrival.Add(D);
			W->SaroLayer->SetDecalVisible(D, true);
		}
		else
		{
			D = NewObject<UDecalComponent>(W);
			D->SetDecalMaterial(Shared);
			D->DecalSize = Size;
			D->SetFadeScreenSize(.002f);
			D->SetupAttachment(W->GetRootComponent());
			D->RegisterComponent();
			D->SetWorldLocationAndRotation(At, Rot);
			St.All.Add(D);
		}
		static const bool bAudit = FParse::Param(FCommandLine::Get(), TEXT("S47ArrivalDecalAudit"));
		if (bAudit)
		{
			const FVector P = D->GetComponentLocation(), S = D->DecalSize;
			const FQuat Q = D->GetComponentQuat();
			const bool bPlan = D->GetComponentTransform().Equals(FTransform(Rot, At), .0001) && S.Equals(Size, .0001);
			const bool bActive = D->IsRegistered() && !D->GetOwner()->IsHidden() && D->IsVisible() && !D->bHiddenInGame
				&& Shared && D->GetDecalMaterial() == Shared && Shared->Parent.Get() == Base;
			UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47_ARRIVAL key=%s level=%d plan=%d xyz=%.9f,%.9f,%.9f quat=%.12f,%.12f,%.12f,%.12f size=%.9f,%.9f,%.9f active=%d"),
				*Key, int32(bLevel), int32(bPlan), P.X, P.Y, P.Z, Q.X, Q.Y, Q.Z, Q.W, S.X, S.Y, S.Z, int32(bActive));
			UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47_ARRIVAL_BIND key=%s component=%u mid=%u fade=%.6f sort=%d"),
				*Key, D->GetUniqueID(), Shared ? Shared->GetUniqueID() : 0u, D->FadeScreenSize, D->SortOrder);
			St.bToneAudit = true;
		}
	}
	void BuildWallGrime(AS47Web* W, const FS47SaroHero::FTable& T)
	{
		UMaterialInterface* Base = Load(DecalPath);
		if (!Base || !W->GetRootComponent()) return;
		FRandomStream R(271210);
		if (T.WallStain > 0)
		{
			UMaterialInstanceDynamic* Stain = UMaterialInstanceDynamic::Create(Base, W);
			UMaterialInstanceDynamic* Damp = UMaterialInstanceDynamic::Create(Base, W);
			St.StainMid = Stain; St.DampMid = Damp;
			for (const FWallFace& F : WallFaces)
			{
				for (double A = F.A0 + .5; A < F.A1 - .3; A += R.FRandRange(.7f, 1.5f))
				{
					// (most of them short, one in four a long run down the wall)
					const float Wide = R.FRandRange(.3f, 1.0f), Long = R.FRand(), Run0 = Long < .4f ? R.FRandRange(.7f, 1.f) : R.FRandRange(.2f, .5f), Skip = R.FRand();
					// (round 11: most of them down into the lamps' field, where they are seen)
					// (each its own length and width: all of one length they hung under the coping as a row of teeth; the two draws are made only then)
					const float Run = T.WallStreak > 0 ? FMath::Lerp(Run0, FMath::Max(Run0, R.FRandRange(.3f, 1.f)), FMath::Clamp(T.WallStreak, 0.f, 1.f)) : Run0;
					const float Thin = T.WallStreak > 0 ? R.FRandRange(.35f, 1.f) : 1.f;
					// (the annex's lit window, x -.55 to 1.30, its head at 2.40: none over it; one place in five bare)
					if (Skip < .2f || (&F == &WallFaces[0] && A > -1.4 && A < 2.1)) continue;
					LayWall(W, Stain, F, A, F.Top - .03, Wide * Thin, F.Reach * Run); ++St.WallStains;
				}
			}
			for (const auto& Sp : WallSpouts)
			{
				const FWallFace& F = WallFaces[Sp.Face];
				LayWall(W, Damp, F, F.bAlongX ? Sp.X : Sp.Z, F.Foot + .1, R.FRandRange(.5f, .8f), R.FRandRange(.55f, .85f)); ++St.WallStains;
			}
		}
		// round 11: pale runs (lime washed out of the joints, dust in the dried drips) beside the dark ones: they are what is seen of the
		// streaks where the wall is dark, and under the lamps they break the dark ones up. Their own random draws: the others are as they were.
		if (T.WallStreak > 0)
		{
			UMaterialInstanceDynamic* Pale = UMaterialInstanceDynamic::Create(Base, W);
			St.PaleMid = Pale;
			FRandomStream P(271127);
			for (const FWallFace& F : WallFaces)
				for (double A = F.A0 + .8; A < F.A1 - .4; A += P.FRandRange(1.1f, 2.4f))
				{
					const float Wide = P.FRandRange(.22f, .6f), Run = P.FRandRange(.55f, 1.f);
					if (&F == &WallFaces[0] && A > -1.2 && A < 1.9) continue;
					const FVector At = F.bAlongX ? FVector(A, F.Top - .05, F.At) : FVector(F.At, F.Top - .05, A);
					const FVector Into = S47Three::DirToUE(F.bAlongX ? FVector(0, 0, -F.Out) : FVector(-F.Out, 0, 0));
					Arrival(W, Base, Pale, TEXT("Pale"), St.WallPales++, S47Three::ToUE(At),
						FRotationMatrix::MakeFromXZ(Into, FVector::UpVector).Rotator(), FVector(18., Wide * 100., F.Reach * Run * 100.));
				}
		}
		// round 11: the plinths' top ledge under the wall packs (the annex's south wall, the wing's): a dark, matte strip along it
		if (T.LedgeDim > 0)
		{
			UMaterialInstanceDynamic* Ledge = UMaterialInstanceDynamic::Create(Base, W);
			St.LedgeMid = Ledge;
			// (X its middle, Z the wall's face, Half its half length: longer than the wall, the strip's round ends lie beyond it)
			const struct { double X, Z, Half; } Ledges[] = { { -2., 10.8, 5.4 }, { 29.6, 5.5, 11.2 } };
			int32 Index = 0;
			for (const auto& Lg : Ledges)
				Arrival(W, Base, Ledge, TEXT("Ledge"), Index++, S47Three::ToUE(FVector(Lg.X, 0., Lg.Z + .05)),
					FRotator(-90., 0., 0.), FVector(7., 22., Lg.Half * 100.));
		}
		if (T.WallFoot > 0)
		{
			UMaterialInstanceDynamic* Foot = UMaterialInstanceDynamic::Create(Base, W);
			St.FootMid = Foot;
			for (const FWallFace& F : WallFaces)
				for (double A = F.A0 + .4; A < F.A1 - .2; A += R.FRandRange(.6f, 1.1f))
				{
					// (wide and low, one over the next: a band with a ragged top; narrow high ones stood along the wall as a row of dark bushes)
					const float Wide = R.FRandRange(1.2f, 2.3f), High = R.FRandRange(.2f, .5f);
					LayWall(W, Foot, F, A, F.Foot + .02, Wide, High); ++St.WallFeet;
				}
		}
		UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero walls round 10: %d stains under the copings and at the downspouts, %d patches of dust at the walls' foot"), St.WallStains, St.WallFeet);
	}
	void StepWallGrime(float Wet, float Night, const FS47SaroHero::FTable& T)
	{
		// (under the sodium lamps a pale dust burns to orange, as the ground's ochre does: OchreNight)
		const float Dim = FMath::Lerp(1.f, FMath::Clamp(T.OchreNight, .1f, 2.f), Night);
		if (UMaterialInstanceDynamic* D = St.StainMid.Get())
		{
			// soot and dust carried down by rain: darker than the paint, matte; wet, darker still
			const float Tone = FMath::Lerp(1.f, .7f, Wet);
			// (round 11: broader streaks, a shade darker, so they are streaks from the hero frames' distance and not a fine grain)
			const float Streak = FMath::Clamp(T.WallStreak, 0.f, 2.f), Deep = FMath::Lerp(1.f, .6f, FMath::Min(Streak, 1.f));
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(.040f * Tone * Deep, .032f * Tone * Deep, .025f * Tone * Deep));
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(T.WallStain * (1.f - .25f * FMath::Min(Streak, 1.f)), 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), FMath::Lerp(.92f, .7f, Wet));
			D->SetScalarParameterValue(TEXT("Break"), 1.f); D->SetScalarParameterValue(TEXT("Size"), 13.f * (1.f + .8f * Streak)); D->SetScalarParameterValue(TEXT("Soft"), .2f * FMath::Min(Streak, 1.f));
		}
		if (UMaterialInstanceDynamic* D = St.PaleMid.Get())
		{
			// lime and dried dust: paler than the paint; under the sodium lamps a pale thing burns to orange, so dimmed as the ochre is
			const float Tone = FMath::Lerp(1.f, .8f, Wet) * FMath::Lerp(1.f, Dim, .5f);
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(.36f * Tone, .33f * Tone, .28f * Tone));
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(.55f * T.WallStreak, 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), .95f);
			D->SetScalarParameterValue(TEXT("Break"), 1.f); D->SetScalarParameterValue(TEXT("Size"), 21.f); D->SetScalarParameterValue(TEXT("Soft"), 0.f);
		}
		if (UMaterialInstanceDynamic* D = St.LedgeMid.Get())
		{
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(.014f, .012f, .010f));
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(T.LedgeDim, 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), .97f);
			D->SetScalarParameterValue(TEXT("Break"), .15f); D->SetScalarParameterValue(TEXT("Size"), 30.f); D->SetScalarParameterValue(TEXT("Soft"), .05f);
		}
		// Audit only. Read both drivers again as light or weather changes in the same Web.
		if (St.bToneAudit || (St.SampleWet >= 0.f &&
			(FMath::Abs(St.SampleWet - Wet) > .025f || FMath::Abs(St.SampleDim - Dim) > .025f)))
		{
			const bool bFirst = St.bToneAudit;
			St.bToneAudit = false;
			St.SampleWet = Wet;
			St.SampleDim = Dim;
			for (UMaterialInstanceDynamic* Mid : { St.PaleMid.Get(), St.LedgeMid.Get() })
			{
				if (!Mid) continue;
				FLinearColor C = FLinearColor::Black;
				float Opacity = 0.f;
				const bool bRead = Mid->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Color")), C)
					&& Mid->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Opacity")), Opacity);
				UE_LOG(LogS47SaroHeroDress, Display, TEXT("%s mid=%u read=%d rgb=%.7f,%.7f,%.7f opacity=%.7f wet=%.7f dim=%.7f streak=%.7f ledge=%.7f"),
					bFirst ? TEXT("S47_ARRIVAL_TONE") : TEXT("S47_SURFACE_TONE"), Mid->GetUniqueID(), int32(bRead), C.R, C.G, C.B, Opacity, Wet, Dim, T.WallStreak, T.LedgeDim);
			}
		}
		if (UMaterialInstanceDynamic* D = St.DampMid.Get())
		{
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(.030f, .027f, .022f));
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(T.WallStain * 1.3f, 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), FMath::Lerp(.8f, .45f, Wet));
			D->SetScalarParameterValue(TEXT("Break"), .7f); D->SetScalarParameterValue(TEXT("Size"), 24.f); D->SetScalarParameterValue(TEXT("Soft"), .1f);
		}
		if (UMaterialInstanceDynamic* D = St.FootMid.Get())
		{
			const float Tone = FMath::Clamp(T.DustTone, .1f, 3.f) * FMath::Lerp(1.f, .7f, Wet) * FMath::Lerp(1.f, Dim, .4f);
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(.200f * Tone, .135f * Tone, .070f * Tone));
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(T.WallFoot, 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), .95f);
			D->SetScalarParameterValue(TEXT("Break"), 1.f); D->SetScalarParameterValue(TEXT("Size"), 8.f); D->SetScalarParameterValue(TEXT("Soft"), 0.f);
		}
		// the ramp's tracks and patches (BuildRamp)
		if (UMaterialInstanceDynamic* D = St.TrackMid.Get())
		{
			// rubber and the yard's dirt carried up the concrete: darker, matte lines in the wet sheen
			// (round 11: as the yard's mud: an earth colour a shade over the wet slab's, unbroken, a little matter than the slab)
			const float Mud = FMath::Clamp(T.TrackMud, 0.f, 1.f), MudTone = FMath::Lerp(1.f, Dim, .5f);
			D->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(FLinearColor(.040f, .033f, .026f), FLinearColor(.150f * MudTone, .098f * MudTone, .050f * MudTone), Mud));
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(T.RampTracks * (1.f + .5f * Mud), 0.f, 1.f));
			// (wet, near the ramp's own gloss: matte lines in the lamp's streak took its light broad and stood as two bright pills)
			D->SetScalarParameterValue(TEXT("Roughness"), FMath::Lerp(.9f, FMath::Lerp(.26f, .42f, Mud), Wet));
			D->SetScalarParameterValue(TEXT("Break"), FMath::Lerp(.7f, .4f, Mud)); D->SetScalarParameterValue(TEXT("Size"), FMath::Lerp(17.f, 34.f, Mud)); D->SetScalarParameterValue(TEXT("Soft"), 0.f);
		}
		if (UMaterialInstanceDynamic* D = St.PuddleMid.Get())
		{
			// standing water where the ramp meets the lane: only while the ground is wet
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(.020f, .018f, .015f));
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(T.RampWetPatch * Wet, 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), .1f);
			// (ragged: with a soft outline and a coarse noise they lay on the ramp as round dark pads)
			// (a coarse noise, so the outline itself is uneven: with a fine one the lamp lay in two of them as neat pills)
			D->SetScalarParameterValue(TEXT("Break"), 1.f); D->SetScalarParameterValue(TEXT("Size"), 58.f); D->SetScalarParameterValue(TEXT("Soft"), 0.f);
		}
		if (UMaterialInstanceDynamic* D = St.DryMid.Get())
		{
			// concrete that has dried first (the ramp's crown), paler and matte
			const float Tone = Dim * FMath::Lerp(1.f, .8f, Wet);
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(.30f * Tone, .27f * Tone, .23f * Tone));
			D->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(T.RampDry, 0.f, 1.f));
			D->SetScalarParameterValue(TEXT("Roughness"), .9f);
			D->SetScalarParameterValue(TEXT("Break"), 1.f); D->SetScalarParameterValue(TEXT("Size"), 31.f); D->SetScalarParameterValue(TEXT("Soft"), 0.f);
		}
	}

	// ---- round 7: the truck ramp ----
	// The ramp south of the pad (S47OpenLand, S47SaroYardReadable: x 6.6 to 13.0, from the pad's edge at z 12.4, height 0, down to its
	// foot at z 16.6 on the ground, -0.6) and the pad's own top (SARO-BATCHB lays the FAB concrete slab on it).
	constexpr double RampX0 = 6.6, RampX1 = 13.0, RampZ0 = 12.4, RampZ1 = 16.6, RampLow = -.6;
	double RampY(double Z) { return RampLow * FMath::Clamp((Z - RampZ0) / (RampZ1 - RampZ0), 0., 1.); }
	// What lies along the ramp's two sides and its foot, as the asphalt's edge points are: At on the line, Out away from the ramp.
	TArray<FEdgePoint> RampEdge(double Step)
	{
		TArray<FEdgePoint> Out;
		for (double Z = RampZ0 + .6; Z <= RampZ1; Z += Step) { Out.Add({ FVector2D(RampX0, Z), FVector2D(-1, 0) }); Out.Add({ FVector2D(RampX1, Z + Step * .4), FVector2D(1, 0) }); }
		for (double X = RampX0 + .5; X <= RampX1 - .3; X += Step * 1.2) Out.Add({ FVector2D(X, RampZ1), FVector2D(0, 1) });
		return Out;
	}
	// Round 8: soil against the ramp's two sides. The ramp is a wedge whose sides stand straight out of the ground, 0.6 m at the pad
	// and ruler-straight in every frame; no decal softens a standing edge, and the FAB mound (RampBank) was a red rock. A bank of
	// the yard's own earth, made here: from a ragged lip a hand's width in on the concrete, down a rounded slope to the ground (wider
	// where the ramp is higher), run on north against the pad's wall where it sinks to nothing. West of the ramp the walk lies 0.65 m
	// off, so that bank is narrow. Three points a section, a section every 0.3 m.
	UStaticMesh* BankMesh(AS47Web* W, UMaterialInterface* Material)
	{
		if (!W || !Material) return nullptr;
		TArray<FVector> P; TArray<uint32> Idx;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double X = Side == 0 ? RampX0 : RampX1, Out = Side == 0 ? -1. : 1., WMax = Side == 0 ? .6 : 1.7, Ph = Side * 2.7;
			const double ZA = RampZ0 - 1.6, ZB = RampZ1 + .4, Dz = .3;
			const int32 N = FMath::CeilToInt32((ZB - ZA) / Dz);
			const uint32 First = P.Num();
			for (int32 I = 0; I <= N; ++I)
			{
				const double Z = FMath::Min(ZB, ZA + I * Dz);
				const double North = FMath::Clamp((RampZ0 - Z) / 1.6, 0., 1.);
				const double Top = Z < RampZ0 ? FMath::Lerp(0., GroundY, North * North * (3 - 2 * North)) : RampY(Z);
				const double H = FMath::Max(.0, Top - GroundY);
				const double Rag = .5 + .5 * FMath::Sin(Z * 2.3 + Ph) + .35 * FMath::Sin(Z * 5.3 + Ph * 2.1);
				const double In = Z < RampZ0 ? 0. : FMath::Clamp(.04 + .13 * Rag, .01, .3) * FMath::Clamp(H / .12, 0., 1.);
				const double Wd = FMath::Min(WMax, (.3 + H * 1.8) * (1 + .3 * FMath::Sin(Z * 1.7 + Ph * 1.3) + .12 * FMath::Sin(Z * 4.1 + Ph)));
				P.Add(S47Three::ToUE(FVector(X - Out * In, Top + (Z < RampZ0 ? -.01 : .016), Z)));
				P.Add(S47Three::ToUE(FVector(X + Out * Wd * .42, Top - H * (.26 + .06 * FMath::Sin(Z * 3.1 + Ph)), Z)));
				P.Add(S47Three::ToUE(FVector(X + Out * Wd, GroundY - .05, Z)));
				if (I > 0)
				{
					const uint32 A = First + (I - 1) * 3, B = First + I * 3;
					for (uint32 K = 0; K < 2; ++K) Idx.Append({ A + K, A + K + 1, B + K, A + K + 1, B + K + 1, B + K });
				}
			}
		}
		// smooth normals, every face turned up
		TArray<FVector> Nm; Nm.SetNumZeroed(P.Num());
		for (int32 T3 = 0; T3 + 2 < Idx.Num(); T3 += 3)
		{
			FVector Face = FVector::CrossProduct(P[Idx[T3 + 1]] - P[Idx[T3]], P[Idx[T3 + 2]] - P[Idx[T3]]);
			// (the engine draws a triangle whose (B - A) x (C - A) points away from its normal)
			if (Face.Z > 0) { Swap(Idx[T3 + 1], Idx[T3 + 2]); Face = -Face; }
			for (int32 K = 0; K < 3; ++K) Nm[Idx[T3 + K]] -= Face;
		}
		UStaticMesh* Mesh = NewObject<UStaticMesh>(W, NAME_None, RF_Transient);
		Mesh->bAllowCPUAccess = true; Mesh->NeverStream = true; Mesh->bSupportRayTracing = true;
		FStaticMaterial Slot(Material); Slot.UVChannelData = FMeshUVChannelInfo(360.f); Mesh->GetStaticMaterials().Add(Slot);
		auto Data = MakeUnique<FStaticMeshRenderData>(); Data->AllocateLODResources(1);
		Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1; Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
		auto& L = Data->LODResources[0];
		L.VertexBuffers.PositionVertexBuffer.Init(P.Num(), true);
		auto& TB = L.VertexBuffers.StaticMeshVertexBuffer; TB.SetUseFullPrecisionUVs(true); TB.Init(P.Num(), 1, true);
		FBox Bounds(ForceInit);
		for (int32 I = 0; I < P.Num(); ++I)
		{
			Bounds += P[I];
			const FVector N = Nm[I].GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
			const FVector TX = (FVector::XAxisVector - N * N.X).GetSafeNormal(UE_SMALL_NUMBER, FVector::YAxisVector), TY = FVector::CrossProduct(N, TX);
			L.VertexBuffers.PositionVertexBuffer.VertexPosition(I) = FVector3f(P[I]);
			TB.SetVertexTangents(I, FVector3f(TX), FVector3f(TY), FVector3f(N));
			TB.SetVertexUV(I, 0, FVector2f(float(P[I].X / 360.), float(P[I].Y / 360.)));
		}
		Data->Bounds = FBoxSphereBounds(Bounds);
		FStaticMeshSection Section;
		Section.MaterialIndex = 0; Section.FirstIndex = 0; Section.NumTriangles = Idx.Num() / 3; Section.MinVertexIndex = 0; Section.MaxVertexIndex = P.Num() - 1;
		Section.bEnableCollision = false; Section.bCastShadow = false; L.Sections.Add(Section);
		L.bHasColorVertexData = false; L.bBuffersInlined = true; L.bIsOptionalLOD = false; L.SourceMeshBounds = Data->Bounds; L.MaxDeviation = 0;
		L.IndexBuffer.TrySetAllowCPUAccess(true); L.IndexBuffer.SetIndices(Idx, EIndexBufferStride::Force32Bit);
		bool bRT = true;
#if !WITH_EDITOR
		bRT = IsRayTracingAllowed();
#endif
		if (bRT) Data->InitializeRayTracingRepresentationFromRenderingLODs();
		Mesh->SetRenderData(MoveTemp(Data)); Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds)); Mesh->InitResources();
		return Mesh;
	}
	// Round 10: the bank's surface as a function, so stones can lie on it. Side 0 west, 1 east; Z along the ramp; U from 0 (the lip
	// on the concrete) to 1 (the ground). The same lip, width and fall as round 8's three points, rounded, and with Lump > 0 uneven:
	// lumps a few centimetres high and a hand or two across, none at the lip or at the ground.
	FVector BankPoint(int32 Side, double Z, double U, double Lump)
	{
		const double X = Side == 0 ? RampX0 : RampX1, Out = Side == 0 ? -1. : 1., WMax = Side == 0 ? .6 : 1.7, Ph = Side * 2.7;
		const double North = FMath::Clamp((RampZ0 - Z) / 1.6, 0., 1.);
		const double Top = Z < RampZ0 ? FMath::Lerp(0., GroundY, North * North * (3 - 2 * North)) : RampY(Z);
		const double H = FMath::Max(.0, Top - GroundY);
		const double Rag = .5 + .5 * FMath::Sin(Z * 2.3 + Ph) + .35 * FMath::Sin(Z * 5.3 + Ph * 2.1);
		const double In = Z < RampZ0 ? 0. : FMath::Clamp(.04 + .13 * Rag, .01, .3) * FMath::Clamp(H / .12, 0., 1.);
		const double Wd = FMath::Min(WMax, (.3 + H * 1.8) * (1 + .3 * FMath::Sin(Z * 1.7 + Ph * 1.3) + .12 * FMath::Sin(Z * 4.1 + Ph)));
		U = FMath::Clamp(U, 0., 1.);
		const double Mid = .26 + .06 * FMath::Sin(Z * 3.1 + Ph);
		const double S = FMath::Clamp((U - .42) / .58, 0., 1.);
		const double Fall = U < .42 ? Mid * FMath::Pow(U / .42, 1.3) : Mid + (1 - Mid) * S * S * (3 - 2 * S);
		const double Env = FMath::Pow(FMath::Sin(U * UE_DOUBLE_PI), .7) * FMath::Clamp(H / .15 + .35, 0., 1.);
		const double Noise = .5 * FMath::Sin(Z * 7.3 + U * 9.1 + Ph) + .3 * FMath::Sin(Z * 13.7 - U * 16.3 + Ph * 3.1) + .2 * FMath::Sin(Z * 23.9 + U * 31. + Ph * 5.);
		const double Lat = U <= 0 ? -In : Wd * U * (1 + Lump * .12 * Env * FMath::Sin(Z * 9.7 + U * 5.3 + Ph * 1.7));
		const double Y = Top + (Z < RampZ0 ? -.01 : .016) * (1 - U) - (H + .05) * Fall + Lump * .045 * Env * Noise;
		return FVector(X + Out * Lat, Y, Z);
	}
	// Round 10: the banks with six points a section, a section every 0.2 m. bSoil: for the terrain's own material (its tint in the
	// vertex colours, its gravel share in the second UV's x, as S47RoadEdge's lips have them).
	UStaticMesh* BankMesh2(AS47Web* W, UMaterialInterface* Material, double Lump, bool bSoil)
	{
		if (!W || !Material) return nullptr;
		TArray<FVector> P; TArray<uint32> Idx; TArray<FVector2f> Sed;
		constexpr int32 NP = 6;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double ZA = RampZ0 - 1.6, ZB = RampZ1 + .4, Dz = .2;
			const int32 N = FMath::CeilToInt32((ZB - ZA) / Dz);
			const uint32 First = P.Num();
			for (int32 I = 0; I <= N; ++I)
			{
				const double Z = FMath::Min(ZB, ZA + I * Dz);
				for (int32 K = 0; K < NP; ++K)
				{
					const double U = double(K) / (NP - 1);
					P.Add(S47Three::ToUE(BankPoint(Side, Z, U, Lump)));
					Sed.Add(FVector2f(float(FMath::Clamp(.26 + .12 * FMath::Sin(Z * 3.3 + U * 4.1 + Side), .12, .46)), 0.f));
				}
				if (I > 0)
				{
					const uint32 A = First + (I - 1) * NP, B = First + I * NP;
					for (uint32 K = 0; K + 1 < uint32(NP); ++K) Idx.Append({ A + K, A + K + 1, B + K, A + K + 1, B + K + 1, B + K });
				}
			}
		}
		TArray<FVector> Nm; Nm.SetNumZeroed(P.Num());
		for (int32 T3 = 0; T3 + 2 < Idx.Num(); T3 += 3)
		{
			FVector Face = FVector::CrossProduct(P[Idx[T3 + 1]] - P[Idx[T3]], P[Idx[T3 + 2]] - P[Idx[T3]]);
			// (the engine draws a triangle whose (B - A) x (C - A) points away from its normal)
			if (Face.Z > 0) { Swap(Idx[T3 + 1], Idx[T3 + 2]); Face = -Face; }
			for (int32 K = 0; K < 3; ++K) Nm[Idx[T3 + K]] -= Face;
		}
		UStaticMesh* Mesh = NewObject<UStaticMesh>(W, NAME_None, RF_Transient);
		Mesh->bAllowCPUAccess = true; Mesh->NeverStream = true; Mesh->bSupportRayTracing = true;
		FStaticMaterial Slot(Material); Slot.UVChannelData = FMeshUVChannelInfo(bSoil ? 1.f : 360.f); Mesh->GetStaticMaterials().Add(Slot);
		auto Data = MakeUnique<FStaticMeshRenderData>(); Data->AllocateLODResources(1);
		Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1; Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
		auto& L = Data->LODResources[0];
		L.VertexBuffers.PositionVertexBuffer.Init(P.Num(), true);
		auto& TB = L.VertexBuffers.StaticMeshVertexBuffer; TB.SetUseFullPrecisionUVs(true); TB.Init(P.Num(), 2, true);
		TArray<FColor> Colours; Colours.Reserve(P.Num());
		FBox Bounds(ForceInit);
		for (int32 I = 0; I < P.Num(); ++I)
		{
			Bounds += P[I];
			const FVector N = Nm[I].GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
			const FVector TX = (FVector::XAxisVector - N * N.X).GetSafeNormal(UE_SMALL_NUMBER, FVector::YAxisVector), TY = FVector::CrossProduct(N, TX);
			L.VertexBuffers.PositionVertexBuffer.VertexPosition(I) = FVector3f(P[I]);
			TB.SetVertexTangents(I, FVector3f(TX), FVector3f(TY), FVector3f(N));
			// (the soil's own UVs are metres; the flat colour's as round 8's)
			TB.SetVertexUV(I, 0, bSoil ? FVector2f(float(P[I].X / 100.), float(P[I].Y / 100.)) : FVector2f(float(P[I].X / 360.), float(P[I].Y / 360.)));
			TB.SetVertexUV(I, 1, Sed[I]);
			Colours.Add(FLinearColor(.80f, .79f, .77f, 1.f).ToFColor(false));
		}
		L.VertexBuffers.ColorVertexBuffer.InitFromColorArray(Colours);
		Data->Bounds = FBoxSphereBounds(Bounds);
		FStaticMeshSection Section;
		Section.MaterialIndex = 0; Section.FirstIndex = 0; Section.NumTriangles = Idx.Num() / 3; Section.MinVertexIndex = 0; Section.MaxVertexIndex = P.Num() - 1;
		Section.bEnableCollision = false; Section.bCastShadow = false; L.Sections.Add(Section);
		L.bHasColorVertexData = true; L.bBuffersInlined = true; L.bIsOptionalLOD = false; L.SourceMeshBounds = Data->Bounds; L.MaxDeviation = 0;
		L.IndexBuffer.TrySetAllowCPUAccess(true); L.IndexBuffer.SetIndices(Idx, EIndexBufferStride::Force32Bit);
		bool bRT = true;
#if !WITH_EDITOR
		bRT = IsRayTracingAllowed();
#endif
		if (bRT) Data->InitializeRayTracingRepresentationFromRenderingLODs();
		Mesh->SetRenderData(MoveTemp(Data)); Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds)); Mesh->InitResources();
		return Mesh;
	}
	void BuildBank(AS47Web* W, const FS47SaroHero::FTable& T)
	{
		UMaterialInterface* Lit = Load(TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
		if (!Lit || !W->GetRootComponent()) return;
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Lit, W);
		D->SetScalarParameterValue(TEXT("NativeLighting"), 1); D->SetScalarParameterValue(TEXT("EmissivePower"), 0);
		D->SetScalarParameterValue(TEXT("Metallic"), 0); D->SetScalarParameterValue(TEXT("Specular"), .15f);
		D->SetScalarParameterValue(TEXT("Roughness"), .97f);
		const float Tone = FMath::Clamp(T.RampSoilTone, .2f, 3.f);
		D->SetVectorParameterValue(TEXT("Color"), FLinearColor(.21f * Tone, .135f * Tone, .075f * Tone));
		// round 10: in the terrain's own soil (its scan's relief and grain; Freeform's ground, none elsewhere), its surface uneven
		UMaterialInterface* Soil = T.SoilTex > 0 ? S47FreeformTerrain::GroundMid(W) : nullptr;
		const double Lump = FMath::Clamp(double(T.SoilLump), 0., 3.);
		UMaterialInterface* Skin = Soil ? Soil : D;
		UStaticMesh* Mesh = Soil || Lump > 0 ? BankMesh2(W, Skin, Lump, Soil != nullptr) : BankMesh(W, D);
		if (!Mesh) return;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, TEXT("S47SaroHeroRampSoil"));
		C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetMaterial(0, Skin);
		C->SetupAttachment(W->GetRootComponent()); Quiet(C);
		C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false;
		C->RegisterComponent(); C->SetWorldTransform(FTransform::Identity);
		St.All.Add(C);
		// the yard's own earth over it (the ground's shade decals, deep enough for the bank's height), so it is one with the ground
		int32 Laid = 0;
		UMaterialInstanceDynamic* Over = St.ShadeMid.Get();
		if (Soil && Over) if (UMaterialInterface* Base = Load(DecalPath)) { Over = UMaterialInstanceDynamic::Create(Base, W); St.BankShadeMid = Over; St.ToneKey = -1; }
		if (UMaterialInstanceDynamic* Shade = Over)
		{
			FRandomStream R(271127);
			for (double Z = RampZ0 - 1.; Z <= RampZ1 + .3; Z += 1.3)
			{
				Lay(W, Shade, RampX1 + .8 + R.FRandRange(-.1f, .15f), -.3, Z, 1.05, 60., R.FRandRange(0.f, 360.f));
				Lay(W, Shade, RampX0 - .38, -.3, Z + .5, .62, 60., R.FRandRange(0.f, 360.f));
				Laid += 2;
			}
		}
		// round 10: pebbles and small stones lying in the banks (RouteNature's pebbles, the FAB rock pile small), a third sunk
		if (T.SoilStones > 0)
		{
			auto Usable = [](UStaticMesh* M) -> UStaticMesh*
			{
				if (!M) return nullptr;
				for (const FStaticMaterial& Slot : M->GetStaticMaterials()) if (!Slot.MaterialInterface || !Slot.MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes)) return nullptr;
				return M;
			};
			auto Model = [&](const TCHAR* Path) -> UStaticMesh* { return Usable(FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path))) ? LoadObject<UStaticMesh>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr); };
			UStaticMesh* Kinds[3] = { Model(TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_Pebble_A.SM_RN_Pebble_A")), Model(TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_Pebble_B.SM_RN_Pebble_B")), S47Fab1116::Mesh(S47Fab1116::EMesh::PileRock) };
			UInstancedStaticMeshComponent* Comps[3] = { nullptr, nullptr, nullptr };
			double Wide[3] = { 1, 1, 1 };
			for (int32 K = 0; K < 3; ++K) if (Kinds[K])
			{
				UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(W, FName(*FString::Printf(TEXT("S47SaroHeroBankStones_%d"), K)));
				I->SetMobility(EComponentMobility::Movable); I->SetStaticMesh(Kinds[K]); I->SetupAttachment(W->GetRootComponent()); Quiet(I);
				I->SetCastShadow(K == 2); I->bAffectDistanceFieldLighting = false;
				I->RegisterComponent(); I->SetWorldTransform(FTransform::Identity);
				St.All.Add(I); Comps[K] = I;
				const FVector H = Kinds[K]->GetBounds().BoxExtent;
				Wide[K] = FMath::Max(.02, double(FMath::Max(H.X, H.Y)) * 2 / 100.);
			}
			FRandomStream SR(271186);
			const int32 Want = FMath::RoundToInt32(110 * FMath::Clamp(double(T.SoilStones), 0., 3.));
			for (int32 N = 0; N < Want; ++N)
			{
				const int32 Side = SR.FRand() < .68f ? 1 : 0;
				const double Z = SR.FRandRange(float(RampZ0 - 1.2), float(RampZ1 + .3)), U = SR.FRandRange(.12f, 1.f);
				const float Pick = SR.FRand(), Size = SR.FRand(), Yaw = SR.FRandRange(0.f, 360.f), Tip = SR.FRandRange(-12.f, 12.f);
				// (one in twelve a stone 12 to 24 cm across, the rest pebbles 3 to 11 cm, most of them small)
				const int32 K = Pick < .085f ? 2 : Pick < .55f ? 0 : 1;
				if (!Comps[K]) continue;
				const double Across = K == 2 ? FMath::Lerp(.12, .24, double(Size)) : FMath::Lerp(.03, .11, double(Size * Size));
				const FVector At = BankPoint(Side, Z, U, Lump);
				Comps[K]->AddInstance(FTransform(FRotator(Tip, Yaw, Tip * .6f), S47Three::ToUE(FVector(At.X, At.Y - Across * (K == 2 ? .22 : .3), At.Z)), FVector(Across / Wide[K])), true);
				++St.BankStones;
			}
		}
		UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero ramp soil: banks of earth against the ramp's two sides, %d triangles, %d earth decals over them; round 10: soil scan %d, lumps %.2f, %d stones"), Mesh->GetRenderData()->LODResources[0].GetNumTriangles(), Laid, Soil ? 1 : 0, Lump, St.BankStones);
	}
	// One sloped sheet, its UVs as S47SaroSurfaces::Flat's (one unit per 3.6 m of the world, so the scan runs on from the pad's top).
	UStaticMesh* SlopeMesh(AS47Web* W, UMaterialInterface* Material, double Lift)
	{
		if (!W || !Material) return nullptr;
		UStaticMesh* Mesh = NewObject<UStaticMesh>(W, NAME_None, RF_Transient);
		Mesh->bAllowCPUAccess = true; Mesh->NeverStream = true; Mesh->bSupportRayTracing = true;
		FStaticMaterial Slot(Material); Slot.UVChannelData = FMeshUVChannelInfo(360.f); Mesh->GetStaticMaterials().Add(Slot);
		auto Data = MakeUnique<FStaticMeshRenderData>(); Data->AllocateLODResources(1);
		Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1; Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
		auto& L = Data->LODResources[0];
		const FVector P[4] = { S47Three::ToUE(FVector(RampX0, Lift, RampZ0)), S47Three::ToUE(FVector(RampX1, Lift, RampZ0)),
			S47Three::ToUE(FVector(RampX1, RampLow + Lift, RampZ1)), S47Three::ToUE(FVector(RampX0, RampLow + Lift, RampZ1)) };
		FVector N = FVector::CrossProduct(P[1] - P[0], P[2] - P[0]).GetSafeNormal();
		if (N.Z < 0) N = -N;
		const FVector TX = (FVector::XAxisVector - N * N.X).GetSafeNormal(), TY = FVector::CrossProduct(N, TX);
		L.VertexBuffers.PositionVertexBuffer.Init(4, true);
		auto& TB = L.VertexBuffers.StaticMeshVertexBuffer; TB.SetUseFullPrecisionUVs(true); TB.Init(4, 1, true);
		FBox Bounds(ForceInit);
		for (uint32 I = 0; I < 4; ++I)
		{
			Bounds += P[I];
			L.VertexBuffers.PositionVertexBuffer.VertexPosition(I) = FVector3f(P[I]);
			TB.SetVertexTangents(I, FVector3f(TX), FVector3f(TY), FVector3f(N));
			TB.SetVertexUV(I, 0, FVector2f(float(P[I].X / 360.), float(P[I].Y / 360.)));
		}
		TArray<uint32> Indices;
		const uint32 Tris[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };
		for (const auto& Tri : Tris)
		{
			// (the engine draws a triangle whose (B - A) x (C - A) points away from its normal)
			uint32 A = Tri[0], B = Tri[1], C = Tri[2];
			if (FVector::DotProduct(FVector::CrossProduct(P[B] - P[A], P[C] - P[A]), N) > 0) Swap(B, C);
			Indices.Append({ A, B, C });
		}
		Data->Bounds = FBoxSphereBounds(Bounds);
		FStaticMeshSection Section;
		Section.MaterialIndex = 0; Section.FirstIndex = 0; Section.NumTriangles = 2; Section.MinVertexIndex = 0; Section.MaxVertexIndex = 3;
		Section.bEnableCollision = false; Section.bCastShadow = false; L.Sections.Add(Section);
		L.bHasColorVertexData = false; L.bBuffersInlined = true; L.bIsOptionalLOD = false; L.SourceMeshBounds = Data->Bounds; L.MaxDeviation = 0;
		L.IndexBuffer.TrySetAllowCPUAccess(true); L.IndexBuffer.SetIndices(Indices, EIndexBufferStride::Force32Bit);
		bool bRT = true;
#if !WITH_EDITOR
		bRT = IsRayTracingAllowed();
#endif
		if (bRT) Data->InitializeRayTracingRepresentationFromRenderingLODs();
		Mesh->SetRenderData(MoveTemp(Data)); Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds)); Mesh->InitResources();
		return Mesh;
	}
	void BuildRamp(AS47Web* W, const FS47SaroHero::FTable& T)
	{
		UMaterialInterface* Slab = Load(TEXT("/Game/Licensed/Fab20261126/Surfaces/MI_Fab1126_ConcreteSlab.MI_Fab1126_ConcreteSlab"));
		if (!Slab) { UE_LOG(LogS47SaroHeroDress, Warning, TEXT("S47: SARO hero ramp: the FAB concrete slab is missing, the ramp keeps its flat colour")); return; }
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Slab, W);
		// (the 2 m tile on Flat's 3.6 m UVs, as SARO-BATCHB's pad skin)
		D->SetScalarParameterValue(TEXT("UVScale"), 1.8f);
		UStaticMesh* Mesh = SlopeMesh(W, D, FMath::Clamp(double(T.RampLift), .001, .05));
		if (!Mesh) return;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, TEXT("S47SaroHeroRamp"));
		C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetMaterial(0, D);
		C->SetupAttachment(W->GetRootComponent()); Quiet(C);
		C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false;
		C->RegisterComponent(); C->SetWorldTransform(FTransform::Identity);
		St.All.Add(C); St.Tr.Add(TakeTr(D, true)); St.bRamp = true;
		int32 Tongues = 0;
		if (UMaterialInterface* Base = T.RampDust > 0 ? Load(DecalPath) : nullptr)
		{
			// dust blown over the ramp's sides and foot: large soft patches whose middle lies outside the slab, so that only a ragged
			// bite of each crosses the rim (whole discs on the smooth wet concrete read as lily pads), following the slope
			UMaterialInstanceDynamic* Dust = UMaterialInstanceDynamic::Create(Base, W);
			St.RampDustMid = Dust;
			FRandomStream R(261107);
			for (const FEdgePoint& P : RampEdge(1.5))
			{
				const double Half = R.FRandRange(.8f, 1.4f) * FMath::Clamp(double(T.RampDust), .2, 2.);
				const FVector2D At = P.At + P.Out * Half * R.FRandRange(.25f, .6f) + FVector2D(R.FRandRange(-.3f, .3f), R.FRandRange(-.3f, .3f));
				Lay(W, Dust, At.X, RampY(P.At.Y) - .04, At.Y, Half, 30., R.FRandRange(0.f, 360.f));
				++Tongues;
			}
			St.Dusts += Tongues;
		}
		// round 10: tyre tracks, standing water at the foot, drier patches at the crown. The ramp read as one smooth, even sheet.
		if (UMaterialInterface* Base = T.RampTracks > 0 || T.RampWetPatch > 0 || T.RampDry > 0 ? Load(DecalPath) : nullptr)
		{
			// (Lay's box: its second half size along Three z, its third along x, at yaw 0)
			auto Long = [&](UMaterialInterface* Mat, double X, double Y, double Z, double HalfAcross, double HalfAlong, double Deep, double Yaw)
			{
				UDecalComponent* Dc = Lay(W, Mat, X, Y, Z, HalfAlong, Deep, Yaw);
				Dc->DecalSize = FVector(Deep, HalfAlong * 100., HalfAcross * 100.);
				Dc->MarkRenderStateDirty();
			};
			FRandomStream R(271011);
			if (T.RampTracks > 0)
			{
				UMaterialInstanceDynamic* Track = UMaterialInstanceDynamic::Create(Base, W);
				St.TrackMid = Track;
				// the truck's two wheels (1.56 m apart) from the pad down the ramp and out along the lane, in overlapping lengths,
				// each a little off the last; a second, fainter pair from another day, a hand's width over
				for (int32 Pair = 0; Pair < 2; ++Pair) for (const double Side : { -1., 1. })
				{
					const double X0 = 9.85 + Pair * .34 + Side * .78;
					for (double Z = RampZ0 + .9; Z < 23.5; Z += 2.1)
					{
						if (Pair == 1 && R.FRand() < .45f) continue;
						const double Zm = Z + R.FRandRange(-.3f, .3f), X = X0 + (Zm - RampZ0) * (Pair ? .035 : -.012) + R.FRandRange(-.03f, .03f);
						const bool bOnRamp = Zm < RampZ1;
						// (round 11: wider, each length over the next, so a track is one line from the hero frames)
						const double Mud = FMath::Clamp(double(T.TrackMud), 0., 1.), Along = R.FRandRange(1.2f, 1.9f);
						Long(Track, X, bOnRamp ? RampY(Zm) : RampLow, Zm, (Pair ? .11 : .15) * (1. + .6 * Mud), FMath::Lerp(Along, FMath::Max(Along, 1.7), Mud), bOnRamp ? 40. : 12., Pair ? 2. : -.7);
						++St.Tracks;
					}
				}
			}
			if (T.RampWetPatch > 0)
			{
				UMaterialInstanceDynamic* Puddle = UMaterialInstanceDynamic::Create(Base, W);
				St.PuddleMid = Puddle;
				const struct { double X, Z, Half; } Pools[] = { { 8.0, 16.2, 1.1 }, { 11.4, 16.0, .9 }, { 10.7, 14.9, .7 }, { 12.2, 14.2, .55 }, { 7.5, 14.4, .6 }, { 11.2, 13.2, .45 } }; // (none on the line from the lamp to the night picture's eye, x 9 to 9.7)
				for (const auto& Pl : Pools) { Long(Puddle, Pl.X, RampY(Pl.Z), Pl.Z, Pl.Half * R.FRandRange(.9f, 1.3f), Pl.Half * 1.9, 30., R.FRandRange(-12.f, 12.f)); ++St.Patches; }
			}
			if (T.RampDry > 0)
			{
				UMaterialInstanceDynamic* Dry = UMaterialInstanceDynamic::Create(Base, W);
				St.DryMid = Dry;
				const struct { double X, Z, Half; } Drys[] = { { 8.6, 13.4, 1.1 }, { 11.6, 13.0, .9 }, { 10.6, 14.9, .8 }, { 7.6, 15.5, .6 } };
				for (const auto& Dr : Drys) { Long(Dry, Dr.X, RampY(Dr.Z), Dr.Z, Dr.Half * R.FRandRange(.9f, 1.3f), Dr.Half * 1.7, 30., R.FRandRange(-12.f, 12.f)); ++St.Patches; }
			}
			UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero ramp round 10: %d lengths of tyre track, %d wet and dry patches"), St.Tracks, St.Patches);
		}
		int32 Stains = 0;
		if (T.RampStains > 0)
		{
			// what the wind leaves on the ramp and at its foot (FAB 16 Nov, as SARO-BATCHB lays them on the
			// lot: their size on the ground per metre of length along the texture's width and height). X, Z, yaw, length in metres.
			// (debris only: the oil stains are matte and lay on the wet concrete as pale outlined blobs under the lamp)
			const struct { const TCHAR* Path; double U, V, X, Z, Yaw, Len; } Marks[] = {
				{ TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_RoadDebris.M_Fab1116_Decal_RoadDebris"), 1., 1., 7.7, 15.4, 40, 2.2 },
				{ TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_RoadDebris.M_Fab1116_Decal_RoadDebris"), 1., 1., 12.1, 13.6, 130, 1.6 },
				{ TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_RoadDebris.M_Fab1116_Decal_RoadDebris"), 1., 1., 11.6, 18.6, 250, 2.6 } };
			for (const auto& M : Marks)
			{
				UMaterialInterface* Mat = Load(M.Path);
				const UMaterial* Root = Mat ? Mat->GetMaterial() : nullptr;
				if (!Root || Root->MaterialDomain != MD_DeferredDecal) continue;
				const bool bRampHere = M.Z < RampZ1;
				if (!bRampHere && !S47SaroSurfaces::OnAsphalt(M.X, M.Z)) continue;
				UDecalComponent* Mark = NewObject<UDecalComponent>(W);
				Mark->SetDecalMaterial(Mat);
				Mark->DecalSize = FVector(bRampHere ? 22. : 6., M.U * M.Len * 50., M.V * M.Len * 50.);
				Mark->SetSortOrder(-1); Mark->SetFadeScreenSize(.003f);
				Mark->SetupAttachment(W->GetRootComponent()); Mark->RegisterComponent();
				Mark->SetWorldLocationAndRotation(S47Three::ToUE(FVector(M.X, bRampHere ? RampY(M.Z) : AsphaltY, M.Z)), FRotator(-90., M.Yaw, 0.));
				St.All.Add(Mark); ++Stains;
			}
		}
		FString Under = TEXT("node 385 not found");
		if (const FS47WebNode* N = W->Node(385)) if (const UPrimitiveComponent* P = Cast<UPrimitiveComponent>(N->Comp.Get()))
		{
			const FVector O = S47Three::ToThree(P->Bounds.Origin), E = S47Three::ToThree(P->Bounds.BoxExtent);
			Under = FString::Printf(TEXT("the yard's slab under it (node 385) at %.2f,%.2f,%.2f half %.2f,%.2f,%.2f"), O.X, O.Y, O.Z, FMath::Abs(E.X), FMath::Abs(E.Y), FMath::Abs(E.Z));
		}
		UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero ramp skin built: x %.1f..%.1f, z %.1f..%.1f, %.3f m over the ramp, %d dust tongues, %d stains; %s"), RampX0, RampX1, RampZ0, RampZ1, T.RampLift, Tongues, Stains, *Under);
	}
	// SARO-BATCHB's pad skin (a flat sheet named SaroBatchB..., its own copy of the FAB slab): looked for a few times, as it may be built later
	void SeekPad(AS47Web* W)
	{
		const double Now = W->GetWorld()->GetTimeSeconds();
		if (St.bPadFound || St.PadSeeks >= 8 || Now - St.PadSeekAt < 2) return;
		St.PadSeekAt = Now; ++St.PadSeeks;
		TInlineComponentArray<UStaticMeshComponent*> Comps(W);
		for (UStaticMeshComponent* C : Comps)
		{
			if (!C || !C->IsRegistered() || !C->GetName().StartsWith(TEXT("SaroBatchB")) || C->GetNumMaterials() < 1) continue;
			UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0));
			const UMaterial* Base = D ? D->GetMaterial() : nullptr;
			if (!Base || Base->GetName() != TEXT("M_TR_Surface")) continue;
			const FVector E = C->Bounds.BoxExtent;
			if (E.Z > 3. || E.X < 200. || E.Y < 200.) continue;
			St.Tr.Add(TakeTr(D, false)); St.bPadFound = true; St.TrKey = -1;
			UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero ramp: the pad's skin (%s) takes the wet too"), *C->GetName());
			return;
		}
	}
	void StepRamp(float Wet, const FS47SaroHero::FTable& T)
	{
		const float Key = Wet * 100 + T.RampDark * 3 + T.RampRough * 7 + T.RampPatch * 11 + St.Tr.Num() * 13;
		if (FMath::Abs(Key - St.TrKey) < .002f) return;
		St.TrKey = Key;
		for (const FState::FTrMat& M : St.Tr) SetTr(M, Wet, T);
	}

	// ---- the foreground's pieces ----
	// A box with its UVs in metres on every face (the art bible's surfaces, M_TR_Surface: UV0 in metres), its middle at the origin;
	// half sizes in centimetres. Built as S47SaroSurfaces builds the paving. (The engine's cube has one 0..1 square a face: a scan
	// on a 1.8 m by 12 cm face of it is stretched fifteen times.)
	UStaticMesh* MetreBox(AS47Web* W, UMaterialInterface* Material, const FVector& Half)
	{
		if (!W || !Material) return nullptr;
		UStaticMesh* Mesh = NewObject<UStaticMesh>(W, NAME_None, RF_Transient);
		Mesh->bAllowCPUAccess = true; Mesh->NeverStream = true; Mesh->bSupportRayTracing = true;
		FStaticMaterial Slot(Material); Slot.UVChannelData = FMeshUVChannelInfo(100.f); Mesh->GetStaticMaterials().Add(Slot);
		auto Data = MakeUnique<FStaticMeshRenderData>(); Data->AllocateLODResources(1);
		Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1; Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
		auto& L = Data->LODResources[0];
		constexpr uint32 Count = 24;
		L.VertexBuffers.PositionVertexBuffer.Init(Count, true);
		auto& TB = L.VertexBuffers.StaticMeshVertexBuffer; TB.SetUseFullPrecisionUVs(true); TB.Init(Count, 1, true);
		TArray<uint32> Indices; Indices.Reserve(36);
		// each face: its normal, and the two axes its UVs run along
		const FVector Faces[6][3] = { { FVector(0, 0, 1), FVector(1, 0, 0), FVector(0, 1, 0) }, { FVector(0, 0, -1), FVector(1, 0, 0), FVector(0, 1, 0) },
			{ FVector(0, 1, 0), FVector(1, 0, 0), FVector(0, 0, 1) }, { FVector(0, -1, 0), FVector(1, 0, 0), FVector(0, 0, 1) },
			{ FVector(1, 0, 0), FVector(0, 1, 0), FVector(0, 0, 1) }, { FVector(-1, 0, 0), FVector(0, 1, 0), FVector(0, 0, 1) } };
		for (uint32 F = 0; F < 6; ++F)
		{
			const FVector N = Faces[F][0], U = Faces[F][1], V = Faces[F][2];
			FVector P[4];
			for (uint32 K = 0; K < 4; ++K)
			{
				const double Su = (K == 1 || K == 2) ? 1 : -1, Sv = K >= 2 ? 1 : -1;
				P[K] = (N + U * Su + V * Sv) * Half;
				const uint32 I = F * 4 + K;
				L.VertexBuffers.PositionVertexBuffer.VertexPosition(I) = FVector3f(P[K]);
				TB.SetVertexTangents(I, FVector3f(U), FVector3f(V), FVector3f(N));
				// (metres along the face; each face from its own place in the scan, so the top and the sides differ)
				TB.SetVertexUV(I, 0, FVector2f(float(FVector::DotProduct(P[K], U) / 100. + F * .37), float(FVector::DotProduct(P[K], V) / 100. + F * .23)));
			}
			// the engine draws a triangle whose (B - A) x (C - A) points away from its normal
			const uint32 Tris[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };
			for (const auto& Tri : Tris)
			{
				uint32 A = Tri[0], B = Tri[1], C = Tri[2];
				if (FVector::DotProduct(FVector::CrossProduct(P[B] - P[A], P[C] - P[A]), N) > 0) Swap(B, C);
				Indices.Append({ F * 4 + A, F * 4 + B, F * 4 + C });
			}
		}
		const FBox Bounds(-Half, Half);
		Data->Bounds = FBoxSphereBounds(Bounds);
		FStaticMeshSection Section;
		Section.MaterialIndex = 0; Section.FirstIndex = 0; Section.NumTriangles = 12; Section.MinVertexIndex = 0; Section.MaxVertexIndex = Count - 1;
		Section.bEnableCollision = false; Section.bCastShadow = true; L.Sections.Add(Section);
		L.bHasColorVertexData = false; L.bBuffersInlined = true; L.bIsOptionalLOD = false; L.SourceMeshBounds = Data->Bounds; L.MaxDeviation = 0;
		L.IndexBuffer.TrySetAllowCPUAccess(true); L.IndexBuffer.SetIndices(Indices, EIndexBufferStride::Force32Bit);
		bool bRT = true;
#if !WITH_EDITOR
		bRT = IsRayTracingAllowed();
#endif
		if (bRT) Data->InitializeRayTracingRepresentationFromRenderingLODs();
		Mesh->SetRenderData(MoveTemp(Data)); Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds)); Mesh->InitResources();
		return Mesh;
	}
	void BuildPieces(AS47Web* W, const FS47SaroHero::FTable& T)
	{
		USceneComponent* Root = W->GetRootComponent();
		// stones along the asphalt's edge and a few in the hero frames' foreground (Tom's Megascans rock pile and cluster rock, FAB-1116)
		UStaticMesh* Pile = S47Fab1116::Mesh(S47Fab1116::EMesh::PileRock);
		UStaticMesh* Cluster = S47Fab1116::Mesh(S47Fab1116::EMesh::ClusterRock);
		auto Instances = [&](const TCHAR* Name, UStaticMesh* Mesh) -> UInstancedStaticMeshComponent*
		{
			if (!Mesh) return nullptr;
			UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(W, FName(Name));
			C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetupAttachment(Root); Quiet(C);
			C->SetCastShadow(true); C->bAffectDistanceFieldLighting = false;
			C->RegisterComponent(); C->SetWorldTransform(FTransform::Identity);
			St.All.Add(C);
			return C;
		};
		UInstancedStaticMeshComponent* Piles = Instances(TEXT("S47SaroHeroStones"), Pile);
		UInstancedStaticMeshComponent* Clusters = Instances(TEXT("S47SaroHeroRocks"), Cluster);
		FRandomStream R(8611);
		auto Stone = [&](UInstancedStaticMeshComponent* C, double X, double Z, double Scale, double Sink)
		{
			if (!C) return;
			const FVector Half = C->GetStaticMesh()->GetBounds().BoxExtent;
			// (sunk a part of its height into the ground: nothing stands on the ground as on a table)
			C->AddInstance(FTransform(FRotator(0., R.FRandRange(0.f, 360.f), 0.), S47Three::ToUE(FVector(X, GroundY, Z)) - FVector(0, 0, Half.Z * 2 * Scale * Sink), FVector(Scale)), true);
			++St.Stones;
		};
		if (Piles)
		{
			const double Wide = FMath::Max(1., double(Pile->GetBounds().BoxExtent.GetMax()) * 2 / 100.);   // metres across at scale 1
			TArray<FEdgePoint> StoneAt = EdgePoints(1.6);
			// (round 7: along the ramp's sides and foot too, from 30 cm outside the slab's rim)
			if (T.Ramp > 0 && T.RampDust > 0) for (FEdgePoint P : RampEdge(.8)) { P.At += P.Out * .3; StoneAt.Add(P); }
			for (const FEdgePoint& P : StoneAt)
			{
				if (R.FRand() > FMath::Clamp(T.EdgeStones, 0.f, 1.f)) continue;
				const FVector2D At = P.At + P.Out * R.FRandRange(.1f, .9f);
				if (!OnGround(At.X, At.Y, .2)) continue;
				// a scatter of small stones, .2 to .5 m across
				Stone(Piles, At.X, At.Y, R.FRandRange(.2f, .5f) / Wide, .35);
			}
		}
		// dry grass in tufts where the dust meets the tar (RouteNature's own, licensed; none without the pack): the edge's line broken upward too
		{
			const TCHAR* GrassPath = TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryGrass_A.SM_RN_DryGrass_A");
			UStaticMesh* Grass = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(GrassPath))) ? LoadObject<UStaticMesh>(nullptr, GrassPath, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
			if (UInstancedStaticMeshComponent* Tufts = Instances(TEXT("S47SaroHeroTufts"), Grass))
			{
				Tufts->SetCastShadow(false);
				const FVector Half = Grass->GetBounds().BoxExtent;
				const double Wide = FMath::Max(.1, double(FMath::Max(Half.X, Half.Y)) * 2 / 100.);
				FRandomStream G(1986);
				TArray<FEdgePoint> TuftAt = EdgePoints(1.3);
				if (T.Ramp > 0 && T.RampDust > 0) for (FEdgePoint P : RampEdge(.7)) { P.At += P.Out * .25; TuftAt.Add(P); }
				for (const FEdgePoint& P : TuftAt)
				{
					if (G.FRand() > FMath::Clamp(T.EdgeStones * .8f, 0.f, 1.f)) continue;
					const FVector2D At = P.At + P.Out * G.FRandRange(.15f, 1.3f) + FVector2D(G.FRandRange(-.3f, .3f), G.FRandRange(-.3f, .3f));
					if (!OnGround(At.X, At.Y, .15)) continue;
					Tufts->AddInstance(FTransform(FRotator(0., G.FRandRange(0.f, 360.f), 0.), S47Three::ToUE(FVector(At.X, GroundY - .01, At.Y)), FVector(G.FRandRange(.45f, .85f) / Wide)), true);
					++St.Pieces;
				}
			}
		}
		if (T.Props > 0)
		{
			// the dusk frame's foreground (the eye at 41, 28 looking west along the lot's south edge) and the night frame's (9.5, 22 looking north)
			const struct { double X, Z, Size; bool bCluster; } Rocks[] = { { 35.6, 28.9, .45, true }, { 33.9, 29.6, .5, false }, { 30.2, 28.2, .4, false }, { 27.5, 29.4, .4, true },
				{ 6.6, 19.6, .4, true }, { 13.6, 19.4, .4, false }, { 14.4, 20.3, .35, true },
					// (round 7: against the ramp's east side, so its ruled edge is not all that is seen of it)
					{ 13.55, 13.3, .5, true }, { 13.7, 14.9, .38, false }, { 13.5, 16.2, .45, true }, { 13.9, 17.1, .3, false } };
			for (const auto& K : Rocks)
			{
				UInstancedStaticMeshComponent* C = K.bCluster ? Clusters : Piles;
				if (!C || !OnGround(K.X, K.Z, .1)) continue;
				const double Wide = FMath::Max(.3, double(C->GetStaticMesh()->GetBounds().BoxExtent.GetMax()) * 2 / 100.);
				Stone(C, K.X, K.Z, K.Size / Wide, K.bCluster ? .22 : .3);
			}
			// dry plants at the lot's edge (RouteNature's dry scrub, licensed, and none without the pack). A negative scale: metres across.
			const struct { const TCHAR* Path; double X, Z, Scale; } Plants[] = {
				{ TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryScrub_A.SM_RN_DryScrub_A"), 34.8, 29.9, -1.4 }, { TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryScrub_A.SM_RN_DryScrub_A"), 31.6, 29.1, -1.1 },
				{ TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryScrub_A.SM_RN_DryScrub_A"), 28.6, 30.4, -1.0 }, { TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryScrub_A.SM_RN_DryScrub_A"), 5.2, 19.9, -.8 },
				{ TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryScrub_A.SM_RN_DryScrub_A"), 14.9, 19.6, -.9 } };
			for (const auto& P : Plants)
			{
				if (!OnGround(P.X, P.Z, .1) || !FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(P.Path)))) continue;
				UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, P.Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
				if (!Mesh) continue;
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
				C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetupAttachment(Root); Quiet(C);
				C->bAffectDistanceFieldLighting = false;
				C->RegisterComponent();
				const FVector PlantHalf = Mesh->GetBounds().BoxExtent;
				const double Scale = P.Scale > 0 ? P.Scale : -P.Scale / FMath::Max(.1, double(FMath::Max(PlantHalf.X, PlantHalf.Y)) * 2 / 100.);
				C->SetWorldTransform(FTransform(FRotator(0., R.FRandRange(0.f, 360.f), 0.), S47Three::ToUE(FVector(P.X, GroundY - .02, P.Z)), FVector(Scale)));
				St.All.Add(C); ++St.Pieces;
			}
			// round 7: large shrubs, for the frames' foreground and a silhouette against the lit ground (DesertPlants: ours, in Git and
			// always cooked). The dusk frame's eye is at 41, 28 looking west-north-west: the bare ground is its left half. The night
			// frame's is at 9.5, 22 looking north up the ramp: the ground either side of the ramp's foot. Size: metres across.
			if (T.Shrubs > 0)
			{
				const struct { const TCHAR* Name; double X, Z, Across, Sink; } Shrubs[] = {
					{ TEXT("SM_DP_Creosote_A"), 35.2, 28.9, 2.0, .03 }, { TEXT("SM_DP_Mesquite_B"), 31.0, 28.1, 1.7, .03 }, { TEXT("SM_DP_Yucca_A"), 33.2, 31.2, 1.1, .02 },
					{ TEXT("SM_DP_Mesquite_A"), 24.6, 29.2, 2.6, .04 }, { TEXT("SM_DP_Creosote_B"), 27.4, 32.6, 2.0, .03 }, { TEXT("SM_DP_Creosote_C"), 19.5, 30.5, 2.2, .03 },
					{ TEXT("SM_DP_Yucca_DryStalk"), 37.6, 31.6, .9, .02 }, { TEXT("SM_DP_Creosote_A"), 14.0, 33.0, 2.4, .03 },
					{ TEXT("SM_DP_Creosote_C"), 4.3, 18.9, 1.5, .03 }, { TEXT("SM_DP_Mesquite_B"), 15.1, 15.3, 1.4, .03 }, { TEXT("SM_DP_Yucca_B"), 3.2, 20.9, .9, .02 },
					{ TEXT("SM_DP_Yucca_DryStalk"), 14.3, 13.4, .8, .02 }, { TEXT("SM_DP_Creosote_B"), 16.6, 16.9, 1.2, .03 } };
				FRandomStream SR(1126);
				for (const auto& P : Shrubs)
				{
					const FString Path = FString::Printf(TEXT("/Game/DesertPlants/%s.%s"), P.Name, P.Name);
					const float Yaw = SR.FRandRange(0.f, 360.f);
					if (!OnGround(P.X, P.Z, .3) || !FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path))) { UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero dress: no %s at %.1f, %.1f (not bare ground there, or the model is missing)"), P.Name, P.X, P.Z); continue; }
					UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
					if (!Mesh) continue;
					UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
					C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetupAttachment(Root); Quiet(C);
					C->bAffectDistanceFieldLighting = false;
					C->RegisterComponent();
					const FBoxSphereBounds MB = Mesh->GetBounds();
					const double Scale = P.Across * FMath::Clamp(double(T.Shrubs), .3, 2.) / FMath::Max(.1, double(FMath::Max(MB.BoxExtent.X, MB.BoxExtent.Y)) * 2 / 100.);
					// (its lowest point a little into the ground, wherever the model's own origin is)
					const double Low = (MB.Origin.Z - MB.BoxExtent.Z) * Scale / 100.;
					C->SetWorldTransform(FTransform(FRotator(0., Yaw, 0.), S47Three::ToUE(FVector(P.X, GroundY - Low - P.Sink * 2 * MB.BoxExtent.Z * Scale / 100., P.Z)), FVector(Scale)));
					if (T.ShrubShade != 1.f) for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot) if (UMaterialInterface* Was = C->GetMaterial(Slot))
					{
						UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Was, C);
						D->SetScalarParameterValue(TEXT("Shade"), FMath::Clamp(T.ShrubShade, .1f, 2.f));
						C->SetMaterial(Slot, D);
					}
					St.All.Add(C); ++St.Shrubs;
				}
			}
			// round 7: earth banked against the ramp. Its west side meets the concrete walk; the east side and the foot's corners
			// stood on the ground as a ruled slab. Long, Wide, High in metres; the bank's top a little under the ramp's own edge there.
			if (UStaticMesh* Mound = T.Ramp > 0 && T.RampBank > 0 ? S47Fab1116::Mesh(S47Fab1116::EMesh::Mound) : nullptr)
			{
				const struct { double X, Z, Yaw, Long, Wide, High; } Banks[] = {
					{ 13.55, 13.3, 86, 2.4, 1.5, .50 }, { 13.6, 15.0, 97, 2.2, 1.4, .32 }, { 13.45, 16.5, 80, 1.8, 1.2, .16 },
					{ 13.0, 17.3, 20, 1.6, 1.1, .12 }, { 6.5, 17.5, 165, 1.5, 1.0, .10 } };
				const FBoxSphereBounds MB = Mound->GetBounds();
				int32 BankCount = 0;
				for (const auto& B : Banks)
				{
					if (!OnGround(B.X, B.Z, 0)) continue;
					UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
					C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mound); C->SetupAttachment(Root); Quiet(C);
					C->bAffectDistanceFieldLighting = false;
					C->RegisterComponent();
					const double K = FMath::Clamp(double(T.RampBank), .3, 2.);
					// (the model pressed to the bank's size; a third of its height under the ground)
					const FVector Scale(B.Long * K * 50. / FMath::Max(1., double(MB.BoxExtent.X)), B.Wide * K * 50. / FMath::Max(1., double(MB.BoxExtent.Y)), B.High * 1.5 * 50. / FMath::Max(1., double(MB.BoxExtent.Z)));
					const double Low = (MB.Origin.Z - MB.BoxExtent.Z) * Scale.Z / 100.;
					C->SetWorldTransform(FTransform(FRotator(0., B.Yaw, 0.), S47Three::ToUE(FVector(B.X, GroundY - Low - B.High * .5, B.Z)), Scale));
					St.All.Add(C); ++St.Pieces; ++BankCount;
				}
				UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero dress: %d banks of earth against the ramp (the mound is %.1f by %.1f by %.1f m)"), BankCount, MB.BoxExtent.X / 50., MB.BoxExtent.Y / 50., MB.BoxExtent.Z / 50.);
			}
			// round 7: grit. The ochre patches lay the ground's colour flat, and the frames' lower third was empty: pebbles, small
			// stones and dry grass strewn over the bare ground the two frames see (the dusk frame's left half, either side of the ramp).
			if (T.Grit > 0)
			{
				const FRect Fields[] = { { 19, 41, 23.4, 37 }, { -1, 6.4, 12.6, 23 }, { 13.3, 20, 12.6, 21 } };
				const double Per[] = { .55, .9, .9 };   // pebbles a square metre
				// (a model whose materials may be drawn as instances: a packaged game falls back to the grey default material otherwise)
				auto Model = [](const TCHAR* Path) -> UStaticMesh*
				{
					UStaticMesh* M = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path))) ? LoadObject<UStaticMesh>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
					if (!M) return nullptr;
					for (const FStaticMaterial& Slot : M->GetStaticMaterials()) if (!Slot.MaterialInterface || !Slot.MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes)) return nullptr;
					return M;
				};
				UStaticMesh* PebA = Model(TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_Pebble_A.SM_RN_Pebble_A"));
				UStaticMesh* PebB = Model(TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_Pebble_B.SM_RN_Pebble_B"));
				UStaticMesh* GrassM = Model(TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryGrass_A.SM_RN_DryGrass_A"));
				UInstancedStaticMeshComponent* Kinds[3] = { Instances(TEXT("S47SaroHeroGritA"), PebA), Instances(TEXT("S47SaroHeroGritB"), PebB), Instances(TEXT("S47SaroHeroGritGrass"), GrassM) };
				double Wide[3] = { 1, 1, 1 };
				for (int32 K = 0; K < 3; ++K) if (Kinds[K])
				{
					Kinds[K]->SetCastShadow(false);
					const FVector H = Kinds[K]->GetStaticMesh()->GetBounds().BoxExtent;
					Wide[K] = FMath::Max(.02, double(FMath::Max(H.X, H.Y)) * 2 / 100.);
				}
				FRandomStream GR(4786);
				int32 Grit = 0;
				for (int32 F = 0; F < UE_ARRAY_COUNT(Fields); ++F)
				{
					const FRect& B = Fields[F];
					const int32 Want = FMath::RoundToInt32((B.X1 - B.X0) * (B.Z1 - B.Z0) * Per[F] * FMath::Clamp(double(T.Grit), 0., 3.));
					for (int32 N = 0; N < Want; ++N)
					{
						const double X = GR.FRandRange(float(B.X0), float(B.X1)), Z = GR.FRandRange(float(B.Z0), float(B.Z1));
						const float Pick = GR.FRand(), Size = GR.FRand(), Yaw = GR.FRandRange(0.f, 360.f);
						if (!OnGround(X, Z, .25)) continue;
						// (one in seven a tuft of dry grass, the rest pebbles 4 to 11 cm across, a third sunk, most of them small: at 22 cm the pale ones lay on the ground as pasted lumps)
						const int32 K = Pick < .14f ? 2 : Pick < .57f ? 0 : 1;
						if (!Kinds[K]) continue;
						const double Across = K == 2 ? FMath::Lerp(.35, .8, double(Size)) : FMath::Lerp(.035, .11, double(Size * Size));
						Kinds[K]->AddInstance(FTransform(FRotator(0., Yaw, 0.), S47Three::ToUE(FVector(X, GroundY - (K == 2 ? .01 : Across * .3), Z)), FVector(Across / Wide[K])), true);
						++Grit;
					}
				}
				St.Pieces += Grit;
				UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero dress: %d pebbles and tufts strewn over the frames' bare ground"), Grit);
			}
			// round 7: the roof line (the walls' own tops, ArtSource/Lived/saro/build_saro.py: the annex's parapet at 3.2, the photo lab's
			// at 3.0). Models already on the east wing's roof and the town's, at their own size.
			if (T.Roof > 0)
			{
				const struct { const TCHAR* Path; double X, Y, Z, Yaw; } Units[] = {
					{ TEXT("/Game/EastWing/Props/Extras/SM_EW_SwampCooler.SM_EW_SwampCooler"), -3.6, 3.2, 8.7, 90 },
					{ TEXT("/Game/OvergrownFactoryENV/Meshes/Props/SM_AC_Unit_A_01.SM_AC_Unit_A_01"), 16.3, 3.0, -1.4, 0 } };
				for (const auto& U : Units)
				{
					if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(U.Path)))) continue;
					UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, U.Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
					if (!Mesh) continue;
					UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
					C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetupAttachment(Root); Quiet(C);
					C->bAffectDistanceFieldLighting = false;
					C->RegisterComponent();
					// (its lowest point on the roof, 12 cm under the parapet's top)
					const FBoxSphereBounds MB = Mesh->GetBounds();
					C->SetWorldTransform(FTransform(FRotator(0., U.Yaw, 0.), S47Three::ToUE(FVector(U.X, U.Y - .12 - (MB.Origin.Z - MB.BoxExtent.Z) / 100., U.Z))));
					St.All.Add(C); ++St.Pieces;
					UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero dress roof unit %s at %.1f, %.1f, %.1f (%.2f by %.2f by %.2f m)"), *Mesh->GetName(), U.X, U.Y, U.Z, MB.BoxExtent.X / 50., MB.BoxExtent.Y / 50., MB.BoxExtent.Z / 50.);
				}
			}
			// wheel stops on the lot's south row (concrete, as S47SaroArrival's by the entrance: 1.8 m long, 12 cm high), none quite square, one gone
			UMaterialInterface* Concrete = Load(TEXT("/Game/Licensed/Fab20261126/Surfaces/MI_Fab1126_ConcreteSlab.MI_Fab1126_ConcreteSlab"));
			if (!Concrete) Concrete = Load(TEXT("/Game/CalicheStreet/Ground/Materials/M_CS_WornConcrete.M_CS_WornConcrete"));
			// (X, how far inside the south edge found under it, yaw)
			const struct { double X, In, Yaw; } Stops[] = { { 36.4, .8, 1 }, { 33.4, .7, -3 }, { 30.4, .9, 5 }, { 24.4, .75, -2 } };
			int32 StopCount = 0;
			// (one mesh for all of them, 1.8 m long, 18 cm across, 12 cm high, its UVs in metres)
			UStaticMesh* StopMesh = MetreBox(W, Concrete, FVector(90., 9., 6.));
			if (StopMesh) for (const auto& S : Stops)
			{
				// the asphalt's south edge at this x (the first asphalt from the south, both ends of the stop on it)
				double Edge = -1;
				for (double Z = 34; Z > 14; Z -= .05) if (S47SaroSurfaces::OnAsphalt(S.X - 1., Z) && S47SaroSurfaces::OnAsphalt(S.X + 1., Z) && S47SaroSurfaces::OnAsphalt(S.X, Z)) { Edge = Z; break; }
				if (Edge < 0 || !S47SaroSurfaces::OnAsphalt(S.X, Edge - S.In - .3)) continue;
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
				C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(StopMesh); C->SetMaterial(0, Concrete); C->SetupAttachment(Root); Quiet(C);
				C->bAffectDistanceFieldLighting = false;
				C->RegisterComponent();
				// (Three x along the stop, z across)
				C->SetWorldTransform(FTransform(FRotator(0., S.Yaw, 0.), S47Three::ToUE(FVector(S.X, AsphaltY + .055, Edge - S.In))));
				St.All.Add(C); ++St.Pieces; ++StopCount;
				UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero dress wheel stop at x %.1f, z %.2f (the lot's south edge at %.2f)"), S.X, Edge - S.In, Edge);
			}
			UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero dress: %d wheel stops on the lot's south row"), StopCount);
		}
		// round 11: the night frame's foreground (the eye at 9.5, 22 looking north-north-west: it sees the bare ground west of x 6.4
		// from z 19 north, the ground east of x 13.3 from z 16 north, and between them the lane's tar). Cholla, yucca and mesquite on
		// the bare ground, dry scrub blown onto the tar and tufts in its edge: dark shapes against the lit ramp. Across: metres.
		if (T.Fore > 0)
		{
			const double Size = FMath::Clamp(double(T.Fore), .3, 2.);
			const struct { const TCHAR* Path; double X, Z, Across; bool bTar; } Fores[] = {
				{ TEXT("/Game/DesertPlants/SM_DP_Yucca_Bloom.SM_DP_Yucca_Bloom"), 3.7, 16.7, 1.1, false }, { TEXT("/Game/DesertPlants/SM_DP_Cholla_A.SM_DP_Cholla_A"), 5.5, 17.7, .8, false },
				{ TEXT("/Game/DesertPlants/SM_DP_Cholla_B.SM_DP_Cholla_B"), 1.3, 15.5, .9, false }, { TEXT("/Game/DesertPlants/SM_DP_Mesquite_A.SM_DP_Mesquite_A"), -1.2, 17.6, 1.7, false },
				{ TEXT("/Game/DesertPlants/SM_DP_Cholla_A.SM_DP_Cholla_A"), 14.5, 14.3, 1.0, false }, { TEXT("/Game/DesertPlants/SM_DP_Yucca_A.SM_DP_Yucca_A"), 15.7, 12.9, 1.1, false },
				{ TEXT("/Game/DesertPlants/SM_DP_Creosote_A.SM_DP_Creosote_A"), 17.6, 14.1, 1.8, false },
				{ TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryScrub_A.SM_RN_DryScrub_A"), 11.3, 19.2, .75, true }, { TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryScrub_A.SM_RN_DryScrub_A"), 7.7, 18.2, .55, true },
				{ TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryGrass_A.SM_RN_DryGrass_A"), 6.9, 19.3, .55, true }, { TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryGrass_A.SM_RN_DryGrass_A"), 7.2, 20.2, .45, true },
				{ TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryGrass_A.SM_RN_DryGrass_A"), 12.7, 18.3, .5, true }, { TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryGrass_A.SM_RN_DryGrass_A"), 12.9, 19.6, .6, true },
				{ TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryGrass_A.SM_RN_DryGrass_A"), 12.4, 17.4, .4, true }, { TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryGrass_A.SM_RN_DryGrass_A"), 6.0, 18.9, .7, false } };
			FRandomStream FR(1127);
			for (const auto& P : Fores)
			{
				const float Yaw = FR.FRandRange(0.f, 360.f);
				// (on the tar where it is tar, else on bare ground; nothing on a walk, the ramp or the slab)
				const bool bTar = S47SaroSurfaces::OnAsphalt(P.X, P.Z);
				if ((P.bTar && !bTar && !OnGround(P.X, P.Z, .1)) || (!P.bTar && !OnGround(P.X, P.Z, .2)) || !FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(P.Path))))
				{ UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero dress round 11: nothing at %.1f, %.1f (no place for it there, or the model is missing)"), P.X, P.Z); continue; }
				UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, P.Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
				if (!Mesh) continue;
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
				C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetupAttachment(Root); Quiet(C);
				C->bAffectDistanceFieldLighting = false;
				C->RegisterComponent();
				const FBoxSphereBounds MB = Mesh->GetBounds();
				const double Scale = P.Across * Size / FMath::Max(.1, double(FMath::Max(MB.BoxExtent.X, MB.BoxExtent.Y)) * 2 / 100.);
				const double Low = (MB.Origin.Z - MB.BoxExtent.Z) * Scale / 100.;
				C->SetWorldTransform(FTransform(FRotator(0., Yaw, 0.), S47Three::ToUE(FVector(P.X, (bTar ? AsphaltY : GroundY) - Low - .02 * 2 * MB.BoxExtent.Z * Scale / 100., P.Z)), FVector(Scale)));
				if (T.ShrubShade != 1.f && FString(P.Path).StartsWith(TEXT("/Game/DesertPlants/"))) for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot) if (UMaterialInterface* Was = C->GetMaterial(Slot))
				{
					UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Was, C);
					D->SetScalarParameterValue(TEXT("Shade"), FMath::Clamp(T.ShrubShade, .1f, 2.f));
					C->SetMaterial(Slot, D);
				}
				St.All.Add(C); ++St.Fores;
			}
			// the dusk frame's foreground (the eye at 41, 28 looking west: the bare ground south of the lot, x 28 to 40, z 24 to 32): dry
			// grass in tufts and stones a hand to a foot across, thicker than the grit, so the frame's lower third is not one bare plane
			{
				const TCHAR* GrassPath = TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_DryGrass_A.SM_RN_DryGrass_A");
				UStaticMesh* Grass = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(GrassPath))) ? LoadObject<UStaticMesh>(nullptr, GrassPath, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
				UInstancedStaticMeshComponent* Tufts = Instances(TEXT("S47SaroHeroForeTufts"), Grass);
				if (Tufts) Tufts->SetCastShadow(false);
				const double GrassWide = Grass ? FMath::Max(.1, double(FMath::Max(Grass->GetBounds().BoxExtent.X, Grass->GetBounds().BoxExtent.Y)) * 2 / 100.) : 1.;
				const double PileWide = Pile ? FMath::Max(1., double(Pile->GetBounds().BoxExtent.GetMax()) * 2 / 100.) : 1.;
				FRandomStream DR(1128);
				for (int32 N = 0; N < FMath::RoundToInt32(70 * Size); ++N)
				{
					const double X = DR.FRandRange(27.f, 40.5f), Z = DR.FRandRange(24.f, 32.5f);
					const float Pick = DR.FRand(), Big = DR.FRand(), Yaw = DR.FRandRange(0.f, 360.f);
					if (!OnGround(X, Z, .3)) continue;
					if (Pick < .6f) { if (Tufts) { Tufts->AddInstance(FTransform(FRotator(0., Yaw, 0.), S47Three::ToUE(FVector(X, GroundY - .01, Z)), FVector(FMath::Lerp(.45, 1.1, double(Big)) / GrassWide)), true); ++St.Fores; } }
					else if (Piles) { Stone(Piles, X, Z, FMath::Lerp(.12, .38, double(Big * Big)) / PileWide, .35); ++St.Fores; }
				}
			}
			UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero dress round 11: %d plants, scrub, tufts and stones in the two frames' foreground; edge %d crumbs and %d spills, %d lengths of rut"), St.Fores, St.Crumbs, St.Spills, St.Ruts);
		}
	}
}
namespace SSD = S47SaroHeroDressLocal;

void FS47SaroHero::ReturnShellChannel(UStaticMeshComponent* Shell)
{
	ReturnWallMaterials(Shell);
	SSD::St.Channels.RemoveAll([Shell](const SSD::FState::FChannel& Ch)
	{
		if (Ch.Comp.Get() != Shell) return false;
		const auto Now = Shell->LightingChannels;
		if (!Ch.Was.bChannel2 && Now.bChannel2) Shell->SetLightingChannels(Now.bChannel0, Now.bChannel1, false);
		return true;
	});
}

void FS47SaroHero::Dress(AS47Web* W, bool bOn, float Night, float Wet, float LampK, float LampCd, const FVector& EyeThree, const FTable& T)
{
	if (!W) return;
	if (SSD::St.Web.Get() != W) { SSD::St = SSD::FState(); SSD::St.Web = W; }
	const float Shape = T.EdgeSize * 3 + T.EdgeStep * 7 + T.EdgeStones * 11 + T.Props * 13 + (T.Window > 0 ? 17 : 0) + (T.SandShade > 0 || T.EdgeDust > 0 ? 19 : 0)
		+ (T.Ramp > 0 ? 23 : 0) + T.RampLift * 1000 + T.RampDust * 29 + (T.Ochre > 0 ? 31 : 0) + T.Shrubs * 37 + T.ShrubShade * 41 + T.Grit * 43 + T.Roof * 47 + T.RampStains * 53 + T.RampBank * 61 + (T.OchreVary > 0 ? 59 : 0)
		+ (T.AnnexWash > 0 || T.AnnexFill > 0 ? 67 : 0) + T.RampSoil * 71 + T.RampSoilTone * 73
		+ (T.WallStain > 0 ? 79 : 0) + (T.WallFoot > 0 ? 83 : 0) + (T.RampTracks > 0 ? 89 : 0) + (T.RampWetPatch > 0 ? 97 : 0) + (T.RampDry > 0 ? 101 : 0) + (T.SoilTex > 0 ? 103 : 0) + T.SoilLump * 107 + T.SoilStones * 109
		+ T.WallStreak * 113 + T.TrackMud * 127 + (T.LedgeDim > 0 ? 131 : 0) + (T.LowFill > 0 ? 137 : 0) + (T.DuskSky > 0 || T.NightSky > 0 ? 139 : 0) + T.Fore * 149 + T.EdgeBreak * 151
		// (round 32, s47.look.Nature: the ground's patches are laid again when the yard's layout values change; all 0 while off)
		+ S47Nature::SaroYard(TEXT("SaroJit"), 0.f) * 157 + S47Nature::SaroYard(TEXT("SaroRadLo"), 1.f) * 163 + S47Nature::SaroYard(TEXT("SaroRadHi"), 1.f) * 167
		+ S47Nature::SaroYard(TEXT("SaroFollow"), 0.f) * 173 + S47Nature::SaroYard(TEXT("SaroFringe"), 0.f) * 179 + S47Nature::SaroYard(TEXT("SaroSmallB"), 1.f) * 181
		+ S47Nature::SaroYard(TEXT("SaroSmallJit"), 0.f) * 191 + S47Nature::SaroYard(TEXT("SaroTongue"), 0.f) * 193 + S47Nature::SaroYard(TEXT("SaroTongueLong"), 1.f) * 199 + S47Nature::SaroYard(TEXT("SaroTongueThin"), 1.f) * 211 + S47Nature::SaroYard(TEXT("SaroSpillLong"), 1.f) * 223 + S47Nature::SaroYard(TEXT("SaroSpillThin"), 1.f) * 227 + (S47Nature::SaroYard(TEXT("SaroVeil"), 0.f) > 0 ? 197 : 0);
	if (SSD::St.bBuilt && (!bOn || Shape != SSD::St.ShapeKey)) SSD::Destroy();
	if (!bOn) return;
	if (!SSD::St.bBuilt)
	{
		if (!W->GetRootComponent()) return;
		SSD::St.bBuilt = true; SSD::St.ShapeKey = Shape;
		if (T.Window > 0) SSD::BuildWindow(W);
		if (T.SandShade > 0 || T.EdgeDust > 0) SSD::BuildGround(W, T);
		if (T.Ramp > 0) SSD::BuildRamp(W, T);
		if (T.AnnexWash > 0 || T.AnnexFill > 0 || T.LowFill > 0) SSD::BuildAnnex(W);
		if (T.DuskSky > 0 || T.NightSky > 0) SSD::BuildSky(W);
		if (T.Ramp > 0 && T.RampSoil > 0) SSD::BuildBank(W, T);
		if (T.WallStain > 0 || T.WallFoot > 0 || T.LedgeDim > 0) SSD::BuildWallGrime(W, T);
		SSD::BuildPieces(W, T);
		UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero dress built: window %d, decals %d ground shades (%d of them clear of paving) + %d edge dust tongues (drawn by day too), %d stones, %d plants and wheel stops"),
			SSD::St.Pane.IsValid() ? 1 : 0, SSD::St.Shades, SSD::St.ShadesOpen, SSD::St.Dusts, SSD::St.Stones, SSD::St.Pieces);
		UE_LOG(LogS47SaroHeroDress, Display, TEXT("S47: SARO hero dress round 7: ramp skin %d, ochre %.2f with %d small patches along the paving, %d large shrubs"), SSD::St.bRamp ? 1 : 0, T.Ochre, SSD::St.ShadesSmall, SSD::St.Shrubs);
	}
	if (T.Ramp > 0) { SSD::SeekPad(W); SSD::StepRamp(FMath::Clamp(Wet, 0.f, 1.f), T); }
	SSD::StepWindow(Night > .02f ? LampK : 0.f, LampCd, EyeThree, T);
	SSD::StepAnnex(Night > .02f ? LampK : 0.f, LampCd, EyeThree, T);
	SSD::StepSky(FMath::Clamp(Night, 0.f, 1.f), EyeThree, T);
	SSD::StepPaint(W, FMath::Clamp(Night, 0.f, 1.f), T);
	SSD::StepGround(FMath::Clamp(Wet, 0.f, 1.f), FMath::Clamp(Night, 0.f, 1.f), T);
}

#if WITH_EDITOR
// The ordinary owner transition clears stale Web state. Only run the wall-channel pass.
bool S47ReuseShellBounce(AS47Web* Web, UStaticMeshComponent* Shell)
{
 const auto Tracked=[Shell]() { return SSD::St.Channels.ContainsByPredicate(
  [Shell](const SSD::FState::FChannel& Ch) { return Ch.Comp.Get()==Shell; }); };
 if(!Web)return !Tracked()&&!Shell->LightingChannels.bChannel2;
 if(SSD::St.bBuilt||SSD::St.Web.IsValid()||Tracked()||Shell->LightingChannels.bChannel2)return false;
 const FS47SaroHero::FTable Table;
 FS47SaroHero::Dress(Web,false,0.f,0.f,0.f,0.f,FVector::ZeroVector,Table);
 SSD::StepFillChannel(Table);
 return Tracked()&&Shell->LightingChannels.bChannel2&&SSD::St.Channels.Num()==2;
}
#endif
