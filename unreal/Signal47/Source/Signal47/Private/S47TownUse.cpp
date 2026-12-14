#include "S47TownUse.h"
#if WITH_EDITOR
#include "S47TownLevel.h"
#include "Engine/World.h"
#endif
#include "S47TownRemodel.h"
#include "S47TrailCamera.h"
#include "S47Album.h"
#include "S47PhotoGaze.h"
#include "S47Audio.h"
#include "S47CalicheAccess.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47Happenings.h"
#include "S47Inter.h"
#include "S47Legs.h"
#include "S47RoadTerrain.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Predecessor.h"
#include "S47RadioTips.h"
#include "S47Outfit.h"
#include "S47RoomDecor.h"
#include "S47Three.h"
#include "S47TownDay.h"
#include "S47GearEdge.h"
#include "S47Townsfolk.h"
#include "S47Visitors.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47FarmWorld.h"
#include "S47Truck.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Crc.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TownUse, Log, All);

namespace S47TownUseLocal
{
	const TCHAR* const Radio = TEXT("radio");
	const TCHAR* const Feed = TEXT("feed");
	const TCHAR* const Souvenir = TEXT("souvenir");
	// The interactables' ids, one a counter.
	FString UseId(const FString& Counter) { return TEXT("ff:town:") + Counter; }
	// What each counter sells, its price there and what it is for (FS47FreeformWorld's supplies, unpacked into SARO's stock).
	using FWare = FS47TownUse::FWare;
	const TArray<FWare>& RadioWares()
	{
		static const TArray<FWare> W = {
			{ TEXT("recorder_donor"), 18, TEXT("Earl's back room: a used field recorder, untested. Strip it at SARO's bench for a housing, a timer, a lead.") },
			{ TEXT("cell"), 3, TEXT("For the flashlight, and the bench.") } };
		return W;
	}
	// TOWN-SHOPS-20261114 (Tom: the feed store and the hardware merged, "kjøpe mest mulig i byen"): CALICHE FEED & SEED. The field
	// supplies first (each about a week's use), then the truck's and the ranch's. Fuses and foil as at the gas station counter.
	const TArray<FWare>& FeedWares()
	{
		static const TArray<FWare> W = {
			{ TEXT("jar"), 3, TEXT("Six pint jars with screw lids, washed: the sample case takes six. A jar you fill goes on to Dr. Ward.") },
			{ TEXT("plaster"), 3, TEXT("Plaster of Paris, a ten-pound bag. Mixed with water from a can it sets in a track in half an hour: two casts.") },
			{ TEXT("flagging"), 2, TEXT("Orange surveyor's flagging on a roll. Tie it to brush to find a spot again, or to mark where something was.") },
			{ TEXT("bags"), 2, TEXT("Sample bags with a white strip to write on, twenty-five to the box. Plants, hair and the wet stuff go in a bag and save a jar.") },
			{ TEXT("gloves"), 4, TEXT("Leather work gloves. They last. For what you would rather not touch, and the fence wire.") },
			{ TEXT("fuse"), 5, TEXT("Control fuses off the card, the same the gas station keeps for SARO.") },
			{ TEXT("foil"), 3, TEXT("Aluminum flashing off the roll: the bench shields a lead with it.") },
			{ TEXT("tubes"), 4, TEXT("Fluorescent tubes, a pair, four-foot. The control room ceiling takes them.") },
			{ TEXT("water"), 1, TEXT("For a radiator that runs hot out on the land.") },
			{ TEXT("spare"), 15, TEXT("Mounted and aired up. The jack is already behind your seat.") },
			{ TEXT("cell"), 3, TEXT("Flashlight and lantern cells. The bench at SARO uses them too.") },
			{ TEXT("rope"), 12, TEXT("Hook it to a fence post and crank. Gets a truck out of sand a lot quicker than a spade, and it lasts.") },
			{ TEXT("wire"), 4, TEXT("Run it out from a trip camera and it'll catch what crosses a good thirty yards off.") },
			{ TEXT("salt"), 3, TEXT("Set it out at a place on the land. In the morning, see what came to it.") },
			{ TEXT("feed"), 6, TEXT("Range cubes: the same, and more comes to them.") },
			// TRAIL-CAM-20261114 (FS47TrailCamera): the game camera the deer hunters strap to a post, and its film. One camera to a customer.
			{ TEXT("trail_camera"), 24, TEXT("A game camera in a steel box: 35 mm, a flash and an infrared trip. Strap it to a post out on the land, facing the way in, and it takes what walks past by night. Takes one roll of trail film a setting.") },
			{ TEXT("trail_film"), 3, TEXT("Trail camera film: a twelve-exposure roll with a fresh pair of cells, good for three nights. Develop it like any film.") } };
		return W;
	}
	const TArray<FWare>& SouvenirWares()
	{
		static const TArray<FWare> W = {
			{ TEXT("film"), 9, TEXT("Thirty-six exposures. Load it in the photo lab at SARO.") } };
		return W;
	}
	const TArray<FWare>& WaresOf(const FString& Counter) { return Counter == Radio ? RadioWares() : Counter == Feed ? FeedWares() : SouvenirWares(); }
	// What a print looks like to the souvenir man.
	const TCHAR* const Dishes[] = { TEXT("antenna"), TEXT("dish"), TEXT("array"), TEXT("saro") };
	// Words nobody in Socorro County says in 1986 here: brand names, and the King's English (the radio's own check, S47RadioTips).
	const TCHAR* const NotSaid[] = { TEXT("chevy"), TEXT("chevrolet"), TEXT("ford"), TEXT("dodge"), TEXT("gmc"), TEXT("jeep"), TEXT("winnebago"), TEXT("kodak"), TEXT("polaroid"), TEXT("coke"), TEXT("pepsi"), TEXT("tyre"), TEXT("tyres"), TEXT("grey"), TEXT("colour"), TEXT("petrol"), TEXT("lorry"), TEXT("aluminium"), TEXT("programme") };
	// The souvenir man's patter on the tour, and where he always ends up.
	const TCHAR* const Patter[] = {
		TEXT("He drives you out in his own station wagon with the air on high. The fence where the rancher found the foil, he says (it is a fence). The arroyo where the bodies were laid out (it is an arroyo). The rock that was scorched (he has painted the scorch back on since)."),
		TEXT("Two hours in the wagon, with a tape of his own voice playing the parts he gets tired of saying. Mostly fence lines and a cattle guard. He stops for a long time at a place where nothing is and says nothing, and that part is not on the tape."),
		TEXT("He has a pointer from a schoolroom and uses it out the window. Most of it is the book's story, told well. At the turnaround he gets out and stands with his back to you, looking a long while at nothing in particular.") };
	// TOWN-USE-20261123: following a player through the three counters.
	TAutoConsoleVariable<int32> CVarWhoIsIn(TEXT("s47.townuse.WhoIsIn"), 1,
		TEXT("TOWN-USE: 1 the counters go by who is there by the town's day (S47TownDay): 1420's request line is Earl while he is at the station and his taped machine the rest of the day (a tip still goes on the tape), the lobby's studio glass shows him or the dark studio with the parts shelf on the honor system; the souvenir man comes in off his stoop to serve, and after closing, while he is still out front with a smoke, OR KNOCK on his card lets you in. 0 as before (Earl answers at any hour). Read live."));
	TAutoConsoleVariable<int32> CVarFelt(TEXT("s47.townuse.Felt"), 1,
		TEXT("TOWN-USE: 1 the counters are felt: the receipt book's tear when a parcel is paid for, the slot's paper when a tip goes in, and the 1420 board's prompt says when Earl has left a note on the spike for you; 0 as before. Read live."));
	bool WhoIsIn() { return CVarWhoIsIn.GetValueOnGameThread() != 0; }
	bool Felt() { return CVarFelt.GetValueOnGameThread() != 0; }
	// A paper sound of the game's own (no new recordings): the receipt, the slot.
	void Paper(US47Main* M, const TCHAR* Name, float Gain)
	{
		if (!Felt() || !M || !M->Audio) return;
		FS47Sound S; S.Gain = Gain; S.Rate = FMath::FRandRange(.95f, 1.05f);
		M->Audio->Sfx(Name, S);
	}
	bool CleanWords(const FString& Said, FString& Bad)
	{
		FString Word;
		const auto Test = [&Word, &Bad]() { for (const TCHAR* N : NotSaid) if (Word == N) { Bad = Word; return false; } return true; };
		for (const TCHAR Ch : Said.ToLower()) { if (FChar::IsAlpha(Ch)) Word.AppendChar(Ch); else if (!Word.IsEmpty()) { if (!Test()) return false; Word.Reset(); } }
		return Word.IsEmpty() || Test();
	}
}

// ---------- the rules (tested) ----------

bool FS47TownUse::OpenAt(const FString& Counter, double Hour)
{
	// The station's lobby is open while anyone is in the building; the feed store keeps ranch hours; the souvenir man, tourist ones.
	if (Counter == S47TownUseLocal::Radio) return Hour >= 7 && Hour < 23;
	if (Counter == S47TownUseLocal::Feed) return Hour >= 7 && Hour < 18;
	if (Counter == S47TownUseLocal::Souvenir) return Hour >= 10 && Hour < 17;
	return false;
}

FString FS47TownUse::HoursOf(const FString& Counter)
{
	return Counter == S47TownUseLocal::Radio ? TEXT("7 AM to 11 PM") : Counter == S47TownUseLocal::Feed ? TEXT("7 AM to 6 PM") : TEXT("10 AM to 5 PM");
}

FString FS47TownUse::TitleOf(const FString& Counter)
{
	// TOWN-SHOPS-20261114: the feed store took in the hardware; the old FEED & SEED is still painted over the dock, and the town calls it that.
	return Counter == S47TownUseLocal::Radio ? TEXT("1420 AM") : Counter == S47TownUseLocal::Feed ? TEXT("CALICHE FEED & SEED / HARDWARE COUNTER") : Counter == S47TownUseLocal::Souvenir ? TEXT("SOUVENIRS") : TEXT("");
}

const TArray<FS47TownUse::FTourSite>& FS47TownUse::SaucerMap()
{
	// Drawn by hand on butcher paper and printed in Socorro: some of it is out there (FS47Places), some of it is not anywhere.
	static const TArray<FTourSite> Map = {
		{ TEXT("Windmill that won't turn"), 170, 720, TEXT("windmill") },
		{ TEXT("The mine they shut"), -560, 1340, TEXT("mine") },
		{ TEXT("Rock pile on the rise"), -320, 430, TEXT("cairn") },
		{ TEXT("Line camp"), 440, 930, TEXT("shack") },
		{ TEXT("Saucer Rock"), -760, 2240, TEXT("saucer_rock") }, // PT-SAUCER-ROCK-20261109: out there now (FS47Places)
		{ TEXT("The Glowing Wash"), 620, 1980, nullptr },
		{ TEXT("Hermit's sighting"), -1250, 1720, nullptr },
		{ TEXT("Landing circle (fenced)"), 950, 2700, nullptr },
		{ TEXT("Crash site, 150 mi. east"), 2150, 1800, nullptr } };
	return Map;
}

bool FS47TownUse::Shy(const FVector2D& LureAt, int32 SetNight, const TArray<TPair<FVector2D, int32>>& UsedPlaces)
{
	for (const auto& U : UsedPlaces) if (U.Value >= SetNight && U.Value > 0 && FVector2D::Distance(U.Key, LureAt) <= ShyReach) return true;
	return false;
}

int32 FS47TownUse::PrintValue(const FS47AlbumShot& Shot, bool bRecord, FString& Why)
{
	if (Shot.bUnavailable) { Why = TEXT("he cannot make anything of it"); return 0; }
	if (!Shot.IsDeveloped()) { Why = TEXT("not developed yet"); return 0; }
	// A dollar for a print of anything, more as there is more in it: something named, the dishes (tourists buy the dishes), the
	// night, a darkroom enlargement, what the station was looking for, a sighting on the record, and most for the strange ones.
	int32 V = 1;
	const FString Caption = Shot.Text.ToLower();
	const bool bNamed = !Shot.Text.IsEmpty() && Shot.Text != FS47Album::NOBODY;
	if (bNamed) V += 1;
	for (const TCHAR* D : S47TownUseLocal::Dishes) if (Caption.Contains(D)) { V += 1; break; }
	const double Hour = FMath::Fmod(FMath::Max(0., Shot.Clock), 86400.) / 3600.;
	if (Hour >= 20 || Hour < 5) V += 1;
	if (!Shot.Enlarged.IsEmpty()) V += 1;
	if (Shot.HasSeenTarget()) V += 4;
	if (bRecord) V += 3;
	if (Shot.bOdd) V += 10;
	Why = Shot.bOdd ? TEXT("he goes quiet over it, and then names a price") : V >= 5 ? TEXT("he likes it") : V >= 3 ? TEXT("a fair postcard") : TEXT("a print is a print");
	return FMath::Min(V, 20);
}

// ---------- the session ----------

double FS47TownUse::Hour() const { return M && M->Freeform ? FMath::Fmod(M->Freeform->Clock(), 86400.) / 3600. : 12.; }
int32 FS47TownUse::Night() const { return M && M->Freeform ? FS47FreeformSession::NightOf(M->Freeform->Clock()) : 1; }
bool FS47TownUse::InTown() const { return M && M->Web && (M->Web->Area() == TEXT("road") || M->Web->Area() == TEXT("diner")); }

void FS47TownUse::Note(const FString& What)
{
	if (What.IsEmpty() || Flags.Contains(What)) return;
	Flags.Add(What);
	UE_LOG(LogS47TownUse, Display, TEXT("S47: town: seen %s"), *What);
	if (M) M->RequestAutosave();
}

void FS47TownUse::Begin(const S47J::FObj& Saved)
{
	Stop();
	bLive = M != nullptr;
	Flags.Reset(); SoldPrints.Reset(); Lures.Reset(); Basket.Reset(); BasketAt.Empty(); Witnessed.Reset();
	bMap = false; TourDay = SoldDay = SoldToday = Postcards = 0;
	if (Saved.IsValid())
	{
		for (const FString& F : S47J::Strs(Saved, TEXT("seen"))) if (!F.IsEmpty() && F.Len() < 24) Flags.Add(F);
		for (const FString& P : S47J::Strs(Saved, TEXT("sold"))) if (!P.IsEmpty() && P.Len() < 160 && SoldPrints.Num() < 400) SoldPrints.Add(P);
		for (const FString& P : S47J::Strs(Saved, TEXT("witnessed"))) if (!P.IsEmpty() && P.Len() < 80 && Witnessed.Num() < 64) Witnessed.Add(P);
		bMap = S47J::Bool(Saved, TEXT("map"));
		TourDay = FMath::Clamp(S47J::Int(Saved, TEXT("tourDay")), 0, 1000000);
		SoldDay = FMath::Clamp(S47J::Int(Saved, TEXT("soldDay")), 0, 1000000);
		SoldToday = FMath::Clamp(S47J::Int(Saved, TEXT("soldToday")), 0, PrintsADay);
		Postcards = FMath::Clamp(S47J::Int(Saved, TEXT("postcards")), 0, 1000);
		for (const auto& V : S47J::Arr(Saved, TEXT("lures")))
		{
			if (!V || V->Type != EJson::Object || Lures.Num() >= 32) continue;
			const auto O = V->AsObject(); FLure L;
			L.Place = S47J::Str(O, TEXT("place")).Left(64); L.Kind = S47J::Str(O, TEXT("kind")).Left(8);
			L.Night = FMath::Clamp(S47J::Int(O, TEXT("night")), 0, 1000000); L.bRead = S47J::Bool(O, TEXT("read")); L.Said = S47J::Str(O, TEXT("said")).Left(400);
			if (!L.Place.IsEmpty() && (L.Kind == TEXT("salt") || L.Kind == TEXT("feed")) && L.Night > 0) Lures.Add(L);
		}
	}
	if (!M || !IsValid(M->Web.Get())) return;
	if (Scene.Get() != M->Web.Get())
	{
		if (Scene.IsValid()) SetPropsShown(false);
		bBuilt = false; Props.Reset(); LureParts.Reset(); Spaceman.Reset(); PrintParts.Reset(); PrintWords.Reset();
		Scene = M->Web;
	}
	if (Build()) SetPropsShown(true);
}

void FS47TownUse::Stop()
{
	bLive = false;
	Basket.Reset();
	if (IsValid(Scene.Get())) SetPropsShown(false);
}

void FS47TownUse::Step(double Dt)
{
	(void)Dt;
	if (!M || !M->IsFreeform() || !IsValid(M->Web.Get())) return;
	if (Scene.Get() != M->Web.Get())
	{
		if (Scene.IsValid()) SetPropsShown(false);
		bBuilt = false; Props.Reset(); LureParts.Reset(); Spaceman.Reset(); PrintParts.Reset(); PrintWords.Reset();
		Scene = M->Web;
	}
	if (!bBuilt && Build()) SetPropsShown(true);
	if (!bBuilt || !bLive || !M->Freeform) return;
#if WITH_EDITOR
	// One read-only sample per Web, after Enter has exposed the actual road. No camera or player movement.
	if (InTown() && FParse::Param(FCommandLine::Get(), TEXT("Board955"))
		&& FParse::Param(FCommandLine::Get(), TEXT("S47TickerLiveTest")) && FParse::Param(FCommandLine::Get(), TEXT("S47FreeformTest"))
		&& FParse::Param(FCommandLine::Get(), TEXT("unattended")))
	{
		static TWeakObjectPtr<AS47Web> Measured;
		AS47Web* W = Scene.Get();
		if (W && W != Measured.Get())
		{
			Measured = W;
			TOptional<double> X;
			FVector Stand, Face, Anchor, Normal;
			const FVector Center(802365., 202973., 594.2167);
			const bool Bound = W->TownLevel && W->TownLevel->ReadRadioBoard(X) && X.IsSet() && FMath::Abs(X.GetValue()-3.65)<.00001
				&& S47TownRemodel::Point(TEXT("radio"), TEXT("radio_board"), Stand, &Face)
				&& S47TownRemodel::Anchor(TEXT("radio"), TEXT("radio_board"), Anchor, Normal)
				&& S47Three::ToUE(Stand).Equals(Center+FVector(0,82,-150),.002)
				&& S47Three::ToUE(Face).Equals(Center,.002) && S47Three::ToUE(Anchor).Equals(Center-FVector(0,0,1),.002)
				&& Normal.Equals(FVector(0,0,1),.00001);
			UStaticMeshComponent* Board = nullptr;
			UTextRenderComponent* Lettering = nullptr;
			int32 Boards = 0, Labels = 0;
			TInlineComponentArray<UPrimitiveComponent*> Parts(W);
			for (auto* P : Parts)
			{
				if (!IsValid(P) || !P->IsRegistered()) continue;
				if (W->UsableAt(P)==TEXT("ff:town:radio")) { ++Boards; Board=Cast<UStaticMeshComponent>(P); }
				if (auto* T=Cast<UTextRenderComponent>(P); T && T->Text.ToString()==TEXT("1420 AM\nTIPS & REQUESTS"))
				{ ++Labels; Lettering=T; }
			}
			const auto Drawn = [W](UPrimitiveComponent* P)
			{
				return IsValid(P) && P->GetOwner()==W && !W->IsHidden() && P->IsVisible() && !P->bHiddenInGame && P->bRenderInMainPass;
			};
			const bool Solid = Boards==1 && Drawn(Board) && Board->GetStaticMesh() && Board->GetMaterial(0)
				&& Board->GetComponentTransform().Equals(FTransform(FQuat::Identity,Center,FVector(.95,.03,.75)),.002)
				&& Board->GetCollisionEnabled()==ECollisionEnabled::QueryOnly;
			const bool Words = Labels==1 && Drawn(Lettering) && Lettering->GetComponentLocation().Equals(Center+FVector(0,2,20),.002)
				&& Lettering->GetForwardVector().Equals(FVector(0,1,0),.00001) && Lettering->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
			auto Edge = [&](double Offset, bool Expected)
			{
				// Parallel rays at the midpoints of the gained and vacated 5 cm strips.
				const FVector From=Center+FVector(Offset,82,0), To=Center+FVector(Offset,-5,0);
				const FCollisionQueryParams Q(SCENE_QUERY_STAT(S47RadioBoard955),true);
				FHitResult Use, Sight, Direct;
				auto* World=W->GetWorld();
				if (!World || !IsValid(M->Inter) || !Board) return false;
				const bool Hit=World->LineTraceSingleByChannel(Use,From,To,ECC_GameTraceChannel1,Q);
				const bool View=World->LineTraceSingleByChannel(Sight,From,To,ECC_Visibility,Q);
				const bool OnBoard=Board->LineTraceComponent(Direct,From,To,Q);
				const FString Pick=M->Inter->Pick(From,To-From);
				UE_LOG(LogS47TownUse,Display,TEXT("ED955 edge=%.1f use=%s sight=%s direct=%d pick=%s"), Offset,
					*GetNameSafe(Use.GetComponent()),*GetNameSafe(Sight.GetComponent()),int32(OnBoard),*Pick);
				if (!Expected) return !Hit && !OnBoard && Sight.GetComponent()!=Board && Pick!=TEXT("ff:town:radio");
				return Hit && View && OnBoard && Use.GetComponent()==Board && Sight.GetComponent()==Board
					&& Pick==TEXT("ff:town:radio") && FMath::Abs(Use.Distance-80.5)<.1;
			};
			const bool Gained=Edge(45.,true), Vacated=Edge(-50.,false);
			if (Bound && Solid && Words && Gained && Vacated)
			{
				UE_LOG(LogS47TownUse,Display,TEXT("ED955 PASS X=365 board=1 words=1 gained=1 vacated=1"));
			}
			else
			{
				UE_LOG(LogS47TownUse,Error,TEXT("ED955 FAIL bound=%d board=%d words=%d gained=%d vacated=%d"),
					int32(Bound),int32(Solid),int32(Words),int32(Gained),int32(Vacated));
			}
		}
	}
#endif
	WitnessIn -= Dt;
	if (WitnessIn <= 0) { WitnessIn = 2; StepWitness(); }
	StepThings();
}

void FS47TownUse::StepWitness()
{
	FS47FreeformSession& F = *M->Freeform;
	if (!F.EventPlaces) return;
	const int32 Now = Night();
	// Near enough to have seen it go on: lights from a long way off, anything else from close by.
	for (const FS47EventPlace& P : F.EventPlaces->All())
	{
		if (F.EventPlaces->LastNight(P.Id) != Now || P.Id == TEXT("motel")) continue;
		const FString Key = FString::Printf(TEXT("%s:%d"), *P.Id, Now);
		if (Witnessed.Contains(Key)) continue;
		const double Away = F.EventPlaces->DistanceFromPlayer(P);
		const double Reach = FS47Townsfolk::Talk(F.EventPlaces->LastKind(P.Id)) == TEXT("lights") ? 1500 : 300;
		if (Away < 0 || Away > Reach) continue;
		Witnessed.Add(Key);
		UE_LOG(LogS47TownUse, Display, TEXT("S47: town: the player was near %s on night %d (%.0f m): something to tell Earl"), *P.Id, Now, Away);
	}
	// Old nights go: nothing older than four nights is offered anyway.
	for (auto It = Witnessed.CreateIterator(); It; ++It) { FString Id, N; if (!It->Split(TEXT(":"), &Id, &N, ESearchCase::CaseSensitive, ESearchDir::FromEnd) || FCString::Atoi(*N) < Now - 4) It.RemoveCurrent(); }
}

void FS47TownUse::StepThings()
{
	FS47FreeformSession& F = *M->Freeform;
	const FString Here = M->Web ? M->Web->Area() : FString();
	const bool bLand = Here == TEXT("road") || Here == TEXT("diner");
	// The lures nearest the player: the block or sack where it was set out; by morning, licked down or gone and tracks right up to it,
	// or untouched with the tracks stopping short all round (shy: ReadLure). Read or not, what the morning made of it is shown.
	FVector2D Me; const bool bMe = F.EventPlaces && F.EventPlaces->PlayerRoad(Me);
	TArray<const FLure*> Near;
	if (bMe && bLand && F.Places)
		for (const FLure& L : Lures) { double X = 0, Z = 0; if (F.Places->Spot(L.Place, X, Z) && FVector2D::Distance(Me, FVector2D(X, Z)) < 400) Near.Add(&L); }
	Near.Sort([&](const FLure& A, const FLure& B) { double Ax = 0, Az = 0, Bx = 0, Bz = 0; F.Places->Spot(A.Place, Ax, Az); F.Places->Spot(B.Place, Bx, Bz); return FVector2D::Distance(Me, FVector2D(Ax, Az)) < FVector2D::Distance(Me, FVector2D(Bx, Bz)); });
	for (int32 I = 0; I < LureParts.Num(); ++I)
	{
		UStaticMeshComponent* C = LureParts[I].Get();
		if (!C) continue;
		const int32 Which = I / (TracksPerLure + LureBits), Part = I % (TracksPerLure + LureBits);
		const FLure* L = Near.IsValidIndex(Which) ? Near[Which] : nullptr;
		double X = 0, Z = 0;
		if (!L || !F.Places->Spot(L->Place, X, Z)) { C->SetHiddenInGame(true); continue; }
		const bool bSalt = L->Kind == TEXT("salt"), bMorning = Night() > L->Night;
		bool bShy = false;
		if (bMorning)
		{
			TArray<TPair<FVector2D, int32>> Used;
			if (F.EventPlaces) for (const FS47EventPlace& P : F.EventPlaces->All()) if (const int32 Last = F.EventPlaces->LastNight(P.Id)) Used.Emplace(FVector2D(P.X, P.Z), Last);
			bShy = Shy(FVector2D(X, Z), L->Night, Used);
		}
		// A little off the place's own point, toward the open side, where it was set out.
		const double Lx = X + 5, Lz = Z + 4;
		// A grey-white salt block, twenty-five centimetres, licked down with a hollow in its top by morning; or a jute sack of cubes,
		// torn flat by morning. Neither when the night was shy: then they stand as they were left.
		const bool bTaken = bMorning && !bShy;
		if (Part < LureBits)
		{
			const bool bThis = Part == 2 ? !bSalt : bSalt && (Part == 0 || bTaken);
			C->SetHiddenInGame(!bThis);
			if (!bThis) continue;
			const double Floor = S47FarmWorld::FloorRoad(Lx, Lz);
			const FVector Size = Part == 0 ? FVector(.25, bTaken ? .17 : .25, .25) : Part == 1 ? FVector(.13, .012, .11) : FVector(.55, bTaken ? .11 : .3, .36);
			const double Up = Part == 1 ? .17 : Size.Y * .5;
			C->SetWorldLocation(S47Three::ToUE(FVector(8000 + Lx, Floor + Up, Lz)));
			C->SetWorldScale3D(FVector(Size.X, Size.Z, Size.Y));
			continue;
		}
		// Hoof prints: none the evening it was set out; by morning right up to it, or stopping short of it all round.
		C->SetHiddenInGame(!bMorning);
		if (!bMorning) continue;
		const int32 T = Part - LureBits;
		const double A = (T / 2) * (2 * UE_DOUBLE_PI / 3) + .4, R = bShy ? 6.2 + (T % 2) * 1.6 : .7 + (T % 2) * .9;
		const double Tx = Lx + FMath::Cos(A) * R, Tz = Lz + FMath::Sin(A) * R;
		C->SetWorldLocation(S47Three::ToUE(FVector(8000 + Tx, S47FarmWorld::FloorRoad(Tx, Tz) + .01, Tz)));
		C->SetWorldScale3D(FVector(.24, .19, .015));
	}
	// The rubber spaceman on the truck's dash, by the compass, bobbing on its suction cup as the truck goes.
	FS47Truck* T = M->World ? M->World->TruckHere() : nullptr;
	const bool bMan = T && T->IsValid() && Seen(TEXT("spaceman")) && M->Player && (M->World->bDriving || FVector2D::Distance(FVector2D(M->Player->Pos.X, M->Player->Pos.Z), FVector2D(T->Position.X, T->Position.Z)) < 30);
	for (int32 I = 0; I < Spaceman.Num(); ++I)
	{
		UStaticMeshComponent* C = Spaceman[I].Get();
		if (!C) continue;
		C->SetHiddenInGame(!bMan);
		if (!bMan) continue;
		const FVector Foot = T->WorldToLocal(T->CompassAt()) + FVector(.42, .0, .0);
		const double Bob = M->World->bDriving ? FMath::Sin(M->T * 9.) * .012 : 0;
		const FVector L = I == 0 ? Foot + FVector(0, .04, 0) : Foot + FVector(Bob, .1, 0);
		C->SetWorldLocation(S47Three::ToUE(T->LocalToWorld(L)));
	}
	// The player's picture in his window, once he has bought one worth putting there.
	for (const auto& P : PrintParts) if (auto* C = P.Get()) C->SetHiddenInGame(!Seen(TEXT("sold_odd")));
	if (auto* W = PrintWords.Get()) W->SetHiddenInGame(!Seen(TEXT("sold_odd")));
}

S47J::FObj FS47TownUse::Save() const
{
	auto O = S47J::New();
	if (!Flags.IsEmpty()) { TArray<FString> A = Flags.Array(); A.Sort(); S47J::Set(O, TEXT("seen"), A); }
	if (!SoldPrints.IsEmpty()) { TArray<FString> A = SoldPrints.Array(); A.Sort(); S47J::Set(O, TEXT("sold"), A); }
	if (!Witnessed.IsEmpty()) { TArray<FString> A = Witnessed.Array(); A.Sort(); S47J::Set(O, TEXT("witnessed"), A); }
	if (bMap) S47J::Set(O, TEXT("map"), true);
	if (TourDay) S47J::Set(O, TEXT("tourDay"), TourDay);
	if (SoldDay) { S47J::Set(O, TEXT("soldDay"), SoldDay); S47J::Set(O, TEXT("soldToday"), SoldToday); }
	if (Postcards) S47J::Set(O, TEXT("postcards"), Postcards);
	if (!Lures.IsEmpty())
	{
		TArray<TSharedPtr<FJsonValue>> List;
		for (const FLure& L : Lures)
		{
			auto X = S47J::New(); S47J::Set(X, TEXT("place"), L.Place); S47J::Set(X, TEXT("kind"), L.Kind); S47J::Set(X, TEXT("night"), L.Night);
			if (L.bRead) { S47J::Set(X, TEXT("read"), true); S47J::Set(X, TEXT("said"), L.Said); }
			List.Add(MakeShared<FJsonValueObject>(X));
		}
		O->SetArrayField(TEXT("lures"), List);
	}
	return O;
}

// ---------- the counters in the world ----------

FVector FS47TownUse::CounterPoint(const FString& Counter) const
{
	// Three-space, the road's land (x + 8000). The lobby's cork board on its east end wall, across from the door (Config/Props/
	// radio_station.json, turned as the door shows: world x = 8025 - local z, world z = 2036 + local x. The lobby runs from the door at
	// x 8020 east to 8027.32, between z 2030.3 and the studio glass at 2032.94; floor 4.497); a
	// stand on the Feed & Seed's floor by the loading door, clear of its crates (CalicheAccess Feed: counter x 7981.6 to 7982.33, z
	// 2195.4 to 2200.1); a card standing on the souvenir shop's own cash counter (Tools/calichestreet/souvenir/build_souvenir.py:
	// CashCounterTop at Blender 1.80, -2.72, top 1.20 m; world x = 8025 + Blender y, z = 2064 + Blender x).
	// TOWN-REMODEL-20261118: in a rebuilt building the board hangs where its contract has it (1420 AM: what the radio_board use spot
	// looks at, on the reception's wall; the Feed & Seed: the price_board anchor by its counter).
	{
		FVector At, Face;
		if (Counter == S47TownUseLocal::Radio && S47TownRemodel::Point(TEXT("radio"), TEXT("radio_board"), At, &Face)) return Face;
		if (Counter == S47TownUseLocal::Feed && S47TownRemodel::Anchor(TEXT("feed"), TEXT("price_board"), At, Face)) return At;
	}
	if (Counter == S47TownUseLocal::Radio) return FVector(8027.30, 4.497 + 1.55, 2031.6);
	if (Counter == S47TownUseLocal::Feed)
	{
		const double F = S47CalicheAccess::FloorAt(7983.9, 2198.6);
		return FVector(7983.9, (FMath::IsFinite(F) ? F : 11.3256) + 1.38, 2198.6);
	}
	FVector ShopMove;
	S47CalicheAccess::SouvenirOffset(M ? M->Web.Get() : nullptr, ShopMove);
	const double F = S47CalicheAccess::FloorAt(8021.6, 2065.2 + ShopMove.Z);
	return FVector(8022.2, (FMath::IsFinite(F) ? F : 4.9528) + 1.2, 2064.5) + ShopMove;
}

// The way a counter's board faces (three-space x, z): the old lobby's cork board west toward the door, the Feed & Seed's east; in a
// rebuilt building (TOWN-REMODEL-20261118) out from the wall it hangs on, square to the building.
static FVector2D S47TownUseBoardFacing(const FString& Counter)
{
	FVector At, Face;
	FVector2D N = Counter == S47TownUseLocal::Radio ? FVector2D(-1, 0) : FVector2D(1, 0);
	if (Counter == S47TownUseLocal::Radio && S47TownRemodel::Point(TEXT("radio"), TEXT("radio_board"), At, &Face)) N = FVector2D(At.X - Face.X, At.Z - Face.Z);
	else if (Counter == S47TownUseLocal::Feed && S47TownRemodel::Anchor(TEXT("feed"), TEXT("price_board"), At, Face)) N = FVector2D(Face.X, Face.Z);
	return FMath::Abs(N.Y) > FMath::Abs(N.X) ? FVector2D(0, N.Y < 0 ? -1 : 1) : FVector2D(N.X < 0 ? -1 : 1, 0);
}

bool FS47TownUse::Build()
{
	using namespace S47TownUseLocal;
	if (bBuilt) return true;
	if (!M || !IsValid(M->Web.Get()) || !IsValid(M->Inter)) return false;
	AS47Web* W = M->Web.Get();
	// TOWN-REMODEL-20261118: after S47CalicheAccess::Init of this world, whichever runs first: the boards hang where a rebuilt
	// building's contract has them, and that is known only then. (A world whose town layer never starts: built anyway, after a while.)
	if (!S47TownRemodel::InitDone(W) && ++RemodelWaits < 600) return false;
	RemodelWaits = 0;
	const int32 Root = W->Handle(TEXT("world.legs.road.area.group"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
	if (Root < 0 || !Cube || !Lit) return false;
	const TWeakPtr<uint8> Guard = Alive;
	const auto Mat = [W, Lit](uint32 Hex) { UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Lit, W); D->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Hex)); D->SetScalarParameterValue(TEXT("Roughness"), .85f); D->SetScalarParameterValue(TEXT("NativeLighting"), 1); return D; };
	// A box at a three-space middle and size (x, up, z); usable for Counter when it is not empty (the first such part is what the
	// interactable names).
	TMap<FString, int32> FirstNode;
	const auto Part = [&](const FString& Name, const FVector& At, const FVector& Size, uint32 Hex, const FString& Counter) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *Name);
		C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent()); C->SetStaticMesh(Cube); C->SetMaterial(0, Mat(Hex)); C->SetCastShadow(true);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
		C->RegisterComponent();
		C->SetWorldLocation(S47Three::ToUE(At)); C->SetWorldScale3D(FVector(Size.X, Size.Z, Size.Y));
		const int32 Node = W->AdoptNode(C, Root, Name);
		if (!Counter.IsEmpty() && Node >= 0) { W->MarkUsable(Node, UseId(Counter)); if (!FirstNode.Contains(Counter)) FirstNode.Add(Counter, Node); }
		Props.Add(C);
		return C;
	};
	const auto Words = [&](const FString& Name, const FString& Text, const FVector& At, double FacingYaw, double Size, const FColor& Ink)
	{
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(W, *Name);
		T->SetMobility(EComponentMobility::Movable); T->SetupAttachment(W->GetRootComponent());
		T->SetText(FText::FromString(Text)); T->SetWorldSize(float(Size * 100.0)); T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetTextRenderColor(Ink); T->SetCollisionEnabled(ECollisionEnabled::NoCollision); T->SetCastShadow(false); T->RegisterComponent();
		T->SetWorldLocationAndRotation(S47Three::ToUE(At), FRotator(0, FacingYaw, 0));
		W->AdoptNode(T, Root, Name);
		Props.Add(T);
	};
	const FColor Ink(30, 28, 26), Chalk(232, 228, 210);
	// 1420 AM: a cork board on the lobby's east end wall, facing the door (west: Unreal yaw 180).
	{
		const FVector At = CounterPoint(Radio);
		const FVector2D N = S47TownUseBoardFacing(Radio);
		Part(TEXT("S47TownRadioBoard"), At, N.X != 0 ? FVector(.03, .75, .95) : FVector(.95, .75, .03), 0x9a7a52, Radio);
		Words(TEXT("S47TownRadioWords"), TEXT("1420 AM\nTIPS & REQUESTS"), At + FVector(N.X * .02, .2, N.Y * .02), FMath::RadiansToDegrees(FMath::Atan2(N.Y, N.X)), .085, Ink);
	}
	// Feed & Seed: a post and a board on the floor between the counter and the front wall, readable from the door and the counter.
	{
		const FVector Board = CounterPoint(Feed);
		Part(TEXT("S47TownFeedPost"), FVector(Board.X, Board.Y - .69, Board.Z), FVector(.06, 1.38, .06), 0x4a3b2c, Feed);
		const FVector2D N = S47TownUseBoardFacing(Feed);
		const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(N.Y, N.X));
		Part(TEXT("S47TownFeedBoard"), Board, N.X != 0 ? FVector(.03, .45, .62) : FVector(.62, .45, .03), 0x2b2a27, Feed);
		Words(TEXT("S47TownFeedWordsE"), TEXT("FEED & SEED\nHARDWARE COUNTER"), Board + FVector(N.X * .02, 0, N.Y * .02), Yaw, .068, Chalk);
		Words(TEXT("S47TownFeedWordsW"), TEXT("FEED & SEED\nHARDWARE COUNTER"), Board + FVector(-N.X * .02, 0, -N.Y * .02), Yaw + 180, .068, Chalk);
	}
	const bool bShopHere = !S47CalicheAccess::SouvenirRejected(W);
	// Souvenirs: a card standing on the shop's own cash counter, toward the door and the window (west: Unreal yaw 180).
	if (bShopHere)
	{
		const FVector Top = CounterPoint(Souvenir);
		Part(TEXT("S47TownSouvenirSign"), FVector(Top.X, Top.Y + .19, Top.Z), FVector(.03, .36, .6), 0x2b2a27, Souvenir);
		Words(TEXT("S47TownSouvenirWords"), TEXT("TOURS - FILM\nWE BUY PHOTOS"), FVector(Top.X - .02, Top.Y + .19, Top.Z), 180, .055, Chalk);
	}
	// N1110 (Caliche history, approved by Tom 10 November): two boards on the east shoulder of the highway, readable from the road, each
	// a post and a board with its heading on both faces; the whole text is read at the board. The marker by the Mesa Diner, the turnout
	// south of town for the Lights Lookout. Placed on the road's own ground (S47RoadTerrain), as the places on the land are.
	struct FRoadside { const TCHAR* Key; const TCHAR* Face; const TCHAR* Label; const TCHAR* Text; double RoadZ; uint32 Hex; };
	static const FRoadside Boards[] = {
		{ TEXT("marker"), TEXT("OFFICIAL SCENIC\nHISTORIC MARKER\nCALICHE"), TEXT("Historic marker"),
		  TEXT("OFFICIAL SCENIC HISTORIC MARKER / CALICHE. Spanish herders wintered sheep on this plain before 1800 and called it el Llano del Salado. Silver brought a camp of 1,800 to the west hills in 1887; the price of silver sent them away by 1894. The town took its name from the hard white crust beneath it. Ranching, the highway and the observatory to the north have kept it here since."), 1985., 0x4b3d2e },
		{ TEXT("lookout"), TEXT("LIGHTS LOOKOUT\nplease do not signal"), TEXT("Lights Lookout"),
		  TEXT("LIGHTS LOOKOUT, on a painted board, and under it, smaller: PLEASE DO NOT SIGNAL. Somebody has added a bench, facing the playa."), 2420., 0x6a5a45 },
	};
	{
		const FVector Road = S47Legs::ORIGINS(TEXT("road"));
		for (const FRoadside& B : Boards)
		{
			const double LocalX = 16.6;
			const double Ground = Road.Y + S47RoadTerrain::SurfaceY(LocalX, B.RoadZ);
			const FVector Foot(Road.X + LocalX, Ground, Road.Z + B.RoadZ);
			const FString Name(B.Key);
			Part(TEXT("S47RoadPost_") + Name, Foot + FVector(0, .8, 0), FVector(.12, 1.6, .12), 0x4a3b2c, Name);
			Part(TEXT("S47RoadBoard_") + Name, Foot + FVector(0, 1.7, 0), FVector(.05, .9, 1.5), B.Hex, Name);
			Words(TEXT("S47RoadWordsW_") + Name, B.Face, Foot + FVector(-.04, 1.7, 0), 180, .075, Chalk);
			Words(TEXT("S47RoadWordsE_") + Name, B.Face, Foot + FVector(.04, 1.7, 0), 0, .075, Chalk);
		}
	}
	const auto Label = [this, Guard](const FString& Counter) -> FString
	{
		if (!Guard.IsValid() || !bLive || !M || !M->IsFreeform()) return FString();
		const bool bOpen = OpenAt(Counter, Hour());
		const FString Name = Counter == S47TownUseLocal::Radio ? TEXT("1420 AM / tips and requests") : Counter == S47TownUseLocal::Feed ? TEXT("Feed & Seed / the hardware counter") : TEXT("Souvenirs / the counter");
		// TOWN-USE-20261123 (s47.townuse.Felt): a call-back about a tip of yours waits on Earl's spike
		const bool bNote = bOpen && Counter == S47TownUseLocal::Radio && S47TownUseLocal::Felt() && M->Freeform && M->Freeform->Tips && M->Freeform->Tips->NotesWaiting();
		// (and after closing, while the souvenir man is still out front: knock)
		static const FString Man(TEXT("souvenir_man"));
		const bool bOutFront = !bOpen && Counter == S47TownUseLocal::Souvenir && S47TownUseLocal::WhoIsIn() && !(M->Freeform && M->Freeform->Townsfolk && M->Freeform->Townsfolk->Away(Man))
			&& S47TownDay::SpotNow(Man) == TEXT("souv.evening");
		return bOpen ? (bNote ? Name + TEXT(" / a note for you on the spike") : Name) : bOutFront ? Name + TEXT(" (closed: he is out front, knock)") : Name + TEXT(" (closed)");
	};
	for (const FString& Counter : { FString(Radio), FString(Feed), FString(Souvenir) })
	{
		if (!bShopHere && Counter == Souvenir) continue;
		FS47Interactable I; I.Id = UseId(Counter); I.Range = 2.8;
		if (const int32* Node = FirstNode.Find(Counter)) I.Object = W->ObjAt(*Node);
		I.Label = [Label, Counter] { return Label(Counter); };
		I.Use = [this, Guard, Counter] { if (!Guard.IsValid() || !bLive) return; if (Counter == S47TownUseLocal::Radio) OpenRadio(false); else if (Counter == S47TownUseLocal::Feed) OpenFeed(); else OpenSouvenir(); };
		I.Examine = [Counter]
		{
			return Counter == S47TownUseLocal::Radio ? FString(TEXT("A cork board: lost dogs, a hay baler, the church supper. A slot marked TIPS & REQUESTS."))
				: Counter == S47TownUseLocal::Feed ? FString(TEXT("A price board in chalk: sample jars, plaster, flagging, gloves, salt, range cubes, wire, a few things for a truck."))
				: FString(TEXT("A card on the counter, in chalk: TOURS - FILM. WE BUY PHOTOS. The same hand as the sign outside."));
		};
		M->Inter->Add(I);
	}
	for (const FRoadside& B : Boards)
	{
		const FString Name(B.Key);
		FS47Interactable I; I.Id = UseId(Name); I.Range = 5.5;
		if (const int32* Node = FirstNode.Find(Name)) I.Object = W->ObjAt(*Node);
		I.Label = [Guard, this, Title = FString(B.Label)] { return Guard.IsValid() && bLive && M && M->IsFreeform() ? Title : FString(); };
		I.Use = [this, Guard, Text = FString(B.Text)] { if (Guard.IsValid() && bLive && M && M->UI) M->UI->Toast(Text, 16.f); };
		I.ExamineRange = 12.;
		I.Examine = [Guard, Text = FString(B.Text)] { return Guard.IsValid() ? Text : FString(); };
		M->Inter->Add(I);
	}
	// What the town's wares put out into the world: drawn only when they are there (StepThings).
	{
		UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		const auto Bit = [&](const FString& Name, UStaticMesh* Mesh, uint32 Hex, int32 Under, TArray<TWeakObjectPtr<UStaticMeshComponent>>& Into) -> UStaticMeshComponent*
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *Name);
			C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent()); C->SetStaticMesh(Mesh ? Mesh : Cube); C->SetMaterial(0, Mat(Hex));
			C->SetCastShadow(false); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->RegisterComponent(); C->SetHiddenInGame(true);
			if (Under >= 0) W->AdoptNode(C, Under, Name);
			Into.Add(C);
			return C;
		};
		for (int32 L = 0; L < LuresDrawn; ++L)
		{
			Bit(FString::Printf(TEXT("S47TownLure%d"), L), Cube, 0xd6d3cb, Root, LureParts);
			Bit(FString::Printf(TEXT("S47TownLureHollow%d"), L), Cube, 0xa9a397, Root, LureParts);
			Bit(FString::Printf(TEXT("S47TownLureSack%d"), L), Cube, 0x9b7a50, Root, LureParts);
			for (int32 K = 0; K < TracksPerLure; ++K) Bit(FString::Printf(TEXT("S47TownLureTrack%d_%d"), L, K), Cyl, 0x3a2c1f, Root, LureParts);
		}
		// Not on any one area's root: the truck is in every area.
		Bit(TEXT("S47TownSpacemanBody"), Cyl, 0x8d918b, -1, Spaceman)->SetWorldScale3D(FVector(.035, .035, .07));
		Bit(TEXT("S47TownSpacemanHead"), Ball, 0x8d918b, -1, Spaceman)->SetWorldScale3D(FVector(.05, .045, .055));
		if (bShopHere)
		{
			// The souvenir shop's window, inside the glass on the right as one looks in from the street (build_souvenir.py: window x -2.8
			// to -.6, world z = 2064 + Blender x; the glass at world x 8020.24, the room from 8020.63): framed, black, three lights in it.
			FVector ShopMove;
			S47CalicheAccess::SouvenirOffset(W, ShopMove);
			const double Fl = S47CalicheAccess::FloorAt(8021.6, 2065.2 + ShopMove.Z);
			const double Floor = FMath::IsFinite(Fl) ? Fl : 4.9528;
			const auto Pane = [&](const FString& Name, const FVector& At, const FVector& Size, uint32 Hex)
			{
				UStaticMeshComponent* C = Bit(Name, Cube, Hex, Root, PrintParts);
				C->SetWorldLocation(S47Three::ToUE(At + ShopMove)); C->SetWorldScale3D(FVector(Size.X, Size.Z, Size.Y));
			};
			Pane(TEXT("S47TownPrintFrame"), FVector(8020.74, Floor + 1.75, 2062.95), FVector(.02, .30, .38), 0x3b2a1c);
			Pane(TEXT("S47TownPrintPhoto"), FVector(8020.725, Floor + 1.75, 2062.95), FVector(.012, .24, .32), 0x09090b);
			Pane(TEXT("S47TownPrintLight0"), FVector(8020.716, Floor + 1.80, 2062.87), FVector(.006, .026, .026), 0xf2efe4);
			Pane(TEXT("S47TownPrintLight1"), FVector(8020.716, Floor + 1.82, 2062.95), FVector(.006, .03, .03), 0xf2efe4);
			Pane(TEXT("S47TownPrintLight2"), FVector(8020.716, Floor + 1.78, 2063.04), FVector(.006, .022, .022), 0xf2efe4);
			Pane(TEXT("S47TownPrintCard"), FVector(8020.73, Floor + 1.555, 2062.95), FVector(.01, .07, .34), 0xe9e2cc);
			UTextRenderComponent* T = NewObject<UTextRenderComponent>(W, TEXT("S47TownPrintWords"));
			T->SetMobility(EComponentMobility::Movable); T->SetupAttachment(W->GetRootComponent());
			T->SetText(FText::FromString(TEXT("LIGHTS OVER THE FLATS\nTAKEN BY A SARO EMPLOYEE"))); T->SetWorldSize(1.9f); T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
			T->SetTextRenderColor(Ink); T->SetCollisionEnabled(ECollisionEnabled::NoCollision); T->SetCastShadow(false); T->RegisterComponent(); T->SetHiddenInGame(true);
			T->SetWorldLocationAndRotation(S47Three::ToUE(FVector(8020.72, Floor + 1.555, 2062.95) + ShopMove), FRotator(0, 180, 0));
			W->AdoptNode(T, Root, T->GetName());
			PrintWords = T;
		}
	}
	bBuilt = true;
	UE_LOG(LogS47TownUse, Display, TEXT("S47: town counters ready: 1420 AM lobby board, Feed & Seed stand%s (%d parts)"), bShopHere ? TEXT(", souvenir counter") : TEXT(""), Props.Num());
	return true;
}

void FS47TownUse::SetPropsShown(bool bShow)
{
	for (const TWeakObjectPtr<UPrimitiveComponent>& P : Props)
		if (UPrimitiveComponent* C = P.Get())
		{
			C->SetHiddenInGame(!bShow);
			if (!C->IsA<UTextRenderComponent>()) C->SetCollisionEnabled(bShow ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		}
	// The things out in the world are drawn by StepThings while Freeform runs; out of it, none of them.
	if (!bShow)
	{
		for (const auto* Set : { &LureParts, &Spaceman, &PrintParts }) for (const auto& P : *Set) if (auto* C = P.Get()) C->SetHiddenInGame(true);
		if (auto* T = PrintWords.Get()) T->SetHiddenInGame(true);
	}
	if (AS47Web* W = Scene.Get()) for (FS47Rect& R : W->CollidersMutable(TEXT("road"))) if (R.Id.StartsWith(TEXT("townuse:"))) R.bEnabled = bShow;
}

// ---------- the basket ----------

void FS47TownUse::BasketRows(const FString& Counter, const TArray<FWare>& Wares, TArray<TSharedRef<SWidget>>& Rows, TFunction<void()> Reopen)
{
	if (BasketAt != Counter) { Basket.Reset(); BasketAt = Counter; }
	int32 Total = 0, Items = 0;
	// PARTS-AT-HAND-20261124 (s47.loop.PartsAtHand): parts and the small things used by hand go in the pouch; only the rest is a parcel
	const bool bSplit = S47PartsAtHand::On();
	for (const auto& Pair : Basket) if (!S47PartsAtHand::CounterToPouch(Pair.Key)) Items += Pair.Value;
	// M7 (Tom, 9 November): a parcel is what the truck's rack takes (FS47Outfit: eight items, twenty with the bed rack)
	const int32 Room = M->Freeform->Field ? M->Freeform->Field->ParcelRoom() : FS47Outfit::StockLoad;
	bool bHeldBack = false;
	for (const FWare& Ware : Wares)
	{
		const FString Id = Ware.Id;
		// GEAR-EDGE-20261124 (s47.loop.KitFromWeek2): the trail camera and its film, plaster, jars and flagging from day 8
		if (S47GearEdge::HeldBack(Id, M->Freeform->Day())) { bHeldBack = true; Basket.Remove(Id); continue; }
		const int32 Count = Basket.FindRef(Id), Have = M->Freeform->InventoryCount(Id), Units = FS47FreeformWorld::SupplyUnits(Id);
		// TRAIL-CAM-20261114: one trail camera owned at a time
		const int32 Most = Id == TEXT("trail_camera") ? FS47TrailCamera::MostOwned : 99;
		Total += Count * Ware.Price;
		// TOWN-SHOPS-20261114: a carton of jars is six jars in the stock, a bag of plaster two casts
		const FString HaveWords = Id == TEXT("jar") ? FString::Printf(TEXT("At SARO: %d empty jars."), Have) : Id == TEXT("plaster") ? FString::Printf(TEXT("At SARO: plaster for %d casts."), Have) : Id == TEXT("bags") ? FString::Printf(TEXT("At SARO: %d bags."), Have) : FString::Printf(TEXT("At SARO: %d."), Have);
		Rows.Add(S47Kit::Two(
			S47Kit::Col({ S47Kit::Text(FString::Printf(TEXT("%s / $%d"), *FS47FreeformWorld::SupplyTitle(Id), Ware.Price)), S47Kit::Small(FString::Printf(TEXT("%s %s"), Ware.For, *HaveWords)) }, 2.f),
			S47Kit::Row({ S47Kit::Button(TEXT("-"), [this, Id, Reopen] { if (int32* N = Basket.Find(Id)) { if (--*N <= 0) Basket.Remove(Id); } Reopen(); }, false, Count > 0),
				S47Kit::Text(FString::Printf(TEXT("  %d  "), Count)),
				S47Kit::Button(TEXT("+"), [this, Id, Reopen] { int32& N = Basket.FindOrAdd(Id); N = FMath::Min(N + 1, 9); Reopen(); }, false, Count < 9 && Have + (Count + 1) * Units <= Most && (Items < Room || S47PartsAtHand::CounterToPouch(Id))) }),
			.72f, .28f));
	}
	if (bHeldBack) Rows.Add(S47Kit::Small(FString::Printf(TEXT("Sample jars, plaster, flagging and the trail camera come in on the truck from Socorro: on the shelf from day %d."), S47GearEdge::Week2Day)));
	if (Items >= Room) Rows.Add(S47Kit::Small(FString::Printf(TEXT("That is all the truck's rack takes in one parcel: %d items.%s"), Room, Room < FS47Outfit::RackLoad ? TEXT(" A bed rack (OPS stores list) takes more.") : TEXT(""))));
	const bool bHands = (M->Freeform->Field && M->Freeform->Field->ParcelStage() == 0) || (bSplit && Items == 0); // (PARTS-AT-HAND: no parcel asked)
	if (bSplit) Rows.Add(S47Kit::Small(TEXT("Parts and the small things used by hand go straight in your pouch as you pay; the rest makes one parcel.")));
	if (!bHands) Rows.Add(S47Kit::Small(TEXT("You already have a parcel out. Load it in the truck or unpack it at SARO's receiving table first; one parcel at a time.")));
	Rows.Add(S47Kit::Button(Total > 0 ? FString::Printf(TEXT("Pay $%d and take the parcel / budget $%d"), Total, M->Freeform->Budget()) : FString(TEXT("Nothing in the basket")),
		[this, Counter, Wares] { if (Pay(Counter, Wares) && M && M->UI) M->UI->Close(); }, true, Total > 0 && bHands && M->Freeform->Budget() >= Total));
}

bool FS47TownUse::Pay(const FString& Counter, const TArray<FWare>& Wares)
{
	if (!M || !M->Freeform || !M->Freeform->Field || Basket.IsEmpty()) return false;
	int32 Total = 0;
	for (const auto& Pair : Basket)
	{
		const FWare* Ware = Wares.FindByPredicate([&Pair](const FWare& Wr) { return Pair.Key == Wr.Id; });
		if (!Ware) return false;
		Total += Ware->Price * Pair.Value;
	}
	FS47FreeformWorld& Field = *M->Freeform->Field;
	// PARTS-AT-HAND-20261124 (s47.loop.PartsAtHand): what is used by hand goes in the pouch as it is paid for; the rest is the parcel
	const bool bSplit = S47PartsAtHand::On();
	TMap<FString, int32> ToPouch, Parcel;
	for (const auto& Pair : Basket) (S47PartsAtHand::CounterToPouch(Pair.Key) ? ToPouch : Parcel).Add(Pair.Key, Pair.Value);
	int32 Items = 0;
	for (const auto& Pair : Parcel) Items += Pair.Value;
	if (Items > Field.ParcelRoom()) { if (M->UI) M->UI->Toast(FString::Printf(TEXT("The truck's rack takes %d items in one parcel."), Field.ParcelRoom()), 4); return false; }
	if ((!Parcel.IsEmpty() && Field.ParcelStage() != 0) || (M->World && M->World->bDriving)) { if (M->UI) M->UI->Toast(TEXT("One parcel at a time: load or unpack the one you have first."), 4); return false; }
	for (const auto& Pair : ToPouch) if (Field.InventoryCount(Pair.Key) + Pair.Value * FS47FreeformWorld::SupplyUnits(Pair.Key) > 99) { if (M->UI) M->UI->Toast(TEXT("Your pouch and SARO's stores already hold 99 of that supply, the limit."), 4); return false; }
	if (!M->Freeform->Spend(Total)) { if (M->UI) M->UI->Toast(M->Freeform->FeedbackText(), 4); return false; }
	const FString Where = Counter == S47TownUseLocal::Radio ? TEXT("1420 AM") : Counter == S47TownUseLocal::Feed ? TEXT("the Feed & Seed") : TEXT("the souvenir shop");
	if (!Parcel.IsEmpty() && !Field.TakePostedParcel(Parcel, CounterPoint(Counter), bSplit ? FString::Printf(TEXT("Parcel from %s carried. Load it in the truck, or open it anywhere from parcel handling."), *Where)
		: FString::Printf(TEXT("Parcel from %s carried. Load it in the truck, then unpack it at SARO's GARAGE RECEIVING table into stock."), *Where)))
	{
		// Handed back in cash: a refund is not earnings, and never goes to the requisition (FS47FreeformSession::Refund).
		M->Freeform->Refund(Total);
		if (M->UI) M->UI->Toast(TEXT("The parcel could not be handed over here. Nothing was charged."), 4);
		return false;
	}
	TArray<FString> InPouch;
	for (const auto& Pair : ToPouch) { Field.AddItem(Pair.Key, Pair.Value * FS47FreeformWorld::SupplyUnits(Pair.Key)); InPouch.Add(FString::Printf(TEXT("%d x %s"), Pair.Value, *FS47FreeformWorld::SupplyTitle(Pair.Key))); }
	UE_LOG(LogS47TownUse, Display, TEXT("S47: town: paid $%d at %s for %d kinds of supply (%d into the pouch)"), Total, *Counter, Basket.Num(), ToPouch.Num());
	if (M->UI) M->UI->Toast(!bSplit ? FString::Printf(TEXT("Paid $%d. The parcel is in your hands: load it in the truck and unpack it at SARO."), Total)
		: Parcel.IsEmpty() ? FString::Printf(TEXT("Paid $%d. In your pouch: %s."), Total, *FString::Join(InPouch, TEXT(", ")))
		: InPouch.IsEmpty() ? FString::Printf(TEXT("Paid $%d. The parcel is in your hands: load it in the truck, or open it anywhere."), Total)
		: FString::Printf(TEXT("Paid $%d. In your pouch: %s. The rest is in a parcel in your hands."), Total, *FString::Join(InPouch, TEXT(", "))), 5);
	S47TownUseLocal::Paper(M, TEXT("paper1"), .5f); // TOWN-USE-20261123: the receipt torn out of the book
	Basket.Reset();
	M->RequestAutosave();
	return true;
}

// ---------- 1420 AM ----------

FString FS47TownUse::TipRows(TArray<TSharedRef<SWidget>>& Rows, bool bPhone, bool bTape)
{
	FS47FreeformSession& F = *M->Freeform;
	FS47RadioTips* Tips = F.Tips.Get();
	if (!Tips) return FString();
	const FString Notes = Tips->TakeNotes();
	// Earl's words in double quotes, the caller's in single ones inside them (critics, round 3: no quotes inside quotes of the same kind).
	// (TOWN-USE-20261123: on his machine, what he left for SARO is a second message on the tape)
	if (!Notes.IsEmpty()) Rows.Add(S47Kit::Paper(bTape ? TEXT("Before the tone, a second message, taped for SARO in the same voice: \"") + Notes.Replace(TEXT("\n\n"), TEXT(" And another. ")) + TEXT("\"")
		: bPhone ? TEXT("Before you can get a word in, Earl says: \"") + Notes.Replace(TEXT("\n\n"), TEXT(" And another. ")) + TEXT("\"") : TEXT("A note on the spike with your name on it:\n\n") + Notes + TEXT("\n\nE.")));
	if (!Notes.IsEmpty() && !bPhone) S47TownUseLocal::Paper(M, TEXT("paper0"), .4f);
	Rows.Add(S47Kit::Section(TEXT("A TIP FOR THE AIR"), TEXT("one a day")));
	// What the player can tell of: places found on the land, and places where something went on in the last three nights.
	TArray<TPair<FString, FString>> Can;
	const auto AddPlace = [&Can, Tips](const FString& Id, const FString& Title) { if (!Tips->Gave(Id) && !Can.ContainsByPredicate([&Id](const TPair<FString, FString>& C) { return C.Key == Id; })) Can.Emplace(Id, Title); };
	if (F.Places) for (const FS47Places::FDef& D : FS47Places::Defs()) if (F.Places->Found(D.Id) && FString(D.Id) != TEXT("motel")) AddPlace(D.Id, D.Title);
	// Only what the player could know of: a place they were near on the night something went on there (Witnessed), never the motel.
	if (F.EventPlaces) for (const FS47EventPlace& P : F.EventPlaces->All()) { const int32 Last = F.EventPlaces->LastNight(P.Id); if (Last > 0 && Last >= Night() - 3 && P.Id != TEXT("motel") && Witnessed.Contains(FString::Printf(TEXT("%s:%d"), *P.Id, Last))) AddPlace(P.Id, P.Title); }
	if (!Tips->CanGive()) Rows.Add(S47Kit::Small(TEXT("Earl takes one a day from any one caller. Tomorrow.")));
	else if (Can.IsEmpty()) Rows.Add(S47Kit::Small(TEXT("Nothing to tell him yet: a place you have been out to, or one where you saw something go on in the last few nights.")));
	else
	{
		Rows.Add(S47Kit::Small(FString::Printf(TEXT("He reads it on 1420 in his own time, and the county calls back about it. Listen in the truck (R in the cab). The station pays $%d for a tip it reads, out of the day's $%d of small change."), FS47RadioTips::TipPay, int32(FS47FreeformSession::OddCap))));
		for (int32 I = 0; I < FMath::Min(Can.Num(), 8); ++I)
		{
			const FString Id = Can[I].Key, Title = Can[I].Value;
			Rows.Add(S47Kit::Button(FString::Printf(TEXT("Something going on out by %s"), *Title), [this, Id, Title, bPhone, bTape]
			{
				if (!M || !M->Freeform || !M->Freeform->Tips || !M->Freeform->Tips->Give(Id)) return;
				if (M->UI) { M->UI->Close(); M->UI->Toast(bTape ? TEXT("On Earl's tape, after the tone. He plays the tape back before the show and reads what is on it on 1420.") : bPhone ? TEXT("\"Got it. Tonight, if the phones let me.\" Earl hangs up first.") : TEXT("Into the slot. Earl reads them out at night, on 1420."), 5); }
				S47TownUseLocal::Paper(M, bPhone ? TEXT("click") : TEXT("paper0"), bPhone ? .35f : .45f); // TOWN-USE-20261123: the slot, or the receiver put down
			}));
		}
	}
	for (const FS47RadioTips::FGiven& G : Tips->Given())
	{
		const FString Title = F.EventPlaces ? F.EventPlaces->TitleOf(G.Place) : G.Place;
		const FString State = G.Stage == 0 ? TEXT("waiting for Earl") : G.Stage == 1 ? TEXT("read on the air; nobody has called back yet") : TEXT("called back: ") + G.Back;
		Rows.Add(S47Kit::Small(FString::Printf(TEXT("Day %d, %s: %s"), G.Day, *Title, *State)));
	}
	return Notes;
}

void FS47TownUse::OpenRadio(bool bPhone)
{
	using namespace S47TownUseLocal;
	if (!M || !M->UI || !M->Freeform) return;
	TArray<TSharedRef<SWidget>> Rows;
	if (!bPhone && !OpenAt(Radio, Hour()))
	{
		Rows.Add(S47Kit::Paper(FString::Printf(TEXT("1420 AM. The lobby is locked. A card in the door: LOBBY %s. TIPS AND REQUESTS ANY HOUR ON THE STUDIO LINE."), *HoursOf(Radio).ToUpper())));
		M->UI->Open(S47Kit::Shell(M->UI, TEXT("1420 AM / LOBBY"), S47Kit::Col(Rows), 760));
		return;
	}
	// TOWN-USE-20261123 (s47.townuse.WhoIsIn): who is at 1420 now, by Earl's own day (S47TownDay::EarlIn: in the studio's chair); with
	// no day running, Earl at any hour as before. Away from it the request line is his machine, the lobby's studio dark.
	bool bEarl = true;
	if (WhoIsIn()) { bool bIn = false; if (S47TownDay::EarlIn(bIn)) bEarl = bIn; }
	const bool bTape = bPhone && !bEarl;
	Rows.Add(S47Kit::Paper(bTape ? FString::Printf(TEXT("The request line rings four times and a machine picks up: Earl's own voice, taped, the board humming under it. \"Fourteen-twenty. The Night Line's on at %s. Leave your tip after the tone and I'll read it on the air.\""), S47TownDay::EarlNightLine() ? TEXT("eight") : TEXT("midnight"))
		: bPhone ? FString(TEXT("The request line rings a long time. Then Earl, eating something: \"Fourteen-twenty, you're on. No, you're not. Go ahead.\""))
		: FString(TEXT("1420 AM. A cork board by the studio glass: lost dogs, a hay baler for sale, the church supper. A slot in a box marked TIPS & REQUESTS, and a card: USED RADIO PARTS & BATTERIES, ASK EARL."))));
	if (!bPhone && WhoIsIn())
		Rows.Add(S47Kit::Text(bEarl ? TEXT("Through the studio glass Earl, headphones on, lifts two fingers off the board without looking up. A record is going round.")
			: TEXT("The studio is dark behind the glass, his chair pushed in. The parts shelf is on the honor system: a coffee can on it, PAY HERE. E.")));
	// CHAIN-5B-20261109: on the request line at night, once a night, what a caller told Earl about tonight (FS47Happenings::WordOfTonight).
	// (TOWN-USE-20261123: Earl's own word, so only from Earl: never from the tape)
	if (bPhone && !bTape && M->Freeform->Happenings) { const FString Word = M->Freeform->Happenings->WordOfTonight(TEXT("earl")); if (!Word.IsEmpty()) Rows.Add(S47Kit::Paper(Word)); }
	if (bTape) S47TownUseLocal::Paper(M, TEXT("click"), .3f); // the machine picking up
	TipRows(Rows, bPhone, bTape);
	if (!bPhone)
	{
		Rows.Add(S47Kit::Section(TEXT("USED RADIO PARTS AND BATTERIES")));
		BasketRows(Radio, RadioWares(), Rows, [this] { OpenRadio(false); });
		// SARO-WALLS-20261127 (s47.saro.WallFinds): the night line's card from the lobby's stack, for a wall at SARO
		if (M->Freeform->Decor) M->Freeform->Decor->ShopRows(Radio, Rows, [this] { OpenRadio(false); });
	}
	Rows.Add(S47Kit::Button(bPhone ? TEXT("Hang up") : TEXT("Leave"), [this] { if (M && M->UI) M->UI->Close(); }));
	M->UI->Open(S47Kit::Shell(M->UI, bPhone ? TEXT("1420 AM / REQUEST LINE") : TEXT("1420 AM / LOBBY"), S47Kit::Col(Rows), 860));
}

// ---------- Feed & Seed ----------

void FS47TownUse::OpenFeed()
{
	using namespace S47TownUseLocal;
	if (!M || !M->UI || !M->Freeform) return;
	TArray<TSharedRef<SWidget>> Rows;
	if (!OpenAt(Feed, Hour()))
	{
		Rows.Add(S47Kit::Paper(FString::Printf(TEXT("CALICHE FEED & SEED. Nobody behind the counter. The hours are painted on the door: %s. Under them, in chalk: RING THE BELL IN CALVING."), *HoursOf(Feed).ToUpper())));
		M->UI->Open(S47Kit::Shell(M->UI, TitleOf(Feed), S47Kit::Col(Rows), 760));
		return;
	}
	Rows.Add(S47Kit::Paper(TEXT("CALICHE FEED & SEED, painted over the dock as it always was; the hardware counter came in from the closed store on the Plaza. Range cubes on a pallet, salt blocks stacked like bricks, rolls of wire, canning jars by the case, a pegboard of gloves and flagging, sacks of plaster by the door. The man behind the counter writes every sale in a receipt book with a carpenter's pencil and asks after the weather out your way.")));
	// NPC-DAY-FOLLOW-20261109: Eloy Baca's noon in town (S47TownDay::EloyAt), unless he is gone or it is a Story night.
	if (M->Freeform->Visitors && !M->Freeform->Visitors->BacaGone() && S47TownDay::EloyAt(Hour()) == TEXT("feed"))
	{
		Rows.Add(S47Kit::Text(TEXT("An old man in a pressed shirt at the end of the counter, a sack of range cubes on his shoulder, arguing the price. Eloy Baca, from under the east rim.")));
		const TSharedPtr<FS47Visitors> Visitors = M->Freeform->Visitors;
		Rows.Add(S47Kit::Button(TEXT("Walk out with Eloy Baca"), [Visitors] { if (Visitors) Visitors->OpenBaca(true); }));
	}
	BasketRows(Feed, FeedWares(), Rows, [this] { OpenFeed(); });
	// ROOM-DECOR-20261106-03 (s47.room.Decor): the comet poster by the register, for a frame at SARO
	if (M->Freeform->Decor) M->Freeform->Decor->ShopRows(Feed, Rows, [this] { OpenFeed(); });
	Rows.Add(S47Kit::Small(TEXT("He sells spades, jacks and lug wrenches too. SARO's set rides behind your seat already. A lantern takes the same cells.")));
	Rows.Add(S47Kit::Button(TEXT("Leave"), [this] { if (M && M->UI) M->UI->Close(); }));
	M->UI->Open(S47Kit::Shell(M->UI, TitleOf(Feed), S47Kit::Col(Rows), 900));
}

// ---------- the souvenir shop ----------

bool FS47TownUse::BuyMap()
{
	if (!M || !M->Freeform || bMap) return false;
	if (!M->Freeform->Spend(2)) { if (M->UI) M->UI->Toast(M->Freeform->FeedbackText(), 4); return false; }
	bMap = true;
	// The ones that are out there go on the survey sheet as heard of; the rest are pencilled in from the map as they stand.
	if (M->Freeform->Places) for (const FTourSite& S : SaucerMap()) if (S.Place) M->Freeform->Places->Hear(S.Place);
	Note(TEXT("map"));
	UE_LOG(LogS47TownUse, Display, TEXT("S47: town: saucer map bought, %d sites pencilled in"), SaucerMap().Num());
	return true;
}

bool FS47TownUse::Tour()
{
	if (!M || !M->Freeform || !M->UI) return false;
	FS47FreeformSession& F = *M->Freeform;
	// Nobody to drive it while he is gone (S47Townsfolk).
	if (TourDay == F.Day() || (F.Townsfolk && F.Townsfolk->Away(TEXT("souvenir_man")))) return false;
	if (!F.Spend(5)) { M->UI->Toast(F.FeedbackText(), 4); return false; }
	TourDay = F.Day();
	F.SpendTime(2 * 3600);
	Note(TEXT("tour"));
	// He always knows one more place: somewhere the player has neither found nor heard of, by the game's seed and the day.
	const FString New = F.Places ? F.Places->NextUnknown(F.Day() * 7 + 3) : FString();
	FString Said = S47TownUseLocal::Patter[F.Day() % 3];
	if (!New.IsEmpty())
	{
		F.Places->Hear(New);
		const FString Title = F.EventPlaces ? F.EventPlaces->TitleOf(New) : New;
		Said += FString::Printf(TEXT("\n\nOn the way back, not part of the tour, he says: \"You want my advice, go look at %s. I don't take people there. I don't go there.\" It is on your map now, with a question mark."), *Title);
	}
	else Said += TEXT("\n\nOn the way back he asks what you people at the dishes have found. You tell him about as much as he told you.");
	UE_LOG(LogS47TownUse, Display, TEXT("S47: town: tour taken on day %d, points at %s"), F.Day(), New.IsEmpty() ? TEXT("nothing new") : *New);
	TArray<TSharedRef<SWidget>> Rows;
	Rows.Add(S47Kit::Paper(Said));
	Rows.Add(S47Kit::Button(TEXT("Back to the shop"), [this] { OpenSouvenir(); }, true));
	M->UI->Open(S47Kit::Shell(M->UI, TEXT("SAUCER CRASH 1947 / THE TOUR"), S47Kit::Col(Rows), 820));
	M->RequestAutosave();
	return true;
}

bool FS47TownUse::SellCopy(const FString& PhotoId)
{
	if (!M || !M->Freeform || !M->Night || !M->Night->Album) return false;
	FS47FreeformSession& F = *M->Freeform;
	if (SoldDay != F.Day()) { SoldDay = F.Day(); SoldToday = 0; }
	if (SoldToday >= PrintsADay || SoldPrints.Contains(PhotoId) || (F.Townsfolk && F.Townsfolk->Away(TEXT("souvenir_man")))) return false;
	const FS47AlbumShot* Shot = M->Night->Album->Shots().FindByPredicate([&PhotoId](const FS47AlbumShot& S) { return S.Id == PhotoId; });
	if (!Shot) return false;
	bool bRecord = false;
	if (F.Director) for (const auto& O : F.Director->Observations()) bRecord |= O.PhotoId == PhotoId;
	FString Why;
	const int32 Pay = PrintValue(*Shot, bRecord, Why);
	if (Pay <= 0) return false;
	// He has copies made off it at the drugstore in Socorro: the player keeps the print, the field record keeps its photograph.
	SoldPrints.Add(PhotoId); ++SoldToday;
	// ECON-R3-20261117 (foreløpig): small change, outside the field allowance, at most FS47FreeformSession::OddCap a day with the tips;
	// past it he still takes the copy, for the window, and pays nothing
	const int32 Paid = F.EarnOdd(Pay, TEXT("souvenir copy"));
	if (Shot->bOdd || Shot->HasSeenTarget()) Note(TEXT("sold_odd"));
	UE_LOG(LogS47TownUse, Display, TEXT("S47: town: a copy of print %s sold for $%d (%s)"), *PhotoId, Pay, *Why);
	if (M->UI) M->UI->Toast(Paid >= Pay ? FString::Printf(TEXT("$%d for the right to copy it. You keep your print."), Pay)
		: Paid > 0 ? FString::Printf(TEXT("$%d for it, not $%d: with that, today's $%d of small change is used up. You keep your print."), Paid, Pay, int32(FS47FreeformSession::OddCap))
		: FString::Printf(TEXT("\"It goes in the window anyway, if that's all right.\" Today's $%d of small change is used up: no payment. You keep your print."), int32(FS47FreeformSession::OddCap)), 5);
	M->RequestAutosave();
	return true;
}

void FS47TownUse::SellRows(TArray<TSharedRef<SWidget>>& Rows)
{
	FS47FreeformSession& F = *M->Freeform;
	if (SoldDay != F.Day()) { SoldDay = F.Day(); SoldToday = 0; }
	if (F.Townsfolk && F.Townsfolk->Away(TEXT("souvenir_man")))
	{
		Rows.Add(S47Kit::Section(TEXT("HE BUYS PRINTS")));
		Rows.Add(S47Kit::Small(TEXT("The girl at the register looks at your prints and gives them back. \"He does that. I can't.\"")));
		return;
	}
	Rows.Add(S47Kit::Section(TEXT("HE BUYS PRINTS"), FString::Printf(TEXT("%d of %d today"), SoldToday, PrintsADay)));
	Rows.Add(S47Kit::Small(TEXT("He has copies made off your print in Socorro and sells them as postcards. You keep the print. A dollar for anything, more for the dishes, for night, for what the station looks for, and a good deal more for the strange ones.")));
	const FS47Album* Album = M->Night && M->Night->Album ? M->Night->Album.Get() : nullptr;
	if (!Album) return;
	struct FOffer { FString Id, Caption; int32 Pay = 0; FString Why; };
	TArray<FOffer> Offers;
	for (const FS47AlbumShot& S : Album->Shots())
	{
		if (SoldPrints.Contains(S.Id)) continue;
		bool bRecord = false;
		if (F.Director) for (const auto& O : F.Director->Observations()) bRecord |= O.PhotoId == S.Id;
		FOffer O; O.Id = S.Id; O.Pay = PrintValue(S, bRecord, O.Why);
		if (O.Pay <= 0) continue;
		O.Caption = (S.Place.IsEmpty() ? FString() : S.Place + TEXT(": ")) + S47PhotoGaze::PrintCaption(S);
		Offers.Add(O);
	}
	Offers.Sort([](const FOffer& A, const FOffer& B) { return A.Pay > B.Pay; });
	if (Offers.IsEmpty()) { Rows.Add(S47Kit::Small(TEXT("Nothing developed to show him, or he has copies of all of it."))); return; }
	for (int32 I = 0; I < FMath::Min(6, Offers.Num()); ++I)
	{
		const FOffer O = Offers[I];
		Rows.Add(S47Kit::Two(S47Kit::Small(O.Caption.Left(140) + TEXT(" (") + O.Why + TEXT(")")),
			S47Kit::Button(FString::Printf(TEXT("Sell a copy / $%d"), O.Pay), [this, O] { SellCopy(O.Id); OpenSouvenir(); }, false, SoldToday < PrintsADay), .7f, .3f));
	}
}

void FS47TownUse::OpenSouvenir()
{
	using namespace S47TownUseLocal;
	if (!M || !M->UI || !M->Freeform) return;
	FS47FreeformSession& F = *M->Freeform;
	TArray<TSharedRef<SWidget>> Rows;
	const bool bGone = F.Townsfolk && F.Townsfolk->Away(TEXT("souvenir_man"));
	// TOWN-USE-20261123 (s47.townuse.WhoIsIn): where his own day has him (S47TownDay). After closing, while he is still out front with a
	// smoke (CALICHE-HOMELIFE's souv.evening), the card's OR KNOCK lets you in; later, knocking is heard up the street.
	const FString Spot = WhoIsIn() && !bGone ? S47TownDay::SpotNow(TEXT("souvenir_man")) : FString();
	const bool bAfter = !OpenAt(Souvenir, Hour()) && Spot == TEXT("souv.evening");
	if (!OpenAt(Souvenir, Hour()) && !bAfter)
	{
		Rows.Add(S47Kit::Paper(FString::Printf(TEXT("SAUCER CRASH 1947. CLOSED. The hours on the card in the door: %s. Under them, in pen: OR KNOCK."), *HoursOf(Souvenir).ToUpper())));
		if (Spot.StartsWith(TEXT("sleep.")))
			Rows.Add(S47Kit::Text(TEXT("You knock anyway. Nothing. Whoever wrote OR KNOCK is home in bed.")));
		else if (Spot.StartsWith(TEXT("home.")) && Hour() >= 12)
			Rows.Add(S47Kit::Text(TEXT("You knock anyway. Up the street a porch light comes on at the third house on the east side, and a man in a hat looks out a long while. Then the light goes off again.")));
		else if (Spot.StartsWith(TEXT("home.")))
			Rows.Add(S47Kit::Text(TEXT("You knock anyway. Nobody yet. The clock over the register, through the glass, says it is not ten.")));
		M->UI->Open(S47Kit::Shell(M->UI, TEXT("SAUCER CRASH 1947"), S47Kit::Col(Rows), 760));
		return;
	}
	Rows.Add(S47Kit::Paper(bGone ? TEXT("SAUCER CRASH 1947. Postcards on a wire rack, rubber spacemen in a bin, a hand-drawn map under the glass. His hat is on its hook behind the counter, and he is not under it.")
		: bAfter ? TEXT("SAUCER CRASH 1947. He was out front with a smoke and lets you in himself: \"For the dishes, five minutes.\" He puts the light on behind the counter and keeps his hat on.")
		: Spot == TEXT("souv.stoop") ? TEXT("SAUCER CRASH 1947. Postcards on a wire rack, rubber spacemen in a bin, a hand-drawn map under the glass. The bell over the door goes, and the man from the stoop comes in after you, pinching out his cigarette, in the same hat.")
		: TEXT("SAUCER CRASH 1947. Postcards on a wire rack, rubber spacemen in a bin, a hand-drawn map under the glass. The man from the stoop is behind the counter in the daytime, in the same hat.")));
	// His one thing today, or who minds the register while he is gone (S47Townsfolk).
	if (F.Townsfolk) { const FString Said = F.Townsfolk->CounterLine(TEXT("souvenir_man")); if (!Said.IsEmpty()) Rows.Add(S47Kit::Text(Said)); }
	// ROOM6-FREEFORM-20261122 (A9, s47.motel.Room6): after night 21, the key Reyes left on this counter, until it is taken.
	if (F.Predecessor) F.Predecessor->Room6ShopRows(Rows, bGone, [this] { OpenSouvenir(); });
	// The map of saucer sites: once.
	if (!bMap)
		Rows.Add(S47Kit::Two(S47Kit::Small(TEXT("A map of the saucer sites, drawn by hand. Some of them are out there. He will not say which.")),
			S47Kit::Button(TEXT("Buy the map / $2"), [this] { BuyMap(); OpenSouvenir(); }, false, F.Budget() >= 2), .7f, .3f));
	else
	{
		TArray<FString> Names;
		for (const FTourSite& S : SaucerMap()) Names.Add(S.Label);
		Rows.Add(S47Kit::Small(TEXT("Your copy of his map, penciled onto the survey sheet: ") + FString::Join(Names, TEXT(", ")) + TEXT(".")));
	}
	// The tour: two hours, once a day, while he has the light for it.
	const bool bTourHours = Hour() >= 10 && Hour() < 15;
	Rows.Add(S47Kit::Two(S47Kit::Small(bGone ? TEXT("A card on the register, in the girl's hand: NO TOURS THIS WEEK.") : TourDay == F.Day() ? TEXT("You took the tour today.") : bTourHours ? TEXT("The tour: two hours in his station wagon, the sites the book talks about. He always knows one more.") : TEXT("Tours leave between 10 AM and 3 PM.")),
		S47Kit::Button(TEXT("Take the tour / $5 / 2 hours"), [this] { Tour(); }, false, !bGone && bTourHours && TourDay != F.Day() && F.Budget() >= 5), .7f, .3f));
	// Postcards and a rubber spaceman: the town notices both.
	Rows.Add(S47Kit::Two(S47Kit::Small(FString::Printf(TEXT("Postcards of the dishes at sunset, a quarter apiece or five for a dollar. You have bought %d."), Postcards)),
		S47Kit::Button(TEXT("Five postcards / $1"), [this] { if (M->Freeform->Spend(1)) { Postcards += 5; Note(TEXT("postcard")); M->RequestAutosave(); } OpenSouvenir(); }, false, F.Budget() >= 1), .7f, .3f));
	Rows.Add(S47Kit::Two(S47Kit::Small(Seen(TEXT("spaceman")) ? TEXT("The rubber spaceman rides on your dash now, by the compass. People notice.") : TEXT("A rubber spaceman with a suction cup, gray, big eyes. For the dash.")),
		S47Kit::Button(TEXT("A rubber spaceman / $3"), [this] { if (M->Freeform->Spend(3)) Note(TEXT("spaceman")); OpenSouvenir(); }, false, !Seen(TEXT("spaceman")) && F.Budget() >= 3), .7f, .3f));
	// ROOM-DECOR-20261106-03 (s47.room.Decor): the Plaza's one-sheets for the frames at SARO, and a nodding spaceman for its shelf
	if (F.Decor) F.Decor->ShopRows(Souvenir, Rows, [this] { OpenSouvenir(); });
	Rows.Add(S47Kit::Section(TEXT("FILM")));
	BasketRows(Souvenir, SouvenirWares(), Rows, [this] { OpenSouvenir(); });
	SellRows(Rows);
	Rows.Add(S47Kit::Button(TEXT("Leave"), [this] { if (M && M->UI) M->UI->Close(); }));
	M->UI->Open(S47Kit::Shell(M->UI, TEXT("SAUCER CRASH 1947 / SOUVENIRS"), S47Kit::Col(Rows), 940));
}

// ---------- the survey sheet ----------

void FS47TownUse::FillMap(FS47MapView& V) const
{
	double SaroX = 0, SaroZ = 0;
	S47OpenLand::RoadOf(TEXT("saro"), 9, 0, SaroX, SaroZ);
	(void)SaroX;
	// (PT-SAUCER-ROCK-20261109: a real site the survey sheet does not have yet, as on a map bought before Saucer Rock was out there,
	// is still pencilled in from his map, where the land really has it.)
	const FS47Places* Land = M && M->Freeform ? M->Freeform->Places.Get() : nullptr;
	if (bMap) for (const FTourSite& S : SaucerMap())
	{
		double X = S.X, Z = S.Z;
		if (S.Place && (!Land || Land->Heard(S.Place) || Land->Found(S.Place))) continue;
		if (S.Place && Land) Land->Spot(S.Place, X, Z);
		FS47MapPin P; P.East = X; P.South = Z - SaroZ; P.Label = S.Label; P.bHeard = true; V.Pins.Add(P);
	}
	if (M && M->Freeform && M->Freeform->Places)
		for (const FLure& L : Lures)
		{
			double X = 0, Z = 0;
			if (!M->Freeform->Places->Spot(L.Place, X, Z)) continue;
			FS47MapPin P; P.East = X; P.South = Z - SaroZ; P.Label = L.Kind == TEXT("salt") ? TEXT("salt") : TEXT("cubes"); P.bHeard = false; V.Pins.Add(P);
		}
	// TOWN-SHOPS-20261114: where the player tied flagging at a field source (FS47FreeformWorld::TieFlagging), in pencil like the lures
	if (M && M->Freeform && M->Freeform->Field)
		for (const FS47FreeformWorld::FFlag& Fl : M->Freeform->Field->Flagged())
		{
			FS47MapPin P; P.East = Fl.X; P.South = Fl.Z - SaroZ; P.Label = TEXT("flagged"); P.bHeard = false; V.Pins.Add(P);
		}
}

// ---------- lures ----------

namespace S47TownUseLocal
{
	// M7 (C): the night a lure set out now waits for. The shift's night runs to 08:00 (NightOf), but from 04:00 that night is over
	// (NightsOver): a block set out at half past six in the morning waits for the coming night, not the one just gone.
	int32 LureNightAt(double Clock) { return FMath::Max(FS47FreeformSession::NightOf(Clock), FS47FreeformSession::NightsOver(Clock) + 1); }
}

bool FS47TownUse::SetLure(const FString& Place, const FString& Kind)
{
	if (!M || !M->Freeform || (Kind != TEXT("salt") && Kind != TEXT("feed")) || !FS47Places::Def(Place)) return false;
	if (!M->Freeform->Consume(Kind)) return false;
	Lures.RemoveAll([&Place](const FLure& L) { return L.Place == Place; });
	FLure L; L.Place = Place; L.Kind = Kind; L.Night = S47TownUseLocal::LureNightAt(M->Freeform->Clock());
	Lures.Add(L);
	Note(TEXT("lure"));
	UE_LOG(LogS47TownUse, Display, TEXT("S47: town: %s set out at %s, night %d"), *Kind, *Place, L.Night);
	M->RequestAutosave();
	return true;
}

FString FS47TownUse::ReadLure(const FString& Place)
{
	FLure* L = Lures.FindByPredicate([&Place](const FLure& X) { return X.Place == Place; });
	if (!L || !M || !M->Freeform) return FString();
	if (L->bRead) return L->Said;
	if (Night() <= L->Night) return FString();
	FS47FreeformSession& F = *M->Freeform;
	double X = 0, Z = 0;
	if (!F.Places || !F.Places->Spot(Place, X, Z)) return FString();
	TArray<TPair<FVector2D, int32>> Used;
	if (F.EventPlaces) for (const FS47EventPlace& P : F.EventPlaces->All()) if (const int32 Last = F.EventPlaces->LastNight(P.Id)) Used.Emplace(FVector2D(P.X, P.Z), Last);
	const bool bShy = Shy(FVector2D(X, Z), L->Night, Used);
	const bool bSalt = L->Kind == TEXT("salt");
	const int32 Pick = int32((FCrc::StrCrc32(*Place) + uint32(L->Night) * 31u) % 3u);
	static const TCHAR* const SaltSaid[] = {
		TEXT("Licked hollow on one side. Cattle tracks all around it, and a coyote's along the edge of them."),
		TEXT("Licked down a little. Deer tracks, a doe and a small one, and they took their time."),
		TEXT("Licked, and the ground around it trampled. Cattle, by the tracks and by what they left.") };
	static const TCHAR* const FeedSaid[] = {
		TEXT("The cubes are gone. Javelina, by the tracks and the mess they made of the sack."),
		TEXT("Gone. Coyote tracks over cattle tracks, and the coyote came last."),
		TEXT("Half gone. Quail tracks everywhere, and a good many cattle.") };
	if (bShy)
		L->Said = FString::Printf(TEXT("The %s is as you left it. Tracks come in from three sides, cattle and something smaller, and every one of them stops twenty feet short and turns back the way it came."), bSalt ? TEXT("salt block") : TEXT("sack of cubes"));
	else L->Said = bSalt ? SaltSaid[Pick] : FeedSaid[Pick];
	L->bRead = true;
	if (bShy)
	{
		const FString Id = FString::Printf(TEXT("lure_shy_%s_%d"), *Place, L->Night);
		const FString Where = F.EventPlaces ? F.EventPlaces->TitleOf(Place) : Place;
		if (!F.HasFinding(Id)) F.RegisterFinding(Id, FString::Printf(TEXT("%s set out at %s: untouched. Animal tracks stop short of it and turn back."), bSalt ? TEXT("Salt") : TEXT("Range cubes"), *Where));
	}
	UE_LOG(LogS47TownUse, Display, TEXT("S47: town: %s at %s read: %s"), *L->Kind, *Place, bShy ? TEXT("shy") : TEXT("ordinary"));
	M->RequestAutosave();
	return L->Said;
}

void FS47TownUse::LureRows(const FString& Place, TArray<TSharedRef<SWidget>>& Rows)
{
	if (!M || !M->Freeform) return;
	const FLure* L = Lures.FindByPredicate([&Place](const FLure& X) { return X.Place == Place; });
	if (L)
	{
		const FString Said = ReadLure(Place);
		if (!Said.IsEmpty()) Rows.Add(S47Kit::Paper(FString::Printf(TEXT("The %s you set out: %s"), L->Kind == TEXT("salt") ? TEXT("salt") : TEXT("range cubes"), *Said)));
		else Rows.Add(S47Kit::Small(TEXT("Your lure is out here. Come back after a night has gone by.")));
		if (Said.IsEmpty()) return;
	}
	for (const TCHAR* Kind : { TEXT("salt"), TEXT("feed") })
	{
		if (M->Freeform->InventoryCount(Kind) <= 0) continue;
		const FString K = Kind;
		Rows.Add(S47Kit::Button(K == TEXT("salt") ? TEXT("Set out a salt lick block here") : TEXT("Set out a sack of range cubes here"), [this, Place, K]
		{
			if (SetLure(Place, K) && M && M->UI) { M->UI->Close(); M->UI->Toast(TEXT("Set out where it will be seen from the open side. Come back after a night has gone by."), 5); }
		}));
	}
}

// ---------- F10 ----------

FString FS47TownUse::DevTour()
{
	if (!M || !M->Freeform) return FString();
	TourDay = 0;
	// ECON-R3-20261117: F10 is open in an ordinary game too, so the tour is paid as any tour is; no free money to cover it
	return Tour() ? FString(TEXT("The tour: two hours gone, a place heard of if any were left.")) : FString();
}

bool FS47TownUse::DevLureNight(const FString& Place, bool bShy, FString& Said)
{
	if (!M || !M->Freeform || !M->Freeform->Places) return false;
	M->Freeform->AddItem(TEXT("salt"), 1);
	if (!SetLure(Place, TEXT("salt"))) return false;
	FLure* L = Lures.FindByPredicate([&Place](const FLure& X) { return X.Place == Place; });
	if (!L) return false;
	// As if it had been set out last night; and, for a shy one, something came by it last night.
	L->Night = Night() - 1;
	if (bShy && M->Freeform->EventPlaces)
	{
		double X = 0, Z = 0;
		M->Freeform->Places->Spot(Place, X, Z);
		if (const FS47EventPlace* P = M->Freeform->EventPlaces->NearestTo(FVector2D(X, Z), ShyReach)) M->Freeform->EventPlaces->Used(P->Id, TEXT("dev_lure"));
	}
	Said = ReadLure(Place);
	return !Said.IsEmpty();
}

// ---------- tests ----------

bool FS47TownUse::SelfTest(TArray<FString>& Lines)
{
	using namespace S47TownUseLocal;
	bool bAll = true;
	const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString(bOk ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("town use: ") + What); };
	Check(TitleOf(Feed) == TEXT("CALICHE FEED & SEED / HARDWARE COUNTER") && HoursOf(Feed) == TEXT("7 AM to 6 PM") && OpenAt(Feed, 7) && !OpenAt(Feed, 18) && OpenAt(Souvenir, 10) && !OpenAt(Souvenir, 9.9) && OpenAt(Radio, 22.5) && !OpenAt(Radio, 2), TEXT("the feed store keeps ranch hours, the souvenir man tourist ones, the lobby is shut in the small hours"));
	bool bSupplies = true; FString Off;
	for (const FString& C : { FString(Radio), FString(Feed), FString(Souvenir) })
		for (const FWare& Wr : WaresOf(C)) if (FS47FreeformWorld::ShopPrice(Wr.Id) <= 0 || Wr.Price <= 0 || Wr.Price > 40) { bSupplies = false; Off = Wr.Id; }
	Check(bSupplies, bSupplies ? FString(TEXT("everything sold is a supply SARO's stock takes, so it goes by parcel to the receiving table")) : TEXT("not a supply: ") + Off);
	TSet<FString> FeedIds; for (const FWare& Wr : FeedWares()) FeedIds.Add(Wr.Id);
	Check(FeedIds.Contains(TEXT("water")) && FeedIds.Contains(TEXT("spare")) && FeedIds.Contains(TEXT("cell")) && FeedIds.Contains(TEXT("rope")) && FeedIds.Contains(TEXT("wire")) && FeedIds.Contains(TEXT("salt")) && FeedIds.Contains(TEXT("feed")),
		TEXT("the Feed & Seed has water, a spare, cells, rope, wire, salt and range cubes"));
	// TOWN-SHOPS-20261114: the merged store has the field supplies, the gas counter's fuses and foil, each about a week's use, priced in 1986 dollars
	{
		bool bField = true;
		for (const TCHAR* Need : { TEXT("jar"), TEXT("plaster"), TEXT("flagging"), TEXT("bags"), TEXT("gloves"), TEXT("fuse"), TEXT("foil"), TEXT("rope") }) bField &= FeedIds.Contains(Need);
		int32 FieldWeek = 0; for (const FWare& Wr : FeedWares()) if (FString(Wr.Id) == TEXT("jar") || FString(Wr.Id) == TEXT("plaster") || FString(Wr.Id) == TEXT("gloves")) FieldWeek += Wr.Price;
		Check(bField && FieldWeek <= 12 && FS47FreeformWorld::SupplyUnits(TEXT("jar")) == 6 && FS47FreeformWorld::SupplyUnits(TEXT("plaster")) == 2,
			FString::Printf(TEXT("TOWN-SHOPS: Feed & Seed sells jars (six), plaster (two casts), flagging, bags, gloves, fuses, foil and rope; a week's jars, plaster and gloves $%d"), FieldWeek));
	}
	// The saucer map: real places are FS47Places', the nonsense ones are on the land and nowhere near anything.
	int32 Real = 0, Bunk = 0; bool bMapOk = true;
	for (const FTourSite& S : SaucerMap())
	{
		bMapOk &= S47OpenLand::InRim(S.X, S.Z, 30);
		if (S.Place) { ++Real; const FS47Places::FDef* D = FS47Places::Def(S.Place); bMapOk &= D && FVector2D::Distance(FVector2D(D->X, D->Z), FVector2D(S.X, S.Z)) < 1; continue; }
		++Bunk;
		for (const FS47Places::FDef& D : FS47Places::Defs()) if (FString(D.Id) != TEXT("motel")) bMapOk &= FVector2D::Distance(FVector2D(D.X, D.Z), FVector2D(S.X, S.Z)) > 300;
	}
	Check(bMapOk && Real >= 3 && Bunk >= 3, FString::Printf(TEXT("the saucer map has %d real sites and %d that are nothing at all"), Real, Bunk));
	// Animals as a warning: shy when something used a place near it that night or after, not before and not far off.
	{
		const FVector2D At(170, 720);
		const auto One = [](double X, double Z, int32 N) { TArray<TPair<FVector2D, int32>> A; A.Emplace(FVector2D(X, Z), N); return A; };
		Check(Shy(At, 5, One(300, 800, 5)) && Shy(At, 5, One(170, 720, 6)) && !Shy(At, 5, One(170, 720, 4)) && !Shy(At, 5, One(170, 1400, 5)) && !Shy(At, 5, TArray<TPair<FVector2D, int32>>()),
			TEXT("a lure is shy when something came within 500 m of it that night, and only then"));
		// M7 (C): a block set out at 06:30 on day 7 waits for night 7: at 08:05 it is still untouched, the next morning it is read
		const double Day7 = 6 * 86400.0, SetAt = Day7 + 6.5 * 3600, Soon = Day7 + 8 * 3600 + 300, Next = Day7 + 86400 + 8 * 3600 + 300;
		const int32 Waits = S47TownUseLocal::LureNightAt(SetAt);
		Check(Waits == 7 && !(FS47FreeformSession::NightOf(Soon) > Waits) && FS47FreeformSession::NightOf(Next) > Waits && S47TownUseLocal::LureNightAt(Day7 + 20 * 3600) == 7 && S47TownUseLocal::LureNightAt(Day7 + 86400 + 2 * 3600) == 7,
			TEXT("M7: salt set out at 06:30 is not eaten at 08:05; set out in the evening or at two in the morning it waits for that night"));
	}
	// Prints: better ones pay more.
	{
		FS47AlbumShot Plain; Plain.Id = TEXT("a"); Plain.LabStage = 3; Plain.Clock = 12 * 3600; Plain.Text = FS47Album::NOBODY;
		FS47AlbumShot Named = Plain; Named.Text = TEXT("the antennas");
		FS47AlbumShot Night = Named; Night.Clock = 23 * 3600;
		FS47AlbumShot Target = Night; Target.Targets.Emplace(TEXT("starhole"), FVector2D(.5, .5));
		FS47AlbumShot Odd = Target; Odd.bOdd = true;
		FS47AlbumShot Wet = Odd; Wet.LabStage = 1;
		FString Why;
		const int32 A = PrintValue(Plain, false, Why), B = PrintValue(Named, false, Why), C = PrintValue(Night, false, Why), D = PrintValue(Target, false, Why), E = PrintValue(Odd, false, Why), R = PrintValue(Target, true, Why);
		Check(A == 1 && A < B && B < C && C < D && D < R && R < E && E <= 20 && PrintValue(Wet, false, Why) == 0, FString::Printf(TEXT("prints pay $%d, $%d, $%d, $%d, $%d on the record, $%d strange; undeveloped nothing"), A, B, C, D, R, E));
	}
	// Words: no brand and no British spelling anywhere the player reads them here.
	{
		bool bClean = true; FString Bad;
		TArray<FString> Said;
		for (const FString& C : { FString(Radio), FString(Feed), FString(Souvenir) }) for (const FWare& Wr : WaresOf(C)) Said.Add(Wr.For);
		for (const TCHAR* P : Patter) Said.Add(P);
		for (const FTourSite& S : SaucerMap()) Said.Add(S.Label);
		for (const FString& S : Said) if (!CleanWords(S, Bad)) bClean = false;
		Check(bClean, bClean ? FString(TEXT("no brand names and American spelling in the counters' words")) : TEXT("not said here: ") + Bad);
	}
	// What was bought, seen and set out survives a Continue.
	{
		FS47TownUse A(nullptr); A.Flags.Add(TEXT("lure")); A.Flags.Add(TEXT("spaceman")); A.bMap = true; A.TourDay = 4; A.Postcards = 5; A.SoldPrints.Add(TEXT("p1"));
		FLure L; L.Place = TEXT("windmill"); L.Kind = TEXT("salt"); L.Night = 3; L.bRead = true; L.Said = TEXT("Licked."); A.Lures.Add(L);
		FS47TownUse B(nullptr); B.Begin(S47J::Read(S47J::Write(A.Save())));
		Check(B.Seen(TEXT("lure")) && B.Seen(TEXT("spaceman")) && B.HasMap() && B.TourDay == 4 && B.Postcards == 5 && B.SoldPrints.Contains(TEXT("p1")) && B.Lures.Num() == 1 && B.Lures[0].bRead && S47J::Write(B.Save()) == S47J::Write(A.Save()),
			TEXT("the map, the tour, the lures and what the town has seen survive a Continue"));
		FS47TownUse None(nullptr); None.Begin(nullptr);
		Check(None.Save()->Values.Num() == 0, TEXT("an older save has bought nothing and writes nothing"));
	}
	return bAll;
}
