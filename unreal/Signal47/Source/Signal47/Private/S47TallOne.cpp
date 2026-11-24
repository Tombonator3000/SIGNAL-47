#include "S47TallOne.h"
#include "S47AlienAgenda.h"
#include "HAL/IConsoleManager.h"

// ALIEN-OWNER-20261123: see the header. Held by S47AlienAIRisk's self-test (lines "alien-ai-risk: O...").
namespace S47TallOneLocal
{
	TAutoConsoleVariable<int32> CvOwner(TEXT("s47.alien.TallOwner"), 1, TEXT("ALIEN-OWNER-20261123 (TODO ALIEN-AI: one decision owner per figure, starting with the Tall One): 1 the Tall One's one decision owner (FS47TallOne) decides for it wherever it acts on its own: at a site or field visit its waits, its seat, its freeze, its finger, its light and its reach come from what it knows (seen, or a lamp held on it; a sound heard only gets a sitter up), so a sitter that has not noticed the player stays down however near they are, and unaware it walks to where the player stood when the visit began; as Freeform's watcher and in INVASION it goes through the same owner to the shared brain (INVASION keeps its named exception, the true reading). 0 the old path: the site's own reads by the player's true distance, the body walking to where the player stands as it comes out, FS47DevWaves calling the shared brain itself. Chosen as each visit begins."));
	TAutoConsoleVariable<int32> CvSay(TEXT("s47.alien.TallOwnerSay"), 1, TEXT("ALIEN-OWNER-20261123: 1 the player's thought, once a visit, when a sitting Tall One that has not noticed them is nearer than it would let them come (it stays down), and, when one gets up because it has noticed them (seen, the lamp, or a sound it heard), its weight shifting (the water tank's low synthesised sound) and the player's thought (a planned sitter's rise is the mission's own); 0 silent."));
}

bool FS47TallOne::On() { return S47TallOneLocal::CvOwner.GetValueOnGameThread() != 0; }
bool FS47TallOne::SayOn() { return S47TallOneLocal::CvSay.GetValueOnGameThread() != 0; }

const S47AlienProfile::FVisit& FS47TallOne::Numbers()
{
	// ALIEN-PROFILE-20261123: its card's; with s47.alien.Profiles 0 its own of 23 November, as they were.
	static const S47AlienProfile::FVisit Own = []
	{
		S47AlienProfile::FVisit V;
		V.WaitSeconds = StandsSeconds; V.RoofWithin = SitBeyond; V.TakeReach = TakeReach;
		V.Tall.SitBeyond = SitBeyond; V.Tall.SitChance = SitChance; V.Tall.ShhWithin = ShhWithin; V.Tall.ShhChance = ShhChance;
		V.Tall.LookTurn = LookTurn; V.Tall.ObserveSeconds = ObserveSeconds; V.Tall.LookAboutSeconds = LookAboutSeconds;
		V.Tall.LightReach = LightReach; V.Tall.LightReachLamp = LightReachLamp; V.Tall.LightReachAgain = LightReachAgain; V.Tall.MaxRounds = MaxRounds;
		return V;
	}();
	return S47AlienProfile::On() ? S47AlienProfile::Card(S47AlienAI::EKind::Tall).Visit : Own;
}

const TCHAR* FS47TallOne::RoleName(ERole Role)
{
	switch (Role) { case ERole::Visit: return TEXT("visit"); case ERole::Watch: return TEXT("watcher"); default: return TEXT("INVASION"); }
}

FS47TallOne::FKnow FS47TallOne::Know(const FS47Observed& Obs, const FVector& BodyFeet)
{
	FKnow K;
	if (Obs.Seen) { K.bHas = true; K.At = Obs.Seen->At; K.From = Obs.Seen->From; }
	else if (Obs.Held && Obs.Held->From == ES47From::Lamp) { K.bHas = true; K.At = Obs.Held->At; K.From = ES47From::Lamp; }
	if (K.bHas) K.Near = FVector::Dist(BodyFeet, K.At);
	if (!FMath::IsFinite(K.Near)) { K = FKnow(); }
	K.Stir = K.Near;
	if (Obs.Heard)
	{
		const double Heard = FVector::Dist(BodyFeet, Obs.Heard->At);
		if (FMath::IsFinite(Heard)) { K.Stir = FMath::Min(K.Stir, Heard); K.bHeard = true; K.HeardAt = Obs.Heard->At; }
	}
	return K;
}

FS47TallOne::FKnow FS47TallOne::TrueReading(const FVector& PlayerFeet, const FVector& BodyFeet)
{
	// As the site read it before the contract: the player's feet, always.
	FKnow K;
	K.bHas = true; K.At = PlayerFeet; K.From = ES47From::Sight;
	K.Near = K.Stir = FVector::Dist(BodyFeet, PlayerFeet);
	return K;
}

void FS47TallOne::BeginVisit(bool bSitsFirst)
{
	*this = FS47TallOne();
	bSits = bSitsFirst;
}

FS47TallOne::FBodyDo FS47TallOne::StepBody(double Dt, const FKnow& K, const FBodyIn& In)
{
	FBodyDo Do;
	Dt = FMath::IsFinite(Dt) ? FMath::Max(0., Dt) : 0.;
	const S47AlienProfile::FTallWait& W = Numbers().Tall;
	// Far off it watches, looks about, and waits, in long turns.
	const double Turn = W.LookTurn > 0 ? FMath::Fmod(FMath::Max(0., In.Clock), W.LookTurn) : 0.;
	Do.Stand = Turn < W.ObserveSeconds ? ES47Clip::Observe : Turn < W.ObserveSeconds + W.LookAboutSeconds ? ES47Clip::LookAround : ES47Clip::Idle;
	// Sitting while it lets itself be found, too far off for any lamp to show there is nothing under it (a planned one inside the lamp's
	// reach, to RiseM): it stays down while its legs are still and it perceives the player no nearer than that. Once up it stays up.
	const bool bWasSitting = bSits;
	const double Rise = In.bPlannedSit ? In.RiseM : W.SitBeyond;
	bSits = bSits && In.Pace <= 0 && K.Stir >= Rise;
	if (bSits) Do.Stand = ES47Clip::Sit;
	Do.bRose = bWasSitting && !bSits;
	Do.bRoseKnowing = Do.bRose && In.Pace <= 0;
	// The first time a lamp finds it, it stops dead for the length of that, whatever it was doing (seen in it: drawn, and the clip there).
	FreezeLeft = FMath::Max(0., FreezeLeft - Dt);
	if (!bFreezeTried && !bSits && ShhLeft <= 0 && In.bLampOnIt && In.bDrawn && In.bFreezeClip)
	{
		bFreezeTried = true; FreezeLeft = FMath::Max(0., In.FreezeSeconds); Do.bFroze = true;
	}
	// Held in a lamp close by, once a visit and not often, a finger to its mouth; it stands for as long as that takes.
	ShhLeft = FMath::Max(0., ShhLeft - Dt);
	if (!bShhTried && FreezeLeft <= 0 && In.bLampOnIt && K.Near < W.ShhWithin && In.bDrawn && In.bShhClip)
	{
		bShhTried = true;
		const float Roll = In.ShhRoll >= 0 ? In.ShhRoll : FMath::FRand();
		if (Roll < W.ShhChance) { ShhLeft = FMath::Max(0., In.ShhSeconds); Do.bShh = ShhLeft > 0; }
	}
	Do.Pace = ShhLeft > 0 || FreezeLeft > 0 ? 0. : In.Pace;
	Do.Act = ShhLeft > 0 ? ES47Clip::Shh : FreezeLeft > 0 ? ES47Clip::Freeze : ES47Clip::Num;
	Do.bSits = bSits;
	return Do;
}

bool FS47TallOne::Lights(const FKnow& K, const FReachIn& R) const
{
	// Its light goes before it, once it has stood its first seconds, and not while it freezes. A lamp reaches 25 m: before its first
	// freeze, with the player's lamp on, it waits until nearer, so that it gets to freeze before their light comes on, not under it.
	const S47AlienProfile::FVisit& V = Numbers();
	if (R.Clock < V.WaitSeconds || R.Rounds >= V.Tall.MaxRounds || !R.bMayLight || FreezeLeft > 0) return false;
	const bool bLampFirst = !bFreezeTried && R.bLampOn;
	return K.Near < (R.Rounds == 0 ? (bLampFirst ? V.Tall.LightReachLamp : V.Tall.LightReach) : V.Tall.LightReachAgain);
}

S47AlienProfile::FGoalIn FS47TallOne::GoalIn(const FVector& BodyFeet, const S47AlienProfile::FAnchor* Anchor, bool bSeenNow) const
{
	S47AlienProfile::FGoalIn In;
	In.Body = BodyFeet; In.bSeen = bSeenNow;
	In.SeenAge = SeenAge; In.SeenAt = SeenAt;
	if (Anchor) { In.bHasAnchor = true; In.Anchor = Anchor->At; In.AnchorFwd = Anchor->Fwd; In.AnchorHalfLength = Anchor->HalfLength; In.AnchorHalfWidth = Anchor->HalfWidth; }
	return In;
}

FS47TallOne::FLegs FS47TallOne::Pursue(double Dt, const FKnow& K, const FS47FieldChase& Chase, const FVector& BodyFeet, const S47AlienProfile::FAnchor* Anchor, double ChasePace, bool bMay)
{
	FLegs L; L.Goal = L.Face = Chase.Goal(); L.Pace = ChasePace;
	if (!S47AlienProfile::GoalsOn()) return L;
	Dt = FMath::IsFinite(Dt) ? FMath::Max(0., Dt) : 0.;
	// What it knows, from K alone: seen, or its lamp held on it. A sound only stirs it.
	SeenAge = FMath::Min(1e9, SeenAge + Dt);
	if (K.bHas) { SeenAt = K.At; SeenAge = 0; }
	const bool bSearch = Chase.Phase() == FS47FieldChase::EPhase::Search;
	if (!bSearch) { bHoldChosen = bHolding = false; }
	// (held by a lamp, a sound or the truck's lure: it lets its hold go, and chooses again once that lets it go, if it still searches)
	if (!bMay) { bHolding = bHoldChosen = false; return L; }
	if (bSearch && !bHoldChosen)
	{
		// Its search begins: it chooses once, on what it knows then.
		bHoldChosen = true;
		// ALIEN-AGENDA-20261124: the leader in Listener holds where it lost them before it presses (S47AlienAgenda::TallHolds; 0: the card)
		S47AlienProfile::FCard Steered = S47AlienProfile::Card(S47AlienAI::EKind::Tall);
		if (S47AlienAgenda::TallHolds(S47AlienAgenda::Tonight()))
		{
			S47AlienProfile::EGoal* Order = Steered.Pursuit.Order;
			for (int32 I = 1; I < 3; ++I) if (Order[I] == S47AlienProfile::EGoal::Hold) { for (int32 J = I; J > 0; --J) Order[J] = Order[J - 1]; Order[0] = S47AlienProfile::EGoal::Hold; break; }
		}
		L.Do = S47AlienProfile::NextGoal(Steered, GoalIn(BodyFeet, Anchor, K.bHas));
		bHolding = L.Do.Goal == S47AlienProfile::EGoal::Hold && L.Do.Act == S47AlienProfile::EAct::Hold;
		if (bHolding)
		{
			HoldAt = L.Do.Where;
			HoldFace = SeenAge < 1e8 ? SeenAt : Chase.SearchCentre();
			// (standing where it lost them: it faces on the way it came, over the ground; three-space x and z)
			if (FVector2D::Distance(FVector2D(HoldFace.X, HoldFace.Z), FVector2D(HoldAt.X, HoldAt.Z)) < .5)
			{
				FVector On = HoldAt - BodyFeet; On.Y = 0;
				HoldFace = HoldAt + (On.SizeSquared() < .01 ? FVector(1, 0, 0) : On.GetSafeNormal()) * 4.;
			}
		}
	}
	else if (!bSearch && K.bHas)
	{
		// Seen: it presses on, its chase's own goal and pace (its slow one).
		L.Do = S47AlienProfile::NextGoal(S47AlienProfile::Card(S47AlienAI::EKind::Tall), GoalIn(BodyFeet, Anchor, true));
	}
	if (!bHolding || !bSearch) return L;
	// Holding: to its place at its blind pace, then still there, facing where it lost them.
	L.bHolds = true; L.Goal = HoldAt;
	const bool bThere = FVector2D::Distance(FVector2D(BodyFeet.X, BodyFeet.Z), FVector2D(HoldAt.X, HoldAt.Z)) < .5;
	L.Face = bThere ? HoldFace : HoldAt;
	L.Pace = bThere ? 0. : FS47FieldChase::Temper(2).BlindSpeed;
	return L;
}

S47AlienAI::FIntent FS47TallOne::Think(S47AlienAI::FBrain& B, S47AlienAI::FKnown& Mem, const S47AlienAI::FSense& Real, const FVector2D& Body,
	const FVector2D& Player, double BodyYaw, S47AlienAI::EUse Use, double Dt)
{
	// What its role lets it know (S47AlienAI::Observed: in INVASION the named exception, InvasionTrueReading; as a watcher what it saw
	// and heard), and the shared brain's Tall One on that. The same answers as FS47DevWaves's own call, held tick for tick.
	using namespace S47AlienAI;
	return S47AlienAI::Think(B, EKind::Tall, Observed(Mem, EKind::Tall, Real, Body, Player, BodyYaw, Use), Use, Dt);
}
