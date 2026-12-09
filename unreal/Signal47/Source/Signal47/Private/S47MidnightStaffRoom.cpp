#include "S47MidnightStaffRoom.h"
#include "S47MidnightHide.h"
#include "S47MidnightCounter.h"
#include "S47MidnightLocals40.h" // D320: the self-test holds the eight
#include "S47MidnightDressing.h" // MODELS5: .Lockers and .TimeClock swap the room's cubes
#include "S47MidnightShift.h"
#include "S47Sneak.h"
#include "S47Story.h" // MODELS5 review: the shift's own clock on the staff room's clock
#include "S47MidnightStation.h"
#include "S47MidnightShift.h"
#include "S47CaseFieldTest.h"
#include "S47ThreatNavigation.h"
#include "S47Audio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Dom/JsonObject.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47StaffRoom, Log, All);

namespace S47MidnightStaffRoomLocal // (D320: named, not anonymous: in a unity blob its names and its using-directive stay here)
{
	TAutoConsoleVariable<int32> CVarLookStaffRoom(TEXT("s47.look.StaffRoom"), 1,
		TEXT("STAFF ROOM look, every mode (Freeform/SARO, Dead Air County, County Desk, Invasion, Night Shift): the parts room behind the service bay is the staff room and parts store divided by a row of lockers, with the time clock, the notices and a window to the rear yard (1). 0: today's parts room (the north rack and the CORE RETURNS cabinet) and the solid west wall, exactly. Read when the back rooms are built."));
	TAutoConsoleVariable<int32> CVarCalicheStaffRoom(TEXT("s47.caliche.StaffRoom"), 1,
		TEXT("STAFF ROOM gameplay (Night Shift, with s47.look.StaffRoom on): the shift starts and ends at the staff-room time clock and the end locker hides the clerk (1). 0: today's start on the timecard at the counter, exactly; the room is still there to look at and read."));

	using namespace S47MidnightStaffRoom;

	// The banned words for player text (BRIEF-LOOP.md), checked in lower case as parts of words ("afford" counts too).
	const TCHAR* const Banned[] = { TEXT("alien"), TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("grey"), TEXT("dale"), TEXT("jeep"),
		TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("cable"), TEXT("thermos") };

	// The stand in front of each thing and the thing (web metres; the Aim's Y is over the floor).
	struct FStaffMark { const TCHAR* Name; double SX, SZ; double AX, AY, AZ; };
	const FStaffMark StaffMarks[] = {
		// the time clock on the board's west face, the card racks either side; the clerk stands in front of it, facing east
		{ TEXT("StaffTimeClock"),   7968.55, 2081.45,  7969.21, 1.40, 2081.45 },
		{ TEXT("StaffCardRack"),    7968.55, 2081.45,  7969.27, 1.25, 2081.80 },
		{ TEXT("StaffBoard"),       7966.65, 2081.10,  7965.79, 1.50, 2081.10 },
		{ TEXT("StaffCalendar"),    7966.45, 2082.45,  7965.79, 1.55, 2082.45 },
		{ TEXT("StaffWindow"),      7966.30, 2084.15,  7965.70, 1.62, 2084.05 },
		{ TEXT("StaffFridge"),      7966.20, 2085.90,  7966.14, 1.30, 2086.52 },
		{ TEXT("StaffCoffee"),      7967.10, 2086.55,  7967.10, 1.05, 2087.55 },
		{ TEXT("StaffRadio"),       7967.95, 2086.55,  7967.95, 1.00, 2087.55 },
		{ TEXT("StaffLostFound"),   7968.55, 2086.55,  7968.60, 1.00, 2087.55 },
		{ TEXT("StaffTable"),       7967.20, 2084.40,  7967.20, .76, 2083.40 },
		{ TEXT("StaffKit"),         7966.25, 2079.15,  7966.25, 1.20, 2078.20 },
		{ TEXT("StaffLocker"),      7968.75, 2085.05,  7969.29, 1.20, 2085.05 },
		// inside the double locker: 0.10 m behind its front, clear of its back (0.29 m) and sides (0.43 m) for the clerk's 0.27 m
		{ TEXT("StaffLockerInside"),7969.40, 2085.05,  7968.75, 1.20, 2085.05 },
		{ TEXT("StaffReliefChair"), 7967.88, 2083.40,  7967.20, .76, 2083.40 },
		{ TEXT("StaffWindowChair"), 7966.42, 2083.30,  7965.76, 1.62, 2084.05 },
		{ TEXT("StaffLockers"),     7968.75, 2083.25,  7969.30, 0.00, 2081.90 },
		{ TEXT("StaffExitBay"),     7972.27, 2084.48,  7972.93, 2.30, 2084.48 },
		{ TEXT("StaffExitStair"),   7967.82, 2079.10,  7967.82, 2.54, 2078.11 },
		{ TEXT("StaffLamp"),        7967.20, 2083.40,  7967.20, 2.60, 2083.40 },
		{ TEXT("StaffWindowOutside"),7963.80, 2084.05, 7965.70, 1.62, 2084.05 },
		{ TEXT("PartsStore"),       7971.00, 2083.00,  7972.70, 1.20, 2081.30 },
	};

	const FStaffMark* FindMark(FName Key)
	{
		for (const FStaffMark& Mark : StaffMarks) if (Key == FName(Mark.Name)) return &Mark;
		return nullptr;
	}

	// The readable places (the back rooms' fixtures SpotBase + index). The end locker is the gameplay's (it hides; its note shows inside).
	struct FSpot { const TCHAR* Id; const TCHAR* Mark; const TCHAR* Prompt; };
	const FSpot Spots[] = {
		{ TEXT("board"),     TEXT("StaffBoard"),     TEXT("Read the staff notice board") },
		{ TEXT("calendar"),  TEXT("StaffCalendar"),  TEXT("Read the calendar") },
		{ TEXT("clock"),     TEXT("StaffTimeClock"), TEXT("Read the notes by the time clock") },
		{ TEXT("fridge"),    TEXT("StaffFridge"),    TEXT("Read the fridge door") },
		{ TEXT("coffee"),    TEXT("StaffCoffee"),    TEXT("Read the coffee fund") },
		{ TEXT("radio"),     TEXT("StaffRadio"),     TEXT("Read what is taped to the radio") },
		{ TEXT("table"),     TEXT("StaffTable"),     TEXT("Read the note under the ashtray") },
		{ TEXT("lostfound"), TEXT("StaffLostFound"), TEXT("Read the lost and found list") },
		{ TEXT("kit"),       TEXT("StaffKit"),       TEXT("Read the precautions shelf") },
		{ TEXT("window"),    TEXT("StaffWindow"),    TEXT("Look out of the window") },
	};
	constexpr int32 WindowSpot = 9;
	constexpr int32 ClockSpot = 2;

	// The room as built (one at a time: the back rooms of the mode being played) and the gameplay's per-step flags.
	// MODELS5: the modelled lockers and clock (each its own swap against the room's cubes, live with its switch)
	struct FModelState
	{
		TUniquePtr<S47MidnightDressing::FSwap> Lockers, Clock;
		TWeakObjectPtr<UStaticMeshComponent> HeroDoor, ClockBody, HandHour, HandMinute, Lever, Card, RackIn, RackOut;
		double ShownHours = -1.;
		double PunchAt = -1.; // FPlatformTime seconds of the punch's start (-1: none moving)
		bool bPunchToIn = false, bCardIn = false;
	};
	struct FRoomState
	{
		FHandles H;
		bool bReadingBlocked = false, bHandsBusy = false;
		int32 Reads = 0;
		FModelState Model;
		TArray<TWeakObjectPtr<USceneComponent>> ExitOld[2]; // MODELS5 review: the EXIT cubes and words (door 6, the stair head)
	};
	FRoomState RoomState;
	FS47MidnightStaffRoom* ActiveRoom = nullptr;

	bool OlderRoute()
	{
		const TCHAR* Line = FCommandLine::Get();
		if (FParse::Param(Line, TEXT("S47MidnightStaffRoomTest")) || FParse::Param(Line, TEXT("S47MidnightNightAllTest")) || FParse::Param(Line, TEXT("S47StaffRoom")))
			return false;
		const FString Text(Line);
		return Text.Contains(TEXT("-S47Midnight")) || Text.Contains(TEXT("-S47CountyPair")) || Text.Contains(TEXT("-S47WestWalkLog"));
	}

	int32 Words(const FString& Text)
	{
		TArray<FString> Parts;
		Text.ParseIntoArrayWS(Parts);
		return Parts.Num();
	}

	FS47MidnightStaffRoom::EHunter Busy(double& OutYaw, const FVector2D& From, const FVector2D& To)
	{
		OutYaw = FMath::RadiansToDegrees(FMath::Atan2(To.Y - From.Y, To.X - From.X));
		return FS47MidnightStaffRoom::EHunter::Busy;
	}

	// Which of the named things the eye looks at (horizontal facing within Reach, from the staff side), INDEX_NONE for none.
	int32 FacingOf(const FVector& EyeUE, const FVector& ForwardUE, TFunctionRef<bool(int32, FName&)> Candidate)
	{
		const FVector Eye = S47Three::ToThree(EyeUE);
		const FVector Look = S47Three::ToThree(EyeUE + ForwardUE * 100.) - Eye;
		const FVector2D Clerk(Eye.X, Eye.Z), Dir = FVector2D(Look.X, Look.Z).GetSafeNormal();
		if (!StaffSide(Clerk) || Eye.Y - Floor < .4 || Eye.Y - Floor > 2.4 || Dir.IsNearlyZero()) return INDEX_NONE;
		int32 Best = INDEX_NONE;
		double BestDot = FacingDot;
		FName Key;
		for (int32 I = 0; Candidate(I, Key); ++I)
		{
			FVector Stand, Aim;
			if (Key.IsNone() || !Anchor(Key, Stand, Aim)) continue;
			const FVector2D To = FVector2D(Aim.X, Aim.Z) - Clerk;
			if (To.Size() > Reach) continue;
			const double Dot = FVector2D::DotProduct(To.GetSafeNormal(), Dir);
			if (Dot > BestDot) { BestDot = Dot; Best = I; }
		}
		return Best;
	}

	bool Facing(const FVector& EyeUE, const FVector& ForwardUE, const TCHAR* Mark)
	{
		return FacingOf(EyeUE, ForwardUE, [Mark](int32 I, FName& Key) { Key = FName(Mark); return I == 0; }) == 0;
	}

	bool HasReading(int32 Spot)
	{
		return Spot == WindowSpot || !NotesAt(Spots[Spot].Id, Tonight()).IsEmpty();
	}

	// Where a figure outside is seen through the window from the table (and so from the window stand nearer it): the nearest of four
	// spots out from the wall where the line from a standing eye to a 1.55 m head passes 0.10 m over the sill and to its shoulders over it.
	constexpr double OutsideHead = 1.55;
	const double OutsideX[] = { 7963.80, 7963.00, 7962.20, 7961.40 };
	double PickWindowX(TFunctionRef<double(double)> GroundAt, double& OutHead, double& OutShoulder)
	{
		double X = OutsideX[UE_ARRAY_COUNT(OutsideX) - 1];
		for (double Candidate : OutsideX)
		{
			SightOverSill(7967.20, Candidate, GroundAt(Candidate), OutsideHead, OutHead, OutShoulder);
			if (OutHead >= .10 && OutShoulder >= 0.) return Candidate;
		}
		SightOverSill(7967.20, X, GroundAt(X), OutsideHead, OutHead, OutShoulder);
		return X;
	}

	void OpenNote(TWeakObjectPtr<US47Main> Weak, int32 Spot, int32 Index);

	void OpenSpotList(TWeakObjectPtr<US47Main> Weak, int32 Spot)
	{
		using namespace S47Kit;
		US47Main* M = Weak.Get();
		if (!M || !M->UI || Spot < 0 || Spot >= UE_ARRAY_COUNT(Spots)) return;
		const auto SpotNotes = NotesAt(Spots[Spot].Id, Tonight());
		if (Spot != WindowSpot && SpotNotes.Num() == 1) { OpenNote(Weak, Spot, 0); return; }
		TArray<FW> Rows;
		FString Title = Spot == 0 ? TEXT("STAFF ROOM  /  NOTICE BOARD") : TEXT("STAFF ROOM");
		if (Spot == WindowSpot)
		{
			Title = TEXT("STAFF ROOM  /  THE WINDOW");
			if (const FString* View = Data().Views.Find(Tonight().Night >= 7 ? TEXT("window_late") : TEXT("window"))) Rows.Add(Text(*View));
			UE_LOG(LogS47StaffRoom, Display, TEXT("S47 staff room: looked out of the window"));
		}
		for (int32 I = 0; I < SpotNotes.Num(); ++I)
			Rows.Add(Button(SpotNotes[I]->Title, [Weak, Spot, I] { OpenNote(Weak, Spot, I); }));
		Rows.Add(Button(TEXT("Step back"), [Weak] { if (Weak.IsValid() && Weak->UI) Weak->UI->Close(); }));
		if (M->UI->Modal()) M->UI->Close(true);
		M->UI->Open(Shell(M->UI.Get(), Title, Col(Rows, 6.f), 640));
		++RoomState.Reads;
	}

	void OpenNote(TWeakObjectPtr<US47Main> Weak, int32 Spot, int32 Index)
	{
		using namespace S47Kit;
		US47Main* M = Weak.Get();
		if (!M || !M->UI || Spot < 0 || Spot >= UE_ARRAY_COUNT(Spots)) return;
		const auto SpotNotes = NotesAt(Spots[Spot].Id, Tonight());
		if (!SpotNotes.IsValidIndex(Index)) return;
		const FNote& Note = *SpotNotes[Index];
		FString Page = Note.Body;
		for (const FString& Line : PencilFor(Note, Tonight())) Page += TEXT("\n\nIn pencil: ") + Line;
		TArray<FW> Rows = { Paper(Page) };
		if (SpotNotes.Num() > 1 || Spot == WindowSpot) Rows.Add(Button(TEXT("Back"), [Weak, Spot] { OpenSpotList(Weak, Spot); }));
		Rows.Add(Button(TEXT("Put it back"), [Weak] { if (Weak.IsValid() && Weak->UI) Weak->UI->Close(); }));
		if (M->UI->Modal()) M->UI->Close(true);
		M->UI->Open(Shell(M->UI.Get(), Note.Title, Col(Rows, 8.f), 640));
		UE_LOG(LogS47StaffRoom, Display, TEXT("S47 staff room: read %s night=%d"), *Note.Id, Tonight().Night);
		++RoomState.Reads;
	}
}
namespace S47MidnightStaffRoom { using namespace S47MidnightStaffRoomLocal; }

// ---------------------------------------------------------------- pure parts

bool S47MidnightStaffRoom::LookOn() { return CVarLookStaffRoom.GetValueOnGameThread() != 0; }

bool S47MidnightStaffRoom::On()
{
	if (!LookOn() || CVarCalicheStaffRoom.GetValueOnGameThread() == 0) return false;
	static const bool bOlder = OlderRoute();
	return !bOlder;
}

bool S47MidnightStaffRoom::InRoom(const FVector2D& P)
{
	return P.X > West && P.X < East && P.Y > South && P.Y < North;
}

bool S47MidnightStaffRoom::StaffSide(const FVector2D& P)
{
	return InRoom(P) && P.X < RowX0;
}

TArray<S47MidnightStaffRoom::FBlock> S47MidnightStaffRoom::Blocks()
{
	TArray<FBlock> Out = {
		{ RowX0, RowX1, BoardZ0, DoubleZ0, TEXT("lockers") },                    // the clock board and the six singles
		{ RowX1 - DoubleBack, RowX1, DoubleZ0, RowZ1, TEXT("locker-back") },      // the double: its back and two sides (the clerk fits inside)
		{ RowX0, RowX1 - DoubleBack, DoubleZ0, DoubleZ0 + DoubleSide, TEXT("locker-south") },
		{ RowX0, RowX1 - DoubleBack, RowZ1 - DoubleSide, RowZ1, TEXT("locker-north") },
		{ 7966.82, 7967.58, 2082.865, 2083.935, TEXT("table") },
		{ 7966.20, 7966.64, 2083.08, 2083.52, TEXT("chair-window") },             // turned to face the window
		{ 7967.66, 7968.10, 2083.18, 2083.62, TEXT("chair-relief") },             // the relief's chair, facing the table
		{ 7966.98, 7967.42, 2082.33, 2082.77, TEXT("chair-south") },
		{ 7966.60, 7968.80, 2087.30, North, TEXT("bench") },                      // coffee, radio, lost and found
		{ West, 7966.50, 2086.50, 2087.25, TEXT("fridge") },
		{ West, 7966.70, South, 2078.44, TEXT("kit") },                           // the precautions shelf in the south-west corner
	};
	if (OwnPartsStore)
	{
		Out.Add({ 7969.87, 7972.83, 2087.045, North, TEXT("parts-north") });      // the shortened parts rack
		Out.Add({ 7972.47, East, 2079.17, 2083.43, TEXT("parts-east") });         // the new rack south of door 6
	}
	Out.Add({ 7970.20, 7971.40, South, 2078.80, TEXT("core-returns") });         // the returns cage on the south wall (D320: always the room's)
	return Out;
}

TArray<FS47Rect> S47MidnightStaffRoom::Rects()
{
	TArray<FS47Rect> Out;
	for (const FBlock& B : Blocks())
	{
		FS47Rect R; R.MinX = B.X0; R.MaxX = B.X1; R.MinZ = B.Z0; R.MaxZ = B.Z1; R.Id = FString(TEXT("staff-")) + B.Id;
		Out.Add(R);
	}
	return Out;
}

TArray<S47MidnightStaffRoom::FBlock> S47MidnightStaffRoom::BlocksFor(bool bLockerModel)
{
	TArray<FBlock> Out = Blocks();
	if (!bLockerModel) return Out;
	// MODELS5: the modelled row stands where today's board, singles and double stand (BoardZ0..RowZ1, RowX0..RowX1): the board and the
	// nine fixed units one block, the hero unit hollow (its back and sides), so its inside stand is clear by HeroRadius
	Out.RemoveAll([](const FBlock& B) { const FString Id(B.Id); return Id == TEXT("lockers") || Id.StartsWith(TEXT("locker-")); });
	Out.Insert({ { RowX0, RowX1, BoardZ0, HeroZ0, TEXT("lockers-model") },
		{ RowX1 - HeroWall, RowX1, HeroZ0, RowZ1, TEXT("locker-hero-back") },
		{ RowX0, RowX1 - HeroWall, HeroZ0, HeroZ0 + HeroWall, TEXT("locker-hero-south") },
		{ RowX0, RowX1 - HeroWall, RowZ1 - HeroWall, RowZ1, TEXT("locker-hero-north") } }, 0);
	return Out;
}

TArray<FS47Rect> S47MidnightStaffRoom::RectsFor(bool bLockerModel)
{
	TArray<FS47Rect> Out;
	for (const FBlock& B : BlocksFor(bLockerModel))
	{
		FS47Rect R; R.MinX = B.X0; R.MaxX = B.X1; R.MinZ = B.Z0; R.MaxZ = B.Z1; R.Id = FString(TEXT("staff-")) + B.Id;
		Out.Add(R);
	}
	return Out;
}

bool S47MidnightStaffRoom::AnchorFor(FName Key, bool bLockerModel, bool bClockModel, FVector& Stand, FVector& Aim)
{
	const FStaffMark* Mark = FindMark(Key);
	if (!Mark) return false;
	Stand = FVector(Mark->SX, Floor, Mark->SZ);
	Aim = FVector(Mark->AX, Floor + Mark->AY, Mark->AZ);
	if (Key == FName(TEXT("StaffWindowOutside"))) Stand.Y = 0.; // (the yard's ground: the glimpse finds it)
	// MODELS5: the hero unit's front and inside, the modelled clock's dial and its OUT rack (the punch stand moves with the clock)
	if (bLockerModel && Key == FName(TEXT("StaffLocker"))) { Stand.Z = HeroZ; Aim.Z = HeroZ; }
	if (bLockerModel && Key == FName(TEXT("StaffLockerInside"))) { Stand.X = HeroInsideX; Stand.Z = HeroZ; Aim.Z = HeroZ; }
	if (bClockModel && Key == FName(TEXT("StaffTimeClock"))) { Stand.Z = ClockZ; Aim = FVector(RowX0 - .09, Floor + ClockUp, ClockZ); }
	if (bClockModel && Key == FName(TEXT("StaffCardRack"))) { Stand.Z = (ClockZ + RackOutZ) * .5; Aim = FVector(RowX0 - .02, Floor + 1.40, RackOutZ); }
	return true;
}

bool S47MidnightStaffRoom::LockersModelShows() { return RoomState.Model.Lockers.IsValid() && RoomState.Model.Lockers->Shows(); }
bool S47MidnightStaffRoom::ClockModelShows() { return RoomState.Model.Clock.IsValid() && RoomState.Model.Clock->Shows(); }

bool S47MidnightStaffRoom::Anchor(FName Key, FVector& Stand, FVector& Aim)
{
	return AnchorFor(Key, LockersModelShows(), ClockModelShows(), Stand, Aim);
}

// ---------------------------------------------------------------- MODELS5: the clock's motion (pure parts first)

void S47MidnightStaffRoom::ClockHandAngles(double Hours, double& HourDeg, double& MinuteDeg)
{
	const double H = FMath::IsFinite(Hours) ? FMath::Fmod(FMath::Fmod(Hours, 24.) + 24., 24.) : 0.;
	const double Minutes = (H - FMath::FloorToDouble(H)) * 60.;
	HourDeg = (FMath::Fmod(FMath::FloorToDouble(H), 12.) + Minutes / 60.) * 30.;
	MinuteDeg = Minutes * 6.;
}

// (the tip from +Z toward +X: FQuat about +Y by +v takes (0,0,1) to (sin v, 0, cos v); the README's FRotator(Pitch -v) is the same)
FQuat S47MidnightStaffRoom::ClockHandQuat(double ClockwiseDeg) { return FQuat(FVector::YAxisVector, FMath::DegreesToRadians(ClockwiseDeg)); }

// (Blender turns about +x with y toward the wall; Unreal's local y is mirrored, so the knob's Blender -25 is +25 about Unreal X: up)
FQuat S47MidnightStaffRoom::ClockLeverQuat(double BlenderDeg) { return FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-BlenderDeg)); }

void S47MidnightStaffRoom::PunchPose(double T, int32& Leg, double& K, double& LeverDeg)
{
	// time_clock.json lever.suggested_timing_s: down .18, hold .10, up .35; the card's legs either side
	constexpr double ToThroat = .30, Down = .15, LeverDown = .18, Hold = .10, LeverUp = .35, Up = .22, ToRack = .30;
	constexpr double T1 = ToThroat, T2 = T1 + Down, T3 = T2 + LeverDown, T4 = T3 + Hold, T5 = T4 + LeverUp, T6 = T5 + Up, T7 = T6 + ToRack;
	const double Rest = -25., Pulled = 30.;
	LeverDeg = Rest;
	if (T >= T2 && T < T3) LeverDeg = FMath::Lerp(Rest, Pulled, (T - T2) / LeverDown);
	else if (T >= T3 && T < T4) LeverDeg = Pulled;
	else if (T >= T4 && T < T5) LeverDeg = FMath::Lerp(Pulled, Rest, (T - T4) / LeverUp);
	if (T < 0.) { Leg = 0; K = 0.; }
	else if (T < T1) { Leg = 0; K = T / ToThroat; }
	else if (T < T5) { Leg = 1; K = FMath::Min(1., (T - T1) / Down); }
	else if (T < T6) { Leg = 2; K = (T - T5) / Up; }
	else if (T < T7) { Leg = 3; K = (T - T6) / ToRack; }
	else { Leg = 4; K = 1.; }
}

namespace S47MidnightStaffRoomLocal
{
	// The card's place in a rack's slot 4 (time_clock.json rack.slot_poses, tilted 3.52 degrees out at the top) and in the clock's throat
	FTransform RackSlotPose(const USceneComponent* Rack)
	{
		return FTransform(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-3.521)), FVector(0., .763, 44.6)) * Rack->GetComponentTransform();
	}
	FTransform ThroatPose(const USceneComponent* Clock, bool bPunched)
	{
		return FTransform(FQuat::Identity, FVector(0., 8.5, bPunched ? 3.0 : 16.8)) * Clock->GetComponentTransform();
	}
	FTransform Blend(const FTransform& A, const FTransform& B, double K)
	{
		const float F = float(FMath::Clamp(K, 0., 1.));
		return FTransform(FQuat::Slerp(A.GetRotation(), B.GetRotation(), F), FMath::Lerp(A.GetLocation(), B.GetLocation(), double(F)), A.GetScale3D());
	}
	// The game's time in hours: in Night Shift 9:57 PM until the punch in (the card not yet in), then the shift's own clock (the story
	// clock the shift runs: it stands still in the pause menu, and with s47.caliche.StaffRoom 0, no room, the clock still shows it);
	// Freeform's world clock; else ten at night (the room as after the contract)
	double ClockHours(US47Main* M)
	{
		if (M && M->Midnight.IsValid())
		{
			const FS47MidnightStaffRoom* Room = FS47MidnightStaffRoom::Current();
			if (Room && !Room->PunchedIn() && !Room->PunchedOut()) return 21.95;
			if (M->Story) return FMath::Fmod(FMath::Max(0., M->Story->Clock()), 86400.) / 3600.;
			return 22.;
		}
		if (M && M->Freeform.IsValid()) return M->Freeform->Clock() / 3600.;
		return 22.;
	}
}

double S47MidnightStaffRoom::GameClockHours(US47Main* M) { return S47MidnightStaffRoomLocal::ClockHours(M); }

void S47MidnightStaffRoom::StartPunch(bool bToIn)
{
	FModelState& S = RoomState.Model;
	S.PunchAt = FPlatformTime::Seconds();
	S.bPunchToIn = bToIn;
}

void S47MidnightStaffRoom::StepClock(US47Main* M)
{
	FModelState& S = RoomState.Model;
	UStaticMeshComponent* Hour = S.HandHour.Get();
	UStaticMeshComponent* Minute = S.HandMinute.Get();
	if (!Hour || !Minute) return;
	const double Hours = ClockHours(M);
	if (FMath::Abs(Hours - S.ShownHours) > 1. / 120.)
	{
		double HourDeg = 0., MinuteDeg = 0.;
		ClockHandAngles(Hours, HourDeg, MinuteDeg);
		Hour->SetRelativeRotation(ClockHandQuat(HourDeg));
		Minute->SetRelativeRotation(ClockHandQuat(MinuteDeg));
		S.ShownHours = Hours;
	}
	UStaticMeshComponent* Card = S.Card.Get();
	UStaticMeshComponent* Clock = S.ClockBody.Get();
	UStaticMeshComponent* Lever = S.Lever.Get();
	if (S.PunchAt < 0. || !Card || !Clock || !Lever || !S.RackIn.IsValid() || !S.RackOut.IsValid()) return;
	int32 Leg = 0;
	double K = 0., LeverDeg = -25.;
	PunchPose(FPlatformTime::Seconds() - S.PunchAt, Leg, K, LeverDeg);
	const FTransform From = RackSlotPose(S.bPunchToIn ? S.RackOut.Get() : S.RackIn.Get()), To = RackSlotPose(S.bPunchToIn ? S.RackIn.Get() : S.RackOut.Get());
	const FTransform Start = ThroatPose(Clock, false), Punched = ThroatPose(Clock, true);
	FTransform Now = To;
	switch (Leg)
	{
	case 0: Now = Blend(From, Start, K); break;
	case 1: Now = Blend(Start, Punched, K); break;
	case 2: Now = Blend(Punched, Start, K); break;
	case 3: Now = Blend(Start, To, K); break;
	default: S.PunchAt = -1.; S.bCardIn = S.bPunchToIn; break;
	}
	Card->SetWorldTransform(Now);
	Lever->SetRelativeRotation(ClockLeverQuat(LeverDeg));
}

const TArray<FName>& S47MidnightStaffRoom::AnchorNames()
{
	static const TArray<FName> Names = [] { TArray<FName> Out; for (const FStaffMark& Mark : StaffMarks) Out.Add(FName(Mark.Name)); return Out; }();
	return Names;
}

TArray<S47MidnightStaffRoom::FWallPiece> S47MidnightStaffRoom::WestWallPieces(double Footing, double Top)
{
	const double Low = Floor + WindowSill, High = Floor + WindowHead, Inner = North - .17;
	return {
		{ Divide, WindowZ0, Footing, Top },
		{ WindowZ1, Inner, Footing, Top },
		{ WindowZ0, WindowZ1, Footing, Low },
		{ WindowZ0, WindowZ1, High, Top } };
}

void S47MidnightStaffRoom::SightOverSill(double EyeX, double FigureX, double GroundY, double HeadHeight, double& HeadOver, double& ShoulderOver)
{
	// The line from a standing eye (1.62 m over the staff-room floor) to the figure, where it crosses the wall's outer face, over the sill.
	const double Eye = Floor + 1.62, Sill = Floor + WindowSill;
	const double T = (EyeX - WallOut) / FMath::Max(.01, EyeX - FigureX);
	auto Over = [&](double Y) { return Eye + (Y - Eye) * T - Sill; };
	HeadOver = Over(GroundY + HeadHeight);
	ShoulderOver = Over(GroundY + HeadHeight - .28);
}

bool S47MidnightStaffRoom::WindowGlimpseSpot(const FVector2D& Clerk, FVector2D& InOut)
{
	const FS47MidnightStaffRoom* Room = FS47MidnightStaffRoom::Current();
	if (!Room || !StaffSide(Clerk)) return false;
	AS47Walker* Player = Room->Clerk();
	double Head = 0., Shoulder = 0.;
	const double X = PickWindowX([Player](double At) { return Player ? Player->GroundAt(At, WindowOutside.Y, Floor) : Floor - .71; }, Head, Shoulder);
	InOut = FVector2D(X, WindowOutside.Y);
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room window spot x=%.2f ground=%.3f, from the table the head passes %.2f m and the shoulders %.2f m over the sill"),
		X, Player ? Player->GroundAt(X, WindowOutside.Y, Floor) : Floor - .71, Head, Shoulder);
	return true;
}

bool S47MidnightStaffRoom::IsWindowSpot(const FVector2D& P)
{
	return FMath::Abs(P.Y - WindowOutside.Y) < .05 && P.X > OutsideX[UE_ARRAY_COUNT(OutsideX) - 1] - .05 && P.X < OutsideX[0] + .05;
}

bool S47MidnightStaffRoom::RideHeld(bool bActive, bool bPunchedIn, bool bPunchedOut) { return bActive && bPunchedIn && !bPunchedOut; }

S47MidnightStaffRoom::FNight& S47MidnightStaffRoom::Tonight()
{
	static FNight Night;
	return Night;
}

const S47MidnightStaffRoom::FData& S47MidnightStaffRoom::Data()
{
	static TOptional<FData> Cache;
	if (Cache.IsSet()) return Cache.GetValue();
	FData Out;
	const FString Path = FPaths::ProjectConfigDir() / TEXT("NightShift/staffroom.json");
	FString Text; TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *Path)) Out.Error = TEXT("no Config/NightShift/staffroom.json");
	else if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J) Out.Error = TEXT("staffroom.json is not JSON");
	else
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (J->TryGetArrayField(TEXT("notes"), List))
			for (const TSharedPtr<FJsonValue>& V : *List)
			{
				const TSharedPtr<FJsonObject> O = V.IsValid() ? V->AsObject() : nullptr;
				if (!O) continue;
				FNote N;
				O->TryGetStringField(TEXT("id"), N.Id); O->TryGetStringField(TEXT("spot"), N.Spot);
				O->TryGetStringField(TEXT("title"), N.Title); O->TryGetStringField(TEXT("body"), N.Body);
				O->TryGetNumberField(TEXT("from"), N.From); O->TryGetNumberField(TEXT("to"), N.To);
				O->TryGetStringField(TEXT("ifDead"), N.IfDead); O->TryGetStringField(TEXT("unlessDead"), N.UnlessDead);
				O->TryGetBoolField(TEXT("audit"), N.bAudit);
				const TArray<TSharedPtr<FJsonValue>>* Lines = nullptr;
				if (O->TryGetArrayField(TEXT("pencil"), Lines))
					for (const TSharedPtr<FJsonValue>& L : *Lines)
					{
						const TSharedPtr<FJsonObject> P = L.IsValid() ? L->AsObject() : nullptr;
						if (!P) continue;
						FPencil Pen;
						P->TryGetNumberField(TEXT("from"), Pen.From); P->TryGetStringField(TEXT("ifDead"), Pen.IfDead);
						P->TryGetBoolField(TEXT("audit"), Pen.bAudit); P->TryGetStringField(TEXT("text"), Pen.Text);
						N.Pencil.Add(Pen);
					}
				Out.Notes.Add(MoveTemp(N));
			}
		for (const TCHAR* Field : { TEXT("views"), TEXT("models") })
		{
			const TSharedPtr<FJsonObject>* Map = nullptr;
			if (!J->TryGetObjectField(Field, Map) || !Map || !Map->IsValid()) continue;
			TMap<FString, FString>& Into = FCString::Strcmp(Field, TEXT("views")) == 0 ? Out.Views : Out.Models;
			for (const auto& Pair : (*Map)->Values)
				Into.Add(FString(Pair.Key), Pair.Value.IsValid() ? Pair.Value->AsString() : FString());
		}
		if (Out.Notes.IsEmpty()) Out.Error = TEXT("staffroom.json has no notes");
	}
	if (!Out.Error.IsEmpty()) UE_LOG(LogS47StaffRoom, Warning, TEXT("S47 staff room text: %s"), *Out.Error);
	Cache = MoveTemp(Out);
	return Cache.GetValue();
}

bool S47MidnightStaffRoom::Shows(const FNote& Note, const FNight& Night)
{
	return Night.Night >= Note.From && Night.Night <= Note.To
		&& (Note.IfDead.IsEmpty() || Night.Dead.Contains(Note.IfDead))
		&& (Note.UnlessDead.IsEmpty() || !Night.Dead.Contains(Note.UnlessDead))
		&& (!Note.bAudit || Night.bAudit);
}

TArray<FString> S47MidnightStaffRoom::PencilFor(const FNote& Note, const FNight& Night)
{
	TArray<FString> Out;
	for (const FPencil& Pen : Note.Pencil)
		if (Night.Night >= Pen.From && (Pen.IfDead.IsEmpty() || Night.Dead.Contains(Pen.IfDead)) && (!Pen.bAudit || Night.bAudit)) Out.Add(Pen.Text);
	return Out;
}

TArray<const S47MidnightStaffRoom::FNote*> S47MidnightStaffRoom::NotesAt(const FString& Spot, const FNight& Night)
{
	TArray<const FNote*> Out;
	for (const FNote& Note : Data().Notes) if (Note.Spot == Spot && Shows(Note, Night)) Out.Add(&Note);
	return Out;
}

FString S47MidnightStaffRoom::TextFault(const FString& Text, int32 MaxWords)
{
	const FString Lower = Text.ToLower();
	for (const TCHAR* Word : Banned) if (Lower.Contains(Word)) return FString::Printf(TEXT("banned word '%s'"), Word);
	if (Text.Contains(TEXT("4") TEXT("7"))) return TEXT("the two digits");
	if (Words(Text) > MaxWords) return FString::Printf(TEXT("%d words, %d at most"), Words(Text), MaxWords);
	return {};
}

// ---------------------------------------------------------------- A. the room (built by the back rooms, every mode)

namespace S47MidnightStaffRoomLocal
{
	// A label the back rooms make (their Sign, returned by the builder), so a swap can hide it (MODELS5 review: no probe part left behind)
	USceneComponent* LabelOf(const FBuilder& B, const TCHAR* Words, const FVector& At, double Yaw, float Cm)
	{
		return B.Label ? B.Label(Words, At, Yaw, Cm) : nullptr;
	}
	UMaterialInterface* LiftMaterial(const TCHAR* Package)
	{
		if (!FPackageName::DoesPackageExist(Package)) return nullptr;
		return LoadObject<UMaterialInterface>(nullptr, *(FString(Package) + TEXT(".") + FPackageName::GetShortName(Package)), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	UStaticMeshComponent* ModelPart(const FBuilder& B, UStaticMesh* Mesh, UMaterialInterface* Material = nullptr)
	{
		UStaticMeshComponent* C = Mesh ? B.Mesh() : nullptr;
		if (!C) return nullptr;
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(true);
		if (Material) C->SetMaterial(0, Material);
		return C;
	}
	void Attach(USceneComponent* C, USceneComponent* Parent, const FVector& RelCm, const FQuat& Rel)
	{
		if (!C || !Parent) return;
		C->AttachToComponent(Parent, FAttachmentTransformRules::KeepRelativeTransform);
		C->SetRelativeLocationAndRotation(RelCm, Rel);
	}
	// A swap's rects: today's row blocks (staff-<id>) old, the model's new (added here, off until the swap shows them)
	void SwapRects(S47MidnightDressing::FSwap& Swap, int32 G, AS47Web* Web, const FBuilder& B)
	{
		if (!Web) return;
		const TArray<FBlock> Model = BlocksFor(true);
		for (const FBlock& K : Model) if (FString(K.Id).StartsWith(TEXT("lockers-model")) || FString(K.Id).StartsWith(TEXT("locker-hero"))) B.Block(K.X0, K.X1, K.Z0, K.Z1, K.Id);
		for (FS47Rect& R : Web->CollidersMutable(TEXT("road")))
		{
			const bool bNew = R.Id.EndsWith(TEXT(":staff-lockers-model")) || R.Id.Contains(TEXT(":staff-locker-hero-"));
			const bool bOld = R.Id.EndsWith(TEXT(":staff-lockers")) || (R.Id.Contains(TEXT(":staff-locker-")) && !bNew);
			if (bNew) { R.bEnabled = false; Swap.NewRect(G, R.Id); }
			else if (bOld) Swap.OldRect(G, R.Id);
		}
	}

	const TCHAR* const LockerRoot = TEXT("/Game/CalicheService/Lift/Lockers/");
	UStaticMesh* LockerMesh(const TCHAR* Name) { return S47MidnightDressing::Mesh(*(FString(LockerRoot) + Name)); }

	// The staff room's row: Locker3A, Locker3B, Locker3A and the hero unit at the north end, fronts west, green; padlocks on five of
	// the nine fixed units, number plates 1 to 10 and a few name strips (TextRender on the painted blanks, lockers.json code_text)
	void BuildLockerModels(const FBuilder& B, const TArray<USceneComponent*>& Old)
	{
		namespace SD = S47MidnightDressing;
		UStaticMesh* A = LockerMesh(TEXT("SM_CalicheLift_Locker3A"));
		UStaticMesh* Bm = LockerMesh(TEXT("SM_CalicheLift_Locker3B"));
		UStaticMesh* Body = LockerMesh(TEXT("SM_CalicheLift_LockerHeroBody"));
		UStaticMesh* Door = LockerMesh(TEXT("SM_CalicheLift_LockerHeroDoor"));
		UStaticMesh* Lock = LockerMesh(TEXT("SM_CalicheLift_LockerPadlock"));
		if (!A || !Bm || !Body || !Door)
		{
			UE_LOG(LogS47StaffRoom, Display, TEXT("S47 staff room: modelled lockers not imported (%s): today's lockers"), LockerRoot);
			return;
		}
		UMaterialInterface* Green = LiftMaterial(TEXT("/Game/CalicheService/Lift/Lockers/Materials/M_CalicheLift_LockersGreen"));
		UStaticMeshComponent* First = ModelPart(B, A, Green);
		AS47Web* Web = First ? Cast<AS47Web>(First->GetOwner()) : nullptr;
		if (!Web) return;
		FModelState& S = RoomState.Model;
		S.Lockers = MakeUnique<SD::FSwap>(SD::EPart::Lockers);
		SD::FSwap& Swap = *S.Lockers;
		Swap.Begin(Web, TEXT("road"));
		const int32 G = Swap.Group();
		for (USceneComponent* C : Old) Swap.Old(G, C);
		SwapRects(Swap, G, Web, B);
		// (yaw 90: the units' front, Unreal +Y, faces west into the staff room; their +X runs north along the row)
		const FRotator West(0., 90., 0.);
		UStaticMesh* Banks[] = { A, Bm, A };
		TArray<UStaticMeshComponent*> Units; // per unit (0..9 from the south): its bank or the hero body
		TArray<double> UnitX;                 // its centre's offset in that component (cm, local X)
		for (int32 K = 0; K < 3; ++K)
		{
			UStaticMeshComponent* C = K == 0 ? First : ModelPart(B, Banks[K], Green);
			if (!C) continue;
			C->SetWorldLocationAndRotation(S47Three::ToUE(UnitPivotX, Floor, LockersZ0 + UnitW * (3 * K + 1.5)), West);
			Swap.New(G, C);
			for (int32 U = 0; U < 3; ++U) { Units.Add(C); UnitX.Add((U - 1) * UnitW * 100.); }
		}
		UStaticMeshComponent* Hero = ModelPart(B, Body, Green);
		UStaticMeshComponent* Leaf = ModelPart(B, Door, Green);
		if (Hero)
		{
			Hero->SetWorldLocationAndRotation(S47Three::ToUE(UnitPivotX, Floor, HeroZ), West);
			Swap.New(G, Hero);
			Units.Add(Hero); UnitX.Add(0.);
			if (Leaf) { Attach(Leaf, Hero, FVector(-16.3, 22.9, 0.), FQuat::Identity); Swap.New(G, Leaf); S.HeroDoor = Leaf; }
		}
		// padlocks (not on the hero: it must open), plates and name strips
		const TSet<int32> Locked = { 0, 2, 3, 5, 8 };
		const TCHAR* Names[] = { TEXT("R. ORTEGA"), TEXT(""), TEXT("T. SANDOVAL"), TEXT("J. PRUITT"), TEXT(""), TEXT("L. BACA"), TEXT("E. KOWALSKI"), TEXT(""), TEXT("M. TRUJILLO"), TEXT("NIGHT CLERK") };
		auto Text = [&](USceneComponent* On, const FVector& Rel, const TCHAR* Words, float Cm, const FColor& Ink)
		{
			if (!On || !*Words) return;
			USceneComponent* T = LabelOf(B, Words, S47Three::ToThree(On->GetComponentTransform().TransformPosition(Rel)), 180., Cm);
			if (UTextRenderComponent* R = Cast<UTextRenderComponent>(T))
			{
				R->SetTextRenderColor(Ink);
				Attach(R, On, Rel, FRotator(0., 90., 0.).Quaternion()); // (the text's face, its +X, toward the unit's front, +Y)
				Swap.New(G, R);
			}
		};
		for (int32 U = 0; U < Units.Num(); ++U)
		{
			const bool bHero = U == Units.Num() - 1 && Units[U] == Hero && Hero;
			// on the hero the plate and strip ride its door (door-local = unit-local minus the hinge's place)
			USceneComponent* On = bHero && Leaf ? static_cast<USceneComponent*>(Leaf) : Units[U];
			const FVector Base = bHero && Leaf ? FVector(16.3, .6, 0.) : FVector(UnitX[U], 22.6, 0.);
			Text(On, Base + FVector(0., 0., 180.), *FString::FromInt(U + 1), 1.6f, FColor(28, 26, 24));
			Text(On, Base + FVector(0., 0., 174.5), Names[FMath::Min(U, int32(UE_ARRAY_COUNT(Names)) - 1)], 1.1f, FColor(30, 40, 92));
			if (!bHero && Lock && Locked.Contains(U))
				if (UStaticMeshComponent* P = ModelPart(B, Lock))
				{
					Attach(P, Units[U], FVector(UnitX[U] + 11.8, 21.6, 99.8), FQuat::Identity);
					Swap.New(G, P);
				}
		}
		Swap.Step();
		UE_LOG(LogS47StaffRoom, Display, TEXT("S47 staff room: modelled lockers, %d units (hero %s, door %s, green %s), %d new parts; s47.look.GasModels.Lockers %s"),
			Units.Num(), Hero ? TEXT("yes") : TEXT("no"), Leaf ? TEXT("yes") : TEXT("no"), Green ? TEXT("yes") : TEXT("no"), Swap.NewParts(), Swap.Shows() ? TEXT("shows") : TEXT("off"));
	}

	const TCHAR* const ClockRoot = TEXT("/Game/CalicheService/Lift/TimeClock/");
	UStaticMesh* ClockMesh(const TCHAR* Name) { return S47MidnightDressing::Mesh(*(FString(ClockRoot) + Name)); }

	// The clock on the board's west face at ClockZ (dial 1.45 m up), its hands, glass and lever, the IN rack south and the OUT rack north
	// (the crew's cards in OUT, the clerk's card in OUT's slot 4 until the punch), an IN and an OUT over the racks
	void BuildClockModels(const FBuilder& B, const TArray<USceneComponent*>& Old)
	{
		namespace SD = S47MidnightDressing;
		UStaticMesh* Body = ClockMesh(TEXT("SM_CalicheLift_TimeClock"));
		UStaticMesh* HourM = ClockMesh(TEXT("SM_CalicheLift_ClockHandHour"));
		UStaticMesh* MinuteM = ClockMesh(TEXT("SM_CalicheLift_ClockHandMinute"));
		UStaticMesh* LeverM = ClockMesh(TEXT("SM_CalicheLift_TimeClockLever"));
		UStaticMesh* CardM = ClockMesh(TEXT("SM_CalicheLift_TimeCard"));
		UStaticMesh* RackM = ClockMesh(TEXT("SM_CalicheLift_CardRack"));
		if (!Body || !HourM || !MinuteM || !LeverM || !CardM || !RackM)
		{
			UE_LOG(LogS47StaffRoom, Display, TEXT("S47 staff room: modelled time clock not imported (%s): today's clock board"), ClockRoot);
			return;
		}
		UStaticMeshComponent* Clock = ModelPart(B, Body);
		AS47Web* Web = Clock ? Cast<AS47Web>(Clock->GetOwner()) : nullptr;
		if (!Web) return;
		FModelState& S = RoomState.Model;
		S.Clock = MakeUnique<SD::FSwap>(SD::EPart::TimeClock);
		SD::FSwap& Swap = *S.Clock;
		Swap.Begin(Web, TEXT("road"));
		const int32 G = Swap.Group();
		for (USceneComponent* C : Old) Swap.Old(G, C);
		const FRotator West(0., 90., 0.);
		auto Add = [&](UStaticMeshComponent* C) { if (C) Swap.New(G, C); return C; };
		Clock->SetWorldLocationAndRotation(S47Three::ToUE(RowX0, Floor + ClockUp, ClockZ), West);
		Add(Clock);
		S.ClockBody = Clock;
		UStaticMeshComponent* Hour = Add(ModelPart(B, HourM));
		UStaticMeshComponent* Minute = Add(ModelPart(B, MinuteM));
		Attach(Hour, Clock, FVector(0., 16.85, 0.), FQuat::Identity);
		Attach(Minute, Clock, FVector(0., 17.10, 0.), FQuat::Identity);
		S.HandHour = Hour; S.HandMinute = Minute;
		if (UStaticMeshComponent* Glass = Add(ModelPart(B, ClockMesh(TEXT("SM_CalicheLift_TimeClockGlass"))))) Attach(Glass, Clock, FVector::ZeroVector, FQuat::Identity);
		UStaticMeshComponent* Lever = Add(ModelPart(B, LeverM));
		Attach(Lever, Clock, FVector(13., 8.5, -11.), ClockLeverQuat(-25.));
		S.Lever = Lever;
		UStaticMeshComponent* In = Add(ModelPart(B, RackM));
		UStaticMeshComponent* Out = Add(ModelPart(B, RackM));
		if (In) In->SetWorldLocationAndRotation(S47Three::ToUE(RowX0, Floor + RackUp, RackInZ), West);
		if (Out) Out->SetWorldLocationAndRotation(S47Three::ToUE(RowX0, Floor + RackUp, RackOutZ), West);
		S.RackIn = In; S.RackOut = Out;
		if (UStaticMeshComponent* Cards = Add(ModelPart(B, ClockMesh(TEXT("SM_CalicheLift_CardRackCards"))))) Attach(Cards, Out, FVector::ZeroVector, FQuat::Identity);
		UStaticMeshComponent* Card = Add(ModelPart(B, CardM));
		if (Card && Out) Card->SetWorldTransform(RackSlotPose(Out));
		S.Card = Card; S.bCardIn = false; S.PunchAt = -1.; S.ShownHours = -1.;
		for (const auto& [Words, Z] : { TPair<const TCHAR*, double>(TEXT("IN"), RackInZ), TPair<const TCHAR*, double>(TEXT("OUT"), RackOutZ) })
			if (USceneComponent* T = LabelOf(B, Words, { RowX0 - .006, Floor + RackUp + .87, Z }, 180, 4.f)) Swap.New(G, T);
		Swap.Step();
		UE_LOG(LogS47StaffRoom, Display, TEXT("S47 staff room: modelled time clock at z %.2f (racks %.2f and %.2f on the board's west face), %d new parts; s47.look.GasModels.TimeClock %s"),
			ClockZ, RackInZ, RackOutZ, Swap.NewParts(), Swap.Shows() ? TEXT("shows") : TEXT("off"));
	}
}

void S47MidnightStaffRoom::BuildRoom(const FBuilder& B)
{
	RoomState = FRoomState();
	const double F = Floor;
	TArray<UStaticMeshComponent*> GLockers, GClock, GExit;
	auto Box = [&B](const FVector& At, const FVector& Size, const TCHAR* Material, bool bSolid = false, TArray<UStaticMeshComponent*>* Group = nullptr)
	{
		UStaticMeshComponent* C = B.Box(At, Size, Material, bSolid);
		if (C && Group) Group->Add(C);
		return C;
	};
	// Walk and hunter blocks (the back rooms' tag, so their Stop takes them away).
	for (const FBlock& K : Blocks()) B.Block(K.X0, K.X1, K.Z0, K.Z1, K.Id);

	// The locker row: six singles and the double, fronts to the west, louvres and name cards; on the back a pegboard.
	for (int32 I = 0; I < SingleLockers; ++I)
	{
		const double Z = LockersZ0 + LockerW * (I + .5);
		Box({ (RowX0 + RowX1) * .5, F + .93, Z }, { RowX1 - RowX0, 1.86, LockerW - .012 }, TEXT("PaintBlueLift"), true, &GLockers);
		for (double H : { 1.62, 1.68, 1.74, .22, .28 }) Box({ RowX0 - .004, F + H, Z }, { .008, .018, .26 }, TEXT("SteelDark"), false, &GLockers);
		Box({ RowX0 - .006, F + 1.30, Z + .14 }, { .012, .10, .03 }, TEXT("Chrome"), false, &GLockers);
		Box({ RowX0 - .005, F + 1.52, Z }, { .006, .05, .12 }, TEXT("Paper"), false, &GLockers);
	}
	{
		const double Z0 = DoubleZ0, Z1 = RowZ1, Z = (Z0 + Z1) * .5;
		// the double: its back and sides solid (their own blocks), the door a separate leaf on its north hinge (opened by the hunter)
		Box({ RowX1 - DoubleBack * .5, F + .93, Z }, { DoubleBack, 1.86, Z1 - Z0 }, TEXT("PaintBlueLift"), true, &GLockers);
		for (double Side : { Z0 + DoubleSide * .5, Z1 - DoubleSide * .5 }) Box({ (RowX0 + RowX1) * .5, F + .93, Side }, { RowX1 - RowX0, 1.86, DoubleSide }, TEXT("PaintBlueLift"), true, &GLockers);
		Box({ (RowX0 + RowX1) * .5, F + 1.865, Z }, { RowX1 - RowX0, .02, Z1 - Z0 }, TEXT("PaintBlueLift"), false, &GLockers);
		RoomState.H.LockerDoor = Box({ RowX0 - .01, F + .93, Z }, { .02, 1.84, Z1 - Z0 - .02 }, TEXT("PaintBlueLift"), true, &GLockers);
		for (double H : { 1.55, 1.61, 1.67, 1.73 }) Box({ RowX0 - .024, F + H, Z }, { .008, .016, .55 }, TEXT("SteelDark"), false, &GLockers);
		Box({ RowX0 - .03, F + 1.05, Z0 + .10 }, { .02, .12, .04 }, TEXT("Chrome"), false, &GLockers);
	}
	Box({ RowX1 + .006, F + 1.20, (LockersZ0 + RowZ1) * .5 }, { .012, 1.10, RowZ1 - LockersZ0 - .2 }, TEXT("BagBrown"));      // pegboard on the back
	for (double H : { .66, 1.20, 1.74 }) Box({ RowX1 + .013, F + H, (LockersZ0 + RowZ1) * .5 }, { .010, .025, RowZ1 - LockersZ0 - .18 }, TEXT("SteelDark"));
	for (int32 I = 0; I < 3; ++I) Box({ RowX1 + .015, F + 1.44 - I * .12, LockersZ0 + .65 + I * 1.05 }, { .006, .18, .24 }, I == 1 ? TEXT("PaintCream") : TEXT("Paper"));
	B.Label(TEXT("PARTS  /  STAFF  ONLY  PAST  THIS  ROW"), { RowX1 + .02, F + 1.90, (LockersZ0 + RowZ1) * .5 }, 0, 5.f);

	// The time-clock board at the row's south end: plywood with steel framing rails on its east/south faces, IN and OUT racks.
	Box({ (RowX0 + RowX1) * .5, F + 1.10, (BoardZ0 + LockersZ0) * .5 }, { RowX1 - RowX0, 2.20, LockersZ0 - BoardZ0 }, TEXT("WoodTop"), true);
	for (double Z : { BoardZ0 + .03, LockersZ0 - .03 }) Box({ RowX1 + .006, F + 1.10, Z }, { .014, 2.20, .035 }, TEXT("SteelDark"));
	for (double H : { .04, 1.10, 2.16 }) Box({ RowX1 + .006, F + H, (BoardZ0 + LockersZ0) * .5 }, { .014, .04, LockersZ0 - BoardZ0 }, TEXT("SteelDark"));
	Box({ 7969.21, F + 1.40, 2081.45 }, { .18, .40, .30 }, TEXT("SteelDark"), true, &GClock);
	Box({ 7969.12, F + 1.48, 2081.45 }, { .01, .16, .16 }, TEXT("PaintCream"), false, &GClock);
	Box({ 7969.15, F + 1.30, 2081.45 }, { .06, .02, .20 }, TEXT("Black"), false, &GClock);
	for (double Z : { 2081.13, 2081.78 })
	{
		Box({ 7969.25, F + 1.25, Z }, { .05, .50, .20 }, TEXT("Galv"), false, &GClock);
		for (int32 Slot = 0; Slot < 4; ++Slot) Box({ 7969.24, F + 1.06 + Slot * .12, Z }, { .045, .10, .18 }, TEXT("Paper"), false, &GClock);
	}
	TArray<USceneComponent*> GClockText; // (MODELS5: the old racks' IN and OUT go with them; PUNCH IN / PUNCH OUT stays over the clock)
	GClockText.Add(LabelOf(B, TEXT("IN"), { 7969.22, F + 1.55, 2081.13 }, 180, 4.f));
	GClockText.Add(LabelOf(B, TEXT("OUT"), { 7969.22, F + 1.55, 2081.78 }, 180, 4.f));
	B.Label(TEXT("PUNCH IN / PUNCH OUT"), { RowX0 - .006, F + 2.02, ClockZ }, 180, 3.8f);
	RoomState.H.Card = Box({ 7969.20, F + 1.40, 2081.78 }, { .01, .18, .09 }, TEXT("PaintCream"));
	PoseCard(false);

	// The table, the 1986 diner chairs, ashtray, coffee mug and log paper.
	Box({ 7967.20, F + .735, 2083.40 }, { .76, .03, 1.07 }, TEXT("ShelfCream"), true);
	for (double DX : { -.32, .32 }) for (double DZ : { -.48, .48 }) Box({ 7967.20 + DX, F + .36, 2083.40 + DZ }, { .03, .72, .03 }, TEXT("Chrome"));
	Box({ 7967.05, F + .765, 2083.20 }, { .12, .03, .12 }, TEXT("Glass"));
	Box({ 7967.38, F + .79, 2083.18 }, { .075, .09, .075 }, TEXT("PaintCream"));
	Box({ 7967.38, F + .837, 2083.18 }, { .062, .005, .062 }, TEXT("Black"));
	Box({ 7967.35, F + .755, 2083.60 }, { .30, .01, .40 }, TEXT("Paper"));
	auto Chair = [&](double X, double Z, const FVector2D& Back)
	{
		Box({ X, F + .41, Z }, { .42, .025, .42 }, TEXT("SteelDark"));
		Box({ X, F + .445, Z }, { .40, .048, .40 }, TEXT("PaintRed"), true);
		Box({ X, F + .475, Z }, { .35, .018, .35 }, TEXT("PaintRed"));
		const double BX = X + Back.X * .19, BZ = Z + Back.Y * .19;
		Box({ BX, F + .77, BZ }, { Back.X != 0. ? .045 : .36, .28, Back.Y != 0. ? .045 : .36 }, TEXT("PaintRed"), true);
		Box({ X + Back.X * .205, F + .77, Z + Back.Y * .205 }, { Back.X != 0. ? .015 : .38, .24, Back.Y != 0. ? .015 : .38 }, TEXT("SteelDark"));
		for (double Offset : { -.11, .11 })
			Box({ BX + (Back.Y != 0. ? Offset : .0), F + .56, BZ + (Back.X != 0. ? Offset : .0) }, { .02, .26, .02 }, TEXT("Chrome"));
		for (double DX : { -.18, .18 }) for (double DZ : { -.18, .18 }) Box({ X + DX, F + .205, Z + DZ }, { .024, .41, .024 }, TEXT("Chrome"));
		Box({ X, F + .15, Z - .18 }, { .36, .016, .016 }, TEXT("Chrome"));
		Box({ X, F + .15, Z + .18 }, { .36, .016, .016 }, TEXT("Chrome"));
	};
	Chair(7966.42, 2083.30, { 1., 0. });    // facing the window (west), its back to the room
	Chair(7967.88, 2083.40, { 1., 0. });    // the relief's chair, facing the table
	Chair(7967.20, 2082.55, { 0., -1. });   // facing north

	// The bench along the north wall + cork notice board above it: toe-kick, door grooves, chrome pulls, coffee maker, radio, lost-and-found.
	Box({ 7967.70, F + .05, 2087.58 }, { 2.16, .10, .48 }, TEXT("SteelDark"));
	Box({ 7967.70, F + .49, 2087.58 }, { 2.20, .82, .55 }, TEXT("ShelfCream"), true);
	for (double SX : { 7966.62, 7967.16, 7967.70, 7968.24, 7968.78 }) Box({ SX, F + .49, 2087.302 }, { .012, .76, .012 }, TEXT("SteelDark"));
	for (double PX : { 7966.89, 7967.43, 7967.97, 7968.51 }) Box({ PX, F + .72, 2087.29 }, { .08, .018, .022 }, TEXT("Chrome"));
	Box({ 7967.70, F + .915, 2087.58 }, { 2.24, .03, .58 }, TEXT("WoodTop"), true);
	Box({ 7967.70, F + 1.56, 2087.84 }, { 1.38, .76, .03 }, TEXT("WoodTop"));
	Box({ 7967.70, F + 1.56, 2087.82 }, { 1.28, .66, .02 }, TEXT("BagBrown"));
	for (int32 I = 0; I < 6; ++I)
		Box({ 7967.20 + (I % 3) * .48, F + 1.42 + (I / 3) * .28, 2087.805 }, { .22, .18, .005 }, I == 2 ? TEXT("PaintCream") : I == 5 ? TEXT("PaintRed") : TEXT("Paper"));
	Box({ 7967.10, F + 1.11, 2087.62 }, { .24, .36, .26 }, TEXT("Black"), true);
	Box({ 7967.10, F + 1.00, 2087.48 }, { .16, .14, .14 }, TEXT("Glass"));
	Box({ 7967.21, F + 1.12, 2087.485 }, { .015, .015, .005 }, TEXT("PaintRed"));
	for (int32 I = 0; I < 3; ++I) Box({ 7967.40 + I * .09, F + .97, 2087.50 }, { .07, .09, .07 }, I == 1 ? TEXT("PaintCream") : TEXT("Plastic"));
	Box({ 7966.80, F + .99, 2087.55 }, { .10, .14, .10 }, TEXT("Glass"));
	Box({ 7967.95, F + 1.02, 2087.62 }, { .36, .20, .14 }, TEXT("BagBrown"), true);
	Box({ 7967.95, F + 1.02, 2087.548 }, { .22, .06, .004 }, TEXT("PaintCream"));
	Box({ 7968.60, F + 1.02, 2087.60 }, { .36, .20, .30 }, TEXT("BagBrown"), true);
	B.Label(TEXT("LOST + FOUND"), { 7968.60, F + 1.05, 2087.448 }, 90, 3.5f);
	B.Label(TEXT("COFFEE FUND"), { 7966.80, F + 1.10, 2087.495 }, 90, 2.6f);

	// The 1986 retro fridge (west wall north): freezer split seam, toe vent, south & east chrome handles, postcards on both visible faces.
	Box({ 7966.13, F + .06, 2086.875 }, { .66, .12, .70 }, TEXT("SteelDark"));
	Box({ 7966.13, F + .84, 2086.875 }, { .70, 1.52, .74 }, TEXT("PaintCream"), true);
	Box({ 7966.13, F + 1.16, 2086.875 }, { .712, .016, .752 }, TEXT("SteelDark"));
	Box({ 7966.49, F + 1.38, 2086.60 }, { .02, .20, .025 }, TEXT("Chrome"));
	Box({ 7966.49, F + .92, 2086.60 }, { .02, .26, .025 }, TEXT("Chrome"));
	Box({ 7966.36, F + 1.38, 2086.495 }, { .025, .20, .02 }, TEXT("Chrome"));
	Box({ 7966.36, F + .92, 2086.495 }, { .025, .26, .02 }, TEXT("Chrome"));
	for (int32 I = 0; I < 3; ++I) Box({ 7966.485 + I * .0005, F + 1.25 + I * .13, 2086.80 + (I % 2) * .12 }, { .004, .10, .15 }, I == 2 ? TEXT("PaintBlue") : TEXT("Paper"));
	for (int32 I = 0; I < 3; ++I) Box({ 7966.00 + I * .14, F + 1.28 + (I % 2) * .15, 2086.502 }, { .11, .14, .004 }, I == 1 ? TEXT("PaintRed") : TEXT("Paper"));

	// The notice board and the calendar on the west wall; the precautions shelf and the first-aid box in the south-west corner.
	Box({ 7965.775, F + 1.50, 2081.10 }, { .03, .90, 1.60 }, TEXT("BagBrown"), true);
	for (int32 I = 0; I < 9; ++I)
		Box({ 7965.793, F + 1.20 + (I % 3) * .27, 2080.55 + (I / 3) * .52 + (I % 2) * .05 }, { .004, .21, .17 }, I == 4 ? TEXT("PaintCream") : TEXT("Paper"));
	B.Label(TEXT("NIGHT  DESK"), { 7965.80, F + 2.02, 2081.10 }, -90, 6.f);
	Box({ 7965.775, F + 1.55, 2082.45 }, { .02, .45, .30 }, TEXT("Paper"), true);
	Box({ 7965.787, F + 1.66, 2082.45 }, { .004, .16, .28 }, TEXT("PaintRed"));
	Box({ 7966.25, F + .90, 2078.24 }, { .90, 1.80, .40 }, TEXT("Galv"), true);
	for (double H : { .30, .80, 1.30 }) Box({ 7966.25, F + H, 2078.24 }, { .88, .03, .38 }, TEXT("SteelDark"));
	Box({ 7965.95, F + .36, 2078.24 }, { .26, .10, .30 }, TEXT("PaintRed"));          // flares
	Box({ 7966.35, F + .90, 2078.24 }, { .22, .18, .18 }, TEXT("BagBrown"));          // rock salt
	Box({ 7966.55, F + 1.38, 2078.30 }, { .04, .04, .30 }, TEXT("Chrome"));           // the hammer
	Box({ 7966.25, F + 1.60, 2078.07 }, { .40, .30, .06 }, TEXT("PaintCream"), true);  // first aid
	Box({ 7966.25, F + 1.60, 2078.035 + .07 }, { .12, .04, .005 }, TEXT("PaintRed"));
	B.Label(TEXT("PRECAUTIONS"), { 7966.25, F + 1.86, 2078.06 }, 90, 4.f);

	// The window (the back rooms cut the wall to WestWallPieces): wire glass that sight passes through, a steel frame, the blind a third
	// down, the sill board.
	RoomState.H.Glass = Box({ WallOut + .08, F + (WindowSill + WindowHead) * .5, (WindowZ0 + WindowZ1) * .5 }, { .01, WindowHead - WindowSill, WindowZ1 - WindowZ0 }, TEXT("Glass"));
	for (double H : { WindowSill, WindowHead }) Box({ WallOut + .08, F + H, (WindowZ0 + WindowZ1) * .5 }, { .17, .04, WindowZ1 - WindowZ0 + .08 }, TEXT("SteelDark"), true);
	for (double Z : { WindowZ0, WindowZ1 }) Box({ WallOut + .08, F + (WindowSill + WindowHead) * .5, Z }, { .17, WindowHead - WindowSill, .04 }, TEXT("SteelDark"), true);
	for (int32 I = 0; I < 8; ++I) Box({ West + .03, F + WindowHead - .02 - I * .04, (WindowZ0 + WindowZ1) * .5 }, { .012, .032, WindowZ1 - WindowZ0 }, TEXT("PaintCream"));
	Box({ West + .07, F + WindowSill - .01, (WindowZ0 + WindowZ1) * .5 }, { .14, .025, WindowZ1 - WindowZ0 + .1 }, TEXT("WoodTop"));

	// EXIT signs over door 6 and over the stair head (placeholders for exit_light).
	// (MODELS5 review: each cube and its words are the old side of that sign's group in the back rooms' EmergencySwap, ExitSign below)
	RoomState.ExitOld[0].Add(Box({ 7972.92, F + 2.30, 2084.48 }, { .08, .16, .36 }, TEXT("PaintCream"), true, &GExit));
	RoomState.ExitOld[0].Add(B.Label(TEXT("EXIT"), { 7972.875, F + 2.30, 2084.48 }, 0, 9.f));
	RoomState.ExitOld[1].Add(Box({ 7967.82, F + 2.54, 2078.12 }, { .36, .16, .08 }, TEXT("PaintCream"), true, &GExit));
	RoomState.ExitOld[1].Add(B.Label(TEXT("EXIT"), { 7967.82, F + 2.54, 2078.165 }, -90, 9.f));

	// The lamp over the table: a two-tube fitting on chains, on the parts room's light circuit (its switch by door 6, the station's power).
	B.Tube({ 7967.20, F + 2.60, 2083.40 }, 5.2, 430.f);
	for (double DZ : { -.5, .5 }) Box({ 7967.20, F + 3.26, 2083.40 + DZ }, { .01, 1.25, .01 }, TEXT("SteelDark"));

	// INTEGRATOR: the parts store east of the row. OwnPartsStore false (D320): wave 3A's shelving owns the racks; the cage is ours.
	if (OwnPartsStore) BuildPartsRacks(B);
	BuildCoreReturns(B);

	// (MODELS5: the lockers and the clock are swapped live below, .Lockers and .TimeClock; MODELS5 review: the two EXIT signs are the
	// back rooms' EmergencySwap's, .Emergency, their faces lit by the power with the other emergency units: ExitSign)
	// MODELS5 (wave 5): the modelled row and clock, each a swap against the cubes above (s47.look.GasModels.Lockers, .TimeClock; live;
	// absent meshes: nothing made, the cubes stay)
	{
		TArray<USceneComponent*> OldLockers, OldClock;
		for (UStaticMeshComponent* C : GLockers) OldLockers.Add(C);
		for (UStaticMeshComponent* C : GClock) OldClock.Add(C);
		OldClock.Append(GClockText);
		if (UStaticMeshComponent* Old = RoomState.H.Card.Get()) OldClock.Add(Old);
		BuildLockerModels(B, OldLockers);
		BuildClockModels(B, OldClock);
	}
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 staff room built: %d blocks, %d notes (%s), parts store %s"), Blocks().Num(), Data().Notes.Num(),
		Data().Error.IsEmpty() ? TEXT("text ok") : *Data().Error, OwnPartsStore ? TEXT("ours") : TEXT("left to the shelving"));
}

void S47MidnightStaffRoom::BuildPartsRacks(const FBuilder& B)
{
	const double F = Floor;
	// D320: as the back rooms' fallback (3A's shelving owns the store) the racks bring their own blocks, named apart from the room's
	if (!OwnPartsStore)
	{
		B.Block(7969.87, 7972.83, 2087.045, North, TEXT("fallback-parts-north"));
		B.Block(7972.47, East, 2079.17, 2083.43, TEXT("fallback-parts-east"));
	}
	// The north rack, shortened to the parts store (its labels as before), the new rack south of door 6 and the core-returns cage.
	auto Rack = [&](double X0, double X1, double Z0, double Z1, const TArray<const TCHAR*>& Names, bool bAlongX)
	{
		const double Run = bAlongX ? X1 - X0 : Z1 - Z0;
		const int32 Posts = FMath::Max(2, FMath::CeilToInt(Run / 1.2) + 1);
		for (int32 I = 0; I < Posts; ++I)
		{
			const double T = double(I) / (Posts - 1);
			for (double Side : { 0., 1. })
			{
				const double X = bAlongX ? FMath::Lerp(X0, X1, T) : FMath::Lerp(X0, X1, Side);
				const double Z = bAlongX ? FMath::Lerp(Z0, Z1, Side) : FMath::Lerp(Z0, Z1, T);
				B.Box({ X, F + 1.035, Z }, { .045, 2.07, .045 }, TEXT("SteelDark"), true);
			}
		}
		for (double H : { .17, .75, 1.30, 1.88 }) B.Box({ (X0 + X1) * .5, F + H, (Z0 + Z1) * .5 }, { X1 - X0, .045, Z1 - Z0 }, TEXT("Galv"), true);
		for (int32 I = 0; I < Names.Num(); ++I)
		{
			const double T = (I + .5) / Names.Num();
			const FVector At = bAlongX ? FVector(FMath::Lerp(X0, X1, T), F + 1.44, (Z0 + Z1) * .5) : FVector((X0 + X1) * .5, F + 1.44, FMath::Lerp(Z0, Z1, T));
			const TCHAR* Paint = I == 0 ? TEXT("PackRed") : I == 1 ? TEXT("BagBrown") : TEXT("PackGreen");
			for (int32 J = -1; J <= 1; ++J)
				B.Box(At + (bAlongX ? FVector(J * .27, 0, 0) : FVector(0, 0, J * .27)), { .22, .23, .22 }, Paint, false);
			B.Box(At + FVector(0, -.55, 0), bAlongX ? FVector(.70, .25, .30) : FVector(.30, .25, .70), TEXT("BagBrown"), false);
			const FVector Front = bAlongX ? FVector(At.X, F + 1.25, Z0 - .02) : FVector(X0 - .02, F + 1.25, At.Z);
			B.Label(Names[I], Front, bAlongX ? -90 : 0, 5.4f);
		}
	};
	Rack(7969.90, 7972.80, 2087.07, 2087.83, { TEXT("OIL FILTERS"), TEXT("V-BELTS"), TEXT("SPARK PLUGS") }, true);
	Rack(7972.50, 7972.93, 2079.20, 2083.40, { TEXT("FUSES"), TEXT("HOSES"), TEXT("BULBS") }, false);
}

void S47MidnightStaffRoom::BuildCoreReturns(const FBuilder& B)
{
	const double F = Floor;
	for (double X : { 7970.20, 7971.40 }) for (double Z : { South + .03, 2078.80 }) B.Box({ X, F + .50, Z }, { .03, 1.00, .03 }, TEXT("Galv"), true);
	for (double H : { .05, .50, .98 })
	{
		B.Box({ 7970.80, F + H, 2078.80 }, { 1.20, .02, .02 }, TEXT("Galv"), false);
		for (double X : { 7970.20, 7971.40 }) B.Box({ X, F + H, 2078.42 }, { .02, .02, .76 }, TEXT("Galv"), false);
	}
	B.Box({ 7970.80, F + .52, 2078.80 }, { 1.18, .92, .004 }, TEXT("SteelDark"), true);
	B.Box({ 7970.70, F + .25, 2078.40 }, { .40, .30, .35 }, TEXT("BagBrown"), false);
	B.Label(TEXT("CORE  RETURNS"), { 7970.80, F + 1.10, 2078.83 }, 90, 6.f);
}

bool S47MidnightStaffRoom::Built() { return RoomState.H.LockerDoor.IsValid() && RoomState.H.Card.IsValid() && RoomState.H.Glass.IsValid(); }

const S47MidnightStaffRoom::FHandles& S47MidnightStaffRoom::Handles() { return RoomState.H; }

void S47MidnightStaffRoom::Forget() { RoomState = FRoomState(); }

bool S47MidnightStaffRoom::ExitSign(int32 I, FVector& Three, double& Yaw, TArray<USceneComponent*>& Olds)
{
	// exit_light's SM_CalicheLift_ExitSignWall: pivot on the wall plane at the box's middle, its front Unreal +Y. Over door 6 on the wall
	// at x 7972.975 facing -X (yaw 90), over the stair head on the wall at z 2078.08 facing +Z (yaw 0); 2.245 m over the floor for a
	// 2.03 m door, the stair head's 0.25 m higher as the placeholder stood
	Olds.Reset();
	if (I < 0 || I > 1) return false;
	for (const auto& C : RoomState.ExitOld[I]) if (C.IsValid()) Olds.Add(C.Get());
	if (Olds.IsEmpty()) return false;
	Three = I == 0 ? FVector(7972.975, Floor + 2.245, 2084.48) : FVector(7967.82, Floor + 2.495, 2078.08);
	Yaw = I == 0 ? 90. : 0.;
	return true;
}

void S47MidnightStaffRoom::PoseCard(bool bIn)
{
	if (UStaticMeshComponent* Card = RoomState.H.Card.Get()) Card->SetWorldLocation(S47Three::ToUE(7969.20, Floor + 1.40, bIn ? 2081.13 : 2081.78));
}

void S47MidnightStaffRoom::PoseLockerDoor(double Open)
{
	UStaticMeshComponent* Door = RoomState.H.LockerDoor.Get();
	if (!Door) return;
	// Hinged on the north edge; opens out into the staff room.
	const double Width = RowZ1 - DoubleZ0 - .02, Angle = FMath::DegreesToRadians(100. * FMath::Clamp(Open, 0., 1.));
	const FVector Hinge(RowX0 - .01, Floor + .93, RowZ1 - .01);
	const FVector Middle = Hinge + FVector(-FMath::Sin(Angle), 0, -FMath::Cos(Angle)) * Width * .5;
	Door->SetWorldLocationAndRotation(S47Three::ToUE(Middle), FRotator(0, -100. * FMath::Clamp(Open, 0., 1.), 0));
	// MODELS5: the hero unit's door on its own hinge (positive yaw opens it out, lockers.json), whichever of the two shows
	if (UStaticMeshComponent* Leaf = RoomState.Model.HeroDoor.Get()) Leaf->SetRelativeRotation(FRotator(0., HeroDoorOpenDeg * FMath::Clamp(Open, 0., 1.), 0.));
}

// ---------------------------------------------------------------- C. reading, in every mode (the back rooms' fixture hooks)

void S47MidnightStaffRoom::SetReadingBlocked(bool bBlocked) { RoomState.bReadingBlocked = bBlocked; }

int32 S47MidnightStaffRoom::SpotAtView(const FVector& EyeUE, const FVector& ForwardUE)
{
	// MODELS5: the clock's hands and the punch's motion (every mode asks for the room's reading place each frame it can prompt)
	if (UStaticMeshComponent* Hour = RoomState.Model.HandHour.Get()) StepClock(US47Main::Get(Hour));
	if (!Built() || RoomState.bReadingBlocked) return INDEX_NONE;
	const int32 Spot = FacingOf(EyeUE, ForwardUE, [](int32 I, FName& Key)
	{
		if (I >= UE_ARRAY_COUNT(Spots)) return false;
		Key = HasReading(I) ? FName(Spots[I].Mark) : NAME_None;
		return true;
	});
	return Spot == INDEX_NONE ? INDEX_NONE : SpotBase + Spot;
}

FString S47MidnightStaffRoom::SpotPrompt(int32 Fixture)
{
	const int32 Spot = Fixture - SpotBase;
	return Spot >= 0 && Spot < UE_ARRAY_COUNT(Spots) ? FString(Spots[Spot].Prompt) : FString();
}

bool S47MidnightStaffRoom::OpenSpot(US47Main* M, int32 Fixture)
{
	const int32 Spot = Fixture - SpotBase;
	if (!M || !M->UI || !Built() || RoomState.bReadingBlocked || Spot < 0 || Spot >= UE_ARRAY_COUNT(Spots) || !HasReading(Spot)) return false;
	OpenSpotList(M, Spot);
	return true;
}

bool S47MidnightStaffRoom::IsClockSpot(int32 Fixture) { return Fixture == SpotBase + ClockSpot; }

// ---------------------------------------------------------------- B. Night Shift gameplay

FS47MidnightStaffRoom::~FS47MidnightStaffRoom() { Clear(); }

FS47MidnightStaffRoom* FS47MidnightStaffRoom::Current() { using namespace S47MidnightStaffRoom; return ActiveRoom && ActiveRoom->bActive ? ActiveRoom : nullptr; }

AS47Walker* FS47MidnightStaffRoom::Clerk() const { return M.IsValid() ? M->Player.Get() : nullptr; }

void FS47MidnightStaffRoom::Start(US47Main* Main)
{
	using namespace S47MidnightStaffRoom; // (D320: its locals are no longer anonymous)
	Clear();
	if (!S47MidnightStaffRoom::On() || !S47MidnightStaffRoom::Built() || !Main || !Main->Player) return;
	M = Main;
	bActive = true;
	ActiveRoom = this;
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room gameplay on (time clock, end locker)"));
}

void FS47MidnightStaffRoom::Stop()
{
	Clear();
	S47MidnightStaffRoom::Tonight() = S47MidnightStaffRoom::FNight();
	S47MidnightStaffRoom::SetReadingBlocked(false);
	SetHandsBusy(false);
}

void FS47MidnightStaffRoom::Clear()
{
	using namespace S47MidnightStaffRoom; // (D320: its locals are no longer anonymous)
	if (bInLocker) LeaveLocker(true);
	bActive = bPunchedIn = bPunchedOut = bInLocker = bAwaitingPunch = false;
	InLockerFor = HunterClock = 0.; HunterPhase = HunterChecks = 0; bHunterTried = bHunterSeen = false;
	if (ActiveRoom == this) ActiveRoom = nullptr;
	M.Reset();
}

void FS47MidnightStaffRoom::Sound(const TCHAR* Name, float Gain, float Rate, const FVector& At) const
{
	if (M.IsValid() && M->Audio) M->Audio->Sfx(Name, FS47Sound{ .Gain = Gain, .Rate = Rate, .At = At });
}

bool FS47MidnightStaffRoom::SendToClock(US47Main* Main, int32 Night, const TArray<FString>& ClosedAccounts, bool bAudit, bool bCountyFloor)
{
	auto& Tonight = S47MidnightStaffRoom::Tonight();
	Tonight.Night = FMath::Max(1, Night); Tonight.bAudit = bAudit; Tonight.Dead.Reset();
	for (const FString& Account : ClosedAccounts) if (const FString Name = FS47MidnightCounter::AccountHolder(Account); !Name.IsEmpty()) Tonight.Dead.AddUnique(Name);
	FS47MidnightStaffRoom* Room = Current();
	if (!Room || bCountyFloor || !Main || !Main->Player) return false;
	FVector Stand, Aim;
	S47MidnightStaffRoom::Anchor(TEXT("StaffTimeClock"), Stand, Aim);
	Main->Player->Place(Stand.X, Stand.Z, FMath::Atan2(-(Aim.X - Stand.X), -(Aim.Z - Stand.Z)));
	Main->Player->Pitch = -.12;
	Room->bAwaitingPunch = true;
	if (Main->UI) Main->UI->Toast(TEXT("Staff room. Your card is in the OUT rack by the time clock."), 4.f);
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room shift starts at the time clock night=%d dead=%d audit=%d"), Tonight.Night, Tonight.Dead.Num(), bAudit);
	return true;
}

bool FS47MidnightStaffRoom::ClockInReach() const
{
	using namespace S47MidnightStaffRoom; // (D320: its locals are no longer anonymous)
	return bActive && !bInLocker && M.IsValid() && M->Player && Facing(M->Player->EyeUE(), M->Player->ForwardUE(), TEXT("StaffTimeClock"));
}

bool FS47MidnightStaffRoom::FacingLocker() const
{
	using namespace S47MidnightStaffRoom; // (D320: its locals are no longer anonymous)
	return bActive && M.IsValid() && M->Player && Facing(M->Player->EyeUE(), M->Player->ForwardUE(), TEXT("StaffLocker"));
}

void FS47MidnightStaffRoom::PunchIn()
{
	if (!bActive || bPunchedIn || !M.IsValid()) return;
	bPunchedIn = true; bAwaitingPunch = false;
	S47MidnightStaffRoom::PoseCard(true);
	S47MidnightStaffRoom::StartPunch(true); // MODELS5: the modelled card from the OUT rack into the throat, the lever, on to the IN rack
	const FVector At(7969.20, S47MidnightStaffRoom::Floor + 1.40, 2081.45);
	Sound(TEXT("click"), .95f, .62f, At); Sound(TEXT("metalTap"), .55f, .80f, At);
	if (M->UI) M->UI->Toast(TEXT("Ka-chunk. Your card reads IN 10:00 PM. The till is down the stair and through the stockroom."), 4.5f);
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room punch in night=%d"), S47MidnightStaffRoom::Tonight().Night);
}

void FS47MidnightStaffRoom::PunchOut()
{
	if (!bActive || !bPunchedIn || bPunchedOut || !M.IsValid()) return;
	bPunchedOut = true;
	S47MidnightStaffRoom::PoseCard(false);
	S47MidnightStaffRoom::StartPunch(false); // MODELS5
	const FVector At(7969.20, S47MidnightStaffRoom::Floor + 1.40, 2081.45);
	Sound(TEXT("click"), .95f, .58f, At); Sound(TEXT("metalTap"), .55f, .74f, At);
	if (M->UI) M->UI->Toast(TEXT("Ka-chunk. OUT 6:00 AM. Take the closing sheet to the day driver at the road-side pump."), 4.5f);
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room punch out night=%d"), S47MidnightStaffRoom::Tonight().Night);
}

bool FS47MidnightStaffRoom::HoldsRide()
{
	const FS47MidnightStaffRoom* Room = Current();
	return Room && S47MidnightStaffRoom::RideHeld(Room->bActive, Room->bPunchedIn, Room->bPunchedOut);
}

FString FS47MidnightStaffRoom::Objective(bool bTimecard, bool bClose)
{
	const FS47MidnightStaffRoom* Room = Current();
	if (!Room) return {};
	if (bTimecard && !Room->bPunchedIn && Room->bAwaitingPunch) return TEXT("Punch in at the time clock in the staff room.");
	if (bClose && HoldsRide()) return TEXT("Punch out at the time clock in the staff room, then take your closing sheet to the day driver at the road-side pump.");
	return {};
}

void FS47MidnightStaffRoom::SetHandsBusy(bool bBusy) { using namespace S47MidnightStaffRoom; RoomState.bHandsBusy = bBusy; }

FString FS47MidnightStaffRoom::Prompt(bool bThreats, bool bHideOk) const
{
	using namespace S47MidnightStaffRoom; // (D320: its locals are no longer anonymous)
	S47MidnightStaffRoom::SetReadingBlocked(bThreats); // (every mode's reading goes through the back rooms; a paper would pause a hunt)
	if (!bActive) return {};
	if (bInLocker) return TEXT("Step out of the locker");
	if (bHideOk && !RoomState.bHandsBusy && FacingLocker()) return TEXT("Hide in the end locker");
	return {};
}

bool FS47MidnightStaffRoom::Use(bool bThreats, bool bHideOk)
{
	using namespace S47MidnightStaffRoom; // (D320: its locals are no longer anonymous)
	S47MidnightStaffRoom::SetReadingBlocked(bThreats);
	if (!bActive) return false;
	if (bInLocker) { LeaveLocker(false); return true; }
	if (!bHideOk || RoomState.bHandsBusy || !FacingLocker()) return false;
	EnterLocker();
	return true;
}

void FS47MidnightStaffRoom::Step(bool bHideActive, double Dt)
{
	if (bActive && M.IsValid()) S47MidnightStaffRoom::StepClock(M.Get()); // MODELS5: the hands and the punch
	if (!bActive || !bInLocker || !M.IsValid() || !M->Player) return;
	// D320 run 1 (staff-room): the time in the locker counted only in the hunter's own steps, so a clerk who hid before the hunt (or
	// stood still in there while the hunter was elsewhere) was still "just in" at the first check and always found. Every step now.
	InLockerFor += FMath::Max(0., Dt);
	// The hide rooms switched off (a partner joined, the switch): out at once. Walked out of the locker: out where the clerk is.
	if (!bHideActive) { LeaveLocker(true); return; }
	// MODELS5: the look changed under the clerk (.Lockers switched): out, as the hide switch going off
	if (bInHero != S47MidnightStaffRoom::LockersModelShows()) { LeaveLocker(true); return; }
	// in the hero unit the eye is the modeller's camera point (1.50 m) whatever the hide's own drop
	if (bInHero) M->Player->Eye = S47MidnightStaffRoom::HeroEye + S47Sneak::HideEyeDrop * M->Player->HideK;
	FVector Stand, Aim;
	S47MidnightStaffRoom::Anchor(TEXT("StaffLockerInside"), Stand, Aim);
	if (FVector2D::Distance(FVector2D(M->Player->Pos.X, M->Player->Pos.Z), FVector2D(Stand.X, Stand.Z)) > .35) LeaveLocker(true, false);
}

void FS47MidnightStaffRoom::EnterLocker()
{
	if (!M.IsValid() || !M->Player || bInLocker) return;
	FVector Stand, Aim;
	S47MidnightStaffRoom::Anchor(TEXT("StaffLockerInside"), Stand, Aim);
	AS47Walker* P = M->Player;
	// MODELS5: the hero unit is 0.357 m inside, the clerk 0.27 m round: inside it the walk radius is HeroRadius (its hollow blocks clear
	// that), the eye at the modeller's camera point, looking out through the upper slots; both given back on the way out
	bInHero = S47MidnightStaffRoom::LockersModelShows();
	if (bInHero) { SavedRadius = P->Radius; SavedEye = P->Eye; P->Radius = S47MidnightStaffRoom::HeroRadius; P->Eye = S47MidnightStaffRoom::HeroEye; }
	P->Place(Stand.X, Stand.Z, FMath::Atan2(-(Aim.X - Stand.X), -(Aim.Z - Stand.Z)));
	P->bHideLock = true; P->Pitch = 0.;
	bInLocker = true; InLockerFor = 0.; HunterPhase = 0; bHunterTried = false;
	S47MidnightStaffRoom::PoseLockerDoor(0.);
	Sound(TEXT("door_metal"), .30f, 1.35f, FVector(S47MidnightStaffRoom::RowX0, S47MidnightStaffRoom::Floor + 1.1, 2085.05));
	if (const FString* In = S47MidnightStaffRoom::Data().Views.Find(TEXT("locker_in")); In && M->UI) M->UI->Toast(*In, 5.f);
	for (const auto* Note : S47MidnightStaffRoom::NotesAt(TEXT("locker"), S47MidnightStaffRoom::Tonight()))
		if (M->UI) M->UI->Toast(Note->Body, 6.f);
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room locker in, %.3f m from the inside stand"),
		FVector2D::Distance(FVector2D(P->Pos.X, P->Pos.Z), FVector2D(Stand.X, Stand.Z)));
}

void FS47MidnightStaffRoom::LeaveLocker(bool bQuiet, bool bPlace)
{
	if (!bInLocker) return;
	bInLocker = false;
	if (M.IsValid() && M->Player)
	{
		M->Player->bHideLock = false;
		if (bInHero) { M->Player->Radius = SavedRadius; M->Player->Eye = SavedEye; } // MODELS5: before being put at the front
		bInHero = false;
		if (bPlace)
		{
			FVector Stand, Aim;
			S47MidnightStaffRoom::Anchor(TEXT("StaffLocker"), Stand, Aim);
			M->Player->Place(Stand.X, Stand.Z, FMath::Atan2(-(Stand.X - Aim.X), -(Stand.Z - Aim.Z)));
		}
		if (!bQuiet)
		{
			Sound(TEXT("door_metal"), .30f, 1.25f, FVector(S47MidnightStaffRoom::RowX0, S47MidnightStaffRoom::Floor + 1.1, 2085.05));
			if (const FString* Out = S47MidnightStaffRoom::Data().Views.Find(TEXT("locker_out")); Out && M->UI) M->UI->Toast(*Out, 2.5f);
		}
	}
	S47MidnightStaffRoom::PoseLockerDoor(0.);
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room locker out"));
}

FS47MidnightStaffRoom::EHunter FS47MidnightStaffRoom::StepHunter(double Dt, const FVector2D& Hunter, double SinceSeen, const FVector2D& SeenAt, double& OutYaw)
{
	using namespace S47MidnightStaffRoom;
	if (!bActive) return EHunter::None;
	FVector Stand, Aim;
	Anchor(TEXT("StaffLocker"), Stand, Aim);
	const FVector2D Front(Stand.X, Stand.Z), Door(Aim.X, Aim.Z);
	const double Away = FVector2D::Distance(Hunter, Front);
	if (Away > 2.0) { HunterPhase = 0; bHunterTried = false; }
	if (!bInLocker || Away > HunterAtLocker)
	{
		if (HunterPhase == 1 && !bInLocker) HunterPhase = 0;
		return EHunter::None;
	}
	if (HunterPhase == 0)
	{
		if (bHunterTried || HunterChecks >= FS47MidnightHide::MaxChecksPerRoom) return EHunter::None;
		++HunterChecks; bHunterTried = true;
		const bool bQuiet = InLockerFor >= LockerQuietAfter;
		bHunterSeen = SinceSeen < FS47MidnightHide::SeenMemory && FVector2D::Distance(SeenAt, Front) < FS47MidnightHide::SeenNear;
		const double Chance = FS47MidnightHide::TryChance(true, bQuiet, bHunterSeen);
		double Roll = FMath::FRand();
#if !UE_BUILD_SHIPPING
		if (TryRollForTest.IsSet()) Roll = TryRollForTest.GetValue();
#endif
		const bool bTry = Roll < Chance;
		UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room locker hunter quiet=%d seen=%d chance=%.2f try=%d"), bQuiet, bHunterSeen, Chance, bTry);
		HunterPhase = bTry ? 2 : 1;
		HunterClock = bTry ? .8 : FS47MidnightHide::ListenSeconds;
		if (M.IsValid() && M->UI) M->UI->Toast(bTry ? TEXT("The locker handle turns.") : TEXT("Footsteps stop at the lockers. A long breath through the slits. Then they move on."), 3.f);
		return Busy(OutYaw, Hunter, Door);
	}
	if ((HunterClock -= Dt) > 0.) return Busy(OutYaw, Hunter, Door);
	if (HunterPhase == 2)
	{
		HunterPhase = 0;
		Sound(TEXT("door_metal"), .55f, .9f, FVector(RowX0, Floor + 1.1, 2085.05));
		LeaveLocker(true);
		PoseLockerDoor(1.);
		UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room locker opened, clerk found"));
		return EHunter::Found;
	}
	HunterPhase = 0;
	return EHunter::None;
}

void FS47MidnightStaffRoom::HuntEnds()
{
	HunterPhase = HunterChecks = 0; bHunterTried = false; HunterClock = 0.;
	S47MidnightStaffRoom::PoseLockerDoor(0.);
}

// ---------------------------------------------------------------- self-test

void S47MidnightStaffRoom::SelfTest(TFunctionRef<void(bool, const FString&)> Check)
{
	const S47MidnightLocals40::FTestHold EightAsBefore(0); // D320 (LOCALS40): the room's notes name the eight; the county index as written for them
	// The text: loads, enough of it, every player line within the rules (bodies 40 words at most), every spot known, every condition a real local.
	const FData& D = Data();
	Check(D.Error.IsEmpty() && D.Notes.Num() >= 30, FString::Printf(TEXT("staff room: %d readable items in Config/NightShift/staffroom.json (%s)"), D.Notes.Num(), D.Error.IsEmpty() ? TEXT("ok") : *D.Error));
	TArray<FString> Locals;
	for (int32 Index : FS47MidnightCounter::FindAccounts(FString()))
	{
		FString Account, Name;
		if (FS47MidnightCounter::AccountLabel(Index).Split(TEXT("   "), &Account, &Name)) Locals.Add(Name.TrimStartAndEnd());
	}
	TArray<FString> Known = { TEXT("locker") };
	for (const FSpot& Spot : Spots) Known.Add(Spot.Id);
	TSet<FString> Ids;
	FString Fault;
	for (const FNote& N : D.Notes)
	{
		auto Note = [&](const FString& Why) { if (Fault.IsEmpty()) Fault = N.Id + TEXT(": ") + Why; };
		if (Ids.Contains(N.Id) || N.Id.IsEmpty()) Note(TEXT("id missing or twice"));
		Ids.Add(N.Id);
		if (!Known.Contains(N.Spot)) Note(TEXT("unknown spot ") + N.Spot);
		if (const FString Why = TextFault(N.Title, 12); !Why.IsEmpty()) Note(TEXT("title: ") + Why);
		if (const FString Why = TextFault(N.Body, 40); !Why.IsEmpty()) Note(TEXT("body: ") + Why);
		if (N.Title.Contains(TEXT("CALICHE COUNTY"))) Note(TEXT("the county is Socorro County"));
		for (const FPencil& Pen : N.Pencil)
		{
			if (const FString Why = TextFault(Pen.Text, 20); !Why.IsEmpty()) Note(TEXT("pencil: ") + Why);
			if (!Pen.IfDead.IsEmpty() && !Locals.Contains(Pen.IfDead)) Note(TEXT("pencil names no local: ") + Pen.IfDead);
		}
		if (N.From < 1 || N.To > 15 || N.From > N.To) Note(TEXT("nights out of the contract"));
		for (const FString& Name : { N.IfDead, N.UnlessDead }) if (!Name.IsEmpty() && !Locals.Contains(Name)) Note(TEXT("names no local: ") + Name);
	}
	for (const auto& [Key, View] : D.Views) if (const FString Why = TextFault(View, 40); !Why.IsEmpty() && Fault.IsEmpty()) Fault = TEXT("view ") + Key + TEXT(": ") + Why;
	for (const FSpot& Spot : Spots) if (const FString Why = TextFault(Spot.Prompt, 8); !Why.IsEmpty() && Fault.IsEmpty()) Fault = TEXT("prompt: ") + Why;
	Check(Fault.IsEmpty() && Locals.Num() == 8, FString::Printf(TEXT("staff room: titles, bodies (40 words), pencil lines, views and prompts keep the word rules, every condition names one of the %d locals%s%s"),
		Locals.Num(), Fault.IsEmpty() ? TEXT("") : TEXT(": "), *Fault));
	// The contract changes the room: more on the board later, a local's notes go and come with the death notice, the audit adds its own.
	FNight One, Twelve, Dead, Audit, Alive;
	One.Night = 1; Twelve.Night = 12; Dead.Night = 6; Dead.Dead = { TEXT("Lena Soto"), TEXT("Roy Bell") }; Audit.Night = 12; Audit.bAudit = true; Alive.Night = 6;
	auto Count = [&](const FNight& N) { int32 C = 0; for (const FNote& Note : D.Notes) C += Shows(Note, N); return C; };
	auto ShowsId = [&](const TCHAR* Id, const FNight& N) { for (const FNote& Note : D.Notes) if (Note.Id == Id) return Shows(Note, N); return false; };
	int32 RoyPencil = 0;
	for (const FNote& Note : D.Notes) if (Note.Id == TEXT("coffee-fund")) RoyPencil = PencilFor(Note, Dead).Num() - PencilFor(Note, Alive).Num();
	Check(Count(One) >= 20 && Count(Twelve) > Count(One) && Count(Audit) > Count(Twelve)
		&& ShowsId(TEXT("pie-tins"), Alive) && !ShowsId(TEXT("pie-tins"), Dead) && ShowsId(TEXT("notice-lena"), Dead) && !ShowsId(TEXT("notice-lena"), Alive) && RoyPencil == 1,
		FString::Printf(TEXT("staff room: %d items on night 1, %d on night 12, %d with the audit; Lena's tins go and her notice comes with her death, Roy's cup gets its pencil line"), Count(One), Count(Twelve), Count(Audit)));
	// Every other mode reads the room as after the contract: night 15, no audit, no death list.
	const FNight Other;
	bool bQuiet = Other.Night == 15 && !Other.bAudit && Other.Dead.IsEmpty();
	for (const FNote& Note : D.Notes)
	{
		if (!Shows(Note, Other)) continue;
		bQuiet &= !Note.bAudit && Note.IfDead.IsEmpty() && !Note.Id.StartsWith(TEXT("notice-"));
		bQuiet &= PencilFor(Note, Other).Num() == Note.Pencil.FilterByPredicate([](const FPencil& P) { return P.IfDead.IsEmpty() && !P.bAudit; }).Num();
	}
	Check(bQuiet && ShowsId(TEXT("operator-wanted"), Other) && ShowsId(TEXT("calendar-may"), Other) && ShowsId(TEXT("radio-flyer"), Other) && !ShowsId(TEXT("audit-notice"), Other),
		FString::Printf(TEXT("staff room outside Night Shift: %d items as after night 15, no audit, no death notice, no dead local's line; the operator notice, the May page and the flyer stay"), Count(Other)));
	// The anchors: every stand on the floor of the room and clear of every block, every aim inside the room's walls.
	const TArray<FS47Rect> Blocked = Rects();
	FString Bad;
	for (const FName& Name : AnchorNames())
	{
		FVector Stand, Aim;
		AnchorFor(Name, false, false, Stand, Aim); // (today's look; the modelled one below)
		const FString Key = Name.ToString();
		if (Key == TEXT("StaffWindowOutside")) { if (Stand.X >= WallOut - 1. || !IsWindowSpot(FVector2D(Stand.X, Stand.Z))) Bad = Key; continue; }
		// (inside the locker, the two seats and the lamp over the table are places, not stands)
		const bool bInside = Key == TEXT("StaffLockerInside") || Key == TEXT("StaffReliefChair") || Key == TEXT("StaffWindowChair") || Key == TEXT("StaffLamp");
		const FVector2D S(Stand.X, Stand.Z);
		bool bClear = InRoom(S);
		for (const FS47Rect& R : Blocked) bClear &= bInside || S.X < R.MinX - .2 || S.X > R.MaxX + .2 || S.Y < R.MinZ - .2 || S.Y > R.MaxZ + .2;
		const bool bAim = Aim.X > West - .15 && Aim.X < East + .15 && Aim.Z > South - .1 && Aim.Z < North + .1;
		if ((!bClear || !bAim) && Bad.IsEmpty()) Bad = Key;
	}
	Check(Bad.IsEmpty(), FString::Printf(TEXT("staff room: %d named anchors inside the room, every stand clear of the furniture by 0.2 m%s%s"), AnchorNames().Num(), Bad.IsEmpty() ? TEXT("") : TEXT(": "), *Bad));
	// The clerk (0.27 m) fits inside the double locker at its inside stand: nothing pushes it out when it is put there.
	{
		FVector Stand, Aim;
		AnchorFor(TEXT("StaffLockerInside"), false, false, Stand, Aim);
		double Nearest = 10.;
		for (const FS47Rect& R : Blocked)
		{
			const double DX = FMath::Max3(R.MinX - Stand.X, 0., Stand.X - R.MaxX), DZ = FMath::Max3(R.MinZ - Stand.Z, 0., Stand.Z - R.MaxZ);
			Nearest = FMath::Min(Nearest, FMath::Sqrt(DX * DX + DZ * DZ));
		}
		Check(Nearest > .275 && Stand.X > RowX0 && Stand.X < RowX1 - DoubleBack, FString::Printf(TEXT("staff room: the inside stand is %.2f m behind the locker front and %.3f m from the nearest block (the clerk is 0.27 m)"), Stand.X - RowX0, Nearest));
	}
	// The loop round the locker row and the way to door 6: 0.9 m clear on every leg, 1.2 m where two can meet (the aisles).
	const FVector2D Stair(7967.82, 2079.30), SW(7968.70, 2080.05), NW(7968.70, 2086.27), NE(7971.00, 2086.27), SE(7971.00, 2080.05), Door6(7972.27, 2084.48), Door6Aisle(7971.00, 2084.48);
	bool Loop = true;
	for (const auto& [A, B] : TArray<TPair<FVector2D, FVector2D>>{ { Stair, SW }, { SW, NW }, { NW, NE }, { NE, SE }, { SE, SW }, { Door6Aisle, Door6 } })
		Loop &= FS47ThreatNavigation::SegmentClear(A, B, Blocked, .45);
	const bool Aisles = FS47ThreatNavigation::SegmentClear(NE, SE, Blocked, .6) && FS47ThreatNavigation::SegmentClear(SE, SW, Blocked, .6)
		&& FS47ThreatNavigation::SegmentClear(NW, NE, Blocked, .55);
	// The service routes round the row's north end (S47MidnightTest waypoints, the hunter's seeds): door 6 to the stair head.
	bool Round = true;
	const FVector2D Route[] = { { 7972.22, 2084.48 }, NE, NW, SW, { 7967.82, 2079.08 } };
	for (int32 I = 0; I + 1 < UE_ARRAY_COUNT(Route); ++I) Round &= FS47ThreatNavigation::SegmentClear(Route[I], Route[I + 1], Blocked, .28);
	// The stair landing and door 6's swing stay free.
	bool Free = true;
	for (const FS47Rect& R : Blocked)
	{
		Free &= R.MaxX <= 7966.9 || R.MinX >= 7968.7 || R.MinZ >= 2079.3;
		Free &= R.MaxX <= 7971.70 || R.MaxZ <= 2083.80 || R.MinZ >= 2085.15;
	}
	Check(Loop && Aisles && Round && Free, TEXT("staff room: the loop stair, staff room, north passage, parts store, back to the stair and on to door 6 is 0.9 m clear on every leg, 1.2 m in the aisles (1.1 m north); the service route door 6, north end, stair head clears the clerk; the stair landing and door 6's swing free"));
	// MODELS5 (.Lockers): the modelled row keeps the same loop, route, landing and door swing; ten units of 0.36 m fill LockersZ0..RowZ1;
	// the hero's inside stand is inside its hollow and clear of its walls by the walk radius it gets there; its front stand and every
	// moved anchor clear of the furniture as today's
	{
		const TArray<FS47Rect> ModelBlocked = RectsFor(true);
		bool MLoop = true, MRound = true, MFree = true;
		for (const auto& [A, B] : TArray<TPair<FVector2D, FVector2D>>{ { Stair, SW }, { SW, NW }, { NW, NE }, { NE, SE }, { SE, SW }, { Door6Aisle, Door6 } })
			MLoop &= FS47ThreatNavigation::SegmentClear(A, B, ModelBlocked, .45);
		for (int32 I = 0; I + 1 < UE_ARRAY_COUNT(Route); ++I) MRound &= FS47ThreatNavigation::SegmentClear(Route[I], Route[I + 1], ModelBlocked, .28);
		for (const FS47Rect& R : ModelBlocked) { MFree &= R.MaxX <= 7966.9 || R.MinX >= 7968.7 || R.MinZ >= 2079.3; MFree &= R.MaxX <= 7971.70 || R.MaxZ <= 2083.80 || R.MinZ >= 2085.15; }
		FVector In, InAim, Front, FrontAim;
		AnchorFor(TEXT("StaffLockerInside"), true, false, In, InAim);
		AnchorFor(TEXT("StaffLocker"), true, false, Front, FrontAim);
		double Nearest = 10.;
		for (const FS47Rect& R : ModelBlocked)
		{
			const double DX = FMath::Max3(R.MinX - In.X, 0., In.X - R.MaxX), DZ = FMath::Max3(R.MinZ - In.Z, 0., In.Z - R.MaxZ);
			Nearest = FMath::Min(Nearest, FMath::Sqrt(DX * DX + DZ * DZ));
		}
		bool FrontClear = true;
		for (const FS47Rect& R : ModelBlocked) FrontClear &= Front.X < R.MinX - .2 || Front.X > R.MaxX + .2 || Front.Z < R.MinZ - .2 || Front.Z > R.MaxZ + .2;
		Check(MLoop && MRound && MFree && FMath::IsNearlyEqual(LockersZ0 + 10 * UnitW, RowZ1, 1e-9) && Nearest > HeroRadius + .005 && In.X > RowX0 && In.X < RowX1 - HeroWall
			&& In.Z > HeroZ0 + HeroWall && In.Z < RowZ1 - HeroWall && FrontClear && FMath::Abs(Front.Z - In.Z) < 1e-9 && HeroRadius < .27,
			FString::Printf(TEXT("staff room, modelled row: ten units of %.2f m fill %.2f..%.2f; the loop, the service route, the landing and door 6's swing as today; the hero's inside stand %.2f m behind its front, %.3f m from its hollow's walls (walk radius %.2f inside), its front stand clear"),
				UnitW, LockersZ0, RowZ1, In.X - RowX0, Nearest, HeroRadius));
	}
	// MODELS5 (.TimeClock): the clock's back plate and both racks on the board's west face (BoardZ0..LockersZ0) with 2 cm to spare and
	// 5 cm between them (the modeller's fit problem: 0.29 + 0.12 m do not fit the row's 0.45 m end, they fit the 0.90 m board); the punch
	// stand moved with the clock and clear; the hands' tips (sin v, 0, cos v) for v = 0, 90, 180, 270, and 22:30 is 315 and 180 degrees;
	// the lever's knob at the modeller's rest and pulled centres; the punch's legs in order, the lever at rest before and after
	{
		const double ClockLo = ClockZ - ClockPlateW * .5, ClockHi = ClockZ + ClockPlateW * .5;
		const bool bFit = RackInZ - RackW * .5 >= BoardZ0 + .02 && RackOutZ + RackW * .5 <= LockersZ0 - .02 && RackInZ + RackW * .5 + .05 <= ClockLo && ClockHi + .05 <= RackOutZ - RackW * .5
			&& ClockUp + .148 < 2.20 && RackUp + .80 < 2.20;
		FVector Stand, Aim;
		AnchorFor(TEXT("StaffTimeClock"), false, true, Stand, Aim);
		bool bStand = InRoom(FVector2D(Stand.X, Stand.Z)) && FMath::IsNearlyEqual(Aim.Z, ClockZ, 1e-9) && FMath::IsNearlyEqual(Stand.Z, ClockZ, 1e-9);
		for (const FS47Rect& R : RectsFor(true)) bStand &= Stand.X < R.MinX - .2 || Stand.X > R.MaxX + .2 || Stand.Z < R.MinZ - .2 || Stand.Z > R.MaxZ + .2;
		bool bHands = true;
		for (const double V : { 0., 90., 180., 270., 37.5 })
		{
			const double R = FMath::DegreesToRadians(V);
			bHands &= ClockHandQuat(V).RotateVector(FVector::UpVector).Equals(FVector(FMath::Sin(R), 0., FMath::Cos(R)), 1e-6);
		}
		double H = 0., Mi = 0.;
		ClockHandAngles(22.5, H, Mi);
		bHands &= FMath::IsNearlyEqual(H, 315., 1e-6) && FMath::IsNearlyEqual(Mi, 180., 1e-6);
		ClockHandAngles(6., H, Mi);
		bHands &= FMath::IsNearlyEqual(H, 180., 1e-6) && FMath::IsNearlyEqual(Mi, 0., 1e-6);
		// (time_clock.json lever: pivot (13, 8.5, -11) cm, knob (13.9, 18.832, -6.182) at rest and (13.9, 18.373, -16.7) pulled; the knob
		// 11.4 cm out along +Y with the lever square)
		const FVector Pivot(13., 8.5, -11.), Knob0(.9, FVector2D(10.332, 4.818).Size(), 0.);
		const bool bLever = (Pivot + ClockLeverQuat(-25.).RotateVector(Knob0)).Equals(FVector(13.9, 18.832, -6.182), .15)
			&& (Pivot + ClockLeverQuat(30.).RotateVector(FVector(.9, FVector2D(9.873, 5.7).Size(), 0.))).Equals(FVector(13.9, 18.373, -16.7), .15);
		int32 Leg = 0, Last = -1;
		double K = 0., Lev = 0., MaxLev = -90.;
		bool bLegs = true;
		for (double T = 0.; T <= PunchSeconds + .05; T += .01) { PunchPose(T, Leg, K, Lev); bLegs &= Leg >= Last && K >= 0. && K <= 1.; Last = Leg; MaxLev = FMath::Max(MaxLev, Lev); }
		PunchPose(0., Leg, K, Lev); bLegs &= Lev == -25.;
		PunchPose(PunchSeconds + .01, Leg, K, Lev); bLegs &= Leg == 4 && Lev == -25. && FMath::IsNearlyEqual(MaxLev, 30., .5);
		const FVector CardUp = FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-3.521)).RotateVector(FVector::UpVector);
		Check(bFit && bStand && bHands && bLever && bLegs && CardUp.Equals(FVector(0., .0614, .9981), .001),
			FString::Printf(TEXT("staff room, modelled clock: plate %.3f..%.3f and racks at %.2f and %.2f on the board %.2f..%.2f; the punch stand at z %.2f clear; hands, lever knob, punch legs and the card's tilt as the modeller's numbers"),
				ClockLo, ClockHi, RackInZ, RackOutZ, BoardZ0, LockersZ0, Stand.Z));
	}
	// The window: the wall pieces close everything but the opening (0.9 x 1.0 m, sill 1.10 m); a figure outside shows head and shoulders.
	double Span = 0.;
	for (const FWallPiece& P : WestWallPieces(4.05, 10.823)) if (P.Bottom <= 4.05 + 1e-6 && P.Top >= 10.823 - 1e-6) Span += P.Z1 - P.Z0;
	double HeadNear = 0., ShoulderNear = 0., HeadLow = 0., ShoulderLow = 0., HeadWin = 0., ShoulderWin = 0.;
	const double Near = PickWindowX([](double) { return 5.446; }, HeadNear, ShoulderNear);        // the yard at the shop floor's level
	const double Low = PickWindowX([](double) { return 4.90; }, HeadLow, ShoulderLow);            // and half a metre lower
	SightOverSill(7966.30, Near, 5.446, OutsideHead, HeadWin, ShoulderWin);                        // from the window stand
	Check(FMath::IsNearlyEqual(Span + (WindowZ1 - WindowZ0), (North - .17) - Divide, 1e-6) && WindowSill <= 1.15 && WindowHead - WindowSill >= .95
		&& IsWindowSpot(FVector2D(Near, WindowOutside.Y)) && IsWindowSpot(FVector2D(Low, WindowOutside.Y)) && !InRoom(FVector2D(Low, WindowOutside.Y))
		&& HeadNear >= .10 && ShoulderNear >= 0. && HeadLow >= .10 && ShoulderLow >= 0. && HeadWin >= HeadNear && Low <= Near,
		FString::Printf(TEXT("staff room: the west wall is whole but for the window; a 1.55 m head outside shows from the table %.2f m over the sill (shoulders %.2f) at x %.2f with the yard at 5.45, %.2f (%.2f) at x %.2f with it at 4.90; from the window stand %.2f (%.2f)"),
			HeadNear, ShoulderNear, Near, HeadLow, ShoulderLow, Low, HeadWin, ShoulderWin));
	// The locker by the hide rooms' rules, and the ride.
	Check(FS47MidnightHide::TryChance(true, true, false) < FS47MidnightHide::TryChance(true, false, false) && FS47MidnightHide::TryChance(true, true, true) == 1.
		&& RideHeld(true, true, false) && !RideHeld(true, true, true) && !RideHeld(false, true, false) && !RideHeld(true, false, false),
		TEXT("staff room: still in the locker lowers the hunter's try, seen going in it always tries; the day driver waits only for a punched-in clerk who has not punched out"));
	// The reading places: one prompt each, the clock read through the fixture index the time clock's gameplay also faces.
	Check(SpotPrompt(SpotBase + WindowSpot) == TEXT("Look out of the window") && IsClockSpot(SpotBase + ClockSpot) && SpotPrompt(SpotBase - 1).IsEmpty() && SpotPrompt(SpotBase + UE_ARRAY_COUNT(Spots)).IsEmpty(),
		FString::Printf(TEXT("staff room: %d reading places behind the back rooms' fixture index %d"), int32(UE_ARRAY_COUNT(Spots)), SpotBase));
}

// ---------------------------------------------------------------- the routes

#if !UE_BUILD_SHIPPING
namespace S47MidnightStaffRoomLocal // (D320: named, see above)
{
	// Walks the clerk along fixed legs with the walker's own test input (no teleport). True when the last leg is reached.
	struct FRouteWalk
	{
		TArray<FVector2D> Legs;
		FVector2D Last = FVector2D::ZeroVector;
		double Still = 0.;
		void Go(TArray<FVector2D> To) { Legs = MoveTemp(To); Still = 0.; }
		// -1 stalled, 0 walking, 1 there
		int32 Step(AS47Walker* W, double Dt)
		{
			const FVector2D Here(W->Pos.X, W->Pos.Z);
			while (Legs.Num() > 1 && FVector2D::Distance(Here, Legs[0]) < .12) Legs.RemoveAt(0);
			if (Legs.IsEmpty() || FVector2D::Distance(Here, Legs[0]) < .07) { Legs.Reset(); W->TestMove.Reset(); W->bTestRun = false; return 1; }
			if (FVector2D::Distance(Here, Last) > .05) { Last = Here; Still = 0.; }
			else if ((Still += Dt) > 8.) { W->TestMove.Reset(); return -1; }
			const FVector2D D = Legs[0] - Here;
			W->Yaw = FMath::Atan2(-D.X, -D.Y); W->Pitch = -.08; W->bTestRun = false;
			W->TestMove = FVector2D(0., -FMath::Clamp(D.Size() / (FMath::Max(Dt, .012) * W->Speed), .1, 1.));
			return 0;
		}
	};

	void FaceMark(AS47Walker* W, FName Key)
	{
		FVector Stand, Aim;
		if (!S47MidnightStaffRoom::Anchor(Key, Stand, Aim)) return;
		const FVector D = Aim - FVector(W->Pos.X, W->FloorY + W->Eye, W->Pos.Z);
		W->Yaw = FMath::Atan2(-D.X, -D.Z);
		W->Pitch = FMath::Atan2(D.Y, FVector2D(D.X, D.Z).Size());
	}

	double FromMark(AS47Walker* W, FName Key)
	{
		FVector Stand, Aim;
		S47MidnightStaffRoom::Anchor(Key, Stand, Aim);
		return FVector2D::Distance(FVector2D(W->Pos.X, W->Pos.Z), FVector2D(Stand.X, Stand.Z));
	}

	// The window's opening and wall, by the same sight trace the glimpse uses (true: the line is blocked).
	bool SightBlocked(US47Main* M, double Z)
	{
		using namespace S47MidnightStaffRoom;
		const FVector Eye = S47Three::ToUE(7966.30, Floor + 1.62, 2084.15), Out = S47Three::ToUE(WallOut - .9, Floor + 1.55, Z);
		FHitResult Hit;
		return FS47MidnightStation::VisibleSurface(M, Eye, Out, Hit, true);
	}

	int32 StaffColliders(US47Main* M)
	{
		int32 N = 0;
		if (M && M->Web) for (const FS47Rect& R : M->Web->Colliders()) N += R.bEnabled && R.Id.Contains(TEXT(":staff-")) && !R.Id.Contains(TEXT(":staff-fallback-")); // (D320: 3A's absent-mesh fallback racks)
		return N;
	}

	void RouteShot(const TCHAR* Name)
	{
		FString Dir;
		if (!FParse::Value(FCommandLine::Get(), TEXT("S47MidnightShots="), Dir)) Dir = FPaths::ProjectSavedDir() / TEXT("StaffRoom");
		if (Dir.StartsWith(TEXT("/tmp/")) || Dir.StartsWith(FPaths::ProjectSavedDir())) FScreenshotRequest::RequestScreenshot(Dir / (FString(Name) + TEXT(".png")), true, false);
	}
}

bool S47MidnightStaffRoom::RouteStep(US47Main* M, double Dt, TFunctionRef<bool(bool)> Close)
{
	static const bool bRoute = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightStaffRoomTest"));
	if (!bRoute || !M) return false;
	static int32 Step = 0, Reads = 0, BoardItems = 0;
	static double Clock = 0., Next = 0.;
	static FRouteWalk Walk;
	static FString RouteNotes;
	Clock += Dt;
	if (Step < 0 || Clock < Next) return true;
	auto Fail = [&](const FString& Why)
	{
		if (M->Player) M->Player->TestMove.Reset();
		UE_LOG(LogS47StaffRoom, Error, TEXT("S47 Midnight staff room FAIL: %s (step %d)"), *Why, Step);
		Step = -1; FPlatformMisc::RequestExitWithStatus(false, 1);
	};
	if (Clock > 240.) { Fail(TEXT("timed out")); return true; }
	FS47MidnightStaffRoom* Room = FS47MidnightStaffRoom::Current();
	AS47Walker* W = M->Player;
	if (Step >= 2 && (!Room || !W || !M->Midnight)) { Fail(TEXT("the staff room's gameplay went away")); return true; }
	auto Walking = [&](int32 Then, const TCHAR* Face) -> bool
	{
		const int32 R = Walk.Step(W, Dt);
		if (R < 0) { Fail(FString::Printf(TEXT("the clerk stalled at %.2f/%.2f"), W->Pos.X, W->Pos.Z)); return true; }
		if (R == 0) return true;
		FaceMark(W, Face);
		Step = Then; Next = Clock + .5;
		return true;
	};
	const FString Said = M->Midnight ? M->Midnight->Prompt() : FString();
	switch (Step)
	{
	case 0:
	{
		FString Dir;
		FParse::Value(FCommandLine::Get(), TEXT("UserDir="), Dir);
		if (!Dir.StartsWith(TEXT("/tmp/"))) { Fail(TEXT("requires an isolated /tmp/ profile")); return true; }
		if (M->Mode != US47Main::EMode::Title || !M->Flow->SelectMidnightFromTitleForTest()) return true;
		Step = 1; Next = Clock + 1.;
		return true;
	}
	case 1:
		// The night opens in the staff room: the clerk at the time clock, the card not opened at the counter, the punch the objective.
		if (!Room || !M->Midnight || !W || M->UI->Modal()) { if (Clock > 45.) Fail(TEXT("the staff room was not active or the card opened at start")); return true; }
		if (FS47MidnightStaffRoom::Objective(true, false).IsEmpty() || FromMark(W, TEXT("StaffTimeClock")) > .3) { Fail(TEXT("no punch-in objective or the clerk is not at the clock")); return true; }
		RouteShot(TEXT("staff-room-clock"));
		FaceMark(W, TEXT("StaffTimeClock"));
		Step = 2; Next = Clock + .6;
		return true;
	case 2:
		if (Said != TEXT("Punch in at the time clock")) { Fail(TEXT("clock prompt was '") + Said + TEXT("'")); return true; }
		M->Midnight->Use();
		if (!M->UI->Modal()) { Fail(TEXT("the time clock did not open the timecard")); return true; }
		Step = 3; Next = Clock + .6;
		return true;
	case 3:
		if (!FS47CaseFieldTest::ClickVisibleButton(M, TEXT("Clock in"))) { Fail(TEXT("no Clock in on the card")); return true; }
		Step = 4; Next = Clock + .6;
		return true;
	case 4:
		if (!Room->PunchedIn() || M->UI->Modal()) { Fail(TEXT("the card was not punched in")); return true; }
		Walk.Go({ { 7966.65, 2081.10 } });
		Step = 5;
		return true;
	case 5: return Walking(6, TEXT("StaffBoard"));
	case 6:
		// The board through the back rooms' fixture (the same hook every mode reads with).
		if (!Said.StartsWith(TEXT("Read the staff notice board"))) { Fail(TEXT("board prompt was '") + Said + TEXT("'")); return true; }
		BoardItems = NotesAt(TEXT("board"), Tonight()).Num();
		Reads = RoomState.Reads;
		M->Midnight->Use();
		if (!M->UI->Modal() || RoomState.Reads == Reads) { Fail(TEXT("the board did not open")); return true; }
		RouteShot(TEXT("staff-room-board"));
		M->UI->Close();
		Walk.Go({ { 7968.70, 2082.00 }, { 7968.70, 2084.30 }, { 7968.75, 2085.05 } });
		Step = 7; Next = Clock + .4;
		return true;
	case 7: return Walking(8, TEXT("StaffLocker"));
	case 8:
	{
		if (Said != TEXT("Hide in the end locker")) { Fail(TEXT("locker prompt was '") + Said + TEXT("'")); return true; }
		M->Midnight->Use();
		const double Off = FromMark(W, TEXT("StaffLockerInside"));
		if (!Room->InLocker() || !W->bHideLock || Off > .1) { Fail(FString::Printf(TEXT("not in the locker (in %d, low %d, %.3f m from the inside stand)"), Room->InLocker(), W->bHideLock, Off)); return true; }
		RouteNotes = FString::Printf(TEXT("in the locker %.3f m from its stand"), Off);
		// still in there past the hide rooms' quiet time (LockerQuietAfter): a clerk who just slammed the door in is always tried
		Step = 9; Next = Clock + LockerQuietAfter + .5;
		return true;
	}
	case 9:
	{
		// The hunter at the locker front by the hide rooms' rules: a listen (forced roll high) leaves the clerk in; a try (forced low) opens it.
		FVector Stand, Aim;
		Anchor(TEXT("StaffLocker"), Stand, Aim);
		const FVector2D Front(Stand.X, Stand.Z), Far(7990., 2060.);
		double Yaw = 0.;
		if (Room->InLockerForTest() < LockerQuietAfter) { Fail(FString::Printf(TEXT("only %.2f s counted in the locker after %.1f s waiting (the station step did not count it)"), Room->InLockerForTest(), LockerQuietAfter + .5)); return true; }
		Room->TryRollForTest = .99;
		bool bListened = false;
		for (int32 I = 0; I < 40; ++I)
		{
			const auto R = Room->StepHunter(.1, Front, 99., Far, Yaw);
			if (R == FS47MidnightStaffRoom::EHunter::Busy) bListened = true;
			if (R == FS47MidnightStaffRoom::EHunter::None && bListened) break;
			if (R == FS47MidnightStaffRoom::EHunter::Found) { Fail(TEXT("the hunter opened the locker on a listen")); return true; }
		}
		if (!bListened || !Room->InLocker()) { Fail(TEXT("the hunter did not stop and listen, or the clerk left")); return true; }
		RouteNotes += FString::Printf(TEXT(", %.1f s still in the locker"), Room->InLockerForTest());
		Room->HuntEnds();
		Room->TryRollForTest = 0.;
		bool bFound = false;
		for (int32 I = 0; I < 40 && !bFound; ++I) bFound = Room->StepHunter(.1, Front, 99., Far, Yaw) == FS47MidnightStaffRoom::EHunter::Found;
		Room->TryRollForTest.Reset();
		const double Out = FromMark(W, TEXT("StaffLocker"));
		if (!bFound || Room->InLocker() || W->bHideLock || Out > .1) { Fail(FString::Printf(TEXT("the hunter's try did not pull the clerk out to the locker front (found %d, %.3f m)"), bFound, Out)); return true; }
		RouteShot(TEXT("staff-room-locker-open"));
		Room->HuntEnds();
		RouteNotes += FString::Printf(TEXT(", the hunter listened and moved on, then tried the door and pulled the clerk out %.3f m from the front"), Out);
		Walk.Go({ { 7967.20, 2084.60 }, { 7966.30, 2084.15 } });
		Step = 10; Next = Clock + .5;
		return true;
	}
	case 10: return Walking(11, TEXT("StaffWindow"));
	case 11:
	{
		FVector2D Spot = FVector2D::ZeroVector;
		const FVector2D Clerk(W->Pos.X, W->Pos.Z);
		if (Said != TEXT("Look out of the window")) { Fail(TEXT("window prompt was '") + Said + TEXT("'")); return true; }
		M->Midnight->Use();
		if (!M->UI->Modal() || !WindowGlimpseSpot(Clerk, Spot) || !IsWindowSpot(Spot)) { Fail(TEXT("the window did not open or give its glimpse spot")); return true; }
		if (SightBlocked(M, (WindowZ0 + WindowZ1) * .5) || !SightBlocked(M, WindowZ0 - .8)) { Fail(TEXT("the window is not open to sight, or the wall beside it is")); return true; }
		double Head = 0., Shoulder = 0.;
		const double Ground = W->GroundAt(Spot.X, Spot.Y, Floor);
		SightOverSill(7966.30, Spot.X, Ground, OutsideHead, Head, Shoulder);
		RouteNotes += FString::Printf(TEXT(", looked out (glimpse spot %.2f,%.2f, yard %.3f, a 1.55 m head %.2f m over the sill from here)"), Spot.X, Spot.Y, Ground, Head);
		RouteShot(TEXT("staff-room-window"));
		M->UI->Close();
		Close(true);
		Step = 12; Next = Clock + .5;
		return true;
	}
	case 12:
		// The close: the day driver waits for the punch out; walk back to the clock and punch out; the ride is let go.
		if (!Close(false)) { if (Clock > 200.) Fail(TEXT("the shift did not reach the close")); return true; }
		if (!FS47MidnightStaffRoom::HoldsRide() || FS47MidnightStaffRoom::Objective(false, true).IsEmpty()) { Fail(TEXT("the ride was not held for the punch out")); return true; }
		Walk.Go({ { 7967.20, 2084.60 }, { 7968.70, 2084.30 }, { 7968.70, 2082.00 }, { 7968.55, 2081.45 } });
		Step = 13;
		return true;
	case 13: return Walking(14, TEXT("StaffTimeClock"));
	case 14:
		if (Said != TEXT("Punch out at the time clock")) { Fail(TEXT("punch-out prompt was '") + Said + TEXT("'")); return true; }
		M->Midnight->Use();
		if (!Room->PunchedOut() || FS47MidnightStaffRoom::HoldsRide()) { Fail(TEXT("the punch out did not let the ride go")); return true; }
		UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight staff room PASS: punched in at the time clock, walked to the board and read it (%d items), hid in the end locker (%s), punched out at the close and the ride was let go"),
			BoardItems, *RouteNotes);
		Step = -1;
		FPlatformMisc::RequestExitWithStatus(false, 0);
		return true;
	default: return true;
	}
}

bool S47MidnightStaffRoom::FreeformRouteStep(US47Main* M, double Dt, TFunctionRef<void(bool, const FString&)> Finish)
{
	// -S47Freeform -S47FreeformTest -S47StaffRoomFreeformTest: the base game at the station. The room, its window and its blocks are
	// there, a note reads through the rear rooms' use, and nothing offers the time clock's punch or the locker's hiding place.
	static int32 Step = 0;
	static double Clock = 0., Next = 0.;
	if (!M) return true;
	Clock += Dt;
	if (Step < 0 || Clock < Next) return true;
	auto Done = [&](bool bGood, const FString& Why) { Step = -1; Finish(bGood, Why); };
	if (Clock > 150.) { Done(false, FString::Printf(TEXT("staff room: timed out at step %d"), Step)); return true; }
	FS47FreeformWorld* Field = M->Freeform ? M->Freeform->Field.Get() : nullptr;
	AS47Walker* W = M->Player;
	auto Stand = [&](const TCHAR* Key)
	{
		FVector At, Aim;
		Anchor(Key, At, Aim);
		W->Place(At.X, At.Z, 0.);
		FaceMark(W, Key);
	};
	switch (Step)
	{
	case 0:
		if (Clock < 3. || !M->IsFreeform() || !Field || !W || !M->World || M->World->bBusy) return true;
		if (M->UI->Modal()) M->UI->Close(true);
		M->World->PlaceTruck(TEXT("diner")); M->World->Enter(TEXT("diner"));
		Step = 1; Next = Clock + 1.;
		return true;
	case 1:
	{
		if (M->World->bBusy || !Built()) { if (Clock > 90.) Done(false, TEXT("staff room: the rear rooms never built the room in Freeform")); return true; }
		const int32 Blocks = StaffColliders(M);
		if (FS47MidnightStaffRoom::Current() || Blocks != S47MidnightStaffRoom::Blocks().Num())
		{ Done(false, FString::Printf(TEXT("staff room: gameplay %d, %d of %d blocks in Freeform"), FS47MidnightStaffRoom::Current() != nullptr, Blocks, S47MidnightStaffRoom::Blocks().Num())); return true; }
		if (M->UI->Modal()) M->UI->Close(true);
		Stand(TEXT("StaffBoard"));
		Step = 2; Next = Clock + .6;
		return true;
	}
	case 2:
	{
		const FString Said = Field->CalicheRearPrompt();
		const int32 Before = RoomState.Reads;
		if (!Said.StartsWith(TEXT("Read the staff notice board")) || !Field->Use(TEXT("ff:caliche-rear")) || !M->UI->Modal() || RoomState.Reads == Before)
		{ Done(false, TEXT("staff room: the board did not read in Freeform (prompt '") + Said + TEXT("')")); return true; }
		RouteShot(TEXT("staff-room-freeform-board"));
		M->UI->Close(true);
		Stand(TEXT("StaffLocker"));
		Step = 3; Next = Clock + .6;
		return true;
	}
	case 3:
	{
		const FString Said = Field->CalicheRearPrompt();
		if (Said.Contains(TEXT("Hide")) || Said.Contains(TEXT("locker"))) { Done(false, TEXT("staff room: Freeform offers the locker: '") + Said + TEXT("'")); return true; }
		Stand(TEXT("StaffTimeClock"));
		Step = 4; Next = Clock + .6;
		return true;
	}
	case 4:
	{
		const FString Said = Field->CalicheRearPrompt();
		if (Said.Contains(TEXT("Punch"))) { Done(false, TEXT("staff room: Freeform offers the punch: '") + Said + TEXT("'")); return true; }
		Stand(TEXT("StaffWindow"));
		Step = 5; Next = Clock + .8;
		return true;
	}
	case 5:
	{
		const FString Said = Field->CalicheRearPrompt();
		const bool bOpen = !SightBlocked(M, (WindowZ0 + WindowZ1) * .5), bWall = SightBlocked(M, WindowZ0 - .8);
		if (Said != TEXT("Look out of the window") || !bOpen || !bWall || !Handles().Glass.IsValid())
		{ Done(false, FString::Printf(TEXT("staff room: Freeform window prompt '%s', opening clear %d, wall solid %d"), *Said, bOpen, bWall)); return true; }
		const double Ground = W->GroundAt(WindowOutside.X, WindowOutside.Y, Floor);
		double Head = 0., Shoulder = 0.;
		const double X = PickWindowX([W](double At) { return W->GroundAt(At, WindowOutside.Y, Floor); }, Head, Shoulder);
		RouteShot(TEXT("staff-room-freeform-window"));
		Done(true, FString::Printf(TEXT("staff room in Freeform: room, glass and %d blocks built by the rear rooms, the board read, no punch or locker prompt, the window open (yard %.3f at the wall spot; a 1.55 m head at x %.2f passes %.2f m over the sill from the table)"),
			StaffColliders(M), Ground, X, Head));
		return true;
	}
	default: return true;
	}
}
#endif
