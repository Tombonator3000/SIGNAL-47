#include "S47PaleOne.h"
#include "S47AlienAgenda.h"
#include "HAL/IConsoleManager.h"

// ALIEN-OWNER-20261123: see the header. Held by S47AlienAIRisk's self-test (lines "alien-ai-risk: P...").
namespace S47PaleOneLocal
{
	TAutoConsoleVariable<int32> CvOwner(TEXT("s47.alien.PaleOwner"), 1, TEXT("ALIEN-OWNER-20261123 (TODO ALIEN-AI: one decision owner per figure; the Tall One was first, s47.alien.TallOwner): 1 the Pale One's one decision owner (FS47PaleOne) decides for it wherever it acts on its own: at a site or field visit (the low one, kind 1) its light over a roof, its reach to take and its rush come from what it knows (seen, or a lamp held on it; a sound heard only sends it), unaware it walks to where the player stood when the visit began, a camera flash holds it a moment and lets it go again, and it listens where it lost the player (s47.alien.PaleListen); as Freeform's watcher and in INVASION it goes through the same owner to the shared brain (INVASION keeps its named exception, the true reading). 0 the old path: the site's own reads by the player's true distance, the body walking to where the player stands as it comes out, the flash's hold the site's, FS47DevWaves calling the shared brain itself. Chosen as each visit begins."));
	TAutoConsoleVariable<int32> CvListen(TEXT("s47.alien.PaleListen"), 1, TEXT("ALIEN-OWNER-20261123: with s47.alien.PaleOwner 1, the Pale One at a visit, come to the place it last knew of the player (or was drawn to) and finding nobody, stops dead for 3.2 s, holds its breath (its rasp goes quiet) and turns its head one way and the other before it searches, twice a visit at most; seen, heard or held by a lamp or a sound, it stops listening at once. Gives the player a moment to keep still or slip away. 0 it searches at once, as before."));
	TAutoConsoleVariable<int32> CvSay(TEXT("s47.alien.PaleOwnerSay"), 1, TEXT("ALIEN-OWNER-20261123: 1 the player's thought, once a visit, when the Pale One is seen to stop and listen where they were (in place of the chase's \"It is looking where I was.\"); 0 the chase's own line, as before."));
}

bool FS47PaleOne::On() { return S47PaleOneLocal::CvOwner.GetValueOnGameThread() != 0; }
bool FS47PaleOne::ListenOn() { return S47PaleOneLocal::CvListen.GetValueOnGameThread() != 0; }
bool FS47PaleOne::SayOn() { return S47PaleOneLocal::CvSay.GetValueOnGameThread() != 0; }

const S47AlienProfile::FVisit& FS47PaleOne::Numbers()
{
	// ALIEN-PROFILE-20261123: its card's; with s47.alien.Profiles 0 its own of 23 November, as they were.
	static const S47AlienProfile::FVisit Own = []
	{
		S47AlienProfile::FVisit V;
		V.WaitSeconds = GatherSeconds; V.RoofWithin = RoofWithin; V.TakeReach = TakeReach;
		V.Pale.ListenSeconds = ListenSeconds; V.Pale.Sweep = ListenSweep; V.Pale.SweepRate = ListenSweepRate; V.Pale.PerVisit = ListensPerVisit;
		return V;
	}();
	return S47AlienProfile::On() ? S47AlienProfile::Card(S47AlienAI::EKind::Pale).Visit : Own;
}

const TCHAR* FS47PaleOne::RoleName(ERole Role)
{
	switch (Role) { case ERole::Visit: return TEXT("visit"); case ERole::Watch: return TEXT("watcher"); default: return TEXT("INVASION"); }
}

FS47PaleOne::FKnow FS47PaleOne::Know(const FS47Observed& Obs, const FVector& BodyFeet)
{
	FKnow K;
	if (Obs.Seen) { K.bHas = true; K.At = Obs.Seen->At; K.From = Obs.Seen->From; }
	else if (Obs.Held && Obs.Held->From == ES47From::Lamp) { K.bHas = true; K.At = Obs.Held->At; K.From = ES47From::Lamp; }
	if (K.bHas) K.Near = FVector::Dist(BodyFeet, K.At);
	if (!FMath::IsFinite(K.Near)) { K = FKnow(); }
	K.bHeard = Obs.Heard.IsSet() && FMath::IsFinite(Obs.Heard->At.X) && FMath::IsFinite(Obs.Heard->At.Y) && FMath::IsFinite(Obs.Heard->At.Z);
	if (K.bHeard) K.HeardAt = Obs.Heard->At;
	return K;
}

FS47PaleOne::FKnow FS47PaleOne::TrueReading(const FVector& PlayerFeet, const FVector& BodyFeet)
{
	// As the site read it before the contract: the player's feet, always.
	FKnow K;
	K.bHas = true; K.At = PlayerFeet; K.From = ES47From::Sight;
	K.Near = FVector::Dist(BodyFeet, PlayerFeet);
	if (!FMath::IsFinite(K.Near)) K = FKnow();
	return K;
}

void FS47PaleOne::BeginVisit()
{
	*this = FS47PaleOne();
}

FS47PaleOne::FBodyDo FS47PaleOne::StepBody(double Dt, const FKnow& K, const FBodyIn& In)
{
	FBodyDo Do;
	Dt = FMath::IsFinite(Dt) ? FMath::Max(0., Dt) : 0.;
	const S47AlienProfile::FPaleListen& L = Numbers().Pale;
	HeldLeft = FMath::Max(0., HeldLeft - Dt);
	const bool bKnows = K.bHas || K.bHeard;
	if (ListenLeft > 0)
	{
		// Seen or heard, held by a lamp or a sound, or its chase no longer searching (found, drawn to a sound, a flash): it stops
		// listening at once, and its chase does the rest.
		if (bKnows || !In.bSearching || !In.bMay || !In.bListenOn) { ListenLeft = 0; Do.bEnded = true; Do.bEndedKnowing = bKnows; }
		else
		{
			ListenClock += Dt; ListenLeft = FMath::Max(0., ListenLeft - Dt);
			if (ListenLeft <= 0) Do.bEnded = true;
		}
	}
	else if (In.bArrived && In.bListenOn && In.bMay && !bKnows && HeldLeft <= 0 && NListens < L.PerVisit && L.ListenSeconds > 0)
	{
		// Come to the place it last knew of the player, and nobody there: still, its breath held, its head turning, before it chooses.
		ListenLeft = L.ListenSeconds; ListenClock = 0; ++NListens; Do.bBegan = true;
	}
	Do.bListening = ListenLeft > 0;
	Do.HeadOff = Do.bListening ? FMath::Sin(ListenClock * L.SweepRate) * L.Sweep : 0.;
	return Do;
}

S47AlienProfile::FGoalIn FS47PaleOne::GoalIn(const FVector& BodyFeet) const
{
	S47AlienProfile::FGoalIn In;
	In.Body = BodyFeet;
	In.SeenAge = SeenAge; In.SeenAt = SeenAt; In.bSeen = SeenAge <= 0;
	In.bHasBefore = bHasBefore; In.SeenBefore = SeenBefore;
	In.HeardAge = HeardAge; In.HeardAt = HeardAt;
	return In;
}

S47AlienProfile::FGoalDo FS47PaleOne::Pursue(double Dt, const FKnow& K, FS47FieldChase& Chase, FS47FieldChase::ECue Cue, const FVector& BodyFeet, bool bMay)
{
	if (!S47AlienProfile::GoalsOn()) return S47AlienProfile::FGoalDo();
	Dt = FMath::IsFinite(Dt) ? FMath::Max(0., Dt) : 0.;
	// What it knows, from K alone: seen (or its lamp held on it), a sound heard. Never where the player truly is.
	SeenAge = FMath::Min(1e9, SeenAge + Dt); HeardAge = FMath::Min(1e9, HeardAge + Dt);
	if (K.bHas)
	{
		// The way the player was going: a trail point that follows its sightings on a lead of TrailM (the first sighting to begin with).
		constexpr double TrailM = 1.5;
		if (SeenAge >= 1e8) { SeenBefore = K.At; bHasBefore = false; }
		else
		{
			FVector Lead = K.At - SeenBefore; Lead.Y = 0;
			if (Lead.SizeSquared() > TrailM * TrailM) { SeenBefore = K.At - Lead.GetSafeNormal() * TrailM; bHasBefore = true; }
		}
		SeenAt = K.At; SeenAge = 0;
	}
	if (K.bHeard) { HeardAt = K.HeardAt; HeardAge = 0; }
	if (Cue != FS47FieldChase::ECue::Searching || !bMay) return S47AlienProfile::FGoalDo();
	// ALIEN-AGENDA-20261124: the sampler in Sample and Retrieve finds again whom it has seen first, and keeps its sighting longer
	// (S47AlienAgenda::PaleRefindsFirst; s47.alien.Agenda 0: the card as it is)
	S47AlienProfile::FCard Steered = S47AlienProfile::Card(S47AlienAI::EKind::Pale);
	if (S47AlienAgenda::PaleRefindsFirst(S47AlienAgenda::Tonight()))
	{
		S47AlienProfile::EGoal* Order = Steered.Pursuit.Order;
		for (int32 I = 1; I < 3; ++I) if (Order[I] == S47AlienProfile::EGoal::Refind) { for (int32 J = I; J > 0; --J) Order[J] = Order[J - 1]; Order[0] = S47AlienProfile::EGoal::Refind; break; }
		Steered.Pursuit.KnownFor *= S47AlienAgenda::PaleKnownForK;
	}
	const S47AlienProfile::FGoalDo Do = S47AlienProfile::NextGoal(Steered, GoalIn(BodyFeet));
	if (Do.Goal == S47AlienProfile::EGoal::Refind && Do.Act == S47AlienProfile::EAct::Search)
	{
		Chase.Recentre(Do.Where, BodyFeet);
		// AGENDA2-20261124: its search for whom it saw tonight, steered by the agenda (a yard's or field's visit): the road's crossing
		// this night is the crab's by preference (S47AlienAgenda::NoteRefind, CrabLowShare). Nothing with s47.alien.Agenda 0 or
		// outside Sample and Retrieve.
		if (S47AlienAgenda::PaleRefindsFirst(S47AlienAgenda::Tonight())) S47AlienAgenda::NoteRefind(S47AlienAgenda::Tonight());
	}
	return Do;
}

S47AlienAI::FIntent FS47PaleOne::Think(S47AlienAI::FBrain& B, S47AlienAI::FKnown& Mem, const S47AlienAI::FSense& Real, const FVector2D& Body,
	const FVector2D& Player, double BodyYaw, S47AlienAI::EUse Use, double Dt)
{
	// What its role lets it know (S47AlienAI::Observed: in INVASION the named exception, InvasionTrueReading; as a watcher what it saw
	// and heard), and the shared brain's Pale on that. The same answers as FS47DevWaves's own call, held tick for tick.
	using namespace S47AlienAI;
	return S47AlienAI::Think(B, EKind::Pale, Observed(Mem, EKind::Pale, Real, Body, Player, BodyYaw, Use), Use, Dt);
}
