// HIVE-MARK2-20261203: see the header.
#include "S47HiveMarkWorld.h"
#include "S47Attention.h"
#include "S47Crosstalk.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Hive.h"
#include "S47HiveMark.h"
#include "S47Main.h"
#include "S47Places.h"
#include "SS47FieldMap.h"

namespace S47HiveMarkWorldLocal
{
	double MapLook = 0;
	uint32 MapSession = 0;
	bool bMapDone = false; // this session: drawn, or found drawn in the save (S47HiveMark::ResetSession moves the session)
}

bool S47HiveMarkWorld::Pick(const TArray<FPlace>& In, int32 Night, const FVector2D& Fourth, FVector2D (&Out)[3])
{
	TArray<FPlace> Sorted;
	for (const FPlace& P : In) if (P.Night <= Night && P.Night >= Night - 6 && P.Night > 0 && FVector2D::Distance(P.At, Fourth) >= ApartM) Sorted.Add(P);
	Sorted.Sort([](const FPlace& A, const FPlace& B) { return A.Night != B.Night ? A.Night > B.Night : (A.At.X != B.At.X ? A.At.X < B.At.X : A.At.Y < B.At.Y); });
	int32 N = 0;
	for (const FPlace& P : Sorted)
	{
		bool bApart = true;
		for (int32 I = 0; I < N; ++I) bApart &= FVector2D::Distance(Out[I], P.At) >= ApartM;
		if (!bApart) continue;
		Out[N++] = P.At;
		if (N == 3) return true;
	}
	return false;
}

void S47HiveMarkWorld::Step(US47Main* M, double Dt)
{
	using namespace S47HiveMarkWorldLocal;
	if (!M || !M->Freeform || !M->Freeform->Attention || !M->Freeform->Places || !M->Freeform->EventPlaces || !FMath::IsFinite(Dt)) return;
	if (MapSession != S47HiveMark::Session()) { MapSession = S47HiveMark::Session(); MapLook = 0; bMapDone = false; }
	if (bMapDone || (MapLook -= Dt) > 0) return;
	MapLook = 2.;
	if (!S47HiveMark::WorldOn() || !S47Hive::On()) return;
	FS47FreeformSession& F = *M->Freeform;
	if (!F.RulesLive() || F.InTutorial() || F.AtSaroNow()) return;
	const double Now = F.Clock();
	const int32 Night = FS47FreeformSession::NightOf(Now);
	if (S47HiveMark::NoteForm(S47HiveMark::StageFor(Night)) != S47HiveMark::ENote::Map || FS47Happenings::NightHour(Now) < 23.) return;
	// MARK-FEWER-20261203 (s47.hive.MarkFewer): the notebook is cut; done for this session, no place loop every 2 s
	if (S47HiveMark::Refused(S47HiveMark::EChannel::Notebook, Night)) { bMapDone = true; return; }
	// the fourth: tonight's lure place, else where the player stands now
	FVector2D Fourth;
	bool bFourth = false;
	for (const FS47HiveEmission& E : S47Hive::TonightEmissions())
		if (E.Night == Night && E.bLure && E.bBearing && !E.bAtSaro && !E.bNoPlace && E.DistanceM > 0) { Fourth = S47Crosstalk::PointAt(E.BearingDeg, E.DistanceM); bFourth = true; break; }
	if (!bFourth)
	{
		double Px = 0, Pz = 0, Heading = 0; FString Area; bool bDrive = false;
		if (!S47FieldMap::Me(M, Px, Pz, Heading, Area, bDrive)) return;
		Fourth = FVector2D(Px, Pz);
	}
	TArray<FPlace> Been;
	for (const FS47EventPlace& P : F.EventPlaces->All())
	{
		if (P.Region != TEXT("land")) continue;
		const S47Hive::FPlaceMem* L = S47Hive::PlaceLedger(P.Id);
		if (L && L->LastNight > 0) { FPlace B; B.At = FVector2D(P.X, P.Z); B.Night = L->LastNight; Been.Add(B); }
	}
	FVector2D Three[3];
	if (!Pick(Been, Night, Fourth, Three)) return;
	const S47HiveMark::FMark Mk = S47HiveMark::ForAct(S47HiveMark::EChannel::Notebook, Night, F.Seed(), true);
	if (!Mk.bShow) return;
	bMapDone = true;
	if (!F.Attention->FeltSayOnce(TEXT("hivemark:map"))) return; // (drawn already in this game)
	// in the order the hand would make them: the three, then the fourth; never over one of theirs (that would rub it out)
	FS47Places& Pl = *F.Places;
	int32 Drawn = 0;
	for (const FVector2D& At : { Three[0], Three[1], Three[2], Fourth })
	{
		bool bNear = false;
		for (const FVector2D& Had : Pl.MapMarks()) bNear |= FVector2D::Distance(Had, At) < 40.;
		if (!bNear && Pl.ToggleMark(At.X, At.Y, 1., true)) ++Drawn;
	}
	S47HiveMark::NoteShown(S47HiveMark::EChannel::Notebook, Night);
	M->RequestAutosave();
	UE_LOG(LogTemp, Display, TEXT("S47: hive mark: night %d, %d pencil marks on the map (three places of the week, the fourth %s)"), Night, Drawn, bFourth ? TEXT("at the lure place") : TEXT("where the player stands"));
}

bool S47HiveMarkWorld::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool b, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s hive mark world: %s"), b ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= b; };
	const auto Place = [](double X, double Z, int32 N) { FPlace P; P.At = FVector2D(X, Z); P.Night = N; return P; };
	FVector2D Out[3];
	const TArray<FPlace> Few = { Place(0, 0, 22), Place(500, 0, 23) };
	const TArray<FPlace> Week = { Place(0, 0, 22), Place(500, 0, 23), Place(1000, 0, 24), Place(1500, 0, 25), Place(1550, 0, 24), Place(3000, 0, 12) };
	const bool bThree = Pick(Week, 25, FVector2D(-2000, 0), Out) && Out[0] == FVector2D(1500, 0) && Out[1] == FVector2D(1000, 0) && Out[2] == FVector2D(500, 0);
	const bool bOld = !Pick({ Place(0, 0, 12), Place(500, 0, 13), Place(1000, 0, 14) }, 25, FVector2D(-2000, 0), Out);
	const bool bFourthApart = Pick(Week, 25, FVector2D(1500, 30), Out) && Out[0] == FVector2D(1000, 0);
	Check(bThree && bOld && !Pick(Few, 25, FVector2D(-2000, 0), Out) && bFourthApart,
		TEXT("the map: the three most recent places of the last seven nights, apart from each other and from the fourth; fewer than three: nothing drawn"));
	return bOk;
}
