#include "S47TownMap.h"

#include "S47RoadTerrain.h"
#include "S47TownRoad.h"
#include "Algo/BinarySearch.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/AutomationTest.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47TownMap, Log, All);

// PCG-CALICHE-20261123: see S47TownMap.h. Everything below is behind s47.townmap.Enable (default 0).
namespace S47TownMapLocal
{
	TAutoConsoleVariable<int32> CvEnable(TEXT("s47.townmap.Enable"), 0,
		TEXT("Town map (PCG-CALICHE-20261123): 1 builds the places in Config/TownMap with the town tools (roads, lots, terraces, stairs, walls, facades) in empty places; 0 the town exactly as in 0.9.193 (nothing loaded, nothing built). Read at the Freeform start."));
	TAutoConsoleVariable<int32> CvPlaceHamlet(TEXT("s47.townmap.Place.mesa_hamlet"), 1,
		TEXT("Town map: 1 builds the fictional slope hamlet Ladera (Config/TownMap/mesa_hamlet.json) when s47.townmap.Enable is 1; 0 leaves it out."));
	TAutoConsoleVariable<int32> CvPlaceCaliche(TEXT("s47.townmap.Place.caliche"), 0,
		TEXT("Town map: 1 builds Config/TownMap/caliche.json when it exists and s47.townmap.Enable is 1 (not yet: the export is the step after M4); 0 Caliche as built by S47TownSites (default)."));
	TAutoConsoleVariable<int32> CvStrict(TEXT("s47.townmap.Strict"), 1,
		TEXT("Town map: 1 a place whose map breaks a rule (S47 TOWNMAP FAIL in the log) is not built; 0 it is built anyway, with the fails logged."));

	TArray<FS47TownTool>& ToolList() { static TArray<FS47TownTool> L; return L; }
	TMap<FString, TUniquePtr<FS47TownPlan>>& PlanMap() { static TMap<FString, TUniquePtr<FS47TownPlan>> M; return M; }
	constexpr double NaN = std::numeric_limits<double>::quiet_NaN();

	// ---------------- JSON helpers ----------------
	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double Def)
	{
		double V = 0;
		return O.IsValid() && O->TryGetNumberField(K, V) ? V : Def;
	}
	FString Str(const TSharedPtr<FJsonObject>& O, const TCHAR* K, const FString& Def = FString())
	{
		FString V;
		return O.IsValid() && O->TryGetStringField(K, V) ? V : Def;
	}
	bool Bool(const TSharedPtr<FJsonObject>& O, const TCHAR* K, bool bDef)
	{
		bool b = false;
		return O.IsValid() && O->TryGetBoolField(K, b) ? b : bDef;
	}
	const TArray<TSharedPtr<FJsonValue>>* Arr(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		return O.IsValid() && O->TryGetArrayField(K, A) ? A : nullptr;
	}
	bool ReadPt(const TSharedPtr<FJsonValue>& V, FS47MapPt& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!V.IsValid() || !V->TryGetArray(A) || A->Num() < 2) return false;
		double X = 0, Z = 0, Y = 0;
		if (!(*A)[0]->TryGetNumber(X) || !(*A)[1]->TryGetNumber(Z)) return false;
		Out.X = X; Out.Z = Z;
		Out.bHasY = A->Num() >= 3 && (*A)[2]->TryGetNumber(Y);
		Out.Y = Out.bHasY ? Y : 0;
		return true;
	}
	bool ReadPts(const TSharedPtr<FJsonObject>& O, const TCHAR* K, TArray<FS47MapPt>& Out, FString& Err, const FString& Id)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = Arr(O, K);
		if (!A) { Err = FString::Printf(TEXT("%s: no \"%s\""), *Id, K); return false; }
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			FS47MapPt P;
			if (!ReadPt(V, P)) { Err = FString::Printf(TEXT("%s: a point of \"%s\" is not [x, z] or [x, z, y]"), *Id, K); return false; }
			Out.Add(P);
		}
		return true;
	}
	bool ReadPoly(const TSharedPtr<FJsonObject>& O, const TCHAR* K, TArray<FVector2D>& Out, FString& Err, const FString& Id)
	{
		TArray<FS47MapPt> P;
		if (!ReadPts(O, K, P, Err, Id)) return false;
		for (const FS47MapPt& Q : P) Out.Add(Q.XZ());
		// closed: a last point equal to the first is the same polygon
		if (Out.Num() >= 2 && FVector2D::Distance(Out[0], Out.Last()) < 1e-6) Out.Pop();
		return true;
	}
	bool ReadXZ(const TSharedPtr<FJsonObject>& O, const TCHAR* K, FVector2D& Out, FString& Err, const FString& Id)
	{
		TSharedPtr<FJsonValue> V;
		if (O.IsValid()) V = O->TryGetField(K);
		FS47MapPt P;
		if (!ReadPt(V, P)) { Err = FString::Printf(TEXT("%s: \"%s\" is not [x, z]"), *Id, K); return false; }
		Out = P.XZ();
		return true;
	}

	// ---------------- spline ----------------
	/** Centripetal Catmull-Rom (Barry-Goldman) between P1 and P2 at T in [0, 1]. */
	FVector2D CatmullRom(const FVector2D& P0, const FVector2D& P1, const FVector2D& P2, const FVector2D& P3, double T)
	{
		const auto Knot = [](double Ti, const FVector2D& A, const FVector2D& B) { return Ti + FMath::Max(FMath::Sqrt(FVector2D::Distance(A, B)), 1e-4); };
		const double T0 = 0, T1 = Knot(T0, P0, P1), T2 = Knot(T1, P1, P2), T3 = Knot(T2, P2, P3);
		const double U = FMath::Lerp(T1, T2, T);
		const FVector2D A1 = (T1 - U) / (T1 - T0) * P0 + (U - T0) / (T1 - T0) * P1;
		const FVector2D A2 = (T2 - U) / (T2 - T1) * P1 + (U - T1) / (T2 - T1) * P2;
		const FVector2D A3 = (T3 - U) / (T3 - T2) * P2 + (U - T2) / (T3 - T2) * P3;
		const FVector2D B1 = (T2 - U) / (T2 - T0) * A1 + (U - T0) / (T2 - T0) * A2;
		const FVector2D B2 = (T3 - U) / (T3 - T1) * A2 + (U - T1) / (T3 - T1) * A3;
		return (T2 - U) / (T2 - T1) * B1 + (U - T1) / (T2 - T1) * B2;
	}
	/** Sample, and where each control point landed (its sample index). */
	TArray<FVector2D> SampleEx(const TArray<FVector2D>& Pts, bool bSmooth, double Step, TArray<int32>* CtrlIdx)
	{
		TArray<FVector2D> Out;
		if (CtrlIdx) CtrlIdx->Reset();
		if (Pts.Num() == 0) return Out;
		Step = FMath::Max(Step, 0.05);
		Out.Add(Pts[0]);
		if (CtrlIdx) CtrlIdx->Add(0);
		const int32 N = Pts.Num();
		for (int32 I = 0; I + 1 < N; ++I)
		{
			const FVector2D& P1 = Pts[I];
			const FVector2D& P2 = Pts[I + 1];
			const FVector2D P0 = I > 0 ? Pts[I - 1] : P1 * 2 - P2;
			const FVector2D P3 = I + 2 < N ? Pts[I + 2] : P2 * 2 - P1;
			const double Len = FVector2D::Distance(P1, P2);
			const int32 Steps = FMath::Max(1, FMath::CeilToInt(Len / Step));
			for (int32 K = 1; K <= Steps; ++K)
			{
				const double T = double(K) / Steps;
				Out.Add(K == Steps ? P2 : (bSmooth && N > 2 ? CatmullRom(P0, P1, P2, P3, T) : FMath::Lerp(P1, P2, T)));
			}
			if (CtrlIdx) CtrlIdx->Add(Out.Num() - 1);
		}
		return Out;
	}
	double SegDist(const FVector2D& P, const FVector2D& A, const FVector2D& B, double* OutT = nullptr)
	{
		const FVector2D AB = B - A;
		const double L2 = AB.SizeSquared();
		const double T = L2 > 0 ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / L2, 0.0, 1.0) : 0.0;
		if (OutT) *OutT = T;
		return FVector2D::Distance(P, A + AB * T);
	}
	bool SegCross(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D)
	{
		const auto Orient = [](const FVector2D& P, const FVector2D& Q, const FVector2D& R) { return FVector2D::CrossProduct(Q - P, R - P); };
		const double D1 = Orient(C, D, A), D2 = Orient(C, D, B), D3 = Orient(A, B, C), D4 = Orient(A, B, D);
		return ((D1 > 0 && D2 < 0) || (D1 < 0 && D2 > 0)) && ((D3 > 0 && D4 < 0) || (D3 < 0 && D4 > 0));
	}
	/** Highest ground under a polygon: its corners and a grid at most ~1 m (no more than 64 x 64 samples). */
	double MaxGroundUnder(const FS47TownPlan& Plan, const TArray<FVector2D>& Poly)
	{
		double Hi = -TNumericLimits<double>::Max();
		for (const FVector2D& P : Poly) Hi = FMath::Max(Hi, Plan.GroundY(P.X, P.Y));
		const FBox2D B = S47TownMap::Bounds(Poly);
		if (!B.bIsValid) return Hi;
		const int32 NX = FMath::Clamp(FMath::CeilToInt(B.GetSize().X), 1, 64), NZ = FMath::Clamp(FMath::CeilToInt(B.GetSize().Y), 1, 64);
		for (int32 I = 0; I <= NX; ++I)
			for (int32 J = 0; J <= NZ; ++J)
			{
				const double X = FMath::Lerp(B.Min.X, B.Max.X, double(I) / NX), Z = FMath::Lerp(B.Min.Y, B.Max.Y, double(J) / NZ);
				if (S47TownMap::PointInPolygon(Poly, X, Z)) Hi = FMath::Max(Hi, Plan.GroundY(X, Z));
			}
		return Hi;
	}
	TSharedPtr<FJsonObject> ParseObject(const FString& Json, FString& Err)
	{
		TSharedPtr<FJsonObject> Root;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid()) { Err = TEXT("not a JSON object"); return nullptr; }
		return Root;
	}
}

using namespace S47TownMapLocal;

// ======================================================================== the map's own helpers

FVector2D FS47MapBuilding::DoorPoint(int32 DoorIndex) const
{
	if (!Doors.IsValidIndex(DoorIndex) || Footprint.Num() < 2) return FVector2D::ZeroVector;
	const FS47MapDoor& D = Doors[DoorIndex];
	const int32 E = ((D.Edge % Footprint.Num()) + Footprint.Num()) % Footprint.Num();
	return FMath::Lerp(Footprint[E], Footprint[(E + 1) % Footprint.Num()], FMath::Clamp(D.At, 0.0, 1.0));
}

FVector2D FS47MapBuilding::DoorNormal(int32 DoorIndex) const
{
	if (!Doors.IsValidIndex(DoorIndex) || Footprint.Num() < 3) return FVector2D::ZeroVector;
	const int32 E = ((Doors[DoorIndex].Edge % Footprint.Num()) + Footprint.Num()) % Footprint.Num();
	const FVector2D Dir = (Footprint[(E + 1) % Footprint.Num()] - Footprint[E]).GetSafeNormal();
	FVector2D N(Dir.Y, -Dir.X);
	const FVector2D Mid = DoorPoint(DoorIndex);
	if (S47TownMap::PointInPolygon(Footprint, Mid.X + N.X * 0.1, Mid.Y + N.Y * 0.1)) N = -N;
	return N;
}

// ======================================================================== the plan

const FS47MapRoad* FS47TownPlan::FindRoad(const FString& Id) const { return Map.Roads.FindByPredicate([&Id](const FS47MapRoad& R) { return R.Id == Id; }); }
const FS47MapLot* FS47TownPlan::FindLot(const FString& Id) const { return Map.Lots.FindByPredicate([&Id](const FS47MapLot& R) { return R.Id == Id; }); }
const FS47MapTerrace* FS47TownPlan::FindTerrace(const FString& Id) const { return Map.Terraces.FindByPredicate([&Id](const FS47MapTerrace& R) { return R.Id == Id; }); }
const FS47MapBuilding* FS47TownPlan::FindBuilding(const FString& Id) const { return Map.Buildings.FindByPredicate([&Id](const FS47MapBuilding& R) { return R.Id == Id; }); }
const FS47MapStyle* FS47TownPlan::Style(const FString& Group, const FString& Id) const { return Styles.Find(Group + TEXT("/") + Id); }

double FS47TownPlan::RoadY(const FString& RoadId, double S) const
{
	if (const FS47RoadProfile* P = RoadProfiles.Find(RoadId); P && P->S.Num() > 0) return S47TownMap::ProfileAt(P->S, P->Y, S);
	const FS47MapRoad* R = FindRoad(RoadId);
	if (!R || R->S.Num() == 0) return NaN;
	return S47TownMap::ProfileAt(R->S, R->GroundY, S);
}

FVector2D FS47TownPlan::RoadAt(const FString& RoadId, double S, FVector2D* OutTangent) const
{
	const FS47MapRoad* R = FindRoad(RoadId);
	if (!R) { if (OutTangent) *OutTangent = FVector2D(1, 0); return FVector2D::ZeroVector; }
	return S47TownMap::LineAt(R->Line, R->S, S, OutTangent);
}

FS47TownPlan::FNear FS47TownPlan::RoadNearest(const FString& RoadId, double X, double Z) const
{
	FNear N;
	if (const FS47MapRoad* R = FindRoad(RoadId)) S47TownMap::LineNearest(R->Line, R->S, X, Z, N.S, N.Dist);
	return N;
}

double FS47TownPlan::RoadHalf(const FString& RoadId) const
{
	const FS47MapRoad* R = FindRoad(RoadId);
	return R ? R->Width * 0.5 + R->Shoulder + R->Curb : 0;
}

double FS47TownPlan::LevelY(const FString& LevelId) const
{
	const double* Y = Levels.Find(LevelId);
	return Y ? *Y : NaN;
}

double FS47TownPlan::OnY(const FString& Id, double X, double Z) const
{
	if (!Id.IsEmpty())
	{
		if (FindRoad(Id)) return RoadY(Id, RoadNearest(Id, X, Z).S);
		if (const double* Y = Levels.Find(Id)) return *Y;
	}
	return GroundY(X, Z);
}

double FS47TownPlan::GroundY(double X, double Z) const
{
	return TestGround ? TestGround(X, Z) : S47RoadTerrain::SurfaceY(X, Z);
}

void FS47TownPlan::SetRoadProfile(const FString& RoadId, const TArray<double>& S, const TArray<double>& Y)
{
	if (S.Num() != Y.Num() || S.Num() == 0) { Fail(RoadId, TEXT("road profile with mismatched or no samples")); return; }
	FS47RoadProfile& P = RoadProfiles.FindOrAdd(RoadId);
	P.S = S; P.Y = Y;
}

void FS47TownPlan::SetLevel(const FString& LevelId, double Y) { Levels.Add(LevelId, Y); }

void FS47TownPlan::Fail(const FString& Id, const FString& Why)
{
	const FString Line = FString::Printf(TEXT("%s %s %s"), *Map.Place, *Id, *Why);
	Fails.Add(Line);
	if (!TestGround) UE_LOG(LogS47TownMap, Warning, TEXT("S47 TOWNMAP FAIL: %s"), *Line);
}

FString FS47TownPlan::WalkId(const FString& ElementId)
{
	int32& N = IdCount.FindOrAdd(ElementId);
	return FString::Printf(TEXT("tm:%s:%s:%d"), *Map.Place, *ElementId, N++);
}

// ======================================================================== S47TownMap

namespace S47TownMap
{
	bool Enabled() { return CvEnable.GetValueOnGameThread() == 1; }

	bool PlaceEnabled(const FString& Place)
	{
		if (!Enabled()) return false;
		static TMap<FString, IConsoleVariable*> Cache;
		IConsoleVariable* V = nullptr;
		if (IConsoleVariable** Found = Cache.Find(Place))
		{
			V = *Found;
		}
		else
		{
			V = IConsoleManager::Get().FindConsoleVariable(*(TEXT("s47.townmap.Place.") + Place));
			if (V) Cache.Add(Place, V);
		}
		if (V) return V->GetInt() != 0;
		return Place != TEXT("caliche");
	}

	void RegisterTool(int32 Stage, const FString& Name, TFunction<bool(FS47TownPlan&, AS47Web*)> Fn)
	{
		FS47TownTool T; T.Stage = Stage; T.Name = Name; T.Fn = MoveTemp(Fn);
		TArray<FS47TownTool>& L = ToolList();
		L.Add(MoveTemp(T));
		L.StableSort([](const FS47TownTool& A, const FS47TownTool& B) { return A.Stage < B.Stage; });
	}
	const TArray<FS47TownTool>& Tools() { return ToolList(); }

	FString ConfigPath(const FString& File) { return FPaths::ProjectConfigDir() / TEXT("TownMap") / File; }

	bool ParseMap(const FString& Json, FS47TownMapData& Out, FString& Err)
	{
		const TSharedPtr<FJsonObject> Root = ParseObject(Json, Err);
		if (!Root) return false;
		Out = FS47TownMapData();
		Out.Version = int32(Num(Root, TEXT("version"), 1));
		Out.Place = Str(Root, TEXT("place"));
		Out.Area = Str(Root, TEXT("area"), TEXT("road"));
		if (Out.Place.IsEmpty()) { Err = TEXT("no \"place\""); return false; }
		if (Out.Version != 1) { Err = FString::Printf(TEXT("version %d (this build reads 1)"), Out.Version); return false; }
		const auto Each = [&Root](const TCHAR* K, TFunctionRef<bool(const TSharedPtr<FJsonObject>&, const FString&)> F) -> bool
		{
			if (const TArray<TSharedPtr<FJsonValue>>* A = Arr(Root, K))
				for (const TSharedPtr<FJsonValue>& V : *A)
				{
					const TSharedPtr<FJsonObject>* O = nullptr;
					if (!V->TryGetObject(O)) return false;
					if (!F(*O, Str(*O, TEXT("id")))) return false;
				}
			return true;
		};
		bool bOk = Each(TEXT("roads"), [&](const TSharedPtr<FJsonObject>& O, const FString& Id)
		{
			FS47MapRoad R; R.Id = Id;
			R.Kind = Str(O, TEXT("kind"), R.Kind);
			R.Width = Num(O, TEXT("width"), R.Width);
			R.Shoulder = Num(O, TEXT("shoulder"), R.Shoulder);
			R.Curb = Num(O, TEXT("curb"), R.Curb);
			R.MaxGrade = Num(O, TEXT("max_grade"), -1);
			R.bSmooth = Bool(O, TEXT("smooth"), false);
			R.Joins = Str(O, TEXT("joins"));
			if (!ReadPts(O, TEXT("points"), R.Points, Err, Id)) return false;
			Out.Roads.Add(MoveTemp(R));
			return true;
		});
		bOk = bOk && Each(TEXT("lots"), [&](const TSharedPtr<FJsonObject>& O, const FString& Id)
		{
			FS47MapLot L; L.Id = Id;
			L.Surface = Str(O, TEXT("surface"), L.Surface);
			L.Road = Str(O, TEXT("road"));
			if (!ReadPoly(O, TEXT("polygon"), L.Polygon, Err, Id)) return false;
			Out.Lots.Add(MoveTemp(L));
			return true;
		});
		bOk = bOk && Each(TEXT("terraces"), [&](const TSharedPtr<FJsonObject>& O, const FString& Id)
		{
			FS47MapTerrace T; T.Id = Id;
			T.Wall = Str(O, TEXT("wall"), T.Wall);
			T.bRail = Bool(O, TEXT("rail"), false);
			double Top = 0;
			T.bTopAuto = !(O->TryGetNumberField(TEXT("top"), Top));
			T.Top = Top;
			if (T.bTopAuto && Str(O, TEXT("top"), TEXT("auto")) != TEXT("auto")) { Err = Id + TEXT(": \"top\" is neither a number nor \"auto\""); return false; }
			if (!ReadPoly(O, TEXT("polygon"), T.Polygon, Err, Id)) return false;
			Out.Terraces.Add(MoveTemp(T));
			return true;
		});
		bOk = bOk && Each(TEXT("stairs"), [&](const TSharedPtr<FJsonObject>& O, const FString& Id)
		{
			FS47MapStair S; S.Id = Id;
			S.Width = Num(O, TEXT("width"), S.Width);
			S.FromOn = Str(O, TEXT("from_on"));
			S.ToOn = Str(O, TEXT("to_on"));
			if (!ReadXZ(O, TEXT("from"), S.From, Err, Id) || !ReadXZ(O, TEXT("to"), S.To, Err, Id)) return false;
			Out.Stairs.Add(MoveTemp(S));
			return true;
		});
		bOk = bOk && Each(TEXT("walls"), [&](const TSharedPtr<FJsonObject>& O, const FString& Id)
		{
			FS47MapWall W; W.Id = Id;
			W.Kind = Str(O, TEXT("kind"), W.Kind);
			W.On = Str(O, TEXT("on"));
			W.Height = Num(O, TEXT("height"), W.Height);
			W.bClosed = Bool(O, TEXT("closed"), false);
			if (!ReadPts(O, TEXT("points"), W.Points, Err, Id)) return false;
			if (const TArray<TSharedPtr<FJsonValue>>* A = Arr(O, TEXT("openings")))
				for (const TSharedPtr<FJsonValue>& V : *A)
				{
					const TSharedPtr<FJsonObject>* Op = nullptr;
					if (!V->TryGetObject(Op)) { Err = Id + TEXT(": an opening is not an object"); return false; }
					FS47MapOpening P;
					P.At = Num(*Op, TEXT("at"), 0);
					P.Width = Num(*Op, TEXT("width"), P.Width);
					P.Kind = Str(*Op, TEXT("kind"), P.Kind);
					W.Openings.Add(P);
				}
			Out.Walls.Add(MoveTemp(W));
			return true;
		});
		bOk = bOk && Each(TEXT("buildings"), [&](const TSharedPtr<FJsonObject>& O, const FString& Id)
		{
			FS47MapBuilding B; B.Id = Id;
			B.Style = Str(O, TEXT("style"), B.Style);
			B.Front = Str(O, TEXT("front"));
			B.Grammar = Str(O, TEXT("grammar"));
			B.Remodel = Str(O, TEXT("remodel"));
			B.On = Str(O, TEXT("on"));
			B.Floors = FMath::Max(1, int32(Num(O, TEXT("floors"), 1)));
			if (!ReadPoly(O, TEXT("footprint"), B.Footprint, Err, Id)) return false;
			if (const TArray<TSharedPtr<FJsonValue>>* A = Arr(O, TEXT("doors")))
				for (const TSharedPtr<FJsonValue>& V : *A)
				{
					const TSharedPtr<FJsonObject>* D = nullptr;
					if (!V->TryGetObject(D)) { Err = Id + TEXT(": a door is not an object"); return false; }
					FS47MapDoor Dr;
					Dr.Edge = int32(Num(*D, TEXT("edge"), 0));
					Dr.At = Num(*D, TEXT("at"), 0.5);
					Dr.Width = Num(*D, TEXT("width"), Dr.Width);
					Dr.Kind = Str(*D, TEXT("kind"), Dr.Kind);
					B.Doors.Add(Dr);
				}
			if (const TArray<TSharedPtr<FJsonValue>>* A = Arr(O, TEXT("hides")))
				for (const TSharedPtr<FJsonValue>& V : *A) { FString H; if (V->TryGetString(H)) B.Hides.Add(H); }
			Out.Buildings.Add(MoveTemp(B));
			return true;
		});
		if (!bOk && Err.IsEmpty()) Err = TEXT("an element is not an object");
		return bOk;
	}

	bool ParseStyles(const FString& Json, TMap<FString, FS47MapStyle>& Out, FString& Err)
	{
		const TSharedPtr<FJsonObject> Root = ParseObject(Json, Err);
		if (!Root) return false;
		for (const auto& G : Root->Values)
		{
			const TSharedPtr<FJsonObject>* GO = nullptr;
			if (!G.Value->TryGetObject(GO)) continue;   // "version", "note" and such
			for (const auto& E : (*GO)->Values)
			{
				const TSharedPtr<FJsonObject>* EO = nullptr;
				if (!E.Value->TryGetObject(EO)) continue;
				FS47MapStyle S; S.Id = FString(E.Key); S.Group = FString(G.Key);
				for (const auto& F : (*EO)->Values)
				{
					double D = 0; FString T; bool b = false;
					if (F.Value->Type == EJson::Number && F.Value->TryGetNumber(D)) S.Num.Add(FString(F.Key), D);
					else if (F.Value->Type == EJson::Boolean && F.Value->TryGetBool(b)) S.Num.Add(FString(F.Key), b ? 1 : 0);
					else if (F.Value->Type == EJson::String && F.Value->TryGetString(T)) S.Str.Add(FString(F.Key), T);
				}
				Out.Add(S.Group + TEXT("/") + S.Id, MoveTemp(S));
			}
		}
		return true;
	}

	void Evaluate(FS47TownPlan& Plan)
	{
		for (FS47MapRoad& R : Plan.Map.Roads)
		{
			if (R.MaxGrade < 0)
			{
				const FS47MapStyle* St = Plan.Style(TEXT("roads"), R.Kind);
				R.MaxGrade = St ? St->N(TEXT("max_grade"), 0.12) : 0.12;
			}
			TArray<FVector2D> Ctrl;
			for (FS47MapPt& P : R.Points) { if (!P.bHasY) P.Y = Plan.GroundY(P.X, P.Z); Ctrl.Add(P.XZ()); }
			TArray<int32> Idx;
			R.Line = SampleEx(Ctrl, R.bSmooth, 1.0, &Idx);
			R.S = ArcLengths(R.Line);
			R.Length = R.S.Num() ? R.S.Last() : 0;
			R.GroundY.SetNum(R.Line.Num());
			for (int32 I = 0; I < R.Line.Num(); ++I) R.GroundY[I] = Plan.GroundY(R.Line[I].X, R.Line[I].Y);
			// a span where at least one point gives y follows those endpoint heights (ground where omitted, lerped by arc length)
			for (int32 C = 0; C + 1 < R.Points.Num() && C + 1 < Idx.Num(); ++C)
			{
				if (!R.Points[C].bHasY && !R.Points[C + 1].bHasY) continue;
				const int32 A = Idx[C], B = Idx[C + 1];
				const double SA = R.S[A], SB = R.S[B];
				for (int32 I = A; I <= B; ++I)
					R.GroundY[I] = FMath::Lerp(R.Points[C].Y, R.Points[C + 1].Y, SB > SA ? (R.S[I] - SA) / (SB - SA) : 0.0);
			}
			if (!Plan.RoadProfiles.Contains(R.Id)) { FS47RoadProfile& Prof = Plan.RoadProfiles.Add(R.Id); Prof.S = R.S; Prof.Y = R.GroundY; }
		}
		// levels: terraces (auto = highest ground under + 5 cm), lots the same until the lots tool sets their pad
		for (FS47MapTerrace& T : Plan.Map.Terraces)
		{
			if (T.bTopAuto) T.Top = MaxGroundUnder(Plan, T.Polygon) + 0.05;
			if (!Plan.Levels.Contains(T.Id)) Plan.SetLevel(T.Id, T.Top);
		}
		for (const FS47MapLot& L : Plan.Map.Lots)
			if (!Plan.Levels.Contains(L.Id)) Plan.SetLevel(L.Id, MaxGroundUnder(Plan, L.Polygon) + 0.05);
		for (FS47MapWall& W : Plan.Map.Walls)
			for (FS47MapPt& P : W.Points) if (!P.bHasY) P.Y = W.On.IsEmpty() ? Plan.GroundY(P.X, P.Z) : Plan.OnY(W.On, P.X, P.Z);
	}

	bool LoadPlace(const FString& Place, FS47TownPlan& Plan, FString& Err)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *ConfigPath(Place + TEXT(".json")))) { Err = TEXT("no ") + ConfigPath(Place + TEXT(".json")); return false; }
		if (!ParseMap(Text, Plan.Map, Err)) return false;
		if (Plan.Map.Place != Place) { Err = FString::Printf(TEXT("file %s.json says place \"%s\""), *Place, *Plan.Map.Place); return false; }
		FString StyleText;
		if (FFileHelper::LoadFileToString(StyleText, *ConfigPath(TEXT("styles.json"))))
		{
			FString SErr;
			if (!ParseStyles(StyleText, Plan.Styles, SErr)) { Err = TEXT("styles.json: ") + SErr; return false; }
		}
		Evaluate(Plan);
		return true;
	}

	int32 CheckMap(FS47TownPlan& Plan)
	{
		const int32 Before = Plan.Fails.Num();
		const FS47TownMapData& M = Plan.Map;
		// ids: present and unique over the whole map (they name walk data, saves and tests)
		TSet<FString> Seen;
		const auto Id = [&](const FString& I, const TCHAR* What)
		{
			if (I.IsEmpty()) { Plan.Fail(FString::Printf(TEXT("<%s>"), What), TEXT("has no id")); return; }
			if (Seen.Contains(I)) Plan.Fail(I, TEXT("id used twice"));
			Seen.Add(I);
		};
		for (const FS47MapRoad& R : M.Roads) Id(R.Id, TEXT("road"));
		for (const FS47MapLot& L : M.Lots) Id(L.Id, TEXT("lot"));
		for (const FS47MapTerrace& T : M.Terraces) Id(T.Id, TEXT("terrace"));
		for (const FS47MapStair& S : M.Stairs) Id(S.Id, TEXT("stair"));
		for (const FS47MapWall& W : M.Walls) Id(W.Id, TEXT("wall"));
		for (const FS47MapBuilding& B : M.Buildings) Id(B.Id, TEXT("building"));
		const auto IsLevel = [&](const FString& I) { return Plan.FindLot(I) || Plan.FindTerrace(I); };
		const auto IsPlace = [&](const FString& I) { return Plan.FindRoad(I) || IsLevel(I); };
		const auto Poly = [&](const FString& I, const TArray<FVector2D>& P)
		{
			if (P.Num() < 3) { Plan.Fail(I, FString::Printf(TEXT("polygon not closed: %d points (3 or more)"), P.Num())); return; }
			if (FMath::Abs(SignedArea(P)) < 1.0) Plan.Fail(I, TEXT("polygon has no area"));
			else if (!IsSimplePolygon(P)) Plan.Fail(I, TEXT("polygon crosses itself"));
		};
		for (const FS47MapRoad& R : M.Roads)
		{
			if (R.Points.Num() < 2) Plan.Fail(R.Id, TEXT("road with fewer than 2 points"));
			if (R.Width < MIN_ROAD_W || R.Width > MAX_ROAD_W) Plan.Fail(R.Id, FString::Printf(TEXT("road width %.2f outside %.1f..%.1f"), R.Width, MIN_ROAD_W, MAX_ROAD_W));
			if (R.Shoulder < 0 || R.Curb < 0) Plan.Fail(R.Id, TEXT("negative shoulder or curb"));
		}
		for (const FS47MapLot& L : M.Lots)
		{
			Poly(L.Id, L.Polygon);
			if (!L.Road.IsEmpty() && !Plan.FindRoad(L.Road)) Plan.Fail(L.Id, TEXT("lot's road ") + L.Road + TEXT(" is not in the map"));
		}
		for (const FS47MapTerrace& T : M.Terraces) Poly(T.Id, T.Polygon);
		// where a stair end or a door may stand on: within reach of a road's edge, or in or near a lot or terrace
		const auto Reach = [&](const FString& On, const FVector2D& P, double Slack) -> bool
		{
			if (Plan.FindRoad(On)) return Plan.RoadNearest(On, P.X, P.Y).Dist <= Plan.RoadHalf(On) + Slack;
			const TArray<FVector2D>* Pg = nullptr;
			if (const FS47MapLot* L = Plan.FindLot(On)) Pg = &L->Polygon;
			if (const FS47MapTerrace* T = Plan.FindTerrace(On)) Pg = &T->Polygon;
			return Pg && (PointInPolygon(*Pg, P.X, P.Y) || DistToPolygonEdge(*Pg, P.X, P.Y) <= Slack);
		};
		for (const FS47MapStair& S : M.Stairs)
		{
			if (S.Width < MIN_STAIR_W || S.Width > MAX_STAIR_W) Plan.Fail(S.Id, FString::Printf(TEXT("stair width %.2f outside %.1f..%.1f"), S.Width, MIN_STAIR_W, MAX_STAIR_W));
			for (const FString* On : { &S.FromOn, &S.ToOn })
				if (!On->IsEmpty() && !IsPlace(*On)) Plan.Fail(S.Id, TEXT("stair end on ") + *On + TEXT(", which is not in the map"));
			if (!S.FromOn.IsEmpty() && IsPlace(S.FromOn) && !Reach(S.FromOn, S.From, 1.5)) Plan.Fail(S.Id, TEXT("stair's foot does not reach ") + S.FromOn);
			if (!S.ToOn.IsEmpty() && IsPlace(S.ToOn) && !Reach(S.ToOn, S.To, 1.5)) Plan.Fail(S.Id, TEXT("stair's head does not reach ") + S.ToOn);
			const double Run = FVector2D::Distance(S.From, S.To);
			const double Rise = FMath::Abs(Plan.OnY(S.ToOn, S.To.X, S.To.Y) - Plan.OnY(S.FromOn, S.From.X, S.From.Y));
			const double Deg = FMath::RadiansToDegrees(FMath::Atan2(Rise, FMath::Max(Run, 1e-6)));
			if (Run < 0.3) Plan.Fail(S.Id, TEXT("stair shorter than 0.3 m"));
			else if (Deg > MAX_STAIR_DEG) Plan.Fail(S.Id, FString::Printf(TEXT("stair pitch %.1f deg over %.0f (rise %.2f m on %.2f m)"), Deg, MAX_STAIR_DEG, Rise, Run));
		}
		for (const FS47MapWall& W : M.Walls)
		{
			if (W.Points.Num() < 2) Plan.Fail(W.Id, TEXT("wall with fewer than 2 points"));
			if (W.Height <= 0 || W.Height > 6) Plan.Fail(W.Id, FString::Printf(TEXT("wall height %.2f outside 0..6"), W.Height));
			if (!W.On.IsEmpty() && !IsPlace(W.On)) Plan.Fail(W.Id, TEXT("wall on ") + W.On + TEXT(", which is not in the map"));
			double Len = 0;
			for (int32 I = 0; I + 1 < W.Points.Num(); ++I) Len += FVector2D::Distance(W.Points[I].XZ(), W.Points[I + 1].XZ());
			if (W.bClosed && W.Points.Num() > 2) Len += FVector2D::Distance(W.Points.Last().XZ(), W.Points[0].XZ());
			for (const FS47MapOpening& O : W.Openings)
				if (O.At - O.Width * 0.5 < 0 || O.At + O.Width * 0.5 > Len || O.Width < MIN_DOOR_W)
					Plan.Fail(W.Id, FString::Printf(TEXT("opening at %.1f (width %.1f) not on the wall's %.1f m or narrower than %.1f"), O.At, O.Width, Len, MIN_DOOR_W));
		}
		for (const FS47MapBuilding& B : M.Buildings)
		{
			Poly(B.Id, B.Footprint);
			if (B.Footprint.Num() < 3) continue;
			if (!B.Front.IsEmpty() && !IsPlace(B.Front)) Plan.Fail(B.Id, TEXT("front ") + B.Front + TEXT(" is not in the map"));
			if (!B.On.IsEmpty() && !IsLevel(B.On)) Plan.Fail(B.Id, TEXT("stands on ") + B.On + TEXT(", which is no lot or terrace"));
			// two exits: two doors at least 2 m apart (a remodel contract checks its own inside, but the shell still needs two ways out)
			TArray<FVector2D> At;
			for (int32 D = 0; D < B.Doors.Num(); ++D)
			{
				const FS47MapDoor& Dr = B.Doors[D];
				if (Dr.Edge < 0 || Dr.Edge >= B.Footprint.Num()) { Plan.Fail(B.Id, FString::Printf(TEXT("door %d on edge %d, the footprint has %d"), D, Dr.Edge, B.Footprint.Num())); continue; }
				if (Dr.Width < MIN_DOOR_W) Plan.Fail(B.Id, FString::Printf(TEXT("door %d narrower than %.1f"), D, MIN_DOOR_W));
				const FVector2D Mid = B.DoorPoint(D), Outside = Mid + B.DoorNormal(D) * 0.5;
				// every door reaches a road or a lot (or a terrace), within DOOR_REACH of its outside
				bool bReach = false;
				for (const FS47MapRoad& R : M.Roads) bReach |= Reach(R.Id, Outside, DOOR_REACH);
				for (const FS47MapLot& L : M.Lots) bReach |= Reach(L.Id, Outside, DOOR_REACH);
				for (const FS47MapTerrace& T : M.Terraces) bReach |= Reach(T.Id, Outside, DOOR_REACH);
				if (!bReach) Plan.Fail(B.Id, FString::Printf(TEXT("door %d reaches no road, lot or terrace within %.0f m"), D, DOOR_REACH));
				if (!At.ContainsByPredicate([&Mid](const FVector2D& P) { return FVector2D::Distance(P, Mid) < 2.0; })) At.Add(Mid);
			}
			if (At.Num() < 2) Plan.Fail(B.Id, FString::Printf(TEXT("%d exit(s), every building needs two (doors 2 m or more apart)"), At.Num()));
		}
		return Plan.Fails.Num() - Before;
	}

	FS47TownPlan* BuildPlace(AS47Web* Web, const FString& Place)
	{
		if (!PlaceEnabled(Place)) return nullptr;
		TUniquePtr<FS47TownPlan> P = MakeUnique<FS47TownPlan>();
		FString Err;
		// PCG-LOOK2-20261124: built again, the place's own road pads come off the land first, so the loader's ground (the roads'
		// profiles, the terraces' tops) is the land the first build read, not the last build's pads (the pads drifted on each rebuild)
		S47TownRoad::LiftPads(Place);
		if (!LoadPlace(Place, *P, Err))
		{
			S47TownRoad::RestorePads(Place);
			UE_LOG(LogS47TownMap, Warning, TEXT("S47 TOWNMAP FAIL: %s <load> %s"), *Place, *Err);
			return nullptr;
		}
		const int32 Bad = CheckMap(*P);
		if (Bad > 0 && CvStrict.GetValueOnGameThread() != 0)
		{
			S47TownRoad::RestorePads(Place);
			UE_LOG(LogS47TownMap, Warning, TEXT("S47 TOWNMAP: %s not built, %d rule(s) broken (s47.townmap.Strict 0 builds it anyway)"), *Place, Bad);
			return nullptr;
		}
		for (const FS47TownTool& T : ToolList())
		{
			const int32 FailsBefore = P->Fails.Num();
			const bool bOk = T.Fn ? T.Fn(*P, Web) : true;
			if (!bOk && P->Fails.Num() == FailsBefore) P->Fail(TEXT("<") + T.Name + TEXT(">"), TEXT("tool failed"));
		}
		UE_LOG(LogS47TownMap, Log, TEXT("S47 TOWNMAP: %s built: %d roads, %d lots, %d terraces, %d stairs, %d walls, %d buildings; %d zones, %d colliders, %d floors, %d doors, %d hides; %d tools, %d fails"),
			*Place, P->Map.Roads.Num(), P->Map.Lots.Num(), P->Map.Terraces.Num(), P->Map.Stairs.Num(), P->Map.Walls.Num(), P->Map.Buildings.Num(),
			P->Zones.Num(), P->Colliders.Num(), P->Floors.Num(), P->Doors.Num(), P->Hides.Num(), ToolList().Num(), P->Fails.Num());
		FS47TownPlan* Raw = P.Get();
		PlanMap().Add(Place, MoveTemp(P));
		return Raw;
	}

	void BeginAll(AS47Web* Web)
	{
		if (!Enabled()) return;
		TArray<FString> Places;
		FString Text, Err;
		if (FFileHelper::LoadFileToString(Text, *ConfigPath(TEXT("places.json"))))
			if (const TSharedPtr<FJsonObject> Root = ParseObject(Text, Err))
				if (const TArray<TSharedPtr<FJsonValue>>* A = Arr(Root, TEXT("places")))
					for (const TSharedPtr<FJsonValue>& V : *A) { FString S; if (V->TryGetString(S)) Places.Add(S); }
		if (Places.Num() == 0)
		{
			TArray<FString> Files;
			IFileManager::Get().FindFiles(Files, *ConfigPath(TEXT("*.json")), true, false);
			for (const FString& F : Files)
			{
				const FString B = FPaths::GetBaseFilename(F);
				if (B != TEXT("styles") && B != TEXT("places")) Places.Add(B);
			}
		}
		Places.Sort();
		for (const FString& P : Places) BuildPlace(Web, P);
	}

	FS47TownPlan* Plan(const FString& Place)
	{
		TUniquePtr<FS47TownPlan>* P = PlanMap().Find(Place);
		return P ? P->Get() : nullptr;
	}

	TArray<FString> BuiltPlaces()
	{
		TArray<FString> K;
		PlanMap().GetKeys(K);
		return K;
	}

	// ---------------- spline maths ----------------
	TArray<FVector2D> SampleLine(const TArray<FVector2D>& Pts, bool bSmooth, double Step) { return SampleEx(Pts, bSmooth, Step, nullptr); }

	TArray<double> ArcLengths(const TArray<FVector2D>& Line)
	{
		TArray<double> S;
		S.SetNum(Line.Num());
		for (int32 I = 0; I < Line.Num(); ++I) S[I] = I == 0 ? 0 : S[I - 1] + FVector2D::Distance(Line[I - 1], Line[I]);
		return S;
	}

	FVector2D LineAt(const TArray<FVector2D>& Line, const TArray<double>& S, double At, FVector2D* OutTangent)
	{
		if (OutTangent) *OutTangent = FVector2D(1, 0);
		if (Line.Num() == 0 || S.Num() != Line.Num()) return FVector2D::ZeroVector;
		if (Line.Num() == 1) return Line[0];
		At = FMath::Clamp(At, 0.0, S.Last());
		const int32 I = FMath::Clamp(int32(Algo::UpperBound(S, At)) - 1, 0, Line.Num() - 2);
		const double L = S[I + 1] - S[I];
		if (OutTangent) *OutTangent = (Line[I + 1] - Line[I]).GetSafeNormal();
		return FMath::Lerp(Line[I], Line[I + 1], L > 0 ? (At - S[I]) / L : 0.0);
	}

	void LineNearest(const TArray<FVector2D>& Line, const TArray<double>& S, double X, double Z, double& OutS, double& OutDist)
	{
		OutS = 0; OutDist = TNumericLimits<double>::Max();
		if (Line.Num() == 1) { OutDist = FVector2D::Distance(Line[0], FVector2D(X, Z)); return; }
		const FVector2D P(X, Z);
		for (int32 I = 0; I + 1 < Line.Num() && I + 1 < S.Num(); ++I)
		{
			double T = 0;
			const double D = SegDist(P, Line[I], Line[I + 1], &T);
			if (D < OutDist) { OutDist = D; OutS = FMath::Lerp(S[I], S[I + 1], T); }
		}
	}

	double ProfileAt(const TArray<double>& S, const TArray<double>& Y, double At)
	{
		if (S.Num() == 0 || S.Num() != Y.Num()) return NaN;
		if (At <= S[0]) return Y[0];
		if (At >= S.Last()) return Y.Last();
		const int32 I = FMath::Clamp(int32(Algo::UpperBound(S, At)) - 1, 0, S.Num() - 2);
		const double L = S[I + 1] - S[I];
		return FMath::Lerp(Y[I], Y[I + 1], L > 0 ? (At - S[I]) / L : 0.0);
	}

	// ---------------- polygons ----------------
	double SignedArea(const TArray<FVector2D>& Poly)
	{
		double A = 0;
		for (int32 I = 0, N = Poly.Num(); I < N; ++I) A += FVector2D::CrossProduct(Poly[I], Poly[(I + 1) % N]);
		return A * 0.5;
	}

	bool PointInPolygon(const TArray<FVector2D>& Poly, double X, double Z)
	{
		bool bIn = false;
		for (int32 I = 0, J = Poly.Num() - 1; I < Poly.Num(); J = I++)
			if ((Poly[I].Y > Z) != (Poly[J].Y > Z) && X < (Poly[J].X - Poly[I].X) * (Z - Poly[I].Y) / (Poly[J].Y - Poly[I].Y) + Poly[I].X) bIn = !bIn;
		return bIn;
	}

	double DistToPolygonEdge(const TArray<FVector2D>& Poly, double X, double Z)
	{
		double D = TNumericLimits<double>::Max();
		for (int32 I = 0, N = Poly.Num(); I < N; ++I) D = FMath::Min(D, SegDist(FVector2D(X, Z), Poly[I], Poly[(I + 1) % N]));
		return D;
	}

	bool IsSimplePolygon(const TArray<FVector2D>& Poly)
	{
		const int32 N = Poly.Num();
		for (int32 I = 0; I < N; ++I)
			for (int32 J = I + 1; J < N; ++J)
			{
				if (J == I + 1 || (I == 0 && J == N - 1)) continue;   // neighbours share a corner
				if (SegCross(Poly[I], Poly[(I + 1) % N], Poly[J], Poly[(J + 1) % N])) return false;
			}
		return true;
	}

	FBox2D Bounds(const TArray<FVector2D>& Poly)
	{
		FBox2D B(ForceInit);
		for (const FVector2D& P : Poly) B += P;
		return B;
	}

	// ---------------- self-tests ----------------
	bool SelfTest(TArray<FString>& Errs)
	{
		const int32 Before = Errs.Num();
		const auto Expect = [&Errs](bool bTrue, const FString& What) { if (!bTrue) Errs.Add(What); };
		const auto Close = [](double A, double B, double Tol) { return FMath::Abs(A - B) <= Tol; };
		const auto Slope = [](double X, double) { return 100 + 0.1 * X; };

		// -- spline: a polyline's length and points; Catmull-Rom passes through every control point and stays near the polyline
		{
			const TArray<FVector2D> Pts = { FVector2D(0, 0), FVector2D(10, 0), FVector2D(10, 10) };
			const TArray<FVector2D> Lin = SampleLine(Pts, false, 1.0);
			const TArray<double> S = ArcLengths(Lin);
			Expect(Lin.Num() == 21, FString::Printf(TEXT("spline: polyline sampled to %d points, expected 21"), Lin.Num()));
			Expect(S.Num() && Close(S.Last(), 20, 1e-9), TEXT("spline: polyline length not 20"));
			Expect(LineAt(Lin, S, 15).Equals(FVector2D(10, 5), 1e-9), TEXT("spline: LineAt(15) not (10, 5)"));
			double NS = 0, ND = 0;
			LineNearest(Lin, S, 12, 3, NS, ND);
			Expect(Close(NS, 13, 1e-9) && Close(ND, 2, 1e-9), FString::Printf(TEXT("spline: nearest to (12, 3) at s %.3f d %.3f, expected 13 and 2"), NS, ND));
			TArray<int32> Idx;
			const TArray<FVector2D> Cr = SampleEx(Pts, true, 0.5, &Idx);
			Expect(Idx.Num() == 3, TEXT("spline: Catmull-Rom lost its control indices"));
			for (int32 C = 0; C < Idx.Num() && C < Pts.Num(); ++C) Expect(Cr.IsValidIndex(Idx[C]) && Cr[Idx[C]].Equals(Pts[C], 1e-9), FString::Printf(TEXT("spline: Catmull-Rom misses control point %d"), C));
			double MaxOff = 0, MaxStep = 0;
			for (int32 I = 0; I < Cr.Num(); ++I)
			{
				MaxOff = FMath::Max(MaxOff, FMath::Min(SegDist(Cr[I], Pts[0], Pts[1]), SegDist(Cr[I], Pts[1], Pts[2])));
				if (I) MaxStep = FMath::Max(MaxStep, FVector2D::Distance(Cr[I - 1], Cr[I]));
			}
			Expect(MaxOff > 0.05 && MaxOff < 2.5, FString::Printf(TEXT("spline: Catmull-Rom strays %.2f m from the corner's lines (expected a soft curve, 0.05..2.5)"), MaxOff));
			Expect(MaxStep < 0.8, FString::Printf(TEXT("spline: Catmull-Rom step %.2f m, asked 0.5"), MaxStep));
			Expect(Close(ProfileAt({ 0, 10 }, { 2, 4 }, 2.5), 2.5, 1e-9) && Close(ProfileAt({ 0, 10 }, { 2, 4 }, -3), 2, 1e-9), TEXT("spline: ProfileAt"));
		}
		// -- polygons
		{
			const TArray<FVector2D> Sq = { FVector2D(0, 0), FVector2D(4, 0), FVector2D(4, 4), FVector2D(0, 4) };
			Expect(Close(FMath::Abs(SignedArea(Sq)), 16, 1e-9), TEXT("poly: area of a 4 m square"));
			Expect(PointInPolygon(Sq, 2, 2) && !PointInPolygon(Sq, 5, 2), TEXT("poly: point in polygon"));
			Expect(Close(DistToPolygonEdge(Sq, 2, 1), 1, 1e-9), TEXT("poly: distance to edge"));
			Expect(IsSimplePolygon(Sq) && !IsSimplePolygon({ FVector2D(0, 0), FVector2D(4, 4), FVector2D(4, 0), FVector2D(0, 4) }), TEXT("poly: bow tie not caught"));
		}
		// -- loader: a small good map on a test slope (y = 100 + 0.1 x) parses, evaluates and passes every rule.
		//    Tools/townmap/check_map.py --selftest runs the same map and the same broken cases.
		const FString Good = TEXT(R"({
			"version": 1, "place": "selftest",
			"roads": [{"id": "r", "kind": "gravel", "width": 5, "points": [[0, 0], [40, 0], [40, 40, 120]], "smooth": true}],
			"lots": [{"id": "lot", "polygon": [[5, 5], [25, 5], [25, 25], [5, 25], [5, 5]], "surface": "gravel", "road": "r"}],
			"terraces": [{"id": "t", "polygon": [[5, -30], [25, -30], [25, -10], [5, -10]], "top": "auto", "wall": "adobe", "rail": true}],
			"stairs": [{"id": "st", "from": [15, -3], "to": [15, -10], "width": 1.4, "from_on": "r", "to_on": "t"}],
			"walls": [{"id": "w", "points": [[5, 26], [25, 26]], "height": 1.6, "kind": "adobe", "openings": [{"at": 10, "width": 1.2, "kind": "gate"}]}],
			"buildings": [{"id": "b", "footprint": [[8, 8], [16, 8], [16, 16], [8, 16]], "floors": 1, "style": "adobe_flat", "front": "r",
			               "doors": [{"edge": 0, "at": 0.5}, {"edge": 2, "at": 0.5}], "grammar": null, "remodel": null, "hides": ["inside_back"]}]
		})");
		{
			FS47TownPlan P;
			P.TestGround = Slope;
			FString Err;
			const bool bParsed = ParseMap(Good, P.Map, Err);
			Expect(bParsed, TEXT("loader: good map did not parse: ") + Err);
			if (bParsed)
			{
				Evaluate(P);
				Expect(P.Map.Roads.Num() == 1 && P.Map.Lots.Num() == 1 && P.Map.Terraces.Num() == 1 && P.Map.Stairs.Num() == 1 && P.Map.Walls.Num() == 1 && P.Map.Buildings.Num() == 1, TEXT("loader: element counts"));
				Expect(P.Map.Lots.Num() && P.Map.Lots[0].Polygon.Num() == 4, TEXT("loader: closing point not dropped"));
				Expect(P.Map.Buildings.Num() && P.Map.Buildings[0].Grammar.IsEmpty() && P.Map.Buildings[0].Hides.Num() == 1 && P.Map.Buildings[0].Doors.Num() == 2, TEXT("loader: building fields (null grammar, hides, doors)"));
				Expect(P.Map.Roads.Num() && P.Map.Roads[0].Points.Num() == 3 && !P.Map.Roads[0].Points[0].bHasY && P.Map.Roads[0].Points[2].bHasY, TEXT("loader: [x, z] and [x, z, y] points"));
				Expect(P.Map.Roads.Num() && Close(P.Map.Roads[0].Points[0].Y, 100, 1e-9), TEXT("loader: a point without y is not on the ground"));
				Expect(Close(P.RoadY(TEXT("r"), 0), 100, 1e-6), FString::Printf(TEXT("loader: RoadY at the start %.3f, expected 100 (ground)"), P.RoadY(TEXT("r"), 0)));
				Expect(Close(P.RoadY(TEXT("r"), 1e9), 120, 1e-6), FString::Printf(TEXT("loader: RoadY at the end %.3f, expected the given 120"), P.RoadY(TEXT("r"), 1e9)));
				Expect(Close(P.LevelY(TEXT("t")), 100 + 2.5 + 0.05, 1e-6), FString::Printf(TEXT("loader: terrace auto top %.3f, expected 102.55"), P.LevelY(TEXT("t"))));
				Expect(FMath::IsNaN(P.LevelY(TEXT("nope"))) && FMath::IsNaN(P.RoadY(TEXT("nope"), 0)), TEXT("loader: unknown ids are not NaN"));
				Expect(P.Map.Buildings.Num() && P.Map.Buildings[0].DoorNormal(0).Equals(FVector2D(0, -1), 1e-9), TEXT("loader: door normal not outward"));
				Expect(P.Map.Walls.Num() && Close(P.Map.Walls[0].Points[0].Y, 100.5, 1e-9), TEXT("loader: wall point not on the ground"));
				P.SetLevel(TEXT("lot"), 107);
				Expect(Close(P.OnY(TEXT("lot"), 0, 0), 107, 1e-9), TEXT("plan: OnY of a level"));
				const TArray<double> PS = { 0, 100 }, PY = { 50, 60 };
				P.SetRoadProfile(TEXT("r"), PS, PY);
				Expect(Close(P.RoadY(TEXT("r"), 50), 55, 1e-9), TEXT("plan: RoadY follows a set profile"));
				const FString W0 = P.WalkId(TEXT("w")), W1 = P.WalkId(TEXT("w"));
				Expect(W0 == TEXT("tm:selftest:w:0") && W1 == TEXT("tm:selftest:w:1"), TEXT("plan: WalkId"));
			}
			FS47TownPlan Q;
			Q.TestGround = Slope;
			if (ParseMap(Good, Q.Map, Err))
			{
				Evaluate(Q);
				const int32 F = CheckMap(Q);
				Expect(F == 0, FString::Printf(TEXT("rules: the good map has %d fail(s): %s"), F, *FString::Join(Q.Fails, TEXT("; "))));
			}
		}
		// -- rules: each broken map breaks the rule it should (the same cases as check_map.py --selftest)
		{
			struct FCase { const TCHAR* Name; const TCHAR* From; const TCHAR* To; const TCHAR* Want; };
			const FCase Cases[] = {
				{ TEXT("open polygon"), TEXT("[[5, 5], [25, 5], [25, 25], [5, 25], [5, 5]]"), TEXT("[[5, 5], [25, 5]]"), TEXT("polygon not closed") },
				{ TEXT("narrow road"), TEXT("\"width\": 5,"), TEXT("\"width\": 2,"), TEXT("road width") },
				{ TEXT("steep stair"), TEXT("\"top\": \"auto\""), TEXT("\"top\": 110"), TEXT("stair pitch") },
				{ TEXT("one exit"), TEXT("{\"edge\": 0, \"at\": 0.5}, {\"edge\": 2, \"at\": 0.5}"), TEXT("{\"edge\": 0, \"at\": 0.5}"), TEXT("exit(s)") },
				{ TEXT("door far from all"), TEXT("[[8, 8], [16, 8], [16, 16], [8, 16]]"), TEXT("[[80, 80], [88, 80], [88, 88], [80, 88]]"), TEXT("reaches no road") },
				{ TEXT("twice an id"), TEXT("\"id\": \"w\""), TEXT("\"id\": \"b\""), TEXT("id used twice") },
				{ TEXT("missing ref"), TEXT("\"to_on\": \"t\""), TEXT("\"to_on\": \"t_gone\""), TEXT("not in the map") },
				{ TEXT("opening off the wall"), TEXT("\"at\": 10,"), TEXT("\"at\": 30,"), TEXT("opening at") },
			};
			for (const FCase& C : Cases)
			{
				FString Bad = Good;
				if (!Bad.Contains(C.From, ESearchCase::CaseSensitive)) { Errs.Add(FString::Printf(TEXT("rules: case %s does not apply to the good map"), C.Name)); continue; }
				Bad.ReplaceInline(C.From, C.To, ESearchCase::CaseSensitive);
				FS47TownPlan P;
				P.TestGround = Slope;
				FString Err;
				if (!ParseMap(Bad, P.Map, Err)) { Errs.Add(FString::Printf(TEXT("rules: case %s did not parse: %s"), C.Name, *Err)); continue; }
				Evaluate(P);
				CheckMap(P);
				const FString All = FString::Join(P.Fails, TEXT("; "));
				Expect(All.Contains(C.Want), FString::Printf(TEXT("rules: case %s should fail with \"%s\", got: %s"), C.Name, C.Want, All.IsEmpty() ? TEXT("no fails") : *All));
			}
		}
		// -- the shipped maps parse and evaluate (on a flat test ground: the real one needs the world, s47.townmap.Check does that)
		{
			TArray<FString> Files;
			IFileManager::Get().FindFiles(Files, *ConfigPath(TEXT("*.json")), true, false);
			for (const FString& F : Files)
			{
				const FString Base = FPaths::GetBaseFilename(F);
				FString Text, Err;
				if (!FFileHelper::LoadFileToString(Text, *ConfigPath(F))) continue;
				if (Base == TEXT("styles")) { TMap<FString, FS47MapStyle> St; Expect(ParseStyles(Text, St, Err) && St.Num() > 0, TEXT("styles.json: ") + Err); continue; }
				if (Base == TEXT("places")) continue;
				FS47TownPlan P;
				P.TestGround = [](double, double) { return 0.0; };
				const bool bParsed = ParseMap(Text, P.Map, Err);
				Expect(bParsed, F + TEXT(": ") + Err);
				if (bParsed) { Evaluate(P); Expect(P.Map.Place == Base, F + TEXT(": place is not the file's name")); }
			}
		}
		return Errs.Num() == Before;
	}
}

namespace S47TownMapLocal
{
	FAutoConsoleCommand CmdSelfTest(TEXT("s47.townmap.SelfTest"), TEXT("Town map self-tests (loader, spline, map rules); runs whatever s47.townmap.Enable is, builds nothing."),
		FConsoleCommandDelegate::CreateLambda([]()
		{
			TArray<FString> Errs;
			const bool bOk = S47TownMap::SelfTest(Errs);
			for (const FString& E : Errs) UE_LOG(LogS47TownMap, Warning, TEXT("S47 TOWNMAP SELFTEST FAIL: %s"), *E);
			UE_LOG(LogS47TownMap, Log, TEXT("S47 TOWNMAP SELFTEST %s (%d fail(s))"), bOk ? TEXT("PASS") : TEXT("FAIL"), Errs.Num());
		}));
	FAutoConsoleCommand CmdCheck(TEXT("s47.townmap.Check"), TEXT("s47.townmap.Check <place>: load Config/TownMap/<place>.json on the real ground and run the map rules; builds nothing."),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			const FString Place = Args.Num() ? Args[0] : FString(TEXT("mesa_hamlet"));
			FS47TownPlan P;
			FString Err;
			if (!S47TownMap::LoadPlace(Place, P, Err)) { UE_LOG(LogS47TownMap, Warning, TEXT("S47 TOWNMAP FAIL: %s <load> %s"), *Place, *Err); return; }
			const int32 F = S47TownMap::CheckMap(P);
			UE_LOG(LogS47TownMap, Log, TEXT("S47 TOWNMAP CHECK %s: %s (%d fail(s))"), *Place, F == 0 ? TEXT("PASS") : TEXT("FAIL"), F);
		}));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FS47TownMapSelfTest, "S47.TownMap.SelfTest", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FS47TownMapSelfTest::RunTest(const FString&)
{
	TArray<FString> Errs;
	const bool bOk = S47TownMap::SelfTest(Errs);
	for (const FString& E : Errs) AddError(E);
	return bOk;
}
#endif
