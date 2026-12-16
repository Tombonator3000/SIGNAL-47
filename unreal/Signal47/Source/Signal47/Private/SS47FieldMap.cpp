#include "SS47FieldMap.h"
#include "S47CountyMap.h"
#include "S47Three.h"
#include "S47CaseTokens.h"
#include "S47TextCritic.h"
#include "S47CaseFieldTests.h"
#include "S47Convent.h"
#include "S47EventPlaces.h"
#include "S47FieldLife.h"
#include "S47FreeformWorld.h"
#include "S47Mail.h"
#include "S47Predecessor.h"
#include "S47FarmBuildings.h"
#include "S47TownSites.h"
#include "S47FarmWorld.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Gamepad.h"
#include "S47HighwayUfo.h"
#include "S47Geo.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Relief.h"
#include "S47Theme.h"
#include "S47RoadShape.h"
#include "S47RoadTerrain.h"
#include "S47Script.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "SS47Widgets.h"

#include "Algo/Reverse.h"
#include "CollisionQueryParams.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Input/Events.h"
#include "Layout/Clipping.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47FieldMap, Log, All);

// The sheet's page is 1200 x 800 units, scaled to the width it is given, as the pencil sketch's (SS47AreaMap) is. The map itself
// is inside the neat line (FrameL..FrameR, FrameT..FrameB); the margin round it has the title, the ticks, the scale and the
// declination, as a quadrangle's has.
namespace S47FieldMapLocal
{
	TAutoConsoleVariable<int32> CvWorthALookMark(TEXT("s47.map.WorthALookMark"), 1,
		TEXT("TOMTEST-20261125: 1 a WORTH A LOOK row with a place (the remote feeder, the highway shoulder) is written in on the survey sheet while it is open and not yet looked at; 0 = old: no mark."));
	constexpr double FrameL = 30, FrameT = 34, FrameR = 852, FrameB = 772;
	// The legend's column, right of the neat line: the title, the scale, the road classification, the revision note, the desk's stamp.
	constexpr float PanelL = 872, PanelR = 1180;
	constexpr double FrameMidX = (FrameL + FrameR) * .5, FrameMidY = (FrameT + FrameB) * .5;
	constexpr double ScaleLeast = .1, ScaleMost = 9, ScaleFirst = .55;
	constexpr double MileM = 1609.344, FootM = .3048;
	// The road's datum above sea level: the flat at SARO is about 3,890 feet (Roswell is 3,570, a long way east and down).
	constexpr double DatumM = 1185;
	// The township's northwest corner, road-local: six miles a side, sections a mile, numbered as the Public Land Survey has them.
	constexpr double TownshipX = -3000, TownshipZ = -2700;
	// The grid's ticks: a kilometre apart, eastings and northings as a sheet's margin prints them (a made-up zone, not a real one).
	constexpr double EastingOrigin = 561000, NorthingOrigin = 3719000;
	constexpr double DeclinationDeg = 11.5;
	constexpr double ContourFeet = 20, ReliefCell = 25;

	FLinearColor Hue(uint32 Hex, float A = 1.f)
	{
		FLinearColor Out = FLinearColor::FromSRGBColor(FColor(uint8((Hex >> 16) & 255), uint8((Hex >> 8) & 255), uint8(Hex & 255)));
		Out.A = A;
		return Out;
	}
	FLinearColor Paper() { return Hue(0xf4efe1); }
	FLinearColor Ink() { return Hue(0x1d1c1a); }
	FLinearColor Brown(float A) { return Hue(0x9c5f2a, A); }
	FLinearColor Survey(float A) { return Hue(0xc23b2c, A); }   // section lines, the highway's fill
	FLinearColor Water(float A) { return Hue(0x2a68a6, A); }
	FLinearColor Graphite(float A) { return Hue(0x3a3a40, A); }
	FLinearColor YouRed(float A) { return Hue(0xc8231e, A); }
	FLinearColor Revised(float A = 1.f) { return Hue(0x8a3f9c, A); } // a photorevision's purple: what is newer than the survey

	FVector2f F2(const FVector2D& V) { return FVector2f(float(V.X), float(V.Y)); }
	FVector2D Project(const FVector2D& Middle, double Scale, double X, double Z) { return FVector2D(FrameMidX + (X - Middle.X) * Scale, FrameMidY + (Z - Middle.Y) * Scale); }
	FVector2D Unproject(const FVector2D& Middle, double Scale, const FVector2D& Page) { return FVector2D(Middle.X + (Page.X - FrameMidX) / Scale, Middle.Y + (Page.Y - FrameMidY) / Scale); }
	bool InFrame(const FVector2D& Pt, double Inset = 0) { return Pt.X >= FrameL + Inset && Pt.X <= FrameR - Inset && Pt.Y >= FrameT + Inset && Pt.Y <= FrameB - Inset; }
	// Sections in a township: 6 to 1 across the top row, 7 to 12 back across the next, and so on to 36.
	int32 SectionNumber(int32 Row, int32 Col) { return Row % 2 == 0 ? Row * 6 + (6 - Col) : Row * 6 + Col + 1; }

	// Where the sheet was left: the next one opens there, on the player when they have moved.
	struct FViewMemory { FVector2D Middle = FVector2D(33, -300); double Scale = ScaleFirst; FVector2D LastMe = FVector2D(1e9, 1e9); FString LastCircle; }; // LastCircle: D45-20261110
	FViewMemory& Memory() { static FViewMemory Kept; return Kept; }
	// MAP-20261108 (→ M3, Tom 8 Nov: "strøket når det er gjort"): the work written on the sheet, by a key that stays the same while
	// the job does (its words may change: "Trip camera: set it out here", then "Trip camera (set)"). A job gone from one gathering to the
	// next has been done: it stays on the sheet struck through, at its place, for the rest of that game day (Seed and Day), never saved.
	// Six at most, the newest kept; one that comes back is live again. Hold: keys (or their beginnings) gone only from sight, the work
	// still undone (the round's stops after 19:00, OPS's jobs while the evening holds them back): dropped, never struck.
	struct FJobLedger { int32 Seed = MIN_int32, Day = MIN_int32; TArray<TPair<FString, FS47MapJob>> Live, Done; };
	FJobLedger& Ledger() { static FJobLedger Kept; return Kept; }
	constexpr int32 DoneMost = 6;
	void Settle(FJobLedger& L, int32 Seed, int32 Day, const TArray<TPair<FString, FS47MapJob>>& Now, const TArray<FString>& Hold = TArray<FString>())
	{
		if (L.Seed != Seed || L.Day != Day) { L = FJobLedger(); L.Seed = Seed; L.Day = Day; }
		const auto Has = [](const TArray<TPair<FString, FS47MapJob>>& In, const FString& Key) { return In.ContainsByPredicate([&Key](const TPair<FString, FS47MapJob>& P) { return P.Key == Key; }); };
		for (const TPair<FString, FS47MapJob>& Was : L.Live)
			if (!Has(Now, Was.Key) && !Hold.ContainsByPredicate([&Was](const FString& H) { return Was.Key.StartsWith(H); })) { L.Done.RemoveAll([&Was](const TPair<FString, FS47MapJob>& P) { return P.Key == Was.Key; }); L.Done.Add(Was); }
		L.Done.RemoveAll([&Has, &Now](const TPair<FString, FS47MapJob>& P) { return Has(Now, P.Key); });
		while (L.Done.Num() > DoneMost) L.Done.RemoveAt(0);
		L.Live = Now;
	}
	// The done ones ride in the view's marks (S47UI.h stays as it is), as the slips' circles do: Kind "job_done", the words in At's Spot.
	void AddDone(FS47MapView& V, const FS47MapJob& Job)
	{
		FS47MapMark Mk; Mk.Kind = TEXT("job_done"); Mk.Line = Job.Text;
		FS47MapAt At; At.Spot = Job.Text; At.T = Job.X; At.M = Job.Z; Mk.At = At;
		V.Marks.Add(Mk);
	}
	TArray<FS47MapJob> DoneJobs(const FS47MapView& V)
	{
		TArray<FS47MapJob> Found;
		for (const FS47MapMark& Mk : V.Marks)
			if (Mk.Kind == TEXT("job_done") && Mk.At.IsSet()) { FS47MapJob Job; Job.X = Mk.At->T; Job.Z = Mk.At->M; Job.Text = Mk.At->Spot; Found.Add(Job); }
		return Found;
	}

	// ---------- the contours ----------
	struct FContour { TArray<FVector2f> P; FBox2f Box; double Ft = 0; bool bIndex = false; };
	struct FContourLabel { FVector2f At; float Deg = 0; int32 Ft = 0; };
	struct FHeightSpot { FVector2f At; int32 Ft = 0; };
	// Shade: the light from the northwest on each cell of the grid (-1 dark side .. 1 lit), a quadrangle's shaded relief. Streams: where
	// water would gather off the land's own slopes (flow from every cell to its lowest neighbour, enough of it together): dry washes.
	struct FReliefSheet
	{
		bool bBuilt = false, bWithHills = false; TArray<FContour> Lines; TArray<FContourLabel> Labels; TArray<FHeightSpot> Spots; float Low = 0, High = 0; double Millis = 0;
		TArray<float> Shade; int32 GridW = 0, GridH = 0; double GridX = 0, GridZ = 0, GridCell = 25;
		TArray<FContour> Streams;
		// Where the land's names go, found in the heights themselves: the highest block of land each side of the highway (and
		// which way it runs), and the largest closed basin, where water stands after a storm: the playa.
		bool bHighWest = false, bHighEast = false; FVector2f HighWest, HighEast; float HighWestDeg = 0, HighEastDeg = 0;
		FVector2f Playa; float PlayaR = 0;
	};
	FReliefSheet& ReliefSheet() { static FReliefSheet Kept; return Kept; }

	double FeetOf(double Height) { return (DatumM + Height) / FootM; }

	// Marching squares over a grid of heights, every ContourFeet, chained into lines, smoothed once. Index lines (every 100 ft) get
	// their height along them every so far, and the high points a spot height.
	void BuildRelief(FReliefSheet& Sheet, const TFunction<double(double, double)>& HeightAt, double MinX, double MinZ, double MaxX, double MaxZ, double Cell)
	{
		const double Began = FPlatformTime::Seconds();
		Sheet.Lines.Reset(); Sheet.Labels.Reset(); Sheet.Spots.Reset();
		const int32 NX = FMath::Max(2, int32((MaxX - MinX) / Cell) + 1), NZ = FMath::Max(2, int32((MaxZ - MinZ) / Cell) + 1);
		TArray<float> Hg; Hg.SetNumUninitialized(NX * NZ);
		float Lo = TNumericLimits<float>::Max(), Hi = TNumericLimits<float>::Lowest();
		for (int32 J = 0; J < NZ; ++J) for (int32 I = 0; I < NX; ++I)
		{
			const double V = HeightAt(MinX + I * Cell, MinZ + J * Cell);
			const float Vf = FMath::IsFinite(V) ? float(V) : 0.f;
			Hg[J * NX + I] = Vf; Lo = FMath::Min(Lo, Vf); Hi = FMath::Max(Hi, Vf);
		}
		Sheet.Low = Lo; Sheet.High = Hi;
		const auto Hat = [&Hg, NX](int32 I, int32 J) { return Hg[J * NX + I]; };
		const auto Corner = [MinX, MinZ, Cell](int32 I, int32 J) { return FVector2f(float(MinX + I * Cell), float(MinZ + J * Cell)); };
		const int32 Across = (NX - 1) * NZ; // horizontal edges first, then the vertical ones
		for (int32 Lk = FMath::CeilToInt(FeetOf(Lo) / ContourFeet); Lk * ContourFeet <= FeetOf(Hi); ++Lk)
		{
			const double Ft = Lk * ContourFeet;
			const float Lv = float(Ft * FootM - DatumM);
			TMap<int32, FVector2f> EdgeAt;
			const auto CrossAt = [&](int32 E) -> FVector2f
			{
				if (const FVector2f* Got = EdgeAt.Find(E)) return *Got;
				FVector2f Pt;
				if (E < Across)
				{
					const int32 J = E / (NX - 1), I = E % (NX - 1);
					const float A = Hat(I, J) - Lv, B = Hat(I + 1, J) - Lv;
					Pt = FMath::Lerp(Corner(I, J), Corner(I + 1, J), FMath::Clamp(A / (A - B), 0.f, 1.f));
				}
				else
				{
					const int32 E2 = E - Across, J = E2 / NX, I = E2 % NX;
					const float A = Hat(I, J) - Lv, B = Hat(I, J + 1) - Lv;
					Pt = FMath::Lerp(Corner(I, J), Corner(I, J + 1), FMath::Clamp(A / (A - B), 0.f, 1.f));
				}
				EdgeAt.Add(E, Pt);
				return Pt;
			};
			TArray<int32> SegA, SegB;
			for (int32 J = 0; J + 1 < NZ; ++J) for (int32 I = 0; I + 1 < NX; ++I)
			{
				const float A = Hat(I, J) - Lv, B = Hat(I + 1, J) - Lv, Cv = Hat(I + 1, J + 1) - Lv, D = Hat(I, J + 1) - Lv;
				const int32 Case = (A >= 0 ? 1 : 0) | (B >= 0 ? 2 : 0) | (Cv >= 0 ? 4 : 0) | (D >= 0 ? 8 : 0);
				if (Case == 0 || Case == 15) continue;
				const int32 ETop = J * (NX - 1) + I, EBottom = (J + 1) * (NX - 1) + I, ELeft = Across + J * NX + I, ERight = Across + J * NX + I + 1;
				const auto Seg = [&SegA, &SegB](int32 E1, int32 E2) { SegA.Add(E1); SegB.Add(E2); };
				const bool bMiddleUp = (A + B + Cv + D) * .25f >= 0;
				switch (Case)
				{
				case 1: case 14: Seg(ELeft, ETop); break;
				case 2: case 13: Seg(ETop, ERight); break;
				case 3: case 12: Seg(ELeft, ERight); break;
				case 4: case 11: Seg(ERight, EBottom); break;
				case 6: case 9: Seg(ETop, EBottom); break;
				case 7: case 8: Seg(ELeft, EBottom); break;
				case 5: if (bMiddleUp) { Seg(ETop, ERight); Seg(EBottom, ELeft); } else { Seg(ELeft, ETop); Seg(ERight, EBottom); } break;
				case 10: if (bMiddleUp) { Seg(ELeft, ETop); Seg(ERight, EBottom); } else { Seg(ETop, ERight); Seg(EBottom, ELeft); } break;
				default: break;
				}
			}
			// Chain the segments through the edges they share (an edge is shared by two cells at most).
			TMap<int32, TArray<int32, TInlineAllocator<2>>> Touch;
			for (int32 Si = 0; Si < SegA.Num(); ++Si) { Touch.FindOrAdd(SegA[Si]).Add(Si); Touch.FindOrAdd(SegB[Si]).Add(Si); }
			TBitArray<> Used(false, SegA.Num());
			for (int32 S0 = 0; S0 < SegA.Num(); ++S0)
			{
				if (Used[S0]) continue;
				Used[S0] = true;
				TArray<int32> Edges = { SegA[S0], SegB[S0] };
				const auto Extend = [&]()
				{
					for (;;)
					{
						const int32 Tail = Edges.Last();
						int32 Next = INDEX_NONE;
						if (const auto* Sharing = Touch.Find(Tail)) for (const int32 Cand : *Sharing) if (!Used[Cand]) { Next = Cand; break; }
						if (Next == INDEX_NONE) break;
						Used[Next] = true;
						Edges.Add(SegA[Next] == Tail ? SegB[Next] : SegA[Next]);
					}
				};
				Extend();
				Algo::Reverse(Edges);
				Extend();
				TArray<FVector2f> Raw;
				Raw.Reserve(Edges.Num());
				for (const int32 E : Edges)
				{
					const FVector2f Pt = CrossAt(E);
					if (Raw.IsEmpty() || FVector2f::DistSquared(Raw.Last(), Pt) > .25f) Raw.Add(Pt);
				}
				if (Raw.Num() < 2) continue;
				// One pass of corner cutting: the grid's steps read as a drawn line. The ends stay where they are.
				FContour L; L.Ft = Ft; L.bIndex = FMath::RoundToInt(Ft) % 100 == 0;
				L.P.Reserve(Raw.Num() * 2);
				L.P.Add(Raw[0]);
				for (int32 Q = 0; Q + 1 < Raw.Num(); ++Q) { L.P.Add(FMath::Lerp(Raw[Q], Raw[Q + 1], .25f)); L.P.Add(FMath::Lerp(Raw[Q], Raw[Q + 1], .75f)); }
				L.P.Add(Raw.Last());
				L.Box = FBox2f(L.P);
				if (L.bIndex)
				{
					// Its height every so far along it, the right way up.
					double Along = 0, NextAt = 450;
					for (int32 Q = 1; Q < L.P.Num(); ++Q)
					{
						const FVector2f D = L.P[Q] - L.P[Q - 1];
						Along += D.Size();
						if (Along < NextAt) continue;
						float Deg = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
						if (Deg > 90.f) Deg -= 180.f; else if (Deg < -90.f) Deg += 180.f;
						Sheet.Labels.Add({ L.P[Q], Deg, FMath::RoundToInt(Ft) });
						NextAt = Along + 1500;
					}
				}
				Sheet.Lines.Add(MoveTemp(L));
			}
		}
		// Spot heights: the highest points of their own neighbourhood, a good way apart.
		TArray<FHeightSpot> Tops;
		const int32 Around = 6;
		for (int32 J = Around; J + Around < NZ; J += 2) for (int32 I = Around; I + Around < NX; I += 2)
		{
			const float V = Hat(I, J);
			bool bTop = V > Lo + 6.f;
			for (int32 Dj = -Around; Dj <= Around && bTop; ++Dj) for (int32 Di = -Around; Di <= Around && bTop; ++Di) if ((Di || Dj) && Hat(I + Di, J + Dj) > V) bTop = false;
			if (bTop) Tops.Add({ Corner(I, J), FMath::RoundToInt(FeetOf(V)) });
		}
		Tops.Sort([](const FHeightSpot& A, const FHeightSpot& B) { return A.Ft > B.Ft; });
		for (const FHeightSpot& Peak : Tops)
		{
			if (Sheet.Spots.Num() >= 18) break;
			if (!Sheet.Spots.ContainsByPredicate([&Peak](const FHeightSpot& Have) { return FVector2f::Distance(Have.At, Peak.At) < 700.f; })) Sheet.Spots.Add(Peak);
		}
		// The shaded relief: light from the northwest, 45 degrees up.
		Sheet.GridW = NX; Sheet.GridH = NZ; Sheet.GridX = MinX; Sheet.GridZ = MinZ; Sheet.GridCell = Cell;
		Sheet.Shade.SetNumZeroed(NX * NZ);
		const FVector Sun = FVector(-1, 1.414, -1).GetSafeNormal(); // x east, y up, z south: from the northwest, up
		for (int32 J = 1; J + 1 < NZ; ++J) for (int32 I = 1; I + 1 < NX; ++I)
		{
			const double Dx = (Hat(I + 1, J) - Hat(I - 1, J)) / (2 * Cell), Dz = (Hat(I, J + 1) - Hat(I, J - 1)) / (2 * Cell);
			const FVector Up = FVector(-Dx, 1, -Dz).GetSafeNormal();
			Sheet.Shade[J * NX + I] = float(FMath::Clamp((FVector::DotProduct(Up, Sun) - FVector::DotProduct(FVector(0, 1, 0), Sun)) * 3.0, -1.0, 1.0));
		}
		// The washes: each cell drains to its lowest neighbour; where enough of the land drains through a cell, a stream runs.
		{
			TArray<int32> Down; Down.Init(INDEX_NONE, NX * NZ);
			for (int32 J = 1; J + 1 < NZ; ++J) for (int32 I = 1; I + 1 < NX; ++I)
			{
				float Low = Hat(I, J) - .05f; int32 Best = INDEX_NONE;
				for (int32 Dj = -1; Dj <= 1; ++Dj) for (int32 Di = -1; Di <= 1; ++Di)
				{
					if (!Di && !Dj) continue;
					const float V = Hat(I + Di, J + Dj) + ((Di && Dj) ? .02f : 0.f);
					if (V < Low) { Low = V; Best = (J + Dj) * NX + I + Di; }
				}
				Down[J * NX + I] = Best;
			}
			TArray<int32> Order; Order.Reserve(NX * NZ);
			for (int32 K = 0; K < NX * NZ; ++K) Order.Add(K);
			Order.Sort([&Hg](int32 A, int32 B) { return Hg[A] > Hg[B]; });
			TArray<int32> Flow; Flow.Init(1, NX * NZ);
			for (const int32 K : Order) if (Down[K] != INDEX_NONE) Flow[Down[K]] += Flow[K];
			const int32 Enough = 260; // cells: about 16 hectares draining through it
			TArray<int32> Ups; Ups.Init(0, NX * NZ);
			for (int32 K = 0; K < NX * NZ; ++K) if (Flow[K] >= Enough && Down[K] != INDEX_NONE && Flow[Down[K]] >= Enough) ++Ups[Down[K]];
			// The playa: the sink (no lower neighbour, off the grid's edge) the most land drains into, and its flat floor.
			int32 Sink = INDEX_NONE;
			for (int32 K = 0; K < NX * NZ; ++K)
			{
				const int32 Si = K % NX, Sj = K / NX;
				if (Down[K] != INDEX_NONE || Si < 2 || Sj < 2 || Si > NX - 3 || Sj > NZ - 3) continue;
				if (Sink == INDEX_NONE || Flow[K] > Flow[Sink]) Sink = K;
			}
			if (Sink != INDEX_NONE && Flow[Sink] >= 400)
			{
				const int32 Si = Sink % NX, Sj = Sink / NX;
				int32 Floor = 0; FVector2f Sum(0, 0);
				for (int32 Dj = -12; Dj <= 12; ++Dj) for (int32 Di = -12; Di <= 12; ++Di)
				{
					const int32 Fi = Si + Di, Fj = Sj + Dj;
					if (Fi < 0 || Fj < 0 || Fi >= NX || Fj >= NZ || Hat(Fi, Fj) > Hat(Si, Sj) + 1.f) continue;
					++Floor; Sum += Corner(Fi, Fj);
				}
				Sheet.Playa = Sum / float(FMath::Max(1, Floor));
				Sheet.PlayaR = float(FMath::Clamp(FMath::Sqrt(Floor / PI) * Cell, 30.0, 220.0));
			}
			TBitArray<> Drawn(false, NX * NZ);
			for (int32 K = 0; K < NX * NZ; ++K)
			{
				if (Flow[K] < Enough || Ups[K] > 0) continue; // only from a head
				FContour Wash;
				int32 At = K, Guard = 0;
				while (At != INDEX_NONE && Flow[At] >= Enough && ++Guard < 4000)
				{
					Wash.P.Add(Corner(At % NX, At / NX));
					if (Drawn[At]) break; // joined one already drawn
					Drawn[At] = true;
					At = Down[At];
				}
				if (Wash.P.Num() >= 4) { Wash.Box = FBox2f(Wash.P); Sheet.Streams.Add(MoveTemp(Wash)); }
			}
		}
		// The high ground each side of the highway: the 250 m block highest on average, if it stands well above that side's land,
		// and the way the high cells around it run (their long axis), for the name to follow.
		{
			const int32 Bin = FMath::Max(1, int32(250 / Cell));
			for (int32 Side = 0; Side < 2; ++Side)
			{
				double BestMean = -1e9, SideSum = 0; int32 SideN = 0, BestI = -1, BestJ = -1;
				for (int32 Bj = 0; Bj + Bin <= NZ; Bj += Bin) for (int32 Bi = 0; Bi + Bin <= NX; Bi += Bin)
				{
					const double Cx = MinX + (Bi + Bin * .5) * Cell;
					if (Side == 0 ? Cx > -400 : Cx < 400) continue;
					double Mean = 0;
					for (int32 J = Bj; J < Bj + Bin; ++J) for (int32 I = Bi; I < Bi + Bin; ++I) Mean += Hat(I, J);
					Mean /= Bin * Bin; SideSum += Mean; ++SideN;
					if (Mean > BestMean) { BestMean = Mean; BestI = Bi; BestJ = Bj; }
				}
				if (BestI < 0 || SideN < 4 || BestMean - SideSum / SideN < 12) continue;
				// The long axis of the high cells within a kilometre.
				const double Ax = MinX + (BestI + Bin * .5) * Cell, Az = MinZ + (BestJ + Bin * .5) * Cell;
				double Sx = 0, Sz = 0, Sxx = 0, Szz = 0, Sxz = 0; int32 Hn = 0;
				const int32 Reach1 = int32(1000 / Cell);
				for (int32 J = FMath::Max(0, BestJ - Reach1); J < FMath::Min(NZ, BestJ + Reach1); ++J) for (int32 I = FMath::Max(0, BestI - Reach1); I < FMath::Min(NX, BestI + Reach1); ++I)
				{
					if (Hat(I, J) < BestMean - 8) continue;
					const double Hx = MinX + I * Cell - Ax, Hz = MinZ + J * Cell - Az;
					Sx += Hx; Sz += Hz; Sxx += Hx * Hx; Szz += Hz * Hz; Sxz += Hx * Hz; ++Hn;
				}
				float Deg = 0;
				FVector2f Mid2{float(Ax), float(Az)};
				if (Hn > 8)
				{
					const double Mx = Sx / Hn, Mz = Sz / Hn, Cxx = Sxx / Hn - Mx * Mx, Czz = Szz / Hn - Mz * Mz, Cxz = Sxz / Hn - Mx * Mz;
					Deg = float(FMath::RadiansToDegrees(.5 * FMath::Atan2(2 * Cxz, Cxx - Czz)));
					Mid2 += FVector2f(float(Mx), float(Mz));
				}
				if (Deg > 90) Deg -= 180; else if (Deg <= -90) Deg += 180;
				(Side == 0 ? Sheet.HighWest : Sheet.HighEast) = Mid2;
				(Side == 0 ? Sheet.HighWestDeg : Sheet.HighEastDeg) = Deg;
				(Side == 0 ? Sheet.bHighWest : Sheet.bHighEast) = true;
			}
		}
		Sheet.Millis = (FPlatformTime::Seconds() - Began) * 1000.0;
		Sheet.bBuilt = true;
	}

	const FReliefSheet& Relief()
	{
		FReliefSheet& Sheet = ReliefSheet();
		const bool bHills = S47Relief::Active();
		if (!Sheet.bBuilt || Sheet.bWithHills != bHills)
		{
			Sheet.bWithHills = bHills;
			BuildRelief(Sheet, [](double X, double Z) { return S47FieldMap::LandHeight(X, Z); }, S47OpenLand::RimX0, S47OpenLand::RimZ0, S47OpenLand::RimX1, S47OpenLand::RimZ1, ReliefCell);
			UE_LOG(LogS47FieldMap, Display, TEXT("S47: survey map contours: %d lines, %d labels, %d spot heights, %d washes, playa %.0f m, high ground %s%s, %.0f to %.0f ft, %.0f ms (relief %s)"),
				Sheet.Lines.Num(), Sheet.Labels.Num(), Sheet.Spots.Num(), Sheet.Streams.Num(), Sheet.PlayaR, Sheet.bHighWest ? TEXT("west ") : TEXT(""), Sheet.bHighEast ? TEXT("east") : TEXT(""), FeetOf(Sheet.Low), FeetOf(Sheet.High), Sheet.Millis, bHills ? TEXT("on") : TEXT("off"));
		}
		return Sheet;
	}

	bool CountyMapActive(const US47Main* Mn)
	{
		return Mn && Mn->Web && S47CountyMap::IsCountyE(Mn->Web->GetWorld());
	}

	FVector2D WorldUEToSheet(const FVector& WorldUE)
	{
		const FVector Three = S47Three::ToThree(WorldUE);
		double Rx = Three.X, Rz = Three.Z;
		S47OpenLand::RoadOf(TEXT("saro"), Three.X, Three.Z, Rx, Rz);
		return FVector2D(Rx, Rz);
	}

	FVector SheetToWorldUE(double SheetX, double SheetZ, double ZCm = 0.0)
	{
		const FVector Three = S47OpenLand::FromRoad(TEXT("saro"), SheetX, SheetZ);
		return FVector(Three.X * 100.0, Three.Z * 100.0, ZCm);
	}

	struct FCountyReliefCache
	{
		TWeakObjectPtr<UWorld> World;
		FBox2D Bounds = FBox2D(ForceInit);
		FReliefSheet Sheet;
	};
	FCountyReliefCache& CountyReliefCache() { static FCountyReliefCache Kept; return Kept; }

	const FReliefSheet& CountyRelief(UWorld* World, const FBox2D& Bounds)
	{
		FCountyReliefCache& Cache = CountyReliefCache();
		if (!World) return Cache.Sheet;
		if (!Cache.Sheet.bBuilt || Cache.World.Get() != World || !Cache.Bounds.Min.Equals(Bounds.Min, 100.0) || !Cache.Bounds.Max.Equals(Bounds.Max, 100.0))
		{
			const double Span = FMath::Max(Bounds.Max.X - Bounds.Min.X, Bounds.Max.Y - Bounds.Min.Y);
			const double Cell = FMath::Clamp(Span / 64.0, 40.0, 120.0);
			FCollisionQueryParams Params(TEXT("S47CountyMapContours"), false);
			BuildRelief(Cache.Sheet, [World, &Params](double X, double Z) -> double
			{
				FHitResult Hit;
				const FVector Start = SheetToWorldUE(X, Z, 200000.0);
				const FVector End = SheetToWorldUE(X, Z, -50000.0);
				return World->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, Params)
					? double(Hit.ImpactPoint.Z) / 100.0
					: 0.0;
			}, Bounds.Min.X, Bounds.Min.Y, Bounds.Max.X, Bounds.Max.Y, Cell);
			Cache.World = World;
			Cache.Bounds = Bounds;
			UE_LOG(LogS47FieldMap, Display, TEXT("S47: survey map Caliche_E contours: %d lines, %d labels, %d spots, %d streams (cell %.0f m, %.0f ms)"),
				Cache.Sheet.Lines.Num(), Cache.Sheet.Labels.Num(), Cache.Sheet.Spots.Num(), Cache.Sheet.Streams.Num(), Cell, Cache.Sheet.Millis);
		}
		return Cache.Sheet;
	}

	// ---------- drawing ----------
	struct FPen
	{
		FSlateWindowElementList& Out;
		const FGeometry& Page;
		void Lines(const TArray<FVector2f>& Pts, const FLinearColor& Col, float Thick, int32 Layer) const
		{
			if (Pts.Num() >= 2) FSlateDrawElement::MakeLines(Out, Layer, Page.ToPaintGeometry(), Pts, ESlateDrawEffect::None, Col, true, Thick);
		}
		// Dashes along a line, the pattern on, off, on... Only the stretch inside the frame (and a little round it) is drawn: the
		// rest only moves the pattern on, so a fence many miles long costs nothing where it is off the sheet.
		// bFramed: kept inside the map's frame (the legend's own samples are not).
		void Dashed(const TArray<FVector2f>& Pts, const FLinearColor& Col, float Thick, int32 Layer, const TArray<float>& Pattern, bool bFramed = true) const
		{
			if (Pts.Num() < 2 || Pattern.Num() < 2) { Lines(Pts, Col, Thick, Layer); return; }
			float Cycle = 0;
			for (const float Piece : Pattern) Cycle += Piece;
			if (Cycle <= 0) { Lines(Pts, Col, Thick, Layer); return; }
			float Phase = 0;
			for (int32 I = 1; I < Pts.Num(); ++I)
			{
				const FVector2f A = Pts[I - 1], B = Pts[I];
				const float Seg = FVector2f::Distance(A, B);
				if (Seg <= 0) continue;
				const FVector2f Dir = (B - A) / Seg;
				// Liang-Barsky against the frame grown by 10: [Tin, Tout] along this stretch is what shows.
				float Tin = 0, Tout = Seg;
				const float Pd[4] = { -Dir.X, Dir.X, -Dir.Y, Dir.Y };
				const float Grow = bFramed ? 10.f : 4000.f;
				const float Qd[4] = { A.X - (float(FrameL) - Grow), (float(FrameR) + Grow) - A.X, A.Y - (float(FrameT) - Grow), (float(FrameB) + Grow) - A.Y };
				bool bShows = true;
				for (int32 K = 0; K < 4 && bShows; ++K)
				{
					if (FMath::IsNearlyZero(Pd[K])) { bShows = Qd[K] >= 0; continue; }
					const float Cut = Qd[K] / Pd[K];
					if (Pd[K] < 0) Tin = FMath::Max(Tin, Cut); else Tout = FMath::Min(Tout, Cut);
					bShows = Tin < Tout;
				}
				if (bShows)
				{
					float Pos = Tin, Ph = FMath::Fmod(Phase + Tin, Cycle);
					int32 Guard = 0;
					while (Pos < Tout && ++Guard < 4000)
					{
						// Which piece of the pattern this is, and how much of it is left.
						float Acc = 0; int32 K = 0;
						while (K < Pattern.Num() - 1 && Acc + Pattern[K] <= Ph) { Acc += Pattern[K]; ++K; }
						const float Step = FMath::Max(.01f, FMath::Min(Acc + Pattern[K] - Ph, Tout - Pos));
						if (K % 2 == 0) FSlateDrawElement::MakeLines(Out, Layer, Page.ToPaintGeometry(), TArray<FVector2f>{ A + Dir * Pos, A + Dir * (Pos + Step) }, ESlateDrawEffect::None, Col, true, Thick);
						Pos += Step; Ph = FMath::Fmod(Ph + Step, Cycle);
					}
				}
				Phase = FMath::Fmod(Phase + Seg, Cycle);
			}
		}
		void Fill(const FVector2f& Min, const FVector2f& Size, const FLinearColor& Col, int32 Layer) const
		{
			FSlateDrawElement::MakeBox(Out, Layer, Page.ToPaintGeometry(Size, FSlateLayoutTransform(Min)), FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, Col);
		}
		TArray<FVector2f> Circle(const FVector2f& Centre, float Radius, int32 Sides = 24) const
		{
			TArray<FVector2f> Pts;
			for (int32 I = 0; I <= Sides; ++I) { const float A = 2.f * PI * I / Sides; Pts.Add(Centre + FVector2f(FMath::Cos(A), FMath::Sin(A)) * Radius); }
			return Pts;
		}
		// A filled triangle as a fan of strokes from its tip across its base.
		void Triangle(const FVector2f& Tip, const FVector2f& BaseA, const FVector2f& BaseB, const FLinearColor& Col, int32 Layer) const
		{
			const int32 Strokes = FMath::Clamp(int32(FVector2f::Distance(BaseA, BaseB) / 1.2f), 4, 40);
			for (int32 I = 0; I <= Strokes; ++I) Lines({ Tip, FMath::Lerp(BaseA, BaseB, float(I) / Strokes) }, Col, 1.8f, Layer);
			Lines({ Tip, BaseA, BaseB, Tip }, Col, 1.4f, Layer);
		}
		static FVector2f Measure(const FString& Words, const FSlateFontInfo& Font)
		{
			if (!FSlateApplication::IsInitialized()) return FVector2f(float(Words.Len()) * Font.Size * .55f, Font.Size * 1.2f);
			return FVector2f(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Words, Font));
		}
		// Text with its anchor at (AlignX, AlignY) of its box (0 left or top, .5 middle, 1 right or bottom), turned Deg about its
		// middle, on a paper halo when asked: what keeps a name readable over the contours.
		FVector2f Text(const FString& Words, const FVector2f& At, const FSlateFontInfo& Font, const FLinearColor& Col, int32 Layer, float AlignX = 0, float AlignY = .5f, bool bHalo = false, float Deg = 0) const
		{
			const FVector2f Size = Measure(Words, Font);
			const FVector2f TopLeft = At - FVector2f(Size.X * AlignX, Size.Y * AlignY);
			const FSlateRenderTransform Turn(FQuat2f(FMath::DegreesToRadians(Deg)));
			if (bHalo)
			{
				const FVector2f HaloSize = Size + FVector2f(6, 0);
				const FLinearColor Under = Paper();
				FSlateDrawElement::MakeBox(Out, Layer, Page.ToPaintGeometry(HaloSize, FSlateLayoutTransform(TopLeft - FVector2f(3, 0)), Turn, FVector2f(.5f, .5f)), FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, FLinearColor(Under.R, Under.G, Under.B, .82f));
			}
			FSlateDrawElement::MakeText(Out, Layer + 1, Page.ToPaintGeometry(Size, FSlateLayoutTransform(TopLeft), Turn, FVector2f(.5f, .5f)), Words, Font, ESlateDrawEffect::None, Col);
			return Size;
		}
	};

	FSlateFontInfo Printed(float Px) { return S47Style::FontRaw(TEXT("Oswald-Regular.ttf"), Px); } // drawn on the zoomed map: no UI text size
	FSlateFontInfo Small(float Px) { return FCoreStyle::GetDefaultFontStyle("Regular", int32(Px)); }
	FSlateFontInfo Italic(float Px) { return FCoreStyle::GetDefaultFontStyle("Italic", int32(Px)); }
	FSlateFontInfo Pencil(float Px) { return S47Style::FontRaw(TEXT("ReenieBeanie-Regular.ttf"), Px); }

	// Where a line from the middle of the frame towards P leaves it (inset): the edge arrow for one off the sheet.
	FVector2D EdgeToward(const FVector2D& Page, double Inset)
	{
		const FVector2D Middle(FrameMidX, FrameMidY), D = Page - Middle;
		double Cut = 1;
		if (D.X > 0) Cut = FMath::Min(Cut, (FrameR - Inset - Middle.X) / D.X);
		if (D.X < 0) Cut = FMath::Min(Cut, (FrameL + Inset - Middle.X) / D.X);
		if (D.Y > 0) Cut = FMath::Min(Cut, (FrameB - Inset - Middle.Y) / D.Y);
		if (D.Y < 0) Cut = FMath::Min(Cut, (FrameT + Inset - Middle.Y) / D.Y);
		return Middle + D * FMath::Max(0., Cut);
	}
	// The part of a page segment inside the frame: false when none of it is.
	bool ClipToFrame(FVector2D& A, FVector2D& B)
	{
		double In = 0, Out = 1;
		const FVector2D D = B - A;
		const double Pd[4] = { -D.X, D.X, -D.Y, D.Y }, Qd[4] = { A.X - FrameL, FrameR - A.X, A.Y - FrameT, FrameB - A.Y };
		for (int32 I = 0; I < 4; ++I)
		{
			if (FMath::IsNearlyZero(Pd[I])) { if (Qd[I] < 0) return false; continue; }
			const double Cut = Qd[I] / Pd[I];
			if (Pd[I] < 0) In = FMath::Max(In, Cut); else Out = FMath::Min(Out, Cut);
			if (In > Out) return false;
		}
		const FVector2D A0 = A;
		A = A0 + D * In; B = A0 + D * Out;
		return true;
	}
	FString YardsOrMiles(double Metres)
	{
		const double Yards = Metres / .9144;
		if (Yards < 1500) return FString::Printf(TEXT("%d yards"), FMath::Max(10, FMath::RoundToInt32(Yards / 10) * 10));
		return FString::Printf(TEXT("%.1f miles"), Metres / MileM);
	}
}

// ---------- where things are on the land ----------

bool S47FieldMap::OnSheet(const FString& Area, double X, double Z, double Yaw, double& OutX, double& OutZ, double& OutHeading)
{
	FString Leg = Area;
	double Ax = X, Az = Z;
	if (Area == TEXT("room6"))
	{
		// Room 6's inside is built far off on its own: on the sheet it is the motel's row of rooms.
		const S47Geo::FRect& Court = S47Geo::MOTEL_RECT();
		Leg = TEXT("saro"); Ax = (Court.MinX + Court.MaxX) * .5; Az = (Court.MinZ + Court.MaxZ) * .5;
	}
	double Rx = 0, Rz = 0;
	if (!S47OpenLand::RoadOf(Leg, Ax, Az, Rx, Rz)) return false;
	// The way the yaw points (-sin, -cos in the area's x and z), through the same terms, a metre on.
	double Fx = 0, Fz = 0;
	S47OpenLand::RoadOf(Leg, Ax - FMath::Sin(Yaw), Az - FMath::Cos(Yaw), Fx, Fz);
	OutX = Rx; OutZ = Rz;
	OutHeading = FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(Fx - Rx, -(Fz - Rz))) + 720.0, 360.0);
	return true;
}

bool S47FieldMap::Me(const US47Main* M, double& OutX, double& OutZ, double& OutHeading, FString& OutArea, bool& bOutDriving)
{
	bOutDriving = false;
	if (!M || !M->Player || !M->Web) return false;
	OutArea = M->Web->Area();
	// At the wheel: the cab, in the area the drive is in.
	if (M->World && M->World->bDriving)
		if (const FS47Truck* Cab = M->World->CabTruck())
		{
			bOutDriving = true;
			return OnSheet(OutArea, Cab->Position.X, Cab->Position.Z, Cab->Rotation.Y, OutX, OutZ, OutHeading);
		}
	return OnSheet(OutArea, M->Player->Pos.X, M->Player->Pos.Z, M->Player->Yaw, OutX, OutZ, OutHeading);
}

bool S47FieldMap::Truck(const US47Main* M, double& OutX, double& OutZ, double& OutHeading)
{
	if (!M || !M->World || M->World->bDriving) return false;
	const S47J::FObj Kept = M->World->TruckSave();
	if (!Kept.IsValid()) return false;
	const S47J::FObj Pose = S47J::Obj(Kept, TEXT("pose"));
	if (!Pose.IsValid()) return false;
	return OnSheet(S47J::Str(Kept, TEXT("area")), S47J::Num(Pose, TEXT("x")), S47J::Num(Pose, TEXT("z")), S47J::Num(Pose, TEXT("h")), OutX, OutZ, OutHeading);
}

void S47FieldMap::GatherJobs(US47Main* M, FS47MapView& V)
{
	if (!M || !M->Freeform) return;
	FS47FreeformSession& Fs = *M->Freeform;
	// Each job by its key (S47FieldMapLocal::FJobLedger): what was here last time and is gone now is struck through.
	TArray<TPair<FString, FS47MapJob>> Now;
	const auto Put = [&V, &Now](const FString& Key, double X, double Z, const FString& Text)
	{
		FS47MapJob Job; Job.X = X; Job.Z = Z; Job.Text = Text;
		V.Jobs.Add(Job);
		Now.Add(TPair<FString, FS47MapJob>(Key, Job));
	};
	const auto Write = [&Put](const FString& Key, const FString& Area, double X, double Z, const FString& Text)
	{
		double Rx = 0, Rz = 0, Hd = 0;
		if (OnSheet(Area, X, Z, 0, Rx, Rz, Hd)) Put(Key, Rx, Rz, Text);
	};
	// PLAY2-REPAIR-20261124 (s47.loop.RepairRow): the repair chosen on the ARRAY PC says so at its dish
	const FString Repair = Fs.RepairPicked();
	// A dish that is down, by its number.
	if (Fs.Field && Fs.Field->HasArrayFault() && M->Web)
		for (int32 I = 0; I < M->Web->DishCount(); ++I)
			if (M->Web->DishId(I) == Fs.Field->ServiceDishId()) { Write(TEXT("fault:") + Fs.Field->ServiceDishId(), TEXT("saro"), M->Web->DishX(I), M->Web->DishZ(I), Fs.Field->ServiceDishId() + (Repair == TEXT("relay") ? TEXT(": your repair") : TEXT(" drive fault"))); break; }
	// a chosen branch that is not the station goal's next one: its junction, by its number
	if (const FS47ArrayWear::FBranch* Chosen = !Repair.IsEmpty() && Repair != TEXT("relay") && Fs.Field ? FS47ArrayWear::Branch(Repair) : nullptr; Chosen && M->Web && Chosen != Fs.Field->ArrayWear().NextBranch())
		for (int32 I = 0; I < M->Web->DishCount(); ++I)
			if (M->Web->DishId(I) == Chosen->Junction) { Write(FString(TEXT("mend:")) + Chosen->Junction, TEXT("saro"), M->Web->DishX(I), M->Web->DishZ(I), FString::Printf(TEXT("%s: your repair, the %s"), Chosen->Junction, *FString(Chosen->Title).ToLower())); break; }
	// D45-20261110 (Tom: told to repair S-13, and it was not on the map): the station goal's junction, by its number. Only the next
	// branch, so the sheet stays clean; the fault lamp on its box says the same out there.
	if (Fs.Field && Fs.Field->ArrayWear().bActive && M->Web)
		if (const FS47ArrayWear::FBranch* Goal = Fs.Field->ArrayWear().NextBranch())
			for (int32 I = 0; I < M->Web->DishCount(); ++I)
				if (M->Web->DishId(I) == Goal->Junction)
				{
					const FString Mend = FString::Printf(TEXT("%s: %s the %s%s"), Goal->Junction, Repair == Goal->Id ? TEXT("your repair,") : TEXT("mend"), *FString(Goal->Title).ToLower(), FS47FreeformSession::GoalWaits(Fs.Clock()) ? TEXT(", by daylight") : TEXT(""));
					Write(FString(TEXT("mend:")) + Goal->Junction, TEXT("saro"), M->Web->DishX(I), M->Web->DishZ(I), Mend);
					break;
				}
	// BURST-FOLLOW-20261115 (Tom: «Når det kommer noe man skal ut i feltet for, må det gis klar beskjed og stå på NOW-lista»): lights
	// reported at a place (NOW: «Reported: lights at ...») are written in at that place until they have been looked at.
	if (Fs.Director && Fs.EventPlaces && !Fs.Director->ReportDone())
		if (const FS47EventPlace* Lit = Fs.EventPlaces->Find(Fs.Director->ReportedPlace())) Put(TEXT("reported"), Lit->X, Lit->Z, TEXT("reported: look here"));
	// MISSION-ALDERETE-20261115: where the planned mission sends the player now (the windmill, the farm, the barn, SARO for the report).
	const FS47FreeformSession::FErrand Lead = Fs.MainFieldLead();
	bool bMissionMarksLead = false;
	if (Fs.Director)
	{
		double Mx = 0, Mz = 0;
		FString Mt;
		if (Fs.Director->MissionMark(Mx, Mz, Mt))
		{
			bMissionMarksLead = Lead.bPlace && FVector2D::Distance(FVector2D(Mx, Mz), FVector2D(Lead.X, Lead.Z)) < 40.;
			const auto* Shack = FS47Places::Def(TEXT("shack"));
			const bool bPendingShack = Shack && Fs.LineShackWaitsForLanding() && FVector2D::Distance(FVector2D(Mx, Mz), FVector2D(Shack->X, Shack->Z)) < 40.;
			const bool bSide = Lead.IsSet() || bPendingShack;
			const FString Label = bMissionMarksLead ? TEXT("main lead: ") + Lead.Place : bSide ? TEXT("side lead: ") + Mt : Mt;
			Put(TEXT("mission"), Mx, Mz, Label);
		}
	}
	if (Lead.bPlace && !bMissionMarksLead) Put(TEXT("main-lead"), Lead.X, Lead.Z, TEXT("main lead: ") + Lead.Place);
	// The feeder, when the station's power is off.
	if (Fs.PowerFault() && Fs.EventPlaces)
		if (const FS47EventPlace* Feeder = Fs.EventPlaces->Find(TEXT("feeder"))) Put(TEXT("feeder"), Feeder->EntryX, Feeder->EntryZ, TEXT("fix the feeder"));
	// CASE-TOKENS-20261202 (s47.case.Tokens): what a concluded case's access opened, written in at its place until it is used
	if (Fs.EventPlaces)
		for (const S47CaseTokens::FMark& Mark : S47CaseTokens::Marks(Fs))
			if (const FS47EventPlace* At = Fs.EventPlaces->Find(Mark.Place)) Put(Mark.Key, At->EntryX, At->EntryZ, Mark.Text);
	// TOMTEST-20261125 (Tom, 0.9.208: "WORTH A LOOK: The remote feeder on the county road, after midnight" on tonight's note, and no
	// mark on the map to find it by): the WORTH A LOOK rows with a place of their own are written in at it while they are open and
	// not yet looked at (the mystery trail's feeder; the shoulder where the sheriff's car sat), and go when they are done or past noon.
	// Nothing is saved: the rows' own state is. s47.map.WorthALookMark 0: as before.
	if (S47FieldMapLocal::CvWorthALookMark.GetValueOnGameThread() != 0)
	{
		if (Fs.Director && Fs.EventPlaces && !Fs.PowerFault())
			for (const TPair<FString, bool>& Row : Fs.Director->MysteryTrailRows())
				if (!Row.Value && Row.Key.Contains(TEXT("remote feeder")))
					if (const FS47EventPlace* Feeder = Fs.EventPlaces->Find(TEXT("feeder"))) Put(TEXT("look:feeder"), Feeder->EntryX, Feeder->EntryZ, TEXT("worth a look: the feeder"));
		FVector Shoulder;
		if (M->HighwayUfo && M->HighwayUfo->LookMark(Fs.Clock(), Shoulder)) Write(TEXT("look:shoulder"), TEXT("road"), Shoulder.X, Shoulder.Z, TEXT("worth a look: the shoulder"));
	}
	// The round's stops left today.
	if (Fs.Round && Fs.Field)
	{
		const FString Due = Fs.Round->TaskLine();
		if (!Due.IsEmpty())
			for (const FString& Stop : FS47DayRound::StopsFor(Fs.Seed(), Fs.Day()))
			{
				const FString Name = FS47DayRound::StopName(Stop);
				if (!Due.Contains(Name)) continue;
				const FVector At = Fs.Field->InteractionPoint(Stop);
				if (!At.IsZero()) Write(TEXT("round:") + Stop, TEXT("saro"), At.X, At.Z, TEXT("round: ") + Name);
			}
	}
	// Observing work waiting at OPS, and Ward's paper in the tray.
	{
		// TASKS-TEN-20261113 (change 4): the cards up now, as the HUD and the note count them (CardsUp)
		const int32 Waiting = Fs.CardsUp();
		FString Ops;
		if (Waiting > 0) Ops = FString::Printf(TEXT("OPS: %d job %s up"), Waiting, Waiting == 1 ? TEXT("card") : TEXT("cards"));
		if (Fs.Predecessor && !Fs.Predecessor->TaskLine().IsEmpty() && Fs.Predecessor->TaskLine().Contains(TEXT("tray"))) Ops += Ops.IsEmpty() ? FString(TEXT("OPS: letter in the tray")) : FString(TEXT(", letter in the tray"));
		if (!Ops.IsEmpty()) Write(TEXT("ops"), TEXT("saro"), 0, 0, Ops);
	}
	// The mailbox's flag.
	// TASKS-TEN-20261113 (change 3): and the post going out, its flag up for the carrier (no longer a row on tonight's list)
	if (Fs.Mail && (Fs.Mail->MailIn() || Fs.Mail->TaskLine().EndsWith(TEXT("the flag up for the carrier."))))
	{
		FString Area; double X = 0, Z = 0;
		if (Fs.Mail->WorldSpot(Area, X, Z)) Write(TEXT("mail"), Area, X, Z, Fs.Mail->MailIn() ? TEXT("mail in the box") : TEXT("mailbox: flag up for the carrier"));
	}
	// D48-20261110 (Tom, D46-24: told to leave the trip camera where the last record was kept, and the sheet did not say where): the
	// place to set it out while the land test is planned, then where it stands, until it is collected.
	if (Fs.TripCamera)
	{
		FVector2D Road; FString Title, CamArea; FVector CamAt;
		if (Fs.TripCamera->StandsAt(CamArea, CamAt)) Write(TEXT("tripcamera"), CamArea, CamAt.X, CamAt.Z, TEXT("Trip camera (set)"));
		else if (Fs.TripCamera->SetOutPlace(Road, Title)) Put(TEXT("tripcamera"), Road.X, Road.Y, TEXT("Trip camera: set it out here"));
	}
	// The truck, when it is in trouble where it stands.
	if (Fs.Care && Fs.Care->NeedsRescue())
	{
		const FString What = Fs.Care->Stuck() ? TEXT("truck: dig it out") : Fs.Care->Flat() ? TEXT("truck: change the wheel") : TEXT("truck: water the radiator");
		if (V.bTruck) Put(TEXT("truck"), V.TruckX, V.TruckZ, What);
		else if (V.bDriving && V.bMe) Put(TEXT("truck"), V.MeX, V.MeZ, What);
	}
	// MAP-20261108 (→ M3): the case's field test where it is done (the ladder, the gate, the field post), and the field logger out on
	// its post until it is fetched; both in SARO's own terms.
	if (Fs.CaseField)
	{
		FVector At; FString Label;
		if (Fs.CaseField->MapSpot(At, Label)) Write(TEXT("casetest"), TEXT("saro"), At.X, At.Z, Label);
	}
	if (Fs.Field && Fs.Field->FieldLogger().Site >= 0)
	{
		const FVector At = Fs.Field->InteractionPoint(TEXT("ff:logger-device"));
		Write(TEXT("logger"), TEXT("saro"), At.X, At.Z, Fs.Field->FieldLogger().bRecording ? TEXT("logger recording") : TEXT("logger: fetch it"));
	}
	// LOGGER-KISS-20261115 (Tom: «Hvordan sette ut logger??»): the two SARO field posts, a small mark each, while the logger is the
	// player's to set out; the one it stands at is the logger's own mark above. Never struck through as done (Hold "post:").
	if (Fs.Field && Fs.Field->LoggerAccess())
		for (int32 Post = 0; Post < 2; ++Post)
		{
			if (Fs.Field->FieldLogger().Site == Post) continue;
			const FVector At = Fs.Field->InteractionPoint(Post == 0 ? TEXT("ff:logger-a") : TEXT("ff:logger-b"));
			Write(FString::Printf(TEXT("post:%d"), Post), TEXT("saro"), At.X, At.Z, FString::Printf(TEXT("field post %d"), Post + 1));
		}
	S47FieldMapLocal::FJobLedger& Kept = S47FieldMapLocal::Ledger();
	TArray<FString> Hold;
	if (Fs.Round && Fs.Round->TaskLine().IsEmpty() && !Fs.Round->DoneToday()) Hold.Add(TEXT("round:"));
	Hold.Add(TEXT("post:"));
	if (Fs.Jobs().ContainsByPredicate([](const FS47FreeformSession::FJob& J) { return J.Stage != FS47FreeformSession::EJobStage::Filed && !J.bDuplicateRejected && J.CaseTest < 0; })) Hold.Add(TEXT("ops"));
	S47FieldMapLocal::Settle(Kept, Fs.Seed(), Fs.Day(), Now, Hold);
	for (const TPair<FString, FS47MapJob>& Done : Kept.Done) S47FieldMapLocal::AddDone(V, Done.Value);
}

FString S47FieldMap::KeyWords(int32 Row)
{
	return Row == 0 ? FString(TEXT("work to do")) : Row == 1 ? FString(TEXT("to look into")) : FString(TEXT("done"));
}

FString S47FieldMap::Compass(double Deg)
{
	static const TCHAR* const Points[] = { TEXT("north"), TEXT("north-northeast"), TEXT("northeast"), TEXT("east-northeast"), TEXT("east"), TEXT("east-southeast"), TEXT("southeast"), TEXT("south-southeast"),
		TEXT("south"), TEXT("south-southwest"), TEXT("southwest"), TEXT("west-southwest"), TEXT("west"), TEXT("west-northwest"), TEXT("northwest"), TEXT("north-northwest") };
	const double D = FMath::Fmod(FMath::Fmod(Deg, 360.0) + 360.0, 360.0);
	return Points[int32(FMath::RoundToDouble(D / 22.5)) % 16];
}

// D45-20261110: the slip's circle in the view's marks (S47UI.h stays as it is): Kind, the label, the centre and radius, checked, the words.
void S47FieldMap::AddSlipCircle(FS47MapView& V, const FSlipCircle& C)
{
	if (!FMath::IsFinite(C.X) || !FMath::IsFinite(C.Z) || !(C.R > 0)) return;
	FS47MapMark Mk; Mk.Kind = TEXT("slip_circle"); Mk.Line = C.Label; Mk.Clock = C.Fade;
	FS47MapAt At; At.Spot = C.Where; At.T = C.X; At.M = C.Z; At.Mi = C.R; At.bT = C.bChecked; At.bM = C.bEmpty; At.bMi = C.bMissed; Mk.At = At;
	V.Marks.Add(Mk);
}

static TAutoConsoleVariable<int32> CVarMapDoneCircles(TEXT("s47.map.DoneCircles"), 1,
	TEXT("MAP-DONE-CIRCLES-20261124: 1 a circle whose place is found turns to a thin grey ring with its label struck through and is gone at the next 08:00; an unfound one stays red until it goes cold. 0 as before (pale red until noon)."));
bool S47FieldMap::DoneCirclesOn() { return CVarMapDoneCircles.GetValueOnAnyThread() != 0; }
double S47FieldMap::NextMorning(double T)
{
	if (!FMath::IsFinite(T) || T < 0) return -1;
	const double Eight = 8 * 3600.;
	return (FMath::FloorToDouble((T - Eight) / 86400.) + 1) * 86400. + Eight;
}
S47FieldMap::ECircleState S47FieldMap::CircleState(bool bDone, double DoneAt, double Now, double ColdAt)
{
	if (!bDone) return ColdAt < 0 || Now < ColdAt ? ECircleState::Red : ECircleState::Gone;
	const double Gone = NextMorning(DoneAt);
	return Gone > 0 && Now < Gone ? ECircleState::Grey : ECircleState::Gone;
}

bool S47FieldMap::IsBurstCircle(const FSlipCircle& C) { return C.Label.StartsWith(TEXT("Night ")) && C.Label.Contains(TEXT(" array, ")); }

int32 S47FieldMap::FramedCircle(const TArray<FSlipCircle>& Circles)
{
	int32 Slip = INDEX_NONE, Burst = INDEX_NONE;
	for (int32 I = 0; I < Circles.Num(); ++I) if (!Circles[I].bChecked && !Circles[I].bEmpty && !Circles[I].bMissed) (IsBurstCircle(Circles[I]) ? Burst : Slip) = I;
	return Slip != INDEX_NONE ? Slip : Burst;
}

TArray<S47FieldMap::FSlipCircle> S47FieldMap::SlipCircles(const FS47MapView& V)
{
	TArray<FSlipCircle> Found;
	for (const FS47MapMark& Mk : V.Marks)
	{
		if (Mk.Kind != TEXT("slip_circle") || !Mk.At.IsSet()) continue;
		FSlipCircle C; C.X = Mk.At->T; C.Z = Mk.At->M; C.R = Mk.At->Mi; C.bChecked = Mk.At->bT; C.bEmpty = Mk.At->bM; C.bMissed = Mk.At->bMi; C.Where = Mk.At->Spot; C.Label = Mk.Line; C.Fade = float(Mk.Clock);
		Found.Add(C);
	}
	return Found;
}

// LOOP-DOSSIER-GIVES-20261113: a file's first logged place in the view's marks: Kind, the title, the point.
void S47FieldMap::AddFirstLogged(FS47MapView& V, const FFirstLogged& Logged)
{
	if (!FMath::IsFinite(Logged.X) || !FMath::IsFinite(Logged.Z) || Logged.Label.IsEmpty()) return;
	FS47MapMark Mk; Mk.Kind = TEXT("first_logged"); Mk.Line = Logged.Label;
	FS47MapAt At; At.Spot = Logged.Label; At.T = Logged.X; At.M = Logged.Z; Mk.At = At;
	V.Marks.Add(Mk);
}

TArray<S47FieldMap::FFirstLogged> S47FieldMap::FirstLogged(const FS47MapView& V)
{
	TArray<FFirstLogged> Found;
	for (const FS47MapMark& Mk : V.Marks)
		if (Mk.Kind == TEXT("first_logged") && Mk.At.IsSet()) { FFirstLogged Logged; Logged.X = Mk.At->T; Logged.Z = Mk.At->M; Logged.Label = Mk.Line; Found.Add(Logged); }
	return Found;
}

double S47FieldMap::RimReach(const FVector2D& O, double Deg)
{
	// D45-20261110: a slab clip on the rim's box, z running south; a ray from outside it gets nothing.
	if (!S47OpenLand::InRim(O.X, O.Y)) return 0;
	const double A = FMath::DegreesToRadians(Deg), Dx = FMath::Sin(A), Dz = -FMath::Cos(A);
	double Far = 1e7;
	if (Dx > 1e-9) Far = FMath::Min(Far, (S47OpenLand::RimX1 - O.X) / Dx); else if (Dx < -1e-9) Far = FMath::Min(Far, (S47OpenLand::RimX0 - O.X) / Dx);
	if (Dz > 1e-9) Far = FMath::Min(Far, (S47OpenLand::RimZ1 - O.Y) / Dz); else if (Dz < -1e-9) Far = FMath::Min(Far, (S47OpenLand::RimZ0 - O.Y) / Dz);
	return FMath::Max(0., Far);
}

double S47FieldMap::LandHeight(double X, double Z)
{
	double Y = S47FarmWorld::FloorRoad(X, Z);
	// The range stands over the land where its table says; past the table's edge HillAbove says so with a very large number.
	const double Above = S47Relief::HillAbove(X, Z);
	if (FMath::IsFinite(Above) && Above > 0 && Above < 4000)
	{
		const double Lifted = S47Relief::HillLift(X, Z);
		if (Above > Lifted) Y += Above - Lifted;
	}
	return FMath::IsFinite(Y) ? Y : 0.0;
}

double S47FieldMap::Feet(double Height) { return S47FieldMapLocal::FeetOf(Height); }

void S47FieldMap::DevScale(double NewScale)
{
	auto& Kept = S47FieldMapLocal::Memory();
	Kept.Scale = FMath::Clamp(NewScale, S47FieldMapLocal::ScaleLeast, S47FieldMapLocal::ScaleMost);
	Kept.LastMe = FVector2D(1e9, 1e9);
}

double S47FieldMap::Scale() { return S47FieldMapLocal::Memory().Scale; }

TArray<FString> S47FieldMap::Description(const FS47MapView& V)
{
	TArray<FString> Said;
	Said.Add(TEXT("A survey map of the land around SARO, the Caliche quadrangle, with your own pencil on it. Brown contour lines every 20 feet, red section lines a mile apart."));
	const US47Main* M = US47Main::Get(nullptr);
	const FS47EventPlaces* Places = M && M->Freeform ? M->Freeform->EventPlaces.Get() : nullptr;
	if (V.bMe)
	{
		FString Where;
		if (const FS47EventPlace* Close = Places ? Places->NearestTo(FVector2D(V.MeX, V.MeZ), 2500) : nullptr)
		{
			const double Dm = FVector2D::Distance(FVector2D(V.MeX, V.MeZ), FVector2D(Close->X, Close->Z));
			const double Az = FS47Places::AzimuthOf(Close->X, Close->Z, V.MeX, V.MeZ);
			Where = Dm < 40 ? FString::Printf(TEXT("at %s"), *Close->Title) : FString::Printf(TEXT("%s %s of %s"), *S47FieldMapLocal::YardsOrMiles(Dm), *Compass(Az), *Close->Title);
		}
		else Where = FString::Printf(TEXT("%s from SARO"), *S47FieldMapLocal::YardsOrMiles(FVector2D::Distance(FVector2D(V.MeX, V.MeZ), FVector2D(33, -300))));
		Said.Add(FString::Printf(TEXT("The red arrow is you, %s, facing %s%s."), *Where, *Compass(V.MeHeading), V.bDriving ? TEXT(", at the wheel") : TEXT("")));
	}
	else Said.Add(TEXT("You are off this sheet."));
	if (V.bTruck && V.bMe)
	{
		const double D = FVector2D::Distance(FVector2D(V.MeX, V.MeZ), FVector2D(V.TruckX, V.TruckZ));
		Said.Add(D < 15 ? FString(TEXT("The truck is right here.")) : FString::Printf(TEXT("The truck is %s %s of you."), *S47FieldMapLocal::YardsOrMiles(D), *Compass(FS47Places::AzimuthOf(V.MeX, V.MeZ, V.TruckX, V.TruckZ))));
	}
	TArray<FString> Pins;
	for (const FS47MapPin& Pin : V.Pins) Pins.Add((Pin.bHeard ? Pin.Label + TEXT(" (heard of)") : Pin.Label) + (Pin.bInSector ? TEXT(", inside a bearing") : TEXT("")));
	if (Pins.Num()) Said.Add(TEXT("Pencilled in: ") + FString::Join(Pins, TEXT(", ")) + TEXT("."));
	TArray<FString> Fixes, FromTruck;
	for (const FS47MapSector& Sec : V.Sectors) (Sec.bFrom ? FromTruck : Fixes).Add(FString::Printf(TEXT("%s about %03.0f degrees%s"), *Sec.Label, Sec.Az, Sec.Fade < .5f ? TEXT(", runs out at noon") : TEXT("")));
	if (Fixes.Num()) Said.Add(TEXT("Bearings from SARO: ") + FString::Join(Fixes, TEXT("; ")) + TEXT("."));
	// D45-20261110: each slip's circle said where it is, and whether it has been looked at
	for (const FSlipCircle& Cc : SlipCircles(V)) Said.Add(FString::Printf(TEXT("A pencilled circle %s (%s), %s."), *Cc.Where, *Cc.Label, Cc.bChecked ? TEXT("looked at") : Cc.bEmpty ? TEXT("nothing found") : Cc.bMissed ? TEXT("missed") : TEXT("not looked at yet")));
	// LOOP-DOSSIER-GIVES-20261113: where each file of the unknown was first logged
	{
		TArray<FString> Files;
		for (const FFirstLogged& Logged : FirstLogged(V)) Files.Add(Logged.Label);
		if (Files.Num()) Said.Add(TEXT("Pencilled where each was first logged: ") + FString::Join(Files, TEXT(", ")) + TEXT("."));
	}
	if (FromTruck.Num()) Said.Add(TEXT("Bearings from the truck: ") + FString::Join(FromTruck, TEXT(", ")) + TEXT("."));
	if (V.Crossings.Num()) Said.Add(FString::Printf(TEXT("%d place%s where two bearings cross, ringed."), V.Crossings.Num(), V.Crossings.Num() == 1 ? TEXT("") : TEXT("s")));
	TArray<FString> Work;
	for (const FS47MapJob& Job : V.Jobs) Work.Add(Job.Text);
	if (Work.Num()) Said.Add(TEXT("Written in by the places: ") + FString::Join(Work, TEXT("; ")) + TEXT("."));
	TArray<FString> Struck;
	for (const FS47MapJob& Job : S47FieldMapLocal::DoneJobs(V)) Struck.Add(Job.Text);
	if (Struck.Num()) Said.Add(TEXT("Struck through, done today: ") + FString::Join(Struck, TEXT("; ")) + TEXT("."));
	{
		int32 Own = 0; bool bDot = false, bOwnDot = false;
		for (const FS47MapNote& N : V.Notes) { Own += N.N > 0 ? 1 : 0; bDot |= N.bRead && N.N > 0; bOwnDot |= N.bRead && N.N <= 0; }
		if (Own) Said.Add(FString::Printf(TEXT("Your own marks: %d."), Own));
		if (bDot) Said.Add(TEXT("One of them has a dot you did not make.")); // N-78
		if (bOwnDot) Said.Add(TEXT("A dot where you did not mark anything."));
	}
	return Said;
}

// ---------- the widget ----------

void SS47FieldMap::Construct(const FArguments& InArgs)
{
	View = InArgs._View;
	Width = InArgs._Width;
	OnNote = InArgs._OnNote;
	auto& Kept = S47FieldMapLocal::Memory();
	Sc = Kept.Scale;
	Mid = Kept.Middle;
	SurveyWorld();
	// Opened after the player has moved: on them. Turned to another tab and back: where it was left.
	if (View.bMe && FVector2D::Distance(Kept.LastMe, FVector2D(View.MeX, View.MeZ)) > 1.0) CentreOnMe();
	Clamp();
	// D45-20261110 (Tom could not find the slip's mark): the first time the sheet opens after a new slip, it shows both the player (or
	// SARO) and the slip's circle, so the circle is there to be seen; after that it opens as it always has.
	{
		// MAP-D62-20261112 (Tom, d62: opened again on the road, the circle was nowhere on the sheet): the newest circle not yet stood in is
		// framed again whenever the sheet would open without it on it, not only the first time.
		const TArray<S47FieldMap::FSlipCircle> Circles = S47FieldMap::SlipCircles(View);
		const int32 Framed = S47FieldMap::FramedCircle(Circles); // TOM-BURST-20261117: a slip's or the mission's before the burst's
		const S47FieldMap::FSlipCircle* Newest = Framed != INDEX_NONE ? &Circles[Framed] : nullptr;
		const bool bOnSheet = Newest && S47FieldMapLocal::InFrame(ToPage(Newest->X, Newest->Z), 30);
		if (Newest && (Newest->Label != Kept.LastCircle || !bOnSheet))
		{
			Kept.LastCircle = Newest->Label;
			const FVector2D Here = View.bMe ? FVector2D(View.MeX, View.MeZ) : SaroAt, There(Newest->X, Newest->Z);
			Mid = (Here + There) * .5;
			const double Wide = FMath::Abs(There.X - Here.X) + 2 * Newest->R + 200, High = FMath::Abs(There.Y - Here.Y) + 2 * Newest->R + 200;
			Sc = FMath::Min(Sc, FMath::Min((S47FieldMapLocal::FrameR - S47FieldMapLocal::FrameL) / Wide, (S47FieldMapLocal::FrameB - S47FieldMapLocal::FrameT) / High));
			Clamp();
		}
	}
	// Out at night the sheet is read by a flashlight; indoors at SARO, under its lamps.
	if (const US47Main* Mn = US47Main::Get(nullptr); Mn && Mn->IsFreeform() && Mn->Freeform && Mn->Player && Mn->Web)
	{
		const double Hour = FMath::Fmod(Mn->Freeform->Clock(), 86400.0) / 3600.0;
		const bool bNight = Hour >= 20 || Hour < 5.5;
		const FVector EyeAt(Mn->Player->Pos.X, Mn->Player->FloorY + Mn->Player->Eye, Mn->Player->Pos.Z);
		const bool bUnderLamps = Mn->Web->Area() == TEXT("saro") && Mn->World && Mn->World->Indoors(EyeAt);
		NightDim = bNight && !bUnderLamps ? .35f : 0.f;
	}
}

FVector2D SS47FieldMap::ToPage(double X, double Z) const { return S47FieldMapLocal::Project(Mid, Sc, X, Z); }
FVector2D SS47FieldMap::ToRoad(const FVector2D& Page) const { return S47FieldMapLocal::Unproject(Mid, Sc, Page); }

void SS47FieldMap::Clamp()
{
	const double MinSc = bCountyE ? 0.06 : S47FieldMapLocal::ScaleLeast;
	Sc = FMath::Clamp(Sc, MinSc, S47FieldMapLocal::ScaleMost);
	if (bCountyE)
	{
		Mid.X = FMath::Clamp(Mid.X, CountyBounds.Min.X, CountyBounds.Max.X);
		Mid.Y = FMath::Clamp(Mid.Y, CountyBounds.Min.Y, CountyBounds.Max.Y);
	}
	else
	{
		Mid.X = FMath::Clamp(Mid.X, S47OpenLand::RimX0, S47OpenLand::RimX1);
		Mid.Y = FMath::Clamp(Mid.Y, S47OpenLand::RimZ0, S47OpenLand::RimZ1);
	}
	auto& Kept = S47FieldMapLocal::Memory();
	Kept.Middle = Mid; Kept.Scale = Sc;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SS47FieldMap::CentreOnMe()
{
	if (View.bMe)
	{
		Mid = FVector2D(View.MeX, View.MeZ);
		S47FieldMapLocal::Memory().LastMe = Mid;
	}
	else Mid = SaroAt;
	Clamp();
}

void SS47FieldMap::ZoomAbout(double Factor, const FVector2D& Page)
{
	const FVector2D Before = ToRoad(Page);
	const double MinSc = bCountyE ? 0.06 : S47FieldMapLocal::ScaleLeast;
	Sc = FMath::Clamp(Sc * Factor, MinSc, S47FieldMapLocal::ScaleMost);
	Mid += Before - ToRoad(Page);
	Clamp();
}

void SS47FieldMap::Note(const FVector2D& Road)
{
	if (!OnNote) return;
	View.Notes = OnNote(Road.X, Road.Y, 14.0 / Sc);
	Invalidate(EInvalidateWidgetReason::Paint);
}

bool SS47FieldMap::Key(const FKey& K)
{
	const double Move = 90.0 / Sc;
	if (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up) { Mid.Y -= Move; Clamp(); return true; }
	if (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down) { Mid.Y += Move; Clamp(); return true; }
	if (K == EKeys::Left || K == EKeys::A || K == EKeys::Gamepad_DPad_Left) { Mid.X -= Move; Clamp(); return true; }
	if (K == EKeys::Right || K == EKeys::D || K == EKeys::Gamepad_DPad_Right) { Mid.X += Move; Clamp(); return true; }
	const FVector2D Middle(S47FieldMapLocal::FrameMidX, S47FieldMapLocal::FrameMidY);
	if (K == EKeys::Equals || K == EKeys::Add || K == EKeys::PageUp) { ZoomAbout(1.4, Middle); return true; }
	if (K == EKeys::Hyphen || K == EKeys::Subtract || K == EKeys::PageDown) { ZoomAbout(1.0 / 1.4, Middle); return true; }
	if (K == EKeys::Home || K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom || K == EKeys::Gamepad_LeftThumbstick) { CentreOnMe(); return true; }
	// PAD-ALDERETE-20261202 (FELT-0212: the map's mark was the right mouse button's, at the pointer, and the pad's only at the sheet's
	// middle): with s47.input.PadAll on a pad, R3 marks where the pad's right-stick pointer rests on the sheet, else the middle as before
	// (every face button and bumper is the notebook's here: A centres, B closes, X reads aloud, Y the board, LB/RB the tabs).
	if (K == EKeys::Gamepad_RightThumbstick && S47Gamepad::PadAll() && S47Gamepad::UsingGamepad())
	{
		const FGeometry& G = GetCachedGeometry();
		const double Sp = PageScale(G);
		const FVector2D Pointer = Sp > 0 ? FVector2D(G.AbsoluteToLocal(S47Gamepad::PointerAt())) / Sp : FVector2D(-1e9, -1e9);
		Note(S47FieldMapLocal::InFrame(Pointer) ? ToRoad(Pointer) : Mid);
		return true;
	}
	if (K == EKeys::X || K == EKeys::Insert || K == EKeys::Gamepad_RightThumbstick) { Note(Mid); return true; }
	return false;
}

void SS47FieldMap::Stick(const FKey& Axis, float Value)
{
	if (Axis == EKeys::Gamepad_LeftX) Pad.X = Value;
	else if (Axis == EKeys::Gamepad_LeftY) Pad.Y = Value;
}

void SS47FieldMap::Wheel(float Delta)
{
	ZoomAbout(FMath::Pow(1.25, double(Delta)), FVector2D(S47FieldMapLocal::FrameMidX, S47FieldMapLocal::FrameMidY));
}

void SS47FieldMap::Step(float Dt)
{
	const double L = Pad.Size();
	if (L <= .2) return;
	const FVector2D Way = Pad / L * FMath::Clamp((L - .2) / .8, 0.0, 1.0);
	// Up on the stick is north: up the page.
	Mid += FVector2D(Way.X, -Way.Y) * (520.0 / Sc) * FMath::Min(double(Dt), .05);
	Clamp();
}

FReply SS47FieldMap::OnMouseWheel(const FGeometry& G, const FPointerEvent& E)
{
	const FVector2D At = FVector2D(G.AbsoluteToLocal(E.GetScreenSpacePosition())) / PageScale(G);
	ZoomAbout(FMath::Pow(1.25, double(E.GetWheelDelta())), S47FieldMapLocal::InFrame(At) ? At : FVector2D(S47FieldMapLocal::FrameMidX, S47FieldMapLocal::FrameMidY));
	return FReply::Handled();
}

FReply SS47FieldMap::OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E)
{
	const FVector2D At = FVector2D(G.AbsoluteToLocal(E.GetScreenSpacePosition())) / PageScale(G);
	if (E.GetEffectingButton() == EKeys::RightMouseButton) { if (S47FieldMapLocal::InFrame(At)) Note(ToRoad(At)); return FReply::Handled(); }
	if (E.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
	bDrag = true; DragAt = At; DragMoved = 0;
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SS47FieldMap::OnMouseMove(const FGeometry& G, const FPointerEvent& E)
{
	if (!bDrag || !HasMouseCapture()) return FReply::Unhandled();
	const FVector2D At = FVector2D(G.AbsoluteToLocal(E.GetScreenSpacePosition())) / PageScale(G);
	const FVector2D By = At - DragAt;
	DragAt = At; DragMoved += float(By.Size());
	Mid -= By / Sc;
	Clamp();
	return FReply::Handled();
}

FReply SS47FieldMap::OnMouseButtonUp(const FGeometry& G, const FPointerEvent& E)
{
	if (E.GetEffectingButton() != EKeys::LeftMouseButton || !bDrag) return FReply::Unhandled();
	bDrag = false;
	return FReply::Handled().ReleaseMouseCapture();
}

FCursorReply SS47FieldMap::OnCursorQuery(const FGeometry& G, const FPointerEvent& E) const
{
	// MAP-D62-20261112 (Tom, d62: "the mouse disappears from the map"): the packaged game has no grab-hand cursor files, so the engine's
	// GrabHand drew nothing over the sheet; S47Theme::GrabCursor gives the hand that exists there (as the case board's does).
	return FCursorReply::Cursor(S47Theme::GrabCursor(bDrag));
}

void SS47FieldMap::SurveyWorld() const
{
	Blocks.Reset(); Dishes.Reset(); DishIds.Reset(); Paths.Reset(); Features.Reset(); CountyRoads.Reset(); CountyLabels.Reset();
	double Sx = 0, Sz = 0;
	if (S47OpenLand::RoadOf(TEXT("saro"), 9, 0, Sx, Sz)) { SaroAt = FVector2D(Sx, Sz); SaroZ = Sz; }
	const auto Block = [](const FString& Area, double XMin, double XMax, double ZMin, double ZMax) -> FBox2D
	{
		double Ax = 0, Az = 0, Bx = 0, Bz = 0;
		if (!S47OpenLand::RoadOf(Area, XMin, ZMin, Ax, Az) || !S47OpenLand::RoadOf(Area, XMax, ZMax, Bx, Bz)) return FBox2D(ForceInit);
		return FBox2D(FVector2D(FMath::Min(Ax, Bx), FMath::Min(Az, Bz)), FVector2D(FMath::Max(Ax, Bx), FMath::Max(Az, Bz)));
	};
	// SARO's own building is walls, not one solid block: the main block and its south rooms, the lab, the east wing, as the
	// site's rooms and the ground round them have it (manifest walks, saro-local).
	static const double SaroWalls[][4] = { { -6.75, 6.55, -5.95, 5.95 }, { -6.75, 2.65, 5.95, 11.15 }, { 12.65, 19.25, -6.05, 1.05 }, { 20.15, 39.05, -6.05, 5.95 } };
	for (const auto& W4 : SaroWalls) { const FBox2D B = Block(TEXT("saro"), W4[0], W4[1], W4[2], W4[3]); if (B.bIsValid) Blocks.Add({ B }); }
	US47Main* Mn = US47Main::Get(nullptr);
	AS47Web* Web = Mn ? Mn->Web.Get() : nullptr;
	bCountyE = S47FieldMapLocal::CountyMapActive(Mn);
	if (bCountyE)
	{
		if (Web)
		{
			for (int32 I = 0; I < Web->DishCount(); ++I)
			{
				double X = 0, Z = 0;
				if (S47OpenLand::RoadOf(TEXT("saro"), Web->DishX(I), Web->DishZ(I), X, Z)) { Dishes.Add(FVector2D(X, Z)); DishIds.Add(Web->DishId(I)); }
			}
			if (Web->HasWalkArea(TEXT("saro")))
				for (const FS47Rect& Rc : Web->ZonesMutable(TEXT("saro")))
				{
					if (!Rc.Id.StartsWith(TEXT("fSpine")) && !Rc.Id.StartsWith(TEXT("fRow")) && !Rc.Id.StartsWith(TEXT("fSpur"))) continue;
					const bool bLong = Rc.MaxX - Rc.MinX >= Rc.MaxZ - Rc.MinZ;
					const double Cx = (Rc.MinX + Rc.MaxX) * .5, Cz = (Rc.MinZ + Rc.MaxZ) * .5;
					double Ax = 0, Az = 0, Bx = 0, Bz = 0;
					if (bLong) { S47OpenLand::RoadOf(TEXT("saro"), Rc.MinX, Cz, Ax, Az); S47OpenLand::RoadOf(TEXT("saro"), Rc.MaxX, Cz, Bx, Bz); }
					else { S47OpenLand::RoadOf(TEXT("saro"), Cx, Rc.MinZ, Ax, Az); S47OpenLand::RoadOf(TEXT("saro"), Cx, Rc.MaxZ, Bx, Bz); }
					Paths.Add({ FVector2D(Ax, Az), FVector2D(Bx, Bz) });
				}
		}
		FBox2D Bounds(ForceInit);
		Bounds += SaroAt;
		for (const FVector2D& D : Dishes) Bounds += D;
		if (UWorld* World = Web ? Web->GetWorld() : nullptr)
		{
			for (TActorIterator<AActor> It(World); It; ++It)
			{
				AActor* Actor = *It;
				if (!IsValid(Actor)) continue;
				FString ActorName = Actor->GetName();
#if WITH_EDITOR
				const FString ActorLabel = Actor->GetActorLabel();
				if (!ActorLabel.IsEmpty()) ActorName = ActorLabel;
#endif
				if (!ActorName.Contains(TEXT("6B_Road"))) continue;
				const bool bPrimary = ActorName.Contains(TEXT("main"), ESearchCase::IgnoreCase)
					|| ActorName.Contains(TEXT("hwy"), ESearchCase::IgnoreCase)
					|| ActorName.Contains(TEXT("highway"), ESearchCase::IgnoreCase)
					|| ActorName.Contains(TEXT("caliche"), ESearchCase::IgnoreCase)
					|| ActorName.Contains(TEXT("saro"), ESearchCase::IgnoreCase);
				int32 HismPts = 0;
				TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Hisms;
				Actor->GetComponents(Hisms);
				for (UHierarchicalInstancedStaticMeshComponent* Hism : Hisms)
				{
					if (!IsValid(Hism) || Hism->ComponentTags.Contains(FName(TEXT("CountyBandShoulder")))) continue;
					const FString CompName = Hism->GetName();
					if (CompName.Contains(TEXT("Shoulder"), ESearchCase::IgnoreCase) || CompName.Contains(TEXT("Verge"), ESearchCase::IgnoreCase)) continue;
					FCountyRoad Seg;
					Seg.bPrimary = bPrimary;
					Seg.Name = ActorName;
					FVector2D PrevRaw = FVector2D::ZeroVector;
					bool bHasPrev = false;
					const int32 Count = Hism->GetInstanceCount();
					for (int32 I = 0; I < Count; ++I)
					{
						FTransform InstT;
						if (!Hism->GetInstanceTransform(I, InstT, true)) continue;
						const FVector2D Pt = S47FieldMapLocal::WorldUEToSheet(InstT.GetLocation());
						Bounds += Pt;
						++HismPts;
						if (!bHasPrev)
						{
							Seg.Pts.Add(Pt);
							PrevRaw = Pt;
							bHasPrev = true;
							continue;
						}
						if (FVector2D::DistSquared(Pt, PrevRaw) > 120.0 * 120.0)
						{
							if (Seg.Pts.Num() >= 1 && !Seg.Pts.Last().Equals(PrevRaw, 0.5)) Seg.Pts.Add(PrevRaw);
							if (Seg.Pts.Num() >= 2) CountyRoads.Add(MoveTemp(Seg));
							Seg = FCountyRoad();
							Seg.bPrimary = bPrimary;
							Seg.Name = ActorName;
							Seg.Pts.Add(Pt);
						}
						else if (Seg.Pts.IsEmpty() || FVector2D::DistSquared(Pt, Seg.Pts.Last()) >= 25.0 * 25.0)
						{
							Seg.Pts.Add(Pt);
						}
						PrevRaw = Pt;
					}
					if (bHasPrev && Seg.Pts.Num() >= 1 && !Seg.Pts.Last().Equals(PrevRaw, 0.5)) Seg.Pts.Add(PrevRaw);
					if (Seg.Pts.Num() >= 2) CountyRoads.Add(MoveTemp(Seg));
				}
				if (HismPts == 0)
				{
					TInlineComponentArray<UStaticMeshComponent*> Meshes;
					Actor->GetComponents(Meshes);
					FCountyRoad FallbackSeg;
					FallbackSeg.bPrimary = bPrimary;
					FallbackSeg.Name = ActorName;
					for (UStaticMeshComponent* MeshComp : Meshes)
					{
						if (!IsValid(MeshComp) || MeshComp->IsA<UHierarchicalInstancedStaticMeshComponent>()) continue;
						const FString CompName = MeshComp->GetName();
						if (CompName.Contains(TEXT("Shoulder"), ESearchCase::IgnoreCase) || CompName.Contains(TEXT("Verge"), ESearchCase::IgnoreCase)) continue;
						const FVector2D Pt = S47FieldMapLocal::WorldUEToSheet(MeshComp->GetComponentLocation());
						Bounds += Pt;
						if (FallbackSeg.Pts.IsEmpty() || FVector2D::DistSquared(Pt, FallbackSeg.Pts.Last()) >= 25.0 * 25.0) FallbackSeg.Pts.Add(Pt);
					}
					if (FallbackSeg.Pts.Num() >= 2) CountyRoads.Add(MoveTemp(FallbackSeg));
				}
			}
			CountyLabels.Add({ SaroAt, TEXT("SARO"), TEXT("Radio Observatory"), true, true });
			FTransform FuelT;
			if (S47CountyMap::FindLayerTransform(World, S47CountyMap::Fuel, FuelT))
			{
				const FVector2D FuelPt = S47FieldMapLocal::WorldUEToSheet(FuelT.TransformPosition(S47Three::ToUE(7976.7, 5.446, 2074.5)));
				CountyLabels.Add({ FuelPt, TEXT("C A L I C H E"), TEXT("Caliche Service"), true, false });
				Bounds += FuelPt;
				bool bAddedFuelBlock = false;
				if (ULevel* FuelLevel = S47CountyMap::FindLayer(World, S47CountyMap::Fuel))
				{
					for (AActor* Actor : FuelLevel->Actors)
					{
						if (!IsValid(Actor)) continue;
						TInlineComponentArray<UStaticMeshComponent*> Meshes;
						Actor->GetComponents(Meshes);
						for (UStaticMeshComponent* MeshComp : Meshes)
						{
							if (!IsValid(MeshComp) || !MeshComp->GetVisibleFlag() || !MeshComp->GetStaticMesh()) continue;
							const FString MeshName = MeshComp->GetStaticMesh()->GetName();
							if (MeshName.Contains(TEXT("Road"), ESearchCase::IgnoreCase) || MeshName.Contains(TEXT("Terrain"), ESearchCase::IgnoreCase)
								|| MeshName.Contains(TEXT("Ground"), ESearchCase::IgnoreCase) || MeshName.Contains(TEXT("Plane"), ESearchCase::IgnoreCase)
								|| MeshName.Contains(TEXT("Sky"), ESearchCase::IgnoreCase)) continue;
							const FBox BoxUE = MeshComp->Bounds.GetBox();
							const FVector SizeM = BoxUE.GetSize() / 100.0;
							if (SizeM.X < 3.5 || SizeM.Y < 3.5 || SizeM.X > 45.0 || SizeM.Y > 45.0) continue;
							const FVector2D P0 = S47FieldMapLocal::WorldUEToSheet(BoxUE.Min);
							const FVector2D P1 = S47FieldMapLocal::WorldUEToSheet(BoxUE.Max);
							const FBox2D Foot(FVector2D(FMath::Min(P0.X, P1.X), FMath::Min(P0.Y, P1.Y)),
								FVector2D(FMath::Max(P0.X, P1.X), FMath::Max(P0.Y, P1.Y)));
							Blocks.Add({ Foot, MeshName.Contains(TEXT("Church"), ESearchCase::IgnoreCase) });
							Bounds += Foot;
							bAddedFuelBlock = true;
						}
					}
				}
				if (!bAddedFuelBlock) Blocks.Add({ FBox2D(FuelPt - FVector2D(6, 8), FuelPt + FVector2D(6, 8)) });
			}
			FTransform RadioT;
			if (S47CountyMap::FindLayerTransform(World, S47CountyMap::Radio, RadioT))
			{
				const FVector2D RadioPt = S47FieldMapLocal::WorldUEToSheet(RadioT.TransformPosition(S47Three::ToUE(8025.0, 5.4, 2036.0)));
				CountyLabels.Add({ RadioPt, TEXT("1420 AM"), TEXT("Caliche Radio"), false, false });
				Blocks.Add({ FBox2D(RadioPt - FVector2D(5, 6), RadioPt + FVector2D(5, 6)) });
				Bounds += RadioPt;
			}
			// C2 landmarks & outposts baked into Caliche_E
			struct FCountyLandmark { const TCHAR* Name; const TCHAR* Sub; FVector UE; double HalfW; double HalfH; bool bBlock; };
			static const FCountyLandmark Landmarks[] = {
				{ TEXT("SUBSTATION"), TEXT("SARO Power"), FVector(55500.0, -109000.0, 9600.0), 10.0, 8.0, true },
				{ TEXT("SIERRA MOTOR COURT"), TEXT("Motel"), FVector(25800.0, 133000.0, 800.0), 18.0, 24.0, true },
				{ TEXT("CALICHE TUNNEL"), TEXT("West Portal"), FVector(12200.0, 155000.0, 750.0), 6.0, 6.0, true },
				{ TEXT("ESPERANZA MINE"), TEXT("Old Mines"), FVector(-156100.0, -103000.0, 11720.0), 10.0, 8.0, true },
				{ TEXT("UFO ROCK"), TEXT("East Mesa"), FVector(-4000.0, 8000.0, 12400.0), 8.0, 8.0, false },
				{ TEXT("TAFOYA FLAT"), TEXT("Lightning Field"), FVector(-134200.0, 143500.0, 1212.0), 10.0, 8.0, true },
				{ TEXT("TRAILER PARK"), TEXT(""), FVector(94000.0, 173000.0, 885.0), 28.0, 32.0, true },
				{ TEXT("ALDERETE RANCH"), TEXT(""), FVector(-116800.0, 33600.0, 2700.0), 14.0, 18.0, true },
				{ TEXT("OLD FARM"), TEXT(""), FVector(-54000.0, 124000.0, 1500.0), 18.0, 22.0, true },
				{ TEXT("TEST SITE"), TEXT("Field Station"), FVector(168000.0, 145000.0, 2576.0), 12.0, 10.0, true },
			};
			for (const FCountyLandmark& Lm : Landmarks)
			{
				const FVector2D Pt = S47FieldMapLocal::WorldUEToSheet(Lm.UE);
				CountyLabels.Add({ Pt, Lm.Name, Lm.Sub, false, false });
				if (Lm.bBlock) Blocks.Add({ FBox2D(Pt - FVector2D(Lm.HalfW, Lm.HalfH), Pt + FVector2D(Lm.HalfW, Lm.HalfH)) });
				Bounds += Pt;
			}
		}
		if (View.bMe) Bounds += FVector2D(View.MeX, View.MeZ);
		if (!Bounds.bIsValid) Bounds = FBox2D(FVector2D(-2200, -1400), FVector2D(2200, 3000));
		Bounds = Bounds.ExpandBy(450.0);
		const FVector2D BoundsSz = Bounds.GetSize();
		if (BoundsSz.X < 1200.0) { const double MidX = Bounds.GetCenter().X; Bounds.Min.X = MidX - 600.0; Bounds.Max.X = MidX + 600.0; }
		if (BoundsSz.Y < 1200.0) { const double MidY = Bounds.GetCenter().Y; Bounds.Min.Y = MidY - 600.0; Bounds.Max.Y = MidY + 600.0; }
		CountyBounds = Bounds;
		return;
	}
	// Mesa Diner is walls too (the diner area's colliders, road-local).
	Blocks.Add({ FBox2D(FVector2D(-28.05, 1990.95), FVector2D(-18.05, 2008.95)) });
	// Caliche's buildings, road-local, as the web export's town stood them (its colliders) and the native town and CalicheAccess
	// rebuilt them in place (the sheriff's room, for one: root -16 2106, footprint -10..0 by -6..6). Once a building can be walked
	// into, what stops a walker is only its walls, so the town is not left to the colliders below.
	const bool bConvent = S47Convent::Present();
	static const double TownBlocks[][4] = {
		{ -27, -17, 2066, 2078 }, { -27, -17.4, 2078, 2088 },   // the gas station
		{ -26, -16, 2100, 2112 }, { -25, -15, 2126, 2140 },     // the sheriff, the laundromat
		{ -29, -15, 2152, 2172 }, { -31, -15, 2190, 2214 },     // the Plaza, the feed store
		{ 20, 30, 2030, 2042 }, { 20.5, 29.5, 2058, 2070 },     // 1420 AM, the souvenir shop
		{ 24, 33, 2128, 2138 }, { 24.5, 32, 2152, 2161 }, { 25, 34, 2180, 2190 }, { -28, -19, 2236, 2246 } }; // the four houses
	for (const auto& T4 : TownBlocks) Blocks.Add({ FBox2D(FVector2D(T4[0], T4[2]), FVector2D(T4[1], T4[3])) });
	if (bConvent)
	{
		// CHURCH-COLONIAL-20261113: San Isidro stands as the mission church (nave 12 x 9 m, narrower sacristy 3 x 4.5 m behind it; cross on the nave).
		FBlock Nave; Nave.Box = FBox2D(FVector2D(21, 2091), FVector2D(33, 2100)); Nave.bChurch = true; Blocks.Add(Nave);
		Blocks.Add({ FBox2D(FVector2D(33, 2093.25), FVector2D(36, 2097.75)) });
	}
	else
	{
		Blocks.Add({ FBox2D(FVector2D(21, 2091), FVector2D(35, 2100)) }); // the white board church
	}
	// M4's temporary boxes (S47TownSites; the sheet is Freeform's): drawn as the buildings they stand for, from their one table.
	for (const FBox2D& Temp : S47TownSites::SolidFootprints(Web)) Blocks.Add({ Temp });
	if (S47FarmBuildings::Available()) for (const FBox2D& Plot : S47FarmBuildings::Plots()) Blocks.Add({ Plot });
	if (Web)
	{
		for (int32 I = 0; I < Web->DishCount(); ++I)
		{
			double X = 0, Z = 0;
			if (S47OpenLand::RoadOf(TEXT("saro"), Web->DishX(I), Web->DishZ(I), X, Z)) { Dishes.Add(FVector2D(X, Z)); DishIds.Add(Web->DishId(I)); }
		}
		// What stops a walker, where it is the size of a building: the town, the motel, STATION 01's hut, a shed. Not a wall, a
		// fence, a car or a chair, and not a dish's footing (the dish is drawn as itself).
		for (const TCHAR* Area : { TEXT("saro"), TEXT("road"), TEXT("diner"), TEXT("station01") })
		{
			if (!Web->HasWalkArea(Area)) continue;
			for (const FS47Rect& Rc : Web->CollidersMutable(Area))
			{
				if (!Rc.bEnabled) continue;
				const double Wide = Rc.MaxX - Rc.MinX, Deep = Rc.MaxZ - Rc.MinZ;
				if (FMath::Min(Wide, Deep) < 2.4 || Wide * Deep < 14 || FMath::Max(Wide, Deep) > 70) continue;
				const FBox2D B = Block(Area, Rc.MinX, Rc.MaxX, Rc.MinZ, Rc.MaxZ);
				if (!B.bIsValid || !S47OpenLand::InRim(B.GetCenter().X, B.GetCenter().Y)) continue;
				if (Dishes.ContainsByPredicate([&B](const FVector2D& D) { return FVector2D::Distance(D, B.GetCenter()) < 5; })) continue;
				if (Blocks.ContainsByPredicate([&B](const FBlock& K) { return K.Box.Min.Equals(B.Min, .3) && K.Box.Max.Equals(B.Max, .3); })) continue;
				Blocks.Add({ B });
			}
		}
		// The array's walks: the spine, the rows and the spurs to each dish, down their middles.
		if (Web->HasWalkArea(TEXT("saro")))
			for (const FS47Rect& Rc : Web->ZonesMutable(TEXT("saro")))
			{
				if (!Rc.Id.StartsWith(TEXT("fSpine")) && !Rc.Id.StartsWith(TEXT("fRow")) && !Rc.Id.StartsWith(TEXT("fSpur"))) continue;
				const bool bLong = Rc.MaxX - Rc.MinX >= Rc.MaxZ - Rc.MinZ;
				const double Cx = (Rc.MinX + Rc.MaxX) * .5, Cz = (Rc.MinZ + Rc.MaxZ) * .5;
				double Ax = 0, Az = 0, Bx = 0, Bz = 0;
				if (bLong) { S47OpenLand::RoadOf(TEXT("saro"), Rc.MinX, Cz, Ax, Az); S47OpenLand::RoadOf(TEXT("saro"), Rc.MaxX, Cz, Bx, Bz); }
				else { S47OpenLand::RoadOf(TEXT("saro"), Cx, Rc.MinZ, Ax, Az); S47OpenLand::RoadOf(TEXT("saro"), Cx, Rc.MaxZ, Bx, Bz); }
				Paths.Add({ FVector2D(Ax, Az), FVector2D(Bx, Bz) });
			}
	}
	const FS47EventPlaces* Catalogue = Mn && Mn->Freeform ? Mn->Freeform->EventPlaces.Get() : nullptr;
	if (Catalogue) if (const FS47EventPlace* Church = Catalogue->Find(TEXT("church")))
		for (FBlock& B : Blocks) if (B.Box.ExpandBy(4).IsInside(FVector2D(Church->EntryX, Church->EntryZ))) { B.bChurch = true; break; }
	// What a survey party would have put on the sheet years ago: the windmill, the stock tank, the mine and the line shack. Not
	// what anyone has found there since.
	const FS47Places* Land = Mn && Mn->Freeform ? Mn->Freeform->Places.Get() : nullptr;
	for (const TCHAR* Id : { TEXT("windmill"), TEXT("tank"), TEXT("mine"), TEXT("shack"), TEXT("trough") })
	{
		double X = 0, Z = 0;
		if (Land && Land->Spot(Id, X, Z)) Features.Add({ FVector2D(X, Z), Id });
		else if (const FS47Places::FDef* D = FS47Places::Def(Id)) Features.Add({ FVector2D(D->X, D->Z), Id });
	}
	if (Catalogue) if (const FS47EventPlace* Feeder = Catalogue->Find(TEXT("feeder"))) Features.Add({ FVector2D(Feeder->EntryX, Feeder->EntryZ), TEXT("feeder") });
}

int32 SS47FieldMap::OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	using namespace S47FieldMapLocal;
	const float Kp = float(G.GetLocalSize().X / 1200.0);
	const FGeometry Pg = G.MakeChild(FVector2f(1200.f, 800.f), FSlateLayoutTransform(Kp));
	const FPen Pen{ Out, Pg };
	// Layers: paper, relief and grid, water and roads, buildings, printed words, pencil, pencil words, you, the margin.
	const int32 LPaper = Layer, LRelief = Layer + 1, LRoad = Layer + 2, LBuilt = Layer + 4, LWords = Layer + 6, LPencil = Layer + 8, LPencilWords = Layer + 9, LYou = Layer + 11, LMargin = Layer + 13;
	Pen.Fill(FVector2f(0, 0), FVector2f(1200, 800), Paper(), LPaper);
	const auto OnPage = [this](double X, double Z) { return F2(ToPage(X, Z)); };
	const FVector2D ViewA = ToRoad(FVector2D(FrameL, FrameT)), ViewB = ToRoad(FVector2D(FrameR, FrameB));
	const FBox2D Shown(ViewA, ViewB);
	const auto Visible = [&Shown](double X, double Z, double Slack) { return X >= Shown.Min.X - Slack && X <= Shown.Max.X + Slack && Z >= Shown.Min.Y - Slack && Z <= Shown.Max.Y + Slack; };

	Out.PushClip(FSlateClippingZone(Pg.ToPaintGeometry(FVector2f(float(FrameR - FrameL), float(FrameB - FrameT)), FSlateLayoutTransform(FVector2f(float(FrameL), float(FrameT))))));
	const US47Main* PaintMain = US47Main::Get(nullptr);
	// Off the land: nothing surveyed. A little darker past the rim's fence.
	{
		const double BoundX0 = bCountyE ? CountyBounds.Min.X : S47OpenLand::RimX0;
		const double BoundZ0 = bCountyE ? CountyBounds.Min.Y : S47OpenLand::RimZ0;
		const double BoundX1 = bCountyE ? CountyBounds.Max.X : S47OpenLand::RimX1;
		const double BoundZ1 = bCountyE ? CountyBounds.Max.Y : S47OpenLand::RimZ1;
		const FVector2f A = OnPage(BoundX0, BoundZ0), B = OnPage(BoundX1, BoundZ1);
		const FLinearColor Beyond = Hue(0xe6dfcd);
		const float L0 = float(FrameL), T0f = float(FrameT), Wf = float(FrameR - FrameL);
		Pen.Fill(FVector2f(L0, T0f), FVector2f(Wf, FMath::Max(0.f, A.Y - T0f)), Beyond, LPaper);
		Pen.Fill(FVector2f(L0, B.Y), FVector2f(Wf, FMath::Max(0.f, float(FrameB) - B.Y)), Beyond, LPaper);
		Pen.Fill(FVector2f(L0, A.Y), FVector2f(FMath::Max(0.f, A.X - L0), B.Y - A.Y), Beyond, LPaper);
		Pen.Fill(FVector2f(B.X, A.Y), FVector2f(FMath::Max(0.f, float(FrameR) - B.X), B.Y - A.Y), Beyond, LPaper);
	}
	// Caliche's built-up tint, as a quadrangle shades a town.
	if (!bCountyE)
	{
		const auto& Town = S47RoadShape::TOWN();
		const FVector2f A = OnPage(Town.West, Town.Z0), B = OnPage(Town.East, Town.Z1);
		Pen.Fill(A, B - A, Hue(0xeab3a0, .38f), LPaper);
	}

	// ---- contours ----
	const FReliefSheet& Hills = (bCountyE && PaintMain && PaintMain->Web && PaintMain->Web->GetWorld())
		? CountyRelief(PaintMain->Web->GetWorld(), CountyBounds)
		: Relief();
	// The shaded relief: blocks of the grid, at least 12 page units a side, only where the slope turns from or to the light.
	if (Hills.GridW > 2)
	{
		const int32 Coarse = FMath::Max(1, FMath::CeilToInt(7.0 / (Hills.GridCell * Sc)));
		const double Step = Hills.GridCell * Coarse;
		const int32 I0 = FMath::Max(0, int32((Shown.Min.X - Hills.GridX) / Hills.GridCell) - Coarse), I1 = FMath::Min(Hills.GridW - 1, int32((Shown.Max.X - Hills.GridX) / Hills.GridCell) + Coarse);
		const int32 J0 = FMath::Max(0, int32((Shown.Min.Y - Hills.GridZ) / Hills.GridCell) - Coarse), J1 = FMath::Min(Hills.GridH - 1, int32((Shown.Max.Y - Hills.GridZ) / Hills.GridCell) + Coarse);
		const float Side = float(Step * Sc);
		for (int32 J = J0 - J0 % Coarse; J <= J1; J += Coarse) for (int32 I = I0 - I0 % Coarse; I <= I1; I += Coarse)
		{
			if (!Hills.Shade.IsValidIndex(J * Hills.GridW + I)) continue;
			const float Lit = Hills.Shade[J * Hills.GridW + I];
			if (FMath::Abs(Lit) < .06f) continue;
			const FVector2f Ctr = OnPage(Hills.GridX + I * Hills.GridCell, Hills.GridZ + J * Hills.GridCell);
			Pen.Fill(Ctr - FVector2f(Side, Side) * .5f, FVector2f(Side, Side), Lit < 0 ? Hue(0x5e4a36, FMath::Min(.13f, -Lit * .16f)) : Hue(0xfffaf0, FMath::Min(.14f, Lit * .17f)), LPaper);
		}
	}
	const bool bAll = Sc >= .24;
	for (const FContour& Line : Hills.Lines)
	{
		if (!Line.bIndex && !bAll) continue;
		if (Line.Box.Max.X < Shown.Min.X || Line.Box.Min.X > Shown.Max.X || Line.Box.Max.Y < Shown.Min.Y || Line.Box.Min.Y > Shown.Max.Y) continue;
		TArray<FVector2f> Pts;
		Pts.Reserve(Line.P.Num());
		const float Thin = Sc < .3 ? 3.f : 0.f; // fewer points where the sheet is small
		for (const FVector2f& Q : Line.P)
		{
			const FVector2f Sp = OnPage(Q.X, Q.Y);
			if (Pts.Num() && Thin > 0 && FVector2f::DistSquared(Pts.Last(), Sp) < Thin * Thin) continue;
			Pts.Add(Sp);
		}
		if (Pts.Num() < 2) Pts.Add(OnPage(Line.P.Last().X, Line.P.Last().Y));
		Pen.Lines(Pts, Line.bIndex ? Brown(.85f) : Brown(.45f), Line.bIndex ? 1.5f : .9f, LRelief);
	}
	TArray<FBox2f> Placed;
	const auto Room = [&Placed](const FVector2f& Ctr, const FVector2f& Extent)
	{
		const FBox2f Want(Ctr - Extent * .5f - FVector2f(4, 4), Ctr + Extent * .5f + FVector2f(4, 4));
		for (const FBox2f& Prev : Placed) if (Prev.Intersect(Want)) return false;
		Placed.Add(Want);
		return true;
	};
	if (Sc >= .16)
		for (const FContourLabel& Lb : Hills.Labels)
		{
			if (!Visible(Lb.At.X, Lb.At.Y, 0)) continue;
			const FString Txt = FString::FromInt(Lb.Ft);
			const FVector2f Ctr = OnPage(Lb.At.X, Lb.At.Y);
			if (Room(Ctr, FPen::Measure(Txt, Small(13)))) Pen.Text(Txt, Ctr, Small(13), Brown(1.f), LRelief, .5f, .5f, true, Lb.Deg);
		}
	if (Sc >= .14)
		for (const FHeightSpot& Spot : Hills.Spots)
		{
			if (!Visible(Spot.At.X, Spot.At.Y, 0)) continue;
			const FVector2f Ctr = OnPage(Spot.At.X, Spot.At.Y);
			Pen.Lines({ Ctr + FVector2f(-3, -3), Ctr + FVector2f(3, 3) }, Ink(), 1.2f, LRelief);
			Pen.Lines({ Ctr + FVector2f(-3, 3), Ctr + FVector2f(3, -3) }, Ink(), 1.2f, LRelief);
			Pen.Text(FString::FromInt(Spot.Ft), Ctr + FVector2f(6, 0), Small(13), Ink(), LRelief);
		}

	// ---- section lines and their numbers ----
	{
		const int32 C0 = FMath::FloorToInt((Shown.Min.X - TownshipX) / MileM), C1 = FMath::CeilToInt((Shown.Max.X - TownshipX) / MileM);
		const int32 R0 = FMath::FloorToInt((Shown.Min.Y - TownshipZ) / MileM), R1 = FMath::CeilToInt((Shown.Max.Y - TownshipZ) / MileM);
		for (int32 Cn = C0; Cn <= C1; ++Cn) { const double X = TownshipX + Cn * MileM; Pen.Lines({ OnPage(X, Shown.Min.Y - 10), OnPage(X, Shown.Max.Y + 10) }, Survey(.55f), 1.1f, LRelief); }
		for (int32 Rw = R0; Rw <= R1; ++Rw) { const double Z = TownshipZ + Rw * MileM; Pen.Lines({ OnPage(Shown.Min.X - 10, Z), OnPage(Shown.Max.X + 10, Z) }, Survey(.55f), 1.1f, LRelief); }
		if (Sc * MileM >= 120)
			for (int32 Cn = C0; Cn <= C1; ++Cn) for (int32 Rw = R0; Rw <= R1; ++Rw)
			{
				if (Cn < 0 || Cn > 5 || Rw < 0 || Rw > 5) continue;
				const double X = TownshipX + (Cn + .5) * MileM, Z = TownshipZ + (Rw + .5) * MileM;
				if (!Visible(X, Z, 0)) continue;
				Pen.Text(FString::FromInt(SectionNumber(Rw, Cn)), OnPage(X, Z), Printed(Sc * MileM >= 400 ? 34 : 24), Survey(.55f), LRelief, .5f, .5f);
			}
	}

	// ---- water: the dry wash west of the highway, blue, a dash and two dots, and the washes the land's slopes gather ----
	if (Sc >= .1)
		for (const FContour& Wash : Hills.Streams)
		{
			if (Wash.Box.Max.X < Shown.Min.X || Wash.Box.Min.X > Shown.Max.X || Wash.Box.Max.Y < Shown.Min.Y || Wash.Box.Min.Y > Shown.Max.Y) continue;
			TArray<FVector2f> Way;
			for (const FVector2f& Q : Wash.P) Way.Add(OnPage(Q.X, Q.Y));
			Pen.Dashed(Way, Water(.75f), 1.2f, LRoad, { 10, 3, 2, 3 });
		}
	if (!bCountyE)
	{
		TArray<FVector2f> Wash;
		for (double Z = -100; Z <= S47OpenLand::RimZ1; Z += 40) Wash.Add(OnPage(-330 - .25 * (Z - 500), Z));
		Pen.Dashed(Wash, Water(.9f), 1.6f, LRoad, { 14, 4, 2, 4, 2, 4 });
		const double Lz = FMath::Clamp((Shown.Min.Y + Shown.Max.Y) * .5, 600.0, 3600.0), Lx = -330 - .25 * (Lz - 500);
		if (Visible(Lx, Lz, 0)) Pen.Text(TEXT("Arroyo Seco"), OnPage(Lx, Lz) + FVector2f(-10, 0), Italic(16), Water(1.f), LWords, 1.f, .5f, true, -76.f);
	}

	// ---- roads ----
	const auto Cased = [&Pen](const TArray<FVector2f>& Way, float Thick, const FLinearColor& FillCol, int32 Lr)
	{
		Pen.Lines(Way, Ink(), Thick + 2.2f, Lr);
		Pen.Lines(Way, FillCol, Thick, Lr + 1);
	};
	if (bCountyE)
	{
		Pen.Dashed({ OnPage(CountyBounds.Min.X, CountyBounds.Min.Y), OnPage(CountyBounds.Max.X, CountyBounds.Min.Y), OnPage(CountyBounds.Max.X, CountyBounds.Max.Y), OnPage(CountyBounds.Min.X, CountyBounds.Max.Y), OnPage(CountyBounds.Min.X, CountyBounds.Min.Y) }, Ink(), 1.f, LRoad, { 7, 4 });
		for (const FCountyRoad& Rd : CountyRoads)
		{
			TArray<FVector2f> Way;
			Way.Reserve(Rd.Pts.Num());
			for (const FVector2D& Pt : Rd.Pts) Way.Add(OnPage(Pt.X, Pt.Y));
			if (Rd.bPrimary) Cased(Way, FMath::Max(3.0f, float(8.5 * Sc)), Survey(1.f), LRoad);
			else Cased(Way, FMath::Max(1.8f, float(4.2 * Sc)), Paper(), LRoad);
		}
	}
	else
	{
		// The state highway: red, cased.
		{
			const double North = FMath::Max(double(S47RoadTerrain::HWY.Z0), double(S47OpenLand::RimZ0)), South = FMath::Min(double(S47RoadTerrain::HWY.Z1), double(S47OpenLand::RimZ1));
			TArray<FVector2f> HwyPts;
			for (double Z = North; Z < South; Z += 40.0) HwyPts.Add(OnPage(S47RoadTerrain::HighwayCenterX(Z), Z));
			HwyPts.Add(OnPage(S47RoadTerrain::HighwayCenterX(South), South));
			Cased(HwyPts, FMath::Max(3.2f, float(9.6 * Sc)), Survey(1.f), LRoad);
			const double LabelZ = FMath::Clamp((Shown.Min.Y + Shown.Max.Y) * .5 + 420 / Sc, North + 100, South - 100);
			if (Visible(S47RoadTerrain::HighwayCenterX(LabelZ), LabelZ, 0)) Pen.Text(TEXT("STATE HIGHWAY"), OnPage(S47RoadTerrain::HighwayCenterX(LabelZ), LabelZ) + FVector2f(-FMath::Max(10.f, float(6 * Sc)) - 8.f, 0), Printed(17), Ink(), LWords, .5f, 1.f, true, -90.f);
		}
		// SARO's service road, off the highway and round to the pad (S47Flow OnRoad, saro-local).
		{
			TArray<FVector2f> Way;
			const auto Add = [&Way, &OnPage](double Sx, double Sz) { double X = 0, Z = 0; S47OpenLand::RoadOf(TEXT("saro"), Sx, Sz, X, Z); Way.Add(OnPage(X, Z)); };
			Add(-24, 24.5); Add(5.8, 24.5);
			for (int32 I = 1; I <= 6; ++I) { const double A = HALF_PI * I / 6; Add(5.8 + 4 * FMath::Sin(A), 20.5 + 4 * FMath::Cos(A)); }
			Add(9.8, 16.6);
			Cased(Way, FMath::Max(2.2f, float(5 * Sc)), Paper(), LRoad);
		}
		// The ranch road to the Alderete place.
		{
			TArray<FVector2f> Way;
			for (double X = 6; X <= S47RoadTerrain::RANCH_TO; X += 12) Way.Add(OnPage(X, S47RoadTerrain::RanchZ(X)));
			Cased(Way, FMath::Max(2.f, float(4 * Sc)), Paper(), LRoad);
		}
		// The old road's first stretch east, across from the diner.
		{
			const auto& Stub = S47RoadTerrain::OldStub();
			TArray<FVector2f> Way;
			for (const auto& Q : Stub) Way.Add(OnPage(Q.X, Q.Z));
			// Unnamed on this sheet: a county road east, as far as the survey went.
			Cased(Way, FMath::Max(2.f, float(6.4 * Sc)), Paper(), LRoad);
		}
		// The survey track out to STATION 01: unimproved, dashed.
		{
			TArray<FVector2f> Way;
			for (const FVector2D& Q : S47RoadTerrain::Track().Pts) Way.Add(OnPage(Q.X, Q.Y));
			if (Sc >= 2) Pen.Lines(Way, Paper(), float(4.6 * Sc), LRoad);
			Pen.Dashed(Way, Ink(), 1.5f, LRoad + 1, { 9, 5 });
		}
		// Fences: the rim's, and STATION 01's.
		{
			Pen.Dashed({ OnPage(S47OpenLand::RimX0, S47OpenLand::RimZ0), OnPage(S47OpenLand::RimX1, S47OpenLand::RimZ0), OnPage(S47OpenLand::RimX1, S47OpenLand::RimZ1), OnPage(S47OpenLand::RimX0, S47OpenLand::RimZ1), OnPage(S47OpenLand::RimX0, S47OpenLand::RimZ0) }, Ink(), 1.f, LRoad, { 7, 4 });
			const S47Geo::FFence& Gate = S47Geo::STATION_FENCE;
			TArray<FVector2f> Wire;
			for (const FVector2D& Cr : { FVector2D(Gate.X0, Gate.Z0), FVector2D(Gate.X1, Gate.Z0), FVector2D(Gate.X1, Gate.Z1), FVector2D(Gate.X0, Gate.Z1), FVector2D(Gate.X0, Gate.Z0) }) { const S47Geo::FXZ Q = S47Geo::StationToRoad(Cr.X, Cr.Y); Wire.Add(OnPage(Q.X, Q.Z)); }
			Pen.Dashed(Wire, Ink(), 1.f, LRoad, { 5, 3 });
		}
	}

	// ---- the array, the buildings, the land's own features ----
	if (Sc >= .8) for (const auto& Trail : Paths) Pen.Dashed({ OnPage(Trail.Key.X, Trail.Key.Y), OnPage(Trail.Value.X, Trail.Value.Y) }, Revised(.6f), .9f, LRoad, { 4, 3 });
	TArray<FBox2f> DishWords; // MAP-20261108: the dishes' numbers, which the pencil's words below keep clear of
	for (int32 Di = 0; Di < Dishes.Num(); ++Di)
	{
		const FVector2D& Dish = Dishes[Di];
		if (!Visible(Dish.X, Dish.Y, 10)) continue;
		const FVector2f Ctr = OnPage(Dish.X, Dish.Y);
		const float Rad = FMath::Max(2.2f, float(3.6 * Sc));
		Pen.Lines(Pen.Circle(Ctr, Rad, 16), Revised(), 1.2f, LBuilt);
		Pen.Fill(Ctr - FVector2f(1, 1), FVector2f(2, 2), Revised(), LBuilt);
		// Close enough in to tell them apart: each its number, as the array's PC and the jobs have it.
		if (Sc >= .9 && DishIds.IsValidIndex(Di))
		{
			const FVector2f NumAt = Ctr + FVector2f(Rad + 3, -Rad - 1);
			const FVector2f NumSize = Pen.Text(DishIds[Di], NumAt, Small(14), Revised(), LWords, 0.f, .5f, true);
			DishWords.Add(FBox2f(NumAt - FVector2f(0, NumSize.Y * .5f), NumAt + FVector2f(NumSize.X, NumSize.Y * .5f)));
		}
	}
	for (const FBlock& Bk : Blocks)
	{
		if (!Visible(Bk.Box.GetCenter().X, Bk.Box.GetCenter().Y, 80)) continue;
		const FVector2f A = OnPage(Bk.Box.Min.X, Bk.Box.Min.Y), B = OnPage(Bk.Box.Max.X, Bk.Box.Max.Y);
		const FVector2f Ctr = (A + B) * .5f;
		FVector2f Size = B - A;
		Size.X = FMath::Max(Size.X, 2.6f); Size.Y = FMath::Max(Size.Y, 2.6f);
		Pen.Fill(Ctr - Size * .5f, Size, Ink(), LBuilt);
		if (Bk.bChurch)
		{
			const FVector2f Crest = Ctr - FVector2f(0, Size.Y * .5f + 3);
			Pen.Lines({ Crest, Crest - FVector2f(0, 10) }, Ink(), 1.4f, LBuilt);
			Pen.Lines({ Crest - FVector2f(4, 7), Crest - FVector2f(-4, 7) }, Ink(), 1.4f, LBuilt);
		}
	}
	if (!bCountyE && S47Convent::Present() && Sc >= .5 && Visible(16.5, 2095.5, 20))
	{
		// Low forecourt wall with its west gate gap before the mission church's nave.
		Pen.Lines({ OnPage(21, 2089.5), OnPage(12, 2089.5), OnPage(12, 2094.2) }, Ink(), 1.1f, LBuilt);
		Pen.Lines({ OnPage(12, 2096.8), OnPage(12, 2101.5), OnPage(21, 2101.5) }, Ink(), 1.1f, LBuilt);
	}
	// The land's own names (the catalogue's: the west mesa, the east rim, the playa), and bench marks along the highway.
	if (Sc >= .1)
	{
		if (Hills.bHighWest && Visible(Hills.HighWest.X, Hills.HighWest.Y, 400)) Pen.Text(TEXT("W E S T   M E S A"), OnPage(Hills.HighWest.X, Hills.HighWest.Y), Printed(20), Hue(0x1d1c1a, .85f), LWords, .5f, .5f, false, Hills.HighWestDeg);
		if (Hills.bHighEast && Visible(Hills.HighEast.X, Hills.HighEast.Y, 400)) Pen.Text(TEXT("E A S T   R I M"), OnPage(Hills.HighEast.X, Hills.HighEast.Y), Printed(20), Hue(0x1d1c1a, .85f), LWords, .5f, .5f, false, Hills.HighEastDeg);
		if (Hills.PlayaR > 0 && Visible(Hills.Playa.X, Hills.Playa.Y, Hills.PlayaR))
		{
			const FVector2f Pc = OnPage(Hills.Playa.X, Hills.Playa.Y);
			const float Rx = FMath::Max(16.f, float(Hills.PlayaR * 1.3 * Sc)), Rz = FMath::Max(9.f, float(Hills.PlayaR * .8 * Sc));
			TArray<FVector2f> Shore;
			for (int32 I = 0; I <= 28; ++I) { const float A = 2.f * PI * I / 28; Shore.Add(Pc + FVector2f(FMath::Cos(A) * Rx, FMath::Sin(A) * Rz)); }
			Pen.Dashed(Shore, Water(.85f), 1.3f, LRoad, { 5, 3 });
			Pen.Text(TEXT("Playa"), Pc, Italic(16), Water(1.f), LWords, .5f, .5f);
		}
	}
	if (!bCountyE && Sc >= .16)
		for (double Bz = -1500; Bz <= 3000; Bz += 1000)
		{
			if (!Visible(0, Bz, 0)) continue;
			const FVector2f B = OnPage(10, Bz);
			Pen.Lines({ B + FVector2f(FMath::Max(6.f, float(5 * Sc)), -3), B + FVector2f(FMath::Max(6.f, float(5 * Sc)), 3) }, Ink(), 1.f, LWords);
			Pen.Text(FString::Printf(TEXT("BM %d"), FMath::RoundToInt32(S47FieldMap::Feet(S47FieldMap::LandHeight(0, Bz)))), B + FVector2f(FMath::Max(10.f, float(5 * Sc)) + 4, 0), Small(12), Ink(), LWords, 0.f, .5f, true);
		}
	// The features' names go on after the places' names, wherever they are clear of them.
	struct FLater { FString Words; FVector2f At; FLinearColor Col; };
	TArray<FLater> Later;
	for (const FFeature& Feature : Features)
	{
		if (!Visible(Feature.At.X, Feature.At.Y, 30)) continue;
		const FVector2f Ctr = OnPage(Feature.At.X, Feature.At.Y);
		if (Feature.Kind == TEXT("windmill"))
		{
			Pen.Lines(Pen.Circle(Ctr, 2.5f, 10), Ink(), 1.2f, LBuilt);
			for (int32 I = 0; I < 4; ++I) { const float A = PI * .25f + HALF_PI * I; const FVector2f D(FMath::Cos(A), FMath::Sin(A)); Pen.Lines({ Ctr + D * 2.5f, Ctr + D * 7.f }, Ink(), 1.2f, LBuilt); }
			if (Sc >= .2) Later.Add({ TEXT("Windmill"), Ctr, Ink() });
		}
		else if (Feature.Kind == TEXT("tank"))
		{
			Pen.Lines(Pen.Circle(Ctr, FMath::Max(3.f, float(3.5 * Sc)), 14), Water(1.f), 1.5f, LBuilt);
			if (Sc >= .2) Later.Add({ TEXT("Tank"), Ctr, Water(1.f) });
		}
		else if (Feature.Kind == TEXT("mine"))
		{
			// crossed picks
			Pen.Lines({ Ctr + FVector2f(-6, -6), Ctr + FVector2f(6, 6) }, Ink(), 1.5f, LBuilt);
			Pen.Lines({ Ctr + FVector2f(6, -6), Ctr + FVector2f(-6, 6) }, Ink(), 1.5f, LBuilt);
			Pen.Lines({ Ctr + FVector2f(-8, -3), Ctr + FVector2f(-3, -8) }, Ink(), 1.5f, LBuilt);
			Pen.Lines({ Ctr + FVector2f(8, -3), Ctr + FVector2f(3, -8) }, Ink(), 1.5f, LBuilt);
			if (Sc >= .2) Later.Add({ TEXT("Mine"), Ctr, Ink() });
		}
		else if (Feature.Kind == TEXT("shack"))
		{
			Pen.Fill(Ctr - FVector2f(2, 2), FVector2f(FMath::Max(4.f, float(4.5 * Sc)), FMath::Max(4.f, float(3.2 * Sc))), Ink(), LBuilt);
			if (Sc >= .2) Later.Add({ TEXT("Line Camp"), Ctr, Ink() });
		}
		else if (Feature.Kind == TEXT("trough"))
		{
			Pen.Lines({ Ctr + FVector2f(-4, 0), Ctr + FVector2f(4, 0) }, Ink(), 2.f, LBuilt);
			if (Sc >= .2) Later.Add({ TEXT("Trough"), Ctr, Ink() });
		}
		else if (Feature.Kind == TEXT("feeder"))
		{
			Pen.Lines({ Ctr + FVector2f(-3, -3), Ctr + FVector2f(3, -3), Ctr + FVector2f(3, 3), Ctr + FVector2f(-3, 3), Ctr + FVector2f(-3, -3) }, Ink(), 1.2f, LBuilt);
			if (Sc >= .3) Later.Add({ TEXT("Feeder"), Ctr, Ink() });
		}
	}

	// ---- printed names ----
	// What is already written where: the printed names and the player's arrow, which the ink below keeps clear of.
	TArray<FBox2f> Occupied = DishWords;
	const auto Name = [&Pen, &OnPage, &Visible, &Occupied, LWords](const FString& Words, double X, double Z, const FVector2f& By, const FSlateFontInfo& Font, float AlignX, float AlignY, const FLinearColor& Col = FLinearColor::Transparent)
	{
		if (!Visible(X, Z, 200)) return;
		const FVector2f At = OnPage(X, Z) + By;
		if (!InFrame(FVector2D(At.X, At.Y), -40)) return;
		const FVector2f Size = Pen.Text(Words, At, Font, Col.A > 0 ? Col : Ink(), LWords, AlignX, AlignY, true);
		const FVector2f TopLeft = At - FVector2f(Size.X * AlignX, Size.Y * AlignY);
		Occupied.Add(FBox2f(TopLeft, TopLeft + Size));
	};
	if (bCountyE)
	{
		if (Dishes.Num()) { FVector2D Sum = FVector2D::ZeroVector; for (const FVector2D& Dish : Dishes) Sum += Dish; Sum /= Dishes.Num(); Name(TEXT("Antenna array"), Sum.X, Sum.Y, FVector2f(0, -8), Italic(16), .5f, 1.f, Revised()); }
		const FVector2f Beside(FMath::Max(14.f, float(36 * Sc)), 0);
		for (const FCountyLabel& Lbl : CountyLabels)
		{
			const FLinearColor Col = Lbl.bPurple ? Revised() : Ink();
			const int32 SizePx = Lbl.bMajor ? 22 : 17;
			Name(Lbl.Title, Lbl.At.X, Lbl.At.Y, Beside, Printed(SizePx), 0.f, Lbl.Sub.IsEmpty() ? .5f : 1.f, Col);
			if (!Lbl.Sub.IsEmpty())
				Name(Lbl.Sub, Lbl.At.X, Lbl.At.Y, Beside + FVector2f(0, 2), Italic(16), 0.f, 0.f, Col);
		}
	}
	else
	{
		const FVector2f Beside(FMath::Max(14.f, float(36 * Sc)), 0);
		Name(TEXT("SARO"), SaroAt.X, SaroAt.Y, Beside, Printed(22), 0.f, 1.f, Revised());
		Name(TEXT("Radio Observatory"), SaroAt.X, SaroAt.Y, Beside + FVector2f(0, 2), Italic(16), 0.f, 0.f, Revised());
		if (Dishes.Num()) { FVector2D Sum = FVector2D::ZeroVector; for (const FVector2D& Dish : Dishes) Sum += Dish; Sum /= Dishes.Num(); Name(TEXT("Antenna array"), Sum.X, Sum.Y, FVector2f(0, -8), Italic(16), .5f, 1.f, Revised()); }
		const S47Geo::FRect& Mo = S47Geo::MOTEL_RECT();
		double Mx = 0, Mz = 0; S47OpenLand::RoadOf(TEXT("saro"), Mo.MinX, (Mo.MinZ + Mo.MaxZ) * .5, Mx, Mz);
		Name(TEXT("Sierra Motor Court"), Mx, Mz, FVector2f(-10, 0), Printed(17), 1.f, .5f);
		Name(TEXT("Mesa Diner"), -28, 2000, FVector2f(-10, 0), Printed(17), 1.f, .5f);
		const auto& Town = S47RoadShape::TOWN();
		Name(TEXT("C A L I C H E"), Town.East, (Town.Z0 + Town.Z1) * .5, FVector2f(FMath::Max(16.f, float(10 * Sc)), 0), Printed(Sc >= 1.5 ? 30 : 24), 0.f, .5f);
		Name(TEXT("Alderete Ranch"), 146, 194, FVector2f(FMath::Max(12.f, float(8 * Sc)), 0), Printed(17), 0.f, .5f);
		// M4's temporary boxes, named beside them on the side away from the highway, once the town is near enough to read.
		if (const US47Main* Main = US47Main::Get(nullptr); Sc >= .45)
			for (const S47TownSites::FSite& Site : S47TownSites::Sites(Main ? Main->Web.Get() : nullptr))
			{
				double Reach = 0;
				for (const S47TownSites::FPart& Part : Site.Parts) if (Part.bSolid) for (const FBox2D& Foot : S47TownSites::Footprint(Site, Part))
					Reach = FMath::Max(Reach, Site.NameSide > 0 ? Foot.Max.X - Site.X : Site.X - Foot.Min.X);
				Name(Site.MapName, Site.X, Site.Z, FVector2f(float(Site.NameSide) * (float(Reach * Sc) + 8.f), 0), Printed(15), Site.NameSide > 0 ? 0.f : 1.f, .5f);
			}
		const S47Geo::FXZ St = S47Geo::StationToRoad(0, 0);
		Name(TEXT("STATION 01"), St.X - 32, St.Z, FVector2f(-10, 0), Printed(17), 1.f, .5f);
	}

	// The features' names: to the right of the symbol, or left, above or below, wherever nothing printed is yet.
	for (const FLater& Lab : Later)
	{
		const FVector2f Size = FPen::Measure(Lab.Words, Italic(16));
		static const FVector2f Tries[] = { FVector2f(11, 0), FVector2f(-11, 0), FVector2f(0, -16), FVector2f(0, 16) };
		static const FVector2f Aligns[] = { FVector2f(0, .5f), FVector2f(1, .5f), FVector2f(.5f, 1), FVector2f(.5f, 0) };
		int32 Pick = 0;
		for (int32 Ti = 0; Ti < 4; ++Ti)
		{
			const FVector2f TopLeft = Lab.At + Tries[Ti] - Size * Aligns[Ti];
			const FBox2f Want(TopLeft, TopLeft + Size);
			if (!Occupied.ContainsByPredicate([&Want](const FBox2f& Had) { return Had.Intersect(Want); })) { Pick = Ti; break; }
		}
		const FVector2f TopLeft = Lab.At + Tries[Pick] - Size * Aligns[Pick];
		Occupied.Add(FBox2f(TopLeft, TopLeft + Size));
		Pen.Text(Lab.Words, Lab.At + Tries[Pick], Italic(16), Lab.Col, LWords, Aligns[Pick].X, Aligns[Pick].Y, true);
	}

	// ---- pencil: what the player has found, heard of and marked ----
	const FLinearColor Lead = Graphite(.92f);
	// D45-20261110: the slips' circles, by the label they share with their wedge
	const TArray<S47FieldMap::FSlipCircle> Circles = S47FieldMap::SlipCircles(View);
	for (const FS47MapSector& Sec : View.Sectors)
	{
		// LOOP-1-20261109: from SARO, or from where the truck stood (the direction finder); the pencil pales as the bearing cools.
		const FVector2D Origin = Sec.bFrom ? FVector2D(Sec.FromX, Sec.FromZ) : SaroAt;
		const FLinearColor Line = Graphite(.92f * FMath::Clamp(Sec.Fade, .2f, 1.f));
		const S47FieldMap::FSlipCircle* Ring = Sec.bFrom ? nullptr : Circles.FindByPredicate([&Sec](const S47FieldMap::FSlipCircle& Cc) { return Cc.Label == Sec.Label; });
		// D45-20261110 (Tom's d45 map: "D1 12:28" in section 31, far south of the land): the lines end at the rim, or at the slip's circle,
		// never 9 km out; dotted, so they are not read as the printed fence line (7, 4). The label goes by the circle, or on the land.
		const auto Reach = [this, Origin, Ring](double Deg) { const double Rim = bCountyE ? FMath::Max(CountyBounds.GetSize().X, CountyBounds.GetSize().Y) : S47FieldMap::RimReach(Origin, Deg); return Ring ? FMath::Min(Rim, FVector2D::Distance(Origin, FVector2D(Ring->X, Ring->Z))) : Rim; };
		const auto Ray = [this, Origin, &Reach](double Deg) { const double A = FMath::DegreesToRadians(Deg), Len = Reach(Deg); return ToPage(Origin.X + FMath::Sin(A) * Len, Origin.Y - FMath::Cos(A) * Len); };
		const FVector2D From = ToPage(Origin.X, Origin.Y);
		for (const double D : { Sec.Az - Sec.Spread, Sec.Az + Sec.Spread }) Pen.Dashed({ F2(From), F2(Ray(D)) }, Line, 1.2f, LPencil, { 2, 5 });
		// The truck's line is a narrow one: its middle drawn too, so that two of them are seen to cross.
		if (Sec.bFrom) Pen.Dashed({ F2(From), F2(Ray(Sec.Az)) }, Line, 1.f, LPencil, { 2, 4 });
		if (Ring) continue; // its circle and label: below, with every circle on the sheet
		// No circle (an older save, the truck's, the land's own bearings): on the centre line, on the land, drawn only if on the sheet.
		const FVector2D Tag = FMath::Lerp(From, Ray(Sec.Az), Sec.bFrom ? .35 : .6);
		if (InFrame(Tag, 4)) Pen.Text(Sec.Label, F2(Tag), Pencil(24), Line, LPencilWords, .5f, .5f, true);
	}
	// MAP-D62-20261112 (Tom, d62: the circle gone on the map's second opening): every slip's circle on the sheet is drawn, whether or not
	// its wedge still is (a circle not yet stood in outlives its line's noon); one off this part of the sheet, not yet looked at, gets a
	// red arrow at the edge toward it.
	for (const S47FieldMap::FSlipCircle& Ring : Circles)
	{
		const bool bOver = Ring.bEmpty || Ring.bMissed; // READABLE-FAR-20261127: nothing more to do there
		if (!Ring.bChecked && !bOver && !Visible(Ring.X, Ring.Z, Ring.R * .5))
		{
			const FVector2D At = ToPage(Ring.X, Ring.Z);
			const FVector2D Rim = EdgeToward(At, 26);
			const FVector2D Way = (At - FVector2D(FrameMidX, FrameMidY)).GetSafeNormal();
			const FVector2f Tip = F2(Rim), Fwd = F2(Way), Side(-Fwd.Y, Fwd.X);
			const FLinearColor Red(.86f, .07f, .05f, 1.f);
			Pen.Triangle(Tip + Fwd * 14.f, Tip - Fwd * 6.f + Side * 9.f, Tip - Fwd * 6.f - Side * 9.f, Red, LPencilWords);
			Pen.Text(TEXT("circle, ") + YardsOrMiles(FVector2D::Distance(FVector2D(Ring.X, Ring.Z), Mid)), Tip - Fwd * 34.f, Pencil(24), Red, LPencilWords, .5f, .5f, true);
			continue;
		}
		// The circle where to look: a question mark in it until it has been stood in, then a tick; the label just outside it.
		const FVector2f Ctr = OnPage(Ring.X, Ring.Z);
		const float Rp = FMath::Max(10.f, float(Ring.R * Sc));
		// Tom 12 Nov: the area to search is marked in a clear red ring (a red grease pencil), drawn twice so it reads at a glance;
		// once stood in it stays red but paler, with a tick.
		// MAP-DONE-CIRCLES-20261124 (s47.map.DoneCircles): a done circle is a thin grey pencil ring, ticked, its label struck through
		const bool bGrey = Ring.bChecked && S47FieldMap::DoneCirclesOn();
		// READABLE-FAR-20261127 (PLAY-1126-05): found is the grey tick; nothing found a broken brown ring with a dash; missed a
		// broken thin ring with a cross, both their words in the label
		const FLinearColor Red = bOver ? (Ring.bEmpty ? FLinearColor(.42f, .30f, .20f, .75f) : FLinearColor(.48f, .40f, .34f, .6f)) : bGrey ? FLinearColor(.40f, .40f, .40f, .7f) : Ring.bChecked ? FLinearColor(.62f, .16f, .12f, .75f) : FLinearColor(.86f, .07f, .05f, 1.f);
		if (bOver)
		{
			const TArray<FVector2f> Round = Pen.Circle(Ctr, Rp, 48);
			for (int32 Seg = 0; Seg + 1 < Round.Num(); Seg += 2) Pen.Lines({ Round[Seg], Round[Seg + 1] }, Red, Ring.bEmpty ? 2.f : 1.3f, LPencil);
			if (Ring.bEmpty) Pen.Lines({ Ctr + FVector2f(-8, 0), Ctr + FVector2f(8, 0) }, Red, 2.2f, LPencil);
			else { Pen.Lines({ Ctr + FVector2f(-6, -6), Ctr + FVector2f(6, 6) }, Red, 1.8f, LPencil); Pen.Lines({ Ctr + FVector2f(-6, 6), Ctr + FVector2f(6, -6) }, Red, 1.8f, LPencil); }
		}
		else
		{
		Pen.Lines(Pen.Circle(Ctr, Rp, 64), Red, bGrey ? 1.3f : 3.2f, LPencil);
		if (!bGrey) Pen.Lines(Pen.Circle(Ctr, Rp + 2.5f, 64), Red, 1.4f, LPencil);
		if (Ring.bChecked) Pen.Lines({ Ctr + FVector2f(-7, 0), Ctr + FVector2f(-2, 6), Ctr + FVector2f(9, -9) }, Red, bGrey ? 1.8f : 2.6f, LPencil);
		// FEEL-TIERS-20261117 (the critic: a done circle looked like one still to do): struck through, one pencil stroke corner to corner
		if (Ring.bChecked && !bGrey) Pen.Lines({ Ctr + FVector2f(-Rp * .8f, Rp * .55f), Ctr + FVector2f(Rp * .8f, -Rp * .55f) }, Red, 2.2f, LPencil);
		else if (!Ring.bChecked) Pen.Text(TEXT("?"), Ctr + FVector2f(0, 1), Pencil(Rp >= 14.f ? 28.f : 22.f), Red, LPencilWords, .5f, .5f);
		}
		const FVector2f Size = FPen::Measure(Ring.Label, Pencil(24));
		const float Out45 = Rp * .72f + 6.f;
		static const FVector2f Sides[] = { FVector2f(1, -1), FVector2f(-1, -1), FVector2f(1, 1), FVector2f(-1, 1) };
		FVector2f Corner = Ctr + Sides[0] * Out45; float AlignX = 0.f, AlignY = 1.f;
		for (const FVector2f& Sd : Sides)
		{
			const FVector2f Try = Ctr + Sd * Out45;
			const FVector2f TopLeft = Try - FVector2f(Sd.X > 0 ? 0.f : Size.X, Sd.Y < 0 ? Size.Y : 0.f);
			const FBox2f Want(TopLeft, TopLeft + Size);
			if (!InFrame(FVector2D(TopLeft.X, TopLeft.Y)) || !InFrame(FVector2D(TopLeft.X + Size.X, TopLeft.Y + Size.Y))) continue;
			if (Occupied.ContainsByPredicate([&Want](const FBox2f& Had) { return Had.Intersect(Want); })) continue;
			Corner = Try; AlignX = Sd.X > 0 ? 0.f : 1.f; AlignY = Sd.Y < 0 ? 1.f : 0.f; break;
		}
		{
			const FVector2f TopLeft = Corner - FVector2f(Size.X * AlignX, Size.Y * AlignY);
			Occupied.Add(FBox2f(TopLeft, TopLeft + Size));
		}
		Pen.Text(Ring.Label, Corner, Pencil(24), Red, LPencilWords, AlignX, AlignY, true);
		if (bGrey)
		{
			const FVector2f TopLeft = Corner - FVector2f(Size.X * AlignX, Size.Y * AlignY);
			Pen.Lines({ TopLeft + FVector2f(-2, Size.Y * .55f), TopLeft + FVector2f(Size.X + 2, Size.Y * .45f) }, Red, 1.5f, LPencilWords + 2);
		}
	}
	// Where two bearings from different places cross: a ring round it, the way one would pencil it.
	for (const FVector2D& Cross : View.Crossings)
	{
		if (!Visible(Cross.X, Cross.Y, 40)) continue;
		const FVector2f Ctr = OnPage(Cross.X, Cross.Y);
		Pen.Lines(Pen.Circle(Ctr, 12, 24), Lead, 1.8f, LPencil);
		Pen.Lines(Pen.Circle(Ctr, 3, 10), Lead, 1.6f, LPencil);
	}
	// What to look into (heard of on the CB or the radio, in the paper, from Dale or Ward, a bearing's end): a circle with a question
	// mark and its word. Looked into: the word struck through and ticked. Far out on the sheet only the circles, not the words.
	for (const FS47MapPin& Pin : View.Pins)
	{
		const double X = Pin.East, Z = Pin.South + SaroZ;
		if (!Visible(X, Z, 40)) continue;
		const FVector2f Ctr = OnPage(X, Z);
		if (Pin.bHeard)
		{
			Pen.Lines(Pen.Circle(Ctr, 9, 22), Lead, 1.7f, LPencil);
			Pen.Text(TEXT("?"), Ctr + FVector2f(0, 1), Pencil(24), Lead, LPencilWords, .5f, .5f);
		}
		else
		{
			Pen.Lines(Pen.Circle(Ctr, 6, 18), Lead, 1.5f, LPencil);
			Pen.Lines({ Ctr + FVector2f(-4, 0), Ctr + FVector2f(-1, 4), Ctr + FVector2f(6, -6) }, Lead, 2.f, LPencil);
		}
		// LOOP-1-20261109: a place inside a live bearing's sector, ringed once more.
		if (Pin.bInSector) Pen.Lines(Pen.Circle(Ctr, 15, 26), Lead, 1.2f, LPencil);
		if (Sc < .15) continue;
		const FVector2f Size = Pen.Text(Pin.Label, Ctr + FVector2f(Pin.bInSector ? 19.f : 13.f, 2), Pencil(24), Lead, LPencilWords, 0.f, .5f, true);
		if (!Pin.bHeard) { const float By = Pin.bInSector ? 6.f : 0.f; Pen.Lines({ Ctr + FVector2f(12 + By, 3), Ctr + FVector2f(14 + By + Size.X, 1) }, Lead, 1.6f, LPencilWords + 2); }
	}
	// LOOP-DOSSIER-GIVES-20261113 (→ M3): where each file of the unknown was first logged, a small pencilled diamond and its title beside it,
	// so that the sheet shows over the month where each one has been. Never struck: it is not work to be done.
	for (const S47FieldMap::FFirstLogged& Logged : S47FieldMap::FirstLogged(View))
	{
		if (!Visible(Logged.X, Logged.Z, 40)) continue;
		const FVector2f Ctr = OnPage(Logged.X, Logged.Z);
		Pen.Lines({ Ctr + FVector2f(0, -7), Ctr + FVector2f(7, 0), Ctr + FVector2f(0, 7), Ctr + FVector2f(-7, 0), Ctr + FVector2f(0, -7) }, Lead, 1.7f, LPencil);
		if (Sc < .15) continue;
		Pen.Text(Logged.Label, Ctr + FVector2f(11, -9), Pencil(22), Lead, LPencilWords, 0.f, .5f, true);
	}
	// The work the player has now, written in ink by its place, with a line to it: where the words fit, clear of each other.
	{
		const FLinearColor Blue = Hue(0x24407f, .95f);
		TArray<FBox2f> Written = Occupied;
		if (View.bMe) { const FVector2f MeAt = OnPage(View.MeX, View.MeZ); Written.Add(FBox2f(MeAt - FVector2f(52, 26), MeAt + FVector2f(26, 30))); }
		for (const FS47MapJob& Job : View.Jobs)
		{
			if (!Visible(Job.X, Job.Z, 600)) continue;
			const FVector2f Spot = OnPage(Job.X, Job.Z);
			const FVector2f Size = FPen::Measure(Job.Text, Pencil(26));
			static const FVector2f Offsets[] = { FVector2f(34, -30), FVector2f(34, 30), FVector2f(-34, -30), FVector2f(-34, 30), FVector2f(34, -64), FVector2f(-34, -64), FVector2f(34, 64), FVector2f(-34, 64), FVector2f(60, -100), FVector2f(-60, 100) };
			FVector2f Corner = Spot + Offsets[0]; bool bLeft = false;
			// The words stay inside the sheet: a side that would cross an edge is skipped (flipped to the other side of the mark); only if
			// none fits clear of the other words is the first one that fits the sheet taken, and the words may then overlap.
			auto InSheet = [&Size](const FVector2f& TopLeft) { return S47FieldMapLocal::InFrame(FVector2D(TopLeft.X, TopLeft.Y - 2.f), 2) && S47FieldMapLocal::InFrame(FVector2D(TopLeft.X + Size.X, TopLeft.Y + Size.Y + 2.f), 2); };
			bool bPlaced = false; int32 Fallback = INDEX_NONE;
			for (int32 Oi = 0; Oi < UE_ARRAY_COUNT(Offsets) && !bPlaced; ++Oi)
			{
				const FVector2f& Off = Offsets[Oi];
				const bool bL = Off.X < 0;
				const FVector2f TopLeft = Spot + Off - FVector2f(bL ? Size.X : 0.f, Size.Y * .5f);
				if (!InSheet(TopLeft)) continue;
				const FBox2f Want(TopLeft - FVector2f(4, 2), TopLeft + Size + FVector2f(4, 2));
				if (!Written.ContainsByPredicate([&Want](const FBox2f& Had) { return Had.Intersect(Want); })) { Corner = Spot + Off; bLeft = bL; Written.Add(Want); bPlaced = true; }
				else if (Fallback == INDEX_NONE) Fallback = Oi;
			}
			if (!bPlaced && Fallback != INDEX_NONE) { Corner = Spot + Offsets[Fallback]; bLeft = Offsets[Fallback].X < 0; }
			Pen.Lines(Pen.Circle(Spot, 5, 16), Blue, 1.8f, LPencil);
			const FVector2f From = Corner + FVector2f(bLeft ? 4.f : -4.f, 0);
			Pen.Lines({ From, Spot + (From - Spot).GetSafeNormal() * 7.f }, Blue, 1.6f, LPencil);
			Pen.Text(Job.Text, Corner, Pencil(26), Blue, LPencilWords, bLeft ? 1.f : 0.f, .5f, true);
		}
		// MAP-20261108 (→ M3): work done today, paler, its ring ticked and its words struck through. Only close enough in to read, and only
		// where the words fit clear of everything else; otherwise the ticked ring alone.
		const FLinearColor Faded = Hue(0x24407f, .5f);
		for (const FS47MapJob& Job : DoneJobs(View))
		{
			if (!Visible(Job.X, Job.Z, 100)) continue;
			const FVector2f Spot = OnPage(Job.X, Job.Z);
			Pen.Lines(Pen.Circle(Spot, 5, 16), Faded, 1.4f, LPencil);
			Pen.Lines({ Spot + FVector2f(-4, 0), Spot + FVector2f(-1, 4), Spot + FVector2f(6, -6) }, Faded, 1.8f, LPencil);
			if (Sc < .45) continue;
			const FVector2f Size = FPen::Measure(Job.Text, Pencil(22));
			static const FVector2f Tries[] = { FVector2f(12, 0), FVector2f(-12, 0), FVector2f(12, -20), FVector2f(-12, -20), FVector2f(12, 20), FVector2f(-12, 20) };
			for (const FVector2f& Off : Tries)
			{
				const bool bL = Off.X < 0;
				const FVector2f TopLeft = Spot + Off - FVector2f(bL ? Size.X : 0.f, Size.Y * .5f);
				const FBox2f Want(TopLeft - FVector2f(3, 2), TopLeft + Size + FVector2f(3, 2));
				if (Written.ContainsByPredicate([&Want](const FBox2f& Had) { return Had.Intersect(Want); })) continue;
				Written.Add(Want);
				Pen.Text(Job.Text, Spot + Off, Pencil(22), Faded, LPencilWords, bL ? 1.f : 0.f, .5f, true);
				Pen.Lines({ TopLeft + FVector2f(-2, Size.Y * .55f), TopLeft + FVector2f(Size.X + 2, Size.Y * .45f) }, Faded, 1.5f, LPencilWords + 2);
				break;
			}
		}
	}
	for (const FS47MapNote& Mark : View.Notes)
	{
		if (!Visible(Mark.X, Mark.Z, 40)) continue;
		const FVector2f Ctr = OnPage(Mark.X, Mark.Z);
		if (Mark.bRead) // N-78 (s47.hive.MapDot): their dot, small and filled, by the ring (a note with N 0 is only the dot)
		{
			const FVector2f Dot = Mark.N > 0 ? Ctr + FVector2f(26, -20) : Ctr;
			for (float R = .6f; R <= 3.f; R += .8f) Pen.Lines(Pen.Circle(Dot, R, 12), Lead, 1.4f, LPencil);
		}
		if (Mark.N <= 0) continue;
		Pen.Lines({ Ctr + FVector2f(-6, -6), Ctr + FVector2f(6, 6) }, Lead, 2.f, LPencil);
		Pen.Lines({ Ctr + FVector2f(6, -6), Ctr + FVector2f(-6, 6) }, Lead, 2.f, LPencil);
		const FVector2f Ring = Ctr + FVector2f(14, -12);
		Pen.Lines(Pen.Circle(Ring, 10, 18), Lead, 1.3f, LPencil);
		Pen.Text(FString::FromInt(Mark.N), Ring, Pencil(22), Lead, LPencilWords, .5f, .5f);
	}
	if (View.bTruck && Visible(View.TruckX, View.TruckZ, 40))
	{
		const double A = FMath::DegreesToRadians(View.TruckHeading);
		const FVector2f Fwd(float(FMath::Sin(A)), float(-FMath::Cos(A))), Side(-Fwd.Y, Fwd.X);
		const float Lg = FMath::Max(12.f, float(5.2 * Sc)) * .5f, Wd = FMath::Max(6.f, float(2.2 * Sc)) * .5f;
		const FVector2f Ctr = OnPage(View.TruckX, View.TruckZ);
		Pen.Lines({ Ctr + Fwd * Lg + Side * Wd, Ctr + Fwd * Lg - Side * Wd, Ctr - Fwd * Lg - Side * Wd, Ctr - Fwd * Lg + Side * Wd, Ctr + Fwd * Lg + Side * Wd }, Lead, 1.8f, LPencil);
		Pen.Lines({ Ctr + Fwd * (Lg * .45f) + Side * Wd, Ctr + Fwd * (Lg * .45f) - Side * Wd }, Lead, 1.4f, LPencil);
		Pen.Text(TEXT("truck"), Ctr + FVector2f(0, Lg + 6), Pencil(24), Lead, LPencilWords, .5f, 0.f, true);
	}

	// ---- you ----
	if (View.bMe)
	{
		const FVector2D At = ToPage(View.MeX, View.MeZ);
		if (InFrame(At, 4))
		{
			const double A = FMath::DegreesToRadians(View.MeHeading);
			const FVector2f Ctr = F2(At), Fwd(float(FMath::Sin(A)), float(-FMath::Cos(A))), Side(-Fwd.Y, Fwd.X);
			Pen.Lines(Pen.Circle(Ctr, 12, 28), YouRed(.95f), 2.2f, LYou);
			Pen.Triangle(Ctr + Fwd * 22.f, Ctr + Fwd * 6.f + Side * 8.f, Ctr + Fwd * 6.f - Side * 8.f, YouRed(1.f), LYou);
			// The exact spot: a dot in the middle of the ring.
			Pen.Fill(Ctr - FVector2f(1.6f, 1.6f), FVector2f(3.2f, 3.2f), YouRed(1.f), LYou);
			// Down and to the left of the arrow: the places' names stand to the right of what they name.
			Pen.Text(TEXT("you"), Ctr + FVector2f(-15, 16), Pencil(26), YouRed(1.f), LYou, 1.f, .5f, true);
		}
		else
		{
			// Off this part of the sheet: an arrow at its edge, toward you.
			const FVector2D Rim = EdgeToward(At, 22);
			const FVector2D Way = (At - FVector2D(FrameMidX, FrameMidY)).GetSafeNormal();
			const FVector2f Ctr = F2(Rim), Fwd = F2(Way), Side(-Fwd.Y, Fwd.X);
			Pen.Triangle(Ctr + Fwd * 14.f, Ctr - Fwd * 6.f + Side * 9.f, Ctr - Fwd * 6.f - Side * 9.f, YouRed(1.f), LYou);
			const double Far = FVector2D::Distance(FVector2D(View.MeX, View.MeZ), Mid);
			Pen.Text(TEXT("you, ") + YardsOrMiles(Far), Ctr - Fwd * 30.f, Pencil(24), YouRed(1.f), LYou, .5f, .5f, true);
		}
	}
	Out.PopClip();

	// ---- the margin ----
	{
		const float L0 = float(FrameL), T0f = float(FrameT), R0f = float(FrameR), B0f = float(FrameB);
		Pen.Lines({ FVector2f(L0, T0f), FVector2f(R0f, T0f), FVector2f(R0f, B0f), FVector2f(L0, B0f), FVector2f(L0, T0f) }, Ink(), 1.6f, LMargin);
		// The corners' latitude and longitude, as a quadrangle prints them (this sheet's own).
		Pen.Text(TEXT("33\u00B022'30\""), FVector2f(L0 - 2, T0f - 4), Small(11), Ink(), LMargin, 0.f, 1.f);
		Pen.Text(TEXT("104\u00B037'30\""), FVector2f(R0f, T0f - 4), Small(11), Ink(), LMargin, 1.f, 1.f);
		Pen.Text(TEXT("33\u00B015'"), FVector2f(L0 - 2, B0f + 4), Small(11), Ink(), LMargin, 0.f, 0.f);
		Pen.Text(TEXT("R. 24 E."), FVector2f((L0 + R0f) * .5f, B0f + 4), Printed(14), Survey(.85f), LMargin, .5f, 0.f);
		Pen.Text(TEXT("T. 9 S."), FVector2f(14, (T0f + B0f) * .5f), Printed(14), Survey(.85f), LMargin, .5f, .5f, false, -90.f);
		// Ticks a kilometre apart, with their eastings and northings.
		const int32 E0 = FMath::CeilToInt(Shown.Min.X / 1000.0), E1 = FMath::FloorToInt(Shown.Max.X / 1000.0);
		for (int32 Ek = E0; Ek <= E1; ++Ek)
		{
			const float X = OnPage(Ek * 1000.0, 0).X;
			Pen.Lines({ FVector2f(X, T0f), FVector2f(X, T0f + 9) }, Ink(), 1.f, LMargin);
			Pen.Lines({ FVector2f(X, B0f), FVector2f(X, B0f - 9) }, Ink(), 1.f, LMargin);
			if (X > L0 + 40 && X < R0f - 40) Pen.Text(FString::Printf(TEXT("%d"), int32((EastingOrigin + Ek * 1000.0) / 1000.0)), FVector2f(X, T0f + 11), Small(11), Ink(), LMargin, .5f, 0.f, true);
		}
		const int32 N0 = FMath::CeilToInt(Shown.Min.Y / 1000.0), N1 = FMath::FloorToInt(Shown.Max.Y / 1000.0);
		for (int32 Nk = N0; Nk <= N1; ++Nk)
		{
			const float Y = OnPage(0, Nk * 1000.0).Y;
			Pen.Lines({ FVector2f(L0, Y), FVector2f(L0 + 9, Y) }, Ink(), 1.f, LMargin);
			Pen.Lines({ FVector2f(R0f, Y), FVector2f(R0f - 9, Y) }, Ink(), 1.f, LMargin);
			if (Y > T0f + 30 && Y < B0f - 30) Pen.Text(FString::Printf(TEXT("%d"), int32((NorthingOrigin - Nk * 1000.0) / 1000.0)), FVector2f(R0f - 12, Y), Small(11), Ink(), LMargin, 1.f, .5f, true);
		}
	}
	// ---- the legend's column ----
	{
		const float Px = PanelL;
		Pen.Text(TEXT("CALICHE QUADRANGLE"), FVector2f(Px, 50), Printed(28), Ink(), LMargin, 0.f, .5f);
		Pen.Text(TEXT("NEW MEXICO / CALICHE CO."), FVector2f(Px, 76), Printed(16), Ink(), LMargin, 0.f, .5f);
		Pen.Text(TEXT("7.5 MINUTE SERIES (TOPOGRAPHIC)"), FVector2f(Px, 96), Small(12), Ink(), LMargin, 0.f, .5f);
		Pen.Lines({ FVector2f(Px, 110), FVector2f(PanelR, 110) }, Ink(), 1.f, LMargin);
		// The scale, for the zoom it is at: feet, and metres or a mile.
		{
			const double ScNow = Sc;
			const auto Bar = [&Pen, LMargin, ScNow](float From, float Y, double Metres, double PerUnit, int32 Cuts, const FString& Unit)
			{
				const float Len = float(Metres * ScNow);
				for (int32 I = 0; I < Cuts; ++I)
				{
					const float A = From + Len * I / Cuts, B = From + Len * (I + 1) / Cuts;
					if (I % 2 == 0) Pen.Fill(FVector2f(A, Y - 2.5f), FVector2f(B - A, 5.f), Ink(), LMargin);
					Pen.Text(FString::Printf(TEXT("%g"), FMath::RoundToDouble(Metres / PerUnit * I / Cuts * 100) / 100), FVector2f(A, Y - 6), Small(10), Ink(), LMargin, .5f, 1.f);
				}
				Pen.Lines({ FVector2f(From, Y - 2.5f), FVector2f(From + Len, Y - 2.5f), FVector2f(From + Len, Y + 2.5f), FVector2f(From, Y + 2.5f), FVector2f(From, Y - 2.5f) }, Ink(), 1.f, LMargin);
				Pen.Text(FString::Printf(TEXT("%g %s"), FMath::RoundToDouble(Metres / PerUnit * 100) / 100, *Unit), FVector2f(From + Len + 6, Y), Small(11), Ink(), LMargin, 0.f, .5f);
			};
			// About 200 page units long, in round numbers.
			const auto Nice = [](double Want, const TArray<double>& Steps) { double Best = Steps[0]; for (const double Step1 : Steps) if (Step1 <= Want) Best = Step1; return Best; };
			Pen.Text(TEXT("SCALE"), FVector2f((Px + PanelR) * .5f, 124), Printed(14), Ink(), LMargin, .5f, .5f);
			const double FeetLen = Nice(200 / Sc / FootM, { 50, 100, 200, 250, 500, 1000, 2000, 2500, 5000, 10000, 20000 });
			Bar(Px + 8, 152, FeetLen * FootM, FootM, 4, TEXT("FEET"));
			const double MetreLen = Nice(200 / Sc, { 20, 25, 50, 100, 200, 250, 500, 1000, 2000, 5000 });
			const bool bMiles = MetreLen >= 1000;
			Bar(Px + 8, 180, bMiles ? MileM * FMath::Max(.5, FMath::RoundToDouble(MetreLen / MileM * 2) / 2) : MetreLen, bMiles ? MileM : 1.0, 4, bMiles ? TEXT("MILE") : TEXT("METERS"));
		}
		Pen.Text(TEXT("CONTOUR INTERVAL 20 FEET"), FVector2f((Px + PanelR) * .5f, 206), Printed(15), Ink(), LMargin, .5f, .5f);
		Pen.Text(TEXT("DATUM IS MEAN SEA LEVEL"), FVector2f((Px + PanelR) * .5f, 224), Small(11), Ink(), LMargin, .5f, .5f);
		// True north and magnetic north, 1984.
		{
			const FVector2f Stem(Px + 30, 300);
			Pen.Lines({ Stem, Stem - FVector2f(0, 50) }, Ink(), 1.2f, LMargin);
			Pen.Text(TEXT("*"), Stem - FVector2f(0, 52), Printed(16), Ink(), LMargin, .5f, 1.f);
			const float A = FMath::DegreesToRadians(float(DeclinationDeg));
			const FVector2f Tip = Stem + FVector2f(FMath::Sin(A), -FMath::Cos(A)) * 46.f;
			Pen.Lines({ Stem, Tip }, Ink(), 1.2f, LMargin);
			Pen.Triangle(Tip, Tip + FVector2f(-3.5f, 8), Tip + FVector2f(3.5f, 8), Ink(), LMargin);
			Pen.Text(TEXT("MN"), Tip + FVector2f(4, -2), Small(11), Ink(), LMargin, 0.f, 1.f);
			Pen.Text(TEXT("11\u00BD\u00B0"), Stem + FVector2f(10, -12), Small(11), Ink(), LMargin, 0.f, .5f);
			Pen.Text(TEXT("UTM GRID AND 1984 MAGNETIC NORTH"), FVector2f(Px + 92, 262), Small(10), Ink(), LMargin, 0.f, .5f);
			Pen.Text(TEXT("DECLINATION AT CENTER OF SHEET"), FVector2f(Px + 92, 276), Small(10), Ink(), LMargin, 0.f, .5f);
		}
		// Road classification and the other symbols, each drawn as the sheet draws it.
		{
			float Y = 334;
			Pen.Text(TEXT("ROAD CLASSIFICATION"), FVector2f(Px, Y), Printed(15), Ink(), LMargin, 0.f, .5f);
			const auto Row = [&Pen, &Y, Px, LMargin](const TCHAR* Words, TFunction<void(const FVector2f&, const FVector2f&)> Symbol)
			{
				Y += 22;
				Symbol(FVector2f(Px, Y), FVector2f(Px + 46, Y));
				Pen.Text(Words, FVector2f(Px + 56, Y), Small(12), Ink(), LMargin, 0.f, .5f);
			};
			Row(TEXT("Primary highway, hard surface"), [&Pen, LMargin](const FVector2f& A, const FVector2f& B) { Pen.Lines({ A, B }, Ink(), 6.f, LMargin); Pen.Lines({ A, B }, Survey(1.f), 3.8f, LMargin + 1); });
			Row(TEXT("Light-duty road, gravel"), [&Pen, LMargin](const FVector2f& A, const FVector2f& B) { Pen.Lines({ A, B }, Ink(), 4.2f, LMargin); Pen.Lines({ A, B }, Paper(), 2.f, LMargin + 1); });
			Row(TEXT("Unimproved road, dirt"), [&Pen, LMargin](const FVector2f& A, const FVector2f& B) { Pen.Dashed({ A, B }, Ink(), 1.5f, LMargin, { 9, 5 }, false); });
			Row(TEXT("Fence line"), [&Pen, LMargin](const FVector2f& A, const FVector2f& B) { Pen.Dashed({ A, B }, Ink(), 1.f, LMargin, { 7, 4 }, false); });
			Row(TEXT("Intermittent stream"), [&Pen, LMargin](const FVector2f& A, const FVector2f& B) { Pen.Dashed({ A, B }, Water(.9f), 1.6f, LMargin, { 14, 4, 2, 4, 2, 4 }, false); });
			Row(TEXT("Building"), [&Pen, LMargin](const FVector2f& A, const FVector2f&) { Pen.Fill(A + FVector2f(20, -3), FVector2f(6, 6), Ink(), LMargin); });
			Row(TEXT("Radio telescope"), [&Pen, LMargin](const FVector2f& A, const FVector2f&) { Pen.Lines(Pen.Circle(A + FVector2f(23, 0), 4, 14), Revised(), 1.3f, LMargin); });
			Y += 30;
			for (const TCHAR* Line : { TEXT("Revisions shown in purple compiled from aerial"), S47TextCritic::T(TEXT("photographs dated 1984. This information not"),TEXT("photographs taken 1984. This information not")), TEXT("field checked.") }) { Pen.Text(Line, FVector2f(Px, Y), Small(11), Revised(), LMargin, 0.f, .5f); Y += 15; }
			Y += 6;
			Pen.Text(TEXT("Red lines: Public Land Survey, sections 1 mile square."), FVector2f(Px, Y), Small(11), Survey(.9f), LMargin, 0.f, .5f);
			Y += 22;
			for (const TCHAR* Line : { TEXT("Topography by photogrammetric methods from aerial"), S47TextCritic::T(TEXT("photographs dated 1977. Field checked 1979."),TEXT("photographs taken 1977. Field checked 1979.")) }) { Pen.Text(Line, FVector2f(Px, Y), Small(11), Ink(), LMargin, 0.f, .5f); Y += 15; }
		}
		// The night desk's stamp, in the same purple, a little crooked (D69-20261113: only while it is true, DeskStampShows); and a ring
		// where a cup stood on the sheet.
		{
			const FVector2f StampAt(Px + 150, 668);
			if (View.bDeskStamp)
			{
				// Its frame, turned with it: two rules round the words.
				const float Tw = FMath::DegreesToRadians(-4.f);
				const FVector2f Ux(FMath::Cos(Tw), FMath::Sin(Tw)), Uy(-FMath::Sin(Tw), FMath::Cos(Tw));
				for (const float Grow : { 0.f, 4.f })
				{
					const float Hw = 125 + Grow, Hh = 33 + Grow;
					Pen.Lines({ StampAt - Ux * Hw - Uy * Hh, StampAt + Ux * Hw - Uy * Hh, StampAt + Ux * Hw + Uy * Hh, StampAt - Ux * Hw + Uy * Hh, StampAt - Ux * Hw - Uy * Hh }, Revised(.65f), Grow > 0 ? 2.2f : 1.2f, LMargin);
				}
				Pen.Text(TEXT("S A R O  /  N I G H T   D E S K"), StampAt - FVector2f(0, 12), Printed(16), Revised(.75f), LMargin, .5f, .5f, false, -4.f);
				Pen.Text(TEXT("NOT TO LEAVE THE BUILDING"), StampAt + FVector2f(0, 13), Printed(13), Revised(.7f), LMargin, .5f, .5f, false, -4.f);
			}
			const FVector2f Cup(Px + 236, 548);
			for (int32 Ring = 0; Ring < 3; ++Ring)
			{
				TArray<FVector2f> Arc;
				const float R0 = 44.f + Ring * 2.2f, From = .3f + Ring * 1.1f, Span = 4.2f - Ring * .7f;
				for (int32 K = 0; K <= 30; ++K) { const float A = From + Span * K / 30; Arc.Add(Cup + FVector2f(FMath::Cos(A), FMath::Sin(A)) * R0); }
				Pen.Lines(Arc, Hue(0x7a5230, .12f + .04f * Ring), 3.f - Ring * .8f, LMargin);
			}
		}
		// MAP-20261108 (→ M3): the pencil's own key, in pencil, under the stamp: work, what to look into, and done.
		{
			const FLinearColor KeyBlue = Hue(0x24407f, .95f), KeyLead = Graphite(.92f);
			const FVector2f Work(Px + 6, 728), Ask(Px + 6, 750), Did(Px + 6, 772);
			Pen.Lines(Pen.Circle(Work, 5, 16), KeyBlue, 1.6f, LMargin);
			Pen.Text(S47FieldMap::KeyWords(0), Work + FVector2f(12, 0), Pencil(20), KeyBlue, LMargin, 0.f, .5f);
			Pen.Lines(Pen.Circle(Ask, 7, 18), KeyLead, 1.4f, LMargin);
			Pen.Text(TEXT("?"), Ask + FVector2f(0, 1), Pencil(18), KeyLead, LMargin, .5f, .5f);
			Pen.Text(S47FieldMap::KeyWords(1), Ask + FVector2f(12, 0), Pencil(20), KeyLead, LMargin, 0.f, .5f);
			Pen.Lines({ Did + FVector2f(-4, 0), Did + FVector2f(-1, 4), Did + FVector2f(6, -6) }, KeyLead, 1.6f, LMargin);
			const FVector2f Size = Pen.Text(S47FieldMap::KeyWords(2), Did + FVector2f(12, 0), Pencil(20), KeyLead, LMargin, 0.f, .5f);
			Pen.Lines({ Did + FVector2f(10, 1), Did + FVector2f(14 + Size.X, -1) }, KeyLead, 1.3f, LMargin + 1);
		}
		Pen.Text(TEXT("CALICHE, N. MEX."), FVector2f(PanelR, 744), Printed(18), Ink(), LMargin, 1.f, .5f);
		Pen.Text(TEXT("1979"), FVector2f(PanelR, 762), Small(11), Ink(), LMargin, 1.f, .5f);
		Pen.Text(TEXT("PHOTOREVISED 1984"), FVector2f(PanelR, 777), Small(11), Revised(), LMargin, 1.f, .5f);
	}
	// Out in the night, read by a flashlight: the sheet at about two thirds. Under the lamps at SARO, full.
	if (NightDim > 0) Pen.Fill(FVector2f(0, 0), FVector2f(1200, 800), FLinearColor(.02f, .015f, .03f, NightDim), LMargin + 2);
	return LMargin + 4;
}

bool S47FieldMap::DeskStampShows(bool bFirstShift, bool bSlipLive, bool bDaleOut)
{
	return bFirstShift && !bSlipLive && !bDaleOut;
}
bool S47FieldMap::SelfTest(TArray<FString>& Lines)
{
	using namespace S47FieldMapLocal;
	bool bAll = true;
	const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString(bOk ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("survey map: ") + What); };
	// D69-20261113: the desk's stamp only while the sheet is the desk's: never beside a bearing to drive to, Dale's "get outside", or free time
	Check(DeskStampShows(true, false, false) && !DeskStampShows(true, true, false) && !DeskStampShows(true, false, true) && !DeskStampShows(false, false, false),
		TEXT("the NIGHT DESK / NOT TO LEAVE THE BUILDING stamp shows on the first shift only, and never while a live slip or Dale's ask to go out says go (D69)"));
	// Every area's terms come to the same road-local point, and the heading with them (STATION 01's are turned a quarter round).
	{
		bool bSame = true, bHeading = true;
		const S47OpenLand::FSuspend Fixed; // the web version's numbers, whatever a running game has switched on
		for (const TCHAR* Area : { TEXT("saro"), TEXT("road"), TEXT("diner"), TEXT("station01") })
			for (const FVector2D& Q : { FVector2D(33, -300), FVector2D(-603, 532), FVector2D(14, 2095.5), FVector2D(170, 720) })
			{
				const FVector A = S47OpenLand::FromRoad(Area, Q.X, Q.Y);
				const double Yaw = S47OpenLand::Turned(TEXT("road"), Area, -UE_DOUBLE_HALF_PI); // facing east on the land (double: PI and HALF_PI are floats)
				double X = 0, Z = 0, Hd = 0;
				bSame &= OnSheet(Area, A.X, A.Z, Yaw, X, Z, Hd) && FMath::IsNearlyEqual(X, Q.X, 1e-6) && FMath::IsNearlyEqual(Z, Q.Y, 1e-6);
				bHeading &= FMath::IsNearlyEqual(Hd, 90.0, 1e-6);
			}
		Check(bSame, TEXT("SARO's, the road's, the diner's and STATION 01's terms put a point at the same place on the sheet"));
		Check(bHeading, TEXT("facing east is 090 on the sheet in every area, STATION 01's turned terms too"));
		double X = 0, Z = 0, Hd = 0;
		Check(OnSheet(TEXT("road"), 8000, 100, 0, X, Z, Hd) && FMath::IsNearlyEqual(Hd, 0.0, 1e-6) && OnSheet(TEXT("road"), 8000, 100, UE_DOUBLE_PI, X, Z, Hd) && FMath::IsNearlyEqual(Hd, 180.0, 1e-6), TEXT("yaw 0 is north and yaw pi is south"));
		Check(!OnSheet(TEXT("roswell"), 0, 0, 0, X, Z, Hd) && OnSheet(TEXT("room6"), 0, -8000, 0, X, Z, Hd) && FVector2D::Distance(FVector2D(X, Z), FVector2D(-17, 386)) < 30, TEXT("Roswell is off the sheet; room 6 is the motel"));
	}
	Check(Compass(0) == TEXT("north") && Compass(90) == TEXT("east") && Compass(202.5) == TEXT("south-southwest") && Compass(-22.5) == TEXT("north-northwest") && Compass(359) == TEXT("north"), TEXT("the sixteen points"));
	Check(SectionNumber(0, 0) == 6 && SectionNumber(0, 5) == 1 && SectionNumber(1, 0) == 7 && SectionNumber(5, 0) == 31 && SectionNumber(5, 5) == 36 && SectionNumber(2, 5) == 13, TEXT("sections run back and forth, 1 at the northeast corner, 36 at the southeast"));
	// Zoom and move: a page point and the land under it go both ways, and zooming keeps the land under the cursor still.
	{
		const FVector2D Middle(120, 900);
		const FVector2D Q = Project(Middle, 2.5, 140, 880), Back = Unproject(Middle, 2.5, Q);
		bool bAbout = Back.Equals(FVector2D(140, 880), 1e-9) && Q.Equals(FVector2D(FrameMidX + 50, FrameMidY - 50), 1e-9);
		const FVector2D Cursor(300, 200), Before = Unproject(Middle, 1.0, Cursor);
		const FVector2D Moved = Middle + Before - Unproject(Middle, 2.0, Cursor);
		bAbout &= Unproject(Moved, 2.0, Cursor).Equals(Before, 1e-9);
		Check(bAbout, TEXT("page to land and back; the land under the cursor stays put while zooming"));
		FVector2D A(FrameMidX, FrameMidY), B(FrameMidX + 5000, FrameMidY);
		Check(ClipToFrame(A, B) && FMath::IsNearlyEqual(B.X, FrameR, 1e-6) && InFrame(EdgeToward(FVector2D(5000, 9000), 22)), TEXT("a line and an arrow off the sheet stop at its edge"));
	}
	// Contours of a known hill: a cone 100 m high, falling a metre in ten. Its 20 ft lines must lie where the cone says, as closed rings.
	{
		FReliefSheet Peaked;
		const auto Slope = [](double X, double Z) { return 100.0 - FMath::Sqrt(X * X + Z * Z) / 10.0 - DatumM; };
		BuildRelief(Peaked, Slope, -1200, -1200, 1200, 1200, 25);
		bool bOn = true, bClosed = true;
		int32 RingCount = 0;
		double Worst = 0;
		for (const FContour& L : Peaked.Lines)
		{
			const double Want = (100.0 - (L.Ft * FootM)) * 10.0;
			if (Want <= 0 || Want >= 1150) continue;
			++RingCount;
			bClosed &= L.P.Num() > 8 && FVector2f::Distance(L.P[0], L.P.Last()) < 1.f;
			for (const FVector2f& Q : L.P) Worst = FMath::Max(Worst, FMath::Abs(Q.Size() - Want));
		}
		bOn = Worst < 15;
		// Every 20 ft from the foot of what fits on the grid (r 1150 m, 15 m under the datum) to the top (100 m).
		const int32 Planned = FMath::FloorToInt(100.0 / FootM / ContourFeet) - FMath::CeilToInt(-15.0 / FootM / ContourFeet) + 1;
		Check(RingCount == Planned, FString::Printf(TEXT("a cone has a contour every 20 feet: %d rings (%d expected)"), RingCount, Planned));
		Check(bClosed && bOn, FString::Printf(TEXT("each ring is closed and lies where the slope says, within %.1f m on a 25 m grid"), Worst));
		Check(Peaked.Spots.Num() >= 1 && Peaked.Spots[0].At.Size() < 40 && FMath::Abs(Peaked.Spots[0].Ft - FMath::RoundToInt(100 / FootM)) <= 1, TEXT("its top gets a spot height"));
		Check(Peaked.Labels.Num() > 0 && Peaked.Labels.ContainsByPredicate([](const FContourLabel& Lb) { return Lb.Ft % 100 == 0; }), TEXT("index lines carry their heights"));
	}
	Check(FMath::IsNearlyEqual(Feet(0), DatumM / FootM, 1e-6) && FMath::RoundToInt(Feet(0)) == 3888, TEXT("the road's datum is about 3,890 feet"));
	{
		FS47MapView V; V.bField = V.bMe = true; V.MeX = 33; V.MeZ = -260; V.MeHeading = 180;
		const TArray<FString> D = Description(V);
		Check(D.Num() >= 2 && D[1].Contains(TEXT("facing south")), TEXT("the reading says where you are and which way you face"));
	}
	// D45-20261110 (Tom's d45 map: the slip's "D1 12:28" in section 31, far south of the land): a wedge's lines end at the rim, and the
	// label of one with no circle sits on the land for any direction; Tom's own (205, give or take 40) too. A slip's circle rides in the
	// view and is read out.
	{
		const FVector2D Saro(33, -300);
		const auto EndOf = [](const FVector2D& O, double Deg) { const double A = FMath::DegreesToRadians(Deg), L = RimReach(O, Deg); return O + FVector2D(FMath::Sin(A), -FMath::Cos(A)) * L; };
		const FVector2D Tom = EndOf(Saro, 205);
		bool bOnLand = true;
		for (int32 Deg = 0; Deg < 360; ++Deg) { const FVector2D Tag = FMath::Lerp(Saro, EndOf(Saro, Deg), .6); bOnLand &= S47OpenLand::InRim(Tag.X, Tag.Y) && S47OpenLand::InRim(EndOf(Saro, Deg).X, EndOf(Saro, Deg).Y, -1); }
		for (const double Deg : { 165.0, 205.0, 245.0 }) { const FVector2D Tag = FMath::Lerp(Saro, EndOf(Saro, Deg), .6); bOnLand &= S47OpenLand::InRim(Tag.X, Tag.Y, 100); }
		Check((FMath::IsNearlyEqual(Tom.Y, S47OpenLand::RimZ1, 1.0) || FMath::IsNearlyEqual(Tom.X, S47OpenLand::RimX0, 1.0)) && bOnLand && RimReach(FVector2D(99999, 0), 90) == 0,
			TEXT("a bearing's lines stop at the rim, and its label is on the land in every direction (Tom's 205, give or take 40, too)"));
		FS47MapView V; V.bField = true;
		FSlipCircle C; C.X = -540; C.Z = 1310; C.R = 450; C.Label = TEXT("Day 1 slip, 12:28"); C.Where = TEXT("1.1 miles south-southwest of SARO");
		AddSlipCircle(V, C);
		const TArray<FSlipCircle> Back = SlipCircles(V);
		const TArray<FString> D = Description(V);
		Check(Back.Num() == 1 && Back[0].X == C.X && Back[0].Z == C.Z && Back[0].R == C.R && Back[0].Label == C.Label && !Back[0].bChecked && Back[0].Where == C.Where
			&& D.ContainsByPredicate([](const FString& L) { return L.StartsWith(TEXT("A pencilled circle 1.1 miles south-southwest of SARO (Day 1 slip, 12:28), not looked at yet")); }),
			TEXT("a slip's circle rides in the view with its label and is read out where it is"));
	}
	// MAP-20261108 (→ M3, Tom 8 Nov: work pencilled in by its place, struck through when done): a job gone from one gathering to the
	// next is struck at its place for the rest of the day; one held back only from sight (the round after 19:00) is not; a new day and
	// a new game start clean; six at most. The struck ones ride in the view and are read out; the pencil's key and the new labels keep
	// to the spoiler limits.
	{
		const auto Job = [](const TCHAR* Key, double X, double Z, const TCHAR* Text) { FS47MapJob J; J.X = X; J.Z = Z; J.Text = Text; return TPair<FString, FS47MapJob>(Key, J); };
		FJobLedger L;
		Settle(L, 7, 3, { Job(TEXT("mail"), 10, 20, TEXT("mail in the box")), Job(TEXT("round:pump"), 30, 40, TEXT("round: the pump")), Job(TEXT("tripcamera"), 50, 60, TEXT("Trip camera: set it out here")) });
		const bool bNoneYet = L.Done.IsEmpty() && L.Live.Num() == 3;
		Settle(L, 7, 3, { Job(TEXT("round:pump"), 30, 40, TEXT("round: the pump")), Job(TEXT("tripcamera"), 52, 61, TEXT("Trip camera (set)")) });
		const bool bStruck = L.Done.Num() == 1 && L.Done[0].Key == TEXT("mail") && L.Done[0].Value.X == 10 && L.Done[0].Value.Text == TEXT("mail in the box");
		Settle(L, 7, 3, { Job(TEXT("tripcamera"), 52, 61, TEXT("Trip camera (set)")) }, { TEXT("round:") });
		const bool bHeld = L.Done.Num() == 1 && !L.Done.ContainsByPredicate([](const TPair<FString, FS47MapJob>& P) { return P.Key.StartsWith(TEXT("round:")); });
		Settle(L, 7, 3, { Job(TEXT("mail"), 11, 20, TEXT("mail in the box")) });
		const bool bBack = L.Done.Num() == 1 && L.Done[0].Key == TEXT("tripcamera") && L.Done[0].Value.Text == TEXT("Trip camera (set)");
		Settle(L, 7, 4, {});
		const bool bNewDay = L.Done.IsEmpty() && L.Live.IsEmpty();
		for (int32 I = 0; I < 9; ++I) { Settle(L, 7, 4, { Job(*FString::Printf(TEXT("fault:S-%02d"), I + 1), I, 0, TEXT("drive fault")) }); }
		Settle(L, 7, 4, {});
		const bool bCapped = L.Done.Num() == DoneMost && L.Done.Last().Key == TEXT("fault:S-09");
		Settle(L, 8, 4, {});
		const bool bNewGame = L.Done.IsEmpty();
		Check(bNoneYet && bStruck && bHeld && bBack && bNewDay && bCapped && bNewGame,
			TEXT("a job gone from the sheet is struck at its place for the day (one only out of sight is not, one back is live again); a new day or game starts clean; six at most"));
		FS47MapView V; V.bField = true;
		FS47MapJob Live; Live.X = 1; Live.Z = 2; Live.Text = FS47CaseFieldTests::MapLabel(2, false); V.Jobs.Add(Live);
		FS47MapJob Did; Did.X = 5; Did.Z = 6; Did.Text = TEXT("logger: fetch it"); AddDone(V, Did);
		const TArray<FS47MapJob> Back = DoneJobs(V);
		const TArray<FString> D = Description(V);
		Check(Back.Num() == 1 && Back[0].X == 5 && Back[0].Z == 6 && Back[0].Text == Did.Text && SlipCircles(V).IsEmpty()
			&& D.ContainsByPredicate([](const FString& Ln) { return Ln.StartsWith(TEXT("Struck through, done today: logger: fetch it")); })
			&& D.ContainsByPredicate([](const FString& Ln) { return Ln.Contains(TEXT("case test: field post")); }),
			TEXT("work done rides in the view apart from the slips' circles and is read out struck through; the live work by its place"));
		bool bPlain = true;
		TArray<FString> Said = { KeyWords(0), KeyWords(1), KeyWords(2), TEXT("logger recording"), TEXT("logger: fetch it") };
		for (int32 T = 0; T < 3; ++T) { Said.Add(FS47CaseFieldTests::MapLabel(T, false)); Said.Add(FS47CaseFieldTests::MapLabel(T, true)); }
		for (const FString& Words : Said) bPlain &= !Words.IsEmpty() && Words.Len() <= 28 && S47Script::LintText(Words).IsEmpty();
		Check(bPlain && FS47CaseFieldTests::MapLabel(0, true) == TEXT("case test: roof plate (set)") && FS47CaseFieldTests::MapLabel(1, false) == TEXT("case test: gate seal"),
			TEXT("the case test's, the logger's and the key's pencil words are short and plain"));
	}
	{ // MAP-DONE-CIRCLES-20261124: found, grey until the next 08:00; cold, gone; unfound, red until cold
		const double D2 = 86400.;
		const double Found = D2 + 3 * 3600., Slip = D2 + 2.5 * 3600., Cold = D2 + 12 * 3600.;
		using E = ECircleState;
		const bool bStates = CircleState(true, Found, Found + 60, Cold) == E::Grey && CircleState(true, Found, D2 + 8 * 3600. - 1, Cold) == E::Grey
			&& CircleState(true, Found, D2 + 8 * 3600., Cold) == E::Gone && CircleState(false, -1, Slip + 60, Cold) == E::Red
			&& CircleState(false, -1, Cold, Cold) == E::Gone && CircleState(false, -1, D2 * 9, -1) == E::Red && CircleState(true, -1, Found, Cold) == E::Gone
			&& CircleState(true, D2 + 10 * 3600., D2 + 23 * 3600., Cold) == E::Grey && CircleState(true, D2 + 10 * 3600., 2 * D2 + 8 * 3600., Cold) == E::Gone
			&& NextMorning(D2 + 8 * 3600.) == 2 * D2 + 8 * 3600. && NextMorning(D2 + 7 * 3600.) == D2 + 8 * 3600.;
		Check(bStates, TEXT("MAP-DONE-CIRCLES: a found circle is grey to the next 08:00, then gone; an unfound one red until cold, then gone"));
	}
	// MAP-D62-20261112 (Tom, d62): the sheet opened again, the circle already framed once, zoomed in on the player elsewhere and with
	// no wedge left: it frames the circle again, which is drawn without its wedge; the map's hand cursor is one that shows.
	if (FSlateApplication::IsInitialized())
	{
		FViewMemory& Kept = Memory();
		const FViewMemory Was = Kept;
		FS47MapView V; V.bField = V.bMe = true; V.MeX = -20; V.MeZ = 150; V.MeHeading = 180;
		FSlipCircle C; C.X = 170; C.Z = 720; C.R = 150; C.Label = TEXT("Day 1 slip, 11:36"); C.Where = TEXT("south of SARO"); C.Fade = .3f;
		AddSlipCircle(V, C);
		Kept.LastCircle = C.Label; Kept.Scale = 3; Kept.Middle = FVector2D(-20, 150); Kept.LastMe = FVector2D(-20, 150);
		const TSharedRef<SS47FieldMap> Sheet = SNew(SS47FieldMap).View(V).Width(900.f);
		const bool bFramed = InFrame(Project(Sheet->Centre(), Sheet->ScaleNow(), C.X, C.Z)) && InFrame(Project(Sheet->Centre(), Sheet->ScaleNow(), V.MeX, V.MeZ));
		Kept.Scale = 3; Kept.Middle = FVector2D(-20, 150);
		FSlipCircle Done = C; Done.bChecked = true;
		FS47MapView Looked = V; Looked.Marks.Reset(); AddSlipCircle(Looked, Done);
		const TSharedRef<SS47FieldMap> Again = SNew(SS47FieldMap).View(Looked).Width(900.f);
		const bool bLeft = FMath::IsNearlyEqual(Again->ScaleNow(), 3.0) && V.Sectors.IsEmpty() && SlipCircles(V).Num() == 1;
		Kept = Was;
		// TOM-BURST-20261117: a burst's circle after an open slip's does not take the framing from it; alone, or with the slip looked at, it does
		FSlipCircle Burst = C; Burst.Label = TEXT("Night 1 array, 00:04"); Burst.X = -130; Burst.Z = 950; Burst.Fade = 1.f;
		const bool bBurst = IsBurstCircle(Burst) && !IsBurstCircle(C) && FramedCircle({ C, Burst }) == 0 && FramedCircle({ Done, Burst }) == 1 && FramedCircle({ Burst }) == 0
			&& FramedCircle({ Done }) == INDEX_NONE && FramedCircle({}) == INDEX_NONE;
		Check(bBurst, TEXT("TOM-BURST: the sheet frames an open slip's or the mission's circle before the array burst's, the burst's only when no other is open"));
		Check(bFramed && bLeft && S47Theme::GrabCursor(false) != EMouseCursor::None && S47Theme::GrabCursor(true) != EMouseCursor::None,
			TEXT("opened again with its circle off the sheet, the map frames the circle not yet looked at (none once looked at), drawn without its wedge; its hand cursor shows"));
	}
	return bAll;
}
