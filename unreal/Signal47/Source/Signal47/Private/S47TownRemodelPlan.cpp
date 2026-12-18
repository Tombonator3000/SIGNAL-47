// TOWN-REMODEL-20261118: the contract's reader and its rules (S47TownRemodelPlan.h). Mirror of Tools/townremodel/check_contract.py.
#include "S47TownRemodelPlan.h"
#include "S47Json.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace S47TownRemodelPlan
{
namespace
{
 // CONTRACT_SCHEMA.md part 1. The old rectangles: Tools/townbuildings/design.py and Config/Props/radio_station.json.
 const FDecided Table[] = {
  { TEXT("cinema"), TEXT("Cinema"), TEXT("cinema"), FVector(7985, 8.987393474578857, 2162), 1, { -24, 0, -10, 10 }, 7971, 7985, 2152, 2172, 2159.4, 1.3, 2, 17, 23.5 },
  { TEXT("radio"), TEXT("Radio"), TEXT("radioLobbyDoor"), FVector(8020, 4.442166614532471, 2036.4), -1, { 0, 12, -7, 7 }, 8020, 8030, 2030, 2042, 0, 0, 1, 0, 24 },
  { TEXT("feed"), TEXT("Feed"), TEXT("feed"), FVector(7985, 11.325556755065919, 2202), 1, { -20, 0, -12, 4 }, 7969, 7985, 2190, 2214, 2201.5, 5.2, 1, 7, 18 },
  { TEXT("sheriff"), TEXT("Sheriff"), TEXT("sheriffDoor"), FVector(7984, 7.192696381179047, 2106), 1, { -16, 0, -8.6, 7.4 }, 7974, 7984, 2100, 2112, 2101.6, 1.0, 2, 0, 24 },
 };
 struct FRequired { const TCHAR* Id; TArray<const TCHAR*> Use, Npc, Anchors; };
 const TArray<FRequired>& Required()
 {
  static const TArray<FRequired> Data = {
   { TEXT("cinema"), { TEXT("ticket_booth"), TEXT("kiosk"), TEXT("projector"), TEXT("hall_seat") },
     { TEXT("ticket_seat"), TEXT("kiosk_clerk"), TEXT("projectionist"), TEXT("usher"), TEXT("patron_1"), TEXT("patron_2"), TEXT("patron_3") },
     { TEXT("poster_n"), TEXT("poster_s"), TEXT("marquee"), TEXT("screen"), TEXT("booth_port") } },
   { TEXT("radio"), { TEXT("radio_board"), TEXT("console"), TEXT("tape_shelf") }, { TEXT("air_seat"), TEXT("reception_desk"), TEXT("staff_coffee") },
     { TEXT("buzzer"), TEXT("onair"), TEXT("sign_1420"), TEXT("studio_window") } },
   { TEXT("feed"), { TEXT("feed_counter"), TEXT("price_board"), TEXT("office_desk"), TEXT("dock_edge") }, { TEXT("clerk"), TEXT("customer"), TEXT("office_seat"), TEXT("dock_hand") },
     { TEXT("sign_feed"), TEXT("price_board") } },
   { TEXT("sheriff"), { TEXT("front_counter"), TEXT("sheriff_desk"), TEXT("dispatch_radio"), TEXT("map_board"), TEXT("files"), TEXT("coffee") },
     { TEXT("desk_seat"), TEXT("dispatch_seat"), TEXT("board_stand"), TEXT("coffee_stand"), TEXT("files_stand"), TEXT("window_stand"), TEXT("door_in") },
     { TEXT("sign_sheriff"), TEXT("map"), TEXT("notice_board") } },
  };
  return Data;
 }

 using FJ = TSharedPtr<FJsonObject>;
 bool Box(const FJ& O, const TCHAR* Key, FBox4& Out)
 {
  const TArray<double> V = S47J::Nums(O, Key);
  if (V.Num() != 4) return false;
  Out = { V[0], V[1], V[2], V[3] };
  return Out.Ok();
 }
 bool Vec3(const FJ& O, const TCHAR* Key, FVector& Out)
 {
  const TArray<double> V = S47J::Nums(O, Key);
  if (V.Num() != 3) return false;
  Out = FVector(V[0], V[1], V[2]);
  return true;
 }
 bool Vec2(const FJ& O, const TCHAR* Key, double& X, double& Y)
 {
  const TArray<double> V = S47J::Nums(O, Key);
  if (V.Num() < 2) return false;
  X = V[0]; Y = V[1];
  return true;
 }
 TArray<FJ> Rows(const FJ& O, const TCHAR* Key)
 {
  TArray<FJ> Out;
  for (const TSharedPtr<FJsonValue>& V : S47J::Arr(O, Key)) if (V.IsValid() && V->Type == EJson::Object) Out.Add(V->AsObject());
  return Out;
 }

 // A surface the walker can stand on, and its height at a point.
 struct FSurf
 {
  FString Name; FBox4 R; bool bRamp = false, bAxisX = true; double Za = 0, Zb = 0;
  double Z(double X, double Y) const
  {
   if (!bRamp) return Za;
   const double K = bAxisX ? (X - R.X0) / (R.X1 - R.X0) : (Y - R.Y0) / (R.Y1 - R.Y0);
   return Za + (Zb - Za) * FMath::Clamp(K, 0., 1.);
  }
 };
 struct FSolid { FBox4 R; double A = 0, B = 0; };
 TArray<FSolid> Solids(const FPlan& P, const TSet<FString>& Shut, double Grow)
 {
  TArray<FSolid> Out;
  for (const FWall& W : P.Walls) Out.Add({ W.R.Grown(Grow), W.Z0, W.Z1 });
  for (const FFurniture& F : P.Furniture) if (!F.bSeat) Out.Add({ F.R.Grown(Grow), F.Floor - .4, F.Floor + .9 });
  for (const FDoor& Dr : P.Doors) if (Dr.Locked() || Shut.Contains(Dr.Id)) Out.Add({ Dr.Blocker().Grown(Grow), Dr.Floor - .4, Dr.Floor + .9 });
  return Out;
 }
 bool Held(const TArray<FSolid>& S, double X, double Y, double H)
 {
  for (const FSolid& K : S) if (H >= K.A - 1e-6 && H <= K.B + 1e-6 && X > K.R.X0 && X < K.R.X1 && Y > K.R.Y0 && Y < K.R.Y1) return true;
  return false;
 }

 // The walker flooding over the plan from some starts: every (cell, surface) it reaches.
 struct FFlood
 {
  struct FCellSurf { int32 Surf = 0; double Z = 0; bool bStaticBlocked = false; };
  struct FSeen
  {
   TBitArray<> Bits;
   TArray<uint8> SurfHit;
   bool bAny = false;
   bool IsEmpty() const { return !bAny; }
  };
  const FPlan& P;
  TArray<FSurf> Surfs;
  double X0 = 0, Y0 = 0; int32 NX = 0, NY = 0;
  TArray<int32> CellStart;
  TArray<FCellSurf> CellSurfs;
  explicit FFlood(const FPlan& InP) : P(InP)
  {
   for (const FRoom& R : P.Rooms) Surfs.Add({ TEXT("room:") + R.Id, R.R, false, true, R.Floor, R.Floor });
   for (const FPlatform& R : P.Platforms) Surfs.Add({ TEXT("platform:") + R.Id, R.R, false, true, R.Z, R.Z });
   for (const FDoor& Dr : P.Doors) Surfs.Add({ TEXT("door:") + Dr.Id, Dr.Passage(), false, true, Dr.Floor, Dr.Floor });
   for (const FFlight& F : P.Flights) Surfs.Add({ TEXT("flight:") + F.Stair, F.R, true, F.bAxisX, F.Za, F.Zb });
   for (const FLanding& L : P.Landings) Surfs.Add({ TEXT("landing:") + L.Stair, L.R, false, true, L.Z, L.Z });
   if (Surfs.IsEmpty()) return;
   double X1 = -1e9, Y1 = -1e9; X0 = Y0 = 1e9;
   for (const FSurf& S : Surfs) { X0 = FMath::Min(X0, S.R.X0); Y0 = FMath::Min(Y0, S.R.Y0); X1 = FMath::Max(X1, S.R.X1); Y1 = FMath::Max(Y1, S.R.Y1); }
   X0 -= .5; Y0 -= .5;
   NX = FMath::Clamp(int32((X1 + .5 - X0) / Cell) + 1, 1, 2000); NY = FMath::Clamp(int32((Y1 + .5 - Y0) / Cell) + 1, 1, 2000);
   TArray<TArray<int32, TInlineAllocator<4>>> Grid;
   Grid.SetNum(NX * NY);
   for (int32 S = 0; S < Surfs.Num(); ++S)
   {
    const FBox4& R = Surfs[S].R;
    for (int32 I = FMath::Max(0, int32((R.X0 - X0) / Cell)); I < FMath::Min(NX, int32((R.X1 - X0) / Cell) + 2); ++I)
     for (int32 J = FMath::Max(0, int32((R.Y0 - Y0) / Cell)); J < FMath::Min(NY, int32((R.Y1 - Y0) / Cell) + 2); ++J)
      if (R.In(X0 + I * Cell, Y0 + J * Cell, 1e-6)) Grid[J * NX + I].Add(S);
   }
   // Precompute static blockers (walls, non-seat furniture, locked doors) once so Run only tests Shut doors.
   TArray<FSolid> BaseSolids;
   for (const FWall& W : P.Walls) BaseSolids.Add({ W.R.Grown(WalkR), W.Z0, W.Z1 });
   for (const FFurniture& F : P.Furniture) if (!F.bSeat) BaseSolids.Add({ F.R.Grown(WalkR), F.Floor - .4, F.Floor + .9 });
   for (const FDoor& Dr : P.Doors) if (Dr.Locked()) BaseSolids.Add({ Dr.Blocker().Grown(WalkR), Dr.Floor - .4, Dr.Floor + .9 });
   CellStart.SetNum(NX * NY + 1);
   int32 Total = 0;
   for (const auto& Bucket : Grid) Total += Bucket.Num();
   CellSurfs.Reserve(Total);
   for (int32 J = 0; J < NY; ++J)
   {
    const double Py = PY(J);
    for (int32 I = 0; I < NX; ++I)
    {
     const int32 CellIdx = J * NX + I;
     CellStart[CellIdx] = CellSurfs.Num();
     const double Px = PX(I);
     for (const int32 S : Grid[CellIdx])
     {
      const double Z = Surfs[S].Z(Px, Py);
      CellSurfs.Add({ S, Z, Held(BaseSolids, Px, Py, Z) });
     }
    }
   }
   CellStart[NX * NY] = CellSurfs.Num();
  }
  double PX(int32 I) const { return X0 + I * Cell; }
  double PY(int32 J) const { return Y0 + J * Cell; }
  FSeen Run(const TArray<FVector>& Starts, const TSet<FString>& Shut) const
  {
   FSeen Seen;
   if (Surfs.IsEmpty()) return Seen;
   Seen.Bits.Init(false, CellSurfs.Num());
   Seen.SurfHit.Init(0, Surfs.Num());
   TArray<FSolid> ShutSolids;
   for (const FDoor& Dr : P.Doors) if (!Dr.Locked() && Shut.Contains(Dr.Id)) ShutSolids.Add({ Dr.Blocker().Grown(WalkR), Dr.Floor - .4, Dr.Floor + .9 });
   struct FNode { int32 I, J; double H; };
   TArray<FNode> Queue;
   Queue.Reserve(FMath::Min(CellSurfs.Num(), 4096));
   for (const FVector& St : Starts)
   {
    const int32 I = FMath::RoundToInt32((St.X - X0) / Cell), J = FMath::RoundToInt32((St.Y - Y0) / Cell);
    if (I < 0 || J < 0 || I >= NX || J >= NY) continue;
    const int32 CellIdx = J * NX + I;
    const double Px = PX(I), Py = PY(J);
    for (int32 Idx = CellStart[CellIdx]; Idx < CellStart[CellIdx + 1]; ++Idx)
    {
     const FCellSurf& Cs = CellSurfs[Idx];
     if (Seen.Bits[Idx] || Cs.bStaticBlocked) continue;
     if (FMath::Abs(Cs.Z - St.Z) <= Rise && !Held(ShutSolids, Px, Py, Cs.Z))
     {
      Seen.Bits[Idx] = true; Seen.SurfHit[Cs.Surf] = 1; Seen.bAny = true;
      Queue.Add({ I, J, Cs.Z });
     }
    }
   }
   static const int32 Step[5][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 0, 0 } };
   for (int32 Head = 0; Head < Queue.Num(); ++Head)
   {
    const FNode N = Queue[Head];
    for (const auto& K : Step)
    {
     const int32 A = N.I + K[0], B = N.J + K[1];
     if (A < 0 || B < 0 || A >= NX || B >= NY) continue;
     const int32 CellIdx = B * NX + A;
     const double Px = PX(A), Py = PY(B);
     for (int32 Idx = CellStart[CellIdx]; Idx < CellStart[CellIdx + 1]; ++Idx)
     {
      const FCellSurf& Cs = CellSurfs[Idx];
      if (Seen.Bits[Idx] || Cs.bStaticBlocked) continue;
      if (FMath::Abs(Cs.Z - N.H) > Rise || Held(ShutSolids, Px, Py, Cs.Z)) continue;
      Seen.Bits[Idx] = true; Seen.SurfHit[Cs.Surf] = 1; Seen.bAny = true;
      Queue.Add({ A, B, Cs.Z });
     }
    }
   }
   return Seen;
  }
  bool Reached(const FSeen& Seen, const FString& Name) const
  {
   const int32 S = Surfs.IndexOfByPredicate([&](const FSurf& K) { return K.Name == Name; });
   return S >= 0 && Seen.SurfHit.IsValidIndex(S) && Seen.SurfHit[S] != 0;
  }
  bool Near(const FSeen& Seen, double X, double Y, double Z, double Reach) const
  {
   if (Surfs.IsEmpty() || !Seen.bAny || Seen.Bits.Num() != CellSurfs.Num()) return false;
   const int32 I0 = FMath::RoundToInt32((X - X0) / Cell), J0 = FMath::RoundToInt32((Y - Y0) / Cell), N = int32(Reach / Cell) + 1;
   for (int32 I = FMath::Max(0, I0 - N); I <= FMath::Min(NX - 1, I0 + N); ++I)
    for (int32 J = FMath::Max(0, J0 - N); J <= FMath::Min(NY - 1, J0 + N); ++J)
    {
     if (FMath::Square(PX(I) - X) + FMath::Square(PY(J) - Y) > Reach * Reach + 1e-6) continue;
     const int32 CellIdx = J * NX + I;
     for (int32 Idx = CellStart[CellIdx]; Idx < CellStart[CellIdx + 1]; ++Idx)
      if (Seen.Bits[Idx] && FMath::Abs(CellSurfs[Idx].Z - Z) <= .6) return true;
    }
   return false;
  }
 };
}

const FDecided* Decided(const FString& Id)
{
 for (const FDecided& D : Table) if (Id.Equals(D.Id, ESearchCase::IgnoreCase) || Id == D.Access) return &D;
 return nullptr;
}

bool FPlan::Load(const FString& InId, FString& Why, bool& bMissing, bool bForced)
{
 *this = FPlan();
 bMissing = false;
 D = Decided(InId);
 if (!D) { Why = TEXT("not one of the four buildings"); return false; }
 Id = D->Id; Root = D->Root; Front = D->Front; Foot = D->Foot; Open0 = D->Open0; Open1 = D->Open1;
 FString Path = FPaths::ProjectConfigDir() / TEXT("TownRemodel") / (Id + TEXT(".json"));
 if (FString Side; bForced && FParse::Value(FCommandLine::Get(), TEXT("S47TownRemodelContractDir="), Side) && FPaths::FileExists(Side / (Id + TEXT(".json")))) { Path = Side / (Id + TEXT(".json")); bSide = true; }
 FString Text; FJ J;
 if (!FFileHelper::LoadFileToString(Text, *Path)) { bMissing = true; Why = TEXT("no contract ") + Path; return false; }
 if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J) { Why = Path + TEXT(" does not read as JSON"); return false; }
 if (S47J::Int(J, TEXT("version")) != 1 || S47J::Str(J, TEXT("id")) != Id) { Why = Path + TEXT(": version must be 1 and id ") + Id; return false; }
 Revision = S47J::Str(J, TEXT("revision"));
 Height = S47J::Num(J, TEXT("height"), 4);
 // The frame is decided, not the contract's to change: a contract that says otherwise is refused (Check says which).
 { FVector R; if (Vec3(S47J::Obj(J, TEXT("frame")), TEXT("root_world_three_m"), R)) Root = R; Front = S47J::Num(S47J::Obj(J, TEXT("frame")), TEXT("front"), D->Front); }
 { FBox4 B; if (Box(J, TEXT("footprint"), B)) Foot = B; }
 // hours: [from, to] (business hours), or {"open": [from, to], "onair": [from, to]}. The on-air hours are for the record and for
 // a world where the town's day is not running: the game's own state of Earl's show decides when it is (S47TownRemodel.cpp).
 {
  TArray<double> H = S47J::Nums(J, TEXT("hours"));
  const FJ HO = S47J::Obj(J, TEXT("hours"));
  if (H.Num() != 2) H = S47J::Nums(HO, TEXT("open"));
  // (the cinema's way: "open": "18:00", "close": "23:30", "open_days": ["fri", "sat", "sun"])
  const auto Clock = [](const FString& S, double& Out) { FString A, B; if (!S.Split(TEXT(":"), &A, &B) || !A.IsNumeric() || !B.IsNumeric()) return false; Out = FCString::Atod(*A) + FCString::Atod(*B) / 60.; return true; };
  double O0 = 0, O1 = 0;
  if (H.Num() != 2 && HO && Clock(S47J::Str(HO, TEXT("open")), O0) && Clock(S47J::Str(HO, TEXT("close")), O1)) H = { O0, O1 };
  if (H.Num() == 2) { bHours = true; Open0 = H[0]; Open1 = H[1]; }
  static const TCHAR* const Days[] = { TEXT("mon"), TEXT("tue"), TEXT("wed"), TEXT("thu"), TEXT("fri"), TEXT("sat"), TEXT("sun") };
  for (const FString& Dn : S47J::Strs(HO, TEXT("open_days"))) for (int32 I = 0; I < 7; ++I) if (Dn.ToLower().StartsWith(Days[I])) OpenDays.Add(I);
  bOnAirOpens = S47J::Nums(HO, TEXT("onair")).Num() == 2;
  ClosedEntry = S47J::Str(J, TEXT("closed_entry"), S47J::Str(HO, TEXT("closed_entry")));
  bSignToClosing = S47J::Str(J, TEXT("sign_until")) == TEXT("closing");
 }
 for (const FJ& O : Rows(J, TEXT("ground_props")))
 {
  FGroundProp G; G.Id = S47J::Str(O, TEXT("id")); G.Part = S47J::Str(O, TEXT("part")); Vec2(O, TEXT("at"), G.X, G.Y); G.Yaw = S47J::Num(O, TEXT("yaw_deg")); G.bRect = Box(O, TEXT("rect"), G.R);
  Ground.Add(G);
 }
 // (a decal sheet: role "dirt", or a fixtures part with "dirt": true as the checker had no dirt role before the look lift; the same thing)
 for (const FJ& O : Rows(J, TEXT("parts"))) Parts.Add({ S47J::Str(O, TEXT("name")), S47J::Bool(O, TEXT("dirt")) ? FString(TEXT("dirt")) : S47J::Str(O, TEXT("role")), S47J::Strs(O, TEXT("materials")) });
 for (const FJ& O : Rows(J, TEXT("rooms")))
 {
  FRoom R; R.Id = S47J::Str(O, TEXT("id")); R.Name = S47J::Str(O, TEXT("name"), R.Id); R.Kind = S47J::Str(O, TEXT("kind"));
  Box(O, TEXT("rect"), R.R); R.Floor = S47J::Num(O, TEXT("floor")); R.Ceiling = S47J::Num(O, TEXT("ceiling"), R.Floor + 3); R.bDeadEnd = S47J::Bool(O, TEXT("dead_end"));
  R.Lux = S47J::Num(O, TEXT("lux"), -1); R.NightLux = S47J::Num(O, TEXT("night_lux"), -1);
  Rooms.Add(R);
 }
 for (const FJ& O : Rows(J, TEXT("platforms"))) { FPlatform R; R.Id = S47J::Str(O, TEXT("id")); Box(O, TEXT("rect"), R.R); R.Z = S47J::Num(O, TEXT("z")); Platforms.Add(R); }
 for (const FJ& O : Rows(J, TEXT("walls")))
 {
  FWall W; W.Id = S47J::Str(O, TEXT("id")); Box(O, TEXT("rect"), W.R);
  const TArray<double> Z = S47J::Nums(O, TEXT("z")); if (Z.Num() == 2) { W.Z0 = Z[0]; W.Z1 = Z[1]; }
  Walls.Add(W);
 }
 for (const FJ& O : Rows(J, TEXT("doors")))
 {
  FDoor Dr; Dr.Id = S47J::Str(O, TEXT("id")); Dr.Use = S47J::Str(O, TEXT("use")); Dr.Start = S47J::Str(O, TEXT("start"), TEXT("open"));
  Dr.bExterior = S47J::Str(O, TEXT("kind")) == TEXT("exterior"); Dr.bAxisX = S47J::Str(O, TEXT("axis")) == TEXT("x");
  Vec2(O, TEXT("at"), Dr.X, Dr.Y); Dr.Width = S47J::Num(O, TEXT("width"), 1); Dr.Height = S47J::Num(O, TEXT("height"), 2.2); Dr.Floor = S47J::Num(O, TEXT("floor"));
  const TArray<FString> Rs = S47J::Strs(O, TEXT("rooms")); if (Rs.Num() == 2) { Dr.RoomA = Rs[0]; Dr.RoomB = Rs[1]; }
  for (const FJ& L : Rows(O, TEXT("leaves"))) { FDoorLeaf Leaf; Leaf.Part = S47J::Str(L, TEXT("part")); Vec2(L, TEXT("hinge"), Leaf.HX, Leaf.HY); Leaf.Swing = S47J::Num(L, TEXT("swing_deg"), 90); Dr.Leaves.Add(Leaf); }
  Doors.Add(Dr);
 }
 for (const FJ& O : Rows(J, TEXT("furniture")))
 {
  FFurniture F; F.Id = S47J::Str(O, TEXT("id")); Box(O, TEXT("rect"), F.R); F.Floor = S47J::Num(O, TEXT("floor")); F.bSeat = S47J::Bool(O, TEXT("seat")); F.bTall = S47J::Bool(O, TEXT("tall"));
  Furniture.Add(F);
 }
 for (const FJ& O : Rows(J, TEXT("stairs")))
 {
  const FString Stair = S47J::Str(O, TEXT("id"));
  for (const FJ& F : Rows(O, TEXT("flights")))
  {
   FFlight Fl; Fl.Stair = Stair; Box(F, TEXT("rect"), Fl.R); Fl.bAxisX = S47J::Str(F, TEXT("axis"), TEXT("x")) == TEXT("x");
   const TArray<double> Z = S47J::Nums(F, TEXT("z")); if (Z.Num() == 2) { Fl.Za = Z[0]; Fl.Zb = Z[1]; }
   Flights.Add(Fl);
  }
  for (const FJ& L : Rows(O, TEXT("landings"))) { FLanding La; La.Stair = Stair; Box(L, TEXT("rect"), La.R); La.Z = S47J::Num(L, TEXT("z")); Landings.Add(La); }
 }
 for (const FJ& O : Rows(J, TEXT("use_spots"))) { FSpot S; S.Id = S47J::Str(O, TEXT("id")); S.Room = S47J::Str(O, TEXT("room")); Vec2(O, TEXT("stand"), S.X, S.Y); Vec3(O, TEXT("look"), S.Look); Spots.Add(S); }
 for (const FJ& O : Rows(J, TEXT("npc_spots")))
 {
  FSpot S; S.bNpc = true; S.Id = S47J::Str(O, TEXT("id")); S.Room = S47J::Str(O, TEXT("room")); Vec2(O, TEXT("at"), S.X, S.Y); S.bSit = S47J::Str(O, TEXT("pose")) == TEXT("sit");
  double FX = S.X, FY = S.Y; Vec2(O, TEXT("face"), FX, FY); S.Look = FVector(FX, FY, 1.5);
  Spots.Add(S);
 }
 for (const FJ& O : Rows(J, TEXT("anchors")))
 {
  FAnchor A; A.Id = S47J::Str(O, TEXT("id")); A.Kind = S47J::Str(O, TEXT("kind")); Vec3(O, TEXT("at"), A.At); Vec2(O, TEXT("normal"), A.NX, A.NY); Vec2(O, TEXT("size"), A.W, A.H);
  Anchors.Add(A);
 }
 for (const FJ& O : Rows(J, TEXT("lights")))
 {
  FLight L; L.Id = S47J::Str(O, TEXT("id")); L.Room = S47J::Str(O, TEXT("room")); L.Type = S47J::Str(O, TEXT("type"), TEXT("point")); L.On = S47J::Str(O, TEXT("on"), TEXT("always"));
  Vec3(O, TEXT("at"), L.At); L.bAim = Vec3(O, TEXT("aim"), L.Aim);
  const TArray<double> C = S47J::Nums(O, TEXT("color")); if (C.Num() == 3) L.Color = FLinearColor(float(C[0]), float(C[1]), float(C[2]));
  // (radio r2 wrote on: show with schedule: onair before "onair" was a value of its own: the same thing)
  if (S47J::Str(O, TEXT("schedule")) == TEXT("onair")) L.On = TEXT("onair");
  L.Lumens = S47J::Num(O, TEXT("lumens"), 400); L.Reach = S47J::Num(O, TEXT("reach"), 8); L.bShadow = S47J::Bool(O, TEXT("shadow"));
  // (look lift: the fixture's shape; all optional, old contracts read as before)
  { const TArray<double> Sz = S47J::Nums(O, TEXT("source")); if (Sz.Num() == 2) { L.SourceW = Sz[0]; L.SourceH = Sz[1]; } }
  { const TArray<double> Cn = S47J::Nums(O, TEXT("cone")); if (Cn.Num() == 2) { L.ConeIn = Cn[0]; L.ConeOut = Cn[1]; } }
  L.Radius = S47J::Num(O, TEXT("radius"), -1); L.Kelvin = S47J::Num(O, TEXT("kelvin")); L.ShadowRank = int32(S47J::Num(O, TEXT("shadow_rank"), -1));
  L.Flicker = S47J::Str(O, TEXT("flicker")); L.Fixture = S47J::Str(O, TEXT("fixture")); L.GlowSlot = S47J::Str(O, TEXT("glow_slot"));
  Lights.Add(L);
 }
 for (const FJ& O : Rows(J, TEXT("glow"))) Glows.Add({ S47J::Str(O, TEXT("part")), S47J::Str(O, TEXT("slot")), S47J::Str(O, TEXT("group"), TEXT("always")), S47J::Num(O, TEXT("max"), 4) });
 for (const FJ& O : Rows(J, TEXT("fx"))) { FFx X; X.Id = S47J::Str(O, TEXT("id")); X.Kind = S47J::Str(O, TEXT("kind")); X.Light = S47J::Str(O, TEXT("light")); X.Room = S47J::Str(O, TEXT("room")); X.bAt = Vec3(O, TEXT("at"), X.At); X.From = S47J::Str(O, TEXT("from")); X.To = S47J::Str(O, TEXT("to")); Vec3(O, TEXT("extent"), X.Extent); Fx.Add(X); }
 for (const FJ& O : Rows(J, TEXT("ground_links")))
 {
  FLink L; L.Id = S47J::Str(O, TEXT("id")); L.Door = S47J::Str(O, TEXT("door")); L.Dir = S47J::Str(O, TEXT("dir")); Box(O, TEXT("top"), L.Top);
  L.Width = S47J::Num(O, TEXT("width"), 1.5); L.Run = S47J::Num(O, TEXT("run")); L.bRamp = S47J::Str(O, TEXT("kind")) == TEXT("ramp"); L.Material = S47J::Str(O, TEXT("material"));
  Links.Add(L);
 }
 for (const FJ& O : Rows(J, TEXT("windows"))) { FWindow W; W.Id = S47J::Str(O, TEXT("id")); W.bPeek = S47J::Bool(O, TEXT("peek")) && Vec2(O, TEXT("peek_stand"), W.PX, W.PY); W.PeekTarget = S47J::Str(O, TEXT("peek_target")); Windows.Add(W); }
 for (const FJ& O : Rows(J, TEXT("views"))) { FView V; V.Name = S47J::Str(O, TEXT("name")); if (Vec3(O, TEXT("at"), V.At) && Vec3(O, TEXT("look"), V.Look) && !V.Name.IsEmpty()) Views.Add(V); }
 for (const FJ& O : Rows(J, TEXT("routes"))) Routes.Add({ S47J::Str(O, TEXT("id")), S47J::Str(O, TEXT("kind")) == TEXT("escape"), S47J::Strs(O, TEXT("path")) });
 for (const FJ& O : Rows(J, TEXT("hides"))) { FHide H; H.Id = S47J::Str(O, TEXT("id")); H.Room = S47J::Str(O, TEXT("room")); Vec2(O, TEXT("at"), H.X, H.Y); Hides.Add(H); }
 { const FJ Ex = S47J::Obj(J, TEXT("exterior")); bStreetView = Vec2(Ex, TEXT("street_view"), StreetView.X, StreetView.Y); bYardView = Vec2(Ex, TEXT("yard_view"), YardView.X, YardView.Y); }
 return true;
}

bool FPlan::HeldAt(double BX, double BY, double FloorZ, double Pad, FString* Which) const
{
 for (const FWall& W : Walls) if (FloorZ >= W.Z0 - 1e-6 && FloorZ <= W.Z1 + 1e-6 && W.R.Grown(Pad).In(BX, BY, -1e-9)) { if (Which) *Which = TEXT("wall ") + W.Id; return true; }
 for (const FFurniture& F : Furniture) if (!F.bSeat && FMath::Abs(FloorZ - F.Floor) < .5 && F.R.Grown(Pad).In(BX, BY, -1e-9)) { if (Which) *Which = TEXT("furniture ") + F.Id; return true; }
 for (const FDoor& Dr : Doors) if (Dr.Locked() && FMath::Abs(FloorZ - Dr.Floor) < .5 && Dr.Blocker().Grown(Pad).In(BX, BY, -1e-9)) { if (Which) *Which = TEXT("locked door ") + Dr.Id; return true; }
 return false;
}

bool FPlan::Clear(double AX, double AY, double BX, double BY, double FloorZ, double Pad) const
{
 const TArray<FSolid> Sol = Solids(*this, TSet<FString>(), Pad);
 const int32 N = FMath::Max(1, FMath::CeilToInt32(FMath::Sqrt(FMath::Square(BX - AX) + FMath::Square(BY - AY)) / .1));
 for (int32 K = 0; K <= N; ++K)
 {
  const double T = double(K) / N;
  if (Held(Sol, FMath::Lerp(AX, BX, T), FMath::Lerp(AY, BY, T), FloorZ)) return false;
 }
 return true;
}

void FPlan::Check(TArray<FString>& Fails) const
{
 const auto F = [&Fails](const FString& S) { Fails.Add(S); };
 if (!D) { F(TEXT("not one of the four buildings")); return; }
 if (!Root.Equals(D->Root, .0002) || Front != D->Front) F(TEXT("frame: root and front are decided (CONTRACT_SCHEMA 1), the contract differs"));
 if (FMath::Abs(Foot.X0 - D->Foot.X0) > .011 || FMath::Abs(Foot.X1 - D->Foot.X1) > .011 || FMath::Abs(Foot.Y0 - D->Foot.Y0) > .011 || FMath::Abs(Foot.Y1 - D->Foot.Y1) > .011)
  F(TEXT("footprint is decided (CONTRACT_SCHEMA 1), the contract differs"));
 const FString Prefix = FString(TEXT("SM_TR_")) + D->Access + TEXT("_");
 bool bShell = false, bStructure = false;
 for (const FPart& Pt : Parts)
 {
  if (!Pt.Name.StartsWith(Prefix)) F(FString::Printf(TEXT("part %s: name must start with %s"), *Pt.Name, *Prefix));
  bShell |= Pt.Role == TEXT("shell"); bStructure |= Pt.Role == TEXT("structure");
 }
 if (!bShell || !bStructure) F(TEXT("parts: a shell and a structure are needed"));
 for (const FGlow& G : Glows)
 {
  const FPart* Pt = Parts.FindByPredicate([&](const FPart& K) { return K.Name == G.Part; });
  if (!Pt || !Pt->Materials.Contains(G.Slot)) F(FString::Printf(TEXT("glow %s/%s is not a slot of a listed part"), *G.Part, *G.Slot));
 }
 for (const FRoom& R : Rooms)
 {
  if (!R.R.Ok()) { F(FString::Printf(TEXT("room %s: rect"), *R.Id)); continue; }
  if (!Foot.In((R.R.X0 + R.R.X1) / 2, (R.R.Y0 + R.R.Y1) / 2)) F(FString::Printf(TEXT("room %s lies outside the footprint"), *R.Id));
  if (R.Ceiling - R.Floor < 2.2) F(FString::Printf(TEXT("room %s: ceiling less than 2.20 over the floor"), *R.Id));
 }
 for (const FWall& W : Walls) if (!W.R.Ok()) F(FString::Printf(TEXT("wall %s: rect"), *W.Id));
 for (const FFurniture& Fu : Furniture) if (!Fu.R.Ok()) F(FString::Printf(TEXT("furniture %s: rect"), *Fu.Id));
 for (const FPlatform& Pl : Platforms) if (!Pl.R.Ok()) F(FString::Printf(TEXT("platform %s: rect"), *Pl.Id));
 int32 Exits = 0, Mains = 0;
 for (const FDoor& Dr : Doors)
 {
  if (Dr.Width < .9) F(FString::Printf(TEXT("door %s: clear width %.2f under 0.90 (the walker does not pass)"), *Dr.Id, Dr.Width));
  if (Dr.Height < 2.0) F(FString::Printf(TEXT("door %s: height under 2.00"), *Dr.Id));
  if (!Room(Dr.RoomA) || !(Room(Dr.RoomB) || Dr.RoomB.StartsWith(TEXT("outside:")))) F(FString::Printf(TEXT("door %s: rooms must be [room, room|outside:...]"), *Dr.Id));
  if (Dr.bExterior != Dr.RoomB.StartsWith(TEXT("outside:"))) F(FString::Printf(TEXT("door %s: exterior goes with an outside: second room"), *Dr.Id));
  for (const FDoorLeaf& L : Dr.Leaves)
   if (!Parts.ContainsByPredicate([&](const FPart& K) { return K.Name == L.Part && K.Role == TEXT("door"); })) F(FString::Printf(TEXT("door %s: leaf part %s is not a listed door part"), *Dr.Id, *L.Part));
  Exits += Dr.bExterior && !Dr.Locked();
  Mains += !Dr.Use.IsEmpty();
 }
 const FDoor* Main = MainDoor();
 if (Mains != 1 || !Main || Main->Use != D->Use || !Main->bExterior || Main->Leaves.IsEmpty() || Main->Locked())
 { F(FString::Printf(TEXT("exactly one exterior door carries use %s (the main street door), with a leaf, not locked"), D->Use)); return; }
 if (Exits < 2) F(TEXT("at least two exterior doors that are not locked"));
 if (!ClosedEntry.IsEmpty() && (!Door(ClosedEntry) || !Door(ClosedEntry)->bExterior || Door(ClosedEntry)->Leaves.IsEmpty())) F(TEXT("closed_entry must be an exterior door with a leaf"));
 for (const FGroundProp& G : Ground) if (!Parts.ContainsByPredicate([&](const FPart& K) { return K.Name == G.Part && K.Role == TEXT("ground"); }) || Foot.In(G.X, G.Y)) F(FString::Printf(TEXT("ground_prop %s: a listed part with role ground, standing outside the footprint"), *G.Id));
 if (!Fails.IsEmpty()) return;
 // Furniture against walls, door passages and flights.
 for (const FFurniture& Fu : Furniture)
 {
  for (const FWall& W : Walls) if (Fu.R.Meets(W.R) && W.Z0 <= Fu.Floor + .9 && W.Z1 >= Fu.Floor - .4) F(FString::Printf(TEXT("furniture %s stands in wall %s"), *Fu.Id, *W.Id));
  for (const FDoor& Dr : Doors) if (FMath::Abs(Dr.Floor - Fu.Floor) < 1 && Fu.R.Meets(Dr.Passage(1.0))) F(FString::Printf(TEXT("furniture %s stands in the passage of door %s"), *Fu.Id, *Dr.Id));
  for (const FFlight& Fl : Flights) if (Fu.R.Meets(Fl.R) && Fu.Floor >= FMath::Min(Fl.Za, Fl.Zb) - .4 && Fu.Floor <= FMath::Max(Fl.Za, Fl.Zb) + .4) F(FString::Printf(TEXT("furniture %s stands on a flight of %s"), *Fu.Id, *Fl.Stair));
 }
 for (const FFlight& Fl : Flights)
 {
  const double Run = Fl.bAxisX ? Fl.R.X1 - Fl.R.X0 : Fl.R.Y1 - Fl.R.Y0, Wide = Fl.bAxisX ? Fl.R.Y1 - Fl.R.Y0 : Fl.R.X1 - Fl.R.X0;
  if (Run <= 0 || FMath::Abs(Fl.Zb - Fl.Za) / FMath::Max(Run, 1e-6) > .70) F(FString::Printf(TEXT("stair %s: a flight steeper than 0.70"), *Fl.Stair));
  if (Wide < 1.2 - 1e-6) F(FString::Printf(TEXT("stair %s: a flight narrower than 1.20"), *Fl.Stair));
 }
 // The walker.
 const FFlood Flood(*this);
 const auto StartOf = [](const FDoor& Dr) { return FVector(Dr.X, Dr.Y, Dr.Floor); };
 const auto DoorReached = [&Flood](const FFlood::FSeen& Seen, const FDoor& Dr) { return Flood.Reached(Seen, TEXT("door:") + Dr.Id) && Flood.Near(Seen, Dr.X, Dr.Y, Dr.Floor, .15); };
 const FFlood::FSeen Seen = Flood.Run({ StartOf(*Main) }, {});
 if (Seen.IsEmpty()) { F(FString::Printf(TEXT("the main door %s is shut in by a wall or furniture"), *Main->Id)); return; }
 for (const FDoor& Dr : Doors) if (!Dr.Locked() && !DoorReached(Seen, Dr)) F(FString::Printf(TEXT("door %s cannot be walked through from the main door"), *Dr.Id));
 for (const FRoom& R : Rooms) if (!Flood.Reached(Seen, TEXT("room:") + R.Id)) F(FString::Printf(TEXT("room %s cannot be reached from the main door"), *R.Id));
 {
  TArray<FVector> Others;
  for (const FDoor& Dr : Doors) if (Dr.bExterior && !Dr.Locked() && &Dr != Main) Others.Add(StartOf(Dr));
  const FFlood::FSeen Out = Flood.Run(Others, { Main->Id });
  for (const FRoom& R : Rooms) if (!R.bDeadEnd && !Flood.Reached(Out, TEXT("room:") + R.Id)) F(FString::Printf(TEXT("with the main door blocked, room %s reaches no other exterior door"), *R.Id));
 }
 {
  TArray<FVector> All;
  for (const FDoor& Dr : Doors) if (Dr.bExterior && !Dr.Locked()) All.Add(StartOf(Dr));
  for (const FDoor& Dr : Doors)
  {
   if (Dr.bExterior || Dr.Locked()) continue;
   const FFlood::FSeen Got = Flood.Run(All, { Dr.Id });
   for (const FRoom& R : Rooms) if (!R.bDeadEnd && !Flood.Reached(Got, TEXT("room:") + R.Id)) F(FString::Printf(TEXT("with door %s blocked, room %s reaches no exterior door"), *Dr.Id, *R.Id));
  }
 }
 // Points.
 for (const FSpot& S : Spots)
 {
  const FRoom* R = Room(S.Room);
  if (!R) { if (!S.Room.StartsWith(TEXT("outside")) && !S.Room.StartsWith(TEXT("platform:"))) F(FString::Printf(TEXT("spot %s: room %s is not a room"), *S.Id, *S.Room)); continue; }
  if (!R->R.In(S.X, S.Y, .01)) F(FString::Printf(TEXT("spot %s lies outside room %s"), *S.Id, *S.Room));
  else if (!Flood.Near(Seen, S.X, S.Y, R->Floor, S.bSit ? .7 : .12)) F(FString::Printf(TEXT("spot %s: the walker cannot stand at %.2f %.2f"), *S.Id, S.X, S.Y));
 }
 for (const FHide& H : Hides)
 {
  const FRoom* R = Room(H.Room);
  if (!R || !Flood.Near(Seen, H.X, H.Y, R->Floor, .7)) F(FString::Printf(TEXT("hide %s cannot be reached"), *H.Id));
 }
 for (const FRequired& Q : Required())
 {
  if (Id != Q.Id) continue;
  for (const TCHAR* Want : Q.Use) if (!Spots.ContainsByPredicate([&](const FSpot& S) { return !S.bNpc && S.Id == Want; })) F(FString::Printf(TEXT("use_spots: required id %s is missing"), Want));
  for (const TCHAR* Want : Q.Npc) if (!Spots.ContainsByPredicate([&](const FSpot& S) { return S.bNpc && S.Id == Want; })) F(FString::Printf(TEXT("npc_spots: required id %s is missing"), Want));
  for (const TCHAR* Want : Q.Anchors) if (!Anchors.ContainsByPredicate([&](const FAnchor& A) { return A.Id == Want; })) F(FString::Printf(TEXT("anchors: required id %s is missing"), Want));
 }
 if (Id == TEXT("cinema"))
  for (const FAnchor& A : Anchors)
  {
   // The two poster prints (FS47CinemaPosters) stay where they hang: the new case boards are made to them.
   if (A.Id == TEXT("poster_n") && !A.At.Equals(FVector(.16, 7, 1.51), .011)) F(TEXT("anchor poster_n must be at 0.16 7.0 1.51"));
   if (A.Id == TEXT("poster_s") && !A.At.Equals(FVector(.16, -7, 1.51), .011)) F(TEXT("anchor poster_s must be at 0.16 -7.0 1.51"));
  }
 if (Hides.Num() < D->Hides) F(FString::Printf(TEXT("at least %d hides"), D->Hides));
 for (const FRoom& R : Rooms) if (!Lights.ContainsByPredicate([&](const FLight& L) { return L.Room == R.Id; })) F(FString::Printf(TEXT("room %s has no light"), *R.Id));
 for (const FWindow& W : Windows) if (W.bPeek && Foot.In(W.PX, W.PY)) F(FString::Printf(TEXT("window %s: peek_stand must be outside the footprint"), *W.Id));
 for (const FDoor& Dr : Doors) if (Dr.bExterior && !Links.ContainsByPredicate([&](const FLink& L) { return L.Door == Dr.Id; })) F(FString::Printf(TEXT("exterior door %s has no ground_links row"), *Dr.Id));
 for (const FLink& L : Links)
 {
  if (!L.Top.Ok() || !(L.Dir == TEXT("+x") || L.Dir == TEXT("-x") || L.Dir == TEXT("+y") || L.Dir == TEXT("-y"))) F(FString::Printf(TEXT("ground_link %s: top rect and dir +x|-x|+y|-y"), *L.Id));
  else if (L.bRamp && L.Run <= 0) F(FString::Printf(TEXT("ground_link %s: a ramp needs run"), *L.Id));
 }
 // Routes: rooms and doors by turns, each door joining its neighbours; two escapes ending in different exterior doors.
 TSet<FString> Escapes;
 for (const FRoute& Rt : Routes)
 {
  bool bOk = Rt.Path.Num() >= 2 && Room(Rt.Path[0]);
  for (int32 K = 1; bOk && K < Rt.Path.Num(); K += 2)
  {
   const FDoor* Dr = Door(Rt.Path[K]);
   bOk = Dr && !Dr->Locked() && (Dr->RoomA == Rt.Path[K - 1] || Dr->RoomB == Rt.Path[K - 1])
    && (K + 1 >= Rt.Path.Num() || Dr->RoomA == Rt.Path[K + 1] || Dr->RoomB == Rt.Path[K + 1]);
  }
  if (!bOk) { F(FString::Printf(TEXT("route %s: rooms and doors must alternate, each door joining its two neighbours"), *Rt.Id)); continue; }
  if (!Rt.bEscape) continue;
  const FDoor* Last = Door(Rt.Path.Last());
  if (!Last || !Last->bExterior) F(FString::Printf(TEXT("route %s: an escape ends in an exterior door"), *Rt.Id)); else Escapes.Add(Last->Id);
 }
 if (Escapes.Num() < 2) F(TEXT("at least two escape routes ending in different exterior doors"));
 if (!bStreetView || Foot.In(StreetView.X, StreetView.Y) || !bYardView || Foot.In(YardView.X, YardView.Y)) F(TEXT("exterior.street_view and yard_view: points outside the footprint"));
}
}
