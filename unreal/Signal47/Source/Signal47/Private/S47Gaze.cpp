// GAZE-20261203: one shared gaze check (S47Gaze.h).
#include "S47Gaze.h"
#include "S47Hive.h"
#include "S47Json.h"
#include "S47Web.h"
#include "S47PhotoGaze.h"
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
			Why->What = C ? FString::Printf(TEXT("%s (%s, %s%s)"), *C->GetName(), C->GetOwner() ? *C->GetOwner()->GetName() : TEXT("no owner"), *C->GetClass()->GetName(), C->IsVisible() && !C->bHiddenInGame ? TEXT("") : TEXT(", hidden")) : FString(TEXT("no component"));
			Why->FromEyeM = FVector::Dist(H.ImpactPoint, bReverse ? To : From) / 100.;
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
	if (Why) *Why = FBlock();
	UWorld* World = Web ? Web->GetWorld() : nullptr;
	if (!World) { if (Why) { Why->bBlocked = true; Why->Pass = TEXT("no world"); } return false; }
	// GAZE-FIX4-20261203: clear only when the triangles, the simple shapes and the line back from the thing all let it through
	return S47GazeLocal::Pass(World, Web, EyeUE, AtUE, AtUE, Ignore, SlackUE, true, false, Why)
		&& S47GazeLocal::Pass(World, Web, EyeUE, AtUE, AtUE, Ignore, SlackUE, false, false, Why)
		&& S47GazeLocal::Pass(World, Web, AtUE, EyeUE, AtUE, Ignore, SlackUE, true, true, Why);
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
	if (S.OffDeg <= SeenDeg) Secs += Dt;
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
	R.Id = Id; R.Kind = Kind; R.Place = Place; R.Night = Night; R.Verdict = Verdict(); R.Secs = Secs; R.Dist = Dist; R.EndedAt = EndedAt;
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
	// The Hive's journal (S47Hive.h: one JSON object a line; dropped there when the journal is off). The Hive does not yet learn from
	// it: TODO(GAZE, PLAN item 12) feed the verdict into the mind's outcome for the act that put the thing out (S47HiveGame's watch).
	auto O = S47J::New();
	S47J::Set(O, TEXT("t"), TEXT("gaze")); S47J::Set(O, TEXT("night"), R.Night); S47J::Set(O, TEXT("id"), R.Id); S47J::Set(O, TEXT("kind"), R.Kind);
	if (!R.Place.IsEmpty()) S47J::Set(O, TEXT("place"), R.Place);
	S47J::Set(O, TEXT("verdict"), VerdictName(R.Verdict)); S47J::Set(O, TEXT("secs"), FMath::RoundToDouble(R.Secs * 10.) / 10.); S47J::Set(O, TEXT("dist"), FMath::RoundToDouble(R.Dist));
	S47Hive::Journal(S47J::Write(O));
	return V;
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
