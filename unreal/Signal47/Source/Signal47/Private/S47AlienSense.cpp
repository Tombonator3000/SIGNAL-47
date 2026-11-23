#include "S47AlienSense.h"
#include "CoreGlobals.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Math/RandomStream.h"
#include "S47Sneak.h"
#include "S47AlienProfile.h"
#include "S47TallOne.h"
#include "S47PaleOne.h"

// ALIEN-SENSE-20261123: see the header. The senses here are the owners' own of 23 November, moved to one place and read off each figure's
// numbers (FLegsEyes, FSmallEyes, FEars, FWatchEyes, the card's legs); the owners' own stay where they were as the old path
// (s47.alien.SharedSense 0), and the self-test holds the two to the bit.
namespace S47AlienSenseLocal
{
	TAutoConsoleVariable<int32> CvShared(TEXT("s47.alien.SharedSense"), 1, TEXT("ALIEN-SENSE-20261123 (TODO ALIEN-AI: the shared perception tick, after the observation contract, the decision owners and the profile table): 1 one place senses for each live figure (S47AlienSense.h): a visit's body by its card's senses once a frame, each small one at every step of its brain, Freeform's watchers and INVASION's figures with their line of sight every .2 to .3 s; the owners and the legs read what it found, and the figures' one table keeps what each knows now (log lines \"S47: alien sense:\"). The same lines traced, the same timing and the same answers as before. 0 the owners sense as before (FS47FarmSite::ChaseSees by FS47FieldChase::Sees and Hears, FS47RoswellBrain::Sense by its own eyes and ears, FS47DevWaves by its own look and line-of-sight timer), and nothing goes into the table. Read at every sense step."));
	int32 Force = -1;     // FTestHold: 1 shared, 0 the owners' own, -1 the switch
	int32 LiveDepth = 0;  // FLiveScope

	bool SenseFinite(const FVector& P) { return FMath::IsFinite(P.X) && FMath::IsFinite(P.Y) && FMath::IsFinite(P.Z); }
	FVector SenseForward(double Yaw) { return FVector(FMath::Sin(Yaw), 0, FMath::Cos(Yaw)); }

	// The ears (S47AlienSense::FEars), the legs' and the small ones' alike: each sound offered is tried in turn, and the one with the most
	// of its reach to spare is heard (a tie goes to the first). Above: the small ones hear nothing more than this above or below their feet.
	struct FSenseEar
	{
		FSenseEar(const FVector& InEye, double InScale, const TOptional<double>& InFeetY, double InAbove, S47AlienSense::FClear InClear)
			: Eye(InEye), Scale(InScale), FeetY(InFeetY), Above(InAbove), Clear(InClear) {}
		FVector Eye;
		double Scale;
		TOptional<double> FeetY;
		double Above;
		S47AlienSense::FClear Clear;
		TOptional<FVector> Best;
		double Margin = 0;
		uint8 Tag = 0;
		void Try(const FVector& At, double Reach, uint8 Why)
		{
			const S47AlienSense::FEars& E = S47AlienSense::Ears();
			if (!SenseFinite(At)) return;
			Reach *= Scale;
			const double D = FVector::Dist(Eye, At);
			if (Reach <= 0 || D > Reach || (FeetY.IsSet() && FMath::Abs(At.Y - *FeetY) > Above)) return;
			// near, through anything; further off, a wall or a rise between stops it (at a hand over the ground, and round a kerb)
			if (D > Reach * E.Muffle && !Clear(Eye, At + FVector(0, E.Low, 0)) && !Clear(Eye, At + FVector(0, E.Round, 0))) return;
			if (!Best || Reach - D > Margin) { Best = At; Margin = Reach - D; Tag = Why; }
		}
	};

	// ---- the legs (a visit's body): its card's senses (FS47FieldChase::Temper) by the legs' rules ----
	bool LegsSee(int32 Who, const FS47FieldChase::FTemper& T, const FS47FieldChase::FSense& S, S47AlienSense::FClear Clear, bool bAlert)
	{
		const S47AlienSense::FLegsEyes& L = S47AlienSense::LegsEyes();
		if (!SenseFinite(S.BodyEye) || !SenseFinite(S.PlayerEye)) return false;
		const FVector D = S.PlayerEye - S.BodyEye;
		const double Dist = D.Size(), Reach = FS47FieldChase::SightReach(Who, S);
		if (!FMath::IsFinite(Dist) || Dist > Reach) return false;
		if (Dist > L.AllRoundWithin)
		{
			// what is in front of it, wider once it is looking for someone; a lit lamp off to the side is seen too
			FVector Fw = S.BodyForward; Fw.Y = 0; FVector Dh = D; Dh.Y = 0;
			const double Dot = Fw.IsNearlyZero() || Dh.IsNearlyZero() ? 1. : FVector::DotProduct(Fw.GetSafeNormal(), Dh.GetSafeNormal());
			if (Dot < (bAlert ? T.ViewDot - L.AlertWider : T.ViewDot) && !(S.bLampOn && Dist < Reach * L.LampSideOf)) return false;
		}
		// the head or the shoulders: what stands between hides both
		return Clear(S.BodyEye, S.PlayerEye) || Clear(S.BodyEye, S.PlayerEye - FVector(0, L.Shoulders, 0));
	}

	TOptional<FVector> LegsHear(const FS47FieldChase::FTemper& T, const FS47FieldChase::FSense& S, S47AlienSense::FClear Clear, FS47FieldChase::EBy& OutBy)
	{
		const S47AlienSense::FLegsEyes& L = S47AlienSense::LegsEyes();
		const S47AlienSense::FEars& E = S47AlienSense::Ears();
		OutBy = FS47FieldChase::EBy::Sound;
		if (!SenseFinite(S.BodyEye)) return {};
		const double Scale = (FMath::IsFinite(S.HearScale) ? FMath::Clamp(S.HearScale, .3, 1.) : 1.) * T.HearK;
		FSenseEar Ear(S.BodyEye, Scale, TOptional<double>(), 0., Clear);
		const uint8 BySound = uint8(FS47FieldChase::EBy::Sound);
		// the feet (running carries, a crouching walk hardly, standing still not at all), the truck starting, the things that fell
		Ear.Try(S.PlayerFeet, S47Sneak::StepReach(S.PlayerSpeed, S.Lowness), BySound);
		if (S.bDriveStarted) Ear.Try(S.PlayerFeet, L.DriveStartM, BySound);
		for (const FS47FieldChase::FSense::FFell& N : S.Noises) Ear.Try(N.At, FMath::Clamp(N.Loud, 0., E.LoudMax) * E.LoudM, BySound);
		TOptional<FVector> Best = Ear.Best;
		if (Best) OutBy = FS47FieldChase::EBy(Ear.Tag);
		// a lamp switched on is a light going up in the dark: seen from far and from any side, never through a wall
		if (S.bLampRaised && SenseFinite(S.PlayerEye))
		{
			const double D = FVector::Dist(S.BodyEye, S.PlayerEye);
			if (D < T.SeeReach * L.LampUpK && Clear(S.BodyEye, S.PlayerEye)) { Best = S.PlayerFeet; OutBy = FS47FieldChase::EBy::Light; }
		}
		return Best;
	}

	// ---- the small ones (their brain's own numbers, FSmallEyes) ----
	bool SmallSee(const FS47RoswellBrain& B, const FS47RoswellBrain::FInput& In, bool bSight, S47AlienSense::FClear Line)
	{
		const S47AlienSense::FSmallEyes& E = S47AlienSense::SmallEyes();
		if (!In.bPlayerValid || !SenseFinite(In.PlayerFeet) || !SenseFinite(In.PlayerEye) || !bSight) return false;
		const FVector Eye = B.Eye();
		const FVector D = In.PlayerEye - Eye;
		// 24 m, less for a player keeping low; the moon and the sand move it; in a visit's field chase running and a lit lamp show them
		const double Sight = FMath::IsFinite(In.SightScale) ? FMath::Clamp(In.SightScale, .5, 1.35) : 1.;
		const bool bFieldChase = B.Mode == FS47RoswellBrain::EMode::Hunt && B.SearchFor > 0;
		const double Moving = bFieldChase && FMath::IsFinite(In.PlayerSpeed) && In.PlayerSpeed > 2.5 ? E.FieldRunK : 1.;
		const double SeesFar = FMath::Max(S47Sneak::SightReach(In.PlayerQuiet) * Sight * Moving, bFieldChase && In.bFlashlight ? E.FieldLampM : 0.);
		if (D.SizeSquared() > SeesFar * SeesFar) return false;
		if (D.SizeSquared() < 1e-6) return Line(Eye, In.PlayerEye);
		// its eyes follow its head, not a 360 degree sensor
		const double ViewYaw = B.Yaw + FMath::Clamp(FMath::UnwindRadians(B.HeadYaw - B.Yaw), -E.HeadTurn, E.HeadTurn);
		return FVector::DotProduct(SenseForward(ViewYaw), D.GetSafeNormal()) > E.ViewDot && Line(Eye, In.PlayerEye);
	}

	bool SmallWatched(const FS47RoswellBrain& B, const FS47RoswellBrain::FInput& In, bool bSight, S47AlienSense::FClear Line)
	{
		const S47AlienSense::FSmallEyes& E = S47AlienSense::SmallEyes();
		if (!In.bPlayerValid || !SenseFinite(In.PlayerEye) || !SenseFinite(In.PlayerForward) || !bSight) return false;
		const FVector D = B.Eye() - In.PlayerEye;
		return D.SizeSquared() < E.WatchedM * E.WatchedM && D.SizeSquared() > 1e-6 &&
			FVector::DotProduct(In.PlayerForward.GetSafeNormal(), D.GetSafeNormal()) > E.WatchedDot && Line(In.PlayerEye, B.Eye());
	}

	TOptional<FVector> SmallHear(const FS47RoswellBrain& B, const FS47RoswellBrain::FInput& In, bool bSight, S47AlienSense::FClear Line, ES47From& OutFrom)
	{
		const S47AlienSense::FEars& E = S47AlienSense::Ears();
		OutFrom = ES47From::Feet;
		if (In.Noise && (!SenseFinite(In.Noise->At) || !FMath::IsFinite(In.Noise->Loudness) || In.Noise->Loudness <= 0)) return {};
		// the wind covers what it can
		const double Scale = FMath::IsFinite(In.HearScale) ? FMath::Clamp(In.HearScale, .3, 1.) : 1.;
		const auto Through = [bSight, &Line](const FVector& From, const FVector& To) { return bSight && Line(From, To); };
		FSenseEar Ear(B.Eye(), Scale, TOptional<double>(B.Pos.Y), S47AlienSense::SmallEyes().HearAbove, Through);
		const auto TrySound = [&Ear, &E](const FS47RoswellBrain::FNoise& N)
		{
			if (!SenseFinite(N.At) || !FMath::IsFinite(N.Loudness) || N.Loudness <= 0) return;
			Ear.Try(N.At, FMath::Clamp(N.Loudness, 0., E.LoudMax) * E.LoudM, uint8(N.bOwn ? ES47From::Own : ES47From::Thing));
		};
		if (In.Noise) TrySound(*In.Noise);
		for (const FS47RoswellBrain::FNoise& N : In.Sounds) TrySound(N);
		// the feet as well: 9 m walking, 18 running, a crouching walk much less (the measured speed, never a key held against a wall)
		if (In.bPlayerValid && SenseFinite(In.PlayerFeet)) Ear.Try(In.PlayerFeet, S47Sneak::StepReach(In.PlayerSpeed, In.PlayerQuiet), uint8(ES47From::Feet));
		if (Ear.Best) OutFrom = ES47From(Ear.Tag);
		return Ear.Best;
	}
}

bool S47AlienSense::On()
{
	const int32 Forced = S47AlienSenseLocal::Force;
	return Forced >= 0 ? Forced != 0 : S47AlienSenseLocal::CvShared.GetValueOnGameThread() != 0;
}

const TCHAR* S47AlienSense::EyesName(EEyes Eyes)
{
	switch (Eyes)
	{
	case EEyes::Legs: return TEXT("a visit's legs");
	case EEyes::Small: return TEXT("the small ones' eyes");
	case EEyes::Watcher: return TEXT("a watcher's eyes");
	default: return TEXT("none");
	}
}

const S47AlienSense::FLegsEyes& S47AlienSense::LegsEyes() { static const FLegsEyes Eyes; return Eyes; }
const S47AlienSense::FSmallEyes& S47AlienSense::SmallEyes() { static const FSmallEyes Eyes; return Eyes; }
const S47AlienSense::FEars& S47AlienSense::Ears() { static const FEars Kept; return Kept; }
const S47AlienSense::FWatchEyes& S47AlienSense::WatchEyes() { static const FWatchEyes Eyes; return Eyes; }

// ---------------- the table ----------------

void S47AlienSense::FTable::Clear()
{
	for (FRow& R : Rows) R = FRow();
	Now = 0; Traces = LastTraces = Peak = PeakSince = Full = 0; SaidAt = -1e9;
}

void S47AlienSense::FTable::NewFrame(uint64 Frame)
{
	LastTraces = Traces; Peak = FMath::Max(Peak, Traces); PeakSince = FMath::Max(PeakSince, Traces); Traces = 0;
	const uint64 Was = Now;
	Now = Frame;
	if (!bSay) return;
	// once a minute while any figure is live: the lines its senses cost
	const double Clock = FPlatformTime::Seconds();
	if (Clock - SaidAt < 60.) return;
	const int32 N = LiveCount(Was);
	if (N <= 0) return;
	SaidAt = Clock;
	UE_LOG(LogTemp, Display, TEXT("S47: alien sense: %d figures in the shared perception tick (legs %d, small %d, watchers %d): %d lines traced last frame, at most %d in a frame this last minute (%d since it began), %d sense steps without a row"),
		N, LiveCount(Was, EEyes::Legs), LiveCount(Was, EEyes::Small), LiveCount(Was, EEyes::Watcher), LastTraces, PeakSince, Peak, Full);
	PeakSince = 0;
}

void S47AlienSense::FTable::Say(const FRow& R) const
{
	const TCHAR* Who = R.Eyes == EEyes::Legs ? S47AlienProfile::OfVisit(R.Kind).Id
		: R.Eyes == EEyes::Small ? TEXT("a small one")
		: S47AlienAI::KindName(S47AlienAI::EKind(FMath::Clamp(R.Kind, 0, int32(S47AlienAI::EKind::Num) - 1)));
	UE_LOG(LogTemp, Display, TEXT("S47: alien sense: %s (%s) joins the shared perception tick (s47.alien.SharedSense 1): %d figures live (legs %d, small %d, watchers %d), %d lines traced last frame, at most %d in a frame"),
		Who, EyesName(R.Eyes), LiveCount(Now), LiveCount(Now, EEyes::Legs), LiveCount(Now, EEyes::Small), LiveCount(Now, EEyes::Watcher), LastTraces, Peak);
}

bool S47AlienSense::FTable::Record(const void* Key, EEyes Eyes, int32 Kind, const FS47Observed& Obs, int32 InTraces, uint64 Frame)
{
	if (!Key) return false;
	if (Frame != Now) NewFrame(Frame);
	const int32 Lines = FMath::Max(0, InTraces);
	Traces += Lines;
	FRow* Mine = nullptr;
	FRow* Free = nullptr;
	for (FRow& R : Rows)
	{
		if (R.Key == Key && R.Eyes == Eyes) { Mine = &R; break; }
		if (!Free && !R.LiveAt(Frame)) Free = &R;
	}
	const bool bJoined = !Mine || !Mine->LiveAt(Frame);
	if (!Mine) Mine = Free;
	if (!Mine) { ++Full; return false; }
	if (bJoined || Mine->Frame != Frame) Mine->Traces = 0;
	Mine->Key = Key; Mine->Eyes = Eyes; Mine->Kind = Kind; Mine->Obs = Obs; Mine->Traces += Lines; Mine->Frame = Frame;
	if (bJoined && bSay) Say(*Mine);
	return bJoined;
}

const S47AlienSense::FRow* S47AlienSense::FTable::Find(const void* Key, uint64 Frame) const
{
	if (!Key) return nullptr;
	for (const FRow& R : Rows) if (R.Key == Key && R.LiveAt(Frame)) return &R;
	return nullptr;
}

int32 S47AlienSense::FTable::LiveCount(uint64 Frame) const
{
	int32 N = 0;
	for (const FRow& R : Rows) N += R.LiveAt(Frame) ? 1 : 0;
	return N;
}

int32 S47AlienSense::FTable::LiveCount(uint64 Frame, EEyes Eyes) const
{
	int32 N = 0;
	for (const FRow& R : Rows) N += R.LiveAt(Frame) && R.Eyes == Eyes ? 1 : 0;
	return N;
}

S47AlienSense::FTable& S47AlienSense::Live()
{
	static FTable Table(true);
	return Table;
}

S47AlienSense::FLiveScope::FLiveScope() { ++S47AlienSenseLocal::LiveDepth; }
S47AlienSense::FLiveScope::~FLiveScope() { --S47AlienSenseLocal::LiveDepth; }
S47AlienSense::FTable* S47AlienSense::Recording() { return S47AlienSenseLocal::LiveDepth > 0 ? &Live() : nullptr; }

S47AlienSense::FTestHold::FTestHold(bool bShared) : Was(S47AlienSenseLocal::Force) { S47AlienSenseLocal::Force = bShared ? 1 : 0; }
S47AlienSense::FTestHold::~FTestHold() { S47AlienSenseLocal::Force = Was; }

// ---------------- the senses ----------------

S47AlienSense::FLegsSensed S47AlienSense::Legs(int32 Who, const FS47FieldChase::FSense& S, FClear Clear, bool bAlert, FTable* Into, const void* Key)
{
	// As FS47FarmSite::ChaseSees read FS47FieldChase::Sees and Hears: the sight first, then the ears; seen, and not by a lamp gone up,
	// it is by sight. Every line through Counted, so that what it cost is known.
	FLegsSensed Out;
	int32 Lines = 0;
	const auto Counted = [&Clear, &Lines](const FVector& A, const FVector& B) { ++Lines; return Clear(A, B); };
	const FS47FieldChase::FTemper& T = FS47FieldChase::Temper(Who);
	Out.bSeen = S47AlienSenseLocal::LegsSee(Who, T, S, Counted, bAlert);
	Out.Heard = S47AlienSenseLocal::LegsHear(T, S, Counted, Out.By);
	if (Out.bSeen && Out.By != FS47FieldChase::EBy::Light) Out.By = FS47FieldChase::EBy::Sight;
	Out.Obs = FS47FieldChase::Observe(Out.bSeen, S.PlayerFeet, Out.Heard, Out.By);
	Out.Traces = Lines;
	if (Into) Into->Record(Key, EEyes::Legs, Who, Out.Obs, Lines, GFrameCounter);
	return Out;
}

FS47Observed S47AlienSense::Small(const FS47RoswellBrain& Brain, const FS47RoswellBrain::FInput& In, const FS47RoswellBrain::FWorld& World, int32* OutTraces)
{
	// As FS47RoswellBrain::Sense: the eyes, the look it feels, the ears, the visit's hold, a rumour, from where it stands and looks now.
	int32 Lines = 0;
	const bool bSight = static_cast<bool>(World.Sight);
	const auto Line = [&World, &Lines](const FVector& A, const FVector& B) { ++Lines; return World.Sight(A, B); };
	FS47Observed O;
	if (S47AlienSenseLocal::SmallSee(Brain, In, bSight, Line)) O.Seen = S47Observe::Clue(ES47From::Sight, In.PlayerFeet, 0., &In.PlayerEye);
	// it feels a look on it, though it may not see who looks: no place comes with it
	O.bWatched = S47AlienSenseLocal::SmallWatched(Brain, In, bSight, Line); O.bLampOnMe = O.bWatched && In.bFlashlight;
	ES47From By = ES47From::Feet;
	if (const TOptional<FVector> Sound = S47AlienSenseLocal::SmallHear(Brain, In, bSight, Line, By)) O.Heard = S47Observe::Clue(By, *Sound);
	if (In.HoldLook.IsSet() && S47AlienSenseLocal::SenseFinite(*In.HoldLook)) O.Held = S47Observe::Clue(In.bHoldHeard ? ES47From::Visit : ES47From::Lamp, *In.HoldLook);
	if (In.Told && S47AlienSenseLocal::SenseFinite(In.Told->At) && FMath::IsFinite(In.Told->Age) && In.Told->Age >= 0) O.Told = *In.Told;
	if (OutTraces) *OutTraces = Lines;
	if (FTable* Into = Recording()) Into->Record(&Brain, EEyes::Small, 0, O, Lines, GFrameCounter);
	return O;
}

int32 S47AlienSense::Watcher(S47AlienAI::FSense& S, double& SeeWait, bool& bSee, double Dt, const FWatchIn& In, FClear Clear, TFunctionRef<float()> Roll,
	FTable* Into, const void* Key)
{
	// As FS47DevWaves had it: how squarely the player looks at it, the lamp's cone on it (the gun's lamp or the night's flashlight), how
	// plain the player is, the shot; and its line of sight, looked again a few times a second (the next look drawn at random).
	const FWatchEyes& E = WatchEyes();
	const double Dot = In.Dist > .01 ? FVector2D::DotProduct(In.PlayerAhead, (-In.To) / In.Dist) : 0.;
	S.PlayerLook = FMath::Clamp(Dot, 0., 1.);
	S.Light = In.bLamp ? FMath::Clamp((Dot - E.LampCos) / E.LampSoft, 0., 1.) * FMath::Clamp(1. - In.Dist / E.LampM, 0., 1.) : 0.;
	S.PlayerLit = In.bLamp ? 1. : E.DarkLit;
	S.Noise = In.bShot ? 1. : 0.;
	int32 Lines = 0;
	SeeWait -= Dt;
	if (SeeWait <= 0)
	{
		SeeWait = E.LookEvery + E.LookSpread * Roll();
		++Lines;
		bSee = Clear(In.Feet + FVector(0, S47AlienAI::Profile(In.Kind).Height * E.EyeAt, 0), In.PlayerEye);
	}
	S.bCanSee = bSee;
	if (Into) Into->Record(Key, EEyes::Watcher, int32(In.Kind), WatcherClues(S, In), Lines, GFrameCounter);
	return Lines;
}

FS47Observed S47AlienSense::WatcherClues(const S47AlienAI::FSense& S, const FWatchIn& In)
{
	const S47AlienAI::FProfile& P = S47AlienAI::Profile(In.Kind);
	FS47Observed O;
	const double Sight = S.bCanSee ? P.SightM * FMath::Lerp(S47AlienAI::DarkSight, 1., FMath::Clamp(S.PlayerLit, 0., 1.)) : 0.;
	if (In.Dist < Sight)
	{
		O.Seen = S47Observe::Clue(ES47From::Sight, In.PlayerFeet, 0., &In.PlayerEye);
		O.bWatched = S.PlayerLook > WatchEyes().LookedAtCos;
	}
	if (S.Noise > 0 && In.Dist < P.HearM * FMath::Clamp(S.Noise, 0., 1.)) O.Heard = S47Observe::Clue(ES47From::Own, In.PlayerFeet);
	O.bLampOnMe = S.Light > 0;
	return O;
}

// ---------------- the self-test ----------------

namespace S47AlienSenseLocal
{
	// (named one by one, not a using-directive: in a unity build another file's own using-directive must not make a name here ambiguous)
	using S47AlienSense::FTestHold; using S47AlienSense::FLegsSensed; using S47AlienSense::FWatchIn; using S47AlienSense::EEyes;

	double SenseNaN() { return double(NAN); }
	template <typename TValue, int32 N> const TValue& SensePick(const FRandomStream& R, const TValue (&From)[N]) { return From[R.RandRange(0, N - 1)]; }
	bool SenseSameAt(const TOptional<FVector>& A, const TOptional<FVector>& B)
	{
		if (A.IsSet() != B.IsSet()) return false;
		return !A.IsSet() || FMemory::Memcmp(&A.GetValue(), &B.GetValue(), sizeof(FVector)) == 0;
	}

	// A fixture world: upright panels, each a segment on the ground (three-space x and z) up to Top; a line is blocked where it crosses
	// one below its top. bShut: nothing is clear.
	struct FSenseWall { FVector2D A = FVector2D::ZeroVector, B = FVector2D::ZeroVector; double Top = 0; };
	struct FSenseWorld
	{
		TArray<FSenseWall, TInlineAllocator<4>> Walls;
		bool bShut = false;
		bool Clear(const FVector& From, const FVector& To) const
		{
			if (bShut) return false;
			const FVector2D P(From.X, From.Z), Run(To.X - From.X, To.Z - From.Z);
			for (const FSenseWall& W : Walls)
			{
				const FVector2D Side = W.B - W.A, Off = W.A - P;
				const double Den = Run.X * Side.Y - Run.Y * Side.X;
				if (FMath::Abs(Den) < 1e-12) continue;
				const double Along = (Off.X * Side.Y - Off.Y * Side.X) / Den, Across = (Off.X * Run.Y - Off.Y * Run.X) / Den;
				if (Along < 0 || Along > 1 || Across < 0 || Across > 1) continue;
				if (From.Y + Along * (To.Y - From.Y) < W.Top) return false;
			}
			return true;
		}
	};
	// 0 open; 1 a long wall across, 20 m ahead; 2 a low wall 8 m ahead (the shoulders' line), a wall along the right, a wall across the
	// right-hand side 12 m ahead; 3 nothing clear.
	FSenseWorld SenseWorldOf(int32 Id)
	{
		FSenseWorld W;
		if (Id == 1) W.Walls.Add({ FVector2D(-60, 20), FVector2D(60, 20), 2.2 });
		if (Id == 2)
		{
			W.Walls.Add({ FVector2D(-6, 8), FVector2D(6, 8), 1.05 });
			W.Walls.Add({ FVector2D(4, 0), FVector2D(4, 30), 3. });
			W.Walls.Add({ FVector2D(2, 12), FVector2D(30, 12), 2.2 });
		}
		if (Id == 3) W.bShut = true;
		return W;
	}

	// The fixtures' sum: how many cases, how many parted (and the first), the lines each path traced, the cases where the shared one
	// traced more, and how often each sense answered (that the cases reach what they test).
	struct FSenseTally
	{
		int32 Cases = 0, Differ = 0, More = 0, Seen = 0, Heard = 0, Lamp = 0, Watched = 0, Held = 0, Told = 0;
		int64 OldLines = 0, NewLines = 0;
		FString First;
		// True: the first case that parts (its description is then written, and only then).
		bool Note(bool bSame, int32 OldN, int32 NewN)
		{
			++Cases; OldLines += OldN; NewLines += NewN; More += NewN > OldN ? 1 : 0;
			if (bSame) return false;
			++Differ;
			return First.IsEmpty();
		}
	};

	// ---- the legs: one seeded case, the owners' own senses (as FS47FarmSite::ChaseSees read them) against the shared tick's ----
	void SenseLegsCase(const FRandomStream& R, int32 Who, int32 Index, FSenseTally& Tally)
	{
		static const double Dists[] = { .8, 1.4, 3, 7, 12, 17, 22, 26, 31, 38, 44, 52, 63, 75 };
		static const double Grounds[] = { 0, 0, 0, .5, 2.5, -1 };
		static const double Eyes[] = { 1.62, 1.62, 1., .55 };
		static const double Speeds[] = { 0, .2, .36, 1.2, 2.6, 4, 13 };
		static const double Lows[] = { 0, 0, .5, 1, 1.5, 2 };
		static const double SightScales[] = { 1, .8, 1.1, 1.3, .4, 2 };
		static const double HearScales[] = { 1, .6, .2, 1.5 };
		static const double Louds[] = { 0, .2, .4, 1, 1.5, 2.5 };
		static const FVector Forwards[] = { FVector(0, 0, 1), FVector(1, 0, 0), FVector(-.6, 0, .8), FVector::ZeroVector, FVector(0, 1, 0), FVector(.2, .3, -.9) };
		const FSenseWorld World = SenseWorldOf(R.RandRange(0, 3));
		FS47FieldChase::FSense S;
		S.BodyEye = FVector(R.FRandRange(-2, 2), Who == 1 ? .9 : Who == 2 ? 2.3 : 1.08, R.FRandRange(-2, 2));
		S.BodyForward = SensePick(R, Forwards);
		const double Dist = SensePick(R, Dists) + R.FRandRange(-.4, .4), Angle = R.FRandRange(-PI, PI);
		S.PlayerFeet = FVector(S.BodyEye.X + FMath::Sin(Angle) * Dist, SensePick(R, Grounds), S.BodyEye.Z + FMath::Cos(Angle) * Dist);
		S.PlayerEye = S.PlayerFeet + FVector(0, SensePick(R, Eyes), 0);
		if (R.FRand() < .02f) S.PlayerEye.Y = SenseNaN();
		if (R.FRand() < .01f) S.BodyEye.X = SenseNaN();
		S.PlayerSpeed = R.FRand() < .04f ? SenseNaN() : SensePick(R, Speeds);
		S.Lowness = R.FRand() < .03f ? SenseNaN() : SensePick(R, Lows);
		S.bLampOn = R.FRand() < .3f; S.bLampRaised = R.FRand() < .15f;
		S.bDriving = R.FRand() < .15f; S.bDriveStarted = S.bDriving && R.FRand() < .5f;
		S.SightScale = R.FRand() < .04f ? SenseNaN() : SensePick(R, SightScales);
		S.HearScale = R.FRand() < .04f ? SenseNaN() : SensePick(R, HearScales);
		const int32 Fell = R.RandRange(0, 3);
		for (int32 I = 0; I < Fell; ++I)
		{
			FS47FieldChase::FSense::FFell N;
			N.At = FVector(R.FRandRange(-30, 30), R.FRandRange(-1, 3), R.FRandRange(-10, 40));
			if (R.FRand() < .05f) N.At.Z = SenseNaN();
			N.Loud = R.FRand() < .04f ? SenseNaN() : SensePick(R, Louds);
			S.Noises.Add(N);
		}
		const bool bAlert = R.FRand() < .5f;
		// the owners' own, as the site read them
		int32 OldN = 0;
		const auto OldLine = [&World, &OldN](const FVector& A, const FVector& B) { ++OldN; return World.Clear(A, B); };
		const bool bOldSeen = FS47FieldChase::Sees(Who, S, OldLine, bAlert);
		FS47FieldChase::EBy OldBy = FS47FieldChase::EBy::Sight;
		const TOptional<FVector> OldHeard = FS47FieldChase::Hears(Who, S, OldLine, OldBy);
		if (bOldSeen && OldBy != FS47FieldChase::EBy::Light) OldBy = FS47FieldChase::EBy::Sight;
		const FS47Observed OldObs = FS47FieldChase::Observe(bOldSeen, S.PlayerFeet, OldHeard, OldBy);
		// the shared tick's
		int32 Asked = 0;
		const auto NewLine = [&World, &Asked](const FVector& A, const FVector& B) { ++Asked; return World.Clear(A, B); };
		const FLegsSensed New = S47AlienSense::Legs(Who, S, NewLine, bAlert);
		const bool bSame = New.bSeen == bOldSeen && SenseSameAt(New.Heard, OldHeard) && New.By == OldBy && S47Observe::Same(New.Obs, OldObs) && New.Traces == Asked;
		if (Tally.Note(bSame, OldN, Asked))
			Tally.First = FString::Printf(TEXT("the legs of figure %d, case %d (%.1f m, seen %d/%d, heard %d/%d, by %d/%d, lines %d/%d)"), Who, Index, Dist,
				bOldSeen ? 1 : 0, New.bSeen ? 1 : 0, OldHeard.IsSet() ? 1 : 0, New.Heard.IsSet() ? 1 : 0, int32(OldBy), int32(New.By), OldN, Asked);
		Tally.Seen += bOldSeen ? 1 : 0; Tally.Heard += OldHeard.IsSet() ? 1 : 0; Tally.Lamp += OldBy == FS47FieldChase::EBy::Light ? 1 : 0;
	}

	// ---- the small ones: one seeded case, their brain's own senses (s47.alien.SharedSense 0) against the shared tick's ----
	void SenseSmallCase(const FRandomStream& R, int32 Index, FSenseTally& Tally)
	{
		static const FS47RoswellBrain::EMode Modes[] = { FS47RoswellBrain::EMode::Curious, FS47RoswellBrain::EMode::Curious, FS47RoswellBrain::EMode::Hunt, FS47RoswellBrain::EMode::Stand };
		static const double Floors[] = { 0, 0, 0, 3 };
		static const double HeadOffs[] = { 0, .3, -.9, 2. };
		static const double Crouches[] = { 0, .5, 1 };
		static const double Dists[] = { .0005, .7, 2, 5, 9, 13, 17, 21, 25, 29, 31, 34, 40 };
		static const double Rises[] = { 0, 0, 0, 2, 7, -7 };
		static const double Eyes[] = { 1.62, 1.62, 1. };
		static const double Speeds[] = { 0, .3, 1.2, 3, 13 };
		static const double Quiets[] = { 0, 0, 1, 1.5, 2 };
		static const double Louds[] = { 0, .2, .3, .8, 1, 1.6, 2.5, -1 };
		static const double HearScales[] = { 1, .5, .1, 2 };
		static const double SightScales[] = { 1, .6, 1.5, .2 };
		FS47RoswellBrain B;
		B.Start(SensePick(R, Modes), FVector(R.FRandRange(-3, 3), SensePick(R, Floors), R.FRandRange(-3, 3)), R.FRandRange(-PI, PI), R.RandRange(1, 99999));
		B.HeadYaw = B.Yaw + SensePick(R, HeadOffs); B.Crouch = SensePick(R, Crouches); B.SearchFor = R.FRand() < .4f ? 12. : 0.;
		FS47RoswellBrain::FInput In;
		In.bPlayerValid = R.FRand() > .04f;
		const double Dist = SensePick(R, Dists) * (1. + R.FRandRange(-.03, .03)), Angle = R.FRandRange(-PI, PI);
		In.PlayerFeet = B.Pos + FVector(FMath::Sin(Angle) * Dist, SensePick(R, Rises), FMath::Cos(Angle) * Dist);
		In.PlayerEye = In.PlayerFeet + FVector(0, SensePick(R, Eyes), 0);
		if (R.FRand() < .02f) In.PlayerEye.X = SenseNaN();
		switch (R.RandRange(0, 4))
		{
		case 0: In.PlayerForward = (B.Eye() - In.PlayerEye + FVector(R.FRandRange(-.3, .3), 0, R.FRandRange(-.3, .3))).GetSafeNormal(); break;
		case 1: In.PlayerForward = (In.PlayerEye - B.Eye()).GetSafeNormal(); break;
		case 2: In.PlayerForward = FVector(R.FRandRange(-1, 1), R.FRandRange(-.3, .3), R.FRandRange(-1, 1)); break;
		case 3: In.PlayerForward = FVector::ZeroVector; break;
		default: In.PlayerForward = R.FRand() < .2f ? FVector(SenseNaN(), 0, 1) : FVector(0, 0, -1); break;
		}
		In.PlayerSpeed = R.FRand() < .04f ? SenseNaN() : SensePick(R, Speeds);
		In.PlayerQuiet = SensePick(R, Quiets);
		In.bFlashlight = R.FRand() < .3f;
		const float NoiseRoll = R.FRand();
		if (NoiseRoll >= .5f)
		{
			FS47RoswellBrain::FNoise N(B.Pos + FVector(R.FRandRange(-20, 20), R.FRandRange(-1, 2), R.FRandRange(-20, 20)), SensePick(R, Louds), R.FRand() < .5f);
			if (NoiseRoll > .95f) N.Loudness = SenseNaN();
			else if (NoiseRoll > .92f) N.At.Y = SenseNaN();
			In.Noise = N;
		}
		const int32 Sounds = R.RandRange(0, 3);
		for (int32 I = 0; I < Sounds; ++I)
		{
			FS47RoswellBrain::FNoise N(B.Pos + FVector(R.FRandRange(-25, 25), R.FRand() < .15f ? 7. : R.FRandRange(-1, 2), R.FRandRange(-25, 25)), SensePick(R, Louds), R.FRand() < .5f);
			if (R.FRand() < .04f) N.Loudness = SenseNaN();
			In.Sounds.Add(N);
		}
		In.HearScale = R.FRand() < .04f ? SenseNaN() : SensePick(R, HearScales);
		In.SightScale = R.FRand() < .04f ? SenseNaN() : SensePick(R, SightScales);
		if (R.FRand() < .2f)
		{
			In.HoldLook = R.FRand() < .1f ? FVector(SenseNaN(), 0, 0) : B.Pos + FVector(R.FRandRange(-10, 10), 1.5, R.FRandRange(-10, 10));
			In.bHoldHeard = R.FRand() < .5f; In.HoldBack = .5;
		}
		if (R.FRand() < .15f)
		{
			FS47Clue C = S47Observe::Clue(R.FRand() < .5f ? ES47From::Radio : ES47From::Door, B.Pos + FVector(R.FRandRange(-30, 30), 0, R.FRandRange(-30, 30)), R.FRandRange(0, 20));
			if (R.FRand() < .1f) C.Age = -1; else if (R.FRand() < .1f) C.Age = SenseNaN();
			In.Told = C;
		}
		const int32 WorldId = R.RandRange(0, 4); // 4: no sight at all (FWorld::Sight unset)
		const FSenseWorld World = SenseWorldOf(WorldId < 4 ? WorldId : 0);
		int32 Count = 0;
		FS47RoswellBrain::FWorld W;
		if (WorldId < 4) W.Sight = [&World, &Count](const FVector& A, const FVector& C) { ++Count; return World.Clear(A, C); };
		FS47Observed OldObs, NewObs;
		int32 OldN = 0, NewN = 0, Direct = 0;
		{ const FTestHold Own(false); Count = 0; OldObs = B.Sense(In, W); OldN = Count; }
		{ const FTestHold Shared(true); Count = 0; NewObs = B.Sense(In, W); NewN = Count; }
		Count = 0;
		const FS47Observed DirectObs = S47AlienSense::Small(B, In, W, &Direct);
		const bool bSame = S47Observe::Same(OldObs, NewObs) && S47Observe::Same(NewObs, DirectObs) && Direct == Count && Direct == NewN;
		if (Tally.Note(bSame, OldN, NewN))
			Tally.First = FString::Printf(TEXT("a small one, case %d (%.1f m, seen %d/%d, watched %d/%d, heard %d/%d, lines %d/%d)"), Index, Dist,
				OldObs.Seen.IsSet() ? 1 : 0, NewObs.Seen.IsSet() ? 1 : 0, OldObs.bWatched ? 1 : 0, NewObs.bWatched ? 1 : 0, OldObs.Heard.IsSet() ? 1 : 0, NewObs.Heard.IsSet() ? 1 : 0, OldN, NewN);
		Tally.Seen += OldObs.Seen.IsSet() ? 1 : 0; Tally.Heard += OldObs.Heard.IsSet() ? 1 : 0; Tally.Watched += OldObs.bWatched ? 1 : 0;
		Tally.Lamp += OldObs.bLampOnMe ? 1 : 0; Tally.Held += OldObs.Held.IsSet() ? 1 : 0; Tally.Told += OldObs.Told.IsSet() ? 1 : 0;
	}

	// ---- tick for tick: what the owners can tell ----
	// A small one stepped by its brain (FS47RoswellBrain::Tick, its sense at each of its steps) for 720 ticks of mixed length (one step a
	// tick to six), the player walking round it, crouching, the lamp, a can near it, the walkie; the door unstick and the sneak fear on.
	struct FSenseSmallRow
	{
		int32 State = 0, Route = 0, GaveUps = 0, Lines = 0;
		FVector Pos = FVector::ZeroVector, Known = FVector::ZeroVector, Look = FVector::ZeroVector;
		double Yaw = 0, Head = 0, Crouch = 0, Startle = 0, Fear = 0;
		bool bMemory = false, bSees = false, bWatched = false, bContact = false;
		bool operator==(const FSenseSmallRow& O) const
		{
			return State == O.State && Route == O.Route && GaveUps == O.GaveUps && Lines == O.Lines && Pos == O.Pos && Known == O.Known && Look == O.Look
				&& Yaw == O.Yaw && Head == O.Head && Crouch == O.Crouch && Startle == O.Startle && Fear == O.Fear
				&& bMemory == O.bMemory && bSees == O.bSees && bWatched == O.bWatched && bContact == O.bContact;
		}
	};
	TArray<FSenseSmallRow> SenseSmallRun(bool bShared, int32 Seed, FS47RoswellBrain::EMode Mode, double SearchFor, int32 WorldId)
	{
		const FTestHold Hold(bShared);
		const FSenseWorld World = SenseWorldOf(WorldId);
		int32 Lines = 0;
		FS47RoswellBrain::FWorld W;
		W.CanStand = [](const FVector& P) { return SenseFinite(P); };
		W.CanMove = [](const FVector&, const FVector&) { return true; };
		W.FindPath = [](const FVector&, const FVector& To) { return TArray<FVector>{ To }; };
		W.Sight = [&World, &Lines](const FVector& A, const FVector& C) { ++Lines; return World.Clear(A, C); };
		for (int32 I = 0; I < 10; ++I)
			W.Points.Add({ FString::Printf(TEXT("sense-%d"), I), FVector(FMath::Sin(I * .7) * (5. + I), 0, FMath::Cos(I * .7) * (5. + I)), I % 2 == 0, false, I % 3 == 0 });
		FS47RoswellBrain Body;
		Body.Start(Mode, FVector::ZeroVector, 0, Seed); Body.SearchFor = SearchFor;
		Body.bFreeDoorways = true; Body.bSteadySneak = (Seed & 1) == 0; Body.bSneakFear = true; Body.bFearStartle = true; Body.SneakPace = .45;
		static const double Dts[] = { 1. / 60., 1. / 30., .05, .11, .3, .016 };
		TArray<FSenseSmallRow> Rows; Rows.Reserve(720);
		double Clock = 0;
		FVector Was(0, 0, 12);
		for (int32 I = 0; I < 720; ++I)
		{
			const double Dt = Dts[(I * 5 + Seed) % int32(UE_ARRAY_COUNT(Dts))];
			Clock += Dt;
			FS47RoswellBrain::FInput In;
			const double Round = Clock * .3, Rad = 9. + 5. * FMath::Sin(Clock * .23);
			In.PlayerFeet = FVector(FMath::Sin(Round) * Rad, 0, FMath::Cos(Round) * Rad);
			In.PlayerQuiet = FMath::Fmod(Clock, 9.) > 6. ? 1. : 0.;
			In.PlayerEye = In.PlayerFeet + FVector(0, 1.62 - .62 * In.PlayerQuiet, 0);
			In.PlayerForward = FMath::Fmod(Clock, 7.) < 3.5 ? (FVector(0, 1, 0) - In.PlayerEye).GetSafeNormal() : FVector(FMath::Cos(Round), 0, -FMath::Sin(Round));
			In.PlayerSpeed = FVector::Dist(In.PlayerFeet, Was) / Dt; Was = In.PlayerFeet;
			In.bFlashlight = FMath::Fmod(Clock, 11.) > 8.;
			if (FMath::Fmod(Clock, 5.) < Dt) In.Sounds.Add(FS47RoswellBrain::FNoise(FVector(3, 0, 4), 1., false));
			if (FMath::Fmod(Clock, 13.) > 12.) In.Sounds.Add(FS47RoswellBrain::FNoise(In.PlayerFeet + FVector(0, 1, 0), 1.2, true));
			In.HearScale = .8; In.SightScale = 1.1;
			if (I == 400 && Mode != FS47RoswellBrain::EMode::Hunt) Body.SetMode(FS47RoswellBrain::EMode::Hunt);
			Lines = 0;
			Body.Tick(Dt, In, W);
			FSenseSmallRow Row;
			Row.State = int32(Body.State); Row.Route = Body.Route().Num(); Row.GaveUps = Body.GaveUps; Row.Lines = Lines;
			Row.Pos = Body.Pos; Row.Known = Body.LastKnownPlayer; Row.Look = Body.LookTarget;
			Row.Yaw = Body.Yaw; Row.Head = Body.HeadYaw; Row.Crouch = Body.Crouch; Row.Startle = Body.StartleAge; Row.Fear = Body.FearHold;
			Row.bMemory = Body.bHasPlayerMemory; Row.bSees = Body.bSeesPlayer; Row.bWatched = Body.bPlayerSeesMe; Row.bContact = Body.bContact;
			Rows.Add(Row);
		}
		return Rows;
	}

	// A visit's chase (FS47FieldChase, as FS47FarmSite steps it) for 900 ticks: the player walks in along the way it faces, the lamp on,
	// steps aside behind the wall, crouches, a lamp switched on, a can, the truck starting. Its owner's knowing read each tick.
	struct FSenseLegsRow
	{
		int32 Phase = 0, Cue = 0, By = 0, Lines = 0;
		FVector Body = FVector::ZeroVector, Goal = FVector::ZeroVector, Last = FVector::ZeroVector;
		bool bSeenNow = false, bMayTake = false, bHas = false, bHeard = false;
		double Near = 0, Stir = 0;
		bool operator==(const FSenseLegsRow& O) const
		{
			return Phase == O.Phase && Cue == O.Cue && By == O.By && Lines == O.Lines && Body == O.Body && Goal == O.Goal && Last == O.Last
				&& bSeenNow == O.bSeenNow && bMayTake == O.bMayTake && bHas == O.bHas && bHeard == O.bHeard && Near == O.Near && Stir == O.Stir;
		}
	};
	TArray<FSenseLegsRow> SenseLegsRun(bool bShared, int32 Who, int32 WorldId)
	{
		const FSenseWorld World = SenseWorldOf(WorldId);
		int32 Lines = 0;
		const auto Line = [&World, &Lines](const FVector& A, const FVector& B) { ++Lines; return World.Clear(A, B); };
		FS47FieldChase Chase; Chase.Reset(Who, FVector(0, 0, 9));
		FVector Body = FVector::ZeroVector, Was(0, 0, 34);
		double Yaw = HALF_PI, Clock = 0;
		TArray<FSenseLegsRow> Rows; Rows.Reserve(900);
		for (int32 I = 0; I < 900; ++I)
		{
			const double Dt = I % 3 == 0 ? 1. / 30. : 1. / 60.;
			Clock += Dt;
			const FVector Feet = Clock < 12. ? FVector(0, 0, FMath::Max(7., 34. - 2.2 * Clock)) : FVector(FMath::Min(12., (Clock - 12.) * 3.), 0, 14.);
			FS47FieldChase::FSense S;
			S.BodyEye = Body + FVector(0, Who == 1 ? .9 : Who == 2 ? 2.3 : 1.08, 0);
			S.BodyForward = FVector(FMath::Cos(Yaw), 0, FMath::Sin(Yaw));
			S.PlayerFeet = Feet; S.Lowness = Clock > 16. && Clock < 20. ? 1. : 0.;
			S.PlayerEye = Feet + FVector(0, 1.62 - .62 * S.Lowness, 0);
			S.PlayerSpeed = FVector::Dist(Feet, Was) / Dt; Was = Feet;
			S.bLampOn = Clock > 5. && Clock < 9.; S.bLampRaised = I == 500;
			S.bDriving = Clock > 15.; S.bDriveStarted = I == 720;
			S.SightScale = .9; S.HearScale = .8;
			if (I % 97 == 40) { FS47FieldChase::FSense::FFell N; N.At = FVector(5, 0, 6); N.Loud = 1.; S.Noises.Add(N); }
			bool bSeen = false; TOptional<FVector> Heard; FS47FieldChase::EBy By = FS47FieldChase::EBy::Sight;
			Lines = 0;
			if (bShared)
			{
				const FLegsSensed Got = S47AlienSense::Legs(Who, S, Line, Chase.Alert());
				bSeen = Got.bSeen; Heard = Got.Heard; By = Got.By;
			}
			else
			{
				bSeen = FS47FieldChase::Sees(Who, S, Line, Chase.Alert());
				Heard = FS47FieldChase::Hears(Who, S, Line, By);
				if (bSeen && By != FS47FieldChase::EBy::Light) By = FS47FieldChase::EBy::Sight;
			}
			const FS47Observed Obs = FS47FieldChase::Observe(bSeen, Feet, Heard, By);
			FSenseLegsRow Row;
			Row.Cue = int32(Chase.Step(Dt, Obs, Body));
			if (Who == 1) { const FS47PaleOne::FKnow K = FS47PaleOne::Know(Obs, Body); Row.bHas = K.bHas; Row.Near = K.Near; Row.bHeard = K.bHeard; }
			else { const FS47TallOne::FKnow K = FS47TallOne::Know(Obs, Body); Row.bHas = K.bHas; Row.Near = K.Near; Row.Stir = K.Stir; }
			const FVector Goal = Chase.Goal();
			FVector Way = Goal - Body; Way.Y = 0;
			if (!Way.IsNearlyZero()) { Body += Way.GetSafeNormal() * FMath::Min(Way.Size(), Chase.Speed(Row.Near) * Dt); Yaw = FMath::Atan2(Way.Z, Way.X); }
			Row.Phase = int32(Chase.Phase()); Row.By = int32(By); Row.Lines = Lines; Row.Body = Body; Row.Goal = Goal; Row.Last = Chase.LastKnown();
			Row.bSeenNow = Chase.SeenNow(); Row.bMayTake = Chase.MayTake();
			Rows.Add(Row);
		}
		return Rows;
	}

	// FS47DevWaves::StepBody's own sense of the player (s47.alien.SharedSense 0), line for line as it stands there, with its trace as
	// Clear and FMath::FRand as Draw: the old path the watchers are held to.
	void SenseOldWatch(S47AlienAI::FSense& S, double& SeeWait, bool& bSee, double Dt, const FWatchIn& In, S47AlienSense::FClear Clear, const FRandomStream& Draw)
	{
		{
			const FVector2D Ahead = In.PlayerAhead;
			const double Dot = In.Dist > .01 ? FVector2D::DotProduct(Ahead, (-In.To) / In.Dist) : 0.;
			S.PlayerLook = FMath::Clamp(Dot, 0., 1.);
			const bool bLamp = In.bLamp;
			S.Light = bLamp ? FMath::Clamp((Dot - .927) / .06, 0., 1.) * FMath::Clamp(1. - In.Dist / 48., 0., 1.) : 0.;
			S.PlayerLit = bLamp ? 1. : .35;
		}
		S.Noise = In.bShot ? 1. : 0.;
		SeeWait -= Dt;
		if (SeeWait <= 0)
		{
			SeeWait = .2 + .1 * Draw.FRand();
			const double Tall = S47AlienAI::Profile(In.Kind).Height;
			bSee = Clear(In.Feet + FVector(0, Tall * .9, 0), In.PlayerEye);
		}
		S.bCanSee = bSee;
	}

	// A watcher (FS47DevWaves's body) for 600 ticks of mixed length: the player round it at 8 to 22 m, looking at it half the time, the
	// lamp on and off, a wall in the way every other two and a half seconds, shots in INVASION; its brain on what it perceived (through
	// S47AlienAI::Observed, as FS47DevWaves has it), its body moved by what it wants.
	struct FSenseWatchRow
	{
		double Look = 0, Light = 0, Lit = 0, Noise = 0, Wait = 0, Aware = 0, StateT = 0, Heading = 0, Pace = 0, Low = 0, Shown = 0;
		bool bCanSee = false, bSee = false, bRun = false, bHurt = false;
		int32 State = 0, Act = 0, Stand = 0, Lines = 0;
		FVector At = FVector::ZeroVector;
		bool operator==(const FSenseWatchRow& O) const
		{
			return Look == O.Look && Light == O.Light && Lit == O.Lit && Noise == O.Noise && Wait == O.Wait && Aware == O.Aware && StateT == O.StateT
				&& Heading == O.Heading && Pace == O.Pace && Low == O.Low && Shown == O.Shown && bCanSee == O.bCanSee && bSee == O.bSee && bRun == O.bRun
				&& bHurt == O.bHurt && State == O.State && Act == O.Act && Stand == O.Stand && Lines == O.Lines && At == O.At;
		}
	};
	TArray<FSenseWatchRow> SenseWatchRun(bool bShared, S47AlienAI::EKind Kind, S47AlienAI::EUse Use, int32 Night, int32 Seed, double* OutSeconds = nullptr)
	{
		const FRandomStream Draw(Seed);
		bool bWall = false;
		int32 Lines = 0;
		const auto Line = [&bWall, &Lines](const FVector&, const FVector&) { ++Lines; return !bWall; };
		const auto Roll = [&Draw]() { return Draw.FRand(); };
		S47AlienAI::FBrain Brain; S47AlienAI::Begin(Brain, Kind, Seed, Use);
		S47AlienAI::FKnown Known;
		FVector At = FVector::ZeroVector;
		double SeeWait = 0, BodyYaw = 0, Clock = 0;
		bool bSee = true;
		static const double Dts[] = { 1. / 60., 1. / 30., .05, .1 };
		TArray<FSenseWatchRow> Rows; Rows.Reserve(600);
		for (int32 I = 0; I < 600; ++I)
		{
			const double Dt = Dts[(I + Seed) % int32(UE_ARRAY_COUNT(Dts))];
			Clock += Dt;
			bWall = FMath::Fmod(Clock, 5.) > 2.5;
			const double Round = Clock * .4, Rad = 8. + 14. * (.5 + .5 * FMath::Sin(Clock * .17));
			const FVector Feet(FMath::Cos(Round) * Rad, 0, FMath::Sin(Round) * Rad);
			FWatchIn In;
			In.Kind = Kind; In.Feet = At; In.PlayerFeet = Feet; In.PlayerEye = Feet + FVector(0, 1.62, 0);
			In.To = FVector2D(Feet.X - At.X, Feet.Z - At.Z); In.Dist = In.To.Size();
			const double PlayerYaw = FMath::Fmod(Clock, 6.) < 3. ? FMath::Atan2(In.To.X, In.To.Y) : Round;
			In.PlayerAhead = FVector2D(-FMath::Sin(PlayerYaw), -FMath::Cos(PlayerYaw));
			In.bLamp = FMath::Fmod(Clock, 9.) > 5.;
			In.bShot = Use == S47AlienAI::EUse::Invasion && I % 50 == 0;
			S47AlienAI::FSense S;
			S.Dist = In.Dist; S.Face = FMath::Atan2(In.To.Y, In.To.X); S.Night = Night;
			Lines = 0;
			if (bShared) S47AlienSense::Watcher(S, SeeWait, bSee, Dt, In, Line, Roll);
			else SenseOldWatch(S, SeeWait, bSee, Dt, In, Line, Draw);
			const S47AlienAI::FSense Got = S47AlienAI::Observed(Known, Kind, S, FVector2D(At.X, At.Z), FVector2D(Feet.X, Feet.Z), BodyYaw, Use);
			const S47AlienAI::FIntent Do = S47AlienAI::Think(Brain, Kind, Got, Use, Dt);
			At += FVector(FMath::Cos(Do.Heading), 0, FMath::Sin(Do.Heading)) * (Do.Pace * S47AlienAI::Profile(Kind).Pace * 1.5 * Dt);
			BodyYaw = Do.Heading;
			FSenseWatchRow Row;
			Row.Look = S.PlayerLook; Row.Light = S.Light; Row.Lit = S.PlayerLit; Row.Noise = S.Noise; Row.Wait = SeeWait; Row.bCanSee = S.bCanSee; Row.bSee = bSee;
			Row.Aware = Brain.Aware; Row.StateT = Brain.StateT; Row.State = int32(Brain.State);
			Row.Heading = Do.Heading; Row.Pace = Do.Pace; Row.Low = Do.Low; Row.Shown = Do.Shown; Row.bRun = Do.bRun; Row.bHurt = Do.bMayHurt;
			Row.Act = int32(Do.Act); Row.Stand = int32(Do.Stand); Row.Lines = Lines; Row.At = At;
			Rows.Add(Row);
		}
		if (OutSeconds) *OutSeconds = Clock;
		return Rows;
	}

	template <typename TRow> int32 SenseFirstDiff(const TArray<TRow>& A, const TArray<TRow>& B)
	{
		if (A.Num() != B.Num()) return 0;
		for (int32 I = 0; I < A.Num(); ++I) if (!(A[I] == B[I])) return I;
		return -1;
	}

	bool SenseSelfTest(TArray<FString>& Lines);
}

bool S47AlienSense::SelfTest(TArray<FString>& Lines)
{
	return S47AlienSenseLocal::SenseSelfTest(Lines);
}

bool S47AlienSenseLocal::SenseSelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool bGood, const FString& What)
	{ Lines.Add(FString::Printf(TEXT("%s alien-sense: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bGood; };
	int64 AllOld = 0, AllNew = 0;
	int32 AllMore = 0;

	// ---- the switch ----
	{
		bool bShared = false, bOwn = true, bBack = false;
		const bool bWas = S47AlienSense::On();
		{
			const FTestHold Shared(true); bShared = S47AlienSense::On();
			{ const FTestHold Own(false); bOwn = S47AlienSense::On(); }
			bBack = S47AlienSense::On();
		}
		Check(bShared && !bOwn && bBack && S47AlienSense::On() == bWas,
			FString::Printf(TEXT("s47.alien.SharedSense: 1 the shared perception tick senses for the figures, 0 the owners sense as before (now %d); a test's hold gives the switch back as it was"), bWas ? 1 : 0));
	}

	// ---- the legs: the owners' own senses and the shared tick's on 18000 seeded cases, to the bit, line for line ----
	{
		FSenseTally T;
		const FRandomStream R(4711);
		for (int32 Who = 0; Who < 3; ++Who) for (int32 I = 0; I < 6000; ++I) SenseLegsCase(R, Who, I, T);
		AllOld += T.OldLines; AllNew += T.NewLines; AllMore += T.More;
		Check(T.Differ == 0 && T.More == 0 && T.OldLines == T.NewLines && T.Seen > 500 && T.Heard > 500 && T.Lamp > 20,
			T.Differ == 0 ? FString::Printf(TEXT("a visit's legs (the small ones', the low one's, the Tall One's: their cards' senses): %d cases, the owners' own senses and the shared tick's the same to the bit (seen, heard, by what, the clues); %lld lines each, none more (seen in %d, heard in %d, a lamp gone up in %d)"),
				T.Cases, T.OldLines, T.Seen, T.Heard, T.Lamp)
			: FString::Printf(TEXT("a visit's legs: %d of %d cases part from the owners' own senses, the first %s"), T.Differ, T.Cases, *T.First));
	}

	// ---- the small ones: their brain's own senses and the shared tick's on 9000 seeded cases ----
	{
		FSenseTally T;
		const FRandomStream R(1123);
		for (int32 I = 0; I < 9000; ++I) SenseSmallCase(R, I, T);
		AllOld += T.OldLines; AllNew += T.NewLines; AllMore += T.More;
		Check(T.Differ == 0 && T.More == 0 && T.OldLines == T.NewLines && T.Seen > 300 && T.Heard > 300 && T.Watched > 100 && T.Lamp > 20 && T.Held > 300 && T.Told > 300,
			T.Differ == 0 ? FString::Printf(TEXT("the small ones (FS47RoswellBrain::Sense, their brain's own eyes and ears): %d cases, its own and the shared tick's clues the same to the bit; %lld lines each, none more (seen %d, heard %d, the look felt %d, with the lamp %d, held %d, told %d)"),
				T.Cases, T.OldLines, T.Seen, T.Heard, T.Watched, T.Lamp, T.Held, T.Told)
			: FString::Printf(TEXT("the small ones: %d of %d cases part from their brain's own senses, the first %s"), T.Differ, T.Cases, *T.First));
	}

	// ---- tick for tick: a small one's brain on its own senses and on the shared tick's (the door unstick and the sneak fear on) ----
	{
		struct FSmallPlan { int32 Seed; FS47RoswellBrain::EMode Mode; double SearchFor; int32 World; };
		const FSmallPlan Plans[] = { { 11, FS47RoswellBrain::EMode::Curious, 0, 0 }, { 12, FS47RoswellBrain::EMode::Curious, 0, 2 },
			{ 13, FS47RoswellBrain::EMode::Hunt, 12, 1 }, { 14, FS47RoswellBrain::EMode::Stand, 0, 0 }, { 15, FS47RoswellBrain::EMode::Hunt, 12, 2 } };
		FString Parted;
		int32 Seen = 0, Watched = 0, Startled = 0, Ticks = 0;
		int64 Old = 0, New = 0;
		for (const FSmallPlan& P : Plans)
		{
			const TArray<FSenseSmallRow> A = SenseSmallRun(false, P.Seed, P.Mode, P.SearchFor, P.World);
			const TArray<FSenseSmallRow> B = SenseSmallRun(true, P.Seed, P.Mode, P.SearchFor, P.World);
			const int32 At = SenseFirstDiff(A, B);
			if (At >= 0 && Parted.IsEmpty()) Parted = FString::Printf(TEXT("seed %d, world %d: tick %d (state %s/%s, lines %d/%d)"), P.Seed, P.World, At,
				A.IsValidIndex(At) ? FS47RoswellBrain::StateName(FS47RoswellBrain::EState(A[At].State)) : TEXT("-"), B.IsValidIndex(At) ? FS47RoswellBrain::StateName(FS47RoswellBrain::EState(B[At].State)) : TEXT("-"),
				A.IsValidIndex(At) ? A[At].Lines : -1, B.IsValidIndex(At) ? B[At].Lines : -1);
			for (const FSenseSmallRow& Row : A) { Old += Row.Lines; Seen += Row.bSees ? 1 : 0; Watched += Row.bWatched ? 1 : 0; Startled += Row.Startle < .05 ? 1 : 0; ++Ticks; }
			for (const FSenseSmallRow& Row : B) New += Row.Lines;
		}
		AllOld += Old; AllNew += New;
		Check(Parted.IsEmpty() && Old == New && Seen > 0 && Watched > 0,
			Parted.IsEmpty() ? FString::Printf(TEXT("tick for tick (five runs, %d ticks of one to six brain steps): a small one does the same on the shared tick as on its own senses, its state, place, memory, head, crouch, startle and fear, to the bit, with the door unstick and the sneak fear on; %lld lines each (it saw the player %d ticks, felt the look %d, startled %d)"),
				Ticks, Old, Seen, Watched, Startled)
			: FString::Printf(TEXT("tick for tick: a small one parts on the shared tick: %s"), *Parted));
	}

	// ---- tick for tick: a visit's chase and its owner's knowing on the legs' own senses and on the shared tick's ----
	{
		FString Parted;
		int32 Began = 0, Lost = 0, Ticks = 0;
		int64 Old = 0, New = 0;
		for (int32 Who = 0; Who < 3; ++Who) for (const int32 WorldId : { 0, 2 })
		{
			const TArray<FSenseLegsRow> A = SenseLegsRun(false, Who, WorldId);
			const TArray<FSenseLegsRow> B = SenseLegsRun(true, Who, WorldId);
			const int32 At = SenseFirstDiff(A, B);
			if (At >= 0 && Parted.IsEmpty()) Parted = FString::Printf(TEXT("figure %d, world %d: tick %d (phase %d/%d, lines %d/%d)"), Who, WorldId, At,
				A.IsValidIndex(At) ? A[At].Phase : -1, B.IsValidIndex(At) ? B[At].Phase : -1, A.IsValidIndex(At) ? A[At].Lines : -1, B.IsValidIndex(At) ? B[At].Lines : -1);
			bool bHunted = false;
			for (const FSenseLegsRow& Row : A)
			{
				Old += Row.Lines; ++Ticks;
				if (Row.Cue == int32(FS47FieldChase::ECue::Began)) { ++Began; bHunted = true; }
				if (bHunted && !Row.bSeenNow) ++Lost;
			}
			for (const FSenseLegsRow& Row : B) New += Row.Lines;
		}
		AllOld += Old; AllNew += New;
		Check(Parted.IsEmpty() && Old == New && Began > 0 && Lost > 0,
			Parted.IsEmpty() ? FString::Printf(TEXT("tick for tick (six runs, %d ticks): a visit's chase and its owner's knowing (FS47TallOne::Know, FS47PaleOne::Know) the same on the shared tick, phase, cue, where it goes, its last place, its reach to take, to the bit; %lld lines each (its hunt began %d times, the player out of its sight %d hunting ticks)"),
				Ticks, Old, Began, Lost)
			: FString::Printf(TEXT("tick for tick: a visit's chase parts on the shared tick: %s"), *Parted));
	}

	// ---- tick for tick: the watchers, every kind, Freeform and INVASION, on FS47DevWaves's own sense and on the shared tick's ----
	{
		FString Parted;
		int32 Blind = 0, Sighted = 0, Lit = 0, Shots = 0, Ticks = 0;
		int64 Old = 0, New = 0;
		double Seconds = 0;
		for (int32 K = 0; K < int32(S47AlienAI::EKind::Num); ++K) for (const S47AlienAI::EUse Use : { S47AlienAI::EUse::Freeform, S47AlienAI::EUse::Invasion }) for (const int32 Night : { 2, 6 })
		{
			const S47AlienAI::EKind Kind = S47AlienAI::EKind(K);
			const int32 Seed = 31 + K * 7 + Night + (Use == S47AlienAI::EUse::Invasion ? 100 : 0);
			double RunSeconds = 0;
			const TArray<FSenseWatchRow> A = SenseWatchRun(false, Kind, Use, Night, Seed, &RunSeconds);
			const TArray<FSenseWatchRow> B = SenseWatchRun(true, Kind, Use, Night, Seed);
			const int32 At = SenseFirstDiff(A, B);
			if (At >= 0 && Parted.IsEmpty()) Parted = FString::Printf(TEXT("%s (%s, night %d): tick %d"), S47AlienAI::KindName(Kind), Use == S47AlienAI::EUse::Invasion ? TEXT("INVASION") : TEXT("Freeform"), Night, At);
			for (const FSenseWatchRow& Row : A) { Old += Row.Lines; ++Ticks; Blind += Row.bCanSee ? 0 : 1; Sighted += Row.bCanSee ? 1 : 0; Lit += Row.Light > 0 ? 1 : 0; Shots += Row.Noise > 0 ? 1 : 0; }
			for (const FSenseWatchRow& Row : B) New += Row.Lines;
			Seconds += RunSeconds;
		}
		AllOld += Old; AllNew += New;
		const double PerSecond = Seconds > 0 ? double(New) / Seconds : 0.;
		Check(Parted.IsEmpty() && Old == New && Blind > 0 && Sighted > 0 && Lit > 0 && Shots > 0 && PerSecond > 2.4 && PerSecond < 5.1,
			Parted.IsEmpty() ? FString::Printf(TEXT("tick for tick (24 runs, %d ticks: six kinds, Freeform and INVASION, nights 2 and 6): a watcher's perception, its line-of-sight timer, its brain's awareness and state and what it wants, the same on the shared tick, to the bit, with the same random draws; its line of sight looked %.1f times a second (%lld lines each; blind %d ticks, in its sight %d, in the lamp %d, a shot %d)"),
				Ticks, PerSecond, Old, Blind, Sighted, Lit, Shots)
			: FString::Printf(TEXT("tick for tick: a watcher parts on the shared tick: %s"), *Parted));
	}

	// ---- the cost: never a line more ----
	Check(AllMore == 0 && AllNew == AllOld && AllOld > 0,
		FString::Printf(TEXT("bounded cost: the shared tick traced %lld lines where the owners' own senses traced %lld, over every case and run above (no case more)"), AllNew, AllOld));

	// ---- the contract: a watcher that neither sees nor hears the player has no place of them in the table ----
	{
		FWatchIn In; In.Kind = S47AlienAI::EKind::Tall; In.Feet = FVector::ZeroVector; In.PlayerFeet = FVector(0, 0, 3); In.PlayerEye = FVector(0, 1.62, 3);
		In.To = FVector2D(0, 3); In.Dist = 3; In.PlayerAhead = FVector2D(0, -1); In.bLamp = true;
		S47AlienSense::FTable T;
		int32 Behind = 0, Open = 0;
		S47AlienAI::FSense S; double Wait = 0; bool bSee = true;
		const auto Never = [](const FVector&, const FVector&) { return false; };
		const auto Always = [](const FVector&, const FVector&) { return true; };
		const auto Half = []() { return .5f; };
		S47AlienSense::Watcher(S, Wait, bSee, .016, In, Never, Half, &T, &Behind);
		const S47AlienSense::FRow* Hid = T.Find(&Behind, T.Latest());
		const bool bHidden = Hid && !Hid->Obs.Seen && !Hid->Obs.Heard && !S.bCanSee && Hid->Obs.bLampOnMe && Hid->Traces == 1;
		S47AlienAI::FSense S2; double Wait2 = 0; bool bSee2 = true;
		S47AlienSense::Watcher(S2, Wait2, bSee2, .016, In, Always, Half, &T, &Open);
		const S47AlienSense::FRow* Plain = T.Find(&Open, T.Latest());
		const bool bPlain = Plain && Plain->Obs.Seen && Plain->Obs.Seen->At == In.PlayerFeet && Plain->Obs.bWatched;
		Check(bHidden && bPlain, TEXT("the table holds clues only: a watcher behind a wall 3 m from the player, its lamp on it, has no place of the player (it feels the lamp); in plain view it has them where it sees them, and feels the look"));
	}

	// ---- the table ----
	{
		S47AlienSense::FTable T;
		int32 A = 0, B = 0;
		FS47Observed Saw; Saw.Seen = S47Observe::Clue(ES47From::Sight, FVector(1, 0, 2));
		const bool bJoinA = T.Record(&A, EEyes::Legs, 2, Saw, 2, 100);
		const bool bAgainA = T.Record(&A, EEyes::Legs, 2, Saw, 1, 100); // the arroyo's second look in a frame
		const bool bJoinB = T.Record(&B, EEyes::Small, 0, FS47Observed(), 3, 100);
		const S47AlienSense::FRow* RowA = T.Find(&A, 100);
		bool bRows = bJoinA && !bAgainA && bJoinB && RowA && RowA->Traces == 3 && S47Observe::Same(RowA->Obs, Saw) && T.FrameTraces() == 6
			&& T.LiveCount(100) == 2 && T.LiveCount(100, EEyes::Legs) == 1 && T.LiveCount(100, EEyes::Small) == 1;
		const bool bNext = T.Record(&B, EEyes::Small, 0, FS47Observed(), 1, 101);
		bRows &= !bNext && T.LastFrameTraces() == 6 && T.PeakTraces() == 6 && T.FrameTraces() == 1 && T.Find(&A, 101) && !T.Find(&A, 101 + S47AlienSense::StaleFrames);
		// (B was last sensed at 101: one frame past its stale mark, A is back and B has left)
		const bool bBack = T.Record(&A, EEyes::Legs, 2, Saw, 0, 102 + S47AlienSense::StaleFrames);
		bRows &= bBack && T.LiveCount(102 + S47AlienSense::StaleFrames) == 1 && T.LiveCount(102 + S47AlienSense::StaleFrames, EEyes::Small) == 0;
		S47AlienSense::FTable Full;
		int32 Keys[S47AlienSense::MaxRows + 1] = {};
		for (int32 I = 0; I <= S47AlienSense::MaxRows; ++I) Full.Record(&Keys[I], EEyes::Watcher, 0, FS47Observed(), 0, 7);
		bRows &= Full.LiveCount(7) == S47AlienSense::MaxRows && Full.Overflow() == 1;
		const bool bNone = S47AlienSense::Recording() == nullptr;
		bool bIn = false;
		{ const S47AlienSense::FLiveScope Scope; bIn = S47AlienSense::Recording() == &S47AlienSense::Live(); }
		bRows &= bNone && bIn && S47AlienSense::Recording() == nullptr;
		Check(bRows, FString::Printf(TEXT("the figures' table: one row a figure (a second look in a frame adds its lines), the lines a frame and the most, gone %llu frames it has left and joins again, %d rows and the rest counted, the small ones written only round FS47RoswellGroup's steps"),
			S47AlienSense::StaleFrames, S47AlienSense::MaxRows));
	}
	return bOk;
}
