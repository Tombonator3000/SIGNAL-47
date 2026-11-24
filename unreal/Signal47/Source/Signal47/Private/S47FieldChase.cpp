#include "S47FieldChase.h"
#include "S47Sneak.h"
#include "S47AlienProfile.h"

// FIELD-CHASE-20261114: see S47FieldChase.h.
namespace
{
	double Flat(const FVector& A, const FVector& B) { return FVector2D::Distance(FVector2D(A.X, A.Z), FVector2D(B.X, B.Z)); }
	bool Finite(const FVector& P) { return FMath::IsFinite(P.X) && FMath::IsFinite(P.Y) && FMath::IsFinite(P.Z); }
	// Within this of a goal on the ground, it is there.
	constexpr double Reached = 1.3;
	// A ring point not reached in this long (something in the way) gives way to the next.
	constexpr double RingPatience = 4.5;
}

const FS47FieldChase::FTemper& FS47FieldChase::Temper(int32 Who)
{
	// ALIEN-PROFILE-20261123 (S47AlienProfile.h): the legs are the figure's card's; s47.alien.Profiles 0 its own, as they were.
	return S47AlienProfile::On() ? S47AlienProfile::OfVisit(Who).Legs : OwnTemper(Who);
}

const FS47FieldChase::FTemper& FS47FieldChase::OwnTemper(int32 Who)
{
	// The small ones: curious, a short look round where it lost the player, then it lets it go (FS47RoswellBrain moves them).
	static const FTemper Small = [] { FTemper T; T.SeeReach = 24; T.ViewDot = .34; T.HearK = 1; T.NoticeSeconds = .6; T.MemorySeconds = 6; T.SearchSeconds = 10; T.SearchRadius = 3.5;
		T.WalkSpeed = .9; T.HuntSpeed = 2.8; T.NearSpeed = 0; T.NearWithin = 0; T.BlindSpeed = 1.15; T.SearchSpeed = 1; T.ReacquireK = .5; return T; }();
	// The low one: low to the ground, wide-eyed, good ears; a long, patient search, and a rush at the last.
	static const FTemper Low = [] { FTemper T; T.SeeReach = 28; T.ViewDot = .1; T.HearK = 1.3; T.NoticeSeconds = .45; T.MemorySeconds = 8; T.SearchSeconds = 20; T.SearchRadius = 4.5;
		T.WalkSpeed = 1; T.HuntSpeed = 1.8; T.NearSpeed = 3.2; T.NearWithin = 13; T.BlindSpeed = 2.2; T.SearchSpeed = 1.2; T.ReacquireK = .5; return T; }();
	// The tall one: sees far over the ground, slow to make up its mind, hears less; slower as it nears (as before); a lamp holds it.
	static const FTemper Tall = [] { FTemper T; T.SeeReach = 40; T.ViewDot = .35; T.HearK = .7; T.NoticeSeconds = 1.2; T.MemorySeconds = 5; T.SearchSeconds = 13; T.SearchRadius = 3.5;
		T.WalkSpeed = .75; T.HuntSpeed = 1.35; T.NearSpeed = .75; T.NearWithin = 30; T.BlindSpeed = 1; T.SearchSpeed = .6; T.ReacquireK = .7; T.bFreezesInLamp = true; return T; }();
	return Who == 1 ? Low : Who == 2 ? Tall : Small;
}

double FS47FieldChase::SightReach(int32 Who, const FSense& S)
{
	const FTemper& T = Temper(Who);
	// Low and dark it has least to go on; hidden (under something) only from a few metres (S47Sneak's numbers, as the small ones have them).
	double R = T.SeeReach * (1. - S47Sneak::SightLoss * S47Sneak::QuietOf(S.Lowness));
	R = FMath::Lerp(R, S47Sneak::HiddenSight, S47Sneak::HiddenOf(S.Lowness));
	// Running catches the eye; standing still is hard to pick out of the dark.
	if (FMath::IsFinite(S.PlayerSpeed) && S.PlayerSpeed > 2.5) R *= 1.2;
	else if (!FMath::IsFinite(S.PlayerSpeed) || S.PlayerSpeed < .35) R *= .8;
	R *= FMath::IsFinite(S.SightScale) ? FMath::Clamp(S.SightScale, .5, 1.35) : 1.;
	// A lit lamp shows where the player is, low or not, whatever the sky; the truck's lamps further still.
	if (S.bLampOn) R = FMath::Max(R * 1.5, T.SeeReach * 1.2);
	if (S.bDriving) R = FMath::Max(R, T.SeeReach * 1.6);
	return R;
}

bool FS47FieldChase::Sees(int32 Who, const FSense& S, FClear Clear, bool bAlert)
{
	if (!Finite(S.BodyEye) || !Finite(S.PlayerEye)) return false;
	const FTemper& T = Temper(Who);
	const FVector D = S.PlayerEye - S.BodyEye;
	const double Dist = D.Size(), Reach = SightReach(Who, S);
	if (!FMath::IsFinite(Dist) || Dist > Reach) return false;
	if (Dist > 1.5)
	{
		// Not a 360 degree sensor: what is in front of it, wider once it is looking for someone. A lit lamp off to the side is seen too.
		FVector Fw = S.BodyForward; Fw.Y = 0; FVector Dh = D; Dh.Y = 0;
		const double Dot = Fw.IsNearlyZero() || Dh.IsNearlyZero() ? 1. : FVector::DotProduct(Fw.GetSafeNormal(), Dh.GetSafeNormal());
		if (Dot < (bAlert ? T.ViewDot - .6 : T.ViewDot) && !(S.bLampOn && Dist < Reach * .6)) return false;
	}
	// The head or the shoulders: a wall, a rise in the ground, a building or the truck in between hides both.
	return Clear(S.BodyEye, S.PlayerEye) || Clear(S.BodyEye, S.PlayerEye - FVector(0, .55, 0));
}

TOptional<FVector> FS47FieldChase::Hears(int32 Who, const FSense& S, FClear Clear, EBy& OutBy)
{
	OutBy = EBy::Sound;
	if (!Finite(S.BodyEye)) return {};
	const double Scale = (FMath::IsFinite(S.HearScale) ? FMath::Clamp(S.HearScale, .3, 1.) : 1.) * Temper(Who).HearK;
	TOptional<FVector> Best; double BestMargin = 0;
	const auto Try = [&](const FVector& At, double Reach, EBy Why)
	{
		if (!Finite(At)) return;
		Reach *= Scale;
		const double D = FVector::Dist(S.BodyEye, At);
		if (Reach <= 0 || D > Reach) return;
		// As the small ones hear (FS47RoswellBrain::Heard): near, through anything; further off, a wall or a rise between stops it.
		if (D > Reach * .42 && !Clear(S.BodyEye, At + FVector(0, .3, 0)) && !Clear(S.BodyEye, At + FVector(0, 1., 0))) return;
		if (!Best || Reach - D > BestMargin) { Best = At; BestMargin = Reach - D; OutBy = Why; }
	};
	// Running feet carry, a crouching walk hardly; standing still makes no sound at all.
	Try(S.PlayerFeet, S47Sneak::StepReach(S.PlayerSpeed, S.Lowness), EBy::Sound);
	if (S.bDriveStarted) Try(S.PlayerFeet, 60., EBy::Sound);
	for (const FSense::FFell& N : S.Noises) Try(N.At, FMath::Clamp(N.Loud, 0., 2.) * 10., EBy::Sound);
	// A lamp switched on is a light going up in the dark: seen from far and from any side, never through a wall.
	if (S.bLampRaised && Finite(S.PlayerEye))
	{
		const double D = FVector::Dist(S.BodyEye, S.PlayerEye);
		if (D < Temper(Who).SeeReach * 1.6 && Clear(S.BodyEye, S.PlayerEye)) { Best = S.PlayerFeet; OutBy = EBy::Light; }
	}
	return Best;
}

void FS47FieldChase::Reset(int32 InWho, const FVector& InDrawn)
{
	Who = InWho; Now = EPhase::Unaware; Drawn = InDrawn; Last = Centre = Ring = Away = InDrawn;
	bLast = bBegan = bSeenNow = false; Notice = Unseen = Left = Turn = RingAge = 0; SignAt = 1e6;
}

FS47FieldChase::ECue FS47FieldChase::Begin(const FVector& At)
{
	Now = EPhase::Hunt; Last = At; bLast = true; bBegan = true; SignAt = 0; Unseen = 0; Notice = 0;
	return ECue::Began;
}

FS47FieldChase::ECue FS47FieldChase::Spot(const FVector& At, bool bSigned)
{
	const ECue Cue = Begin(At); bSeenNow = true;
	if (bSigned) { SignAt = 1e6; return ECue::None; }
	return Cue;
}

bool FS47FieldChase::Know(const FVector& At)
{
	if (!bBegan || (Now != EPhase::Hunt && Now != EPhase::Search) || !Finite(At)) return false;
	Now = EPhase::Hunt; Last = At; bLast = true; Unseen = 0; Notice = 0;
	return true;
}

bool FS47FieldChase::Recentre(const FVector& At, const FVector& BodyFeet)
{
	if (Now != EPhase::Search || !Finite(At) || !Finite(BodyFeet)) return false;
	const double Kept = Left;
	StartSearch(At, BodyFeet);
	Left = Kept;
	return true;
}

void FS47FieldChase::StartSearch(const FVector& At, const FVector& BodyFeet)
{
	Now = EPhase::Search; Centre = At; Left = Temper(Who).SearchSeconds; RingAge = 0; Notice = 0;
	// Round from where it stands, a long step round each time, so that it crosses the place rather than walking its edge.
	Turn = Flat(BodyFeet, At) > .2 ? FMath::Atan2(BodyFeet.Z - At.Z, BodyFeet.X - At.X) + 1.1 : 0.;
	Ring = At;
}

void FS47FieldChase::GiveUp(const FVector& BodyFeet)
{
	Now = EPhase::Lost;
	FVector Off = BodyFeet - Centre; Off.Y = 0;
	if (Off.SizeSquared() < .01) Off = FVector(1, 0, 0);
	Away = BodyFeet + Off.GetSafeNormal() * 40.;
}

FS47Observed FS47FieldChase::Observe(bool bSeen, const FVector& SeenFeet, const TOptional<FVector>& Heard, EBy HeardBy)
{
	FS47Observed O;
	if (bSeen && Finite(SeenFeet)) O.Seen = S47Observe::Clue(ES47From::Sight, SeenFeet);
	if (Heard.IsSet() && Finite(*Heard)) O.Heard = S47Observe::Clue(HeardBy == EBy::Light ? ES47From::Lamp : ES47From::Sound, *Heard);
	return O;
}

FS47FieldChase::ECue FS47FieldChase::Step(double Dt, bool bSeen, const TOptional<FVector>& Heard, EBy HeardBy, const FVector& PlayerFeet, const FVector& BodyFeet)
{
	// The feet as handed in, finite or not, as the old Step took them.
	FS47Observed O = Observe(false, PlayerFeet, Heard, HeardBy);
	if (bSeen) { FS47Clue C; C.From = ES47From::Sight; C.At = C.Eye = PlayerFeet; O.Seen = C; }
	return StepOn(Dt, O, BodyFeet, PlayerFeet);
}

FS47FieldChase::ECue FS47FieldChase::Step(double Dt, const FS47Observed& Obs, const FVector& BodyFeet)
{
	return StepOn(Dt, Obs, BodyFeet, Drawn);
}

FS47FieldChase::ECue FS47FieldChase::StepOn(double Dt, const FS47Observed& Obs, const FVector& BodyFeet, const FVector& NotSeenAt)
{
	if (!FMath::IsFinite(Dt) || Dt <= 0) return ECue::None;
	const FTemper& T = Temper(Who);
	// ALIEN-AI-CONTRACT-20261122: the player is where it sees them (Obs.Seen), else nowhere it knows.
	const bool bSeen = Obs.Seen.IsSet();
	const FVector PlayerFeet = bSeen ? Obs.Seen->At : NotSeenAt;
	const TOptional<FVector> Heard = Obs.Heard ? TOptional<FVector>(Obs.Heard->At) : TOptional<FVector>();
	SignAt += Dt; bSeenNow = bSeen;
	const bool bHeard = Heard.IsSet() && Finite(*Heard);
	switch (Now)
	{
	case EPhase::Unaware:
		Notice = bSeen ? Notice + Dt : FMath::Max(0., Notice - Dt * .5);
		if ((Notice >= T.NoticeSeconds || bHeard) && !bAllowHunt)
		{
			// Not tonight (the night's one dangerous meeting is spent): it looks, and goes.
			Centre = bHeard && !bSeen ? *Heard : PlayerFeet; GiveUp(BodyFeet);
			return ECue::Passed;
		}
		if (Notice >= T.NoticeSeconds) return Begin(PlayerFeet);
		// Heard, not seen: it knows where, not who. It hunts that place.
		if (bHeard) { const ECue Cue = Begin(*Heard); bSeenNow = false; return Cue; }
		if (Flat(BodyFeet, Drawn) < Reached) { StartSearch(Drawn, BodyFeet); return ECue::Searching; }
		return ECue::None;
	case EPhase::Hunt:
		if (bSeen) { Last = PlayerFeet; Unseen = 0; }
		else if (bHeard) { Last = *Heard; Unseen = 0; }
		else Unseen += Dt;
		bLast = true;
		// At the last place and nothing there, or no way to it for a while: it looks round where it is going.
		if (!bSeen && (Flat(BodyFeet, Last) < Reached || Unseen > T.MemorySeconds))
		{
			StartSearch(Flat(BodyFeet, Last) < Reached ? Last : BodyFeet, BodyFeet);
			return ECue::Searching;
		}
		return ECue::None;
	case EPhase::Search:
		Left -= Dt; RingAge += Dt;
		Notice = bSeen ? Notice + Dt : 0.;
		if (Notice >= T.NoticeSeconds * T.ReacquireK) { Now = EPhase::Hunt; Last = PlayerFeet; Unseen = 0; Notice = 0; return ECue::Found; }
		// A sound from somewhere else in the dark: it goes there, still looking (no new sign: it does not have them yet).
		if (bHeard && Flat(*Heard, Centre) > 1.) { Now = EPhase::Hunt; Last = *Heard; Unseen = 0; return ECue::None; }
		if (Flat(BodyFeet, Ring) < Reached * .7 || RingAge > RingPatience)
		{
			Turn += 2.1; RingAge = 0;
			Ring = Centre + FVector(FMath::Cos(Turn), 0, FMath::Sin(Turn)) * T.SearchRadius;
		}
		if (Left <= 0) { GiveUp(BodyFeet); return ECue::GaveUp; }
		return ECue::None;
	default:
		return ECue::None;
	}
}

FVector FS47FieldChase::Goal() const
{
	switch (Now)
	{
	case EPhase::Hunt: return Last;
	case EPhase::Search: return Ring;
	case EPhase::Lost: return Away;
	default: return Drawn;
	}
}

double FS47FieldChase::Speed(double ToPlayer) const
{
	const FTemper& T = Temper(Who);
	switch (Now)
	{
	case EPhase::Hunt:
		if (!bSeenNow) return T.BlindSpeed;
		return T.NearWithin > 0 && FMath::IsFinite(ToPlayer) && ToPlayer < T.NearWithin ? T.NearSpeed : T.HuntSpeed;
	case EPhase::Search: return T.SearchSpeed;
	case EPhase::Lost: return T.WalkSpeed * 1.2;
	default: return T.WalkSpeed;
	}
}

const TCHAR* FS47FieldChase::PhaseName(EPhase Value)
{
	switch (Value) { case EPhase::Hunt: return TEXT("hunt"); case EPhase::Search: return TEXT("search"); case EPhase::Lost: return TEXT("lost"); default: return TEXT("unaware"); }
}
const TCHAR* FS47FieldChase::CueName(ECue Value)
{
	switch (Value)
	{
	case ECue::Began: return TEXT("began"); case ECue::Searching: return TEXT("searching"); case ECue::Found: return TEXT("found");
	case ECue::GaveUp: return TEXT("gave up"); case ECue::Passed: return TEXT("passed"); default: return TEXT("none");
	}
}

FString FS47FieldChase::CueThought(ECue Cue, int32 Who, EBy By)
{
	switch (Cue)
	{
	case ECue::Began:
		if (By == EBy::Light) return TEXT("It saw my lamp. It is coming.");
		if (By == EBy::Sound) return TEXT("It heard me. It is coming this way.");
		return Who == 1 ? TEXT("It has seen me. It is coming, low and fast.") : Who == 2 ? TEXT("It has turned to me. It is coming.") : TEXT("It has seen me. It is coming for me.");
	case ECue::Searching: return TEXT("It is looking where I was.");
	case ECue::Found: return TEXT("It has found me again.");
	case ECue::GaveUp:
		return Who == 1 ? TEXT("It has lost me. It is going.") : Who == 2 ? TEXT("It has lost me. It stood a while, and now it goes.") : TEXT("It has lost me. It is going back into the dark.");
	case ECue::Passed: return TEXT("It looked my way. It did not come.");
	default: return FString();
	}
}

bool FS47FieldChase::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool Pass, const TCHAR* Why) { Lines.Add(FString::Printf(TEXT("%s field chase: %s"), Pass ? TEXT("ok") : TEXT("FAIL"), Why)); bOk &= Pass; };
	const auto Open = [](const FVector&, const FVector&) { return true; };
	// A wall 3 m high across x -5 to 5 at z 0.
	const auto Wall = [](const FVector& A, const FVector& B)
	{
		if ((A.Z > 0) == (B.Z > 0) || FMath::IsNearlyEqual(A.Z, B.Z)) return true;
		const double K = A.Z / (A.Z - B.Z); const FVector P = A + (B - A) * K;
		return !(FMath::Abs(P.X) < 5 && P.Y < 3);
	};
	FSense S; S.BodyEye = FVector(0, .6, -10); S.BodyForward = FVector(0, 0, 1);
	const auto At = [&](double Z, double Speed, double Low, bool bLamp) { FSense O = S; O.PlayerFeet = FVector(0, 0, Z); O.PlayerEye = FVector(0, 1.62 - .62 * FMath::Min(Low, 1.), Z); O.PlayerSpeed = Speed; O.Lowness = Low; O.bLampOn = bLamp; return O; };
	{
		// Sight: a wall hides; distance, a low still player and the dark cut it; a lamp and running carry it.
		Check(Sees(1, At(10, 1.2, 0, false), Open, false) && !Sees(1, At(10, 1.2, 0, false), Wall, false), TEXT("a wall between breaks the low one's sight of a player 20 m off"));
		Check(!Sees(1, At(22, 0, 1, false), Open, false) && Sees(1, At(10, 0, 0, false), Open, false), TEXT("crouched, still and dark 32 m off is not seen; standing 20 m off is"));
		Check(!Sees(1, At(22, 1.2, 0, false), Open, false) && Sees(1, At(22, 1.2, 0, true), Open, false) && Sees(1, At(22, 4, 0, false), Open, false), TEXT("32 m off: walking dark is not seen, a lit lamp or running is"));
		FSense Moonless = At(10, 1.2, 0, false); Moonless.SightScale = .6; FSense Bright = At(25, 1.2, 0, false); Bright.SightScale = 1.3;
		Check(Sees(1, At(10, 1.2, 0, false), Open, false) && Sees(1, Bright, Open, false) && SightReach(1, Moonless) < SightReach(1, At(10, 1.2, 0, false)), TEXT("the moon carries sight further, a dark or sandy night less far (S47Weather::SightScale)"));
		FSense Side = At(-10, 1.2, 0, false); Side.PlayerFeet.X = Side.PlayerEye.X = 8;
		Check(!Sees(0, Side, Open, false) && Sees(0, Side, Open, true), TEXT("not alert it sees what is in front; looking for someone it looks round"));
		EBy By = EBy::Sight;
		Check(Hears(1, At(5, 4, 0, false), Open, By).IsSet() && !Hears(1, At(5, 0, 0, false), Open, By).IsSet() && !Hears(1, At(5, 4, 0, false), Wall, By).IsSet(), TEXT("running 15 m off is heard, standing still is not, and a wall between muffles the run"));
	}
	{
		// The last place: hunting by sight, then the player gone behind something; it goes to where it saw them, not where they are.
		FS47FieldChase C; C.Reset(1, FVector(0, 0, 10));
		ECue Cue = ECue::None; double T = 0;
		while (T < 2 && Cue != ECue::Began) { Cue = C.Step(.1, true, {}, EBy::Sight, FVector(0, 0, 10), FVector(0, 0, -10)); T += .1; }
		Check(Cue == ECue::Began && C.Phase() == EPhase::Hunt && C.HasLast() && C.LastKnown().Equals(FVector(0, 0, 10)) && T <= Temper(1).NoticeSeconds + .15, TEXT("seen long enough, it hunts and keeps where it saw the player"));
		C.Step(.1, false, {}, EBy::Sight, FVector(12, 0, 14), FVector(0, 0, -9));
		Check(C.Goal().Equals(FVector(0, 0, 10)) && C.Speed(20) == Temper(1).BlindSpeed, TEXT("lost from sight, it goes to the last place it saw them, not to where they hid"));
		Cue = C.Step(.1, false, {}, EBy::Sight, FVector(12, 0, 14), FVector(0, 0, 9.5));
		Check(Cue == ECue::Searching && C.Phase() == EPhase::Search && C.SearchCentre().Equals(FVector(0, 0, 10)), TEXT("at the last place it begins to search there"));
		double Ran = 0; FVector Body(0, 0, 9.5); Cue = ECue::None;
		while (Ran < 40 && Cue != ECue::GaveUp) { Cue = C.Step(.1, false, {}, EBy::Sight, FVector(12, 0, 14), Body); const FVector G = C.Goal(); Body += (G - Body).GetClampedToMaxSize(.12); Ran += .1; }
		Check(Cue == ECue::GaveUp && C.Phase() == EPhase::Lost && FMath::Abs(Ran - Temper(1).SearchSeconds) < .25 && Flat(C.Goal(), C.SearchCentre()) > 20, TEXT("the search gives up after its time, and it walks away"));
	}
	{
		// Seen again while it searches: the hunt goes on. A sound elsewhere draws it to that place.
		FS47FieldChase C; C.Reset(2, FVector::ZeroVector); C.Spot(FVector::ZeroVector, false);
		C.Step(.1, false, {}, EBy::Sight, FVector(30, 0, 0), FVector(0, 0, .5));
		Check(C.Phase() == EPhase::Search, TEXT("the tall one searches when it gets to the last place"));
		ECue Cue = ECue::None;
		for (int32 I = 0; I < 12 && Cue != ECue::Found; ++I) Cue = C.Step(.1, true, {}, EBy::Sight, FVector(6, 0, 0), FVector(0, 0, .5));
		Check(Cue == ECue::Found && C.Phase() == EPhase::Hunt && C.LastKnown().Equals(FVector(6, 0, 0)), TEXT("seen again during the search, the hunt goes on"));
		C.Step(.1, false, {}, EBy::Sight, FVector(6, 0, 0), FVector(6, 0, 0));
		C.Step(.1, false, FVector(-12, 0, 3), EBy::Sound, FVector(6, 0, 0), FVector(6, 0, 0));
		Check(C.Phase() == EPhase::Hunt && C.Goal().Equals(FVector(-12, 0, 3)), TEXT("a noise elsewhere while it searches draws it there"));
	}
	{
		// No taking without a sign first: never unaware, and only TakeAfterSign seconds after the hunt began, with the player in sight.
		FS47FieldChase C; C.Reset(1, FVector::ZeroVector);
		const bool bUnaware = !C.MayTake();
		C.Spot(FVector::ZeroVector, false);
		const bool bJustBegun = !C.MayTake();
		for (int32 I = 0; I < 31; ++I) C.Step(.1, true, {}, EBy::Sight, FVector::ZeroVector, FVector(0, 0, -5));
		const bool bAfter = C.MayTake();
		C.Step(.1, false, {}, EBy::Sight, FVector::ZeroVector, FVector(0, 0, -5));
		Check(bUnaware && bJustBegun && bAfter && !C.MayTake(), TEXT("no taking unaware, nor before the sign has stood three seconds, nor out of sight"));
	}
	{
		// The night's one: with the hunt not allowed it looks and goes, and never hunts or takes.
		FS47FieldChase C; C.Reset(1, FVector(0, 0, 5)); C.SetAllowHunt(false);
		ECue Cue = ECue::None; bool bHunted = false, bTake = false;
		for (int32 I = 0; I < 40; ++I) { const ECue K = C.Step(.1, true, {}, EBy::Sight, FVector(0, 0, 5), FVector(0, 0, -5)); if (K != ECue::None) Cue = K; bHunted |= C.Phase() == EPhase::Hunt; bTake |= C.MayTake(); }
		Check(Cue == ECue::Passed && !bHunted && !bTake && C.Phase() == EPhase::Lost && !MayHuntTonight(5, 5) && MayHuntTonight(6, 5) && MayHuntTonight(1, 0),
			TEXT("one dangerous meeting a night: the second sees the player, does not hunt, and goes"));
	}
	{
		// Each kind its own: the small ones give up soonest, the low one searches longest and hears best, the tall one sees furthest and
		// notices slowest, and only it freezes in a lamp.
		const FTemper &A = Temper(0), &B = Temper(1), &T = Temper(2);
		Check(A.SearchSeconds < T.SearchSeconds && T.SearchSeconds < B.SearchSeconds && A.SearchSeconds >= 10 && B.SearchSeconds <= 20 && B.HearK > A.HearK && A.HearK > T.HearK
			&& T.SeeReach > B.SeeReach && T.NoticeSeconds > A.NoticeSeconds && A.NoticeSeconds > B.NoticeSeconds && T.bFreezesInLamp && !A.bFreezesInLamp && !B.bFreezesInLamp,
			TEXT("the three keep their own tempers"));
	}
	return bOk;
}
