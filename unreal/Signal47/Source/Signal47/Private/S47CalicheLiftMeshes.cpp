#include "S47CalicheLiftInternal.h"


const TCHAR* S47CalicheLift::Name(EObject O) { return SCL::RowOf(O).Name; }
const TCHAR* S47CalicheLift::ConfigName(EObject O) { return SCL::RowOf(O).Config; }
const TCHAR* S47CalicheLift::Folder(EObject O) { return SCL::RowOf(O).Folder; }
bool S47CalicheLift::IsBaked(EObject O) { return O != EObject::Count && SCL::RowOf(O).bBaked; }
bool S47CalicheLift::IsWave2(EObject O) { return O != EObject::Count && SCL::RowOf(O).bWave2; }
bool S47CalicheLift::OptionalOld(EObject O) { return O != EObject::Count && SCL::RowOf(O).bOptionalOld; }
bool S47CalicheLift::IsNew(EObject O) { return O != EObject::Count && SCL::RowOf(O).bNew; }

// ---- MODELS5 ----
TConstArrayView<const TCHAR*> S47CalicheLift::CarLiftCars()
{
	// MODELS5 review: a car no local owns or drives in (S47MidnightTraffic's models: the eight's, the plain Fairheaven, the convertible,
	// the motorhome, the heavy truck; a copy's "wrong car" from the same set): the county motor pool's sedan, in for service. Night
	// Shift's customers can never be the car on the lift. (Measured at runtime; a car over 5.6 x 2.05 m or with its length across is
	// turned or left off, said)
	static const TCHAR* const Cars[] = {
		TEXT("/Game/Free/ServiceFleet/SM_SaroPark_Sedan"),
	};
	return MakeArrayView(Cars);
}
S47CalicheLift::FCarLiftPlan S47CalicheLift::CarLiftPlan(int32 NightOrDay, bool bNightShift)
{
	// about one night or day in three a car stands raised (never Night Shift's first night: the owner wants night 1 clean); the same key
	// the same plan (NightOrDay: Night Shift's night number, which the co-op guest takes from the host; the other modes' Freeform day)
	FCarLiftPlan P;
	const uint32 H = HashCombine(GetTypeHash(NightOrDay), bNightShift ? 0x5ca1ab1eu : 0x0ddba11u);
	if (NightOrDay <= 0 || (bNightShift && NightOrDay <= 1) || H % 3u != 0u) return P;
	P.Raise = SCL::RaiseMax;
	P.Car = int32((H / 3u) % uint32(CarLiftCars().Num()));
	P.bTurned = ((H / 7u) & 1u) != 0u;
	return P;
}
void S47CalicheLift::SetHostNight(int32 Night) { SCL::State().HostNight = FMath::Max(0, Night); }
bool S47CalicheLift::CarLiftFigureBlock(FBox2D& Out)
{
	// the raised car's footprint (three X and Z) for the figures' paths only (Night Shift's Blocks): a tall figure does not walk under
	// the car's belly; the clerk walks under it (no web rectangle)
	const SCL::FState& S = SCL::State();
	const UStaticMeshComponent* Car = S.Car.Get();
	if (!Car || Car->bHiddenInGame || !Car->IsVisible() || S.CarApplied.Raise <= 0.0) return false;
	Out = SCL::FootOf(Car);
	return true;
}
void S47CalicheLift::SetCarLift(const FCarLiftPlan& Plan) { SCL::State().CarPlan = Plan; }
double S47CalicheLift::CarLiftReach(double Along, double Across) { return FMath::Sqrt(FMath::Square(Along - .19) + FMath::Square(1.725 - Across)); }
void S47CalicheLift::SetMopWater(float Dirt) { SCL::State().MopDirt = FMath::IsFinite(Dirt) ? FMath::Clamp(Dirt, 0.f, 1.f) : 0.f; }
int32 S47CalicheLift::IceDoorAtView(const FVector& EyeUE, const FVector& ForwardUE)
{
	if (!Shows(EObject::IceBox)) return INDEX_NONE;
	int32 Best = INDEX_NONE;
	double BestDot = .90;
	for (const SCL::FPart& P : SCL::State().Baked[int32(EObject::IceBox)].Parts)
	{
		const UStaticMeshComponent* C = P.C.Get();
		if (!C || P.Role != SCL::FPlace::ERole::IceDoor || !C->IsVisible()) continue;
		// the handle where the door stands now (open or shut), within 2 m and looked at (its place read once at the build)
		const FVector Handle = C->GetComponentTransform().TransformPosition(P.Handle);
		const FVector To = Handle - EyeUE;
		const double Dist = To.Size();
		const double Dot = Dist > 1.0 ? FVector::DotProduct(To / Dist, ForwardUE.GetSafeNormal()) : 1.0;
		if (Dist > 200.0 || Dot <= BestDot) continue;
		// MODELS5 review: and seen: nothing drawn between the eye and the handle (a wall, the pump island, a car: no prompt through it)
		if (US47Main* M = SCL::State().Main.Get())
		{
			FHitResult Hit;
			if (FS47MidnightStation::VisibleSurface(M, EyeUE, Handle, Hit) && Hit.Distance < Dist - 6.0 && !SCL::IsIcePart(Hit.GetComponent())) continue;
		}
		BestDot = Dot; Best = FMath::Clamp(P.Index, 0, 1);
	}
	return Best;
}
FString S47CalicheLift::IceDoorPrompt(int32 Door)
{
	if (Door < 0 || Door > 1) return {};
	return SCL::State().IceWant[Door] > 1.f ? TEXT("Close the ice box") : TEXT("Open the ice box");
}
bool S47CalicheLift::UseIceDoor(int32 Door)
{
	if (Door < 0 || Door > 1 || !Shows(EObject::IceBox)) return false;
	float& Want = SCL::State().IceWant[Door];
	Want = Want > 1.f ? 0.f : SCL::IceFull;
	UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: IceBox: the %s door %s"), Door == 0 ? TEXT("left") : TEXT("right"), Want > 1.f ? TEXT("opened") : TEXT("shut"));
	return true;
}

double S47CalicheLift::StrengthOf(float MasterValue, float SwitchValue) { return SCL::Unit(MasterValue) * SCL::Unit(SwitchValue); }
bool S47CalicheLift::OnAt(double Strength) { return FMath::IsFinite(Strength) && Strength >= .5; }
bool S47CalicheLift::Wanted(EObject O)
{
	if (O == EObject::Count) return false;
	const IConsoleVariable* V = SCL::Master();
	return OnAt(StrengthOf(V ? V->GetFloat() : 1.f, SCL::SwitchOf(O).GetValueOnGameThread()));
}

FString S47CalicheLift::LiftNameOf(const FString& StationMesh) { return StationMesh + TEXT("_Lift"); }
bool S47CalicheLift::IsStationNamed(const FString& MeshName, const FString& Base) { return MeshName == Base || MeshName == LiftNameOf(Base); }

// INT-D321 (the one-station merge): the gate Step draws by (S47OneStation::LookDrawn: every mode with s47.look.OneStation.Gate, else
// Freeform or the Night Shift as before), so the stripped station opens exactly where its modelled parts are drawn
bool S47CalicheLift::LookDrawn(US47Main* M) { return S47OneStation::LookDrawn(M); }

FString S47CalicheLift::StationMeshFor(const FString& StationMesh, US47Main* M)
{
	// MODELS5 review: a mode where Step draws nothing opens on the full station (the stripped one there would be holes only)
	if (!LookDrawn(M)) return StationMesh;
	bool bAny = false;
	for (int32 I = 0; I < SCL::NumObjects; ++I) if (IsBaked(EObject(I)) && Wanted(EObject(I))) bAny = true;
	if (!bAny) return StationMesh;
	const FString Lift = LiftNameOf(StationMesh);
	// MODELS5 review: the stripped station (re-stripped with wave 5) lacks the faces of every baked object, wave 1, 2 and 5 alike, so it
	// opens only with every old part imported: then any switch can go to 0 (or an object without its plan fall back) without a hole
	// (SIGNS review: but the OptionalOld ones, StoreFront and StationSigns, which Step checks by tracing the stripped mesh)
	TArray<FString> Missing;
	StripMissing(StationMesh, Missing);
	if (!Missing.IsEmpty())
	{
		UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: the baked objects not active: %s not imported (the strip pass, prepare_backyard.py --lift); the night opens on %s"), *FString::Join(Missing, TEXT(", ")), *StationMesh);
		return StationMesh;
	}
	UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: the night opens on the stripped station %s"), *Lift);
	return Lift;
}

void S47CalicheLift::StripMissing(const FString& StationMesh, TFunctionRef<bool(const FString&)> Has, TArray<FString>& Missing)
{
	const FString LiftPath = FString::Printf(TEXT("%s/%s"), SCL::StationRoot, *LiftNameOf(StationMesh));
	if (!Has(LiftPath)) Missing.Add(LiftPath);
	for (int32 I = 0; I < SCL::NumObjects; ++I)
		if (IsBaked(EObject(I)) && !OptionalOld(EObject(I)) && !Has(SCL::OldPartPath(EObject(I)))) Missing.Add(SCL::OldPartPath(EObject(I)));
	if (!StationMesh.Contains(TEXT("_NoRegularPump")))
	{
		const FString Regular = FString::Printf(TEXT("%s/Old/SM_CalicheOld_PumpRegular"), SCL::LiftRoot);
		if (!Has(Regular)) Missing.Add(Regular);
	}
}

void S47CalicheLift::StripMissing(const FString& StationMesh, TArray<FString>& Missing)
{
	StripMissing(StationMesh, [](const FString& Path) { return SCL::LoadMesh(Path) != nullptr; }, Missing);
}

bool S47CalicheLift::WaitsForOld(EObject O, bool bOldPart, int32 Trace)
{
	if (!IsWave2(O)) return false;
	// an OptionalOld object: built only where the trace found the stripped mesh clear (not traced: waits, the station's faces stay)
	if (OptionalOld(O)) return Trace != 0;
	return !bOldPart;
}

bool S47CalicheLift::Unstripped(EObject O) { return OptionalOld(O) && SCL::State().Baked[int32(O)].StripTrace == 1; }

UStaticMesh* S47CalicheLift::Mesh(EObject O, const TCHAR* MeshName)
{
	if (O == EObject::Count || !MeshName) return nullptr;
	UStaticMesh* Found = SCL::LoadMesh(SCL::MeshPath(O, MeshName));
	if (!Found && Wanted(O) && SCL::State().CodeSaid[int32(O)].IsEmpty())
		SCL::Say(O, SCL::State().CodeSaid[int32(O)], FString::Printf(TEXT("%s not imported (%s); the cubes stay"), MeshName, *SCL::MeshPath(O, MeshName)));
	return Found;
}

UStaticMeshComponent* S47CalicheLift::MakePart(AActor* Owner, EObject O, const TCHAR* MeshName, const FTransform& World)
{
	UStaticMesh* Found = Owner ? Mesh(O, MeshName) : nullptr;
	return Found ? SCL::NewComponent(Owner, TEXT("S47LiftPart"), Found, World) : nullptr;
}

FName S47CalicheLift::HiddenOldTag() { static const FName Tag(TEXT("S47LiftHiddenOld")); return Tag; }
void S47CalicheLift::RegisterOld(EObject O, USceneComponent* C)
{
	if (!C || O == EObject::Count) return;
	SCL::State().Code[int32(O)].Swaps.Add({ C, false, 0.0, C->GetComponentTransform() });
	SCL::ApplyCode(O, true);
}
void S47CalicheLift::RegisterNew(EObject O, USceneComponent* C, double CounterRestY)
{
	if (!C || O == EObject::Count) return;
	SCL::State().Code[int32(O)].Swaps.Add({ C, true, O == EObject::Checkout ? CounterRestY : 0.0, C->GetComponentTransform() });
	SCL::ApplyCode(O, true);
}
void S47CalicheLift::RegisterPose(EObject O, USceneComponent* C, const FTransform& OldPose, const FTransform& NewPose, double CounterRestY)
{
	if (!C || O == EObject::Count) return;
	SCL::FCode& Code = SCL::State().Code[int32(O)];
	SCL::FPose& P = Code.Poses.AddDefaulted_GetRef();
	P.C = C; P.Old = OldPose; P.New = NewPose; P.RestY = O == EObject::Checkout ? CounterRestY : 0.0;
	// placed now as the lift's state says (the game has just put it at its old pose)
	const bool bOn = Shows(O);
	P.LastPut = SCL::PoseNow(P, bOn, O == EObject::Checkout && bOn && Shows(EObject::Counter));
	C->SetWorldTransform(P.LastPut);
}
void S47CalicheLift::Repose(USceneComponent* C)
{
	if (!C) return;
	for (int32 I = 0; I < SCL::NumObjects; ++I)
		for (SCL::FPose& P : SCL::State().Code[I].Poses)
			if (P.C.Get() == C)
			{
				const EObject O = EObject(I);
				const bool bOn = Shows(O);
				P.LastPut = SCL::PoseNow(P, bOn, O == EObject::Checkout && bOn && Shows(EObject::Counter));
				C->SetWorldTransform(P.LastPut);
				return;
			}
}
bool S47CalicheLift::Shows(EObject O)
{
	if (O == EObject::Count) return false;
	if (IsBaked(O) || IsNew(O))
	{
		const SCL::FBaked& B = SCL::State().Baked[int32(O)];
		return B.Shown == 1;
	}
	return Wanted(O) && SCL::HasLift(SCL::State().Code[int32(O)]);
}
bool S47CalicheLift::Imported(EObject O)
{
	if (!IsBaked(O) && !IsNew(O)) return false;
	SCL::FBaked& B = SCL::State().Baked[int32(O)];
	if (!B.bRead)
	{
		B.bRead = true;
		B.bReadOk = SCL::ReadPlaces(O, B.Places, B.ReadError);
	}
	if (!B.bReadOk) return false;
	for (const SCL::FPlace& P : B.Places) if (!SCL::LoadMesh(SCL::MeshPath(O, P.Mesh))) return false;
	return !IsWave2(O) || OptionalOld(O) || SCL::LoadMesh(SCL::OldPartPath(O)) != nullptr;
}

// ---- SIGNS-20261208 (wave 6) ----
void S47CalicheLift::PoleSignPrices(int32 DayOrNight, bool bNightShift, int32 (&Cents)[3])
{
	// REGULAR, UNLEADED, DIESEL in cents (and 9/10 painted after), spring 1986: the oil slump brought the pump price down all spring (the
	// pumps' own line: "It has come down all spring"), a step a week in the other modes, every five nights in Night Shift's month. The
	// first is the pump island's 89.9 / 94.9 / 92.9. No row reads 4 then 7, no column 4 over 7 (the self-test holds every step to it).
	static const int32 PriceSteps[][3] = { { 89, 94, 92 }, { 88, 93, 91 }, { 86, 91, 89 }, { 85, 90, 88 }, { 83, 89, 87 }, { 82, 88, 86 } };
	const int32 NumSteps = UE_ARRAY_COUNT(PriceSteps);
	const int32 I = FMath::Clamp((FMath::Max(DayOrNight, 1) - 1) / (bNightShift ? 5 : 7), 0, NumSteps - 1);
	for (int32 K = 0; K < 3; ++K) Cents[K] = PriceSteps[I][K];
}

void S47CalicheLift::PriceTiles(const int32 (&Cents)[3], FString (&Tiles)[3])
{
	// three tiles a grade: blank first under a dollar (no dollar digit in 1986), the cents after
	for (int32 K = 0; K < 3; ++K)
	{
		const int32 C = FMath::Clamp(Cents[K], 0, 999);
		Tiles[K] = C < 100 ? FString::Printf(TEXT(" %02d"), C) : FString::Printf(TEXT("%03d"), C);
	}
}

bool S47CalicheLift::DigitsOk(const TArray<FString>& Grid)
{
	for (int32 R = 0; R < Grid.Num(); ++R)
	{
		if (Grid[R].Contains(TEXT("47"))) return false;
		if (R + 1 >= Grid.Num()) continue;
		const int32 N = FMath::Min(Grid[R].Len(), Grid[R + 1].Len());
		for (int32 C = 0; C < N; ++C) if (Grid[R][C] == TEXT('4') && Grid[R + 1][C] == TEXT('7')) return false;
	}
	return true;
}

namespace S47CalicheLiftLocal
{
	// The letter board's lines, one board a day (a night in Night Shift), deadpan: 15 places a line, the atlas's characters only (A to Z,
	// 0 to 9, space . , ! ? & - ' / $ cent :). The first is the modeller's default.
	const TCHAR* const BoardLines[][3] = {
		{ TEXT("HOT COFFEE 35\u00A2"), TEXT("ICE  COLD  POP"), TEXT("CLEAN RESTROOMS") },
		{ TEXT("LAST GAS"), TEXT("FOR 61 MILES"), TEXT("THINK IT OVER") },
		{ TEXT("PRAY FOR RAIN"), TEXT("CHECK YOUR OIL"), TEXT("IN THAT ORDER") },
		{ TEXT("DRIVE SAFE"), TEXT("MIND THE DEER"), TEXT("AND THE REST") },
		{ TEXT("CHILI DOGS 89\u00A2"), TEXT("TODAY ONLY"), TEXT("AND TOMORROW") },
		{ TEXT("WE FIX FLATS"), TEXT("THAT IS ALL"), TEXT("WE FIX") },
		{ TEXT("COLD BEER"), TEXT("WARM WELCOME"), TEXT("LUKEWARM COFFEE") },
		{ TEXT("ICE $1 A BAG"), TEXT("BLOCK ICE $1.25"), TEXT("NO DRY ICE") },
		{ TEXT("OPEN TIL 10"), TEXT("LIGHTS STAY ON"), TEXT("ALL NIGHT") },
		{ TEXT("HELP WANTED"), TEXT("NIGHTS"), TEXT("ASK FOR THE MGR") },
		{ TEXT("FISHING LICENSE"), TEXT("SOLD HERE"), TEXT("NO FISH HERE") },
		{ TEXT("STAY ON ROADS"), TEXT("AFTER DARK"), TEXT("SHERIFF SAYS") },
	};
	constexpr int32 NumBoards = UE_ARRAY_COUNT(BoardLines);
	// the board as words in a sentence: each line's runs of blanks as one, the lines joined with a slash
	FString BoardWords(const FString (&Board)[3])
	{
		TArray<FString> Words;
		for (const FString& Line : Board)
		{
			TArray<FString> Parts;
			Line.ParseIntoArray(Parts, TEXT(" "), true);
			if (!Parts.IsEmpty()) Words.Add(FString::Join(Parts, TEXT(" ")));
		}
		return FString::Join(Words, TEXT(" / "));
	}
}

void S47CalicheLift::ReaderBoard(int32 DayOrNight, bool bNightShift, FString (&Lines)[3])
{
	const int32 D = FMath::Max(DayOrNight, 1);
	const int32 I = (bNightShift ? D + 5 : D - 1) % SCL::NumBoards;
	for (int32 K = 0; K < 3; ++K) Lines[K] = SCL::BoardLines[I][K];
}

FString S47CalicheLift::Centred(const FString& Line)
{
	const FString Cut = Line.Left(15);
	FString Out = FString::ChrN((15 - Cut.Len() + 1) / 2, TEXT(' ')) + Cut;
	while (Out.Len() < 15) Out.AppendChar(TEXT(' '));
	return Out;
}

FString S47CalicheLift::PoleSignUse()
{
	if (!Shows(EObject::StationSigns)) return TEXT("GAS. DIESEL. No brand, just the words.");
	const SCL::FState& S = SCL::State();
	int32 Cents[3];
	FString Board[3];
	PoleSignPrices(S.SignDay, S.bSignShift, Cents);
	ReaderBoard(S.SignDay, S.bSignShift, Board);
	return FString::Printf(TEXT("MESA, in a red ring. REGULAR %d.9, UNLEADED %d.9, DIESEL %d.9. Under the prices, in loose black letters: %s."), Cents[0], Cents[1], Cents[2], *SCL::BoardWords(Board));
}

FString S47CalicheLift::PoleSignLook()
{
	if (!Shows(EObject::StationSigns)) return TEXT("GAS. DIESEL. Two rows of glass tubes above the price board.");
	const SCL::FState& S = SCL::State();
	FString Board[3];
	ReaderBoard(S.SignDay, S.bSignShift, Board);
	return FString::Printf(TEXT("MESA in a red ring, the prices under it, and a board of loose letters: %s."), *SCL::BoardWords(Board));
}

FString S47CalicheLift::PumpsUse()
{
	int32 Cents[3] = { 89, 94, 92 };
	if (Shows(EObject::StationSigns)) PoleSignPrices(SCL::State().SignDay, SCL::State().bSignShift, Cents);
	return FString::Printf(TEXT("Regular, %d.9. It has come down all spring. The nozzles are padlocked for the night."), Cents[0]);
}

// (SIGNS review: on the world's game time, which stands still while a talk or the menu pauses the game, so the knock's time is not
// eaten by the conversation it opens)
void S47CalicheLift::OpenPaySash(double Seconds)
{
	const UStaticMeshComponent* Station = AS47Props::PlacedMesh(SCL::StationId);
	const UWorld* World = Station ? Station->GetWorld() : nullptr;
	if (!World) return;
	SCL::State().SashUntil = World->GetTimeSeconds() + (FMath::IsFinite(Seconds) ? FMath::Max(0.0, Seconds) : 0.0);
}
double S47CalicheLift::PaySashRaise() { return SCL::State().SashRaise; }

void S47CalicheLift::StoreGlassParts(TArray<UStaticMeshComponent*>& Out)
{
	const SCL::FBaked& B = SCL::State().Baked[int32(EObject::StoreFront)];
	for (const SCL::FPart& P : B.Parts)
		if (UStaticMeshComponent* C = P.C.Get(); C && C->GetMaterialIndex(TEXT("M_StoreGlass")) != INDEX_NONE) Out.Add(C);
	// SIGNS review (L-12 at .StoreFront 0): the strip moved the shop window's own pane (M_GlassNight, both sides, the station's only
	// such quad) into SM_CalicheOld_StoreFront. Where the stripped station still has that slot, the old part takes the station's
	// material every frame (SyncBaked), L-12's instance with it, and is left alone here (two owners would fight); where the slot went
	// with the pane, the old part keeps the imported M_GlassNight and L-12 mirrors it as its own pane
	for (const SCL::FOld& Old : B.Olds)
	{
		UStaticMeshComponent* C = Old.C.Get();
		if (!C) continue;
		const TArray<FName> Names = C->GetMaterialSlotNames();
		bool bOwn = false;
		for (int32 I = 0; I < Names.Num(); ++I)
			if (Names[I].ToString().Contains(TEXT("GlassNight")) && (!Old.ToStation.IsValidIndex(I) || Old.ToStation[I] == INDEX_NONE)) bOwn = true;
		if (bOwn) Out.Add(C);
	}
}

bool S47CalicheLift::NeonSignShows(bool bNeon, bool bWindow, bool bStoreFront) { return bNeon && (!bWindow || bStoreFront); }
bool S47CalicheLift::OldPoleShows(bool bStationSigns) { return !bStationSigns; }
// (the tip from +Z toward -Y: about +X by +v (0,0,1) goes to (0, -sin v, cos v); the sign's local Y is the viewer's left)
FQuat S47CalicheLift::NeonHandQuat(double ClockwiseDeg) { return FQuat(FVector::XAxisVector, FMath::DegreesToRadians(ClockwiseDeg)); }

void S47CalicheLift::CheckSigns(TArray<FString>& Parts, TArray<FString>& Missing)
{
	const SCL::FState& S = SCL::State();
	if (Shows(EObject::NeonSigns))
	{
		const SCL::FBaked& B = S.Baked[int32(EObject::NeonSigns)];
		int32 NShown = 0, NWindow = 0, NWindowShown = 0, NLit = 0;
		for (const SCL::FPart& P : B.Parts)
		{
			const UStaticMeshComponent* C = P.C.Get();
			if (!C || P.Role != SCL::FPlace::ERole::NeonSign) continue;
			NWindow += P.bWindow ? 1 : 0;
			if (C->bHiddenInGame) continue;
			++NShown;
			NWindowShown += P.bWindow ? 1 : 0;
		}
		for (const SCL::FBaked::FLamp& L : B.Lamps) NLit += L.Light.IsValid() && L.Light->GetVisibleFlag() ? 1 : 0;
		const bool bStore = Shows(EObject::StoreFront);
		Parts.Add(FString::Printf(TEXT("NeonSigns (%d lit signs, %d of %d window signs, %d lights on, %d tired tubes)"), NShown, NWindowShown, NWindow, NLit, S.FlickerGroups.Num()));
		// (the window signs hang in the shop front's reveal: all of them with it, none without it)
		if (NWindowShown != (NeonSignShows(true, true, bStore) ? NWindow : 0))
			Missing.Add(bStore ? TEXT("NeonSigns' window signs") : TEXT("NeonSigns' window signs hang without the shop front"));
	}
	if (Shows(EObject::StoreFront))
	{
		bool bSash = false;
		for (const SCL::FPart& P : S.Baked[int32(EObject::StoreFront)].Parts) bSash |= P.C.IsValid() && P.Role == SCL::FPlace::ERole::PaySash;
		Parts.Add(FString::Printf(TEXT("StoreFront (pay sash %s, raised %.2f m)"), bSash ? TEXT("made") : TEXT("MISSING"), S.SashRaise));
		if (!bSash) Missing.Add(TEXT("StoreFront's pay sash"));
	}
	if (Shows(EObject::StationSigns))
	{
		int32 Cents[3];
		FString PriceRows[3], Board[3];
		PoleSignPrices(S.SignDay, S.bSignShift, Cents);
		PriceTiles(Cents, PriceRows);
		ReaderBoard(S.SignDay, S.bSignShift, Board);
		Parts.Add(FString::Printf(TEXT("StationSigns (prices %d.9/%d.9/%d.9, board %s)"), Cents[0], Cents[1], Cents[2], *SCL::BoardWords(Board)));
		if (!DigitsOk({ PriceRows[0], PriceRows[1], PriceRows[2] })) Missing.Add(TEXT("StationSigns' prices keep the 47 rule"));
		if (const UStaticMeshComponent* Faces = AS47Props::PlacedMesh(SCL::OldSignId); Faces && !Faces->bHiddenInGame) Missing.Add(TEXT("the old pole sign's faces hidden"));
		if (AS47Props::LitLevel(SCL::OldSignId) > 0.f) Missing.Add(TEXT("the old pole sign's red lights off"));
	}
	else if (const UStaticMeshComponent* Faces = AS47Props::PlacedMesh(SCL::OldSignId); Faces && Faces->bHiddenInGame) Missing.Add(TEXT("the old pole sign's faces (the new one does not show)"));
}

void S47CalicheLift::SetCoolerGlow(float Factor) { SCL::State().CoolerGlow = FMath::IsFinite(Factor) ? FMath::Max(0.f, Factor) : 1.f; }

double S47CalicheLift::TubeYaw(const FString& Along, const FString& Stub)
{
	// the mesh's +X is three's +x at yaw 0; three's +z is Unreal +Y (S47Three::ToUE), so +90
	if (Along.Equals(TEXT("x"), ESearchCase::IgnoreCase)) return Stub == TEXT("+x") ? 0.0 : Stub == TEXT("-x") ? 180.0 : std::numeric_limits<double>::quiet_NaN();
	if (Along.Equals(TEXT("z"), ESearchCase::IgnoreCase)) return Stub == TEXT("+z") ? 90.0 : Stub == TEXT("-z") ? -90.0 : std::numeric_limits<double>::quiet_NaN();
	return std::numeric_limits<double>::quiet_NaN();
}

double S47CalicheLift::CounterTopY()
{
	return SCL::Num(SCL::Config(EObject::Counter), TEXT("top_y"), std::numeric_limits<double>::quiet_NaN());
}
double S47CalicheLift::CounterDrop(double RestY, double TopY)
{
	const double D = RestY - TopY;
	return FMath::IsFinite(D) && D > 0.0 && D < .03 ? D : 0.0;
}

bool S47CalicheLift::FitGondolaCap(double AimZ, double Across, double OldDeckUp, double HalfWidth, FShelfFit& Out)
{
	const TSharedPtr<FJsonObject>& G = SCL::Config(EObject::Gondola);
	const TSharedPtr<FJsonObject> Runs = SCL::Obj(G, TEXT("runs"));
	const TSharedPtr<FJsonObject> Strip = SCL::Obj(SCL::Obj(G, TEXT("facing_grid")), TEXT("price_strip"));
	const TSharedPtr<FJsonObject> Sd = SCL::Obj(G, TEXT("stock_display"));
	if (!Runs.IsValid() || !FMath::IsFinite(AimZ) || !FMath::IsFinite(Across) || !FMath::IsFinite(OldDeckUp)) return false;
	// the strip's front: on a shelf the grid's own offset from the facing line; on the base the cap's nose, measured on the stock
	// display's base deck (its town x against that deck's facing line in town metres)
	const double ShelfOut = SCL::Num(Strip, TEXT("in_front_of_facing_line_shelf"), std::numeric_limits<double>::quiet_NaN());
	double BaseOut = std::numeric_limits<double>::quiet_NaN();
	{
		const TArray<TSharedPtr<FJsonValue>>* Ids = nullptr;
		FString BaseId;
		if (Sd.IsValid() && Sd->TryGetArrayField(TEXT("decks"), Ids) && Ids && Ids->Num() > 0 && (*Ids)[0].IsValid()) (*Ids)[0]->TryGetString(BaseId);
		for (const TSharedPtr<FJsonObject>& D : SCL::Objs(SCL::Obj(Runs, *SCL::Str(Sd, TEXT("run"))), TEXT("decks")))
		{
			double Town[3];
			if (SCL::Str(D, TEXT("id")) == BaseId && SCL::Str(D, TEXT("kind")) == TEXT("base") && SCL::Nums(D, TEXT("first_facing_front_left_town"), 3, Town))
				BaseOut = SCL::Num(Sd, TEXT("cap_base_front_x_town"), std::numeric_limits<double>::quiet_NaN()) - Town[0];
		}
	}
	TArray<FString> Keys;
	for (const auto& Pair : Runs->Values) Keys.Add(FString(Pair.Key));
	Keys.Sort();
	for (const FString& K : Keys)
	{
		// the run's decks that face the aisle (+x) with their facings along +z over AimZ: the east cap
		TSharedPtr<FJsonObject> Best;
		double BestOff = .15;
		for (const TSharedPtr<FJsonObject>& D : SCL::Objs(SCL::Obj(Runs, *K), TEXT("decks")))
		{
			double First[3], OutV[3], Along[3];
			const double W = SCL::Num(D, TEXT("facing_width"), 0), N = SCL::Num(D, TEXT("facings"), 0);
			if (!SCL::Nums(D, TEXT("first_facing_front_left_three_world"), 3, First) || !SCL::Nums(D, TEXT("out"), 3, OutV) || !SCL::Nums(D, TEXT("along"), 3, Along)
				|| OutV[0] < .99 || Along[2] < .99 || W <= 0 || N < 1 || AimZ < First[2] || AimZ > First[2] + W * N) continue;
			const double Off = FMath::Abs(SCL::Num(D, TEXT("height_over_floor"), 1e9) - OldDeckUp);
			if (Off < BestOff) { BestOff = Off; Best = D; }
		}
		if (!Best.IsValid()) continue;
		double First[3];
		SCL::Nums(Best, TEXT("first_facing_front_left_three_world"), 3, First);
		const double W = SCL::Num(Best, TEXT("facing_width"), 0), N = SCL::Num(Best, TEXT("facings"), 0);
		const double StripOut = SCL::Str(Best, TEXT("kind")) == TEXT("base") ? BaseOut : ShelfOut;
		if (!FMath::IsFinite(StripOut)) return false;
		double Z = AimZ + Across;
		// a half-width tag (two to a deck) on its nearest facing's centre, not on the edge between two facings
		if (Across != 0.0) Z = First[2] + W * (FMath::Clamp(FMath::RoundToDouble((Z - First[2]) / W - .5), 0.0, N - 1.0) + .5);
		// and the whole tag on the deck
		if (2.0 * HalfWidth <= W * N) Z = FMath::Clamp(Z, First[2] + HalfWidth, First[2] + W * N - HalfWidth);
		Out.DeckUp = SCL::Num(Best, TEXT("height_over_floor"), 0);
		Out.Across = Z - AimZ;
		Out.FrontX = First[0];
		Out.HolderX = First[0] + StripOut + .0065;
		Out.AlongFacings = (Z - First[2]) / W;
		Out.DeckFacings = N;
		Out.Deck = SCL::Str(Best, TEXT("id"));
		// the deck's grid (wave 2, the goods): its top at the first facing's front-left corner, out and along as gondola.json says
		double OutV[3], AlongV[3];
		SCL::Nums(Best, TEXT("out"), 3, OutV);
		SCL::Nums(Best, TEXT("along"), 3, AlongV);
		Out.Origin3 = FVector(First[0], First[1], First[2]);
		Out.Out3 = FVector(OutV[0], OutV[1], OutV[2]).GetSafeNormal();
		Out.Along3 = FVector(AlongV[0], AlongV[1], AlongV[2]).GetSafeNormal();
		Out.Pitch = W;
		Out.Depth = SCL::Num(Best, TEXT("facing_depth"), 0);
		Out.Columns = int32(N);
		Out.Level = -1;
		Out.bBase = SCL::Str(Best, TEXT("kind")) == TEXT("base");
		return true;
	}
	return false;
}

bool S47CalicheLift::FitCooler(double AimZ, double Across, double OldDeckUp, FShelfFit& Out)
{
	const TSharedPtr<FJsonObject>& J = SCL::Config(EObject::Cooler);
	const TSharedPtr<FJsonObject> Place = SCL::Obj(J, TEXT("placement"));
	const TSharedPtr<FJsonObject> Shelves = SCL::Obj(J, TEXT("shelves"));
	const TSharedPtr<FJsonObject> Grid = SCL::Obj(J, TEXT("facing_grid"));
	FVector At;
	double FirstSlot[3];
	if (!SCL::Vec(Place, TEXT("three_world_m"), At) || !SCL::Nums(Grid, TEXT("first_slot_shelf_local_m"), 3, FirstSlot)
		|| !FMath::IsFinite(AimZ) || !FMath::IsFinite(Across) || !FMath::IsFinite(OldDeckUp)) return false;
	const double Depth = SCL::Num(SCL::Obj(Shelves, TEXT("size_m")), TEXT("depth"), 0), FacingDepth = SCL::Num(Grid, TEXT("facing_depth"), 0);
	if (Depth <= 0 || FacingDepth <= 0) return false;
	const FTransform Case = SCL::Placed(At, SCL::Num(Place, TEXT("yaw_unreal_deg"), 0));
	// the wire-shelf level nearest the old deck
	int32 Level = INDEX_NONE;
	double Up = 0, BestOff = .2;
	const TArray<TSharedPtr<FJsonValue>>* Levels = nullptr;
	if (Shelves.IsValid() && Shelves->TryGetArrayField(TEXT("levels_above_floor_m"), Levels) && Levels)
		for (int32 I = 0; I < Levels->Num(); ++I)
		{
			double H = 0;
			if ((*Levels)[I].IsValid() && (*Levels)[I]->TryGetNumber(H) && FMath::Abs(H - OldDeckUp) < BestOff) { BestOff = FMath::Abs(H - OldDeckUp); Level = I; Up = H; }
		}
	if (Level == INDEX_NONE) return false;
	// that level's shelf behind the door nearest the mark (the lower z at a tie: the mark's aim is on the post between two doors)
	TSharedPtr<FJsonObject> Shelf;
	FVector Centre = FVector::ZeroVector;
	double BestZ = 1e9;
	for (const TSharedPtr<FJsonObject>& E : SCL::Objs(Shelves, TEXT("instances")))
	{
		FVector Cm;
		if (int32(SCL::Num(E, TEXT("level"), -1)) != Level || !SCL::Vec(E, TEXT("at_mesh_cm"), Cm)) continue;
		const FVector C3 = S47Three::ToThree((FTransform(Cm) * Case).GetLocation());
		const double Off = FMath::Abs(C3.Z - (AimZ + Across));
		if (Off < BestZ - 1e-6 || (Off < BestZ + 1e-6 && C3.Z < Centre.Z)) { BestZ = Off; Shelf = E; Centre = C3; }
	}
	if (!Shelf.IsValid()) return false;
	// the shelf's own metres have the glass at -y (the mesh's +Y in cm): row 0's front and the shelf's front edge
	FVector Cm;
	SCL::Vec(Shelf, TEXT("at_mesh_cm"), Cm);
	auto World = [&Case, &Cm](double YbM) { return S47Three::ToThree((FTransform(Cm + FVector(0, -YbM * 100.0, 0)) * Case).GetLocation()); };
	Out.DeckUp = Up;
	Out.Across = Centre.Z - AimZ;
	Out.FrontX = World(FirstSlot[1] - FacingDepth * .5).X;
	Out.HolderX = World(-Depth * .5).X + .0065;
	Out.Deck = FString::Printf(TEXT("door %d shelf %d"), int32(SCL::Num(Shelf, TEXT("door"), -1)), Level);
	// the shelf's grid (wave 2, the goods): column c, row r has its centre at the shelf's own (first_x + c w, first_y + r w); row 0 at the
	// glass (the shelf's -y), the units' bottoms on the shelf (z 0)
	const double Cell = SCL::Num(Grid, TEXT("facing_width"), 0);
	auto ShelfAt = [&Case, &Cm](double Xm, double Ym) { return S47Three::ToThree((FTransform(Cm + FVector(Xm * 100.0, -Ym * 100.0, 0)) * Case).GetLocation()); };
	Out.Origin3 = ShelfAt(FirstSlot[0] - Cell * .5, FirstSlot[1] - FacingDepth * .5);
	Out.Along3 = (ShelfAt(1, 0) - ShelfAt(0, 0)).GetSafeNormal();
	Out.Out3 = (ShelfAt(0, -1) - ShelfAt(0, 0)).GetSafeNormal();
	Out.Pitch = Cell;
	Out.Depth = FacingDepth * SCL::Num(Grid, TEXT("rows_deep"), 0);
	Out.Columns = int32(SCL::Num(Grid, TEXT("facings_per_shelf"), 0));
	Out.Level = Level;
	Out.bBase = false;
	return true;
}

bool S47CalicheLift::OnGondola(const FVector& A, const FVector& B)
{
	const FVector Mid = (A + B) * .5;
	const TSharedPtr<FJsonObject> Runs = SCL::Obj(SCL::Config(EObject::Gondola), TEXT("runs"));
	if (!Runs.IsValid()) return false;
	for (const auto& Pair : Runs->Values)
	{
		const TSharedPtr<FJsonObject>* R = nullptr;
		double Rect[4];
		if (Pair.Value.IsValid() && Pair.Value->TryGetObject(R) && R && SCL::Nums(*R, TEXT("walk_rect_station_local"), 4, Rect)
			&& Mid.X > Rect[0] - .05 && Mid.X < Rect[1] + .05 && Mid.Z > Rect[2] - .05 && Mid.Z < Rect[3] + .05) return true;
	}
	return false;
}

void S47CalicheLift::Step(US47Main* M)
{
	if (!M) return;
	SCL::FState& S = SCL::State();
	UStaticMeshComponent* Station = AS47Props::PlacedMesh(SCL::StationId);
	const UWorld* World = M->Web.Get() ? M->Web->GetWorld() : (Station ? Station->GetWorld() : M->GetWorld());
	if (!S47CountyMap::IsFuelOrigin(World))
	{
		for (int32 I = 0; I < SCL::NumObjects; ++I)
		{
			SCL::ClearBaked(EObject(I), S.Baked[I]);
			S.Baked[I].Said.Reset();
		}
		if (AS47Web* Web = M->Web.Get())
			Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& R) { return R.Id.StartsWith(TEXT("lift:")); });
		S.CoolerBase.Reset();
		S.CoolerGlowApplied = -1.f;
		S.SashUntil = -1.0;
		S.SashRaise = 0.0;
		S.IceApplied[0] = S.IceApplied[1] = -1.f;
		S.bCarMissingSaid = false;
		S.FlickerDay = INT32_MIN;
		S.FlickerGroups.Reset();
		S.For.Reset();
		S.ForMesh.Reset();
		S.IceWeb.Reset();
		S.Main.Reset();
		return;
	}
	const bool bFree = S47OneStation::LookDrawn(M); // ONE-STATION-20261208 (s47.look.OneStation.Gate): every mode; 0 Freeform or the Night Shift, as before
	UStaticMesh* StationMesh = Station ? Station->GetStaticMesh().Get() : nullptr;
	if (S.For.Get() != Station || S.ForMesh.Get() != StationMesh)
	{
		for (int32 I = 0; I < SCL::NumObjects; ++I) { SCL::ClearBaked(EObject(I), S.Baked[I]); S.Baked[I].Said.Reset(); }
		S.SashUntil = -1.0; // (a new world's game time starts again at 0)
		S.For = Station;
		S.ForMesh = StationMesh;
	}
	const FString MeshName = Station && StationMesh && bFree ? StationMesh->GetName() : FString();
	const bool bStripped = MeshName.EndsWith(TEXT("_Lift"));
	S.bNoRegular = MeshName.Contains(TEXT("_NoRegularPump"));
	// MODELS5: tonight's (Night Shift) or today's (the other modes) car on the lift; the ice box's web for its walk block and its doors
	{
		// (MODELS5 review: Night Shift by its night number, a co-op guest's from the host's snapshot, so both see the same car)
		const bool bShift = M->Midnight.IsValid();
		if (!bShift) S.HostNight = 0;
		const int32 Key = bShift ? (M->Midnight->IsCountyFloor() && S.HostNight > 0 ? S.HostNight : M->Midnight->NightNumber()) : (M->Freeform ? M->Freeform->Day() : 0);
		S.CarPlan = CarLiftPlan(Key, bShift);
		S.IceWeb = M->Web.Get();
		S.Main = M;
		// MODELS5 review: a new mode shuts the ice box (a door left open in one mode is not open in the next)
		const int32 ModeKey = int32(M->SessionMode) * 2 + (bShift ? 1 : 0);
		if (ModeKey != S.ModeKey)
		{
			S.ModeKey = ModeKey;
			for (int32 D = 0; D < 2; ++D) S.IceWant[D] = S.IceOpen[D] = 0.f;
		}
		const float Dt = FMath::Clamp(float(FApp::GetDeltaTime()), 0.f, .1f);
		for (int32 D = 0; D < 2; ++D) S.IceOpen[D] = FMath::FInterpConstantTo(S.IceOpen[D], S.IceWant[D], Dt, SCL::IceSpeed);
		// SIGNS-20261208: the pole sign's prices and board for the same day or night as the car on the lift; the pay sash up a hand's
		// width while a knock's time runs (only where the shop front shows), else down, at a quarter metre a second
		S.SignDay = FMath::Max(1, Key);
		S.bSignShift = bShift;
		const UWorld* SashWorld = Station ? Station->GetWorld() : nullptr;
		const double SashWant = SashWorld && SashWorld->GetTimeSeconds() < S.SashUntil && Shows(EObject::StoreFront) ? SCL::SashHandWidth : 0.0;
		const double SashStep = SCL::SashSpeed * double(Dt);
		S.SashRaise = SashWant > S.SashRaise ? FMath::Min(SashWant, S.SashRaise + SashStep) : FMath::Max(SashWant, S.SashRaise - SashStep);
	}
	for (int32 I = 0; !MeshName.IsEmpty() && I < SCL::NumObjects; ++I)
	{
		// MODELS5: an object with no old part (the ice box) on any station, stripped or not
		const EObject O = EObject(I);
		if (!IsNew(O)) continue;
		SCL::FBaked& B = S.Baked[I];
		if (!B.bRead) { B.bRead = true; B.bReadOk = SCL::ReadPlaces(O, B.Places, B.ReadError); }
		if (!B.bBuilt)
		{
			if (B.bReadOk) SCL::BuildBaked(O, B, Station);
			else { B.bBuilt = true; if (Wanted(O)) SCL::Say(O, B.Said, B.ReadError + (O == EObject::IceBox ? TEXT("; no ice box, as before") : TEXT("; none, as before"))); }
		}
		const bool bLift = B.bLiftOk && Wanted(O);
		if (B.Shown != int8(bLift)) SCL::ShowBaked(O, B, Station, bLift);
		SCL::SyncBaked(O, B, Station);
	}
	for (int32 I = 0; !MeshName.IsEmpty() && I < SCL::NumObjects; ++I)
	{
		const EObject O = EObject(I);
		if (!IsBaked(O)) continue;
		SCL::FBaked& B = S.Baked[I];
		if (!bStripped)
		{
			// (said once per station mesh: the reason is not formatted every frame)
			if (B.Said.IsEmpty() && Wanted(O)) SCL::Say(O, B.Said, FString::Printf(TEXT("the station is %s, the full mesh with its own %s (the strip pass and import not in, or s47.look.GasModels was 0 when the night opened)"),
				*MeshName, Name(O)));
			continue;
		}
		// (a guard only: StationMeshFor opens the stripped station only with every baked object's old part imported, so this holds
		// for a station stripped before wave 2, which still has this object's faces. A station stripped later without the old part
		// would show a hole here: the warning says so)
		// SIGNS review: an OptionalOld object waits by the trace, not by its old part (see WaitsForOld)
		if (OptionalOld(O) && B.StripTrace < 0 && !B.bBuilt)
		{
			B.StripTrace = SCL::TraceOldFaces(O, Station);
			UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s: the stripped station %s traced where its old faces stood: %s"), Name(O), *MeshName,
				B.StripTrace == 1 ? TEXT("still there (stripped before wave 6): left as the station draws it") : B.StripTrace == 0 ? TEXT("clear") : TEXT("not traced"));
		}
		if (OptionalOld(O) && !B.bBuilt && WaitsForOld(O, SCL::LoadMesh(SCL::OldPartPath(O)) != nullptr, B.StripTrace))
		{
			if (B.Said.IsEmpty() && Wanted(O)) SCL::Say(O, B.Said, FString::Printf(TEXT("the stripped station %s still has its own %s (stripped before wave 6): the new one waits for a re-strip"),
				*MeshName, Name(O)));
			continue;
		}
		if (OptionalOld(O) && !B.bBuilt && !SCL::LoadMesh(SCL::OldPartPath(O)) && B.Said.IsEmpty())
			UE_LOG(LogS47CalicheLift, Warning, TEXT("S47: caliche lift: %s: the stripped station %s lacks its old faces and %s is not imported: at switch 0 that part is a hole (run import_backyard.py)"),
				Name(O), *MeshName, *SCL::OldPartPath(O));
		if (!OptionalOld(O) && WaitsForOld(O, B.bBuilt || SCL::LoadMesh(SCL::OldPartPath(O)) != nullptr, -1))
		{
			if (B.Said.IsEmpty() && Wanted(O)) SCL::Say(O, B.Said, FString::Printf(TEXT("%s not imported: %s has its own %s only if stripped before that wave, else that part of the shop is missing"),
				*SCL::OldPartPath(O), *MeshName, Name(O)));
			continue;
		}
		if (!B.bRead)
		{
			B.bRead = true;
			B.bReadOk = SCL::ReadPlaces(O, B.Places, B.ReadError);
		}
		if (!B.bBuilt)
		{
			if (B.bReadOk) SCL::BuildBaked(O, B, Station);
			else
			{
				// the stripped station without a plan for the lift: the old part keeps the shop whole
				B.bBuilt = true;
				SCL::Say(O, B.Said, B.ReadError + TEXT("; the old part is shown"));
				SCL::MakeOld(O, B, Station);
			}
			if (B.Olds.IsEmpty() || B.bOldMissing)
				UE_LOG(LogS47CalicheLift, Warning, TEXT("S47: caliche lift: %s: an old part (%s) is missing on the stripped station %s: that part of the shop is not drawn at switch 0"),
					Name(O), *FString::Join(SCL::OldNames(O), TEXT(", ")), *MeshName);
		}
		// (the goods stand on the modelled caps and cooler shelf: drawn only while those show and the night's drawer stands for every
		// stripped shelf, else the baked goods stay: with s47.caliche.WholeShop 0 nothing draws the snack, motor and cooler shelves)
		const bool bLift = B.bLiftOk && Wanted(O) && (O != EObject::Goods || (Shows(EObject::Gondola) && Shows(EObject::Cooler) && S.bGoodsCovered));
		if (B.Shown != int8(bLift)) SCL::ShowBaked(O, B, Station, bLift);
		SCL::SyncBaked(O, B, Station);
	}
	// the registered parts and marks after the baked objects (Checkout follows Counter's top; the stock marks follow Gondola and Cooler)
	for (int32 I = 0; I < SCL::NumObjects; ++I) SCL::ApplyCode(EObject(I), false);
	SCL::StepCoolerGlow();
}

// ---- wave 2: the goods (stock slice 2) ----
namespace S47CalicheLiftLocal
{
	// a unit of goods.json: its footprint and height, and what its fit says for one kind of shelf
	struct FUnit
	{
		FString Name, Mesh;
		double W = 0, D = 0, H = 0;
		bool bRound = false; // turned freely on the shelf (cans, tins, the bottle, the tape roll): the footprint is a circle
		TSharedPtr<FJsonObject> Fit;
	};
	bool UnitOf(const FString& Unit, FUnit& Out)
	{
		for (const TSharedPtr<FJsonObject>& U : Objs(Config(EObject::Goods), TEXT("units")))
		{
			if (Str(U, TEXT("name")) != Unit) continue;
			double Foot[2];
			if (!Nums(U, TEXT("footprint_m"), 2, Foot)) return false;
			Out.Name = Unit;
			Out.Mesh = Str(U, TEXT("mesh"));
			Out.W = Foot[0]; Out.D = Foot[1];
			Out.H = Num(U, TEXT("height_m"), 0);
			Out.bRound = Unit.Contains(TEXT("Can")) || Unit.Contains(TEXT("Tin")) || Unit.Contains(TEXT("Bottle")) || Unit.Contains(TEXT("HoseTape"));
			Out.Fit = Obj(U, TEXT("fit"));
			return Out.W > 0 && Out.D > 0 && Out.H > 0 && Out.Fit.IsValid();
		}
		return false;
	}
	// a unit's half extents along the facings and into the shelf, turned by Yaw degrees off square
	void HalfExtents(const FUnit& U, double Yaw, double& Along, double& Deep)
	{
		if (U.bRound) { Along = U.W * .5; Deep = U.D * .5; return; }
		const double C = FMath::Abs(FMath::Cos(FMath::DegreesToRadians(Yaw))), S = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Yaw)));
		Along = C * U.W * .5 + S * U.D * .5;
		Deep = S * U.W * .5 + C * U.D * .5;
	}
	// the clear height over a deck or wire shelf (goods.json grids); a top deck with no deck over it: 40 cm
	double ClearOver(const S47CalicheLift::FShelfFit& Fit, bool bCooler)
	{
		const TSharedPtr<FJsonObject> Grids = Obj(Config(EObject::Goods), TEXT("grids"));
		if (bCooler)
		{
			const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
			double H = 0;
			const TSharedPtr<FJsonObject> Cooler = Obj(Grids, TEXT("cooler"));
			return Cooler.IsValid() && Cooler->TryGetArrayField(TEXT("clear_height_m"), A) && A && A->IsValidIndex(Fit.Level) && (*A)[Fit.Level].IsValid()
				&& (*A)[Fit.Level]->TryGetNumber(H) ? H : 0.0;
		}
		const TSharedPtr<FJsonObject> Clear = Obj(Obj(Grids, TEXT("gondola")), TEXT("deck_clear_height_m"));
		double H = 0;
		if (Clear.IsValid() && Clear->HasField(Fit.Deck)) return Clear->TryGetNumberField(Fit.Deck, H) ? H : .40;
		return 0.0;
	}
}

FString S47CalicheLift::GoodsUnitFor(const FString& GameName, bool bCooler)
{
	FString First;
	for (const TSharedPtr<FJsonObject>& U : SCL::Objs(SCL::Config(EObject::Goods), TEXT("units")))
	{
		if (SCL::Str(U, TEXT("game_name")) != GameName) continue;
		const FString Unit = SCL::Str(U, TEXT("name"));
		// a product with two shapes (orange soda): the bottle in the cooler, the can elsewhere
		if (bCooler == Unit.Contains(TEXT("Bottle"))) return Unit;
		if (First.IsEmpty()) First = Unit;
	}
	return First;
}

FString S47CalicheLift::GoodsCartonFor(const FString& SectionLabel)
{
	return SectionLabel.IsEmpty() ? FString() : FString(TEXT("SM_CalicheLift_Goods_Carton_")) + SectionLabel.Left(1).ToUpper() + SectionLabel.Mid(1).ToLower();
}

bool S47CalicheLift::GoodsSlots(const FString& Unit, bool bCooler, const FShelfFit& Fit, bool bHalf, int32 Capacity, uint32 Seed, TArray<FGoodsSlot>& Out, FString& Why)
{
	Out.Reset();
	SCL::FUnit U;
	if (!SCL::UnitOf(Unit, U)) { Why = FString::Printf(TEXT("goods.json has no unit %s"), *Unit); return false; }
	if (Fit.Columns < 1 || Fit.Pitch <= 0 || Fit.Depth <= 0 || Fit.Out3.IsNearlyZero() || Fit.Along3.IsNearlyZero() || Capacity < 1)
		{ Why = FString::Printf(TEXT("the shelf %s has no grid"), *Fit.Deck); return false; }
	// the span the game facing has: the whole deck or shelf, or the half its mark is on
	const int32 SpanCols = bHalf && !bCooler ? Fit.Columns / 2 : Fit.Columns;
	const int32 SpanStart = bHalf && !bCooler && Fit.AlongFacings >= Fit.Columns * .5 ? Fit.Columns - SpanCols : 0;
	// columns, rows and their pitches from the unit's fit for this kind of shelf
	int32 Cols = 0, Rows = 0;
	double ColW = 0, PitchD = 0;
	if (bCooler)
	{
		const TSharedPtr<FJsonObject> F = SCL::Obj(U.Fit, TEXT("cooler_shelf"));
		const int32 Wide = FMath::Max(1, int32(SCL::Num(F, TEXT("cells_wide"), 1))), Deep = FMath::Max(1, int32(SCL::Num(F, TEXT("cells_deep"), 1)));
		Cols = SpanCols / Wide;
		ColW = Wide * Fit.Pitch;
		Rows = int32(SCL::Num(F, TEXT("rows_deep"), 0));
		PitchD = Deep * Fit.Pitch;
	}
	else
	{
		const TSharedPtr<FJsonObject> F = SCL::Obj(U.Fit, Fit.bBase ? TEXT("gondola_cap_base") : TEXT("gondola_cap_shelf"));
		const int32 Wide = FMath::Max(1, int32(SCL::Num(U.Fit, TEXT("facings_wide"), 1))), Across = FMath::Max(1, int32(SCL::Num(U.Fit, TEXT("across_per_span"), 1)));
		Cols = (SpanCols / Wide) * Across;
		ColW = Wide * Fit.Pitch / Across;
		Rows = int32(SCL::Num(F, TEXT("rows_deep"), 0));
		PitchD = SCL::Num(F, TEXT("pitch_depth"), 0);
	}
	if (PitchD > 0 && Rows * PitchD > Fit.Depth + .002) Rows = int32((Fit.Depth + .002) / PitchD);
	const double Clear = SCL::ClearOver(Fit, bCooler);
	const int32 Stack = U.H > 0 ? FMath::Min(FMath::Max(1, int32(SCL::Num(U.Fit, TEXT("stack"), 1))), int32(Clear / U.H)) : 0;
	if (Cols < 1 || Rows < 1 || PitchD <= 0 || ColW < U.W - 1e-6 || PitchD < U.D - 1e-6) { Why = FString::Printf(TEXT("%s does not fit the grid of %s"), *Unit, *Fit.Deck); return false; }
	if (Stack < 1) { Why = FString::Printf(TEXT("%s (%.0f cm) is taller than %s's clear %.0f cm"), *Unit, U.H * 100, *Fit.Deck, Clear * 100); return false; }
	// the places: layer by layer from the front (row, then stack), each layer's used columns contiguous and centred in the span
	struct FPlaceAt { int32 Row, Level, Col; };
	TArray<FPlaceAt> Places;
	int32 Left = Capacity;
	for (int32 R = 0; R < Rows && Left > 0; ++R)
		for (int32 L = 0; L < Stack && Left > 0; ++L)
		{
			const int32 K = FMath::Min(Left, Cols);
			for (int32 C = (Cols - K) / 2; C < (Cols - K) / 2 + K; ++C) Places.Add({ R, L, C });
			Left -= K;
		}
	if (Left > 0) Why = FString::Printf(TEXT("%s: %d of %d units fit %s"), *Unit, Capacity - Left, Capacity, *Fit.Deck);
	// the order the count draws them in: a seeded shuffle, so a sale leaves its hole somewhere on the row, not always at the end
	FRandomStream Rng(int32(Seed & 0x7fffffff));
	auto Unit01 = [&Rng]() { return double(Rng.GetFraction()); };
	for (int32 I = Places.Num() - 1; I > 0; --I) Places.Swap(I, Rng.RandRange(0, I));
	// a stacked unit never stands on air: within each column of each row the levels go up in drawing order, so the first N drawn are
	// always a stack's bottom ones (and the one a sale takes away is the top of its stack)
	{
		TMap<int32, int32> NextLevel;
		for (FPlaceAt& P : Places) P.Level = NextLevel.FindOrAdd(P.Row * 4096 + P.Col)++;
	}
	const FVector OutUE = S47Three::DirToUE(Fit.Out3);
	const double Facing = FMath::RadiansToDegrees(FMath::Atan2(OutUE.Y, OutUE.X)) - 90.0; // the unit's front (Unreal +Y) toward the aisle
	for (const FPlaceAt& P : Places)
	{
		// not machine-neat: a turn (round units freely within 35 degrees, boxes 2.5) and a few millimetres, inside the unit's own column
		// and row (a box turned too far for its column stands square)
		double Yaw = (Unit01() * 2.0 - 1.0) * (U.bRound ? 35.0 : 2.5), HalfAlong = 0, HalfDeep = 0;
		SCL::HalfExtents(U, Yaw, HalfAlong, HalfDeep);
		if (HalfAlong > ColW * .5 || 2.0 * HalfDeep > PitchD) { Yaw = 0; SCL::HalfExtents(U, 0, HalfAlong, HalfDeep); }
		const double SlackAlong = FMath::Max(0.0, ColW * .5 - HalfAlong), SlackDeep = FMath::Max(0.0, PitchD - 2.0 * HalfDeep);
		const double Along = (SpanStart * Fit.Pitch) + (P.Col + .5) * ColW + (Unit01() * 2.0 - 1.0) * FMath::Min(.003, SlackAlong);
		const double Deep = P.Row * PitchD + HalfDeep + Unit01() * FMath::Min(.003, SlackDeep);
		FGoodsSlot& G = Out.AddDefaulted_GetRef();
		G.Three = Fit.Origin3 + Fit.Along3 * Along - Fit.Out3 * Deep + FVector(0, P.Level * U.H, 0);
		G.YawUE = Facing + Yaw;
	}
	return !Out.IsEmpty();
}

int32 S47CalicheLift::FGoodsDrawer::Add(AActor* Owner, const FString& Unit, const TArray<FGoodsSlot>& Slots, TArray<USceneComponent*>& Made)
{
	SCL::FUnit U;
	if (!Owner || Slots.IsEmpty() || !SCL::UnitOf(Unit, U)) return INDEX_NONE;
	UStaticMesh* Found = Mesh(EObject::Goods, *U.Mesh);
	if (!Found) return INDEX_NONE;
	int32 SetIndex = Sets.IndexOfByPredicate([&Unit, Owner](const FSet& S) { return S.Unit == Unit && S.C.IsValid() && S.C->GetOwner() == Owner; });
	if (SetIndex == INDEX_NONE)
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(Owner, MakeUniqueObjectName(Owner, UInstancedStaticMeshComponent::StaticClass(), TEXT("S47LiftGoods")));
		Owner->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable);
		if (USceneComponent* Root = Owner->GetRootComponent()) C->SetupAttachment(Root);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetStaticMesh(Found);
		C->SetCastShadow(true);
		C->RegisterComponent();
		RegisterNew(EObject::Goods, C);
		Made.Add(C);
		SetIndex = Sets.Add({ Unit, C });
	}
	FFacing& F = Facings.AddDefaulted_GetRef();
	F.Set = SetIndex;
	for (const FGoodsSlot& G : Slots) F.Slots.Add(FTransform(FRotator(0, G.YawUE, 0), S47Three::ToUE(G.Three)));
	F.Count = 0;
	return Facings.Num() - 1;
}

void S47CalicheLift::FGoodsDrawer::SetCount(int32 Handle, int32 Count)
{
	if (!Facings.IsValidIndex(Handle)) return;
	FFacing& F = Facings[Handle];
	const int32 Clamped = FMath::Clamp(Count, 0, F.Slots.Num());
	if (Clamped == F.Count) return;
	F.Count = Clamped;
	Redraw(F.Set);
}

int32 S47CalicheLift::FGoodsDrawer::Drawn(int32 Handle) const { return Facings.IsValidIndex(Handle) ? Facings[Handle].Count : 0; }

void S47CalicheLift::FGoodsDrawer::Redraw(int32 SetIndex)
{
	if (!Sets.IsValidIndex(SetIndex)) return;
	UInstancedStaticMeshComponent* C = Sets[SetIndex].C.Get();
	if (!C) return;
	C->ClearInstances();
	for (const FFacing& F : Facings)
		if (F.Set == SetIndex)
			for (int32 I = 0; I < F.Count; ++I) C->AddInstance(F.Slots[I], true);
}

// ---- wave 2: the doors and the pumps ----
bool S47CalicheLift::DoorMeshes(int32 Index, FString& Leaf, FString& Frame)
{
	for (const TSharedPtr<FJsonObject>& D : SCL::Objs(SCL::Config(EObject::Doors), TEXT("instances")))
	{
		double I = -1;
		if (!D.IsValid() || !D->TryGetNumberField(TEXT("index"), I) || int32(I) != Index) continue;
		Leaf = SCL::Str(D, TEXT("leaf"));
		Frame = SCL::Str(D, TEXT("frame"));
		return !Leaf.IsEmpty() && !Frame.IsEmpty();
	}
	return false;
}

double S47CalicheLift::DoorYaw(bool bAlongX, int32 Hinge, int32 Swing, bool bOpen)
{
	const double Closed = bAlongX ? (Hinge < 0 ? 0.0 : 180.0) : (Hinge > 0 ? -90.0 : 90.0);
	const double Sign = bAlongX ? -Hinge * Swing : Hinge * Swing;
	return bOpen ? Closed + 90.0 * Sign : Closed;
}

void S47CalicheLift::SetPumpFilling(int32 Side) { SCL::State().PumpFilling = FMath::Clamp(Side, -1, 1); }
void S47CalicheLift::SetGoodsCovered(bool bCovered) { SCL::State().bGoodsCovered = bCovered; }

bool S47CalicheLift::ToggleObject(EObject O)
{
	if (O == EObject::Count) return false;
	IConsoleVariable* V = SCL::SwitchOf(O).AsVariable();
	if (!V) return false;
	const bool bOn = V->GetFloat() < .5f;
	V->Set(bOn ? 1.f : 0.f, ECVF_SetByConsole);
	return bOn;
}

bool S47CalicheLift::Toggle()
{
	IConsoleVariable* V = SCL::Master();
	if (!V) return false;
	const bool bOn = V->GetFloat() < .5f;
	V->Set(bOn ? 1.f : 0.f, ECVF_SetByConsole);
	return bOn;
}

bool S47CalicheLift::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s caliche lift: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };

	// the switches
	const float NaN = std::numeric_limits<float>::quiet_NaN();
	Check(StrengthOf(1, 1) == 1 && StrengthOf(0, 1) == 0 && StrengthOf(1, 0) == 0 && StrengthOf(.5f, .5f) == .25 && StrengthOf(NaN, 1) == 0 && StrengthOf(2, -1) == 0
		&& OnAt(1) && OnAt(.5) && !OnAt(.25) && !OnAt(0) && !OnAt(std::numeric_limits<double>::quiet_NaN()),
		TEXT("switches: s47.look.GasModels times .<Name>, clamped, NaN 0; a model swaps at half strength"));
	bool bNames = true;
	for (int32 I = 0; I < SCL::NumObjects; ++I)
		bNames &= IConsoleManager::Get().FindConsoleVariable(*(FString(SCL::MasterName) + TEXT(".") + Name(EObject(I)))) != nullptr;
	{
		TArray<FString> Listed;
		for (int32 I = 0; I < SCL::NumObjects; ++I) Listed.Add(Name(EObject(I)));
		Check(bNames && SCL::Master() != nullptr, FString::Printf(TEXT("the master and %d switches are registered (%s)"), SCL::NumObjects, *FString::Join(Listed, TEXT(", "))));
	}
	// MODELS5: wave 5's code-cube swaps live in S47MidnightDressing (the staff room, the closet, the emergency units): the same master
	{
		bool bDressing = true;
		for (const TCHAR* N : { TEXT("Lockers"), TEXT("TimeClock"), TEXT("Janitor"), TEXT("Emergency") })
			bDressing &= IConsoleManager::Get().FindConsoleVariable(*(FString(SCL::MasterName) + TEXT(".") + N)) != nullptr;
		Check(bDressing, TEXT("wave 5's other switches are registered under the master: .Lockers, .TimeClock, .Janitor, .Emergency (S47MidnightDressing)"));
	}

	// the station's names: the test and the pump check take the stripped variant as the same station
	Check(LiftNameOf(TEXT("SM_CalicheBackyard_NoRegularPump")) == TEXT("SM_CalicheBackyard_NoRegularPump_Lift")
		&& IsStationNamed(TEXT("SM_CalicheBackyard_NoRegularPump"), TEXT("SM_CalicheBackyard_NoRegularPump"))
		&& IsStationNamed(TEXT("SM_CalicheBackyard_NoRegularPump_Lift"), TEXT("SM_CalicheBackyard_NoRegularPump"))
		&& !IsStationNamed(TEXT("SM_CalicheBackyard_Lift"), TEXT("SM_CalicheBackyard_NoRegularPump"))
		&& !IsStationNamed(TEXT("SM_CalicheStation_NoRegularPump"), TEXT("SM_CalicheBackyard_NoRegularPump")),
		TEXT("station names: <name> and <name>_Lift are the same station, no other"));

	// the tubes' yaw: the mesh's +X (the stub) along three's axis
	bool bYaw = true;
	const struct { const TCHAR* Along; const TCHAR* Stub; FVector Three; } Yaws[] = {
		{ TEXT("x"), TEXT("+x"), FVector(1, 0, 0) }, { TEXT("x"), TEXT("-x"), FVector(-1, 0, 0) }, { TEXT("z"), TEXT("+z"), FVector(0, 0, 1) }, { TEXT("z"), TEXT("-z"), FVector(0, 0, -1) } };
	for (const auto& Y : Yaws)
		bYaw &= FRotator(0, TubeYaw(Y.Along, Y.Stub), 0).RotateVector(FVector::XAxisVector).Equals(S47Three::DirToUE(Y.Three), 1e-4);
	Check(bYaw && !FMath::IsFinite(TubeYaw(TEXT("y"), TEXT("+y"))) && !FMath::IsFinite(TubeYaw(TEXT("x"), TEXT("+z"))),
		TEXT("tube yaw: the fixture's +X (its wire stub) toward +x, -x, +z, -z; anything else is no placement"));

	// the yard lid on its hinge: the lift lid at the hinge with the old rotation draws the old cube's centre for every angle (PoseYardLid)
	{
		const FVector2D Centre(7980.45, 2064.87);
		const double Ground = 5.3;
		auto AtBin = [&Centre, Ground](double X, double Y, double Z) { return FVector(Centre.X + Z, Ground + Y, Centre.Y - X); };
		bool bLid = true;
		for (double A = 0; A <= 100.0; A += 12.5)
		{
			const double Rad = FMath::DegreesToRadians(A);
			const FVector Old = S47Three::ToUE(AtBin(-.49 + .49 * FMath::Cos(Rad), .954 + .49 * FMath::Sin(Rad), 0));
			const FVector New = S47Three::ToUE(AtBin(-.49, .954, 0)) + FRotator(A, -90, 0).RotateVector(FVector(49, 0, 0));
			bLid &= New.Equals(Old, 1e-6);
		}
		Check(bLid, TEXT("yard lid: the lift lid's pivot on the hinge (AtBin -.49, .954) with FRotator(Angle,-90,0) puts its centre where the old cube's was, 0 to 100 degrees"));
	}

	// the counter's sink (pure): the kit's bottoms come down onto a lower counter top, never up and never more than 3 cm
	Check(FMath::IsNearlyEqual(CounterDrop(6.406, 6.3955), .0105, 1e-9) && FMath::IsNearlyEqual(CounterDrop(6.405, 6.3955), .0095, 1e-9) && CounterDrop(6.39, 6.3955) == 0.0
		&& CounterDrop(6.5, 6.3955) == 0.0 && CounterDrop(6.406, std::numeric_limits<double>::quiet_NaN()) == 0.0,
		TEXT("counter sink: the kit from 6.406 onto a 6.3955 top drops 1.05 cm; nothing rises, nothing drops 3 cm or more, no top no drop"));

	// the files: every config reads, names its own switch, and the baked four place what their briefs say. A config that is not there
	// (not staged in this build) is said, not failed: then nothing reads it and the game is exactly as before the import.
	bool bConfigs[SCL::NumObjects];
	for (int32 I = 0; I < SCL::NumObjects; ++I)
	{
		const EObject O = EObject(I);
		bConfigs[I] = FPaths::FileExists(SCL::ConfigPath(O));
		if (!bConfigs[I])
		{
			Lines.Add(FString::Printf(TEXT("PASS caliche lift: Config/Props/caliche_lift/%s.json not in this build: %s stays as d312"), ConfigName(O), Name(O)));
			continue;
		}
		FString Error;
		const TSharedPtr<FJsonObject> J = SCL::ReadJson(O, Error);
		const FString Cvar = SCL::Str(J, TEXT("cvar"));
		Check(J.IsValid() && Cvar == FString(SCL::MasterName) + TEXT(".") + Name(O),
			J.IsValid() ? FString::Printf(TEXT("%s.json names its switch %s"), ConfigName(O), *Cvar) : Error);
	}
	auto Has = [&bConfigs](EObject O) { return bConfigs[int32(O)]; };
	// (wave 2: Canopy the deck, two columns, eight fixtures and lenses; Doors the front frame and leaf; Goods its 19 units, none placed;
	// Pumps the island, two dispensers, four hoses, four nozzles and eight pieces of kit)
	const struct { EObject O; int32 Parts; int32 Collide; } Expect[] = {
		{ EObject::Counter, 4, 1 }, { EObject::Gondola, 3, 3 }, { EObject::Cooler, 25, 5 }, { EObject::Tubes, 39, 0 },
		{ EObject::Canopy, 19, 3 }, { EObject::Doors, 2, 0 }, { EObject::Goods, 19, 0 }, { EObject::Pumps, 19, 3 },
		// (wave 5: the lift's 17 parts, none colliding: the old lift's part keeps the station's; the soda machine and its flap; the shop
		// kit's seven; the ice box's cabinet (colliding: no old part), two doors and its bags)
		{ EObject::CarLift, 17, 0 }, { EObject::SodaMachine, 2, 0 }, { EObject::ShopKit, 7, 0 }, { EObject::IceBox, 4, 1 },
		// (the bay kit's 12 placements and their 9 children, and 10 EastWing models; MODELS5 review: the 8 placements with a walk block
		// and the 5 floor EastWing models collide, the old part's collision off while they show)
		{ EObject::BayKit, 31, 13 },
		// (SIGNS-20261208, wave 6: the neon set's 15 pieces, none colliding; the shop front's frame, sash, transom and guard, the frame and
		// the sash colliding by their UCX; the station's signs' 16 placements (the pole, the air post and the tyre A-frame colliding), 18
		// price and 90 letter places and the 60 tile meshes they take)
		{ EObject::NeonSigns, 15, 0 }, { EObject::StoreFront, 4, 2 }, { EObject::StationSigns, 184, 3 } };
	for (const auto& E : Expect)
	{
		if (!Has(E.O)) continue;
		TArray<SCL::FPlace> Places;
		FString Error;
		const bool bRead = SCL::ReadPlaces(E.O, Places, Error);
		int32 NCollide = 0, NGlass = 0;
		bool bInShop = true;
		for (const SCL::FPlace& P : Places)
		{
			NCollide += P.bCollide ? 1 : 0;
			NGlass += P.Glass.IsEmpty() ? 0 : 1;
			// (SIGNS: the station's signs' tiles are in their folder's Tiles/)
			const bool bLiftName = P.Mesh.StartsWith(TEXT("SM_CalicheLift_")) || (E.O == EObject::StationSigns && P.Mesh.StartsWith(TEXT("Tiles/SM_CalicheLift_")));
			if (P.Role == SCL::FPlace::ERole::NeedOnly) { bInShop &= bLiftName; continue; }
			// the shop's box in three metres (x 7973..7983.5, floor 5.4 to ceiling 8.6, z 2066..2078); wave 2's on the station's site
			// (x 7960..7995, 4 to 10 m up, z 2040..2090: the forecourt, the canopy, the island)
			// (SIGNS: the pole sign's price tiles stand 10.4 m up, the goosenecks 10.2: the station's signs up to 13 m)
			bInShop &= IsWave2(E.O) || IsNew(E.O) ? P.Three.X > 7960.0 && P.Three.X < 7995.0 && P.Three.Y > 4.0 && P.Three.Y < (E.O == EObject::StationSigns ? 13.0 : 10.0) && P.Three.Z > 2040.0 && P.Three.Z < 2090.0
				: P.Three.X > 7973.0 && P.Three.X < 7983.5 && P.Three.Y > 5.4 && P.Three.Y < 8.6 && P.Three.Z > 2066.0 && P.Three.Z < 2078.0;
			bInShop &= bLiftName || (E.O == EObject::BayKit && P.Mesh.StartsWith(TEXT("/Game/EastWing/")));
		}
		Check(bRead && Places.Num() == E.Parts && NCollide == E.Collide && bInShop && (E.O != EObject::Tubes || NGlass == 26),
			bRead ? FString::Printf(TEXT("%s.json: %d lift parts (expected %d), %d with collision (%d), %d lamps, all SM_CalicheLift_* inside the shop"), ConfigName(E.O), Places.Num(), E.Parts, NCollide, E.Collide, NGlass) : Error);
	}
	// the cooler's doors and shelves composed on the case land where the modeller's own town metres say (an independent check of the axes)
	if (Has(EObject::Cooler))
	{
		FString Error;
		const TSharedPtr<FJsonObject> J = SCL::ReadJson(EObject::Cooler, Error);
		TArray<SCL::FPlace> Places;
		SCL::ReadPlaces(EObject::Cooler, Places, Error);
		TArray<FVector> Want;
		for (const TCHAR* Key : { TEXT("doors"), TEXT("shelves") })
			for (const TSharedPtr<FJsonObject>& E : SCL::Objs(SCL::Obj(J, Key), TEXT("instances")))
			{
				FVector Town;
				if (SCL::Vec(E, FCString::Strcmp(Key, TEXT("doors")) == 0 ? TEXT("hinge_town_m") : TEXT("at_town_m"), Town)) Want.Add(Town + FVector(8000, 0, 0));
			}
		double Worst = Want.Num() == 24 && Places.Num() == 25 ? 0.0 : 1e9;
		for (int32 K = 0; K < Want.Num() && K + 1 < Places.Num(); ++K) Worst = FMath::Max(Worst, FVector::Distance(Places[K + 1].Three, Want[K]));
		Check(Worst < .002, FString::Printf(TEXT("cooler: 4 doors and 20 shelves on the case (yaw %s) within %.1f mm of their town metres"), Places.Num() ? *FString::SanitizeFloat(Places[0].World.Rotator().Yaw) : TEXT("?"), Worst * 1000.0));
	}
	// the stock display: the plan's decks on gondola C's east cap (StockDisplay, S47MidnightStation.cpp: .12, .44, .76 over the floor, aim x 7977.62)
	if (Has(EObject::Gondola))
	{
		FString Error;
		const TSharedPtr<FJsonObject> Sd = SCL::Obj(SCL::ReadJson(EObject::Gondola, Error), TEXT("stock_display"));
		double H[3] = { 0, 0, 0 };
		const bool bH = SCL::Nums(Sd, TEXT("heights_over_floor"), 3, H);
		Check(bH && FMath::IsNearlyEqual(H[0], .12, .005) && FMath::IsNearlyEqual(H[1], .44, .005) && FMath::IsNearlyEqual(H[2], .76, .005)
			&& FMath::IsNearlyEqual(SCL::Num(Sd, TEXT("aim_x_three_world"), 0), 7977.62, .005),
			FString::Printf(TEXT("gondola C's east cap keeps the stock display's decks (%.3f, %.3f, %.3f; the plan .12, .44, .76) and its aim at x %.3f"), H[0], H[1], H[2], SCL::Num(Sd, TEXT("aim_x_three_world"), 0)));

		// the marks on the caps (pure, from gondola.json): every Night Shift mark on the three east caps finds a deck within 15 cm on
		// the cap over its aim; its holder's back is on that deck's price strip (the strip's front recomputed here from the grid and the
		// cap's nose); a half-width tag sits on a facing's centre and every tag on its deck; the grocery decks do not move
		const TSharedPtr<FJsonObject> Grid = SCL::Obj(SCL::ReadJson(EObject::Gondola, Error), TEXT("facing_grid"));
		const double ShelfOut = SCL::Num(SCL::Obj(Grid, TEXT("price_strip")), TEXT("in_front_of_facing_line_shelf"), -1);
		const double W = SCL::Num(Grid, TEXT("facing_width"), -1);
		const struct { double Z, Across, Old, Half; } Marks[] = {
			{ 2072.95, 0, .76, .14 }, { 2072.95, 0, .44, .14 }, { 2072.95, 0, .12, .14 },                   // grocery (StockDisplay)
			{ 2070.85, 0, .76, .14 }, { 2070.85, 0, .44, .14 }, { 2070.85, 0, .12, .14 },                   // snacks
			{ 2068.75, 0, .12, .14 }, { 2068.75, -.21, .76, .09 }, { 2068.75, .21, .76, .09 }, { 2068.75, -.21, .44, .09 }, { 2068.75, .21, .44, .09 } }; // motor
		int32 NFit = 0;
		bool bStrip = true, bCentre = true, bOnDeck = true, bGrocery = true, bNear = true;
		FString Said;
		for (int32 K = 0; K < UE_ARRAY_COUNT(Marks); ++K)
		{
			const auto& Mk = Marks[K];
			FShelfFit F;
			if (!FitGondolaCap(Mk.Z, Mk.Across, Mk.Old, Mk.Half, F)) continue;
			++NFit;
			bNear &= FMath::Abs(F.DeckUp - Mk.Old) < .15;
			const bool bBase = F.Deck.EndsWith(TEXT("-L0"));
			bStrip &= bBase ? FMath::IsNearlyEqual(F.HolderX - .0065, SCL::Num(SCL::Obj(SCL::ReadJson(EObject::Gondola, Error), TEXT("stock_display")), TEXT("cap_base_front_x_town"), 0) + 8000.0, 1e-6)
				: FMath::IsNearlyEqual(F.HolderX - .0065 - F.FrontX, ShelfOut, 1e-9);
			bCentre &= Mk.Across == 0.0 || FMath::IsNearlyEqual(F.AlongFacings - FMath::FloorToDouble(F.AlongFacings), .5, 1e-6);
			bOnDeck &= F.AlongFacings * W >= Mk.Half - 1e-6 && (F.DeckFacings - F.AlongFacings) * W >= Mk.Half - 1e-6 && FMath::Abs(F.Across - Mk.Across) < .2;
			bGrocery &= K > 2 || (F.DeckUp == Mk.Old && F.Across == 0.0);
			Said += FString::Printf(TEXT("%s%.2f->%s %.2f%+.3f"), Said.IsEmpty() ? TEXT("") : TEXT(", "), Mk.Old, *F.Deck, F.DeckUp, F.Across - Mk.Across);
		}
		Check(NFit == UE_ARRAY_COUNT(Marks) && bNear && bStrip && bCentre && bOnDeck && bGrocery && W > 0 && ShelfOut > 0,
			FString::Printf(TEXT("stock marks on the modelled caps: %d of %d fit (%s); holders on the strips, tags on facings and decks, the grocery unmoved"), NFit, int32(UE_ARRAY_COUNT(Marks)), *Said));
	}
	if (Has(EObject::Cooler))
	{
		// the cooler's mark (pure, from cooler_wall.json): on a wire shelf within 20 cm of the old deck, centred on one door's shelf,
		// its holder and tag (to +1 cm) inside the door's glass, the goods' fronts behind the holder
		FString Error;
		const TSharedPtr<FJsonObject> J = SCL::ReadJson(EObject::Cooler, Error);
		FShelfFit F;
		const bool bFit = FitCooler(2069.70, 0, .985, F);
		double Glass = 1e9;
		for (const TSharedPtr<FJsonObject>& D : SCL::Objs(SCL::Obj(J, TEXT("doors")), TEXT("instances")))
		{
			FVector Town;
			if (SCL::Vec(D, TEXT("hinge_town_m"), Town)) Glass = FMath::Min(Glass, Town.X + 8000.0 - SCL::Num(SCL::Obj(SCL::Obj(J, TEXT("doors")), TEXT("blade_m")), TEXT("thickness"), 1.0));
		}
		bool bOneShelf = false;
		for (const TSharedPtr<FJsonObject>& E : SCL::Objs(SCL::Obj(J, TEXT("shelves")), TEXT("instances")))
		{
			FVector Town;
			if (SCL::Vec(E, TEXT("at_town_m"), Town)) bOneShelf |= FMath::IsNearlyEqual(Town.Z, 2069.70 + F.Across, 1e-6) && FMath::IsNearlyEqual(Town.Y - 5.4455, F.DeckUp, 1e-6);
		}
		Check(bFit && FMath::Abs(F.DeckUp - .985) < .2 && bOneShelf && F.HolderX + .010 < Glass && F.FrontX < F.HolderX - .0065,
			bFit ? FString::Printf(TEXT("cooler mark: %s at %.2f (old .985), across %+.4f, holder x %.4f and tag %.4f inside the glass (%.4f), goods' fronts at %.4f"),
				*F.Deck, F.DeckUp, F.Across, F.HolderX, F.HolderX + .010, Glass, F.FrontX) : FString(TEXT("cooler mark: no wire shelf fits")));
	}
	if (Has(EObject::Gondola))
	{
		// the L-11 channels: the gondolas' walk rects take the cap and side channels, not the cooler's or the south rack's
		Check(OnGondola(FVector(-5.6296, 1.9875, 3.4225), FVector(-5.6296, 1.9875, 4.2625)) && OnGondola(FVector(-7.7341, 1.6105, 3.358), FVector(-5.9641, 1.6105, 3.358))
			&& !OnGondola(FVector(-9.7196, 1.9475, 6.8225), FVector(-9.7196, 1.9475, 9.9)) && !OnGondola(FVector(-6.3641, 1.9275, 1.697), FVector(-5.1241, 1.9275, 1.697)),
			TEXT("L-11 channels: a cap's and a side's on the gondolas, the west wall's and the south rack's not"));
	}
	// ---- wave 2 ----
	if (Has(EObject::Pumps))
	{
		// the pumps: the REGULAR pump's five parts (dispenser, two hoses, two nozzles) are the ones a _NoRegularPump station leaves out;
		// the second pump takes the DIESEL pair by slot name; the hoses and nozzles say their side
		TArray<SCL::FPlace> Places;
		FString Error;
		SCL::ReadPlaces(EObject::Pumps, Places, Error);
		int32 NRegular = 0, NDiesel = 0, NSides = 0;
		for (const SCL::FPlace& P : Places)
		{
			NRegular += P.bRegular ? 1 : 0;
			for (const TPair<FName, FString>& M : P.Materials) NDiesel += M.Value.EndsWith(TEXT("Diesel")) ? 1 : 0;
			NSides += P.Role == SCL::FPlace::ERole::Hose && (P.HoseSide == 1 || P.HoseSide == -1) ? 1 : 0;
		}
		Check(NRegular == 5 && NDiesel == 2 && NSides == 8, FString::Printf(TEXT("pumps: %d REGULAR parts (5), %d DIESEL materials (2), %d hoses and nozzles with a side (8)"), NRegular, NDiesel, NSides));
	}
	if (Has(EObject::Doors))
	{
		// the back-room doors: each of the code's seven has its leaf and frame, and its yaws from the code's own numbers (DoorYaw) are
		// the modeller's (doors.json closed_yaw_ue and open_yaw_ue): the table is S47MidnightBackrooms' Doors[] (hinge, swing, along x)
		const struct { int32 Hinge, Swing; bool bAlongX; } Code[] = { { 1, -1, false }, { 1, -1, false }, { -1, -1, false }, { -1, -1, false }, { 1, -1, false }, { -1, -1, false }, { -1, 1, true } };
		int32 NOk = 0;
		FString Said;
		for (int32 I = 0; I < UE_ARRAY_COUNT(Code); ++I)
		{
			FString Leaf, Frame;
			const bool bMeshes = DoorMeshes(I, Leaf, Frame);
			double Closed = 1e9, Open = 1e9;
			for (const TSharedPtr<FJsonObject>& D : SCL::Objs(SCL::Config(EObject::Doors), TEXT("instances")))
			{
				double Index = -1;
				if (D.IsValid() && D->TryGetNumberField(TEXT("index"), Index) && int32(Index) == I) { Closed = SCL::Num(D, TEXT("closed_yaw_ue"), 1e9); Open = SCL::Num(D, TEXT("open_yaw_ue"), 1e9); }
			}
			const bool bDoorYaw = FMath::IsNearlyEqual(DoorYaw(Code[I].bAlongX, Code[I].Hinge, Code[I].Swing, false), Closed, 1e-6)
				&& FMath::IsNearlyEqual(DoorYaw(Code[I].bAlongX, Code[I].Hinge, Code[I].Swing, true), Open, 1e-6);
			NOk += bMeshes && bDoorYaw ? 1 : 0;
			if (!(bMeshes && bDoorYaw)) Said += FString::Printf(TEXT(" door %d (%s, closed %.0f open %.0f)"), I, *Leaf, Closed, Open);
		}
		Check(NOk == UE_ARRAY_COUNT(Code), FString::Printf(TEXT("doors: %d of 7 back-room doors have a leaf and frame and the modeller's yaws%s"), NOk, *Said));
	}
	if (Has(EObject::Goods) && Has(EObject::Gondola) && Has(EObject::Cooler))
	{
		// the goods' layout (pure, from goods.json, gondola.json and cooler_wall.json): every section facing's capacity on its modelled
		// deck or shelf, each unit inside its facing's span (whole deck, or the half its mark is on), its depth and the clear height; the
		// same seed the same slots; turned and shifted a little (not machine-neat); another seed another order
		struct FCase { double Z, Across, Old; const TCHAR* Product; int32 Capacity; bool bCooler; };
		const FCase Cases[] = {
			{ 2070.85, 0, .76, TEXT("Peanuts"), 4, false }, { 2070.85, 0, .44, TEXT("Sunflower seeds"), 4, false }, { 2070.85, 0, .12, TEXT("Mint gum"), 6, false },
			{ 2068.75, 0, .12, TEXT("Motor oil"), 3, false }, { 2068.75, -.21, .76, TEXT("Spark plug"), 4, false }, { 2068.75, .21, .76, TEXT("Lamp fuse"), 4, false },
			{ 2068.75, -.21, .44, TEXT("Cooling hose tape"), 3, false }, { 2068.75, .21, .44, TEXT("Flashlight bulb"), 4, false },
			{ 2072.95, 0, .76, TEXT("Cola"), 3, false }, { 2072.95, 0, .44, TEXT("Chile crackers"), 3, false }, { 2072.95, 0, .12, TEXT("AA batteries"), 3, false },
			{ 2069.70, 0, .985, TEXT("Orange soda"), 6, true } };
		int32 NOk = 0, NTurned = 0, NUnits = 0;
		bool bSame = true, bOther = false;
		FString Said;
		for (int32 K = 0; K < UE_ARRAY_COUNT(Cases); ++K)
		{
			const FCase& Cs = Cases[K];
			const bool bHalf = Cs.Across != 0.0;
			FShelfFit Fit;
			const bool bFit = Cs.bCooler ? FitCooler(Cs.Z, Cs.Across, Cs.Old, Fit) : FitGondolaCap(Cs.Z, Cs.Across, Cs.Old, bHalf ? .09 : .14, Fit);
			const FString Unit = GoodsUnitFor(Cs.Product, Cs.bCooler);
			TArray<FGoodsSlot> Slots, Again, Other;
			FString Why;
			SCL::FUnit U;
			const uint32 Seed = 1986u + uint32(K) * 7919u;
			const bool bSlots = bFit && SCL::UnitOf(Unit, U) && GoodsSlots(Unit, Cs.bCooler, Fit, bHalf, Cs.Capacity, Seed, Slots, Why);
			GoodsSlots(Unit, Cs.bCooler, Fit, bHalf, Cs.Capacity, Seed, Again, Why);
			GoodsSlots(Unit, Cs.bCooler, Fit, bHalf, Cs.Capacity, Seed + 1u, Other, Why);
			const int32 SpanCols = bHalf && !Cs.bCooler ? Fit.Columns / 2 : Fit.Columns;
			const int32 SpanStart = bHalf && !Cs.bCooler && Fit.AlongFacings >= Fit.Columns * .5 ? Fit.Columns - SpanCols : 0;
			const double Clear = SCL::ClearOver(Fit, Cs.bCooler);
			const FVector OutUE = S47Three::DirToUE(Fit.Out3);
			const double Facing = FMath::RadiansToDegrees(FMath::Atan2(OutUE.Y, OutUE.X)) - 90.0;
			bool bInside = bSlots && Slots.Num() == Cs.Capacity;
			for (int32 I = 0; bSlots && I < Slots.Num(); ++I)
			{
				const FGoodsSlot& G = Slots[I];
				double HalfAlong = 0, HalfDeep = 0;
				SCL::HalfExtents(U, G.YawUE - Facing, HalfAlong, HalfDeep);
				const FVector Rel = G.Three - Fit.Origin3;
				const double Along = FVector::DotProduct(Rel, Fit.Along3), Deep = -FVector::DotProduct(Rel, Fit.Out3);
				bInside &= Along - HalfAlong >= SpanStart * Fit.Pitch - 1e-6 && Along + HalfAlong <= (SpanStart + SpanCols) * Fit.Pitch + 1e-6
					&& Deep - HalfDeep >= -1e-6 && Deep + HalfDeep <= Fit.Depth + .002 && Rel.Y + U.H <= Clear + 1e-6;
				NTurned += FMath::Abs(G.YawUE - Facing) > .05 ? 1 : 0;
				bSame &= Again.IsValidIndex(I) && Again[I].Three.Equals(G.Three, 1e-9) && Again[I].YawUE == G.YawUE;
				bOther |= !Other.IsValidIndex(I) || !Other[I].Three.Equals(G.Three, 1e-6);
				++NUnits;
			}
			NOk += bInside ? 1 : 0;
			if (!bInside) Said += FString::Printf(TEXT(" %s (%s on %s: %d of %d%s%s)"), Cs.Product, *Unit, *Fit.Deck, Slots.Num(), Cs.Capacity, Why.IsEmpty() ? TEXT("") : TEXT(", "), *Why);
		}
		Check(NOk == UE_ARRAY_COUNT(Cases) && bSame && bOther && NTurned * 2 > NUnits,
			FString::Printf(TEXT("goods layout: %d of %d section facings drawn to capacity inside their facings, depth and clear height (%d units, %d turned off square); the same seed the same slots %s, another seed another order %s%s"),
				NOk, int32(UE_ARRAY_COUNT(Cases)), NUnits, NTurned, bSame ? TEXT("yes") : TEXT("NO"), bOther ? TEXT("yes") : TEXT("NO"), *Said));
		// the units the game sells have a unit; a section's carton its mesh in goods.json
		bool bCartons = true;
		for (const TCHAR* Label : { TEXT("GROCERY"), TEXT("SNACKS"), TEXT("MOTOR"), TEXT("COOLER"), TEXT("TRAVEL") })
		{
			bool bFound = false;
			for (const TSharedPtr<FJsonObject>& C : SCL::Objs(SCL::Config(EObject::Goods), TEXT("cartons"))) bFound |= SCL::Str(C, TEXT("mesh")) == GoodsCartonFor(Label);
			bCartons &= bFound;
		}
		Check(bCartons && GoodsCartonFor(TEXT("SNACKS")) == TEXT("SM_CalicheLift_Goods_Carton_Snacks") && GoodsUnitFor(TEXT("Orange soda"), true) == TEXT("OrangeSodaBottle")
			&& GoodsUnitFor(TEXT("Orange soda"), false) == TEXT("OrangeSodaCan") && GoodsUnitFor(TEXT("Coffee"), false).IsEmpty(),
			TEXT("goods: each section's carton is in goods.json; orange soda the bottle in the cooler and the can elsewhere; coffee has no unit"));
	}
	// ---- wave 5 (MODELS5) ----
	if (Has(EObject::CarLift))
	{
		// the arms' math (pure) against the modeller's own two poses in car_lift.json: home (20, 160, -160, -20, no extension) and the El
		// Alamo's assumed points (1.10 along, 0.68 across): each arm's yaw within 0.05 degrees and extension within 1 mm (an independent
		// check of the lift frame's axes and the yaw's sign)
		const TSharedPtr<FJsonObject> Poses = SCL::Obj(SCL::Config(EObject::CarLift), TEXT("poses"));
		const TCHAR* Ids[] = { TEXT("AE"), TEXT("AW"), TEXT("BW"), TEXT("BE") };
		int32 NPose = 0;
		FString PoseSaid;
		for (const TCHAR* Pose : { TEXT("home"), TEXT("car_el_alamo_78") })
			for (int32 K = 0; K < 4; ++K)
			{
				const TSharedPtr<FJsonObject> Arm = SCL::Obj(SCL::Obj(SCL::Obj(Poses, Pose), TEXT("arms")), Ids[K]);
				double Pad[2] = { 0, 0 };
				if (!SCL::Nums(Arm, TEXT("pad_centre_lift_xy"), 2, Pad)) continue;
				const FVector2D Target = FString(Pose) == TEXT("home") ? SCL::ArmPin[K] + SCL::PadReach0 * FVector2D(FMath::Cos(FMath::DegreesToRadians(SCL::ArmHomeYaw[K])), -FMath::Sin(FMath::DegreesToRadians(SCL::ArmHomeYaw[K]))) : FVector2D(Pad[0], Pad[1]);
				const SCL::FArmPose A = SCL::ArmTo(K, Target);
				const bool bPoseOk = FMath::Abs(FMath::UnwindDegrees(A.YawUE - SCL::Num(Arm, TEXT("yaw_ue_deg"), 1e9))) < .05 && FMath::Abs(A.Ext - SCL::Num(Arm, TEXT("ext_m"), 1e9)) < .001
					&& FVector2D::Distance(Target, FVector2D(Pad[0], Pad[1])) < .002 && A.bReach;
				NPose += bPoseOk ? 1 : 0;
				if (!bPoseOk) PoseSaid += FString::Printf(TEXT(" %s %s (yaw %.2f ext %.3f)"), Pose, Ids[K], A.YawUE, A.Ext);
			}
		Check(NPose == 8, FString::Printf(TEXT("car lift: %d of 8 arm poses (home and the El Alamo's points) as car_lift.json's yaws, extensions and pad centres%s"), NPose, *PoseSaid));
		// the car's points (pure): CarPoint's signs put AE east and north, the reach rule's numbers, and a raised car's underside over a walker
		const FVector2D AE = SCL::CarPoint(0, 1.1, .68), BW = SCL::CarPoint(2, 1.1, .68);
		Check(AE.Equals(FVector2D(1.1, .68)) && BW.Equals(FVector2D(-1.1, -.68)) && FMath::IsNearlyEqual(CarLiftReach(1.1, .68), FMath::Sqrt(.91 * .91 + 1.045 * 1.045), 1e-9)
			&& SCL::BayFloor + SCL::RaiseMax + SCL::PadTop > SCL::BayFloor + 1.90,
			TEXT("car lift: the arms take the car's points AE (+a,+b), AW, BW (-a,-b), BE; the reach rule hypot(a - .19, 1.725 - b); at a raise of 1.80 the pads are 1.94 m up (a walker goes under)"));
		// the plan (pure): never Night Shift's first night, the same key the same plan, about a third of the nights and days with a car,
		// every car a car of the set
		int32 NCar = 0;
		bool bSame = true, bInSet = true;
		for (int32 N = 1; N <= 60; ++N)
		{
			const FCarLiftPlan P = CarLiftPlan(N, N % 2 == 0), Q = CarLiftPlan(N, N % 2 == 0);
			bSame &= P.Car == Q.Car && P.Raise == Q.Raise;
			bInSet &= P.Car == INDEX_NONE ? P.Raise == 0.0 : CarLiftCars().IsValidIndex(P.Car) && P.Raise == SCL::RaiseMax;
			NCar += P.Car != INDEX_NONE ? 1 : 0;
		}
		Check(CarLiftPlan(1, true).Car == INDEX_NONE && CarLiftPlan(0, false).Car == INDEX_NONE && bSame && bInSet && NCar >= 10 && NCar <= 30,
			FString::Printf(TEXT("car lift plan: night 1 clean, the same night the same car, %d of 60 nights and days with a car raised 1.80 m, every car one of the game's %d"), NCar, CarLiftCars().Num()));
	}
	if (Has(EObject::IceBox))
	{
		// the ice box's place against the walk routes (ice_box.json clear_of): its block and its doors' swing (0.65 m out) clear of the
		// customers' DoorOutside, the pest lane and the watcher's spot by at least 0.5 m; the left door's handle goes out (+X) and north as it
		// opens (the sign of its hinge turn), the right's out and south
		const FBox2D Swing(FVector2D(7983.00, 2068.315), FVector2D(7984.45, 2069.685));
		double Clear = 1e9;
		for (const FVector2D& Spot : { FVector2D(7984.8, 2067.2), FVector2D(7985.12, 2068.65), FVector2D(7985.4, 2070.4) })
			Clear = FMath::Min(Clear, FMath::Sqrt(Swing.ComputeSquaredDistanceToPoint(Spot)));
		TArray<SCL::FPlace> Places;
		FString Error;
		SCL::ReadPlaces(EObject::IceBox, Places, Error);
		bool bOut = true;
		int32 NDoors = 0;
		for (const SCL::FPlace& P : Places)
		{
			if (P.Role != SCL::FPlace::ERole::IceDoor) continue;
			++NDoors;
			SCL::FPart Part; Part.World = P.World; Part.Index = P.Index;
			const FVector Local = SCL::IceHandleLocal(Part);
			const double Sign = P.Index == 0 ? 1.0 : -1.0;
			const FTransform Open(FQuat(P.World.GetRotation().RotateVector(SCL::IceAxis), FMath::DegreesToRadians(Sign * 90.0)) * P.World.GetRotation(), P.World.GetLocation());
			const FVector Shut3 = S47Three::ToThree(P.World.TransformPosition(Local)), Open3 = S47Three::ToThree(Open.TransformPosition(Local));
			bOut &= !Local.IsNearlyZero() && Open3.X > Shut3.X + .2 && (P.Index == 0 ? Open3.Z > Shut3.Z : Open3.Z < Shut3.Z);
		}
		Check(Clear >= .5 && NDoors == 2 && bOut && IceFixtureBase > 200,
			FString::Printf(TEXT("ice box: its block and doors' swing %.2f m clear of DoorOutside, the pest lane and the watcher's spot; both doors open out and away from each other; its fixtures (%d, %d) above the staff room's spots"), Clear, IceFixtureBase, IceFixtureBase + 1));
	}
	if (Has(EObject::BayKit))
	{
		// the bay kit (pure, bay_kit.json): its walk blocks inside the bay (X 7973.2..7982.4, Z 2078.22..2087.78) and clear of the marks the
		// routes keep (Cover 7974.18/2085.51, the bell and first aid stand Z 2085.89 at x 7978.1, the breaker's 7981.55/2080.32, the gate's
		// Bay mark, door 6's opening Z 2083.855..2085.105 by 0.3 m), and no two of the modelled pieces' blocks overlapping
		TArray<SCL::FPlace> Places;
		FString Error;
		const bool bRead = SCL::ReadPlaces(EObject::BayKit, Places, Error);
		int32 NBlocks = 0, NEw = 0, NHung = 0;
		bool bInBay = true, bClear = true, bApart = true;
		TArray<FBox2D> Boxes;
		for (const SCL::FPlace& P : Places)
		{
			NEw += P.Role == SCL::FPlace::ERole::EastWing ? 1 : 0;
			NHung += P.Role == SCL::FPlace::ERole::PegHung ? 1 : 0;
			if (!P.bBlock || P.Role == SCL::FPlace::ERole::EastWing) continue;
			++NBlocks;
			bInBay &= P.Block.Min.X >= 7973.2 - .01 && P.Block.Max.X <= 7982.4 + .01 && P.Block.Min.Y >= 2078.22 && P.Block.Max.Y <= 2087.78 + .01;
			for (const FVector2D& Mark : { FVector2D(7974.18, 2085.51), FVector2D(7978.1, 2085.89), FVector2D(7981.55, 2080.32) })
				bClear &= FMath::Sqrt(P.Block.ComputeSquaredDistanceToPoint(Mark)) >= .25;
			bClear &= !(P.Block.Min.X < 7973.2 + .3 && P.Block.Max.Y > 2083.855 && P.Block.Min.Y < 2085.105);
			bClear &= SCL::BayKitClash(P.Block, {}).IsEmpty(); // (MODELS5 review: the same keeps the fit uses for the EastWing models)
			for (const FBox2D& O : Boxes) bApart &= !O.Intersect(P.Block) || (O.Overlap(P.Block).GetArea() < 1e-4);
			Boxes.Add(P.Block);
		}
		Check(bRead && NBlocks == 8 && NEw == 10 && NHung == 3 && bInBay && bClear && bApart,
			FString::Printf(TEXT("bay kit: %d walk blocks (8) inside the bay, clear of Cover, the bell and first-aid stand, the breaker, door 6, the north lane, the north-east corner, the gate and the workshop locker bank, none overlapping; %d EastWing models (10), %d pieces hung on the boards (3)"), NBlocks, NEw, NHung));
		// MODELS5 review: the EastWing models as fitted in this run (their bounds, at runtime): every block clear of the keeps and of each other
		const SCL::FBaked& Built = SCL::State().Baked[int32(EObject::BayKit)];
		if (Built.bBuilt && Built.bLiftOk)
		{
			TArray<TPair<FString, FBox2D>> All;
			for (const SCL::FPart& P : Built.Parts) if (P.C.IsValid() && P.bBlock) All.Add({ SCL::PartName(P), P.Block });
			int32 NEwBlocks = 0, NEwPlaced = 0;
			FString Clashes;
			for (int32 I = 0; I < All.Num(); ++I)
			{
				TArray<TPair<FString, FBox2D>> Others = All;
				Others.RemoveAt(I);
				const FString Clash = SCL::BayKitClash(All[I].Value, Others);
				if (!Clash.IsEmpty()) Clashes += FString::Printf(TEXT(" %s in %s;"), *All[I].Key, *Clash);
			}
			for (const SCL::FPart& P : Built.Parts) if (P.Role == SCL::FPlace::ERole::EastWing && P.C.IsValid()) { ++NEwPlaced; NEwBlocks += P.bBlock ? 1 : 0; }
			Check(Clashes.IsEmpty(), FString::Printf(TEXT("bay kit as fitted: %d blocks (%d of them EastWing models, %d EastWing models placed) clear of the route marks and each other%s"), All.Num(), NEwBlocks, NEwPlaced, *Clashes));
		}
		else Lines.Add(TEXT("PASS caliche lift: bay kit as fitted: not built in this run (each EastWing block is checked and logged at its fit)"));
	}
	if (Has(EObject::ShopKit))
	{
		// the shop kit takes only what the strip pass took: every placement that needs the strip lies in one of its three boxes (to 5 cm)
		TArray<SCL::FPlace> Places;
		FString Error;
		const bool bRead = SCL::ReadPlaces(EObject::ShopKit, Places, Error);
		int32 NIn = 0, NFire = 0;
		for (const SCL::FPlace& P : Places)
		{
			// (MODELS5 review: the fire kit stands on the east wall, away from its old place: the old part shows the station's own there)
			if (P.Role == SCL::FPlace::ERole::FireKit)
			{
				++NFire;
				NIn += P.Three.Z > 2075.25 && P.Three.Z < 2077.30 && P.Three.X > 7982.6 && P.Three.X < 7983.2 ? 1 : 0;
				continue;
			}
			for (const TSharedPtr<FJsonObject>& Row : SCL::Objs(SCL::Config(EObject::ShopKit), TEXT("strip")))
			{
				const TSharedPtr<FJsonObject> Bx = SCL::Obj(Row, TEXT("box_three_world_m"));
				double X[2], Y[2], Z[2];
				if (SCL::Nums(Bx, TEXT("x"), 2, X) && SCL::Nums(Bx, TEXT("y"), 2, Y) && SCL::Nums(Bx, TEXT("z"), 2, Z)
					&& P.Three.X > X[0] - .05 && P.Three.X < X[1] + .05 && P.Three.Y > Y[0] - .05 && P.Three.Y < Y[1] + .05 && P.Three.Z > Z[0] - .05 && P.Three.Z < Z[1] + .05) { ++NIn; break; }
			}
		}
		Check(bRead && NIn == Places.Num() && NFire == 3, FString::Printf(TEXT("shop kit: %d of %d placements where they belong: the bucket inside the strip's box, the extinguisher, bracket and FIRE sign (%d of 3) on the east wall's free stretch (z 2075.25..2077.30), clear of the supply rack on the north wall"), NIn, Places.Num(), NFire));
	}
	// SIGNS review, pure: a station stripped before wave 6 (no SM_CalicheOld_StoreFront or _StationSigns imported) still opens on the
	// stripped mesh and shows the 12 older baked sets; any of their own old parts missing still keeps the full station
	{
		const FString Base = TEXT("SM_CalicheBackyard");
		const FString OptA = SCL::OldPartPath(EObject::StoreFront), OptB = SCL::OldPartPath(EObject::StationSigns);
		TArray<FString> Missing;
		StripMissing(Base, [&](const FString& P) { return P != OptA && P != OptB; }, Missing);
		int32 Older = 0, Builds = 0;
		bool bOthers = true;
		for (int32 I = 0; I < SCL::NumObjects; ++I)
		{
			const EObject O = EObject(I);
			if (!IsBaked(O) || OptionalOld(O)) continue;
			++Older;
			Builds += WaitsForOld(O, true, -1) ? 0 : 1;
			TArray<FString> One;
			const FString Own = SCL::OldPartPath(O);
			StripMissing(Base, [&](const FString& P) { return P != Own; }, One);
			bOthers &= One.Num() == 1 && One[0] == Own;
		}
		const bool bOpt = OptionalOld(EObject::StoreFront) && OptionalOld(EObject::StationSigns) && IsBaked(EObject::StoreFront) && IsBaked(EObject::StationSigns);
		bool bGuard = true;
		for (const EObject O : { EObject::StoreFront, EObject::StationSigns })
			bGuard &= !WaitsForOld(O, false, 0) && !WaitsForOld(O, true, 0) && WaitsForOld(O, false, 1) && WaitsForOld(O, true, 1) && WaitsForOld(O, false, -1);
		Check(Missing.IsEmpty() && Older == 12 && Builds == 12 && bOthers && bOpt && bGuard,
			FString::Printf(TEXT("signs: with SM_CalicheOld_StoreFront and _StationSigns not imported the stripped station still opens (%s) and the %d older baked sets build (%d); "
				"each of their own old parts still holds it back; the two build only where the trace finds the stripped mesh clear of their old faces"),
				Missing.IsEmpty() ? TEXT("nothing waited for") : *FString::Join(Missing, TEXT(", ")), Older, Builds));
	}
	// SIGNS-20261208 (wave 6), pure: the switches' truth table, the 47 rule, the board's lines, the words the game says
	{
		bool bTruth = true;
		for (int32 I = 0; I < 8; ++I)
		{
			const bool bNeon = (I & 1) != 0, bWin = (I & 2) != 0, bStore = (I & 4) != 0;
			bTruth &= NeonSignShows(bNeon, bWin, bStore) == (bNeon && (!bWin || bStore));
		}
		bTruth &= OldPoleShows(false) && !OldPoleShows(true);
		Check(bTruth, TEXT("signs: a neon sign shows with .NeonSigns, a window sign only with .StoreFront too (none at 0); the old pole sign's faces and red lights exactly while the new one does not show"));
		// the 47 rule: every price step and board, in both modes, over two months of days and nights; and the rule itself catches 47
		bool bDigits = true, bFit = true, bWords = true, bSame = true;
		TArray<FString> Bad;
		const TCHAR* Banned[] = { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("alien"), TEXT("ufo"), TEXT("saucer"),
			TEXT("abduct"), TEXT("cable"), TEXT("thermos"),
			// (real brands: no real gas, beer, smoke, soda, tyre or card names on a sign)
			TEXT("texaco"), TEXT("exxon"), TEXT("mobil"), TEXT("chevron"), TEXT("shell"), TEXT("gulf"), TEXT("conoco"), TEXT("phillips"), TEXT("amoco"), TEXT("sunoco"),
			TEXT("citgo"), TEXT("sinclair"), TEXT("coke"), TEXT("coca"), TEXT("pepsi"), TEXT("budweiser"), TEXT("coors"), TEXT("miller"), TEXT("schlitz"), TEXT("marlboro"),
			TEXT("camel"), TEXT("winston"), TEXT("goodyear"), TEXT("firestone"), TEXT("michelin"), TEXT("visa"), TEXT("mastercard"), TEXT("kodak"), TEXT("zippo") };
		auto Clean = [&Banned, &Bad](const FString& Text)
		{
			const FString Low = Text.ToLower(), Tight = Low.Replace(TEXT(" "), TEXT(""));
			bool b = !Low.Contains(TEXT("47")) && !Tight.Contains(TEXT("47"));
			for (const TCHAR* W : Banned) b &= !Low.Contains(W) && !Tight.Contains(W);
			if (!b) Bad.AddUnique(Text);
			return b;
		};
		for (const bool bShift : { false, true })
			for (int32 D = 0; D <= 60; ++D)
			{
				int32 Cents[3];
				FString PriceRows[3], Board[3];
				PoleSignPrices(D, bShift, Cents);
				PriceTiles(Cents, PriceRows);
				ReaderBoard(D, bShift, Board);
				bDigits &= DigitsOk({ PriceRows[0], PriceRows[1], PriceRows[2] }) && DigitsOk({ Centred(Board[0]), Centred(Board[1]), Centred(Board[2]) });
				for (int32 K = 0; K < 3; ++K)
				{
					bDigits &= Cents[K] > 50 && Cents[K] < 100 && PriceRows[K].Len() == 3 && PriceRows[K][0] == TEXT(' ');
					bFit &= Board[K].Len() <= 15 && Centred(Board[K]).Len() == 15 && Centred(Board[K]).TrimStartAndEnd() == Board[K].TrimStartAndEnd();
					for (const TCHAR Ch : Board[K]) bFit &= !SCL::TileSuffix(Ch, false).IsEmpty() && Ch != TEXT('\0');
					for (const TCHAR Ch : PriceRows[K]) bFit &= !SCL::TileSuffix(Ch, true).IsEmpty();
					bWords &= Clean(Board[K]);
				}
			}
		// the first day is the modeller's default (89 / 94 / 92, HOT COFFEE 35 cents), the same as the pumps' 89.9
		{
			int32 Cents[3];
			FString Board[3];
			PoleSignPrices(1, false, Cents);
			ReaderBoard(1, false, Board);
			bSame = Cents[0] == 89 && Cents[1] == 94 && Cents[2] == 92 && Centred(Board[0]) == FString(TEXT(" HOT COFFEE 35\u00A2")) && Centred(Board[1]) == TEXT(" ICE  COLD  POP") && Centred(Board[2]) == TEXT("CLEAN RESTROOMS");
		}
		const bool bRuleBites = !DigitsOk({ TEXT(" 47") }) && !DigitsOk({ TEXT(" 94"), TEXT(" 97") }) && !DigitsOk({ TEXT("4"), TEXT("7") }) && DigitsOk({ TEXT(" 74"), TEXT(" 89") });
		Check(bDigits && bRuleBites, TEXT("signs: no price step and no board, in either mode over 60 days and nights, reads 4 then 7 in a row or 4 over 7 in a column (the rule itself catches 47, 94 over 97, 4 over 7)"));
		Check(bFit && bSame, FString::Printf(TEXT("signs: every board line fits its 15 places centred, only the letter atlas's characters, the prices three tiles (blank first under a dollar); the first day the modeller's default (%d boards)"), SCL::NumBoards));
		// the words the game says about the sign and the pumps, whichever shows (the new sign's for every board)
		bWords &= Clean(TEXT("GAS. DIESEL. No brand, just the words.")) && Clean(TEXT("MESA, in a red ring. REGULAR 89.9, UNLEADED 94.9, DIESEL 92.9."));
		for (int32 I = 0; I < SCL::NumBoards; ++I)
		{
			FString Board[3];
			for (int32 K = 0; K < 3; ++K) Board[K] = SCL::BoardLines[I][K];
			bWords &= Clean(SCL::BoardWords(Board));
		}
		Check(bWords, Bad.IsEmpty() ? FString(TEXT("signs: no board and no line the game says has 47 or a banned word (dale, grey, jeep, ford, colour, silhouette, alien, ufo, saucer, abduct, cable, thermos) or a real brand, spaces or not"))
			: TEXT("signs: banned in ") + FString::Join(Bad, TEXT(" | ")));
		// the letter atlas in station_signs.json has every character the code can put up (and the tiles' names as the code makes them)
		if (Has(EObject::StationSigns))
		{
			const TSharedPtr<FJsonObject>& J = SCL::Config(EObject::StationSigns);
			int32 NCells = 0, NMatch = 0;
			for (const bool bDigit : { true, false })
				if (const TSharedPtr<FJsonObject> Cells = SCL::Obj(SCL::Obj(J, bDigit ? TEXT("digits") : TEXT("letters")), TEXT("cells")))
					for (const auto& Pair : Cells->Values)
					{
						const TSharedPtr<FJsonObject>* Cell = nullptr;
						if (!Pair.Value.IsValid() || !Pair.Value->TryGetObject(Cell) || !Cell || FString(Pair.Key).Len() != 1) continue;
						++NCells;
						NMatch += SCL::TileSuffix(FString(Pair.Key)[0], bDigit) == SCL::Str(*Cell, TEXT("mesh_suffix")) ? 1 : 0;
					}
			Check(NCells == 60 && NMatch == NCells, FString::Printf(TEXT("signs: station_signs.json's %d tile cells (60) each named as the code names them (%d)"), NCells, NMatch));
			// the tyre A-frame's new walk block clear of every Night Shift mark, seed, patrol and customer point by the hunter's 0.14 m
			TArray<FString> Near;
			int32 NBlocks = 0;
			for (const TSharedPtr<FJsonObject>& Wb : SCL::Objs(SCL::Obj(J, TEXT("collision")), TEXT("walk_blocks")))
			{
				double X[2], Z[2];
				if (!SCL::Str(Wb, TEXT("status")).StartsWith(TEXT("new")) || !SCL::Nums(SCL::Obj(Wb, TEXT("three_world")), TEXT("x"), 2, X) || !SCL::Nums(SCL::Obj(Wb, TEXT("three_world")), TEXT("z"), 2, Z)) continue;
				++NBlocks;
				FS47MidnightStation::ForEachPoint([&](const TCHAR* PointName, const FVector2D& Pt)
				{
					if (Pt.X > X[0] - .14 && Pt.X < X[1] + .14 && Pt.Y > Z[0] - .14 && Pt.Y < Z[1] + .14) Near.Add(FString::Printf(TEXT("%s (%.2f, %.2f)"), PointName, Pt.X, Pt.Y));
				});
			}
			Check(NBlocks == 1 && Near.IsEmpty(), Near.IsEmpty() ? FString::Printf(TEXT("signs: the tyre A-frame's walk block (%d new) clear of every Night Shift point by 0.14 m"), NBlocks)
				: TEXT("signs: Night Shift points in the tyre A-frame's block: ") + FString::Join(Near, TEXT(", ")));
			int32 NSpots = SCL::Objs(SCL::Obj(SCL::Obj(J, TEXT("emission")), TEXT("lights_for_the_game")), TEXT("gooseneck_spots")).Num();
			Check(NSpots == 4, FString::Printf(TEXT("signs: four gooseneck spots over the fascia (%d)"), NSpots));
		}
		if (Has(EObject::NeonSigns))
		{
			// the window signs (the sight rule's four) and the clock's hands; every sign's bottom over the sight line's 7.036 but the chain
			TArray<SCL::FPlace> Places;
			FString Error;
			SCL::ReadPlaces(EObject::NeonSigns, Places, Error);
			int32 NWin = 0, NHands = 0, NSigns = 0, NRiders = 0;
			for (const SCL::FPlace& P : Places)
			{
				NWin += P.bWindow ? 1 : 0;
				NHands += P.Role == SCL::FPlace::ERole::NeonHand ? 1 : 0;
				NSigns += P.Role == SCL::FPlace::ERole::NeonSign ? 1 : 0;
				NRiders += P.Role == SCL::FPlace::ERole::DoorRider ? 1 : 0;
			}
			Check(NWin == 4 && NHands == 2 && NSigns == 9 && NRiders == 1, FString::Printf(TEXT("signs: neon_signs.json: %d window signs (4: OPEN, LAGER, LIGHT, PALOMINO), %d lit signs (9), %d clock hands (2), %d piece on the door's leaf (1: the stickers)"), NWin, NSigns, NHands, NRiders));
		}
		if (Has(EObject::StoreFront))
		{
			TArray<SCL::FPlace> Places;
			FString Error;
			SCL::ReadPlaces(EObject::StoreFront, Places, Error);
			int32 NSash = 0, NRiders = 0;
			for (const SCL::FPlace& P : Places) { NSash += P.Role == SCL::FPlace::ERole::PaySash ? 1 : 0; NRiders += P.Role == SCL::FPlace::ERole::DoorRider ? 1 : 0; }
			double Travel = SCL::Num(SCL::Obj(SCL::Config(EObject::StoreFront), TEXT("pay_window")), TEXT("travel_m"), SCL::SashTravel);
			for (const TSharedPtr<FJsonObject>& Part : SCL::Objs(SCL::Config(EObject::StoreFront), TEXT("parts"))) if (SCL::Num(Part, TEXT("travel_m"), 0) > 0) Travel = SCL::Num(Part, TEXT("travel_m"), 0);
			Check(NSash == 1 && NRiders == 1 && SCL::SashHandWidth > 0 && SCL::SashHandWidth <= Travel && FMath::IsNearlyEqual(Travel, SCL::SashTravel, 1e-6),
				FString::Printf(TEXT("signs: storefront.json: the pay sash (%d) rises a hand's width (%.2f m) of its %.2f m travel, the guard (%d) rides the door's leaf"), NSash, SCL::SashHandWidth, Travel, NRiders));
		}
		// the neon clock's hands: twelve straight up, three to the viewer's right (local -Y), six straight down
		{
			const FVector Up(0, 0, 1);
			Check(NeonHandQuat(0).RotateVector(Up).Equals(Up, 1e-6) && NeonHandQuat(90).RotateVector(Up).Equals(FVector(0, -1, 0), 1e-6) && NeonHandQuat(180).RotateVector(Up).Equals(-Up, 1e-6),
				TEXT("signs: the neon clock's hands turn clockwise as the viewer sees them (about local X: twelve up, three to the viewer's right, six down)"));
		}
	}
	// what is in the game now (informational: before the import every line says absent)
	TArray<FString> Have;
	for (int32 I = 0; I < SCL::NumObjects; ++I)
	{
		const EObject O = EObject(I);
		Have.Add(FString::Printf(TEXT("%s %s%s"), Name(O), Wanted(O) ? TEXT("on") : TEXT("off"),
			IsBaked(O) ? (SCL::LoadMesh(SCL::OldPartPath(O)) ? TEXT(" (old part imported)") : TEXT(" (old part not imported)"))
			: IsNew(O) ? (Imported(O) ? TEXT(" (imported)") : TEXT(" (not imported)")) : TEXT("")));
	}
	const bool bStrip = SCL::LoadMesh(FString::Printf(TEXT("%s/SM_CalicheBackyard_NoRegularPump_Lift"), SCL::StationRoot)) != nullptr;
	Lines.Add(FString::Printf(TEXT("PASS caliche lift: now %s; stripped station %s"), *FString::Join(Have, TEXT(", ")), bStrip ? TEXT("imported") : TEXT("not imported")));
	return bOk;
}
