#include "S47AlienProfile.h"
#include "HAL/IConsoleManager.h"
#include "S47TallOne.h"
#include "S47PaleOne.h"
#include "S47RoswellBrain.h"
#include "S47AlienAgenda.h"

// ALIEN-PROFILE-20261123: see the header. The cards are written out here, number by number, and the self-test holds them to the owners'
// and the legs' own (FS47TallOne, FS47PaleOne, FS47FieldChase::OwnTemper), so that tuning a card is a decision.
namespace S47AlienProfileLocal
{
	// (named one by one, not a using-directive: in a unity build another file's own using-directive must not make a name here ambiguous)
	using S47AlienProfile::ELean; using S47AlienProfile::EGoal; using S47AlienProfile::ESign; using S47AlienProfile::FCard; using S47AlienProfile::FVisit;
	using S47AlienProfile::FTestHold; using S47AlienProfile::Card; using S47AlienProfile::Cards; using S47AlienProfile::OfVisit; using S47AlienProfile::On;
	using S47AlienProfile::Describe; using S47AlienProfile::GoalName;
	using S47AlienAI::EKind;

	TAutoConsoleVariable<int32> CvProfiles(TEXT("s47.alien.Profiles"), 1, TEXT("ALIEN-PROFILE-20261123 (TODO ALIEN-AI: profiles that differ on their goals, after one decision owner per figure): 1 each figure's owner and legs read its card in the figures' one profile table (S47AlienProfile.h: its goal, its signature, its four leans, and the numbers it acts by: its senses and speeds at a visit, FS47FieldChase::Temper; its waits, reaches, seat, lights and listen, FS47TallOne::Numbers and FS47PaleOne::Numbers; as a watcher and in INVASION the shared brain's numbers for its kind, S47AlienAI::Profile, as before); 0 the owners' and the legs' own numbers, as before. The cards are those numbers of 23 November to the bit, so both give the same play today; 0 is the way back once a card is tuned. Read every step."));
	int32 Force = -1;              // FTestHold: 1 the cards, 0 the owners' own, -1 the switch
	// ALIEN-GOALS-20261124 (S47AlienProfile.h, NextGoal): read every step.
	TAutoConsoleVariable<int32> CvGoals(TEXT("s47.alien.Goals"), 1, TEXT("ALIEN-GOALS-20261124 (TODO ALIEN-AI: profiles that differ on their goals): 1 each figure's decision owner picks its next intent from its card's goals, on what it saw and heard only, and maps it onto a state it already has: the Pale One, come to where it lost the player, investigates a sound newer than its sighting, else searches past its last sighting the way the player was going (find again); the Tall One, having lost the player, does not ring the place but holds where it lost them, or stands beside the truck left idling near there, and presses on at its slow pace only once it sees them again; the small ones keep further off in cover (observe) and now and then, unwatched, stand up plain to see at their cover a moment and then slip away (show). 0 as before, the same answers tick for tick. Read every step."));
	int32 GoalsForce = -1;         // FGoalsHold: 1 on, 0 off, -1 the switch
	const FCard* Tuned = nullptr;  // FTestHold: cards in place of the table
	constexpr int32 NumCards = int32(EKind::Num);

	FCard ProfSmallCard()
	{
		FCard C;
		C.Id = TEXT("the small ones"); C.Kind = EKind::Small; C.VisitWho = 0; C.Night = ES47AlienKind::Roswell;
		C.Goal = EGoal::Investigate; C.Sign = ESign::Peek;
		C.Leans.Curious = ELean::High; C.Leans.Aggressive = ELean::Low; C.Leans.Cautious = ELean::High; C.Leans.Persistent = ELean::Mid;
		C.Wants = TEXT("investigate the unexpected from a safe distance: it watches a long while before it comes, and goes to look where something fell");
		C.Shows = TEXT("it goes from cover to cover and peeks out; a fresh sound or a lamp on it stops it dead");
		C.Owner = TEXT("FS47SmallOne");
		// ALIEN-GOALS-20261124: a fresh sound it goes to look at (as before); else it shows itself a moment now and then; else it keeps
		// its distance in cover.
		C.Pursuit.Order[0] = EGoal::Investigate; C.Pursuit.Order[1] = EGoal::Show; C.Pursuit.Order[2] = EGoal::Observe;
		C.Pursuit.InvestigateFor = 4; C.Pursuit.KnownFor = 12; C.Pursuit.ObserveM = 10; C.Pursuit.ShowEvery = 18; C.Pursuit.ShowSeconds = 2;
		FS47FieldChase::FTemper& T = C.Legs;
		T.SeeReach = 24; T.ViewDot = .34; T.HearK = 1; T.NoticeSeconds = .6; T.MemorySeconds = 6; T.SearchSeconds = 10; T.SearchRadius = 3.5;
		T.WalkSpeed = .9; T.HuntSpeed = 2.8; T.NearSpeed = 0; T.NearWithin = 0; T.BlindSpeed = 1.15; T.SearchSpeed = 1; T.ReacquireK = .5; T.bFreezesInLamp = false;
		return C; // (its visit is its group's: no waits or reaches of its own)
	}
	FCard ProfPaleCard()
	{
		FCard C;
		C.Id = TEXT("the Pale One"); C.Kind = EKind::Pale; C.VisitWho = 1; C.Night = ES47AlienKind::Pale;
		C.Goal = EGoal::Refind; C.Sign = ESign::Listen;
		C.Leans.Curious = ELean::Mid; C.Leans.Aggressive = ELean::High; C.Leans.Cautious = ELean::Mid; C.Leans.Persistent = ELean::High;
		C.Wants = TEXT("find again someone it sensed: it follows the last place it was sure of the player, and searches there longest");
		C.Shows = TEXT("come to where it lost the player and finding nobody, it stops dead, holds its breath and turns its head before it searches");
		C.Owner = TEXT("FS47PaleOne");
		// ALIEN-GOALS-20261124: the last sound newer than its sighting it investigates; else it searches past where it last saw the player.
		C.Pursuit.Order[0] = EGoal::Investigate; C.Pursuit.Order[1] = EGoal::Refind;
		C.Pursuit.InvestigateFor = 8; C.Pursuit.KnownFor = 20; C.Pursuit.RefindAheadM = 4;
		FS47FieldChase::FTemper& T = C.Legs;
		T.SeeReach = 28; T.ViewDot = .1; T.HearK = 1.3; T.NoticeSeconds = .45; T.MemorySeconds = 8; T.SearchSeconds = 20; T.SearchRadius = 4.5;
		T.WalkSpeed = 1; T.HuntSpeed = 1.8; T.NearSpeed = 3.2; T.NearWithin = 13; T.BlindSpeed = 2.2; T.SearchSpeed = 1.2; T.ReacquireK = .5; T.bFreezesInLamp = false;
		FVisit& V = C.Visit;
		V.WaitSeconds = 1.6; V.RoofWithin = 14; V.TakeReach = 1.9;
		V.Pale.ListenSeconds = 3.2; V.Pale.Sweep = .95; V.Pale.SweepRate = 1.4; V.Pale.PerVisit = 2;
		return C;
	}
	FCard ProfTallCard()
	{
		FCard C;
		C.Id = TEXT("the Tall One"); C.Kind = EKind::Tall; C.VisitWho = 2; C.Night = ES47AlienKind::Tall;
		C.Goal = EGoal::Hold; C.Sign = ESign::Freeze;
		C.Leans.Curious = ELean::Low; C.Leans.Aggressive = ELean::High; C.Leans.Cautious = ELean::High; C.Leans.Persistent = ELean::High;
		C.Wants = TEXT("hold its place and wait for a sure opening: it stands to be found, sits far off, and comes only once it has the player");
		C.Shows = TEXT("the first time a lamp finds it, it stops dead in the middle of a step");
		C.Owner = TEXT("FS47TallOne");
		// ALIEN-GOALS-20261124: seen, it presses on at its slow pace; lost, it holds (where it lost them, or by the idling truck near there).
		C.Pursuit.Order[0] = EGoal::Press; C.Pursuit.Order[1] = EGoal::Hold;
		C.Pursuit.KnownFor = 30; C.Pursuit.HoldAnchorM = 10; C.Pursuit.HoldShortM = 2.5; C.Pursuit.HoldClearM = 1.1; // (its body about .5 m round, .6 m to spare)
		FS47FieldChase::FTemper& T = C.Legs;
		T.SeeReach = 40; T.ViewDot = .35; T.HearK = .7; T.NoticeSeconds = 1.2; T.MemorySeconds = 5; T.SearchSeconds = 13; T.SearchRadius = 3.5;
		T.WalkSpeed = .75; T.HuntSpeed = 1.35; T.NearSpeed = .75; T.NearWithin = 30; T.BlindSpeed = 1; T.SearchSpeed = .6; T.ReacquireK = .7; T.bFreezesInLamp = true;
		FVisit& V = C.Visit;
		V.WaitSeconds = 12; V.RoofWithin = 26; V.TakeReach = 1.5;
		V.Tall.SitBeyond = 26; V.Tall.SitChance = .5; V.Tall.ShhWithin = 12; V.Tall.ShhChance = .4;
		V.Tall.LookTurn = 34; V.Tall.ObserveSeconds = 13; V.Tall.LookAboutSeconds = 13;
		V.Tall.LightReach = 26; V.Tall.LightReachLamp = 14; V.Tall.LightReachAgain = 10; V.Tall.MaxRounds = 2;
		return C;
	}
	// The three INVASION-only figures: their goal, signature and leans; their numbers are the shared brain's (S47AlienAI::Profile).
	FCard ProfBrainCard(EKind Kind)
	{
		FCard C;
		C.Kind = Kind; C.Owner = TEXT("S47AlienAI::Think (FS47DevWaves feeds it)");
		switch (Kind)
		{
		case EKind::Crab:
			C.Id = TEXT("the crab"); C.Goal = EGoal::Press; C.Sign = ESign::LowRush;
			C.Pursuit.Order[0] = EGoal::Press; // (ALIEN-GOALS-20261124: the shared brain's figures have their goal on the card; no owner acts on it yet.
			// AGENDA2-20261124: in Freeform it is seen at work as the crawler on the road, S47RoadGlimpse's staged crossing, the crew's
			// tool and not a cryptid: this card is that one's too, S47AlienProfile::OfFigure; a kind-1 visit's crab body still plays the Pale One's card)
			C.Leans.Curious = ELean::Low; C.Leans.Aggressive = ELean::High; C.Leans.Cautious = ELean::Low; C.Leans.Persistent = ELean::Mid;
			C.Wants = TEXT("press a sure target in short, low runs");
			C.Shows = TEXT("low to the ground and weaving, it comes in fast, then straight at the last");
			break;
		case EKind::Nordic:
			C.Id = TEXT("the Nordic"); C.Night = ES47AlienKind::Nordic; C.Goal = EGoal::Observe; C.Sign = ESign::CloseRound;
			C.Pursuit.Order[0] = EGoal::Observe; C.Pursuit.ObserveM = 14;
			C.Leans.Curious = ELean::Mid; C.Leans.Aggressive = ELean::Low; C.Leans.Cautious = ELean::High; C.Leans.Persistent = ELean::Mid;
			C.Wants = TEXT("keep its distance and observe; with its own, close round a place they know");
			C.Shows = TEXT("they keep together and close round in a ring that tightens");
			break;
		default:
			C.Id = TEXT("the Cosmic one"); C.Night = ES47AlienKind::Cosmic; C.Goal = EGoal::Show; C.Sign = ESign::Blink;
			C.Pursuit.Order[0] = EGoal::Show; C.Pursuit.KnownFor = 30; C.Pursuit.ShowEvery = 20; C.Pursuit.ShowSeconds = 1.5;
			C.Leans.Curious = ELean::Mid; C.Leans.Aggressive = ELean::Low; C.Leans.Cautious = ELean::High; C.Leans.Persistent = ELean::Low;
			C.Wants = TEXT("show its light and go");
			C.Shows = TEXT("looked at squarely a moment, it is somewhere else");
			break;
		}
		return C;
	}
	const FCard* ProfTable()
	{
		static const FCard All[NumCards] = { ProfSmallCard(), ProfPaleCard(), ProfTallCard(), ProfBrainCard(EKind::Crab), ProfBrainCard(EKind::Nordic), ProfBrainCard(EKind::Cosmic) };
		return Tuned ? Tuned : All;
	}
}

bool S47AlienProfile::On()
{
	const int32 Forced = S47AlienProfileLocal::Force;
	return Forced >= 0 ? Forced != 0 : S47AlienProfileLocal::CvProfiles.GetValueOnGameThread() != 0;
}

TConstArrayView<S47AlienProfile::FCard> S47AlienProfile::Cards()
{
	return TConstArrayView<FCard>(S47AlienProfileLocal::ProfTable(), S47AlienProfileLocal::NumCards);
}

const S47AlienProfile::FCard& S47AlienProfile::Card(S47AlienAI::EKind Kind)
{
	return S47AlienProfileLocal::ProfTable()[FMath::Clamp(int32(Kind), 0, S47AlienProfileLocal::NumCards - 1)];
}

const S47AlienProfile::FCard& S47AlienProfile::OfVisit(int32 Who)
{
	// As FS47FieldChase::Temper and S47AlienKinds::OfVisit have it: 1 the low one, 2 the Tall One, anything else the small ones.
	return Card(Who == 1 ? S47AlienAI::EKind::Pale : Who == 2 ? S47AlienAI::EKind::Tall : S47AlienAI::EKind::Small);
}

const S47AlienProfile::FCard* S47AlienProfile::OfFigure(const FString& Id)
{
	const FString L = S47AlienAgenda::CrewAlias(Id).ToLower();
	if (L == TEXT("crab")) return &Card(S47AlienAI::EKind::Crab);
	if (L == TEXT("small") || L == TEXT("roswell")) return &Card(S47AlienAI::EKind::Small);
	if (L == TEXT("pale")) return &Card(S47AlienAI::EKind::Pale);
	if (L == TEXT("tall")) return &Card(S47AlienAI::EKind::Tall);
	if (L == TEXT("nordic")) return &Card(S47AlienAI::EKind::Nordic);
	if (L == TEXT("cosmic")) return &Card(S47AlienAI::EKind::Cosmic);
	return nullptr;
}

const TCHAR* S47AlienProfile::GoalName(EGoal Goal)
{
	switch (Goal)
	{
	case EGoal::Investigate: return TEXT("investigate"); case EGoal::Refind: return TEXT("find again"); case EGoal::Hold: return TEXT("hold and wait");
	case EGoal::Press: return TEXT("press"); case EGoal::Observe: return TEXT("observe"); case EGoal::Show: return TEXT("show and go");
	default: return TEXT("none");
	}
}

const TCHAR* S47AlienProfile::SignName(ESign Sign)
{
	switch (Sign)
	{
	case ESign::Peek: return TEXT("peek from cover"); case ESign::Listen: return TEXT("stop and listen"); case ESign::Freeze: return TEXT("freeze in the lamp");
	case ESign::LowRush: return TEXT("low rush"); case ESign::CloseRound: return TEXT("close round"); case ESign::Blink: return TEXT("not where you looked");
	default: return TEXT("none");
	}
}

const TCHAR* S47AlienProfile::LeanName(ELean Lean)
{
	switch (Lean) { case ELean::Low: return TEXT("low"); case ELean::High: return TEXT("high"); default: return TEXT("middle"); }
}

FString S47AlienProfile::Describe(const FCard& C)
{
	// The numbers in use now: the card's, or its owner's and its legs' own (s47.alien.Profiles 0).
	FString Out = FString::Printf(TEXT("profile of %s (%s): it wants to %s (goal: %s); the player knows it by this: %s (signature: %s); curious %s, aggressive %s, cautious %s, persistent %s; its numbers are %s"),
		C.Id, C.Owner, C.Wants, GoalName(C.Goal), C.Shows, SignName(C.Sign), LeanName(C.Leans.Curious), LeanName(C.Leans.Aggressive), LeanName(C.Leans.Cautious),
		LeanName(C.Leans.Persistent), On() ? TEXT("its card's (s47.alien.Profiles 1)") : TEXT("its owner's own (s47.alien.Profiles 0)"));
	if (C.HasLegs())
	{
		const FS47FieldChase::FTemper& T = FS47FieldChase::Temper(C.VisitWho);
		Out += FString::Printf(TEXT("; at a visit it sees %.0f m, hears x%.2f, notices in %.2f s, hunts blind %.0f s, searches %.0f s"), T.SeeReach, T.HearK, T.NoticeSeconds, T.MemorySeconds, T.SearchSeconds);
	}
	const FVisit& V = C.Kind == S47AlienAI::EKind::Tall ? FS47TallOne::Numbers() : C.Kind == S47AlienAI::EKind::Pale ? FS47PaleOne::Numbers() : C.Visit;
	if (V.WaitSeconds > 0 || V.TakeReach > 0)
		Out += FString::Printf(TEXT(", waits %.1f s, brings its light over a roof within %.0f m, takes within %.1f m"), V.WaitSeconds, V.RoofWithin, V.TakeReach);
	const S47AlienAI::FProfile& B = C.Brain();
	Out += FString::Printf(TEXT("; as a watcher and in INVASION (S47AlienAI::Profile) pace x%.2f, sight %.0f m, comes straight in from %.0f m"), B.Pace, B.SightM, B.RushM);
	return Out;
}

// ---------------- ALIEN-GOALS-20261124: the next intent from the card's goals ----------------

bool S47AlienProfile::GoalsOn()
{
	const int32 Forced = S47AlienProfileLocal::GoalsForce;
	return Forced >= 0 ? Forced != 0 : S47AlienProfileLocal::CvGoals.GetValueOnGameThread() != 0;
}

const TCHAR* S47AlienProfile::ActName(EAct Act)
{
	switch (Act)
	{
	case EAct::Search: return TEXT("search"); case EAct::Approach: return TEXT("approach"); case EAct::Hold: return TEXT("hold");
	case EAct::Peek: return TEXT("peek"); case EAct::Withdraw: return TEXT("withdraw"); default: return TEXT("none");
	}
}

S47AlienProfile::FGoalDo S47AlienProfile::NextGoal(const FCard& C, const FGoalIn& In)
{
	const FPursuit& P = C.Pursuit;
	const auto GoalFlat = [](const FVector& A, const FVector& B) { return FVector2D::Distance(FVector2D(A.X, A.Z), FVector2D(B.X, B.Z)); };
	const auto GoalFin = [](const FVector& V) { return FMath::IsFinite(V.X) && FMath::IsFinite(V.Y) && FMath::IsFinite(V.Z); };
	const bool bSighting = In.SeenAge < 1e8 && GoalFin(In.SeenAt);
	const bool bSound = In.HeardAge < 1e8 && GoalFin(In.HeardAt);
	for (const EGoal G : P.Order)
	{
		FGoalDo Do; Do.Goal = G;
		switch (G)
		{
		case EGoal::Investigate:
			// A sound it took for the player, fresh, and newer than its last sighting: that place.
			if (In.bSeen || !bSound || In.HeardAge > P.InvestigateFor || (bSighting && In.HeardAge > In.SeenAge)) continue;
			Do.Act = EAct::Approach; Do.Where = In.HeardAt;
			return Do;
		case EGoal::Refind:
			// Lost from sight, the sighting fresh: past it, the way the player was going (two sightings apart), else at it.
			if (In.bSeen || !bSighting || In.SeenAge > P.KnownFor) continue;
			Do.Act = EAct::Search; Do.Where = In.SeenAt;
			if (In.bHasBefore && GoalFin(In.SeenBefore))
			{
				FVector Way = In.SeenAt - In.SeenBefore; Way.Y = 0;
				if (Way.SizeSquared() > .09) Do.Where += Way.GetSafeNormal() * P.RefindAheadM;
			}
			return Do;
		case EGoal::Hold:
		{
			// Lost from sight: where it lost them (else where it stands); the anchor near there, beside it toward that place.
			if (In.bSeen) continue;
			const FVector Lost = bSighting && In.SeenAge <= P.KnownFor ? In.SeenAt : In.Body;
			Do.Act = EAct::Hold; Do.Where = Lost;
			if (In.bHasAnchor && GoalFin(In.Anchor) && GoalFlat(In.Anchor, Lost) <= P.HoldAnchorM)
			{
				FVector Out = Lost - In.Anchor; Out.Y = 0;
				if (Out.SizeSquared() < .01) { Out = In.Body - In.Anchor; Out.Y = 0; }
				FVector Fwd = In.AnchorFwd; Fwd.Y = 0;
				if (In.AnchorHalfLength > 0 && In.AnchorHalfWidth > 0 && Fwd.SizeSquared() > 1e-6)
				{
					// Outside its hull, along its own axes: off the face nearest where it lost the player (the end or the side it stands
					// furthest out past), level with that point along the face, HoldClearM clear of it.
					Fwd = Fwd.GetSafeNormal();
					const FVector Side(Fwd.Z, 0, -Fwd.X);
					const double L = FVector::DotProduct(Out, Fwd), W = FVector::DotProduct(Out, Side);
					const double HL = In.AnchorHalfLength, HW = In.AnchorHalfWidth;
					if (FMath::Abs(L) - HL >= FMath::Abs(W) - HW)
						Do.Where = In.Anchor + Fwd * ((L < 0 ? -1. : 1.) * (HL + P.HoldClearM)) + Side * FMath::Clamp(W, -HW, HW);
					else
						Do.Where = In.Anchor + Side * ((W < 0 ? -1. : 1.) * (HW + P.HoldClearM)) + Fwd * FMath::Clamp(L, -HL, HL);
				}
				else Do.Where = In.Anchor + (Out.SizeSquared() < .01 ? FVector(1, 0, 0) : Out.GetSafeNormal()) * P.HoldShortM;
				Do.Where.Y = In.Anchor.Y;
			}
			return Do;
		}
		case EGoal::Press:
			if (!In.bSeen || !bSighting) continue;
			Do.Act = EAct::Approach; Do.Where = In.SeenAt;
			return Do;
		case EGoal::Show:
			// Unwatched at its cover, the player fresh in mind, not too often: upright a moment, then away.
			if (In.bWatched || !In.bAtCover || In.SinceShow < P.ShowEvery || P.ShowSeconds <= 0) continue;
			if (!((bSighting && In.SeenAge <= P.KnownFor) || (bSound && In.HeardAge <= P.KnownFor))) continue;
			Do.Act = EAct::Peek; Do.Where = bSighting ? In.SeenAt : In.HeardAt; Do.bShow = true;
			return Do;
		case EGoal::Observe:
			// From cover, at its distance; felt looked at, it draws back.
			Do.Act = In.bWatched ? EAct::Withdraw : EAct::Peek;
			Do.Where = bSighting ? In.SeenAt : bSound ? In.HeardAt : In.Body;
			return Do;
		default:
			continue;
		}
	}
	return FGoalDo();
}

S47AlienProfile::FGoalsHold::FGoalsHold(bool bOn) : Was(S47AlienProfileLocal::GoalsForce) { S47AlienProfileLocal::GoalsForce = bOn ? 1 : 0; }
S47AlienProfile::FGoalsHold::~FGoalsHold() { S47AlienProfileLocal::GoalsForce = Was; }

S47AlienProfile::FTestHold::FTestHold(bool bCards, TConstArrayView<FCard> InTuned)
	: WasForce(S47AlienProfileLocal::Force), WasTuned(S47AlienProfileLocal::Tuned)
{
	S47AlienProfileLocal::Force = bCards ? 1 : 0;
	S47AlienProfileLocal::Tuned = InTuned.Num() == S47AlienProfileLocal::NumCards ? InTuned.GetData() : nullptr;
}

S47AlienProfile::FTestHold::~FTestHold()
{
	S47AlienProfileLocal::Force = WasForce;
	S47AlienProfileLocal::Tuned = WasTuned;
}

// ---------------- the self-test ----------------

namespace S47AlienProfileLocal
{
	constexpr double ProfDt = 1. / 20.;
	double ProfFlat(const FVector& A, const FVector& B) { return FVector2D::Distance(FVector2D(A.X, A.Z), FVector2D(B.X, B.Z)); }

	// Field by field, to the bit: how many numbers, and the first that differs.
	struct FProfDiff
	{
		int32 N = 0;
		FString First;
		void Num(const TCHAR* Who, const TCHAR* What, double A, double B)
		{
			++N;
			if (A != B && First.IsEmpty()) First = FString::Printf(TEXT("%s %s is %g, its own %g"), Who, What, A, B);
		}
	};
	void ProfDiffLegs(FProfDiff& D, const TCHAR* Who, const FS47FieldChase::FTemper& A, const FS47FieldChase::FTemper& B)
	{
		D.Num(Who, TEXT("SeeReach"), A.SeeReach, B.SeeReach); D.Num(Who, TEXT("ViewDot"), A.ViewDot, B.ViewDot); D.Num(Who, TEXT("HearK"), A.HearK, B.HearK);
		D.Num(Who, TEXT("NoticeSeconds"), A.NoticeSeconds, B.NoticeSeconds); D.Num(Who, TEXT("MemorySeconds"), A.MemorySeconds, B.MemorySeconds);
		D.Num(Who, TEXT("SearchSeconds"), A.SearchSeconds, B.SearchSeconds); D.Num(Who, TEXT("SearchRadius"), A.SearchRadius, B.SearchRadius);
		D.Num(Who, TEXT("WalkSpeed"), A.WalkSpeed, B.WalkSpeed); D.Num(Who, TEXT("HuntSpeed"), A.HuntSpeed, B.HuntSpeed); D.Num(Who, TEXT("NearSpeed"), A.NearSpeed, B.NearSpeed);
		D.Num(Who, TEXT("NearWithin"), A.NearWithin, B.NearWithin); D.Num(Who, TEXT("BlindSpeed"), A.BlindSpeed, B.BlindSpeed); D.Num(Who, TEXT("SearchSpeed"), A.SearchSpeed, B.SearchSpeed);
		D.Num(Who, TEXT("ReacquireK"), A.ReacquireK, B.ReacquireK); D.Num(Who, TEXT("bFreezesInLamp"), A.bFreezesInLamp ? 1 : 0, B.bFreezesInLamp ? 1 : 0);
	}
	void ProfDiffVisit(FProfDiff& D, const TCHAR* Who, const FVisit& A, const FVisit& B)
	{
		D.Num(Who, TEXT("WaitSeconds"), A.WaitSeconds, B.WaitSeconds); D.Num(Who, TEXT("RoofWithin"), A.RoofWithin, B.RoofWithin); D.Num(Who, TEXT("TakeReach"), A.TakeReach, B.TakeReach);
		D.Num(Who, TEXT("SitBeyond"), A.Tall.SitBeyond, B.Tall.SitBeyond); D.Num(Who, TEXT("SitChance"), A.Tall.SitChance, B.Tall.SitChance);
		D.Num(Who, TEXT("ShhWithin"), A.Tall.ShhWithin, B.Tall.ShhWithin); D.Num(Who, TEXT("ShhChance"), A.Tall.ShhChance, B.Tall.ShhChance);
		D.Num(Who, TEXT("LookTurn"), A.Tall.LookTurn, B.Tall.LookTurn); D.Num(Who, TEXT("ObserveSeconds"), A.Tall.ObserveSeconds, B.Tall.ObserveSeconds);
		D.Num(Who, TEXT("LookAboutSeconds"), A.Tall.LookAboutSeconds, B.Tall.LookAboutSeconds); D.Num(Who, TEXT("LightReach"), A.Tall.LightReach, B.Tall.LightReach);
		D.Num(Who, TEXT("LightReachLamp"), A.Tall.LightReachLamp, B.Tall.LightReachLamp); D.Num(Who, TEXT("LightReachAgain"), A.Tall.LightReachAgain, B.Tall.LightReachAgain);
		D.Num(Who, TEXT("MaxRounds"), A.Tall.MaxRounds, B.Tall.MaxRounds); D.Num(Who, TEXT("ListenSeconds"), A.Pale.ListenSeconds, B.Pale.ListenSeconds);
		D.Num(Who, TEXT("Sweep"), A.Pale.Sweep, B.Pale.Sweep); D.Num(Who, TEXT("SweepRate"), A.Pale.SweepRate, B.Pale.SweepRate); D.Num(Who, TEXT("PerVisit"), A.Pale.PerVisit, B.Pale.PerVisit);
	}

	// What a figure did each tick of a replay.
	struct FProfRow
	{
		int32 Phase = 0, Stand = 0, Act = 0, Rounds = 0;
		double Pace = 0, Head = 0;
		bool bSits = false, bListen = false, bRoof = false, bLight = false, bTake = false;
		FVector At = FVector::ZeroVector;
	};
	FString ProfFirstDiff(const TArray<FProfRow>& A, const TArray<FProfRow>& B)
	{
		if (A.Num() != B.Num()) return FString::Printf(TEXT("the runs are %d and %d ticks long"), A.Num(), B.Num());
		for (int32 Tick = 0; Tick < A.Num(); ++Tick)
		{
			const FProfRow& X = A[Tick]; const FProfRow& Y = B[Tick];
			FString D;
			if (X.Phase != Y.Phase) D += FString::Printf(TEXT(" phase %s/%s"), FS47FieldChase::PhaseName(FS47FieldChase::EPhase(X.Phase)), FS47FieldChase::PhaseName(FS47FieldChase::EPhase(Y.Phase)));
			if (X.Pace != Y.Pace) D += FString::Printf(TEXT(" pace %.3f/%.3f"), X.Pace, Y.Pace);
			if (X.Stand != Y.Stand || X.Act != Y.Act) D += TEXT(" clip");
			if (X.bSits != Y.bSits) D += FString::Printf(TEXT(" sits %d/%d"), X.bSits ? 1 : 0, Y.bSits ? 1 : 0);
			if (X.bListen != Y.bListen || X.Head != Y.Head) D += FString::Printf(TEXT(" listen %d/%d"), X.bListen ? 1 : 0, Y.bListen ? 1 : 0);
			if (X.bRoof != Y.bRoof) D += FString::Printf(TEXT(" light over a roof %d/%d"), X.bRoof ? 1 : 0, Y.bRoof ? 1 : 0);
			if (X.bLight != Y.bLight || X.Rounds != Y.Rounds) D += FString::Printf(TEXT(" light %d/%d"), X.bLight ? 1 : 0, Y.bLight ? 1 : 0);
			if (X.bTake != Y.bTake) D += FString::Printf(TEXT(" reach %d/%d"), X.bTake ? 1 : 0, Y.bTake ? 1 : 0);
			if (X.At != Y.At) D += TEXT(" its place");
			if (!D.IsEmpty()) return FString::Printf(TEXT("tick %d (%.2f s):%s"), Tick, (Tick + 1) * ProfDt, *D);
		}
		return FString();
	}
	void ProfMove(FVector& Body, const FVector& Goal, double Pace)
	{
		FVector Way = Goal - Body; Way.Y = 0;
		if (Pace > 0 && !Way.IsNearlyZero()) Body += Way.GetSafeNormal() * FMath::Min(Way.Size(), Pace * ProfDt);
	}
	FS47Observed ProfSeen(bool bSeen, const FVector& Player)
	{
		return bSeen ? FS47FieldChase::Observe(true, Player, TOptional<FVector>(), FS47FieldChase::EBy::Sight) : FS47Observed();
	}

	// A visit's Tall One for 45 s, its owner on its clues and its legs a real chase (stepped as FS47FarmSite steps them): the player walks
	// in from 40 m, seen throughout, the lamp on it from 20 m to 8 m (bSeen), or unseen and unheard throughout (its legs walk it to where
	// it was drawn, 9 m off, search, and go). It sits first; bPlanned: a planned sitter (RiseM 17). Its light and reach as its chase lets.
	TArray<FProfRow> ProfTall(bool bSeen, bool bPlanned)
	{
		FS47TallOne Tall; Tall.BeginVisit(true);
		FS47FieldChase Chase; Chase.Reset(2, FVector(0, 0, 9));
		FVector Body = FVector::ZeroVector;
		int32 Rounds = 0;
		TArray<FProfRow> Rows; Rows.Reserve(900);
		for (int32 Tick = 0; Tick < 900; ++Tick)
		{
			const double Clock = (Tick + 1) * ProfDt;
			const FVector Player(0, 0, FMath::Max(Body.Z + .6, 40. - 1.1 * Clock));
			const double Dist = FVector::Dist(Body, Player);
			const bool bLamp = bSeen && Dist > 8 && Dist < 20;
			const FS47Observed Obs = ProfSeen(bSeen, Player);
			Chase.Step(ProfDt, Obs, Body);
			const FS47TallOne::FKnow K = FS47TallOne::Know(Obs, Body);
			const FVector Goal = Chase.Goal();
			double Legs = Clock < FS47TallOne::Numbers().WaitSeconds || ProfFlat(Body, Goal) < .5 ? 0. : Chase.Speed(K.Near);
			if (bPlanned && Tall.KeepsSeat(K, 17)) Legs = 0;
			if (FS47FieldChase::Temper(2).bFreezesInLamp && bLamp && Chase.Phase() == FS47FieldChase::EPhase::Hunt) Legs = 0;
			FS47TallOne::FBodyIn In; In.Clock = Clock; In.Pace = Legs; In.bLampOnIt = bLamp; In.bDrawn = true; In.bFreezeClip = In.bShhClip = true;
			In.FreezeSeconds = 1.2; In.ShhSeconds = 2; In.bPlannedSit = bPlanned; In.RiseM = 17; In.ShhRoll = .1f;
			const FS47TallOne::FBodyDo Do = Tall.StepBody(ProfDt, K, In);
			ProfMove(Body, Goal, Do.Pace);
			FS47TallOne::FReachIn R; R.Clock = Clock; R.Rounds = Rounds; R.bMayLight = Chase.MayTake(); R.bLampOn = bLamp;
			FProfRow Row;
			Row.Phase = int32(Chase.Phase()); Row.Stand = int32(Do.Stand); Row.Act = int32(Do.Act); Row.Pace = Do.Pace; Row.bSits = Do.bSits;
			Row.bLight = Tall.Lights(K, R); if (Row.bLight) ++Rounds;
			Row.Rounds = Rounds;
			Row.bRoof = Clock >= FS47TallOne::Numbers().WaitSeconds && FS47TallOne::RoofNear(K);
			Row.bTake = Tall.Takes(K, Chase.MayTake()); Row.At = Body;
			Rows.Add(Row);
		}
		return Rows;
	}

	// A visit's Pale One for 45 s, its owner on its clues and its legs a real chase: the player walks in from 40 m, seen throughout
	// (bSeen), or unseen and unheard throughout (to where it was drawn, 9 m off, a listen there, the search, giving up).
	TArray<FProfRow> ProfPale(bool bSeen)
	{
		FS47PaleOne Pale; Pale.BeginVisit();
		FS47FieldChase Chase; Chase.Reset(1, FVector(0, 0, 9));
		FVector Body = FVector::ZeroVector;
		TArray<FProfRow> Rows; Rows.Reserve(900);
		for (int32 Tick = 0; Tick < 900; ++Tick)
		{
			const double Clock = (Tick + 1) * ProfDt;
			const FVector Player(0, 0, FMath::Max(Body.Z + .5, 40. - 1.2 * Clock));
			const FS47Observed Obs = ProfSeen(bSeen, Player);
			const FS47FieldChase::ECue Cue = Chase.Step(ProfDt, Obs, Body);
			const FS47PaleOne::FKnow K = FS47PaleOne::Know(Obs, Body);
			FS47PaleOne::FBodyIn In; In.bArrived = Cue == FS47FieldChase::ECue::Searching; In.bSearching = Chase.Phase() == FS47FieldChase::EPhase::Search; In.bListenOn = true;
			const FS47PaleOne::FBodyDo Do = Pale.StepBody(ProfDt, K, In);
			const FVector Goal = Chase.Goal();
			const double Legs = Clock < FS47PaleOne::Numbers().WaitSeconds || ProfFlat(Body, Goal) < .5 ? 0. : Chase.Speed(FS47PaleOne::RushFrom(K));
			FProfRow Row;
			Row.Pace = Pale.Pace(Legs);
			ProfMove(Body, Goal, Row.Pace);
			Row.Phase = int32(Chase.Phase()); Row.Head = Do.HeadOff; Row.bListen = Do.bListening;
			Row.bRoof = Clock >= FS47PaleOne::Numbers().WaitSeconds && FS47PaleOne::RoofNear(K);
			Row.bTake = Pale.Takes(K, Chase.MayTake()); Row.At = Body;
			Rows.Add(Row);
		}
		return Rows;
	}

	// The small ones' legs (Who 0): the player seen 10 m off for 2 s, then gone; the hunt to the last place, the ring, giving up.
	TArray<FProfRow> ProfSmallLegs()
	{
		FS47FieldChase Chase; Chase.Reset(0, FVector(0, 0, 20));
		FVector Body = FVector::ZeroVector;
		TArray<FProfRow> Rows; Rows.Reserve(700);
		for (int32 Tick = 0; Tick < 700; ++Tick)
		{
			const double Clock = (Tick + 1) * ProfDt;
			const FS47Observed Obs = ProfSeen(Clock < 2, FVector(0, 0, 10));
			Chase.Step(ProfDt, Obs, Body);
			FProfRow Row;
			Row.Pace = Chase.Speed(FVector::Dist(Body, FVector(0, 0, 10)));
			ProfMove(Body, Chase.Goal(), Row.Pace);
			Row.Phase = int32(Chase.Phase()); Row.At = Body;
			Rows.Add(Row);
		}
		return Rows;
	}

	// The legs' senses for one figure over a spread of nights and players: how far it sees, whether it sees (unalert, alert), and what it
	// hears and by what. A wall stands beyond 20 m along the way it faces.
	TArray<double> ProfSenses(int32 Who)
	{
		TArray<double> Out;
		const auto Clear = [](const FVector&, const FVector& To) { return To.Z < 20.; };
		const double Dists[] = { 3, 12, 25, 33, 45, 60 };
		const double Offs[] = { 0, 1.2 };
		const double Speeds[] = { 0, 1.2, 3.5 };
		for (const double Dist : Dists) for (const double Off : Offs) for (int32 Low = 0; Low <= 2; ++Low) for (const double Pace : Speeds) for (int32 Lamp = 0; Lamp < 2; ++Lamp)
		{
			FS47FieldChase::FSense S;
			S.BodyEye = FVector(0, 1.6, 0); S.BodyForward = FVector(0, 0, 1);
			S.PlayerFeet = FVector(FMath::Sin(Off) * Dist, 0, FMath::Cos(Off) * Dist); S.PlayerEye = S.PlayerFeet + FVector(0, 1.62, 0);
			S.PlayerSpeed = Pace; S.Lowness = Low; S.bLampOn = Lamp == 1; S.bLampRaised = Lamp == 1 && Low == 0; S.bDriving = Low == 2 && Pace > 3;
			S.SightScale = Low == 1 ? .8 : 1.1; S.HearScale = Pace > 1 ? 1. : .6;
			FS47FieldChase::FSense::FFell Fell; Fell.At = S.PlayerFeet * .5; Fell.Loud = Off > 0 ? 1. : .4;
			S.Noises.Add(Fell);
			Out.Add(FS47FieldChase::SightReach(Who, S));
			Out.Add(FS47FieldChase::Sees(Who, S, Clear, false) ? 1 : 0);
			Out.Add(FS47FieldChase::Sees(Who, S, Clear, true) ? 1 : 0);
			FS47FieldChase::EBy By = FS47FieldChase::EBy::Sight;
			const TOptional<FVector> Heard = FS47FieldChase::Hears(Who, S, Clear, By);
			Out.Add(Heard ? Heard->X : 1e9); Out.Add(Heard ? Heard->Z : 1e9); Out.Add(double(int32(By)));
		}
		return Out;
	}

	// The replays of one run, on the cards and on the owners' own numbers (and, given Tuned, on those cards).
	struct FProfRuns
	{
		TArray<FProfRow> TallSeen, TallSeenPlanned, TallUnseen, TallUnseenPlanned, PaleSeen, PaleUnseen, SmallLegs;
		TArray<double> Senses[3];
	};
	FProfRuns ProfRun(bool bCards, TConstArrayView<FCard> InTuned = TConstArrayView<FCard>())
	{
		const FTestHold Hold(bCards, InTuned);
		FProfRuns R;
		R.TallSeen = ProfTall(true, false); R.TallSeenPlanned = ProfTall(true, true); R.TallUnseen = ProfTall(false, false); R.TallUnseenPlanned = ProfTall(false, true);
		R.PaleSeen = ProfPale(true); R.PaleUnseen = ProfPale(false); R.SmallLegs = ProfSmallLegs();
		for (int32 W = 0; W < 3; ++W) R.Senses[W] = ProfSenses(W);
		return R;
	}
	// Each replay's first difference, by name; empty when all are the same.
	TArray<FString> ProfRunsDiff(const FProfRuns& A, const FProfRuns& B)
	{
		TArray<FString> Out;
		const auto One = [&Out](const TCHAR* Name, const FString& D) { if (!D.IsEmpty()) Out.Add(FString::Printf(TEXT("%s: %s"), Name, *D)); };
		One(TEXT("the Tall One seen"), ProfFirstDiff(A.TallSeen, B.TallSeen));
		One(TEXT("the planned Tall One seen"), ProfFirstDiff(A.TallSeenPlanned, B.TallSeenPlanned));
		One(TEXT("the Tall One unseen"), ProfFirstDiff(A.TallUnseen, B.TallUnseen));
		One(TEXT("the planned Tall One unseen"), ProfFirstDiff(A.TallUnseenPlanned, B.TallUnseenPlanned));
		One(TEXT("the Pale One seen"), ProfFirstDiff(A.PaleSeen, B.PaleSeen));
		One(TEXT("the Pale One unseen"), ProfFirstDiff(A.PaleUnseen, B.PaleUnseen));
		One(TEXT("the small ones' legs"), ProfFirstDiff(A.SmallLegs, B.SmallLegs));
		for (int32 W = 0; W < 3; ++W)
			if (A.Senses[W] != B.Senses[W]) Out.Add(FString::Printf(TEXT("the senses of %s"), OfVisit(W).Id));
		return Out;
	}
	bool ProfAny(const TArray<FProfRow>& Rows, TFunctionRef<bool(const FProfRow&)> Pred)
	{
		for (const FProfRow& Row : Rows) if (Pred(Row)) return true;
		return false;
	}
	bool ProfSelfTest(TArray<FString>& Lines);
}

bool S47AlienProfile::SelfTest(TArray<FString>& Lines)
{
	return S47AlienProfileLocal::ProfSelfTest(Lines);
}

bool S47AlienProfileLocal::ProfSelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool bGood, const FString& What)
	{ Lines.Add(FString::Printf(TEXT("%s alien-ai-profile: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bGood; };
	const TConstArrayView<FCard> All = Cards();

	// ---- the table: one card a figure, each its own goal and its own signature, the visit's and the night's kinds as they were ----
	{
		bool bShape = All.Num() == NumCards;
		uint32 Goals = 0, Signs = 0;
		for (int32 I = 0; I < All.Num(); ++I)
		{
			const FCard& C = All[I];
			bShape &= int32(C.Kind) == I && &Card(C.Kind) == &C && *C.Id && *C.Wants && *C.Shows && *C.Owner;
			Goals |= 1u << uint32(C.Goal); Signs |= 1u << uint32(C.Sign);
			if (C.Night != ES47AlienKind::Num) bShape &= S47AlienKinds::VisitCode(C.Night) == C.VisitWho;
			if (C.HasLegs()) bShape &= C.VisitWho <= 2 && &OfVisit(C.VisitWho) == &C && S47AlienKinds::OfVisit(C.VisitWho) == C.Night;
		}
		bShape &= &OfVisit(-1) == &Card(EKind::Small) && &OfVisit(7) == &Card(EKind::Small);
		const bool bGoals = Goals == (1u << uint32(EGoal::Num)) - 1, bSigns = Signs == (1u << uint32(ESign::Num)) - 1;
		Check(bShape && bGoals && bSigns, FString::Printf(TEXT("the figures' one profile table: %d cards in the shared brain's order, %s; a visit's kind and the night's lean as S47AlienKinds has them (the low one is the Pale One's card in the crab's body)"),
			All.Num(), bGoals && bSigns ? TEXT("six goals and six signatures, each card its own") : TEXT("a goal or a signature twice")));
	}

	// ---- the cards are the numbers of 23 November, to the bit: a change of a card is a decision ----
	{
		FProfDiff D;
		static const TCHAR* const Whos[] = { TEXT("the small ones' legs"), TEXT("the low one's legs (the Pale One)"), TEXT("the Tall One's legs") };
		for (int32 W = 0; W < 3; ++W) ProfDiffLegs(D, Whos[W], OfVisit(W).Legs, FS47FieldChase::OwnTemper(W));
		{
			const FTestHold Own(false);
			ProfDiffVisit(D, TEXT("the Tall One's visit"), Card(EKind::Tall).Visit, FS47TallOne::Numbers());
			ProfDiffVisit(D, TEXT("the Pale One's visit"), Card(EKind::Pale).Visit, FS47PaleOne::Numbers());
		}
		const FVisit NoVisit;
		for (const EKind K : { EKind::Small, EKind::Crab, EKind::Nordic, EKind::Cosmic }) ProfDiffVisit(D, Card(K).Id, Card(K).Visit, NoVisit);
		D.Num(TEXT("the small ones' legs"), TEXT("HuntSpeed (their brain's FS47RoswellBrain::HuntSeenSpeed)"), OfVisit(0).Legs.HuntSpeed, FS47RoswellBrain::HuntSeenSpeed);
		D.Num(TEXT("the small ones' legs"), TEXT("BlindSpeed (their brain's FS47RoswellBrain::HuntSearchSpeed)"), OfVisit(0).Legs.BlindSpeed, FS47RoswellBrain::HuntSearchSpeed);
		Check(D.First.IsEmpty(), D.First.IsEmpty()
			? FString::Printf(TEXT("the cards are the owners' and the legs' own numbers of 23 November to the bit (%d numbers: the three visitors' legs, FS47FieldChase::OwnTemper; the Tall One's and the Pale One's visits, FS47TallOne and FS47PaleOne; none for the others; the small ones' hunt paces their brain's)"), D.N)
			: FString::Printf(TEXT("a card is not its figure's own number of 23 November: %s (tuning a card is a decision: say so, and move the old number with it)"), *D.First));
	}

	// ---- the switch: the owners and the legs read the cards, or their own ----
	{
		bool bCards = true, bOwn = true;
		FString OnLine, OffLine;
		{
			const FTestHold Hold(true);
			bCards = On() && &FS47TallOne::Numbers() == &Card(EKind::Tall).Visit && &FS47PaleOne::Numbers() == &Card(EKind::Pale).Visit;
			for (int32 W = 0; W < 3; ++W) bCards &= &FS47FieldChase::Temper(W) == &OfVisit(W).Legs;
			OnLine = Describe(Card(EKind::Tall));
		}
		{
			const FTestHold Hold(false);
			bOwn = !On() && &FS47TallOne::Numbers() != &Card(EKind::Tall).Visit && &FS47PaleOne::Numbers() != &Card(EKind::Pale).Visit;
			for (int32 W = 0; W < 3; ++W) bOwn &= &FS47FieldChase::Temper(W) == &FS47FieldChase::OwnTemper(W);
			OffLine = Describe(Card(EKind::Tall));
		}
		const bool bLines = OnLine.Contains(TEXT("hold and wait")) && OnLine.Contains(TEXT("s47.alien.Profiles 1")) && OffLine.Contains(TEXT("s47.alien.Profiles 0")) && OnLine.Contains(TEXT("takes within 1.5 m"));
		Check(bCards && bOwn && bLines, FString::Printf(TEXT("s47.alien.Profiles: 1 the owners (FS47TallOne::Numbers, FS47PaleOne::Numbers) and the legs (FS47FieldChase::Temper) read the cards %d, 0 their own %d; the log's line says which %d"),
			bCards ? 1 : 0, bOwn ? 1 : 0, bLines ? 1 : 0));
	}

	// ---- the same play: the owners and their legs tick for tick on the cards and on their own; a card tuned for the test parts them ----
	{
		const FProfRuns OnCards = ProfRun(true), OnOwn = ProfRun(false);
		const TArray<FString> Bad = ProfRunsDiff(OnCards, OnOwn);
		const bool bTallLive = ProfAny(OnCards.TallSeen, [](const FProfRow& R) { return R.Act == int32(ES47Clip::Freeze); }) && ProfAny(OnCards.TallSeen, [](const FProfRow& R) { return R.bLight; })
			&& ProfAny(OnCards.TallSeen, [](const FProfRow& R) { return R.bTake; }) && ProfAny(OnCards.TallUnseen, [](const FProfRow& R) { return R.Phase == int32(FS47FieldChase::EPhase::Lost); })
			&& !ProfAny(OnCards.TallUnseenPlanned, [](const FProfRow& R) { return !R.bSits; });
		const bool bPaleLive = ProfAny(OnCards.PaleUnseen, [](const FProfRow& R) { return R.bListen && R.Head != 0; }) && ProfAny(OnCards.PaleUnseen, [](const FProfRow& R) { return R.Phase == int32(FS47FieldChase::EPhase::Lost); })
			&& ProfAny(OnCards.PaleSeen, [](const FProfRow& R) { return R.bRoof; }) && ProfAny(OnCards.PaleSeen, [](const FProfRow& R) { return R.bTake; })
			&& !ProfAny(OnCards.PaleUnseen, [](const FProfRow& R) { return R.bRoof || R.bTake; });
		const bool bSmallLive = ProfAny(OnCards.SmallLegs, [](const FProfRow& R) { return R.Phase == int32(FS47FieldChase::EPhase::Search); }) && ProfAny(OnCards.SmallLegs, [](const FProfRow& R) { return R.Phase == int32(FS47FieldChase::EPhase::Lost); });
		Check(Bad.IsEmpty() && bTallLive && bPaleLive && bSmallLive, Bad.IsEmpty()
			? FString::Printf(TEXT("on the cards the owners and their legs do what they did on their own numbers, tick for tick (the Tall One seen and unseen, sitting and planned: freeze, lights, reach, its search %d; the Pale One seen and unseen: its listen, search, light over a roof, reach %d; the small ones' legs: hunt, ring, giving up %d; the three figures' senses over %d cases each)"),
				bTallLive ? 1 : 0, bPaleLive ? 1 : 0, bSmallLive ? 1 : 0, OnCards.Senses[0].Num() / 6)
			: FString::Printf(TEXT("on the cards the owners part from their own numbers: %s"), *FString::Join(Bad, TEXT("; "))));

		// The control: the same runs on cards tuned for the test (the Tall One's first light from 20 m, not 26, and its near pace .9; the Pale
		// One's listen 2.4 s and its search 16 s; the small ones' sight 20 m and their search 8 s) must part from the owners' own.
		TArray<FCard> TestCards(All.GetData(), All.Num());
		TestCards[int32(EKind::Tall)].Visit.Tall.LightReach = 20; TestCards[int32(EKind::Tall)].Legs.NearSpeed = .9;
		TestCards[int32(EKind::Pale)].Visit.Pale.ListenSeconds = 2.4; TestCards[int32(EKind::Pale)].Legs.SearchSeconds = 16;
		TestCards[int32(EKind::Small)].Legs.SeeReach = 20; TestCards[int32(EKind::Small)].Legs.SearchSeconds = 8;
		const FProfRuns OnTuned = ProfRun(true, TestCards);
		const TArray<FString> Parted = ProfRunsDiff(OnTuned, OnOwn);
		const auto Has = [&Parted](const TCHAR* Name) { for (const FString& P : Parted) if (P.StartsWith(Name)) return true; return false; };
		const bool bSeesCards = Has(TEXT("the Tall One seen")) && Has(TEXT("the Pale One unseen")) && Has(TEXT("the small ones' legs")) && Has(TEXT("the senses of the small ones"));
		Check(bSeesCards, FString::Printf(TEXT("the same runs, control: on cards tuned for the test the owners and their legs part from their own numbers, so the replays read the cards (%d of the %d replays part)"), Parted.Num(), 10));
	}

	// ---- the leans are the numbers they describe (aggression counts where the act is allowed: INVASION's rush) ----
	{
		double AggrHigh = 1e9, AggrLow = -1e9, PersHigh = 1e9, PersMid = -1e9, CautHigh = 1e9, CautMid = -1e9, CurLow = 1e9, CurOther = -1e9;
		for (const FCard& C : All)
		{
			const double Rush = C.Brain().RushM;
			if (C.Leans.Aggressive == ELean::High) AggrHigh = FMath::Min(AggrHigh, Rush); else if (C.Leans.Aggressive == ELean::Low) AggrLow = FMath::Max(AggrLow, Rush);
			if (!C.HasLegs()) continue;
			const double Search = C.Legs.SearchSeconds;
			if (C.Leans.Persistent == ELean::High) PersHigh = FMath::Min(PersHigh, Search); else PersMid = FMath::Max(PersMid, Search);
			// how long it waits before it comes: its own wait at a visit, or (the small ones) how long they watch before they come
			const double Waits = FMath::Max(C.Visit.WaitSeconds, C.Night != ES47AlienKind::Num ? S47AlienKinds::Temper(C.Night).HuntAfter : 0.);
			if (C.Leans.Cautious == ELean::High) CautHigh = FMath::Min(CautHigh, Waits); else CautMid = FMath::Max(CautMid, Waits);
			if (C.Leans.Curious == ELean::Low) CurLow = FMath::Min(CurLow, C.Legs.NoticeSeconds); else CurOther = FMath::Max(CurOther, C.Legs.NoticeSeconds);
		}
		const bool bAggr = AggrHigh > AggrLow, bPers = PersHigh > PersMid, bCaut = CautHigh > CautMid, bCur = CurLow > CurOther;
		Check(bAggr && bPers && bCaut && bCur, FString::Printf(TEXT("the leans are the numbers they describe: the aggressive come straight in from further (%.0f m and more, the others %.0f m at most) %d; at a visit the persistent search longer (%.0f s and more, the others %.0f s) %d, the cautious wait longer before they come (%.1f s and more, the other %.1f s) %d, the least curious notices slowest (%.2f s, the others %.2f s at most) %d"),
			AggrHigh, AggrLow, bAggr ? 1 : 0, PersHigh, PersMid, bPers ? 1 : 0, CautHigh, CautMid, bCaut ? 1 : 0, CurLow, CurOther, bCur ? 1 : 0));
	}

	// ---- each signature is its figure's alone ----
	{
		bool bFreeze = true, bListen = true;
		double Cover = -1, Low = -1, Zig = -1, Group = -1;
		for (const FCard& C : All)
		{
			bFreeze &= ((C.HasLegs() && C.Legs.bFreezesInLamp) == (C.Sign == ESign::Freeze)) && ((C.Visit.Tall.MaxRounds > 0 && C.Visit.Tall.SitChance > 0) == (C.Sign == ESign::Freeze));
			bListen &= (C.Visit.Pale.ListenSeconds > 0 && C.Visit.Pale.PerVisit > 0) == (C.Sign == ESign::Listen);
			const S47AlienAI::FProfile& B = C.Brain();
			if (C.Sign != ESign::Peek) Cover = FMath::Max(Cover, B.Cover);
			if (C.Sign != ESign::LowRush) { Low = FMath::Max(Low, B.Low); Zig = FMath::Max(Zig, B.Zig); }
			if (C.Sign != ESign::CloseRound) Group = FMath::Max(Group, B.Group);
		}
		const auto SignOf = [&All](ESign Sign) -> const FCard& { for (const FCard& C : All) if (C.Sign == Sign) return C; return All[0]; };
		const bool bPeek = SignOf(ESign::Peek).Brain().Cover > Cover;
		const bool bRush = SignOf(ESign::LowRush).Brain().Low > Low && SignOf(ESign::LowRush).Brain().Zig > Zig;
		const bool bRound = SignOf(ESign::CloseRound).Brain().Group > Group;
		// Looked at squarely 20 m off in INVASION, only the Cosmic one asks to be somewhere else (S47AlienAI::Think's blink).
		bool bBlink = true;
		for (const FCard& C : All)
		{
			S47AlienAI::FBrain B; S47AlienAI::Begin(B, C.Kind, 7, S47AlienAI::EUse::Invasion);
			S47AlienAI::FSense S; S.Dist = 20; S.PlayerLook = 1;
			for (int32 F = 0; F < 90 && !B.bBlink; ++F) S47AlienAI::Think(B, C.Kind, S, S47AlienAI::EUse::Invasion, 1. / 60.);
			bBlink &= B.bBlink == (C.Sign == ESign::Blink);
		}
		Check(bFreeze && bListen && bPeek && bRush && bRound && bBlink, FString::Printf(TEXT("each signature is its figure's alone: only the Tall One freezes in a lamp, sits and lights %d; only the Pale One stops and listens %d; the small ones go from cover to cover most readily %d; the crab runs lowest and weaves most %d; the Nordics keep together most %d; only the Cosmic one, looked at, is somewhere else %d"),
			bFreeze ? 1 : 0, bListen ? 1 : 0, bPeek ? 1 : 0, bRush ? 1 : 0, bRound ? 1 : 0, bBlink ? 1 : 0));
	}

	// ---- profiles that differ on their goals, not only their aggression (the TODO's words) ----
	{
		uint32 HighGoals = 0, LowGoals = 0;
		int32 NHigh = 0, NLow = 0;
		FString HighNames, LowNames;
		for (const FCard& C : All)
		{
			if (C.Leans.Aggressive == ELean::High) { HighGoals |= 1u << uint32(C.Goal); ++NHigh; HighNames += FString::Printf(TEXT("%s%s %s"), HighNames.IsEmpty() ? TEXT("") : TEXT(", "), C.Id, GoalName(C.Goal)); }
			else if (C.Leans.Aggressive == ELean::Low) { LowGoals |= 1u << uint32(C.Goal); ++NLow; LowNames += FString::Printf(TEXT("%s%s %s"), LowNames.IsEmpty() ? TEXT("") : TEXT(", "), C.Id, GoalName(C.Goal)); }
		}
		const bool bApart = NHigh >= 2 && NLow >= 2 && int32(FMath::CountBits(HighGoals)) == NHigh && int32(FMath::CountBits(LowGoals)) == NLow;
		Check(bApart, FString::Printf(TEXT("the profiles differ on their goals, not only on their aggression: as aggressive, %s; as little, %s"), *HighNames, *LowNames));
	}
	return bOk;
}
