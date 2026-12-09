// GAZE-20261203: one shared gaze check (S47Gaze.h).
#include "S47Gaze.h"
#include "S47Hive.h"
#include "S47Json.h"
#include "S47Web.h"
#include "S47PhotoGaze.h"
#include "S47Three.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "CollisionQueryParams.h"
#include "HAL/IConsoleManager.h"
#include "Components/BoxComponent.h"

namespace S47GazeLocal
{
	TAutoConsoleVariable<int32> CvGazeLog(TEXT("s47.gaze.Log"), 1, TEXT("GAZE-20261203 (NattForNatt PLAN item 1): 1 the shared gaze check watches the lights over the Alderete place, the place happenings' lights and the farm anchors, and writes one line each (S47: gaze <id> seen/glimpsed/missed <secs>s dist <m>m), the night's list (F10 Hive: gaze tonight) and the Hive journal. 0: nothing watched or written, exactly as before."));
	TArray<S47Gaze::FRecord> Kept;
	TMap<FString, S47Gaze::FWatcher> Keyed;
	constexpr int32 MaxKept = 64;
	struct FShown { FString Id; int32 Night = 0; double At = 0; };
	TArray<FShown> PhotoShown; // PHOTO-GAZE-20261203: id, night and time shown on a photograph (the last MaxPhotoShown)
	constexpr int32 MaxPhotoShown = 32;
}

bool S47Gaze::LogOn() { return S47GazeLocal::CvGazeLog.GetValueOnGameThread() != 0; }

const TCHAR* S47Gaze::VerdictName(EVerdict V)
{
	switch (V)
	{
	case EVerdict::Seen: return TEXT("seen");
	case EVerdict::Glimpsed: return TEXT("glimpsed");
	default: return TEXT("missed");
	}
}

S47Gaze::EVerdict S47Gaze::VerdictOf(double SecsWithinSeen, bool bAnyGlance)
{
	if (SecsWithinSeen >= SeenSecs) return EVerdict::Seen;
	if (SecsWithinSeen > 0 || bAnyGlance) return EVerdict::Glimpsed;
	return EVerdict::Missed;
}

double S47Gaze::OffDeg(const FVector& Eye, const FVector& Forward, const FVector& At)
{
	const FVector To = At - Eye;
	if (To.IsNearlyZero() || Forward.IsNearlyZero()) return -1;
	const double Dot = FVector::DotProduct(To.GetSafeNormal(), Forward.GetSafeNormal());
	return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Dot, -1., 1.)));
}

S47Gaze::FSight S47Gaze::Sees(const FVector& Eye, const FVector& Forward, TArrayView<const FVector> Points, double ConeDeg, double Range, FClear Clear)
{
	FSight Best, Nearest;
	for (int32 I = 0; I < Points.Num(); ++I)
	{
		const double Off = OffDeg(Eye, Forward, Points[I]);
		if (Off < 0) continue;
		const double Dist = FVector::Dist(Eye, Points[I]);
		if (Nearest.Point == INDEX_NONE || Off < Nearest.OffDeg) { Nearest.OffDeg = Off; Nearest.Dist = Dist; Nearest.Point = I; Nearest.bInCone = Off <= ConeDeg && Dist <= Range; }
		if (Off > ConeDeg || Dist > Range) continue;
		if (Best.Point != INDEX_NONE && Off >= Best.OffDeg) continue;
		if (!Clear(Eye, Points[I])) continue;
		Best.OffDeg = Off; Best.Dist = Dist; Best.Point = I; Best.bInCone = true; Best.bClear = true;
	}
	return Best.Point != INDEX_NONE ? Best : Nearest;
}

namespace S47GazeLocal
{
	TAutoConsoleVariable<int32> CvFarLights(TEXT("s47.gaze.FarLights"), 1, TEXT("GAZE-FAR-20261204 (N-02: d255/d256 saw the Peak's lights on their pictures, the log said glimpsed 0.0s): 1 a light 150 m or more off (the Peak's, the farm's mesa light) is judged by its size on the screen: its middle's angle off the view less its angular radius, a clear line to its middle or its ends, and its seen time counts within 25 degrees instead of 15 (still 1 s; the glance still 35). Nearer things (figures) exactly as before. 0: exactly as before."));
	TAutoConsoleVariable<int32> CvMore(TEXT("s47.gaze.More"), 1, TEXT("GAZE-MORE-20261204 (N-02): 1 SARO's moved thing (saro:moved), the seated one in the control-room window (saro:operator_window) and each cryptid body out (cryptid:<hold>) are watched by the shared gaze check and write one line each (S47: gaze <id> ...), the night's list and the journal; what each of them does is unchanged. The photograph's cryptid patch asks the shared sight line (glass and haze looked through). 0 (or s47.gaze.Log 0): none of them watched, the patch's old trace."));
}

bool S47Gaze::FarLightsOn() { return S47GazeLocal::CvFarLights.GetValueOnAnyThread() != 0; }
bool S47Gaze::MoreSwitchOn() { return S47GazeLocal::CvMore.GetValueOnAnyThread() != 0; }
bool S47Gaze::MoreOn() { return MoreSwitchOn() && S47GazeLocal::CvGazeLog.GetValueOnAnyThread() != 0; }

double S47Gaze::LightOffDeg(const FVector& Eye, const FVector& Forward, const FVector& Mid, double Radius)
{
	const double Off = OffDeg(Eye, Forward, Mid);
	if (Off < 0) return -1;
	const double D = FVector::Dist(Eye, Mid);
	const double Ang = Radius > 0 && D > 0 ? FMath::RadiansToDegrees(FMath::Atan2(Radius, D)) : 0.;
	return FMath::Max(0., Off - Ang);
}

S47Gaze::FSight S47Gaze::SeesLight(const FVector& Eye, const FVector& Forward, const FVector& Mid, double RadiusM, TArrayView<const FVector> Points, double Range, double UnitsPerM, FClear Clear)
{
	return SeesLightWith(FarLightsOn(), Eye, Forward, Mid, RadiusM, Points, Range, UnitsPerM, Clear);
}

S47Gaze::FSight S47Gaze::SeesLightWith(bool bFarOn, const FVector& Eye, const FVector& Forward, const FVector& Mid, double RadiusM, TArrayView<const FVector> Points, double Range, double UnitsPerM, FClear Clear)
{
	const double Units = UnitsPerM > 0 ? UnitsPerM : 1.;
	const double DistMid = FVector::Dist(Eye, Mid);
	const double Off = LightOffDeg(Eye, Forward, Mid, FMath::Max(0., RadiusM) * Units);
	if (!bFarOn || DistMid / Units < FarLightM || Off < 0) return Sees(Eye, Forward, Points, GlanceDeg, Range, Clear);
	FSight S;
	S.OffDeg = Off; S.Dist = DistMid; S.SeenWithin = FarSeenDeg; S.Point = INDEX_NONE;
	S.bInCone = Off <= GlanceDeg && DistMid <= Range;
	if (!S.bInCone) return S;
	// a clear line to its middle, or else to the nearest to the view's middle of its points (at most one trace each)
	if (Clear(Eye, Mid)) { S.bClear = true; return S; }
	TArray<int32, TInlineAllocator<8>> Order;
	for (int32 I = 0; I < Points.Num(); ++I) if (OffDeg(Eye, Forward, Points[I]) >= 0 && !Points[I].Equals(Mid, 1e-3)) Order.Add(I);
	Order.Sort([&](int32 A, int32 B) { return OffDeg(Eye, Forward, Points[A]) < OffDeg(Eye, Forward, Points[B]); });
	for (const int32 I : Order)
	{
		if (FVector::Dist(Eye, Points[I]) > Range || !Clear(Eye, Points[I])) continue;
		S.bClear = true; S.Point = I;
		return S;
	}
	return S;
}

namespace S47GazeLocal
{
	TAutoConsoleVariable<int32> CvSkipHidden(TEXT("s47.gaze.SkipHidden"), 1, TEXT("GAZE-HIDDEN-20261203: 1 the shared sight line (S47Gaze::ClearTo: the gaze watchers, the photo's proof, the anchors) looks past the world's hidden look and pick proxies (tagged S47LookProxy by AS47Web: the dishes' look:S-xx and the like); every other hidden part (a wall's hidden collider) still stops it; at most 16 hits a pass. 0: exactly as before."));
}
bool S47Gaze::SkipHiddenOn() { return S47GazeLocal::CvSkipHidden.GetValueOnAnyThread() != 0; }
bool S47Gaze::ProxyToEye(bool bTagged, bool bVisible, bool bHiddenInGame) { return bTagged && (!bVisible || bHiddenInGame); }

bool S47Gaze::SlotsSeeThrough(TArrayView<const bool> SlotClear)
{
	if (SlotClear.Num() == 0) return false;
	for (const bool B : SlotClear) if (!B) return false;
	return true;
}

namespace S47GazeLocal
{
	bool MatClear(const UMaterialInterface* Mat)
	{
		if (!Mat) return false;
		float Op = 1; Mat->GetScalarParameterValue(TEXT("Opacity"), Op);
		const EBlendMode B = Mat->GetBlendMode();
		return B == BLEND_Additive || (B == BLEND_Translucent && Op < .5f);
	}
	// GAZE-FIX4-20261203 (anchor shots run 3: the mesa light "seen" for 5 s from inside the farmhouse). The material of what was hit:
	// the hit face's own when the trace gave a face (a complex trace with bReturnFaceIndex); otherwise only a part whose every slot is
	// glass or haze is looked through. (Before, Hit.ElementIndex picked the slot: for a mesh's convex pieces that is the piece's index,
	// not a material slot, so a wall could be read as its glass slot.)
	bool SeeThrough(UPrimitiveComponent* C, const FHitResult& Hit)
	{
		if (Hit.FaceIndex >= 0)
		{
			int32 Section = 0;
			if (const UMaterialInterface* Mat = C->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex, Section)) return MatClear(Mat);
		}
		TArray<bool, TInlineAllocator<16>> Slots;
		for (int32 I = 0; I < FMath::Min(C->GetNumMaterials(), 64); ++I) Slots.Add(MatClear(C->GetMaterial(I)));
		return S47Gaze::SlotsSeeThrough(Slots);
	}
	// One pass of the sight line, hit by hit. bComplex: against the triangles (what has them); else against the simple shapes, which is
	// all the farmhouse's walls have (UCX pieces, no complex collision: a complex trace never saw them). bReverse: from the thing back to
	// the eye, so a one-sided shell around the eye is met from outside; a hit by the thing itself (within Slack of it) is passed then.
	bool Pass(UWorld* World, const AS47Web* Web, const FVector& From, const FVector& To, const FVector& AtUE, TArrayView<UPrimitiveComponent* const> Ignore, double SlackUE, bool bComplex, bool bReverse, S47Gaze::FBlock* Why)
	{
		const auto Say = [&](const UPrimitiveComponent* C, const FHitResult& H)
		{
			if (!Why) return;
			Why->bBlocked = true; Why->Pass = bComplex ? (bReverse ? TEXT("reverse") : TEXT("complex")) : TEXT("simple");
			Why->FromEyeM = FVector::Dist(H.ImpactPoint, bReverse ? To : From) / 100.;
			if (Why->bNoText) return;
			Why->What = C ? FString::Printf(TEXT("%s (%s, %s%s)"), *C->GetName(), C->GetOwner() ? *C->GetOwner()->GetName() : TEXT("no owner"), *C->GetClass()->GetName(), C->IsVisible() && !C->bHiddenInGame ? TEXT("") : TEXT(", hidden")) : FString(TEXT("no component"));
		};
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47GazeSight), bComplex);
		Q.bReturnFaceIndex = bComplex;
		for (UPrimitiveComponent* C : Ignore) if (C) Q.AddIgnoredComponent(C);
		// The night's sight rules (FS47RoswellWorld::ClearSight, FS47Happenings::SeenLit and SightStop), hit by hit.
		for (int32 K = 0; K < 16; ++K)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Q)) return true;
			UPrimitiveComponent* C = Hit.GetComponent();
			if (FVector::Dist(Hit.ImpactPoint, AtUE) <= SlackUE) { if (!bReverse) return true; if (!C) { Say(C, Hit); return false; } Q.AddIgnoredComponent(C); continue; }
			if (!C) { Say(C, Hit); return false; }
			Q.AddIgnoredComponent(C);
			// GAZE-HIDDEN-20261203: a hidden look or pick proxy (tagged by AS47Web) is no wall to the eye, in every pass; other hidden parts are
			if (S47Gaze::SkipHiddenOn() && S47Gaze::ProxyToEye(C->ComponentHasTag(S47Gaze::LookProxyTag), C->IsVisible(), C->bHiddenInGame)) continue;
			if (SeeThrough(C, Hit)) continue; // glass, haze
			if (Web && Web->OutOfArea(C)) continue; // a part of an area not shown
			if ((!C->IsVisible() || C->bHiddenInGame) && C->Bounds.GetBox().ExpandBy(5.).IsInside(AtUE)) continue; // a hidden helper round the point
			if (!bComplex && (!C->IsVisible() || C->bHiddenInGame)) continue; // (simple pass: an unseen blocking shape is no wall to the eye)
			Say(C, Hit);
			return false;
		}
		if (Why) { Why->bBlocked = true; Why->Pass = TEXT("sixteen hits"); }
		return false;
	}
}

bool S47Gaze::ClearTo(const AS47Web* Web, const FVector& EyeUE, const FVector& AtUE, TArrayView<UPrimitiveComponent* const> Ignore, double SlackUE)
{
	return ClearToWhy(Web, EyeUE, AtUE, Ignore, SlackUE, nullptr);
}

bool S47Gaze::ClearToWhy(const AS47Web* Web, const FVector& EyeUE, const FVector& AtUE, TArrayView<UPrimitiveComponent* const> Ignore, double SlackUE, FBlock* Why)
{
	if (Why) { const bool bNoText = Why->bNoText; *Why = FBlock(); Why->bNoText = bNoText; }
	UWorld* World = Web ? Web->GetWorld() : nullptr;
	if (!World) { if (Why) { Why->bBlocked = true; Why->Pass = TEXT("no world"); } return false; }
	// GAZE-FIX4-20261203: clear only when the triangles, the simple shapes and the line back from the thing all let it through
	return S47GazeLocal::Pass(World, Web, EyeUE, AtUE, AtUE, Ignore, SlackUE, true, false, Why)
		&& S47GazeLocal::Pass(World, Web, EyeUE, AtUE, AtUE, Ignore, SlackUE, false, false, Why)
		&& S47GazeLocal::Pass(World, Web, AtUE, EyeUE, AtUE, Ignore, SlackUE, true, true, Why);
}

// GAZE-MORE-20261204
bool S47Gaze::ClearInWorld(UWorld* World, const FVector& EyeUE, const FVector& AtUE, TArrayView<UPrimitiveComponent* const> Ignore, double SlackUE)
{
	if (!World) return false;
	return S47GazeLocal::Pass(World, nullptr, EyeUE, AtUE, AtUE, Ignore, SlackUE, true, false, nullptr)
		&& S47GazeLocal::Pass(World, nullptr, EyeUE, AtUE, AtUE, Ignore, SlackUE, false, false, nullptr)
		&& S47GazeLocal::Pass(World, nullptr, AtUE, EyeUE, AtUE, Ignore, SlackUE, true, true, nullptr);
}

S47Gaze::FSight S47Gaze::SeesScene(const AS47Web* Web, const FVector& EyeThree, const FVector& FwdThree, TArrayView<const FVector> PtsThree, double ConeDeg, double RangeM, double SlackUE, TArrayView<UPrimitiveComponent* const> Ignore)
{
	return Sees(EyeThree, FwdThree, PtsThree, ConeDeg, RangeM,
		[Web, SlackUE, Ignore](const FVector& From, const FVector& To) { return ClearTo(Web, S47Three::ToUE(From), S47Three::ToUE(To), Ignore, SlackUE); });
}

FString S47Gaze::LogLine(const FRecord& R)
{
	return FString::Printf(TEXT("S47: gaze %s %s %.1fs dist %.0fm"), *R.Id, VerdictName(R.Verdict), R.Secs, R.Dist);
}

void S47Gaze::FWatcher::Begin(const FString& InId, const FString& InKind, const FString& InPlace, int32 InNight)
{
	Id = InId; Kind = InKind; Place = InPlace; Night = InNight;
	bActive = true; Secs = 0; bGlance = false; bLookingNow = false; Dist = -1;
	BeganAt = FPlatformTime::Seconds(); EndedAt = -1;
}

void S47Gaze::FWatcher::Tick(double Dt, const FSight& S)
{
	bLookingNow = false;
	if (!bActive || !FMath::IsFinite(Dt) || Dt < 0) return;
	Dt = FMath::Min(Dt, MaxStep);
	const bool bLooked = S.bClear && S.OffDeg >= 0 && S.OffDeg <= GlanceDeg;
	if (bLooked || Dist < 0) Dist = S.Dist;
	if (!bLooked) return;
	bLookingNow = true; bGlance = true;
	if (S.OffDeg <= (S.SeenWithin > 0 ? S.SeenWithin : SeenDeg)) Secs += Dt; // GAZE-FAR-20261204: a far light's own cone (SeesLight)
}

S47Gaze::EVerdict S47Gaze::FWatcher::Verdict() const
{
	if (BeganAt >= 0 && PhotoSeenDuring(Id, Night, BeganAt, bActive || EndedAt < 0 ? 1e300 : EndedAt + PhotoAfterS)) return EVerdict::Seen;
	return VerdictOf(Secs, bGlance);
}

int32 S47Gaze::PhotoSeen(const FString& Id, int32 Night)
{
	if (Id.IsEmpty() || !S47PhotoGaze::On()) return 0;
	const double Now = FPlatformTime::Seconds();
	TArray<S47GazeLocal::FShown>& P = S47GazeLocal::PhotoShown;
	P.Add({ Id, Night, Now });
	if (P.Num() > S47GazeLocal::MaxPhotoShown) P.RemoveAt(0, P.Num() - S47GazeLocal::MaxPhotoShown);
	int32 Made = 0;
	for (FRecord& R : S47GazeLocal::Kept)
	{
		if (R.Id != Id || R.Night != Night || R.Verdict == EVerdict::Seen || !UpgradesAfter(R.EndedAt, Now)) continue;
		R.Verdict = EVerdict::Seen;
		++Made;
		UE_LOG(LogTemp, Display, TEXT("%s"), *PhotoAfterLine(Id));
		auto O = S47J::New();
		S47J::Set(O, TEXT("t"), TEXT("gaze")); S47J::Set(O, TEXT("night"), R.Night); S47J::Set(O, TEXT("id"), R.Id); S47J::Set(O, TEXT("kind"), R.Kind);
		if (!R.Place.IsEmpty()) S47J::Set(O, TEXT("place"), R.Place);
		S47J::Set(O, TEXT("verdict"), VerdictName(R.Verdict)); S47J::Set(O, TEXT("by"), TEXT("photo_after"));
		S47J::Set(O, TEXT("secs"), FMath::RoundToDouble(R.Secs * 10.) / 10.); S47J::Set(O, TEXT("dist"), FMath::RoundToDouble(R.Dist));
		S47Hive::Journal(S47J::Write(O));
	}
	return Made;
}

bool S47Gaze::PhotoSeenDuring(const FString& Id, int32 Night, double From, double To)
{
	if (S47GazeLocal::PhotoShown.IsEmpty() || Id.IsEmpty() || !S47PhotoGaze::On()) return false;
	return S47GazeLocal::PhotoShown.ContainsByPredicate([&](const S47GazeLocal::FShown& X) { return X.Id == Id && X.Night == Night && X.At >= From && X.At <= To; });
}

void S47Gaze::ForgetPhotoSeenForTest() { S47GazeLocal::PhotoShown.Reset(); }

FString S47Gaze::PhotoAfterLine(const FString& Id) { return FString::Printf(TEXT("S47: gaze %s photo seen (after)"), *Id); }

FString S47Gaze::PhotoLine(const FString& Id) { return FString::Printf(TEXT("S47: gaze %s photo seen"), *Id); }

S47Gaze::FRecord S47Gaze::FWatcher::Record() const
{
	FRecord R;
	R.Id = Id; R.Kind = Kind; R.Place = Place; R.Night = Night; R.Verdict = Verdict(); R.Secs = Secs; R.Dist = Dist; R.EndedAt = EndedAt; R.BeganAt = BeganAt;
	return R;
}

S47Gaze::EVerdict S47Gaze::FWatcher::End()
{
	const EVerdict V = Verdict();
	if (!bActive) return V;
	bActive = false; bLookingNow = false; EndedAt = FPlatformTime::Seconds();
	if (!LogOn()) return V;
	const FRecord R = Record();
	UE_LOG(LogTemp, Display, TEXT("%s"), *LogLine(R));
	Note(R);
	// The Hive's journal (S47Hive.h: one JSON object a line; dropped there when the journal is off).
	// S47HiveGameLocal::Close reads matching S47Gaze::Records() to feed the gaze verdict into the mind's outcome for the act.
	auto O = S47J::New();
	S47J::Set(O, TEXT("t"), TEXT("gaze")); S47J::Set(O, TEXT("night"), R.Night); S47J::Set(O, TEXT("id"), R.Id); S47J::Set(O, TEXT("kind"), R.Kind);
	if (!R.Place.IsEmpty()) S47J::Set(O, TEXT("place"), R.Place);
	S47J::Set(O, TEXT("verdict"), VerdictName(R.Verdict)); S47J::Set(O, TEXT("secs"), FMath::RoundToDouble(R.Secs * 10.) / 10.); S47J::Set(O, TEXT("dist"), FMath::RoundToDouble(R.Dist));
	S47Hive::Journal(S47J::Write(O));
	return V;
}

// GAZE-RATE-20261205 (N-38)
namespace S47GazeLocal
{
	TAutoConsoleVariable<int32> CvGazeRate(TEXT("s47.perf.GazeRate"), 1, TEXT("GAZE-RATE-20261205 (RANKING-4 N-38): 1 the sight lines of the acts held over time (the mesa lights, the big night's outline, the array's and the service door's watch, the craft on the horizon) are traced 10 times a second, the last sight given to the gaze count between (seconds still counted every frame: a verdict within 0.1 s), and the dishes' and the craft's part lists kept instead of built each frame. Log: S47: gaze: sampled 10 Hz (<n> watchers). 0: traced every frame, the lists built every frame, as before."));
	uint64 SampledFrame = 0;
	int32 SampledNow = 0, SampledLogged = 0;
	double SampledNextLog = 0;
	void NoteSampled()
	{
		const uint64 F = GFrameCounter;
		if (F != SampledFrame)
		{
			if (F > SampledFrame + 1) SampledLogged = 0; // (a gap with none: the next count is new)
			else if (SampledNow > 0 && SampledNow != SampledLogged && FPlatformTime::Seconds() >= SampledNextLog)
			{
				UE_LOG(LogTemp, Display, TEXT("S47: gaze: sampled %.0f Hz (%d watchers)"), 1. / S47Gaze::SampleEvery, SampledNow);
				SampledLogged = SampledNow; SampledNextLog = FPlatformTime::Seconds() + 1.;
			}
			SampledFrame = F; SampledNow = 0;
		}
		++SampledNow;
	}
}

namespace S47GazeLocal
{
	TAutoConsoleVariable<int32> CvActStart(TEXT("s47.perf.ActStart"), 1, TEXT("N-47 (RANKING-5): 1 the hitches when an act starts are taken out with the same result: the big night's outline trace without building the blocker's text, the craft's horizon scan spread over three frames (the craft shows up to two frames later), the pass curve's lamp list kept per area instead of an object scan on the first frame of a pass, its buffers reused. With -S47TimeLog one line per act: S47: perf: act start <act> <ms> ms. 0: as before."));
}
bool S47Gaze::ActStartOn() { return S47GazeLocal::CvActStart.GetValueOnGameThread() != 0; }
void S47Gaze::LogActStart(const TCHAR* Act, double Ms)
{
	static const bool bLog = FParse::Param(FCommandLine::Get(), TEXT("S47TimeLog"));
	if (bLog && ActStartOn()) UE_LOG(LogTemp, Display, TEXT("S47: perf: act start %s %.1f ms"), Act, Ms);
}

bool S47Gaze::RateOn() { return S47GazeLocal::CvGazeRate.GetValueOnGameThread() != 0; }

bool S47Gaze::FSampled::DueWith(bool bOn, double Dt, double Every) const
{
	if (!bOn || !bHave) return true;
	const double D = FMath::IsFinite(Dt) && Dt > 0 ? Dt : 0.;
	return Since + D >= Every - 1e-6;
}

void S47Gaze::FSampled::Step(bool bDue, double Dt, double Every)
{
	const double D = FMath::IsFinite(Dt) && Dt > 0 ? Dt : 0.;
	if (!bDue) { Since += D; return; }
	// drawn: the remainder kept (draws on the 0.1 s marks, not drifting late by a frame each), from 0 for the first draw
	const double S = Since + D;
	Since = bHave && Every > 0 && S >= Every - 1e-6 ? FMath::Max(0., S - Every * FMath::FloorToDouble((S + 1e-6) / Every)) : 0.;
}

bool S47Gaze::FSampled::Due(double Dt, double Every)
{
	const bool bOn = RateOn();
	const bool bDue = DueWith(bOn, Dt, Every);
	Step(bDue, Dt, Every);
	if (bOn) S47GazeLocal::NoteSampled();
	return bDue;
}

bool S47Gaze::FParts::Fresh(const void* InOwner) const
{
	if (!bSet || Raw.Num() == 0 || InOwner != Owner || !RateOn()) return false; // (none yet: asked again, cheap)
	for (const TWeakObjectPtr<UPrimitiveComponent>& W : Weak) if (!W.IsValid()) return false;
	return true;
}

void S47Gaze::FParts::Set(const void* InOwner, TArrayView<UPrimitiveComponent* const> Parts)
{
	Reset();
	Owner = InOwner; bSet = true;
	for (UPrimitiveComponent* C : Parts) { Raw.Add(C); Weak.Add(C); }
}

S47Gaze::FWatcher& S47Gaze::Watch(const FString& Key, const TCHAR* Kind, const FString& Place, int32 Night)
{
	FWatcher& W = S47GazeLocal::Keyed.FindOrAdd(Key);
	if (W.bActive && W.Night != Night) W.End(); // (another night's, never closed: its line now)
	if (!W.bActive) W.Begin(Key, Kind, Place, Night);
	return W;
}

S47Gaze::FWatcher* S47Gaze::Find(const FString& Key)
{
	FWatcher* W = S47GazeLocal::Keyed.Find(Key);
	return W && W->bActive ? W : nullptr;
}

bool S47Gaze::Close(const FString& Key)
{
	FWatcher* W = S47GazeLocal::Keyed.Find(Key);
	if (!W || !W->bActive) return false;
	W->End();
	S47GazeLocal::Keyed.Remove(Key);
	return true;
}

void S47Gaze::ClosePrefix(const TCHAR* Prefix, bool bQuiet)
{
	for (auto It = S47GazeLocal::Keyed.CreateIterator(); It; ++It)
	{
		if (!It.Key().StartsWith(Prefix)) continue;
		if (!bQuiet) It.Value().End();
		It.RemoveCurrent();
	}
}

void S47Gaze::Note(const FRecord& R)
{
	TArray<FRecord>& K = S47GazeLocal::Kept;
	K.Add(R);
	if (K.Num() > S47GazeLocal::MaxKept) K.RemoveAt(0, K.Num() - S47GazeLocal::MaxKept);
}

const TArray<S47Gaze::FRecord>& S47Gaze::Records() { return S47GazeLocal::Kept; }

void S47Gaze::ResetSession()
{
	S47GazeLocal::Kept.Reset();
	S47GazeLocal::Keyed.Reset();
	S47GazeLocal::PhotoShown.Reset();
	S47GazeLocal::SampledFrame = 0;
	S47GazeLocal::SampledNow = 0;
	S47GazeLocal::SampledLogged = 0;
	S47GazeLocal::SampledNextLog = 0;
}

FString S47Gaze::Readout()
{
	const TArray<FRecord>& K = S47GazeLocal::Kept;
	if (!LogOn()) return TEXT("off (s47.gaze.Log 0)");
	if (K.IsEmpty()) return TEXT("nothing watched yet in this session");
	const int32 Night = K.Last().Night;
	TArray<FString> Parts;
	int32 N[3] = { 0, 0, 0 };
	for (const FRecord& R : K)
	{
		if (R.Night != Night) continue;
		++N[int32(R.Verdict)];
		Parts.Add(FString::Printf(TEXT("%s %s %.1fs %.0fm"), *R.Id, VerdictName(R.Verdict), R.Secs, R.Dist));
	}
	while (Parts.Num() > 12) Parts.RemoveAt(0);
	return FString::Printf(TEXT("night %d: seen %d, glimpsed %d, missed %d / %s"), Night, N[2], N[1], N[0], *FString::Join(Parts, TEXT("; ")));
}

bool S47Gaze::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s gaze: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	const FVector Eye(0, 0, 0), Fwd(1, 0, 0);
	{
		const bool Glass[] = { true, true }, Wall[] = { true, false };
		Check(SlotsSeeThrough(Glass) && !SlotsSeeThrough(Wall) && !SlotsSeeThrough(TArrayView<const bool>()),
			TEXT("a part is looked through only when every slot is glass or haze (a wall with a glass slot is a wall: GAZE-FIX4)"));
	}
	// GAZE-HIDDEN-20261203
	{
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.gaze.SkipHidden"));
		Check(ProxyToEye(true, false, false) && ProxyToEye(true, true, true) && !ProxyToEye(true, true, false) && !ProxyToEye(false, false, false) && !ProxyToEye(false, true, true)
			&& Cv && FCString::Atoi(*Cv->GetDefaultValue()) == 1,
			TEXT("only a hidden look or pick proxy (tagged) is looked past; a hidden untagged part (a wall's collider) and a drawn one still stop the line (s47.gaze.SkipHidden 1 by default)"));
	}
	// angles
	Check(FMath::IsNearlyEqual(OffDeg(Eye, Fwd, FVector(10, 0, 0)), 0., 1e-6) && FMath::IsNearlyEqual(OffDeg(Eye, Fwd, FVector(0, 10, 0)), 90., 1e-6)
		&& FMath::IsNearlyEqual(OffDeg(Eye, Fwd, FVector(-10, 0, 0)), 180., 1e-6) && OffDeg(Eye, Fwd, Eye) < 0 && OffDeg(Eye, FVector::ZeroVector, FVector(1, 0, 0)) < 0,
		TEXT("the angle off the view: 0 ahead, 90 beside, 180 behind, none for no line"));
	const auto Ahead = [](double Deg, double Dist) { const double R = FMath::DegreesToRadians(Deg); return FVector(FMath::Cos(R) * Dist, FMath::Sin(R) * Dist, 0); };
	const auto AllClear = [](const FVector&, const FVector&) { return true; };
	const auto NoneClear = [](const FVector&, const FVector&) { return false; };
	// cone and range bounds
	{
		const FVector In[] = { Ahead(14.9, 20) }, Edge[] = { Ahead(34.9, 20) }, Out[] = { Ahead(35.5, 20) }, Far[] = { Ahead(0, 301) };
		const FSight A = Sees(Eye, Fwd, In, GlanceDeg, 300, AllClear), B = Sees(Eye, Fwd, Edge, GlanceDeg, 300, AllClear);
		const FSight C = Sees(Eye, Fwd, Out, GlanceDeg, 300, AllClear), D = Sees(Eye, Fwd, Far, GlanceDeg, 300, AllClear);
		Check(A.bClear && A.OffDeg <= SeenDeg && B.bClear && B.OffDeg > SeenDeg && !C.bClear && !C.bInCone && C.OffDeg > GlanceDeg && !D.bClear && !D.bInCone,
			TEXT("inside 15 degrees, inside 35, past 35 and past the range are told apart"));
	}
	// blocked sight, and the three points: a blocked head still seen by its clear feet
	{
		const FVector Body[] = { Ahead(4, 20), Ahead(3, 20) + FVector(0, 0, 1), Ahead(2, 20) + FVector(0, 0, 2) };
		int32 Asked = 0;
		const FSight Blocked = Sees(Eye, Fwd, Body, GlanceDeg, 300, [&Asked](const FVector&, const FVector&) { ++Asked; return false; });
		const FSight FeetOnly = Sees(Eye, Fwd, Body, GlanceDeg, 300, [&Body](const FVector&, const FVector& To) { return To.Equals(Body[0]); });
		const FVector Behind[] = { Ahead(120, 20) };
		int32 AskedBehind = 0;
		Sees(Eye, Fwd, Behind, GlanceDeg, 300, [&AskedBehind](const FVector&, const FVector&) { ++AskedBehind; return true; });
		Check(!Blocked.bClear && Asked == 3 && FeetOnly.bClear && FeetOnly.Point == 0 && AskedBehind == 0 && !Sees(Eye, Fwd, Body, GlanceDeg, 300, NoneClear).bClear,
			TEXT("a blocked line is not sight; any one of feet, waist and head clear is; nothing out of the cone is traced"));
	}
	// verdict thresholds
	{
		const auto Run = [&](double Deg, double Secs, bool bClear)
		{
			FWatcher W; W.Begin(TEXT("test"), TEXT("test"), FString(), 1);
			FSight S; S.OffDeg = Deg; S.Dist = 20; S.bInCone = Deg <= GlanceDeg; S.bClear = bClear && Deg <= GlanceDeg;
			for (double T = 0; T < Secs - 1e-9; T += .1) W.Tick(.1, S);
			return W.Verdict();
		};
		Check(Run(10, 1.2, true) == EVerdict::Seen && Run(10, .5, true) == EVerdict::Glimpsed && Run(25, 3, true) == EVerdict::Glimpsed
			&& Run(50, 3, true) == EVerdict::Missed && Run(10, 3, false) == EVerdict::Missed && Run(10, 0, true) == EVerdict::Missed,
			TEXT("seen at 1 s within 15 degrees; under that, or within 35, glimpsed; blocked or never looked at, missed"));
		FWatcher Hitch; Hitch.Begin(TEXT("test"), TEXT("test"), FString(), 1);
		FSight Ahead10; Ahead10.OffDeg = 10; Ahead10.Dist = 20; Ahead10.bInCone = true; Ahead10.bClear = true;
		Hitch.Tick(3., Ahead10);
		Check(Hitch.Verdict() == EVerdict::Glimpsed && FMath::IsNearlyEqual(Hitch.Secs, MaxStep), TEXT("a long frame counts MaxStep at most: a hitch is no look"));
		Check(VerdictOf(1., false) == EVerdict::Seen && VerdictOf(.99, false) == EVerdict::Glimpsed && VerdictOf(0, true) == EVerdict::Glimpsed && VerdictOf(0, false) == EVerdict::Missed,
			TEXT("the verdict's bounds"));
		FRecord R; R.Id = TEXT("farm:mesa_light"); R.Verdict = EVerdict::Seen; R.Secs = 2.42; R.Dist = 318.6;
		Check(LogLine(R) == TEXT("S47: gaze farm:mesa_light seen 2.4s dist 319m"), TEXT("the log line's form"));
	}
	{
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.gaze.Log"));
		Check(Cv && FCString::Atoi(*Cv->GetDefaultValue()) == 1, TEXT("s47.gaze.Log is there, 1 by default"));
	}
	// GAZE-FAR-20261204 (N-02): the far lights, in named parts
	{
		const auto Lights = [&](double DegMid, double DistM, TArray<FVector>& Pts)
		{
			const FVector Mid = Ahead(DegMid, DistM) + FVector(0, 0, 25);
			Pts = { Mid, Mid + FVector(0, 22, 0), Mid - FVector(0, 22, 0) };
			return Mid;
		};
		const auto Watch2s = [](const FSight& S) { FWatcher W; W.Begin(TEXT("test"), TEXT("test"), FString(), 1); for (int32 I = 0; I < 20; ++I) W.Tick(.1, S); return W.Verdict(); };
		// part 1: the Peak's case (313 m, its middle 28 degrees off the view, beside the middle on the screen)
		TArray<FVector> Pts;
		const FVector Mid = Lights(28, 313, Pts);
		const FSight Far = SeesLightWith(true, Eye, Fwd, Mid, 30, Pts, 1000, 1, AllClear), Old = SeesLightWith(false, Eye, Fwd, Mid, 30, Pts, 1000, 1, AllClear);
		Check(Far.bClear && Far.SeenWithin == FarSeenDeg && Far.OffDeg > SeenDeg && Far.OffDeg <= FarSeenDeg && FMath::IsNearlyEqual(Far.Dist, FVector::Dist(Eye, Mid), 1e-6)
			&& Watch2s(Far) == EVerdict::Seen && Watch2s(Old) == EVerdict::Glimpsed && Old.SeenWithin < 0,
			FString::Printf(TEXT("far lights part 1: lights 313 m off, 28 degrees beside the view, 2 s: seen with s47.gaze.FarLights 1 (%.1f degrees by their size), glimpsed with 0 (%.1f, as before)"), Far.OffDeg, Old.OffDeg));
		// part 2: near things keep the old contract (a figure 20 m off: the very same sight as Sees, whatever the switch)
		const FVector Body[] = { Ahead(20, 20), Ahead(20, 20) + FVector(0, 0, 1), Ahead(20, 20) + FVector(0, 0, 1.7) };
		const FSight NearNew = SeesLightWith(true, Eye, Fwd, Body[1], 1, Body, 300, 1, AllClear), NearOld = Sees(Eye, Fwd, Body, GlanceDeg, 300, AllClear);
		Check(NearNew.SeenWithin < 0 && NearNew.Point == NearOld.Point && NearNew.OffDeg == NearOld.OffDeg && NearNew.bClear == NearOld.bClear && Watch2s(NearNew) == EVerdict::Glimpsed,
			TEXT("far lights part 2: under 150 m nothing changes (a figure 20 degrees off for 2 s is glimpsed, as before)"));
		// part 3: bounds: out of the glance cone, past the range, blocked
		TArray<FVector> PtsOut, PtsMid;
		const FVector MidOut = Lights(50, 313, PtsOut), MidBlk = Lights(10, 313, PtsMid);
		const FSight Out = SeesLightWith(true, Eye, Fwd, MidOut, 30, PtsOut, 1000, 1, AllClear), Past = SeesLightWith(true, Eye, Fwd, Mid, 30, Pts, 300, 1, AllClear);
		const FSight Blocked = SeesLightWith(true, Eye, Fwd, MidBlk, 30, PtsMid, 1000, 1, NoneClear);
		const FSight EndOnly = SeesLightWith(true, Eye, Fwd, MidBlk, 30, PtsMid, 1000, 1, [&PtsMid](const FVector&, const FVector& To) { return To.Equals(PtsMid[2]); });
		Check(!Out.bInCone && !Out.bClear && Watch2s(Out) == EVerdict::Missed && !Past.bInCone && !Past.bClear && !Blocked.bClear && Watch2s(Blocked) == EVerdict::Missed
			&& EndOnly.bClear && EndOnly.Point == 2 && Watch2s(EndOnly) == EVerdict::Seen,
			TEXT("far lights part 3: 50 degrees off, past the range or behind a mesa: not seen; one clear end of the line is enough"));
		// part 4: the size on the screen, and the centimetres of Unreal's callers
		const FVector MidUE = Mid * 100.;
		TArray<FVector> PtsUE; for (const FVector& P : Pts) PtsUE.Add(P * 100.);
		const FSight Cm = SeesLightWith(true, Eye, Fwd, MidUE, 30, PtsUE, 100000, 100, AllClear);
		Check(FMath::IsNearlyEqual(LightOffDeg(Eye, Fwd, Ahead(20, 100), 0), 20., 1e-6) && FMath::IsNearlyEqual(LightOffDeg(Eye, Fwd, Ahead(20, 100), 100), 0., 1e-6)
			&& LightOffDeg(Eye, Fwd, Eye, 5) < 0 && FMath::IsNearlyEqual(Cm.OffDeg, Far.OffDeg, 1e-6) && Cm.bClear && Cm.SeenWithin == FarSeenDeg,
			TEXT("far lights part 4: the angle less the angular radius (never under 0), the same in centimetres as in metres"));
		IConsoleVariable* CvF = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.gaze.FarLights"));
		IConsoleVariable* CvM = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.gaze.More"));
		Check(CvF && FCString::Atoi(*CvF->GetDefaultValue()) == 1 && CvM && FCString::Atoi(*CvM->GetDefaultValue()) == 1, TEXT("s47.gaze.FarLights and s47.gaze.More are there, 1 by default"));
	}
	// GAZE-RATE-20261205 (N-38): the same watcher fed every frame and drawn at 10 Hz (the last sight held between), in named parts
	{
		// an 8 s script: away, looked at (10 deg), blocked, a glance (25 deg), looked at again, beside (40 deg), away
		const auto At = [](double T)
		{
			FSight S; S.Dist = 300;
			const double Deg = T < .55 ? 60. : T < 1.73 ? 10. : T < 2.9 ? 8. : T < 3.37 ? 25. : T < 4.76 ? 5. : T < 6.2 ? 40. : 70.;
			S.OffDeg = Deg; S.bInCone = Deg <= GlanceDeg; S.bClear = S.bInCone && !(T >= 1.73 && T < 2.9);
			return S;
		};
		const auto Play = [&At](bool bSampled, double (*DtAt)(int32), double Until, double& OutSecs, int32& OutDraws)
		{
			FWatcher W; W.Begin(TEXT("test"), TEXT("test"), FString(), 1);
			FSampled Smp; OutDraws = 0;
			double T = 0;
			for (int32 I = 0; T < Until - 1e-9 && I < 100000; ++I)
			{
				const double Dt = DtAt(I);
				const bool bDue = Smp.DueWith(bSampled, Dt);
				Smp.Step(bDue, Dt);
				if (bDue) { Smp.Keep(At(T)); ++OutDraws; }
				W.Tick(Dt, Smp.Last);
				T += Dt;
			}
			OutSecs = W.Secs;
			return W.Verdict();
		};
		double (*Even)(int32) = [](int32) { return 1. / 60.; };
		double (*Rough)(int32) = [](int32 I) { return (I % 7 == 3 ? 3. : I % 3 == 0 ? .7 : 1.1) / 60.; }; // 20 to 85 frames a second
		double S60 = 0, S10 = 0, R60 = 0, R10 = 0;
		int32 D60 = 0, D10 = 0, DR60 = 0, DR10 = 0;
		const EVerdict V60 = Play(false, Even, 8., S60, D60), V10 = Play(true, Even, 8., S10, D10);
		const EVerdict VR60 = Play(false, Rough, 8., R60, DR60), VR10 = Play(true, Rough, 8., R10, DR10);
		Check(V60 == V10 && V60 == EVerdict::Seen && FMath::Abs(S60 - S10) <= SampleEvery + 1e-6 && D60 >= 470 && D10 >= 70 && D10 <= 82,
			FString::Printf(TEXT("rate part 1: an 8 s script at 60 frames a second, every frame against 10 a second: %s %.2f s (%d draws) and %s %.2f s (%d draws), within 0.1 s"),
				VerdictName(V60), S60, D60, VerdictName(V10), S10, D10));
		Check(VR60 == VR10 && FMath::Abs(R60 - R10) <= SampleEvery + 1e-6 && DR10 < DR60 / 3,
			FString::Printf(TEXT("rate part 2: the same with uneven frames (20 to 85 a second): %.2f s against %.2f s (%d against %d draws)"), R60, R10, DR60, DR10));
		// part 3: the thresholds (1 s seen, the 5 s outline hold): the sampled count crosses them within one draw of the every-frame count
		const auto Cross = [](bool bSampled, double Need, double LookFrom)
		{
			FWatcher W; W.Begin(TEXT("test"), TEXT("test"), FString(), 1);
			FSampled Smp; FSight Look; Look.OffDeg = 5; Look.Dist = 300; Look.bInCone = true; Look.bClear = true;
			double T = 0;
			for (int32 I = 0; I < 2000; ++I)
			{
				const double Dt = 1. / 60.;
				const bool bDue = Smp.DueWith(bSampled, Dt); Smp.Step(bDue, Dt);
				if (bDue) Smp.Keep(T >= LookFrom ? Look : FSight());
				W.Tick(Dt, Smp.Last); T += Dt;
				if (W.Secs >= Need - 1e-9) return T;
			}
			return -1.;
		};
		bool bCross = true; FString Worst; double WorstGap = -1;
		for (const double Need : { SeenSecs, 5. }) for (const double From : { .02, .51, 1.234, 2.95 })
		{
			const double A = Cross(false, Need, From), B = Cross(true, Need, From);
			bCross &= A > 0 && B > 0 && B >= A - 1e-6 && B - A <= SampleEvery + 1. / 60. + 1e-6;
			if (B - A > WorstGap) { WorstGap = B - A; Worst = FString::Printf(TEXT("largest gap %.3f s: %.0f s from %.2f, %.3f against %.3f"), WorstGap, Need, From, A, B); }
		}
		Check(bCross, FString::Printf(TEXT("rate part 3: 1 s and 5 s of looking are reached at most one draw later than counted every frame (%s)"), *Worst));
		// part 4: the switch, and the first draw at once
		FSampled Fresh; FSampled Kept; Kept.Keep(FSight()); Kept.Since = .05;
		IConsoleVariable* CvR = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.perf.GazeRate"));
		Check(Fresh.DueWith(true, 0.) && Kept.DueWith(false, .001) && !Kept.DueWith(true, .03) && Kept.DueWith(true, .05) && CvR && FCString::Atoi(*CvR->GetDefaultValue()) == 1,
			TEXT("rate part 4: drawn at once when nothing is kept, every frame with s47.perf.GazeRate 0, else after 0.1 s (1 by default)"));
	}
	// ResetSession: clears kept records, active keyed watches and photo-seen proof across New/Load/Continue
	{
		const TArray<FRecord> WasKept = S47GazeLocal::Kept;
		const TMap<FString, FWatcher> WasKeyed = S47GazeLocal::Keyed;
		const TArray<S47GazeLocal::FShown> WasPhoto = S47GazeLocal::PhotoShown;
		FRecord Rec; Rec.Id = TEXT("test:reset_rec"); Rec.Night = 5; Rec.Verdict = EVerdict::Seen;
		Note(Rec);
		Watch(TEXT("test:reset_watch"), TEXT("figure"), TEXT("saro"), 5);
		const bool bPhotoTestOn = S47PhotoGaze::On();
		if (bPhotoTestOn) PhotoSeen(TEXT("test:reset_photo"), 5);
		const bool bBefore = !Records().IsEmpty() && Find(TEXT("test:reset_watch")) != nullptr
			&& (!bPhotoTestOn || PhotoSeenDuring(TEXT("test:reset_photo"), 5, 0., 1e300));
		ResetSession();
		const bool bAfter = Records().IsEmpty() && Find(TEXT("test:reset_watch")) == nullptr
			&& !PhotoSeenDuring(TEXT("test:reset_photo"), 5, 0., 1e300);
		S47GazeLocal::Kept = WasKept;
		S47GazeLocal::Keyed = WasKeyed;
		S47GazeLocal::PhotoShown = WasPhoto;
		Check(bBefore && bAfter, TEXT("ResetSession clears kept records, active watches and photo-seen memory"));
	}
	return bOk;
}

// GAZE-HIDDEN-20261203: the proxy rule against real traces.
bool S47Gaze::TraceSelfTest(UWorld* World, TArray<FString>& Lines)
{
	if (!World) { Lines.Add(TEXT("ok gaze traces: skipped (no world)")); return true; }
	FActorSpawnParameters Sp; Sp.ObjectFlags |= RF_Transient; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Far(0, 0, -4.e6); // (40 km under the world: nothing of the game near it)
	AActor* A = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Far), Sp);
	if (!A) { Lines.Add(TEXT("ok gaze traces: skipped (no test actor)")); return true; }
	// three lanes 10 m apart, each a box 50 cm across 5 m in front of a point 10 m from the eye
	auto Box = [&](int32 Lane, bool bHidden, bool bTagged)
	{
		UBoxComponent* B = NewObject<UBoxComponent>(A);
		B->SetBoxExtent(FVector(25));
		B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		B->SetCollisionResponseToAllChannels(ECR_Ignore);
		B->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		if (bTagged) B->ComponentTags.Add(LookProxyTag);
		B->SetWorldLocation(Far + FVector(500, Lane * 1000., 0));
		B->RegisterComponent();
		B->SetHiddenInGame(bHidden); B->SetVisibility(!bHidden);
		return B;
	};
	Box(0, false, false); Box(1, true, false); Box(2, true, true);
	auto Clear = [&](int32 Lane)
	{
		const FVector Eye = Far + FVector(0, Lane * 1000., 0), At = Far + FVector(1000, Lane * 1000., 0);
		return S47GazeLocal::Pass(World, nullptr, Eye, At, At, TArrayView<UPrimitiveComponent* const>(), 60., true, false, nullptr)
			&& S47GazeLocal::Pass(World, nullptr, Eye, At, At, TArrayView<UPrimitiveComponent* const>(), 60., false, false, nullptr)
			&& S47GazeLocal::Pass(World, nullptr, At, Eye, At, TArrayView<UPrimitiveComponent* const>(), 60., true, true, nullptr);
	};
	bool bOk = true;
	const bool bDrawn = Clear(0);
	if (bDrawn) Lines.Add(TEXT("ok gaze traces: skipped (the world's traces did not meet the test boxes yet)"));
	else
	{
		const bool bHidden = Clear(1), bProxy = Clear(2);
		bOk = !bHidden && bProxy == SkipHiddenOn();
		Lines.Add(FString::Printf(TEXT("%s gaze traces: a drawn box stops the line; a hidden untagged box (a wall's collider) stops it (%s); a hidden look proxy (tagged) is looked past with s47.gaze.SkipHidden 1 (%s)"),
			bOk ? TEXT("ok") : TEXT("FAIL"), bHidden ? TEXT("NOT stopped") : TEXT("stopped"), bProxy ? TEXT("looked past") : TEXT("stopped")));
	}
	A->Destroy();
	return bOk;
}
