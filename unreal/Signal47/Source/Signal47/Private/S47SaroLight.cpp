// SARO-LIGHT-20261203: see S47SaroLight.h.
#include "S47SaroLight.h"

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
	TAutoConsoleVariable<float> CvCrt(TEXT("s47.look.SaroLightCrt"), 1.5f,
		TEXT("SARO-LIGHT: the four CRTs' light on the desk times this (their reach times 1.35, barn doors opened to 78 degrees)."));
	TAutoConsoleVariable<float> CvSpill(TEXT("s47.look.SaroLightSpill"), 6.f,
		TEXT("SARO-LIGHT: lumens of the field's and the yard's light through each of two control-room window panes at night, while those lamps burn. 0: none."));
	TAutoConsoleVariable<float> CvPathReach(TEXT("s47.look.SaroLightPathReach"), 60.f,
		TEXT("SARO-LIGHT: metres from the eye within which a path lamp casts shadows (a key lamp keeps the built 110 m; field posts this plus 20)."));

	struct FLamp { const TCHAR* Name; FS47SaroLight::ERole Role; bool bHead; };
	// SARO's site lamps as S47ExteriorLighting builds them (S47Exterior_<Name>); every one at a fixture's lens
	const FLamp Lamps[] = {
		{ TEXT("FireExit"), FS47SaroLight::ERole::Key, false },     // the visitor entrance's canopy tube (the main door)
		{ TEXT("WestSouth"), FS47SaroLight::ERole::Key, false },    // the west facade's packs either side of the entrance
		{ TEXT("WestNorth"), FS47SaroLight::ERole::Key, false },
		{ TEXT("LabDoor"), FS47SaroLight::ERole::Key, false },      // the photo lab's door on the yard walk
		{ TEXT("Yard04"), FS47SaroLight::ERole::Key, true },        // the lane's head over the truck pad
		{ TEXT("Yard01"), FS47SaroLight::ERole::Path, true },
		{ TEXT("Yard02"), FS47SaroLight::ERole::Path, true },
		{ TEXT("Yard03"), FS47SaroLight::ERole::Path, true },
		{ TEXT("AnnexSouth"), FS47SaroLight::ERole::Path, false },  // (the failing one)
		{ TEXT("WingWest"), FS47SaroLight::ERole::Path, false },
		{ TEXT("WingEast"), FS47SaroLight::ERole::Path, false },
		{ TEXT("Highway01"), FS47SaroLight::ERole::Path, true }, { TEXT("Highway02"), FS47SaroLight::ERole::Path, true },
		{ TEXT("Highway03"), FS47SaroLight::ERole::Path, true }, { TEXT("Highway04"), FS47SaroLight::ERole::Path, true },
		{ TEXT("Highway05"), FS47SaroLight::ERole::Path, true }, { TEXT("Highway06"), FS47SaroLight::ERole::Path, true },
		{ TEXT("Highway07"), FS47SaroLight::ERole::Path, true }, { TEXT("Highway08"), FS47SaroLight::ERole::Path, true },
		{ TEXT("B12Reference"), FS47SaroLight::ERole::Other, false },
	};
	const TCHAR* const Failing = TEXT("AnnexSouth");
	constexpr int32 FieldPosts = 6;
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

	// a value this module changes, given back exactly with the switch 0; if its owner wrote it again since, that is the new base
	struct FProp
	{
		float Base = 0, Set = 0; bool bHave = false;
		float Track(float Cur) { if (!bHave || !FMath::IsNearlyEqual(Cur, Set, 1e-3f)) { Base = Cur; bHave = true; } return Base; }
		bool Restore(float Cur) const { return bHave && FMath::IsNearlyEqual(Cur, Set, 1e-3f); }
	};
	struct FKept
	{
		FProp Inner, Source, Soft, Contact, ContactK, Reach, Barn, BarnLen, Width, Height;
		bool bInvSq = true, bHaveInvSq = false, bEmissive = false, bHaveEmissive = false, bVolShadowArray = true, bHaveVolArray = false;
		TWeakObjectPtr<UStaticMeshComponent> Fixture;
	};
	TMap<TWeakObjectPtr<ULightComponent>, FKept>& Kept() { static TMap<TWeakObjectPtr<ULightComponent>, FKept> M; return M; }

	// writes Want when it differs, notes it; returns whether anything was written
	template <typename FSet> bool Write(FProp& P, float Cur, float Want, FSet&& Setter)
	{
		P.Set = Want;
		if (FMath::IsNearlyEqual(Cur, Want, 1e-3f)) return false;
		Setter(Want); return true;
	}

	uint64 FeedFrame = 0; float FeedNow = 0.f, FeedLast = 0.f;
	int32 Audited = 0, AuditedFixture = 0;
	TSet<TWeakObjectPtr<ULightComponent>>& AuditSeen() { static TSet<TWeakObjectPtr<ULightComponent>> S; return S; }
}
namespace SSL = S47SaroLightLocal;

bool FS47SaroLight::On() { return SSL::CvOn.GetValueOnGameThread() != 0; }

FS47SaroLight::ERole FS47SaroLight::RoleOf(const FString& ComponentName)
{
	FString Rest = ComponentName;
	if (!Rest.RemoveFromStart(TEXT("S47Exterior_"))) return ERole::None;
	const SSL::FLamp* L = SSL::Find(Rest);
	return L ? L->Role : ERole::None;
}

FS47SaroLight::ERole FS47SaroLight::RoleOf(const ULightComponent* L) { return L ? RoleOf(L->GetName()) : ERole::None; }

bool FS47SaroLight::ShadowRule(bool bOn, ERole Role, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM, bool bWas)
{
	if (!bOn || Role == ERole::None) return bOld;
	if (!bLit || Shadows <= 0) return false;
	if (Role == ERole::Key) return bOld; // (as built: within 110 m, dropped past 130 m)
	const float Reach = FMath::Clamp(SSL::CvPathReach.GetValueOnAnyThread(), 10.f, 130.f);
	const bool bNear = bWas ? DistM < Reach + 10.f : DistM < Reach;
	if (Role == ERole::Path) return Detail >= 1 && bNear;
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
	if (!bLit || Shadows <= 0 || Detail < 1) return false;
	const float Reach = FMath::Clamp(SSL::CvPathReach.GetValueOnAnyThread(), 10.f, 130.f) + 20.f;
	return bWas ? DistM < Reach + 10.f : DistM < Reach;
}

float FS47SaroLight::VaryOf(const FString& Name, float Vary)
{
	return 1.f + FMath::Clamp(Vary, 0.f, .3f) * SSL::Signed(SSL::SeedOf(Name));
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

FS47SaroLight::FCounts FS47SaroLight::CountsFor(bool bOn, int32 Shadows, int32 Detail, int32 Fog)
{
	FCounts C;
	for (const SSL::FLamp& L : SSL::Lamps)
	{
		++C.Lamps;
		// every lamp lit, 20 m away; the built rule casts shadows within 110 m, a volumetric shadow for every one but a cobra head
		const bool bOld = Shadows > 0; // (the built exterior lamps ignore the tier; Shadows 0 is the engine's own off)
		const bool bShadow = ShadowRule(bOn, L.Role, bOld, true, Shadows, Detail, 20.f, false);
		C.Shadowed += bShadow;
		C.Volumetric += bShadow && VolumetricRule(bOn, L.Role, !L.bHead, L.bHead, Fog);
	}
	for (int32 I = 0; I < SSL::FieldPosts; ++I)
	{
		++C.Field;
		const bool bOld = Shadows > 0 && Detail > 0; // (built: LightingQuality > 0, or within 37 m)
		C.FieldShadowed += ArrayShadowRule(bOn, bOld, true, Shadows, Detail, 20.f, false);
	}
	// (by night the panes are dark as built; with the look two of them carry the spill)
	C.Panes = bOn && SSL::CvSpill.GetValueOnAnyThread() > 0.f ? int32(UE_ARRAY_COUNT(SSL::SpillPanes)) : 0;
	C.PanesShadowed = Detail >= 1 && Shadows > 0 ? C.Panes : 0;
	return C;
}

float FS47SaroLight::LampK(const USpotLightComponent* L, double Now, bool bCalm)
{
	if (!L || !On()) return 1.f;
	FString Rest = L->GetName();
	if (!Rest.RemoveFromStart(TEXT("S47Exterior_")) || !SSL::Find(Rest)) return 1.f;
	float K = VaryOf(Rest, SSL::CvVary.GetValueOnGameThread());
	if (SSL::CvFlicker.GetValueOnGameThread() != 0 && Rest.Equals(SSL::Failing)) K *= FlickerAt(Now, SSL::SeedOf(Rest), bCalm);
	return K;
}

void FS47SaroLight::Exterior(USpotLightComponent* L, UStaticMeshComponent* Fixture, FLinearColor& Colour)
{
	if (!L) return;
	const ERole Role = RoleOf(L);
	if (Role == ERole::None) return;
	const bool bOn = On();
	TMap<TWeakObjectPtr<ULightComponent>, SSL::FKept>& All = SSL::Kept();
	if (!SSL::AuditSeen().Contains(L))
	{
		// no light without a fixture: a lamp with no fixture mesh of its own (an old lamp, -S47StreetLampsOff) is left as built
		SSL::AuditSeen().Add(L);
		++SSL::Audited; SSL::AuditedFixture += Fixture != nullptr;
		UE_LOG(LogS47SaroLight, Display, TEXT("S47: saro light lamp %s role %d, fixture %s (%d of %d SARO lamps at a fixture)"), *L->GetName(), int32(Role),
			Fixture ? *Fixture->GetName() : TEXT("none: left as built"), SSL::AuditedFixture, SSL::Audited);
	}
	SSL::FKept* K = All.Find(L);
	if (!bOn || !Fixture)
	{
		if (!K) return;
		// give back exactly what was changed (a value its owner wrote since is theirs and stays)
		bool bDirty = false;
		if (K->Inner.Restore(L->InnerConeAngle)) L->SetInnerConeAngle(K->Inner.Base);
		if (K->Source.Restore(L->SourceRadius)) L->SetSourceRadius(K->Source.Base);
		if (K->Soft.Restore(L->SoftSourceRadius)) L->SetSoftSourceRadius(K->Soft.Base);
		if (K->Contact.Restore(L->ContactShadowLength)) { L->ContactShadowLength = K->Contact.Base; bDirty = true; }
		if (K->ContactK.Restore(L->ContactShadowCastingIntensity)) { L->ContactShadowCastingIntensity = K->ContactK.Base; bDirty = true; }
		if (K->bHaveInvSq && L->bUseInverseSquaredFalloff != K->bInvSq) { L->bUseInverseSquaredFalloff = K->bInvSq; bDirty = true; }
		if (bDirty) L->MarkRenderStateDirty();
		if (UStaticMeshComponent* F = K->Fixture.Get(); F && K->bHaveEmissive && F->bEmissiveLightSource != K->bEmissive) { F->bEmissiveLightSource = K->bEmissive; F->MarkRenderStateDirty(); }
		All.Remove(L);
		return;
	}
	if (!K) K = &All.Add(L);
	const bool bWall = !L->GetName().Contains(TEXT("Yard")) && !L->GetName().Contains(TEXT("Highway"));
	bool bDirty = false;
	// the cone soft to its edge: a refractor's or a prismatic pack lens's falloff, not a disc with a rim
	{
		const float Base = K->Inner.Track(L->InnerConeAngle);
		const float Want = FMath::Min(Base, L->OuterConeAngle * (bWall ? .18f : .22f));
		SSL::Write(K->Inner, L->InnerConeAngle, Want, [L](float V) { L->SetInnerConeAngle(V); });
	}
	// a source the lens's size: a soft penumbra under the pack (the heads' FS47SaroHero already sizes theirs to the bowl)
	{
		const float Min = bWall ? 4.f : 2.5f;
		const float B = K->Source.Track(L->SourceRadius);
		SSL::Write(K->Source, L->SourceRadius, FMath::Max(B, Min), [L](float V) { L->SetSourceRadius(V); });
		const float S = K->Soft.Track(L->SoftSourceRadius);
		SSL::Write(K->Soft, L->SoftSourceRadius, FMath::Max(S, Min * 2.f), [L](float V) { L->SetSoftSourceRadius(V); });
	}
	// contact shadows: the small things at the wall's foot and on the walk sit in the light (r.ContactShadows is on from Shadows High)
	{
		const float B = K->Contact.Track(L->ContactShadowLength);
		bDirty |= SSL::Write(K->Contact, L->ContactShadowLength, FMath::Max(B, Role == ERole::Key ? 30.f : 20.f), [L](float V) { L->ContactShadowLength = V; });
		const float C = K->ContactK.Track(L->ContactShadowCastingIntensity);
		bDirty |= SSL::Write(K->ContactK, L->ContactShadowCastingIntensity, FMath::Max(C, .8f), [L](float V) { L->ContactShadowCastingIntensity = V; });
		if (!L->ContactShadowLengthInWS) { L->ContactShadowLengthInWS = true; bDirty = true; } // (built in world space already)
	}
	// inverse-square (candelas need it; set as built, made sure)
	if (!K->bHaveInvSq) { K->bInvSq = L->bUseInverseSquaredFalloff; K->bHaveInvSq = true; }
	if (!L->bUseInverseSquaredFalloff) { L->bUseInverseSquaredFalloff = true; bDirty = true; }
	if (bDirty) L->MarkRenderStateDirty();
	// the key lamps' lit lenses count for Lumen as light sources
	if (Role == ERole::Key && Fixture && !K->bHaveEmissive)
	{
		K->Fixture = Fixture; K->bEmissive = Fixture->bEmissiveLightSource; K->bHaveEmissive = true;
		if (!Fixture->bEmissiveLightSource) { Fixture->bEmissiveLightSource = true; Fixture->MarkRenderStateDirty(); }
	}
	// a little warmer or cooler with its brightness (an older lamp runs darker and redder)
	const float V = SSL::Signed(SSL::SeedOf(L->GetName())) * FMath::Clamp(SSL::CvVary.GetValueOnGameThread(), 0.f, .3f);
	Colour = FLinearColor(Colour.R * (1.f + .5f * V), Colour.G, Colour.B * (1.f - .8f * V), Colour.A);
}

bool FS47SaroLight::ExteriorShadow(const USpotLightComponent* L, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM)
{
	const ERole Role = RoleOf(L);
	return ShadowRule(On(), Role, bOld, bLit, Shadows, Detail, DistM, L && L->CastShadows);
}

bool FS47SaroLight::ExteriorVolumetric(const USpotLightComponent* L, bool bOld, bool bStreetHead, int32 Fog)
{
	return VolumetricRule(On(), RoleOf(L), bOld, bStreetHead, Fog);
}

bool FS47SaroLight::NoAir(const ULightComponent* L)
{
	if (!L || !On() || SSL::CvAirKeyOnly.GetValueOnGameThread() == 0) return false;
	const ERole Role = RoleOf(L);
	return Role == ERole::Path || Role == ERole::Other;
}

float FS47SaroLight::Bounce(const ULightComponent* L)
{
	if (!L || !On()) return 1.f;
	const ERole Role = RoleOf(L);
	if (Role == ERole::None || L->GetName().Contains(TEXT("Highway"))) return 1.f;
	return FMath::Clamp(SSL::CvBounce.GetValueOnGameThread(), 0.f, 4.f);
}

float FS47SaroLight::FieldBounce() { return On() ? FMath::Clamp(SSL::CvBounce.GetValueOnGameThread(), 0.f, 4.f) : 1.f; }

FLinearColor FS47SaroLight::ArrayColourFor(bool bOn, int32 Index, const FLinearColor& Colour, bool bRed, float Mercury, float Vary)
{
	const float Amount = FMath::Clamp(Mercury, 0.f, 1.f);
	if (bRed || !bOn || Amount <= 0.f) return Colour;
	const float Peak = FMath::Max3(Colour.R, Colour.G, Colour.B);
	const float V = SSL::Signed(uint32(Index + 1) * 2654435761u) * FMath::Clamp(Vary, 0.f, .3f);
	const FLinearColor Lamp = FLinearColor(SSL::Mercury.R * (1.f + .4f * V), SSL::Mercury.G, SSL::Mercury.B * (1.f - .6f * V)) * Peak;
	return FMath::Lerp(Colour, Lamp, Amount);
}

FLinearColor FS47SaroLight::ArrayColour(int32 Index, const FLinearColor& Colour, bool bRed)
{
	return ArrayColourFor(On(), Index, Colour, bRed, SSL::CvMercury.GetValueOnGameThread(), SSL::CvVary.GetValueOnGameThread());
}

float FS47SaroLight::ArrayVary(int32 Index)
{
	if (!On()) return 1.f;
	return 1.f + FMath::Clamp(SSL::CvVary.GetValueOnGameThread(), 0.f, .3f) * SSL::Signed(uint32(Index + 1) * 2654435761u);
}

bool FS47SaroLight::ArrayShadow(USpotLightComponent* L, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM)
{
	if (!L) return bOld;
	const bool bOn = On();
	// no volumetric shadow on a field post (only the key lamps have one); given back with the switch 0
	TMap<TWeakObjectPtr<ULightComponent>, SSL::FKept>& All = SSL::Kept();
	if (bOn)
	{
		SSL::FKept& K = All.FindOrAdd(L);
		if (!K.bHaveVolArray) { K.bVolShadowArray = L->bCastVolumetricShadow; K.bHaveVolArray = true; }
		if (L->bCastVolumetricShadow) L->SetCastVolumetricShadow(false);
	}
	else if (SSL::FKept* K = All.Find(L))
	{
		if (K->bHaveVolArray && L->bCastVolumetricShadow != K->bVolShadowArray) L->SetCastVolumetricShadow(K->bVolShadowArray);
		All.Remove(L);
	}
	return ArrayShadowRule(bOn, bOld, bLit, Shadows, Detail, DistM, L->CastShadows);
}

void FS47SaroLight::NoteFeed(float Feed)
{
	if (SSL::FeedFrame != GFrameCounter) { SSL::FeedFrame = GFrameCounter; SSL::FeedLast = SSL::FeedNow; SSL::FeedNow = 0.f; }
	SSL::FeedNow = FMath::Max(SSL::FeedNow, FMath::Clamp(Feed, 0.f, 1.f));
}

float FS47SaroLight::Crt(URectLightComponent* L, int32 Screen)
{
	if (!L || Screen < 0) return 1.f;
	TMap<TWeakObjectPtr<ULightComponent>, SSL::FKept>& All = SSL::Kept();
	SSL::FKept* K = All.Find(L);
	if (!On())
	{
		if (!K) return 1.f;
		if (K->Reach.Restore(L->AttenuationRadius)) L->SetAttenuationRadius(K->Reach.Base);
		if (K->Barn.Restore(L->BarnDoorAngle)) L->SetBarnDoorAngle(K->Barn.Base);
		if (K->BarnLen.Restore(L->BarnDoorLength)) L->SetBarnDoorLength(K->BarnLen.Base);
		All.Remove(L);
		return 1.f;
	}
	if (!K) K = &All.Add(L);
	// the glass a soft area light over the keyboard and the papers: further, wider, the barn doors short (they kept the green off
	// the monitor's back; the desk in front is what it lights)
	SSL::Write(K->Reach, L->AttenuationRadius, K->Reach.Track(L->AttenuationRadius) * 1.35f, [L](float V) { L->SetAttenuationRadius(V); });
	SSL::Write(K->Barn, L->BarnDoorAngle, FMath::Max(K->Barn.Track(L->BarnDoorAngle), 78.f), [L](float V) { L->SetBarnDoorAngle(V); });
	SSL::Write(K->BarnLen, L->BarnDoorLength, FMath::Min(K->BarnLen.Track(L->BarnDoorLength), 3.f), [L](float V) { L->SetBarnDoorLength(V); });
	return FMath::Clamp(SSL::CvCrt.GetValueOnGameThread(), 0.f, 4.f);
}

float FS47SaroLight::Fixture(URectLightComponent* L, bool bDesk, bool bControlTube)
{
	if (!L || (!bDesk && !bControlTube)) return 1.f;
	TMap<TWeakObjectPtr<ULightComponent>, SSL::FKept>& All = SSL::Kept();
	SSL::FKept* K = All.Find(L);
	if (!On())
	{
		if (!K) return 1.f;
		if (K->BarnLen.Restore(L->BarnDoorLength)) L->SetBarnDoorLength(K->BarnLen.Base);
		if (K->Width.Restore(L->SourceWidth)) L->SetSourceWidth(K->Width.Base);
		if (K->Height.Restore(L->SourceHeight)) L->SetSourceHeight(K->Height.Base);
		All.Remove(L);
		return 1.f;
	}
	if (!K) K = &All.Add(L);
	// (the barn door's angle and the reach are LIGHT-ROOMS' at night: only the doors' length and the source here)
	if (bDesk)
	{
		// a bulb in a shade's mouth: a smaller source (crisper shadows of the pen and the notebook) and a tighter, brighter pool
		SSL::Write(K->Width, L->SourceWidth, FMath::Min(K->Width.Track(L->SourceWidth), 12.f), [L](float V) { L->SetSourceWidth(V); });
		SSL::Write(K->Height, L->SourceHeight, FMath::Min(K->Height.Track(L->SourceHeight), 12.f), [L](float V) { L->SetSourceHeight(V); });
		SSL::Write(K->BarnLen, L->BarnDoorLength, FMath::Max(K->BarnLen.Track(L->BarnDoorLength), 16.f), [L](float V) { L->SetBarnDoorLength(V); });
		return 1.15f;
	}
	// a ceiling tube: longer barn doors (the troffer's louvre) keep its light under it, the corners darker
	SSL::Write(K->BarnLen, L->BarnDoorLength, FMath::Max(K->BarnLen.Track(L->BarnDoorLength), 14.f), [L](float V) { L->SetBarnDoorLength(V); });
	return .9f;
}

float FS47SaroLight::WindowSpill(int32 Index, float Daylight, bool bShown)
{
	if (!bShown || !On() || (Index != SSL::SpillPanes[0] && Index != SSL::SpillPanes[1])) return 0.f;
	const float Feed = FMath::Max(SSL::FeedLast, SSL::FeedFrame == GFrameCounter ? 0.f : SSL::FeedNow);
	return FMath::Max(0.f, SSL::CvSpill.GetValueOnGameThread()) * Feed * (1.f - FMath::Clamp(Daylight, 0.f, 1.f));
}

FLinearColor FS47SaroLight::WindowSpillColour() { return SSL::SpillTint; }

bool FS47SaroLight::WindowShadow(int32 Index, float Daylight, int32 Detail)
{
	// as built (shadowed) by day and with the switch 0; a spill pane by night on Low: none
	if (!On() || Daylight > .001f || (Index != SSL::SpillPanes[0] && Index != SSL::SpillPanes[1])) return true;
	return Detail >= 1;
}

bool FS47SaroLight::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool V, const FString& Text) { Lines.Add(FString::Printf(TEXT("%s saro light: %s"), V ? TEXT("PASS") : TEXT("FAIL"), *Text)); bOk &= V; };
	// the switch 0: every rule gives the built answer
	bool bExact = true;
	for (const SSL::FLamp& L : SSL::Lamps) for (int32 S = 0; S <= 3; ++S) for (int32 D = 0; D <= 2; ++D) for (const bool bOld : { false, true }) for (const float Dist : { 5.f, 70.f, 120.f })
	{
		bExact &= ShadowRule(false, L.Role, bOld, true, S, D, Dist, false) == bOld && ShadowRule(false, L.Role, bOld, false, S, D, Dist, true) == bOld;
		bExact &= VolumetricRule(false, L.Role, bOld, L.bHead, D) == bOld;
		bExact &= ArrayShadowRule(false, bOld, true, S, D, Dist, false) == bOld;
	}
	bExact &= ShadowRule(true, ERole::None, true, false, 0, 0, 500.f, false) && !ShadowRule(true, ERole::None, false, true, 3, 2, 1.f, true);
	Check(bExact, TEXT("with s47.look.SaroLight 0 (and for any light that is not SARO's) every shadow and volumetric rule gives the built answer"));
	Check(RoleOf(FString(TEXT("S47Exterior_FireExit"))) == ERole::Key && RoleOf(FString(TEXT("S47Exterior_Yard04"))) == ERole::Key && RoleOf(FString(TEXT("S47Exterior_Yard02"))) == ERole::Path
		&& RoleOf(FString(TEXT("S47Exterior_B12Reference"))) == ERole::Other && RoleOf(FString(TEXT("S47Exterior_Caliche03"))) == ERole::None && RoleOf(FString(TEXT("S47Exterior_CourtPorch01"))) == ERole::None
		&& RoleOf(FString(TEXT("Yard04"))) == ERole::None, TEXT("SARO's site lamps by name (Caliche, the motel and unnamed lights are not SARO's)"));
	int32 Keys = 0;
	for (const SSL::FLamp& L : SSL::Lamps) Keys += L.Role == ERole::Key;
	Check(Keys >= 3 && Keys <= 5, FString::Printf(TEXT("%d key lamps carry the air and the volumetric shadows (3 to 5)"), Keys));
	// the budget per tier: never more shadowed or volumetric than as built, Low only the key lamps, Very Low none
	struct FTier { const TCHAR* Name; int32 Shadows, Detail, Fog; };
	const FTier Tiers[] = { { TEXT("verylow"), 0, 0, 0 }, { TEXT("low"), 1, 0, 0 }, { TEXT("medium"), 2, 1, 1 }, { TEXT("high"), 2, 1, 1 }, { TEXT("ultra"), 3, 2, 2 } };
	bool bBudget = true;
	for (const FTier& T : Tiers)
	{
		const FCounts Old = CountsFor(false, T.Shadows, T.Detail, T.Fog), New = CountsFor(true, T.Shadows, T.Detail, T.Fog);
		bBudget &= New.Shadowed <= Old.Shadowed && New.Volumetric <= Old.Volumetric && New.FieldShadowed <= Old.FieldShadowed && New.Volumetric <= Keys;
		if (T.Detail == 0) bBudget &= New.Shadowed == (T.Shadows > 0 ? Keys : 0) && New.FieldShadowed == 0 && New.PanesShadowed == 0;
		Lines.Add(FString::Printf(TEXT("info saro light: budget %s: %d lamps %d shadowed (built %d), %d volumetric (built %d); %d field posts %d shadowed (built %d); %d night window panes %d shadowed"),
			T.Name, New.Lamps, New.Shadowed, Old.Shadowed, New.Volumetric, Old.Volumetric, New.Field, New.FieldShadowed, Old.FieldShadowed, New.Panes, New.PanesShadowed));
	}
	Check(bBudget, TEXT("every tier within the built shadow budget; Low: only the key lamps shadowed and no extra shadows (field posts, window panes); Very Low: none"));
	// no light without a fixture position: nothing here makes a light; the spill goes only through panes fitted to the six windows
	bool bPanes = true;
	for (const int32 I : SSL::SpillPanes) bPanes &= I >= 0 && I < SSL::WindowPanes;
	Check(bPanes && UE_ARRAY_COUNT(SSL::Lamps) == 20, TEXT("no new light: the 20 site lamps (each at its lens; one without a fixture mesh is left as built), 6 field posts, the CRTs' glass, the tubes, the desk lamps' shades and 2 of the 6 window panes"));
	// the failing lamp: never more than 3 changes of direction a second, with calm flashes no dip faster than a second
	{
		int32 Dips = 0, Worst = 0; bool bWasLow = false; float CalmMin = 1.f, CalmStep = 0.f, Prev = FlickerAt(0, 7, true);
		for (int32 I = 0; I < 4000; ++I)
		{
			const double T = I * .005;
			const bool bLow = FlickerAt(T, 7, false) < .5f;
			if (bLow && !bWasLow) ++Dips;
			bWasLow = bLow;
			if (I % 200 == 199) { Worst = FMath::Max(Worst, Dips); Dips = 0; }
			const float C = FlickerAt(T, 7, true);
			CalmMin = FMath::Min(CalmMin, C); CalmStep = FMath::Max(CalmStep, FMath::Abs(C - Prev)); Prev = C;
		}
		Check(Worst <= 3 && CalmMin > .4f && CalmStep < .02f, FString::Printf(TEXT("the failing pack dips at most %d a second (3 allowed); calm flashes a slow sag to %.2f"), Worst, CalmMin));
	}
	// the dish field stays orange by default (a new main colour needs Tom's yes); mercury only when asked, never on the alarm's red
	{
		const FLinearColor Orange = FLinearColor(1.f, .33f, .06f);
		const FLinearColor Asked = ArrayColourFor(true, 2, Orange, false, 1.f, .07f);
		Check(SSL::DefaultMercury == 0.f && ArrayColourFor(true, 2, Orange, false, SSL::DefaultMercury, .07f).Equals(Orange) && ArrayColourFor(false, 2, Orange, false, 1.f, .07f).Equals(Orange)
			&& ArrayColourFor(true, 2, Orange, true, 1.f, .07f).Equals(Orange) && Asked.G > Asked.R * .9f && FMath::IsNearlyEqual(FMath::Max3(Asked.R, Asked.G, Asked.B), 1.f, .1f),
			TEXT("the dish field's posts orange as today by default (s47.look.SaroLightMercury 0); mercury green-white at 1, its brightness kept; the alarm's red never tinted"));
	}
	Check(FMath::Abs(VaryOf(TEXT("Yard01"), .07f) - 1.f) <= .0701f && VaryOf(TEXT("Yard01"), 0.f) == 1.f && VaryOf(TEXT("Yard01"), .07f) != VaryOf(TEXT("Yard02"), .07f),
		TEXT("each lamp a slightly different brightness (within the variation), all alike at 0"));
	return bOk;
}
