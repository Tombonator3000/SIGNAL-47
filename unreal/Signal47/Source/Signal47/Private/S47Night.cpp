#include "S47Night.h"
#include "S47DevWaves.h"
#include "S47MessageQueue.h"
#include "S47CountyMap.h"
#include "S47SaroWallWatch.h"
#include "S47Moths.h"
#include "S47EastWing.h"
#include "S47EastWingSound.h"
#include "S47CameraKit.h"
#include "S47AlienAIRisk.h"
#include "S47AlienProfile.h"
#include "S47AlienSense.h"
#include "S47SaroSeam.h"
#include "S47SaroYardReadable.h"
#include "S47Freeform.h"
#include "S47Aftermath.h"
#include "S47GeigerSurvey.h"
#include "S47HiveAuthor.h"
#include "S47Hive.h"
#include "S47NightTally.h"
#include "S47HiveMark.h"
#include "S47SkyVisitors.h"
#include "S47Three.h"
#include "S47FreeformWorld.h"
#include "S47Openings.h"
#include "S47FreeformDirector.h"
#include "S47TrailCamera.h"
#include "SS47FieldMap.h"
#include "S47HighwayUfo.h"
// main.ts: the night's layer (the seen log, the curve, the night's events, the calls, the glimpses,
// the flashlight, the album), in the order main.ts builds and steps them
#include "S47MotelV2.h"
#include "S47Evening.h"
#include "S47Keys.h"
#include "S47TownLayer.h"
#include "S47NinthModel.h"
#include "S47Town.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Base64.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47Album.h"
#include "S47AlbumSubjects.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47Calls.h"
#include "S47Curve.h"
#include "S47FieldCamera.h"
#include "S47FilmFace.h"
#include "S47Flashlight.h"
#include "S47GameStyle.h"
#include "S47Flow.h"
#include "S47Geo.h"
#include "S47Glimpses.h"
#include "S47Legs.h"
#include "S47Lines.h"
#include "S47Main.h"
#include "S47PhotoLab.h"
#include "S47OldRoad.h"
#include "S47Phones.h"
#include "S47Away.h"
#include "S47Taken.h"
#include "S47RoadShape.h"
#include "S47RoadTerrain.h"
#include "S47SaroNight.h"
#include "S47Story.h"
#include "S47Truck.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldLife.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Night, Log, All);

namespace S47NightFlashlight
{
	// D45-20261110: where the lamp charges (the charger on the hall dresser when it is there, FS47FreeformWorld) and where cells are sold
	FString Help(const US47Main* Main)
	{
		const TSharedPtr<FS47FreeformWorld> World = Main && Main->IsFreeform() && Main->Freeform ? Main->Freeform->Field : nullptr;
		return World.IsValid() ? World->FlashlightHelp() : FS47FreeformWorld::FlashlightHelpFor(false);
	}
}

namespace
{
	using EMode = US47Main::EMode;
	FVector ROAD_ORIGIN() { return S47Legs::ORIGINS(TEXT("road")); }
	FVector STATION_AT() { return S47Legs::ORIGINS(TEXT("station01")); }
	int32 ChapterNo(const FString& Key) { return Key.StartsWith(TEXT("ch")) ? FCString::Atoi(*Key.Mid(2)) : 0; }
	double JsRound(double V) { return FMath::FloorToDouble(V + 0.5); } // Math.round

	// core/hints.ts firstTime: a hint is said once on this machine (Saved/S47Hints.json, as chapter one keeps it)
	bool FirstTime(const FString& Id)
	{
		const FString Path = FPaths::ProjectSavedDir() / TEXT("S47Hints.json");
		TSet<FString> Said;
		FString Text;
		TArray<TSharedPtr<FJsonValue>> A;
		if (FFileHelper::LoadFileToString(Text, *Path) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), A))
		{
			for (const TSharedPtr<FJsonValue>& V : A) { FString S; if (V.IsValid() && V->TryGetString(S)) Said.Add(S); }
		}
		if (Said.Contains(Id)) return false;
		Said.Add(Id);
		TArray<TSharedPtr<FJsonValue>> Out;
		for (const FString& S : Said) Out.Add(MakeShared<FJsonValueString>(S));
		FString W;
		TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Wr = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&W);
		if (FJsonSerializer::Serialize(Out, Wr)) FFileHelper::SaveStringToFile(W, *Path);
		return true;
	}

	// world/Grounds.ts and its neighbours' numbers (site terms)
	const double GROUND = -0.6;                                                     // Crossing.ts
	struct FRampX { double X0, X1, Z0, Z1; };
	const FRampX RAMP = { -10.6, -7.6, 5.05, 6.35 };                                // the fire exit's ramp (Crossing.ts)
	const FRampX WEST = { -33.5, -6.75, -19.55, 64 };                               // Crossing.ts WEST
	struct FTruckRamp { double MinX, MaxX, Top, Foot; };
	const FTruckRamp TRUCK_RAMP = { 6.6, 13.0, 12.4, 16.6 };
	const FRampX STEPS = { 7.1, 8.0, -12.6, -11.4 };
	struct FR { double MinX, MaxX, MinZ, MaxZ; };
	const FR RAISED[] = {
		{ -6.7, 6.7, -5.9, 5.9 }, { -6.6, 2.6, 5.8, 11.1 }, { -7.6, -6.3, 4.75, 6.65 }, { 6.3, 11.0, -0.6, 3.4 }, { 8.0, 11.0, -19.6, -0.6 },
		{ 11.0, 12.6, -13.4, -8.6 }, { 11.0, 12.6, -1.9, -0.6 }, { 6.6, 13.0, 3.4, 12.4 }, { 12.6, 19.2, -6.0, 1.0 }, { 20.2, 39.0, -5.9, 5.9 },
	};
	// arrayLayout.ts ARRAY_GROUND: the flat ground north of the fence (FIELD_BOUNDS -236..216, -426..-20.15
	// from the field's walk zones, widened by 60 and 95 for ARRAY_FLAT, then 40 in, to FENCE_Z + 0.5)
	const FR ARRAY_GROUND = { -236 - 60 + 40, 216 + 60 - 40, -426 - 95 + 40, -20 + 0.5 };
	bool Within(const FR& B, double X, double Z) { return X >= B.MinX && X <= B.MaxX && Z >= B.MinZ && Z <= B.MaxZ; }
}

// ---------- boot ----------

void US47Night::Init(US47Main* InM)
{
	M = InM;
	// what the night did and whether it was seen (story/seen.ts): the events that leave a mark on the
	// map or a night event's key are written down as the key is added (not as a save puts it back)
	SeenLog = MakeShared<FS47SeenLog>();
	// one pressure for the whole night (story/curve.ts): it reads what was seen, and the night's things ask it
	Curve = MakeShared<FS47NightCurve>(*SeenLog);
	TWeakObjectPtr<US47Night> Self = this;
	M->TownSeen.OnFresh = [Self](const FString& K)
	{
		// (the log only watches: a fault in it never stops the night)
		if (Self.IsValid() && !Self->bSeenQuiet) Self->SawKey(K);
	};
	// the flashlight from the truck's passenger seat (core/Flashlight.ts, Tom 15 October)
	Flashlight = MakeShared<FS47Flashlight>(M->Web.Get());
	// something out in the dark now and then, when the player walks about with the flashlight (core/calls.ts)
	Calls = MakeShared<FS47NightCalls>(M->Audio.Get());
	// them, in the background, at the edge of the view (core/glimpses.ts)
	Glimpses = MakeShared<FS47Glimpses>(M->Web.Get());
	Glimpses->Attach(M);
	// the flashlight on the passenger seat comes along the first time the player gets in
	if (M->World)
	{
		TFunction<void()> Before = M->World->OnGetIn;
		M->World->OnGetIn = [Self, Before]
		{
			if (Before) Before();
			if (!Self.IsValid() || Self->Flashlight->bHave) return;
			Self->Flashlight->bHave = true;
			// which button switches it, the first time on this device
			// D45-20261110 (Tom: where is the charger?): in Freeform, once, the first time it is taken: how long it runs and where it charges
			const FString Battery = Self->M->IsFreeform() ? (FS47Flashlight::LampScale() > 1.0 ? TEXT(" A cell lasts most of a night lit. ") : TEXT(" It runs about half a night lit. ")) + S47NightFlashlight::Help(Self->M) : FString();
			Self->M->UI->Toast(FString(TEXT("You take the flashlight off the passenger seat.")) + (!FirstTime(TEXT("flashlight")) ? FString() : FString::Printf(TEXT(" %s switches it on."), *S47Keys::Said(TEXT("light")))) + Battery, Battery.IsEmpty() ? 4.5f : 8.f);
		};
	}
	// ---------- more that can happen in the night, anywhere (story/nightEvents.ts) ----------
	FS47NightDeps D;
	D.Audio = M->Audio;
	D.Note = [Self](const FString& Text)
	{
		if (!Self.IsValid()) return;
		Self->M->Story->Note(Text); Self->RequestAutosave();
		UE_LOG(LogS47Night, Display, TEXT("S47: night event written: %s"), *Text);
	};
	D.Seen = &M->TownSeen;
	D.Step = [Self] { return Self.IsValid() && Self->M->Audio ? Self->M->Audio->StepPick(Self->SurfaceAt()) : US47Audio::FStepPick(); };
	D.SetRadio = [Self](const FString& St) { if (Self.IsValid() && Self->Hooks.SetCarRadio) Self->Hooks.SetCarRadio(St); };
	D.Bulletin = [Self] { return Self.IsValid() && Self->Hooks.Bulletin ? Self->Hooks.Bulletin() : 0.0; };
	D.BulletinProgress = [Self] { return Self.IsValid() && Self->Hooks.BulletinProgress ? Self->Hooks.BulletinProgress() : TOptional<FS47ArchiveProgress>(); };
	D.BulletinHeard = [Self] { return !Self.IsValid() || !Self->Hooks.BulletinHeard || Self->Hooks.BulletinHeard(); };
	D.OpenDoor = [Self] { if (Self.IsValid() && Self->M->Web) Self->M->Web->SetDoorById(TEXT("east"), true, false); };
	D.Silence = [Self] { if (Self.IsValid() && Self->Hooks.RoadsideSilence) Self->Hooks.RoadsideSilence(); };
	D.Place = [Self] { return Self.IsValid() ? Self->PlaceName() : FString(); };
	D.Silent = [Self] { return Self.IsValid() && Self->Is(Self->Hooks.RoadsideSilent); };
	NightEvents = MakeShared<FS47NightEvents>(MoveTemp(D));

	// ---------- the free camera and the album (core/album.ts; todo.md, after They Are Here) ----------
	// Once the camera is had, the shutter takes a free frame anywhere a case frame is not to be had
	// (Chapter1.shutter); 36 in a night, kept with the case, in the notebook's album.
	FS47AlbumDeps A;
	A.Fcam = M->FieldCamera;
	A.Web = M->Web;
	A.Subjects = [Self]
	{
		if (!Self.IsValid()) return TArray<FS47Subject>();
		FS47SubjectDeps S;
		S.M = Self->M;
		S.Outdoors = [Self] { return Self.IsValid() && Self->M->Space == TEXT("yard"); };
		S.Night = [Self] { return Self.IsValid() && Self->Dawn() < 0.3; };
		S.Clock = [Self] { return Self.IsValid() ? Self->Clock() : 0.0; };
		return S47AlbumSubjects::AlbumSubjects(S);
	};
	A.Place = [Self] { return Self.IsValid() ? (Self->M->IsFreeform() && Self->M->Freeform ? FString::Printf(TEXT("DAY %d / %s"),Self->M->Freeform->Day(),*Self->PlaceName()) : Self->PlaceName()) : FString(); };
	A.Clock = [Self] { return Self.IsValid() ? Self->Clock() : 0.0; };
	// D48-20261110 (D46-27): the data back's date. Freeform's clock runs from 08:00 on the first day's date (DateOfDay(1)), so the
	// calendar day is the clock's whole days from nought; the Story is 13 April before midnight and 14 after (S47Game::GameDate).
	A.Date = [Self](double Clock) -> FDateTime
	{
		if (Self.IsValid() && Self->M->IsFreeform() && Self->M->Freeform)
			return Self->M->Freeform->DateOfDay(1) + FTimespan::FromDays(FMath::Clamp(FMath::FloorToDouble(Clock / 86400.0), 0.0, 36500.0));
		return S47Game::GameDate(false, 1, Clock);
	};
	A.RequiresLab = [Self] { return Self.IsValid() && Self->M->IsFreeform(); };
	// ENLARGE-20261108: the darkroom's enlarger works from the negative.
	A.Negative = [Self] { return Self.IsValid() && Self->M->IsFreeform(); };
	A.Extra = [Self] { return Self.IsValid() && !Self->M->IsFreeform() && Self->Hooks.AbductionExtra ? Self->Hooks.AbductionExtra() : 0; };
	// (ext.dishArray.cull(photoCam): Unreal culls the instances per view by itself)
	// (STORY-OUT 26: Before/After hid the Story anomaly pilot's film-only figures; nothing else sets them)
	// someone on the film only: out in the night where the glimpses are (SARO, the highway, Caliche)
	A.GhostGround = [Self]() -> TFunction<double(double, double)>
	{
		if (!Self.IsValid()) return nullptr;
		// GHOST-FREEFORM-20261205 (s47.photo.GhostFreeform): Freeform has no chapters; the scene's own ground, on foot, out of doors
		if (Self->M->IsFreeform())
		{
			const FS47GlimpsesIn G = Self->GlimpseIn(true);
			const bool bOut = Self->Area() == TEXT("saro") ? Self->M->Space == TEXT("yard") : !(Self->M->World && Self->M->Player && Self->M->World->Indoors(Self->M->Player->Pos));
			return FreeformGhostGround(!G.Scene.IsEmpty(), bOut, Self->Driving(), G.Ground);
		}
		const FS47GlimpsesIn G = Self->GlimpseIn(true);
		if (G.Scene.IsEmpty() || Self->M->Space != TEXT("yard") || Self->Driving() || !Self->At(TEXT("ch1")) || Self->Phase() == TEXT("ch6") || Self->Dawn() >= 0.3) return nullptr;
		// (Caliche's own ground by the diner's lot, world/Town.ts floorAt, is the town's: the road's ground here)
		return G.Ground;
	};
	A.Tag = [Self](FS47AlbumShot& Shot) { if (Self.IsValid()) { if(Self->M->IsFreeform() && Self->M->Freeform && Self->M->Freeform->Director) Self->M->Freeform->Director->TagPhoto(Shot); } };
	// TRAIL-CAM-20261114: a trail camera's frame is registered as any frame is (its claim once an incident), quietly: the player is not there.
	A.Remote = [Self](const FS47AlbumShot& Shot)
	{
		if (!Self.IsValid() || !Self->M->IsFreeform() || !Self->M->Freeform || !Self->M->Freeform->Director) return;
		// its file is pencilled where the post stands, on the survey sheet's road-local metres (none off the sheet)
		FString PostArea; FVector PostAt; double Rx = 0, Rz = 0, Hd = 0;
		const bool bWhere = Self->M->Freeform->TrailCamera && Self->M->Freeform->TrailCamera->StandsAt(PostArea, PostAt) && S47FieldMap::OnSheet(PostArea, PostAt.X, PostAt.Z, 0, Rx, Rz, Hd);
		const FVector2D Where(Rx, Rz);
		Self->M->Freeform->Director->PhotoQuiet(Shot, bWhere ? &Where : nullptr);
	};
	A.Small = [Self] { return Self.IsValid() && Self->M->Flow && Self->M->Flow->Saves.bFallback; };
	// CAMERA-UPGRADES-20261116: the flash on the hot shoe (Freeform, in hand), and what comes of it going off (S47CameraKit.h)
	A.Flash = [Self] { return Self.IsValid() && S47CameraKit::HasFlash(Self->M); };
	A.Fired = [Self] { if (Self.IsValid()) S47CameraKit::Fired(Self->M); };
	A.Done = [Self](const FS47AlbumShot& Shot, bool bFirst, int32 Left)
	{
		if (!Self.IsValid()) return;
		US47Main* Mn = Self->M;
		if (Mn->IsFreeform() && Mn->Freeform && Mn->Freeform->Director) Mn->Freeform->Director->Photo(Shot);
		// FELT-0212 (s47.photo.ShutterFeel, LiveFocus): the shutter felt by what the frame caught, the finder's counter turned (FS47PhotoLab)
		if (Mn->PhotoLab) Mn->PhotoLab->ShutterFelt(Shot, Left);
		else { if (Mn->Audio) Mn->Audio->Shutter(); Mn->UI->ShutterFlash(); }
		// the patch with no stars in it, on the print (story/starHole.ts)
		const TPair<FString, FVector2D>* Hole = Shot.Targets.FindByPredicate([](const TPair<FString, FVector2D>& T) { return T.Key == TEXT("starhole"); });
		if (Hole && Self->Hooks.StarHolePhotographed) Self->Hooks.StarHolePhotographed(Shot.Id, !Self->OneAtATime() && !(Mn->Audio && Mn->Audio->PhonePlaying()));
		// on the film only (story/seen.ts): the face a foot from the lens (seen when the print is looked
		// at large, come up), someone at the edge of the frame
		const TOptional<FS47Album::FLast>& L = Self->Album->Last;
		if (L && L->bFace)
		{
			FS47SawOpts O; O.At = Self->Camera().Pos; O.bLookingSet = true; O.Looking = false; O.bNoWatch = true;
			Self->Saw(TEXT("face"), TEXT("on film"), O);
		}
		else if (L && L->bGhost && L->Odd.Num()) { FS47SawOpts O; O.bLookingSet = true; Self->Saw(TEXT("glimpse"), TEXT("on film"), O); }
		// FEEL-TIERS-20261117: the lab's instruction once a day; after it the count only at 5, 1 and 0; the roll's last frame heavier
		if (Mn->IsFreeform() && Mn->Freeform)
		{
			const bool bFirstToday = Mn->Freeform->PhotoToldDay != Mn->Freeform->Day();
			Mn->Freeform->PhotoToldDay = Mn->Freeform->Day();
			const bool bQuiet = S47UiQuiet::Enabled() && !Mn->Midnight && !FS47DevWaves::On(Mn);
			// ATMOS-01: under QuietRoute let the mission result own exposure feedback and rely on the camera frame counter; keep empty-roll warning
			const bool bCounterSays = (S47PhotoLoop::ShutterFeel() && S47PhotoLoop::LiveFocus() && !bFirstToday && Left > 0) || (bQuiet && Left > 0);
			if (const FString Line = S47Feedback::PhotoLine(bFirstToday && !bQuiet, Left); !Line.IsEmpty() && !bCounterSays)
				Mn->UI->ToastTagged(Line, (bFirstToday && !bQuiet) ? 4.4f : 3.f, TEXT("photo.roll"), bQuiet ? FS47MessageQueue::EPurpose::ActionResult : FS47MessageQueue::EPurpose::Advice);
			if (S47Feedback::LastFrame(Left) && Mn->Audio) Mn->Audio->Sfx(TEXT("click"), FS47Sound{ .Gain = .55f, .Rate = .55f, .When = .12f });
		}
		else if (bFirst) Mn->UI->Toast(FString::Printf(TEXT("A free frame, out of the instant back. The print goes in the album in the notebook. %d left."), Left), 4.4f);
		else if (Left == 5 || Left == 0) Mn->UI->Toast(Left ? TEXT("5 free frames left on the roll.") : TEXT("That was the last free frame on the roll."), 3.f);
		UE_LOG(LogS47Night, Display, TEXT("S47: free frame %s: %s (%d left)"), *Shot.Id, *Shot.Text, Left);
		Self->RequestAutosave();
	};
	// once in the night: the face a foot from the lens, on the first free frame out of doors in
	// chapter four (core/filmFace.ts). Only on the print; in the scene there is nothing.
	A.Face = [Self] { return Self.IsValid() && !Self->M->IsFreeform() && Self->M->Mode == EMode::Play && Self->Phase() == TEXT("ch4") && Self->M->Space == TEXT("yard") && !Self->Driving() && !Self->Cinematic() && !Self->Is(Self->Hooks.AbductionBusy); };
	// the first close look at it, come up: the night goes quiet round the player while it is looked
	// at, the music with it, and the notebook gets a line in the player's hand
	A.FaceSeen = [Self](const FS47AlbumShot& Shot)
	{
		if (!Self.IsValid()) return;
		if (const FS47SeenRef E = Self->SeenLog->Last(TEXT("face"))) E->Looking = true;
		if (Self->M->Audio && Self->M->Audio->Night.IsValid()) Self->M->Audio->Night->Hush(FACE_QUIET, 0.02);
		Self->FaceQuiet = FACE_QUIET;
		FString Place = Shot.Place;
		if (Place.StartsWith(TEXT("The "), ESearchCase::CaseSensitive)) Place = TEXT("the ") + Place.Mid(4);
		Self->M->Story->Note(FString::Printf(TEXT("%s, %s. %s"), *S47Text::ClockText(Shot.Clock, false), *Place, FS47Album::FACE_LINE));
		Self->RequestAutosave();
	};
	// HIVE-MARK3-20261203 (s47.hive.MarkRest; TOTAL-PAKKE.md 2.4 H, K): the lights a free frame may catch, for the fourth point the film keeps:
	// week 1 any of the low lights on the week's one night, week 2 the lights on a night the Hive lures; never a row already laid as the mark
	// STOOD-FINALE-20261205 (s47.photo.StoodFinale): the leaving show is under way
	A.Departure = [Self] { return Self.IsValid() && Self->M->IsFreeform() && Self->M->SkyVisitors && Self->M->SkyVisitors->FormationData().bActive && Self->M->SkyVisitors->FormationData().Show == 1; };
	// N-90 FILM-FOG-20261205 (s47.body.FilmFog): the body's reading over the background since the last taking (N-64); 0 before any taking
	A.BodyRead = [Self]() -> float
	{
		if (!Self.IsValid() || !Self->M->IsFreeform() || !Self->M->Freeform || !Self->M->Freeform->Aftermath) return 0.f;
		const double Taken = Self->M->Freeform->Aftermath->TakenClock();
		if (Taken <= 0) return 0.f;
		return S47Geiger::BodyReadAt(Self->M->Freeform->Clock() - Taken, true, true);
	};
	A.MarkLights = [Self](TArray<FVector>& OutLights, S47HiveMark::FMark& OutMk, int32& OutNight)
	{
		if (!Self.IsValid() || !S47HiveMark::RestOn() || !Self->M->IsFreeform() || !Self->M->Freeform || !Self->M->SkyVisitors || !Self->M->FieldCamera) return false;
		FS47FreeformSession* Fs = Self->M->Freeform.Get();
		const FS47SkyVisitors& Sky = *Self->M->SkyVisitors;
		if (!Fs->RulesLive() || Sky.FormationData().MarkStage >= 0) return false;
		const int32 MkNight = FS47FreeformSession::NightOf(Fs->Clock());
		const S47HiveMark::EStage MkStage = S47HiveMark::StageFor(MkNight);
		if (!S47HiveMark::PhotoStage(MkStage)) return false;
		bool bHiveNight = MkStage == S47HiveMark::EStage::Three, bLureNight = false;
		if (S47Hive::On()) for (const FS47HiveEmission& E : S47Hive::TonightEmissions()) if (E.Night == MkNight) { bHiveNight = true; bLureNight |= E.bLure; }
		OutMk = S47HiveMark::For(S47HiveMark::EChannel::Photo, MkNight, Fs->Seed(), bHiveNight, bLureNight);
		// HORROR-CRIT3-20261203 (s47.hive.FirstFourth, horror critique 3 change 8): week 1's fourth comes: on night 6 or 7 the first print
		// of the sky carries it, the low lights in it or not (once in the week; more frames that same night too)
		const bool bFirstFourth = MkStage == S47HiveMark::EStage::Three && S47HiveMark::On() && S47HiveMark::FirstFourthOn()
			&& S47HiveMark::FirstFourthShows(true, MkNight, S47HiveMark::PhotoNightsWeekOne(MkNight));
		if (bFirstFourth) OutMk.bShow = true;
		else if (MkStage == S47HiveMark::EStage::Three && S47HiveMark::On() && S47HiveMark::FirstFourthOn() && S47HiveMark::PhotoNightsWeekOne(MkNight) > 0) OutMk.bShow = false; // (the week's one)
		if (!OutMk.bShow) return false;
		const FVector Eye = S47Three::ToThree(Self->M->FieldCamera->PhotoLoc);
		for (const FVector& Pt : Sky.ShownPoints()) if (Sky.ClearLine(Eye, Pt)) OutLights.Add(Pt);
		if (bFirstFourth && OutLights.IsEmpty())
		{
			// no lights in it: aimed at open sky (nothing over the lens), an unseen point a few degrees off the middle, far out
			const FVector Fwd = S47Three::ToThree(Self->M->FieldCamera->PhotoRot.Vector()).GetSafeNormal();
			const FVector Far = Eye + Fwd * 400.;
			if (S47HiveMark::SkyFrame(Fwd) && Sky.ClearLine(Eye, Far))
				OutLights.Add(Eye + S47HiveMark::SkyPointDir(Fwd, Fs->Seed(), int32(FMath::FloorToDouble(Fs->Clock()))) * 400.);
		}
		OutNight = MkNight;
		return OutLights.Num() > 0;
	};
	Album = MakeShared<FS47Album>(MoveTemp(A));
	{
		FS47FreeShots F;
		F.Left = [Self] { return Self.IsValid() ? Self->Album->Left() : 0; };
		F.Expose = [Self] { if (Self.IsValid()) Self->Album->Expose(); };
		if (M->PhotoLab) M->PhotoLab->Free = F; // the camera in hand (FS47PhotoLab)
	}
	if (AS47Story* Host = M->Story)
	{
		// chapter two: Ward's second call waits while one of the night's things is going
	}
	// the kit's line for the camera (core/album.ts rollText)
	if (M->Flow) M->Flow->RollText = [Self] { return Self.IsValid() ? (Self->M->IsFreeform() ? FString::Printf(TEXT("%d free frames available"),Self->Album->Left()) : FS47Album::RollText(Self->Album->Left())) : FString(); };

	// main.ts input.onKey: F switches the flashlight
	// CAMERA-UPGRADES-20261116: with the camera raised and the flash in hand, the same key arms or puts off the flash
	M->OnAction(TEXT("light"), [Self] { if (Self.IsValid() && !S47CameraKit::ToggleFlash(Self->M)) Self->ToggleLight(); return true; });
	TestFlags();
}

void US47Night::ToggleLight()
{
	// In the cab, with one on the roof: F is that one.
	if (M->Mode == EMode::Play && !Modal() && !Cinematic() && Driving() && M->IsFreeform() && M->Freeform && M->Freeform->TruckLamp && M->Freeform->TruckLamp->Toggle()) return;
	// HEADLIGHT-BLINK-20261122 (Tom's question 18): without one, F flashes the headlights: dark a moment, the light signal from the cab
	if (M->Mode == EMode::Play && !Modal() && !Cinematic() && Driving() && M->IsFreeform() && BlinkHeadlights()) return;
	if (M->Mode != EMode::Play || Modal() || Cinematic() || Driving()) return;
	// Freeform: an empty battery is filled with a dry cell from the store (the stock the workbench also uses), or at SARO's charger.
	// N1110 FLASHLIGHT-BATTERY: a weak or dead lamp that is off takes a spare when F is pressed. The change takes a few seconds on the move, the lamp is dark
	// meanwhile, and the spare is spent only when it is done (see FlashlightStep). F again cancels it.
	if (Flashlight->bHave && Flashlight->Swapping()) { Flashlight->Toggle(); M->UI->Toast(TEXT("You leave the old cell in."), 2); return; }
	if (Flashlight->bHave && !Flashlight->bOn && Flashlight->bDrains && Flashlight->Low())
	{
		const TSharedPtr<FS47FreeformWorld> Field = M->IsFreeform() && M->Freeform ? M->Freeform->Field : nullptr;
		if (Field.IsValid() && Field->InventoryCount(TEXT("cell")) > 0)
		{
			Flashlight->BeginSwap();
			M->UI->Toast(TEXT("You pop the old cell out and thumb in a spare."), 2.5f);
			return;
		}
		if (Flashlight->Dead())
		{
			M->UI->Toast(TEXT("The flashlight is dead. ") + S47NightFlashlight::Help(M), 6); // D45-20261110: where the charger is, and where cells are sold
			return;
		}
	}
	// N1110 (critic): F on a weak lamp that is lit only switches it off; with a spare in the bag, say once how the swap goes.
	if (Flashlight->bHave && Flashlight->bOn && Flashlight->bDrains && Flashlight->Low() && M->IsFreeform() && M->Freeform && M->Freeform->Field.IsValid() && M->Freeform->Field->InventoryCount(TEXT("cell")) > 0)
	{
		static bool bTold = false;
		if (!bTold) { bTold = true; M->UI->Toast(TEXT("Lamp off first, then F again to swap the cell."), 3.5f); }
	}
	if (!Flashlight->Toggle()) M->UI->Toast(TEXT("No flashlight. There is one on the passenger seat of the truck."), 3);
}

bool US47Night::BlinkHeadlights()
{
	FS47Truck* T = M->World ? M->World->CabTruck() : nullptr;
	const FS47DriveController* D = M->World ? M->World->CabDrive() : nullptr;
	if (!T || !D) return false;
	// The time away holding the truck (the story's), or Freeform's light already over the player (the flood, the lift, the time away):
	// the headlights are not the player's then. The dread before it is: they may still flash at it. A stalled or dead engine (D->bEngine,
	// FS47Trouble's flicker under half) and lamps switched off refuse in FS47Truck::BlinkMay; nothing is changed then.
	const bool bHeld = (M->Away && M->Away->Holds()) || (M->Freeform && M->Freeform->Taken.IsValid() && M->Freeform->Taken->Stage() >= FS47Taken::EStage::Flood);
	if (!T->Blink(D->bEngine, bHeld)) return false;
	if (M->Audio) M->Audio->Sfx(TEXT("click"), FS47Sound{ .Gain = .35f }); // the stalk's click (the spotlight's own sound, no new file)
	return true;
}

// ---------- the deps main.ts reads ----------

FString US47Night::Phase() const { return M->Story ? M->Story->ChapterKey : FString(TEXT("prologue")); }
bool US47Night::At(const FString& Chapter) const { return ChapterNo(Phase()) >= ChapterNo(Chapter); }
double US47Night::Clock() const { return M->IsFreeform() && M->Freeform ? M->Freeform->Clock() : M->Story ? M->Story->Clock() : 0; }
bool US47Night::Modal() const { return M->ModalOpen(); }
bool US47Night::Cinematic() const { return M->Story && M->Story->IsCinematic(); }
bool US47Night::Driving() const { return M->World && M->World->bDriving; }
FString US47Night::Area() const { return M->World ? M->World->Area : M->Web ? M->Web->Area() : FString(TEXT("saro")); }
FS47Cam US47Night::Camera() const { return FS47Cam::Of(M->Player, Area() == TEXT("roswell") ? 12000 : 5000); }
void US47Night::RequestAutosave() const { M->RequestAutosave(false); }

FVector US47Night::PlayerAt() const
{
	// (in the truck the player is where the truck is, not where they got in)
	if (Driving()) if (const FS47Truck* T = M->World->CabTruck()) return T->Position;
	return M->Player ? M->Player->Pos : FVector::ZeroVector;
}

FString US47Night::PlaceName(const FVector* P) const
{
	if (!M->Flow) return FString();
	return P ? M->Flow->PlaceName(*P) : M->Flow->PlaceName();
}

double US47Night::Dawn() const
{
	// sky.uniforms.uDawn: the world's sky (US47WorldLife's, S47Sky.h), set by its Sky.setClock each frame
	if (M->Life && M->Life->Sky.IsValid()) return M->Life->Dawn();
	// (without the world's life, the same: Sky.setClock: 0 until 04:40, sunrise at 05:30, times the dawn
	// lift (main.ts: the old road 1, else 0.7))
	const double S = FMath::Fmod(FMath::Fmod(Clock(), 86400.0) + 86400.0, 86400.0);
	const double K = S > 12 * 3600 ? 0 : FMath::Clamp((S - (4 * 3600 + 40 * 60)) / (50 * 60), 0.0, 1.0);
	return FMath::Pow(K, 1.6) * (Area() == TEXT("roswell") ? 1 : 0.7);
}

namespace S47NightGhost
{
	TAutoConsoleVariable<int32> CvGhostFreeform(TEXT("s47.photo.GhostFreeform"), 1, TEXT("GHOST-FREEFORM-20261205: 1 in Freeform a free frame has the ground to keep someone on (SARO's yard or the road, on foot, out of doors), so the random figure at the edge (N >= 3, two a game) and the figure on the player's old footprint (s47.photo.StoodThere) can happen there. 0: no ground in Freeform, as before."));
}

TFunction<double(double, double)> US47Night::FreeformGhostGround(bool bSceneKnown, bool bOutdoors, bool bDriving, const TFunction<double(double, double)>& SceneGround)
{
	if (S47NightGhost::CvGhostFreeform.GetValueOnGameThread() == 0 || !bSceneKnown || !bOutdoors || bDriving || !SceneGround) return nullptr;
	return SceneGround;
}

TOptional<double> S47CountyMap::StationStructure(double X, double Z)
{
	// the slopes: the fire exit's ramp, the truck ramp (a little past its foot), the steps
	struct FSlope { FR R; bool bX; double Low, High; };
	const FSlope SLOPES[] = {
		{ { RAMP.X0, RAMP.X1, RAMP.Z0 - 0.1, RAMP.Z1 + 0.1 }, true, RAMP.X0, RAMP.X1 },
		{ { TRUCK_RAMP.MinX, TRUCK_RAMP.MaxX, TRUCK_RAMP.Top, TRUCK_RAMP.Foot + 0.1 }, false, TRUCK_RAMP.Foot, TRUCK_RAMP.Top },
		{ { STEPS.X0 - 0.1, STEPS.X1, STEPS.Z0, STEPS.Z1 }, true, STEPS.X0 - 0.1, STEPS.X1 },
	};
	for (const FSlope& S : SLOPES)
	{
		if (!Within(S.R, X, Z)) continue;
		const double V = S.bX ? X : Z;
		const double K = FMath::Clamp((V - S.Low) / (S.High - S.Low), 0.0, 1.0);
		return GROUND * (1 - K);
	}
	for (const FR& B : RAISED) if (Within(B, X, Z)) return 0.;
	return {};
}

double US47Night::SaroFloorAt(const AS47Web* Web, double X, double Z)
{
 double SeamY=0;if(S47SaroSeam::Height(Web,X,Z,SeamY))return SeamY;
	// YARD-READABLE-20261121: the truck pad's flights down and the ground strip north of the north-east one (s47.saro.YardReadable)
	if (S47SaroYard::FloorAt(Web, X, Z, SeamY)) return SeamY;
	// Native motel slabs, asphalt and pool approaches supply their measured visible top heights.
	// This comes before the legacy flat court fallback; water has no walking floor override.
	const double MotelFloor = FS47MotelV2::FloorAt(X, Z);
	if (FMath::IsFinite(MotelFloor)) return MotelFloor;
	// world/Grounds.ts floorAt: the height of the ground under the player anywhere in SARO's scene
	const S47Geo::FRect& Motel = S47Geo::MOTEL_RECT();
	if (Z > WEST.Z1)
	{
		// south of the site: the motel's lot and floors, or the road's land by the highway
		if (X >= Motel.MinX && X <= Motel.MaxX && Z >= Motel.MinZ && Z <= Motel.MaxZ) return S47Geo::MOTEL_AT().Y;
		return S47RoadShape::HighwayTop(X + S47Geo::SARO_IN_ROAD.X, Z + S47Geo::SARO_IN_ROAD.Z);
	}
	// west of the site, where its ground gives way to the road's land: eased over the last 24 m
	if (Z > WEST.Z1 - 24 && X < WEST.X1)
	{
		double K = (Z - (WEST.Z1 - 24)) / 24;
		K = K <= 0 ? 0 : K >= 1 ? 1 : K * K * (3 - 2 * K);
		return GROUND + (S47RoadShape::HighwayTop(X + S47Geo::SARO_IN_ROAD.X, Z + S47Geo::SARO_IN_ROAD.Z) - GROUND) * K;
	}
	if (const auto Floor = S47CountyMap::StationStructure(X,Z)) return *Floor;
	// the ground's zones (Grounds.ts this.ground, in the export)
	if (Web)
	{
		for (int32 I = 0; I < 16; ++I)
		{
			const FS47Area G = Web->Rect(FString::Printf(TEXT("world.grounds.ground[%d]"), I));
			if (!G.bValid) break;
			if (X >= G.MinX && X <= G.MaxX && Z >= G.MinZ && Z <= G.MaxZ) return GROUND;
		}
	}
	// the antenna field north of the array fence, its gate included: the array is graded flat at the ground's level
	if (Within(ARRAY_GROUND, X, Z)) return GROUND;
	return 0;
}

FString US47Night::SurfaceAt() const
{
	// main.ts surfaceAt: footsteps by what is underfoot, including the town and the road's stops.
	const FVector P = M->Player ? M->Player->Pos : FVector::ZeroVector;
	const FString A = Area();
	const bool bIn = M->World && M->World->Indoors(P);
	if (A == TEXT("room6")) return TEXT("carpet");
	if (A == TEXT("diner")) return bIn ? TEXT("tile") : M->TownLayer && M->TownLayer->Town->InTown(P.X, P.Z) ? M->TownLayer->Town->SurfaceAt(P.X, P.Z) : M->World && M->World->RoadStopAt(P) && FMath::Abs(P.X - ROAD_ORIGIN().X) <= S47RoadTerrain::HWY.Paved ? TEXT("concrete") : TEXT("dirt");
	if (A == TEXT("station01")) return bIn ? TEXT("wood") : TEXT("dirt");
	if (A != TEXT("saro")) return TEXT("dirt");
	if (M->Web && M->Web->Rect(TEXT("world.motel.zones[2]")).Contains(P)) return TEXT("carpet");
	if (M->Space != TEXT("yard")) return TEXT("tile");
	// EASTWING-SOUND-20261120: in the east wing, the room's floor: the lab's sheet vinyl, the slab everywhere else (never the yard's gravel)
	if (M->EastWing) { const int32 Room = M->EastWing->RoomOfPlayer(); if (Room >= 0) return FS47EastWingSound::Surface(Room); }
	if (P.Z > 64 && FMath::Abs(P.X + 24) < 6) return TEXT("concrete");   // the highway south and its shoulders
	return M->Player && M->Player->FloorY < -0.3 ? TEXT("dirt") : TEXT("concrete");
}

// ---------- the night's curve (story/curve.ts; FORSLAG.md, 20 October, item 1) ----------

bool US47Night::OneAtATime() const
{
	if (M && M->Evening && M->Evening->MealBusy()) return true;
	// one of the night's things is going: nothing else starts (the one-at-a-time rule; each of them
	// also waits for the others itself, as before)
	return NightGoing() || Is(Hooks.NinthQuiet);
}

bool US47Night::NightGoing() const
{
	if (M && M->HighwayUfo && M->HighwayUfo->Busy()) return true;
	// all of oneAtATime but the quiet round the ninth cow (that quiet is hers)
	return Is(Hooks.AbductionBusy) || (NightEvents && NightEvents->Running()) || Is(Hooks.RoadsideSilent) || (Hooks.TownEventsNow && Hooks.TownEventsNow() != TEXT("none"))
		|| Is(Hooks.RoofStepsBusy) || Is(Hooks.MotelTvBusy) || Is(Hooks.LineLightsOn) || FaceQuiet > 0 || Is(Hooks.ReelTapeBusy) || Is(Hooks.SaroDarkBusy)
		|| Is(Hooks.OfficePhoneBusy) || Is(Hooks.ArchiveBusy)
		// (the array put back on the schedule, until it has gone back)
		|| Is(Hooks.ArrayBackBusy)
		// (the shape at the end of the headlights, until the lights have reached it)
		|| Is(Hooks.CutoutPost)
		// (the truck on B, its count and a few seconds after)
		|| Is(Hooks.TruckBBusy)
		// (taken in the truck, from the pass over B to a few seconds after the waking)
		|| Is(Hooks.TruckTakenBusy)
		// (the recording walking where the player was taken)
		|| Is(Hooks.RecWalkBusy)
		// (the morning holding its breath in the diner)
		|| Is(Hooks.MorningBusy);
}

void US47Night::CurveStep(double Dt, bool bModal)
{
	const FString Ph = Phase();
	const bool bInDiner = Area() == TEXT("diner") && M->World && M->Player && M->World->Indoors(M->Player->Pos);
	FS47CurveIn In;
	In.Chapter = Ph; In.Clock = Clock(); In.bEveningTimeline = M->Story && M->Story->bEveningTimeline;
	// nothing during a cinematic, a panel, a call, Nora's room, or the diner and its map in chapter five
	In.bHeld = bModal || Cinematic() || (M->Audio && M->Audio->PhonePlaying()) || Area() == TEXT("room6") || (Ph == TEXT("ch5") && bInDiner);
	In.bExposed = Driving() || M->Space == TEXT("yard");
	In.bBusy = OneAtATime();
	In.bPeaking = Is(Hooks.AbductionBusy) || Is(Hooks.RoofStepsBusy) || Is(Hooks.RoadsideSilent) || FaceQuiet > 0 || Is(Hooks.ReelTapeBusy) || Is(Hooks.SaroDarkBusy)
		|| Is(Hooks.OfficePhoneRinging) || Is(Hooks.ArchivePeaking) || Is(Hooks.ArrayBackBusy) || Is(Hooks.TruckBPeaking) || Is(Hooks.RecWalkBusy);
	// a 47 that belongs to a place waits there for the player: the curve hurries for it
	In.bWaiting = Is(Hooks.MotelTvWaiting) || Is(Hooks.TownEventsWaiting);
	// (and the recording that could walk within sight)
	In.bWaitingScare = Is(Hooks.RecWalkWaiting);
	// chapter one's 47 is the story's own until it has come or its time is past (story/saroDark.ts),
	// and chapter two's is the archive's phone until it has come (story/archivePhone.ts)
	In.bKeep = (Ph == TEXT("ch1") && Is(Hooks.SaroDarkKeep)) || (Ph == TEXT("ch2") && Is(Hooks.ArchiveKeep));
	Curve->Update(Dt, In);
	if (M->Audio && M->Audio->Night.IsValid()) M->Audio->Night->Thin = Curve->Thin();
	if (Curve->bSign) CurveSign();
	SignFlick = FMath::Max(0.0, SignFlick - Dt); PostFlick = FMath::Max(0.0, PostFlick - Dt);
	Flashlight->Flicker(SignFlick > 0 ? 0.85 : 0, TEXT("curve"));
	Flashlight->Flicker(PostFlick > 0 ? 0.95 : 0, TEXT("post"));
	if (M->TownLayer) M->TownLayer->CurveStep(Dt);
}

void US47Night::CurveSign()
{
	// a sign where one can be had: driving, the radio slides under its static or the lights blink; on
	// foot outdoors with the flashlight on, it stutters
	FString What;
	if (Driving())
	{
		// NIGHT-TALLY-20261203 (s47.night.Seeded): the radio's slide or the dash, from the Hive's seed, the night and the minute; 0: FMath::FRand.
		// (how long the slide lasts stays FMath's: how it sounds, not what the night does)
		if (Hooks.CarRadioDrift && S47NightTally::Draw(S47NightTally::NightOfClock(Clock()), S47NightTally::SaltOf(S47NightTally::SaltCurveSign, int32(FMath::Fmod(FMath::Max(0.0, Clock()), 86400.0) / 60.0)), M->IsFreeform() && M->Freeform ? M->Freeform->Seed() : 0) < 0.65 && Hooks.CarRadioDrift(2.5 + FMath::FRand() * 2.5)) What = TEXT("radio");
		else if (M->World->Trouble.Kind() == ES47Trouble::None && M->World->Trouble.Start(ES47Trouble::Blink)) What = TEXT("dash");
	}
	else if (M->Space == TEXT("yard") && Flashlight->bHave && Flashlight->bOn) { SignFlick = 0.7 + FMath::FRand() * 0.7; What = TEXT("flashlight"); }
	if (!What.IsEmpty())
	{
		CurveSigns.Add({ What, JsRound(Clock()) });
		if (CurveSigns.Num() > 40) CurveSigns.RemoveAt(0);
		UE_LOG(LogS47Night, Display, TEXT("S47: curve sign %s"), *What);
	}
}

// ---------- the night's events (story/nightEvents.ts) ----------

FS47NightIn US47Night::NightIn(bool bOk)
{
	const FVector P = M->Player ? M->Player->Pos : FVector::ZeroVector;
	FS47Truck* Tr = M->World ? M->World->TruckHere() : nullptr;
	const bool bOut = Area() == TEXT("saro") ? M->Space == TEXT("yard") : !(M->World && M->World->Indoors(P));
	const bool bMoving = FVector::Dist(P, LastFoot) > 0.004; LastFoot = P;
	FS47NightIn S;
	S.bOk = bOk; S.Clock = Clock(); S.Cam = Camera(); S.bDriving = Driving();
	if (!S.bDriving) S.Foot = FS47NightIn::FFoot{ P, bOut, bMoving };
	// (the radio left on is the car radio's: without its port, no truck here to come back to)
	if (!S.bDriving && Tr && Hooks.CarRadioOn) S.Truck = FS47NightIn::FTruck{ Tr->Position, Hooks.CarRadioOn() };
	S.bRadio1420 = S.bDriving && Is(Hooks.Radio1420);
	if (Area() == TEXT("saro") && bOut && !S.bDriving && M->Web)
	{
		S.Saro = FS47NightIn::FSaro{ M->Web->Obj(TEXT("room.objs.phone")).WorldPosition(), M->Web->Obj(TEXT("room.objs.doorEast")).WorldPosition(), M->Web->DoorStates().FindRef(TEXT("east")) };
	}
	// (the silence is core/roadside.ts's: without it there is none to have)
	S.bSilenceFree = Hooks.RoadsideSilence && !Is(Hooks.RoadsideSilent) && !(M->Story && M->Story->Notes().ContainsByPredicate([](const FString& N) { return N.Contains(TEXT("No sound for 47 s")); }));
	return S;
}

FS47GlimpsesIn US47Night::GlimpseIn(bool bOk) const
{
	const FString A = Area();
	const bool bRoad = A == TEXT("road") || A == TEXT("diner");
	FS47Truck* Tr = Driving() ? M->World->TruckHere() : nullptr;
	FS47GlimpsesIn G;
	G.bOk = bOk;
	G.bHeld = M->bPausedByMenu || (M->UI && M->UI->Modal()) || Cinematic();
	G.Scene = A == TEXT("saro") ? TEXT("saro") : bRoad ? TEXT("road") : TEXT("");
	G.Cam = Camera();
	G.Clock = Clock();
	const FVector Ro = ROAD_ORIGIN();
	const AS47Web* Web = M->Web;
	if (bRoad) G.Ground = [Ro](double X, double Z) { return S47RoadTerrain::SurfaceY(X - Ro.X, Z - Ro.Z) + Ro.Y; };
	else G.Ground = [Web](double X, double Z) { return SaroFloorAt(Web, X, Z); };
	if (Tr && bRoad) G.Truck = FS47GlimpsesIn::FTruck{ Tr->Position, G.Cam.Forward };
	G.bFlashlight = Flashlight->bOn;
	G.Zoom = M->ZoomK; // (the closer look, main.ts zoomK: S47Phones.cpp)
	G.Lowness = M->Player ? M->Player->Sneak() : 0.; // PHOTO-SNEAK-20261130 (S47Sneak::LowAndDark)
	return G;
}

// ---------- what the night did, and whether it was seen (story/seen.ts) ----------

TOptional<FVector2D> US47Night::LocalOf(const FString& InArea, const FVector& P) const
{
	if (InArea == TEXT("saro")) return FVector2D(P.X, P.Z);
	if (InArea == TEXT("road") || InArea == TEXT("diner")) return FVector2D(P.X - ROAD_ORIGIN().X, P.Z - ROAD_ORIGIN().Z);
	if (InArea == TEXT("station01")) return FVector2D(P.X - STATION_AT().X, P.Z - STATION_AT().Z);
	if (InArea == TEXT("roswell") && M->World && M->World->OldRoad()) { const FVector O = M->World->OldRoad()->ToWorld(0, 0, 0); return FVector2D(P.X - O.X, P.Z - O.Z); }
	if (InArea == TEXT("room6")) return FVector2D(0, 0);
	return {};
}

TOptional<FVector2D> US47Night::MapOf(const FVector& P) const
{
	const FString A = Area();
	const TOptional<FVector2D> L = LocalOf(A, P);
	return L ? S47Lines::ToMap(A, L->X, L->Y) : TOptional<FVector2D>();
}

FString US47Night::LineHere(const FVector& P) const
{
	const FString A = Area();
	const TOptional<FVector2D> L = LocalOf(A, P);
	const TOptional<S47Lines::FOnLine> On = L ? S47Lines::LineAt(A, L->X, L->Y) : TOptional<S47Lines::FOnLine>();
	return On ? On->Line : FString();
}

FS47SeenRef US47Night::Saw(const FString& Kind, const FString& What, const FS47SawOpts& O)
{
	// write it down: where the player is, the thing's place (a world point of the area shown, or a map
	// point), the line it is on (the thing's, else the player's), and a watch for the looking (by
	// default three seconds on the thing; null: nothing to look at)
	const TOptional<FVector> At = O.At;
	const TOptional<FVector2D> Mp = O.Map ? O.Map : At ? MapOf(*At) : TOptional<FVector2D>();
	const FVector Me = PlayerAt();
	FString Line;
	if (O.Line) Line = *O.Line;
	else if (At) Line = LineHere(*At);
	else if (O.Map) { const TOptional<S47Lines::FOnLine> On = S47Lines::LineAt(TEXT("road"), O.Map->X, O.Map->Y); Line = On ? On->Line : FString(); }
	else Line = LineHere(Me);
	const FString Place = Driving() ? PlaceName(&Me) + TEXT(", in the truck") : PlaceName();
	const FS47SeenRef E = MakeShared<FS47SeenEntry>();
	E->Kind = Kind; E->What = What; E->Clock = JsRound(Clock()); E->Place = Place; E->Area = Area(); E->Line = Line;
	if (Mp) E->At = FVector2D(JsRound(Mp->X), JsRound(Mp->Y));
	TOptional<FS47SeenWatch> W;
	if (!(O.bNoWatch || (!At && !(O.Watch && O.Watch->Pos))))
	{
		FS47SeenWatch Wt = O.Watch ? *O.Watch : FS47SeenWatch();
		if (!Wt.Pos) Wt.Pos = [At] { return At; };
		W = Wt;
	}
	const TOptional<FVector> Now = W ? (W->Pos() ? W->Pos() : At) : At;
	if (O.bLookingSet) E->Looking = O.Looking;
	else if (W) E->Looking = Now.IsSet() && S47Facing(Camera(), *Now, W->Range.Get(300), W->Deg.Get(30));
	else E->Looking.Reset();
	return SeenLog->Add(E, W);
}

void US47Night::SawKey(const FString& K)
{
	// an event's key has just been added (story/townEvents.ts, nightEvents.ts, pasture.ts, motelTv.ts,
	// caliche.ts, the boy on the radio): the map's mark or the night event's count
	FString What;
	if (K.StartsWith(TEXT("mark:")))
	{
		// /^mark:([a-z0-9]+)@/
		const int32 AtSign = K.Find(TEXT("@"));
		const FString Mk = AtSign > 5 ? K.Mid(5, AtSign - 5) : FString();
		bool bOk = !Mk.IsEmpty();
		for (const TCHAR Ch : Mk) bOk &= (Ch >= 'a' && Ch <= 'z') || (Ch >= '0' && Ch <= '9');
		if (bOk) What = Mk;
	}
	else if (K == TEXT("ev:cows")) What = TEXT("cows2");
	else if (K.StartsWith(TEXT("ne:")))
	{
		// /^ne:([a-z]+)\d+$/
		int32 I = 3;
		while (I < K.Len() && K[I] >= 'a' && K[I] <= 'z') ++I;
		int32 J = I;
		while (J < K.Len() && FChar::IsDigit(K[J])) ++J;
		if (I > 3 && J > I && J == K.Len()) { const FString N = K.Mid(3, I - 3); What = N == TEXT("phone") ? FString(TEXT("roomphone")) : N; }
	}
	// (the eight seen without the nine first get the herd's mark too: one sighting, one line)
	if (What == TEXT("cows") && M->TownSeen.Contains(TEXT("ev:cows"))) return;
	// (the lights are written down when they come, the silence when it starts: seenStep)
	if (What.IsEmpty() || What == TEXT("lights") || What == TEXT("silence")) return;
	const TOptional<FVector> At = EventAt(What);
	const S47Lines::FMapPt* Place = S47Lines::PLACES().Find(What);
	FS47SawOpts O;
	O.At = At;
	if (!At && Place) O.Map = *Place;
	if (Place) O.Line = S47Lines::LineOfMark(What);
	if (!At) { O.bLookingSet = true; O.bNoWatch = true; }
	else { FS47SeenWatch W; W.Secs = 3; W.Range = EventRange(What, 120); O.Watch = W; }
	Saw(TEXT("event"), What, O);
}

TOptional<FVector> US47Night::EventAt(const FString& What) const
{
	// eventAt: where an event's thing is in the area shown, to see whether the player looks at it
	// (what is seen, and where what is heard comes from); unset for what is only heard down a line
	TOptional<FVector> At;
	auto ObjAt = [this](const TCHAR* Path) { return M->Web ? M->Web->Obj(Path).WorldPosition() : FVector::ZeroVector; };
	auto OnGroundAt = [this](const TCHAR* Kind, double Up) -> TOptional<FVector>
	{
		const S47Lines::FMapPt* Mp = S47Lines::PLACES().Find(Kind);
		const FString A = Area();
		const TOptional<FVector2D> L = Mp ? S47Lines::FromMap(A, Mp->X, Mp->Y) : TOptional<FVector2D>();
		if (!L) return {};
		const FVector O = A == TEXT("road") || A == TEXT("diner") ? ROAD_ORIGIN() : A == TEXT("station01") ? STATION_AT() : FVector::ZeroVector;
		FVector P(L->X + O.X, 1, L->Y + O.Z);
		// (world.groundUnder: the area's ground)
		P.Y = (A == TEXT("road") || A == TEXT("diner") ? S47RoadTerrain::SurfaceY(P.X - O.X, P.Z - O.Z) + O.Y : A == TEXT("station01") ? S47Legs::StationGroundAt(P.X, P.Z) : SaroFloorAt(M->Web, P.X, P.Z)) + Up;
		return P;
	};
	const FString A = Area();
	if (What == TEXT("cutout")) At = OnGroundAt(TEXT("cutout"), 0.9);
	else if (What == TEXT("car")) At = OnGroundAt(TEXT("car"), 0.9);
	else if (What == TEXT("lamps")) At = OnGroundAt(TEXT("lamps"), 5);
	else if (What == TEXT("cows") || What == TEXT("cows2")) At = OnGroundAt(TEXT("cows"), 1.2);
	else if (What == TEXT("tv")) { if (A == TEXT("saro")) At = ObjAt(TEXT("world.motel.tv.group")); }
	else if (What == TEXT("regular")) { const FS47Obj C = M->Web ? M->Web->Obj(TEXT("world.diner.objs.regularCup")) : FS47Obj(); if (C) At = C.WorldPosition(); }
	else if (What == TEXT("steps")) { const FVector S = NightEvents->StepsAt(); At = FVector(S.X, S.Y + 1, S.Z); }
	else if (What == TEXT("radio")) { if (const FS47Truck* Tr = M->World ? M->World->TruckHere() : nullptr) At = Tr->Position + FVector(0, 1.4, 0); }
	else if (What == TEXT("roomphone")) At = ObjAt(TEXT("room.objs.phone"));
	else if (What == TEXT("door")) At = ObjAt(TEXT("room.objs.doorEast"));
	if (What == TEXT("ninth") && A == TEXT("station01") && M->TownLayer && M->TownLayer->NinthModel->bNinthDown) At = M->TownLayer->NinthModel->NinthAt(TEXT("middle"));
	return At;
}

bool US47Night::Regular() const
{
	// !!ch5.s.regular
	return false; // (chapter five is gone, G2-20261119)
}

double US47Night::EventRange(const FString& What, double Else)
{
	/** How far off each event's thing can be looked at (metres). */
	static const TMap<FString, double> EVENT_RANGE = { { TEXT("ninth"), 30 }, { TEXT("cutout"), 60 }, { TEXT("car"), 60 }, { TEXT("lamps"), 250 }, { TEXT("cows"), 160 }, { TEXT("cows2"), 160 },
		{ TEXT("tv"), 10 }, { TEXT("regular"), 15 }, { TEXT("steps"), 20 }, { TEXT("radio"), 60 }, { TEXT("roomphone"), 45 }, { TEXT("door"), 40 } };
	const double* R = EVENT_RANGE.Find(What);
	return R ? *R : Else;
}

void US47Night::SeenSync()
{
	// where things stand now, without writing anything down (a night started or put back)
	Was.Glimpse = Glimpses->Up;
	Was.Calls = Calls->Count;
	Was.bRegular = Regular();
	// (the roof, the office's telephone, the archive, the array tipped, reel 047: S47Phones.cpp)
	if (M->Phones) M->Phones->SeenSync();
	if (M->SaroNight) M->SaroNight->SeenSync();
	// (the ones standing where the player was taken, the warning, taken in the truck, the one over you: S47Away.cpp)
	if (M->Away) M->Away->SeenSync();
	if (M->TownLayer) M->TownLayer->SeenSync();
}

void US47Night::SeenStep(double Dt)
{
	// the things that leave no key, written down as they change: the glimpses, the sounds out in the
	// dark, the regular's cup (chapter five). (The cutout, the records and the walk where the player was
	// taken, the roadside's car and silence, the time away and the one over you, the dishes following,
	// the steps on the roof, the lights on B, Earl's reel, SARO dark and its figure, the office's
	// telephone, the archive's phone and the array tipped, reel 047, the array put back, the last mile,
	// THE EVENT and the third one are written by the layers that have their modules, below.)
	if (bSeenQuiet) return;
	if (Glimpses->Up != Was.Glimpse)
	{
		const TOptional<FVector> At = Glimpses->Where();
		if (!Glimpses->Up.IsEmpty() && At)
		{
			TWeakPtr<FS47Glimpses> G = Glimpses;
			FS47SawOpts O; O.At = At;
			FS47SeenWatch W; W.Pos = [G] { const TSharedPtr<FS47Glimpses> P = G.Pin(); return P ? P->Where() : TOptional<FVector>(); }; W.Secs = 60; W.Deg = 25; W.Range = 320;
			O.Watch = W;
			Saw(TEXT("glimpse"), Glimpses->Up, O);
		}
		Was.Glimpse = Glimpses->Up;
	}
	if (Calls->Count != Was.Calls)
	{
		Was.Calls = Calls->Count;
		if (Calls->Last)
		{
			FS47SawOpts O; O.At = Calls->Last->At;
			FS47SeenWatch W; W.Secs = 8; W.Range = 160; O.Watch = W;
			Saw(TEXT("call"), Calls->Last->Name, O);
		}
	}
	// the regular's cup: coffee poured for an empty stool at the end of the diner's counter (story/Chapter5.ts,
	// event 11), looked at if the eyes went to the cup
	if (Regular() != Was.bRegular)
	{
		if (Regular())
		{
			const TOptional<FVector> At = EventAt(TEXT("regular"));
			FS47SawOpts O; O.At = At;
			if (!At) if (const S47Lines::FMapPt* P = S47Lines::PLACES().Find(TEXT("regular"))) O.Map = *P;
			O.Line = S47Lines::LineOfMark(TEXT("regular"));
			if (At) { FS47SeenWatch W; W.Secs = 3; W.Range = EventRange(TEXT("regular"), 120); O.Watch = W; }
			else O.bNoWatch = true;
			Saw(TEXT("event"), TEXT("regular"), O);
		}
		Was.bRegular = Regular();
	}
	// the steps on the roof, the office's telephone, the archive's phone, the array tipped, reel 047 (S47Phones.cpp)
	if (M->TownLayer) M->TownLayer->SeenStep();
	if (M->Phones) M->Phones->SeenStep();
	// (the recording's walk, the dishes that follow, the lights on B, Earl's reel, SARO dark and its
	// figure, reel 047, the array put back: S47SaroNight.cpp)
	if (M->SaroNight) M->SaroNight->SeenStep();
	// the ones standing where the player was taken, the warning, taken in the truck, the one over you (S47Away.cpp)
	if (M->Away) M->Away->SeenStep();
	SeenLog->Update(Dt, Camera());
}

// ---------- step() ----------

void US47Night::FlashlightStep(double Dt)
{
	// Freeform only: the lamp has a battery. It charges slowly while the lamp is off and the player is indoors at SARO.
	// M7 (C): on the station's power: with the feeder down and no generator running, the charger on the shelf is dark too.
	Flashlight->bDrains = M->IsFreeform();
	Flashlight->bCalm = M->Flow && M->Flow->bCalmFlash; // NIGHT-20261110: reduced flicker also softens the weak cell
	// FLASHLIGHT-20261124 (s47.light.Flashlight): which lamp is in hand, from the kit and the bench (the two-cell flashlight in the Story)
	{
		const FS47FreeformSession* F = M->IsFreeform() && M->Freeform ? M->Freeform.Get() : nullptr;
		Flashlight->Grade = F && F->HasKit(TEXT("lamp_6v")) ? 1 : 0;
		Flashlight->bPack = Flashlight->Grade >= 1 && F && F->Field.IsValid() && F->Field->Workshop().IsBuilt(TEXT("lamp_pack"));
	}
	if (!Flashlight->bOn) Flashlight->bChargeLit = false;
	if (Flashlight->bDrains && Flashlight->bHave && (!Flashlight->bOn || Flashlight->bChargeLit) && M->Mode == EMode::Play && !M->bPausedByMenu && !Modal()
		&& M->Space == TEXT("room") && Area() == TEXT("saro") && Flashlight->BatteryLevel() < 1 && (!M->Freeform || M->Freeform->HasPowerForReactiveLight()))
		Flashlight->Charge(Dt / FS47Flashlight::ChargeSeconds);
	// (held: the pause menu or a panel open; the battery is not used then, as the charger above does not charge)
	const bool bLampOff = M->Mode != EMode::Play || Driving() || Cinematic(), bLampHeld = M->bPausedByMenu || Modal();
	Flashlight->Update(Dt, M->T, Camera(), bLampOff, bLampHeld);
	// MOTHS-SAME-20261115: a few moths near a lit beam drift into it; only a beam the player can see (not in the truck, a cinematic, pause or a panel)
	S47Moths::NoteBeam(Flashlight->bOn && !bLampOff && !bLampHeld);
	if (Flashlight->bDrains && Flashlight->TakeSwapDone())
	{
		// N1110: the swap ran its time: the spare is spent now, not before, and the lamp comes on
		const TSharedPtr<FS47FreeformWorld> Field = M->IsFreeform() && M->Freeform ? M->Freeform->Field : nullptr;
		if (Field.IsValid() && Field->Consume(TEXT("cell")))
		{
			Flashlight->Refill();
			Flashlight->bOn = true;
			if (M->UI) M->UI->Toast(TEXT("A fresh cell is in. The lamp is bright again."), 3);
		}
	}
	if (Flashlight->bDrains && M->Mode == EMode::Play && M->UI)
	{
		const int32 Notice = Flashlight->TakeNotice();
		// D45-20261110: each says where it charges and where cells are sold
		if (Notice == 1) M->UI->Toast(TEXT("The flashlight is getting weak. ") + S47NightFlashlight::Help(M), 5);
		else if (Notice == 3) M->UI->Toast(TEXT("The flashlight is flickering: about an hour of light left. ") + S47NightFlashlight::Help(M), 6); // CRIT-D254
		else if (Notice == 2) M->UI->Toast(TEXT("The flashlight battery is dead. ") + S47NightFlashlight::Help(M), 5);
	}
}

void US47Night::Step(double Dt)
{
	if (M->IsFreeform()) return;
	if (M->Mode != EMode::Play) return;
	const bool bModal = Modal();
	// the print with the face has come up (core/album.ts): said once, when nothing else holds the player
	if (FaceQuiet > 0) FaceQuiet -= Dt;
	if (!bModal && !Cinematic())
	{
		if (const FS47AlbumShot* Up = Album->FaceUp(Clock())) { M->UI->Toast(FString::Printf(TEXT("The print from %s has come up."), *S47Text::ClockText(Up->Clock, false)), 3.6f); RequestAutosave(); }
	}
	// what the night did, before it moves on (story/seen.ts): what came in the last step, and the
	// camera on what is still there
	SeenStep(Dt);
	// the night's one curve, before the night's things ask it (story/curve.ts)
	CurveStep(Dt, bModal);
	// A reserved road passage owns the spectacle. No competing random start is
	// consumed while it is running; scene lighting and driving still tick in Main.
	if (M->HighwayUfo && M->HighwayUfo->Busy()) return;
	if (M->TownLayer) M->TownLayer->RoadsideStep(Dt, bModal);
	const bool bSilent = Is(Hooks.RoadsideSilent);
	FS47CallsWhen W;
	W.bOk = !bModal && !Cinematic() && !Driving() && Flashlight->bHave && Flashlight->bOn && M->Space == TEXT("yard") && Dawn() < 0.3 && !bSilent && !Is(Hooks.ArrayBackBusy);
	W.Cam = Camera();
	TWeakPtr<FS47Flashlight> Fl = Flashlight;
	W.Flicker = [Fl](double K) { if (const TSharedPtr<FS47Flashlight> F = Fl.Pin()) F->Flicker(K); };
	TWeakObjectPtr<US47Audio> Au = M->Audio;
	W.Hush = [Au](double Secs) { if (Au.IsValid() && Au->Night.IsValid()) Au->Night->Hush(Secs); };
	W.May = Curve->May(TEXT("call")); W.Pace = Curve->Pace(TEXT("call"));
	Calls->Update(Dt, W);
	if (M->TownLayer) M->TownLayer->TownStep(Dt, bModal);
	const bool bTownNone = !Hooks.TownEventsNow || Hooks.TownEventsNow() == TEXT("none");
	// one thing at a time: not while the town has one of its own going
	const bool bNightOk = !bModal && !Cinematic() && At(TEXT("ch1")) && Phase() != TEXT("ch6") && Dawn() < 0.3 && !bSilent && !Is(Hooks.AbductionBusy) && bTownNone && !Is(Hooks.RoofStepsBusy)
		&& !Is(Hooks.ReelTapeBusy) && !Is(Hooks.OfficePhoneBusy) && !Is(Hooks.ArrayBackBusy) && !Is(Hooks.ArchiveBusy);
	FS47NightIn In = NightIn(bNightOk);
	In.May = Curve->May(TEXT("event")); In.MayLong = Curve->May(TEXT("long")); In.Pace = Curve->Pace(TEXT("event"));
	NightEvents->Update(Dt, In);
	// the field book, the steps on the roof, the archive's phone after them (S47Phones.cpp)
	if (M->Phones) M->Phones->StepNight(Dt, bNightOk);
	// 02:29: SARO goes dark (story/saroDark.ts), and Hondo's telex where the night never went dark
	if (M->SaroNight) M->SaroNight->StepDark(Dt, bModal);
	// the cutouts (S47TownLayer)
	if (M->TownLayer) M->TownLayer->CutoutsStep(Dt, bModal);
	// the flashlight flickers near the strange events: through the silence on the shoulder, while a
	// figure stands at the edge of the view, while the town's lamps go out or its payphone rings
	Flashlight->Flicker(bSilent ? 0.4 : 0, TEXT("silence"));
	Flashlight->Flicker(!Glimpses->Up.IsEmpty() ? 0.3 : 0, TEXT("glimpse"));
	Flashlight->Flicker(!bTownNone && Area() == TEXT("diner") ? 0.35 : 0, TEXT("town"));
	FS47GlimpsesIn G = GlimpseIn(!bModal && !Cinematic() && At(TEXT("ch1")) && Phase() != TEXT("ch6") && Dawn() < 0.3 && !bSilent && !Is(Hooks.AbductionBusy) && !Is(Hooks.SaroDarkBusy) && !Is(Hooks.ArrayBackBusy));
	G.May = Curve->May(TEXT("glimpse")); G.Pace = Curve->Pace(TEXT("glimpse"));
	// HIVE-AUTHOR-20261203 (s47.hive.Author): in Freeform the hive's plan opens or closes the glimpses tonight
	if (M->Freeform && M->Freeform->RulesLive() && !S47HiveAuthor::Opens(S47HiveAuthor::DGlimpse, FS47FreeformSession::NightOf(M->Freeform->Clock()))) G.May = false;
	Glimpses->Update(Dt, G);
	// the lights on B (story/lineLights.ts)
	if (M->SaroNight) M->SaroNight->StepLights(Dt, bModal);
	// eventsOnB, the ninth, the diner's morning (S47TownLayer)
	if (M->TownLayer) { M->TownLayer->EventsOnB(Dt, bModal); M->TownLayer->NinthStep(Dt, bModal); M->TownLayer->MorningStep(Dt, bModal); }
	// no stars where the dishes point (S47Away.cpp)
	if (M->Away) M->Away->StepHole(Dt, bModal);
	// the thread nobody tied, the office's telephone (S47Phones.cpp)
	if (M->Phones) M->Phones->StepLate(Dt, bModal);
	// the truck on B, taken in the truck, the time away and the corner clock (S47Away.cpp)
	if (M->Away) M->Away->StepLate(Dt, bModal);

	// the log, for the tests and the screenshot runs
	if (Calls->Count != CallsLogged && Calls->Last)
	{
		CallsLogged = Calls->Count;
		UE_LOG(LogS47Night, Display, TEXT("S47: call %s at %.0f m, %.0f degrees round"), *Calls->Last->Name, Calls->Last->Dist, FMath::RadiansToDegrees(Calls->Last->Off));
	}
	if (Glimpses->Up != GlimpseLogged)
	{
		GlimpseLogged = Glimpses->Up;
		UE_LOG(LogS47Night, Display, TEXT("S47: glimpse %s"), GlimpseLogged.IsEmpty() ? TEXT("gone") : *(TEXT("at ") + GlimpseLogged));
	}
	// the recording's walk and the dishes that follow (the time away's block), the corner clock in
	// seconds (S47SaroNight.cpp; the array put back on the schedule was stepped before the time away)
	if (M->SaroNight) M->SaroNight->StepLate(Dt, bModal);
}

// ---------- the saves (main.ts startGame, leavePlay, toTitle, writeSave) ----------

void US47Night::Restore(const S47J::FObj& State)
{
	Flashlight->bHave = S47J::Bool(State, TEXT("flashlight")); Flashlight->bOn = false; Flashlight->bUvFilter = false;
	// (the battery is kept only in Freeform's saves; an older case or the Story's has none and starts full)
	Flashlight->SetBattery(S47J::Num(State, TEXT("flashlightBattery"), 1.0));
	// what was seen in that night, and nothing written down while it is put back (story/seen.ts)
	bSeenQuiet = true;
	const TArray<TSharedPtr<FJsonValue>>* Seen = nullptr;
	SeenLog->Restore(State.IsValid() && State->TryGetArrayField(TEXT("seen"), Seen) ? Seen : nullptr);
	// where the night's curve was (a case without one goes on after a short quiet; a save from the
	// prologue, which keeps no case yet, gets the plain ten minutes when chapter one begins)
	Curve->Restore(S47J::Obj(State, TEXT("curve")), S47J::Has(State, TEXT("case")));
	M->TownSeen.Clear();
	for (const FString& Id : S47J::Strs(State, TEXT("town"))) M->TownSeen.Add(Id);
	if (M->TownLayer) M->TownLayer->ResetTown();
	Glimpses->Reset();
	if (M->TownLayer) M->TownLayer->ResetCutouts();
	NightEvents->Reset();
	// recWalk.reset(); stationTaken.reset() (chapter three's), as main.ts has them before abduction.restore:
	// the walk gives back the one standing it has before the time away makes its figures again
	if (M->SaroNight && M->SaroNight->RecWalk.IsValid()) M->SaroNight->RecWalk->Reset();
	// truckTaken.reset, the odometer, abduction.restore, truckB.reset, starHole.reset (S47Away: before the
	// thread's reset, which counts the times away)
	if (M->Away) M->Away->Restore(State);
	// lineLights.reset (townSeen back), saroDark.halt (S47SaroNight; its recWalk.reset finds nothing walking now)
	if (M->SaroNight) M->SaroNight->Restore(State);
	if (M->TownLayer) M->TownLayer->ResetPastureTv();
	if (M->Phones) M->Phones->Restore();
	if (M->TownLayer) M->TownLayer->ResetNinthMorning();
	if (M->Phones) M->Phones->RestoreThread();
	Album->Restore(S47J::Obj(State, TEXT("album")));   // the free frames of the night that was saved, or none
	FaceQuiet = 0;
	CurveSigns.Reset();
}

void US47Night::Restored()
{
	SeenSync();
	bSeenQuiet = false;
}

void US47Night::Leave(bool bTitle)
{
	if (!bTitle) { NightEvents->Reset(); bSeenQuiet = true; }
	S47Moths::NoteBeam(false); // the beam flag is a static global: no stale lit beam after the session
	Curve->Restore(nullptr, false);
}

void US47Night::Save(const S47J::FObj& State) const
{
	S47J::Set(State, TEXT("flashlight"), Flashlight->bHave);
	if (M->IsFreeform()) S47J::Set(State, TEXT("flashlightBattery"), Flashlight->BatteryLevel());
	S47J::Set(State, TEXT("town"), M->TownSeen.Array());
	State->SetArrayField(TEXT("seen"), SeenLog->Data());
	S47J::Set(State, TEXT("curve"), Curve->Data());
	S47J::Set(State, TEXT("album"), Album->SaveData());
}

// ---------- the developer menu's, for the tests ----------

void US47Night::TestFlags()
{
	// -S47Night=<event id>: one of the night's events now, as the developer menu's "Night event: <id>"
	// (steps, knocks, radio, bulletin, phone, door; the silence is the roadside's); -S47Call: a sound out
	// in the dark (the flashlight given and switched on); -S47Glimpse[=<spot>]: the figure at a spot in
	// the view now; -S47Light: the flashlight on; -S47Curve=<phase>|free: the curve forced; -S47Album[=face]:
	// a free frame now (the field camera given), with the face if asked
	const TCHAR* Cmd = FCommandLine::Get();
	FString Ev, Spot, Ph, Al;
	const bool bEv = FParse::Value(Cmd, TEXT("S47Night="), Ev), bCall = FParse::Param(Cmd, TEXT("S47Call")), bLight = FParse::Param(Cmd, TEXT("S47Light"));
	const bool bGlimpse = FParse::Value(Cmd, TEXT("S47Glimpse="), Spot) || FParse::Param(Cmd, TEXT("S47Glimpse"));
	const bool bCurve = FParse::Value(Cmd, TEXT("S47Curve="), Ph);
	const bool bAlbum = FParse::Value(Cmd, TEXT("S47Album="), Al) || FParse::Param(Cmd, TEXT("S47Album"));
	if (!(bEv || bCall || bLight || bGlimpse || bCurve || bAlbum) || !M->Web) return;
	TWeakObjectPtr<US47Night> Self = this;
	FTimerHandle H;
	M->Web->GetWorldTimerManager().SetTimer(H, [Self, Ev, bEv, bCall, bLight, bGlimpse, Spot, bCurve, Ph, bAlbum, Al]
	{
		if (!Self.IsValid()) return;
		US47Night* N = Self.Get();
		if (bLight || bCall) { N->Flashlight->bHave = true; N->Flashlight->bOn = true; UE_LOG(LogS47Night, Display, TEXT("S47: flashlight on")); }
		if (bCurve)
		{
			if (Ph == TEXT("free")) N->Curve->bFree = true;
			else UE_LOG(LogS47Night, Display, TEXT("S47: curve %s: %s"), *Ph, N->Curve->Force(Ph, Ph == TEXT("build") ? 0.5 : 0) ? TEXT("forced") : TEXT("only from chapter one to five"));
		}
		if (bEv) UE_LOG(LogS47Night, Display, TEXT("S47: night event %s %s"), *Ev, N->NightEvents->Now(Ev, N->NightIn(true)) ? TEXT("started") : TEXT("not here"));
		if (bCall) { N->Calls->Now(); UE_LOG(LogS47Night, Display, TEXT("S47: a call asked for")); }
		if (bGlimpse)
		{
			static const TCHAR* SPOT_IDS[] = { TEXT("control-window-west"), TEXT("control-window-east"), TEXT("control-corner"), TEXT("wing-corner"), TEXT("S-11"), TEXT("S-14"), TEXT("S-19"), TEXT("S-22"), TEXT("town-south"), TEXT("town-mast"), TEXT("town-west"), TEXT("diner-west"), TEXT("diner-north"), TEXT("shoulder") };
			bool bUp = false;
			const FS47GlimpsesIn G = N->GlimpseIn(true);
			if (!Spot.IsEmpty()) bUp = N->Glimpses->Now(G, Spot);
			else for (const TCHAR* Id : SPOT_IDS) if ((bUp = N->Glimpses->Now(G, Id))) break;
			UE_LOG(LogS47Night, Display, TEXT("S47: glimpse asked for: %s"), bUp ? *N->Glimpses->Up : TEXT("nowhere in the view"));
		}
		if (bAlbum && N->M->FieldCamera)
		{
			N->M->FieldCamera->bHave = true;
			// (face, ghost, open: joined with '+', the command line stops a value at a comma)
			if (Al.Contains(TEXT("face"))) N->Album->bForceFace = true;
			if (Al.Contains(TEXT("ghost"))) N->Album->bForceGhost = true;
			const FS47AlbumShot S = N->Album->Expose();
			if (N->Album->Last) UE_LOG(LogS47Night, Display, TEXT("S47: album names %s, odd %s, mean %.1f, %.0f ms%s%s"), *FString::Join(N->Album->Last->Names, TEXT(", ")), *FString::Join(N->Album->Last->Odd, TEXT(" ")),
				N->Album->Last->Mean, N->Album->Last->Ms, N->Album->Last->bFace ? TEXT(", the face") : TEXT(""), N->Album->Last->bGhost ? TEXT(", someone on the film") : TEXT(""));
			// -S47AlbumDump=<dir>: the print as the save holds it, for a look
			FString Dir;
			TArray<uint8> Jpeg;
			if (FParse::Value(FCommandLine::Get(), TEXT("S47AlbumDump="), Dir) && FBase64::Decode(S.Url.Mid(S.Url.Find(TEXT(",")) + 1), Jpeg))
			{
				FFileHelper::SaveArrayToFile(Jpeg, *(Dir / S.Id.Replace(TEXT("@"), TEXT("_")) + TEXT(".jpg")));
			}
			// the album's page in the notebook, the print still coming up
			if (Al.Contains(TEXT("open")) && N->M->Flow) { N->M->UI->NotebookAt(TEXT("photos")); N->M->Flow->OpenNotebook(); UE_LOG(LogS47Night, Display, TEXT("S47: album opened, %s"), *S.Id); }
		}
	}, 3.0f, false);
}

bool US47Night::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s night: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// Grounds.floorAt: the floors, the ground, the ramp half way, the array, the motel
	// The authored asphalt is 8 cm below the porch. With V2 disabled the original flat court remains.
	const double MotelCourtY = S47Geo::MOTEL_AT().Y - (FMath::IsFinite(FS47MotelV2::FloorAt(-40, 680)) ? 0.08 : 0.0);
	Check(SaroFloorAt(nullptr, 0, 0) == 0 && FMath::IsNearlyEqual(SaroFloorAt(nullptr, 9.8, 14.5), GROUND * 0.5, 1e-9) && SaroFloorAt(nullptr, -12, -208) == GROUND && FMath::IsNearlyEqual(SaroFloorAt(nullptr, -40, 680), MotelCourtY),
		TEXT("the ground under SARO's scene"));
	{ // GHOST-FREEFORM-20261205: in Freeform, on foot out of doors in a known scene, the ground function is there; the cvar at 0 takes it away
		const TFunction<double(double, double)> Flat = [](double, double) { return 0.0; };
		const bool bOn = FreeformGhostGround(true, true, false, Flat) && FreeformGhostGround(true, true, false, Flat)(3, 4) == 0.0;
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.photo.GhostFreeform"));
		const int32 Was = Cv ? Cv->GetInt() : 1;
		bool bOffOk = true, bSkipped = false;
		if (Cv) { Cv->Set(0, ECVF_SetByCode); if (Cv->GetInt() == 0) { bOffOk = !FreeformGhostGround(true, true, false, Flat); Cv->Set(Was, ECVF_SetByCode); } else bSkipped = true; }
		if (bSkipped) { Lines.Add(TEXT("ok night: ghost ground: the cvar could not be set here, the 0 check is skipped")); UE_LOG(LogTemp, Display, TEXT("S47: night self-test: s47.photo.GhostFreeform did not change on Set, skipped")); }
		Check(Was == 0 || bOn, TEXT("Freeform ghost ground: with s47.photo.GhostFreeform 1 the ground function is not null"));
		Check(bOffOk && !FreeformGhostGround(false, true, false, Flat) && !FreeformGhostGround(true, false, false, Flat) && !FreeformGhostGround(true, true, true, Flat), TEXT("Freeform ghost ground: none with the cvar 0, in an unknown scene, indoors or driving"));
	}
	// the townSeen key set writes a fresh key down once
	FS47TownSeen T;
	TArray<FString> Fresh;
	T.OnFresh = [&Fresh](const FString& K) { Fresh.Add(K); };
	T.Add(TEXT("ne:steps1")); T.Add(TEXT("ne:steps1")); T.Add(TEXT("mark:cows@12000"));
	Check(Fresh.Num() == 2 && T.Contains(TEXT("mark:cows@12000")), TEXT("a key is written down once, when it is fresh"));
	// and each module of the night's layer
	bOk &= S47Seen::SelfTest(Lines);
	bOk &= S47Lines::SelfTest(Lines);
	bOk &= FS47NightCurve::SelfTest(Lines);
	bOk &= FS47NightEvents::SelfTest(Lines);
	bOk &= FS47NightCalls::SelfTest(Lines);
	bOk &= FS47Glimpses::SelfTest(Lines);
	bOk &= S47AlienAIRisk::SelfTest(Lines); // ALIEN-AI-RISK-20261120: a hidden player, two sounds at once, two hidden routes
	bOk &= S47AlienProfile::SelfTest(Lines); // ALIEN-PROFILE-20261123: the figures' one profile table, the same play on the cards
	bOk &= S47AlienSense::SelfTest(Lines); // ALIEN-SENSE-20261123: the shared perception tick, the owners' own senses to the bit
	bOk &= FS47Flashlight::SelfTest(Lines);
	// M7 (C): the lamp's battery is a pressure: half a night lit (FS47FreeformSession's night is 2700 s), a quarter hour on the charger
	Check(FS47Flashlight::RunSeconds >= 1200 && FS47Flashlight::RunSeconds <= 1500 && FS47Flashlight::ChargeSeconds >= 600 && FS47Flashlight::ChargeSeconds <= 1200,
		FString::Printf(TEXT("M7: the flashlight runs %.0f s lit and charges in %.0f s at SARO, on station power"), FS47Flashlight::RunSeconds, FS47Flashlight::ChargeSeconds));
	// D45-20261110 (Tom: where is the charger?): the dead lamp's words name the charger and where cells are sold; without a world the old rule
	Check(S47NightFlashlight::Help(nullptr).Contains(TEXT("indoors at SARO")) && S47NightFlashlight::Help(nullptr).Contains(TEXT("Feed & Seed")) && FS47FreeformWorld::FlashlightHelpFor(true).Contains(TEXT("hall dresser")),
		TEXT("D45: the flashlight's toasts say where it charges (the hall dresser's charger) and where dry cells are sold"));
	bOk &= S47FilmFace::SelfTest(Lines);
	bOk &= FS47Album::SelfTest(Lines);
	{
		// WORLD-04 (22 November): the wall watch's comparison and Bilde16's hole (finishes drawn without the room's paint), by name
		FString Why;
		const bool bWatch = S47SaroWallWatch::SelfTest(Why);
		Check(bWatch, bWatch ? FString(TEXT("WORLD-04: the SARO wall watch sees a change across Rest and calls Bilde16's hole by what hides it")) : TEXT("WORLD-04: SARO wall watch: ") + Why);
	}
	return bOk;
}
