// DREAD-ARRAY-20261202 (FELT-0212 slice C): the array faces you, and the truck pulse (see the header).
#include "S47DreadArray.h"
#include "S47ArrayShot.h"
#include "S47ArrayWear.h"
#include "S47Happenings.h"
#include "S47WeekCase.h"
#include "S47Audio.h"
#include "S47Crosstalk.h"
#include "S47DishArray.h"
#include "S47DishesFollow.h"
#include "S47Dread30.h"
#include <limits>
#include "S47DreadPrinter.h"
#include "S47Tension.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Glance.h"
#include "S47Hive.h"
#include "S47HiveMark.h"
#include "S47ReceiverAnswer.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47Rumble.h"
#include "S47SignalBasis.h"
#include "S47Three.h"
#include "S47Trouble.h"
#include "S47Truck.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WindowWarn.h"
#include "S47World.h"
#include "CoreGlobals.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"

namespace S47DreadArrayLocal
{
	TAutoConsoleVariable<int32> CvFaces(TEXT("s47.dread.ArrayFaces"), 1, TEXT("DREAD-ARRAY-20261202 (FELT-0212 C, beat 3): from night 8, on a ledger night, when the player comes back to SARO a dish stands aimed at the control room window (week 3: three to five; week 4: the dishes by the parked truck aimed at it), with no command in any log; never seen moving but once, about night 26, when one turns onto the player out in the field. The first noticed takes the view, later ones a cue. An aimed dish reads SKEWED, is off remote and its sector is not heard until the player resets its drive relay by hand at its cabinet. Drawn through s47.dread.Ledger. 0: as before (and every aimed dish back on remote)."));
	TAutoConsoleVariable<int32> CvPulse(TEXT("s47.dread.TruckPulse"), 1, TEXT("DREAD-ARRAY-20261202 (FELT-0212 C, beat 9): from week 2, a failed turn of the key with something real near (or a Hive act due near): the dash and the headlights pulse at the period of the last unusual card recorded, a relay ticking and the pad beating with them; the key does nothing until it ends. Sat through, a field record (a lights trace). Drawn through s47.dread.Ledger. 0: as before."));
	TAutoConsoleVariable<int32> CvFinaleBlind(TEXT("s47.tension.FinaleBlind"), 1, TEXT("N-48: 1 night 30's dishes do not snap into place by the timer (FinaleForceAfter) while the player can see the array; only the finale show's own start puts them at once. 0: as before, the timer forces them seen or not."));
	const TCHAR* const CaseDishes[] = { TEXT("S-02"), TEXT("S-03"), TEXT("S-04"), TEXT("S-05"), TEXT("S-08") }; // the week-four field case's and the array lights'
	const TCHAR* const SourceNames[S47SignalBasis::Count] = { TEXT("3C 286"), TEXT("PSR B1133+16"), TEXT("HI strip 12"), TEXT("Virgo A") };
	constexpr double AwayLeast = 45, IndoorLeast = 75, TruckAway = 40, LiveNight = 24, LiveNear = 18, LiveFar = 90, NoticeFar = 350, NoticeCos = .55, LiveCos = .7;
	constexpr double ElLive = -5; // the live turn comes down onto the player's eyes, not below AS47Web::PointDish's own limit

	struct FPulse
	{
		bool bOn = false, bLie = false;
		double T = 0, Period = 1;
		double Base = 1, Wrote = -1; // REVIEW-20261202 (3): the scripted dim under the pulse (followed if it changes), what the pulse last wrote
		bool bHeld = false;          // REVIEW-20261202 (1): the pulse itself set the key's hold
		int32 Count = 0, Beats = 0, Night = 0;
		FString Source;
		S47HiveMark::FMark Mk; bool bMk = false; // HIVE-MARK2-20261203: the pulse in the Hive's mark
	};
	struct FLive
	{
		S47DreadArray::FState S;
		TArray<FString> GiveBack; // aimed in a game before a load: back on remote
		double Away = 0, Indoor = 0, NoticeWait = 0, AskWait = 0;
		double FinaleWait = 0, FinaleWaited = 0; // N-10: the retry throttle; the seconds night 30 has waited for the dishes
		int32 ThoughtNight = 0; // REVIEW-20261202 (5): the "aimed at" thought at most once a night
		FPulse P;
		FString PrevStage;
	};
	FLive G;
	constexpr double FinaleRetry = .5, FinaleForceAfter = 600; // N-10
	constexpr double AskEvery = 1, LiveUntilHour = 26; // REVIEW-20261202 (8) the ledger asked once a second; (6) the live turn waits until 02:00
	bool Alive(const US47Main* M) { return !IsEngineExitRequested() && IsValid(M) && !M->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed); }

	uint32 Mix(uint32 H) { H ^= H >> 16; H *= 0x7feb352du; H ^= H >> 15; H *= 0x846ca68bu; H ^= H >> 16; return H; }
	int32 IndexOf(const AS47Web* W, const FString& Id) { if (W) for (int32 I = 0; I < W->DishCount(); ++I) if (W->DishId(I) == Id) return I; return INDEX_NONE; }
	FS47Dish DishOf(const AS47Web* W, int32 I)
	{
		FS47Dish D;
		D.Id = W->DishId(I); D.X = W->DishX(I); D.Z = W->DishZ(I); D.Scale = FMath::Max(.01, W->DishScale(I)); D.Axle = W->DishAxle(I) / D.Scale;
		return D;
	}
	FVector DishPoint(const AS47Web* W, int32 I) { return FVector(W->DishX(I), W->DishAxle(I), W->DishZ(I)); }
	bool CaseDish(const FString& Id) { for (const TCHAR* C : CaseDishes) if (Id == C) return true; return false; }
	FVector EyeOf(const US47Main* M) { return S47Three::ToThree(M->Player->EyeUE()); }
	FVector FwdOf(const US47Main* M) { const FVector F = M->Player->ForwardUE(); return FVector(F.X, F.Z, F.Y).GetSafeNormal(); }
	double CosTo(const FVector& Eye, const FVector& Fwd, const FVector& P) { return FVector::DotProduct(Fwd, (P - Eye).GetSafeNormal()); }
	bool MaySnap(bool bAtSaro, bool bSeen, bool bMoving) { return !bMoving && (!bAtSaro || !bSeen); }
}

bool S47DreadArray::FacesOn() { return S47DreadArrayLocal::CvFaces.GetValueOnGameThread() > 0; }
bool S47DreadArray::PulseOn() { return S47DreadArrayLocal::CvPulse.GetValueOnGameThread() > 0; }
FName S47DreadArray::FacesBeat() { return FName(TEXT("ArrayFaces")); }
FName S47DreadArray::PulseBeat() { return FName(TEXT("TruckPulse")); }

// ---------- the array faces you (pure) ----------

const TCHAR* S47DreadArray::AtName(EAt A) { return A == EAt::Truck ? TEXT("truck") : A == EAt::Player ? TEXT("player") : TEXT("window"); }
FVector S47DreadArray::WindowPoint() { return FVector(0, (FS47WindowWarn::PaneLowY + FS47WindowWarn::PaneHighY) * .5, FS47WindowWarn::GlassZ); }
FVector2D S47DreadArray::AimFor(const FS47Dish& Dish, const FVector& Target)
{
	const FS47DishesFollow::FAimAt A = FS47DishesFollow::AimAtPoint(Dish, Target);
	return FVector2D(A.Az, FMath::Clamp(A.El, ElLow, ElHigh));
}
bool S47DreadArray::InView(const FVector& Eye, const FVector& Fwd, const FVector& P, double MaxDist)
{
	const FVector D = P - Eye;
	if (D.SizeSquared() > MaxDist * MaxDist) return false;
	if (D.SizeSquared() < 1) return true;
	return FVector::DotProduct(Fwd.GetSafeNormal(), D.GetSafeNormal()) > ViewCos;
}
int32 S47DreadArray::FacesCount(int32 Night, int32 Variant, EAt At, bool bQuiet)
{
	const int32 Week = S47Dread30::Week(Night), V = FMath::Max(0, Variant);
	if (At == EAt::Player) return 1;
	// DREAD-QUIET-20261202 (the critique: three to five dishes to reset in the dark is a chore): one at a time, two at most in week 3
	if (bQuiet) return Week == 3 && At == EAt::Window ? 1 + V % 2 : 1;
	if (Week <= 2) return 1;
	if (Week == 3) return 3 + V % 3;
	return At == EAt::Truck ? 2 + V % 2 : 1;
}
FString S47DreadArray::GroupOf(const FString& Dish)
{
	for (const FS47ArrayWear::FBranch& B : FS47ArrayWear::Branches()) for (const TCHAR* D : B.Dishes) if (Dish == D) return B.Id;
	return TEXT("core");
}
TArray<int32> S47DreadArray::Pick(const TArray<FCand>& C, const FVector2D& Near, int32 Count, uint32 Salt, double MinFrom)
{
	struct FR { int32 K; double D; };
	TArray<FR> Free;
	for (int32 K = 0; K < C.Num(); ++K)
	{
		const FCand& X = C[K];
		if (X.bBusy || X.bInView || X.bMoving || X.bTaken || X.Index < 0) continue;
		const double D = FVector2D(X.X - Near.X, X.Z - Near.Y).Size();
		if (D >= MinFrom) Free.Add({ K, D });
	}
	Free.Sort([](const FR& A, const FR& B) { return A.D < B.D; });
	// the seed's choice among the nearest few: the same beat, the same dishes; another night, others
	// (and never a far one while near ones are free: the pool stops 60 m past the nearest, or at the Count-th)
	int32 Pool = FMath::Min(Free.Num(), FMath::Max(Count, 1) + 2);
	if (Pool > 0)
	{
		const double Cap = FMath::Max(Free[FMath::Min(FMath::Max(Count, 1), Free.Num()) - 1].D, Free[0].D + 60);
		while (Pool > Count && Free[Pool - 1].D > Cap) --Pool;
	}
	// REVIEW-20261202 (7): each group keeps one dish still hearing (neither busy nor aimed)
	TMap<FString, int32> Hearing;
	for (const FCand& X : C) if (!X.Group.IsEmpty() && !X.bBusy && !X.bTaken) ++Hearing.FindOrAdd(X.Group);
	auto MayTake = [&](const FCand& X) { return X.Group.IsEmpty() || Hearing.FindRef(X.Group) >= 2; };
	TArray<int32> Out;
	for (int32 N = 0; N < Count && Pool > 0 && Out.Num() < Pool; ++N)
	{
		int32 J = int32(S47DreadArrayLocal::Mix(Salt + uint32(N) * 2654435761u) % uint32(Pool));
		for (int32 Step = 0; Step < Pool && (Out.Contains(C[Free[J].K].Index) || !MayTake(C[Free[J].K])); ++Step) J = (J + 1) % Pool;
		const FCand& X = C[Free[J].K];
		if (Out.Contains(X.Index) || !MayTake(X)) continue;
		Out.Add(X.Index);
		if (!X.Group.IsEmpty()) --Hearing.FindOrAdd(X.Group);
	}
	return Out;
}

const S47DreadArray::FFaced* S47DreadArray::FState::Find(const FString& Id) const { return Faced.FindByPredicate([&](const FFaced& F) { return F.Id == Id; }); }
S47DreadArray::FFaced* S47DreadArray::FState::Find(const FString& Id) { return Faced.FindByPredicate([&](const FFaced& F) { return F.Id == Id; }); }
bool S47DreadArray::FState::Release(const FString& Id) { return Faced.RemoveAll([&](const FFaced& F) { return F.Id == Id; }) > 0; }
TArray<FString> S47DreadArray::FState::HandBack(bool bOn)
{
	TArray<FString> Out;
	if (bOn) return Out;
	for (const FFaced& F : Faced) Out.Add(F.Id);
	Faced.Reset();
	return Out;
}
bool S47DreadArray::LetsGo(const FFaced& F, int32 Night, bool bQuiet)
{
	// DREAD-QUIET-20261202: only after the player has had their chance at it: seen, and QuietKeepNights since it was seen (not since
	// it was aimed); never one nobody has seen
	if (bQuiet) return F.bNoticed && F.SeenNight > 0 && Night - F.SeenNight > QuietKeepNights;
	return F.bNoticed && Night - F.Night > KeepNights;
}
S47ArrayWork::EFault S47DreadArray::FaultWith(S47ArrayWork::EFault Own, bool bAimed)
{
	return Own != S47ArrayWork::EFault::None ? Own : bAimed ? S47ArrayWork::EFault::Skewed : S47ArrayWork::EFault::None;
}
TArray<FString> S47DreadArray::AlarmDown(const TArray<FString>& Down, TFunctionRef<bool(const FString&)> Aimed)
{
	TArray<FString> Out;
	for (const FString& D : Down) if (!Aimed(D)) Out.Add(D);
	return Out;
}
S47J::FObj S47DreadArray::FState::Save() const
{
	if (Faced.IsEmpty() && !bTaught && !bLiveDone && NoticedBeats.IsEmpty() && !bFinaleRead && FinalePlaced == 0) return S47J::FObj();
	S47J::FObj O = S47J::New();
	TArray<FString> L;
	for (const FFaced& F : Faced)
	{
		FString Row = FString::Printf(TEXT("%s:%.2f:%.2f:%d:%d:%d"), *F.Id, F.Az, F.El, F.Night, int32(F.At), F.bNoticed ? 1 : 0);
		if (F.SeenNight > 0) Row += FString::Printf(TEXT(":%d"), F.SeenNight); // DREAD-QUIET-20261202 (optional seventh field)
		L.Add(Row);
	}
	S47J::Set(O, TEXT("faced"), L);
	S47J::Set(O, TEXT("taught"), bTaught);
	S47J::Set(O, TEXT("liveDone"), bLiveDone);
	if (!NoticedBeats.IsEmpty()) { TArray<double> Ns; for (const int32 N : NoticedBeats) Ns.Add(N); S47J::Set(O, TEXT("noticedBeats"), Ns); } // N-10 (optional)
	if (bFinaleRead) S47J::Set(O, TEXT("finaleRead"), true);
	if (FinalePlaced > 0) S47J::Set(O, TEXT("finalePlaced"), FinalePlaced);
	return O;
}
void S47DreadArray::FState::Load(const S47J::FObj& O)
{
	Faced.Reset(); bTaught = bLiveDone = false; NoticedBeats.Reset(); bFinaleRead = false; FinalePlaced = 0;
	if (!O.IsValid()) return;
	for (const FString& S : S47J::Strs(O, TEXT("faced")))
	{
		TArray<FString> P;
		S.ParseIntoArray(P, TEXT(":"));
		if (P.Num() < 6 || P[0].Len() != 4 || !P[0].StartsWith(TEXT("S-")) || Find(P[0]) || Faced.Num() >= 27) continue;
		FFaced F;
		F.Id = P[0]; F.Az = FCString::Atod(*P[1]); F.El = FCString::Atod(*P[2]); F.Night = FMath::Clamp(FCString::Atoi(*P[3]), 0, 36500);
		F.At = EAt(FMath::Clamp(FCString::Atoi(*P[4]), 0, 2)); F.bNoticed = P[5] == TEXT("1");
		F.SeenNight = P.Num() > 6 ? FMath::Clamp(FCString::Atoi(*P[6]), 0, 36500) : 0;
		if (!FMath::IsFinite(F.Az) || !FMath::IsFinite(F.El)) continue;
		F.El = FMath::Clamp(F.El, ElLow, ElHigh);
		Faced.Add(F);
	}
	bTaught = S47J::Bool(O, TEXT("taught"));
	bLiveDone = S47J::Bool(O, TEXT("liveDone"));
	// N-10: an older save has no list: its noticed dishes count (one per beat night)
	for (const double N : S47J::Nums(O, TEXT("noticedBeats"))) if (FMath::IsFinite(N)) Notice(FMath::Clamp(int32(N), 1, 36500));
	for (const FFaced& F : Faced) if (F.bNoticed) Notice(F.Night);
	bFinaleRead = S47J::Bool(O, TEXT("finaleRead"));
	FinalePlaced = FMath::Clamp(S47J::Int(O, TEXT("finalePlaced")), 0, 3);
}

// ---------- the truck pulse (pure) ----------

double S47DreadArray::CardPeriod(const TArray<FCard>& Cards)
{
	const FCard* Last = nullptr;
	for (const FCard& C : Cards) if (C.bAnomaly && C.bTaken && S47SignalBasis::Known(C.Source) && (!Last || C.Day >= Last->Day)) Last = &C;
	return Last ? S47SignalBasis::Of(Last->Source).Period : -1.;
}
bool S47DreadArray::PulseGate(bool bOn, int32 Night, double OmenReal, bool bHiveNear)
{
	return bOn && S47Dread30::Week(Night) >= 2 && (OmenReal > OmenNear || bHiveNear);
}
double S47DreadArray::PulseLevel(double T, double Period)
{
	if (T < 0 || Period <= 0) return 1;
	const double Ph = FMath::Fmod(T, Period), Attack = .06, Fall = FMath::Clamp(Period * .16, .12, .4);
	const double K = Ph < Attack ? Ph / Attack : FMath::Exp(-(Ph - Attack) / Fall);
	return PulseLow + (1 - PulseLow) * FMath::Clamp(K, 0., 1.);
}
int32 S47DreadArray::PulseCount(int32 Variant, bool bLie) { return bLie ? 2 : 7 + 2 * (FMath::Max(0, Variant) % 4); }
FString S47DreadArray::PulseRecord(int32 Count, double Period, const FString& SourceName)
{
	return FString::Printf(TEXT("The truck would not start. The dash and the headlights pulsed %d times, %.2f seconds apart, and then stopped. %.2f seconds is the period on the last unusual card I recorded (%s)."),
		Count, Period, Period, *SourceName);
}

// ---------- the game ----------

namespace S47DreadArrayLocal
{
	using namespace S47DreadArray;

	void GiveBackAll(US47Main* M, const TArray<FFaced>& L, const FVector2D* Aim)
	{
		if (!Alive(M)) return;
		AS47Web* W = M->Web.Get();
		if (!IsValid(W) || W->IsActorBeingDestroyed()) return;
		for (const FFaced& F : L)
		{
			const int32 I = IndexOf(W, F.Id);
			if (I < 0) continue;
			if (!W->DishRemoteAvailable(I)) W->SetDishRemoteAvailable(I, true);
			if (Aim) W->PointDish(I, Aim->X, Aim->Y, 1.8, true);
		}
	}

	bool HiveNear(const US47Main* M, const FS47FreeformSession& F)
	{
		if (!S47Hive::On()) return false;
		const double Now = F.Clock();
		const int32 Night = FS47FreeformSession::NightOf(Now);
		const bool bSaro = M->World && M->World->Area == TEXT("saro");
		for (const FS47HiveEmission& E : S47Hive::TonightEmissions())
		{
			if (E.Night != Night || E.ActId.IsNone() || FMath::Abs(E.ActClock - Now) > 2 * 3600.) continue;
			if (E.bNoPlace || (E.bAtSaro && bSaro)) return true;
		}
		return false;
	}

	// The one live turn: a dish the player is looking at, out in the field, comes round onto them.
	bool TryLive(US47Main* M, const FS47FreeformSession& F, const FWorldIn& In, int32 Night)
	{
		AS47Web* W = M->Web;
		const FVector Eye = EyeOf(M), Fwd = FwdOf(M);
		int32 Best = -1; double BestCos = LiveCos;
		for (int32 I = 0; I < W->DishCount(); ++I)
		{
			const FString Id = W->DishId(I);
			if (CaseDish(Id) || (In.Busy && In.Busy(Id)) || G.S.Find(Id) || !W->DishRemoteAvailable(I) || W->DishMoving(I)) continue;
			const FVector P = DishPoint(W, I);
			const double H = FVector2D(P.X - Eye.X, P.Z - Eye.Z).Size();
			if (H < LiveNear || H > LiveFar) continue;
			const double C = CosTo(Eye, Fwd, P);
			if (C > BestCos) { BestCos = C; Best = I; }
		}
		if (Best < 0) return false;
		const FS47Dish D = DishOf(W, Best);
		FVector2D A = AimFor(D, Eye);
		A.Y = FMath::Max(A.Y, ElLive);
		W->SetDishRemoteAvailable(Best, false); // (first: it would otherwise stop the turn where it stands)
		W->PointDish(Best, A.X, A.Y, 1.6, true);
		FFaced Fd; Fd.Id = D.Id; Fd.Az = A.X; Fd.El = A.Y; Fd.Night = Night; Fd.At = EAt::Player; Fd.bNoticed = true;
		G.S.Faced.Add(Fd);
		G.S.bLiveDone = true;
		G.S.Faced.Last().SeenNight = Night; // (watched as it turned)
		G.S.Notice(Night); S47DreadPrinter::NoteSeen(M, TEXT("ARRAY AZ")); // N-10
		// DREAD-QUIET-20261202: the player is already looking at it; the camera is never pulled
		const ES47GlanceDo Did = S47Dread30::Quiet() ? ES47GlanceDo::None : FS47Glance::Of(M).Request(DishPoint(W, Best), ES47GlanceKind::DishFaces, TEXT("a dish turns onto the player"), true, false, G.S.bTaught);
		if (Did == ES47GlanceDo::Take) G.S.bTaught = true;
		S47Rumble::Pulse(M, .45f, 2.2f, S47Rumble::Low);
		UE_LOG(LogTemp, Display, TEXT("S47: dread array: %s turns onto the player, live (az %.0f el %.0f, %.0f m), night %d, glance %s"), *D.Id, A.X, A.Y, FVector2D(D.X - Eye.X, D.Z - Eye.Z).Size(), Night, S47Glance::DoName(Did));
		(void)F;
		return true;
	}

	// N-10: how many dishes the finale wants now (-1: not to be done)
	int32 FinaleWanted(const FS47FreeformSession& F)
	{
		return S47Tension::FinaleReadsCount(S47Tension::FinaleReadsOn() && FacesOn(), FS47FreeformSession::NightOf(F.Clock()), G.S.Noticed());
	}
	// N-10: puts the dishes still missing (what is wanted less what is placed): out of the player's view, or all at once with bForce (the
	// finale show is starting, or it has waited long enough). A partial pick is topped up on a later try; bFinaleRead only when all stand.
	void PlaceFinale(US47Main* M, const FS47FreeformSession& F, const FWorldIn* In, bool bForce, bool bLooking, const FVector& Eye, const FVector& Fwd)
	{
		AS47Web* W = M->Web;
		const int32 NightF = FS47FreeformSession::NightOf(F.Clock());
		const int32 Want = FinaleWanted(F);
		if (Want < 0 || G.S.bFinaleRead) return;
		const int32 Need = S47DreadArray::FinaleTopUp(Want, G.S.FinalePlaced);
		TArray<int32> Picked;
		if (Need > 0)
		{
			TArray<FCand> C;
			for (int32 I = 0; I < W->DishCount(); ++I)
			{
				FCand X; X.Index = I; X.Id = W->DishId(I); X.X = W->DishX(I); X.Z = W->DishZ(I);
				X.bBusy = CaseDish(X.Id) || (In && In->Busy && In->Busy(X.Id));
				X.bInView = !bForce && bLooking && InView(Eye, Fwd, DishPoint(W, I));
				X.bMoving = !bForce && W->DishMoving(I);
				X.bTaken = G.S.Find(X.Id) != nullptr || !W->DishRemoteAvailable(I);
				X.Group = GroupOf(X.Id);
				C.Add(X);
			}
			const FVector Target = WindowPoint();
			Picked = Pick(C, FVector2D(Target.X, Target.Z), Need, uint32(F.Seed()) * 31u + uint32(NightF) * 7919u + 47u);
		}
		for (const int32 I : Picked)
		{
			const FS47Dish D = DishOf(W, I);
			const FVector2D A = AimFor(D, WindowPoint());
			W->SetDishRemoteAvailable(I, false);
			W->SnapDish(I, A.X, A.Y); // (put there in one frame)
			FFaced Fd; Fd.Id = D.Id; Fd.Az = A.X; Fd.El = A.Y; Fd.Night = NightF; Fd.At = EAt::Window; Fd.bNoticed = true; Fd.SeenNight = NightF; // (no camera pull: the finale's own)
			G.S.Faced.Add(Fd);
			++G.S.FinalePlaced;
		}
		if (G.S.FinalePlaced >= Want || bForce)
		{
			G.S.bFinaleRead = true; // (a forced try that found fewer free dishes than wanted is the last: the show is on)
			UE_LOG(LogTemp, Display, TEXT("S47: finale: %d dishes stand on SARO (seen %d)%s"), G.S.FinalePlaced, G.S.Noticed(), bForce ? TEXT(", at once") : TEXT(""));
			M->RequestAutosave();
		}
		else if (!Picked.IsEmpty()) UE_LOG(LogTemp, Display, TEXT("S47: finale: %d of %d dishes stand on SARO so far (seen %d)"), G.S.FinalePlaced, Want, G.S.Noticed());
	}

	void StepFaces(US47Main* M, double Dt, const FWorldIn& In)
	{
		AS47Web* W = M->Web;
		for (const FString& Id : G.GiveBack)
			if (!G.S.Find(Id)) { const int32 I = IndexOf(W, Id); if (I >= 0 && !W->DishRemoteAvailable(I)) W->SetDishRemoteAvailable(I, true); }
		G.GiveBack.Reset();
		if (!FacesOn())
		{
			// switched off: the game as before, every aimed dish back on the array
			const TArray<FFaced> Was = G.S.Faced;
			if (!G.S.HandBack(false).IsEmpty()) GiveBackAll(M, Was, &In.Aim);
			return;
		}
		FS47FreeformSession& F = *M->Freeform;
		if (!F.Active() || F.InTutorial() || !M->Player) return;
		const bool bSaro = W->Area() == TEXT("saro");
		const bool bDriving = M->World && M->World->bDriving;
		const bool bInside = bSaro && !bDriving && FS47FieldRadio::InSaroBuilding(M);
		const bool bControl = bInside && FS47ArrayShot::InControlRoom(M->Player->Pos);
		const FVector Eye = EyeOf(M), Fwd = FwdOf(M);
		const bool bLooking = bSaro && (!bInside || bControl); // from here the array can be seen

		// ---- held where they were put: off remote, and put back (never in view) if anything moved them ----
		for (int32 K = G.S.Faced.Num() - 1; K >= 0; --K)
		{
			FFaced& Fd = G.S.Faced[K];
			const int32 I = IndexOf(W, Fd.Id);
			if (I < 0) continue;
			if (In.Busy && In.Busy(Fd.Id)) { UE_LOG(LogTemp, Display, TEXT("S47: dread array: %s taken by the array's own work; no longer aimed"), *Fd.Id); G.S.Faced.RemoveAt(K); continue; }
			// REVIEW-QUIET-20261202 (5): seen in an older save (when unknown): counted as seen tonight, so it can still let go
			if (Fd.bNoticed && Fd.SeenNight <= 0) Fd.SeenNight = FS47FreeformSession::NightOf(F.Clock());
			const bool bSeenNow = bLooking && InView(Eye, Fwd, DishPoint(W, I));
			// REVIEW-20261202 (7): seen, and more than KeepNights old: its relay drops back by itself, out of view (the sector hears again)
			if (LetsGo(Fd, FS47FreeformSession::NightOf(F.Clock()), S47Dread30::Quiet()) && !W->DishMoving(I) && MaySnap(bSaro, bSeenNow, false))
			{
				W->SetDishRemoteAvailable(I, true);
				W->SnapDish(I, In.Aim.X, In.Aim.Y);
				UE_LOG(LogTemp, Display, TEXT("S47: dread array: %s let go by itself after %d nights"), *Fd.Id, S47Dread30::Quiet() ? QuietKeepNights : KeepNights);
				G.S.Faced.RemoveAt(K);
				continue;
			}
			if (W->DishRemoteAvailable(I)) W->SetDishRemoteAvailable(I, false);
			const bool bOff = FMath::Abs(FMath::FindDeltaAngleDegrees(W->DishAz(I), Fd.Az)) > 1 || FMath::Abs(W->DishEl(I) - Fd.El) > 1;
			if (bOff && MaySnap(bSaro, bSeenNow, W->DishMoving(I))) W->SnapDish(I, Fd.Az, Fd.El);
		}

		// ---- noticed: the first takes the view (once in a game), later ones a cue ----
		G.NoticeWait = FMath::Max(0., G.NoticeWait - Dt);
		if (bLooking && !bDriving && G.NoticeWait <= 0)
			for (FFaced& Fd : G.S.Faced)
			{
				if (Fd.bNoticed) continue;
				const int32 I = IndexOf(W, Fd.Id);
				if (I < 0 || W->DishMoving(I)) continue;
				const FVector P = DishPoint(W, I);
				if (FVector::Dist(P, Eye) > NoticeFar || CosTo(Eye, Fwd, P) < NoticeCos) continue;
				const int32 NightNow = FS47FreeformSession::NightOf(F.Clock());
				// DREAD-QUIET-20261202 (s47.dread.Quiet): the player finds it by themselves: no camera pull, no thought, nothing on the pad;
				// only remembered as seen (its relay may drop back some nights after, QuietKeepNights)
				if (S47Dread30::Quiet())
				{
					Fd.bNoticed = true; Fd.SeenNight = NightNow;
					G.S.Notice(Fd.Night); S47DreadPrinter::NoteSeen(M, TEXT("ARRAY AZ")); // N-10
					UE_LOG(LogTemp, Display, TEXT("S47: dread array: %s seen (aimed at the %s), nothing said"), *Fd.Id, AtName(Fd.At));
					break;
				}
				// refused for now (a menu, Dale speaking, one just given): ask again shortly; no glance in this game at all (switched off, reduced
				// motion, camera moments off): noticed all the same, without it
				const TCHAR* Why = TEXT("");
				const ES47GlanceReady Rd = FS47Glance::Of(M).Ready(ES47GlanceKind::DishFaces, false, Why);
				if (Rd == ES47GlanceReady::Wait) { G.NoticeWait = 2; break; }
				const ES47GlanceDo Did = Rd == ES47GlanceReady::Free ? FS47Glance::Of(M).Request(P, ES47GlanceKind::DishFaces, TEXT("a dish aimed at the station"), true, false, G.S.bTaught) : ES47GlanceDo::None;
				if (Did == ES47GlanceDo::None && Rd == ES47GlanceReady::Free) { G.NoticeWait = 2; break; }
				Fd.bNoticed = true; Fd.SeenNight = NightNow;
				G.S.Notice(Fd.Night); S47DreadPrinter::NoteSeen(M, TEXT("ARRAY AZ")); // N-10
				// HORROR-CRIT3-20261203 (s47.hive.QuietToasts): the thought at most once in a save (asked last: only spent when it would be said)
				const bool bThought = !G.S.bTaught && G.ThoughtNight != NightNow && M->UI && S47Crosstalk::SayOnce(M->Freeform ? M->Freeform->Attention.Get() : nullptr, TEXT("dish_thought"));
				if (bThought) G.ThoughtNight = NightNow;
				if (bThought)
					M->UI->Thought(Fd.At == EAt::Truck ? TEXT("The dishes by the truck are aimed at it. Nobody sent them there.") : TEXT("That dish is aimed at the control room window. Nothing in the log sent it there."), 5.5f);
				if (Did == ES47GlanceDo::Take) G.S.bTaught = true;
				S47Rumble::Pulse(M, .3f, .9f, S47Rumble::Low);
				UE_LOG(LogTemp, Display, TEXT("S47: dread array: %s noticed (aimed at the %s), glance %s"), *Fd.Id, AtName(Fd.At), S47Glance::DoName(Did));
				break;
			}

		// ---- N-10 (s47.tension.FinaleReads): night 30's array stands as the month left it, by the time the finale show starts ----
		// (put while out of the player's view, tried twice a second; after FinaleForceAfter seconds, or as the show starts: FinaleNow, at once)
		if (!G.S.bFinaleRead && FinaleWanted(F) >= 0)
		{
			G.FinaleWaited += Dt;
			G.FinaleWait = FMath::Max(0., G.FinaleWait - Dt);
			const bool bForce = S47DreadArray::FinaleForce(G.FinaleWaited, FinaleForceAfter, bLooking, S47DreadArray::FinaleBlindOn()); // (N-48: not while the array can be seen)
			if ((bSaro && G.FinaleWait <= 0) || bForce)
			{
				G.FinaleWait = FinaleRetry;
				PlaceFinale(M, F, &In, bForce, bLooking, Eye, Fwd);
			}
		}

		// ---- the beat: while the player is away ----
		if (!bSaro) G.Away += Dt;
		else if (bInside && !bControl) G.Indoor += Dt;
		else if (!bDriving) { G.Away = 0; G.Indoor = 0; }
		const int32 Night = FS47FreeformSession::NightOf(F.Clock());
		const bool bAwayNow = (!bSaro && G.Away >= AwayLeast) || (bInside && !bControl && G.Indoor >= IndoorLeast);
		FS47Truck* Truck = bSaro && !bDriving && M->World ? M->World->TruckHere() : nullptr;
		const bool bFromTruck = Truck && S47Dread30::Week(Night) >= 4 && ((bInside && !bControl) || FVector2D(M->Player->Pos.X - Truck->Position.X, M->Player->Pos.Z - Truck->Position.Z).Size() >= TruckAway);
		const bool bLiveDue = Night >= LiveNight && !G.S.bLiveDone && S47Dread30::Week(Night) >= 4 && !(S47Dread30::BigNights() && Night >= S47Dread30::FinaleFrom); // DREAD-QUIET: the finale's own
		const bool bLiveNow = bLiveDue && bSaro && !bInside && !bDriving;
		const bool bLieNow = bLooking && !bDriving;
		if (!bAwayNow && !bFromTruck && !bLiveNow && !bLieNow) return;
		G.AskWait = FMath::Max(0., G.AskWait - Dt);
		if (G.AskWait > 0) return;
		G.AskWait = AskEvery;
		int32 V = -1; bool bLie = false;
		if (!S47Dread30::Want(F, FacesBeat(), V, &bLie)) return;
		if (bLie)
		{
			// the learned cue, at a dish that is where it should be
			if (!bLieNow) return;
			int32 Best = -1; double BestCos = .75;
			for (int32 I = 0; I < W->DishCount(); ++I)
			{
				if (G.S.Find(W->DishId(I)) || !W->DishRemoteAvailable(I) || W->DishMoving(I)) continue;
				const FVector P = DishPoint(W, I);
				const double C = CosTo(Eye, Fwd, P);
				if (C > BestCos && FVector::Dist(P, Eye) < NoticeFar) { BestCos = C; Best = I; }
			}
			if (Best < 0) return;
			if (S47Dread30::Quiet())
			{
				// DREAD-QUIET-20261202: no camera pull to lie with: the dish's drive relay clunks out there, at a dish that is where it should be
				if (M->Audio) { FS47Sound O; O.Gain = .55f; O.Rate = .8f; O.At = FVector(W->DishX(Best), 1.2, W->DishZ(Best)); M->Audio->Sfx(TEXT("click"), O); }
			}
			else
			{
				const ES47GlanceDo Did = FS47Glance::Of(M).Request(DishPoint(W, Best), ES47GlanceKind::DishFaces, TEXT("a dish that is where it should be"), true, false, true);
				if (Did == ES47GlanceDo::None && S47Glance::On()) return; // (no glance at all in this game: the lie is spent as nothing)
			}
			S47Dread30::Did(FacesBeat(), V, true);
			S47Dread30::End(FacesBeat(), TEXT("the lie"));
			UE_LOG(LogTemp, Display, TEXT("S47: dread array: the lie: the cue at %s, which is where it should be (night %d)"), *W->DishId(Best), Night);
			return;
		}
		if (bLiveDue)
		{
			if (bLiveNow && TryLive(M, F, In, Night)) { S47Dread30::Did(FacesBeat(), V); S47Dread30::End(FacesBeat(), TEXT("turned")); return; }
			// REVIEW-20261202 (6): it waits for the player out in the field until 02:00; the truck's dishes do not wait for it, and after
			// 02:00 the night's beat is the plain one
			if (!bFromTruck && FS47Happenings::NightHour(F.Clock()) < LiveUntilHour) return;
		}
		if (!bAwayNow && !bFromTruck) return;
		const EAt At = bFromTruck ? EAt::Truck : EAt::Window;
		const FVector Target = At == EAt::Truck ? Truck->Position + FVector(0, 1.3, 0) : WindowPoint();
		TArray<FCand> C;
		for (int32 I = 0; I < W->DishCount(); ++I)
		{
			FCand X; X.Index = I; X.Id = W->DishId(I); X.X = W->DishX(I); X.Z = W->DishZ(I);
			X.bBusy = CaseDish(X.Id) || (In.Busy && In.Busy(X.Id));
			X.bInView = bLooking && InView(Eye, Fwd, DishPoint(W, I));
			X.bMoving = W->DishMoving(I);
			X.bTaken = G.S.Find(X.Id) != nullptr || !W->DishRemoteAvailable(I);
			X.Group = GroupOf(X.Id);
			C.Add(X);
		}
		int32 Count = FacesCount(Night, V, At, S47Dread30::Quiet());
		// HIVE-MARK2-20261203 (s47.hive.MarkWorld; TOTAL-PAKKE.md 2.4 M): as the mark, at most three nights a game: week 3 three dishes at
		// the window and no fourth; week 4 three at the window and the fourth, the one by the parked truck, at the truck
		bool bDishMark = false, bFourthAtTruck = false;
		if (S47HiveMark::WorldOn())
		{
			const S47HiveMark::FMark DishMk = S47HiveMark::For(S47HiveMark::EChannel::Dishes, Night, F.Seed(), true, false);
			if (DishMk.bShow)
			{
				const int32 Before = S47HiveMark::ShownNights(S47HiveMark::EChannel::Dishes) - (S47HiveMark::Shown(S47HiveMark::EChannel::Dishes, Night) ? 1 : 0);
				const bool bQuietDish = S47Dread30::Quiet();
				const int32 MarkN = S47HiveMark::DishCount(DishMk.Stage, Before, bQuietDish, bFourthAtTruck);
				if (MarkN > 0) { bDishMark = true; bFourthAtTruck &= At == EAt::Truck; Count = bFourthAtTruck ? MarkN : FMath::Min(MarkN, bQuietDish ? 2 : 3); }
			}
		}
		const TArray<int32> Picked = Pick(C, FVector2D(Target.X, Target.Z), Count, uint32(F.Seed()) * 31u + uint32(Night) * 7919u + uint32(V));
		if (Picked.IsEmpty()) return; // every free dish in view: later
		if (bDishMark) S47HiveMark::NoteShown(S47HiveMark::EChannel::Dishes, Night);
		// (the mark in week 4: the one nearest the truck at the truck; the three at the window)
		int32 NearK = 0;
		for (int32 K = 1; K < Picked.Num(); ++K)
			if (FVector2D(W->DishX(Picked[K]) - Target.X, W->DishZ(Picked[K]) - Target.Z).SizeSquared() < FVector2D(W->DishX(Picked[NearK]) - Target.X, W->DishZ(Picked[NearK]) - Target.Z).SizeSquared()) NearK = K;
		TArray<FString> Ids;
		for (int32 K = 0; K < Picked.Num(); ++K)
		{
			const int32 I = Picked[K];
			const bool bToWindow = bFourthAtTruck && K != NearK;
			const FS47Dish D = DishOf(W, I);
			const FVector2D A = AimFor(D, bToWindow ? WindowPoint() : Target);
			W->SetDishRemoteAvailable(I, false);
			W->SnapDish(I, A.X, A.Y);
			FFaced Fd; Fd.Id = D.Id; Fd.Az = A.X; Fd.El = A.Y; Fd.Night = Night; Fd.At = bToWindow ? EAt::Window : At;
			G.S.Faced.Add(Fd);
			Ids.Add(D.Id);
		}
		S47Dread30::Did(FacesBeat(), V);
		S47Dread30::End(FacesBeat(), TEXT("aimed while away"));
		G.Away = G.Indoor = 0;
		UE_LOG(LogTemp, Display, TEXT("S47: dread array: %s aimed at the %s while the player was away (night %d, variant %d); no command logged"), *FString::Join(Ids, TEXT(" ")), AtName(At), Night, V);
		M->RequestAutosave();
	}

	// REVIEW-20261202 (1): a stall a script owns: the week case's at the cab (dead until its rules let it catch), or a cab held by the time away
	bool ScriptedStall(const US47Main* M)
	{
		if (!M || !M->World) return true;
		if (M->World->CabHeld && M->World->CabHeld()) return true;
		const FS47FreeformSession* F = M->Freeform.Get();
		if (F && F->WeekCase.IsValid()) { const FS47WeekCase::FCab& C = F->WeekCase->CabNow(); if (C.bStalled && !C.bCaught) return true; }
		return false;
	}

	void EndPulse(US47Main* M, bool bCounted)
	{
		FPulse& P = G.P;
		if (!P.bOn) return;
		P.bOn = false;
		S47Dread30::End(PulseBeat(), bCounted ? TEXT("pulse finished") : TEXT("broken off"));
		if (!Alive(M)) return;
		if (IsValid(M->World))
		{
			// the scripted state as it is now, not as it was when the pulse began; the hold given back only if the pulse took it
			FS47TruckTrouble& Tr = M->World->Trouble;
			if (P.Wrote >= 0 && !FMath::IsNearlyEqual(Tr.Dim, P.Wrote)) P.Base = Tr.Dim;
			Tr.Dim = P.Base;
			if (P.bHeld && !ScriptedStall(M)) Tr.HoldKey(false);
		}
		P.bHeld = false;
		if (!M->Freeform) return;
		if (bCounted && !P.bLie)
		{
			// DREAD-QUIET-20261202 (s47.dread.Quiet): kept as a record Dr. Ward can read, never a paid lights trace, and nothing said now
			if (S47Dread30::Quiet()) M->Freeform->RecordEvidence(FString::Printf(TEXT("dread_truckpulse_d%d"), P.Night), PulseRecord(P.Count, P.Period, P.Source));
			else
			{
				M->Freeform->RecordEvidence(FString::Printf(TEXT("lights_trace_truckpulse_d%d"), P.Night), PulseRecord(P.Count, P.Period, P.Source));
				if (M->UI) M->UI->Thought(FString::Printf(TEXT("%d pulses, %.1f seconds apart. The same as the card."), P.Count, P.Period), 5.f);
			}
		}
		UE_LOG(LogTemp, Display, TEXT("S47: dread truck pulse: ends after %d of %d (%s)"), P.Beats, P.Count, bCounted ? (P.bLie ? TEXT("the lie: nothing kept") : TEXT("counted: a field record")) : TEXT("broken off"));
	}

	void StepPulse(US47Main* M, double Dt)
	{
		if (!IsValid(M->World)) return;
		FS47TruckTrouble& Tr = M->World->Trouble;
		const FString Stage = Tr.Stage();
		FPulse& P = G.P;
		if (P.bOn)
		{
			if (!PulseOn() || !M->World->bDriving || Tr.Kind() != ES47Trouble::Stall || !M->Freeform->Active()) { EndPulse(M, false); G.PrevStage = Stage; return; }
			P.T += Dt;
			// REVIEW-20261202 (3): a dim something else set since (a happening's .05) is followed, and the pulse never lifts it
			if (P.Wrote >= 0 && !FMath::IsNearlyEqual(Tr.Dim, P.Wrote)) P.Base = Tr.Dim;
			if (P.bMk)
			{
				// HIVE-MARK2-20261203 (s47.hive.MarkWorld; TOTAL-PAKKE.md 2.4 J, W4): the card's period, as the mark: three equal pulses and a
				// fourth too early and short (week 3 first; week 4 the fourth relay is the player's own last sound), then a gap
				const double Lamp = S47HiveMark::LampPulse(P.Mk, P.T, P.Period, 1.);
				P.Wrote = FMath::Min(P.Base, PulseLow + (1 - PulseLow) * FMath::Clamp((Lamp - .15) / .85, 0., 1.));
				Tr.Dim = P.Wrote;
				S47HiveMark::BeatsInP(P.Mk, P.Period, 4.4 * P.Period, P.T - Dt - 1e-6, P.T, false, [M, &P](double, float Cents, double, bool bFourth)
				{
					++P.Beats;
					FS47Sound O; O.Gain = .32f; O.Rate = .9f * S47HiveMark::RateOf(Cents);
					if (!(bFourth && P.Mk.bOnPlayer && S47ReceiverAnswer::PlayOwn(M, O, O.Gain)) && M->Audio) M->Audio->Sfx(TEXT("click"), O);
					S47Rumble::Pulse(M, .5f, bFourth ? .08f : .14f, S47Rumble::Thump);
				});
				if (P.T >= P.Count * P.Period) { P.Count = P.Beats; EndPulse(M, true); }
				G.PrevStage = Stage;
				return;
			}
			P.Wrote = FMath::Min(P.Base, PulseLevel(P.T, P.Period));
			Tr.Dim = P.Wrote;
			const int32 Beat = FMath::Min(P.Count, int32(FMath::FloorToDouble(P.T / P.Period)) + 1);
			while (P.Beats < Beat)
			{
				++P.Beats;
				if (M->Audio) { FS47Sound O; O.Gain = .32f; O.Rate = .9f; M->Audio->Sfx(TEXT("click"), O); } // a relay in the dash
				S47Rumble::Pulse(M, .5f, .14f, S47Rumble::Thump);
			}
			if (P.T >= P.Count * P.Period) EndPulse(M, true);
			G.PrevStage = Stage;
			return;
		}
		const bool bFailed = G.PrevStage == TEXT("cranking") && Stage == TEXT("pause");
		G.PrevStage = Stage;
		if (!bFailed || !PulseOn() || !M->World->bDriving || !Tr.WantsKey() || Tr.Dim < .99 || ScriptedStall(M)) return;
		FS47FreeformSession& F = *M->Freeform;
		if (!F.Active() || F.InTutorial()) return;
		const int32 Night = FS47FreeformSession::NightOf(F.Clock());
		const bool bHiveNear = HiveNear(M, F);
		if (!PulseGate(true, Night, M->Omen ? M->Omen->LevelReal() : 0., bHiveNear)) return;
		TArray<FCard> Cards;
		int32 LastSource = -1, LastDay = -1;
		for (const FS47FreeformSession::FJob& J : F.Jobs())
		{
			const bool bTaken = J.Stage >= FS47FreeformSession::EJobStage::Recorded;
			Cards.Add({ J.Source, J.bAnomaly, bTaken, J.Day });
			if (J.bAnomaly && bTaken && S47SignalBasis::Known(J.Source) && J.Day >= LastDay) { LastDay = J.Day; LastSource = J.Source; }
		}
		const double Period = CardPeriod(Cards);
		if (Period <= 0 || LastSource < 0) return; // nothing of theirs to hear in it yet
		int32 V = -1; bool bLie = false;
		if (!S47Dread30::Want(F, PulseBeat(), V, &bLie)) return;
		P = FPulse();
		P.bOn = true; P.bLie = bLie; P.Period = Period; P.Count = PulseCount(V, bLie); P.Night = Night; P.Base = Tr.Dim; P.Wrote = -1; P.Source = SourceNames[LastSource];
		// HIVE-MARK2-20261203: the Hive's own pulse (an act of its due near) carries the mark; the lie never does
		if (!bLie && bHiveNear && S47HiveMark::WorldOn())
		{
			P.Mk = S47HiveMark::For(S47HiveMark::EChannel::Dash, Night, F.Seed(), true, false);
			P.bMk = P.Mk.bShow && P.Mk.Stage != S47HiveMark::EStage::Three;
			if (P.bMk) S47HiveMark::NoteShown(S47HiveMark::EChannel::Dash, Night);
		}
		Tr.HoldKey(true); P.bHeld = true; // the key does nothing while it pulses (S47World's CabUse and CabIgnition ask PulseHolds)
		S47Dread30::Did(PulseBeat(), V, bLie);
		UE_LOG(LogTemp, Display, TEXT("S47: dread truck pulse: night %d, %d pulses every %.3f s (%s)%s"), Night, P.Count, Period, *P.Source, bLie ? TEXT(" (the lie)") : TEXT(""));
	}
}

void S47DreadArray::Step(US47Main* M, double Dt, const FWorldIn& In)
{
	if (!M || !M->Freeform || !M->Web) return;
	S47DreadArrayLocal::StepFaces(M, Dt, In);
	S47DreadArrayLocal::StepPulse(M, Dt);
}
bool S47DreadArray::Faced(const FString& Dish) { return S47DreadArrayLocal::G.S.Skewed(FacesOn(), Dish); }
FString S47DreadArray::Label(const FString& Dish)
{
	if (!Faced(Dish)) return FString();
	const FFaced* F = S47DreadArrayLocal::G.S.Find(Dish);
	const TCHAR* Where = F->At == EAt::Truck ? TEXT("aimed at the truck") : F->At == EAt::Player ? TEXT("aimed where you stood") : TEXT("aimed at the control room");
	return FString::Printf(TEXT("%s / SKEWED / %s, no command logged / reset the drive relay by hand"), *Dish, Where);
}
bool S47DreadArray::Use(US47Main* M, const FString& Dish, const FVector2D& Aim)
{
	using namespace S47DreadArrayLocal;
	if (!Faced(Dish) || !M || !M->Web) return false;
	AS47Web* W = M->Web;
	const int32 I = IndexOf(W, Dish);
	G.S.Release(Dish);
	if (I >= 0)
	{
		W->SetDishRemoteAvailable(I, true);
		W->PointDish(I, Aim.X, Aim.Y, 1.8, true); // swings back where the array points, heard as any turn is
		if (M->Audio) { FS47Sound O; O.Gain = .7f; O.Rate = .8f; O.At = FVector(W->DishX(I), 1.2, W->DishZ(I)); M->Audio->Sfx(TEXT("click"), O); }
	}
	// DREAD-QUIET-20261202: what the hand does, not what it means
	if (M->UI) M->UI->Toast(S47Dread30::Quiet() ? FString::Printf(TEXT("%s: you throw the drive relay over by hand. It clunks, and the dish swings back to the array."), *Dish)
		: FString::Printf(TEXT("%s: you throw the drive relay over by hand. It clunks, and the dish swings back to the array. Nothing in the log says what aimed it."), *Dish), 5.f);
	UE_LOG(LogTemp, Display, TEXT("S47: dread array: %s reset by hand at its cabinet"), *Dish);
	M->RequestAutosave();
	return true;
}
bool S47DreadArray::PulseHolds() { return S47DreadArrayLocal::G.P.bOn; }
bool S47DreadArray::DeadKey(US47Main* M)
{
	// REVIEW-20261202 (2): E or the key while it pulses: a dead click, nothing else (not out of the cab, not the engine)
	if (!PulseHolds()) return false;
	if (S47DreadArrayLocal::Alive(M) && M->Audio) { FS47Sound O; O.Gain = .25f; O.Rate = 1.3f; M->Audio->Sfx(TEXT("click"), O); }
	return true;
}
void S47DreadArray::Hide(US47Main* M)
{
	using namespace S47DreadArrayLocal;
	if (!Alive(M)) { G.P = FPulse(); return; }
	EndPulse(M, false);
	GiveBackAll(M, G.S.Faced, nullptr);
}
bool S47DreadArray::FinaleBlindOn() { return S47DreadArrayLocal::CvFinaleBlind.GetValueOnAnyThread() != 0; }
bool S47DreadArray::FinaleForce(double Waited, double After, bool bLooking, bool bBlind)
{
	return FMath::IsFinite(Waited) && Waited >= After && !(bBlind && bLooking);
}
int32 S47DreadArray::FinaleTopUp(int32 Want, int32 Placed) { return FMath::Max(0, Want - FMath::Max(0, Placed)); }
void S47DreadArray::FinaleNow(US47Main* M)
{
	using namespace S47DreadArrayLocal;
	if (!Alive(M) || !FacesOn() || !M->Web || !M->Player || !M->Freeform || !M->Freeform->Active() || G.S.bFinaleRead) return;
	PlaceFinale(M, *M->Freeform, nullptr, true, false, FVector::ZeroVector, FVector::ForwardVector);
}
int32 S47DreadArray::NoticedBeats() { return S47DreadArrayLocal::G.S.Noticed(); }
void S47DreadArray::SetNoticedForTest(int32 Count)
{
	FState& S = S47DreadArrayLocal::G.S;
	S.NoticedBeats.Reset(); S.bFinaleRead = false; S.FinalePlaced = 0; S47DreadArrayLocal::G.FinaleWaited = 0;
	for (int32 I = 0; I < FMath::Clamp(Count, 0, 3); ++I) S.Notice(1000 + I); // (nights no beat ever has)
}
S47J::FObj S47DreadArray::Save() { return S47DreadArrayLocal::G.S.Save(); }
void S47DreadArray::Load(const S47J::FObj& O)
{
	using namespace S47DreadArrayLocal;
	for (const FFaced& F : G.S.Faced) G.GiveBack.AddUnique(F.Id);
	G.S.Load(O);
	G.Away = G.Indoor = G.NoticeWait = G.AskWait = 0;
	G.FinaleWait = G.FinaleWaited = 0;
	G.ThoughtNight = 0;
	G.PrevStage.Empty();
	G.P = FPulse(); // (a pulse under way is not saved: the session that held the key is gone with it)
}

// ---------- self test ----------

bool S47DreadArray::SelfTest(TArray<FString>& Lines)
{
	using namespace S47DreadArrayLocal;
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s dread array: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };
	// ---- AimAt: the rig's own aim ----
	{
		FS47Dish D; D.X = 0; D.Z = 0; D.Scale = 1; D.Axle = 12.4;
		const FS47DishesFollow::FAimAt N = FS47DishesFollow::AimAtPoint(D, FVector(0, 12.4, -100)), E = FS47DishesFollow::AimAtPoint(D, FVector(100, 12.4, 0)), Dn = FS47DishesFollow::AimAtPoint(D, FVector(12.4, 0, 0));
		Check(FMath::IsNearlyEqual(N.Az, 0., .01) && FMath::IsNearlyEqual(N.El, 0., .01) && FMath::IsNearlyEqual(E.Az, 90., .01) && FMath::IsNearlyEqual(Dn.El, -45., .01) && FMath::IsNearlyEqual(N.H, 100., .01),
			TEXT("AimAt: north is az 0, east 90 (z south), level el 0, a point at its own foot 12.4 m off is 45 down"));
		FS47Dish F; F.X = 10; F.Z = -60; F.Scale = 1; F.Axle = 12.4;
		const FVector2D A = AimFor(F, WindowPoint());
		Check(A.X > 165 && A.X < 195 && A.Y < 0 && A.Y >= ElLow, FString::Printf(TEXT("a dish 60 m north aims back south at the control room window, nose down (az %.0f, el %.1f)"), A.X, A.Y));
		FS47Dish Close; Close.X = 0; Close.Z = -8; Close.Scale = 1; Close.Axle = 12.4;
		Check(FMath::IsNearlyEqual(AimFor(Close, WindowPoint()).Y, ElLow), TEXT("never below the drive's final limit"));
	}
	// ---- never while the dish is in view ----
	{
		const FVector Eye(0, 1.6, 0), Fwd(0, 0, -1);
		Check(InView(Eye, Fwd, FVector(0, 10, -60)) && !InView(Eye, Fwd, FVector(0, 10, 60)) && !InView(Eye, Fwd, FVector(80, 10, 0)) && !InView(Eye, Fwd, FVector(0, 10, -900)),
			TEXT("in view ahead; not behind, not square to the side, not past 600 m"));
		Check(MaySnap(false, true, false) && !MaySnap(true, true, false) && MaySnap(true, false, false) && !MaySnap(true, false, true), TEXT("put in place only out of view (or off the site), never while it turns"));
		TArray<FCand> C;
		auto Add = [&](int32 I, double X, double Z, bool bBusy, bool bSeen) { FCand K; K.Index = I; K.Id = FString::Printf(TEXT("S-%02d"), I + 1); K.X = X; K.Z = Z; K.bBusy = bBusy; K.bInView = bSeen; C.Add(K); };
		Add(0, 0, -20, false, true); Add(1, 5, -25, true, false); Add(2, -6, -30, false, false); Add(3, 8, -40, false, false); Add(4, 0, -200, false, false); Add(5, 0, -5, false, false);
		const TArray<int32> One = Pick(C, FVector2D(0, -4.75), 1, 7), Two = Pick(C, FVector2D(0, -4.75), 2, 11);
		bool bClean = !One.IsEmpty() && Two.Num() == 2;
		for (const TArray<int32>* L : { &One, &Two }) for (const int32 I : *L) bClean &= I != 0 && I != 1 && I != 5 && I != 4;
		Check(bClean, TEXT("picks the free dishes near the target: never one in view, one busy, one too near, nor a far one while near ones are free"));
		for (FCand& K : C) K.bInView = true;
		Check(Pick(C, FVector2D(0, -4.75), 3, 1).IsEmpty(), TEXT("every free dish in view: nothing is placed (it waits)"));
		Check(Pick(C, FVector2D(0, 0), 1, 99) == Pick(C, FVector2D(0, 0), 1, 99), TEXT("the same salt picks the same dishes"));
	}
	// ---- how many, by week ----
	{
		bool b = FacesCount(9, 0, EAt::Window) == 1 && FacesCount(30, 3, EAt::Player) == 1;
		for (int32 V = 0; V < 6; ++V) b &= FacesCount(16, V, EAt::Window) >= 3 && FacesCount(16, V, EAt::Window) <= 5 && FacesCount(23, V, EAt::Truck) >= 2 && FacesCount(23, V, EAt::Truck) <= 3;
		Check(b, TEXT("week 2 one dish, week 3 three to five, week 4 two or three at the truck, the live turn one"));
		bool q = true;
		for (int32 V = 0; V < 6; ++V) q &= FacesCount(9, V, EAt::Window, true) == 1 && FacesCount(16, V, EAt::Window, true) >= 1 && FacesCount(16, V, EAt::Window, true) <= 2 && FacesCount(23, V, EAt::Truck, true) == 1 && FacesCount(23, V, EAt::Window, true) == 1;
		Check(q, TEXT("DREAD-QUIET: with s47.dread.Quiet one dish at a time (two at most in week 3)"));
	}
	// ---- SKEWED until reset by hand; saved; the switch ----
	{
		FState S;
		FFaced A; A.Id = TEXT("S-11"); A.Az = 181.5; A.El = -9.25; A.Night = 9; A.At = EAt::Window;
		FFaced B; B.Id = TEXT("S-19"); B.Az = 33; B.El = -4; B.Night = 23; B.At = EAt::Truck; B.bNoticed = true; B.SeenNight = 24;
		S.Faced = { A, B }; S.bTaught = true;
		Check(S.Skewed(true, TEXT("S-11")) && !S.Skewed(false, TEXT("S-11")) && !S.Skewed(true, TEXT("S-12")), TEXT("an aimed dish reads SKEWED; with s47.dread.ArrayFaces 0 nothing does (as before)"));
		FState L; L.Load(S47J::Read(S47J::Write(S.Save())));
		const FFaced* Lb = L.Find(TEXT("S-19"));
		Check(L.Faced.Num() == 2 && L.bTaught && !L.bLiveDone && Lb && Lb->At == EAt::Truck && Lb->bNoticed && Lb->SeenNight == 24 && L.Find(TEXT("S-11"))->SeenNight == 0 && FMath::IsNearlyEqual(L.Find(TEXT("S-11"))->El, -9.25, .01), TEXT("saved and loaded: the same dishes, where they were aimed, when seen, the teaching kept"));
		{
			// DREAD-QUIET: an older save's six fields load (when seen unknown); a dish never seen writes the six fields as before
			FState Six; const S47J::FObj O6 = S47J::New(); S47J::Set(O6, TEXT("faced"), TArray<FString>{ TEXT("S-07:10.00:-3.00:12:0:1") }); Six.Load(O6);
			FState One; One.Faced = { A };
			const TArray<FString> Rows = S47J::Strs(One.Save(), TEXT("faced"));
			Check(Six.Faced.Num() == 1 && Six.Faced[0].bNoticed && Six.Faced[0].SeenNight == 0 && Rows.Num() == 1 && Rows[0] == TEXT("S-11:181.50:-9.25:9:0:0"),
				TEXT("DREAD-QUIET: an older save's dishes load (when seen unknown); one never seen saves as before"));
		}
		FState Old; Old.Load(S47J::FObj());
		Check(Old.Faced.IsEmpty() && !Old.bTaught && !FState().Save().IsValid(), TEXT("an older save has nothing aimed; nothing to keep writes nothing"));
		Check(S.Release(TEXT("S-11")) && !S.Skewed(true, TEXT("S-11")) && S.Skewed(true, TEXT("S-19")) && !S.Release(TEXT("S-11")), TEXT("reset by hand: that dish is back (no longer SKEWED), the others stay"));
	}
	// ---- the truck pulse ----
	{
		TArray<FCard> Cards = { { 0, true, true, 3 }, { 2, false, true, 9 }, { 1, true, true, 8 }, { 3, true, false, 10 } };
		Check(FMath::IsNearlyEqual(CardPeriod(Cards), S47SignalBasis::PulsarPeriod, 1e-6), TEXT("the period is the last unusual card with a take (the pulsar's 1.1879 s), not a plain one or one not yet taken"));
		Check(CardPeriod({ { 2, false, true, 9 } }) < 0 && CardPeriod({}) < 0, TEXT("no unusual card: no period (no pulse)"));
		const double Pp = 2.4;
		bool bShape = true;
		for (int32 K = 0; K < 9; ++K) bShape &= PulseLevel(K * Pp + .06, Pp) > .99 && PulseLevel(K * Pp + Pp * .8, Pp) < PulseLow + .05;
		Check(bShape && PulseLevel(-1, Pp) == 1, TEXT("full on each beat, low between, beats exactly one period apart"));
		Check(!PulseGate(true, 5, 1, true) && PulseGate(true, 9, .2, false) && PulseGate(true, 9, 0, true) && !PulseGate(true, 9, 0, false) && !PulseGate(false, 20, 1, true),
			TEXT("week 2 on, only with something real near or a Hive act due near; s47.dread.TruckPulse 0 never"));
		bool bCount = PulseCount(0, true) == 2;
		for (int32 V = 0; V < 4; ++V) bCount &= PulseCount(V, false) >= 7 && PulseCount(V, false) <= 13 && PulseCount(V, false) % 2 == 1;
		Check(bCount && PulseCount(1, false) != PulseCount(2, false), TEXT("seven to thirteen pulses, each variant its own; the lie two"));
		const FString R = PulseRecord(9, 1.1879, TEXT("PSR B1133+16"));
		const FString Lw = R.ToLower();
		bool bWords = R.Contains(TEXT("1.19")) && R.Contains(TEXT("9 times"));
		for (const TCHAR* Bad : { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("alien"), TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("silhouette"), TEXT("cable"), TEXT("thermos"), TEXT("the event") }) bWords &= !Lw.Contains(Bad);
		Check(bWords, TEXT("the field record says the count and the period, in plain words"));
	}
	// ---- the ledger knows both beats ----
	{
		const S47Dread30::FDef* Fa = S47Dread30::DefOf(FacesBeat());
		const S47Dread30::FDef* Tp = S47Dread30::DefOf(PulseBeat());
		Check(Fa && Fa->MinNight == 8 && Tp && Tp->MinNight >= 8 && Tp->Variants >= 4, TEXT("the dread ledger has both beats: the array from night 8, the pulse from week 2"));
	}
	// ---- REVIEW-20261202: the array's reading and its alarm with an aimed dish; the switch's hand-back; letting go; no deaf branch ----
	{
		using EK = S47ArrayWork::EFault;
		FState S;
		FFaced A; A.Id = TEXT("S-11"); A.Night = 9;
		S.Faced = { A };
		const bool bOnAimed = S.Skewed(true, TEXT("S-11")), bOffAimed = S.Skewed(false, TEXT("S-11"));
		Check(FaultWith(EK::None, bOnAimed) == EK::Skewed && FaultWith(EK::None, bOffAimed) == EK::None && FaultWith(EK::NoPower, bOnAimed) == EK::NoPower && FaultWith(EK::None, S.Skewed(true, TEXT("S-12"))) == EK::None,
			TEXT("DishFault: an aimed dish reads SKEWED, its own fault first; with the switch 0 it reads as before"));
		const TArray<FString> Down = { TEXT("S-11"), TEXT("S-13") };
		const TArray<FString> On = AlarmDown(Down, [&](const FString& D) { return S.Skewed(true, D); }), Off = AlarmDown(Down, [&](const FString& D) { return S.Skewed(false, D); });
		Check(On.Num() == 1 && On[0] == TEXT("S-13") && Off == Down, TEXT("the alarm: an aimed dish does not ring, a real fault does; with the switch 0 nothing is left out"));
		FState H = S;
		Check(H.HandBack(true).IsEmpty() && H.Faced.Num() == 1, TEXT("the switch on: nothing handed back"));
		const TArray<FString> Back = H.HandBack(false);
		Check(Back.Num() == 1 && Back[0] == TEXT("S-11") && H.Faced.IsEmpty() && !H.Skewed(true, TEXT("S-11")), TEXT("the switch 0: every aimed dish handed back to the array, none kept"));
		FFaced Seen = A; Seen.bNoticed = true;
		Check(LetsGo(Seen, 9 + KeepNights + 1) && !LetsGo(Seen, 9 + KeepNights) && !LetsGo(A, 30), TEXT("a seen aimed dish lets go after three nights; one never seen waits for the player"));
		FFaced SeenLate = Seen; SeenLate.SeenNight = 14;
		Check(!LetsGo(Seen, 30, true) && !LetsGo(SeenLate, 14 + QuietKeepNights, true) && LetsGo(SeenLate, 14 + QuietKeepNights + 1, true) && !LetsGo(A, 30, true) && QuietKeepNights > KeepNights,
			TEXT("DREAD-QUIET: with s47.dread.Quiet a dish lets go only some nights after the player SAW it (their chance to walk out to it); unseen, never"));
		const FS47ArrayWear::FBranch& B0 = FS47ArrayWear::Branches()[0];
		Check(GroupOf(B0.Dishes[0]) == B0.Id && GroupOf(S47ArrayWork::CoreDishes()[0]) == TEXT("core"), TEXT("a dish's group is its branch, or the core"));
		TArray<FCand> C;
		for (int32 I = 0; I < 3; ++I) { FCand K; K.Index = I; K.Id = FString::Printf(TEXT("X-%d"), I); K.X = 20 + I; K.Z = -30; K.Group = TEXT("west"); C.Add(K); }
		C[2].bTaken = true; // already aimed
		const TArray<int32> Got = Pick(C, FVector2D(0, 0), 3, 5);
		Check(Got.Num() == 1, FString::Printf(TEXT("a group always keeps one dish hearing (two free, one aimed: one more taken, got %d)"), Got.Num()));
	}
	// ---- N-10: night 30 reads the month ----
	{
		FState S;
		S.Notice(8); S.Notice(8); S.Notice(14);
		Check(S.Noticed() == 2, TEXT("FINALE READS: each noticed beat counts once (two dishes of one beat are one)"));
		S.Notice(21); S.bFinaleRead = true;
		FState L; L.Load(S47J::Read(S47J::Write(S.Save())));
		Check(L.Noticed() == 3 && L.bFinaleRead && L.NoticedBeats.Contains(14), TEXT("FINALE READS: the count and the put-down flag are saved and loaded"));
		FState Old; FFaced N; N.Id = TEXT("S-11"); N.Night = 9; N.bNoticed = true; Old.Faced = { N };
		FState OL; OL.Load(S47J::Read(S47J::Write(Old.Save())));
		Check(OL.Noticed() == 1 && !OL.bFinaleRead, TEXT("FINALE READS: a save with only a noticed dish counts it"));
		// Done 0, 1 and 3: the dishes put, each free, aimed at the window, from the nearest to it
		bool bDone = true;
		for (const int32 Want : { 0, 1, 3 })
		{
			const int32 N30 = S47Tension::FinaleReadsCount(true, 30, Want);
			TArray<FCand> C;
			for (int32 I = 0; I < 12; ++I) { FCand K; K.Index = I; K.Id = FString::Printf(TEXT("Y-%d"), I); K.X = 10 + 3 * I; K.Z = -40 - I; K.Group = I < 6 ? TEXT("east") : TEXT("west"); C.Add(K); }
			bDone &= N30 == Want && Pick(C, FVector2D(0, 0), N30, 4).Num() == Want;
		}
		Check(bDone, TEXT("FINALE READS: Done 0, 1 and 3 put 0, 1 and 3 free dishes"));
		{
			IConsoleVariable* FbCv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.tension.FinaleBlind"));
			Check(FbCv && FbCv->GetInt() == 1 && FinaleForce(600., 600., false, true) && !FinaleForce(599., 600., false, true) && !FinaleForce(900., 600., true, true) && FinaleForce(900., 600., true, false)
				&& !FinaleForce(std::numeric_limits<double>::quiet_NaN(), 600., false, true), TEXT("N-48 FINALE BLIND: the timer forces night 30's dishes only when the player cannot see the array (s47.tension.FinaleBlind 1); 0 forces them as before"));
		}
		Check(FinaleTopUp(3, 0) == 3 && FinaleTopUp(3, 1) == 2 && FinaleTopUp(3, 3) == 0 && FinaleTopUp(0, 0) == 0 && FinaleTopUp(1, 2) == 0, TEXT("FINALE READS: a partial pick is topped up later with what is missing"));
		FState P; P.FinalePlaced = 2;
		FState PL; PL.Load(S47J::Read(S47J::Write(P.Save())));
		Check(PL.FinalePlaced == 2 && !PL.bFinaleRead, TEXT("FINALE READS: how many are placed is saved and loaded; not done until all stand"));
	}
	return bOk;
}
