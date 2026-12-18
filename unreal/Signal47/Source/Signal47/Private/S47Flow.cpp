#include "S47Flow.h"
#include "S47FlowInternal.h"

DEFINE_LOG_CATEGORY(LogS47Flow);

// MENU-SHOTS-20261202 (C6c UI/menu switches burned in; CVarMenuShotsCams kept for tuning)
static TAutoConsoleVariable<FString> CVarMenuShotsCams(TEXT("s47.ui.MenuShotsCams"), TEXT(""), TEXT("Title, for tuning: 'fx fy fz lx ly lz fov inside;...' replaces the built-in shots (three.js metres); empty: built in."), ECVF_Default);
namespace S47MenuTallSaveLocal
{
	constexpr double MtsPostM = 2.5; // a post every 2.5 m along the array's fence (S47ArrayFence)
	struct FMtsWhere { bool bShow = false; bool bOwnFront = false; double FrontM = 0; };
	// pure: bSave a save exists, Night its Freeform night (0: not a Freeform save), bTaken a taking in it, bCapture the capture run
	FMtsWhere MtsFor(bool bSave, int32 Night, bool bTaken, bool bCapture)
	{
		FMtsWhere W;
		if (!bCapture && (!bSave || bTaken)) return W;
		W.bShow = true;
		const int32 N = FMath::Max(1, Night);
		if (N >= 22) { W.bOwnFront = true; return W; } // inside the fence (MenuTallWatchAt front)
		const int32 Week = FMath::Clamp((N - 1) / 7 + 1, 1, 3);
		W.FrontM = -MtsPostM * double(4 - Week); // beyond the fence: -7.5 m, -5 m, -2.5 m
		return W;
	}
	int32 MtsNightOf(const FString& Chapter)
	{
		const int32 At = Chapter.Find(TEXT("DAY "), ESearchCase::CaseSensitive);
		return At == INDEX_NONE ? 0 : FMath::Max(0, FCString::Atoi(*Chapter.Mid(At + 4)));
	}
	// the place's depth the save wants (Max: the default front) and the one used (a post nearer when nowhere to stand)
	double GMtsWant = TNumericLimits<double>::Max(), GMtsFront = TNumericLimits<double>::Max();
	bool GMtsShow = true;
	double GMtsReadAt = -1.;
}
static bool GMenuShotInside = false;
bool S47MenuShots::Inside() { return GMenuShotInside; }

namespace S47FlowUiPrefs
{
	void Load(const S47J::FObj& Store, bool bLargeText, float& OutScale, float& OutEdge)
	{
		S47Style::SetUiScale(float(S47J::Num(Store, TEXT("uiScale"), bLargeText ? 1.5 : 1.0)));
		S47Style::SetScreenEdge(float(S47J::Num(Store, TEXT("screenEdge"), 0.0)));
		OutScale = S47Style::UiScale();
		OutEdge = S47Style::ScreenEdge();
	}
}

namespace
{
	FString StorePath() { return FPaths::ProjectSavedDir() / TEXT("SaveGames") / TEXT("settings.json"); }

	// A test flag on the command line: any -S47... but the switches Tom's launchers pass to play (TITLE-DEFAULT-20261117: a start
	// with a building switch and no -S47Title went straight into the old Story night at 23:41; Story is gone, a player start shows the title).
	// LOOK86-20261117: -S47Look86 is the look for a normal game; its picture tour -S47Look86Views is a test flag.
	bool PlayerSwitch(const FString& Tok)
	{
		static const TCHAR* const Player[] = { TEXT("-S47Title"), TEXT("-S47Picture"), TEXT("-S47Quality"), TEXT("-S47FarmV2"),
			TEXT("-S47PulseCause"), TEXT("-S47DevWaves=play"), TEXT("-S47Look86"), TEXT("-S47Bumper"), TEXT("-S47NoBumper") };
		for (const TCHAR* P : Player) if (Tok.StartsWith(P, ESearchCase::CaseSensitive)) return !Tok.StartsWith(TEXT("-S47Look86Views"), ESearchCase::CaseSensitive);
		return false;
	}
	bool HasTestFlag()
	{
		const TCHAR* S = FCommandLine::Get();
		FString Tok;
		while (FParse::Token(S, Tok, false))
		{
			if (Tok.StartsWith(TEXT("-S47")) && !PlayerSwitch(Tok)) return true;
		}
		return false;
	}
}

namespace S47FlowLocal
{
	bool SmokeTest() { return FParse::Param(FCommandLine::Get(), TEXT("S47SmokeTest")); }

	// MERGEGATE-BATCH-E-20261115: an automated run (any -S47...Test, -S47GraphicsReview=, -S47ShotStills=, -S47SmokeTest):
	// the window losing the focus (someone using the computer, a stream started) must not pause it, or the run stands still
	bool AutomatedRun()
	{
		static const bool bAutomated = []
		{
			// M1 proof 22 Nov: an -unattended run nobody plays (the natural multi-night runs) sat on the pause menu at day 1 08:00 for
			// 80 minutes after the window lost the focus; Tom's game is never started -unattended.
			if (FApp::IsUnattended()) return true;
			const TCHAR* S = FCommandLine::Get();
			FString Tok;
			while (FParse::Token(S, Tok, false))
			{
				if (!Tok.StartsWith(TEXT("-S47"))) continue;
				const FString Name = Tok.Left(Tok.Find(TEXT("=")) == INDEX_NONE ? Tok.Len() : Tok.Find(TEXT("=")));
				// VEHICLE-VIEWS-20261118: and the picture tours (-S47...Views), whose window is on the left screen and may never have the focus
				if (Name.EndsWith(TEXT("Test")) || Name.EndsWith(TEXT("Views")) || Name == TEXT("-S47GraphicsReview") || Name == TEXT("-S47ShotStills")) return true;
			}
			return false;
		}();
		return bAutomated;
	}

	// FULLSCREEN-MOUSE-20261123 (review of 78da4d528): the pointer's input is not watched or set again in an automated run, which keeps
	// its own input state (the -S47MenuPointer... runs set and read it themselves; -S47MenuPointerPauseQuit= also runs alone, a name
	// AutomatedRun does not know)
	bool PointerSpared()
	{
		if (SmokeTest() || AutomatedRun()) return true;
		const TCHAR* S = FCommandLine::Get();
		FString Tok;
		while (FParse::Token(S, Tok, false)) if (Tok.StartsWith(TEXT("-S47MenuPointer"), ESearchCase::CaseSensitive)) return true;
		return false;
	}

}

// ---------- the store (main.ts store: the settings, kept on this device) ----------

void US47Flow::LoadStore()
{
	FString Text;
	Store = FFileHelper::LoadFileToString(Text, *StorePath()) ? S47J::Read(Text) : S47J::FObj();
	if (!Store.IsValid()) Store = S47J::New();
}

void US47Flow::StoreSet(const TCHAR* K, const TSharedPtr<FJsonValue>& V)
{
	Store->SetField(K, V);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(StorePath()), true);
	FFileHelper::SaveStringToFile(S47J::Write(Store, true), *StorePath(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
void US47Flow::StoreSet(const TCHAR* K, double V) { StoreSet(K, MakeShared<FJsonValueNumber>(V)); }
void US47Flow::StoreSet(const TCHAR* K, bool V) { StoreSet(K, MakeShared<FJsonValueBoolean>(V)); }
void US47Flow::StoreSet(const TCHAR* K, const FString& V) { StoreSet(K, MakeShared<FJsonValueString>(V)); }

UWorld* US47Flow::GameWorld() const { return M && M->Hud ? M->Hud->GetWorld() : nullptr; }

// ---------- boot ----------

void US47Flow::Init(US47Main* InM)
{
	M = InM;
	M->InitRadio();
	LoadStore();
	Saves.Init();
	Saves.OnAsyncFail = [this](const FString& Err) { AutosaveFailed(Err); }; // D203-20261126: a background write that failed
	// the settings shared by the pause menu and the title screen; all kept on this device
	// Old profiles retain their existing lighting; advanced preferences are device-wide.
	Quality = S47J::Str(Store, TEXT("quality"), TEXT("high"));
	Graphics = FS47GraphicsSettings::FromJson(S47J::Obj(Store, TEXT("graphics")), Quality);
	FString QualityOverride;
	if (FParse::Value(FCommandLine::Get(), TEXT("S47Quality="), QualityOverride)) Graphics = FS47GraphicsSettings::ForPreset(QualityOverride);
	Quality = Graphics.LegacyQuality();
	bArtBell = S47J::Bool(Store, TEXT("artBellRadioHost"), true);
	bCharacters = S47J::Bool(Store, TEXT("characterVoices"), true);
	if (M->Audio) M->Audio->bCharacterVoices = bCharacters;
	// main.ts: the reader (core/readAloud.ts): ui.narrator. (KINSKI-READ-OUT, Tom 9 November 2026: no Kinski reader for papers
	// and conversations, and the old 'kinskiReadAloud' setting is ignored. VOICE-CLONES-20261122, Tom 22 November (A5): no Serling
	// narrator either, a clone of a real person's voice: its banks are gone, ui.narrator stays unset, the opening card and the
	// chapter cards are text with their own timing, and an old 'serlingNarrator' setting is ignored.)
	// stopNarration(except): every voice but the one about to speak; onReadingStart, and the phone's call
	// (the character voices' and Earl's starts are wired with them: Chapter4's, TownLayer's)
	M->UI->OnReadingStart = [this](FS47ReadAloud* Reader)
	{
		StopNarration(Reader);
		if (M->Audio) M->Audio->StopPhoneCalls();
		if (M->CB.IsValid()) M->CB->Stop();
	};
	if (M->UI->NpcDialogue.IsValid())
	{
		// ui.onCharacterStart: stopNarration(npcDialogue), as well as the calls and the CB it stopped
		TFunction<void()> Before = M->UI->NpcDialogue->OnCharacterStart;
		M->UI->NpcDialogue->OnCharacterStart = [this, Before] { StopNarration(M->UI->NpcDialogue.Get()); if (Before) Before(); };
	}
	if (M->Audio)
	{
		// audio.onPhoneCall: stopNarration() (the readers among them) and cb.stop()
		TFunction<void()> Before = M->Audio->OnPhoneCall;
		M->Audio->OnPhoneCall = [this, Before] { StopNarration(nullptr); if (Before) Before(); };
	}
	// ui.canDescribe: in play, nothing cinematic, no call, the CB quiet, no character or Earl speaking
	M->UI->CanDescribe = [this]
	{
		if (M->Mode != EMode::Play || (M->Story && M->Story->IsCinematic()) || (M->Audio && M->Audio->PhonePlaying()) || (M->CB.IsValid() && M->CB->bBusy)) return false;
		const TSharedPtr<FS47NpcDialogue> Npc = M->UI->NpcDialogue;
		const TSharedPtr<FS47EarlDialogue> Earl = M->UI->EarlDialogue;
		return !(Npc.IsValid() && (Npc->Playing() || Npc->Loading())) && !(Earl.IsValid() && (Earl->Playing() || Earl->Loading()));
	};
	Volume = float(S47J::Num(Store, TEXT("vol"), 0.8));
	MusicLevel = float(S47J::Num(Store, TEXT("music"), 0.7));
	RadioLevel = float(S47J::Num(Store, TEXT("radioVol"), 1));
	// SIDEBAND-20261113 (anything unknown in the file reads as the default)
	MusicReacts = S47Sideband::ReactsId(S47Sideband::ModeFrom(S47J::Str(Store, TEXT("musicReacts"), TEXT("on"))));
	Stingers = S47Sideband::StingersId(S47Sideband::ModeFrom(S47J::Str(Store, TEXT("stingers"), TEXT("full"))));
	bRadioCast = S47J::Bool(Store, TEXT("radioCallerVoices"), true);
	bAbductOn = S47J::Bool(Store, TEXT("abductions"), true);
	Sens = float(S47J::Num(Store, TEXT("sens"), 1));
	bInvertY = S47J::Bool(Store, TEXT("invertY"), false);
	PadLookSpeed = FMath::Clamp(float(S47J::Num(Store, TEXT("padLookSpeed"), 1)), .3f, 2.5f);
	bPadInvertY = S47J::Bool(Store, TEXT("padInvertY"), false);
	BaseFov = float(S47J::Num(Store, TEXT("fov"), 70));
	bLargeText = S47J::Bool(Store, TEXT("largeText"), false);
	if (M->UI) M->UI->bLargeText = bLargeText;
	S47FlowUiPrefs::Load(Store, bLargeText, UiScale, ScreenEdge); // UI-TV-20261115
	bCalmFlash = S47J::Bool(Store, TEXT("calmFlash"), false);
	bStillShots = S47J::Bool(Store, TEXT("stillShots"), false);
	bHeadMotion = S47J::Bool(Store, TEXT("headMotion"), true);
	bCameraMoments = S47J::Bool(Store, TEXT("cameraMoments"), true); // N1110
	bLocationCards = S47J::Bool(Store, TEXT("locationCards"), true); // UI-20261112
	bVehicleMirrors = S47J::Bool(Store, TEXT("vehicleMirrors"), true);
	{
		bool bRun = bVehicleMirrors;
		FParse::Bool(FCommandLine::Get(), TEXT("S47Mirrors="), bRun);
		S47Mirrors::SetEnabled(bRun);
	}
	// An explicit saved look survives quality changes. CLI overrides affect this run only.
	const FString Chosen = S47J::Str(Store, TEXT("picture"));
	PictureStrength = S47Picture::Strength(float(S47J::Num(Store, TEXT("pictureStrength"), 1)));
	FParse::Value(FCommandLine::Get(), TEXT("S47PictureStrength="), PictureStrength);
	PictureStrength = S47Picture::Strength(PictureStrength);
	FString Cmd;
	ApplyPicture(FParse::Value(FCommandLine::Get(), TEXT("S47Picture="), Cmd) ? Cmd : !Chosen.IsEmpty() ? Chosen : S47Picture::DefaultForQuality(Quality), false);
	ApplyGraphics(Graphics, false);
	ApplyVolume();
	if (M->Audio) { M->Audio->SetMusic(MusicLevel); M->Audio->SetRadio(RadioLevel); }
	ApplySideband();
	if (M->Radio) { M->Radio->SetHostVoice(bArtBell); M->Radio->SetCallerVoice(bRadioCast); }
	ApplyLook();
	// the Unreal version's own settings: the brightness, and the keys as the player has bound them
	Brightness = float(S47J::Num(Store, TEXT("brightness"), 0.5));
	ApplyBrightness();
	S47Keys::Load(S47J::Obj(Store, TEXT("keys")));
	// HUD-D-20261109: the HUD's colours, as the player chose them (Settings > Picture > HUD color)
	S47HudGauges::SetHudColor(S47HudGauges::HudColorFrom(S47J::Str(Store, TEXT("hudColor"))));

	// the opening card (core/Opening.ts)
	FS47OpeningHooks H;
	H.Show = [this](const FS47OpeningActions& A) { return M->UI->OpeningCard(A); };
	H.Quiet = [this] { StopMusic(0.f); if (M->Audio) M->Audio->Silence(true); };
	H.Begin = [this](const FS47OpeningChoice& C) { FStart S; S.CaseId = C.CaseId; S.bReplaceCase = C.bReplace; S.bFreeform = true; StartGame(S); };
	H.Back = [this]
	{
		if (M->Audio) M->Audio->Silence(false);
		ShowTitleAgain();
		if (TitleEl.IsValid()) StaticCastSharedPtr<SS47Title>(TitleEl)->FocusStart();
	};
	H.Dismissed = [this] { if (M->Audio) M->Audio->Silence(false); if (M->Mode == EMode::Title) MenuMusic(); };
	Opening = MakeShared<FS47Opening>(M->UI->Narrator, MoveTemp(H));

	// the host's hook: game.onCheckpoint (a new safe point, 02:13 in the old Story night, starts a new autosave generation).
	// STORY-OUT-20261123: the chapter card (OnChapterCard, ChapterCardDone) and the chapters' loadCase went with the chapters.
	if (AS47Story* Host = M->Story) Host->OnCheckpoint = [this](const FString&) { RequestAutosave(true); };
	// doors.onChange: the change is saved (and SC01 to SC03 hear it in the old Story night)
	if (M->Web) M->Web->OnDoorChanged = [this](const FString& Id, bool bOpen) { DoorChanged(Id, bOpen); };

	// main.ts input.onKey (with no panel open; the panels answer their own keys)
	auto Notebook = [this](const TCHAR* Tab)
	{
		return [this, Tab]
		{
			if (M->Mode != EMode::Play) return false;
			if (M->Story && !M->Story->IsCinematic())
			{
				if (Tab) M->UI->NotebookAt(Tab);
				S47TonightNote::Seen().bPlain = !Tab; // D45-20261110: the plain notebook key may open on NOW when something is new there
				OpenNotebook();
			}
			return true;
		};
	};
	// (the keys as bound in Settings > Controls, S47Keys: Tab and N, M, I, H, Escape and P, V unless changed)
	M->OnAction(TEXT("notebook"), Notebook(nullptr));
	// the map, the kit and the controls, straight to their tabs in the notebook
	M->OnAction(TEXT("map"), Notebook(TEXT("map")));
	M->OnAction(TEXT("kit"), Notebook(TEXT("kit")));
	M->OnAction(TEXT("controls"), Notebook(TEXT("controls")));
	// Escape or P: the pause menu (with the field camera raised, Escape lowers it: chapter one's own
	// key, registered before this one)
	auto Pause = [this] { if (M->Mode != EMode::Play) return false; OpenPause(); return true; };
	M->OnAction(TEXT("pause"), Pause);
	// F9: keep a developer start point here (the title's Developer lists them)
	M->OnAction(TEXT("devevents"), [this] { if (M->Mode != EMode::Play || !M->DevEvents) return false; M->DevEvents->Open(); return true; });
	M->OnAction(TEXT("devstart"), [this] { if (M->Mode != EMode::Play) return false; DevSave(); return true; });
	// F8: DIRECTOR-MODE-01, the director's free camera, on or off (S47DirectorCam.h; it says itself why not, in a developer's run)
	M->OnAction(TEXT("director"), [this] { if (M->Mode != EMode::Play) return false; FString Why; S47DirectorCam::Toggle(M, Why); return true; });
	// V: the last description read again (ui.readLastDescription), not in a cinematic
	M->OnAction(TEXT("describe"), [this]
	{
		if (!FS47ReadAloud::bOfferInGame || M->Mode != EMode::Play) return false;
		if (!(M->Story && M->Story->IsCinematic())) M->UI->ReadLastDescription();
		return true;
	});

	// the window put away (main.ts visibilitychange and the lost pointer lock)
	if (FSlateApplication::IsInitialized()) ActivationHandle = FSlateApplication::Get().OnApplicationActivationStateChanged().AddUObject(this, &US47Flow::Activation);
	// REVIEW2-20261124: the engine's exit writes what waits (the window's close request is hooked in Step, once the game viewport is up)
	if (!PreExitHandle.IsValid()) PreExitHandle = FCoreDelegates::OnEnginePreExit.AddUObject(this, &US47Flow::OnEnginePreExit);
	// FULLSCREEN-MOUSE-20261123: what the game shows, for the pointer's input set again after a display change and on the window's
	// return (S47Pointer.h): a panel takes the keys as AS47HUD::SetModal gives them, the title takes them itself, play has the game's.
	// Not in an automated run (PointerSpared), which keeps its own input state.
	if (!PointerSpared())
	{
		TWeakObjectPtr<US47Flow> Self = this;
		S47Pointer::Watch([Self](S47Pointer::FKeys& Keys)
		{
			US47Main* Mn = Self.IsValid() ? Self->M.Get() : nullptr;
			if (!Mn) return S47Pointer::EWants::Leave;
			if (Mn->Hud && Mn->Hud->HasModal())
			{
				Keys.Widget = S47Kit::FocusTargetIn(Mn->Hud->ModalWidget().ToSharedRef());
				return S47Pointer::EWants::Menu;
			}
			if (Mn->Mode == EMode::Title)
			{
				// (the title's own FocusMenu, as Step gives the keys back to it)
				Keys.Widget = Self->TitleEl;
				Keys.Give = [Self] { if (Self.IsValid() && Self->TitleEl.IsValid()) StaticCastSharedPtr<SS47Title>(Self->TitleEl)->FocusMenu(); };
				return Keys.Widget.IsValid() ? S47Pointer::EWants::Menu : S47Pointer::EWants::Leave;
			}
			return Mn->Mode == EMode::Play ? S47Pointer::EWants::Play : S47Pointer::EWants::Leave;
		});
	}
}

void US47Flow::BeginDestroy()
{
 if(TitleEraseSound) TitleEraseSound->Stop();
	DropThumbReadback(); // SAVE-THUMB-20261125
	if (ActivationHandle.IsValid() && FSlateApplication::IsInitialized()) FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(ActivationHandle);
	if (PreExitHandle.IsValid()) { FCoreDelegates::OnEnginePreExit.Remove(PreExitHandle); PreExitHandle.Reset(); } // REVIEW2-20261124
	if (CloseHandle.IsValid() && CloseViewport.IsValid()) CloseViewport->OnCloseRequested().Remove(CloseHandle);
	CloseHandle.Reset();
	Super::BeginDestroy();
}

bool US47Flow::SelfCheckOnFreeform(const TCHAR* Cmd)
{
	if (!Cmd) return false;
	if (FParse::Param(Cmd, TEXT("S47Freeform"))) return true;
	// (with -S47Title the self check stays on the title: the delivery's candidate run, -S47Title -S47SelfTest -S47SmokeTest)
	return FParse::Param(Cmd, TEXT("S47SelfTest")) && FParse::Param(Cmd, TEXT("S47SmokeTest")) && !FParse::Param(Cmd, TEXT("S47Title"));
}

namespace S47FlowLocal
{
	// Never treat an unknown world, or a torn county record, as a pre-migration case.
	ECaseMap CaseMap(const S47J::FObj& State)
	{
		if (!State) return ECaseMap::Unsupported;
		const FString Id = S47J::Str(State, TEXT("world"));
		if (Id == TEXT("caliche_e"))
		{
			if (State->HasTypedField<EJson::Number>(TEXT("worldRev")) && S47J::Num(State, TEXT("worldRev")) == 1.
				&& S47J::Str(State, TEXT("sessionMode")) == TEXT("freeform")
				&& S47J::Str(State, TEXT("checkpoint")) == TEXT("freeform") && S47J::Obj(State, TEXT("pose"))
				&& S47J::Str(State,TEXT("area")) == TEXT("saro") && S47J::Str(State,TEXT("truck")) == TEXT("saro")
				&& S47J::Str(S47J::Obj(State,TEXT("truckPose")), TEXT("at")) == TEXT("saro")
				&& S47CountySave::ValidRecord(S47J::Obj(State, TEXT("countyAnchor")))) return ECaseMap::County;
			return ECaseMap::Unsupported;
		}
		if (State->HasField(TEXT("countyAnchor")) || (State->HasField(TEXT("world")) && Id != TEXT("caliche_county_main"))
			|| (State->HasField(TEXT("worldRev")) && (!State->HasTypedField<EJson::Number>(TEXT("worldRev"))
				|| S47J::Num(State, TEXT("worldRev")) != 1.))) return ECaseMap::Unsupported;
		return ECaseMap::Legacy;
	}

	// An absolute travel URL carries only a nonce. Never take a save path or case replacement
	// instruction from a URL. The in-memory request is private to this game instance (also in PIE).
	struct FCountyTravel
	{
		FString Token;
		FString Target;
		US47Flow::FStart Start;
		FString SelectedId;
	};
#if WITH_DEV_AUTOMATION_TESTS
	// The isolated cold test spans two Flows. The chosen slot may rotate again
	// during restoration. Keep the exact input to StartGame, not another disk read.
	struct FCountyContinueProof
	{
		FString Before, Selected;
		S47J::FObj Input;
	};
	FCountyContinueProof CountyContinue;
#endif
	TMap<TWeakObjectPtr<UGameInstance>, FCountyTravel> CountyTravels;

	bool TravelToCase(UWorld* World, const TCHAR* Target, const US47Flow::FStart& Start, const FString& SelectedId)
	{
		UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
		if (!Instance || !World->IsGameWorld()) return false;
		for (auto It = CountyTravels.CreateIterator(); It; ++It)
			if (!It.Key().IsValid()) It.RemoveCurrent();
		const FString Token = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		CountyTravels.Add(Instance, FCountyTravel{Token, Target, Start, SelectedId});
		UGameplayStatics::OpenLevel(World, FName(Target), true,
			TEXT("game=/Script/Signal47.S47GameMode?S47Transfer=") + Token);
		return true;
	}

	// The recorded pose alone cannot establish contact (a saved transform can be in midair).
	// Sample under both axles, not the vehicle itself, from the live level collision.
	bool CountyParkingSupported(UWorld* World, const S47CountySave::FPose& Pose)
	{
		bool bHasGarageSlab = false;
		FBox SlabBox(ForceInitToZero);
		if (ULevel* Saro = S47CountyMap::FindLayer(World, S47CountyMap::Saro))
		{
			for (const AActor* Actor : Saro->Actors)
			{
				if (!IsValid(Actor) || !Actor->ActorHasTag(TEXT("S47SaroPart.eastwing.EastWingProp_71_SM_EW_GarageSlab"))) continue;
				if (const auto* Mesh = Cast<UStaticMeshComponent>(Actor->GetRootComponent());
					Mesh && Mesh->IsRegistered() && Mesh->IsVisible())
				{
					SlabBox = Mesh->Bounds.GetBox();
					bHasGarageSlab = true;
				}
				break;
			}
		}
		const FVector Center = S47Three::ToUE(Pose.Truck);
		const FVector Axis(-FMath::Sin(Pose.Heading), -FMath::Cos(Pose.Heading), 0.);
		const FVector Up(0.,0.,55.);
		for (double Offset : {-120., 120.})
		{
			const FVector Point = Center + Axis * Offset;
			if (bHasGarageSlab && Point.X >= SlabBox.Min.X && Point.X <= SlabBox.Max.X
				&& Point.Y >= SlabBox.Min.Y && Point.Y <= SlabBox.Max.Y
				&& FMath::Abs(SlabBox.Max.Z - Point.Z) <= 25.)
			{
				continue;
			}
			TArray<FHitResult> Hits;
			World->LineTraceMultiByObjectType(Hits, Point + Up, Point - Up,
				FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(S47CountyPark), true));
			if (!Hits.ContainsByPredicate([&](const FHitResult& Hit)
			{
				const AActor* Owner = Hit.GetActor();
				if (!Owner || Hit.bStartPenetrating || Hit.ImpactNormal.Z < .8 || FMath::Abs(Hit.ImpactPoint.Z - Point.Z) > 25.) return false;
				return Owner->GetClass()->GetFName() == TEXT("Landscape") || Owner->GetClass()->GetFName() == TEXT("LandscapeStreamingProxy")
					|| Owner->ActorHasTag(TEXT("S47SaroPart.eastwing.EastWingProp_71_SM_EW_GarageSlab"));
			}))
			{
				UE_LOG(LogS47Flow, Warning, TEXT("S47 County: no parking support at %s, %d hits"), *Point.ToString(), Hits.Num());
				return false;
			}
		}
		return true;
	}

	// Rebuild both conventional pose objects for existing Night, Away and Freeform readers.
	// Work on a private copy. World-space coordinates carried in the file are never authoritative.
	bool ResolveCountyCase(UWorld* World, US47Flow::FStart& Start, S47CountySave::FPose& Pose)
	{
		if (!S47CountySave::Read(World, S47J::Obj(Start.State, TEXT("countyAnchor")), Pose)
			|| !CountyParkingSupported(World, Pose)) return false;
		auto State = S47J::Clone(Start.State);
		const auto Feet = S47J::Obj(State, TEXT("pose"));
		const auto Truck = S47J::Obj(State, TEXT("truckPose"));
		if (!Feet || !Truck) return false;
		auto Apply = [](const S47J::FObj& Obj, const FVector& Point)
		{
			S47J::Set(Obj, TEXT("x"), Point.X);
			S47J::Set(Obj, TEXT("y"), Point.Y);
			S47J::Set(Obj, TEXT("z"), Point.Z);
		};
		Apply(Feet, Pose.Feet);
		Apply(Truck, Pose.Truck);
		S47J::Set(Feet, TEXT("yaw"), Pose.Look);
		S47J::Set(Truck, TEXT("h"), Pose.Heading);
		Start.State = State;
		return true;
	}
}

void US47Flow::StartSaveCompatTicker()
{
	const TWeakObjectPtr<US47Flow> Self = this;
	const double Until = FPlatformTime::Seconds() + 180;
	TSharedRef<double> PlayFor = MakeShared<double>(0);
	TSharedRef<int32> Frames = MakeShared<int32>(0);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self, Until, PlayFor, Frames](float Dt)
	{
		if (!Self.IsValid() || !Self->M) return false;
		if (Self->M->Mode == EMode::Play && !Self->bStarting) { *PlayFor += FMath::Min(Dt, .1f); ++*Frames; }
		if (*PlayFor >= 8 && *Frames >= 240)
		{
			UE_LOG(LogS47Flow, Display, TEXT("S47: save compat PASS: %s session, area %s, clock %s, %d frames"), Self->M->IsFreeform() ? TEXT("Freeform") : TEXT("Story"),
				Self->M->World ? *Self->M->World->Area : TEXT("?"), Self->M->Story ? *Self->M->Story->ClockText(false) : TEXT("?"), *Frames);
			FPlatformMisc::RequestExit(false, TEXT("S47SaveCompatTest"));
			return false;
		}
		if (FPlatformTime::Seconds() > Until)
		{
			UE_LOG(LogS47Flow, Error, TEXT("S47: save compat FAIL: not in play for 8 s within 180 s after opening the save (mode %d)"), int32(Self->M->Mode));
			FPlatformMisc::RequestExitWithStatus(false, 1);
			return false;
		}
		return true;
	}));
}

void US47Flow::Boot()
{
	UWorld* Scene = GameWorld();
	FCountyTravel Pending;
	if (Scene && CountyTravels.RemoveAndCopyValue(Scene->GetGameInstance(), Pending))
	{
		const TCHAR* Nonce = Scene->URL.GetOption(TEXT("S47Transfer="), nullptr);
		if (Nonce && Pending.Token == Nonce && UWorld::RemovePIEPrefix(Scene->GetOutermost()->GetName()) == Pending.Target)
		{
#if WITH_DEV_AUTOMATION_TESTS
			if (FParse::Param(FCommandLine::Get(), TEXT("S47CountyFileTest"))
				&& FParse::Param(FCommandLine::Get(), TEXT("S47CountyTravelTest"))
				&& (Pending.Start.State.IsValid() || FParse::Param(FCommandLine::Get(), TEXT("S47CountyNewTest")))
				&& S47CountyMap::IsCountyE(Scene))
			{
				if (Pending.Start.State)
				{
					CountyContinue.Selected = Pending.SelectedId;
					CountyContinue.Input = Pending.Start.State;
				}
				StoryTitleTestStage = 1;
				UE_LOG(LogS47Flow, Display, TEXT("S47 County file: received validated title transfer"));
			}
#endif
			if (Pending.Start.bMidnight)
			{
				M->Mode = EMode::Title;
				StartMidnight(Pending.Start.bCountyFloor);
				return;
			}
			StartGame(Pending.Start);
			if (FString CompatFile; FParse::Value(FCommandLine::Get(), TEXT("S47SaveCompatTest="), CompatFile))
			{
				StartSaveCompatTicker();
			}
			return;
		}
		UE_LOG(LogS47Flow, Warning, TEXT("S47: discarded stale County travel request"));
	}
	if (FString SnapshotOut; FParse::Value(FCommandLine::Get(), TEXT("S47DumpWorldSnapshot="), SnapshotOut) && !SnapshotOut.IsEmpty())
	{
		FStart S;
		S.bFreeform = true;
		S.bDev = true;
		StartGame(S);
		return;
	}
	const bool bTitle = FParse::Param(FCommandLine::Get(), TEXT("S47Title")) || FParse::Param(FCommandLine::Get(), TEXT("S47MidnightTest"));
	// G2-20261119: -S47SaveCompatTest=<file.json> (a save's file, -UserDir under /tmp): opens that save's state as Continue opens it, in a
	// developer case that is never saved, and after 8 s (240 frames) of play says PASS (the mode, area and clock it came up in) and quits. A save
	// written while Story code existed (Story's session, or Freeform with storyDirector, spine or chapter fields) must open and play.
	if (FString File; FParse::Value(FCommandLine::Get(), TEXT("S47SaveCompatTest="), File))
	{
		FString User, Text; FParse::Value(FCommandLine::Get(), TEXT("UserDir="), User);
		const S47J::FObj Meta = User.StartsWith(TEXT("/tmp/")) && FFileHelper::LoadFileToString(Text, *File) ? S47J::Read(Text) : S47J::FObj();
		const S47J::FObj State = Meta.IsValid() ? S47J::Obj(Meta, TEXT("state")) : S47J::FObj();
		if (!State.IsValid()) { UE_LOG(LogS47Flow, Error, TEXT("S47: save compat FAIL: no save state in %s (or UserDir not under /tmp)"), *File); FPlatformMisc::RequestExitWithStatus(false, 1); return; }
		FStart S; S.bDev = true; S.State = State; S.bFreeform = S47J::Str(State, TEXT("sessionMode"), TEXT("story")) == TEXT("freeform");
		StartGame(S);
		StartSaveCompatTicker();
		return;
	}
	// D181: a bare -S47SaveCompatTest (no file, as a test chain gives it beside -S47Freeform -S47Relaunched) was not read at all: the run
	// was a plain developer game that never quit (d181 pregate: rc 124 after 2100 s, idle at SARO until 20:08). Now it makes its own
	// Story-era save: a developer Freeform game plays 8 s (240 frames), its save state (GameState, through the JSON text a save file is)
	// gets the fields a save written while Story code existed had (NEW STORY's storyDirector, the spine's SC04/SC08/SC11), and is opened
	// as Continue opens it (LeavePlay, StartGame). It must come up as Freeform and play 8 s more, and its next save drops storyDirector
	// and keeps the old spine as it was (G2-20261119). A FAIL quits with 1 within 240 s a stage; it never hangs. An old Story session's
	// own save still needs the file (=<file.json>).
	if (FParse::Param(FCommandLine::Get(), TEXT("S47SaveCompatTest")))
	{
		FString User; FParse::Value(FCommandLine::Get(), TEXT("UserDir="), User);
		if (!User.StartsWith(TEXT("/tmp/"))) { UE_LOG(LogS47Flow, Error, TEXT("S47: save compat FAIL: a bare -S47SaveCompatTest runs only with -UserDir under /tmp")); FPlatformMisc::RequestExitWithStatus(false, 1); return; }
		FStart S; S.bDev = true; S.bFreeform = true;
		StartGame(S);
		struct FRun { int32 Stage = 0; double PlayFor = 0; int32 Frames = 0; double Until = 0; };
		const TSharedRef<FRun> R = MakeShared<FRun>();
		R->Until = FPlatformTime::Seconds() + 240;
		const TWeakObjectPtr<US47Flow> Self = this;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self, R](float Dt)
		{
			if (!Self.IsValid() || !Self->M) return false;
			const auto Fail = [](const FString& Why) { UE_LOG(LogS47Flow, Error, TEXT("S47: save compat FAIL: %s"), *Why); FPlatformMisc::RequestExitWithStatus(false, 1); return false; };
			if (FPlatformTime::Seconds() > R->Until)
				return Fail(FString::Printf(TEXT("not in play for 8 s within 240 s (%s, mode %d)"), R->Stage == 0 ? TEXT("the developer game") : TEXT("the save opened"), int32(Self->M->Mode)));
			if (Self->M->Mode == EMode::Play && !Self->bStarting) { R->PlayFor += FMath::Min(Dt, .1f); ++R->Frames; }
			if (R->PlayFor < 8 || R->Frames < 240) return true;
			const FString Clock = Self->M->Story ? Self->M->Story->ClockText(false) : FString(TEXT("?"));
			const FString Area = Self->M->World ? Self->M->World->Area : FString(TEXT("?"));
			if (R->Stage == 0)
			{
				const S47J::FObj State = S47J::Read(S47J::Write(Self->GameState()));
				if (!State.IsValid() || !Self->M->IsFreeform() || S47J::Str(State, TEXT("sessionMode")) != TEXT("freeform"))
					return Fail(TEXT("the developer game gave no Freeform save state"));
				const S47J::FObj Director = S47J::New();
				S47J::Set(Director, TEXT("v"), 1); S47J::Set(Director, TEXT("act"), TEXT("arrival")); S47J::Set(Director, TEXT("flags"), TArray<FString>{ TEXT("dale_call") });
				S47J::Set(State, TEXT("storyDirector"), Director);
				const S47J::FObj Spine = S47J::New();
				S47J::Set(Spine, TEXT("v"), 1); S47J::Set(Spine, TEXT("sc04"), 2); S47J::Set(Spine, TEXT("sc08"), 1); S47J::Set(Spine, TEXT("sc11"), 0);
				S47J::Set(State, TEXT("spine"), Spine);
				UE_LOG(LogS47Flow, Display, TEXT("S47: save compat: the developer game's save at %s in %s, with storyDirector and spine as a Story-era save had them, opened as Continue opens it"), *Clock, *Area);
				Self->LeavePlay();
				FStart Open; Open.bDev = true; Open.State = State;
				Self->StartGame(Open);
				// StartGame keeps what it opened in Carry; a save it refused leaves the developer game's (which has no spine)
				if (!S47J::Obj(Self->Carry, TEXT("spine")).IsValid()) return Fail(TEXT("the save with Story-era fields was refused"));
				R->Stage = 1; R->PlayFor = 0; R->Frames = 0; R->Until = FPlatformTime::Seconds() + 240;
				return true;
			}
			const S47J::FObj Next = Self->GameState();
			const S47J::FObj Spine = S47J::Obj(Next, TEXT("spine"));
			const bool bFreeform = Self->M->IsFreeform() && S47J::Str(Next, TEXT("sessionMode")) == TEXT("freeform");
			const bool bNoDirector = Next.IsValid() && !Next->HasField(TEXT("storyDirector"));
			const bool bSpineKept = S47J::Int(Spine, TEXT("sc04"), -1) == 2 && S47J::Int(Spine, TEXT("sc08"), -1) == 1 && S47J::Int(Spine, TEXT("sc11"), -1) == 0;
			if (!bFreeform || !bNoDirector || !bSpineKept)
				return Fail(FString::Printf(TEXT("the save with Story-era fields played, but freeform %d, storyDirector dropped %d, spine kept %d"), int32(bFreeform), int32(bNoDirector), int32(bSpineKept)));
			UE_LOG(LogS47Flow, Display, TEXT("S47: save compat PASS: a Freeform save with Story-era fields (storyDirector, spine) opened and played, area %s, clock %s, %d frames; its next save drops storyDirector and keeps the spine"),
				*Area, *Clock, R->Frames);
			FPlatformMisc::RequestExit(false, TEXT("S47SaveCompatTest"));
			return false;
		}));
		return;
	}
	// STORY-OUT (D1): every non-title test run starts a Freeform developer game when isolated under /tmp or -S47Relaunched;
	// -S47Jump= and the Story prologue test branch are gone.
	if (FParse::Param(FCommandLine::Get(), TEXT("S47FreeformInWorldTest"))
		|| FParse::Param(FCommandLine::Get(), TEXT("S47FreeformJourneyTest"))
		|| FParse::Param(FCommandLine::Get(), TEXT("S47FreeformTest"))
		|| SelfCheckOnFreeform(FCommandLine::Get())
		|| (HasTestFlag() && !bTitle))
	{
		FString User; FParse::Value(FCommandLine::Get(), TEXT("UserDir="), User);
		if (User.StartsWith(TEXT("/tmp/")) || FParse::Param(FCommandLine::Get(), TEXT("S47Relaunched")))
		{
			// PEAK-COMES-20261204 (blind critic d254): a -S47Freeform run under a /tmp profile is a developer night (case 0, never saved), and a
			// developer night has no rules (FS47FreeformSession::RulesLive false: no Hive plan, no loud book or budget, no first shift), so the
			// critic's night was not the game's. -S47PlayCase=N (1 to CASES, under /tmp, not a relaunch) starts a real new Freeform game in that
			// case of the /tmp profile, as the title's NEW GAME does (its saves there, any earlier ones archived at the first save).
			FStart S; S.bFreeform = true; int32 PlayCase = 0;
			if (User.StartsWith(TEXT("/tmp/")) && !FParse::Param(FCommandLine::Get(), TEXT("S47Relaunched")) && FParse::Value(FCommandLine::Get(), TEXT("S47PlayCase="), PlayCase) && PlayCase >= 1 && PlayCase <= S47Saves::CASES)
			{ S.CaseId = PlayCase; S.bReplaceCase = true; UE_LOG(LogS47Flow, Display, TEXT("S47: -S47PlayCase=%d: a real Freeform game in case %d of this /tmp profile (the night's rules live)"), PlayCase, PlayCase); }
			else S.bDev = true;
			StartGame(S); return;
		}
		if (!bTitle)
		{
			UE_LOG(LogS47Flow, Error, TEXT("S47: a test run needs -UserDir under /tmp or -S47Relaunched (UserDir %s); refused (Story prologue retired)"), User.IsEmpty() ? TEXT("not given") : *User);
			FPlatformMisc::RequestExitWithStatus(false, 1);
			return;
		}
	}
	// the first title: nothing of the night is heard yet (the room tone starts with the night), and
	// the station behind it is as the night begins (the Prologue's constructor resets it)
	if (M->Audio) M->Audio->Stop(TEXT("room"), 0.f);
	if (M->RoomLights) M->RoomLights->Stop();
	if (M->DevEvents) M->DevEvents->Stop();
	if (M->FieldRadio) M->FieldRadio->Stop();
	if (M->Story) M->Story->Reset();
	M->Mode = EMode::Title;
	ShowTitle();
}

void US47Flow::Step(double Dt)
{
 StoryTitleTest(Dt);
	Saves.Pump(); // D203-20261126 (s47.save.AsyncWrite): a background save write done: its sweep and seen.json
	StepThumbReadback(); // SAVE-THUMB-20261125: a save picture on its way back from the GPU
	// REVIEW2-20261124: the window's close request (ExitSave), on the game viewport as it is
	if (GEngine && GEngine->GameViewport && CloseViewport.Get() != GEngine->GameViewport)
	{
		if (CloseHandle.IsValid() && CloseViewport.IsValid()) CloseViewport->OnCloseRequested().Remove(CloseHandle);
		CloseViewport = GEngine->GameViewport;
		CloseHandle = GEngine->GameViewport->OnCloseRequested().AddUObject(this, &US47Flow::OnCloseRequested);
	}
	// VRAM-GUARD-20261123 (review of 4137b6d55): a level the guard held lighter only for a switch's few frames is checked again a few
	// seconds after (a time compare each frame), and the renderer gets the chosen level back when the move up fits
	if (S47VramGuard::SettleDue(FPlatformTime::Seconds()))
	{
		FS47GraphicsSettings Up;
		if (S47VramGuard::Settle(Up) && M && M->Web) M->Web->ApplyGraphicsSettings(Up);
	}
	// VRAM-GUARD-20261124: one line a minute of play with the video memory's numbers, and the pressure step (s47.display.VramLog, VramPressure)
	// TOWN-VRAM-20261124: with the area, the place and the truck, for the line and the early step (s47.display.VramLogArea, VramEarly)
	FS47VramWhere VramWhere;
	if (M && M->World) { VramWhere.Area = &M->World->Area; VramWhere.bDriving = M->World->bDriving; }
	if (M && M->Player) { VramWhere.X = M->Player->Pos.X; VramWhere.Z = M->Player->Pos.Z; }
	S47VramGuard::Watch(FPlatformTime::Seconds(), M && M->Mode == EMode::Play, VramWhere);
	// MENU-V2-20261127: the menu's dimmer stars never outlive the title
	if (M->Mode != EMode::Title && M->Life && M->Life->Sky.IsValid() && M->Life->Sky->MenuStarDim != 0) M->Life->Sky->MenuStarDim = 0;
	// MENU-SHOTS2-20261202: nor do the menu shots' fade, inside flag and lights, whatever way the title was left
	if (M->Mode != EMode::Title) MenuShotClear();
	if (M->Mode == EMode::Title)
	{
		TitleCam(M->T);
		// (a panel closed over the title gives the keys back to the game: they go back to the title)
		APlayerController* PC = M->Hud ? M->Hud->GetOwningPlayerController() : nullptr;
		if (PC && TitleEl.IsValid() && !M->UI->Modal() && !PC->bShowMouseCursor)
		{
			FInputModeUIOnly Mode;
			Mode.SetWidgetToFocus(TitleEl);
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PC->SetInputMode(Mode);
			PC->bShowMouseCursor = true;
			StaticCastSharedPtr<SS47Title>(TitleEl)->FocusMenu();
		}
	}
	if (M->Midnight) return;
	if (M->IsFreeform() && M->Freeform && M->Freeform->Dead() && (!bDeathShown || !M->ModalOpen()))
 {
  bDeathShown=true;
  M->UI->Open(S47Kit::Shell(M->UI,TEXT("FREEFORM / CONTACT LOST"),S47Kit::Col({
   S47Kit::Text(TEXT("This assignment uses death and reload. Continue from the latest successful save.")),
   S47Kit::Button(TEXT("Load last save"),[this] { if (const auto Last=Saves.Latest(CaseId)) OpenSave(*Last); else ToTitle(); },true),
   S47Kit::Button(TEXT("Return to title"),[this] { ToTitle(); })
  }),800));
 }
 // Never replace the pre-contact save with a dead session.
 if (M->IsFreeform() && M->Freeform && M->Freeform->Dead()) return;
	// SAVE-SARO-20261108: leaving the station files the log once (before the routine autosave, which it then stands in for)
	StepDeparture(Dt);
 // frame(): right after the frame, so the save's picture is this frame
	FlushAutosave();
}

// ---------- the title camera ----------

void US47Flow::TitleCam(double T)
{
	// main.ts titleCam: from (-22.5, 2, 70) towards (2, 9, -60), drifting
	if (!TitleCamera || bInRadioStudio) return;
	FVector From(-22.5 + FMath::Sin(T * 0.05) * 2.2, 2.0 + FMath::Sin(T * 0.08) * 0.15, 70 - FMath::Sin(T * 0.04) * 3);
	FVector Look(2 + FMath::Sin(T * 0.03) * 4, 9, -60);
	float ShotFov = BaseFov;
	if (!MenuShotCam(T, From, Look, ShotFov)) ShotFov = BaseFov;
	const double Dx = Look.X - From.X, Dy = Look.Y - From.Y, Dz = Look.Z - From.Z;
	TitleCamera->SetActorLocationAndRotation(S47Three::ToUE(From), S47Three::CameraRotation(FMath::Atan2(-Dx, -Dz), FMath::Atan2(Dy, FMath::Sqrt(Dx * Dx + Dz * Dz))));
	if (M && M->Web && M->Mode == EMode::Title && !bInRadioStudio) M->Web->SetPlayerEye(TitleCamera->GetActorLocation());
	FVector2D Size(16, 9);
	if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
	TitleCamera->GetCameraComponent()->SetFieldOfView(S47Three::HorizontalFov(ShotFov, float(Size.X / FMath::Max(1.0, Size.Y))));
	// MENU-V2-20261127: the menu's own grade on its own camera, and its stars a touch dimmer
	const bool bV2 = SS47Title::V2();
	const float Lift = bV2 ? 1.f : 0.f;
	UCameraComponent* Cam = TitleCamera->GetCameraComponent();
	FPostProcessSettings& PP = Cam->PostProcessSettings;
	PP.bOverride_ColorGainShadows = Lift > 0.f;
	PP.ColorGainShadows = FVector4(1.0 + .10 * Lift, 1.0 + .22 * Lift, 1.0 + .62 * Lift, 1.0 + .32 * Lift);
	PP.bOverride_ColorGainHighlights = Lift > 0.f;
	PP.ColorGainHighlights = FVector4(1.0 + .06 * Lift, 1.0 + .01 * Lift, 1.0 - .08 * Lift, 1.0);
	// MENU-SHOTS3-20261202: the window shot only: the dark outside through the glass reads cool blue, the lamp stays warm
	const float Cool = GMenuShotInside ? 1.f : 0.f;
	if (Cool > 0.f)
	{
		PP.bOverride_ColorGainShadows = true;
		PP.ColorGainShadows = FVector4(PP.ColorGainShadows.X * (1.0 - .2 * Cool), PP.ColorGainShadows.Y * (1.0 - .04 * Cool), PP.ColorGainShadows.Z * (1.0 + .3 * Cool), PP.ColorGainShadows.W);
		PP.bOverride_ColorSaturationShadows = true;
		PP.ColorSaturationShadows = FVector4(1, 1, 1, 1.0 + .25 * Cool);
		PP.bOverride_ColorGainHighlights = true;
		PP.ColorGainHighlights = FVector4(PP.ColorGainHighlights.X * (1.0 + .04 * Cool), PP.ColorGainHighlights.Y, PP.ColorGainHighlights.Z * (1.0 - .04 * Cool), 1.0);
		// the sodium lamps out on the array are midtones: a little cooler, so the night outside reads blue against the warm desk
		PP.bOverride_ColorGainMidtones = true;
		PP.ColorGainMidtones = FVector4(1.0 - .1 * Cool, 1.0 - .02 * Cool, 1.0 + .14 * Cool, 1.0);
	}
	else PP.bOverride_ColorSaturationShadows = PP.bOverride_ColorGainMidtones = false;
	Cam->PostProcessBlendWeight = Lift > 0.f || Cool > 0.f ? 1.f : 0.f;
	if (M && M->Life && M->Life->Sky.IsValid()) M->Life->Sky->MenuStarDim = bV2 ? 0.25 : 0.0;
}

// MENU-SHOTS-20261202: the shot for time T. Each shot drifts
// slowly from its first eye/aim to its second over the hold; the last .7 s fades to black and the next shot fades in from it.
bool US47Flow::MenuShotCam(double T, FVector& From, FVector& Look, float& Fov)
{
	struct FShot { FVector F0, F1, L0, L1; float ShotFov; bool bInside; };
	APlayerController* PC = M && M->Hud ? M->Hud->GetOwningPlayerController() : nullptr;
	APlayerCameraManager* PCM = PC ? PC->PlayerCameraManager.Get() : nullptr;
	// MENU-SHOTS2-20261202 (review): the shots keep their own clock, held while the opening card or any panel is over the title, so
	// no fade or cut runs behind the opening choice or the settings; the shot holds still and clear until they are gone
	const bool bHeld = (Opening && Opening->Active()) || (M && M->UI && M->UI->Modal());
	if (MenuShotLastT >= 0 && !bHeld) MenuShotClock += FMath::Clamp(T - MenuShotLastT, 0.0, .25);
	MenuShotLastT = T;
	const double Now = T;
	T = MenuShotClock;
	TArray<FShot> Shots;
	const FString Custom = CVarMenuShotsCams.GetValueOnGameThread();
	TArray<FString> Parts;
	Custom.ParseIntoArray(Parts, TEXT(";"));
	for (const FString& Part : Parts)
	{
		TArray<FString> N; Part.ParseIntoArrayWS(N);
		if (N.Num() < 7) continue;
		auto V = [&N](int32 I) { return FCString::Atod(*N[I]); };
		const FVector F(V(0), V(1), V(2)), L(V(3), V(4), V(5));
		const FVector Side = FVector::CrossProduct(L - F, FVector(0, 1, 0)).GetSafeNormal();
		Shots.Add({ F, F + Side * .35 + (L - F).GetSafeNormal() * .4, L, L + Side * .6, float(V(6)), N.Num() > 7 && N[7] == TEXT("1") });
	}
	if (Shots.Num() == 0)
	{
		// A: the control room's window (FS47ArrayShot::WINDOW_EYE0 is at the glass), from a step behind it at the desk, out at the array
		// (MENU-SHOTS3: lower and a little further back, the desk with its lamp under the window as in the concept)
		// (MENU-SHOTS4: narrower, a little to the left and down, the dish in the window larger and the lamp on the desk in the frame)
		// (MENU-SHOTS5: seated lower, turned left so the white computer stands under the menu, a dish large in the window, the lamp in the frame)
		Shots.Add({ FVector(-0.75, 1.3, -1.95), FVector(-0.6, 1.3, -2.46), FVector(-22, 4, -48), FVector(-21.45, 4, -48.25), 44.f, true });
		// B: low on the road west of the building (the old view's road, nearer), the building and fence on the right, up at the dishes
		// (MENU-SHOTS3: narrower, the dishes larger, the aim a little right so the left third stays sky and road)
		Shots.Add({ FVector(-24, 1.1, 28), FVector(-24, 1.15, 22), FVector(2, 12.5, -60), FVector(4, 12.8, -60), 40.f, false });
		// C: one dish close, its structure against the sky
		// (MENU-SHOTS4: a step to the west, so the lamp post at the right edge falls out of the frame)
		// (MENU-SHOTS5: the aim a little left, so the dish's top stands clear of the title)
		Shots.Add({ FVector(-25.8, 1.5, -28), FVector(-25.2, 1.6, -30), FVector(-7.6, 11.5, -67.4), FVector(-6.6, 11.8, -67.4), 40.f, false });
		// D: the old wide view (main.ts titleCam), lower and turned a little towards the building so the road's empty foreground is less
		// (MENU-SHOTS3: closer and narrower, the dishes larger)
		// (MENU-SHOTS5: back to round 3's view, aimed a little higher so the empty road in front is less; round 4's dark dishes behind the fence read worse)
		Shots.Add({ FVector(-21, 1.15, 56), FVector(-20, 1.2, 53), FVector(7, 7.5, -20), FVector(9, 7.5, -20), 33.f, false });
	}
	const double Hold = 14.0, FadeT = .7;
	const int32 I = int32(FMath::Fmod(FMath::Max(T, 0.0) / Hold, double(Shots.Num())));
	const double K = FMath::Fmod(FMath::Max(T, 0.0), Hold) / Hold;
	const double E = K * K * (3 - 2 * K) * .6 + K * .4;
	const FShot& S = Shots[I];
	From = FMath::Lerp(S.F0, S.F1, E) + FVector(0, FMath::Sin(T * 0.7) * 0.01, 0);
	Look = FMath::Lerp(S.L0, S.L1, E);
	Fov = S.ShotFov;
	GMenuShotInside = S.bInside;
	const double Local = K * Hold;
	const float Black = bHeld ? 0.f : float(FMath::Max(FMath::Clamp(1.0 - Local / FadeT, 0.0, 1.0), FMath::Clamp((Local - (Hold - FadeT)) / FadeT, 0.0, 1.0)));
	if (PCM) { PCM->SetManualCameraFade(Black, FLinearColor::Black, false); bMenuShotFade = true; }
	{
		// CLOUD-DOTS-20261203: a new shot is a camera cut (the temporal history of the clouds starts over instead of filling the checkerboard)
		extern bool S47CloudsQualityOn();
		if (I != MenuShotLastShot) { if (PCM && S47CloudsQualityOn()) PCM->SetGameCameraCutThisFrame(); MenuShotLastShot = I; }
	}
	MenuShotLights(S.bInside, I, From, Look, Now);
	// MENU-TALL-20261203: the Tall One out at the fence in the window shot (s47.menu.TallWatch); placed by the hold's middle view
	MenuTallWatch(S.bInside, (S.F0 + S.F1) * .5, (S.L0 + S.L1) * .5, S.ShotFov, From, Now, int32(FMath::FloorToDouble(FMath::Max(T, 0.0) / (Hold * Shots.Num()))));
	// (a tool run, -S47MenuShotsCapture=<dir>: one picture of each shot halfway through its hold, with the menu, then quit)
	if (!bMenuShotCapRead) { bMenuShotCapRead = true; FParse::Value(FCommandLine::Get(), TEXT("S47MenuShotsCapture="), MenuShotCapDir); }
	if (!MenuShotCapDir.IsEmpty() && T > 20)
	{
		if (MenuShotCapStarted < 0) MenuShotCapStarted = T;
		if (Local > Hold * .5 && Local < Hold * .5 + 1.0 && !MenuShotCapDone.Contains(I) && T - MenuShotCapStarted > 2)
		{
			MenuShotCapDone.Add(I);
			// MENU-SHOTS5-20261202: where the desk's props stand on the picture, and whether they render
			if (S.bInside && PC) for (const auto& Wp : MenuDeskProps) if (const UStaticMeshComponent* Pc = Wp.Get())
			{
				FVector2D Px(-1, -1);
				const bool bOnScreen = PC->ProjectWorldLocationToScreen(Pc->Bounds.GetBox().GetCenter(), Px);
				FString Mats;
				for (int32 Mi = 0; Mi < Pc->GetNumMaterials(); ++Mi) Mats += (Pc->GetMaterial(Mi) ? Pc->GetMaterial(Mi)->GetName() : FString(TEXT("none"))) + TEXT(" ");
				UE_LOG(LogS47Flow, Display, TEXT("S47: menu shots: prop %s on screen %d at %s, visible %d, hidden in game %d, render state %d, proxy %d, mesh render data %d, materials %s"),
					*Pc->GetName(), bOnScreen ? 1 : 0, *Px.ToString(), Pc->IsVisible() ? 1 : 0, Pc->bHiddenInGame ? 1 : 0, Pc->IsRenderStateCreated() ? 1 : 0, Pc->SceneProxy ? 1 : 0,
					Pc->GetStaticMesh() && Pc->GetStaticMesh()->HasValidRenderData() ? 1 : 0, *Mats);
			}
			// MENU-TALL-20261203: where the Tall One stands on the picture
			if (S.bInside && PC && MenuTall && bMenuTallShown)
			{
				FVector2D FeetPx(-1, -1), FacePx(-1, -1);
				const bool bFeetOn = PC->ProjectWorldLocationToScreen(S47Three::ToUE(MenuTallFeet), FeetPx);
				const bool bFaceOn = PC->ProjectWorldLocationToScreen(S47Three::ToUE(MenuTallFeet + FVector(0, 2.15, 0)), FacePx);
				UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: in the picture, feet %d at %s, face %d at %s, %d eye glints drawn"), bFeetOn ? 1 : 0, *FeetPx.ToString(), bFaceOn ? 1 : 0, *FacePx.ToString(), S47EyeGlint::Shown());
			}
			FScreenshotRequest::RequestScreenshot(FPaths::Combine(MenuShotCapDir, FString::Printf(TEXT("menushot-%d.png"), I)), true, false);
			UE_LOG(LogS47Flow, Display, TEXT("S47: menu shots: picture of shot %d at %.1f s"), I, T);
		}
		if (MenuShotCapDone.Num() >= Shots.Num() && Local > Hold * .5 + 2.0) FPlatformMisc::RequestExit(false);
	}
	return true;
}

// MENU-SHOTS2-20261202: the menu-only lights for the shot on now. Inside (the control room's window): a warm lamp low on the desk in front
// and to the right of the eye. Every shot: a slow red lamp on each dish's feed (a small glowing ball, the nearest eight with a little red
// light on the feed). Outdoor: a cool, shadowed fill from high on the west so the dishes' structure reads against the sky (not the sky's
// own light: no atmosphere, no fog scattering). Made the first time, then only turned.
void US47Flow::MenuShotLights(bool bInside, int32 Shot, const FVector& Eye, const FVector& Aim, double T)
{
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (!W) return;
	// the desk lamp (MENU-SHOTS3-20261202: the real banker's lamp on the desk under the window, the warm light inside its shade, a cup and
	// a file with a pen beside it; placed once where the window shot first stands, seated on what is found under them)
	{
		constexpr float Lumens = 200.f;
		const bool bDesk = bInside;
		UPointLightComponent* L = MenuDeskLight.Get();
		if (bDesk && !L)
		{
			FVector Fwd = Aim - Eye; Fwd.Y = 0; Fwd = Fwd.GetSafeNormal();
			const FVector Right = FVector::CrossProduct(Fwd, FVector(0, 1, 0)).GetSafeNormal();
			const double DeskY = .84;
			// the desk's top under a point (three metres), or DeskY where nothing is found: the highest top of a piece of furniture (under
			// 4 m across) whose bounds stand over the point, under the eye (the room's parts have no collision on the title, so no trace)
			TInlineComponentArray<UStaticMeshComponent*> Parts(W);
			if (W->SaroLayer)
			{
				if (ULevel* Saro = W->SaroLayer->Get())
				{
					for (AActor* A : Saro->Actors)
					{
						if (!IsValid(A) || A == W || A->IsHidden()) continue;
						TInlineComponentArray<UStaticMeshComponent*> ActorParts(A);
						for (UStaticMeshComponent* Pc : ActorParts)
						{
							if (Pc && Pc->IsVisible() && !Pc->bHiddenInGame) Parts.Add(Pc);
						}
					}
				}
			}
			const auto TopAt = [&Parts, DeskY, &Eye](const FVector& At, FString& What)
			{
				const FVector P = S47Three::ToUE(At);
				double Best = -1;
				What = TEXT("nothing");
				for (const UStaticMeshComponent* Pc : Parts)
				{
					if (!Pc || !Pc->IsRegistered() || !Pc->IsVisible() || Pc->bHiddenInGame || Pc->GetName().StartsWith(TEXT("S47Menu"))) continue;
					const FBox B = Pc->Bounds.GetBox();
					if (P.X < B.Min.X || P.X > B.Max.X || P.Y < B.Min.Y || P.Y > B.Max.Y || B.GetSize().X > 400 || B.GetSize().Y > 400) continue;
					const double Top = S47Three::ToThree(FVector(P.X, P.Y, B.Max.Z)).Y;
					if (Top > .55 && Top < Eye.Y - .15 && Top > Best) { Best = Top; What = Pc->GetName(); }
				}
				return Best > 0 ? Best : DeskY;
			};
			UStaticMesh* LampMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_PI_DeskLamp.retro_office_props_PI_DeskLamp"));
			UStaticMesh* CupMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_Cup.retro_office_props_Cup"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			UStaticMesh* FileMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_File_A.retro_office_props_File_A"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			UStaticMesh* PenMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_Pen_B.retro_office_props_Pen_B"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			// one prop: yaw about three's up, at most MaxSpan wide, its bottom on the desk, centred on the point
			const auto Prop = [this, W](const TCHAR* Name, UStaticMesh* Mesh, const FVector& At, double Yaw, double MaxSpan) -> UStaticMeshComponent*
			{
				if (!Mesh) return nullptr;
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, Name);
				C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh);
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false);
				C->SetCastShadow(true);
				C->RegisterComponent();
				double Mx[16];
				S47Three::Compose(At, S47Three::Euler(0, Yaw, 0), FVector::OneVector, Mx);
				C->SetWorldTransform(S47Three::MatToUE(Mx));
				C->UpdateBounds();
				const FVector Size = C->Bounds.GetBox().GetSize() / 100.0;
				const double Span = FMath::Max(Size.X, Size.Y);
				if (Span > MaxSpan) { C->SetWorldScale3D(C->GetComponentScale() * (MaxSpan / Span)); C->UpdateBounds(); }
				const FBox B = C->Bounds.GetBox(); const FVector Want = S47Three::ToUE(At);
				C->AddWorldOffset(FVector(Want.X - B.GetCenter().X, Want.Y - B.GetCenter().Y, Want.Z - B.Min.Z));
				MenuDeskProps.Add(C);
				return C;
			};
			FString What;
			FVector LampAt = Eye + Fwd * 1.75 + Right * .5;
			LampAt.Y = TopAt(LampAt, What);
			// the shade turned to the eye: at yaw 0 the lamp's shade stands 11 cm towards -z of its foot (S47Office's OperationsDeskLight)
			FVector ToEye = Eye - LampAt; ToEye.Y = 0; ToEye = ToEye.GetSafeNormal();
			// (MENU-SHOTS5-20261202: turned .9 rad off the eye, so the shade reads as a lamp, not a lit bar along the sill)
			const double LampYaw = FMath::Atan2(-ToEye.X, -ToEye.Z) + .9;
			const UStaticMeshComponent* LampProp = Prop(TEXT("S47MenuDeskLampProp"), LampMesh, LampAt, LampYaw, .55);
			const bool bLamp = LampProp != nullptr;
			if (LampProp) UE_LOG(LogS47Flow, Display, TEXT("S47: menu shots: the lamp's bounds %s .. %s (three)"), *S47Three::ToThree(LampProp->Bounds.GetBox().Min).ToString(), *S47Three::ToThree(LampProp->Bounds.GetBox().Max).ToString());
			FString CupWhat, FileWhat;
			FVector CupAt = Eye + Fwd * 1.3 + Right * -.3; CupAt.Y = TopAt(CupAt, CupWhat);
			FVector FileAt = Eye + Fwd * 1.4 + Right * 0.0; FileAt.Y = TopAt(FileAt, FileWhat);
			Prop(TEXT("S47MenuDeskCup"), CupMesh, CupAt, LampYaw + 2.1, .12);
			if (UStaticMeshComponent* File = Prop(TEXT("S47MenuDeskFile"), FileMesh, FileAt, LampYaw + .18, .34))
				Prop(TEXT("S47MenuDeskPen"), PenMesh, FVector(FileAt.X, S47Three::ToThree(File->Bounds.GetBox().Max).Y, FileAt.Z) + Right * .05, LampYaw + 1.2, .15);
			L = NewObject<UPointLightComponent>(W, TEXT("S47MenuDeskLamp"));
			L->SetupAttachment(W->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
			L->SetIntensityUnits(ELightUnits::Lumens); L->SetLightColor(FLinearColor(1.f, .62f, .3f));
			L->SetAttenuationRadius(160); L->SetSourceRadius(2); L->SetSoftSourceRadius(3);
			L->SetCastShadows(true); L->SetVolumetricScatteringIntensity(0); L->SetSpecularScale(.2f); // (MENU-SHOTS5: .2, was .6: its bright dot in the glass; reach 1.6 m, was 3.2: the pool on the desk, not the computer)
			L->RegisterComponent();
			// inside the shade, under its top: the shade's own shadow keeps the light on the desk, off the glass and the ceiling
			const FVector Bulb = LampAt + FVector(-.11 * FMath::Sin(LampYaw), .2, -.11 * FMath::Cos(LampYaw));
			L->SetWorldLocation(S47Three::ToUE(bLamp ? Bulb : LampAt + FVector(0, .3, 0)));
			MenuDeskLight = L;
			UE_LOG(LogS47Flow, Display, TEXT("S47: menu shots: the desk lamp %s at %s on %s, the cup at %s on %s, the file at %s on %s (eye %s), %d props"),
				bLamp ? TEXT("prop") : TEXT("(no mesh: light only)"), *LampAt.ToString(), *What, *CupAt.ToString(), *CupWhat, *FileAt.ToString(), *FileWhat, *Eye.ToString(), MenuDeskProps.Num());
		}
		for (const auto& C : MenuDeskProps) if (UStaticMeshComponent* Pc = C.Get()) if (Pc->IsVisible() != bDesk) Pc->SetVisibility(bDesk);
		if (L)
		{
			if (L->IsVisible() != bDesk) L->SetVisibility(bDesk);
			// a bulb's small breath, never a flicker
			if (bDesk) L->SetIntensity(Lumens * float(1.0 + .015 * FMath::Sin(T * 2.3)));
		}
	}
	// the dishes' red lamps
	{
		FS47DishArray* D = M->SaroNight && M->SaroNight->Dishes.IsValid() ? M->SaroNight->Dishes.Get() : nullptr;
		constexpr float Level = 1.f;
		const int32 Count = D ? D->Dishes.Num() : 0;
		if (Count > 0 && MenuBeaconBalls.Num() == 0)
		{
			UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
			UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Opaque.M_Web_Unlit_Opaque"));
			for (int32 I = 0; Ball && Base && I < Count; ++I)
			{
				// each ball its own material: each lamp keeps its own dish's phase
				UMaterialInstanceDynamic* Own = UMaterialInstanceDynamic::Create(Base, W);
				// unlit, as the room's indicator lamps are (S47IndicatorLighting): its colour is its light
				Own->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black); Own->SetScalarParameterValue(TEXT("UseMap"), 0.f);
				Own->SetScalarParameterValue(TEXT("UseInstanceColor"), 0.f); Own->SetScalarParameterValue(TEXT("Untonemapped"), 0.f);
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("S47MenuBeacon%d"), I));
				C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Ball); C->SetMaterial(0, Own);
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false);
				C->RegisterComponent();
				MenuBeaconBalls.Add(C);
			}
			// (review: without the mesh or material no balls are made, so the lights wait too; else they would be added every frame)
			for (int32 I = 0; Ball && Base && I < FMath::Min(8, Count); ++I)
			{
				UPointLightComponent* L = NewObject<UPointLightComponent>(W, *FString::Printf(TEXT("S47MenuBeaconLight%d"), I));
				L->SetupAttachment(W->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
				L->SetIntensityUnits(ELightUnits::Lumens); L->SetLightColor(FLinearColor(1.f, .1f, .05f));
				L->SetAttenuationRadius(700); L->SetSourceRadius(15); L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(0);
				L->RegisterComponent();
				MenuBeaconLights.Add(L);
			}
		}
		TArray<TPair<double, int32>> Near;
		for (int32 I = 0; I < MenuBeaconBalls.Num(); ++I)
		{
			UStaticMeshComponent* C = MenuBeaconBalls[I].Get();
			if (!C) continue;
			const bool bOn = D && Level > 0 && D->Dishes.IsValidIndex(I);
			if (C->IsVisible() != bOn) C->SetVisibility(bOn);
			if (!bOn) continue;
			// MENU-SHOTS3-20261202: on the top of the rim (every shot sees the dishes from behind, and the bowl hid the lamp over the feed)
			const double Sc = D->Dishes[I].Scale;
			const FVector At = MenuBeaconAt(*D, I);
			C->SetWorldLocationAndRotation(S47Three::ToUE(At), FQuat::Identity);
			// (MENU-SHOTS5-20261202: never wider than about .7 degrees from the eye, so the near dish in the window shot keeps a small lamp)
			const double Far = FVector::Dist(At, Eye) * .012;
			C->SetWorldScale3D(FVector(FMath::Min(1.5 * Sc, Far)));
			// a slow beacon: a soft rise and fall about every five seconds, dark for part of it
			const double S = FMath::Max(0.0, FMath::Sin(T * 1.25 + D->Dishes[I].Phase));
			const double B = .08 + .92 * S * S;
			if (UMaterialInstanceDynamic* Own = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0))) Own->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, .07f, .035f) * float(B * 5.0 * Level));
			Near.Add({ FVector::DistSquared(At, Eye), I });
		}
		Near.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
		// (once per shot: how many lamps stand inside a 25 degree cone of the aim, and the nearest)
		if (MenuBeaconSaidShot != Shot && Near.Num() > 0)
		{
			MenuBeaconSaidShot = Shot;
			const FVector Dir = (Aim - Eye).GetSafeNormal();
			int32 InView = 0;
			for (const TPair<double, int32>& Nr : Near) if (FVector::DotProduct((MenuBeaconAt(*D, Nr.Value) - Eye).GetSafeNormal(), Dir) > FMath::Cos(FMath::DegreesToRadians(25.0))) ++InView;
			const UStaticMeshComponent* First = MenuBeaconBalls[Near[0].Value].Get();
			UE_LOG(LogS47Flow, Display, TEXT("S47: menu shots: shot %d, %d red lamps on the dishes (%d in view), %d lights; the nearest at %s, %.1f m from the eye, %s"), Shot, Near.Num(), InView, MenuBeaconLights.Num(),
				First ? *S47Three::ToThree(First->GetComponentLocation()).ToString() : TEXT("-"), FMath::Sqrt(Near[0].Key), First && First->IsVisible() ? TEXT("shown") : TEXT("hidden"));
		}
		for (int32 K = 0; K < MenuBeaconLights.Num(); ++K)
		{
			UPointLightComponent* L = MenuBeaconLights[K].Get();
			if (!L) continue;
			const bool bOn = Near.IsValidIndex(K);
			if (L->IsVisible() != bOn) L->SetVisibility(bOn);
			if (!bOn) continue;
			const int32 I = Near[K].Value;
			const double S = FMath::Max(0.0, FMath::Sin(T * 1.25 + D->Dishes[I].Phase));
			L->SetWorldLocation(S47Three::ToUE(MenuBeaconAt(*D, I) + FVector(0, .6 * D->Dishes[I].Scale, 0)));
			// (MENU-SHOTS5-20261202: 350 lm, was 900: the red light on the rims bloomed amber on the dish tops)
			L->SetIntensity(float((.05 + .95 * S * S) * 350.0 * Level));
		}
	}
	// the cool fill on the outdoor shots
	{
		constexpr float Lux = .8f;
		const bool bRim = !bInside;
		UDirectionalLightComponent* R = MenuRimLight.Get();
		if (bRim && !R)
		{
			R = NewObject<UDirectionalLightComponent>(W, TEXT("S47MenuRim"));
			R->SetupAttachment(W->GetRootComponent()); R->SetMobility(EComponentMobility::Movable);
			R->SetCastShadows(true); R->SetAtmosphereSunLight(false); R->SetForwardShadingPriority(-1);
			R->SetVolumetricScatteringIntensity(0.f); R->SetSpecularScale(.5f); R->SetLightSourceAngle(2.f);
			R->SetLightColor(FLinearColor(.42f, .55f, 1.f));
			R->RegisterComponent();
			MenuRimLight = R;
		}
		if (R)
		{
			if (R->IsVisible() != bRim) R->SetVisibility(bRim);
			constexpr float Close = 1.2f;
			constexpr float Road = .65f;
			// MENU-SHOTS5-20261202: the road and the wide shot get the same fill from the camera's side, so the dishes are no black shapes
			const float Side = Shot == 2 ? Close : (Shot == 1 || Shot == 3) ? Road : 0.f;
			if (bRim && Side > 0)
			{
				// MENU-SHOTS3-20261202: the close dish from the camera's side, a little from above and the right, so its face parts from the sky
				FVector Fwd = Aim - Eye; Fwd.Y = 0; Fwd = Fwd.GetSafeNormal();
				const FVector Right = FVector::CrossProduct(Fwd, FVector(0, 1, 0)).GetSafeNormal();
				R->SetWorldRotation(S47Three::DirToUE((Fwd - Right * .35 + FVector(0, -.3, 0)).GetSafeNormal()).Rotation());
				R->SetIntensity(Side);
			}
			else if (bRim)
			{
				// from high on the west and a little behind the dishes (three's -x, -z): it glances off the dishes' rims and the towers' sides
				R->SetWorldRotation(S47Three::DirToUE(FVector(.62, -.55, .38).GetSafeNormal()).Rotation());
				R->SetIntensity(Lux);
			}
		}
	}
}

// MENU-SHOTS3-20261202: where a dish's red lamp sits on the title: on the top of its rim
FVector US47Flow::MenuBeaconAt(const FS47DishArray& D, int32 I)
{
	const double Sc = D.Dishes.IsValidIndex(I) ? D.Dishes[I].Scale : 1.0;
	return D.RimTopAt(I) + FVector(0, .25 * Sc, 0);
}

// MENU-TALL-20261203: where the Tall One stands in the window shot, from the shot's own view (EyeMid, AimMid: the middle of its drift; FovV
// the vertical field, three.js): out on the ground just inside the array's fence (arrayLayout.ts FENCE_Z -20, S47ArrayFence; the array is
// to -z of it), right of the near dish's tower, its chest about a sixth of the picture in from the right edge and its feet a little under
// the horizon. The ground is the walker's own floor there (the title's parts have no collision to trace). Facing the window.
bool US47Flow::MenuTallPlace(const FVector& EyeMid, const FVector& AimMid, float FovV)
{
	AS47Walker* Walker = M ? M->Player.Get() : nullptr;
	if (!Walker) return false;
	constexpr double TallFenceZ = -20.0, TallChest = 1.45, TallFace = 2.15;
	// MENU-TALL2-20261203: on the picture, its chest over the lit tower base right of the near tower (0.9.238's capture: about .845 of the
	// width, .50 to .57 of the height down), its face a little under the horizon, its feet just in front of the fence so the lit chain-link
	// and base stand behind its head and torso
	constexpr double WantX = .69, WantFaceY = -.06;
	// MENU-TALL-SAVE-20261203: beyond the fence by the newest save's week, else default front .55
	const double FrontM = S47MenuTallSaveLocal::GMtsFront < 1e6 ? S47MenuTallSaveLocal::GMtsFront : .55;
	const FVector ViewFwd = (AimMid - EyeMid).GetSafeNormal();
	const FVector ViewRight = FVector::CrossProduct(ViewFwd, FVector(0, 1, 0)).GetSafeNormal();
	const FVector ViewUp = FVector::CrossProduct(ViewRight, ViewFwd).GetSafeNormal();
	FVector Flat(ViewFwd.X, 0, ViewFwd.Z);
	if (ViewRight.IsNearlyZero() || !Flat.Normalize()) return false;
	FVector2D ViewSize(16, 9);
	if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(ViewSize);
	const double TanV = FMath::Tan(FMath::DegreesToRadians(double(FMath::Clamp(FovV, 5.f, 120.f))) * .5);
	const double TanH = TanV * (ViewSize.X / FMath::Max(1.0, ViewSize.Y));
	// normalised device x and y of a point (three metres) in this view; false behind the eye
	const auto Ndc = [&](const FVector& P, double& OutX, double& OutY)
	{
		const FVector Rel = P - EyeMid;
		const double Depth = FVector::DotProduct(Rel, ViewFwd);
		if (Depth < .5) return false;
		OutX = FVector::DotProduct(Rel, ViewRight) / (Depth * TanH);
		OutY = FVector::DotProduct(Rel, ViewUp) / (Depth * TanV);
		return true;
	};
	const FS47DishArray* Dishes = M->SaroNight && M->SaroNight->Dishes.IsValid() ? M->SaroNight->Dishes.Get() : nullptr;
	double BestScore = 1e9;
	bool bAny = false;
	for (double Col = WantX - .2; Col <= WantX + .2; Col += .01)
	{
		const FVector Dir = (Flat + ViewRight * (Col * TanH)).GetSafeNormal();
		for (double Dist = 6; Dist <= 45; Dist += .1)
		{
			const FVector At = EyeMid + Dir * Dist;
			// in front of the fence (FrontM metres on the building's side, within 35 cm), its lit chain-link behind it
			if (FMath::Abs(At.Z - (TallFenceZ + FrontM)) > .35) continue;
			const double Ground = Walker->GroundAt(At.X, At.Z, EyeMid.Y + 8);
			if (!FMath::IsFinite(Ground) || Ground > EyeMid.Y + 1 || Ground < EyeMid.Y - 8) continue;
			const FVector Foot(At.X, Ground, At.Z);
			double ChestX, ChestY, FootX, FootY, FaceX, FaceY;
			if (!Ndc(Foot + FVector(0, TallChest, 0), ChestX, ChestY) || !Ndc(Foot, FootX, FootY) || !Ndc(Foot + FVector(0, TallFace, 0), FaceX, FaceY)) continue;
			if (FMath::Abs(ChestX) > .93 || FMath::Abs(FaceX) > .93 || FaceY > .9 || FootY < -.95) continue;
			// clear of every dish's tower (its foot about four metres across at scale 1)
			bool bByDish = false;
			if (Dishes) for (const FS47Dish& Dish : Dishes->Dishes) bByDish |= FVector2D::Distance(FVector2D(Dish.X, Dish.Z), FVector2D(Foot.X, Foot.Z)) < 4.5 * FMath::Max(.5, Dish.Scale);
			if (bByDish) continue;
			const double Score = FMath::Abs(ChestX - WantX) + .25 * FMath::Abs(FaceY - WantFaceY) + .02 * FMath::Abs(Foot.Z - (TallFenceZ + FrontM));
			if (Score < BestScore) { BestScore = Score; MenuTallFeet = Foot; bAny = true; }
		}
	}
	if (!bAny) return false;
	// facing the window, as the screen's tall one turns to the glass (three-space atan2 of z over x)
	MenuTallYaw = FMath::Atan2(EyeMid.Z - MenuTallFeet.Z, EyeMid.X - MenuTallFeet.X);
	double LogChestX = 0, LogChestY = 0, LogFaceX = 0, LogFaceY = 0, LogFootX = 0, LogFootY = 0;
	Ndc(MenuTallFeet + FVector(0, TallChest, 0), LogChestX, LogChestY); Ndc(MenuTallFeet + FVector(0, TallFace, 0), LogFaceX, LogFaceY); Ndc(MenuTallFeet, LogFootX, LogFootY);
	// (on the picture as fractions from its top left, as a capture is read)
	UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: stands at %s (three), %.1f m from the window's eye %s, score %.3f; on the picture face %.3f,%.3f chest %.3f,%.3f feet %.3f,%.3f (want chest x %.3f)"), *MenuTallFeet.ToString(),
		FVector::Dist(EyeMid, MenuTallFeet + FVector(0, TallFace, 0)), *EyeMid.ToString(), BestScore, (LogFaceX + 1) * .5, (1 - LogFaceY) * .5, (LogChestX + 1) * .5, (1 - LogChestY) * .5,
		(LogFootX + 1) * .5, (1 - LogFootY) * .5, (WantX + 1) * .5);
	return true;
}

// MENU-TALL-20261203: the Tall One in the window shot, each frame of the title (bShot: the window shot is on). Absent on about one cycle
// in three (seeded once a start; never the first cycle, nor in a -S47MenuShotsCapture run). It never moves its feet: the idle clip, a slow
// small turn of the head, and the eye glints' own rare blink. Unlit by the yard (s47.menu.TallWatch 1): the sky's light alone, no shadow.
void US47Flow::MenuTallWatch(bool bShot, const FVector& EyeMid, const FVector& AimMid, float FovV, const FVector& EyeNow, double T, int32 Cycle)
{
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (!W)
	{
		if (MenuTall || bMenuTallPlaced) MenuTallClear();
		return;
	}
	if (MenuTallScene.Get() != W) { MenuTallClear(); MenuTallScene = W; }
	if (MenuTallSeed == 0) MenuTallSeed = uint32(FMath::Rand()) * 2654435761u | 1u;
	static bool bCapRead = false, bCapture = false;
	if (!bCapRead) { bCapRead = true; FString Dir; bCapture = FParse::Value(FCommandLine::Get(), TEXT("S47MenuShotsCapture="), Dir) && !Dir.IsEmpty(); }
	const bool bThisCycle = bCapture || Cycle <= 0 || HashCombineFast(MenuTallSeed, uint32(Cycle)) % 3u != 0u;
	// MENU-TALL-SAVE-20261203: the newest save's card, read again every few seconds of the title (only its header)
	bool bFrontMoved = false;
	{
		using namespace S47MenuTallSaveLocal;
		if (GMtsReadAt < 0 || T < GMtsReadAt || T - GMtsReadAt > 3.)
		{
			GMtsReadAt = FMath::Max(0.0, T);
			double Front = TNumericLimits<double>::Max();
			bool bShow = true;
			{
				const TOptional<FS47SaveMeta> Newest = Saves.ContinueSave();
				const int32 SaveNight = Newest ? MtsNightOf(Newest->Chapter) : 0;
				// (a taking: the card's own field, or for a card written before it the taking night's notebook line)
				const bool bTaken = Newest && (Newest->TakenNight > 0 || Newest->Synopsis.Contains(TEXT("a gap in the night I cannot account for")));
				const FMtsWhere Wh = MtsFor(Newest.IsSet(), SaveNight, bTaken, bCapture);
				bShow = Wh.bShow;
				if (Wh.bShow && !Wh.bOwnFront) Front = Wh.FrontM;
				if (bShow != GMtsShow || Front != GMtsWant)
					UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: the newest save (%s, night %d%s): %s"), Newest ? *Newest->Id : TEXT("none"), SaveNight, bTaken ? TEXT(", a taking") : TEXT(""),
						!bShow ? TEXT("not on the title") : Wh.bOwnFront ? TEXT("inside the fence") : *FString::Printf(TEXT("%.1f m out beyond the fence"), -Wh.FrontM));
			}
			bFrontMoved = Front != GMtsWant;
			if (bFrontMoved) GMtsWant = GMtsFront = Front;
			GMtsShow = bShow;
		}
		if (!GMtsShow)
		{
			if (MenuTall || bMenuTallPlaced) MenuTallClear();
			MenuTallEyeKey = MenuTallAimKey = FVector::ZeroVector; // (placed afresh if it comes back)
			return;
		}
	}
	// the place: once, from the window shot's view (again if the shot's view is changed, s47.ui.MenuShotsCams, or the save moved it)
	if (bShot && (bFrontMoved || !EyeMid.Equals(MenuTallEyeKey, .01) || !AimMid.Equals(MenuTallAimKey, .01)))
	{
		MenuTallEyeKey = EyeMid; MenuTallAimKey = AimMid;
		bMenuTallPlaced = MenuTallPlace(EyeMid, AimMid, FovV);
		// MENU-TALL-SAVE-20261203: out beyond the fence and nowhere to stand there: a post nearer, then the next, as far as the fence
		while (!bMenuTallPlaced && S47MenuTallSaveLocal::GMtsFront < -.1)
		{
			S47MenuTallSaveLocal::GMtsFront = FMath::Min(0.0, S47MenuTallSaveLocal::GMtsFront + S47MenuTallSaveLocal::MtsPostM);
			bMenuTallPlaced = MenuTallPlace(EyeMid, AimMid, FovV);
		}
		if (!bMenuTallPlaced) { UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: nowhere at the fence in the window shot")); }
	}
	const bool bWant = bShot && bThisCycle && bMenuTallPlaced && !bMenuTallFailed;
	if (bWant && !MenuTall)
	{
		// the game's own Tall One: its Tripo body, clips and eye glints, built as the screen's tall one is (S47ScreenTall)
		MenuTall = MakeShared<FS47PaleBody>();
		MenuTall->CreatureAsset = S47KindBody::Tall; MenuTall->Style = ES47PaleStyle::Tall;
	}
	if (bWant && MenuTall && !MenuTall->bBuilt)
	{
		if (!MenuTall->Build(W, TEXT("#root"), TEXT("S47MenuTall")))
		{
			if (MenuTall->bFailed) { bMenuTallFailed = true; UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: no tall body in this build")); }
			return; // (the web not loaded yet: again next frame)
		}
		UPoseableMeshComponent* Skin = MenuTall->Creature.Mesh.Get();
		if (!Skin)
		{
			// (the old SC02 parts alone are not the Tall One: none on the title then, and not tried again on this title)
			UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: the Tall One's skin is not in this build, none on the title"));
			MenuTallClear();
			MenuTallScene = W; MenuTallEyeKey = EyeMid; MenuTallAimKey = AimMid; bMenuTallFailed = true;
			return;
		}
		// almost black: outside the yard's lights (their channel 0), the sky's light only; no shadow to give it away
		Skin->SetCastShadow(false);
		Skin->SetLightingChannels(false, true, false);
		MenuTallSince = T;
		UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: built (the sky's light only), %d eye glints"), MenuTall->Creature.Glints.Num());
	}
	if (!MenuTall || !MenuTall->bBuilt) return;
	if (UPoseableMeshComponent* Skin = MenuTall->Creature.Mesh.Get())
	{
		if (Skin->LightingChannels.bChannel0) Skin->SetLightingChannels(false, true, false);
	}
	if (bWant)
	{
		MenuTall->Act = ES47Clip::Num; MenuTall->Stand = ES47Clip::Idle;
		// a very slow, small turn of the head (about three degrees), never a step
		const double Since = MenuTallSince >= 0 ? T - MenuTallSince : 0.0;
		const double HeadTurn = .055 * FMath::Sin(Since * .19 + double(MenuTallSeed % 628u) * .01);
		MenuTall->Apply(true, MenuTallFeet, MenuTallYaw, MenuTallYaw + HeadTurn, 0, 0, Since, FS47PaleBody::EPose::Walk);
		if (!bMenuTallShown) { bMenuTallShown = true; UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: stands (cycle %d)"), Cycle); }
		// its eyes measured from the title's camera, a slightly cold white
		S47EyeGlint::SetViewer(S47Three::ToUE(EyeNow));
		constexpr float Gain = 3.f;
		S47EyeGlint::SetTint(MenuTall->Creature.Glints, FLinearColor(.82f, .92f, 1.f) * Gain);
		// MENU-TALL2-20261203: each glint a fixed few pixels across (both whole, set out of the head), from the title camera's own view
		{
			FVector2D EyeView(2560, 1440);
			if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(EyeView);
			const double EyePx = 3.5 * FMath::Max(1.0, EyeView.Y) / 1440.0;
			const double EyeDist = FVector::Dist(EyeNow, MenuTallFeet + FVector(0, 2.15, 0));
			const double PerPx = 2.0 * FMath::Tan(FMath::DegreesToRadians(double(FMath::Clamp(FovV, 5.f, 120.f))) * .5) / FMath::Max(1.0, EyeView.Y);
			S47EyeGlint::SetSize(MenuTall->Creature.Glints, EyePx * PerPx * EyeDist);
		}
		// MENU-TALL2-20261203: a faint cold light from behind and above, on its own lighting channel:
		// it touches only what faces away from the window, so the head's and shoulders' edge read barely and its front stays dark
		constexpr float RimLm = 60.f;
		UPointLightComponent* Rim = MenuTallRim.Get();
		if (RimLm > 0 && !Rim)
		{
			Rim = NewObject<UPointLightComponent>(W, TEXT("S47MenuTallRim"));
			Rim->SetupAttachment(W->GetRootComponent()); Rim->SetMobility(EComponentMobility::Movable);
			Rim->SetIntensityUnits(ELightUnits::Lumens); Rim->SetLightColor(FLinearColor(.55f, .68f, 1.f));
			Rim->SetAttenuationRadius(450); Rim->SetSourceRadius(4); Rim->SetCastShadows(false); Rim->SetVolumetricScatteringIntensity(0);
			Rim->SetLightingChannels(false, true, false);
			Rim->RegisterComponent();
			MenuTallRim = Rim;
		}
		if (Rim)
		{
			FVector Away = MenuTallFeet - EyeNow; Away.Y = 0;
			Away = Away.GetSafeNormal();
			Rim->SetWorldLocation(S47Three::ToUE(MenuTallFeet + Away * 1.6 + FVector(0, 2.9, 0)));
			Rim->SetIntensity(RimLm);
			if (Rim->IsVisible() != (RimLm > 0)) Rim->SetVisibility(RimLm > 0);
		}
	}
	else if (bMenuTallShown)
	{
		bMenuTallShown = false;
		MenuTall->Apply(false, MenuTallFeet, MenuTallYaw, MenuTallYaw, 0, 0, 0, FS47PaleBody::EPose::Walk);
		if (UPointLightComponent* Rim = MenuTallRim.Get()) Rim->SetVisibility(false);
		S47EyeGlint::SetViewer(TOptional<FVector>());
	}
}

// MENU-TALL-20261203: the menu's Tall One gone, every component of it (its skin, its glints, the old parts, a shadow twin), and the eye
// glints measured from the player's eye again. Called with the menu's other things (MenuShotClear) whatever way the title is left.
void US47Flow::MenuTallClear()
{
	S47EyeGlint::SetViewer(TOptional<FVector>());
	if (UPointLightComponent* Rim = MenuTallRim.Get()) Rim->DestroyComponent();
	MenuTallRim.Reset();
	if (MenuTall)
	{
		TArray<USceneComponent*> Under;
		UBoxComponent* Root = MenuTall->RootComp.Get();
		if (Root) Root->GetChildrenComponents(true, Under);
		if (USkeletalMeshComponent* Lead = MenuTall->LeadSkin.Get()) Under.AddUnique(Lead);
		for (int32 K = Under.Num() - 1; K >= 0; --K) if (USceneComponent* Part = Under[K])
		{
			if (AActor* Owner = Part->GetOwner()) Owner->RemoveInstanceComponent(Part);
			Part->DestroyComponent();
		}
		if (Root) Root->DestroyComponent();
		MenuTall.Reset();
		UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: gone (%d parts)"), Under.Num() + (Root ? 1 : 0));
	}
	MenuTallScene.Reset();
	MenuTallEyeKey = MenuTallAimKey = FVector::ZeroVector;
	MenuTallSince = -1;
	bMenuTallPlaced = bMenuTallFailed = bMenuTallShown = false;
}

void US47Flow::MenuShotClear()
{
	GMenuShotInside = false;
	MenuShotClock = 0; MenuShotLastT = -1;
	MenuShotLastShot = -1;
	MenuBeaconSaidShot = -1;
	MenuShotCapDir.Empty();
	bMenuShotCapRead = false;
	MenuShotCapDone.Reset();
	MenuShotCapStarted = -1;
	if (bMenuShotFade) if (APlayerController* FadePC = M && M->Hud ? M->Hud->GetOwningPlayerController() : nullptr) if (FadePC->PlayerCameraManager) FadePC->PlayerCameraManager->SetManualCameraFade(0.f, FLinearColor::Black, false);
	bMenuShotFade = false;
	if (TitleCamera)
	{
		if (UCameraComponent* Cam = TitleCamera->GetCameraComponent())
		{
			Cam->PostProcessBlendWeight = 0.f;
			FPostProcessSettings& PP = Cam->PostProcessSettings;
			PP.bOverride_ColorGainShadows = false;
			PP.bOverride_ColorGainHighlights = false;
			PP.bOverride_ColorSaturationShadows = false;
			PP.bOverride_ColorGainMidtones = false;
		}
	}
	// the menu's own lights never stand in play
	if (UPointLightComponent* L = MenuDeskLight.Get()) L->DestroyComponent();
	if (UDirectionalLightComponent* R = MenuRimLight.Get()) R->DestroyComponent();
	for (const auto& C : MenuDeskProps) if (C.IsValid()) C->DestroyComponent();
	MenuDeskProps.Reset();
	for (const auto& C : MenuBeaconBalls) if (C.IsValid()) C->DestroyComponent();
	for (const auto& L : MenuBeaconLights) if (L.IsValid()) L->DestroyComponent();
	MenuDeskLight.Reset(); MenuRimLight.Reset(); MenuBeaconBalls.Reset(); MenuBeaconLights.Reset();
	MenuTallClear(); // MENU-TALL-20261203
}

void US47Flow::TitleView(bool bOn)
{
	// MENU-SHOTS-20261202: the title's fade, its inside shot and its lights never outlive the title
	if (!bOn) MenuShotClear();
	if (!bOn && M->Life && M->Life->Sky.IsValid()) M->Life->Sky->MenuStarDim = 0; // MENU-V2-20261127
	APlayerController* PC = M->Hud ? M->Hud->GetOwningPlayerController() : nullptr;
	UWorld* World = GameWorld();
	if (!PC || !World) return;
	if (bOn)
	{
		if (!TitleCamera)
		{
			TitleCamera = World->SpawnActor<ACameraActor>();
			if (TitleCamera) TitleCamera->GetCameraComponent()->bConstrainAspectRatio = false;
		}
		TitleCam(M->T);
		if (TitleCamera) PC->SetViewTarget(TitleCamera);
	}
	else if (M->Player) PC->SetViewTarget(M->Player);
}

void US47Flow::PlayInput()
{
	// input.enabled, the pointer taken: the walker's eyes, the keys to the game
	TitleView(false);
	if (APlayerController* PC = M->Hud ? M->Hud->GetOwningPlayerController() : nullptr)
	{
		FInputModeGameOnly Mode;
		Mode.SetConsumeCaptureMouseDown(false);
		PC->SetInputMode(Mode);
		PC->bShowMouseCursor = false;
	}
}

// ---------- the title ----------

void US47Flow::MenuMusic()
{
	// Music on the title screen, from the first key or click: Tom's own "Signal 47 - menu" from the private
	// sound folder (Tom 5 Nov). "Signal to Noise" stays for the end, and for a clone without the private folder.
	if (M->Mode != EMode::Title || bInRadioStudio || (Opening && Opening->Active())) return;
	// audio.loop('music', 'titleMusic', { dest: audio.music, gain: 0.6 }): the one before stops
	// Refreshing title controls must not restart the VHS texture.
	// AMBIENT2-20261116 (Tom 16 Nov: «Mellom bølgene skal spille på STARTMENYEN»): INVASION's still bed between the waves, looped,
	// when build_music.py invasion has staged it; a refresh of the title keeps it where it is. Without it, Tom's menu track as before.
	const TCHAR* TitleBedFile = TEXT("music/s47_inv_mellom_bolgene.mp3");
	if (M->Audio && M->Audio->Ctx && M->Audio->Music && (TitleBed || S47Score::MediaPresent(TitleBedFile)))
	{
		if (!TitleBed)
		{
			M->Audio->Stop(TEXT("music"), 0.05f);
			TitleBed = FS47MediaSource::Open(M->Audio->Ctx.ToSharedRef(), TitleBedFile);
			if (TitleBed)
			{
				TitleBedLevel = M->Audio->Ctx->CreateGain();
				const double Now = M->Audio->Ctx->CurrentTime();
				// (in over 2.5 s, as INVASION brings it in under its banner; a little over the score's 0.36, since here it is alone)
				TitleBedLevel->Gain.SetValueAtTime(0., Now); TitleBedLevel->Gain.LinearRampToValueAtTime(.5, Now + 2.5);
				TitleBed->Connect(TitleBedLevel); TitleBedLevel->Connect(M->Audio->Music);
				const TWeakPtr<FS47MediaSource> Weak = TitleBed;
				TitleBed->OnEnded = [Weak] { if (const TSharedPtr<FS47MediaSource> B = Weak.Pin()) { B->Seek(0); B->Play(); } };
				TitleBed->Play();
				UE_LOG(LogS47Flow, Display, TEXT("S47: title music: Mellom bølgene (%.0f s, looped)"), TitleBed->Duration());
			}
		}
		if (TitleBed) { M->Audio->TitleTexture(true); return; }
	}
	if (M->Audio) M->Audio->Stop(TEXT("music"), 0.05f);
	if (M->Audio)
	{
		const TCHAR* Own = TEXT("lic:signal47_menu");const bool bOwn = M->Audio->Buf.Contains(Own);
		// Mastered 9.4 LU louder than the old track: the same level in the room.
		FS47Sound O; O.DestNode = M->Audio->Music; O.Gain = bOwn ? 0.2f : 0.6f; M->Audio->LoopSfx(TEXT("music"), bOwn ? Own : TEXT("titleMusic"), O); M->Audio->TitleTexture(true);
	}
}

void US47Flow::StopMusic(float Fade)
{
	// audio.stop('music', fade): setTargetAtTime(0, t, fade), gone after six of it
	StopTitleBed(Fade);
	if (M->Audio) { M->Audio->Stop(TEXT("music"), Fade); M->Audio->TitleTexture(false); }
}

void US47Flow::StopTitleBed(float Fade)
{
	if (!TitleBed) return;
	const TSharedPtr<FS47MediaSource> Bed = MoveTemp(TitleBed);
	const TSharedPtr<FS47GainNode> Level = MoveTemp(TitleBedLevel);
	TitleBed.Reset(); TitleBedLevel.Reset();
	Bed->OnEnded = nullptr;
	if (Fade <= 0.f || !M || !M->Audio || !M->Audio->Ctx || !Level)
	{
		Bed->Stop(); Bed->Disconnect(); if (Level) Level->Disconnect();
		return;
	}
	// down over the fade, then stopped and let go (the ticker's closure keeps both alive until then)
	const double Now = M->Audio->Ctx->CurrentTime();
	Level->Gain.CancelScheduledValues(Now); Level->Gain.SetValueAtTime(Level->Gain.ValueAt(Now), Now); Level->Gain.SetTargetAtTime(0., Now, FMath::Max(.05, Fade / 4.));
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Bed, Level](float) { Bed->Stop(); Bed->Disconnect(); Level->Disconnect(); return false; }), Fade * 1.5f + .1f);
}


#if WITH_DEV_AUTOMATION_TESTS
namespace
{
 // One unattended title journey per process. The input file contains steering targets,
 // never transforms to apply. Walker and the regular cab consume exactly the same axes.
 struct FCountyJourney
 {
  struct FTarget { FVector2D At; double Speed; int Stop; };
  TArray<FTarget> Path;
  int32 Logged=-1, Index=0, Stage=0, Stop=0, Cash=0;
  double Time=0, Idle=0, Fuel=0, Distance=0, OffAirWait=0;
  FVector2D Last=FVector2D::ZeroVector, DoorStep=FVector2D::ZeroVector, PhotoSpot=FVector2D::ZeroVector;
  bool bTown=false, bRadio=false;
  FString Print;

  bool Read(const FString& Dir)
  {
   TArray<FString> Lines;
   if (!FFileHelper::LoadFileToStringArray(Lines,*(Dir/TEXT("route.txt"))) || Lines.Num()>20000) return false;
   FVector2D Prev(35.4,-.4);
   int Next=1;
   for (const FString& Line : Lines)
   {
    TArray<FString> Row;
    if (Line.ParseIntoArrayWS(Row)!=4) return false;
    FTarget P{};
    if (!LexTryParseString(P.At.X,*Row[0]) || !LexTryParseString(P.At.Y,*Row[1])
        || !LexTryParseString(P.Speed,*Row[2]) || !LexTryParseString(P.Stop,*Row[3])
        || P.At.ContainsNaN() || !(P.Speed>=1. && P.Speed<=20.) || (P.At-Prev).Size()<=.01 || (P.At-Prev).Size()>1.6) return false;
    if (P.Stop)
    {
     const FVector2D Stops[]={{-458.1,2357.4925},{554.,1708.},{35.4,0.}};
     if (Next>3 || P.Stop!=Next || (P.At-Stops[Next-1]).Size()>.1) return false;
     ++Next;
    }
    Prev=P.At;
    Path.Add(P);
   }
   return Next==4 && Path.Last().Stop==3;
  }
  void Next(int To)
  {
   Time=Idle=0.; Stage=To;
   UE_LOG(LogS47Flow,Display,TEXT("S47 Journey stage=%d point=%d length=%.1f"),Stage,Index,Distance);
  }
  static void Photo(const FString& Dir,const TCHAR* Name)
  {
   FScreenshotRequest::RequestScreenshot(Dir/Name,true,false);
  }
  // Photographic comparison only. Never count a positioned view as a driven
  // route or write a route completion/save marker for it. This path is entered
  // from the isolated New Game harness once the real Jeep has been entered.
  int32 ViewIndex=0;
  FString ViewFile;
  struct FLens { int32 Id; FVector Eye, Aim; };
  TArray<FLens> Lenses;
  TArray<double> GpuSamples;
  FString CaptureCounty(US47Main* Game, const FString& Dir)
  {
   // E13 survey coordinates in metres, before the gameplay origin shift.
   // Foot lenses use the live ground below the camera. All cab positions use
   // the real suspension, eye and windshield. NM06/07 share a single station.
   struct FSite { int32 Id; double X,Y,Az,Height,Pitch; float Fov; };
   static constexpr FSite Sites[]={
    {1,630.,-985.,-94.,1.65,2.,54.43f},
    {2,-319.79,-902.04,167.98,0.,0.,90.f},
    {3,-811.45,-150.98,67.91,0.,0.,90.f},
    {4,-783.1,265.7,37.,.8,-11.,41.11f},
    {5,-229.4,685.6,3.7,0.,0.,90.f},
    {6,225.,985.8,90.,0.,0.,90.f},
    {8,194.4,1130.4,97.78,0.,0.,90.f}
   };
   static constexpr double Hours[]={14.,18.6,21.};
   static constexpr const TCHAR* Phase[]={TEXT("day"),TEXT("dusk"),TEXT("night")};
   const bool Contacts=FParse::Param(FCommandLine::Get(),TEXT("S47CountyGroundViews"));
   if (Contacts && Lenses.IsEmpty())
   {
    // Absolute survey centimetres, converted once per lens with the live origin.
    TArray<FString> Lines;
    if (!FFileHelper::LoadFileToStringArray(Lines,*(Dir/TEXT("ground.txt"))) ||
        Lines.IsEmpty() || Lines.Num()>32) return TEXT("invalid ground view list");
    for (const auto& Line:Lines)
    {
     TArray<FString> V;
     FLens L{};
     if (Line.ParseIntoArrayWS(V)!=7 || !LexTryParseString(L.Id,*V[0]) || L.Id<1 || L.Id>99 ||
         Lenses.ContainsByPredicate([&](const FLens& Existing){return Existing.Id==L.Id;})) return TEXT("ground view id");
     for (int I=0;I<3;++I)
      if (!LexTryParseString(L.Eye[I],*V[I+1]) || !LexTryParseString(L.Aim[I],*V[I+4])) return TEXT("ground coordinates");
     if (L.Eye.ContainsNaN() || L.Aim.ContainsNaN() || L.Eye.GetAbsMax()>201600. ||
         FVector::Dist(L.Eye,L.Aim)<10. || FVector::Dist(L.Eye,L.Aim)>3000.) return TEXT("ground view range");
     Lenses.Add(L);
    }
   }
   const int32 Count=Contacts ? Lenses.Num() : UE_ARRAY_COUNT(Sites);
   if (Stage==83)
   {
    if (Time>1.) FPlatformMisc::RequestExitWithStatus(false,0);
    return {};
   }
   const int32 Light=ViewIndex/Count, At=ViewIndex%Count;
   const FSite& Site=Sites[Contacts ? 0 : At];
   auto* D=Game->World->CabDrive();
   auto* Cab=Game->World->CabTruck();
   auto* PC=Game->Player->GetWorld()->GetFirstPlayerController();
   auto* Cam=PC ? PC->PlayerCameraManager.Get() : nullptr;
   if (!D || !Cab || !Cam || !D->Area || !Game->World->bDriving) return TEXT("survey lost driver");
   if (Stage==80)
   {
    if (At==0)
    {
     const double Delta=Hours[Light]*3600.-Game->Freeform->Clock();
     if (Delta<0. || !Game->Freeform->TestAdvance(Delta)) return TEXT("survey clock");
    }
    const FIntVector Origin=Game->Player->GetWorld()->OriginLocation;
    const double X=Site.X-Origin.X*.01, Z=Site.Y-Origin.Y*.01;
    const double Az=FMath::DegreesToRadians(Site.Az);
    // During foot views keep the parked Jeep out of frame on the approach.
    GpuSamples.Reset();
    if (Contacts)
    {
     const FLens& L=Lenses[At];
     const FVector Delta=L.Aim-L.Eye;
     const FVector Local=(L.Eye-FVector(Origin))*.01;
     const FS47View Foot{FVector(Local.X,Local.Z,Local.Y),FMath::Atan2(-Delta.X,-Delta.Y),
                          FMath::Atan2(Delta.Z,Delta.Size2D()),0.};
     D->Place(FVector(624.-Origin.X*.01,0.,-950.-Origin.Y*.01),0.);
     Game->Player->CameraOverride=[Foot](double,const FVector2D&,const FVector2D&,FS47View& Out){Out=Foot;return true;};
    }
    else if (Site.Height>0.)
    {
     if (!Game->Player->LandFloor) return TEXT("survey without terrain");
     const double Ground=Game->Player->LandFloor(X,Z);
     if (!FMath::IsFinite(Ground)) return TEXT("no ground at review lens");
     D->Place(Site.Id==1 ? FVector(624.-Origin.X*.01,0.,-950.-Origin.Y*.01) : FVector(-803.-Origin.X*.01,0.,230.-Origin.Y*.01),0.);
     const FS47View Foot{FVector(X,Ground+Site.Height,Z),-Az-(UE_DOUBLE_PI*.5),FMath::DegreesToRadians(Site.Pitch),0.};
     Game->Player->CameraOverride=[Foot](double,const FVector2D&,const FVector2D&,FS47View& Out){Out=Foot;return true;};
    }
    else
    {
     Game->Player->CameraOverride=DriveView;
     D->Place(FVector(X,0.,Z),-Az-(UE_DOUBLE_PI*.5));
    }
    Cam->SetFOV(Site.Fov);
    Game->World->HoldTruck(1.);
    ViewFile=Contacts ? Dir/FString::Printf(TEXT("GB%02d_%s.png"),Lenses[At].Id,Phase[Light]) :
                       Dir/FString::Printf(TEXT("NM%02d_%s.png"),Site.Id==6 && Light==2 ? 7 : Site.Id,Phase[Light]);
    if (FPaths::FileExists(ViewFile)) return TEXT("existing survey frame");
    Next(81);
    return {};
   }
   Cab->SetHeadlights(Light!=0 && Site.Height==0.);
   if (Contacts && Stage==81 && Time>=3.)
   {
    const double Ms=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
    if (Ms>0. && FMath::IsFinite(Ms)) GpuSamples.Add(Ms);
   }
   if (Stage==81 && Time>=(At==0 ? 8. : Contacts ? 6. : 4.))
   {
    if (FScreenshotRequest::IsScreenshotRequested()) return {};
    const FVector Eye=Cam->GetCameraLocation();
    if (Contacts)
    {
     if (FVector::Dist(Eye+FVector(Game->Player->GetWorld()->OriginLocation),Lenses[At].Eye)>2.) return TEXT("ground view eye mismatch");
     if (GpuSamples.Num()<20) return TEXT("no GPU samples");
     GpuSamples.Sort();
     const int32 N=GpuSamples.Num();
     UE_LOG(LogS47Flow,Display,TEXT("S47 contact %s n=%d median=%.4f p95=%.4f"),*FPaths::GetCleanFilename(ViewFile),
      N,GpuSamples[N/2],GpuSamples[FMath::CeilToInt(.95*N)-1]);
    }
    if (Site.Height==0. && FVector::Dist(Eye,S47Three::ToUE(D->CamPos))>15.) return TEXT("survey detached from cab");
    UE_LOG(LogS47Flow,Display,TEXT("S47 survey %s clock=%.2f eye=%s rot=%s fov=%.2f"),*FPaths::GetCleanFilename(ViewFile),
     Game->Freeform->Clock(),*Eye.ToString(),*Cam->GetCameraRotation().ToString(),Cam->GetFOVAngle());
    FScreenshotRequest::RequestScreenshot(ViewFile,false,false);
    Next(82);
   }
   else if (Stage==82 && Time>.4 && !FScreenshotRequest::IsScreenshotRequested() && FPaths::FileExists(ViewFile))
   {
    if (++ViewIndex==Count*int32(UE_ARRAY_COUNT(Hours)))
    {
     Game->Player->CameraOverride=MoveTemp(DriveView);
     Cam->UnlockFOV();
     UE_LOG(LogS47Flow,Display,TEXT("S47 County visual survey complete, positioned views only"));
     Next(83);
    }
    else Next(80);
   }
   return {};
  }
  decltype(AS47Walker::CameraOverride) DriveView;
  FString Tick(US47Main* Game, const FString& Dir, double Dt)
  {
   auto& P=*Game->Player;
   auto& World=*Game->World;
   auto& Session=*Game->Freeform;
   auto& Field=*Session.Field;
   Time+=Dt;
   P.TestMove=FVector2D::ZeroVector;
   P.bTestRun=false;
   const FVector2D Feet(P.Pos.X,P.Pos.Z);
   auto Walk=[&](double X,double Z,double Range)
   {
    const FVector2D Delta=FVector2D(X,Z)-Feet;
    if (Delta.Size()<Range) return true;
    P.Yaw=FMath::Atan2(-Delta.X,-Delta.Y);
    P.Pitch=-.05;
    P.TestMove=FVector2D(0.,-1.);
    P.bTestRun=Delta.Size()>2.;
    return false;
   };
   auto Use=[&](const TCHAR* Id, const FVector& Target)
   {
    const FVector Eye=P.EyeUE();
    const FVector Ray=Target.IsZero()? P.ForwardUE() : S47Three::ToUE(Target)-Eye;
    const FString Picked=Game->Inter->Pick(Eye,Ray);
    UE_LOG(LogS47Flow,Display,TEXT("S47 Journey pick=%s expected=%s feet=%s"),*Picked,Id,*Feet.ToString());
    if (!P.OnUse || Picked!=Id) return false;
    P.OnUse(Picked);
    return true;
   };
   // Isolated cold-load fixture only. These two positioned views are not a trip.
   if (Stage==90 || Stage==93 || (Stage>=95 && Stage<=97))
   {
    if (FScreenshotRequest::IsScreenshotRequested() || Time<(Stage==90 || Stage==96 ? 6. : 3.)) return {};
    if (Stage==90 || Stage==93 || Stage==95)
    {
     const float K=Game->EastWing->RoomLight(3);
     const bool On=Stage==93;
     UE_LOG(LogS47Flow,Display,TEXT("S47 County garage stage=%d room=%d light=%.3f"),Stage,Game->EastWing->RoomOfPlayer(),K);
     if (Game->EastWing->RoomOfPlayer()!=3 || !Session.HasPowerForReactiveLight() ||
         S47J::Bool(Game->EastWing->Save(),TEXT("garageTubes"),!On)!=On ||
         !FMath::IsFinite(K) || K<0.f || (On ? K<.8f : K>.05f)) return TEXT("garage tube state");
     if (Stage==90)
     {
      P.Place(32.85,4.1,0.);
      P.Pitch=0.;
      Next(91);
      return {};
     }
     if (Stage==93) { Photo(Dir,TEXT("garage-on.png")); Next(94);return {}; }
    }
    ULevel* Radio=S47CountyMap::FindLayer(P.GetWorld(),S47CountyMap::Radio);
    if (!Radio) return TEXT("missing radio level");
    if (Stage==95)
    {
     for (AActor* A:Radio->Actors)
     {
      if (!IsValid(A) || !A->ActorHasTag(TEXT("S47TownPart.radio.SM_TR_Radio_Glass")) || !A->GetRootComponent()) continue;
      const FTransform Frame=A->GetRootComponent()->GetComponentTransform();
      const FVector At=S47Three::ToThree(Frame.TransformPosition(FVector(137.,157.,125.)));
      const FVector To=S47Three::ToThree(Frame.TransformPosition(FVector(152.,546.,115.)))-At;
      const FS47View View{At,FMath::Atan2(-To.X,-To.Z),FMath::Atan2(To.Y,FVector2D(To.X,To.Z).Size()),0.};
      P.Place(At.X,At.Z,View.Yaw);
      P.CameraOverride=[View](double,const FVector2D&,const FVector2D&,FS47View& Out){Out=View;return true;};
      Next(96);
      return {};
     }
     return TEXT("missing radio glass");
    }
    if (Stage==96)
    {
     TSet<FName> Found;
     for (AActor* A:Radio->Actors)
     {
      if (!IsValid(A)) continue;
      auto* C=Cast<ULocalLightComponent>(A->GetRootComponent());
      if (!C) continue;
      for (const FName Tag:C->ComponentTags)
      {
       const FString Id=Tag.ToString();
       const bool Control=Id.StartsWith(TEXT("S47TownLight_radio_can_control_"));
       if (!Control && !Id.StartsWith(TEXT("S47TownLight_radio_can_studio_"))) continue;
       const bool Lit=!A->IsHidden() && C->IsVisible() && !C->bHiddenInGame && C->Intensity>0.f;
       UE_LOG(LogS47Flow,Display,TEXT("S47 County lamp %s lit=%d intensity=%.2f"),*Id,Lit,C->Intensity);
       if (Found.Contains(Tag) || !C->IsRegistered() || Lit!=Control ||
           FVector::DistSquared(P.EyeUE(),C->GetComponentLocation())>FMath::Square(2000.)) return TEXT("radio night lamp state");
       Found.Add(Tag);
      }
     }
     if (Found.Num()!=9) return TEXT("unexpected radio lamp count");
     for (int32 I=1; I<=5; ++I)
      if (!Found.Contains(FName(*FString::Printf(TEXT("S47TownLight_radio_can_control_%d"),I))) ||
          (I<=4 && !Found.Contains(FName(*FString::Printf(TEXT("S47TownLight_radio_can_studio_%d"),I))))) return TEXT("missing radio fixture");
     Photo(Dir,TEXT("control.png")); Next(97);return {};
    }
    for (const TCHAR* Name:{TEXT("garage-off.png"),TEXT("garage-on.png"),TEXT("control.png")})
     if (!FPaths::FileExists(Dir/Name)) return TEXT("missing lamp shot");
    Next(98);
    return {};
   }
   if (Stage==91 || Stage==92 || Stage==94)
   {
    if (Time<2. || FScreenshotRequest::IsScreenshotRequested()) return {};
    if (Stage==91) { Photo(Dir,TEXT("garage-off.png")); Next(92); return {}; }
    if (!Use(TEXT("eastwing:garage-switch"),FVector(32.85,1.3,5.239))) return TEXT("garage switch pick");
    Next(Stage+1);
    return {};
   }
   // 1420 AM is silent in daylight. Keep the clock, cab, programme and events
   // running until sign-on. Only this bounded, stationary wait is outside the drive budget.
   if (Stage==70)
   {
    if (!World.bDriving || !World.CabDrive() || !World.CanGetOut() || !Path.IsValidIndex(Index-1)
        || (FVector2D(World.CabDrive()->Pos.X,World.CabDrive()->Pos.Z)-Path[Index-1].At).Size()>1.)
     return TEXT("left parking spot before Night Line");
    if (!S47NightLine::OnAir(Session.Clock()))
    {
     OffAirWait+=Dt;
     if (OffAirWait>1500.) return TEXT("station sign-on never reached");
     return {};
    }
    UE_LOG(LogS47Flow,Display,TEXT("S47 Journey broadcast window clock=%.2f waited=%.1f"),Session.Clock(),OffAirWait);
    Next(7);
    return {};
   }
   if (Stage!=6 && Time>40.) return FString::Printf(TEXT("action stalled at %s"),*Feet.ToString());
   if (Stage>=80 && Stage<=83) return CaptureCounty(Game,Dir);
   if (World.bBusy) return {};
   const FVector Jeep=World.bDriving && World.CabDrive()?World.CabDrive()->Pos:World.ServicePosition();
   const FVector2D Truck(Jeep.X,Jeep.Z);
   switch (Stage)
   {
    case 0:
    {
     if (!Read(Dir) || !Game->EastWing || !Game->EastWing->GarageShut() || Game->Web->DishCount()!=27)
      return TEXT("route, arrays or garage");
     // Live walker binding, both edges and the centre of the truck ramp.
     if (!P.LandFloor) return TEXT("missing walker terrain query");
     for (double X : {6.7, 9.8, 12.9})
      for (double Z : {12.4, 14.5, 16.6})
      {
       const double Height=P.LandFloor(X,Z);
       if (!FMath::IsNearlyEqual(Height,-.6*(Z-12.4)/4.2,.001))
        return FString::Printf(TEXT("ramp x=%.2f z=%.2f height=%.4f"),X,Z,Height);
      }
     UE_LOG(LogS47Flow,Display,TEXT("S47 Journey truck ramp 9 points: 0/-30/-60 cm"));
     Next(20); break;
    }
    case 20:
    {
     if (Time<.5) break;
     Photo(Dir,TEXT("mailbox.png"));
     Next(21); break;
    }
    case 21:
    {
     if (Time<.5) break;
     UE_LOG(LogS47Flow,Display,TEXT("S47 Journey mailbox floor=%.4f eye=%s ray=%s"),P.FloorY,*P.EyeUE().ToString(),*P.ForwardUE().ToString());
     if (FMath::Abs(P.FloorY + .576) > .04 || FMath::Abs(P.EyeUE().Z - 104.4) > 4.) return TEXT("operator not on visible grade");
     if (!Use(TEXT("ff:mail:box"),FVector::ZeroVector)) return TEXT("missed mailbox");
     Next(1); break;
    }
    case 1:
     if (Time<1. || Session.StationLocked()) break;
     if (Game->UI->Modal()) Game->UI->Close(true);
     Next(2); break;
    case 2:
     if (Walk(35.4,29.,.4)) Next(3);
     break;
    case 3:
     if (Walk(38.,6.85,.35))
     {
      if (!Use(TEXT("eastwing:garage-door-out"),FVector(38.1,1.35,5.535))) return TEXT("missed opener");
      Next(4);
     }
     break;
    case 4:
     if (Time<10. || Game->EastWing->GarageShut()) break;
     Photo(Dir,TEXT("garage.png")); Next(40); break;
    case 40:
     if (Walk(35.4,6.6,.25)) Next(41);
     break;
    case 41:
     if (Walk(35.4,2.48,.17)) Next(5);
     break;
    case 5:
     if ((Feet-Truck).Size()>3.2) return TEXT("Jeep not within reach");
     if (!Use(TEXT("truck"),Jeep+FVector(0.,1.3,0.))) return TEXT("missed truck");
     Next(51); break;
    case 51:
     if (!World.bDriving || !World.CabDrive()) break;
     if (Time>.6)
     {
      if (FParse::Param(FCommandLine::Get(),TEXT("S47CountyViews")))
      {
       DriveView=P.CameraOverride;
       Next(80); break;
      }
      Last=Truck;
      if (!Game->CabRadioOn()) Game->RadioPower();
      Next(6);
     }
     break;
    case 6:
    {
     auto* D=World.CabDrive();
     if (!D || !World.bDriving || !Path.IsValidIndex(Index)) return TEXT("lost cab");
     const FVector2D Here(D->Pos.X,D->Pos.Z);
     const double Delta=(Here-Last).Size();
     if (Delta>6.) return TEXT("discontinuous drive");
     Last=Here; Distance+=Delta;
     while (!Path[Index].Stop && (Path[Index+1].At-Here).SizeSquared()<=(Path[Index].At-Here).SizeSquared()) ++Index;
     const double Cross=(Here-Path[Index].At).Size();
     if (Stop==2 && !bTown && (Here-FVector2D(-423.,2882.)).Size()<6.)
     {
      bTown=true; Photo(Dir,TEXT("caliche.png"));
      UE_LOG(LogS47Flow,Display,TEXT("S47 Journey Caliche %s"),*Here.ToString());
     }
     if (Index%300==1 && Index!=Logged) UE_LOG(LogS47Flow,Display,TEXT("S47 Journey progress %d %s speed %.2f gap %.2f"),Index,*Here.ToString(),D->Speed,Cross);
     Logged=Index;
     Idle=Delta<.01 ? Idle+Dt : 0.;
     if (Cross>5.5 || Idle>6. || !D->bEngine || D->Reversing())
      return FString::Printf(TEXT("stalled at %s h=%.3f speed=%.2f gap=%.2f engine=%d reverse=%d fuel=%.3f"),
       *Here.ToString(),D->Heading,D->Speed,Cross,D->bEngine,D->Reversing(),Field.VehicleFuel());
     // Curvature steering, and a braking envelope over the next 60 metres.
     int Aim=Index;
     const double Lead=FMath::Clamp(2.9+.44*D->Speed,3.,11.);
     double V=Path[Index].Speed;
     for (int K=Index;K<Path.Num();++K)
     {
      const double Gap=(Path[K].At-Here).Size();
      if (Gap>60.) break;
      if (Aim==K && Gap<Lead && !Path[K].Stop) ++Aim;
      if (Path[K].Stop)
      {
       V=FMath::Min(V,FMath::Sqrt(5.*FMath::Max(0.,Gap-.25)));
       if (Gap<.65)
       {
        V=0.;
        if (FMath::Abs(D->Speed)<.25 && World.CanGetOut())
        {
         Stop=Path[K].Stop;Index=K+1;
         UE_LOG(LogS47Flow,Display,TEXT("S47 Journey stop=%d at=%s fuel=%.6f cash=%d"),Stop,*Here.ToString(),Field.VehicleFuel(),Session.Budget());
         Photo(Dir,Stop==1?TEXT("mesa.png"):Stop==2?TEXT("am.png"):TEXT("home.png"));
         if (Stop==2) UE_LOG(LogS47Flow,Display,TEXT("S47 Journey parked for Night Line clock=%.2f"),Session.Clock());
         Next(Stop==2?70:7); return {};
        }
       }
       break;
      }
      V=FMath::Min(V,FMath::Sqrt(FMath::Square(Path[K].Speed)+5.*Gap));
     }
     const FVector2D To=Path[Aim].At-Here;
     const double Right=To.X*FMath::Cos(D->Heading)-To.Y*FMath::Sin(D->Heading);
     const double Steering=D->SteerFor(2.*Right/FMath::Max(4.,To.SizeSquared()));
     P.TestMove=FVector2D(Steering,FMath::Clamp((D->Speed-V)*.8,-1.,1.));
     break;
    }
    case 7:
    {
     if (Time<.5) break;
     if (Stop==2)
     {
      if (!Game->CarRadio || !Game->Radio) return TEXT("no station");
      if (!Game->CabRadioOn()) { Game->RadioPower(); break; }
      if (Game->CarRadio->Station!=TEXT("caliche")) { Game->TurnRadio(); break; }
      auto Station=Game->Radio->Stations.FindRef(TEXT("caliche"));
      if (!Station) return TEXT("missing 1420 station");
      if (FMath::FloorToInt(Time/5.)!=FMath::FloorToInt((Time-Dt)/5.))
       UE_LOG(LogS47Flow,Display,TEXT("S47 Journey receiver clock=%.2f cab=%d heard=%d awake=%d listeners=%d segment=%s trackFailed=%d"),
        Session.Clock(),Game->CarRadio->Live(),Game->bRadioHeard,Station->Awake(),Station->Listeners,
        Station->Queue.IsEmpty()?TEXT("empty"):*Station->Seg().Kind,Station->bTrackFailed);
      if (!Game->CarRadio->Live() || !Game->bRadioHeard || !Station->Awake() || !Station->Listeners || Station->Queue.IsEmpty() || !Station->OnAir()) break;
      const auto Track=Station->TrackEl();
      if (!(Track && !Track->Paused() && Track->CurrentTime()>.05) && !Station->HostStatus().bPlaying && !Station->CallerStatus().bPlaying) break;
      bRadio=true;
      UE_LOG(LogS47Flow,Display,TEXT("S47 Journey 1420 live, listeners=%d clock=%.2f segment=%s track=%.2f host=%d caller=%d"),
       Station->Listeners,Session.Clock(),*Station->Seg().Kind,Track && !Track->Paused()?Track->CurrentTime():0.,
       Station->HostStatus().bPlaying,Station->CallerStatus().bPlaying);
     }
     if (!World.GetOutHere()) return TEXT("failed to park");
     Next(Stop==1?8:Stop==2?13:17);
     break;
    }
    case 8:
     if (Time>.5) Next(Feet.X>Truck.X ? 9 : 11);
     break;
    case 9:
     if (Walk(Truck.X+2.,Truck.Y-3.9,.2)) Next(10);
     break;
    case 10:
     if (Walk(Truck.X-2.1,Truck.Y-3.9,.2)) Next(11);
     break;
    case 11:
     if (Walk(-460.0441,2357.4925,.25))
     {
      Cash=Session.Budget(); Fuel=Field.VehicleFuel();
      if (!Use(TEXT("ff:pump"),FVector(-461.5941,-86.7081,2357.4925))) return TEXT("REGULAR not picked");
      Next(12);
     }
     break;
    case 12:
     if (Field.PumpCharges()==0 && Field.PumpActive()) break;
     if (Field.PumpActive() && !Use(TEXT("ff:pump"),FVector(-461.5941,-86.7081,2357.4925))) return TEXT("pump stop missed");
     if (Session.Budget()!=Cash-1 || Field.PumpCharges()!=1 || Field.VehicleFuel()<=Fuel || Field.PumpActive()) return TEXT("sale mismatch");
     UE_LOG(LogS47Flow,Display,TEXT("S47 Journey paid $1, fuel %.5f to %.5f"),Fuel,Field.VehicleFuel());
     Photo(Dir,TEXT("paid.png")); Next(5); break;
    case 13:
    {
     if (Time<.5) break;
     // Walk clear of the bonnet before aiming across the Jeep. Return along
     // that same side to the door, so both use and sight keep normal collision.
     if (Index<2 || Path[Index-1].Stop!=2) return TEXT("missing AM approach");
     DoorStep=Feet;
     PhotoSpot=Feet+4.*(Path[Index-1].At-Path[Index-2].At).GetSafeNormal();
     Next(131); break;
    }
    case 131:
    {
     if (!Walk(PhotoSpot.X,PhotoSpot.Y,.23)) break;
     // Expected E13 facade independent of the album's live actor resolver.
     const FVector Target(572.15,-62.667,1725.);
     const FVector To=Target-FVector(P.Pos.X,P.FloorY+P.Eye,P.Pos.Z);
     P.Yaw=FMath::Atan2(-To.X,-To.Z);
     P.Pitch=FMath::Atan2(To.Y,FVector2D(To.X,To.Z).Size());
     if (!Game->FieldCamera || !Game->Night->Album) return TEXT("field camera unavailable");
     Game->FieldCamera->Raise(true); Next(14);break;
    }
    case 14:
    {
     if (Time<.6) break;
     Game->FieldCamera->Sync();
     ULevel* Radio = S47CountyMap::FindLayer(P.GetWorld(), S47CountyMap::Radio);
     if (!Radio) return TEXT("missing local AM layer");
     int32 Tagged=0, Lit=0;
     double Lumens=0.;
     for (AActor* A : Radio->Actors)
     {
      if (!IsValid(A)) continue;
      auto* C = Cast<ULocalLightComponent>(A->GetRootComponent());
      if (!C || !C->ComponentTags.ContainsByPredicate([](FName Tag){return Tag.ToString().StartsWith(TEXT("S47TownLight_radio_"));})) continue;
      ++Tagged;
      if (!A->IsHidden() && C->IsRegistered() && C->IsVisible() && !C->bHiddenInGame && C->Intensity>0.f &&
          FVector::DistSquared(P.EyeUE(),C->GetComponentLocation()) < FMath::Square(12000.))
      {
       ++Lit;
       Lumens+=C->Intensity;
      }
     }
     UE_LOG(LogS47Flow,Display,TEXT("S47 Journey radio lamps live=%d/%d lumens=%.1f"),Lit,Tagged,Lumens);
     if (!Lit) return TEXT("no live radio lights near camera");
     // Finish the viewport readback before closing the shutter.
     Photo(Dir,TEXT("studio.png")); Next(132);break;
    }
    case 132:
    {
     if (Time<.5) break;
     Game->FieldCamera->Sync();
     UE_LOG(LogS47Flow,Display,TEXT("S47 Journey shutter area=%s eye=%s ray=%s"),*World.Area,*P.EyeUE().ToString(),*P.ForwardUE().ToString());
     FHitResult Sight;
     if (P.GetWorld()->LineTraceSingleByChannel(Sight,P.EyeUE(),P.EyeUE()+P.ForwardUE()*4000.,ECC_Visibility,
         FCollisionQueryParams(SCENE_QUERY_STAT(S47CountyShutter),true)))
      UE_LOG(LogS47Flow,Display,TEXT("S47 Journey sight %s at %.2f m"),*GetNameSafe(Sight.GetComponent()),Sight.Distance/100.);
     const auto Shot=Game->Night->Album->Expose();
     Game->FieldCamera->Raise(false); Game->UI->Viewfinder(false);
     UE_LOG(LogS47Flow,Display,TEXT("S47 Journey photograph %s %s pose=%d bytes=%d"),*Shot.Id,*Shot.Text,Shot.Pose && Shot.Pose->Valid(),Shot.Url.Len());
     if (!Shot.Pose || !Shot.Pose->Valid() || !Shot.Url.StartsWith(TEXT("data:image/")) ||
         (!Shot.Text.Contains(TEXT("1420")) && !Shot.Text.Contains(TEXT("studio")) && !Shot.Text.Contains(TEXT("Earl at the microphone"))))
      return TEXT("missing radio photograph");
     Print=Shot.Id;
     Next(15);break;
    }
    case 15:
     if (Time>.7 && Walk(DoorStep.X,DoorStep.Y,.23)) Next(5);
     break;
    case 17:
     if (Time<1.) break;
     if (!bTown || !bRadio || Print.IsEmpty() || Distance<12000. || Index!=Path.Num() || !S47SaroSave::InStation(Game))
      return TEXT("incomplete circuit");
     P.TestMove.Reset(); Next(18); break;
   }
   return {};
  }
 };
}
#endif

void US47Flow::StoryTitleTest(double Dt)
{
#if WITH_DEV_AUTOMATION_TESTS
	// Focused disk round trip on an empty disposable profile. Station fixture, not a route test.
	static const bool bCountyFile = FParse::Param(FCommandLine::Get(), TEXT("S47CountyFileTest"));
	if (bCountyFile)
	{
		if (StoryTitleTestStage < 0) return;
		StoryTitleTestT += Dt;
		auto Fail = [&](const FString& Reason)
		{
			StoryTitleTestStage = -1;
			UE_LOG(LogS47Flow, Error, TEXT("S47 County file FAIL: %s"), *Reason);
			FPlatformMisc::RequestExitWithStatus(false, 1);
		};
		const bool bCircuit = FParse::Param(FCommandLine::Get(), TEXT("S47CountyCircuit"));
		static FCountyJourney Journey;
		if (StoryTitleTestT > (bCircuit && StoryTitleTestStage==3 ? 2000.+Journey.OffAirWait : StoryTitleTestStage==5 ? 55. : 15.)) { Fail(TEXT("timed out")); return; }
		if (StoryTitleTestT < 2. || bStarting || !M || !M->Web || !M->Web->IsLoaded()) return;
		const bool bRead = FParse::Param(FCommandLine::Get(), TEXT("S47Title"));
		const bool bTravel = bRead && FParse::Param(FCommandLine::Get(), TEXT("S47CountyTravelTest"));
		FString User;
		if (!FApp::IsUnattended() || !FParse::Value(FCommandLine::Get(), TEXT("UserDir="), User)
			|| !User.StartsWith(TEXT("/tmp/s47-ap2-case-")) || User.Contains(TEXT("..")) ||
			!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Saves.Dir), User)
			|| !S47CountyMap::IsCountyE(GameWorld()))
		{ Fail(TEXT("requires isolated County profile on Caliche_E")); return; }
		const bool bNew = FParse::Param(FCommandLine::Get(), TEXT("S47CountyNewTest"));
		const bool bLights = bCircuit && bTravel && !bNew && FParse::Param(FCommandLine::Get(),TEXT("S47CountyLights"));
		if (bLights && StoryTitleTestStage==5)
		{
			if (!M->Player || !M->World || !M->IsFreeform() || !M->Freeform || !M->Freeform->Field || !M->EastWing ||
				!M->Inter || !M->Night || bDevRun || CaseId!=1) { Fail(TEXT("lost restored session")); return; }
			const FString Error=Journey.Tick(M,User,Dt);
			if (!Error.IsEmpty()) { Fail(FString::Printf(TEXT("lamp stage %d: %s"),Journey.Stage,*Error)); return; }
			if (Journey.Stage!=98) return;
			UE_LOG(LogS47Flow,Display,TEXT("S47 County lights PASS"));
			StoryTitleTestStage=-1;
			FPlatformMisc::RequestExitWithStatus(false,0);
			return;
		}
		if (bCircuit && bNew && StoryTitleTestStage==3)
		{
			if (!M->Player || !M->World || !M->IsFreeform() || !M->Freeform || !M->Freeform->Field ||
				!M->Inter || !M->Night || bDevRun || CaseId!=1) { Fail(TEXT("lost live session")); return; }
			const FString Error=Journey.Tick(M,User,Dt);
			if (!Error.IsEmpty())
			{
				Fail(FString::Printf(TEXT("route stage %d index %d: %s"),Journey.Stage,Journey.Index,*Error)); return;
			}
			if (Journey.Stage!=18) return;
			if (!ManualSaveBlock().IsEmpty()) { if (Journey.Time>12.) Fail(ManualSaveBlock()); return; }
			FString Why;
			if (!WriteSave(TEXT("manual"),0,Why)) {Fail(Why);return;}
			StoryTitleTestStage=4;
			StoryTitleTestT=0.;
			return;
		}
		if (bNew && StoryTitleTestStage!=4)
		{
			if (!bTravel)
			{ Fail(TEXT("NEW GAME requires title travel into E")); return; }
			if (M->Mode == EMode::Title)
			{
				if (Saves.List().Num() || M->Mode != EMode::Title)
				{ Fail(TEXT("NEW GAME requires an empty title profile")); return; }
				if (!StoryTitleTestStage)
				{
					if (!TitleEl || M->UI->Modal()) return;
					const auto Menu = StaticCastSharedPtr<SS47Title>(TitleEl);
					if (!Menu->ChooseLineForTest(TEXT("NEW GAME"))) return;
					StoryTitleTestStage = 2;
					UE_LOG(LogS47Flow,Display,TEXT("S47 County file: chose NEW GAME on Caliche_E"));
					return;
				}
				if (!M->UI->Modal()) return;
				const auto Panel = FSlateApplication::Get().GetKeyboardFocusedWidget();
				if (!Panel || Panel->GetType() != TEXT("SS47FreeformStart")) return;
				StoryTitleTestStage = 1; StoryTitleTestT = 0.;
				Panel->OnKeyDown(Panel->GetCachedGeometry(), FKeyEvent(EKeys::Enter, FModifierKeysState(), 0, false, 0, 0));
				return;
			}
			if (StoryTitleTestStage != 1 || M->Mode != EMode::Play
				|| !M->Player || !M->Freeform || !M->Freeform->Field || !M->World || !M->World->SaroTruck()
				|| bDevRun || CaseId != 1 || !M->Freeform->bMailboxStart || !M->Freeform->StationLocked()
				|| !M->Player->Walkable(M->Player->Pos.X, M->Player->Pos.Z)
				|| FMath::Abs(M->Player->Pos.X-(FS47MailBoxModel::PostX-.95)) > .2
				|| FMath::Abs(M->Player->Pos.Z-(FS47MailBoxModel::PostZ+1.35)) > .2)
			{ Fail(TEXT("NEW GAME did not start at the locked station mailbox")); return; }
			StoryTitleTestStage = bCircuit ? 3 : -1;
			UE_LOG(LogS47Flow,Display,TEXT("S47 County file NEW GAME: mailbox %s cash=%d fuel=%.3f"),
				*M->Player->Pos.ToString(), M->Freeform->Budget(), M->Freeform->Field->VehicleFuel());
			return;
		}
		const bool bDirectTitleContinue = StoryTitleTestStage == 0 && S47CountyMap::IsCountyE(GameWorld()) && M->Mode == EMode::Title;
		if (bTravel && StoryTitleTestStage != 1 && !bDirectTitleContinue && !(bCircuit && bNew && StoryTitleTestStage==4))
		{ Fail(TEXT("missing County title session")); return; }
		if (StoryTitleTestStage == 0)
		{
			if (bRead)
			{
				if (M->Mode != EMode::Title || !TitleEl || M->UI->Modal()) return;
				const TOptional<FS47SaveMeta> Case = Saves.ContinueSave();
				if (!Case || Case->CaseId != 1 || Case->bChewed || Case->Id != S47Saves::SaveId(1,Case->Kind,Case->Slot))
				{ Fail(TEXT("unexpected Continue target")); return; }
				if (Case->Kind != TEXT("manual") || Case->Slot != 0)
				{
					// Full journey profile: a later event can follow the manual save.
					bool bAfterManual = false;
					if (bCircuit && bTravel && Case->Kind == TEXT("auto") && !Case->Photos.IsEmpty())
						for (const auto& Manual : Saves.List(1))
							if (Manual.Id == S47Saves::SaveId(1,TEXT("manual"),0) && !Manual.bChewed &&
								Manual.SavedAt < Case->SavedAt && Manual.Photos == Case->Photos) bAfterManual = true;
					if (!bAfterManual) { Fail(TEXT("missing earlier manual with same album")); return; }
				}
				CountyContinue = FCountyContinueProof{};
				CountyContinue.Before = Case->Id;
				const auto Menu = StaticCastSharedPtr<SS47Title>(TitleEl);
				if (!Menu->ChooseLineForTest(TEXT("CONTINUE"))) return;
			}
			else
			{
				if (M->Mode != EMode::Play || !M->IsFreeform() || !M->Player || !M->Freeform || CaseId != 1
					|| bDevRun || Saves.List().Num() != 0)
				{ Fail(TEXT("requires real, empty case 1")); return; }
				const FVector Console = S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));
				M->Player->Place(Console.X, Console.Z + 1.1, .12);
				M->Freeform->Earn(7);
			}
			StoryTitleTestStage = 1;
			StoryTitleTestT = 0.;
			return;
		}
		if (M->Mode != EMode::Play || !M->IsFreeform() || !M->Player || !M->Freeform
			|| !M->Freeform->Field || !M->World || !M->Night || CaseId != 1 || bDevRun ||
			!S47SaroSave::InStation(M))
		{ Fail(TEXT("not active in SARO")); return; }
		if (!bRead)
		{
			const FString Block = ManualSaveBlock();
			if (!Block.IsEmpty()) { Fail(Block); return; }
			FString Error;
			if (!WriteSave(TEXT("manual"), 0, Error)) { Fail(Error); return; }
		}
		const bool bContinue = bRead && !bNew;
		S47J::FObj Disk;
		if (bContinue)
		{
			if (!CountyContinue.Input || CountyContinue.Before.IsEmpty() || !CountyContinue.Selected.Equals(CountyContinue.Before,ESearchCase::CaseSensitive))
			{ Fail(TEXT("CONTINUE selection mismatch")); return; }
			Disk = CountyContinue.Input;
		}
		else
		{
			// Verify the slot WriteSave wrote, even if the normal event pump has
			// already saved again. Only the next title process chooses CONTINUE.
			const FString ManualId = S47Saves::SaveId(1, TEXT("manual"), 0);
			const auto Entries = Saves.List(1);
			const auto* Entry = Entries.FindByPredicate([&](const FS47SaveMeta& Item){ return Item.Id == ManualId; });
			if (!Entry || Entry->bChewed || Entry->Kind != TEXT("manual") || Entry->CaseId != 1 || Entry->Slot != 0)
			{ Fail(TEXT("missing manual slot")); return; }
			Disk = Saves.Load(ManualId);
			UE_LOG(LogS47Flow, Display, TEXT("S47 County manual readback id=%s latest=%s"), *ManualId, *Entries[0].Id);
		}
		FStart Check;
		Check.State = Disk;
		S47CountySave::FPose Expected;
		const FVector Feet(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
		if (CaseMap(Disk) != ECaseMap::County || !ResolveCountyCase(GameWorld(), Check, Expected)
			|| !Feet.Equals(Expected.Feet, .03) || !M->World->SaroTruck()
			|| !M->World->SaroTruck()->Position.Equals(Expected.Truck, .03))
		{ Fail(TEXT("saved positions disagree with live positions")); return; }
		if (bContinue)
		{
			const auto Free = S47J::Obj(Disk,TEXT("freeform"));
			const auto Field = S47J::Obj(Free,TEXT("field"));
			if (S47J::Num(Free,TEXT("cash"),-1.) != M->Freeform->Budget() ||
				!FMath::IsNearlyEqual(S47J::Num(Field,TEXT("fuel"),-1.),M->Freeform->Field->VehicleFuel(),1.e-6))
			{ Fail(TEXT("CONTINUE cash or fuel mismatch")); return; }
			const auto SavedShots = S47J::Arr(S47J::Obj(Disk,TEXT("album")),TEXT("shots"));
			const auto* Loaded = M->Night->Album.Get();
			if (!Loaded || SavedShots.Num() != Loaded->Shots().Num())
			{ Fail(TEXT("CONTINUE album size mismatch")); return; }
			for (int32 I=0; I<SavedShots.Num(); ++I)
			{
				const auto& Live = Loaded->Shots()[I];
				const S47J::FObj Saved = SavedShots[I] && SavedShots[I]->Type == EJson::Object ? SavedShots[I]->AsObject() : nullptr;
				if (!Saved || Live.bUnavailable || Live.Id.IsEmpty() || Live.Url.IsEmpty() ||
					!Live.Id.Equals(S47J::Str(Saved,TEXT("id")),ESearchCase::CaseSensitive) ||
					!Live.Url.Equals(S47J::Str(Saved,TEXT("url")),ESearchCase::CaseSensitive))
				{ Fail(TEXT("CONTINUE album print mismatch")); return; }
			}
		}
		if (bCircuit)
		{
			const auto* Album=M->Night->Album.Get();
			if (!Album || Album->Shots().IsEmpty()) { Fail(TEXT("album empty"));return; }
			const auto& Shot=Album->Shots().Last();
			if (Shot.bUnavailable || !Shot.Pose || !Shot.Pose->Valid() || !Shot.Url.StartsWith(TEXT("data:image/"))
				|| (bNew && Shot.Id!=Journey.Print)) { Fail(TEXT("album print lost")); return; }
			UE_LOG(LogS47Flow,Display,TEXT("S47 Journey album %s count=%d data=%08x"),*Shot.Id,Album->Shots().Num(),FCrc::StrCrc32(*Shot.Url));
			FScreenshotRequest::RequestScreenshot(User/(bNew?TEXT("saved.png"):TEXT("continued.png")),true,false);
		}
		if (bContinue)
		{
			UE_LOG(LogS47Flow, Display, TEXT("S47 County CONTINUE after id=%s album=%d"), *CountyContinue.Selected, M->Night->Album->Shots().Num());
			CountyContinue = FCountyContinueProof{};
		}
		UE_LOG(LogS47Flow, Display, TEXT("S47 County file %s: operator=%s truck=%s cash=%d fuel=%.6f"), bRead && !bNew ? TEXT("CONTINUE") : TEXT("WRITE"),
			*Feet.ToString(), *Expected.Truck.ToString(), M->Freeform->Budget(), M->Freeform->Field->VehicleFuel());
		if (bLights)
		{
			if (S47J::Bool(S47J::Obj(Disk,TEXT("eastWingDoors")),TEXT("garageTubes"),true))
			{ Fail(TEXT("requires night return save with garage switch off")); return; }
			const double Hour=FS47Happenings::NightHour(M->Freeform->Clock());
			if (!(Hour>=20. && Hour<30.)) { Fail(TEXT("outside night fixture hours")); return; }
			for (const TCHAR* Name:{TEXT("garage-off.png"),TEXT("garage-on.png"),TEXT("control.png")})
				if (FPaths::FileExists(User/Name)) { Fail(TEXT("existing lamp shot")); return; }
			StoryTitleTestStage=5;
			StoryTitleTestT=0.;
			Journey.Next(90);
			return;
		}
		if (bCircuit)
			GameWorld()->GetTimerManager().SetTimerForNextTick([] {
				FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
				{ FPlatformMisc::RequestExitWithStatus(false,0);return false; }),1.f);
			});
		StoryTitleTestStage = -1;
		return;
	}
#endif
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TitleTextureContract")))
 {
  if(StoryTitleTestStage<0)return;
  StoryTitleTestT+=Dt;
  const FString Proof=FPaths::ProjectSavedDir()/TEXT("TitleTest");
  static TArray<TSharedPtr<FJsonValue>> Evidence;
  auto Finish=[&](bool Good,const FString& Why)
  {
   IFileManager::Get().MakeDirectory(*Proof,true);auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("scope"),TEXT("title-texture-lifecycle-fixture"));
   S47J::Set(O,TEXT("method"),TEXT("Bounded title PCM selftest plus actual Flow MenuMusic/StopMusic/ToTitle and Main mode guard. Explicit Play-mode fixture, not a full StartGame or listening acceptance."));O->SetArrayField(TEXT("evidence"),Evidence);
   FFileHelper::SaveStringToFile(S47J::Write(O),*(Proof/TEXT("result.json")));StoryTitleTestStage=-1;FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
  };
  auto Check=[&](bool Good,const FString& What){auto O=S47J::New();S47J::Set(O,TEXT("pass"),Good);S47J::Set(O,TEXT("check"),What);Evidence.Add(MakeShared<FJsonValueObject>(O));UE_LOG(LogS47Flow,Display,TEXT("S47 title texture %s: %s"),Good?TEXT("PASS"):TEXT("FAIL"),*What);if(!Good)Finish(false,What);return Good;};
  FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  if(!User.StartsWith(TEXT("/tmp/S47-night-20261103-title-"))){Check(false,TEXT("isolated title contract profile required"));return;}
  if(StoryTitleTestT>30){Finish(false,TEXT("bounded title lifecycle timeout"));return;}
  if(!M||!M->Audio||!M->Web||!M->Web->IsLoaded()||bStarting||StoryTitleTestT<.3)return;
  auto Next=[&](int32 Stage){StoryTitleTestStage=Stage;StoryTitleTestT=0;};
  if(StoryTitleTestStage==0)
  {
   if(!Check(M->Mode==EMode::Title&&TitleEl.IsValid(),TEXT("native title is present before explicit audio unlock")))return;
   TArray<FString> Lines;const bool Good=US47Audio::TitleTextureSelfTest(Lines);for(const auto& Line:Lines)UE_LOG(LogS47Flow,Display,TEXT("S47 title texture PCM: %s"),*Line);
   if(!Check(Good,TEXT("bounded production PCM selftest: finite soft samples, single graph and silence after stop")))return;
   const auto Pass=SS47Title::SampleTitlePass(10.5f),Repeat=SS47Title::SampleTitlePass(45.5f);
   if(!Check(!SS47Title::SampleTitlePass(0).bVisible&&!SS47Title::SampleTitlePass(7.9f).bVisible&&!SS47Title::SampleTitlePass(13.f).bVisible&&!SS47Title::SampleTitlePass(42.9f).bVisible&&Pass.bVisible&&Repeat.bVisible&&Pass.Opacity>0&&Pass.Position.Equals(Repeat.Position,.0001f),TEXT("title pass sample is hidden outside five-second window and repeats after 35 seconds")))return;
   if(!Check(M->Audio->Ctx.IsValid(),TEXT("production audio context is ready before menu sound unlock")))return;
   if(!Check(M->Audio->Buf.Contains(TEXT("lic:signal47_menu"))&&M->Audio->Buf.Contains(TEXT("titleMusic")),TEXT("menu music and the kept title track are both in the sound bank")))return;
   bSoundUnlocked=true;MenuMusic();
   if(!Check(M->Audio->TitleTextureOn(),TEXT("actual title MenuMusic enables texture after explicit unlock")))return;
   ShowTitleAgain();ShowTitleAgain();Next(1);return;
  }
  if(StoryTitleTestStage==1)
  {
   if(!Check(TitleEl.IsValid()&&M->Audio->TitleTextureOn(),TEXT("repeated native menu refresh preserves enabled title texture")))return;
   IFileManager::Get().MakeDirectory(*Proof,true);FScreenshotRequest::RequestScreenshot(Proof/TEXT("title-entry.png"),true,false);Next(2);return;
  }
  if(StoryTitleTestStage==2)
  {
   StopMusic(0);if(!Check(!M->Audio->TitleTextureOn(),TEXT("production StopMusic disables title texture")))return;
   ShowTitleAgain();if(!Check(M->Audio->TitleTextureOn(),TEXT("title refresh restarts texture after explicit stop")))return;
   M->Mode=EMode::Play;MenuShotClear();Next(3);return; // Main::Step must clear texture after this Flow step. (MENU-SHOTS2: and the shots' fade)
  }
  if(StoryTitleTestStage==3)
  {
   if(!Check(!M->Audio->TitleTextureOn(),TEXT("Main frame guard stops texture outside title mode")))return;
   ToTitle();
   // Explicit activation event matches the existing title-erasure contract;
   // actual title Tick still enforces gate, visibility and window state.
   FSlateApplication::Get().ProcessApplicationActivationEvent(true);
   UE_LOG(LogS47Flow,Display,TEXT("S47 title texture fixture: synthetic Slate application activation; no human input claimed"));
   Next(4);return;
  }
  if(StoryTitleTestStage==4)
  {
   if(!Check(M->Mode==EMode::Title&&TitleEl.IsValid()&&M->Audio->TitleTextureOn(),TEXT("actual ToTitle restores native menu and texture on reentry")))return;
   FScreenshotRequest::RequestScreenshot(Proof/TEXT("title-reentry.png"),true,false);Next(5);return;
  }
  if(StoryTitleTestStage==5)
  {
   const auto Title=StaticCastSharedPtr<SS47Title>(TitleEl);if(!Title.IsValid()){Check(false,TEXT("native title retained while waiting for visible pass"));return;}
   const float Elapsed=Title->TitlePassElapsed();if(Elapsed<9.f)return;
   if(!Check(Elapsed<13.f&&SS47Title::SampleTitlePass(Elapsed).bVisible&&M->Audio->TitleTextureOn(),TEXT("actual visible native title clock reaches first UFO pass with texture still enabled")))return;
   FScreenshotRequest::RequestScreenshot(Proof/TEXT("title-ufo-pass.png"),true,false);Next(6);return;
  }
  if(StoryTitleTestStage==6){StopMusic(0);if(!Check(!M->Audio->TitleTextureOn(),TEXT("final lifecycle cleanup stops title texture")))return;Finish(true,TEXT("Title pass, texture PCM and native lifecycle passed."));return;}
  return;
 }
}

void US47Flow::RememberTitleErasure()
{
 if(TitleEl.IsValid()) TitleEraseResume=StaticCastSharedPtr<SS47Title>(TitleEl)->Erase47Elapsed();
 if(TitleEraseSound) TitleEraseSound->Stop();
}

void US47Flow::ShowTitle()
{
 RememberTitleErasure();
	// BUMPER-20261117: no "press any key" gate (Unreal needs no first gesture for its sound). The first time, the music
	// and the menu's keys wait for the start tape (S47Bumper) to end or be skipped; with no tape, and back from a night, at once.
	if (bSoundUnlocked) MenuMusic();
	else
	{
		TWeakObjectPtr<US47Flow> Unlock = this;
		S47Bumper::WhenOver([Unlock] { if (!Unlock.IsValid()) return; Unlock->bSoundUnlocked = true; Unlock->MenuMusic(); });
	}
	// FREEFORM-ONLY (Tom 16 Nov): Story is put away; its saves stay on disk untouched but the title does not offer them
	// (Continue and LOAD CASE start Freeform only; starting a Story save would be the one way back in).
	TArray<FS47SaveMeta> Playable = Saves.List();
	Playable.RemoveAll([this](const FS47SaveMeta& Mt) { return Saves.IsStorySave(Mt.Id); });
	TOptional<FS47SaveMeta> Cont;
	if (Playable.Num())
	{
		const int32 Active = Saves.Active();
		const FS47SaveMeta* Pick = Playable.FindByPredicate([Active](const FS47SaveMeta& Mt) { return Mt.CaseId == Active; });
		Cont = Pick ? *Pick : Playable[0];
	}
	FS47TitleOpts O;
 O.bHide47=Saves.Title47Erased(); O.bErase47=Saves.StoryCompleted() && !O.bHide47;
 O.Erase47InitialTime=TitleEraseResume;
 TWeakObjectPtr<US47Flow> Self=this;
 O.OnErase47Start=[Self]
 {
  if(!Self.IsValid() || !Self->bSoundUnlocked) return;
  if(!Self->TitleEraseSound)Self->TitleEraseSound=MakeShared<FS47TitleEraseSound>();
  if(Self->TitleEraseSound->Start(Self->M->Audio,Self->bCalmFlash))++Self->TitleEraseStarts;
 };
 O.OnErase47Done=[Self]
 {
  if(!Self.IsValid())return;
  const bool Saved=Self->Saves.MarkTitle47Erased();
  UE_LOG(LogS47Flow,Display,TEXT("S47: title 47 erasure %s"),Saved?TEXT("retained"):TEXT("not saved"));
 };
	// Continue uses the story name, including legacy numbered save metadata.
	O.Cont = Cont ? FString::Printf(TEXT("CASE %d \u00B7 %s \u00B7 %s \u00B7 %s"), Cont->CaseId, *(Cont->Chapter.StartsWith(TEXT("FREEFORM")) ? Cont->Chapter : S47Theme::ChapterLine(Cont->Chapter).Key), *Cont->Clock, *Cont->Place.ToUpper()) : FString();
	// SAVE-VHS2-20261122: a tiny line under Continue: the tape's label and the first sentence of its synopsis
	if (Cont && S47SaveMenu::Vhs() && !S47SaveMenu::Chewed(*Cont))
	{
		FString Syn = S47SaveMenu::SynopsisOf(*Cont);
		int32 End = INDEX_NONE;
		for (int32 K = 0; K < Syn.Len(); ++K) if ((Syn[K] == TEXT('.') || Syn[K] == TEXT('!') || Syn[K] == TEXT('?')) && (K + 1 >= Syn.Len() || FChar::IsWhitespace(Syn[K + 1]))) { End = K; break; }
		if (End != INDEX_NONE) Syn.LeftInline(End + 1);
		O.Cont += TEXT("\n") + S47SaveMenu::TapeLabel(*Cont) + (Syn.IsEmpty() ? FString() : TEXT(" \u2014 ") + Syn); // (after a newline: the title splits it off)
	}
	// Quit: the desktop's way out
	O.OnDev = [this] { OpenDev(); };
	// INVASION (Tom 16 Nov: «Endre tittelen til INVASION i startmenyen»; was the DEV TOY wave shooter): the same entry as F10 but in a
	// Freeform developer night (case 0, never saved), in every build now that it is stable; a bonus to be unlocked later (open now).
	// Its look: Bodycam unless chosen on the title's LOOK line (kept in the settings store, never in a save); put on the screen as it
	// starts and the player's own look given back as it stops (FS47DevWaves::LookHook).
	{
		const FString Kept = S47J::Str(Store, TEXT("invasionLook"));
		FS47DevWaves::Look() = S47Picture::Normalize(Kept.IsEmpty() ? FString(TEXT("bodycam")) : Kept);
		O.InvasionLook = FS47DevWaves::Look();
		O.OnInvasionLook = [this](const FString& L) { FS47DevWaves::Look() = S47Picture::Normalize(L); StoreSet(TEXT("invasionLook"), FS47DevWaves::Look()); };
		TSharedRef<FString> Own = MakeShared<FString>();
		TWeakObjectPtr<US47Flow> Me = this;
		FS47DevWaves::LookHook() = [Me, Own](const FString& L)
		{
			if (!Me.IsValid()) return;
			if (!L.IsEmpty()) { if (Own->IsEmpty()) *Own = Me->Picture; Me->ApplyPicture(L, false); }
			else if (!Own->IsEmpty()) { Me->ApplyPicture(*Own, false); Own->Empty(); }
		};
	}
	// INVASION-UNLOCK-20261116 (S47Unlocks.h; replaces INVASION-EXTRAS' day rule): LOOP-R12A-20261117, Ward's assessment letter read
	// unlocks it for good (Saved/S47Unlocks.json; the second big night no longer does); the rule is off unless s47.invasion.Lock=1 or
	// -S47InvasionLock, and -S47InvasionOpen keeps it open.
	// Locked, the title shows the line, not usable, and no LOOK or ARENA under it.
	FS47DevWaves::bInvasionUnlocked = S47Unlocks::InvasionOpenNow();
	O.bInvasionLocked = !FS47DevWaves::bInvasionUnlocked;
	// D76-MENU (Tom 16 Nov): in this process, not a relaunch. The relaunched packaged game came up in a developer Story night
	// (-S47Freeform starts Freeform only under a /tmp profile), where the shooter waited for Freeform for ever. Now a Freeform
	// developer night (case 0, never saved) starts here and the shooter starts in it; the title's QUIT TO TITLE comes back here.
	O.OnDevWaves = [this]
	{
		if (bStarting || M->Mode != EMode::Title || M->UI->Modal()) return;
		UE_LOG(LogS47Flow, Display, TEXT("S47: INVASION: a Freeform developer night in this process, the shooter to start at SARO (look %s)"), *FS47DevWaves::Look());
		FS47DevWaves::PlayNow(true);
		FStart S; S.bDev = true; S.bFreeform = true;
		StartGame(S);
	};
	O.OnQuit = [this] { UKismetSystemLibrary::QuitGame(M->Hud, M->Hud ? M->Hud->GetOwningPlayerController() : nullptr, EQuitPreference::Quit, false); };
	FString Version;
	if (!GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GGameIni)) GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GEngineIni);
	O.Version = FString::Printf(TEXT("VERSION %s"), Version.IsEmpty() ? TEXT("0.0") : *Version); // D46: Tom wants the version on the start screen
	O.OnContinue = [this, Cont] { if (Cont) OpenSave(*Cont); };
	O.OnFreeform = [this] { RequestNewFreeform(); };
	// (NEW STORY is gone from the title, Tom 16 Nov; RequestNewFreeform(true) and the legacy opening stay for DEVELOPER and the tests.)
	O.bCanLoad = Playable.Num() > 0;
	O.OnLoad = [this, Playable]
	{
		FS47SaveMenuOpts S;
		S.Mode = TEXT("load"); S.Metas = Playable; S.ActiveCase = Saves.Active(); S.bFallback = Saves.bFallback;
		S.OnLoad = [this](const FS47SaveMeta& Mt) { OpenSave(Mt); };
		S.OnDelete = [this](const FS47SaveMeta& Mt, FString& Err) { return Saves.Remove(Mt.Id, Err); };
		S.OnBack = [this] { if (M->Mode == EMode::Title) ShowTitleAgain(); };
		S47SaveMenu::Open(M->UI, S);
	};
	O.OnSettings = [this]
	{
		FS47PauseOpts S = Settings();
		S.Title = TEXT("Settings"); S.bSettingsOnly = true; S.OnResume = [] {}; S.OnTitle = [] {};
		M->UI->Pause(S);
	};
	// the warning before the night: flashing images near the end, or slow fades instead
	O.bCalm = bCalmFlash;
	O.OnFlashPick = [this](bool bCalm) { bCalmFlash = bCalm; ApplyPicture(Picture, false); StoreSet(TEXT("calmFlash"), bCalm); };
 auto Leaving=[this](TFunction<void()> Fn)->TFunction<void()>{return [this,Fn=MoveTemp(Fn)]{RememberTitleErasure();if(Fn)Fn();};};
 O.OnLastBroadcast=Leaving([this] { StartLastBroadcast(); });
 O.OnMidnight=Leaving([this] { StartMidnight(); });
	O.OnJoinCounty=[this] { FS47MidnightLink::OpenJoin(M); };
 O.OnContinue=Leaving(MoveTemp(O.OnContinue));
 O.OnFreeform=Leaving(MoveTemp(O.OnFreeform));O.OnLoad=Leaving(MoveTemp(O.OnLoad));
 O.OnSettings=Leaving(MoveTemp(O.OnSettings));O.OnDev=Leaving(MoveTemp(O.OnDev));O.OnDevWaves=Leaving(MoveTemp(O.OnDevWaves));O.OnQuit=Leaving(MoveTemp(O.OnQuit));
	M->UI->RemoveScreen(TitleEl);
	TitleEl = M->UI->Title(O);
#if !UE_BUILD_SHIPPING
	// ONE-STATION-20261208: -S47DeadAirShop goes from the first title straight into DEAD AIR COUNTY (5 s for the title's town and camera),
	// which then opens its shop (StartLastBroadcast): the station's pictures and check in Dead Air without the menu
	static bool bDeadAirAsked = false;
	if (!bDeadAirAsked && FParse::Param(FCommandLine::Get(), TEXT("S47DeadAirShop")))
	{
		bDeadAirAsked = true;
		TWeakObjectPtr<US47Flow> WeakFlow = this;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakFlow](float) { if (WeakFlow.IsValid() && WeakFlow->M && WeakFlow->M->Mode == EMode::Title) { WeakFlow->RememberTitleErasure(); WeakFlow->StartLastBroadcast(); } return false; }), 5.f);
	}
#endif
	TitleView(true);
	// SAVE-SAFETY-20261116: what the save store set aside or recovered when it opened, said once on the title
	for (const FString& Notice : Saves.TakeNotices()) M->UI->Toast(Notice, 8);
	UE_LOG(LogS47Flow, Display, TEXT("S47: title shown%s, %d saves"), S47Bumper::Playing() ? TEXT(" (behind the start tape)") : TEXT(""), Saves.List().Num());
	S47Startup::AllowPointerCaptureWhileInactive(); // WINDOWED-CLICK-20261116 (idempotent; Slate is surely up here)
	S47Startup::LogPointerState(TEXT("title shown"));
	// the developer screen straight away, for its screenshot (Scripts/screenshots.sh dev)
	static bool bDevShown = false;
	if (!bDevShown && FParse::Param(FCommandLine::Get(), TEXT("S47DevScreen"))) { bDevShown = true; OpenDev(); }
}

void US47Flow::ShowTitleAgain()
{
 RememberTitleErasure();
	M->UI->RemoveScreen(TitleEl);
	TitleEl.Reset();
	ShowTitle();
}

void US47Flow::RequestNewFreeform(bool bStory)
{
 if (bStarting || M->Mode != EMode::Title) return;
 auto Choose = [this,bStory](bool bLethal)
 {
  UE_LOG(LogS47Flow,Display,TEXT("S47: Freeform consequences selected: %s"),bLethal?TEXT("reload"):TEXT("local recovery"));
  M->UI->Close();
  auto Start = [this,bLethal,bStory](int32 Id,bool bReplace)
  { FStart S; S.CaseId=Id; S.bReplaceCase=bReplace; S.bFreeform=true; S.bLethal=bLethal;
    if (!S47CountyMap::IsCountyE(GameWorld()))
    {
     MenuShotClear();
     if (!TravelToCase(GameWorld(), S47CountyMap::CountyE, S)) ShowTitleAgain();
     else
     {
      M->UI->RemoveScreen(TitleEl);
      TitleEl.Reset();
      StopMusic(0.f);
     }
     return;
    }
    StartGame(S); };
  // SAVE-SAFETY-20261116: a case of only Story saves is free for Freeform (its saves are archived at the first save, never deleted)
  const int32 Free = Saves.FreeFreeformCase();
  if (Free && !Saves.List(Free).Num()) { Start(Free,false); return; }
  if (Free)
  {
   // SAVE-SAFETY-20261117: the case holds saves (Story ones): asked first, as they are archived at the new game's first save
   FS47SaveMenuOpts O; O.Mode=TEXT("new"); O.bNewFreeform=true; O.Metas=Saves.List(); O.ActiveCase=Saves.Active(); O.AskCase=Free;
   O.OnNewCase=[Start](int32 Id) { Start(Id,true); }; S47SaveMenu::Open(M->UI,O);
   return;
  }
  FS47SaveMenuOpts O; O.Mode=TEXT("new"); O.bNewFreeform=true; O.Metas=Saves.List(); O.ActiveCase=Saves.Active();
  O.OnNewCase=[Start](int32 Id) { Start(Id,true); }; S47SaveMenu::Open(M->UI,O);
 };
 // A start choice stays open until an explicit selection or Back. The generic
 // document shell dismisses on backdrop clicks and has no menu keyboard focus.
 M->UI->Open(SNew(SS47FreeformStart).Story(bStory).OnChoose(Choose).OnBack([this] { M->UI->Close(); }));
}

void US47Flow::RequestNewNight(int32 InCaseId, bool bReplace)
{
	if (bStarting || M->Mode != EMode::Title || Opening->Active()) return;
	FS47OpeningChoice C;
	C.CaseId = InCaseId; C.bReplace = bReplace;
	Opening->Open(C);
}

// Open a save: from the title, the pause menu or Continue.
void US47Flow::OpenSave(const FS47SaveMeta& Meta)
{
	// SAVE-SAFETY-20261116: a save from a newer build is not opened (this build would drop what it does not know at the first autosave)
	if (const FString Newer = Saves.NewerBuild(Meta.Id); !Newer.IsEmpty())
	{
		if (M->Mode != EMode::Play) ShowTitleAgain();
		M->UI->Toast(FString::Printf(TEXT("Saved by a newer build (%s). Not opened."), *Newer), 6);
		return;
	}
	const S47J::FObj State = Saves.Load(Meta.Id);
 if (State)
 {
  const FString Identity=S47J::Str(State,TEXT("sessionMode"),TEXT("story"));
  const auto F=S47J::Obj(State,TEXT("freeform")); const auto V=F?F->TryGetField(TEXT("v")):nullptr;
  if (Identity!=TEXT("freeform") || !V||V->Type!=EJson::Number||V->AsNumber()!=1)
  { M->UI->Toast(Identity!=TEXT("freeform") ? TEXT("This legacy Story save is no longer supported by this version.") : TEXT("This save needs a compatible session version. The current game is still running."),5); return; }
 }

	if (!State.IsValid())
	{
		M->UI->Toast(TEXT("That save could not be read. Your other saves are unchanged."), 5);
		if (M->Mode != EMode::Play) ShowTitleAgain();
		return;
	}
	FStart S;
	S.CaseId = Meta.CaseId; S.Playtime = Meta.Playtime; S.State = State;
	const ECaseMap Map = CaseMap(State);
	if (Map == ECaseMap::Unsupported)
	{
		if (M->Mode != EMode::Play) ShowTitleAgain();
		M->UI->Toast(TEXT("This save needs a different world version."), 5);
		return;
	}
	const bool bCounty = Map == ECaseMap::County;
#if WITH_DEV_AUTOMATION_TESTS
	if (bCounty && !CountyContinue.Before.IsEmpty() && FParse::Param(FCommandLine::Get(), TEXT("S47CountyFileTest")))
	{
		UE_LOG(LogS47Flow, Display, TEXT("S47 County CONTINUE before id=%s expected=%s"), *Meta.Id, *CountyContinue.Before);
		if (S47CountyMap::IsCountyE(GameWorld()))
		{
			CountyContinue.Selected = Meta.Id;
			CountyContinue.Input = State;
		}
	}
#endif
	if (bCounty != S47CountyMap::IsCountyE(GameWorld()))
	{
		MenuShotClear();
		if (!bCounty || !TravelToCase(GameWorld(), S47CountyMap::CountyE, S, Meta.Id))
		{
			if (M->Mode != EMode::Play) ShowTitleAgain();
			M->UI->Toast(bCounty ? TEXT("The saved map could not be opened.") : TEXT("This save needs an older world version."), 5);
			return;
		}
		Opening->Dismiss();
		if (M->Mode == EMode::Play) LeavePlay();
		else
		{
			// The viewport survives OpenLevel. The new Flow cannot remove this screen.
			M->UI->RemoveScreen(TitleEl);
			TitleEl.Reset();
			M->UI->Close(true);
			StopMusic(0.f);
		}
		return;
	}
	StartGame(S);
}

// ---------- a night ----------

bool US47Flow::SelectMidnightFromTitleForTest()
{
	if (M->Mode != EMode::Title || !TitleEl || M->UI->Modal()) return false;
	const TSharedPtr<SS47Title> Title = StaticCastSharedPtr<SS47Title>(TitleEl);
	return Title->ChooseLineForTest(TEXT("CALICHE NIGHT SHIFT")) && M->Midnight.IsValid();
}

bool US47Flow::SelectCountyDeskFromTitleForTest()
{
	if(M->Mode!=EMode::Title || !TitleEl || M->UI->Modal()) return false;
	const auto Title=StaticCastSharedPtr<SS47Title>(TitleEl);
	return Title->ChooseLineForTest(TEXT("JOIN COUNTY DESK")) && M->UI->Modal();
}

namespace
{
// Printed artwork belongs to this shift. The world actor outlives both the broadcast and its walks.
TArray<TWeakObjectPtr<UWidgetComponent>> HangRadioPrints(AActor* Owner, const UStaticMeshComponent* RadioFrame)
{
 TArray<TWeakObjectPtr<UWidgetComponent>> Prints;
 auto Hang=[&](const TCHAR* File,const FVector& Position,const FRotator& Rotation,FIntPoint Pixels,double WidthCm)
 {
  UTexture2D* Texture=S47Image::FromFile(FPaths::ProjectContentDir()/TEXT("LastBroadcast/Art")/File);
  if(!Texture) return;
  auto* Face=NewObject<UWidgetComponent>(Owner);
  Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Face->SetDrawSize(FVector2D(Pixels.X,Pixels.Y));
  Face->SetManuallyRedraw(true);
  Face->SetWorldTransform(FTransform(Rotation,S47Three::ToUE(Position),FVector(WidthCm/Pixels.X)));
  Face->SetSlateWidget(SNew(SImage).Image(S47Game::Picture(Texture)));
  Face->RegisterComponent();
  Face->RequestRenderUpdate();
  Prints.Add(Face);
 };
 FVector Stand,Board;
 if(S47TownRemodel::Point(TEXT("radio"),TEXT("radio_board"),Stand,&Board))
 {
  const FVector Normal=S47Three::DirToUE(Stand-Board).GetSafeNormal2D();
  const FVector InRoom=FVector(Normal.X,0,Normal.Y)*.035;
  Hang(TEXT("caliche-1420.jpg"),Board+InRoom,Normal.Rotation(),{440,224},58.);
 }
 FVector Console;
 if(S47TownRemodel::Point(TEXT("radio"),TEXT("console"),Stand,&Console))
 {
  // The record bin is immediately to the left of the console, within reach of the operator.
  FVector RecordPos=Console+FVector(-1.03,.01,-2.34);
  FRotator RecordRot(90,-62,0);
  if(RadioFrame)
  {
   const FTransform& Frame=RadioFrame->GetComponentTransform();
   RecordPos=Console+S47Three::ToThree(Frame.TransformVectorNoScale(S47Three::ToUE(FVector(-1.03,.01,-2.34))));
   RecordRot=(Frame.GetRotation()*FQuat(RecordRot)).Rotator();
  }
  Hang(TEXT("missing-calf.jpg"),RecordPos,RecordRot,{320,320},30.);
 }
 return Prints;
}
}

void US47Flow::StartLastBroadcast()
{
 if (bStarting || bInRadioStudio || M->Mode!=EMode::Title || !M->World || !TitleCamera) return;
 const FString PreviousArea=M->World->Area;
 M->World->Enter(TEXT("diner"));
 FVector Console;
 if (!S47TownRemodel::Point(TEXT("radio"),TEXT("console"),Console))
 {
  M->World->Enter(PreviousArea);
  M->UI->Toast(TEXT("1420 AM studio is unavailable."),4);
  return;
 }
 bInRadioStudio=true;
 MenuShotClear();
 StopMusic(.2f);
 M->UI->RemoveScreen(TitleEl);
 TitleEl.Reset();
 TitleCamera->GetCameraComponent()->SetFieldOfView(82.f);
 TWeakObjectPtr<US47Flow> Self=this;
 const auto Studio=SNew(SWidgetSwitcher);
 const TWeakPtr<SWidgetSwitcher> WeakStudio=Studio;
 auto Leave=[Self] { if (Self.IsValid()) Self->M->UI->Close(); };
 const auto Session=MakeShared<S47LastBroadcast::FStudio>();
 TWeakPtr<S47LastBroadcast::FStudio> WeakSession=Session;
 auto Floor=[WeakStudio,WeakSession] {
  const auto Pages=WeakStudio.Pin();
  const auto Show=WeakSession.Pin();
  if(!Pages || !Show || !Pages->GetNumWidgets()) return;
  Pages->SetActiveWidgetIndex(0);
  const auto Walk=Pages->GetActiveWidget().ToSharedRef();
  S47ArchiveWalk::ResumeStudio(Walk,Show->MayAuditTape(),Show->MayShop(false)||Show->MayShop(true));
  FSlateApplication::Get().SetAllUserFocus(Walk,EFocusCause::SetDirectly);
 };
 *Session=S47LastBroadcast::MakeStudio(Leave,Floor);
 auto AtStation=[Self,WeakStudio,WeakSession,Floor](FName Station) {
  const auto Pages=WeakStudio.Pin();
  const auto Show=WeakSession.Pin();
  if(!Self.IsValid() || !Pages || !Show || Pages->GetActiveWidgetIndex()!=0) return;
  const auto Walk=Pages->GetActiveWidget().ToSharedRef();
  if(Station==TEXT("shop"))
  {
   const bool Coffee=Show->MayShop(true) && !Show->MayShop(false);
   const bool Order=Show->MayShop(Coffee) && Show->BeginShop(Coffee);
   auto Back=[WeakStudio,WeakSession,Floor,Coffee,Order](bool Purchased) {
    const auto Host=WeakStudio.Pin();
    const auto Program=WeakSession.Pin();
    if(!Host || !Program) return;
    const auto Trip=Host->GetActiveWidget();
    Host->SetActiveWidgetIndex(0);
    if(Trip) Host->RemoveSlot(Trip.ToSharedRef());
    if(Order) Program->StoreReturn(Coffee,Purchased);
    Program->Zone(0);
    Floor();
   };
   S47ArchiveWalk::SuspendStudio(Walk);
   const auto Trip=S47BroadcastErrand::Make(Self->M->Player,Self->TitleCamera,Coffee,MoveTemp(Back),Show->Zone,true,!Order,Show->TickFloor);
   Pages->AddSlot()[Trip];
   Pages->SetActiveWidgetIndex(2);
   FSlateApplication::Get().SetAllUserFocus(Trip,EFocusCause::SetDirectly);
   return;
  }
  if(!Show->Use(Station)) return;
  S47ArchiveWalk::SuspendStudio(Walk);
  Pages->SetActiveWidgetIndex(1);
  FSlateApplication::Get().SetAllUserFocus(Show->Panel,EFocusCause::SetDirectly);
 };
#if !UE_BUILD_SHIPPING
 // ONE-STATION-20261208: -S47DeadAirShop opens the shop at once after the studio (browse only, as walking in without the errand): the
 // station's pictures and -S47OneStationCheck reach Dead Air's shop without playing a broadcast to the cassette run
 const auto OpenShopForTest=AtStation;
#endif
 const auto Walk=S47ArchiveWalk::MakeStudio(M->Player,TitleCamera,MoveTemp(AtStation),Session->Tape,Session->Objective,Session->TickFloor,Leave);
 Studio->AddSlot()[Walk];
 Studio->AddSlot()[Session->Panel.ToSharedRef()];
 const UStaticMeshComponent* RadioFrame=M && M->Web && M->Web->CountyRadio.IsValid() && S47CountyMap::IsCountyE(GameWorld()) ? M->Web->CountyRadio->RadioFrame() : nullptr;
 const auto Prints=HangRadioPrints(TitleCamera,RadioFrame);
 const TWeakPtr<SWidget> WeakWalk=Walk;
 M->UI->Open(Studio,[Self,PreviousArea,Prints,Session,WeakWalk] {
  if(const auto FloorWidget=WeakWalk.Pin()) S47ArchiveWalk::FinishStudio(FloorWidget.ToSharedRef());
  for(const auto& Print:Prints) if(Print.IsValid()) Print->DestroyComponent();
  if (!Self.IsValid()) return;
  S47TownRemodel::SetRadioArchiveReading(false);
  Self->bInRadioStudio=false;
  Self->M->World->Enter(PreviousArea);
  Self->ShowTitleAgain();
 });
 Floor();
 UE_LOG(LogS47Flow,Display,TEXT("S47: DEAD AIR COUNTY opened on the studio floor at 1420 AM"));
#if !UE_BUILD_SHIPPING
 if(FParse::Param(FCommandLine::Get(),TEXT("S47DeadAirShop")))
 {
  OpenShopForTest(TEXT("shop"));
  UE_LOG(LogS47Flow,Display,TEXT("S47: DEAD AIR COUNTY shop opened for a test (-S47DeadAirShop), errand %s"),S47BroadcastErrand::Active()?TEXT("on"):TEXT("NOT on"));
 }
#endif
}

