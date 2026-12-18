#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47Drive.h"
#include "S47EventPlaces.h"
#include "S47FieldLife.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Geo.h"
#include "S47GrangePlan.h"
#include "S47Inter.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Props.h"
#include "S47RadioTips.h"
#include "S47TownRemodel.h"
#include "S47TownSites.h"
#include "S47CemeteryV2.h"
#include "S47TownUse.h"
#include "S47Townsfolk.h"
#include "S47Visitors.h"
#include "S47MotelNight.h"
#include "S47DinerArcade.h"
#include "S47Places.h"
#include "S47Town.h"
#include "S47TownLayer.h"
#include "S47Predecessor.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "SS47FieldMap.h"
#include "Containers/Ticker.h"
#include "UnrealClient.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47TownDev, Log, All);

// F10, M4 (NEW-PLACES-20261108, TOWN-USE-20261108): the temporary boxes from where a player would first see them, the town on the
// survey sheet, whether they hold the walker and the truck; and each counter in Caliche, the tip to 1420 and what comes back, the tour,
// a lure's morning. Nothing here is saved. -S47DevSweep=/tmp/dir -S47DevSweepGroup="Town (M4)" runs the group in turn, a picture each.
namespace S47TownDevLocal
{
	const TCHAR* const Group = TEXT("Town (M4)");
	// The walker's yaw that faces from A toward B (0 faces north, a quarter turn faces west), the road's land unturned.
	double YawToward(const FVector2D& From, const FVector2D& To)
	{
		const FVector2D D = (To - From).GetSafeNormal();
		return FMath::Atan2(-D.X, -D.Y);
	}
	// Where to stand to see each site whole: off its front, on the side a driver comes from, road-local.
	struct FView { const TCHAR* Id; double X, Z; };
	const FView Views[] = { { TEXT("trailers"), 10, 1862 }, { TEXT("school"), -6, 2205 }, { TEXT("grange"), 6, 2300 } };

	// SCHOOL-V2-20261112: walk legs and deterministic route audit with main entrance E1 and main stair S1 both shut.
	struct FScLeg { const TCHAR* Name; double Feet0; int32 N; double Pts[8][2]; double Want; bool bHold; };
	bool PointInShutOpening(double Px, double Py)
	{
		const bool bInE1 = Px >= 1250. && Px <= 1550. && Py >= -250. && Py <= 150.;
		const bool bInS1 = Px >= 1200. && Px <= 1600. && Py >= 1800. && Py <= 2400.;
		return bInE1 || bInS1;
	}
	bool LegAvoidsE1AndS1(const FScLeg& L)
	{
		for (int32 I = 0; I < L.N; ++I)
		{
			if (PointInShutOpening(L.Pts[I][0], L.Pts[I][1])) return false;
			if (I + 1 < L.N)
			{
				constexpr int32 Steps = 20;
				for (int32 S = 1; S < Steps; ++S)
				{
					const double T = double(S) / double(Steps);
					const double X = FMath::Lerp(L.Pts[I][0], L.Pts[I + 1][0], T);
					const double Y = FMath::Lerp(L.Pts[I][1], L.Pts[I + 1][1], T);
					if (PointInShutOpening(X, Y)) return false;
				}
			}
		}
		return true;
	}
	bool SchoolShutAudit(TConstArrayView<FScLeg> West, TConstArrayView<FScLeg> East, TConstArrayView<FScLeg> Rooms,
		TConstArrayView<FScLeg> Basement, TConstArrayView<FScLeg> BothShut, FString& OutSummary)
	{
		enum { Yard = 0, Corridor, Office, Staff, Class1, Class2, Class3, Class4, WcA, WcB, BCorridor, Storage, Boiler, Workshop, Archive, RoomCount };
		bool Adj[RoomCount][RoomCount] = {};
		auto Link = [&Adj](int32 A, int32 B) { Adj[A][B] = true; Adj[B][A] = true; };
		// Ground floor (E1 shut: only E2 and E3 connect to Yard)
		Link(Corridor, Office); Link(Corridor, Staff); Link(Corridor, Class1); Link(Corridor, Class3);
		Link(Corridor, WcA); Link(Corridor, WcB); Link(Corridor, Class2); Link(Corridor, Class4);
		Link(Office, Staff); Link(Staff, Class1); Link(Class1, Class3); Link(Class2, Class4);
		Link(Class3, Yard); Link(Class4, Yard);
		// Basement (S1 shut: no Corridor<->BCorridor edge; only E4/S2 connects Archive<->Yard)
		Link(BCorridor, Storage); Link(BCorridor, Boiler); Link(BCorridor, Workshop); Link(BCorridor, Archive);
		Link(Storage, Boiler); Link(Workshop, Archive);
		Link(Archive, Yard);

		auto Reachable = [&Adj](int32 From, int32 To, int32 SkipU, int32 SkipV) -> bool
		{
			bool Seen[RoomCount] = {};
			TArray<int32> Queue;
			Seen[From] = true;
			Queue.Add(From);
			for (int32 Head = 0; Head < Queue.Num(); ++Head)
			{
				const int32 U = Queue[Head];
				if (U == To) return true;
				for (int32 V = 0; V < RoomCount; ++V)
				{
					if (!Adj[U][V] || Seen[V]) continue;
					if ((U == SkipU && V == SkipV) || (U == SkipV && V == SkipU)) continue;
					Seen[V] = true;
					Queue.Add(V);
				}
			}
			return false;
		};
		auto BothWays = [&Reachable](int32 A, int32 B, int32 SkipU = -1, int32 SkipV = -1) -> bool
		{
			return Reachable(A, B, SkipU, SkipV) && Reachable(B, A, SkipU, SkipV);
		};

		// Toilets never connect directly to classrooms or other rooms (Corridor only)
		for (const int32 Wc : { WcA, WcB })
		{
			for (int32 V = 0; V < RoomCount; ++V)
			{
				if (V != Corridor && Adj[Wc][V])
				{
					OutSummary = FString::Printf(TEXT("toilet node %d connects to non-corridor node %d"), Wc, V);
					return false;
				}
			}
		}

		// Every room on both floors reaches the yard in both directions with E1 and S1 shut
		int32 RoomsOk = 0;
		for (int32 R = 1; R < RoomCount; ++R)
		{
			if (!BothWays(R, Yard))
			{
				OutSummary = FString::Printf(TEXT("room %d cannot reach yard both ways with E1 and S1 shut"), R);
				return false;
			}
			++RoomsOk;
		}

		// Every wing/investigation room with a connecting door still reaches the yard both ways if its own corridor door is also shut
		struct FCorrPair { int32 Corr; int32 Room; };
		static const FCorrPair WingPairs[] = {
			{ Corridor, Office }, { Corridor, Staff }, { Corridor, Class1 }, { Corridor, Class3 },
			{ Corridor, Class2 }, { Corridor, Class4 },
			{ BCorridor, Storage }, { BCorridor, Boiler }, { BCorridor, Workshop }, { BCorridor, Archive },
		};
		int32 WingsOk = 0;
		for (const FCorrPair& P : WingPairs)
		{
			if (!BothWays(P.Room, Yard, P.Corr, P.Room))
			{
				OutSummary = FString::Printf(TEXT("room %d trapped when E1, S1 and its corridor door are shut"), P.Room);
				return false;
			}
			++WingsOk;
		}

		// Audit all E1/S1-shut walk leg tables
		int32 LegsChecked = 0;
		for (const TConstArrayView<FScLeg>& GroupLegs : { West, East, Rooms, Basement, BothShut })
		{
			for (const FScLeg& L : GroupLegs)
			{
				if (!LegAvoidsE1AndS1(L))
				{
					OutSummary = FString::Printf(TEXT("walk leg '%s' crosses shut E1 or S1"), L.Name);
					return false;
				}
				++LegsChecked;
			}
		}
		bool bGroundIn = false, bGroundOut = false, bBaseIn = false, bBaseOut = false;
		for (const FScLeg& L : BothShut)
		{
			if (!L.bHold && L.Feet0 < 0. && FMath::Abs(L.Want) < .1) bGroundIn = true;
			if (!L.bHold && FMath::Abs(L.Feet0) < .1 && L.Want < 0.) bGroundOut = true;
			if (!L.bHold && FMath::Abs(L.Feet0 - (-.6)) < .1 && L.Want < -3.) bBaseIn = true;
			if (!L.bHold && L.Feet0 < -3. && FMath::Abs(L.Want - (-.6)) < .1) bBaseOut = true;
		}
		if (!bGroundIn || !bGroundOut || !bBaseIn || !bBaseOut)
		{
			OutSummary = TEXT("combined E1/S1-shut walk must test both directions on ground (E2/E3) and basement (S2/E4)");
			return false;
		}

		OutSummary = FString::Printf(TEXT("%d/%d rooms reach yard both ways without E1/S1 (%d/%d wing rooms pass with direct corridor door also shut); %d legs clear E1 and S1"),
			RoomsOk, RoomCount - 1, WingsOk, int32(UE_ARRAY_COUNT(WingPairs)), LegsChecked);
		return true;
	}
}

void FS47DevFreeform::AddTown(FS47DevEvents& E)
{
	using namespace S47TownDevLocal;
	// Stand on the road's land (the diner's area walks it) at a road-local point, facing a road-local point, by day.
	const auto StandAt = [this](const FVector2D& Road, const FVector2D& Look, double From, double To, TFunction<void()> Then)
	{
		const FVector Origin = S47Legs::ORIGINS(TEXT("diner"));
		FStage Stage; Stage.Area = TEXT("diner"); Stage.From = From; Stage.To = To;
		Stage.Where = [Road, Origin] { return FVector2D(Origin.X + Road.X, Origin.Z + Road.Y); };
		Stage.Yaw = YawToward(Road, Look); Stage.Pitch = -.04;
		Go(Stage, Then);
	};
	const auto Pictured = [this](const TCHAR* Kind, float Delay = 1.2f)
	{
		if (SweepDir.IsEmpty()) return;
		const FString Path = SweepDir / FString::Printf(TEXT("%s-%03d.png"), Kind, SweepIndex);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Path](float) { FScreenshotRequest::RequestScreenshot(Path, true, false); return false; }), Delay);
	};
	for (const FView& V : Views)
	{
		const S47TownSites::FSite* Site = S47TownSites::Find(V.Id);
		if (!Site) continue;
		const FString Id = V.Id, Sign = Site->Sign;
		const FVector2D Eye(V.X, V.Z);
		E.AddFreeform(Group, FString::Printf(TEXT("Temp box: %s"), *Sign), TEXT("by day, from the highway where a driver first sees it; says whether it is up, seated and in the walker's way"), [this, Id, Sign, Eye, StandAt]
		{
			const auto* Live = S47TownSites::Find(Id, M ? M->Web.Get() : nullptr);
			if (!Live) { Tell(false, TEXT("No active town site plan")); return; }
			StandAt(Eye, FVector2D(Live->X, Live->Z), 10, 16, [this, Id, Sign]
			{
				FS47FreeformSession* F = Session();
				FS47TownSites* T = F ? F->TownSites.Get() : nullptr;
				if (!T || !T->Built()) { Tell(false, TEXT("the temporary boxes are not built (Freeform only)")); return; }
				if (Id == TEXT("grange") && S47GrangePlan::Chosen() && !FMath::IsFinite(T->GrangeFloorForAudit(true)))
				{ Tell(false, TEXT("Grange model or floor unavailable")); return; }
				Tell(true, FString::Printf(TEXT("%s: %d parts and boards in all, %d colliders up, seated on the walker's floor: %s, %d plants hidden under the boxes"), *Sign, T->PartCount(), T->ColliderCount(), T->Seated(Id) ? TEXT("yes") : TEXT("not yet"), T->HiddenPlants()), 9);
			});
		});
	}
	// Tom 22 Nov: the trailer park at night (its string lights, the mist, the lived-in lots) from the lane's mouth, and the Mesa Diner's
	// arcade cabinet on its east walk (S47DinerArcade), each at 22:00, for the pictures (-S47DevSweepGroup="Town (M4)").
	E.AddFreeform(Group, TEXT("Trailer park at night"), TEXT("22:00, at the lane's mouth looking down it: the string lights, the mist and the lots"), [this, StandAt, Pictured]
	{
		StandAt(FVector2D(-20, 1906.5), FVector2D(-72, 1905), 22, 23, [this, Pictured] { Pictured(TEXT("trailers-night"), 2.5f); Tell(true, TEXT("The trailer park at night, from the lane's mouth."), 6); });
	});
	// d179: Codex' trailer-park textures (d177) close up by day, for Tom's pictures: on the lane, looking at a south-side lot and the tower.
	E.AddFreeform(Group, TEXT("Trailer park by day, close"), TEXT("15:30, on the lane between the lots: siding, trim, skirting and the tank's steel in daylight"), [this, StandAt, Pictured]
	{
		StandAt(FVector2D(-34, 1906), FVector2D(-46, 1894), 15, 16, [this, Pictured] { Pictured(TEXT("trailers-day"), 2.5f); Tell(true, TEXT("The trailer park by day, close."), 6); });
	});
	E.AddFreeform(Group, TEXT("Diner arcade at night"), TEXT("22:00, four metres off the cabinet on the diner's east walk, looking at its screen"), [this, StandAt, Pictured]
	{
		const FVector C = S47DinerArcade::PlanAt(M, true);
		const FVector O = S47Legs::ORIGINS(TEXT("diner"));
		const FVector2D At(C.X - O.X, C.Z - O.Z);
		StandAt(At + FVector2D(1.2, -4.0), At, 22, 23, [this, Pictured] { Pictured(TEXT("arcade-night"), 2.5f); Tell(true, TEXT("The diner's arcade cabinet at night."), 6); });
	});
	// CHURCH-CEMETERY-20261113 (S47CemeteryV2, s47.place.CemeteryV2): the shot list for Claude (S47CemeteryV2.h), a picture each with
	// -S47DevSweep=<dir> "-S47DevSweepGroup=Cemetery (M4)", and the walker against the gate and the low fence (no picture: a line each).
	{
		const TCHAR* const Cem = TEXT("Cemetery (M4)");
		// The cemetery's own metres (x east, z south of its spot) in the road's, and back.
		const auto CemRoad = [](double X, double Z)
		{
			const S47TownSites::FSite* S = S47TownSites::Find(TEXT("cemetery"));
			return S ? S47TownSites::ToRoad(*S, X, Z) : FVector2D(49 + X, 2095.5 + Z);
		};
		// Gate: -1 left as it is, 0 shut, 1 open (both put there quietly), 2 shut, then opened with E a second after arriving.
		struct FCemShot { const TCHAR* Name; const TCHAR* Say; double EyeX, EyeZ, LookX, LookZ, Hour; int32 Gate; };
		static const FCemShot Shots[] = {
			{ TEXT("cem-gate-day"), TEXT("15:30, north-west of the gate by the church's back: the adobe wall, the pillars, the arch and its sign, the shut gate, the pole and its head"), -13.5, -6.5, -10.75, -.5, 15.5, 0 },
			{ TEXT("cem-gate-open"), TEXT("15:30, at the gate from the church's side: E, and the two leaves swing in (the picture 3 s after)"), -12.1, .25, -9.0, 0, 15.5, 2 },
			{ TEXT("cem-lamp-night"), TEXT("23:00, the same corner after dark: the yard light's cold pool on the gate and the path, its lens and halo"), -13.5, -6.5, -10.75, -.5, 23, 0 },
			{ TEXT("cem-inside-night"), TEXT("23:00, inside on the path looking back at the shut gate: the pickets' shadows on the path, the lamp beyond it"), -4.0, .4, -10.75, 0, 23, 0 },
			{ TEXT("cem-flowers-day"), TEXT("16:00, inside by the middle row: the plastic flowers by the stones and the faded flag"), 3.2, .5, 1.4, 4.0, 16, -1 },
			{ TEXT("cem-east-day"), TEXT("16:00, outside the east side: the wire pushed down to knee height, the way out to the open land"), 15.5, -3.5, 11, 0, 16, -1 },
			{ TEXT("cem-south-day"), TEXT("16:00, outside the south side by the waitress's yard: the broken post and the stile stones"), 4.0, 12.6, 7.4, 10, 16, -1 },
		};
		for (const FCemShot& Sh : Shots)
		{
			const FCemShot* Shot = &Sh;
			E.AddFreeform(Cem, FString::Printf(TEXT("Cemetery: %s"), Shot->Name), Shot->Say, [this, StandAt, Pictured, CemRoad, Shot]
			{
				if (!S47CemeteryV2::On()) { Tell(false, TEXT("s47.place.CemeteryV2 is 0: the old boxes stand")); return; }
				if (Shot->Gate >= 0) S47CemeteryV2::SetGateOpen(Shot->Gate == 1, true);
				StandAt(CemRoad(Shot->EyeX, Shot->EyeZ), CemRoad(Shot->LookX, Shot->LookZ), Shot->Hour, Shot->Hour + 1, [this, Shot, Pictured]
				{
					if (Shot->Gate == 2) After(1.0, [this] { if (M && M->Inter) M->Inter->UseId(TEXT("cemetery:gate")); });
					Pictured(Shot->Name, Shot->Gate == 2 ? 4.f : 2.5f);
					Tell(true, FString::Printf(TEXT("%s. %s"), Shot->Name, *S47CemeteryV2::DevState()), 8);
				});
			});
		}
		// The routes, with the walker's own keys (TestMove): held by the shut gate, through it opened with E, out over each low place,
		// held by the wire and the wall. Each step: put there, walk on for a few seconds, then where it got to (the cemetery's metres).
		struct FCemWalk { const TCHAR* Name; double FX, FZ, TX, TZ, Secs; bool bOpen; int32 Axis; double Bound; bool bPast; };
		static const FCemWalk Walks[] = {
			{ TEXT("held by the shut gate"), -12.4, 0, -9, 0, 2.5, false, 0, -10.95, false },
			{ TEXT("through the gate opened with E"), -12.4, 0, -6, 0, 4.0, true, 0, -8.5, true },
			{ TEXT("out over the east low place"), 9.2, 0, 14, 0, 2.5, false, 0, 11.3, true },
			{ TEXT("held by the wire on the south side"), 9.6, 8.6, 9.6, 13, 2.5, false, 1, 9.8, false },
			{ TEXT("out over the south stile"), 7.4, 8.6, 7.4, 13, 2.5, false, 1, 10.3, true },
			{ TEXT("out through the north gap"), 3.9, -9.5, 3.9, -14, 2.5, false, 1, -11.3, false },
			{ TEXT("held by the adobe wall"), -9.3, -3.5, -14, -3.5, 2.5, false, 0, -10.95, true },
		};
		E.AddFreeform(Cem, TEXT("Cemetery walk: the gate and the low fence"), TEXT("15:00, the walker itself: held by the shut gate, through it opened with E, out over the east, south and north low places, held by the wire and the adobe wall"), [this, StandAt, CemRoad]
		{
			if (!S47CemeteryV2::On()) { Tell(false, TEXT("s47.place.CemeteryV2 is 0: the old boxes stand")); return; }
			S47CemeteryV2::SetGateOpen(false, true);
			StandAt(CemRoad(Walks[0].FX, Walks[0].FZ), CemRoad(Walks[0].TX, Walks[0].TZ), 15, 16, [this, CemRoad]
			{
				struct FRun { int32 I = 0; int32 Bad = 0; FString Said; TFunction<void()> Step; };
				const TSharedRef<FRun> Run = MakeShared<FRun>();
				const TWeakPtr<FRun> Weak = Run;
				Run->Step = [this, Weak, CemRoad]
				{
					const TSharedPtr<FRun> R = Weak.Pin();
					AS47Walker* P = M ? M->Player.Get() : nullptr;
					if (!R || !P || !M->Web) return;
					if (R->I >= int32(UE_ARRAY_COUNT(Walks)))
					{
						P->TestMove.Reset(); P->bTestRun = false;
						const FString Text = FString::Printf(TEXT("CEMETERY-WALK: %s. %s"), R->Bad ? TEXT("FAIL") : TEXT("PASS"), *R->Said);
						UE_LOG(LogS47TownDev, Display, TEXT("S47: %s"), *Text);
						Tell(R->Bad == 0, Text.Left(400), 14);
						return;
					}
					const FCemWalk* Wk = &Walks[R->I];
					const auto Walk = [this, R, Wk, CemRoad]
					{
						AS47Walker* Pw = M ? M->Player.Get() : nullptr;
						if (!Pw) return;
						const FVector O = S47Legs::ORIGINS(TEXT("diner"));
						const FVector2D From = CemRoad(Wk->FX, Wk->FZ), To = CemRoad(Wk->TX, Wk->TZ);
						Pw->Place(O.X + From.X, O.Z + From.Y, YawToward(From, To));
						Pw->TestMove = FVector2D(0, -1); Pw->bTestRun = false;
						After(Wk->Secs, [this, R, Wk, CemRoad]
						{
							AS47Walker* Pe = M ? M->Player.Get() : nullptr;
							if (Pe) Pe->TestMove.Reset();
							double X = 0, Z = 0;
							const bool bWhere = Pe && M->Web && S47OpenLand::RoadOf(M->Web->Area(), Pe->Pos.X, Pe->Pos.Z, X, Z);
							const FVector2D Origin = CemRoad(0, 0);
							const double V = Wk->Axis ? Z - Origin.Y : X - Origin.X;
							const bool bOk = bWhere && ((V > Wk->Bound) == Wk->bPast);
							R->Bad += bOk ? 0 : 1;
							R->Said += FString::Printf(TEXT("%s%s %s (%s %.2f)"), R->Said.IsEmpty() ? TEXT("") : TEXT("; "), bOk ? TEXT("PASS") : TEXT("FAIL"), Wk->Name, Wk->Axis ? TEXT("z") : TEXT("x"), V);
							UE_LOG(LogS47TownDev, Display, TEXT("S47: cemetery walk: %s %s, at the cemetery's x %.2f z %.2f"), bOk ? TEXT("PASS") : TEXT("FAIL"), Wk->Name, X - Origin.X, Z - Origin.Y);
							++R->I;
							if (R->Step) R->Step();
						});
					};
					S47CemeteryV2::SetGateOpen(false, true);
					if (!Wk->bOpen) { Walk(); return; }
					// (E on the gate as the player would, then the swing's time before walking)
					if (M->Inter) M->Inter->UseId(TEXT("cemetery:gate"));
					After(S47CemeteryV2::Swing + .6, Walk);
				};
				Run->Step();
			});
		});
	}
	// GRANGE-SITE-20261123 (S47GrangePlan.h, s47.place.GrangeV2): the Grange hall as its model. The plan's critic shots (PLAN.md section
	// 6) by day and the four of section 7.5 at night, a picture each with -S47DevSweep=<dir> "-S47DevSweepGroup=Grange hall (M4)"; the
	// walker itself through its rooms, doors and four ways out, and at each of its eight hiding places (a PASS or FAIL line each).
	{
		const TCHAR* const Grange = TEXT("Grange hall (M4)");
		// A plan point (cm) in the road's metres; undo the authored rotation when measuring a walk
		const auto GrRoad = [this](double Px, double Py)
		{
			const FVector2D L = S47GrangePlan::SiteXZ(Px, Py);
			const S47TownSites::FSite* S = S47TownSites::Find(TEXT("grange"), M ? M->Web.Get() : nullptr);
			return S ? S47TownSites::ToRoad(*S, L.X, L.Y) : FVector2D::ZeroVector;
		};
		const auto GrPlan = [this](double RoadX, double RoadZ)
		{
			const S47TownSites::FSite* S = S47TownSites::Find(TEXT("grange"), M ? M->Web.Get() : nullptr);
			if (!S) return FVector2D::ZeroVector;
			const double X = RoadX - S->X, Z = RoadZ - S->Z;
			const FVector2D L = FVector2D(X, Z).GetRotated(-S->Yaw);
            return FVector2D((L.X + 9.0) * 100.0, (3.9 - L.Y) * 100.0);   // (S47GrangePlan::SiteXZ the other way: round 3)
		};
		const auto HallFloor = [this]
		{
			FS47FreeformSession* F = Session();
			return F && F->TownSites ? F->TownSites->GrangeFloorForAudit(false) : std::numeric_limits<double>::quiet_NaN();
		};
		const auto State = [HallFloor]() -> FString
		{
			if (FMath::IsFinite(HallFloor())) return TEXT("the model stands");
			if (S47GrangePlan::Chosen()) return TEXT("the hall or its floor is unavailable");
			return S47GrangePlan::On() ? TEXT("the model is not imported (IMPORT.md): the box stands") : TEXT("s47.place.GrangeV2 is 0: the box stands");
		};
		for (const S47GrangePlan::FShot& Sh : S47GrangePlan::Shots())
		{
			const S47GrangePlan::FShot* Shot = &Sh;
			const bool bAlsoNight = FCString::Strcmp(Shot->Id, TEXT("C01")) == 0 || FCString::Strcmp(Shot->Id, TEXT("C10")) == 0 || FCString::Strcmp(Shot->Id, TEXT("C03")) == 0 || FCString::Strcmp(Shot->Id, TEXT("I_HALL")) == 0;
			for (const bool bNight : { false, true })
			{
				if (bNight && !bAlsoNight) continue;
				E.AddFreeform(Grange, FString::Printf(TEXT("Grange: %s %s"), Shot->Id, bNight ? TEXT("at night") : TEXT("by day")),
					FString::Printf(TEXT("%s, %s"), bNight ? TEXT("22:00") : TEXT("15:30"), Shot->What), [this, Shot, bNight, GrRoad, State, Pictured]
				{
					if (!M || !IsValid(M->Web.Get()) || !S47TownSites::Find(TEXT("grange"), M->Web.Get()))
					{ Tell(false, TEXT("No active Grange plan")); return; }
					const FVector2D Eye = GrRoad(Shot->EyeX * 100, Shot->EyeY * 100), Look = GrRoad(Shot->AtX * 100, Shot->AtY * 100);
					const double Yaw = S47TownDevLocal::YawToward(Eye, Look), Pitch = FMath::Atan2(Shot->AtZ - Shot->EyeZ, FVector2D::Distance(Eye, Look));
					const double Hour = bNight ? 22 : 15.5;
					const FVector Origin = S47Legs::ORIGINS(TEXT("diner"));
					FStage Stage; Stage.Area = TEXT("diner"); Stage.From = Hour; Stage.To = Hour + 1;
					Stage.Where = [Eye, Origin] { return FVector2D(Origin.X + Eye.X, Origin.Z + Eye.Y); };
					Stage.Yaw = Yaw; Stage.Pitch = Pitch;
					Go(Stage, [this, Shot, bNight, Eye, Origin, Yaw, Pitch, State, Pictured]
					{
						FS47FreeformSession* Fm = Session();
						if (!Fm || !Fm->TownSites || !Fm->TownSites->Built()
							|| (S47GrangePlan::Chosen() && !FMath::IsFinite(Fm->TownSites->GrangeFloorForAudit(true))))
						{ Tell(false, TEXT("Grange model or floor unavailable")); return; }
						// In a room or on the porch: put down on the model's own floor there (the stage's, the hall's), not on the land under it.
						AS47Walker* P = M ? M->Player.Get() : nullptr;
						if (!P) { Tell(false, TEXT("No Grange observer")); return; }
						if (Shot->bInside)
						{
							const double F = AS47Props::FloorAt(Origin.X + Eye.X, Origin.Z + Eye.Y, 1e9);
							if (S47GrangePlan::Chosen() && !FMath::IsFinite(F)) { Tell(false, TEXT("Missing Grange shot floor")); return; }
							if (FMath::IsFinite(F)) { P->FloorY = F; P->Place(Origin.X + Eye.X, Origin.Z + Eye.Y, Yaw); P->Pitch = Pitch; }
						}
						Pictured(*FString::Printf(TEXT("grange-%s-%s"), Shot->Id, bNight ? TEXT("night") : TEXT("day")), 2.5f);
						Tell(true, FString::Printf(TEXT("Grange %s, %s: %s. %s"), Shot->Id, bNight ? TEXT("22:00") : TEXT("15:30"), Shot->What, *State()), 8);
					});
				});
			}
		}
		// The walks: each leg put at its first point with its feet on that floor (over the hall floor), walked by the walker's own keys
		// (TestMove) from point to point, a few seconds for each metre; PASS where it got to the last point on the floor it should be, or
		// (a hold) was kept from it on its own floor. Plan cm; the steering is looked at ten times a second.
		struct FGrLeg { const TCHAR* Name; double Feet0; int32 N; double Pts[6][2]; double Want; bool bHold; };
		constexpr double Yd = S47GrangePlan::Yard;
		// (round 3, 23 Nov: the plan's points for the hall 21 x 7.8 m, the front at plan X 2100, the axis at Y 390, the wing 6 x 3.6 m)
		static const FGrLeg WalkA[] = {
			{ TEXT("in at E1 from the lot, through the anteroom and the wicket door K1 to the hall"), Yd, 4, { { 2450, 390 }, { 2200, 390 }, { 2000, 390 }, { 1750, 390 } }, 0, false },
			{ TEXT("up S1 onto the stage"), 0, 3, { { 700, 180 }, { 380, 180 }, { 200, 180 } }, .9, false },
			{ TEXT("out the stage door E3 and down its stair to the land"), .9, 4, { { 200, 390 }, { -65, 390 }, { -65, 550 }, { -65, 820 } }, Yd, false },
			{ TEXT("held by the stage's front from the hall floor"), 0, 2, { { 700, 390 }, { 200, 390 } }, 0, true },
		};
		static const FGrLeg WalkB[] = {
			{ TEXT("round the back to the north yard and in at the fire exit E4"), Yd, 6, { { -65, 850 }, { 300, 1100 }, { 1350, 1100 }, { 1350, 1000 }, { 1350, 860 }, { 1350, 680 } }, 0, false },
			{ TEXT("the hall into the kitchen through K2, out the screen door E2 and down its steps"), 0, 5, { { 450, 150 }, { 450, -150 }, { 420, -280 }, { 420, -440 }, { 420, -680 } }, Yd, false },
			{ TEXT("held by the hall's north wall"), 0, 2, { { 800, 600 }, { 800, 950 } }, 0, true },
		};
		static const FGrLeg WalkC[] = {
			{ TEXT("up the ramp to E2, through the kitchen and D6 to the back room"), Yd, 6, { { -285, -430 }, { 300, -430 }, { 420, -430 }, { 420, -330 }, { 400, -280 }, { 200, -280 } }, 0, false },
			{ TEXT("up the back room's stair and through D5 onto the stage"), 0, 5, { { 75, -300 }, { 75, -180 }, { 75, -55 }, { 90, 60 }, { 150, 250 } }, .9, false },
			{ TEXT("held by the porch's cheek wall from the yard"), Yd, 2, { { 2170, 140 }, { 2170, 440 } }, Yd, true },
		};
		static const FGrLeg WalkD[] = {
			{ TEXT("the anteroom, the secretary's room through D1, the hall through D2"), 0, 4, { { 1980, 390 }, { 1980, 115 }, { 1760, 115 }, { 1560, 115 } }, 0, false },
			{ TEXT("the hall, the cloak room through D4, the anteroom through D3"), 0, 4, { { 1560, 665 }, { 1760, 665 }, { 1980, 665 }, { 1980, 390 } }, 0, false },
		};
		const auto Walk = [this, GrRoad, GrPlan, State, HallFloor, StandAt](const TCHAR* Title, TConstArrayView<FGrLeg> Legs)
		{
			if (!S47TownSites::ModelsUp().Contains(TEXT("grange")) || !FMath::IsFinite(HallFloor())) { Tell(false, FString::Printf(TEXT("%s: %s"), Title, *State())); return; }
			StandAt(GrRoad(Legs[0].Pts[0][0], Legs[0].Pts[0][1]), GrRoad(Legs[0].Pts[1][0], Legs[0].Pts[1][1]), 15, 16, [this, Title, Legs, GrRoad, GrPlan, HallFloor]
			{
				struct FRun { int32 Leg = 0, Pt = 0, Bad = 0; double T = 0, Limit = 0; FString Said; TFunction<void()> Tick; };
				const TSharedRef<FRun> Run = MakeShared<FRun>();
				const TWeakPtr<FRun> Weak = Run;
				Run->Tick = [this, Weak, Title, Legs, GrRoad, GrPlan, HallFloor]
				{
					const TSharedPtr<FRun> R = Weak.Pin();
					AS47Walker* P = M ? M->Player.Get() : nullptr;
					if (!R || !P) return;
					const auto World = [GrRoad](double Px, double Py) { const FVector Or = S47Legs::ORIGINS(TEXT("road")); const FVector2D Rd = GrRoad(Px, Py); return FVector2D(Or.X + Rd.X, Or.Z + Rd.Y); };
					if (R->Leg >= Legs.Num())
					{
						P->TestMove.Reset(); P->bTestRun = false;
						const FString Text = FString::Printf(TEXT("GRANGE-WALK %s: %s. %s"), Title, R->Bad ? TEXT("FAIL") : TEXT("PASS"), *R->Said);
						UE_LOG(LogS47TownDev, Display, TEXT("S47: %s"), *Text);
						Tell(R->Bad == 0, Text.Left(400), 14);
						return;
					}
					const FGrLeg& L = Legs[R->Leg];
					const FGrLeg* Lp = &L;   // (a static row: kept for the leg's end)
					const double Hall = HallFloor();
					if (R->Pt == 0)
					{
						const FVector2D From = World(L.Pts[0][0], L.Pts[0][1]), To = World(L.Pts[1][0], L.Pts[1][1]);
						P->FloorY = Hall + L.Feet0;
						P->Place(From.X, From.Y, S47TownDevLocal::YawToward(From, To));
						R->Pt = 1; R->T = 0; R->Limit = FVector2D::Distance(From, To) / 1.4 + 3;
					}
					const FVector2D To = World(L.Pts[R->Pt][0], L.Pts[R->Pt][1]);
					const double Dx = To.X - P->Pos.X, Dz = To.Y - P->Pos.Z, D = FMath::Sqrt(Dx * Dx + Dz * Dz);
					R->T += .1;
					if (D < .3 && R->Pt + 1 < L.N)
					{
						const FVector2D Next = World(L.Pts[R->Pt + 1][0], L.Pts[R->Pt + 1][1]);
						R->Limit = FVector2D::Distance(To, Next) / 1.4 + 3; R->T = 0; ++R->Pt;
					}
					else if (D < .3 || R->T > R->Limit)
					{
						// the leg ends: settled a moment, then where it got to and on which floor
						P->TestMove.Reset();
						After(.6, [this, R, Lp, World, GrPlan, HallFloor]
						{
							const FGrLeg& L = *Lp;
							AS47Walker* Pw = M ? M->Player.Get() : nullptr;
							if (!Pw) return;
							const FVector Ow = S47Legs::ORIGINS(TEXT("road"));
							const FVector2D Last = World(L.Pts[L.N - 1][0], L.Pts[L.N - 1][1]);
							const double Off = FVector2D::Distance(Last, FVector2D(Pw->Pos.X, Pw->Pos.Z)), Rel = Pw->FloorY - HallFloor();
							const FVector2D At = GrPlan(Pw->Pos.X - Ow.X, Pw->Pos.Z - Ow.Z);
							const bool bOk = L.bHold ? Off > .45 && FMath::Abs(Rel - L.Feet0) < .2 : Off < .5 && FMath::Abs(Rel - L.Want) < .2;
							R->Bad += bOk ? 0 : 1;
							R->Said += FString::Printf(TEXT("%s%s %s"), R->Said.IsEmpty() ? TEXT("") : TEXT("; "), bOk ? TEXT("PASS") : TEXT("FAIL"), L.Name);
							UE_LOG(LogS47TownDev, Display, TEXT("S47: grange walk: %s %s: at plan %.0f %.0f, floor %+.2f (%s %+.2f), %.2f m from its last point"),
								bOk ? TEXT("PASS") : TEXT("FAIL"), L.Name, At.X, At.Y, Rel, L.bHold ? TEXT("held, on") : TEXT("want"), L.bHold ? L.Feet0 : L.Want, Off);
							++R->Leg; R->Pt = 0;
							if (R->Tick) R->Tick();
						});
						return;
					}
					P->Yaw = FMath::Atan2(-Dx, -Dz); P->TestMove = FVector2D(0, -1); P->bTestRun = false;
					After(.1, [R] { if (R->Tick) R->Tick(); });
				};
				Run->Tick();
			});
		};
		E.AddFreeform(Grange, TEXT("Grange walk: in at the front, up S1, out the stage door"), TEXT("15:00, the walker itself: in at E1 and K1, up S1, out E3 and down its stair, held by the stage's front"), [Walk] { Walk(TEXT("front, S1, E3"), MakeArrayView(WalkA)); });
		E.AddFreeform(Grange, TEXT("Grange walk: round to the fire exit, the kitchen, out E2"), TEXT("15:00, the walker itself: round the back and in at E4, K2 into the kitchen and out E2, held by the north wall"), [Walk] { Walk(TEXT("E4, K2, E2"), MakeArrayView(WalkB)); });
		E.AddFreeform(Grange, TEXT("Grange walk: the ramp, the back room, D5 to the stage"), TEXT("15:00, the walker itself: up the ramp, through the kitchen and D6, up the back stair and D5, held by the porch's cheek wall"), [Walk] { Walk(TEXT("ramp, D6, D5"), MakeArrayView(WalkC)); });
		E.AddFreeform(Grange, TEXT("Grange walk: the front rooms' two loops"), TEXT("15:00, the walker itself: the anteroom, the secretary's room and the cloak room, in and out by both their doors"), [Walk] { Walk(TEXT("front rooms"), MakeArrayView(WalkD)); });
		// The eight hiding places (room_graph.json) at 22:00, in turn: put there on its floor (low where one crouches), looking toward the
		// hall (from the privy, out of its door), a picture of each; PASS where the walker stands within 0.35 m of it on its floor.
		E.AddFreeform(Grange, TEXT("Grange: each hiding place at night"), TEXT("22:00: H1 behind the curtain, H2 the stage's wing, H3 the flats, H4 the work table, H5 the cabinet, H6 the coats, H7 the tank, H8 the privy"), [this, GrRoad, GrPlan, State, HallFloor, StandAt, Pictured]
		{
			if (!S47TownSites::ModelsUp().Contains(TEXT("grange")) || !FMath::IsFinite(HallFloor())) { Tell(false, FString::Printf(TEXT("the hiding places: %s"), *State())); return; }
			StandAt(GrRoad(2450, 390), GrRoad(2100, 390), 22, 23, [this, GrRoad, GrPlan, HallFloor, Pictured]
			{
				struct FRun { int32 I = 0, Bad = 0; FString Said; TFunction<void()> Next; };
				const TSharedRef<FRun> Run = MakeShared<FRun>();
				const TWeakPtr<FRun> Weak = Run;
				Run->Next = [this, Weak, GrRoad, GrPlan, HallFloor, Pictured]
				{
					const TSharedPtr<FRun> R = Weak.Pin();
					AS47Walker* P = M ? M->Player.Get() : nullptr;
					const TConstArrayView<S47GrangePlan::FHide> Hides = S47GrangePlan::Hides();
					if (!R || !P) return;
					if (R->I >= Hides.Num())
					{
						P->SetCrouch(false);
						const FString Text = FString::Printf(TEXT("GRANGE-HIDES: %s. %s"), R->Bad ? TEXT("FAIL") : TEXT("PASS"), *R->Said);
						UE_LOG(LogS47TownDev, Display, TEXT("S47: %s"), *Text);
						Tell(R->Bad == 0, Text.Left(400), 14);
						return;
					}
					const S47GrangePlan::FHide& H = Hides[R->I];
					const FVector O = S47Legs::ORIGINS(TEXT("road"));
					const FVector2D Rd = GrRoad(H.X, H.Y), Look = FCString::Strcmp(H.Id, TEXT("H8")) == 0 ? GrRoad(-1000, 630) : GrRoad(900, 390);
					P->SetCrouch(FCString::Strcmp(H.How, TEXT("crouch")) == 0);
					P->FloorY = HallFloor() + H.Floor;
					P->Place(O.X + Rd.X, O.Z + Rd.Y, S47TownDevLocal::YawToward(Rd, Look));
					const S47GrangePlan::FHide* Hp = &H;   // (a static row)
					After(.8, [this, R, Hp, O, Rd, GrPlan, HallFloor, Pictured]
					{
						const S47GrangePlan::FHide& H = *Hp;
						AS47Walker* Pw = M ? M->Player.Get() : nullptr;
						if (!Pw) return;
						const double Off = FVector2D::Distance(FVector2D(O.X + Rd.X, O.Z + Rd.Y), FVector2D(Pw->Pos.X, Pw->Pos.Z)), Rel = Pw->FloorY - HallFloor();
						// (the privy stands past the pad's edge, on its bank down to the land as it lies: a yard hide is on the land, within half a metre of the yard's level)
						const bool bOk = Off < .35 && FMath::Abs(Rel - H.Floor) < (H.Floor <= S47GrangePlan::Yard ? .5 : .15);
						const FVector2D At = GrPlan(Pw->Pos.X - O.X, Pw->Pos.Z - O.Z);
						R->Bad += bOk ? 0 : 1;
						R->Said += FString::Printf(TEXT("%s%s %s"), R->Said.IsEmpty() ? TEXT("") : TEXT("; "), bOk ? TEXT("PASS") : TEXT("FAIL"), H.Id);
						UE_LOG(LogS47TownDev, Display, TEXT("S47: grange hide %s %s (%s, %s): at plan %.0f %.0f, %.2f m off, floor %+.2f (want %+.2f)"), bOk ? TEXT("PASS") : TEXT("FAIL"), H.Id, H.What, H.How, At.X, At.Y, Off, Rel, H.Floor);
						Pictured(*FString::Printf(TEXT("grange-hide-%s"), H.Id), .2f);
						++R->I;
						After(1.0, [R] { if (R->Next) R->Next(); });
					});
				};
				Run->Next();
			});
		});
	}
	// SCHOOL-F10-GROUP (SCHOOL-V2, round 3, d192): the Caliche school as its model, as "Grange hall (M4)" does for the hall. Plan
	// centimetres throughout (room_graph.json, school_plan.py, the critics' shots of school_shots.py): X east, Y north, the ground floor
	// at 0, the basement at -340, the yard at -60. The critic cameras by day and (the front, the portal, the east side, the corridor and the
	// basement corridor) at night, a picture each with -S47DevSweep=<dir> "-S47DevSweepGroup=School (M4)"; the walker itself through every
	// door, the stair S1 and the outside stair S2, also with the main entrance E1 and the main stair S1 shut (those walks never use
	// them: in by E2, E3 or S2 and round by the corridor and the rooms' other doors, SCHOOL-V2's two ways out of every room), and at each
	// hiding place at night. A PASS or FAIL line each ("S47: school walk:", "S47: school hide", SCHOOL-WALK, SCHOOL-HIDES).
	{
		const TCHAR* const School = TEXT("School (M4)");
		// A plan point (cm) in the road's metres (the model turned a quarter on the site: plan Y is the site's x, plan X its z), and back.
		// Resolve at execution, never while the menu is being populated. Recheck after Go and every delayed step.
		const auto ScSite = [this](bool bArrived) -> const S47TownSites::FSite*
		{
			const auto* Fm = Session();
			const auto* Web = M ? M->Web.Get() : nullptr;
			const auto* Site = IsValid(Web) && Fm && Fm->TownSites && Fm->TownSites->Built()
				&& (!bArrived || Web->Area() == TEXT("diner")) ? S47TownSites::Find(TEXT("school"), Web) : nullptr;
			if (!Site) Tell(false, TEXT("No active school plan in this area"));
			return Site;
		};
		const auto ScRoad = [](const S47TownSites::FSite& S, double Px, double Py)
		{
			return S47TownSites::ToRoad(S, S.ModelX + (Py - 1200) * .01, S.ModelZ + (Px - 1400) * .01);
		};
		const auto ScPlan = [](const S47TownSites::FSite& S, double RoadX, double RoadZ)
		{
			const FVector2D Local = FVector2D(RoadX - S.X, RoadZ - S.Z).GetRotated(-S.Yaw);
			return FVector2D((Local.Y - S.ModelZ) * 100 + 1400, (Local.X - S.ModelX) * 100 + 1200);
		};
		// Keep just the frame as a guard. No pointer into SitePlan survives a timer.
		const auto ScGuard = [this, ScSite](const S47TownSites::FSite& Start)
		{
			return [this, ScSite, X = Start.X, Z = Start.Z, YawDeg = Start.Yaw, Mx = Start.ModelX, Mz = Start.ModelZ]() -> const S47TownSites::FSite*
			{
				const auto* Now = ScSite(true);
				if (Now && (Now->X != X || Now->Z != Z || Now->Yaw != YawDeg || Now->ModelX != Mx || Now->ModelZ != Mz))
				{ Tell(false, TEXT("School plan changed during this check")); return nullptr; }
				return Now;
			};
		};
		const auto ScState = []() -> FString
		{
			return S47TownSites::ModelsUp().Contains(TEXT("school")) ? FString(TEXT("the model stands")) : FString(TEXT("the school's model is not standing: the grey boxes stand"));
		};
		// The ground floor's height in the world: the first of the walker's floors in the corridor (the stairs' rectangles lie further
		// north); NaN while the model is not seated
		const auto ScFloor = [ScRoad](const S47TownSites::FSite& S)
		{
			const FVector O = S47Legs::ORIGINS(TEXT("road"));
			const FVector2D H = ScRoad(S, 1400, 600);
			return AS47Props::FloorAt(O.X + H.X, O.Z + H.Y, 1e9);
		};
		constexpr double G = 0, Yd = -.6, B = -3.4;
		// The critic cameras (school_shots.SHOTS, the ones a standing player can have): eye and target in plan cm, Z over the ground floor
		// (a standing eye outside is 100, over a floor 160); FloorRel the floor under an inside eye.
		struct FScShot { const TCHAR* Id; double EX, EY, EZ, AX, AY, AZ; bool bInside; double FloorRel; bool bNight; const TCHAR* What; };
		static const FScShot Shots[] = {
			{ TEXT("r1_front"), 3300, -1500, 100, 900, 0, 230, false, 0, true, TEXT("front three-quarter from the highway: wing length, parapet, portal, window bands, flagpole") },
			{ TEXT("r2_class1_window"), -650, 1200, 100, 0, 1200, 250, false, 0, false, TEXT("class 1's window band head-on from the west yard") },
			{ TEXT("r3_east_E3"), 3900, 1500, 100, 2800, 2150, 260, false, 0, true, TEXT("the east side: E3's canopy, deck and steps, S2 beyond") },
			{ TEXT("r4_plaza"), -1700, -2600, 100, 1400, 300, 200, false, 0, false, TEXT("wide front-left over the plaza: entrance, apron, west facade") },
			{ TEXT("r5_portal"), 1400, -1400, 100, 1400, 0, 330, false, 0, true, TEXT("the portal head-on: letters, lamp over E1, transom") },
			{ TEXT("in_corridor_E1"), 1400, 80, 160, 1400, 1700, 140, true, 0, true, TEXT("the corridor from the front door: frames and tubes") },
			{ TEXT("in_class1_K3"), 1150, 1100, 160, 100, 1250, 150, true, 0, false, TEXT("class 1 from K3: the window band inside, the bookcase screen") },
			{ TEXT("in_stair_top"), 1450, 1880, 160, 1350, 2350, -120, true, 0, false, TEXT("S1 from its top landing: the well, the rail, the flights") },
			{ TEXT("in_basement_corr"), 1400, 1250, -180, 1400, 1850, -200, true, B, true, TEXT("the basement corridor: frames and strip lights") },
			{ TEXT("in_class1_desks"), 330, 1540, 160, 420, 900, 40, true, 0, false, TEXT("class 1 from D3: desks and chairs, the window wall") },
			{ TEXT("in_class1_closet"), 760, 1120, 160, 1160, 860, 90, true, 0, false, TEXT("class 1 from between the bookcases: the closet (H), the coat rail, D2") },
		};
		for (const FScShot& Sh : Shots)
		{
			const FScShot* Shot = &Sh;
			for (const bool bNight : { false, true })
			{
				if (bNight && !Shot->bNight) continue;
				E.AddFreeform(School, FString::Printf(TEXT("School: %s %s"), Shot->Id, bNight ? TEXT("at night") : TEXT("by day")),
					FString::Printf(TEXT("%s, %s"), bNight ? TEXT("22:00") : TEXT("15:30"), Shot->What), [this, Shot, bNight, ScSite, ScGuard, ScRoad, ScFloor, ScState, Pictured]
				{
					const auto* Start = ScSite(false);
					if (!Start) return;
					const FVector2D Eye = ScRoad(*Start, Shot->EX, Shot->EY), Look = ScRoad(*Start, Shot->AX, Shot->AY);
					const auto AtShot = ScGuard(*Start);
					const double Yaw = S47TownDevLocal::YawToward(Eye, Look), Pitch = FMath::Atan2((Shot->AZ - Shot->EZ) * .01, FVector2D::Distance(Eye, Look));
					const double Hour = bNight ? 22 : 15.5;
					const FVector Origin = S47Legs::ORIGINS(TEXT("diner"));
					FStage Stage; Stage.Area = TEXT("diner"); Stage.From = Hour; Stage.To = Hour + 1;
					Stage.Where = [Eye, Origin] { return FVector2D(Origin.X + Eye.X, Origin.Z + Eye.Y); };
					Stage.Yaw = Yaw; Stage.Pitch = Pitch;
					Go(Stage, [this, Shot, bNight, Eye, Origin, Yaw, Pitch, AtShot, ScFloor, ScState, Pictured]
					{
						if (!AtShot()) return;
						UE_LOG(LogS47TownDev, Display, TEXT("S47: school camera %s road=%.6f,%.6f"), Shot->Id, Eye.X, Eye.Y);
						// Inside: put down on the model's own floor once the school is seated (a moment after arriving), not on the land under it.
						const auto Shoot = [this, Shot, bNight, ScState, Pictured]
						{
							Pictured(*FString::Printf(TEXT("school-%s-%s"), Shot->Id, bNight ? TEXT("night") : TEXT("day")), 2.5f);
							Tell(true, FString::Printf(TEXT("School %s, %s: %s. %s"), Shot->Id, bNight ? TEXT("22:00") : TEXT("15:30"), Shot->What, *ScState()), 8);
						};
						if (!Shot->bInside) { Shoot(); return; }
						After(1.2, [this, Shot, Eye, Origin, Yaw, Pitch, AtShot, ScFloor, Shoot]
						{
							AS47Walker* P = M ? M->Player.Get() : nullptr;
							const auto* Here = AtShot();
							if (!Here) return;
							const double Ground = ScFloor(*Here);
							if (!P || !FMath::IsFinite(Ground)) { Tell(false, TEXT("School observer or floor unavailable")); return; }
							{
								const double F = AS47Props::FloorAt(Origin.X + Eye.X, Origin.Z + Eye.Y, Ground + Shot->FloorRel + .5);
								if (!FMath::IsFinite(F)) { Tell(false, TEXT("Missing school shot floor")); return; }
								P->FloorY = F; P->Place(Origin.X + Eye.X, Origin.Z + Eye.Y, Yaw); P->Pitch = Pitch;
							}
							Shoot();
						});
					});
				});
			}
		}
		// The walks: each leg put at its first point with its feet on that floor (metres over the ground floor), walked by the walker's own
		// keys (TestMove) from point to point; PASS where it got to the last point on the floor it should be on, or (a hold) was kept from
		// it on its own floor. Plan cm; the steering is looked at ten times a second. (The stairs' points are -S47SchoolWalkTest's.)
		static const FScLeg WalkFront[] = {
			{ TEXT("in at E1 from the yard and up the corridor"), Yd, 4, { { 1560, -450 }, { 1400, -150 }, { 1400, 120 }, { 1400, 1100 } }, G, false },
			{ TEXT("down S1: top landing, the upper flight, the mid landing, the lower flight, S1b"), G, 8, { { 1400, 1700 }, { 1400, 1890 }, { 1285, 1890 }, { 1285, 2300 }, { 1500, 2300 }, { 1500, 1900 }, { 1400, 1890 }, { 1400, 1700 } }, B, false },
			{ TEXT("up S1 again to the corridor"), B, 8, { { 1400, 1700 }, { 1400, 1890 }, { 1500, 1900 }, { 1500, 2300 }, { 1285, 2300 }, { 1285, 1890 }, { 1400, 1890 }, { 1400, 1700 } }, G, false },
			{ TEXT("held by the rail over the stair well"), G, 2, { { 1400, 1890 }, { 1500, 2080 } }, G, true },
			{ TEXT("out through E1 to the yard"), G, 4, { { 1400, 1700 }, { 1400, 120 }, { 1400, -150 }, { 1560, -450 } }, Yd, false },
		};
		static const FScLeg WalkWest[] = {
			{ TEXT("E1 and S1 shut: in from the west yard through E2 into class 3"), Yd, 3, { { -320, 2100 }, { -90, 2100 }, { 150, 2100 } }, G, false },
			{ TEXT("class 3 through K4, the corridor, K3 into class 1"), G, 5, { { 150, 2100 }, { 1000, 1700 }, { 1400, 1700 }, { 1400, 1100 }, { 1000, 1100 } }, G, false },
			{ TEXT("class 1 through D3 to class 3"), G, 3, { { 1000, 1100 }, { 300, 1400 }, { 300, 1750 } }, G, false },
			{ TEXT("class 3 out through E2 to the west yard"), G, 4, { { 300, 1750 }, { 150, 2100 }, { -90, 2100 }, { -320, 2100 } }, Yd, false },
		};
		static const FScLeg WalkEast[] = {
			{ TEXT("E1 and S1 shut: in at E3 up its steps into class 4"), Yd, 3, { { 2880, 1820 }, { 2880, 2090 }, { 2600, 2100 } }, G, false },
			{ TEXT("class 4 through D4 to class 2, K7 to the corridor"), G, 5, { { 2600, 2100 }, { 2400, 1700 }, { 2400, 1450 }, { 1800, 1100 }, { 1400, 1100 } }, G, false },
			{ TEXT("the corridor through K8 into class 4"), G, 3, { { 1400, 1100 }, { 1400, 1700 }, { 1800, 1700 } }, G, false },
			{ TEXT("class 4 out through E3 and down its steps"), G, 4, { { 1800, 1700 }, { 2600, 2100 }, { 2880, 2090 }, { 2880, 1820 } }, Yd, false },
			{ TEXT("held by E3's deck rail"), G, 2, { { 2880, 2090 }, { 3100, 2090 } }, G, true },
		};
		static const FScLeg WalkRooms[] = {
			{ TEXT("E1 and S1 shut: the corridor, the office through K1, D1 to the staff room, D2 to class 1, K3"), G, 8, { { 1400, 200 }, { 1000, 200 }, { 300, 250 }, { 300, 550 }, { 800, 700 }, { 800, 950 }, { 1000, 1100 }, { 1400, 1100 } }, G, false },
			{ TEXT("the toilets through K5 and K6, one at a time"), G, 6, { { 1400, 200 }, { 2000, 200 }, { 1400, 200 }, { 1400, 600 }, { 2000, 600 }, { 1400, 600 } }, G, false },
			{ TEXT("held by the wall between the toilets"), G, 2, { { 2000, 300 }, { 2000, 520 } }, G, true },
		};
		static const FScLeg WalkBasement[] = {
			{ TEXT("S1 shut: down S2 from the yard behind the school"), Yd, 2, { { 2900, 2690 }, { 2900, 2100 } }, B, false },
			{ TEXT("in at E4, the archive, D6 to the workshop, K11 to the basement corridor"), B, 6, { { 2900, 2100 }, { 2600, 2100 }, { 2400, 1700 }, { 2400, 1450 }, { 1800, 1400 }, { 1400, 1400 } }, B, false },
			{ TEXT("the storage through K9, D5 to the boiler room, K10 back"), B, 6, { { 1400, 1400 }, { 1000, 1400 }, { 300, 1450 }, { 300, 1750 }, { 1000, 1700 }, { 1400, 1700 } }, B, false },
			{ TEXT("held by the basement's south wall"), B, 2, { { 1400, 1400 }, { 1400, 1000 } }, B, true },
			{ TEXT("the archive through K12, out E4 and up S2 to the yard"), B, 5, { { 1400, 1700 }, { 1800, 1700 }, { 2600, 2100 }, { 2900, 2100 }, { 2900, 2690 } }, Yd, false },
		};
		static const FScLeg WalkOutside[] = {
			{ TEXT("the way round: west yard, behind the school, the east yard"), Yd, 3, { { -320, 2100 }, { -300, 2600 }, { 2900, 2690 } }, Yd, false },
			{ TEXT("held by the rail of a light well"), Yd, 2, { { -320, 1800 }, { -40, 1800 } }, Yd, true },
		};
		static const FScLeg WalkBothShut[] = {
			{ TEXT("E1 and S1 both shut: in at E2 through class 3 and K4 to the ground corridor"), Yd, 5, { { -320, 2100 }, { -90, 2100 }, { 150, 2100 }, { 1000, 1700 }, { 1400, 1700 } }, G, false },
			{ TEXT("ground corridor through K8 and class 4 out E3 to the east yard"), G, 5, { { 1400, 1700 }, { 1800, 1700 }, { 2600, 2100 }, { 2880, 2090 }, { 2880, 1820 } }, Yd, false },
			{ TEXT("down S2 and in E4 through the archive and K12 to the basement corridor"), Yd, 5, { { 2900, 2690 }, { 2900, 2100 }, { 2600, 2100 }, { 1800, 1700 }, { 1400, 1700 } }, B, false },
			{ TEXT("basement corridor through K12 and the archive out E4 and up S2 to the yard"), B, 5, { { 1400, 1700 }, { 1800, 1700 }, { 2600, 2100 }, { 2900, 2100 }, { 2900, 2690 } }, Yd, false },
		};
		const auto Walk = [this, ScSite, ScGuard, ScRoad, ScPlan, ScState, ScFloor, StandAt](const TCHAR* Title, TConstArrayView<FScLeg> Legs)
		{
			if (!S47TownSites::ModelsUp().Contains(TEXT("school"))) { Tell(false, FString::Printf(TEXT("%s: %s"), Title, *ScState())); return; }
			const auto* Start = ScSite(false);
			if (!Start) return;
			const auto CurrentSite = ScGuard(*Start);
			StandAt(ScRoad(*Start, Legs[0].Pts[0][0], Legs[0].Pts[0][1]), ScRoad(*Start, Legs[0].Pts[1][0], Legs[0].Pts[1][1]), 15, 16, [this, Title, Legs, CurrentSite, ScRoad, ScPlan, ScFloor, ScState]
			{
				struct FRun { int32 Leg = 0, Pt = 0, Bad = 0; double T = 0, Limit = 0; FString Said; TFunction<void()> Tick; };
				const TSharedRef<FRun> Run = MakeShared<FRun>();
				const TWeakPtr<FRun> Weak = Run;
				Run->Tick = [this, Weak, Title, Legs, CurrentSite, ScRoad, ScPlan, ScFloor, ScState]
				{
					const TSharedPtr<FRun> R = Weak.Pin();
					AS47Walker* P = M ? M->Player.Get() : nullptr;
					if (!R || !P) { Tell(false, TEXT("Missing school observer")); return; }
					const auto* Here = CurrentSite();
					if (!Here) { P->TestMove.Reset(); P->bTestRun = false; P->SetCrouch(false); return; }
					const auto World = [ScRoad](const S47TownSites::FSite& S, double Px, double Py) { const FVector Or = S47Legs::ORIGINS(TEXT("road")); const FVector2D Rd = ScRoad(S, Px, Py); return FVector2D(Or.X + Rd.X, Or.Z + Rd.Y); };
					const double Ground = ScFloor(*Here);
					if (!FMath::IsFinite(Ground))
					{
						// (the school is not seated under the walker yet: wait for it, a quarter minute at most)
						R->T += .1;
						if (R->T > 15) { P->TestMove.Reset(); P->bTestRun = false; Tell(false, FString::Printf(TEXT("%s: the school's floors are not laid (%s)"), Title, *ScState())); return; }
						After(.1, [R] { if (R->Tick) R->Tick(); });
						return;
					}
					if (R->Leg >= Legs.Num())
					{
						P->TestMove.Reset(); P->bTestRun = false;
						const FString Text = FString::Printf(TEXT("SCHOOL-WALK %s: %s. %s"), Title, R->Bad ? TEXT("FAIL") : TEXT("PASS"), *R->Said);
						UE_LOG(LogS47TownDev, Display, TEXT("S47: %s"), *Text);
						Tell(R->Bad == 0, Text.Left(400), 14);
						return;
					}
					const FScLeg& L = Legs[R->Leg];
					const FScLeg* Lp = &L;   // (a static row: kept for the leg's end)
					if (R->Pt == 0)
					{
						const FVector2D From = World(*Here, L.Pts[0][0], L.Pts[0][1]), To = World(*Here, L.Pts[1][0], L.Pts[1][1]);
						P->FloorY = Ground + L.Feet0;
						P->Place(From.X, From.Y, S47TownDevLocal::YawToward(From, To));
						R->Pt = 1; R->T = 0; R->Limit = FVector2D::Distance(From, To) / 1.4 + 3;
					}
					const FVector2D To = World(*Here, L.Pts[R->Pt][0], L.Pts[R->Pt][1]);
					const double Dx = To.X - P->Pos.X, Dz = To.Y - P->Pos.Z, D = FMath::Sqrt(Dx * Dx + Dz * Dz);
					R->T += .1;
					if (D < .3 && R->Pt + 1 < L.N)
					{
						const FVector2D Next = World(*Here, L.Pts[R->Pt + 1][0], L.Pts[R->Pt + 1][1]);
						R->Limit = FVector2D::Distance(To, Next) / 1.4 + 3; R->T = 0; ++R->Pt;
					}
					else if (D < .3 || R->T > R->Limit)
					{
						// the leg ends: settled a moment, then where it got to and on which floor
						P->TestMove.Reset();
						After(.6, [this, R, Lp, World, CurrentSite, ScPlan, ScFloor]
						{
							const FScLeg& L = *Lp;
							AS47Walker* Pw = M ? M->Player.Get() : nullptr;
							if (!Pw) { Tell(false, TEXT("Missing school observer")); return; }
							const auto* EndSite = CurrentSite();
							if (!EndSite) return;
							const FVector Ow = S47Legs::ORIGINS(TEXT("road"));
							const FVector2D Last = World(*EndSite, L.Pts[L.N - 1][0], L.Pts[L.N - 1][1]);
							const double Off = FVector2D::Distance(Last, FVector2D(Pw->Pos.X, Pw->Pos.Z)), Rel = Pw->FloorY - ScFloor(*EndSite);
							const FVector2D At = ScPlan(*EndSite, Pw->Pos.X - Ow.X, Pw->Pos.Z - Ow.Z);
							const bool bOk = L.bHold ? Off > .45 && FMath::Abs(Rel - L.Feet0) < .2 : Off < .5 && FMath::Abs(Rel - L.Want) < .2;
							R->Bad += bOk ? 0 : 1;
							R->Said += FString::Printf(TEXT("%s%s %s"), R->Said.IsEmpty() ? TEXT("") : TEXT("; "), bOk ? TEXT("PASS") : TEXT("FAIL"), L.Name);
							UE_LOG(LogS47TownDev, Display, TEXT("S47: school walk: %s %s: at plan %.0f %.0f, floor %+.2f (%s %+.2f), %.2f m from its last point"),
								bOk ? TEXT("PASS") : TEXT("FAIL"), L.Name, At.X, At.Y, Rel, L.bHold ? TEXT("held, on") : TEXT("want"), L.bHold ? L.Feet0 : L.Want, Off);
							++R->Leg; R->Pt = 0; R->T = 0;
							if (R->Tick) R->Tick();
						});
						return;
					}
					P->Yaw = FMath::Atan2(-Dx, -Dz); P->TestMove = FVector2D(0, -1); P->bTestRun = false;
					After(.1, [R] { if (R->Tick) R->Tick(); });
				};
				Run->Tick();
			});
		};
		E.AddFreeform(School, TEXT("School walk: the front door, S1 down and up, the stair well's rail"), TEXT("15:00, the walker itself: in at E1, the corridor, S1 to the basement corridor and back, held by the well's rail, out again"), [Walk] { Walk(TEXT("E1, S1"), MakeArrayView(WalkFront)); });
		E.AddFreeform(School, TEXT("School walk: E1 and S1 shut, the west wing"), TEXT("15:00, the walker itself: in at E2, class 3, K4, the corridor, K3, class 1, D3 and out E2 again"), [Walk] { Walk(TEXT("west wing, E1 and S1 shut"), MakeArrayView(WalkWest)); });
		E.AddFreeform(School, TEXT("School walk: E1 and S1 shut, the east wing"), TEXT("15:00, the walker itself: in at E3, class 4, D4, class 2, K7, the corridor, K8 and out E3 again, held by the deck's rail"), [Walk] { Walk(TEXT("east wing, E1 and S1 shut"), MakeArrayView(WalkEast)); });
		E.AddFreeform(School, TEXT("School walk: E1 and S1 shut, the office, the staff room and the toilets"), TEXT("15:00, the walker itself: K1, D1, D2 and K3 through the office, the staff room and class 1; K5 and K6; held by the toilets' wall"), [Walk] { Walk(TEXT("office, staff room, toilets"), MakeArrayView(WalkRooms)); });
		E.AddFreeform(School, TEXT("School walk: S1 shut, the basement by S2 and E4"), TEXT("15:00, the walker itself: down S2, in at E4, the archive, D6, the workshop, K11, K9, D5, K10, K12 and up S2 again, held by the south wall"), [Walk] { Walk(TEXT("basement by S2, S1 shut"), MakeArrayView(WalkBasement)); });
		E.AddFreeform(School, TEXT("School walk: the way round outside"), TEXT("15:00, the walker itself: the west yard, behind the school and the east yard (the outside way round), held by a light well's rail"), [Walk] { Walk(TEXT("outside way round"), MakeArrayView(WalkOutside)); });
		E.AddFreeform(School, TEXT("School walk: E1 and S1 both shut"),
			TEXT("15:00, deterministic route audit (all 14 rooms reach the yard in both directions with E1 and S1 shut, and wing rooms with their corridor door also blocked) plus the walker itself across both floors via E2, E3, E4 and S2"),
			[this, Walk]
			{
				FString Audit;
				if (!SchoolShutAudit(WalkWest, WalkEast, WalkRooms, WalkBasement, WalkBothShut, Audit))
				{
					const FString Text = FString::Printf(TEXT("SCHOOL-WALK E1 and S1 both shut: FAIL. %s"), *Audit);
					UE_LOG(LogS47TownDev, Warning, TEXT("S47: %s"), *Text);
					Tell(false, Text.Left(400), 14);
					return;
				}
				UE_LOG(LogS47TownDev, Display, TEXT("S47: school route audit (E1 and S1 both shut): PASS. %s"), *Audit);
				Walk(TEXT("E1 and S1 both shut"), MakeArrayView(WalkBothShut));
			});
		// The hiding places (the plan's H marks: the bookcase screens, the closets and teachers' kneeholes in the classrooms, the staff
		// room's nook and the basement's shelves and boiler) at 22:00, in turn: put there on their floor (low where one crouches), looking
		// toward the corridor, a picture of each; PASS where the walker stands within 0.35 m of it on its floor.
		struct FScHide { const TCHAR* Id; const TCHAR* Room; double X, Y, Floor; const TCHAR* How; const TCHAR* What; };
		static const FScHide Hides[] = {
			{ TEXT("H1"), TEXT("class 1"), 775, 1150, G, TEXT("stand"), TEXT("between the staggered bookcases") },
			{ TEXT("H2"), TEXT("class 1"), 870, 1495, G, TEXT("crouch"), TEXT("under the teacher's desk") },
			{ TEXT("H3"), TEXT("class 1"), 1156, 870, G, TEXT("stand"), TEXT("in the coat closet") },
			{ TEXT("H4"), TEXT("class 2"), 2025, 1150, G, TEXT("stand"), TEXT("between the staggered bookcases") },
			{ TEXT("H5"), TEXT("class 2"), 1930, 1495, G, TEXT("crouch"), TEXT("under the teacher's desk") },
			{ TEXT("H6"), TEXT("class 2"), 1644, 870, G, TEXT("stand"), TEXT("in the coat closet") },
			{ TEXT("H7"), TEXT("class 3"), 280, 2050, G, TEXT("stand"), TEXT("between the bookcases by E2") },
			{ TEXT("H8"), TEXT("class 3"), 1045, 2220, G, TEXT("crouch"), TEXT("under the teacher's desk") },
			{ TEXT("H9"), TEXT("class 4"), 2520, 2050, G, TEXT("stand"), TEXT("between the bookcases by E3") },
			{ TEXT("H10"), TEXT("class 4"), 1755, 2220, G, TEXT("crouch"), TEXT("under the teacher's desk") },
			{ TEXT("H11"), TEXT("staff room"), 1040, 700, G, TEXT("stand"), TEXT("the cloak nook behind the lockers") },
			{ TEXT("H12"), TEXT("storage"), 740, 1390, B, TEXT("stand"), TEXT("between the two shelf rows") },
			{ TEXT("H13"), TEXT("boiler room"), 90, 2300, B, TEXT("stand"), TEXT("the gap behind the boiler") },
			{ TEXT("H14"), TEXT("workshop"), 2120, 1520, B, TEXT("stand"), TEXT("behind the free shelf") },
			{ TEXT("H15"), TEXT("archive"), 2100, 2050, B, TEXT("stand"), TEXT("between the staggered document shelves") },
		};
		E.AddFreeform(School, TEXT("School: each hiding place at night"), TEXT("22:00: H1-H3 class 1, H4-H6 class 2, H7-H8 class 3, H9-H10 class 4, H11 the staff room's nook, H12 the storage, H13 the boiler, H14 the workshop, H15 the archive"), [this, ScSite, ScGuard, ScRoad, ScPlan, ScState, ScFloor, StandAt, Pictured]
		{
			if (!S47TownSites::ModelsUp().Contains(TEXT("school"))) { Tell(false, FString::Printf(TEXT("the hiding places: %s"), *ScState())); return; }
			const auto* Start = ScSite(false);
			if (!Start) return;
			const auto CurrentSite = ScGuard(*Start);
			StandAt(ScRoad(*Start, 1560, -450), ScRoad(*Start, 1400, 0), 22, 23, [this, CurrentSite, ScRoad, ScPlan, ScState, ScFloor, Pictured]
			{
				struct FRun { int32 I = 0, Bad = 0, Waited = 0; FString Said; TFunction<void()> Next; };
				const TSharedRef<FRun> Run = MakeShared<FRun>();
				const TWeakPtr<FRun> Weak = Run;
				Run->Next = [this, Weak, CurrentSite, ScRoad, ScPlan, ScState, ScFloor, Pictured]
				{
					const TSharedPtr<FRun> R = Weak.Pin();
					AS47Walker* P = M ? M->Player.Get() : nullptr;
					if (!R || !P) { Tell(false, TEXT("Missing school observer")); return; }
					const auto* Here = CurrentSite();
					if (!Here) { P->TestMove.Reset(); P->bTestRun = false; P->SetCrouch(false); return; }
					const double Ground = ScFloor(*Here);
					if (!FMath::IsFinite(Ground))
					{
						// (not seated under the walker yet: wait for it, a quarter minute at most)
						if (++R->Waited > 150) { Tell(false, FString::Printf(TEXT("the hiding places: the school's floors are not laid (%s)"), *ScState())); return; }
						After(.1, [R] { if (R->Next) R->Next(); });
						return;
					}
					if (R->I >= UE_ARRAY_COUNT(Hides))
					{
						P->SetCrouch(false);
						const FString Text = FString::Printf(TEXT("SCHOOL-HIDES: %s. %s"), R->Bad ? TEXT("FAIL") : TEXT("PASS"), *R->Said);
						UE_LOG(LogS47TownDev, Display, TEXT("S47: %s"), *Text);
						Tell(R->Bad == 0, Text.Left(400), 14);
						return;
					}
					const FScHide& H = Hides[R->I];
					const FVector O = S47Legs::ORIGINS(TEXT("road"));
					const FVector2D Rd = ScRoad(*Here, H.X, H.Y), Look = ScRoad(*Here, 1400, H.Y);
					P->SetCrouch(FCString::Strcmp(H.How, TEXT("crouch")) == 0);
					P->FloorY = Ground + H.Floor;
					P->Place(O.X + Rd.X, O.Z + Rd.Y, S47TownDevLocal::YawToward(Rd, Look));
					const FScHide* Hp = &H;   // (a static row)
					After(.8, [this, R, Hp, O, Rd, CurrentSite, ScPlan, ScFloor, Pictured]
					{
						const FScHide& H = *Hp;
						AS47Walker* Pw = M ? M->Player.Get() : nullptr;
						if (!Pw) { Tell(false, TEXT("Missing school observer")); return; }
						const auto* EndSite = CurrentSite();
						if (!EndSite) { Pw->SetCrouch(false); return; }
						const double Off = FVector2D::Distance(FVector2D(O.X + Rd.X, O.Z + Rd.Y), FVector2D(Pw->Pos.X, Pw->Pos.Z)), Rel = Pw->FloorY - ScFloor(*EndSite);
						const bool bOk = Off < .35 && FMath::Abs(Rel - H.Floor) < .15;
						const FVector2D At = ScPlan(*EndSite, Pw->Pos.X - O.X, Pw->Pos.Z - O.Z);
						R->Bad += bOk ? 0 : 1;
						R->Said += FString::Printf(TEXT("%s%s %s"), R->Said.IsEmpty() ? TEXT("") : TEXT("; "), bOk ? TEXT("PASS") : TEXT("FAIL"), H.Id);
						UE_LOG(LogS47TownDev, Display, TEXT("S47: school hide %s %s (%s, %s, %s): at plan %.0f %.0f, %.2f m off, floor %+.2f (want %+.2f)"), bOk ? TEXT("PASS") : TEXT("FAIL"), H.Id, H.Room, H.What, H.How, At.X, At.Y, Off, Rel, H.Floor);
						Pictured(*FString::Printf(TEXT("school-hide-%s"), H.Id), .2f);
						++R->I;
						After(1.0, [R] { if (R->Next) R->Next(); });
					});
				};
				Run->Next();
			});
		});
	}
	E.AddFreeform(Group, TEXT("Temp boxes: the town on the survey sheet"), TEXT("stands in the middle of Caliche and opens the map close in: the three boxes in ink with their names"), [this, StandAt, Pictured]
	{
		StandAt(FVector2D(0, 2090), FVector2D(0, 2200), 10, 16, [this, Pictured]
		{
			S47FieldMap::DevScale(1.25);
			if (M && M->UI) { M->UI->Close(true); M->UI->NotebookAt(TEXT("map")); }
			if (M && M->Flow) M->Flow->OpenNotebook();
			Pictured(TEXT("townmap"));
			Tell(true, TEXT("The survey sheet over Caliche: Trailer Park, School and Grange Hall, each (temp)."), 6);
		});
	});
	E.AddFreeform(Group, TEXT("Temp boxes: do they hold the walker and the truck?"), TEXT("inside each active town box (walls, footprints and dressed pieces): a collider in the walker's list and a box in the truck's"), [this]
	{
		FS47FreeformSession* F = Session();
		FS47TownSites* T = F ? F->TownSites.Get() : nullptr;
		if (!F || !T || !T->Built() || !M || !M->Web || !M->World) { Tell(false, TEXT("Freeform only")); return; }
		IS47DriveArea* Drive = M->World->LegArea(TEXT("road"));
		TArray<FBox2D> WalkBoxes, DriveBoxes;
		T->ExpectedCollisionBoxes(WalkBoxes, DriveBoxes);
		int32 Walk = 0, Truck = 0;
		const TArray<FS47Rect>& Colliders = M->Web->CollidersMutable(TEXT("road"));
		for (const FBox2D& B : WalkBoxes)
		{
			const FVector2D C = B.GetCenter();
			Walk += Colliders.ContainsByPredicate([&C](const FS47Rect& R) { return R.bEnabled && C.X >= R.MinX && C.X <= R.MaxX && C.Y >= R.MinZ && C.Y <= R.MaxZ; }) ? 1 : 0;
		}
		for (const FBox2D& B : DriveBoxes)
		{
			const FVector2D C = B.GetCenter();
			Truck += Drive && Drive->Obstacles.ContainsByPredicate([&C](const FS47Obstacle& O) { return !O.bCircle && C.X >= O.MinX && C.X <= O.MaxX && C.Y >= O.MinZ && C.Y <= O.MaxZ; }) ? 1 : 0;
		}
		const int32 AllWalk = WalkBoxes.Num(), AllDrive = DriveBoxes.Num();
		const bool bOk = AllWalk > 0 && AllDrive > 0 && Walk == AllWalk && Truck == AllDrive;
		UE_LOG(LogS47TownDev, Display, TEXT("S47: temp boxes hold: walker %d of %d, truck %d of %d"), Walk, AllWalk, Truck, AllDrive);
		Tell(bOk, FString::Printf(TEXT("Walker held at %d of %d boxes, the truck at %d of %d"), Walk, AllWalk, Truck, AllDrive), 7);
	});
	// ---- the counters ----
	const auto Counter = [this, StandAt, Pictured](const FVector2D& Road, const FVector2D& Look, double Hour, TFunction<void(FS47TownUse&)> Open)
	{
		StandAt(Road, Look, Hour, Hour + 1, [this, Open, Pictured]
		{
			FS47FreeformSession* F = Session();
			if (!F || !F->TownUse) { Tell(false, TEXT("Freeform only")); return; }
			Open(*F->TownUse);
			Pictured(TEXT("counter"), 1.5f);
			bLastOk = true; LastText = TEXT("a counter in Caliche");
		});
	};
	// Road-local: the station's lobby x 20 to 27.3, z 2030.3 to 2032.9; the Feed & Seed's room x -31 to -15; the souvenir shop x 20.5 to 29.5.
	E.AddFreeform(Group, TEXT("1420 AM: the lobby board (tips, parts, Earl's notes)"), TEXT("noon, in the lobby, facing the cork board"), [this, Counter]
	{
		FVector Stand, Face;
		const auto OpenBoard = [](FS47TownUse& T) { T.OpenRadio(false); };
		if (S47TownRemodel::Point(TEXT("radio"), TEXT("radio_board"), Stand, &Face))
		{
			const FVector Origin = S47Legs::ORIGINS(TEXT("diner"));
			Counter(FVector2D(Stand.X - Origin.X, Stand.Z - Origin.Z), FVector2D(Face.X - Origin.X, Face.Z - Origin.Z), 12, OpenBoard);
			return;
		}
		if (S47TownRemodel::Wanted(TEXT("radio")) || S47TownRemodel::On(TEXT("radio")))
		{
			Tell(false, TEXT("1420 AM lobby board placement is unavailable."));
			return;
		}
		Counter(FVector2D(22.0, 2031.6), FVector2D(27.3, 2031.6), 12, OpenBoard);
	});
	E.AddFreeform(Group, TEXT("1420 AM: the request line from SARO's phone"), TEXT("the same tip line by telephone, wherever you are"), [this, Pictured]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->TownUse) { Tell(false, TEXT("Freeform only")); return; }
		F->TownUse->OpenRadio(true);
		Pictured(TEXT("phone"), 1.5f);
		Tell(true, TEXT("Earl on the request line."), 4);
	});
	E.AddFreeform(Group, TEXT("1420 AM: a tip given, read on the air and called back now"), TEXT("gives a tip for the first place you have found (else the windmill), then Earl reads it and a caller rings back, whatever the radio"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Tips || !F->Places) { Tell(false, TEXT("Freeform only")); return; }
		FString Place = TEXT("windmill");
		for (const FS47Places::FDef& D : FS47Places::Defs()) if (F->Places->Found(D.Id) && !F->Tips->Gave(D.Id)) { Place = D.Id; break; }
		const bool bGiven = F->Tips->Gave(Place) || F->Tips->Give(Place);
		const FString Read = F->Tips->DevNext(), Back = F->Tips->DevNext();
		const bool bOk = bGiven && !Read.IsEmpty() && !Back.IsEmpty();
		if (M && M->UI) M->UI->Toast(Read + TEXT("\n") + Back, 12);
		Tell(bOk, bOk ? TEXT("Read and called back: the place it points at is on the map as heard of.") : TEXT("no tip could be given today (one a day), or it had already been called back"), 8);
	});
	E.AddFreeform(Group, TEXT("Feed & Seed: the counter"), TEXT("ten in the morning, inside the door, facing the price board"), [Counter]
	{
		Counter(FVector2D(-17.1, 2202.2), FVector2D(-16.1, 2198.6), 10, [](FS47TownUse& T) { T.OpenFeed(); });
	});
	E.AddFreeform(Group, TEXT("Feed & Seed: stuck in sand, out with the come-along"), TEXT("gives a tow rope and come-along, sticks the truck and digs it out: 10 minutes instead of 25"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Care) { Tell(false, TEXT("Freeform only")); return; }
		if (F->InventoryCount(TEXT("rope")) <= 0) F->AddItem(TEXT("rope"), 1);
		F->Care->TestStick();
		const double Before = F->Clock();
		const bool bOut = F->Care->DigOut();
		const double Minutes = (F->Clock() - Before) / 60.;
		Tell(bOut && FMath::IsNearlyEqual(Minutes, FS47TruckCare::RopeDigMinutes, 1.), FString::Printf(TEXT("Dug out in %.0f minutes with the come-along"), Minutes), 6);
	});
	E.AddFreeform(Group, TEXT("Souvenirs: the counter (map, tour, film, prints)"), TEXT("eleven in the morning, inside the shop, facing the counter"), [Counter]
	{
		Counter(FVector2D(21.15, 2063.6), FVector2D(22.2, 2064.5), 11, [](FS47TownUse& T) { T.OpenSouvenir(); });
	});
	E.AddFreeform(Group, TEXT("Souvenirs: the tour now"), TEXT("two hours in his station wagon; a place you had not heard of goes on the map"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->TownUse) { Tell(false, TEXT("Freeform only")); return; }
		const FString Said = F->TownUse->DevTour();
		Tell(!Said.IsEmpty(), Said.IsEmpty() ? FString(TEXT("the tour would not go")) : Said, 6);
	});
	for (const bool bShy : { false, true })
	{
		E.AddFreeform(Group, bShy ? TEXT("Lure: salt at the windmill, and something came by in the night") : TEXT("Lure: salt at the windmill, a quiet night"),
			bShy ? TEXT("the salt untouched, the tracks turning back short of it; kept as a field record") : TEXT("licked, and the tracks of whatever came to it"), [this, bShy]
		{
			FS47FreeformSession* F = Session();
			if (!F || !F->TownUse) { Tell(false, TEXT("Freeform only")); return; }
			FString Said;
			const bool bOk = F->TownUse->DevLureNight(TEXT("windmill"), bShy, Said);
			Tell(bOk, bOk ? Said : FString(TEXT("the lure could not be set out")), 9);
		});
	}
	// What the wares put out in the world (critics, round 3: not only text).
	E.AddFreeform(Group, TEXT("Lure: the salt block at the windmill by morning, in the world"), TEXT("salt set out last night at the windmill: the block licked down and hoof prints right up to it, seen from a few steps off"), [this, StandAt, Pictured]
	{
		FS47FreeformSession* F = Session();
		double X = 0, Z = 0;
		if (!F || !F->TownUse || !F->Places || !F->Places->Spot(TEXT("windmill"), X, Z)) { Tell(false, TEXT("Freeform only")); return; }
		FString Said;
		if (!F->TownUse->DevLureNight(TEXT("windmill"), false, Said)) { Tell(false, TEXT("the lure could not be set out")); return; }
		StandAt(FVector2D(X + 9, Z + 8), FVector2D(X + 5, Z + 4), 10, 11, [this, Pictured] { Pictured(TEXT("lure"), 1.5f); bLastOk = true; LastText = TEXT("the salt block, licked"); });
	});
	E.AddFreeform(Group, TEXT("Souvenirs: your picture in his window"), TEXT("eleven in the morning on the sidewalk: the framed print of lights over the flats inside the shop window, once he has bought a strange one"), [this, StandAt, Pictured]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->TownUse) { Tell(false, TEXT("Freeform only")); return; }
		F->TownUse->Note(TEXT("sold_odd"));
		StandAt(FVector2D(17.6, 2062.4), FVector2D(20.7, 2062.95), 11, 12, [this, Pictured] { Pictured(TEXT("window"), 1.5f); bLastOk = true; LastText = TEXT("the picture in the window"); });
	});
	// ---- TOWNSFOLK-20261108: the regulars ----
	const TCHAR* const Folk = TEXT("Townsfolk (M4)");
	const auto TalkTo = [this, StandAt, Pictured](const FString& Who, const FVector2D& Eye, const FVector2D& Look, double Hour)
	{
		StandAt(Eye, Look, Hour, Hour + 1, [this, Who, Pictured]
		{
			FS47FreeformSession* F = Session();
			if (!F || !F->Townsfolk || !F->Predecessor) { Tell(false, TEXT("Freeform only")); return; }
			if (Who == TEXT("waitress")) F->Townsfolk->OpenDiner(); else F->Predecessor->Talk(Who);
			Pictured(TEXT("folk"), 1.5f);
			bLastOk = true; LastText = TEXT("a talk in Caliche");
		});
	};
	E.AddFreeform(Folk, TEXT("Townsfolk: the deputy at the substation"), TEXT("ten in the morning; what he remembers of you, or what is going round"), [TalkTo] { TalkTo(TEXT("deputy"), FVector2D(-8, 2112), FVector2D(-16, 2109), 10); });
	E.AddFreeform(Folk, TEXT("Townsfolk: the waitress at the Mesa"), TEXT("noon at the counter"), [TalkTo] { TalkTo(TEXT("waitress"), FVector2D(-10, 2000), FVector2D(-22, 2000), 12); });
	E.AddFreeform(Folk, TEXT("Townsfolk: the attendant at the night window"), TEXT("ten at night"), [TalkTo] { TalkTo(TEXT("attendant"), FVector2D(-12, 2072), FVector2D(-17, 2072), 22); });
	E.AddFreeform(Folk, TEXT("Townsfolk: what each of them could say (log)"), TEXT("every line each of the four has for you now, newest first, in the log"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Townsfolk) { Tell(false, TEXT("Freeform only")); return; }
		int32 N = 0;
		for (const FString& Who : FS47Townsfolk::People()) for (const FString& Line : F->Townsfolk->Candidates(Who)) { UE_LOG(LogS47TownDev, Display, TEXT("S47: townsfolk %s could say %s"), *Who, *Line); ++N; }
		Tell(N >= 4, FString::Printf(TEXT("%d lines in the log for the four of them"), N), 5);
	});
	for (const bool bDeputy : { true, false })
	{
		E.AddFreeform(Folk, bDeputy ? TEXT("Townsfolk: the deputy goes missing") : TEXT("Townsfolk: the souvenir man goes missing"),
			bDeputy ? TEXT("from tonight: the substation dark and no car out front; the attendant talks of nothing else") : TEXT("ten at night: nobody on the stoop; the waitress talks of nothing else"), [this, bDeputy, StandAt, Pictured]
		{
			FS47FreeformSession* F = Session();
			if (!F || !F->Townsfolk) { Tell(false, TEXT("Freeform only")); return; }
			F->Townsfolk->DevReturnAll();
			const FString Who = bDeputy ? TEXT("deputy") : TEXT("souvenir_man");
			if (!F->Townsfolk->Vanish(Who, FS47Townsfolk::WorksAt(Who))) { Tell(false, TEXT("could not take them")); return; }
			const FVector2D Eye = bDeputy ? FVector2D(-6, 2114) : FVector2D(8, 2066), Look = bDeputy ? FVector2D(-16, 2106) : FVector2D(20.5, 2066);
			StandAt(Eye, Look, bDeputy ? 10 : 22, bDeputy ? 11 : 23, [this, bDeputy, Pictured]
			{
				After(1.0, [this, bDeputy, Pictured]
				{
					FS47FreeformSession* G = Session();
					const FS47Town* Town = M && M->TownLayer && M->TownLayer->Town ? M->TownLayer->Town.Get() : nullptr;
					const bool bGone = Town && (bDeputy ? !Town->bDeputyIn : !Town->bSmokerIn);
					Pictured(TEXT("gone"), .2f);
					if (G && G->Townsfolk) { if (bDeputy && G->Predecessor) G->Predecessor->Talk(TEXT("attendant")); else G->Townsfolk->OpenDiner(); }
					Pictured(TEXT("gonetalk"), 1.6f);
					Tell(bGone, bGone ? FString(TEXT("Gone from the post; the others talk of it (a field record is kept), and 1420's callers will ask.")) : FString(TEXT("the figure is still at the post")), 7);
				});
			});
		});
	}
	E.AddFreeform(Folk, TEXT("Townsfolk: everyone comes back"), TEXT("whoever is gone is back today, and will not say where"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Townsfolk) { Tell(false, TEXT("Freeform only")); return; }
		F->Townsfolk->DevReturnAll();
		Tell(true, TEXT("All four at their posts."), 4);
	});
	// ---- NEIGHBOR, ENTHUSIASTS, MILITARY ----
	const TCHAR* const Out = TEXT("Visitors (M4)");
	E.AddFreeform(Out, TEXT("Visitors: Eloy Baca on his porch"), TEXT("ten in the morning at the Baca place under the east rim; today's story, kept as an unconfirmed record"), [this, StandAt, Pictured]
	{
		StandAt(FVector2D(812, 1362), FVector2D(812, 1354), 10, 11, [this, Pictured]
		{
			FS47FreeformSession* F = Session();
			if (!F || !F->Visitors) { Tell(false, TEXT("Freeform only")); return; }
			F->Visitors->OpenBaca(); Pictured(TEXT("baca"), 1.5f); bLastOk = true; LastText = TEXT("Baca's story");
		});
	});
	E.AddFreeform(Out, TEXT("Visitors: Baca after a night's event (his version)"), TEXT("lights over the church last night, then his porch: he may put it somewhere else, or on another night"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Visitors || !F->EventPlaces) { Tell(false, TEXT("Freeform only")); return; }
		F->EventPlaces->Used(TEXT("church"), TEXT("dev_lights"));
		const FS47Visitors::FTale T = F->Visitors->Tale(F->Day());
		Tell(!T.Text.IsEmpty(), FString::Printf(TEXT("%s (%s)"), *T.Text, T.bTrue ? TEXT("as it was") : TEXT("not as it was")), 9);
	});
	E.AddFreeform(Out, TEXT("Visitors: Baca gone"), TEXT("the night's events take him; his door stands open"), [this, StandAt, Pictured]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Visitors) { Tell(false, TEXT("Freeform only")); return; }
		F->Visitors->VanishBaca();
		StandAt(FVector2D(812, 1362), FVector2D(812, 1354), 10, 11, [this, Pictured] { if (FS47FreeformSession* G = Session()) if (G->Visitors) G->Visitors->OpenBaca(); Pictured(TEXT("bacagone"), 1.5f); bLastOk = true; LastText = TEXT("Baca gone"); });
	});
	E.AddFreeform(Out, TEXT("Visitors: the Sky Watch van at the Mesa"), TEXT("noon, the van on the lot north of the diner, and what they want"), [this, StandAt, Pictured]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Visitors) { Tell(false, TEXT("Freeform only")); return; }
		F->Visitors->DevVan();
		StandAt(FVector2D(-32, 1990), FVector2D(-40, 1982), 12, 13, [this, Pictured]
		{
			Pictured(TEXT("vanworld"), .8f);
			After(2.0, [this, Pictured] { if (FS47FreeformSession* G = Session()) if (G->Visitors) G->Visitors->OpenVan(); Pictured(TEXT("van"), 1.5f); });
			bLastOk = true; LastText = TEXT("the Sky Watch");
		});
	});
	// Stand at a road-local point in the area that owns it, facing another, at an hour; then Then.
	const auto StandIn = [this](const FString& Area, const FVector2D& Eye, const FVector2D& Look, double From, double Pitch, TFunction<void()> Then)
	{
		FStage Stage; Stage.Area = Area; Stage.From = From; Stage.To = From + 1;
		const FVector At = S47OpenLand::FromRoad(Area, Eye.X, Eye.Y);
		Stage.Where = [At] { return FVector2D(At.X, At.Z); };
		Stage.Yaw = S47TownDevLocal::YawToward(Eye, Look); Stage.Pitch = Pitch;
		Go(Stage, Then);
	};
	E.AddFreeform(Out, TEXT("Visitors: the military's morning at the farm"), TEXT("first light at the Alderete place, ten metres from where the two black sedans park at its way in: the helicopter over it, the cars, then they drive off as you stand there"), [this, StandIn, Pictured]
	{
		FS47FreeformSession* F = Session();
		const FS47EventPlace* P = F && F->EventPlaces ? F->EventPlaces->Find(TEXT("farm")) : nullptr;
		if (!F || !F->Visitors || !P) { Tell(false, TEXT("Freeform only")); return; }
		// Where the cars will stand (at the farm's way in, clear of its buildings, side by side across x), and a place eleven metres off
		// their sides on the far side from the pasture: both cars side by side fill the near half of the picture, the pasture and the
		// helicopter over it the far half (the first sweep looked along the row, and one car hid the other).
		FVector2D A, B;
		if (!F->Visitors->CarsSpot(TEXT("farm"), A, B)) { A = FVector2D(P->EntryX + 9, P->EntryZ + 6); B = A + FVector2D(3.4, 0); }
		const FVector2D Cars = (A + B) * .5, Place(P->X, P->Z);
		const FVector2D Out = (Cars - Place).GetSafeNormal();
		const FVector2D Eye = Cars + Out * 14 + FVector2D(Out.Y, -Out.X) * 5, Look = Cars * .7 + Place * .3;
		UE_LOG(LogS47TownDev, Display, TEXT("S47: F10 military: cars at road %.1f %.1f and %.1f %.1f, eye %.1f %.1f"), A.X, A.Y, B.X, B.Y, Eye.X, Eye.Y);
		StandIn(FS47EventPlaces::AreaOf(*P), Eye, Look, 6, .22, [this, Pictured]
		{
			FS47FreeformSession* G = Session();
			if (!G || !G->Visitors || !G->Visitors->DevMilitary(TEXT("farm"), true)) { Tell(false, TEXT("no such place")); return; }
			// The helicopter is over the place from 35 s to 55 s; the cars stand from 20 s; held for the pictures until about 56 s.
			After(44, [this, Pictured] { Pictured(TEXT("milheli"), .2f); });
			After(52, [this, Pictured] { Pictured(TEXT("milcars"), .2f); });
			After(59.5, [this, Pictured] { Pictured(TEXT("milgo"), .2f); });
			bLastOk = true; LastText = TEXT("the military's morning");
		});
	});
	E.AddFreeform(Out, TEXT("Visitors: the ground they went over"), TEXT("eleven in the morning at the farm, hours after they left: the raked circle and the tire tracks where the marks were"), [this, StandIn, Pictured]
	{
		FS47FreeformSession* F = Session();
		const FS47EventPlace* P = F && F->EventPlaces ? F->EventPlaces->Find(TEXT("farm")) : nullptr;
		if (!F || !F->Visitors || !P) { Tell(false, TEXT("Freeform only")); return; }
		const FVector2D Place(P->X, P->Z), Entry(P->EntryX, P->EntryZ);
		const FVector2D Eye = Place + (Entry - Place).GetSafeNormal() * 16;
		StandIn(FS47EventPlaces::AreaOf(*P), Eye, Place, 11, -.22, [this, Pictured]
		{
			FS47FreeformSession* G = Session();
			if (!G || !G->Visitors || !G->Visitors->DevRaked(TEXT("farm"))) { Tell(false, TEXT("no such place")); return; }
			Pictured(TEXT("raked"), 1.5f);
			Tell(G->Visitors->Cleared(TEXT("farm"), FS47FreeformSession::NightOf(G->Clock())), TEXT("Raked smooth in a wide circle, tire tracks across it toward the way in."), 6);
		});
	});
	E.AddFreeform(Out, TEXT("Visitors: the Sky Watch at SARO's gate"), TEXT("half past nine the evening they were let in: their van on the visitors' lot, the dome light on, and what they do"), [this, StandIn, Pictured]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Visitors) { Tell(false, TEXT("Freeform only")); return; }
		F->Visitors->DevVanGate();
		// The visitors' lot by SARO's gate (SARO's own x -18 to -8, z 10 to 20): from the south side of it, looking north.
		const FVector2D Lot(-13 + S47Geo::SARO_IN_ROAD.X, 15.5 + S47Geo::SARO_IN_ROAD.Z);
		StandIn(TEXT("saro"), Lot + FVector2D(4, 12), Lot, 21.5, -.04, [this, Pictured]
		{
			// The sweep goes on to the next line about four seconds in: both pictures before that.
			Pictured(TEXT("vangate"), 1.f);
			After(1.6, [this, Pictured] { if (M && M->Inter) M->Inter->UseId(TEXT("ff:visit:van_saro")); Pictured(TEXT("vangatetalk"), .9f); });
			bLastOk = true; LastText = TEXT("the Sky Watch at the gate");
		});
	});
	E.AddFreeform(Out, TEXT("Visitors: the Sky Watch van, empty, out where they went"), TEXT("by day at the windmill on the Baca lease: the van standing empty, the side door open, a flashlight on the ground"), [this, StandIn, Pictured]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Visitors || !F->Visitors->DevVanEmpty(TEXT("windmill"))) { Tell(false, TEXT("Freeform only")); return; }
		FString Area; FVector2D At; bool bOpen = false;
		if (!F->Visitors->VanWhere(Area, At, bOpen)) { Tell(false, TEXT("the van is not anywhere")); return; }
		// From its open side (east), a little behind.
		StandIn(Area, At + FVector2D(8, 5), At, 11, -.05, [this, Pictured]
		{
			Pictured(TEXT("vanempty"), 1.f);
			After(1.6, [this, Pictured] { if (M && M->Inter) M->Inter->UseId(TEXT("ff:visit:van")); Pictured(TEXT("vanemptytalk"), .9f); });
			bLastOk = true; LastText = TEXT("the empty van");
		});
	});
	// ---- MOTEL-SLEEP-20261108 ----
	const TCHAR* const Motel = TEXT("Motel (M4)");
	static const TCHAR* const KindNames[] = { TEXT("a quiet night"), TEXT("the door handle tried"), TEXT("a car idling outside"), TEXT("the phone rings once"), TEXT("the truck gone through"), TEXT("a party next door") };
	for (int32 K = 0; K < 6; ++K)
	{
		E.AddFreeform(Motel, FString::Printf(TEXT("Motel: a night with %s"), KindNames[K]), TEXT("a room at the Sierra Motor Court from 22:00; what the night is, at its hour"), [this, K, Pictured]
		{
			FS47FreeformSession* F = Session();
			if (!F || !F->MotelNight || !F->Places) { Tell(false, TEXT("Freeform only")); return; }
			if (K == 4 && F->InventoryCount(TEXT("spare")) <= 0 && F->InventoryCount(TEXT("water")) <= 0) F->AddItem(TEXT("water"), 1);
			FStage Stage; Stage.From = 22; Stage.To = 23; Stage.Area = TEXT("saro");
			double X = 0, Z = 0; F->Places->Spot(TEXT("motel"), X, Z);
			Stage.Where = [X, Z] { return FVector2D(X + 1.5, Z); };
			Go(Stage, [this, K, Pictured]
			{
				FS47FreeformSession* G = Session();
				if (!G || !G->MotelNight) return;
				if (G->Budget() < G->MotelPrice()) G->Earn(G->MotelPrice());
				G->MotelNight->DevKind(K);
				const double Next = (FMath::FloorToDouble((G->Clock() - 8 * 3600.) / 86400.) + 1) * 86400. + 8 * 3600.;
				const double Until = G->MotelNight->SleepUntil(Next);
				const bool bSlept = G->RestAt(Until, FS47FreeformSession::ERest::Motel);
				if (bSlept) G->MotelNight->AfterRest(Next);
				Pictured(TEXT("motel"), 1.2f);
				Tell(bSlept && G->MotelNight->Unfiled(), bSlept ? FString::Printf(TEXT("Woken at %s; the night is not filed until SARO"), *FString::Printf(TEXT("%02d:%02d"), int32(FMath::Fmod(G->Clock(), 86400.)) / 3600, (int32(FMath::Fmod(G->Clock(), 86400.)) / 60) % 60)) : FString(TEXT("the rest was refused")), 7);
			});
		});
	}
}
