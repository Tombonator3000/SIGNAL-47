#include "S47InvasionArenas.h"
#include "S47DevEvents.h"
#include "S47DevFreeform.h"
#include "S47Dossier.h"
#include "S47Geo.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47StrikeField.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Containers/Ticker.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47InvasionArenas, Log, All);

// INVASION-EXTRAS-20261116: see S47InvasionArenas.h.
namespace S47InvasionArenasLocal
{
 using namespace S47InvasionArenas;
 // Tafoya Flat's middle as the road area reads it: road-local + the road's origin (S47Legs::ORIGINS, S47OpenLand::FromRoad).
 constexpr double RoadOriginX = 8000;
 int32& ChosenIndex() { static int32 I = -1; return I; }
 struct FTrip { bool bOn = false, bBack = false; FString Area; double X = 0, Z = 0, Yaw = 0, FloorY = 0; };
 FTrip& Origin() { static FTrip T; return T; }
 bool& OnTheWay() { static bool b = false; return b; }
 bool& Loaded() { static bool b = false; return b; }
 // The place a body may be put (Enter, then a moment for the floor), then Then; gives up after Most seconds.
 void When(TWeakObjectPtr<US47Main> Main, FString Area, double Settle, double Most, TFunction<void(US47Main*)> Then)
 {
  TSharedRef<double> Waited = MakeShared<double>(0), Ready = MakeShared<double>(-1);
  FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Main, Area, Settle, Most, Then, Waited, Ready](float Dt)
  {
   US47Main* M = Main.Get();
   if (!M || IsEngineExitRequested()) { OnTheWay() = false; return false; }
   *Waited += FMath::Clamp(double(Dt), 0., .1);
   if (*Waited > Most) { OnTheWay() = false; UE_LOG(LogS47InvasionArenas, Warning, TEXT("S47: INVASION: the way to %s gave up"), *Area); if (M->UI) M->UI->Toast(TEXT("INVASION: that arena could not be reached."), 4); return false; }
   const bool bThere = M->Web && M->Web->IsLoaded() && M->Web->Area() == Area && M->World && !M->World->bBusy && M->Player;
   if (!bThere) { *Ready = -1; return true; }
   if (*Ready < 0) *Ready = *Waited;
   if (*Waited - *Ready < Settle) return true;
   Then(M);
   return false;
  }));
 }
}

const TCHAR* S47InvasionArenas::EdgeWord(EEdge E)
{
 switch (E) { case EEdge::East: return TEXT("east"); case EEdge::South: return TEXT("south"); case EEdge::West: return TEXT("west"); default: return TEXT("north"); }
}

S47InvasionArenas::EEdge S47InvasionArenas::EdgeOf(double DX, double DZ)
{
 if (FMath::Abs(DX) >= FMath::Abs(DZ)) return DX >= 0 ? EEdge::East : EEdge::West;
 return DZ < 0 ? EEdge::North : EEdge::South;
}

const TArray<S47InvasionArenas::FArenaDef>& S47InvasionArenas::All()
{
 static const TArray<FArenaDef> Defs = []
 {
  TArray<FArenaDef> D;
  // The SARO yard, as F10's "Go: SARO yard": the antennas to the north, the parking and the fence round it. Cold floods.
  {
   FArenaDef A; A.Id = TEXT("saro"); A.Label = TEXT("SARO YARD"); A.Area = TEXT("saro"); A.X = 7; A.Z = 19; A.Yaw = UE_DOUBLE_PI;
   A.Gates = { {EEdge::North, -4, -31, TEXT("out of the antennas")}, {EEdge::East, 31, 2, TEXT("over the east fence")},
    {EEdge::South, 3, 33, TEXT("up the track")}, {EEdge::West, -30, -3, TEXT("across the parking")} };
   // INVASION-SARO-POWER-20261116: no stand-in lamps or generator here: SARO's own lights on SARO's own power, and its standby
   // generator behind the control room (FS47FreeformWorld); the post's place is only the fallback with no Freeform world
   A.bSaroPower = true; A.PostDX = -7; A.PostDZ = 7;
   A.Lights = { ELight::Night, ELight::Flicker, ELight::Indoor, ELight::Dark, ELight::Red };
   // the control room (F10's "Go: control room"), its windows on the yard; the craft's flood over the yard, high
   A.bIndoor = true; A.InX = 0; A.InZ = -1.2; A.InYaw = UE_DOUBLE_PI; A.FloodDX = 5; A.FloodUp = 17; A.FloodDZ = 22;
   A.InWhat = TEXT("Get inside the control room. Something is lighting up the yard.");
   D.Add(A);
  }
  // Caliche, the street at the diner (F10's "Go: Caliche street"): the street runs north and south, lots and backs between.
  {
   FArenaDef A; A.Id = TEXT("caliche"); A.Label = TEXT("CALICHE STREET"); A.Area = TEXT("diner"); A.X = 7995; A.Z = 2250; A.Yaw = 0; A.StartDZ = 6;
   A.Gates = { {EEdge::North, 1, -36, TEXT("down the street")}, {EEdge::South, -1, 36, TEXT("up the street")},
    {EEdge::East, 25, -6, TEXT("between the buildings")}, {EEdge::West, -25, 8, TEXT("out of the lots behind the diner")} };
   // INVASION-R4 (Tom: «ALT for lyse»): pools under the heads, the dark between them (were 1900 and 700 cd)
   A.Lamps = { {-7, -22, 7, 520, 1.f, .62f, .28f}, {-7, 0, 7, 520, 1.f, .62f, .28f}, {-7, 22, 7, 520, 1.f, .62f, .28f}, {8, -11, 4, 220, .95f, .9f, .7f} };
   A.PostDX = 9; A.PostDZ = 4;
   A.Lights = { ELight::Night, ELight::Flicker, ELight::Red, ELight::Dark };
   D.Add(A);
  }
  // The Alderete farm yard (F10's "Go: Alderete yard"): the pasture, the barn, the fence line. One warm pole lamp and the porch.
  {
   FArenaDef A; A.Id = TEXT("alderete"); A.Label = TEXT("ALDERETE FARM"); A.Area = TEXT("saro"); A.X = 84; A.Z = 510; A.Yaw = 0;
   A.Gates = { {EEdge::North, 3, -32, TEXT("across the field")}, {EEdge::East, 32, 4, TEXT("out of the pasture")},
    {EEdge::South, -2, 31, TEXT("along the fence line")}, {EEdge::West, -31, -2, TEXT("from behind the barn")} };
   A.Lamps = { {6, 4, 8, 600, 1.f, .8f, .55f}, {-10, -6, 3, 200, 1.f, .75f, .45f} }; // (were 2300 and 600 cd)
   A.PostDX = -5; A.PostDZ = 8;
   A.Lights = { ELight::Night, ELight::Dark, ELight::Flicker, ELight::Red };
   D.Add(A);
  }
  // Tafoya Flat (S47StrikeField): open sagebrush, two lamps at the post (on its power); the lightning comes down in the fight.
  {
   // TAFOYA-WALK-20261116 (Tom, d81: "får ikke beveget seg på Tafoya Flat"): the walk is the diner's area, as for Caliche. "road" is
   // the drive leg: it has no open land on foot (US47World::MakeLands has none for it) and no zones out here, so the walker stood
   // fast at the start (jumps went, every step was clipped back). The road's terms are the same (world x = road x + 8000).
   FArenaDef A; A.Id = TEXT("tafoya"); A.Label = TEXT("TAFOYA FLAT"); A.Area = TEXT("diner");
   A.RoadX = S47StrikeField::CX; A.RoadZ = S47StrikeField::CZ;
   A.X = S47StrikeField::CX + S47InvasionArenasLocal::RoadOriginX; A.Z = S47StrikeField::CZ; A.Yaw = UE_DOUBLE_PI * .5;
   A.Gates = { {EEdge::North, 0, -34, TEXT("through the brush")}, {EEdge::East, 34, 0, TEXT("past the gate post")},
    {EEdge::South, 0, 34, TEXT("through the brush")}, {EEdge::West, -34, 0, TEXT("out of the open flat")} };
   A.PostDX = 0; A.PostDZ = 0; A.StartDX = 3; A.StartDZ = 3;
   A.Lamps = { {4, 4, 6, 420, .72f, .84f, 1.f}, {-5, -3, 3, 170, .95f, .9f, .7f} }; // (were 1500 and 500 cd)
   A.bStrikes = true;
   A.Lights = { ELight::Night, ELight::Dark, ELight::Red };
   D.Add(A);
  }
  return D;
 }();
 return Defs;
}

const S47InvasionArenas::FArenaDef& S47InvasionArenas::At(int32 I) { const TArray<FArenaDef>& A = All(); return A[FMath::Clamp(I, 0, A.Num() - 1)]; }
int32 S47InvasionArenas::IndexOf(const FString& Id) { const TArray<FArenaDef>& A = All(); for (int32 I = 0; I < A.Num(); ++I) if (Id == A[I].Id) return I; return INDEX_NONE; }

TArray<S47DevWaves::FArena> S47InvasionArenas::AsArenas()
{
 TArray<S47DevWaves::FArena> Out;
 for (const FArenaDef& A : All()) Out.Add({ A.Id, A.Label, A.Area, A.X + A.StartDX, A.Z + A.StartDZ, A.Yaw });
 return Out;
}

S47InvasionArenas::EEdge S47InvasionArenas::WaveEdge(const FArenaDef& A, int32 Wave)
{
 TArray<EEdge> Has;
 for (const FGate& G : A.Gates) Has.AddUnique(G.Edge);
 if (Has.IsEmpty()) return EEdge::North;
 // a turn that skips about: 0, 2, 1, 3 ... (Wave * 3 + Wave / Num), never twice running with two or more edges
 const int32 W = FMath::Max(1, Wave) - 1, N = Has.Num();
 return Has[(W * (N > 2 ? N - 1 : 1)) % N];
}

void S47InvasionArenas::GatesOn(const FArenaDef& A, EEdge E, TArray<int32>& Out)
{
 Out.Reset();
 for (int32 I = 0; I < A.Gates.Num(); ++I) if (A.Gates[I].Edge == E) Out.Add(I);
 if (Out.IsEmpty() && A.Gates.Num()) Out.Add(0);
}

FVector2D S47InvasionArenas::GatePoint(const FArenaDef& A, EEdge E, int32 Serial)
{
 TArray<int32> On;
 GatesOn(A, E, On);
 if (On.IsEmpty()) return FVector2D(A.X, A.Z - 30);
 const FGate& G = A.Gates[On[((Serial % On.Num()) + On.Num()) % On.Num()]];
 // spread along the edge (across the line from the middle), a few metres either side, in turn
 const FVector2D Out = FVector2D(G.DX, G.DZ).GetSafeNormal(), Across(-Out.Y, Out.X);
 const double Side = double(((Serial / FMath::Max(1, On.Num())) % 5) - 2) * 2.2;
 return FVector2D(A.X + G.DX, A.Z + G.DZ) + Across * Side;
}

// ---------- the light of the waves ----------

const TCHAR* S47InvasionArenas::LightName(ELight L)
{
 switch (L) { case ELight::Dark: return TEXT("dark"); case ELight::Flicker: return TEXT("flicker"); case ELight::Red: return TEXT("red"); case ELight::Indoor: return TEXT("indoor"); default: return TEXT("night"); }
}

S47InvasionArenas::ELight S47InvasionArenas::LightOf(const FArenaDef& A, int32 Wave)
{
 if (S47DevWaves::WaveDef(Wave).bBoss || A.Lights.IsEmpty()) return ELight::Night;
 const ELight L = A.Lights[(FMath::Max(1, Wave) - 1) % A.Lights.Num()];
 return L == ELight::Indoor && !A.bIndoor ? ELight::Dark : L;
}

double S47InvasionArenas::FlickerK(double T, uint32 Seed, bool bCalm)
{
 const double Step = bCalm ? FlickerStepCalmS : FlickerStepS;
 const int64 N = int64(FMath::FloorToDouble(FMath::Max(0., T) / Step));
 // a hash of the step: about one step in four out (with Calm flashes only down to .45, never off)
 uint32 H = uint32(N) * 2654435761u ^ (Seed * 40503u + 0x9e3779b9u);
 H ^= H >> 15; H *= 2246822519u; H ^= H >> 13;
 const double U = double(H & 0xffff) / 65535.;
 if (U < .24) return bCalm ? .45 : 0.;
 if (U < .34) return bCalm ? .75 : .35;
 return 1.;
}

// ---------- the choice and the title's lines ----------

int32 S47InvasionArenas::Chosen()
{
 int32& I = S47InvasionArenasLocal::ChosenIndex();
 if (I < 0) { I = FMath::Max(0, IndexOf(Records().Chosen)); }
 return FMath::Clamp(I, 0, All().Num() - 1);
}

void S47InvasionArenas::Choose(int32 I)
{
 S47InvasionArenasLocal::ChosenIndex() = FMath::Clamp(I, 0, All().Num() - 1);
 FRecords& R = Records();
 R.Chosen = At(Chosen()).Id;
 SaveRecords(R);
}

void S47InvasionArenas::Cycle(int32 Dir)
{
 const int32 N = All().Num();
 Choose(((Chosen() + Dir) % N + N) % N);
}

FString S47InvasionArenas::MenuLine()
{
 const FArenaDef& A = At(Chosen());
 const FRecord R = Records().Of(A.Id);
 return R.Top.Num() ? FString::Printf(TEXT("%s · TOP %s %d   ‹ ›"), A.Label, *R.Top[0].Who, R.Top[0].Score) : FString::Printf(TEXT("%s   ‹ ›"), A.Label);
}

FString S47InvasionArenas::InvasionMeta()
{
 return FString::Printf(TEXT("NIGHT AT %s · NOTHING IS SAVED"), At(Chosen()).Label);
}

FString S47InvasionArenas::TopText(int32 Arena, int32 Mark)
{
 const FArenaDef& A = At(Arena);
 const FRecord R = Records().Of(A.Id);
 FString S = FString::Printf(TEXT("%s  /  TOP %d\n"), A.Label, TopMost);
 if (R.Top.IsEmpty()) return S + TEXT("\nNO SCORES YET");
 for (int32 I = 0; I < R.Top.Num(); ++I)
 {
  const FEntry& E = R.Top[I];
  S += FString::Printf(TEXT("\n%s%2d  %s  %7d  WAVE %-2d  %s"), I + 1 == Mark ? TEXT("> ") : TEXT("  "), I + 1, *E.Who, E.Score, E.Wave, *E.When);
 }
 return S;
}

// ---------- the records ----------

int32 S47InvasionArenas::FRecords::PlaceFor(const FString& Arena, int32 Score) const
{
 if (Score <= 0) return 0;
 const FRecord* R = By.Find(Arena);
 int32 Place = 1;
 if (R) for (const FEntry& E : R->Top) if (E.Score >= Score) ++Place;
 return Place <= TopMost ? Place : 0;
}

int32 S47InvasionArenas::FRecords::Add(const FString& Arena, int32 Wave, int32 Score, const FString& Who, const FString& When, bool& bNewWave, bool& bNewScore)
{
 const int32 Place = PlaceFor(Arena, Score);
 FRecord& R = By.FindOrAdd(Arena);
 bNewWave = Wave > R.BestWave; bNewScore = Score > R.BestScore;
 R.BestWave = FMath::Max(R.BestWave, Wave); R.BestScore = FMath::Max(R.BestScore, Score); ++R.Rounds;
 if (Place > 0)
 {
  FEntry E; E.Score = Score; E.Wave = Wave; E.Who = Who.Left(3).ToUpper(); E.When = When;
  R.Top.Insert(E, Place - 1);
  if (R.Top.Num() > TopMost) R.Top.SetNum(TopMost);
  LastWho = E.Who;
 }
 return Place;
}

FString S47InvasionArenas::FRecords::ToJson() const
{
 TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>(), Arenas = MakeShared<FJsonObject>();
 Root->SetNumberField(TEXT("version"), 2);
 Root->SetStringField(TEXT("arena"), Chosen);
 Root->SetStringField(TEXT("who"), LastWho);
 for (const TPair<FString, FRecord>& P : By)
 {
  TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
  O->SetNumberField(TEXT("bestWave"), P.Value.BestWave); O->SetNumberField(TEXT("bestScore"), P.Value.BestScore); O->SetNumberField(TEXT("rounds"), P.Value.Rounds);
  TArray<TSharedPtr<FJsonValue>> Top;
  for (const FEntry& E : P.Value.Top)
  {
   TSharedRef<FJsonObject> T = MakeShared<FJsonObject>();
   T->SetNumberField(TEXT("score"), E.Score); T->SetNumberField(TEXT("wave"), E.Wave); T->SetStringField(TEXT("who"), E.Who); T->SetStringField(TEXT("when"), E.When);
   Top.Add(MakeShared<FJsonValueObject>(T));
  }
  O->SetArrayField(TEXT("top"), Top);
  Arenas->SetObjectField(P.Key, O);
 }
 Root->SetObjectField(TEXT("arenas"), Arenas);
 FString Text;
 TSharedRef<TJsonWriter<>> W = TJsonWriterFactory<>::Create(&Text);
 FJsonSerializer::Serialize(Root, W);
 return Text;
}

bool S47InvasionArenas::FRecords::FromJson(const FString& Text, FRecords& Out)
{
 Out = FRecords();
 TSharedPtr<FJsonObject> Root;
 if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid()) return false;
 Root->TryGetStringField(TEXT("arena"), Out.Chosen);
 FString Who;
 if (Root->TryGetStringField(TEXT("who"), Who) && Who.Len() == 3) Out.LastWho = Who.ToUpper();
 const TSharedPtr<FJsonObject>* Arenas = nullptr;
 if (Root->TryGetObjectField(TEXT("arenas"), Arenas) && Arenas)
  for (const auto& P : (*Arenas)->Values)
  {
   const TSharedPtr<FJsonObject> O = P.Value.IsValid() ? P.Value->AsObject() : nullptr;
   if (!O) continue;
   FRecord R;
   R.BestWave = FMath::Max(0, int32(O->GetNumberField(TEXT("bestWave")))); R.BestScore = FMath::Max(0, int32(O->GetNumberField(TEXT("bestScore")))); R.Rounds = FMath::Max(0, int32(O->GetNumberField(TEXT("rounds"))));
   const TArray<TSharedPtr<FJsonValue>>* Top = nullptr;
   if (O->TryGetArrayField(TEXT("top"), Top) && Top)
    for (const TSharedPtr<FJsonValue>& V : *Top)
    {
     const TSharedPtr<FJsonObject> T = V.IsValid() ? V->AsObject() : nullptr;
     if (!T || R.Top.Num() >= TopMost) continue;
     FEntry E; E.Score = int32(T->GetNumberField(TEXT("score"))); E.Wave = int32(T->GetNumberField(TEXT("wave"))); E.Who = T->GetStringField(TEXT("who")).Left(3).ToUpper(); E.When = T->GetStringField(TEXT("when"));
     R.Top.Add(E);
    }
   R.Top.StableSort([](const FEntry& A, const FEntry& B) { return A.Score > B.Score; });
   Out.By.Add(FString(P.Key.ToView()), R);
  }
 return true;
}

FString S47InvasionArenas::Stamp(const FDateTime& T)
{
 static const TCHAR* const Months[] = { TEXT("JAN"), TEXT("FEB"), TEXT("MAR"), TEXT("APR"), TEXT("MAY"), TEXT("JUN"), TEXT("JUL"), TEXT("AUG"), TEXT("SEP"), TEXT("OCT"), TEXT("NOV"), TEXT("DEC") };
 return FString::Printf(TEXT("%02d %s %02d:%02d"), T.GetDay(), Months[FMath::Clamp(T.GetMonth(), 1, 12) - 1], T.GetHour(), T.GetMinute());
}

void S47InvasionArenas::FInitials::From(const FString& S)
{
 for (int32 I = 0; I < 3; ++I) { const TCHAR C = I < S.Len() ? FChar::ToUpper(S[I]) : TEXT('A'); L[I] = C >= 'A' && C <= 'Z' ? C : TEXT('A'); }
 Slot = 0;
}

void S47InvasionArenas::FInitials::Turn(int32 Dir)
{
 TCHAR& C = L[FMath::Clamp(Slot, 0, 2)];
 C = TCHAR('A' + (((C - 'A') + Dir) % 26 + 26) % 26);
}

FString S47InvasionArenas::RecordPath() { return FPaths::ProjectSavedDir() / TEXT("Invasion/records.json"); }

bool S47InvasionArenas::LoadRecords(const FString& Path, FRecords& Out)
{
 FString Text;
 if (!FFileHelper::LoadFileToString(Text, *Path)) { Out = FRecords(); return false; }
 return FRecords::FromJson(Text, Out);
}

S47InvasionArenas::FRecords& S47InvasionArenas::Records()
{
 static FRecords R;
 if (!S47InvasionArenasLocal::Loaded()) { S47InvasionArenasLocal::Loaded() = true; LoadRecords(RecordPath(), R); }
 return R;
}

bool S47InvasionArenas::SaveRecords(const FRecords& R, const FString& Path)
{
 const FString To = Path.IsEmpty() ? RecordPath() : Path;
 IFileManager::Get().MakeDirectory(*FPaths::GetPath(To), true);
 const bool bOk = FFileHelper::SaveStringToFile(R.ToJson(), *To);
 if (!bOk) UE_LOG(LogS47InvasionArenas, Warning, TEXT("S47: INVASION: the records could not be written to %s"), *To);
 return bOk;
}

int32 S47InvasionArenas::DayOfChapter(const FString& Chapter)
{
 const FString Up = Chapter.ToUpper();
 const int32 At = Up.Find(TEXT("DAY "));
 if (At == INDEX_NONE) return 0;
 int32 N = 0, I = At + 4;
 for (; I < Up.Len() && FChar::IsDigit(Up[I]); ++I) N = N * 10 + (Up[I] - TEXT('0'));
 return I > At + 4 ? N : 0;
}

// ---------- the start on foot (TAFOYA-WALK-20261116) ----------

bool S47InvasionArenas::StartOnFoot(const FArenaDef& A, FString& Why)
{
 const double X = A.X + A.StartDX, Z = A.Z + A.StartDZ, R = .27 + .05; // (AS47Walker::Radius, and a little)
 const FString Area = A.Area;
 // the areas with open land on foot (US47World::MakeLands: saro, diner; never the drive leg "road"), the start within it
 bool bLand = false;
 if (Area == TEXT("saro")) bLand = S47OpenLand::InSaroCore(X + S47Geo::SARO_IN_ROAD.X, Z + S47Geo::SARO_IN_ROAD.Z, S47OpenLand::HandOverM + 4);
 else if (Area == TEXT("diner")) bLand = S47OpenLand::InRim(X - S47InvasionArenasLocal::RoadOriginX, Z, 1);
 else { Why = FString::Printf(TEXT("%s: area %s has no open land on foot"), A.Id, *Area); return false; }
 if (!bLand) { Why = FString::Printf(TEXT("%s: the start %.1f %.1f lies outside %s's open land"), A.Id, X, Z, *Area); return false; }
 // and clear of what the round puts down there: the stand-in generator (1.3 by 0.9 m at the post), a lamp's foot
 if (A.bPost && !A.bSaroPower && FMath::Abs(X - (A.X + A.PostDX)) < .65 + R && FMath::Abs(Z - (A.Z + A.PostDZ)) < .45 + R)
 { Why = FString::Printf(TEXT("%s: the start stands in the generator"), A.Id); return false; }
 for (const FLamp& L : A.Lamps) if (FVector2D(X - (A.X + L.DX), Z - (A.Z + L.DZ)).Size() < R)
 { Why = FString::Printf(TEXT("%s: the start stands under a lamp's foot"), A.Id); return false; }
 return true;
}

bool S47InvasionArenas::StartCheck(US47Main* M, int32 Arena)
{
 // live, as the round begins: the player where the arena wants them, on ground they can walk off in every direction, not held
 AS47Walker* W = M ? M->Player.Get() : nullptr;
 if (!W || !M->Web) return false;
 const FArenaDef& A = At(Arena);
 TArray<FString> Bad;
 if (M->Web->Area() != A.Area && M->Web->Area() != TEXT("saro")) Bad.Add(FString::Printf(TEXT("in %s, not %s"), *M->Web->Area(), A.Area));
 if (!W->Walkable(W->Pos.X, W->Pos.Z)) Bad.Add(TEXT("the start is not walkable"));
 int32 Ways = 0;
 for (const FVector2D& D : { FVector2D(.6, 0), FVector2D(-.6, 0), FVector2D(0, .6), FVector2D(0, -.6) }) Ways += W->Walkable(W->Pos.X + D.X, W->Pos.Z + D.Y);
 if (Ways < 2) Bad.Add(FString::Printf(TEXT("%d of 4 steps off the start walkable"), Ways));
 if (W->MoveScale < .05) Bad.Add(FString::Printf(TEXT("held (MoveScale %.2f)"), W->MoveScale));
 if (W->bHideLock) Bad.Add(TEXT("held under a table"));
 if (!FMath::IsFinite(W->FloorY)) Bad.Add(TEXT("no floor"));
 const bool bOk = Bad.IsEmpty();
 if (bOk) { UE_LOG(LogS47InvasionArenas, Display, TEXT("S47: INVASION: start check ok at %s (%.1f %.1f, %s, %d of 4 steps open)"), A.Label, W->Pos.X, W->Pos.Z, *M->Web->Area(), Ways); }
 else { UE_LOG(LogS47InvasionArenas, Warning, TEXT("S47: INVASION: start check FAIL at %s (%.1f %.1f, %s): %s"), A.Label, W->Pos.X, W->Pos.Z, *M->Web->Area(), *FString::Join(Bad, TEXT("; "))); }
 return bOk;
}

// ---------- the way there and back ----------

bool S47InvasionArenas::AreaOk(const FString& Area, int32 Arena)
{
 return Area == TEXT("saro") || Area == At(Arena).Area;
}

bool S47InvasionArenas::Travel(US47Main* M, int32 Arena)
{
 using namespace S47InvasionArenasLocal;
 if (OnTheWay()) return true;
 const FArenaDef& A = At(Arena);
 if (!M || !M->Web || !M->World || !M->Player || M->Web->Area() == A.Area) return false;
 FTrip& T = Origin();
 T.bOn = true; T.Area = M->Web->Area(); T.X = M->Player->Pos.X; T.Z = M->Player->Pos.Z; T.Yaw = M->Player->Yaw; T.FloorY = M->Player->FloorY;
 OnTheWay() = true;
 UE_LOG(LogS47InvasionArenas, Display, TEXT("S47: INVASION: to %s (%s) from %s"), A.Label, A.Area, *T.Area);
 if (M->UI) M->UI->Toast(FString::Printf(TEXT("INVASION: out to %s."), *FString(A.Label).ToLower().Replace(TEXT("saro"), TEXT("SARO"))), 3);
 if (M->World->bDriving) M->World->StopDriving();
 if (FString(A.Area) == TEXT("diner")) M->World->PlaceTruck(TEXT("diner"));
 M->World->Enter(A.Area);
 const double X = A.X + A.StartDX, Z = A.Z + A.StartDZ, Yaw = A.Yaw;
 When(M, A.Area, .8, 25, [X, Z, Yaw](US47Main* Main)
 {
  Main->Player->Place(X, Z, Yaw);
  When(Main, Main->Web->Area(), .4, 10, [](US47Main* Main2)
  {
   OnTheWay() = false;
   FS47DevFreeform* D = Main2->DevEvents ? Main2->DevEvents->FreeformDev() : nullptr;
   if (D && D->Waves && !D->Waves->Running()) D->Waves->Start();
  });
 });
 return true;
}

void S47InvasionArenas::Return(US47Main* M)
{
 using namespace S47InvasionArenasLocal;
 FTrip T = Origin();
 Origin() = FTrip();
 if (!T.bOn || !M || !M->Web || !M->World || !M->Player || M->Mode != US47Main::EMode::Play || M->Web->Area() == T.Area) return;
 UE_LOG(LogS47InvasionArenas, Display, TEXT("S47: INVASION: back to %s"), *T.Area);
 M->World->Enter(T.Area);
 When(M, T.Area, .6, 25, [T](US47Main* Main) { Main->Player->FloorY = T.FloorY; Main->Player->Place(T.X, T.Z, T.Yaw); });
}

TArray<FString> S47InvasionArenas::Words()
{
 TArray<FString> W;
 for (const FArenaDef& A : All())
 {
  W.Add(A.Label); W.Add(FString::Printf(TEXT("NIGHT AT %s · NOTHING IS SAVED"), A.Label));
  for (const FGate& G : A.Gates) W.Add(G.What);
  if (A.bIndoor) W.Add(A.InWhat);
 }
 W.Add(TEXT("SARO YARD  /  TOP 10"));
 W.Add(TEXT("NO SCORES YET"));
 W.Add(TEXT("> 1  ABA    12000  WAVE 7   16 NOV 23:10"));
 W.Add(TEXT("SARO YARD · TOP ABA 12000"));
 W.Add(TEXT("INVASION: that arena could not be reached."));
 W.Add(TEXT("INVASION: out to caliche street."));
 return W;
}

bool S47InvasionArenas::SelfTest(TArray<FString>& Lines)
{
 bool bOk = true;
 const auto Check = [&](bool bGood, const FString& What) { Lines.Add(FString::Printf(TEXT("%s invasionArenas: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bGood; };
 const TArray<FArenaDef>& A = All();
 // the four, SARO first (the shooter's first arena), each with its ways in on its own edges, lamps, a start and a post
 {
  bool bGates = true, bLit = true, bStart = true;
  for (const FArenaDef& D : A)
  {
   TSet<uint8> Edges;
   for (const FGate& G : D.Gates) { bGates &= EdgeOf(G.DX, G.DZ) == G.Edge && FVector2D(G.DX, G.DZ).Size() >= 24 && FVector2D(G.DX, G.DZ).Size() <= 40 && FCString::Strlen(G.What) > 3; Edges.Add(uint8(G.Edge)); }
   bGates &= Edges.Num() >= 2;
   bLit &= D.Lamps.Num() > 0 || D.bPost;
   bLit &= D.bSaroPower == (FString(D.Id) == TEXT("saro")) && (!D.bSaroPower || D.Lamps.Num() == 0);
   bStart &= FVector2D(D.StartDX, D.StartDZ).Size() < 10 && FVector2D(D.PostDX, D.PostDZ).Size() < 14;
  }
  Check(A.Num() == 4 && FString(A[0].Id) == TEXT("saro") && IndexOf(TEXT("caliche")) > 0 && IndexOf(TEXT("alderete")) > 0 && IndexOf(TEXT("tafoya")) > 0 && bGates && bLit && bStart,
   TEXT("four arenas (SARO yard first, Caliche street, the Alderete farm, Tafoya Flat), each with ways in on two edges or more, every gate on the edge it is said to be on, a start near the middle, a post, its light; only SARO on the station's own power and lamps, without stand-ins"));
  const TArray<S47DevWaves::FArena> As = AsArenas();
  Check(As.Num() == A.Num() && FString(As[1].Area) == TEXT("diner") && FMath::IsNearlyEqual(As[0].X, 7.) && FMath::IsNearlyEqual(As[0].Z, 19.), TEXT("the shooter reads the same arenas, SARO's start where F10 puts the yard"));
 }
 // Tafoya Flat is in the strike field and only it has the lightning
 {
  const FArenaDef& T = At(IndexOf(TEXT("tafoya")));
  int32 Strikes = 0; for (const FArenaDef& D : A) Strikes += D.bStrikes;
  bool bIn = S47StrikeField::InField(T.RoadX, T.RoadZ);
  for (const FGate& G : T.Gates) bIn &= S47StrikeField::InField(T.RoadX + G.DX, T.RoadZ + G.DZ);
  Check(bIn && Strikes == 1 && T.bStrikes && FString(T.Area) == TEXT("diner") && FMath::IsNearlyEqual(T.X - T.RoadX, 8000.), TEXT("Tafoya Flat lies in the strike field, its ways in too, and only there does lightning come down in the fight"));
 }
 // the waves' edges: in turn, never the same twice running, every edge of the arena used
 {
  bool bTurn = true, bAll = true;
  for (const FArenaDef& D : A)
  {
   TSet<uint8> Seen, Has;
   for (const FGate& G : D.Gates) Has.Add(uint8(G.Edge));
   for (int32 W = 1; W <= 12; ++W) { Seen.Add(uint8(WaveEdge(D, W))); if (W > 1 && Has.Num() > 1) bTurn &= WaveEdge(D, W) != WaveEdge(D, W - 1); }
   bAll &= Seen.Num() == Has.Num();
   // the points through a gate lie on its edge, seen from the middle
   for (int32 E = 0; E < int32(EEdge::Num); ++E) if (Has.Contains(uint8(E))) for (int32 S = 0; S < 7; ++S)
   { const FVector2D P = GatePoint(D, EEdge(E), S); bTurn &= EdgeOf(P.X - D.X, P.Y - D.Z) == EEdge(E); }
  }
  Check(bTurn && bAll, TEXT("each wave comes over an edge of its own, never the same as the last, every edge in turn, and its points lie on that edge"));
 }
 // the records: a top ten per arena, in order, ties under the old; written and read back the same from a file of its own
 {
  FRecords R; bool bW = false, bS = false;
  const int32 P1 = R.Add(TEXT("saro"), 4, 900, TEXT("tom"), TEXT("16 NOV 23:10"), bW, bS); const bool bFirst = bW && bS && P1 == 1;
  const int32 P2 = R.Add(TEXT("saro"), 3, 1200, TEXT("ABA"), TEXT("16 NOV 23:20"), bW, bS); const bool bSecond = !bW && bS && P2 == 1;
  const int32 PTie = R.Add(TEXT("saro"), 2, 900, TEXT("ZED"), TEXT("16 NOV 23:30"), bW, bS);
  bool bFull = true;
  for (int32 I = 0; I < 12; ++I) bFull &= R.Add(TEXT("saro"), 1, 100 + I, TEXT("XXX"), TEXT("-"), bW, bS) > 0 || I >= 7;
  const int32 PLow = R.PlaceFor(TEXT("saro"), 50), PZero = R.PlaceFor(TEXT("caliche"), 0), PTop = R.PlaceFor(TEXT("saro"), 5000);
  R.Add(TEXT("tafoya"), 6, 300, TEXT("ABA"), TEXT("16 NOV 23:40"), bW, bS);
  R.Chosen = TEXT("tafoya");
  const FString Path = FPaths::Combine(FPlatformProcess::UserTempDir(), FString::Printf(TEXT("S47_invasion_selftest_records-%s.json"), *FGuid::NewGuid().ToString(EGuidFormats::Digits)));
  FRecords Back;
  const bool bFile = SaveRecords(R, Path) && LoadRecords(Path, Back);
  IFileManager::Get().Delete(*Path, false, true, true);
  const FRecord Saro = Back.Of(TEXT("saro")), Taf = Back.Of(TEXT("tafoya"));
  bool bOrder = Saro.Top.Num() == TopMost;
  for (int32 I = 1; I < Saro.Top.Num(); ++I) bOrder &= Saro.Top[I - 1].Score >= Saro.Top[I].Score;
  FRecords Bad;
  Check(bFirst && bSecond && PTie == 3 && bFull && bOrder && PLow == 0 && PZero == 0 && PTop == 1 && bFile && Saro.Top[0].Who == TEXT("ABA") && Saro.Top[1].Who == TEXT("TOM") && Saro.Top[2].Who == TEXT("ZED")
   && Saro.BestWave == 4 && Saro.BestScore == 1200 && Saro.Rounds == 15 && Taf.Top.Num() == 1 && Back.Chosen == TEXT("tafoya") && Back.LastWho == TEXT("ABA") && Back.Of(TEXT("caliche")).Rounds == 0
   && !FRecords::FromJson(TEXT("not json"), Bad) && RecordPath().EndsWith(TEXT("Invasion/records.json")) && !RecordPath().Contains(TEXT("SaveGames")),
   TEXT("a top ten per arena (score, wave, date, three letters) in order, a tie under the old one, a score too low kept off it, written and read back from INVASION's own file (not a save)"));
  FInitials In; In.From(TEXT("ab"));
  In.Turn(-1); In.Move(1); In.Turn(1); In.Move(5); In.Turn(27); In.Move(-9);
  Check(In.Text() == TEXT("ZCB") && In.Slot == 0 && Stamp(FDateTime(1986, 11, 16, 23, 5, 0)) == TEXT("16 NOV 23:05"), TEXT("three letters as at an arcade: up and down turn round the alphabet, left and right stay on the three"));
 }
 // the light of the waves: every arena has a dark wave and three kinds or more; a boss wave is the craft's; inside only where there is a building
 {
  bool bKinds = true, bBoss = true, bIndoor = true;
  for (const FArenaDef& D : A)
  {
   TSet<uint8> Seen;
   for (int32 W = 1; W <= 20; ++W) { const ELight L = LightOf(D, W); Seen.Add(uint8(L)); bBoss &= !S47DevWaves::WaveDef(W).bBoss || L == ELight::Night; bIndoor &= L != ELight::Indoor || D.bIndoor; }
   bKinds &= Seen.Num() >= 3 && Seen.Contains(uint8(ELight::Dark)) && Seen.Contains(uint8(ELight::Night));
  }
  const FArenaDef& Saro = A[0];
  int32 Changes = 0, Out = 0, CalmOut = 0; double Was = 1;
  for (double T = 0; T < 10; T += .01) { const double K = FlickerK(T, 7, false); Changes += K != Was; Out += K == 0; Was = K; CalmOut += FlickerK(T, 7, true) < .4; }
  Check(bKinds && bBoss && bIndoor && Saro.bIndoor && LightOf(Saro, 3) == ELight::Indoor && Changes <= 30 && Out > 0 && CalmOut == 0,
   TEXT("each wave has its light (night, total dark, lamps that will not hold, red emergency light, inside SARO's control room with the craft's flood at the windows), a boss wave the craft's own; the flicker changes at most three times a second and never goes out with Calm flashes"));
 }
 // the lock: open now; the rule, when it is turned on, opens at day 7
 Check(!bLockRule && Unlocked(0) && !Unlocked(6, true) && Unlocked(7, true) && DayOfChapter(TEXT("FREEFORM · DAY 8")) == 8 && DayOfChapter(TEXT("Chapter 2: The Amended Record")) == 0 && DayOfChapter(TEXT("FREEFORM DAY 12 NIGHT")) == 12,
  TEXT("INVASION stays open; the rule that can be turned on later opens it once a Freeform night has reached day 7"));
 Check(AreaOk(TEXT("saro"), IndexOf(TEXT("caliche"))) && AreaOk(TEXT("diner"), IndexOf(TEXT("caliche"))) && !AreaOk(TEXT("diner"), 0) && !AreaOk(TEXT("road"), IndexOf(TEXT("alderete"))),
  TEXT("a round may begin at SARO or in the arena's own area"));
 // TAFOYA-WALK-20261116: every arena's start is in an area one walks on foot, within its open land, clear of the generator and lamps
 {
  TArray<FString> Why;
  for (const FArenaDef& D : A) { FString W; if (!StartOnFoot(D, W)) Why.Add(W); }
  FArenaDef Road = At(IndexOf(TEXT("tafoya"))); Road.Area = TEXT("road");
  FArenaDef InGen = At(IndexOf(TEXT("caliche"))); InGen.StartDX = InGen.PostDX + .3; InGen.StartDZ = InGen.PostDZ;
  FString W1, W2;
  Check(Why.IsEmpty() && !StartOnFoot(Road, W1) && !StartOnFoot(InGen, W2), FString(TEXT("each arena's start stands on open land of a walk area (never the drive leg road, Tafoya d81), clear of the generator and the lamps")) + (Why.IsEmpty() ? FString() : TEXT(": ") + FString::Join(Why, TEXT("; "))));
 }
 const FString Bad = S47Dossier::LintWords(Words());
 Check(Bad.IsEmpty(), FString(TEXT("the arenas' words pass the word check")) + (Bad.IsEmpty() ? FString() : TEXT(": ") + Bad));
 return bOk;
}
