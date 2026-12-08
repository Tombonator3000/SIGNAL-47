#include "S47MidnightStaffRoom.h"
#include "S47MidnightHide.h"
#include "S47MidnightCounter.h"
#include "S47MidnightStation.h"
#include "S47MidnightShift.h"
#include "S47CaseFieldTest.h"
#include "S47ThreatNavigation.h"
#include "S47Audio.h"
#include "S47Flow.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47StaffRoom, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarCalicheStaffRoom(TEXT("s47.caliche.StaffRoom"), 1,
		TEXT("STAFF ROOM (Night Shift): the parts room becomes the staff room and parts store divided by a row of lockers, the shift starts and ends at the time clock there, readable notices, a hiding locker and a window to the rear yard (1). 0: today's parts room and today's start on the timecard, exactly."));

	const TCHAR* Tag = TEXT("midnight:staffroom");
	FS47MidnightStaffRoom* Built = nullptr;

	using namespace S47MidnightStaffRoom;

	// The banned words for player text (BRIEF-LOOP.md), checked in lower case as parts of words ("afford" counts too).
	const TCHAR* const Banned[] = { TEXT("alien"), TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("grey"), TEXT("dale"), TEXT("jeep"),
		TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("cable"), TEXT("thermos") };

	// The clock board, the lockers and the stand in front of each thing (web metres; the Aim's Y is over the floor).
	struct FMark { const TCHAR* Name; double SX, SZ; double AX, AY, AZ; };
	const FMark Marks[] = {
		// the time clock on the board's west face, the card racks either side; the clerk stands in front of it, facing east
		{ TEXT("StaffTimeClock"),   7968.55, 2081.45,  7969.21, 1.40, 2081.45 },
		{ TEXT("StaffCardRack"),    7968.55, 2081.45,  7969.27, 1.25, 2081.80 },
		{ TEXT("StaffBoard"),       7966.65, 2081.10,  7965.79, 1.50, 2081.10 },
		{ TEXT("StaffCalendar"),    7966.45, 2082.45,  7965.79, 1.55, 2082.45 },
		{ TEXT("StaffWindow"),      7966.30, 2084.15,  7965.70, 1.85, 2084.05 },
		{ TEXT("StaffFridge"),      7966.20, 2085.90,  7966.14, 1.30, 2086.52 },
		{ TEXT("StaffCoffee"),      7967.10, 2086.55,  7967.10, 1.05, 2087.55 },
		{ TEXT("StaffRadio"),       7967.95, 2086.55,  7967.95, 1.00, 2087.55 },
		{ TEXT("StaffLostFound"),   7968.55, 2086.55,  7968.60, 1.00, 2087.55 },
		{ TEXT("StaffTable"),       7967.20, 2084.40,  7967.20, .76, 2083.40 },
		{ TEXT("StaffKit"),         7966.25, 2079.15,  7966.25, 1.20, 2078.20 },
		{ TEXT("StaffLocker"),      7968.75, 2085.05,  7969.29, 1.20, 2085.05 },
		{ TEXT("StaffLockerInside"),7969.52, 2085.05,  7968.75, 1.20, 2085.05 },
		{ TEXT("StaffReliefChair"), 7967.88, 2083.40,  7967.20, .76, 2083.40 },
		{ TEXT("StaffWindowChair"), 7966.42, 2083.30,  7965.76, 1.85, 2084.05 },
		{ TEXT("StaffLockers"),     7968.75, 2083.25,  7969.30, 0.00, 2081.90 },
		{ TEXT("StaffExitBay"),     7972.27, 2084.48,  7972.93, 2.30, 2084.48 },
		{ TEXT("StaffExitStair"),   7967.82, 2079.10,  7967.82, 2.54, 2078.11 },
		{ TEXT("StaffLamp"),        7967.20, 2083.40,  7967.20, 2.60, 2083.40 },
		{ TEXT("StaffWindowOutside"),7961.70, 2084.05, 7965.70, 1.85, 2084.05 },
		{ TEXT("PartsStore"),       7971.00, 2083.00,  7972.70, 1.20, 2081.30 },
	};

	const FMark* FindMark(FName Key)
	{
		for (const FMark& Mark : Marks) if (Key == FName(Mark.Name)) return &Mark;
		return nullptr;
	}

	bool OlderRoute()
	{
		const TCHAR* Line = FCommandLine::Get();
		if (FParse::Param(Line, TEXT("S47MidnightStaffRoomTest")) || FParse::Param(Line, TEXT("S47MidnightNightAllTest")) || FParse::Param(Line, TEXT("S47StaffRoom")))
			return false;
		const FString Text(Line);
		return Text.Contains(TEXT("-S47Midnight")) || Text.Contains(TEXT("-S47CountyPair")) || Text.Contains(TEXT("-S47WestWalkLog"));
	}

	UMaterialInterface* Finish(const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Game/Free/Town/gas_station/Materials/M_%s.M_%s"), Name, Name);
		return LoadObject<UMaterialInterface>(nullptr, *Path);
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
}

// ---------------------------------------------------------------- pure parts

bool S47MidnightStaffRoom::On()
{
	if (CVarCalicheStaffRoom.GetValueOnGameThread() == 0) return false;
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
	return {
		{ RowX0, RowX1, BoardZ0, RowZ1, TEXT("lockers") },                     // the locker row with the clock board at its south end
		{ 7966.82, 7967.58, 2082.865, 2083.935, TEXT("table") },
		{ 7966.20, 7966.64, 2083.08, 2083.52, TEXT("chair-window") },           // turned to face the window
		{ 7967.66, 7968.10, 2083.18, 2083.62, TEXT("chair-relief") },           // the relief's chair, facing the table
		{ 7966.98, 7967.42, 2082.33, 2082.77, TEXT("chair-south") },
		{ 7966.60, 7968.80, 2087.30, North, TEXT("bench") },                    // coffee, radio, lost and found
		{ West, 7966.50, 2086.50, 2087.25, TEXT("fridge") },
		{ West, 7966.70, South, 2078.44, TEXT("kit") },                         // the precautions shelf in the south-west corner
		{ 7969.87, 7972.83, 2087.045, North, TEXT("parts-north") },             // the shortened parts rack
		{ 7972.47, East, 2079.17, 2083.43, TEXT("parts-east") },                // the new rack south of door 6
		{ 7970.20, 7971.40, South, 2078.80, TEXT("core-returns") },            // the returns cage on the south wall
	};
}

TArray<FS47Rect> S47MidnightStaffRoom::Rects()
{
	TArray<FS47Rect> Out;
	for (const FBlock& B : Blocks())
	{
		FS47Rect R; R.MinX = B.X0; R.MaxX = B.X1; R.MinZ = B.Z0; R.MaxZ = B.Z1; R.Id = FString(Tag) + TEXT(":") + B.Id;
		Out.Add(R);
	}
	return Out;
}

bool S47MidnightStaffRoom::Anchor(FName Key, FVector& Stand, FVector& Aim)
{
	const FMark* Mark = FindMark(Key);
	if (!Mark) return false;
	Stand = FVector(Mark->SX, Floor, Mark->SZ);
	Aim = FVector(Mark->AX, Floor + Mark->AY, Mark->AZ);
	if (Key == FName(TEXT("StaffWindowOutside"))) Stand.Y = Aim.Y = 0.; // (the yard's ground: the glimpse finds it)
	return true;
}

const TArray<FName>& S47MidnightStaffRoom::AnchorNames()
{
	static const TArray<FName> Names = [] { TArray<FName> Out; for (const FMark& Mark : Marks) Out.Add(FName(Mark.Name)); return Out; }();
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

bool S47MidnightStaffRoom::WindowGlimpseSpot(const FVector2D& Clerk, FVector2D& InOut)
{
	if (!On() || !Built || !Built->Active() || !StaffSide(Clerk)) return false;
	InOut = WindowOutside;
	return true;
}

bool S47MidnightStaffRoom::IsWindowSpot(const FVector2D& P) { return FVector2D::Distance(P, WindowOutside) < .05; }

bool S47MidnightStaffRoom::WindowSees(const FVector2D& P)
{
	// Outside the wall, and the line from the middle of the staff side through the window's opening.
	if (P.X >= WallOut) return false;
	const FVector2D Eye(7967.6, 2084.05);
	const double T = (WallOut - Eye.X) / (P.X - Eye.X);
	const double Z = Eye.Y + (P.Y - Eye.Y) * T;
	return T > 0. && T < 1. && Z > WindowZ0 && Z < WindowZ1;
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
	if (!Out.Error.IsEmpty()) UE_LOG(LogS47StaffRoom, Warning, TEXT("S47 Midnight: staff room text: %s"), *Out.Error);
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

// ---------------------------------------------------------------- the room

FS47MidnightStaffRoom::~FS47MidnightStaffRoom() { Stop(); }

FS47MidnightStaffRoom* FS47MidnightStaffRoom::Current() { return Built && Built->bBuilt ? Built : nullptr; }

void FS47MidnightStaffRoom::Start(US47Main* Main)
{
	Stop();
	if (!S47MidnightStaffRoom::On() || !Main || !Main->Web || !Main->Player) return;
	M = Main;
	Build();
	bBuilt = true;
	Built = this;
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room built: %d parts, %d blocks, %d notes (%s)"), Parts.Num(), S47MidnightStaffRoom::Blocks().Num(),
		S47MidnightStaffRoom::Data().Notes.Num(), S47MidnightStaffRoom::Data().Error.IsEmpty() ? TEXT("text ok") : *S47MidnightStaffRoom::Data().Error);
}

void FS47MidnightStaffRoom::Stop()
{
	if (bInLocker) LeaveLocker(true);
	if (M.IsValid() && M->Web)
	{
		M->Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& R) { return R.Id.StartsWith(Tag); });
	}
	for (int32 I = Parts.Num() - 1; I >= 0; --I) if (Parts[I].IsValid()) Parts[I]->DestroyComponent();
	Parts.Reset();
	for (auto& Group : Groups) Group.Reset();
	LockerDoor.Reset(); Card.Reset(); Lamp.Reset();
	bBuilt = bPunchedIn = bPunchedOut = bInLocker = bAwaitingPunch = false;
	InLockerFor = HunterClock = 0.; HunterPhase = HunterChecks = 0; bHunterTried = bHunterSeen = false;
	if (Built == this) Built = nullptr;
	M.Reset();
}

UStaticMeshComponent* FS47MidnightStaffRoom::Box(const FVector& At, const FVector& Size, const TCHAR* Material, bool bTrace, int32 Group)
{
	auto* Web = M->Web.Get();
	auto* C = NewObject<UStaticMeshComponent>(Web);
	Web->AddInstanceComponent(C);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(Web->GetRootComponent());
	C->RegisterComponent();
	C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	if (UMaterialInterface* Paint = Finish(Material)) C->SetMaterial(0, Paint);
	C->SetWorldScale3D(FVector(Size.X, Size.Z, Size.Y));
	C->SetWorldLocation(S47Three::ToUE(At));
	if (bTrace)
	{
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Parts.Add(C);
	if (Group >= 0 && Group < UE_ARRAY_COUNT(Groups)) Groups[Group].Add(C);
	return C;
}

void FS47MidnightStaffRoom::Label(const TCHAR* Words, const FVector& At, double Yaw, float Cm)
{
	auto* Web = M->Web.Get();
	auto* T = NewObject<UTextRenderComponent>(Web);
	Web->AddInstanceComponent(T);
	T->SetMobility(EComponentMobility::Movable);
	T->SetupAttachment(Web->GetRootComponent());
	T->RegisterComponent();
	T->SetText(FText::FromString(Words)); T->SetWorldSize(Cm);
	T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
	T->SetTextRenderColor(FColor(229, 219, 177));
	T->SetWorldLocationAndRotation(S47Three::ToUE(At), FRotator(0, Yaw, 0));
	Parts.Add(T);
}

void FS47MidnightStaffRoom::Build()
{
	using namespace S47MidnightStaffRoom;
	constexpr int32 GLockers = 0, GClock = 1, GExit = 2;
	const double F = Floor;
	// Walk and hunter blocks.
	M->Web->CollidersMutable(TEXT("road")).Append(Rects());

	// The locker row: six singles and the double, fronts to the west, louvres and name cards; ryggen (east) a pegboard of parts posters.
	for (int32 I = 0; I < SingleLockers; ++I)
	{
		const double Z = LockersZ0 + LockerW * (I + .5);
		Box({ (RowX0 + RowX1) * .5, F + .93, Z }, { RowX1 - RowX0, 1.86, LockerW - .012 }, TEXT("PaintBlueLift"), true, GLockers);
		for (double H : { 1.62, 1.68, 1.74, .22, .28 }) Box({ RowX0 - .004, F + H, Z }, { .008, .018, .26 }, TEXT("SteelDark"), false, GLockers);
		Box({ RowX0 - .006, F + 1.30, Z + .14 }, { .012, .10, .03 }, TEXT("Chrome"), false, GLockers);
		Box({ RowX0 - .005, F + 1.52, Z }, { .006, .05, .12 }, TEXT("Paper"), false, GLockers);
	}
	{
		const double Z0 = DoubleZ0, Z1 = RowZ1, Z = (Z0 + Z1) * .5;
		// the double: its back and sides solid, the door a separate leaf on its north hinge (opened by the hunter)
		Box({ RowX1 - .03, F + .93, Z }, { .06, 1.86, Z1 - Z0 }, TEXT("PaintBlueLift"), true, GLockers);
		for (double Side : { Z0 + .01, Z1 - .01 }) Box({ (RowX0 + RowX1) * .5, F + .93, Side }, { RowX1 - RowX0, 1.86, .02 }, TEXT("PaintBlueLift"), true, GLockers);
		Box({ (RowX0 + RowX1) * .5, F + 1.865, Z }, { RowX1 - RowX0, .02, Z1 - Z0 }, TEXT("PaintBlueLift"), false, GLockers);
		LockerDoor = Box({ RowX0 - .01, F + .93, Z }, { .02, 1.84, Z1 - Z0 - .02 }, TEXT("PaintBlueLift"), true, GLockers);
		for (double H : { 1.55, 1.61, 1.67, 1.73 }) Box({ RowX0 - .024, F + H, Z }, { .008, .016, .55 }, TEXT("SteelDark"), false, GLockers);
		Box({ RowX0 - .03, F + 1.05, Z0 + .10 }, { .02, .12, .04 }, TEXT("Chrome"), false, GLockers);
	}
	Box({ RowX1 + .006, F + 1.20, (LockersZ0 + RowZ1) * .5 }, { .012, 1.10, RowZ1 - LockersZ0 - .2 }, TEXT("BagBrown"));      // pegboard on the back
	Label(TEXT("PARTS  /  STAFF  ONLY  PAST  THIS  ROW"), { RowX1 + .02, F + 1.90, (LockersZ0 + RowZ1) * .5 }, 0, 5.f);

	// The time-clock board at the row's south end: plywood, the clock, IN and OUT racks, the card in the OUT rack until the punch.
	Box({ (RowX0 + RowX1) * .5, F + 1.10, (BoardZ0 + LockersZ0) * .5 }, { RowX1 - RowX0, 2.20, LockersZ0 - BoardZ0 }, TEXT("WoodTop"), true);
	Box({ 7969.21, F + 1.40, 2081.45 }, { .18, .40, .30 }, TEXT("SteelDark"), true, GClock);
	Box({ 7969.12, F + 1.48, 2081.45 }, { .01, .16, .16 }, TEXT("PaintCream"), false, GClock);
	Box({ 7969.15, F + 1.30, 2081.45 }, { .06, .02, .20 }, TEXT("Black"), false, GClock);
	for (double Z : { 2081.13, 2081.78 })
	{
		Box({ 7969.25, F + 1.25, Z }, { .05, .50, .20 }, TEXT("Galv"), false, GClock);
		for (int32 Slot = 0; Slot < 4; ++Slot) Box({ 7969.24, F + 1.06 + Slot * .12, Z }, { .045, .10, .18 }, TEXT("Paper"));
	}
	Label(TEXT("IN"), { 7969.22, F + 1.55, 2081.13 }, 180, 4.f);
	Label(TEXT("OUT"), { 7969.22, F + 1.55, 2081.78 }, 180, 4.f);
	Label(TEXT("PUNCH  IN  /  PUNCH  OUT"), { 7969.24, F + 1.78, 2081.45 }, 180, 4.5f);
	Card = Box({ 7969.20, F + 1.40, 2081.78 }, { .01, .18, .09 }, TEXT("PaintCream"));
	PoseCard(false);

	// The table, the chairs (one turned to the window, one for the relief), the ashtray and the paper.
	Box({ 7967.20, F + .735, 2083.40 }, { .76, .03, 1.07 }, TEXT("ShelfCream"), true);
	for (double DX : { -.32, .32 }) for (double DZ : { -.48, .48 }) Box({ 7967.20 + DX, F + .36, 2083.40 + DZ }, { .03, .72, .03 }, TEXT("Chrome"));
	Box({ 7967.05, F + .765, 2083.20 }, { .12, .03, .12 }, TEXT("Glass"));
	Box({ 7967.35, F + .755, 2083.60 }, { .30, .01, .40 }, TEXT("Paper"));
	auto Chair = [&](double X, double Z, const FVector2D& Back)
	{
		Box({ X, F + .45, Z }, { .42, .06, .42 }, TEXT("PaintRed"), true);
		Box({ X + Back.X * .19, F + .72, Z + Back.Y * .19 }, { Back.X != 0. ? .04 : .40, .46, Back.Y != 0. ? .04 : .40 }, TEXT("PaintRed"), true);
		for (double DX : { -.18, .18 }) for (double DZ : { -.18, .18 }) Box({ X + DX, F + .21, Z + DZ }, { .025, .42, .025 }, TEXT("Chrome"));
	};
	Chair(7966.42, 2083.30, { 1., 0. });    // facing the window (west), its back to the room
	Chair(7967.88, 2083.40, { 1., 0. });    // the relief's chair, facing the table
	Chair(7967.20, 2082.55, { 0., -1. });   // facing north

	// The bench along the north wall: the coffee maker with its red lamp, cups, the coffee-fund jar, the radio, the lost-and-found box.
	Box({ 7967.70, F + .45, 2087.58 }, { 2.20, .90, .55 }, TEXT("ShelfCream"), true);
	Box({ 7967.70, F + .915, 2087.58 }, { 2.24, .03, .58 }, TEXT("WoodTop"), true);
	Box({ 7967.10, F + 1.11, 2087.62 }, { .24, .36, .26 }, TEXT("Black"), true);
	Box({ 7967.10, F + 1.00, 2087.48 }, { .16, .14, .14 }, TEXT("Glass"));
	Box({ 7967.21, F + 1.12, 2087.485 }, { .015, .015, .005 }, TEXT("PaintRed"));
	for (int32 I = 0; I < 3; ++I) Box({ 7967.40 + I * .09, F + .97, 2087.50 }, { .07, .09, .07 }, I == 1 ? TEXT("PaintCream") : TEXT("Plastic"));
	Box({ 7966.80, F + .99, 2087.55 }, { .10, .14, .10 }, TEXT("Glass"));
	Box({ 7967.95, F + 1.02, 2087.62 }, { .36, .20, .14 }, TEXT("BagBrown"), true);
	Box({ 7967.95, F + 1.02, 2087.548 }, { .22, .06, .004 }, TEXT("PaintCream"));
	Box({ 7968.60, F + 1.02, 2087.60 }, { .36, .20, .30 }, TEXT("BagBrown"), true);
	Label(TEXT("LOST + FOUND"), { 7968.60, F + 1.05, 2087.448 }, 90, 3.5f);
	Label(TEXT("COFFEE FUND"), { 7966.80, F + 1.10, 2087.495 }, 90, 2.6f);

	// The fridge, west wall north, with the postcards on its door.
	Box({ 7966.13, F + .80, 2086.875 }, { .70, 1.60, .74 }, TEXT("PaintCream"), true);
	Box({ 7966.49, F + 1.10, 2086.60 }, { .02, .25, .03 }, TEXT("Chrome"));
	for (int32 I = 0; I < 3; ++I) Box({ 7966.485 + I * .0005, F + 1.25 + I * .13, 2086.80 + (I % 2) * .12 }, { .004, .10, .15 }, I == 2 ? TEXT("PaintBlue") : TEXT("Paper"));

	// The notice board and the calendar on the west wall; the precautions shelf and the first-aid box in the south-west corner.
	Box({ 7965.775, F + 1.50, 2081.10 }, { .03, .90, 1.60 }, TEXT("BagBrown"), true);
	for (int32 I = 0; I < 9; ++I)
		Box({ 7965.793, F + 1.20 + (I % 3) * .27, 2080.55 + (I / 3) * .52 + (I % 2) * .05 }, { .004, .21, .17 }, I == 4 ? TEXT("PaintCream") : TEXT("Paper"));
	Label(TEXT("NIGHT  DESK"), { 7965.80, F + 2.02, 2081.10 }, -90, 6.f);
	Box({ 7965.775, F + 1.55, 2082.45 }, { .02, .45, .30 }, TEXT("Paper"), true);
	Box({ 7965.787, F + 1.66, 2082.45 }, { .004, .16, .28 }, TEXT("PaintRed"));
	Box({ 7966.25, F + .90, 2078.24 }, { .90, 1.80, .40 }, TEXT("Galv"), true);
	for (double H : { .30, .80, 1.30 }) Box({ 7966.25, F + H, 2078.24 }, { .88, .03, .38 }, TEXT("SteelDark"));
	Box({ 7965.95, F + .36, 2078.24 }, { .26, .10, .30 }, TEXT("PaintRed"));          // flares
	Box({ 7966.35, F + .90, 2078.24 }, { .22, .18, .18 }, TEXT("BagBrown"));          // rock salt
	Box({ 7966.55, F + 1.38, 2078.30 }, { .04, .04, .30 }, TEXT("Chrome"));           // the hammer
	Box({ 7966.25, F + 1.60, 2078.07 }, { .40, .30, .06 }, TEXT("PaintCream"), true);  // first aid
	Box({ 7966.25, F + 1.60, 2078.035 + .07 }, { .12, .04, .005 }, TEXT("PaintRed"));
	Label(TEXT("PRECAUTIONS"), { 7966.25, F + 1.86, 2078.06 }, 90, 4.f);

	// The window: wire glass, a steel frame, the blind half down, the sill.
	Box({ WallOut + .08, F + (WindowSill + WindowHead) * .5, (WindowZ0 + WindowZ1) * .5 }, { .01, WindowHead - WindowSill, WindowZ1 - WindowZ0 }, TEXT("Glass"));
	for (double H : { WindowSill, WindowHead }) Box({ WallOut + .08, F + H, (WindowZ0 + WindowZ1) * .5 }, { .17, .04, WindowZ1 - WindowZ0 + .08 }, TEXT("SteelDark"), true);
	for (double Z : { WindowZ0, WindowZ1 }) Box({ WallOut + .08, F + (WindowSill + WindowHead) * .5, Z }, { .17, WindowHead - WindowSill, .04 }, TEXT("SteelDark"), true);
	for (int32 I = 0; I < 8; ++I) Box({ West + .03, F + WindowHead - .02 - I * .04, (WindowZ0 + WindowZ1) * .5 }, { .012, .032, WindowZ1 - WindowZ0 }, TEXT("PaintCream"));
	Box({ West + .07, F + WindowSill - .01, (WindowZ0 + WindowZ1) * .5 }, { .14, .025, WindowZ1 - WindowZ0 + .1 }, TEXT("WoodTop"));

	// EXIT signs over door 6 and over the stair head (placeholders for exit_light).
	Box({ 7972.92, F + 2.30, 2084.48 }, { .08, .16, .36 }, TEXT("PaintCream"), true, GExit);
	Label(TEXT("EXIT"), { 7972.875, F + 2.30, 2084.48 }, 0, 9.f);
	Box({ 7967.82, F + 2.54, 2078.12 }, { .36, .16, .08 }, TEXT("PaintCream"), true, GExit);
	Label(TEXT("EXIT"), { 7967.82, F + 2.54, 2078.165 }, -90, 9.f);

	// The lamp over the table: a two-tube fitting on chains, on the room's own feed (it follows the power).
	Box({ 7967.20, F + 2.60, 2083.40 }, { .22, .09, 1.22 }, TEXT("Galv"));
	Box({ 7967.20, F + 2.548, 2083.40 }, { .16, .034, 1.16 }, TEXT("InTube"));
	for (double DZ : { -.5, .5 }) Box({ 7967.20, F + 3.26, 2083.40 + DZ }, { .01, 1.25, .01 }, TEXT("SteelDark"));
	auto* L = NewObject<UPointLightComponent>(M->Web.Get());
	M->Web->AddInstanceComponent(L); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(M->Web->GetRootComponent()); L->RegisterComponent();
	L->SetWorldLocation(S47Three::ToUE(7967.20, F + 2.36, 2083.40)); L->SetAttenuationRadius(520.);
	L->SetIntensityUnits(ELightUnits::Lumens); L->SetIntensity(430.f); L->SetLightColor(FLinearColor(.96f, 1.f, .86f)); L->SetCastShadows(true);
	Parts.Add(L); Lamp = L;

	BuildPartsStore();
	DropInModels();
}

void FS47MidnightStaffRoom::BuildPartsStore()
{
	using namespace S47MidnightStaffRoom;
	const double F = Floor;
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
				Box({ X, F + 1.035, Z }, { .045, 2.07, .045 }, TEXT("SteelDark"), true);
			}
		}
		for (double H : { .17, .75, 1.30, 1.88 }) Box({ (X0 + X1) * .5, F + H, (Z0 + Z1) * .5 }, { X1 - X0, .045, Z1 - Z0 }, TEXT("Galv"), true);
		for (int32 I = 0; I < Names.Num(); ++I)
		{
			const double T = (I + .5) / Names.Num();
			const FVector At = bAlongX ? FVector(FMath::Lerp(X0, X1, T), F + 1.44, (Z0 + Z1) * .5) : FVector((X0 + X1) * .5, F + 1.44, FMath::Lerp(Z0, Z1, T));
			const TCHAR* Paint = I == 0 ? TEXT("PackRed") : I == 1 ? TEXT("BagBrown") : TEXT("PackGreen");
			for (int32 J = -1; J <= 1; ++J)
				Box(At + (bAlongX ? FVector(J * .27, 0, 0) : FVector(0, 0, J * .27)), { .22, .23, .22 }, Paint);
			Box(At + FVector(0, -.55, 0), bAlongX ? FVector(.70, .25, .30) : FVector(.30, .25, .70), TEXT("BagBrown"));
			const FVector Front = bAlongX ? FVector(At.X, F + 1.25, Z0 - .02) : FVector(X0 - .02, F + 1.25, At.Z);
			Label(Names[I], Front, bAlongX ? -90 : 0, 5.4f);
		}
	};
	Rack(7969.90, 7972.80, 2087.07, 2087.83, { TEXT("OIL FILTERS"), TEXT("V-BELTS"), TEXT("SPARK PLUGS") }, true);
	Rack(7972.50, 7972.93, 2079.20, 2083.40, { TEXT("FUSES"), TEXT("HOSES"), TEXT("BULBS") }, false);
	for (double X : { 7970.20, 7971.40 }) for (double Z : { South + .03, 2078.80 }) Box({ X, F + .50, Z }, { .03, 1.00, .03 }, TEXT("Galv"), true);
	for (double H : { .05, .50, .98 })
	{
		Box({ 7970.80, F + H, 2078.80 }, { 1.20, .02, .02 }, TEXT("Galv"));
		for (double X : { 7970.20, 7971.40 }) Box({ X, F + H, 2078.42 }, { .02, .02, .76 }, TEXT("Galv"));
	}
	Box({ 7970.80, F + .52, 2078.80 }, { 1.18, .92, .004 }, TEXT("SteelDark"), true);
	Box({ 7970.70, F + .25, 2078.40 }, { .40, .30, .35 }, TEXT("BagBrown"));
	Label(TEXT("CORE  RETURNS"), { 7970.80, F + 1.10, 2078.83 }, 90, 6.f);
}

void FS47MidnightStaffRoom::DropInModels()
{
	// caliche_lift's lockers, time_clock and exit_light, once imported: each model stands at its anchor (pivot at the floor under the
	// middle of its front, front toward -X at yaw 0) and the cubes it stands for are hidden (their collision and traces stay).
	static IConsoleVariable* Master = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.GasModels"));
	if (Master && Master->GetInt() == 0) return;
	const auto& Models = S47MidnightStaffRoom::Data().Models;
	auto Place = [&](const TCHAR* Key, const FVector& At, double Yaw, int32 Group) -> bool
	{
		const FString* Path = Models.Find(Key);
		if (!Path || Path->IsEmpty()) return false;
		const FString Name = FPaths::GetBaseFilename(*Path);
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("%s.%s"), **Path, *Name));
		if (!Mesh) return false;
		auto* C = NewObject<UStaticMeshComponent>(M->Web.Get());
		M->Web->AddInstanceComponent(C); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(M->Web->GetRootComponent()); C->RegisterComponent();
		C->SetStaticMesh(Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetWorldLocationAndRotation(S47Three::ToUE(At), FRotator(0, Yaw, 0));
		Parts.Add(C);
		for (const auto& Old : Groups[Group]) if (Old.IsValid()) Old->SetVisibility(false);
		UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room model %s at its anchor"), Key);
		return true;
	};
	using namespace S47MidnightStaffRoom;
	bool bLockers = false;
	for (int32 I = 0; I < SingleLockers; ++I) bLockers |= Place(TEXT("lockers"), { RowX0, Floor, LockersZ0 + LockerW * (I + .5) }, 0., 0);
	if (bLockers) Place(TEXT("locker_double"), { RowX0, Floor, (DoubleZ0 + RowZ1) * .5 }, 0., 0);
	Place(TEXT("time_clock"), { 7969.30, Floor + 1.20, 2081.45 }, 0., 1);
	Place(TEXT("exit_light"), { 7972.96, Floor + 2.22, 2084.48 }, 0., 2);
	Place(TEXT("exit_light"), { 7967.82, Floor + 2.46, 2078.08 }, -90., 2);
}

void FS47MidnightStaffRoom::Power(bool bOn)
{
	if (Lamp.IsValid()) Lamp->SetVisibility(bOn);
}

void FS47MidnightStaffRoom::Sound(const TCHAR* Name, float Gain, float Rate, const FVector& At) const
{
	if (M.IsValid() && M->Audio) M->Audio->Sfx(Name, FS47Sound{ .Gain = Gain, .Rate = Rate, .At = At });
}

void FS47MidnightStaffRoom::PoseCard(bool bIn)
{
	if (Card.IsValid()) Card->SetWorldLocation(S47Three::ToUE(7969.20, S47MidnightStaffRoom::Floor + 1.40, bIn ? 2081.13 : 2081.78));
}

void FS47MidnightStaffRoom::PoseLockerDoor(double Open)
{
	using namespace S47MidnightStaffRoom;
	if (!LockerDoor.IsValid()) return;
	// Hinged on the north edge; opens out into the staff room.
	const double Width = RowZ1 - DoubleZ0 - .02, Angle = FMath::DegreesToRadians(100. * FMath::Clamp(Open, 0., 1.));
	const FVector Hinge(RowX0 - .01, Floor + .93, RowZ1 - .01);
	const FVector Middle = Hinge + FVector(-FMath::Sin(Angle), 0, -FMath::Cos(Angle)) * Width * .5;
	LockerDoor->SetWorldLocationAndRotation(S47Three::ToUE(Middle), FRotator(0, -100. * FMath::Clamp(Open, 0., 1.), 0));
}

// ---------------------------------------------------------------- the clock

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
	return bBuilt && !bInLocker && Facing() == ESpot::Clock;
}

void FS47MidnightStaffRoom::PunchIn()
{
	if (!bBuilt || bPunchedIn || !M.IsValid()) return;
	bPunchedIn = true; bAwaitingPunch = false;
	PoseCard(true);
	const FVector At(7969.20, S47MidnightStaffRoom::Floor + 1.40, 2081.45);
	Sound(TEXT("click"), .95f, .62f, At); Sound(TEXT("metalTap"), .55f, .80f, At);
	if (M->UI) M->UI->Toast(TEXT("Ka-chunk. Your card reads IN 10:00 PM. The till is down the stair and through the stockroom."), 4.5f);
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room punch in night=%d"), S47MidnightStaffRoom::Tonight().Night);
}

void FS47MidnightStaffRoom::PunchOut()
{
	if (!bBuilt || !bPunchedIn || bPunchedOut || !M.IsValid()) return;
	bPunchedOut = true;
	PoseCard(false);
	const FVector At(7969.20, S47MidnightStaffRoom::Floor + 1.40, 2081.45);
	Sound(TEXT("click"), .95f, .58f, At); Sound(TEXT("metalTap"), .55f, .74f, At);
	if (M->UI) M->UI->Toast(TEXT("Ka-chunk. OUT 6:00 AM. Take the closing sheet to the day driver at the road-side pump."), 4.5f);
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room punch out night=%d"), S47MidnightStaffRoom::Tonight().Night);
}

bool FS47MidnightStaffRoom::HoldsRide()
{
	const FS47MidnightStaffRoom* Room = Current();
	return Room && S47MidnightStaffRoom::RideHeld(Room->bBuilt, Room->bPunchedIn, Room->bPunchedOut);
}

FString FS47MidnightStaffRoom::Objective(bool bTimecard, bool bClose)
{
	const FS47MidnightStaffRoom* Room = Current();
	if (!Room) return {};
	if (bTimecard && !Room->bPunchedIn && Room->bAwaitingPunch) return TEXT("Punch in at the time clock in the staff room.");
	if (bClose && HoldsRide()) return TEXT("Punch out at the time clock in the staff room, then take your closing sheet to the day driver at the road-side pump.");
	return {};
}

// ---------------------------------------------------------------- reading, the locker, the window

const TCHAR* FS47MidnightStaffRoom::SpotId(ESpot Spot)
{
	switch (Spot)
	{
	case ESpot::Board: return TEXT("board");
	case ESpot::Calendar: return TEXT("calendar");
	case ESpot::Clock: return TEXT("clock");
	case ESpot::Fridge: return TEXT("fridge");
	case ESpot::Coffee: return TEXT("coffee");
	case ESpot::Radio: return TEXT("radio");
	case ESpot::Table: return TEXT("table");
	case ESpot::LostFound: return TEXT("lostfound");
	case ESpot::Kit: return TEXT("kit");
	case ESpot::Window: return TEXT("window");
	case ESpot::Locker: return TEXT("locker");
	case ESpot::Count: break;
	}
	return TEXT("");
}

FName FS47MidnightStaffRoom::SpotAnchor(ESpot Spot)
{
	switch (Spot)
	{
	case ESpot::Board: return TEXT("StaffBoard");
	case ESpot::Calendar: return TEXT("StaffCalendar");
	case ESpot::Clock: return TEXT("StaffTimeClock");
	case ESpot::Fridge: return TEXT("StaffFridge");
	case ESpot::Coffee: return TEXT("StaffCoffee");
	case ESpot::Radio: return TEXT("StaffRadio");
	case ESpot::Table: return TEXT("StaffTable");
	case ESpot::LostFound: return TEXT("StaffLostFound");
	case ESpot::Kit: return TEXT("StaffKit");
	case ESpot::Window: return TEXT("StaffWindow");
	case ESpot::Locker: return TEXT("StaffLocker");
	case ESpot::Count: break;
	}
	return NAME_None;
}

FS47MidnightStaffRoom::ESpot FS47MidnightStaffRoom::Facing() const
{
	if (!bBuilt || !M.IsValid() || !M->Player) return ESpot::Count;
	const FVector Eye = S47Three::ToThree(M->Player->EyeUE());
	const FVector Look = S47Three::ToThree(M->Player->EyeUE() + M->Player->ForwardUE() * 100.) - Eye;
	const FVector2D Clerk(Eye.X, Eye.Z), Dir = FVector2D(Look.X, Look.Z).GetSafeNormal();
	if (!S47MidnightStaffRoom::StaffSide(Clerk) || FMath::Abs(Eye.Y - S47MidnightStaffRoom::Floor - 1.4) > 1.0 || Dir.IsNearlyZero()) return ESpot::Count;
	ESpot Best = ESpot::Count;
	double BestDot = S47MidnightStaffRoom::FacingDot;
	for (int32 I = 0; I < int32(ESpot::Count); ++I)
	{
		FVector Stand, Aim;
		if (!S47MidnightStaffRoom::Anchor(SpotAnchor(ESpot(I)), Stand, Aim)) continue;
		const FVector2D To = FVector2D(Aim.X, Aim.Z) - Clerk;
		if (To.Size() > S47MidnightStaffRoom::Reach) continue;
		const double Dot = FVector2D::DotProduct(To.GetSafeNormal(), Dir);
		if (Dot > BestDot) { BestDot = Dot; Best = ESpot(I); }
	}
	return Best;
}

FString FS47MidnightStaffRoom::Prompt(bool bThreats, bool bHideOk) const
{
	if (!bBuilt) return {};
	if (bInLocker) return TEXT("Step out of the locker");
	const ESpot Spot = Facing();
	if (Spot == ESpot::Locker) return bHideOk ? TEXT("Hide in the end locker") : FString();
	if (bThreats || Spot == ESpot::Count) return {};
	if (Spot != ESpot::Window && S47MidnightStaffRoom::NotesAt(SpotId(Spot), S47MidnightStaffRoom::Tonight()).IsEmpty()) return {};
	switch (Spot)
	{
	case ESpot::Board: return TEXT("Read the staff notice board");
	case ESpot::Calendar: return TEXT("Read the calendar");
	case ESpot::Clock: return TEXT("Read the notes by the time clock");
	case ESpot::Fridge: return TEXT("Read the fridge door");
	case ESpot::Coffee: return TEXT("Read the coffee fund");
	case ESpot::Radio: return TEXT("Read what is taped to the radio");
	case ESpot::Table: return TEXT("Read the note under the ashtray");
	case ESpot::LostFound: return TEXT("Read the lost and found list");
	case ESpot::Kit: return TEXT("Read the precautions shelf");
	case ESpot::Window: return TEXT("Look out of the window");
	case ESpot::Locker: case ESpot::Count: break;
	}
	return {};
}

bool FS47MidnightStaffRoom::Use(bool bThreats, bool bHideOk)
{
	if (!bBuilt) return false;
	if (bInLocker) { LeaveLocker(false); return true; }
	const ESpot Spot = Facing();
	if (Spot == ESpot::Locker) { if (!bHideOk) return false; EnterLocker(); return true; }
	if (bThreats || Spot == ESpot::Count) return false;
	// A spot with nothing to read tonight offers nothing (the window always has its view).
	if (Spot != ESpot::Window && S47MidnightStaffRoom::NotesAt(SpotId(Spot), S47MidnightStaffRoom::Tonight()).IsEmpty()) return false;
	OpenSpot(Spot);
	return true;
}

void FS47MidnightStaffRoom::OpenSpot(ESpot Spot)
{
	using namespace S47Kit;
	const auto Notes = S47MidnightStaffRoom::NotesAt(SpotId(Spot), S47MidnightStaffRoom::Tonight());
	if (Spot != ESpot::Window && Notes.Num() == 1) { OpenNote(Spot, 0); return; }
	TArray<FW> Rows;
	FString Title = TEXT("STAFF ROOM");
	if (Spot == ESpot::Window)
	{
		Title = TEXT("STAFF ROOM  /  THE WINDOW");
		const auto& Views = S47MidnightStaffRoom::Data().Views;
		const FString* View = Views.Find(S47MidnightStaffRoom::Tonight().Night >= 7 ? TEXT("window_late") : TEXT("window"));
		if (View) Rows.Add(Text(*View));
		UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room looked out of the window"));
	}
	else Title = Spot == ESpot::Board ? TEXT("STAFF ROOM  /  NOTICE BOARD") : TEXT("STAFF ROOM");
	const TWeakObjectPtr<US47Main> Weak = M;
	for (int32 I = 0; I < Notes.Num(); ++I)
		Rows.Add(Button(Notes[I]->Title, [Spot, I] { if (FS47MidnightStaffRoom* Room = Current()) Room->OpenNote(Spot, I); }));
	if (Notes.IsEmpty() && Spot != ESpot::Window) Rows.Add(Small(TEXT("Nothing pinned here tonight.")));
	Rows.Add(Button(TEXT("Step back"), [Weak] { if (Weak.IsValid() && Weak->UI) Weak->UI->Close(); }));
	M->UI->Open(Shell(M->UI.Get(), Title, Col(Rows, 6.f), 640));
#if !UE_BUILD_SHIPPING
	++ReadsForTest;
#endif
}

void FS47MidnightStaffRoom::OpenNote(ESpot Spot, int32 Index)
{
	using namespace S47Kit;
	const auto Notes = S47MidnightStaffRoom::NotesAt(SpotId(Spot), S47MidnightStaffRoom::Tonight());
	if (!Notes.IsValidIndex(Index) || !M.IsValid() || !M->UI) return;
	const S47MidnightStaffRoom::FNote& Note = *Notes[Index];
	FString Page = Note.Body;
	for (const FString& Line : S47MidnightStaffRoom::PencilFor(Note, S47MidnightStaffRoom::Tonight())) Page += TEXT("\n\nIn pencil: ") + Line;
	const TWeakObjectPtr<US47Main> Weak = M;
	TArray<FW> Rows = { Paper(Page) };
	if (Notes.Num() > 1 || Spot == ESpot::Window) Rows.Add(Button(TEXT("Back"), [Weak, Spot] { FS47MidnightStaffRoom* Room = Current(); if (Room && Weak.IsValid() && Weak->UI) { Weak->UI->Close(true); Room->OpenSpot(Spot); } }));
	Rows.Add(Button(TEXT("Put it back"), [Weak] { if (Weak.IsValid() && Weak->UI) Weak->UI->Close(); }));
	if (M->UI->Modal()) M->UI->Close(true);
	M->UI->Open(Shell(M->UI.Get(), Note.Title, Col(Rows, 8.f), 640));
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room read %s night=%d"), *Note.Id, S47MidnightStaffRoom::Tonight().Night);
#if !UE_BUILD_SHIPPING
	++ReadsForTest;
#endif
}

void FS47MidnightStaffRoom::EnterLocker()
{
	if (!M.IsValid() || !M->Player || bInLocker) return;
	FVector Stand, Aim;
	S47MidnightStaffRoom::Anchor(TEXT("StaffLockerInside"), Stand, Aim);
	AS47Walker* P = M->Player;
	P->Place(Stand.X, Stand.Z, FMath::Atan2(-(Aim.X - Stand.X), -(Aim.Z - Stand.Z)));
	P->bHideLock = true; P->Pitch = 0.;
	bInLocker = true; InLockerFor = 0.; HunterPhase = 0; bHunterTried = false;
	PoseLockerDoor(0.);
	Sound(TEXT("door_metal"), .30f, 1.35f, FVector(S47MidnightStaffRoom::RowX0, S47MidnightStaffRoom::Floor + 1.1, 2085.05));
	const auto& Views = S47MidnightStaffRoom::Data().Views;
	if (const FString* In = Views.Find(TEXT("locker_in")); In && M->UI) M->UI->Toast(*In, 5.f);
	for (const auto* Note : S47MidnightStaffRoom::NotesAt(TEXT("locker"), S47MidnightStaffRoom::Tonight()))
		if (M->UI) M->UI->Toast(Note->Body, 6.f);
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room locker in"));
}

void FS47MidnightStaffRoom::LeaveLocker(bool bQuiet)
{
	if (!bInLocker) return;
	bInLocker = false;
	if (M.IsValid() && M->Player)
	{
		FVector Stand, Aim;
		S47MidnightStaffRoom::Anchor(TEXT("StaffLocker"), Stand, Aim);
		M->Player->bHideLock = false;
		M->Player->Place(Stand.X, Stand.Z, FMath::Atan2(-(Stand.X - Aim.X), -(Stand.Z - Aim.Z)));
		if (!bQuiet)
		{
			Sound(TEXT("door_metal"), .30f, 1.25f, FVector(S47MidnightStaffRoom::RowX0, S47MidnightStaffRoom::Floor + 1.1, 2085.05));
			if (const FString* Out = S47MidnightStaffRoom::Data().Views.Find(TEXT("locker_out")); Out && M->UI) M->UI->Toast(*Out, 2.5f);
		}
	}
	PoseLockerDoor(0.);
	UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight: staff room locker out"));
}

FS47MidnightStaffRoom::EHunter FS47MidnightStaffRoom::StepHunter(double Dt, const FVector2D& Hunter, double SinceSeen, const FVector2D& SeenAt, double& OutYaw)
{
	using namespace S47MidnightStaffRoom;
	if (!bBuilt) return EHunter::None;
	if (bInLocker) InLockerFor += Dt;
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
		PoseLockerDoor(1.);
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
	PoseLockerDoor(0.);
}

// ---------------------------------------------------------------- self-test

void S47MidnightStaffRoom::SelfTest(TFunctionRef<void(bool, const FString&)> Check)
{
	// The text: loads, enough of it, every player line within the rules, every spot known, every condition a real local.
	const FData& D = Data();
	Check(D.Error.IsEmpty() && D.Notes.Num() >= 30, FString::Printf(TEXT("staff room: %d readable items in Config/NightShift/staffroom.json (%s)"), D.Notes.Num(), D.Error.IsEmpty() ? TEXT("ok") : *D.Error));
	TArray<FString> Locals;
	for (int32 Index : FS47MidnightCounter::FindAccounts(FString()))
	{
		FString Account, Name;
		if (FS47MidnightCounter::AccountLabel(Index).Split(TEXT("   "), &Account, &Name)) Locals.Add(Name.TrimStartAndEnd());
	}
	const TArray<FString> Spots = { TEXT("board"), TEXT("calendar"), TEXT("clock"), TEXT("fridge"), TEXT("coffee"), TEXT("radio"), TEXT("table"), TEXT("lostfound"), TEXT("kit"), TEXT("window"), TEXT("locker") };
	TSet<FString> Ids;
	FString Fault;
	for (const FNote& N : D.Notes)
	{
		auto Note = [&](const FString& Why) { if (Fault.IsEmpty()) Fault = N.Id + TEXT(": ") + Why; };
		if (Ids.Contains(N.Id) || N.Id.IsEmpty()) Note(TEXT("id missing or twice"));
		Ids.Add(N.Id);
		if (!Spots.Contains(N.Spot)) Note(TEXT("unknown spot ") + N.Spot);
		if (const FString Why = TextFault(N.Title, 12); !Why.IsEmpty()) Note(TEXT("title: ") + Why);
		if (const FString Why = TextFault(N.Body, 45); !Why.IsEmpty()) Note(TEXT("body: ") + Why);
		for (const FPencil& Pen : N.Pencil)
		{
			if (const FString Why = TextFault(Pen.Text, 20); !Why.IsEmpty()) Note(TEXT("pencil: ") + Why);
			if (!Pen.IfDead.IsEmpty() && !Locals.Contains(Pen.IfDead)) Note(TEXT("pencil names no local: ") + Pen.IfDead);
		}
		if (N.From < 1 || N.To > 15 || N.From > N.To) Note(TEXT("nights out of the contract"));
		for (const FString& Name : { N.IfDead, N.UnlessDead }) if (!Name.IsEmpty() && !Locals.Contains(Name)) Note(TEXT("names no local: ") + Name);
	}
	for (const auto& [Key, View] : D.Views) if (const FString Why = TextFault(View, 45); !Why.IsEmpty() && Fault.IsEmpty()) Fault = TEXT("view ") + Key + TEXT(": ") + Why;
	Check(Fault.IsEmpty() && Locals.Num() == 8, FString::Printf(TEXT("staff room: titles, bodies, pencil lines and views keep the word rules and limits, every condition names one of the %d locals%s%s"),
		Locals.Num(), Fault.IsEmpty() ? TEXT("") : TEXT(": "), *Fault));
	// The contract changes the room: more on the board later, a local's notes go and come with the death notice, the audit adds its own.
	FNight One, Twelve, Dead, Audit;
	One.Night = 1; Twelve.Night = 12; Dead.Night = 6; Dead.Dead = { TEXT("Lena Soto"), TEXT("Roy Bell") }; Audit.Night = 12; Audit.bAudit = true;
	FNight Alive; Alive.Night = 6;
	auto Count = [&](const FNight& N) { int32 C = 0; for (const FNote& Note : D.Notes) C += Shows(Note, N); return C; };
	auto ShowsId = [&](const TCHAR* Id, const FNight& N) { for (const FNote& Note : D.Notes) if (Note.Id == Id) return Shows(Note, N); return false; };
	int32 RoyPencil = 0;
	for (const FNote& Note : D.Notes) if (Note.Id == TEXT("coffee-fund")) RoyPencil = PencilFor(Note, Dead).Num() - PencilFor(Note, Alive).Num();
	Check(Count(One) >= 20 && Count(Twelve) > Count(One) && Count(Audit) > Count(Twelve)
		&& ShowsId(TEXT("pie-tins"), Alive) && !ShowsId(TEXT("pie-tins"), Dead) && ShowsId(TEXT("notice-lena"), Dead) && !ShowsId(TEXT("notice-lena"), Alive) && RoyPencil == 1,
		FString::Printf(TEXT("staff room: %d items on night 1, %d on night 12, %d with the audit; Lena's tins go and her notice comes with her death, Roy's cup gets its pencil line"), Count(One), Count(Twelve), Count(Audit)));
	// The anchors: every stand on the floor of the room and clear of every block, every aim inside the room's walls.
	const TArray<FS47Rect> Blocked = S47MidnightStaffRoom::Rects();
	FString Bad;
	for (const FName& Name : AnchorNames())
	{
		FVector Stand, Aim;
		Anchor(Name, Stand, Aim);
		const FString Key = Name.ToString();
		if (Key == TEXT("StaffWindowOutside")) { if (Stand.X >= WallOut - 1.) Bad = Key; continue; }
		// (inside the locker, the two seats and the lamp over the table are places, not stands)
		const bool bInside = Key == TEXT("StaffLockerInside") || Key == TEXT("StaffReliefChair") || Key == TEXT("StaffWindowChair") || Key == TEXT("StaffLamp");
		const FVector2D S(Stand.X, Stand.Z);
		bool bClear = InRoom(S);
		for (const FS47Rect& R : Blocked) bClear &= bInside || S.X < R.MinX - .2 || S.X > R.MaxX + .2 || S.Y < R.MinZ - .2 || S.Y > R.MaxZ + .2;
		const bool bAim = Aim.X > West - .15 && Aim.X < East + .15 && Aim.Z > South - .1 && Aim.Z < North + .1;
		if ((!bClear || !bAim) && Bad.IsEmpty()) Bad = Key;
	}
	Check(Bad.IsEmpty(), FString::Printf(TEXT("staff room: %d named anchors inside the room, every stand clear of the furniture by 0.2 m%s%s"), AnchorNames().Num(), Bad.IsEmpty() ? TEXT("") : TEXT(": "), *Bad));
	// The loop round the locker row and the way to door 6: 0.9 m clear on every leg, 1.2 m where two can meet (the aisles).
	const FVector2D Stair(7967.82, 2079.30), SW(7968.70, 2080.05), NW(7968.70, 2086.27), NE(7971.00, 2086.27), SE(7971.00, 2080.05), Door6(7972.27, 2084.48), Door6Aisle(7971.00, 2084.48);
	bool Loop = true;
	for (const auto& [A, B] : TArray<TPair<FVector2D, FVector2D>>{ { Stair, SW }, { SW, NW }, { NW, NE }, { NE, SE }, { SE, SW }, { Door6Aisle, Door6 } })
		Loop &= FS47ThreatNavigation::SegmentClear(A, B, Blocked, .45);
	const bool Aisles = FS47ThreatNavigation::SegmentClear(NE, SE, Blocked, .6) && FS47ThreatNavigation::SegmentClear(SE, SW, Blocked, .6)
		&& FS47ThreatNavigation::SegmentClear(NW, NE, Blocked, .55);
	// The stair landing and door 6's swing stay free.
	bool Free = true;
	for (const FS47Rect& R : Blocked)
	{
		Free &= R.MaxX <= 7966.9 || R.MinX >= 7968.7 || R.MinZ >= 2079.3;
		Free &= R.MaxX <= 7971.70 || R.MaxZ <= 2083.80 || R.MinZ >= 2085.15;
	}
	Check(Loop && Aisles && Free, TEXT("staff room: the loop stair, staff room, north passage, parts store, back to the stair and on to door 6 is 0.9 m clear on every leg, 1.2 m in the aisles (1.1 m north), the stair landing and door 6's swing free"));
	// The window: the wall pieces close everything but the opening, the glimpse spot is outside it and seen through it.
	double Span = 0.;
	for (const FWallPiece& P : WestWallPieces(4.05, 10.823)) if (P.Bottom <= 4.05 + 1e-6 && P.Top >= 10.823 - 1e-6) Span += P.Z1 - P.Z0;
	Check(FMath::IsNearlyEqual(Span + (WindowZ1 - WindowZ0), (North - .17) - Divide, 1e-6) && WindowSees(WindowOutside) && !WindowSees(FVector2D(7961.7, 2079.0)) && !InRoom(WindowOutside),
		TEXT("staff room: the west wall is whole but for the 0.9 m window; the glimpse spot in the yard shows through it, a spot off to the side does not"));
	// The locker by the hide rooms' rules, and the ride.
	Check(FS47MidnightHide::TryChance(true, true, false) < FS47MidnightHide::TryChance(true, false, false) && FS47MidnightHide::TryChance(true, true, true) == 1.
		&& RideHeld(true, true, false) && !RideHeld(true, true, true) && !RideHeld(false, true, false) && !RideHeld(true, false, false),
		TEXT("staff room: still in the locker lowers the hunter's try, seen going in it always tries; the day driver waits only for a punched-in clerk who has not punched out"));
}

// ---------------------------------------------------------------- the route

#if !UE_BUILD_SHIPPING
bool S47MidnightStaffRoom::RouteStep(US47Main* M, double Dt)
{
	static const bool bRoute = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightStaffRoomTest"));
	if (!bRoute || !M) return false;
	static int32 Step = 0;
	static double Clock = 0., Next = 0.;
	static int32 BoardItems = 0, Reads = 0;
	Clock += Dt;
	if (Step < 0 || Clock < Next) return true;
	auto Fail = [&](const FString& Why) { UE_LOG(LogS47StaffRoom, Error, TEXT("S47 Midnight staff room FAILED: %s"), *Why); Step = -1; FPlatformMisc::RequestExitWithStatus(false, 1); };
	if (Clock > 150.) { Fail(FString::Printf(TEXT("timed out at step %d"), Step)); return true; }
	auto Face = [M](FName Key)
	{
		FVector Stand, Aim;
		Anchor(Key, Stand, Aim);
		M->Player->Place(Stand.X, Stand.Z, FMath::Atan2(-(Aim.X - Stand.X), -(Aim.Z - Stand.Z)));
		M->Player->Pitch = -.1;
	};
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
	{
		FS47MidnightStaffRoom* Room = FS47MidnightStaffRoom::Current();
		if (!Room || !M->Midnight || M->UI->Modal()) { if (Clock > 40.) Fail(TEXT("the staff room was not built or the card opened at start")); return true; }
		const FString Goal = FS47MidnightStaffRoom::Objective(true, false);
		if (Goal.IsEmpty()) { Fail(TEXT("no punch-in objective")); return true; }
		Face(TEXT("StaffTimeClock"));
		Step = 2; Next = Clock + .5;
		return true;
	}
	case 2:
	{
		const FString Said = M->Midnight->Prompt();
		if (Said != TEXT("Punch in at the time clock")) { Fail(TEXT("clock prompt was '") + Said + TEXT("'")); return true; }
		M->Midnight->Use();
		if (!M->UI->Modal()) { Fail(TEXT("the time clock did not open the timecard")); return true; }
		Step = 3; Next = Clock + .6;
		return true;
	}
	case 3:
		if (!FS47CaseFieldTest::ClickVisibleButton(M, TEXT("Clock in"))) { Fail(TEXT("no Clock in on the card")); return true; }
		Step = 4; Next = Clock + .5;
		return true;
	case 4:
	{
		FS47MidnightStaffRoom* Room = FS47MidnightStaffRoom::Current();
		if (!Room || !Room->PunchedIn() || M->UI->Modal()) { Fail(TEXT("the card was not punched in")); return true; }
		Face(TEXT("StaffBoard"));
		Step = 5; Next = Clock + .4;
		return true;
	}
	case 5:
	{
		FS47MidnightStaffRoom* Room = FS47MidnightStaffRoom::Current();
		if (!Room || !Room->Prompt(false, true).StartsWith(TEXT("Read the staff notice board"))) { Fail(TEXT("board prompt missing")); return true; }
		BoardItems = NotesAt(TEXT("board"), Tonight()).Num();
		Reads = Room->ReadsForTest;
		M->Midnight->Use();
		if (!M->UI->Modal() || Room->ReadsForTest == Reads) { Fail(TEXT("the board did not open")); return true; }
		M->UI->Close();
		Face(TEXT("StaffLocker"));
		Step = 6; Next = Clock + .5;
		return true;
	}
	case 6:
	{
		FS47MidnightStaffRoom* Room = FS47MidnightStaffRoom::Current();
		if (!Room || Room->Prompt(false, true) != TEXT("Hide in the end locker")) { Fail(TEXT("locker prompt missing")); return true; }
		if (!Room->Use(false, true) || !Room->InLocker() || !M->Player->bHideLock) { Fail(TEXT("could not get into the locker")); return true; }
		Step = 7; Next = Clock + 1.;
		return true;
	}
	case 7:
	{
		FS47MidnightStaffRoom* Room = FS47MidnightStaffRoom::Current();
		if (!Room || !Room->Use(false, true) || Room->InLocker() || M->Player->bHideLock) { Fail(TEXT("could not get out of the locker")); return true; }
		Face(TEXT("StaffWindow"));
		Step = 8; Next = Clock + .5;
		return true;
	}
	case 8:
	{
		FS47MidnightStaffRoom* Room = FS47MidnightStaffRoom::Current();
		FVector2D Spot = FVector2D::ZeroVector;
		const FVector2D Clerk(M->Player->Pos.X, M->Player->Pos.Z);
		if (!Room || Room->Prompt(false, true) != TEXT("Look out of the window") || !Room->Use(false, true) || !M->UI->Modal()
			|| !WindowGlimpseSpot(Clerk, Spot) || !IsWindowSpot(Spot)) { Fail(TEXT("the window did not open or give its glimpse spot")); return true; }
		M->UI->Close();
		UE_LOG(LogS47StaffRoom, Display, TEXT("S47 Midnight staff room PASS: punched in at the time clock, board opened with %d items, hid in the end locker and came out, looked out of the window (glimpse spot %.2f,%.2f)"),
			BoardItems, Spot.X, Spot.Y);
		Step = -1;
		FPlatformMisc::RequestExitWithStatus(false, 0);
		return true;
	}
	default: return true;
	}
}
#endif
