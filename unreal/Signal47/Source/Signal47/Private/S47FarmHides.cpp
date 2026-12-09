#include "S47FarmHides.h"
#include "S47FieldChase.h"
#include "S47Sneak.h"
#include "HAL/IConsoleManager.h"
#include <type_traits>

// PLAN-CHECK-1 (UKESAKER patch 4): see the header. The pure part: the farm's hiding places as data, the order they are looked at, and
// the searcher's brain on its clues. The world's part is the week case's (S47WeekCaseSearch.cpp).
namespace S47FarmHidesLocal
{
	TAutoConsoleVariable<int32> CvSearcher(TEXT("s47.week.Searcher"), 1,
		TEXT("PLAN-CHECK-1 (UKESAKER patch 4): 1 phase three of the week case at the shed has its searcher: the tall thing out of the shed goes to the last sound, then looks at the farm's hiding places (behind the tractor, the hay stack, the stock tank, in the roadside ditch) one by one on what it sees and hears (the observation contract), a light going ahead of it, and gives up after ninety seconds or four looks; crouched in a hiding place with the lamp off the player counts as hidden; seen, it comes, and on foot it takes the player after its sign (way out E). 0: the old phase three (the plain reserve at the truck, the search's three-minute cap)."));

	bool Finite(const FVector& V) { return FMath::IsFinite(V.X) && FMath::IsFinite(V.Y) && FMath::IsFinite(V.Z); }
	double Flat(const FVector& A, const FVector& B) { return FVector2D::Distance(FVector2D(A.X, A.Z), FVector2D(B.X, B.Z)); }
	// The farm's four, road-local. The props' middles are S47FarmDressingRows.inl's (tractor, stack), S47FarmWindmill's tank, and S47FarmDressing's roadside ditch berm.
	const S47FarmHides::FHide Farm[] =
	{
		{ TEXT("tractor"), TEXT("behind the tractor"), 113.454, 170.468, 2.0, 0 },
		{ TEXT("hay"), TEXT("behind the hay stack"), 149.5, 168.5, 2.4, 0 },
		{ TEXT("tank"), TEXT("behind the stock tank"), 150.7, 210.2, 2.3, 1 },
		{ TEXT("ditch"), TEXT("in the roadside ditch"), 86.5, 228.5, 0.75, 2 },
	};
}

bool S47FarmHides::On() { return S47FarmHidesLocal::CvSearcher.GetValueOnAnyThread() != 0; }

namespace S47FarmHidesLocal
{
	TAutoConsoleVariable<int32> CvBreachHold(TEXT("s47.week.BreachHold"), 1,
		TEXT("WEEKPATCH5-20261202 (UKESAKER patch 4): 1 at the shed's breach the player on foot within 25 m gets three seconds to run before the searcher steps out of the shed, and the breach shakes the view (the most for the one thrown back by the door, with a heavier thud). 0: as before (it steps out at once, no shake)."));
}

bool S47FarmHides::BreachHoldOn() { return S47FarmHidesLocal::CvBreachHold.GetValueOnAnyThread() != 0; }

double S47FarmHides::HoldFor(bool bOn, double ToDoor, bool bDriving)
{
	if (!bOn || bDriving || !FMath::IsFinite(ToDoor) || ToDoor < 0. || ToDoor > HoldReach) return 0.;
	return HoldSeconds;
}

double S47FarmHides::BreachShake(bool bOn, double ToDoor, bool bThrown, bool bDriving)
{
	if (!bOn || bDriving) return 0.;
	if (bThrown) return 1.1;
	if (!FMath::IsFinite(ToDoor) || ToDoor < 0. || ToDoor >= ShakeReach) return 0.;
	return .7 * (1. - ToDoor / ShakeReach);
}

TConstArrayView<S47FarmHides::FHide> S47FarmHides::Hides(const FString& Place)
{
	if (Place == TEXT("farm")) return TConstArrayView<FHide>(S47FarmHidesLocal::Farm, UE_ARRAY_COUNT(S47FarmHidesLocal::Farm));
	return TConstArrayView<FHide>();
}

FVector2D S47FarmHides::PointOf(const FHide& H, const FVector2D& From)
{
	const FVector2D Prop(H.PropX, H.PropZ);
	FVector2D Dir = Prop - From;
	Dir = Dir.SizeSquared() > 1e-6 ? Dir.GetSafeNormal() : FVector2D(0, 1);
	return Prop + Dir * (H.PropHalf + Behind);
}

FVector2D S47FarmHides::LookOf(const FHide& H, const FVector2D& From, double Side)
{
	const FVector2D Point = PointOf(H, From), Prop(H.PropX, H.PropZ);
	FVector2D Dir = Point - Prop;
	Dir = Dir.SizeSquared() > 1e-6 ? Dir.GetSafeNormal() : FVector2D(0, 1);
	const FVector2D Across(-Dir.Y, Dir.X);
	return Point + Across * (Side < 0 ? -LookSide : LookSide);
}

int32 S47FarmHides::In(TConstArrayView<FVector2D> Points, double X, double Z)
{
	if (!FMath::IsFinite(X) || !FMath::IsFinite(Z)) return -1;
	int32 Best = -1; double BestD = InReach;
	for (int32 I = 0; I < Points.Num(); ++I)
	{
		const double D = FVector2D::Distance(Points[I], FVector2D(X, Z));
		if (D <= BestD) { Best = I; BestD = D; }
	}
	return Best;
}

double S47FarmHides::SenseLowness(double Lowness, bool bLampOn, bool bInHide)
{
	if (!FMath::IsFinite(Lowness)) return 0.;
	return bInHide && S47Sneak::LowAndDark(Lowness, bLampOn) ? FMath::Max(Lowness, 2.) : Lowness;
}

TArray<int32> S47FarmHides::Order(TConstArrayView<FVector> Points, const FVector& From, int32 Seed)
{
	TArray<int32> Out;
	const int32 N = Points.Num();
	if (N == 0) return Out;
	TArray<int32> Left;
	for (int32 I = 0; I < N; ++I) Left.Add(I);
	const auto D2 = [&Points](int32 I, const FVector& A) { return FVector2D::DistSquared(FVector2D(Points[I].X, Points[I].Z), FVector2D(A.X, A.Z)); };
	Left.Sort([&D2, &From](int32 A, int32 B) { const double DA = D2(A, From), DB = D2(B, From); return DA < DB || (DA == DB && A < B); });
	// The first from the seed, between the two nearest (an integer mix, the same on every machine)
	uint32 X = uint32(Seed) * 2654435761u; X ^= X >> 15; X *= 2246822519u; X ^= X >> 13;
	const int32 First = N > 1 && ((X >> 7) & 1u) ? Left[1] : Left[0];
	Out.Add(First); Left.Remove(First);
	while (Left.Num() > 0)
	{
		const FVector& Last = Points[Out.Last()];
		int32 Pick = 0;
		for (int32 I = 1; I < Left.Num(); ++I) if (D2(Left[I], Last) < D2(Left[Pick], Last)) Pick = I;
		Out.Add(Left[Pick]); Left.RemoveAt(Pick);
	}
	return Out;
}

FString S47FarmHides::BreachThought(const FString& Label)
{
	if (Label.IsEmpty()) return FString();
	return FString::Printf(TEXT("Get out of sight. %s%s, and stay low."), *Label.Left(1).ToUpper(), *Label.Mid(1));
}
const TCHAR* S47FarmHides::ThoughtIn() { return TEXT("Stay down. Lamp off. Don't move."); }
const TCHAR* S47FarmHides::ThoughtPassed() { return TEXT("It looked right at me. It went on."); }
const TCHAR* S47FarmHides::ThoughtSeen() { return TEXT("It's seen me. Get out of its light."); }
const TCHAR* S47FarmHides::ThoughtGaveUp() { return TEXT("It's going back in."); }
const TCHAR* S47FarmHides::ThoughtGetDown() { return TEXT("Get down. Lamp off."); }
const TCHAR* S47FarmHides::ThoughtLetGo() { return TEXT("It had me. Then it just stood there, and turned away."); }
FString S47FarmHides::FlashRecord(const FString& ClockWords)
{
	return FString::Printf(TEXT("%s. The flash caught it in the Alderete yard: tall, too thin, turned toward me, a light held low in front of it. The frame is the only time I have seen it whole."), *ClockWords);
}

double S47FarmHides::ActivateFlashFreeze(FFlashFreezeState& State, double Seconds, const FVector& FlashEye)
{
	if (State.bHeld || !FMath::IsFinite(Seconds) || Seconds <= 0.0 || !S47FarmHidesLocal::Finite(FlashEye)) return 0.0;
	State.bHeld = true;
	State.Left = Seconds;
	State.LookAt = FlashEye;
	return Seconds;
}

bool S47FarmHides::StepFlashFreeze(FFlashFreezeState& State, double Dt)
{
	const double StepDt = FMath::IsFinite(Dt) ? FMath::Max(0.0, Dt) : 0.0;
	State.Left = FMath::Max(0.0, State.Left - StepDt);
	return State.Left > 0.0;
}

bool S47FarmHides::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool bPass, const FString& Why)
	{
		bOk &= bPass;
		Lines.Add(FString::Printf(TEXT("%s farm hides: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), *Why));
	};
	// 1. Roadside ditch hide row and point/look geometry.
	{
		const TConstArrayView<FHide> All = Hides(TEXT("farm"));
		const bool bRows = All.Num() == 4
			&& FCString::Strcmp(All[0].Label, TEXT("behind the tractor")) == 0
			&& FCString::Strcmp(All[1].Label, TEXT("behind the hay stack")) == 0
			&& FCString::Strcmp(All[2].Label, TEXT("behind the stock tank")) == 0
			&& FCString::Strcmp(All[3].Id, TEXT("ditch")) == 0
			&& FCString::Strcmp(All[3].Label, TEXT("in the roadside ditch")) == 0
			&& All[3].Which == 2;
		bool bGeom = false;
		if (All.Num() == 4)
		{
			const FHide& Ditch = All[3];
			const FVector2D Shed(84.5, 206.5), Prop(Ditch.PropX, Ditch.PropZ);
			const FVector2D Pt = PointOf(Ditch, Shed);
			const FVector2D Lk1 = LookOf(Ditch, Shed, 1.0), Lk2 = LookOf(Ditch, Shed, -1.0);
			const TArray<FVector2D> Pts = { Pt };
			bGeom = FVector2D::Distance(Pt, Shed) > FVector2D::Distance(Prop, Shed) + Ditch.PropHalf * 0.5
				&& FMath::IsNearlyEqual(FVector2D::Distance(Pt, Lk1), LookSide, 1e-6)
				&& FVector2D::Distance(Lk1, Lk2) > LookSide * 1.9
				&& In(Pts, Pt.X, Pt.Y) == 0
				&& Pt.X > 80.5 && Pt.Y > 210.0 && Pt.Y < 235.0
				&& Lk1.X > 80.2 && Lk2.X < 95.0;
		}
		Check(bRows && bGeom, TEXT("ditch is the 4th farm hide with valid point/look geometry clear of the pasture fence"));
	}
	// 2. FlashFreeze activates once per case visit and counts down cleanly.
	{
		FFlashFreezeState State;
		const FVector EyeA(90.0, 1.6, 220.0), EyeB(95.0, 1.6, 215.0);
		const double Miss = ActivateFlashFreeze(State, 0.0, EyeA);
		const bool bStillFree = !State.bHeld && Miss == 0.0;
		const double First = ActivateFlashFreeze(State, 1.8, EyeA);
		const bool bFrozen = State.bHeld && FMath::IsNearlyEqual(First, 1.8, 1e-9) && StepFlashFreeze(State, 0.5) && FMath::IsNearlyEqual(State.Left, 1.3, 1e-9);
		const double Second = ActivateFlashFreeze(State, 2.2, EyeB);
		const bool bOnce = Second == 0.0 && State.LookAt.Equals(EyeA, 1e-6);
		const bool bExpired = !StepFlashFreeze(State, 2.0) && State.Left == 0.0;
		const double After = ActivateFlashFreeze(State, 2.0, EyeB);
		State.Reset();
		const bool bCleared = !State.bHeld && State.Left == 0.0;
		const double NextVisit = ActivateFlashFreeze(State, 1.4, EyeB);
		const bool bResetOk = bCleared && State.bHeld && FMath::IsNearlyEqual(NextVisit, 1.4, 1e-9);
		Check(bStillFree && bFrozen && bOnce && bExpired && After == 0.0 && bResetOk,
			TEXT("flash freeze activates once per case visit, counts down, and resets between visits"));
	}
	return bOk;
}

// ---------------------------------------------------------------- the searcher's brain
const TCHAR* FS47FarmSearcher::DoName(EDo Value)
{
	switch (Value)
	{
	case EDo::ToSound: return TEXT("to a sound");
	case EDo::ToHide: return TEXT("to a hiding place");
	case EDo::Look: return TEXT("looking");
	case EDo::Hunt: return TEXT("hunting");
	case EDo::Back: return TEXT("going back");
	default: return TEXT("gone");
	}
}

void FS47FarmSearcher::Begin(TConstArrayView<FVector> InPoints, TConstArrayView<FVector> InLooks, const FVector& Home, const TOptional<FVector>& Sound, int32 InSeed)
{
	*this = FS47FarmSearcher();
	const int32 N = FMath::Min(InPoints.Num(), InLooks.Num());
	for (int32 I = 0; I < N; ++I) { P.Add(InPoints[I]); L.Add(InLooks[I]); }
	HomeAt = Home; Seed = InSeed; bBegan = true;
	if (Sound.IsSet() && S47FarmHidesLocal::Finite(*Sound)) { Do = EDo::ToSound; Target = TargetLook = *Sound; }
	else NextHide(Home);
}

void FS47FarmSearcher::SendBack()
{
	if (!bBegan || Do == EDo::Gone || Do == EDo::Back) return;
	Do = EDo::Back; BackAge = 0;
}

void FS47FarmSearcher::NextHide(const FVector& From)
{
	if (!bOrdered) { Order = S47FarmHides::Order(P, From, Seed); bOrdered = true; Next = 0; }
	if (Order.Num() == 0) { Do = EDo::Back; BackAge = 0; Hide = -1; return; }
	Hide = Order[Next % Order.Num()]; ++Next;
	Do = EDo::ToHide; Target = L[Hide]; TargetLook = P[Hide];
}

void FS47FarmSearcher::StartLook(FVector At, int32 InHide)
{
	Do = EDo::Look; LookLeft = LookSeconds; TargetLook = At; Hide = InHide;
}

FS47FarmSearcher::FOut FS47FarmSearcher::Step(const FIn& In)
{
	using S47FarmHidesLocal::Flat;
	FOut O;
	O.Do = Do; O.Goal = In.Body; O.Look = In.Body + FVector(1, 0, 0);
	if (!bBegan || Do == EDo::Gone) return O;
	const double Dt = FMath::IsFinite(In.Dt) ? FMath::Max(0., In.Dt) : 0.;
	Clock += Dt;
	if (Do == EDo::Back)
	{
		BackAge += Dt;
		O.Goal = O.Look = HomeAt; O.Pace = WalkMps;
		if (Flat(In.Body, HomeAt) < ReachM || BackAge >= BackSeconds || In.bStuck) { Do = EDo::Gone; O.bHome = true; O.Pace = 0; O.Why = TEXT("back in the shed"); }
		O.Do = Do;
		return O;
	}
	const bool bSeen = In.Obs.Seen.IsSet() && S47FarmHidesLocal::Finite(In.Obs.Seen->At);
	// Ninety seconds or four looks, unless it has a player on foot in its sight now (then it is not looking any more); never past HardCap.
	const bool bHas = bSeen && In.bMayTake;
	if (Clock >= HardCap || (!bHas && (Clock >= GiveUpSeconds || LooksDone >= MaxLooks)))
	{
		Do = EDo::Back; BackAge = 0; Hide = -1;
		O.Do = Do; O.Goal = O.Look = HomeAt; O.Pace = WalkMps; O.bGaveUp = true;
		O.Why = LooksDone >= MaxLooks ? TEXT("gave up: four looks") : TEXT("gave up: ninety seconds");
		return O;
	}
	if (bSeen)
	{
		if (Do != EDo::Hunt) { Do = EDo::Hunt; SignAge = 0; O.bSign = true; O.Why = TEXT("it saw the player"); }
		LastSeen = In.Obs.Seen->At; Unseen = 0; SignAge += Dt; Hide = -1;
		O.Do = Do; O.Goal = LastSeen; O.Look = In.Obs.Seen->Eye; O.Pace = HuntMps;
		if (In.bMayTake && SignAge >= FS47FieldChase::TakeAfterSign && Flat(In.Body, LastSeen) < TakeReach) { O.bTake = true; O.Why = TEXT("it reached the player it sees"); }
		return O;
	}
	if (Do == EDo::Hunt)
	{
		Unseen += Dt; SignAge += Dt;
		if (Flat(In.Body, LastSeen) < ReachM || Unseen >= MemorySeconds || In.bStuck) { StartLook(LastSeen, -1); O.bLost = true; O.Why = TEXT("lost from sight: it looks where it last saw them"); }
		else { O.Do = Do; O.Goal = O.Look = LastSeen; O.Pace = BlindMps; return O; }
	}
	// A sound, a lamp held on it, a thing told: it goes there and looks (a lure is a sound it cannot tell from the player).
	const TOptional<FS47Clue>& Clue = In.Obs.Heard.IsSet() ? In.Obs.Heard : In.Obs.Held.IsSet() ? In.Obs.Held : In.Obs.Told;
	if (Clue.IsSet() && S47FarmHidesLocal::Finite(Clue->At))
	{
		const bool bSame = (Do == EDo::ToSound && Flat(Target, Clue->At) < NewSoundM) || (Do == EDo::Look && Hide < 0 && Flat(TargetLook, Clue->At) < NewSoundM);
		if (!bSame) { Do = EDo::ToSound; Target = TargetLook = Clue->At; Hide = -1; O.Why = TEXT("it heard something and goes to look"); }
	}
	// Held by its attention: it stands and faces what holds it; its clock runs on.
	if (In.bHeld) { O.Do = Do; O.Goal = In.Body; O.Look = In.HeldLook; O.Pace = 0; O.Hide = Hide; return O; }
	switch (Do)
	{
	case EDo::ToSound:
	case EDo::ToHide:
		O.Goal = Target; O.Look = TargetLook; O.Pace = WalkMps; O.Hide = Hide;
		if (Flat(In.Body, Target) < ReachM || In.bStuck) { StartLook(TargetLook, Hide); O.Pace = 0; O.Goal = In.Body; }
		break;
	case EDo::Look:
		LookLeft -= Dt;
		O.Goal = In.Body; O.Look = TargetLook; O.Pace = 0; O.Hide = Hide;
		if (LookLeft <= 0)
		{
			++LooksDone; O.bLooked = true;
			if (!*O.Why) O.Why = Hide >= 0 ? TEXT("looked at a hiding place") : TEXT("looked where it heard or saw something");
			NextHide(In.Body);
		}
		break;
	default: break;
	}
	O.Do = Do;
	return O;
}

// ---------------------------------------------------------------- the contract, held when built
// Review (2 Dec): FS47FarmSearcher::FIn may carry no place of the player's. The names a place would come in by are refused outright, and
// the input's shape is pinned to the fields below (its clues, its own body, the scene's rules): a new field fails the build here and must
// be looked at against the observation contract (S47Observe.h) first.
namespace S47FarmHidesLocal
{
	template<class T, class = void> struct THasPlayerFeet : std::false_type {};
	template<class T> struct THasPlayerFeet<T, std::void_t<decltype(&T::PlayerFeet)>> : std::true_type {};
	template<class T, class = void> struct THasPlayer : std::false_type {};
	template<class T> struct THasPlayer<T, std::void_t<decltype(&T::Player)>> : std::true_type {};
	template<class T, class = void> struct THasPlayerAt : std::false_type {};
	template<class T> struct THasPlayerAt<T, std::void_t<decltype(&T::PlayerAt)>> : std::true_type {};
	template<class T, class = void> struct THasPlayerEye : std::false_type {};
	template<class T> struct THasPlayerEye<T, std::void_t<decltype(&T::PlayerEye)>> : std::true_type {};
	template<class T, class = void> struct THasFeet : std::false_type {};
	template<class T> struct THasFeet<T, std::void_t<decltype(&T::Feet)>> : std::true_type {};
	using FSIn = FS47FarmSearcher::FIn;
	static_assert(!THasPlayerFeet<FSIn>::value && !THasPlayer<FSIn>::value && !THasPlayerAt<FSIn>::value && !THasPlayerEye<FSIn>::value && !THasFeet<FSIn>::value,
		"FS47FarmSearcher::FIn must not carry the player's place (S47Observe.h)");
	struct FInShape { double Dt; FVector Body; FS47Observed Obs; bool bHeld; FVector HeldLook; bool bMayTake; bool bStuck; };
	static_assert(sizeof(FSIn) == sizeof(FInShape), "FS47FarmSearcher::FIn changed: check the new field against the observation contract, then FInShape");
}

// ---------------------------------------------------------------- the self-test (pure)
bool FS47FarmSearcher::SelfTest(TArray<FString>& Lines)
{
	bool OK = S47FarmHides::SelfTest(Lines);
	const auto Check = [&](bool B, const FString& Why) { OK &= B; Lines.Add(FString::Printf(TEXT("%s farm searcher: %s"), B ? TEXT("PASS") : TEXT("FAIL"), *Why)); };
	using namespace S47FarmHides;
	// The data: the farm's four, each once, its words clean of the case's banned words; none elsewhere yet.
	{
		const TConstArrayView<FHide> H = Hides(TEXT("farm"));
		bool bOnce = true, bClean = true;
		static const TCHAR* const Whole[] = { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour") };
		static const TCHAR* const Part[] = { TEXT("47"), TEXT("alien"), TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("silhouette"), TEXT("cable"), TEXT("thermos"), TEXT("the event") };
		TArray<FString> Texts = { ThoughtIn(), ThoughtPassed(), ThoughtSeen(), ThoughtGaveUp(), ThoughtLetGo(), ThoughtGetDown(), FlashRecord(TEXT("Twenty past two")) };
		for (int32 I = 0; I < H.Num(); ++I)
		{
			for (int32 J = I + 1; J < H.Num(); ++J) bOnce &= FCString::Strcmp(H[I].Id, H[J].Id) != 0;
			Texts.Add(BreachThought(H[I].Label));
		}
		for (const FString& T : Texts)
		{
			const FString Low = T.ToLower();
			for (const TCHAR* W : Part) bClean &= !Low.Contains(W);
			TArray<FString> Words; Low.ParseIntoArray(Words, TEXT(" "));
			for (FString Wd : Words) { Wd = Wd.TrimStartAndEnd().Replace(TEXT("."), TEXT("")).Replace(TEXT(","), TEXT("")).Replace(TEXT(":"), TEXT("")); for (const TCHAR* W : Whole) bClean &= Wd != W; }
		}
		Check(H.Num() == 4 && bOnce && Hides(TEXT("post")).Num() == 0, TEXT("the farm has its four hiding places as data, each once (none for other places yet)"));
		Check(bClean, TEXT("its words keep clear of the case's banned words"));
	}
	// A place's point is past its prop, away from the shed; the searcher looks from the side, past what it sees of a hidden player.
	{
		const FHide H = Hides(TEXT("farm"))[0];
		const FVector2D Shed(84.5, 206.5), Prop(H.PropX, H.PropZ);
		const FVector2D Pt = PointOf(H, Shed), Lk = LookOf(H, Shed, 1), Lk2 = LookOf(H, Shed, -1);
		const bool bFar = FVector2D::Distance(Pt, Shed) > FVector2D::Distance(Prop, Shed) + H.PropHalf * .5;
		const bool bSide = FMath::IsNearlyEqual(FVector2D::Distance(Pt, Lk), LookSide, 1e-6) && FVector2D::Distance(Lk, Lk2) > LookSide * 1.9;
		TArray<FVector2D> Pts = { Pt, FVector2D(0, 0) };
		const bool bIn = In(Pts, Pt.X + .5, Pt.Y) == 0 && In(Pts, Pt.X + InReach + .2, Pt.Y) == -1 && In(Pts, .3, .2) == 1 && In(Pts, Pt.X + 100., Pt.Y) == -1;
		Check(bFar && bSide && bIn, TEXT("a place's point stands past its prop from the shed, it is looked at from one side, and being in it is a matter of metres"));
	}
	// Low, dark and still in a place is hidden (as under the table at SARO); standing, lit or outside it, as the player is.
	{
		const bool bHidden = SenseLowness(1., false, true) == 2. && SenseLowness(.9, false, true) == 2.;
		const bool bNot = SenseLowness(1., true, true) == 1. && SenseLowness(0., false, true) == 0. && SenseLowness(.4, false, true) == .4 && SenseLowness(1., false, false) == 1.;
		// Review (2 Dec): the Tall One's own eye (FS47FieldChase::Sees, nothing in between) from where it looks: a hidden player at the
		// near edge of the place (LookSide - InReach), crouch-walking on the brightest night and looked at straight on, is not seen;
		// one standing still at its far edge on the darkest night is.
		const auto SeesAt = [](double Dist, double Lowness, double Speed, double Scale)
		{
			FS47FieldChase::FSense S; S.BodyEye = FVector(0, 1.2, 0); S.BodyForward = FVector(1, 0, 0);
			S.PlayerEye = FVector(Dist, 1.2, 0); S.PlayerFeet = FVector(Dist, 0, 0); S.Lowness = Lowness; S.PlayerSpeed = Speed; S.SightScale = Scale;
			return FS47FieldChase::Sees(2, S, [](const FVector&, const FVector&) { return true; }, true);
		};
		const double Near = LookSide - InReach, Far = LookSide + InReach;
		const bool bNearHid = !SeesAt(Near, SenseLowness(1., false, true), 1.0, 1.35) && !SeesAt(Near, SenseLowness(1., false, true), 0., 1.35);
		const bool bNearUp = SeesAt(Near, SenseLowness(0., false, true), 0., .5) && SeesAt(Near, SenseLowness(1., true, true), 0., .5);
		const bool bFarUp = SeesAt(Far, 0., 0., .5);
		FS47FieldChase::FSense W; W.Lowness = 2; W.PlayerSpeed = 1; W.SightScale = 1.35;
		const double Worst = FS47FieldChase::SightReach(2, W);
		Check(bHidden && bNot && bNearHid && bNearUp && bFarUp && Worst < Near,
			FString::Printf(TEXT("low and dark in a place is hidden even at its near edge (%.1f m from where it looks; seen from %.2f m at most), standing or lit there it is seen, standing at its far edge (%.1f m) too"), Near, Worst, Far));
	}
	// The order: every place once, the first one of the two nearest the sound, drawn by the seed (both happen), the same seed the same.
	{
		const TArray<FVector> Pts = { FVector(10, 0, 0), FVector(0, 0, 12), FVector(40, 0, 0), FVector(-30, 0, 5) };
		bool bPerm = true, bFirst = true, bSame = true; int32 FirstA = 0, FirstB = 0;
		for (int32 Sd = 1; Sd <= 400; ++Sd)
		{
			const TArray<int32> A = S47FarmHides::Order(Pts, FVector::ZeroVector, Sd), B = S47FarmHides::Order(Pts, FVector::ZeroVector, Sd);
			TArray<int32> Sorted = A; Sorted.Sort();
			bPerm &= Sorted == TArray<int32>({ 0, 1, 2, 3 });
			bFirst &= A.Num() > 0 && (A[0] == 0 || A[0] == 1);
			bSame &= A == B;
			FirstA += A.Num() > 0 && A[0] == 0; FirstB += A.Num() > 0 && A[0] == 1;
		}
		// after the first, always the nearest not yet looked at (each step of every seed's order)
		bool bNearest = true;
		for (int32 Sd = 1; Sd <= 400; ++Sd)
		{
			const TArray<int32> A = S47FarmHides::Order(Pts, FVector::ZeroVector, Sd);
			for (int32 K = 1; K < A.Num(); ++K)
			{
				const FVector& From = Pts[A[K - 1]];
				for (int32 J = K + 1; J < A.Num(); ++J) bNearest &= FVector::DistSquared(From, Pts[A[K]]) <= FVector::DistSquared(From, Pts[A[J]]);
			}
		}
		Check(bPerm && bFirst && bSame && FirstA > 50 && FirstB > 50 && bNearest && S47FarmHides::Order(TArray<FVector>(), FVector::ZeroVector, 1).Num() == 0,
			FString::Printf(TEXT("the places in order from the last sound: each once, the first drawn by the seed between the two nearest (%d and %d of 400), then the nearest"), FirstA, FirstB));
	}
	// The brain, walked by a body that arrives at once (a fake pair of legs): to the sound first, then the places, gives up after four looks.
	const TArray<FVector> Pts = { FVector(20, 0, 0), FVector(0, 0, 25), FVector(-25, 0, 0), FVector(0, 0, -30) };
	const TArray<FVector> Lks = { FVector(20, 0, 3.6), FVector(3.6, 0, 25), FVector(-25, 0, 3.6), FVector(3.6, 0, -30) };
	const FVector Home(0, 0, 0);
	const auto Walk = [](FS47FarmSearcher& Br, FVector& Body, double Dt, int32 Steps, const FS47Observed& Obs, bool bMayTake, TArray<FOut>* All)
	{
		for (int32 I = 0; I < Steps; ++I)
		{
			FIn In; In.Dt = Dt; In.Body = Body; In.Obs = Obs; In.bMayTake = bMayTake;
			const FOut O = Br.Step(In);
			if (All) All->Add(O);
			if (O.Pace > 0) Body = O.Goal; // legs that get there in a step
			if (!Br.Out()) break;
		}
	};
	{
		FS47FarmSearcher Br; FVector Body = Home; TArray<FOut> All;
		Br.Begin(Pts, Lks, Home, TOptional<FVector>(FVector(5, 0, 5)), 3);
		const bool bSoundFirst = Br.Doing() == EDo::ToSound;
		Walk(Br, Body, .5, 400, FS47Observed(), true, &All);
		int32 Looked = 0, HideLooks = 0, GaveUp = 0; bool bFirstSound = false, bHome = false;
		for (const FOut& O : All) { if (O.bLooked) { if (Looked == 0) bFirstSound = O.Hide < 0; ++Looked; HideLooks += O.Hide >= 0; } GaveUp += O.bGaveUp; bHome |= O.bHome; }
		Check(bSoundFirst && bFirstSound && Looked == MaxLooks && HideLooks == MaxLooks - 1 && GaveUp == 1 && bHome && !Br.Out() && Br.Age() < GiveUpSeconds,
			FString::Printf(TEXT("it goes to the last sound first, then the places, and gives up after %d looks, back into the shed (%d looks, %.0f s)"), MaxLooks, Looked, Br.Age()));
	}
	{
		// legs that never get anywhere near: ninety seconds is the end
		FS47FarmSearcher Br; Br.Begin(Pts, Lks, Home, TOptional<FVector>(), 3);
		bool bGave = false; double At = 0;
		for (int32 I = 0; I < 400 && !bGave; ++I) { FIn In; In.Dt = .5; In.Body = FVector(500, 0, 500); const FOut O = Br.Step(In); bGave = O.bGaveUp; At = Br.Age(); }
		Check(bGave && FMath::IsNearlyEqual(At, GiveUpSeconds, .6) && Br.Looks() == 0, FString::Printf(TEXT("it gives up after ninety seconds when it has looked at nothing (%.1f s)"), At));
	}
	{
		// a thrown thing heard: it goes to it and looks there, and the look counts; the place it was going to waits
		FS47FarmSearcher Br; FVector Body = Home; Br.Begin(Pts, Lks, Home, TOptional<FVector>(), 3);
		FS47Observed Can; Can.Heard = S47Observe::Clue(ES47From::Sound, FVector(-8, 0, -8));
		FIn In; In.Dt = .5; In.Body = Body; In.Obs = Can;
		const FOut O = Br.Step(In);
		const bool bGoes = O.Do == EDo::ToSound && O.Goal.Equals(FVector(-8, 0, -8)) && O.Hide < 0;
		TArray<FOut> All; Body = O.Goal; Walk(Br, Body, .5, 30, FS47Observed(), true, &All);
		bool bLookedThere = false; for (const FOut& X : All) bLookedThere |= X.bLooked && X.Hide < 0;
		Check(bGoes && bLookedThere && Br.Looks() >= 1, TEXT("a sound it hears (a thrown thing) draws it there to look, and that look is one of its four"));
	}
	{
		// held by its attention (a lamp on it): it stands; its clock runs
		FS47FarmSearcher Br; Br.Begin(Pts, Lks, Home, TOptional<FVector>(), 3);
		FIn In; In.Dt = 1; In.Body = Home; In.bHeld = true; In.HeldLook = FVector(3, 0, 3);
		const FOut O = Br.Step(In);
		Check(O.Pace == 0 && O.Look.Equals(FVector(3, 0, 3)) && Br.Age() == 1, TEXT("held by a lamp on it, it stands and faces the lamp, and its ninety seconds run on"));
	}
	{
		// seen on foot: a sign, it comes; still seen after the sign's seconds and within reach, it takes. In the cab: it comes, never takes.
		const auto Seen = [](const FVector& At) { FS47Observed O; O.Seen = S47Observe::Clue(ES47From::Sight, At); return O; };
		FS47FarmSearcher Br; Br.Begin(Pts, Lks, Home, TOptional<FVector>(), 3);
		FIn In; In.Dt = .5; In.Body = Home; In.Obs = Seen(FVector(1, 0, 0)); In.bMayTake = true;
		const FOut First = Br.Step(In);
		bool bTake = false; double TookAt = 0;
		for (int32 I = 0; I < 20 && !bTake; ++I) { const FOut O = Br.Step(In); bTake = O.bTake; TookAt = Br.Age(); }
		FS47FarmSearcher Cab; Cab.Begin(Pts, Lks, Home, TOptional<FVector>(), 3);
		bool bCabTake = false; FIn C = In; C.bMayTake = false;
		for (int32 I = 0; I < 40; ++I) bCabTake |= Cab.Step(C).bTake;
		Check(First.bSign && !First.bTake && First.Do == EDo::Hunt && bTake && TookAt >= FS47FieldChase::TakeAfterSign && !bCabTake,
			FString::Printf(TEXT("seen on foot, it shows it (the sign) and takes only after %.0f s still in sight and near (%.1f s); in the cab it never takes"), FS47FieldChase::TakeAfterSign, TookAt));
		// lost from sight: it looks where it last saw them
		FS47FarmSearcher Lo; Lo.Begin(Pts, Lks, Home, TOptional<FVector>(), 3);
		FIn S1 = In; S1.Body = FVector(-10, 0, 0); Lo.Step(S1);
		FIn S2 = S1; S2.Obs = FS47Observed(); bool bLost = false, bLookThere = false;
		for (int32 I = 0; I < 30; ++I) { const FOut O = Lo.Step(S2); bLost |= O.bLost; bLookThere |= O.Do == EDo::Look && O.Look.Equals(FVector(1, 0, 0)); }
		Check(bLost && bLookThere, TEXT("lost from sight, it looks where it last saw the player"));
		// a player in the cab, in its sight all along: it still gives up at ninety seconds
		FS47FarmSearcher Cb; Cb.Begin(Pts, Lks, Home, TOptional<FVector>(), 3);
		bool bGave = false; for (int32 I = 0; I < 400 && !bGave; ++I) bGave = Cb.Step(C).bGaveUp;
		Check(bGave && Cb.Age() <= GiveUpSeconds + 1, TEXT("watching a player in the cab, it still gives up after ninety seconds"));
	}
	{
		// The same seed and the same clues give the same search (a Continue redoes the night alike). That it is never told where the player
		// is, is held by the static checks on FIn above SelfTest, not by this run.
		FS47FarmSearcher A, B; FVector BodyA = Home, BodyB = Home; TArray<FOut> OA, OB;
		A.Begin(Pts, Lks, Home, TOptional<FVector>(FVector(2, 0, 2)), 11); B.Begin(Pts, Lks, Home, TOptional<FVector>(FVector(2, 0, 2)), 11);
		Walk(A, BodyA, .5, 200, FS47Observed(), true, &OA); Walk(B, BodyB, .5, 200, FS47Observed(), false, &OB);
		bool bSame = OA.Num() == OB.Num();
		for (int32 I = 0; bSame && I < OA.Num(); ++I) bSame &= OA[I].Do == OB[I].Do && OA[I].Goal.Equals(OB[I].Goal) && OA[I].Hide == OB[I].Hide;
		Check(bSame && A.OrderNow() == B.OrderNow(), TEXT("without a clue it searches the same, the same seed the same way (a Continue redoes the same search)"));
		Check(sizeof(FIn) == sizeof(S47FarmHidesLocal::FInShape), TEXT("its input is its clues, its own body and the scene's rules only: no field for where the player is (checked when built)"));
	}
	{
		// sent back (the taking refused), it walks back and is gone
		FS47FarmSearcher Br; FVector Body = FVector(10, 0, 0); Br.Begin(Pts, Lks, Home, TOptional<FVector>(), 3); Br.SendBack();
		TArray<FOut> All; Walk(Br, Body, .5, 10, FS47Observed(), true, &All);
		bool bHome = false; for (const FOut& O : All) bHome |= O.bHome;
		Check(bHome && !Br.Out(), TEXT("sent back, it walks back into the shed and is gone"));
	}
	{
		// WEEKPATCH5-20261202 (s47.week.BreachHold): on foot near the door at the breach, three seconds before it steps out; in the truck,
		// far off or with the hold off, none (as before). The shake: the most for the one thrown, less with the metres, none far or driving.
		const bool bHold = HoldFor(true, 2., false) == HoldSeconds && HoldFor(true, HoldReach, false) == HoldSeconds && HoldSeconds >= 2.5 && HoldSeconds <= 3.5;
		const bool bNone = HoldFor(false, 2., false) == 0. && HoldFor(true, 2., true) == 0. && HoldFor(true, HoldReach + .1, false) == 0. && HoldFor(true, -1., false) == 0.;
		const double Thrown = BreachShake(true, 1., true, false), Near = BreachShake(true, 3., false, false), Mid = BreachShake(true, 9., false, false);
		const bool bShake = Thrown > Near && Near > Mid && Mid > 0. && BreachShake(true, ShakeReach, false, false) == 0. && BreachShake(true, 1., true, true) == 0. && BreachShake(false, 1., true, false) == 0.;
		Check(bHold && bNone && bShake, TEXT("the breach: on foot near the door three seconds to run before it steps out and the view shakes (the most when thrown back); in the truck, far off or with s47.week.BreachHold 0, as before"));
	}
	return OK;
}
