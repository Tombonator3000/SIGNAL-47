// SARO-LIGHT-20261203: see S47SaroLight.h.
#include "S47SaroLight.h"

#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "HAL/IConsoleManager.h"
#include "UObject/WeakObjectPtrTemplates.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroLight, Log, All);

namespace S47SaroLightLocal
{
	TAutoConsoleVariable<int32> CvOn(TEXT("s47.look.SaroLight"), 1,
		TEXT("SARO-LIGHT-20261203: 1 SARO's lamps as real fixtures on the default preset: soft IES-like cones, a lens-sized source, contact shadows, shadows by budget (key lamps by the doors and paths first), "
			"volumetric shadow and air only on the five key lamps, sodium yard / colour-corrected mercury dish field, a slight variation per lamp, one failing pack; the control room's CRTs light "
			"the desk, the desk lamps a tight pool, darker corners, the field's light through two window panes at night. 0: every one of these lights exactly as before."));
	TAutoConsoleVariable<float> CvVary(TEXT("s47.look.SaroLightVary"), .07f,
		TEXT("SARO-LIGHT: each SARO lamp's brightness differs by up to this share (a hash of its name; its colour a little warmer or cooler with it). 0: all alike."));
	TAutoConsoleVariable<int32> CvFlicker(TEXT("s47.look.SaroLightFlicker"), 1,
		TEXT("SARO-LIGHT: 1 the annex's south wall pack (AnnexSouth) is failing: steady with a faint wobble, every 11 to 17 s a spell of dips (2.5 a second at most; calm flashes: a slow sag). 0: steady."));
	// (0 by default: a new main colour needs Tom's yes, ART_BIBLE; -S47SaroLightShots shoots the dish field at 1 too, for his choice)
	constexpr float DefaultMercury = 0.f;
	TAutoConsoleVariable<float> CvMercury(TEXT("s47.look.SaroLightMercury"), DefaultMercury,
		TEXT("SARO-LIGHT: how far the dish field's six posts go from the feed's orange toward colour-corrected mercury (a green-white, not the alien light's cyan). 0 (default, awaiting Tom's yes): orange as before."));
	TAutoConsoleVariable<int32> CvAirKeyOnly(TEXT("s47.look.SaroLightAirKeyOnly"), 1,
		TEXT("SARO-LIGHT: 1 of SARO's site lamps only the five key lamps are lifted into the air and get S47LampLift's fog pockets (the global fog untouched); 0: every lamp as LampLift chooses."));
	TAutoConsoleVariable<float> CvBounce(TEXT("s47.look.SaroLightBounce"), 1.25f,
		TEXT("SARO-LIGHT: SARO's site lamps' and field posts' bounce (Lumen's indirect from them) times this, over FS47SaroHero's (warm walls and ground from the lit pools; no ambient lift)."));
	TAutoConsoleVariable<float> CvCrt(TEXT("s47.look.SaroLightCrt"), .90f,
		TEXT("SARO-LIGHT: the four CRTs' light on the desk times this (their reach and barn doors as built, the glass's light tilted down onto the desk)."));
	// SARO-LIGHT-CRT-20261203 (the shots: the ceiling and the upper wall went green): a CRT lights the desk and the operator, not the ceiling
	TAutoConsoleVariable<float> CvCrtTilt(TEXT("s47.look.SaroLightCrtTilt"), 12.f,
		TEXT("SARO-LIGHT: degrees the CRTs' light is turned down from the glass's normal (its barn doors as built, so the upper side reaches less: the ceiling out of it). 0: as the glass faces."));
	TAutoConsoleVariable<float> CvCrtWhite(TEXT("s47.look.SaroLightCrtWhite"), .55f,
		TEXT("SARO-LIGHT: the CRTs' light this far from the phosphor's green toward white (what the desk and the face take; the glass itself is unchanged). 0: the phosphor's green."));
	TAutoConsoleVariable<float> CvTubeGain(TEXT("s47.look.SaroLightTubeGain"), 1.f,
		TEXT("SARO-LIGHT: the control room's ceiling tubes' light times this (.9 in the first round read too dark down the right-hand walkway; their louvre keeps the corners darker)."));
	TAutoConsoleVariable<float> CvSpill(TEXT("s47.look.SaroLightSpill"), 6.f,
		TEXT("SARO-LIGHT: lumens of the field's and the yard's light through each of two control-room window panes at night, while those lamps burn. 0: none."));
	// SARO-ENTRANCE-20261203 (the owner's marks at the entrance, 1: a soft ball of light floated half a metre under the canopy's lamp and
	// its cone stood as a cold green-white column though the lens is warm): the canopy's light in its lens's own warm-neutral, no halo
	// sprite under the roof (S47LampLift's wall-lamp halo hung 10 cm down its beam, 55 cm across, under a lens that faces the ground),
	// no fog pocket in its cone (the door, the landing and the ramp's top lit; the air of the night fog only, as its scattering has it)
	TAutoConsoleVariable<int32> CvCanopy(TEXT("s47.look.SaroLightCanopy"), 1,
		TEXT("SARO-LIGHT: 1 the entrance canopy's tube (S47Exterior_FireExit) lights in its lens's warm-neutral colour, with no halo ball under the roof and no fog pocket (the door and the landing lit, not a column of air); 0: as the rest of s47.look.SaroLight has it (green-white, halo, pocket)."));
	const FLinearColor CanopyWarm(1.f, .80f, .58f); // (a warm-white tube, about 3300 K: the lens and the light alike)
	// SARO-ENTRANCE-20261203 (the owner's floating orb, the same pattern on every pack): S47LampLift's wall-lamp halo hung 10 cm down
	// each pack's beam, 55 cm across; with FS47SaroHero's packs turned down their walls it sat under the housing as a ball of light
	// SARO-DOOR-20261203 (the owner on the d-shots: «no haze around the lights?»): 18 cm read as nothing; a soft glare of 40 cm at the
	// lens, the canopy's too (at its lens, not under it)
	TAutoConsoleVariable<float> CvHaloLens(TEXT("s47.look.SaroLightHaloLens"), .40f,
		TEXT("SARO-LIGHT: metres across a SARO wall pack's and the entrance canopy's glare halo (WestSouth, WestNorth, LabDoor, WingWest, WingEast, AnnexSouth, FireExit), drawn at its lens face, not down its beam, its brightness with the lamp; 0: as S47LampLift has it (55 cm, 10 cm down the beam; none on the canopy)."));
	// SARO-DOOR-20261203: with the fog pockets on the key lamps only (s47.look.SaroLightAirKeyOnly) and the night haze taking the lamps'
	// own scattering to .4 of it, the packs had no air round them at all. Each pack and the canopy scatters at least this in the global
	// fog (no pocket, no volumetric shadow beyond the key lamps: a night-air glow, not a column; the fog itself untouched)
	// SARO-HAZE-20261203 (the owner on saro-light-5: «haze around the wall packs barely visible»): 1.2 in the thin night fog read as
	// nothing. 3 gives each pack a soft cone of air glow under and round its lens, brightest at the lens (inverse square), like a sodium
	// pack in light desert haze. It costs nothing: no pocket, no volumetric shadow beyond the key lamps (no shafts, no columns).
	TAutoConsoleVariable<float> CvHaze(TEXT("s47.look.SaroLightHaze"), 3.f,
		TEXT("SARO-LIGHT: the least volumetric scattering of each SARO wall pack and the entrance canopy (the night air's glow round them; the global fog, the pockets and the volumetric shadows as they are); 0: as the lift and the haze give it."));
	// the B-12 comparison vane's reference lamp stood in the air 65 cm before the vane with only a glint: a small hooded lamp on a
	// gooseneck from the vane's top (S47ExteriorLighting builds it)
	// SARO-DOOR-20261203 (the owner: a cold blue-white round spot on the entrance door's upper half, and orange speckles on its lower
	// half): the leaf's export paint (MI_W279) is a 40 % metal at roughness .5, so the canopy tube 78 cm before it shows as a broad
	// specular lobe tinted by the blue-grey base (metal tints its reflection), and the lit landing's reflection in it breaks up in
	// Lumen's reflections as speckles. Painted steel is a dielectric: metalness 0, roughness .7, the same colour.
	TAutoConsoleVariable<int32> CvDoorPaint(TEXT("s47.look.SaroLightDoorPaint"), 1,
		TEXT("SARO-LIGHT: 1 the visitor entrance's leaf is painted steel (metalness 0, roughness .7: the canopy tube lights it as a wash from above, no tinted highlight, no speckled reflection of the lit landing); 0: the export's 40 % metal at roughness .5."));
	// SARO-HAZE-20261203 (the owner: the canopy's 40 cm halo still reads as a ball hanging under the lens): a camera-facing round sprite
	// is a ball from every side. A lens is a flat face: its glare is seen as the lens is, an ellipse flattened by the angle between the
	// eye and the lens's normal (the light's forward), wide along the tube for the canopy, faded out as the eye reaches the lens's plane
	// and none from behind it.
	TAutoConsoleVariable<int32> CvHaloFace(TEXT("s47.look.SaroLightHaloFace"), 1,
		TEXT("SARO-LIGHT: 1 a SARO wall pack's and the canopy's lens halo is a flat glow on the lens face (flattened and dimmed by the view angle to the lens, none from the side or behind; the canopy's wider, as its tube); 0: a round camera-facing sprite (SaroLightHaloLens as it was)."));
	TAutoConsoleVariable<int32> CvB12Fixture(TEXT("s47.look.SaroLightB12Fixture"), 1,
		TEXT("SARO-LIGHT: 1 the B-12 vane's reference lamp has a fixture of its own (a hooded lamp on a gooseneck from the vane's top, its lens lit with the lamp, the glint small inside it); 0: the light in the air with its glint, as before."));
	TAutoConsoleVariable<float> CvPathReach(TEXT("s47.look.SaroLightPathReach"), 60.f,
		TEXT("SARO-LIGHT: metres from the eye within which a path lamp casts shadows (a key lamp keeps the built 110 m; field posts this plus 20)."));

	struct FLamp { const TCHAR* Name; FS47SaroLight::ERole Role; bool bHead; bool bCover; };
	// SARO's site lamps as S47ExteriorLighting builds them (S47Exterior_<Name>); every one at a fixture's lens
	const FLamp Lamps[] = {
		{ TEXT("FireExit"), FS47SaroLight::ERole::Key, false, false },     // the visitor entrance's canopy tube (the main door)
		{ TEXT("WestSouth"), FS47SaroLight::ERole::Key, false, false },    // the west facade's packs either side of the entrance
		{ TEXT("WestNorth"), FS47SaroLight::ERole::Key, false, false },
		{ TEXT("LabDoor"), FS47SaroLight::ERole::Key, false, false },      // the photo lab's door on the yard walk
		{ TEXT("Yard04"), FS47SaroLight::ERole::Key, true, false },        // the lane's head over the truck pad
		// the yard heads between the buildings: the chase and escape cover (spillbare-bygg), shadowed near on Low too
		{ TEXT("Yard01"), FS47SaroLight::ERole::Path, true, true },
		{ TEXT("Yard02"), FS47SaroLight::ERole::Path, true, true },
		{ TEXT("Yard03"), FS47SaroLight::ERole::Path, true, true },
		{ TEXT("AnnexSouth"), FS47SaroLight::ERole::Path, false, false },  // (the failing one)
		{ TEXT("WingWest"), FS47SaroLight::ERole::Path, false, false },
		{ TEXT("WingEast"), FS47SaroLight::ERole::Path, false, false },
		{ TEXT("Highway01"), FS47SaroLight::ERole::Path, true, false }, { TEXT("Highway02"), FS47SaroLight::ERole::Path, true, false },
		{ TEXT("Highway03"), FS47SaroLight::ERole::Path, true, false }, { TEXT("Highway04"), FS47SaroLight::ERole::Path, true, false },
		{ TEXT("Highway05"), FS47SaroLight::ERole::Path, true, false }, { TEXT("Highway06"), FS47SaroLight::ERole::Path, true, false },
		{ TEXT("Highway07"), FS47SaroLight::ERole::Path, true, false }, { TEXT("Highway08"), FS47SaroLight::ERole::Path, true, false },
		{ TEXT("B12Reference"), FS47SaroLight::ERole::Other, false, false },
	};
	const TCHAR* const Failing = TEXT("AnnexSouth");
	constexpr int32 FieldPosts = 6;
	constexpr float CoverReach = 30.f; // (m: a cover head's shadows on Low)
	constexpr float TubeLouvreCm = 14.f;
	// the two window panes (of S47SaroRooms' six, x -4.5 .. 4.5) that carry the night spill
	constexpr int32 SpillPanes[] = { 1, 4 };
	constexpr int32 WindowPanes = 6;
	// colour-corrected mercury: a green-white (ART_BIBLE: tubes about 4000 K with a faint green cast), well clear of the cold alien light
	const FLinearColor Mercury(.78f, 1.f, .80f);
	const FLinearColor SpillTint(1.f, .86f, .62f); // the field's mercury and the yard's sodium mixed, as seen through glass

	const FLamp* Find(const FString& Rest)
	{
		for (const FLamp& L : Lamps) if (Rest.Equals(L.Name)) return &L;
		return nullptr;
	}
	uint32 SeedOf(const FString& S) { return GetTypeHash(S) * 2654435761u + 0x5a17u; }
	float Signed(uint32 Seed) { return float((Seed >> 8) & 0xffff) / 32767.5f - 1.f; }

	// what a light is, worked out from its name once (review 3 Dec: no string work per frame)
	struct FInfo { FS47SaroLight::ERole Role = FS47SaroLight::ERole::None; bool bCover = false, bWall = false, bHighway = false, bFailing = false, bCanopy = false; uint32 Seed = 0; };
	TMap<TWeakObjectPtr<ULightComponent>, FInfo>& Infos() { static TMap<TWeakObjectPtr<ULightComponent>, FInfo> M; return M; }
	FInfo InfoOf(const ULightComponent* L)
	{
		ULightComponent* Key = const_cast<ULightComponent*>(L);
		if (const FInfo* I = Infos().Find(Key)) return *I;
		FInfo I;
		FString Rest = L->GetName();
		if (Rest.RemoveFromStart(TEXT("S47Exterior_")))
			if (const FLamp* Lamp = Find(Rest))
			{
				I.Role = Lamp->Role; I.bCover = Lamp->bCover;
				I.bHighway = Rest.StartsWith(TEXT("Highway"));
				I.bWall = !Lamp->bHead;
				I.bFailing = Rest.Equals(Failing);
				I.bCanopy = Rest.Equals(TEXT("FireExit"));
				I.Seed = SeedOf(Rest);
			}
		return Infos().Add(Key, I);
	}

	// a value this module changes, given back exactly with the switch 0; if its owner wrote it again since, that is the new base
	struct FProp
	{
		float Base = 0, Set = 0; bool bHave = false;
		float Track(float Cur) { if (!bHave || !FMath::IsNearlyEqual(Cur, Set, 1e-3f)) { Base = Cur; bHave = true; } return Base; }
		bool Restore(float Cur) const { return bHave && FMath::IsNearlyEqual(Cur, Set, 1e-3f); }
	};
	struct FKept
	{
		FProp Inner, Source, Soft, Contact, ContactK, Reach, Barn, BarnLen, Width, Height, Outer;
		bool bInvSq = true, bHaveInvSq = false, bEmissive = false, bHaveEmissive = false, bVolShadowArray = true, bHaveVolArray = false;
		TWeakObjectPtr<UStaticMeshComponent> Fixture;
		uint64 Seen = 0;
		// (a CRT's light: its aim and colour as built)
		FQuat RotBase = FQuat::Identity, RotSet = FQuat::Identity; bool bHaveRot = false;
		FLinearColor ColBase = FLinearColor::White, ColSet = FLinearColor::White; bool bHaveCol = false;
	};
	TMap<TWeakObjectPtr<ULightComponent>, FKept>& Kept() { static TMap<TWeakObjectPtr<ULightComponent>, FKept> M; return M; }
	FKept& Keep(ULightComponent* L) { FKept& K = Kept().FindOrAdd(L); K.Seen = GFrameCounter; return K; }

	// writes Want when it differs, notes it; returns whether anything was written
	template <typename FSet> bool Write(FProp& P, float Cur, float Want, FSet&& Setter)
	{
		P.Set = Want;
		if (FMath::IsNearlyEqual(Cur, Want, 1e-3f)) return false;
		Setter(Want); return true;
	}

	// gives back everything this module changed on L (a value its owner wrote since is theirs and stays)
	void GiveBack(ULightComponent* L, FKept& K)
	{
		if (!L) return;
		bool bDirty = false;
		if (USpotLightComponent* S = Cast<USpotLightComponent>(L)) if (K.Inner.Restore(S->InnerConeAngle)) S->SetInnerConeAngle(K.Inner.Base);
		if (USpotLightComponent* S = Cast<USpotLightComponent>(L)) if (K.Outer.Restore(S->OuterConeAngle)) S->SetOuterConeAngle(K.Outer.Base);
		if (UPointLightComponent* P = Cast<UPointLightComponent>(L))
		{
			if (K.Source.Restore(P->SourceRadius)) P->SetSourceRadius(K.Source.Base);
			if (K.Soft.Restore(P->SoftSourceRadius)) P->SetSoftSourceRadius(K.Soft.Base);
			if (K.bHaveInvSq && P->bUseInverseSquaredFalloff != K.bInvSq) { P->bUseInverseSquaredFalloff = K.bInvSq; bDirty = true; }
		}
		if (URectLightComponent* R = Cast<URectLightComponent>(L))
		{
			if (K.Barn.Restore(R->BarnDoorAngle)) R->SetBarnDoorAngle(K.Barn.Base);
			if (K.BarnLen.Restore(R->BarnDoorLength)) R->SetBarnDoorLength(K.BarnLen.Base);
			if (K.Width.Restore(R->SourceWidth)) R->SetSourceWidth(K.Width.Base);
			if (K.Height.Restore(R->SourceHeight)) R->SetSourceHeight(K.Height.Base);
		}
		if (ULocalLightComponent* Lo = Cast<ULocalLightComponent>(L)) if (K.Reach.Restore(Lo->AttenuationRadius)) Lo->SetAttenuationRadius(K.Reach.Base);
		if (K.Contact.Restore(L->ContactShadowLength)) { L->ContactShadowLength = K.Contact.Base; bDirty = true; }
		if (K.ContactK.Restore(L->ContactShadowCastingIntensity)) { L->ContactShadowCastingIntensity = K.ContactK.Base; bDirty = true; }
		if (K.bHaveVolArray && L->bCastVolumetricShadow != K.bVolShadowArray) L->SetCastVolumetricShadow(K.bVolShadowArray);
		if (K.bHaveRot && L->GetComponentQuat().Equals(K.RotSet, 1e-4f)) L->SetWorldRotation(K.RotBase);
		if (K.bHaveCol && L->GetLightColor().Equals(K.ColSet, .004f)) L->SetLightColor(K.ColBase);
		if (bDirty) L->MarkRenderStateDirty();
		if (UStaticMeshComponent* F = K.Fixture.Get(); F && K.bHaveEmissive && F->bEmissiveLightSource != K.bEmissive) { F->bEmissiveLightSource = K.bEmissive; F->MarkRenderStateDirty(); }
		K = FKept();
	}

	uint64 FeedFrame = 0; float FeedNow = 0.f, FeedLast = 0.f;
	int32 Audited = 0, AuditedFixture = 0;
	TSet<TWeakObjectPtr<ULightComponent>>& AuditSeen() { static TSet<TWeakObjectPtr<ULightComponent>> S; return S; }
}
// (SLL, not SSL: S47StationLook.cpp's alias in the same unity file)
namespace SLL = S47SaroLightLocal;

bool FS47SaroLight::On() { return SLL::CvOn.GetValueOnGameThread() != 0; }

FS47SaroLight::ERole FS47SaroLight::RoleOf(const FString& ComponentName)
{
	FString Rest = ComponentName;
	if (!Rest.RemoveFromStart(TEXT("S47Exterior_"))) return ERole::None;
	const SLL::FLamp* L = SLL::Find(Rest);
	return L ? L->Role : ERole::None;
}

FS47SaroLight::ERole FS47SaroLight::RoleOf(const ULightComponent* L) { return L ? SLL::InfoOf(L).Role : ERole::None; }

bool FS47SaroLight::ShadowRule(bool bOn, ERole Role, bool bCover, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM, bool bWas)
{
	if (!bOn || Role == ERole::None) return bOld;
	if (!bOld || !bLit || Shadows <= 0) return false; // (never more shadows than as built)
	if (Role == ERole::Key) return true; // (as built: within 110 m, dropped past 130 m)
	const float Reach = Detail >= 1 ? FMath::Clamp(SLL::CvPathReach.GetValueOnAnyThread(), 10.f, 130.f) : SLL::CoverReach;
	const bool bNear = bWas ? DistM < Reach + 10.f : DistM < Reach;
	if (Role == ERole::Path) return (Detail >= 1 || bCover) && bNear;
	return Detail >= 2 && bNear; // Other
}

bool FS47SaroLight::VolumetricRule(bool bOn, ERole Role, bool bOld, bool bStreetHead, int32 Fog)
{
	if (!bOn || Role == ERole::None) return bOld;
	return bOld && Role == ERole::Key && !bStreetHead && Fog > 0;
}

bool FS47SaroLight::ArrayShadowRule(bool bOn, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM, bool bWas)
{
	if (!bOn) return bOld;
	if (!bOld || !bLit || Shadows <= 0 || Detail < 1) return false; // (never more than as built: LightingQuality 0 kept its 37 m rule only)
	const float Reach = FMath::Clamp(SLL::CvPathReach.GetValueOnAnyThread(), 10.f, 130.f) + 20.f;
	return bWas ? DistM < Reach + 10.f : DistM < Reach;
}

float FS47SaroLight::VaryOf(const FString& Name, float Vary)
{
	return 1.f + FMath::Clamp(Vary, 0.f, .3f) * SLL::Signed(SLL::SeedOf(Name));
}

float FS47SaroLight::FlickerAt(double Now, uint32 Seed, bool bCalm)
{
	// steady with a faint ballast wobble; every 11 to 17 s a spell of 1.6 s
	const double Phase = double(Seed % 997) * .013;
	const float Hum = 1.f - .05f * (.5f + .5f * FMath::Sin(float(Now * 2.0 * UE_DOUBLE_PI * .7 + Phase)));
	const double Cycle = 11.0 + 6.0 * double(Seed % 101) / 100.0;
	const double P = FMath::Fmod(Now + Phase * 7.0, Cycle);
	if (P >= 1.6) return Hum;
	if (bCalm) return Hum * (1.f - .45f * FMath::Sin(float(P / 1.6 * UE_DOUBLE_PI))); // a slow sag, never a blink
	// three dips at 2.5 a second (under the 3 a second limit), each 90 ms down to a fifth, then the tube steadies low before it recovers
	if (P < 1.2)
	{
		const double D = FMath::Frac(P * 2.5);
		return D < .225 ? .2f * Hum : .9f * Hum;
	}
	return Hum * FMath::Lerp(.75f, 1.f, float((P - 1.2) / .4));
}

float FS47SaroLight::DipFor(bool bOn, bool bFailing, bool bFlicker, bool bTell, double Now, uint32 Seed, bool bCalm)
{
	// (a real tell owns the lamps: the failing pack holds steady so it never competes with LampsDie, a passing craft, danger, a power ramp)
	return bOn && bFailing && bFlicker && !bTell ? FlickerAt(Now, Seed, bCalm) : 1.f;
}

FS47SaroLight::FCounts FS47SaroLight::CountsFor(bool bOn, int32 Shadows, int32 Detail, int32 Fog)
{
	FCounts C;
	for (const SLL::FLamp& L : SLL::Lamps)
	{
		++C.Lamps;
		// every lamp lit, 20 m away; the built rule casts shadows within 110 m, a volumetric shadow for every one but a cobra head
		const bool bOld = Shadows > 0; // (the built exterior lamps ignore the tier; Shadows 0 is the engine's own off)
		const bool bShadow = ShadowRule(bOn, L.Role, L.bCover, bOld, true, Shadows, Detail, 20.f, false);
		C.Shadowed += bShadow;
		C.Volumetric += bShadow && VolumetricRule(bOn, L.Role, !L.bHead, L.bHead, Fog);
	}
	for (int32 I = 0; I < SLL::FieldPosts; ++I)
	{
		++C.Field;
		const bool bOld = Shadows > 0 && Detail > 0; // (built: LightingQuality > 0, or within 37 m)
		C.FieldShadowed += ArrayShadowRule(bOn, bOld, true, Shadows, Detail, 20.f, false);
	}
	// (by night the panes are dark as built; with the look two of them carry the spill)
	C.Panes = bOn && SLL::CvSpill.GetValueOnAnyThread() > 0.f ? int32(UE_ARRAY_COUNT(SLL::SpillPanes)) : 0;
	C.PanesShadowed = Detail >= 1 && Shadows > 0 ? C.Panes : 0;
	return C;
}

float FS47SaroLight::LampVary(const ULightComponent* L)
{
	if (!L || !On()) return 1.f;
	const SLL::FInfo& I = SLL::InfoOf(L);
	if (I.Role == ERole::None) return 1.f;
	return 1.f + FMath::Clamp(SLL::CvVary.GetValueOnGameThread(), 0.f, .3f) * SLL::Signed(I.Seed);
}

float FS47SaroLight::LampDip(const ULightComponent* L, double Now, bool bCalm, bool bTell)
{
	if (!L) return 1.f;
	const SLL::FInfo& I = SLL::InfoOf(L);
	return DipFor(On(), I.bFailing, SLL::CvFlicker.GetValueOnGameThread() != 0, bTell, Now, I.Seed, bCalm);
}

void FS47SaroLight::Exterior(USpotLightComponent* L, UStaticMeshComponent* Fixture, FLinearColor& Colour)
{
	if (!L) return;
	const SLL::FInfo& Info = SLL::InfoOf(L);
	const ERole Role = Info.Role;
	if (Role == ERole::None) return;
	if (!SLL::AuditSeen().Contains(L))
	{
		// no light without a fixture: a lamp with no fixture mesh of its own (an old lamp, -S47StreetLampsOff) is left as built
		SLL::AuditSeen().Add(L);
		++SLL::Audited; SLL::AuditedFixture += Fixture != nullptr;
		UE_LOG(LogS47SaroLight, Display, TEXT("S47: saro light lamp %s role %d, fixture %s (%d of %d SARO lamps at a fixture)"), *L->GetName(), int32(Role),
			Fixture ? *Fixture->GetName() : TEXT("none: left as built"), SLL::AuditedFixture, SLL::Audited);
	}
	// with the switch 0 or no fixture: not kept this frame, so Sweep gives everything back
	if (!On() || !Fixture) return;
	SLL::FKept& K = SLL::Keep(L);
	bool bDirty = false;
	// SARO-DOOR-20261203 (the owner: a round spot on the entrance door): the canopy tube 78 cm before the door with a 58 degree cone
	// lit the leaf only from 49 cm under the lamp, a curved rim across its upper half. A canopy tube throws wide (its diffuser is a
	// flat lens): 75 degrees, so the door and the wall round it are lit from the canopy down, falling off with the distance
	if (Info.bCanopy && SLL::CvCanopy.GetValueOnGameThread() != 0)
	{
		const float Base = K.Outer.Track(L->OuterConeAngle);
		SLL::Write(K.Outer, L->OuterConeAngle, FMath::Max(Base, 75.f), [L](float V) { L->SetOuterConeAngle(V); });
	}
	// the cone soft to its edge: a refractor's or a prismatic pack lens's falloff, not a disc with a rim
	{
		const float Base = K.Inner.Track(L->InnerConeAngle);
		SLL::Write(K.Inner, L->InnerConeAngle, FMath::Min(Base, L->OuterConeAngle * (Info.bWall ? .18f : .22f)), [L](float V) { L->SetInnerConeAngle(V); });
	}
	// a source the lens's size: a soft penumbra under the pack (the heads' FS47SaroHero already sizes theirs to the bowl)
	{
		const float Min = Info.bWall ? 4.f : 2.5f;
		const float B = K.Source.Track(L->SourceRadius);
		SLL::Write(K.Source, L->SourceRadius, FMath::Max(B, Min), [L](float V) { L->SetSourceRadius(V); });
		const float S = K.Soft.Track(L->SoftSourceRadius);
		SLL::Write(K.Soft, L->SoftSourceRadius, FMath::Max(S, Min * 2.f), [L](float V) { L->SetSoftSourceRadius(V); });
	}
	// contact shadows: the small things at the wall's foot and on the walk sit in the light (r.ContactShadows is on from Shadows High)
	{
		const float B = K.Contact.Track(L->ContactShadowLength);
		bDirty |= SLL::Write(K.Contact, L->ContactShadowLength, FMath::Max(B, Role == ERole::Key ? 30.f : 20.f), [L](float V) { L->ContactShadowLength = V; });
		const float C = K.ContactK.Track(L->ContactShadowCastingIntensity);
		bDirty |= SLL::Write(K.ContactK, L->ContactShadowCastingIntensity, FMath::Max(C, .8f), [L](float V) { L->ContactShadowCastingIntensity = V; });
	}
	// inverse-square (candelas need it; set as built, made sure)
	if (!K.bHaveInvSq) { K.bInvSq = L->bUseInverseSquaredFalloff; K.bHaveInvSq = true; }
	if (!L->bUseInverseSquaredFalloff) { L->bUseInverseSquaredFalloff = true; bDirty = true; }
	if (bDirty) L->MarkRenderStateDirty();
	// the key lamps' lit lenses count for Lumen as light sources (UPrimitiveComponent::bEmissiveLightSource, UE 5.8); a rebuilt fixture
	// gets it again, the old one its own value back
	if (Role == ERole::Key)
	{
		if (K.bHaveEmissive && K.Fixture.Get() != Fixture)
		{
			if (UStaticMeshComponent* Old = K.Fixture.Get(); Old && Old->bEmissiveLightSource != K.bEmissive) { Old->bEmissiveLightSource = K.bEmissive; Old->MarkRenderStateDirty(); }
			K.bHaveEmissive = false;
		}
		if (!K.bHaveEmissive) { K.Fixture = Fixture; K.bEmissive = Fixture->bEmissiveLightSource; K.bHaveEmissive = true; }
		if (!Fixture->bEmissiveLightSource) { Fixture->bEmissiveLightSource = true; Fixture->MarkRenderStateDirty(); }
	}
	// SARO-ENTRANCE-20261203: the canopy's tube in its lens's warm-neutral (FS47SaroHero's door tint made it green-white under a warm lens)
	if (Info.bCanopy && SLL::CvCanopy.GetValueOnGameThread() != 0) Colour = SLL::CanopyWarm * FMath::Max3(Colour.R, Colour.G, Colour.B);
	// a little warmer or cooler with its brightness (an older lamp runs darker and redder)
	const float V = SLL::Signed(Info.Seed) * FMath::Clamp(SLL::CvVary.GetValueOnGameThread(), 0.f, .3f);
	Colour = FLinearColor(Colour.R * (1.f + .5f * V), Colour.G, Colour.B * (1.f - .8f * V), Colour.A);
}

bool FS47SaroLight::ExteriorShadow(const USpotLightComponent* L, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM)
{
	if (!L) return bOld;
	const SLL::FInfo& I = SLL::InfoOf(L);
	return ShadowRule(On(), I.Role, I.bCover, bOld, bLit, Shadows, Detail, DistM, L->CastShadows);
}

bool FS47SaroLight::ExteriorVolumetric(const USpotLightComponent* L, bool bOld, bool bStreetHead, int32 Fog)
{
	return VolumetricRule(On(), RoleOf(L), bOld, bStreetHead, Fog);
}

float FS47SaroLight::Built(const ULightComponent* L, EBuilt Which, float Cur)
{
	const SLL::FKept* K = L ? SLL::Kept().Find(const_cast<ULightComponent*>(L)) : nullptr;
	if (!K) return Cur;
	const SLL::FProp& P = Which == EBuilt::Inner ? K->Inner : Which == EBuilt::Source ? K->Source : Which == EBuilt::Outer ? K->Outer : K->Soft;
	return P.Restore(Cur) ? P.Base : Cur;
}

bool FS47SaroLight::NoAir(const ULightComponent* L)
{
	if (!L || !On()) return false;
	if (SLL::InfoOf(L).bCanopy && SLL::CvCanopy.GetValueOnGameThread() != 0) return true; // (SARO-ENTRANCE-20261203: the canopy's cone no column of air)
	if (SLL::CvAirKeyOnly.GetValueOnGameThread() == 0) return false;
	const ERole Role = RoleOf(L);
	return Role == ERole::Path || Role == ERole::Other;
}

bool FS47SaroLight::HaloAtLens(const ULightComponent* L, float& SizeM)
{
	if (!L || !On()) return false;
	const float Size = SLL::CvHaloLens.GetValueOnGameThread();
	if (Size <= 0.f) return false;
	const SLL::FInfo& I = SLL::InfoOf(L);
	if (I.Role == ERole::None || !I.bWall || I.Role == ERole::Other) return false; // (the six packs and the canopy: not B-12's lamp)
	SizeM = FMath::Clamp(Size, .05f, .55f);
	return true;
}

bool FS47SaroLight::HaloFace(const ULightComponent* L, const FVector& EyeUE, float SizeM, float& Across, float& Up, float& Bright)
{
	if (!L) return false;
	return HaloFaceAt(L->GetComponentLocation(), L->GetForwardVector(), EyeUE, SizeM, SLL::InfoOf(L).bCanopy ? 1.7f : 1.f, Across, Up, Bright);
}

bool FS47SaroLight::HaloFaceAt(const FVector& LensUE, const FVector& NormalUE, const FVector& EyeUE, float SizeM, float Wide, float& Across, float& Up, float& Bright)
{
	if (!On() || SLL::CvHaloFace.GetValueOnGameThread() == 0) return false;
	const float Facing = float(FVector::DotProduct(NormalUE.GetSafeNormal(), (EyeUE - LensUE).GetSafeNormal())); // (1 square on, 0 in the lens's plane, <0 behind)
	// SARO-PACK-20261203 (the owner on saro-light-6: a thin vertical streak under the canopy lamp): the halo fades out well before the eye
	// reaches the lens's plane (gone under a facing of .2, about 12 degrees off the plane), and it is never thinner than a quarter of its
	// width, so it can never draw as a line; a flat ellipse lying on the lens, or nothing
	Bright = FMath::SmoothStep(.2f, .6f, Facing);
	Across = SizeM * FMath::Max(Wide, 1.f);
	Up = FMath::Max(SizeM * FMath::Clamp(Facing, 0.f, 1.f), Across * .25f);
	return true;
}

bool FS47SaroLight::B12Fixture() { return On() && SLL::CvB12Fixture.GetValueOnGameThread() != 0; }
bool FS47SaroLight::DoorPaint() { return On() && SLL::CvDoorPaint.GetValueOnGameThread() != 0; }

bool FS47SaroLight::NoHalo(const ULightComponent* L)
{
	// (the canopy's halo hung under its roof as a ball: none, unless it is drawn at the lens, s47.look.SaroLightHaloLens)
	return L && On() && SLL::CvCanopy.GetValueOnGameThread() != 0 && SLL::InfoOf(L).bCanopy && SLL::CvHaloLens.GetValueOnGameThread() <= 0.f;
}

float FS47SaroLight::Haze(const ULightComponent* L, float Scatter)
{
	if (!L || !On()) return Scatter;
	const float Least = SLL::CvHaze.GetValueOnGameThread();
	if (Least <= 0.f) return Scatter;
	const SLL::FInfo& I = SLL::InfoOf(L);
	if (I.Role == ERole::None || !I.bWall || I.Role == ERole::Other) return Scatter;
	// (SARO-HAZE-20261203: the canopy's tube shines straight down onto the landing; its air stays at the earlier 1.2 so the raised pack
	// glow never stands under it as a column, s47.look.SaroLightCanopy)
	const float Cap = I.bCanopy && SLL::CvCanopy.GetValueOnGameThread() != 0 ? 1.2f : 4.f;
	return FMath::Max(Scatter, FMath::Min(Least, Cap));
}

float FS47SaroLight::LensHaloSize()
{
	return On() ? FMath::Clamp(SLL::CvHaloLens.GetValueOnGameThread(), 0.f, .55f) : 0.f;
}

float FS47SaroLight::PackHaze(float Built)
{
	if (!On()) return Built;
	const float Least = SLL::CvHaze.GetValueOnGameThread();
	return Least <= 0.f ? Built : FMath::Max(Built, FMath::Min(Least, 4.f));
}

FLinearColor FS47SaroLight::LensColour(const ULightComponent* L, const FLinearColor& Colour)
{
	if (!NoHalo(L)) return Colour;
	return SLL::CanopyWarm * FMath::Max3(Colour.R, Colour.G, Colour.B);
}

float FS47SaroLight::Bounce(const ULightComponent* L)
{
	if (!L || !On()) return 1.f;
	const SLL::FInfo& I = SLL::InfoOf(L);
	if (I.Role == ERole::None || I.bHighway) return 1.f;
	return FMath::Clamp(SLL::CvBounce.GetValueOnGameThread(), 0.f, 4.f);
}

float FS47SaroLight::FieldBounce() { return On() ? FMath::Clamp(SLL::CvBounce.GetValueOnGameThread(), 0.f, 4.f) : 1.f; }

FLinearColor FS47SaroLight::ArrayColourFor(bool bOn, int32 Index, const FLinearColor& Colour, bool bRed, float Mercury, float Vary)
{
	const float Amount = FMath::Clamp(Mercury, 0.f, 1.f);
	if (bRed || !bOn || Amount <= 0.f) return Colour;
	const float Peak = FMath::Max3(Colour.R, Colour.G, Colour.B);
	const float V = SLL::Signed(uint32(Index + 1) * 2654435761u) * FMath::Clamp(Vary, 0.f, .3f);
	const FLinearColor Lamp = FLinearColor(SLL::Mercury.R * (1.f + .4f * V), SLL::Mercury.G, SLL::Mercury.B * (1.f - .6f * V)) * Peak;
	return FMath::Lerp(Colour, Lamp, Amount);
}

FLinearColor FS47SaroLight::ArrayColour(int32 Index, const FLinearColor& Colour, bool bRed)
{
	return ArrayColourFor(On(), Index, Colour, bRed, SLL::CvMercury.GetValueOnGameThread(), SLL::CvVary.GetValueOnGameThread());
}

float FS47SaroLight::ArrayVary(int32 Index)
{
	if (!On()) return 1.f;
	return 1.f + FMath::Clamp(SLL::CvVary.GetValueOnGameThread(), 0.f, .3f) * SLL::Signed(uint32(Index + 1) * 2654435761u);
}

bool FS47SaroLight::ArrayShadow(USpotLightComponent* L, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM)
{
	if (!L) return bOld;
	const bool bOn = On();
	// no volumetric shadow on a field post (only the key lamps have one); given back by Sweep with the switch 0
	if (bOn)
	{
		SLL::FKept& K = SLL::Keep(L);
		if (!K.bHaveVolArray) { K.bVolShadowArray = L->bCastVolumetricShadow; K.bHaveVolArray = true; }
		if (L->bCastVolumetricShadow) L->SetCastVolumetricShadow(false);
	}
	return ArrayShadowRule(bOn, bOld, bLit, Shadows, Detail, DistM, L->CastShadows);
}

void FS47SaroLight::NoteFeed(float Feed)
{
	if (SLL::FeedFrame != GFrameCounter) { SLL::FeedFrame = GFrameCounter; SLL::FeedLast = SLL::FeedNow; SLL::FeedNow = 0.f; }
	SLL::FeedNow = FMath::Max(SLL::FeedNow, FMath::Clamp(Feed, 0.f, 1.f));
}

float FS47SaroLight::Crt(URectLightComponent* L, int32 Screen)
{
	if (!L || Screen < 0 || !On()) return 1.f; // (with the switch 0 not kept: Sweep gives the shape back)
	SLL::FKept& K = SLL::Keep(L);
	// SARO-LIGHT-CRT-20261203: the glass's light onto the keyboard, the papers and the operator, not the ceiling. Its reach and its barn
	// doors stay as built (62 degrees, 6 cm: the first round's 78 degrees and 1.35 times the reach lit the ceiling and the upper wall
	// green); its aim turned down from the glass's normal, so the doors' upper side cuts above the screen's own height; its colour the
	// phosphor's green toward white (the desk and the face take a pale green, not a saturated one)
	{
		const FQuat Cur = L->GetComponentQuat();
		if (!K.bHaveRot || !Cur.Equals(K.RotSet, 1e-4f)) { K.RotBase = Cur; K.bHaveRot = true; }
		const FVector Fwd = K.RotBase.GetForwardVector(), Across = K.RotBase.GetRightVector();
		FVector Up = FVector::UpVector - Fwd * FVector::DotProduct(FVector::UpVector, Fwd);
		FQuat Want = K.RotBase;
		const float Tilt = FMath::DegreesToRadians(FMath::Clamp(SLL::CvCrtTilt.GetValueOnGameThread(), 0.f, 45.f));
		if (Tilt > 0.f && Up.Normalize())
		{
			const FVector Down = (Fwd * FMath::Cos(Tilt) - Up * FMath::Sin(Tilt)).GetSafeNormal();
			Want = FRotationMatrix::MakeFromXY(Down, Across).ToQuat();
		}
		K.RotSet = Want;
		if (!Cur.Equals(Want, 1e-4f)) L->SetWorldRotation(Want);
	}
	{
		const FLinearColor Cur = L->GetLightColor();
		if (!K.bHaveCol || !Cur.Equals(K.ColSet, .004f)) { K.ColBase = Cur; K.bHaveCol = true; }
		const float Peak = FMath::Max3(K.ColBase.R, K.ColBase.G, K.ColBase.B);
		const FLinearColor Want = FMath::Lerp(K.ColBase, FLinearColor(Peak, Peak, Peak), FMath::Clamp(SLL::CvCrtWhite.GetValueOnGameThread(), 0.f, 1.f));
		// (stored as the light has it back: the component keeps an 8-bit sRGB colour)
		if (!Cur.Equals(Want, .004f)) L->SetLightColor(Want);
		K.ColSet = L->GetLightColor();
	}
	return FMath::Clamp(SLL::CvCrt.GetValueOnGameThread(), 0.f, 4.f);
}

float FS47SaroLight::Fixture(URectLightComponent* L, bool bDesk, bool bControlTube)
{
	if (!L || !On()) return 1.f;
	// a ceiling tube: its light times s47.look.SaroLightTubeGain (1: as built; its louvre is S47SaroInside's to write: TubeLouvre)
	if (bControlTube && !bDesk) return FMath::Clamp(SLL::CvTubeGain.GetValueOnGameThread(), .5f, 1.5f);
	if (!bDesk) return 1.f;
	// a desk lamp, a bulb in a shade's mouth: a smaller source (crisper shadows of the pen and the notebook) and a tighter, brighter pool
	// (the barn door's angle and the reach are LIGHT-ROOMS' at night: only the doors' length and the source here)
	SLL::FKept& K = SLL::Keep(L);
	SLL::Write(K.Width, L->SourceWidth, FMath::Min(K.Width.Track(L->SourceWidth), 12.f), [L](float V) { L->SetSourceWidth(V); });
	SLL::Write(K.Height, L->SourceHeight, FMath::Min(K.Height.Track(L->SourceHeight), 12.f), [L](float V) { L->SetSourceHeight(V); });
	SLL::Write(K.BarnLen, L->BarnDoorLength, FMath::Max(K.BarnLen.Track(L->BarnDoorLength), 16.f), [L](float V) { L->SetBarnDoorLength(V); });
	return 1.15f;
}

float FS47SaroLight::TubeLouvre(float Built, bool bControl)
{
	return bControl && On() ? FMath::Max(Built, SLL::TubeLouvreCm) : Built;
}

void FS47SaroLight::Sweep()
{
	// every light changed but not asked for this frame (the switch 0, SARO left, its site set gone, the light dead) given back
	for (auto It = SLL::Kept().CreateIterator(); It; ++It)
	{
		ULightComponent* L = It.Key().Get();
		if (L && It.Value().Seen == GFrameCounter) continue;
		SLL::GiveBack(L, It.Value());
		It.RemoveCurrent();
	}
	// (the name cache: dead lights pruned now and then)
	if (GFrameCounter % 600 == 0)
	{
		for (auto It = SLL::Infos().CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
		for (auto It = SLL::AuditSeen().CreateIterator(); It; ++It) if (!It->IsValid()) It.RemoveCurrent();
	}
}

float FS47SaroLight::WindowSpill(int32 Index, float Daylight, bool bShown)
{
	if (!bShown || !On() || (Index != SLL::SpillPanes[0] && Index != SLL::SpillPanes[1])) return 0.f;
	const float Feed = FMath::Max(SLL::FeedLast, SLL::FeedFrame == GFrameCounter ? 0.f : SLL::FeedNow);
	return FMath::Max(0.f, SLL::CvSpill.GetValueOnGameThread()) * Feed * (1.f - FMath::Clamp(Daylight, 0.f, 1.f));
}

FLinearColor FS47SaroLight::WindowSpillColour() { return SLL::SpillTint; }

bool FS47SaroLight::WindowShadow(int32 Index, float Daylight, int32 Detail)
{
	// as built (shadowed) by day and with the switch 0; a spill pane by night on Low: none
	if (!On() || Daylight > .001f || (Index != SLL::SpillPanes[0] && Index != SLL::SpillPanes[1])) return true;
	return Detail >= 1;
}

bool FS47SaroLight::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool V, const FString& Text) { Lines.Add(FString::Printf(TEXT("%s saro light: %s"), V ? TEXT("PASS") : TEXT("FAIL"), *Text)); bOk &= V; };
	// the switch 0: every rule gives the built answer; on, never more than built
	bool bExact = true, bNoMore = true;
	for (const SLL::FLamp& L : SLL::Lamps) for (int32 S = 0; S <= 3; ++S) for (int32 D = 0; D <= 2; ++D) for (const bool bOld : { false, true }) for (const float Dist : { 5.f, 25.f, 70.f, 120.f })
	{
		bExact &= ShadowRule(false, L.Role, L.bCover, bOld, true, S, D, Dist, false) == bOld && ShadowRule(false, L.Role, L.bCover, bOld, false, S, D, Dist, true) == bOld;
		bExact &= VolumetricRule(false, L.Role, bOld, L.bHead, D) == bOld;
		bExact &= ArrayShadowRule(false, bOld, true, S, D, Dist, false) == bOld;
		bNoMore &= (!ShadowRule(true, L.Role, L.bCover, bOld, true, S, D, Dist, true) || bOld) && (!ArrayShadowRule(true, bOld, true, S, D, Dist, true) || bOld);
	}
	bExact &= ShadowRule(true, ERole::None, false, true, false, 0, 0, 500.f, false) && !ShadowRule(true, ERole::None, false, false, true, 3, 2, 1.f, true);
	Check(bExact, TEXT("with s47.look.SaroLight 0 (and for any light that is not SARO's) every shadow and volumetric rule gives the built answer"));
	Check(bNoMore, TEXT("on, no lamp or field post casts a shadow the built rule would not (LightingQuality 0 included)"));
	Check(RoleOf(FString(TEXT("S47Exterior_FireExit"))) == ERole::Key && RoleOf(FString(TEXT("S47Exterior_Yard04"))) == ERole::Key && RoleOf(FString(TEXT("S47Exterior_Yard02"))) == ERole::Path
		&& RoleOf(FString(TEXT("S47Exterior_B12Reference"))) == ERole::Other && RoleOf(FString(TEXT("S47Exterior_Caliche03"))) == ERole::None && RoleOf(FString(TEXT("S47Exterior_CourtPorch01"))) == ERole::None
		&& RoleOf(FString(TEXT("Yard04"))) == ERole::None, TEXT("SARO's site lamps by name (Caliche, the motel and unnamed lights are not SARO's)"));
	int32 Keys = 0, Covers = 0;
	for (const SLL::FLamp& L : SLL::Lamps) { Keys += L.Role == ERole::Key; Covers += L.bCover; }
	Check(Keys >= 3 && Keys <= 5, FString::Printf(TEXT("%d key lamps carry the air and the volumetric shadows (3 to 5)"), Keys));
	// the budget per tier: never more shadowed or volumetric than as built, Low the key lamps and the cover heads near, Very Low none
	struct FTier { const TCHAR* Name; int32 Shadows, Detail, Fog; };
	const FTier Tiers[] = { { TEXT("verylow"), 0, 0, 0 }, { TEXT("low"), 1, 0, 0 }, { TEXT("medium"), 2, 1, 1 }, { TEXT("high"), 2, 1, 1 }, { TEXT("ultra"), 3, 2, 2 } };
	bool bBudget = true;
	for (const FTier& T : Tiers)
	{
		const FCounts Old = CountsFor(false, T.Shadows, T.Detail, T.Fog), New = CountsFor(true, T.Shadows, T.Detail, T.Fog);
		bBudget &= New.Shadowed <= Old.Shadowed && New.Volumetric <= Old.Volumetric && New.FieldShadowed <= Old.FieldShadowed && New.Volumetric <= Keys;
		if (T.Detail == 0) bBudget &= New.Shadowed == (T.Shadows > 0 ? Keys + Covers : 0) && New.FieldShadowed == 0 && New.PanesShadowed == 0;
		Lines.Add(FString::Printf(TEXT("info saro light: budget %s: %d lamps %d shadowed (built %d), %d volumetric (built %d); %d field posts %d shadowed (built %d); %d night window panes %d shadowed"),
			T.Name, New.Lamps, New.Shadowed, Old.Shadowed, New.Volumetric, Old.Volumetric, New.Field, New.FieldShadowed, Old.FieldShadowed, New.Panes, New.PanesShadowed));
	}
	// (Low: a cover head 25 m off shadowed, 40 m off not)
	bBudget &= ShadowRule(true, ERole::Path, true, true, true, 1, 0, 25.f, false) && !ShadowRule(true, ERole::Path, true, true, true, 1, 0, 40.f, false)
		&& !ShadowRule(true, ERole::Path, false, true, true, 1, 0, 25.f, false);
	Check(bBudget, TEXT("every tier within the built shadow budget; Low: the key lamps and the yard's cover heads within 30 m, no extra shadows (field posts, window panes); Very Low: none"));
	// no light without a fixture position: nothing here makes a light; the spill goes only through panes fitted to the six windows
	bool bPanes = true;
	for (const int32 I : SLL::SpillPanes) bPanes &= I >= 0 && I < SLL::WindowPanes;
	Check(bPanes && UE_ARRAY_COUNT(SLL::Lamps) == 20, TEXT("no new light: the 20 site lamps (each at its lens; one without a fixture mesh is left as built), 6 field posts, the CRTs' glass, the tubes, the desk lamps' shades and 2 of the 6 window panes"));
	// the failing lamp: never more than 3 dips a second, with calm flashes no dip faster than a second, steady while a tell runs
	{
		int32 Dips = 0, Worst = 0; bool bWasLow = false, bTellSteady = true; float CalmMin = 1.f, CalmStep = 0.f, Prev = FlickerAt(0, 7, true);
		for (int32 I = 0; I < 4000; ++I)
		{
			const double T = I * .005;
			const bool bLow = FlickerAt(T, 7, false) < .5f;
			if (bLow && !bWasLow) ++Dips;
			bWasLow = bLow;
			if (I % 200 == 199) { Worst = FMath::Max(Worst, Dips); Dips = 0; }
			const float C = FlickerAt(T, 7, true);
			CalmMin = FMath::Min(CalmMin, C); CalmStep = FMath::Max(CalmStep, FMath::Abs(C - Prev)); Prev = C;
			bTellSteady &= DipFor(true, true, true, true, T, 7, false) == 1.f && DipFor(false, true, true, false, T, 7, false) == 1.f && DipFor(true, false, true, false, T, 7, false) == 1.f;
		}
		Check(Worst <= 3 && CalmMin > .4f && CalmStep < .02f && bTellSteady,
			FString::Printf(TEXT("the failing pack dips at most %d a second (3 allowed); calm flashes a slow sag to %.2f; steady while a tell drives the lamps, with the switch 0 and for any other lamp"), Worst, CalmMin));
	}
	// the dish field stays orange by default (a new main colour needs Tom's yes); mercury only when asked, never on the alarm's red
	{
		const FLinearColor Orange = FLinearColor(1.f, .33f, .06f);
		const FLinearColor Asked = ArrayColourFor(true, 2, Orange, false, 1.f, .07f);
		Check(SLL::DefaultMercury == 0.f && ArrayColourFor(true, 2, Orange, false, SLL::DefaultMercury, .07f).Equals(Orange) && ArrayColourFor(false, 2, Orange, false, 1.f, .07f).Equals(Orange)
			&& ArrayColourFor(true, 2, Orange, true, 1.f, .07f).Equals(Orange) && Asked.G > Asked.R * .9f && FMath::IsNearlyEqual(FMath::Max3(Asked.R, Asked.G, Asked.B), 1.f, .1f),
			TEXT("the dish field's posts orange as today by default (s47.look.SaroLightMercury 0); mercury green-white at 1, its brightness kept; the alarm's red never tinted"));
	}
	Check(FMath::Abs(VaryOf(TEXT("Yard01"), .07f) - 1.f) <= .0701f && VaryOf(TEXT("Yard01"), 0.f) == 1.f && VaryOf(TEXT("Yard01"), .07f) != VaryOf(TEXT("Yard02"), .07f),
		TEXT("each lamp a slightly different brightness (within the variation), all alike at 0"));
	return bOk;
}
