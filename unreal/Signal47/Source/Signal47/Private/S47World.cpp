#include "S47World.h"
#include "S47WorldInternal.h"

namespace
{
	// M1 truck-near prompt wording for the parked truck.
	bool TruckGetInLabel()
	{
		return true;
	}
}


DEFINE_LOG_CATEGORY(LogS47World);

namespace S47WorldLocal
{
	FS47Obstacle ClosedRanchGate(const FVector& RoadToArea)
	{
		// roadProps.ts ranchRoad: the closed tube gate spans RANCH_GAP (+/-3.4 m)
		// between the exported radius-0.2 posts; its widest tube has radius 0.028 m.
		// Unreal's SARO drive corridor bounds only the centre, so give the existing
		// oriented-footprint collision the physical gate in both coordinate frames.
		const double X = S47RoadTerrain::HWY.Fence + RoadToArea.X;
		const double Z = S47RoadTerrain::RanchZ(S47RoadTerrain::HWY.Fence) + RoadToArea.Z;
		return FS47Obstacle::Box(X - 0.028, X + 0.028, Z - 3.4, Z + 3.4);
	}
	// Mesa Diner stands in the road area, beside the highway 2 km south of the start (roadShape.ts)
	FVector DINER_ORIGIN() { const S47RoadShape::FDinerAt& D = S47RoadShape::DINER(); return FVector(8000 + D.X, D.Y + 0.1, D.Z); }
	/** The places the truck can be left on (a lot with a park box): SARO's pad, the motel's lot,
	 *  the gravel outside STATION 01's gate, the diner's lot. */
	/** The places with a truck of their own (the motel's is SARO's: the same area), and the old road,
	 *  where chapter six's truck is left when the player gets out on it (Tom 22 October 2026). */
	/** How far from the truck the ground round it is walked, where its area has no walk zones by it. */
	/** What the open land keeps from a building, a raised slab or a fence line besides the player's
	 *  width: more than any step, so the way in is only by the zones and their gates. */
	// HWY-WALL-20261113: a roadside rock whose top stands less than this over the ground is driven over in Freeform (US47World::ReconcileFarm).
	/** The area a place is in (the motel's lot is SARO's). */
	FString AreaOf(const FString& L) { return L == TEXT("motel") ? FString(TEXT("saro")) : L; }
	bool InBox(const TOptional<FS47Box2>& B, const FVector& P) { return B && P.X >= B->MinX && P.X <= B->MaxX && P.Z >= B->MinZ && P.Z <= B->MaxZ; }
	bool Same(const FS47Rect& R, const FS47Area& A) { return A.bValid && FMath::Abs(R.MinX - A.MinX) < 1e-3 && FMath::Abs(R.MaxX - A.MaxX) < 1e-3 && FMath::Abs(R.MinZ - A.MinZ) < 1e-3 && FMath::Abs(R.MaxZ - A.MaxZ) < 1e-3; }
	// a point turned about the up axis by h (Vector3.applyAxisAngle(UP, h))
	FVector AboutUp(const FVector& V, double H) { const double C = FMath::Cos(H), S = FMath::Sin(H); return FVector(V.X * C + V.Z * S, V.Y, -V.X * S + V.Z * C); }
	// three's Euler.setFromQuaternion in the YXZ order: (x, y, z)
	FVector EulerYXZ(const FQuat& Q)
	{
		double E[16];
		S47Three::Compose(FVector::ZeroVector, Q, FVector::OneVector, E);
		const double m11 = E[0], m13 = E[8], m21 = E[1], m22 = E[5], m23 = E[9], m31 = E[2], m33 = E[10];
		const double X = FMath::Asin(-FMath::Clamp(m23, -1.0, 1.0));
		if (FMath::Abs(m23) < 0.9999999) return FVector(X, FMath::Atan2(m13, m33), FMath::Atan2(m21, m22));
		return FVector(X, FMath::Atan2(-m31, m11), 0);
	}

	// the export's run-time data for the drive (export.js extras: drive), and its readers
	TSharedPtr<FJsonObject> JObj(const TSharedPtr<FJsonObject>& O, const TCHAR* K) { const TSharedPtr<FJsonObject>* V = nullptr; return O.IsValid() && O->TryGetObjectField(K, V) ? *V : nullptr; }
	TArray<FS47Obstacle> ObstaclesOf(const TSharedPtr<FJsonObject>& Leg)
	{
		TArray<FS47Obstacle> Out;
		for (const TSharedPtr<FJsonValue>& V : S47J::Arr(Leg, TEXT("obstacles")))
		{
			const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray();
			if (A.Num() == 3) Out.Add(FS47Obstacle::Circle(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber()));
			else if (A.Num() == 4) Out.Add(FS47Obstacle::Box(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber(), A[3]->AsNumber()));
		}
		return Out;
	}
}
using namespace S47WorldLocal;


// ---------- the deps, the keys, the truck to use ----------

void US47World::Init(US47Main* InM)
{
	M = InM;
	if (!M) return;
	// main.ts truckChoice: the truck any time (Tom 15 October), the night's own drive if a chapter
	// has one from here, otherwise one of the player's own; not while the shift's first hours are
	// still running. (The chapters' truckTrip, ch3, ch4 and ch5, go in front of the player's own
	// drive as they are ported.)
	if (!TruckChoice)
	{
		TruckChoice = [this](const FString& Place) -> FChoice
		{
			// (STORY-OUT-20261123: the Story evening's two authored transports, SC02's run to the Caliche fuel stop and back, went with
			// FS47Horror; the choices below grant no general pre-chapter drive.)
			if (M && M->IsFreeform())
			{
				// SARO closed: the district has tagged the truck for its flatbed and has the keys (FS47Predecessor::Close).
				if (!bDriving && !bBusy && M->Freeform && M->Freeform->Predecessor && M->Freeform->Predecessor->StationClosed())
					return { TEXT("District tag on the windshield"), [this] { Toast(TEXT("The district has the keys. A tag on the windshield says the flatbed will come for it."), 5); } };
				// The parked service vehicle itself accepts a held parcel before offering a drive.
				if (!bDriving && !bBusy && M->Freeform && M->Freeform->Field && M->Freeform->Field->ParcelStage() == 2)
					return { TEXT("Load parcel into vehicle"), [this] { if (M->Freeform && M->Freeform->Field) M->Freeform->Field->Use(TEXT("ff:cargo")); } };
				// Bogged, flat or boiling: the handle opens the truck's own help (spade, jack, water, the county tow), not a drive that
				// would only grind (TRUCK-STRAND-20261108: this menu was reachable only through the cargo rack, which nobody tried).
				if (!bDriving && !bBusy && M->Freeform && M->Freeform->Field && M->Freeform->Care && M->Freeform->Care->NeedsRescue())
					return { TEXT("Truck in trouble / dig out, change the wheel or call the tow"), [this] { if (M->Freeform && M->Freeform->Field) M->Freeform->Field->Use(TEXT("ff:cargo")); } };
				// An empty tank offers the way out instead of a drive that cannot move. This is the jeep's
				// own handle, so it also answers at STATION 01, where the Freeform cargo rack is not drawn.
				if (!bDriving && !bBusy && M->Freeform && M->Freeform->Field && !M->Freeform->Field->HasVehicleFuel())
					return { TEXT("Tank empty / roadside return and cargo rack"), [this] { if (M->Freeform && M->Freeform->Field) M->Freeform->Field->Use(TEXT("ff:cargo")); } };
				// M1-TRUCKNEAR-20261122: the prompt says plainly that you get in (s47.m1.TruckNear 0: the old wording)
				return { TruckGetInLabel() ? TEXT("Get in / SARO service work") : TEXT("Drive / SARO service work"), [this,Place] { Roam(Place); } };
			}
			if (M && M->Story && !M->Story->At(ES47Phase::Ch1))
			{
				return { TEXT("Service truck"), [this] { Toast(TEXT("The service truck. Not now: someone has to sit the console tonight."), 3.4f); } };
			}
			return { TEXT("Drive"), [this, Place] { Roam(Place); } };
		};
	}
	// main.ts input.onKey and useCurrent: in the cab Use turns the key, uses the radio or gets out;
	// R is the radio
	// (the keys as bound, S47Keys: Use's and a click, the radio's)
	M->OnAction(TEXT("use"), [this] { return CabUse(); });
	M->OnKey(EKeys::LeftMouseButton, [this] { return CabUse(); });
	M->OnAction(TEXT("radio"), [this] { return CabRadio(); });
	M->OnAction(TEXT("ignition"), [this] { return CabIgnition(); });
	// the truck where it stands: the yard's (Chapter3.bindSaroTruck) and the station's (bindSite);
	// the chapter adds its own with the same ids when it is ported
	if (M->Inter && M->Web)
	{
		FS47Interactable T;
		T.Id = TEXT("truck");
		T.Object = M->Web->Obj(TEXT("yard.objs.truck"));
		T.Range = 3.2;
		T.Label = [this] { return TruckChoice ? TruckChoice(TEXT("saro")).Label : FString(); };
		T.Use = [this] { if (TruckChoice) TruckChoice(TEXT("saro")).Use(); };
		T.Examine = [this] { return ServiceDescription(TEXT("saro")); };
		M->Inter->Add(T);
		FS47Interactable S;
		S.Id = TEXT("s1truck");
		S.Object = M->Web->Obj(TEXT("world.site.proxies.truckSpot"));
		S.Range = 3.2;
		FS47Obj Spot = S.Object;
		S.Label = [this, Spot] { return Area == TEXT("station01") && Spot.Position().Y > -100 && TruckChoice ? TruckChoice(TEXT("station01")).Label : FString(); };
		S.Use = [this] { if (TruckChoice) TruckChoice(TEXT("station01")).Use(); };
		S.Examine = [this, Spot] { return Area == TEXT("station01") && Spot.Position().Y > -100 ? ServiceDescription(TEXT("station01")) : FString(); };
		M->Inter->Add(S);
		// the truck left on the old road (out of it anywhere, Tom 22 October 2026: the web version has no
		// way out there), got into again where it stands; chapter six's drive goes on
		FS47Interactable O;
		O.Id = TEXT("oldTruck");
		O.Object = M->Web->Obj(TEXT("world.oldTruck.group"));
		O.Range = 3.2;
		auto Left = [this] { return Area == TEXT("roswell") && TruckAt == TEXT("roswell") && !bDriving && !bBusy; };
		O.Label = [Left] { return Left() ? FString(TEXT("Drive")) : FString(); };
		O.Use = [this, Left] { if (Left()) DriveOnOldRoad(); };
		O.Examine = [Left] { return Left() ? FString(EXAMINE_TRUCK) : FString(); };
		if (O.Object) M->Inter->Add(O);
	}
	// the view from the cab while the truck is driven
	if (M->Player) M->Player->CameraOverride = [this](double Dt, const FVector2D& Move, const FVector2D& LookIn, FS47View& Out) { return Frame(Dt, Move, LookIn, Out); };
	// the open land of the area the player is in (Tom 22 October 2026: walk round freely there)
	if (M->Player)
	{
		TWeakObjectPtr<US47World> Self = this;
		M->Player->OpenLand = [Self](double X, double Z) { return Self.IsValid() && Self->OnLand(X, Z); };
		// (its ground as it is drawn there; in the zones the area's floor as before: Grounds.floorAt,
		// Town.floorAt, or read off the world at STATION 01)
		M->Player->LandFloor = [Self](double X, double Z) { return Self.IsValid() ? Self->LandY(X, Z) : std::numeric_limits<double>::quiet_NaN(); };
		// SLOPE-STOP-20261123 (s47.drive.SlopeFeel 2): how far the walk goes this way before OnLand's hill stops it (the road's land,
		// Freeform's relief), for the walk's slowing and its slip at the foot. One already standing in a hill walks out, as OnLand lets it.
		M->Player->BankAhead = [Self](double X, double Z, double Dx, double Dz)
		{
			if (!Self.IsValid() || !Self->M || !Self->M->Player || Self->Area != TEXT("diner") || !S47Relief::Active() || !S47Drive::SlopeFeelOnFoot()) return 1e9;
			const double R = Self->M->Player->Radius, Rx = X - ROAD_ORIGIN.X;
			return S47Drive::FirstAlong([R, Rx, Z, Dx, Dz](double At) { return S47Relief::HillStops(Rx + Dx * At, Z + Dz * At, R); }, 3.0, 0.25);
		};
	}
	// a jump on foot (Tom 22 October 2026): not in the truck, not with a panel open or the story holding
	// the player, not with the field camera raised (Space is its shutter then)
	if (M->Player) M->Player->CanJump = [this]
	{
		return M && !bDriving && !bBusy && !M->ModalOpen() && !(M->Story && M->Story->IsCinematic()) && !(M->FieldCamera && M->FieldCamera->bRaised);
	};

	// Tests: -S47Drive=<from>:<to> starts a story trip as soon as the game is in play;
	// -S47Throttle=<0..1> holds the throttle with the autopilot steering (World.testInput, autoInput);
	// -S47Auto=<m/s> drives by itself the whole way (World.autopilot, the developer menu's).
	FString DriveArg;
	if (FParse::Value(FCommandLine::Get(), TEXT("S47Drive="), DriveArg) && M->Web)
	{
		float Throttle = -1.f, AutoSpeed = -1.f;
		FParse::Value(FCommandLine::Get(), TEXT("S47Throttle="), Throttle);
		FParse::Value(FCommandLine::Get(), TEXT("S47Auto="), AutoSpeed);
		FString From, To;
		if (!DriveArg.Split(TEXT(":"), &From, &To)) { From = TruckAt; To = DriveArg; }
		TWeakObjectPtr<US47World> Self = this;
		FTimerHandle H;
		M->Web->GetWorldTimerManager().SetTimer(H, [Self, From, To, Throttle, AutoSpeed]
		{
			if (!Self.IsValid()) return;
			US47World* W = Self.Get();
			W->EnsureLegs();
			// (from 'road': the drive out started on the road, World.driveOut(true))
			const bool bOnRoad = From == TEXT("road");
			if (!bOnRoad && From != W->TruckAt) W->PlaceTruck(From);
			if (Throttle >= 0) W->TestInput = [W, Throttle] { FS47DriveIn A = W->AutoInput(0); A.Throttle = Throttle; return A; };
			if (AutoSpeed > 0) W->Autopilot = AutoSpeed;
			UE_LOG(LogS47World, Display, TEXT("S47: test drive %s -> %s"), *From, *To);
			if (To == TEXT("station01")) W->DriveOut(bOnRoad);
			else if (To == TEXT("saro")) W->DriveBack();
			else if (To == TEXT("motel")) W->DriveToMotel(nullptr);
			else if (To == TEXT("diner")) W->DriveToDiner(nullptr);
			else if (To == TEXT("roswell")) W->DriveOldRoad([] {});
			else W->Roam(From);
		}, 1.0f, false);
	}
	// -S47GetOut[=<s>]: that many seconds into a trip (12 by default) the truck is braked to a stop
	// where it is and the player gets out (with -S47OffRoad=<s>, first that long hard right at half
	// throttle, off the way); the log says where they are put and what they can walk, then they walk
	// away, come back to the truck and get in again (Tom 22 October 2026)
	float GetOutAt = 0;
	if ((FParse::Value(FCommandLine::Get(), TEXT("S47GetOut="), GetOutAt) || FParse::Param(FCommandLine::Get(), TEXT("S47GetOut"))) && M->Web) TestGetOut(GetOutAt > 0 ? GetOutAt : 12);
	// -S47Walk=<s>[,<bearing in degrees>]: from 3 s on the player runs that long straight ahead (or on
	// that bearing, three's yaw), wherever they stand (-S47Face=at:..., or -S47WalkFrom=<area>:<x>;<z>),
	// and the log says how far they got, the floor and whether the area's ground meshes were under
	// every step (the open land's edges)
	FString WalkFrom;
	const bool bWalkFrom = FParse::Value(FCommandLine::Get(), TEXT("S47WalkFrom="), WalkFrom, false);
	FString WalkArg;
	if (FParse::Value(FCommandLine::Get(), TEXT("S47Walk="), WalkArg, false) && M->Web && M->Player)
	{
		FString A, B;
		if (!WalkArg.Split(TEXT(","), &A, &B)) A = WalkArg;
		const double Secs = FMath::Max(1.0, FCString::Atod(*A));
		const TOptional<double> Bearing = B.IsEmpty() ? TOptional<double>() : TOptional<double>(FMath::DegreesToRadians(FCString::Atod(*B)));
		struct FWalkTest { double T = 0, Far = 0, Off = 0; int32 Void = 0, Stuck = 0; FVector Start = FVector::ZeroVector, Last = FVector::ZeroVector; bool bOn = false; };
		TSharedRef<FWalkTest> Wk = MakeShared<FWalkTest>();
		TWeakObjectPtr<US47World> Self = this;
		FTimerHandle H;
		const FString WalkFromArg = bWalkFrom ? WalkFrom : FString();
		M->Web->GetWorldTimerManager().SetTimer(H, [Self, Wk, Secs, Bearing, WalkFromArg]
		{
			if (!Self.IsValid() || !Self->M || !Self->M->Player || Wk->T > Secs + 1) return;
			AS47Walker* P = Self->M->Player;
			if (!Wk->bOn)
			{
				FString FromArea, FromAt, Xs, Zs;
				if (!WalkFromArg.IsEmpty() && WalkFromArg.Split(TEXT(":"), &FromArea, &FromAt) && FromAt.Split(TEXT(";"), &Xs, &Zs))
				{
					Self->Enter(FromArea);
					P->Place(FCString::Atod(*Xs), FCString::Atod(*Zs), P->Yaw);
				}
				Wk->bOn = true; Wk->Start = Wk->Last = P->Pos;
				if (Bearing) P->Yaw = *Bearing;
				P->Pitch = -0.06; P->TestMove = FVector2D(0, -1); P->bTestRun = true;
				UE_LOG(LogS47World, Display, TEXT("S47: walk test from %.1f %.1f in %s, yaw %.2f, floor %.3f, %s"), P->Pos.X, P->Pos.Z, *Self->Area, P->Yaw, P->FloorY, P->Walkable(P->Pos.X, P->Pos.Z) ? TEXT("walkable") : TEXT("NOT WALKABLE"));
				return;
			}
			Wk->T += 0.25;
			FHitResult Hit;
			const FCollisionQueryParams Q(SCENE_QUERY_STAT(S47WalkTest), true);
			UWorld* Wd = Self->M->Web->GetWorld();
			if (!(Wd && Wd->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(P->Pos.X, P->FloorY + 2, P->Pos.Z)), S47Three::ToUE(FVector(P->Pos.X, P->FloorY - 6, P->Pos.Z)), ECC_Visibility, Q)))
				++Wk->Void;
			else Wk->Off = FMath::Max(Wk->Off, FMath::Abs(Hit.ImpactPoint.Z / 100.0 - P->FloorY));
			const double D = FVector2D::Distance(FVector2D(P->Pos.X, P->Pos.Z), FVector2D(Wk->Start.X, Wk->Start.Z));
			Wk->Far = FMath::Max(Wk->Far, D);
			Wk->Stuck = FVector2D::Distance(FVector2D(P->Pos.X, P->Pos.Z), FVector2D(Wk->Last.X, Wk->Last.Z)) < 0.05 ? Wk->Stuck + 1 : 0;
			Wk->Last = P->Pos;
			if (FMath::FloorToInt(Wk->T / 5) != FMath::FloorToInt((Wk->T - 0.25) / 5) || Wk->T >= Secs)
			{
				UE_LOG(LogS47World, Display, TEXT("S47: walk test at %.1f s: %.1f %.1f, %.1f m from the start%s, floor %.3f"), Wk->T, P->Pos.X, P->Pos.Z, D, Wk->Stuck >= 4 ? TEXT(" (held)") : TEXT(""), P->FloorY);
			}
			if (Wk->T >= Secs)
			{
				P->TestMove.Reset(); P->bTestRun = false;
				UE_LOG(LogS47World, Display, TEXT("S47: walk test done: %.1f m at most from the start, ended at %.1f %.1f%s; ground meshes under every step: %s (worst floor off the meshes %.2f m)"),
					Wk->Far, P->Pos.X, P->Pos.Z, Wk->Stuck >= 4 ? TEXT(", held there") : TEXT(""), Wk->Void ? TEXT("NO") : TEXT("yes"), Wk->Off);
			}
		}, 0.25f, true, 3.0f);
	}
	// -S47Hop[=<n>]: the walker jumps n times (3 by default) from 3 s on, 1.6 s apart, the second while
	// walking and the last by the Jump key; then once more with the field camera raised (refused)
	int32 Hops = 0;
	if ((FParse::Value(FCommandLine::Get(), TEXT("S47Hop="), Hops) || FParse::Param(FCommandLine::Get(), TEXT("S47Hop"))) && M->Web && M->Player)
	{
		Hops = Hops > 0 ? Hops : 3;
		TWeakObjectPtr<US47World> Self = this;
		for (int32 i = 0; i <= Hops; ++i)
		{
			FTimerHandle H;
			M->Web->GetWorldTimerManager().SetTimer(H, [Self, i, Hops]
			{
				if (!Self.IsValid() || !Self->M || !Self->M->Player) return;
				AS47Walker* P = Self->M->Player;
				P->TestMove.Reset();
				if (i == Hops)
				{
					// with the camera raised Space is the shutter: no jump
					US47FieldCamera* F = Self->M->FieldCamera;
					if (F) F->Raise(true);
					P->Jump();
					UE_LOG(LogS47World, Display, TEXT("S47: hop with the camera %s: %s"), F && F->bRaised ? TEXT("raised") : TEXT("missing"), P->InAir() ? TEXT("jumped (wrong)") : TEXT("refused"));
					if (F) F->Raise(false);
					return;
				}
				if (i == 1) P->TestMove = FVector2D(0, -1);
				if (i == Hops - 1 && i > 0) { S47Keys::TestPresses(TEXT("SpaceBar"), 0.01f); UE_LOG(LogS47World, Display, TEXT("S47: hop %d by the Jump key (%s)"), i + 1, *S47Keys::Label(TEXT("jump"))); }
				else { P->Jump(); UE_LOG(LogS47World, Display, TEXT("S47: hop %d%s: %s"), i + 1, i == 1 ? TEXT(", walking") : TEXT(""), P->InAir() ? TEXT("up") : TEXT("refused")); }
			}, 3.0f + 1.6f * i, false);
		}
	}
	// -S47FreeModels[=name,...]: the free models in a row in front of the player (Unreal only)
	S47FreeModels::Test(M);
	AS47Props::TestPlace(M); // -S47PropsAt=<area>:x;z;yaw;pitch (Unreal only)
}

void US47World::TestGetOut(double At)
{
	float OffRoad = 0;
	FParse::Value(FCommandLine::Get(), TEXT("S47OffRoad="), OffRoad);
	TWeakObjectPtr<US47World> Self = this;
	struct FTest
	{
		int32 Stage = 0; double T = 0, Since = 0, Last = 1e9; bool bOff = false; FString Id; FVector Truck = FVector::ZeroVector;
		double Wander = 3, Bearing = TNumericLimits<double>::Max(), Far = 0, Off = 0; int32 Void = 0; FString Shot; TArray<FVector2D> Crumbs;
	};
	TSharedRef<FTest> S = MakeShared<FTest>();
	// -S47Wander=<s>[,<bearing in degrees>]: the walk away from the truck that long, running, on that
	// bearing (three's yaw; away from the truck by default); the picture at the far end beside -S47Shot's
	{
		FString Wander;
		if (FParse::Value(FCommandLine::Get(), TEXT("S47Wander="), Wander, false))
		{
			FString A, B;
			if (!Wander.Split(TEXT(","), &A, &B)) A = Wander;
			S->Wander = FMath::Max(1.0, FCString::Atod(*A));
			if (!B.IsEmpty()) S->Bearing = FMath::DegreesToRadians(FCString::Atod(*B));
			FString Shot;
			if (FParse::Value(FCommandLine::Get(), TEXT("S47Shot="), Shot)) S->Shot = FPaths::GetBaseFilename(Shot, false) + TEXT("-far.png");
		}
	}
	FTimerHandle H;
	M->Web->GetWorldTimerManager().SetTimer(H, [Self, S, At, OffRoad]
	{
		if (!Self.IsValid() || !Self->M || !Self->M->Player) return;
		US47World* W = Self.Get();
		AS47Walker* P = W->M->Player;
		S->T += 0.25;
		auto Dist = [&] { return FMath::Sqrt(FMath::Square(P->Pos.X - S->Truck.X) + FMath::Square(P->Pos.Z - S->Truck.Z)); };
		auto Face = [&](bool bAway)
		{
			const double Dx = S->Truck.X - P->Pos.X, Dz = S->Truck.Z - P->Pos.Z;
			P->Yaw = FMath::Atan2(-Dx, -Dz) + (bAway ? UE_DOUBLE_PI : 0);
			P->Pitch = bAway ? -0.06 : FMath::Atan2(S->Truck.Y + 0.9 - (P->FloorY + P->Eye), FMath::Max(0.5, FMath::Sqrt(Dx * Dx + Dz * Dz)));
		};
		switch (S->Stage)
		{
		case 0: // driving: off the way first, then braked to a stop
		{
			const TOptional<double> Secs = W->TripSecs();
			if (!W->bDriving || !Secs) return;
			if (OffRoad > 0 && *Secs >= At - OffRoad && *Secs < At && !S->bOff)
			{
				S->bOff = true; W->Autopilot.Reset();
				W->TestInput = [] { FS47DriveIn A; A.Steer = 1; A.Throttle = 0.5; return A; };
				UE_LOG(LogS47World, Display, TEXT("S47: test get out: off the way for %.1f s"), OffRoad);
			}
			if (*Secs < At) return;
			W->Autopilot.Reset();
			W->TestInput = [W] { FS47DriveIn A; const double V = W->DrivingSpeed(); A.Throttle = V > 0.15 ? -1 : V < -0.15 ? 1 : 0; return A; };
			UE_LOG(LogS47World, Display, TEXT("S47: test get out: braking at %.1f m/s, leg %s"), W->DrivingSpeed(), *W->Leg);
			S->Stage = 1; S->Since = S->T;
			return;
		}
		case 1: // stopped: out
		{
			if (!W->CanGetOut())
			{
				if (S->T - S->Since > 6 && FMath::Abs(W->DrivingSpeed()) < 0.6)
				{
					UE_LOG(LogS47World, Warning, TEXT("S47: test get out: FAILED, refused (busy %d, wants the key %d, chapter six's %d, trip %d)"), W->bBusy, W->Trouble.WantsKey(), W->OldControl.IsSet(), W->Trip.IsSet());
					S->Stage = 9;
				}
				return;
			}
			const FS47Truck* T = W->CabTruck();
			if (T) S->Truck = T->Position;
			const double H = T ? T->Rotation.Y : 0;
			const FString From = W->Leg;
			W->TestInput = nullptr;
			W->GetOutHere();
			UE_LOG(LogS47World, Display, TEXT("S47: test get out: out of the truck in leg %s, truck at %.2f %.2f %.2f heading %.2f"), *From, S->Truck.X, S->Truck.Y, S->Truck.Z, H);
			S->Stage = 2; S->Since = S->T;
			return;
		}
		case 2: // put down: where, on what, and what is walked round them
		{
			if (S->T - S->Since < 1.0 || W->bBusy || (W->M->Story && W->M->Story->IsCinematic())) return;
			auto Round = [&](double R) { int32 N = 0; for (int32 k = 0; k < 16; ++k) { const double A = k * UE_DOUBLE_PI / 8; N += P->Walkable(S->Truck.X + FMath::Sin(A) * R, S->Truck.Z + FMath::Cos(A) * R) ? 1 : 0; } return N; };
			const double Floor = P->Floor ? P->Floor(P->Pos.X, P->Pos.Z) : P->FloorY;
			UE_LOG(LogS47World, Display, TEXT("S47: test get out: put at %s in %s: player %.2f %.2f, %.2f m from the truck's middle, floor %.3f (ground there %.3f, truck %.3f), walkable %s, ground round the truck %s; walkable round it of 16: %d at 3 m, %d at 10 m, %d at 28 m, %d at 33 m"),
				*W->TruckAt, *W->Area, P->Pos.X, P->Pos.Z, Dist(), P->FloorY, Floor, S->Truck.Y, P->Walkable(P->Pos.X, P->Pos.Z) ? TEXT("yes") : TEXT("NO"), P->Ground && P->GroundArea == W->Area ? TEXT("yes") : TEXT("no"), Round(3), Round(10), Round(28), Round(33));
			Face(true);
			if (S->Bearing < TNumericLimits<double>::Max()) P->Yaw = S->Bearing;
			P->TestMove = FVector2D(0, -1);
			P->bTestRun = S->Wander > 3;
			S->Stage = 3; S->Since = S->T;
			return;
		}
		case 3: // away from it (-S47Wander: that long, running, on a bearing), the way taken kept to come back by
		{
			if (P->TestMove) S->Crumbs.Add(FVector2D(P->Pos.X, P->Pos.Z));
			// the floor under the feet, and whether the area's ground meshes are under them (never the void)
			{
				FHitResult Hit;
				const FCollisionQueryParams Q(SCENE_QUERY_STAT(S47Wander), true);
				const bool bGround = W->M->Web && W->M->Web->GetWorld() && W->M->Web->GetWorld()->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(P->Pos.X, P->FloorY + 2, P->Pos.Z)), S47Three::ToUE(FVector(P->Pos.X, P->FloorY - 6, P->Pos.Z)), ECC_Visibility, Q);
				if (!bGround) ++S->Void;
				else S->Off = FMath::Max(S->Off, FMath::Abs(Hit.ImpactPoint.Z / 100.0 - P->FloorY));
				S->Far = FMath::Max(S->Far, Dist());
			}
			if (FMath::FloorToInt(S->T / 5) != FMath::FloorToInt((S->T - 0.25) / 5))
			{
				UE_LOG(LogS47World, Display, TEXT("S47: test get out: wandering, at %.1f %.1f, %.1f m from the truck, floor %.2f, %s"), P->Pos.X, P->Pos.Z, Dist(), P->FloorY, P->Walkable(P->Pos.X, P->Pos.Z) ? TEXT("walkable") : TEXT("NOT WALKABLE"));
			}
			if (S->T - S->Since < S->Wander) return;
			P->TestMove.Reset(); P->bTestRun = false;
			UE_LOG(LogS47World, Display, TEXT("S47: test get out: walked away to %.2f m from the truck (farthest %.1f m), at %.1f %.1f, floor %.3f; ground meshes under every step: %s (worst floor off the meshes %.2f m)"),
				Dist(), S->Far, P->Pos.X, P->Pos.Z, P->FloorY, S->Void ? TEXT("NO") : TEXT("yes"), S->Off);
			if (!S->Shot.IsEmpty()) FScreenshotRequest::RequestScreenshot(S->Shot, true, false);
			S->Stage = 30; S->Since = S->T;
			return;
		}
		case 30: // back the way they came, to the truck
		{
			if (S->T - S->Since < 1.0) return; // (the far picture first)
			while (S->Crumbs.Num() && FVector2D::Distance(S->Crumbs.Last(), FVector2D(P->Pos.X, P->Pos.Z)) < 0.8) S->Crumbs.Pop();
			if (S->Crumbs.Num() && Dist() > 3.5 && S->T - S->Since < S->Wander * 2 + 10)
			{
				const FVector2D C = S->Crumbs.Last();
				P->Yaw = FMath::Atan2(-(C.X - P->Pos.X), -(C.Y - P->Pos.Z)); P->Pitch = -0.06;
				P->TestMove = FVector2D(0, -1); P->bTestRun = S->Wander > 3;
				return;
			}
			P->TestMove.Reset(); P->bTestRun = false;
			Face(false);
			P->TestMove = FVector2D(0, -1);
			S->Stage = 4; S->Since = S->T;
			return;
		}
		case 4: // back to it, until the truck itself stops them (or they are by it)
		{
			const double D = Dist(), Was = S->Last;
			S->Last = D;
			Face(false);
			if (S->T - S->Since < 6.0 && D > 2.0 && (S->T - S->Since < 0.6 || Was - D > 0.04)) return;
			P->TestMove.Reset();
			S->Stage = 5; S->Since = S->T;
			return;
		}
		case 5: // in reach: get in again
		{
			if (S->T - S->Since < 0.5) return;
			S->Id = P->FocusedId();
			const FString Label = S->Id.IsEmpty() || !W->M->Inter ? FString() : W->M->Inter->LabelOf(S->Id);
			UE_LOG(LogS47World, Display, TEXT("S47: test get out: back by the truck, %.2f m from its middle, floor %.3f; looking at '%s' (%s)"), Dist(), P->FloorY, *S->Id, *Label);
			if (S->Id.IsEmpty() || !W->M->Inter) { UE_LOG(LogS47World, Warning, TEXT("S47: test get out: FAILED, the truck is not in reach")); S->Stage = 9; return; }
			W->M->Inter->UseId(S->Id);
			S->Stage = 6; S->Since = S->T;
			return;
		}
		case 6:
			if (W->bDriving) { UE_LOG(LogS47World, Display, TEXT("S47: test get out: back in, driving, leg %s"), *W->Leg); S->Stage = 9; return; }
			if (S->T - S->Since > 4) { UE_LOG(LogS47World, Warning, TEXT("S47: test get out: FAILED, not back in the truck")); S->Stage = 9; }
			return;
		default: return;
		}
	}, 0.25f, true);
}

void US47World::BeginDestroy()
{
	Engine.Reset();
	Legs.Reset();
	SaroTruckP.Reset(); TruckP.Reset(); ParkedP.Reset(); OldTruckP.Reset();
	Super::BeginDestroy();
}

void US47World::Hold(bool bOn) { if (M && M->Story) M->Story->SetCinematic(bOn); }
FString US47World::ServiceDescription(const FString& Place)const
{
 const FS47Truck* Truck=TruckOf(Place);
 return Truck&&Truck->TripoJeep()?FString(TEXT("The observatory's old white four-by-four. Open sides, worn seats, and the service keys where they always are.")):FString(EXAMINE_TRUCK);
}
void US47World::Fade(bool bOn) { if (M && M->UI) M->UI->Fade(bOn, TEXT("")); }
void US47World::Toast(const FString& Text, float Secs) { if (M && M->UI) M->UI->Toast(Text, Secs); }
bool US47World::FirstTime(const FString& Id)
{
	// core/hints.ts: said once (on a device there; once a run here, nothing is kept yet)
	if (Hints.Contains(Id)) return false;
	Hints.Add(Id);
	return true;
}

// ---------- the legs: each area's ground, its copy of the truck and its controller ----------

void US47World::EnsureLegs()
{
	if (bLegsMade || !M || !M->Web) return;
	bLegsMade = true;
	AS47Web* W = M->Web;
	const TSharedPtr<FJsonObject> D = W->DriveData();
	const TSharedPtr<FJsonObject> DLegs = JObj(D, TEXT("legs")), DTrucks = JObj(D, TEXT("trucks"));
	if (!D.IsValid()) UE_LOG(LogS47World, Warning, TEXT("S47: the web manifest has no drive data (export.js extras: drive): posts, poles and rocks do not stop the truck, and the cabs are unlit; re-run Tools/webexport/import.sh"));
	auto CabSet = [&](const TCHAR* Key) { return int32(S47J::Num(JObj(DTrucks, Key), TEXT("cab"), -1)); };
	// the copies of the truck, each lit by its area's floods
	SaroTruckP = MakeUnique<FS47Truck>(); SaroTruckP->Bind(M, TEXT("world.saroTruck"), CabSet(TEXT("saroTruck")), this);
	TruckP = MakeUnique<FS47Truck>(); TruckP->Bind(M, TEXT("world.legs.road.drive.truck"), CabSet(TEXT("truck")), this);
	ParkedP = MakeUnique<FS47Truck>(); ParkedP->Bind(M, TEXT("world.legs.station01.drive.truck"), CabSet(TEXT("parked")), this);
	OldTruckP = MakeUnique<FS47Truck>(); OldTruckP->Bind(M, TEXT("world.oldTruck"), CabSet(TEXT("oldTruck")), this);
	FS47TripoFleet::InstallWorld(W);
	for (FS47Truck* T : { SaroTruckP.Get(), TruckP.Get(), ParkedP.Get(), OldTruckP.Get() }) if (T->DashTarget()) Keep.Add(T->DashTarget());
	// initSaro: SARO's on its pad by the service yard (YARD.truck); ensureStation: the one the
	// player came in, parked outside the gate (Station01 anchors.truck)
	SaroTruckP->SetPose(FVector(8.9, 0, 8.0), FVector(0, UE_DOUBLE_PI, 0));
	ParkedP->SetPose(FVector(S47Geo::STATION_TRUCK.X + STATION_ORIGIN.X, 0, S47Geo::STATION_TRUCK.Z + STATION_ORIGIN.Z), FVector(0, S47Geo::STATION_TRUCK.Heading, 0));
	auto Boxes = [](const TArray<FS47Rect>& Rs, int32 Skip)
	{
		TArray<FS47Box2> Out;
		for (int32 i = 0; i < Rs.Num(); ++i) if (i != Skip) Out.Add({ Rs[i].MinX, Rs[i].MaxX, Rs[i].MinZ, Rs[i].MaxZ });
		return Out;
	};
	// the trucks' own colliders in the walk lists, and their handles (World.parkAt moves them)
	{
		const FS47Area YardCol = W->Rect(TEXT("yard.truckCol")), SiteCol = W->Rect(TEXT("world.site.truckCollider"));
		const TArray<FS47Rect>& Saro = W->CollidersMutable(TEXT("saro"));
		for (int32 i = 0; i < Saro.Num() && SaroCol < 0; ++i) if (Same(Saro[i], YardCol)) SaroCol = i;
		const TArray<FS47Rect>& St = W->CollidersMutable(TEXT("station01"));
		for (int32 i = 0; i < St.Num() && StationCol < 0; ++i) if (Same(St[i], SiteCol)) StationCol = i;
		// (the diner's collider round its parked truck: moved out of the way while the truck is not on the lot)
		const FVector O = DINER_ORIGIN();
		const TArray<FS47Rect>& Di = W->CollidersMutable(TEXT("diner"));
		for (int32 i = 0; i < Di.Num() && DinerCol < 0; ++i) if (Di[i].MinX > 1e8 || (FMath::Abs(Di[i].MinX - (O.X + 7.85)) < 0.01 && FMath::Abs(Di[i].MinZ - (O.Z + 3.2)) < 0.01)) DinerCol = i;
		SaroProxy = W->Obj(TEXT("yard.objs.truck"));
		StationProxy = W->Obj(TEXT("world.site.proxies.truckSpot"));
		DinerProxy = W->Obj(TEXT("world.dinerTruckProxy")); // (an export from before 22 October has none)
		// (the old road's truck, where the player has got out of it on the old road: out of the way until then)
		FS47Rect Old; Old.Id = TEXT("oldTruck"); Old.MinX = Old.MaxX = Old.MinZ = Old.MaxZ = 1e9;
		OldCol = W->CollidersMutable(TEXT("roswell")).Add(Old);
	}
	auto Head = [&](IS47DriveArea& A, const TCHAR* Id, const TCHAR* FallbackSet, const TArray<int32>& FallbackSlots)
	{
		const TSharedPtr<FJsonObject> H = JObj(JObj(DLegs, Id), TEXT("head"));
		IS47DriveArea::FHeadlights L;
		if (H.IsValid())
		{
			L.Set = int32(S47J::Num(H, TEXT("set"), -1));
			for (double V : S47J::Nums(H, TEXT("slots"))) L.Slots.Add(int32(V));
		}
		else if (FallbackSet) { L.Set = W->FloodSet(FallbackSet); L.Slots = FallbackSlots; }
		if (L.Set >= 0 && L.Slots.Num()) A.Headlights = L;
	};
	auto Fill = [&](IS47DriveArea& A, const TCHAR* Id, TFunction<void()> Fallback)
	{
		const TSharedPtr<FJsonObject> L = JObj(DLegs, Id);
		if (L.IsValid()) A.Obstacles = ObstaclesOf(L);
		else if (Fallback) Fallback();
	};
	auto Thud = [this](double Speed)
	{
		// d.thud: audio.play('thudSoft', { gain, rate: 0.8 })
		if (!M || !M->Audio) return;
		FS47Sound S; S.Gain = float(FMath::Min(1.0, Speed / 8)); S.Rate = 0.8f;
		M->Audio->Sfx(TEXT("thudSoft"), S); // the buffer's name, as the web's 'thudSoft' (critic round 5: the file's name played nothing)
	};
	// SARO's own ground (ensureSaroLeg): its colliders without the truck's own, and the posts of
	// the road's stretch (the export's list has both)
	{
		TUniquePtr<FArrivalSaroDrive> A = MakeUnique<FArrivalSaroDrive>(Boxes(W->CollidersMutable(TEXT("saro")), SaroCol), TArray<FS47Obstacle>(), W);
		A->Owner=M;
		A->County.Bind(W->GetWorld());
		for(const FS47Box2& C:Boxes(W->CollidersMutable(TEXT("saro")),SaroCol))
			if(C.MaxX>S47Legs::ARRAY_FIELD.MinX&&C.MinX<S47Legs::ARRAY_FIELD.MaxX&&C.MaxZ>S47Legs::ARRAY_FIELD.MinZ&&C.MinZ<S47Legs::ARRAY_FIELD.MaxZ)
				A->Obstacles.Add(FS47Obstacle::Box(C.MinX,C.MaxX,C.MinZ,C.MaxZ));
		TArray<FString> ArrivalChecks;
		A->bVisitorLot = W->AuditSaroArrival(ArrivalChecks);
		UE_LOG(LogS47World,Display,TEXT("S47: SARO visitor driving corridor ready=%d; original service corridors retained"),A->bVisitorLot);
		Fill(*A, TEXT("saro"), nullptr);
		// Fill replaces the provisional list. The export includes the S-02 and S-06
		// masts at their original positions. Binding already moved the walk aliases.
		for (int32 i = 0; i < 27; ++i)
		{
			const FString Path = FString::Printf(TEXT("s47.web.s%02d.delta"), i + 1);
			if (!W->HasPath(Path)) continue;
			const FVector Delta = W->Vec(Path);
			const FS47Area Mast = W->Rect(FString::Printf(TEXT("world.field.colliders[%d]"), i));
			const auto EnsureFoot = [&](const FS47Area& R)
			{
				if (!R.bValid || !(R.MinX < R.MaxX && R.MinZ < R.MaxZ)) return -1;
				const auto Matches = [&](const FS47Obstacle& O, double Dx, double Dz)
				{
					return !O.bCircle && FMath::IsNearlyEqual(O.MinX + Dx, R.MinX, 1.e-6) && FMath::IsNearlyEqual(O.MaxX + Dx, R.MaxX, 1.e-6)
						&& FMath::IsNearlyEqual(O.MinZ + Dz, R.MinZ, 1.e-6) && FMath::IsNearlyEqual(O.MaxZ + Dz, R.MaxZ, 1.e-6);
				};
				int32 Count = 0;
				const FS47Obstacle Bound = FS47Obstacle::Box(R.MinX, R.MaxX, R.MinZ, R.MaxZ);
				for (FS47Obstacle& O : A->Obstacles)
				{
					if (Matches(O, 0., 0.)) ++Count;
					else if (Matches(O, Delta.X, Delta.Z))
					{
						O = Bound;
						++Count;
					}
				}
				if (!Count) A->Obstacles.Add(Bound);
				return Count;
			};
			// Only S-03 has a movable cabinet. All other cabinets stay on their service pads.
			const int32 HadMast = EnsureFoot(Mast);
			if (i != 2)
			{
				if (HadMast < 0 || HadMast > 1)
					UE_LOG(LogS47World, Error, TEXT("S47 invalid S-%02d driving footprints mast=%d"), i + 1, HadMast);
				continue;
			}
			const FS47Area Cabinet = W->Rect(TEXT("world.field.colliders[45]"));
			const int32 HadCabinet = EnsureFoot(Cabinet);
			if (HadMast < 0 || HadCabinet < 0 || HadMast > 1 || HadCabinet > 1)
				UE_LOG(LogS47World, Error, TEXT("S47 invalid S-03 driving footprints mast=%d cabinet=%d"), HadMast, HadCabinet);
#if !UE_BUILD_SHIPPING
			UE_LOG(LogS47World, Display, TEXT("S47 mounted drive existing=%d,%d mast=%.5f,%.5f,%.5f,%.5f cabinet=%.5f,%.5f,%.5f,%.5f"),
				HadMast, HadCabinet, Mast.MinX, Mast.MaxX, Mast.MinZ, Mast.MaxZ, Cabinet.MinX, Cabinet.MaxX, Cabinet.MinZ, Cabinet.MaxZ);
#endif
		}
		if (!A->County.Scene.IsValid()) A->Obstacles.Add(ClosedRanchGate(FVector(-S47Geo::SARO_IN_ROAD.X, 0, -S47Geo::SARO_IN_ROAD.Z)));
		if (S47CountyMap::IsCountyE(W->GetWorld()))
		{
			A->Obstacles.RemoveAll([](const FS47Obstacle& O)
			{
				return !O.bCircle ? (O.MinZ > 45.) : (O.Z > 45.);
			});
		}
		Head(*A, TEXT("saro"), nullptr, {});
		FLegRec& L = Legs.Add(TEXT("saro"));
		L.Truck = SaroTruckP.Get();
		L.Drive = MakeUnique<FS47DriveController>(L.Truck, A.Get());
		L.Drive->OnBump = Thud;
		L.Area = MoveTemp(A);
	}
	// the road (ensureRoad): the highway and the survey track, the diner's lot and the town on it
	{
		TUniquePtr<FS47RoadArea> A = MakeUnique<FS47RoadArea>(ROAD_ORIGIN);
		A->ClosedGroup = W->Obj(TEXT("world.legs.road.area.closed.group"));
		Fill(*A, TEXT("road"), [&]
		{
			// (an older export: the boxes it named, the diner's walls and the town's)
			for (const FString& P : W->PathsUnder(TEXT("world.legs.road.area.obstacles[")))
			{
				const FS47Area R = W->Rect(P);
				if (R.bValid) A->Obstacles.Add(FS47Obstacle::Box(R.MinX, R.MaxX, R.MinZ, R.MaxZ));
			}
		});
		A->Obstacles.Add(ClosedRanchGate(ROAD_ORIGIN));
		Head(*A, TEXT("road"), TEXT("road"), { 0, 1, 2 });
		// the diner's lot is gravel, its top at the diner's height (ensureDiner: road.addPlace)
		const FVector O = DINER_ORIGIN();
		A->Lots.Add({ { O.X + 3.6, O.X + 16, O.Z - 16, O.Z + 16 }, [] { FS47Surface S; S.Kind = ES47SurfaceKind::Gravel; S.Grip = 0.75; S.Top = 20; S.Rough = 0.4; return S; }(), O.Y });
		DinerPark = { O.X + 5, O.X + 14, O.Z - 4, O.Z + 14 };
		A->OnCattleGuard = [this](double Speed) { if (Engine) Engine->Rattle(Speed); };
		Road = A.Get();
		FLegRec& L = Legs.Add(TEXT("road"));
		L.Truck = TruckP.Get();
		L.Drive = MakeUnique<FS47DriveController>(L.Truck, A.Get());
		L.Drive->OnBump = Thud;
		L.Area = MoveTemp(A);
	}
	// STATION 01 (ensureStation): the last of the track and the pad
	{
		TUniquePtr<FS47StationDrive> A = MakeUnique<FS47StationDrive>(Boxes(W->CollidersMutable(TEXT("station01")), StationCol), TArray<FS47Obstacle>());
		Fill(*A, TEXT("station01"), nullptr);
		Head(*A, TEXT("station01"), nullptr, {});
		FLegRec& L = Legs.Add(TEXT("station01"));
		L.Truck = ParkedP.Get();
		L.Drive = MakeUnique<FS47DriveController>(L.Truck, A.Get());
		L.Drive->OnBump = Thud;
		L.Area = MoveTemp(A);
	}
	// the old road at dawn (ensureOldRoad), with the diner's walls and lot
	{
		TUniquePtr<FS47OldRoad> A = MakeUnique<FS47OldRoad>(ROAD_ORIGIN);
		Fill(*A, TEXT("roswell"), [&]
		{
			for (const FString& P : W->PathsUnder(TEXT("world.oldRoad.obstacles[")))
			{
				const FS47Area R = W->Rect(P);
				if (R.bValid) A->Obstacles.Add(FS47Obstacle::Box(R.MinX, R.MaxX, R.MinZ, R.MaxZ));
			}
		});
		Head(*A, TEXT("roswell"), TEXT("oldroad"), FS47OldRoad::OLD_HEADLIGHTS());
		const FVector O = DINER_ORIGIN();
		A->AddPlace({}, { O.X + 3.6, O.X + 16, O.Z - 16, O.Z + 16 }, O.Y);
		FLegRec& L = Legs.Add(TEXT("roswell"));
		L.Truck = OldTruckP.Get();
		L.Drive = MakeUnique<FS47DriveController>(L.Truck, A.Get());
		L.Drive->OnBump = Thud;
		L.Area = MoveTemp(A);
	}
	// Imported drive lists predate the actual replacement footprints. Add only
	// these explicitly owned static vehicles after those lists are loaded.
	for(auto& Pair:Legs)
	{
		const TCHAR* Walk=Pair.Key==TEXT("saro")?TEXT("saro"):TEXT("road");
		if(Pair.Key!=TEXT("saro")&&Pair.Key!=TEXT("road")&&Pair.Key!=TEXT("roswell"))continue;
		bool Tractor=false;
		for(const auto& R:W->CollidersMutable(Walk))if(R.bEnabled&&R.Id.StartsWith(TEXT("tripo:")))
		{
			Tractor|=R.Id==TEXT("tripo:mesa-tractor");
			const bool Already=Pair.Value.Area->Obstacles.ContainsByPredicate([&](const FS47Obstacle& O){return !O.bCircle&&FMath::IsNearlyEqual(O.MinX,R.MinX,.001)&&FMath::IsNearlyEqual(O.MaxX,R.MaxX,.001)&&FMath::IsNearlyEqual(O.MinZ,R.MinZ,.001)&&FMath::IsNearlyEqual(O.MaxZ,R.MaxZ,.001);});
			if(!Already)Pair.Value.Area->Obstacles.Add(FS47Obstacle::Box(R.MinX,R.MaxX,R.MinZ,R.MaxZ));
		}
		if(Tractor)Pair.Value.Area->Obstacles.RemoveAll([](const FS47Obstacle& O){return !O.bCircle&&FMath::IsNearlyEqual(O.MinX,7983.65,.001)&&FMath::IsNearlyEqual(O.MaxX,7994.8,.001)&&FMath::IsNearlyEqual(O.MinZ,1984.4,.001)&&FMath::IsNearlyEqual(O.MaxZ,1987.2,.001);});
	}
	UE_LOG(LogS47World, Display, TEXT("S47: drive legs: saro %d, road %d, station01 %d, roswell %d obstacles%s"),
		Legs[TEXT("saro")].Area->Obstacles.Num(), Legs[TEXT("road")].Area->Obstacles.Num(), Legs[TEXT("station01")].Area->Obstacles.Num(), Legs[TEXT("roswell")].Area->Obstacles.Num(),
		D.IsValid() ? TEXT("") : TEXT(" (no drive data in the export)"));
	for (const TCHAR* P : TRUCKS) ParkAt(P);
	// WORLD-01: the apron over the trench round the road's piece at STATION 01, before anything stands or drives there
	S47StationSeam::Ensure(W);
}

FS47Truck* US47World::TruckOf(const FString& Id) const
{
	if (Id == TEXT("saro") || Id == TEXT("motel")) return SaroTruckP.Get();
	if (Id == TEXT("station01")) return ParkedP.Get();
	if (Id == TEXT("diner")) return TruckP.Get();
	return nullptr;
}

FS47OldRoad* US47World::OldRoad() const { const FLegRec* L = Legs.Find(TEXT("roswell")); return L ? static_cast<FS47OldRoad*>(L->Area.Get()) : nullptr; }

FS47Truck* US47World::CabTruck() const
{
	const FLegRec* L = bDriving && !Leg.IsEmpty() ? Legs.Find(Leg) : nullptr;
	return L ? L->Truck : nullptr;
}

FS47DriveController* US47World::CabDrive() const
{
	const FLegRec* L = bDriving && !Leg.IsEmpty() ? Legs.Find(Leg) : nullptr;
	return L ? L->Drive.Get() : nullptr;
}

// ---------- areas ----------

void US47World::Enter(const FString& NewArea)
{
	// World.enter: the area shown, the others hidden, the player's zones (AS47Web keeps them by
	// area), the fog; the far plane needs nothing here (Unreal has no far plane to move)
	Area = NewArea;
	if (M && M->Web)
	{
		M->Web->Enter(NewArea);
		if (M->EastWing) M->EastWing->SyncGrimeVisibility();
		M->Web->SetFogDensity(NewArea == TEXT("roswell") ? FOG_OLDROAD : FOG);
	}
	// a truck shows where it stands, or where it is being driven (AS47Web shows every truck with
	// its area; World.enter's rules after it)
	EnsureLegs();
	// BLOCKERS-20261109: in Freeform the three thin walls the web export closes Caliche's ends with (roadProps.ts fences(): west of
	// the town at TOWN.z1 and at DINER.z + 45, east of it at the old road's south edge) are taken out of the road's drive. Nothing
	// is drawn along them (F10 "Looks (M6)": road#18, road#19, road#10, 29-94 % of the edge bare); the drawn fences and the town's
	// own walls still hold the truck. Story keeps them: there the fences keep the truck on the highway until chapter six.
	if (bLegsMade && M && M->IsFreeform())
		if (IS47DriveArea* RoadLeg = LegArea(TEXT("road")))
		{
			static const FS47Box2 TownEnds[] = { { 7958, 7979, 2299.85, 2300.15 }, { 7958, 7979, 2044.8, 2045.1 }, { 8029.85, 8048, 2017.8, 2018.1 } };
			// FARM-GATE-20261109: parked far off in its own slot, not removed: the farm, the east wing, the town's car and the UFO hold
			// slots in this list by index, and a removal shifted them (the closed ranch gate stayed live in the open gate).
			int32 Out = 0;
			for (FS47Obstacle& O : RoadLeg->Obstacles)
			{
				if (O.bCircle) continue;
				for (const FS47Box2& B : TownEnds)
					if (FMath::Abs(O.MinX - B.MinX) < .01 && FMath::Abs(O.MaxX - B.MaxX) < .01 && FMath::Abs(O.MinZ - B.MinZ) < .01 && FMath::Abs(O.MaxZ - B.MaxZ) < .01) { O = FS47Obstacle::Box(1e9, 1e9, 1e9, 1e9); ++Out; break; }
			}
			if (Out) UE_LOG(LogS47World, Display, TEXT("S47: Freeform: %d invisible walls at Caliche's ends taken out of the road's drive (BLOCKERS-20261109)"), Out);
		}
	if (bLegsMade)
	{
		for (FS47Truck* T : {SaroTruckP.Get(), TruckP.Get(), ParkedP.Get()}) if (T) T->SetPersonalVehicle(bCommuteVehicle);
		ShowTrucks();
	}
	if (OnEnter) OnEnter(NewArea);
	// on foot on the old road (out of the truck anywhere, Tom 22 October 2026): its ground's height,
	// as the truck has it (the web version is never on foot there)
	if (NewArea == TEXT("roswell") && M && M->Player)
	{
		TWeakObjectPtr<US47World> Self = this;
		M->Player->Floor = [Self](double X, double Z) { const FS47OldRoad* R = Self.IsValid() ? Self->OldRoad() : nullptr; return R ? R->Height(X, Z) : 0.0; };
	}
}

double US47World::SkyYaw() const { return Area == TEXT("station01") ? S47Geo::STATION_TURN() : 0; }

void US47World::SetStoryPlaces(bool bStationOpen, bool bOldRoadOpen)
{
	// (the walk gap at STATION 01 is the station's: Station01.setWalkGate, with the station's port)
	(void)bStationOpen;
	EnsureLegs();
	if (Road) Road->SetRoadClosed(!bOldRoadOpen);
}

void US47World::Place(double X, double Z, double Yaw)
{
	if (M && M->Player) M->Player->Place(X, Z, Yaw);
}

void US47World::PlaceAnchor(const FString& Path)
{
	const FS47Pose P = M && M->Web ? M->Web->Pose(Path) : FS47Pose();
	if (P.bValid) Place(P.X, P.Z, P.Yaw);
	else UE_LOG(LogS47World, Warning, TEXT("S47: no anchor %s"), *Path);
}

void US47World::PlaceAtDiner(const FString& At) { PlaceAnchor(TEXT("world.diner.anchors.") + At); }

void US47World::GoRoom6()
{
	// World.goRoom6: through the door of room 6 (a short fade)
	if (bBusy || !M || !M->Story) return;
	bBusy = true;
	Hold(true);
	Fade(true);
	M->Story->After(0.5, [this]
	{
		Enter(TEXT("room6"));
		PlaceAnchor(TEXT("world.room6.anchors.arrive"));
		bBusy = false;
		if (OnEnterRoom6) OnEnterRoom6();
		Hold(false);
		Fade(false);
	});
}

void US47World::LeaveRoom6()
{
	// World.leaveRoom6: out onto the motel's front, back in SARO's scene
	if (bBusy || !M || !M->Story) return;
	Hold(true);
	Fade(true);
	M->Story->After(0.6, [this]
	{
		Enter(TEXT("saro"));
		const FString Path = M->Web->Pose(TEXT("world.court.anchors.fromRoom6")).bValid ? TEXT("world.court.anchors.fromRoom6") : TEXT("world.motel.anchors.fromRoom6");
		PlaceAnchor(Path);
		if (OnLeaveRoom6) OnLeaveRoom6();
		Hold(false);
		Fade(false);
	});
}

void US47World::LeaveRoom6To(double X, double Z, double Yaw)
{
	// ROOM6-FREEFORM-20261122: as LeaveRoom6, to a place of the caller's on SARO's ground (room 6's bathroom window: the back road)
	if (bBusy || !M || !M->Story || !FMath::IsFinite(X) || !FMath::IsFinite(Z) || !FMath::IsFinite(Yaw)) return;
	Hold(true);
	Fade(true);
	M->Story->After(0.6, [this, X, Z, Yaw]
	{
		Enter(TEXT("saro"));
		Place(X, Z, Yaw);
		if (OnLeaveRoom6) OnLeaveRoom6();
		Hold(false);
		Fade(false);
	});
}

// ---------- the drives ----------

void US47World::DriveOut(bool bOnTheRoad)
{
	EnsureLegs();
	FS47TripOpts O;
	if (bOnTheRoad && Road) { O.AtPos = Road->Start.Pos; O.AtHeading = Road->Start.Heading; }
	O.Hint = TEXT("Leave the truck on the gravel outside the gate: stop there.");
	O.OnArrive = [this] { if (OnArriveStation) OnArriveStation(); };
	StartTrip(bOnTheRoad ? FString(TEXT("road")) : TruckAt.IsEmpty() ? FString(TEXT("saro")) : TruckAt, TEXT("station01"), O);
}

void US47World::Roam(const FString& From)
{
	FS47TripOpts O;
	O.Legs = { TEXT("saro"), TEXT("road"), TEXT("station01") };
	O.Places = { TEXT("diner") };
	O.OnStart = [this]
	{
		// the controls the first time on this device, where the truck can be left the first drive of one's own
		TArray<FString> Say;
		if (FirstTime(TEXT("drive"))) Say.Add(FString::Printf(TEXT("%s, %s, %s and %s: drive. %s: radio. Stop and press %s to get out."), *S47Keys::Said(TEXT("forward")), *S47Keys::Said(TEXT("back")), *S47Keys::Said(TEXT("left")), *S47Keys::Said(TEXT("right")), *S47Keys::Said(TEXT("radio")), *S47Keys::Said(TEXT("use"))));
		const bool bFreeform = M && M->IsFreeform();
		// TRUCK-HINT-20261109: not every time in. The first time, and then once for each situation it is about that has come up since
		// the last time in (the tank empty, a parcel on the rack, a fault waiting for a relay); otherwise it is in NOW/TONIGHT.
		bool bTruckHint = false;
		if (bFreeform)
		{
			TArray<FString> Now;
			if (const FS47FreeformWorld* Fw = M->Freeform ? M->Freeform->Field.Get() : nullptr)
			{
				if (!Fw->HasVehicleFuel()) Now.Add(TEXT("tank"));
				if (Fw->ParcelStage() == 3) Now.Add(TEXT("parcel"));
				if (Fw->HasArrayFault() && Fw->InventoryCount(TEXT("relay")) == 0) Now.Add(TEXT("part:") + Fw->ServiceDishId());
			}
			S47TruckHint::FState Hint{ bTruckHintSaid, TruckHintFor };
			bTruckHint = S47TruckHint::Due(Hint, Now);
			bTruckHintSaid = Hint.bIntro; TruckHintFor = MoveTemp(Hint.Shown);
		}
		if (bTruckHint)
		{
			Say.Add(TEXT("MESA SERVICE & CALICHE: follow the highway south then west across the ravine to MESA Gas Station, then east past 1420 AM and south into Caliche. GARAGE RECEIVING: unload at the labeled table in the SARO garage, east wing."));
		}
		else if (!bFreeform && FirstTime(TEXT("roam"))) Say.Add(TEXT("On the highway, stop at the motel or the diner."));
		if (Say.Num()) Toast(FString::Join(Say, TEXT(" ")), bTruckHint ? 12.f : 5.5f);
	};
	StartTrip(From, FString(), O);
}

void US47World::DriveToDiner(TFunction<void()> OnArrive)
{
	FS47TripOpts O;
	O.PerMetre = 0.19;
	O.OnArrive = MoveTemp(OnArrive);
	O.Hint = TEXT("Mesa Diner is the lit sign on the right. Leave the truck on its lot: stop there.");
	StartTrip(TruckAt.IsEmpty() ? FString(TEXT("saro")) : TruckAt, TEXT("diner"), O);
}

void US47World::DriveToMotel(TFunction<void()> OnArrive)
{
	FS47TripOpts O;
	O.OnArrive = MoveTemp(OnArrive);
	O.Hint = TEXT("Sierra Motor Court is the lit sign on the right. Leave the truck on its lot by the office: stop there.");
	StartTrip(TruckAt.IsEmpty() ? FString(TEXT("saro")) : TruckAt, TEXT("motel"), O);
}

void US47World::DriveBack()
{
	FS47TripOpts O;
	O.Hint = bCommuteVehicle ? TEXT("Park anywhere in the visitor parking area left of the SARO sign. Come to a full stop, then use the entrance by the ramp.") : TEXT("The truck goes back on its pad by the service yard: up the ramp, and stop there.");
	O.OnArrive = [this]
	{
		if (OnArriveSaro) OnArriveSaro();
		// (left on SARO's ground somewhere else, out among the masts say, it is back at SARO but not on its pad)
		// Evening's OnParked starts 18:00 after this callback. Its own arrival card
		// replaces the service return message, which would otherwise quote 17:20.
		if (!bCommuteVehicle && InBox(ParkBox(TEXT("saro")), SaroTruckP->Position) && M && M->Story) Toast(FString::Printf(TEXT("%s. The truck is back on its pad."), *M->Story->ClockText(false)), 3.f);
	};
	StartTrip(TruckAt.IsEmpty() ? FString(TEXT("station01")) : TruckAt, TEXT("saro"), O);
}

void US47World::DriveOldRoad(TFunction<void()> Ready)
{
	EnsureLegs();
	// (a chapter started from the menu has the truck somewhere else, and the player may have left
	// it on the highway or in Caliche's street: the old road goes out from the lot)
	if (TruckAt != TEXT("diner") || !InBox(DinerPark, TruckP->Position)) PlaceTruck(TEXT("diner"));
	FS47TripOpts O;
	O.Leg = TEXT("roswell");
	O.OnStart = [this, Ready]
	{
		if (FS47OldRoad* R = OldRoad()) R->bHitBack = false;
		OldControl.Reset();
		if (Ready) Ready();
		if (FirstTime(TEXT("drive"))) Toast(FString::Printf(TEXT("%s and %s: throttle and brake (%s at a stop: reverse). %s and %s: steer."), *S47Keys::Said(TEXT("forward")), *S47Keys::Said(TEXT("back")), *S47Keys::Said(TEXT("back")), *S47Keys::Said(TEXT("left")), *S47Keys::Said(TEXT("right"))), 4.5f);
	};
	StartTrip(TEXT("diner"), TEXT("roswell"), O);
}

// ---------- trips ----------

void US47World::ParkAt(FString Id)
{
	// The parked truck's collider and its handle for "use" go where the truck stands, or out of
	// the way while it is gone. (At the motel it is SARO's truck, collider and handle; on the old road
	// its truck's collider only: the truck itself is what is used there.)
	if (Id == TEXT("motel")) Id = TEXT("saro");
	FS47Truck* T = TruckAtPlace(Id);
	if (!T || !M || !M->Web) return;
	const bool bHere = TruckAt == Id || (Id == TEXT("saro") && TruckAt == TEXT("motel"));
	const double H = T->Rotation.Y, C = FMath::Abs(FMath::Cos(H)), Sn = FMath::Abs(FMath::Sin(H));
	const double Hx = T->HalfWidth() * C + T->HalfLength() * Sn, Hz = T->HalfWidth() * Sn + T->HalfLength() * C;
	const FVector& G = T->Position;
	auto Put = [&](const TCHAR* WalkArea, int32 Index)
	{
		TArray<FS47Rect>& Cols = M->Web->CollidersMutable(WalkArea);
		if (!Cols.IsValidIndex(Index)) return;
		FS47Rect& R = Cols[Index];
		if (bHere) { R.MinX = G.X - Hx; R.MaxX = G.X + Hx; R.MinZ = G.Z - Hz; R.MaxZ = G.Z + Hz; }
		else { R.MinX = R.MaxX = R.MinZ = R.MaxZ = 1e9; }
		R.Id = TEXT("truck"); // (the walker keeps to the truck itself, AS47Walker::TruckBox)
	};
	// the walker: the truck as it is turned, in its area (its box above is far bigger at an angle)
	if (M->Player)
	{
		const FString A = AreaOf(Id);
		if (bHere) { AS47Walker::FTruckBox B; B.Area = A; B.X = G.X; B.Z = G.Z; B.Heading = H; B.HalfW=T->HalfWidth(); B.HalfL=T->HalfLength(); M->Player->TruckBox = B; }
		else if (M->Player->TruckBox && M->Player->TruckBox->Area == A) M->Player->TruckBox.Reset();
	}
	if (Id == TEXT("saro")) Put(TEXT("saro"), SaroCol);
	else if (Id == TEXT("station01")) Put(TEXT("station01"), StationCol);
	// (the diner's walls are walked in the diner's area and in the road's, World.roadWalk: the same list there)
	else if (Id == TEXT("diner")) { Put(TEXT("diner"), DinerCol); Put(TEXT("road"), DinerCol); }
	else if (Id == TEXT("roswell")) Put(TEXT("roswell"), OldCol);
	FS47Obj Proxy = Id == TEXT("saro") ? SaroProxy : Id == TEXT("station01") ? StationProxy : Id == TEXT("diner") ? DinerProxy : FS47Obj();
	if (Proxy.IsValid())
	{
		const FS47Obj Up = Proxy.Parent();
		const FVector At = Up.IsValid() ? Up.WorldToLocal(G) : G;
		Proxy.SetPosition(FVector(At.X, bHere && !bPersonalTransport ? At.Y + 0.95 : -500, At.Z));   // the diner's lot is 4 m up
		Proxy.SetRotation(FVector(0, H, 0));
	}
}

void US47World::StartTrip(const FString& From, const FString& To, const FS47TripOpts& O)
{
	if (bBusy || bDriving || !M || !M->Story) return;
	if (M->IsFreeform()&&M->Freeform&&M->Freeform->Field&&M->Freeform->Field->ParcelStage()==2)
	{Toast(TEXT("Hold the parcel and use the parked truck to load it before driving."),6);return;}
	// SAVE-SARO-20261108: setting off from the station files the log first, while nothing is moving yet (S47SaroSave.h)
	if (M->IsFreeform() && M->Flow) M->Flow->DepartingByTruck();
	EnsureLegs();
	bBusy = true;
	Hold(true);
	Fade(true);
	UE_LOG(LogS47World, Display, TEXT("S47: trip %s -> %s"), *From, To.IsEmpty() ? TEXT("anywhere") : *To);
	// (the web version loads the ways and waits 0.4 s behind the black; everything is built here)
	M->Story->After(0.4, [this, From, To, O]
	{
		// a place can stand in another's area (the diner in the road's): the trip starts in that leg
		const FString Leg0 = O.Leg.IsEmpty() ? S47Legs::LegOf(From) : O.Leg;
		FLegRec* L = Legs.Find(Leg0);
		if (!L)
		{
			UE_LOG(LogS47World, Warning, TEXT("S47: no way from %s"), *From);
			Toast(TEXT("The way could not be loaded. Check your connection and try the truck again."), 5.f);
			bBusy = false; Hold(false); Fade(false);
			return;
		}
		FS47Truck* G = TruckOf(From) ? TruckOf(From) : L->Truck;
		// where every parked truck stands now, so a trip that is given up puts them back
		TrucksHome.Reset();
		for (const TCHAR* Id : TRUCKS) if (FS47Truck* T = TruckOf(Id)) TrucksHome.Add({ T, T->Position.X, T->Position.Y, T->Position.Z, T->Rotation.Y, T->Rotation.X, T->Rotation.Z });
		FTrip Tr;
		Tr.From = From; Tr.To = To; Tr.PerMetre = O.PerMetre; Tr.OnArrive = O.OnArrive; Tr.Home = TruckAt; Tr.Hint = O.Hint;
		Tr.bFree = O.bFree; Tr.StartPos = O.AtPos ? *O.AtPos : G->Position; Tr.N = ++TripNo;
		Trip = Tr;
		Leg = Leg0;
		if (!O.bFree) { TruckAt.Reset(); for (const TCHAR* Id : TRUCKS) ParkAt(Id); SetGround(FString()); }
		if (!O.bFree && !bCommuteVehicle && From == TEXT("saro")) OdoAtSaro = Odometer();
		L->Drive->Place(O.AtPos ? *O.AtPos : G->Position, O.AtPos ? O.AtHeading : G->Rotation.Y);
		L->Drive->LastStop.Reset(); // JOURNEY-FAIL-FAST-20261117: this trip's own knocks only
		// IGNITION-20261111: back in the truck that was left running (or another one: that one goes dark)
		if (bIdleOut) { if (IdleTruck && IdleTruck != L->Truck) IdleTruck->SetHeadlights(false); bIdleOut = false; IdleTruck = nullptr; if (Engine) Engine->Far(1); }
		L->Drive->bEngine = true;
		LightsOn(*L->Truck);
		Enter(AreaOf(Leg0));
		StartEngine();
		bDriving = true;
		// after a time away (story/abduction.ts) the engine has died where it stood: the key
		if (bKeyStall) { bKeyStall = false; FS47TroubleOpts K; K.bKey = true; Trouble.Start(ES47Trouble::Stall, K); }
		if (OnGetIn) OnGetIn();
		Auto = FAuto();
		if (O.OnStart) O.OnStart();
		else if (From == To && !O.Hint.IsEmpty()) Toast(O.Hint, 5.f);
		// how to drive, the first time on this device (the notebook's Controls tab has it after)
		else if (FirstTime(TEXT("drive"))) Toast(FString::Printf(TEXT("%s and %s: throttle and brake (%s at a stop: reverse). %s and %s: steer. %s: radio. Stopped, %s gets out."), *S47Keys::Said(TEXT("forward")), *S47Keys::Said(TEXT("back")), *S47Keys::Said(TEXT("back")), *S47Keys::Said(TEXT("left")), *S47Keys::Said(TEXT("right")), *S47Keys::Said(TEXT("radio")), *S47Keys::Said(TEXT("use"))), 5.f);
		bBusy = false; Hold(false); Fade(false);
		UE_LOG(LogS47World, Display, TEXT("S47: driving, leg %s, truck at %.1f %.1f"), *Leg, L->Drive->Pos.X, L->Drive->Pos.Z);
	});
}

void US47World::LightsOn(FS47Truck& T)
{
	T.SetDriving(true); T.SetHeadlights(true); T.SetLightLevel(1); T.SetHeadColor({}); T.SetDashLevel({});
}

// Every frame of a trip, after the truck has moved: on into the next area, or arrived.
void US47World::TripStep(double Dt)
{
	const FString Id = Leg;
	FLegRec* L = Legs.Find(Id);
	if (!L) return;
	FS47DriveController& D = *L->Drive;
	// (chapter six's old road is not a trip: there are no ways out of it)
	const TOptional<S47Legs::FExit> Ex = S47OpenLand::Live() ? S47OpenLand::Exit(Id, D.Pos.X, D.Pos.Z, D.Heading) : S47Legs::ExitFrom(Id, D.Pos.X, D.Pos.Z, D.Heading);
	if (Ex && Legs.Contains(Ex->To) && !(Id == TEXT("saro") && static_cast<FArrivalSaroDrive*>(L->Area.Get())->CountyActive()))
	{ Transfer(*Ex); return; }
	if (!Trip) return;
	FTrip& T = *Trip;
	// (a line in the log every five seconds of a trip, for the test runs)
	if (FMath::FloorToInt(T.Secs / 5) != FMath::FloorToInt((T.Secs + Dt) / 5))
	{
		UE_LOG(LogS47World, Display, TEXT("S47: trip %.0f s, leg %s, at %.1f %.1f, %.1f m/s"), T.Secs + Dt, *Id, D.Pos.X, D.Pos.Z, D.Speed);
	}
	T.Secs += Dt;
	T.Metres += FMath::Abs(D.Speed) * Dt;
	if (T.PerMetre && M && !M->IsFreeform() && M->Story) M->Story->SetClock(M->Story->Clock() + FMath::Abs(D.Speed) * Dt * T.PerMetre);
	const bool bHere = !T.To.IsEmpty() && S47Legs::LegOf(T.To) == Id;
	const TOptional<FS47Box2> P = !T.To.IsEmpty() ? ParkBox(T.To) : TOptional<FS47Box2>();
	// where to leave the truck, said once it is in sight
	if (!T.Hint.IsEmpty() && bHere && P && FMath::Sqrt(FMath::Square(D.Pos.X - (P->MinX + P->MaxX) / 2) + FMath::Square(D.Pos.Z - (P->MinZ + P->MaxZ) / 2)) < 110)
	{
		Toast(T.Hint, 5.f); T.Hint.Reset();
	}
	// the truck is left where it stops: on the trip's place, or (once it has been driven off the
	// one it stood on) on any place in this area; a free drive on none
	if (!T.bLeft && (Id != S47Legs::LegOf(T.From) || FMath::Sqrt(FMath::Square(D.Pos.X - T.StartPos.X) + FMath::Square(D.Pos.Z - T.StartPos.Z)) > 12)) T.bLeft = true;
	FString Stop;
	if (!T.bFree && FMath::Abs(D.Speed) < 0.35)
	{
		for (const TCHAR* Pl : PLACES)
		{
			if ((Pl == T.To || T.bLeft) && S47Legs::LegOf(Pl) == Id && (bCommuteVehicle && FString(Pl)==TEXT("saro") ? S47ArrivalArea::Fits(D.Pos,D.Heading) : InBox(ParkBox(Pl), D.Pos))) { Stop = Pl; break; }
		}
	}
	if (!Stop.IsEmpty())
	{
		T.Still += Dt;
		if (T.Still > 0.7) Park(Stop);
	}
	else T.Still = 0;
}

TOptional<FS47Box2> US47World::ParkBox(const FString& Place) const
{
	if (Place == TEXT("saro") && bCommuteVehicle) return FS47Box2{S47ArrivalArea::MinX,S47ArrivalArea::MaxX,S47ArrivalArea::MinZ,S47ArrivalArea::MaxZ};
 // Select a bounded parking region only around the actual vehicle. Normal arrivals
 // still target the original pad; parking at the wing requires its full footprint to fit.
 if(Place==TEXT("saro"))if(const FLegRec* Saro=Legs.Find(TEXT("saro")))
 {
  const auto* DriveArea=static_cast<const FArrivalSaroDrive*>(Saro->Area.Get());
  const FVector At=bDriving&&Leg==TEXT("saro")?Saro->Drive->Pos:Saro->Truck->Position;
  const double Heading=bDriving&&Leg==TEXT("saro")?Saro->Drive->Heading:Saro->Truck->Rotation.Y;
  const FS47Box2 Garage=FArrivalSaroDrive::GarageParking(Heading,Saro->Truck->HalfWidth(),Saro->Truck->HalfLength());
  if(DriveArea->GarageEnabled()&&Garage.Contains(At.X,At.Z))return Garage;
  const FS47Box2 Forecourt=FArrivalSaroDrive::ForecourtParking(Heading,Saro->Truck->HalfWidth(),Saro->Truck->HalfLength());
  if(DriveArea->ForecourtEnabled()&&Forecourt.Contains(At.X,At.Z))return Forecourt;
 }
	if (Place == TEXT("diner")) return bLegsMade ? TOptional<FS47Box2>(DinerPark) : TOptional<FS47Box2>();
	if (Place == TEXT("motel") && M && M->IsFreeform() && M->Web && S47CountyMap::IsCountyE(M->Web->GetWorld())) return {};
	if (Place == TEXT("motel")) { const FLegRec* L = Legs.Find(TEXT("saro")); return L ? TOptional<FS47Box2>(static_cast<const FS47SaroDrive*>(L->Area.Get())->MotelPark) : TOptional<FS47Box2>(); }
	const FLegRec* L = Legs.Find(Place);
	return L ? L->Area->Park : TOptional<FS47Box2>();
}

// Into the next area: its truck goes on from here, as fast and as turned as this one.
void US47World::Transfer(const S47Legs::FExit& Ex)
{
	FLegRec& From = Legs[Leg];
	FLegRec& To = Legs[Ex.To];
	Leg = Ex.To;
	To.Drive->Adopt(*From.Drive, Ex.X, Ex.Z, Ex.Heading);
	To.Drive->LastStop.Reset();
	To.Truck->CopyCab(*From.Truck);
	Trouble.HandOver(*From.Truck, *From.Drive);   // the copy left behind is itself again
	DashT = 0;   // the clock on its dash is set this frame
	LightsOn(*To.Truck);
	From.Truck->SetDriving(false);
	Enter(AreaOf(Ex.To));
	UE_LOG(LogS47World, Display, TEXT("S47: leg %s"), *Leg);
}

