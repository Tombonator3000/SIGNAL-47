// PHOTO-GAZE-20261203: a photograph proves the gaze (S47PhotoGaze.h).
#include "S47PhotoGaze.h"
#include "S47Album.h"
#include "S47PhotoOwn.h"
#include "S47FieldCamera.h"
#include "S47PhotoLoop.h"
#include "S47Web.h"
#include "Components/PrimitiveComponent.h"
#include "CoreGlobals.h"
#include "HAL/IConsoleManager.h"

namespace S47PhotoGazeLocal
{
	TAutoConsoleVariable<int32> CvGazeProof(TEXT("s47.photo.GazeProof"), 1, TEXT("PHOTO-GAZE-20261203 (NattForNatt PLAN item 7): 1 a frame taken while a watched thing stands (farm:mesa_light, farm:lamp_edge, a place's lit thing) and lies in the camera's own frame with a clear line from the lens is a seen photograph of it: kept on the frame (saved), its grade one step up (never past CLOSE), SEEN on the developed print, that night's gaze verdict seen and the line \"S47: gaze <id> photo seen\". A frame of the direction alone gets nothing. 0: exactly as before."));
	struct FStand
	{
		FString Id;
		int32 Night = 0;
		TArray<FVector, TInlineAllocator<4>> Pts;
		double Range = 0, Slack = 60;
		TArray<TWeakObjectPtr<UPrimitiveComponent>, TInlineAllocator<16>> Ignore;
		bool bIndoors = false, bOwnTarget = false;
		uint64 Frame = 0;
	};
	TArray<FStand>& List() { static TArray<FStand> L; return L; }
	constexpr int32 MostStanding = 16;
}

bool S47PhotoGaze::On() { return S47PhotoGazeLocal::CvGazeProof.GetValueOnGameThread() != 0; }

void S47PhotoGaze::Stands(const FString& Id, int32 Night, TArrayView<const FVector> PointsUE, double RangeUE, double SlackUE, TArrayView<UPrimitiveComponent* const> Ignore, bool bIndoors, bool bOwnTarget)
{
	using namespace S47PhotoGazeLocal;
	if (!On() || Id.IsEmpty() || PointsUE.Num() == 0) return;
	TArray<FStand>& L = List();
	FStand* S = L.FindByPredicate([&Id](const FStand& X) { return X.Id == Id; });
	if (!S)
	{
		L.RemoveAll([](const FStand& X) { return GFrameCounter > X.Frame + StaleFrames; });
		if (L.Num() >= MostStanding) L.RemoveAt(0);
		S = &L.AddDefaulted_GetRef();
		S->Id = Id;
	}
	S->Night = Night; S->Range = RangeUE; S->Slack = SlackUE; S->bIndoors = bIndoors; S->bOwnTarget = bOwnTarget; S->Frame = GFrameCounter;
	S->Pts.Reset(); S->Pts.Append(PointsUE.GetData(), FMath::Min(PointsUE.Num(), 4));
	S->Ignore.Reset();
	for (UPrimitiveComponent* C : Ignore) if (C && S->Ignore.Num() < 16) S->Ignore.Add(C);
}

void S47PhotoGaze::Withdraw(const FString& Id)
{
	using namespace S47PhotoGazeLocal;
	List().RemoveAll([&](const FStand& Stand) { return Stand.Id == Id; });
}

bool S47PhotoGaze::InFrame(const FVector& EyeUE, const FRotator& Rot, double VFovDeg, double Aspect, const FVector& AtUE)
{
	// US47FieldCamera::Project's own division: the camera looks along +X, right +Y, up +Z
	const FVector L = Rot.UnrotateVector(AtUE - EyeUE);
	if (L.X <= KINDA_SMALL_NUMBER || !FMath::IsFinite(VFovDeg) || VFovDeg <= 0 || VFovDeg >= 179 || Aspect <= 0) return false;
	const double TanV = FMath::Tan(VFovDeg * UE_DOUBLE_PI / 360.), TanH = TanV * Aspect;
	const double U = ((L.Y / L.X) / TanH + 1.) / 2., V = (1. - (L.Z / L.X) / TanV) / 2.;
	return U >= FrameMargin && U <= 1. - FrameMargin && V >= FrameMargin && V <= 1. - FrameMargin;
}

double S47PhotoGaze::FrameConeDeg(double VFovDeg, double Aspect)
{
	const double TanV = FMath::Tan(FMath::Clamp(VFovDeg, 1., 178.) * UE_DOUBLE_PI / 360.), TanH = TanV * FMath::Max(Aspect, .01);
	return FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(TanV * TanV + TanH * TanH)));
}

S47Gaze::FSight S47PhotoGaze::Proves(const FVector& EyeUE, const FRotator& Rot, double VFovDeg, double Aspect, TArrayView<const FVector> PointsUE, double RangeUE, S47Gaze::FClear Clear)
{
	const double Cone = FrameConeDeg(VFovDeg, Aspect);
	return S47Gaze::Sees(EyeUE, Rot.Vector(), PointsUE, Cone, RangeUE,
		[&](const FVector& From, const FVector& To) { return InFrame(EyeUE, Rot, VFovDeg, Aspect, To) && Clear(From, To); });
}

int32 S47PhotoGaze::LiftFor(int32 Grade, bool bSeen, bool bRule)
{
	if (!bRule || !bSeen || Grade < S47PhotoLoop::GradeFaint) return Grade;
	return FMath::Min(Grade + 1, S47PhotoLoop::GradeClose);
}

namespace S47PhotoGazeLocal
{
	S47Gaze::FSight Sight(const AS47Web* Web, const US47FieldCamera& F, const FStand& S)
	{
		const double Aspect = double(US47FieldCamera::PHOTO_W) / double(US47FieldCamera::PHOTO_H), VFov = F.LensFov();
		TArray<UPrimitiveComponent*, TInlineAllocator<16>> Ign;
		for (const TWeakObjectPtr<UPrimitiveComponent>& W : S.Ignore) if (UPrimitiveComponent* C = W.Get()) Ign.Add(C);
		const double Slack = S.Slack;
		return S47PhotoGaze::Proves(F.PhotoLoc, F.PhotoRot, VFov, Aspect, S.Pts, S.Range,
			[Web, &Ign, Slack](const FVector& From, const FVector& To) { return S47Gaze::ClearTo(Web, From, To, Ign, Slack); });
	}
}

bool S47PhotoGaze::InSight(const AS47Web* Web, const US47FieldCamera& F, const FString& Id)
{
	using namespace S47PhotoGazeLocal;
	if (!On() || !Web) return false;
	const auto* S = List().FindByPredicate([&Id](const FStand& X) { return X.Id == Id; });
	return S && S->bOwnTarget && !S->bIndoors && GFrameCounter <= S->Frame + StaleFrames && Sight(Web, F, *S).bClear;
}

FString S47PhotoGaze::Seen(const AS47Web* Web, const US47FieldCamera& F, TArrayView<const TPair<FString, FVector2D>> Targets)
{
	using namespace S47PhotoGazeLocal;
	if (!On() || !Web) return FString();
	TArray<FStand>& L = List();
	L.RemoveAll([](const FStand& X) { return GFrameCounter > X.Frame + StaleFrames; });
	if (L.IsEmpty()) return FString();
	const FStand* Best = nullptr;
	double BestOff = 0;
	for (const FStand& S : L)
	{
		if (S.bIndoors) { UE_LOG(LogTemp, Display, TEXT("S47: photo gaze %s: not shown (indoors)"), *S.Id); continue; }
		if (S.bOwnTarget)
		{
			const FString Key = FieldKey(S.Id);
			if (!Targets.ContainsByPredicate([&Key](const auto& T) { return T.Key == Key; })) continue;
		}
		const S47Gaze::FSight G = Sight(Web, F, S);
		if (!G.bClear)
		{
			UE_LOG(LogTemp, Display, TEXT("S47: photo gaze %s: not shown (%.0f deg off the lens, %s)"), *S.Id, G.OffDeg, G.bInCone ? TEXT("not in the frame or blocked") : TEXT("out of the frame"));
			continue;
		}
		if (!Best || G.OffDeg < BestOff) { Best = &S; BestOff = G.OffDeg; }
	}
	if (!Best) return FString();
	UE_LOG(LogTemp, Display, TEXT("%s"), *S47Gaze::PhotoLine(Best->Id));
	S47Gaze::PhotoSeen(Best->Id, Best->Night); // (a line already closed, just before: its own "(after)" line and journal entry)
	return Best->Id;
}

namespace S47PhotoGazeLocal
{
static bool FieldDetailFor(const FS47AlbumShot& Shot, bool bGaze, bool bGrade)
{
	// Read the original exposure, including pre-fix saves. Keep its caption and claims intact.
	if (!bGaze || !bGrade || !Shot.IsDeveloped() || Shot.bUnavailable || Shot.Url.IsEmpty() || Shot.GazeSeen.IsEmpty()
		|| Shot.Grade < S47PhotoLoop::GradeFaint || Shot.Grade > S47PhotoLoop::GradeClose
		|| (Shot.Text != S47PhotoOwn::EmptyCaption(true) && Shot.Text != S47PhotoOwn::EmptyCaption(false))) return false;
	const FString Key = S47PhotoGaze::FieldKey(Shot.GazeSeen);
	return Shot.Targets.ContainsByPredicate([&Key](const auto& T) { return T.Key == Key; });
}

}

bool S47PhotoGaze::FieldDetail(const FS47AlbumShot& Shot)
{
	return S47PhotoGazeLocal::FieldDetailFor(Shot, On(), S47PhotoLoop::Grade());
}

FString S47PhotoGaze::PrintCaption(const FS47AlbumShot& Shot)
{
	return FieldDetail(Shot) ? FString(FieldCaption) : Shot.Text;
}

FString S47PhotoGaze::BackTail(const FString& GazeSeen)
{
	return On() && !GazeSeen.IsEmpty() ? FString(TEXT(" / ")) + SeenWord : FString();
}

FString S47PhotoGaze::SeenBackLine(const FString& GazeSeen)
{
	return On() && !GazeSeen.IsEmpty() ? FString(TEXT("Stamped on the back: SEEN. It stood in the frame, in plain sight.")) : FString();
}

bool S47PhotoGaze::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s photo gaze: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	{
		FS47AlbumShot Print;
		Print.Url = TEXT("test"); Print.Text = S47PhotoOwn::EmptyCaption(true); Print.LabStage = 0;
		Print.Grade = S47PhotoLoop::GradeClear; Print.GazeSeen = TEXT("lure:barn_yard");
		Print.Targets.Add({ FieldKey(Print.GazeSeen), FVector2D(.5,.5) });
		Check(!S47PhotoGazeLocal::FieldDetailFor(Print, true, true), TEXT("an exposed field negative stays hidden"));
		Print.LabStage = 3;
		Check(S47PhotoGazeLocal::FieldDetailFor(Print, true, true), TEXT("a metered field subject outweighs the empty background"));
		Check(!S47PhotoGazeLocal::FieldDetailFor(Print, false, true) && !S47PhotoGazeLocal::FieldDetailFor(Print, true, false),
			TEXT("gaze proof and grading both have to be enabled"));
		Print.Text = S47PhotoOwn::EmptyCaption(false);
		Check(S47PhotoGazeLocal::FieldDetailFor(Print, true, true), TEXT("the older empty caption is recognized too"));
		Print.Text = TEXT("Headlights.");
		Check(!S47PhotoGazeLocal::FieldDetailFor(Print, true, true), TEXT("a named subject keeps its caption"));
		Print.Text = S47PhotoOwn::EmptyCaption(true); Print.bUnavailable = true;
		Check(!S47PhotoGazeLocal::FieldDetailFor(Print, true, true), TEXT("no field detail without the original"));
		Print.bUnavailable = false; Print.Grade = S47PhotoLoop::GradeNone;
		Check(!S47PhotoGazeLocal::FieldDetailFor(Print, true, true), TEXT("no detail on an ungraded frame"));
		Print.Grade = S47PhotoLoop::GradeFair; Print.GazeSeen = TEXT("lure:gate_west");
		Check(!S47PhotoGazeLocal::FieldDetailFor(Print, true, true), TEXT("a different gaze cannot certify the subject"));
		Print.GazeSeen.Empty();
		Check(!S47PhotoGazeLocal::FieldDetailFor(Print, true, true), TEXT("a target alone is not a gaze verdict"));
	}
	// the lens at the origin looking along +X, the standard lens's field (40 degrees up and down) and the print's shape
	const FVector Eye(0, 0, 0);
	const FRotator Rot(0, 0, 0);
	const double VFov = 40, Aspect = double(US47FieldCamera::PHOTO_W) / double(US47FieldCamera::PHOTO_H), Range = 50000;
	const auto Ahead = [](double YawDeg, double PitchDeg, double Dist) { return FRotator(PitchDeg, YawDeg, 0).Vector() * Dist; };
	const auto AllClear = [](const FVector&, const FVector&) { return true; };
	const auto NoneClear = [](const FVector&, const FVector&) { return false; };
	// a figure's feet, waist and head 30 m ahead
	const FVector Body[] = { Ahead(2, -2, 3000), Ahead(2, 0, 3000), Ahead(2, 2, 3000) };
	Check(Proves(Eye, Rot, VFov, Aspect, Body, Range, AllClear).bClear, TEXT("in the frame with a clear line: seen"));
	// the right direction, the thing outside the frame: 40 degrees to the side (the frame's half-width is about 30 degrees), and 25
	// degrees above the middle (the frame's half-height is 20; still within the gaze's 35-degree glance)
	{
		const FVector Side[] = { Ahead(40, 0, 3000) }, Above[] = { Ahead(0, 25, 3000) };
		Check(!Proves(Eye, Rot, VFov, Aspect, Side, Range, AllClear).bClear && !Proves(Eye, Rot, VFov, Aspect, Above, Range, AllClear).bClear
			&& S47Gaze::OffDeg(Eye, Rot.Vector(), Above[0]) <= S47Gaze::GlanceDeg,
			TEXT("pointed the right way, the thing out of the frame (beside it, above it): not seen"));
		const FVector Behind[] = { Ahead(180, 0, 3000) }, Far[] = { Ahead(0, 0, Range + 100) };
		Check(!Proves(Eye, Rot, VFov, Aspect, Behind, Range, AllClear).bClear && !Proves(Eye, Rot, VFov, Aspect, Far, Range, AllClear).bClear,
			TEXT("behind the lens, or past its range: not seen"));
	}
	Check(!Proves(Eye, Rot, VFov, Aspect, Body, Range, NoneClear).bClear, TEXT("in the frame with the line blocked: not seen"));
	{
		const S47Gaze::FSight FeetOnly = Proves(Eye, Rot, VFov, Aspect, Body, Range, [&Body](const FVector&, const FVector& To) { return To.Equals(Body[0]); });
		Check(FeetOnly.bClear && FeetOnly.Point == 0, TEXT("one of the points in the frame and clear is enough"));
	}
	{
		// the long lens narrows the frame: a thing 15 degrees off is in the standard lens's frame, not in the 135 mm one's
		const FVector Off15[] = { Ahead(15, 0, 3000) };
		const double LongV = FMath::RadiansToDegrees(2. * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(VFov * .5)) * 50. / 135.));
		Check(Proves(Eye, Rot, VFov, Aspect, Off15, Range, AllClear).bClear && !Proves(Eye, Rot, LongV, Aspect, Off15, Range, AllClear).bClear,
			TEXT("the frame is the lens's own field (the long lens: narrower)"));
		// the frame turned: the same point is in it when the lens turns to it
		const FVector Off40[] = { Ahead(40, 0, 3000) };
		Check(Proves(Eye, FRotator(0, 40, 0), VFov, Aspect, Off40, Range, AllClear).bClear,
			TEXT("the lens's own view, not a fixed one"));
	}
	{
		using namespace S47PhotoLoop;
		Check(LiftFor(GradeFaint, true, true) == GradeFair && LiftFor(GradeFair, true, true) == GradeClear && LiftFor(GradeClear, true, true) == GradeClose
			&& LiftFor(GradeClose, true, true) == GradeClose && LiftFor(GradeNone, true, true) == GradeNone && LiftFor(GradeFair, false, true) == GradeFair,
			TEXT("a seen frame grades one step up, never past CLOSE; ungraded or not seen: as it was"));
		Check(LiftFor(GradeFaint, true, false) == GradeFaint && LiftFor(GradeClear, true, false) == GradeClear && LiftFor(GradeNone, true, false) == GradeNone,
			TEXT("with s47.photo.GazeProof 0 the grade is unchanged"));
	}
	{
		// the watcher: a photograph that showed it makes that night's verdict seen while it is open; another night's is untouched, and
		// one closed long before is untouched (the photographs kept are forgotten before and after: the same every run)
		S47Gaze::ForgetPhotoSeenForTest();
		const FString Id = TEXT("selftest:photo_gaze");
		S47Gaze::FWatcher W, Other, Closed;
		W.Begin(Id, TEXT("test"), FString(), -7);
		Other.Begin(Id, TEXT("test"), FString(), -8);
		Closed.Begin(Id, TEXT("test"), FString(), -7);
		Closed.bActive = false; Closed.EndedAt = Closed.BeganAt; Closed.BeganAt -= 100.; Closed.EndedAt -= 60.; // (closed a minute ago)
		const bool bBefore = W.Verdict() == S47Gaze::EVerdict::Missed;
		const bool bOn = On();
		S47Gaze::PhotoSeen(Id, -7);
		const bool bWatcher = bOn ? W.Verdict() == S47Gaze::EVerdict::Seen : W.Verdict() == S47Gaze::EVerdict::Missed;
		Check(bBefore && bWatcher && Other.Verdict() == S47Gaze::EVerdict::Missed && Closed.Verdict() == S47Gaze::EVerdict::Missed
			&& S47Gaze::PhotoLine(TEXT("farm:mesa_light")) == TEXT("S47: gaze farm:mesa_light photo seen")
			&& S47Gaze::PhotoAfterLine(TEXT("farm:mesa_light")) == TEXT("S47: gaze farm:mesa_light photo seen (after)"),
			TEXT("a seen photograph makes the open watcher's verdict that night seen; not another night's, not one closed long before"));
		Check(S47Gaze::UpgradesAfter(100., 100.) && S47Gaze::UpgradesAfter(100., 100. + S47Gaze::PhotoAfterS) && !S47Gaze::UpgradesAfter(100., 100.1 + S47Gaze::PhotoAfterS)
			&& !S47Gaze::UpgradesAfter(100., 99.) && !S47Gaze::UpgradesAfter(-1., 5.),
			TEXT("a closed line is made seen only by a photograph within 10 s after its end"));
		S47Gaze::ForgetPhotoSeenForTest();
	}
	{
		const FString Said = (FString(SeenWord) + TEXT(" ") + TEXT("Stamped on the back: SEEN. It stood in the frame, in plain sight.")).ToLower();
		bool bClean = true;
		for (const TCHAR* Bad : { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("alien"), TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("cable"), TEXT("thermos") })
			bClean &= !Said.Contains(Bad);
		Check(bClean, TEXT("the print's words are plain"));
	}
	{
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.photo.GazeProof"));
		Check(Cv && FCString::Atoi(*Cv->GetDefaultValue()) == 1, TEXT("s47.photo.GazeProof is there, 1 by default"));
	}
	return bOk;
}
