// BUMPER-20261117: the start tape (S47Bumper.h). Threads: the pack is read, the texture, the sound and the input filter
// are made and ended on the game thread; the decoder thread reads only the immutable pack bytes and its own buffers and
// hands each frame to the render thread; the widgets (the game thread's Slate and MoviePlayer's loading thread) read
// only atomics and the texture pointer, which is released on the render thread after the widgets stop handing it out.
// The decoder thread also feeds the sound, piece by piece, to the rooted procedural wave (its queue is single-producer:
// the game thread queues the first 0.3 s before the thread starts and never again).
#include "S47Bumper.h"

#include "AudioDevice.h"
#include "AudioThread.h"
#include "Components/AudioComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "HAL/Runnable.h"
#include "HAL/RunnableThread.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "ImageUtils.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "MoviePlayer.h"
#include "Rendering/RenderingCommon.h"
#include "RenderingThread.h"
#include "RenderResource.h"
#include "S47Json.h"
#include "S47WebAudio.h"
#include "Slate/SlateTextures.h"
#include "Sound/SoundWaveProcedural.h"
#include "Styling/CoreStyle.h"
#include "UObject/Package.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SViewport.h"

#include <atomic>

namespace S47BumperLocal
{
	// (the startup's own category: one log line family for the whole start; named apart so a unity build keeps S47Startup.cpp's)
	DEFINE_LOG_CATEGORY_STATIC(LogS47Startup, Log, All);
	void Say(const FString& Line) { UE_LOG(LogS47Startup, Display, TEXT("%s"), *Line); }

	uint32 U32(const uint8* B) { return uint32(B[0]) | (uint32(B[1]) << 8) | (uint32(B[2]) << 16) | (uint32(B[3]) << 24); }

	// BUMPER-PLAY-20261117: until d98 any -S47 switch counted as a test, and Tom's own launchers always pass one (Play.sh -S47Title,
	// the shortcut -S47FarmV2), so the tape never played for him. Now only a test or tool run is spared it (IsToolRun).
	bool AutomatedRun() { return S47Bumper::IsToolRun(FCommandLine::Get(), FApp::IsUnattended()); }

	// BUMPER-COVER-20261123 (S47Bumper.h, FCover)
	TAutoConsoleVariable<int32> CvBumperCover(TEXT("s47.startup.BumperCover"), 1,
		TEXT("The start tape through the long first frame after the map load (AS47HUD::Start, some 12 s): 1 MoviePlayer's loading thread keeps painting the tape "
			"(the picture moves on with its sound); 0 exactly as before (the picture stands still until the title's first frame). Read when the frame begins."));

	TAutoConsoleVariable<int32> CvTapeSkip(TEXT("s47.startup.TapeSkip"), 1,
		TEXT("The start tape: 1 (default, Tom 26 Nov) any key, mouse button or pad button skips it, but only once startup is READY (before that every input stays swallowed); "
			"0 it cannot be skipped and plays to its end (a tape that holds on its loop still leaves when READY)."));

	class FDecoder;

	struct FRun
	{
		// game thread only
		bool bTried = false, bActive = false, bReleasePending = false;
		double ReadyAt = -1;
		S47Bumper::FPack Pack;
		TArray<uint8> Bytes;              // immutable while the decoder runs
		UAudioComponent* Audio = nullptr; // rooted while it plays
		USoundWaveProcedural* Wave = nullptr; // rooted until the decoder (which feeds it) has stopped
		TArray<int16> Pcm;                // the WAV, interleaved; immutable while the decoder runs
		int32 Channels = 0, Rate = 0;
		S47Bumper::FSoundFeed Feed;       // the game thread's before the decoder starts, the decoder's after
		bool bSoundChecked = false;
		bool bShot = false;               // -S47BumperShot=: the one picture of the window is taken (or not asked for)
		int32 ShotTicks = 0;
		TSharedPtr<SWidget> Layer;        // the copy over the title after READY
		TSharedPtr<class FInput> Input;
		TSet<FKey> Held;                  // pressed while the tape was up: their repeats and releases stay swallowed
		double InputUntil = 0;
		TFunction<void()> Over;
		FTSTicker::FDelegateHandle Ticker;
		FDelegateHandle PreExit;
		FDecoder* Decoder = nullptr;
		FRunnableThread* Thread = nullptr;
		// any thread
		std::atomic<bool> bShowing{ false }, bHasFrame{ false };
		std::atomic<bool> bReady{ false };    // StartupReady: the decoder switches to the outro
		std::atomic<bool> bOver{ false };     // the decoder: the outro's last frame has had its time (or End)
		std::atomic<bool> bSoundOff{ false }; // the sound never started: the decoder stops feeding it
		std::atomic<double> StartAt{ 0 };
		std::atomic<double> SwitchAt{ -1 };   // wall time of the switch to the outro; -1 not decided
		std::atomic<int32> Frame{ 0 };        // the frame on the screen now
		std::atomic<int64> FedBytes{ 0 };
		std::atomic<FSlateTexture2DRHIRef*> Texture{ nullptr };
		std::atomic<int32> Shown{ 0 }, Late{ 0 }, InFlight{ 0 };
		std::atomic<uint32> Width{ 0 }, Height{ 0 };
		// BUMPER-COVER-20261123: written by MoviePlayer's loading thread only (its paints of the tape); begun and read by the game
		// thread only while no loading thread runs (before PlayMovie, after WaitForMovieToFinish has joined it)
		S47Bumper::FPaintClock Paints;
	};
	FRun& Run() { static FRun R; return R; }

	double Now() { return FPlatformTime::Seconds() - Run().StartAt.load(); }

	// One piece of the tape's sound to the wave: the WAV's samples [From, From + Count), silence where the WAV is shorter.
	void QueuePiece(USoundWaveProcedural* Wave, const TArray<int16>& Pcm, int32 Channels, int64 From, int64 Count)
	{
		if (!Wave || Channels <= 0 || Count <= 0) return;
		TArray<int16> Piece;
		Piece.SetNumZeroed(int32(Count * Channels));
		const int64 Have = FMath::Clamp(int64(Pcm.Num() / Channels) - From, int64(0), Count);
		if (Have > 0) FMemory::Memcpy(Piece.GetData(), Pcm.GetData() + From * Channels, Have * Channels * sizeof(int16));
		const int32 Bytes = Piece.Num() * int32(sizeof(int16));
		Wave->QueueAudio(reinterpret_cast<const uint8*>(Piece.GetData()), Bytes);
		Run().FedBytes += Bytes;
	}

	// The sound up to wall time Until (pieces of at most 50 ms, never across a section's edge, nothing after the end).
	void FeedSound(double Until, double SwitchAt)
	{
		FRun& R = Run();
		int64 From = 0, Count = 0;
		while (R.Feed.FedUntil() < Until && R.Feed.Next(SwitchAt, FMath::Max(1, R.Rate / 20), From, Count))
			QueuePiece(R.Wave, R.Pcm, R.Channels, From, Count);
	}

	// The decoder: the tape's frame for the time now, decoded once per new index (late frames skipped, at most two uploads
	// waiting), the sound fed 0.3 s ahead, and the switch to the outro decided when READY (or the hold's end) is seen.
	class FDecoder : public FRunnable
	{
	public:
		FDecoder(const S47Bumper::FPack& InPack, const uint8* InBytes, IImageWrapperModule& InModule) : Pack(InPack), Bytes(InBytes), Module(InModule) {}
		virtual uint32 Run() override
		{
			FRun& R = S47BumperLocal::Run();
			const TSharedPtr<IImageWrapper> Jpeg = Module.CreateImageWrapper(EImageFormat::JPEG);
			if (!Jpeg.IsValid()) { R.bOver = true; return 1; }
			int32 Last = -1;
			bool bSaidBad = false;
			while (!bStop.load())
			{
				const double T = Now();
				const bool bFeeding = R.Wave && !R.bSoundOff.load();
				double Ts = R.SwitchAt.load();
				if (Pack.HasLoop() && Ts < 0 && (R.bReady.load() || T >= Pack.IntroLen() + S47Bumper::MaxHold))
				{
					Ts = S47Bumper::SwitchTime(Pack, bFeeding ? FMath::Max(R.Feed.FedUntil(), T) : T);
					R.SwitchAt = Ts;
					Say(FString::Printf(TEXT("S47: bumper switch to the outro at=%.2f (seen at %.2f, %s)"), Ts, T, R.bReady.load() ? TEXT("ready") : TEXT("held too long")));
				}
				if (bFeeding) FeedSound(T + 0.30, Ts);
				const int32 Frame = S47Bumper::FrameAt(Pack, T, Ts);
				if (Frame >= int32(Pack.Frames)) { R.bOver = true; break; }
				R.Frame = Frame;
				if (Frame != Last && R.InFlight.load() < 2)
				{
					// (the loop turning over and the jump to the outro are not lateness: only frames passed over in the tape's order count)
					const int32 Expected = Pack.HasLoop() && Last >= 0 && Last < int32(Pack.OutroStart()) && Frame >= int32(Pack.OutroStart()) ? int32(Pack.OutroStart()) : Last + 1;
					if (Last >= 0 && Frame > Expected) R.Late += Frame - Expected;
					else if (Last < 0 && Frame > 0) R.Late += Frame;
					Last = Frame;
					TArray<uint8> Raw;
					const uint32 From = Pack.Offsets[Frame], To = Pack.Offsets[Frame + 1];
					if (Jpeg->SetCompressed(Bytes + From, To - From) && Jpeg->GetWidth() == int64(Pack.Width) && Jpeg->GetHeight() == int64(Pack.Height)
						&& Jpeg->GetRaw(ERGBFormat::BGRA, 8, Raw) && Raw.Num() == int32(Pack.Width * Pack.Height * 4))
					{
						FSlateTexture2DRHIRef* Tex = R.Texture.load();
						++R.InFlight;
						ENQUEUE_RENDER_COMMAND(S47BumperFrame)([Tex, Pixels = MoveTemp(Raw)](FRHICommandListImmediate&)
						{
							FRun& RR = S47BumperLocal::Run();
							if (Tex && Tex->IsInitialized()) { Tex->UpdateTexture(Pixels); ++RR.Shown; RR.bHasFrame = true; }
							--RR.InFlight;
						});
					}
					else if (!bSaidBad) { bSaidBad = true; Say(FString::Printf(TEXT("S47: bumper frame %d does not decode as a %ux%u JPEG; skipped"), Frame, Pack.Width, Pack.Height)); }
				}
				// short naps: a new frame within 4 ms of its time, the stop flag and the sound's 0.3 s lead well kept
				FPlatformProcess::SleepNoStats(0.004f);
			}
			return 0;
		}
		virtual void Stop() override { bStop = true; }
	private:
		const S47Bumper::FPack& Pack;
		const uint8* Bytes;
		IImageWrapperModule& Module;
		std::atomic<bool> bStop{ false };
	};

	// What the SViewports draw: the shared texture once its first frame is in, nothing after the end.
	class FViewport : public ISlateViewport
	{
	public:
		virtual FIntPoint GetSize() const override { return FIntPoint(int32(Run().Width.load()), int32(Run().Height.load())); }
		virtual FSlateShaderResource* GetViewportRenderTargetTexture() const override
		{
			const FRun& R = Run();
			return R.bShowing.load() && R.bHasFrame.load() ? R.Texture.load() : nullptr;
		}
		virtual bool RequiresVsync() const override { return false; }
		// BUMPER-COVER-20261123: each paint by MoviePlayer's loading thread is counted (the game thread's own paints are not)
		virtual TUniquePtr<UE::Slate::FPaintScope> Paint(const FGeometry&, const FSlateRect&, FSlateWindowElementList&, const int32, const FWidgetStyle&, const bool) override
		{
			if (IsInSlateThread()) Run().Paints.Note(FPlatformTime::Seconds());
			return nullptr;
		}
	};

	class SLayer : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SLayer) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&)
		{
			Viewport = MakeShared<FViewport>();
			ChildSlot
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor::Black).Padding(0)
				[
					// 4:3 whatever the pack's pixels: scaled to the window's height, black at the sides
					SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(1024.f).HeightOverride(768.f)
						[
							SNew(SViewport).ViewportInterface(Viewport).EnableGammaCorrection(false).IgnoreTextureAlpha(true).EnableBlending(false)
						]
					]
				]
			];
			SetVisibility(TAttribute<EVisibility>::CreateLambda([] { return S47Bumper::Showing() ? EVisibility::Visible : EVisibility::Collapsed; }));
			// repainted every frame, on either thread, whatever invalidation is in use
			ForceVolatile(true);
		}
		// the pointer is not shown over the tape
		virtual FCursorReply OnCursorQuery(const FGeometry&, const FPointerEvent&) const override { return FCursorReply::Cursor(EMouseCursor::None); }
	private:
		TSharedPtr<FViewport> Viewport;
	};

	void End(const TCHAR* Reason);

	// Before READY: everything swallowed. After READY: the first key, mouse button or pad button skips.
	class FInput : public IInputProcessor
	{
	public:
		virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
		virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E) override { return Press(E.GetKey(), E.IsRepeat()); }
		virtual bool HandleKeyUpEvent(FSlateApplication&, const FKeyEvent& E) override { return Release(E.GetKey()); }
		virtual bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent&) override { return Run().bActive; }
		virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& E) override { return Press(E.GetEffectingButton(), false); }
		virtual bool HandleMouseButtonUpEvent(FSlateApplication&, const FPointerEvent& E) override { return Release(E.GetEffectingButton()); }
		virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication&, const FPointerEvent& E) override { return Press(E.GetEffectingButton(), false); }
		virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication&, const FPointerEvent&, const FPointerEvent*) override { return Run().bActive; }
		virtual const TCHAR* GetDebugName() const override { return TEXT("S47Bumper"); }
	private:
		static bool Press(const FKey& K, bool bRepeat)
		{
			FRun& R = Run();
			if (!R.bActive) return R.Held.Contains(K); // (a key held through the skip: its repeats do not reach the menu)
			R.Held.Add(K);
			if (R.ReadyAt >= 0 && !bRepeat && CvTapeSkip.GetValueOnAnyThread() != 0) End(TEXT("skipped"));
			return true;
		}
		static bool Release(const FKey& K)
		{
			FRun& R = Run();
			const bool bOurs = R.Held.Remove(K) > 0;
			return R.bActive || bOurs;
		}
	};

	void AddInput()
	{
		FRun& R = Run();
		if (R.Input.IsValid() || !FSlateApplication::IsInitialized()) return;
		R.Input = MakeShared<FInput>();
		FSlateApplication::Get().RegisterInputPreProcessor(R.Input, 0);
	}

	void RemoveInput()
	{
		FRun& R = Run();
		if (R.Input.IsValid() && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(R.Input);
		R.Input.Reset();
		R.Held.Reset();
	}

	bool MoviePlaying() { return IsMoviePlayerEnabled() && GetMoviePlayer() && GetMoviePlayer()->IsMovieCurrentlyPlaying(); }

	void ReleaseTexture()
	{
		FRun& R = Run();
		R.bReleasePending = false;
		FSlateTexture2DRHIRef* Tex = R.Texture.exchange(nullptr);
		if (!Tex) return;
		// after every frame upload (the decoder has stopped) and after every Slate draw that was handed the pointer
		ENQUEUE_RENDER_COMMAND(S47BumperRelease)([Tex](FRHICommandListImmediate&) { Tex->ReleaseResource(); delete Tex; });
	}

	void StopSound()
	{
		FRun& R = Run();
		if (UObjectInitialized())
		{
			if (IsValid(R.Audio)) { R.Audio->Stop(); R.Audio->RemoveFromRoot(); }
			if (IsValid(R.Wave)) R.Wave->RemoveFromRoot();
		}
		R.Audio = nullptr;
		R.Wave = nullptr;
	}

	void StopDecoder()
	{
		FRun& R = Run();
		if (R.Thread)
		{
			R.Thread->Kill(true); // (Stop, then waits for Run to return)
			delete R.Thread;
			R.Thread = nullptr;
		}
		delete R.Decoder;
		R.Decoder = nullptr;
	}

	// -S47BumperShot=<png>: the game window as Slate draws it, once, a few live frames after the game thread is back
	// (the tape is still running then): the proof that the picture reaches the screen. Not for players.
	void DebugShot()
	{
		FRun& R = Run();
		if (R.bShot) return;
		FString Path;
		if (!FParse::Value(FCommandLine::Get(), TEXT("S47BumperShot="), Path)) { R.bShot = true; return; }
		if (!R.bHasFrame.load() || !S47Bumper::Showing() || !GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized()) return;
		if (++R.ShotTicks < 4) return;
		const TSharedPtr<SWindow> Window = GEngine->GameViewport->GetWindow();
		if (!Window.IsValid()) return;
		R.bShot = true;
		TArray<FColor> Pixels;
		FIntVector Size(0, 0, 0);
		bool bSaved = false;
		if (FSlateApplication::Get().TakeScreenshot(Window.ToSharedRef(), Pixels, Size) && Size.X > 0 && Size.Y > 0 && Pixels.Num() == Size.X * Size.Y)
		{
			for (FColor& C : Pixels) C.A = 255;
			TArray64<uint8> Png;
			FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Pixels, Png);
			bSaved = FFileHelper::SaveArrayToFile(Png, *Path);
		}
		Say(FString::Printf(TEXT("S47: bumper shot %s t=%.2f frame=%d %dx%d: %s"), bSaved ? TEXT("saved") : TEXT("FAILED"), Now(),
			R.Frame.load(), Size.X, Size.Y, *Path));
	}

	bool Tick(float)
	{
		FRun& R = Run();
		if (R.bActive)
		{
			DebugShot();
			// The sound is only started by an audio device update. If the one forced at the start did not take, it would come in
			// some twenty seconds late, out of step with the picture: then the picture plays alone. (Pulled = queued - waiting.
			// The wave stays rooted and the decoder only stops feeding it: it may be in the middle of a piece.)
			if (!R.bSoundChecked && R.Audio && Now() > 1)
			{
				R.bSoundChecked = true;
				if (R.FedBytes.load() - R.Wave->GetAvailableAudioByteCount() <= 0)
				{
					Say(FString::Printf(TEXT("S47: bumper sound had not started by t=%.2f; stopped so the picture plays silent"), Now()));
					R.bSoundOff = true;
					R.Audio->Stop();
				}
			}
			if (R.bOver.load()) End(TEXT("finished"));
			return true;
		}
		if (R.bReleasePending && !MoviePlaying()) ReleaseTexture();
		if (R.Input.IsValid() && (R.Held.IsEmpty() || FPlatformTime::Seconds() > R.InputUntil)) RemoveInput();
		const bool bMore = R.bReleasePending || R.Input.IsValid();
		if (!bMore) R.Ticker.Reset();
		return bMore;
	}

	void LogEnd(const TCHAR* Reason, double T)
	{
		const FRun& R = Run();
		// held: the seconds spent in the loop (to the switch, or to now when it never came)
		const double Ts = R.SwitchAt.load();
		const double Held = R.Pack.HasLoop() ? FMath::Max(0.0, (Ts >= 0 ? FMath::Min(T, Ts) : T) - R.Pack.IntroLen()) : 0.0;
		Say(FString::Printf(TEXT("S47: bumper END reason=%s t=%.2f shown=%d late=%d ready_at=%.2f held=%.2f switch_at=%.2f"),
			Reason, T, R.Shown.load(), R.Late.load(), R.ReadyAt, Held, Ts));
	}

	void End(const TCHAR* Reason)
	{
		FRun& R = Run();
		if (!R.bActive) return;
		const double T = Now();
		R.bActive = false;
		R.bShowing = false;
		R.bOver = true;
		StopDecoder(); // (first: it feeds the wave)
		StopSound();
		R.Pcm.Empty();
		if (R.Layer.IsValid() && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(R.Layer.ToSharedRef());
		R.Layer.Reset();
		LogEnd(Reason, T);
		R.Bytes.Empty();
		R.Pack = S47Bumper::FPack();
		// MoviePlayer's thread may still be painting a frame it was handed: release once it has stopped (the ticker)
		if (MoviePlaying()) R.bReleasePending = true; else ReleaseTexture();
		R.InputUntil = FPlatformTime::Seconds() + 3;
		if (R.PreExit.IsValid()) { FCoreDelegates::OnEnginePreExit.Remove(R.PreExit); R.PreExit.Reset(); }
		TFunction<void()> Fn = MoveTemp(R.Over);
		R.Over = nullptr;
		if (Fn) Fn();
	}

	void OnPreExit()
	{
		FRun& R = Run();
		End(TEXT("exit"));
		// at exit nothing more will paint: the texture goes now whatever MoviePlayer says
		if (R.bReleasePending && !MoviePlaying()) ReleaseTexture();
		RemoveInput();
	}

	// The WAV as interleaved PCM16, kept whole for the decoder to feed from; false when it is missing or not what the tape needs.
	bool LoadSound(int32& Channels, int32& Rate, TArray<int16>& Pcm, FString& Why)
	{
		const FString Path = FPaths::ProjectContentDir() / TEXT("Audio/Raw/tv/bumper.wav");
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *Path, FILEREAD_Silent)) { Why = TEXT("none"); return false; }
		const TSharedPtr<FS47AudioBuffer> B = S47Wa::DecodeWav(Bytes);
		if (!B.IsValid() || B->NumberOfChannels() < 1 || B->NumberOfChannels() > 2 || B->SampleRate() < 22050 || B->SampleRate() > 48000 || B->Length() <= 0)
		{ Why = TEXT("invalid"); return false; }
		Channels = B->NumberOfChannels();
		Rate = int32(B->SampleRate());
		Pcm.SetNumUninitialized(B->Length() * Channels);
		for (int32 F = 0; F < B->Length(); ++F)
			for (int32 C = 0; C < Channels; ++C)
				Pcm[F * Channels + C] = int16(FMath::Clamp(FMath::RoundToInt(B->GetChannelData(C)[F] * 32768.f), -32768, 32767));
		return true;
	}

	// The sound on the main device, world-less, UI, ignored by the map load's flushes; started now, not at the next engine tick.
	// The first 0.3 s are queued here; the decoder feeds the rest. Sets the tape's start time when the mixer starts pulling.
	FString StartSound()
	{
		FRun& R = Run();
		FString Why;
		if (!LoadSound(R.Channels, R.Rate, R.Pcm, Why)) { R.Pcm.Empty(); return Why; }
		FAudioDevice* Device = GEngine ? GEngine->GetMainAudioDeviceRaw() : nullptr;
		if (!Device) { R.Pcm.Empty(); return TEXT("nodevice"); }
		R.Feed.Init(R.Pack, uint32(R.Rate));
		R.Wave = NewObject<USoundWaveProcedural>(GetTransientPackage());
		R.Wave->AddToRoot();
		R.Wave->SetSampleRate(uint32(R.Rate));
		R.Wave->NumChannels = R.Channels;
		R.Wave->Duration = INDEFINITELY_LOOPING_DURATION; // (as the engine's own streamed voice: the end is ours; running dry is silence)
		R.Wave->SoundGroup = SOUNDGROUP_Default;
		R.Wave->bLooping = false;
		FeedSound(0.30, -1);
		R.Audio = NewObject<UAudioComponent>(GetTransientPackage());
		R.Audio->AddToRoot();
		R.Audio->bAutoActivate = false;
		R.Audio->bAutoDestroy = false;
		R.Audio->bIsUISound = true;
		R.Audio->bIgnoreForFlushing = true;
		R.Audio->bAllowSpatialization = false;
		R.Audio->SetSound(R.Wave);
		// The player's saved master volume (the settings file; US47Flow has not loaded it yet at PreLoadMap): 0 is silence.
		{
			FString Text;
			const float Vol = S47Bumper::MasterVolumeFrom(FFileHelper::LoadFileToString(Text, *(FPaths::ProjectSavedDir() / TEXT("SaveGames") / TEXT("settings.json"))) ? Text : FString());
			R.Audio->SetVolumeMultiplier(Vol);
		}
		R.Audio->Play();
		// The device starts a new source only in its update, which the blocked game thread will not run for twenty seconds.
		// A few updates now, until the mixer has pulled the first PCM (at most a quarter of a second).
		bool bStarted = false;
		const double Until = FPlatformTime::Seconds() + 0.25;
		while (!bStarted && FPlatformTime::Seconds() < Until)
		{
			Device->Update(true);
			FAudioCommandFence Fence;
			Fence.BeginFence();
			Fence.Wait();
			bStarted = R.Wave->GetAvailableAudioByteCount() < R.FedBytes.load();
			if (!bStarted) FPlatformProcess::SleepNoStats(0.005f);
		}
		return FString::Printf(TEXT("%dch@%dHz,%s"), R.Channels, R.Rate, bStarted ? TEXT("started") : TEXT("unconfirmed"));
	}

	void Start()
	{
		FRun& R = Run();
		const FString Path = FPaths::ProjectContentDir() / TEXT("WebData/tv/bumper.s47tv");
		const int64 Size = IFileManager::Get().FileSize(*Path);
		FString Error = TEXT("missing");
		if (Size > 0 && Size <= S47Bumper::MaxPackBytes && FFileHelper::LoadFileToArray(R.Bytes, *Path, FILEREAD_Silent)
			&& S47Bumper::ParsePack(R.Bytes.GetData(), R.Bytes.Num(), R.Pack, Error))
		{
			R.Width = R.Pack.Width;
			R.Height = R.Pack.Height;
			IImageWrapperModule& Module = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
			FSlateTexture2DRHIRef* Tex = new FSlateTexture2DRHIRef(R.Pack.Width, R.Pack.Height, PF_B8G8R8A8, nullptr, TexCreate_Dynamic | TexCreate_ShaderResource, true);
			BeginInitResource(Tex);
			R.Texture = Tex;
			// the picture's clock starts with the sound (its queue counts its own time from its first sample)
			const FString Sound = StartSound();
			R.StartAt = FPlatformTime::Seconds();
			R.Paints.Begin(R.StartAt.load()); // (before MoviePlayer's PlayMovie for the map load: no loading thread yet)
			R.bActive = true;
			R.bShowing = true;
			R.Decoder = new FDecoder(R.Pack, R.Bytes.GetData(), Module);
			R.Thread = FRunnableThread::Create(R.Decoder, TEXT("S47Bumper"), 0, TPri_Normal);
			if (!R.Thread)
			{
				delete R.Decoder; R.Decoder = nullptr;
				R.bActive = false; R.bShowing = false;
				StopSound();
				R.Pcm.Empty();
				ReleaseTexture();
				R.Bytes.Empty();
				Say(TEXT("S47: bumper END reason=disabled t=0.00 shown=0 late=0 ready_at=-1.00 (no thread)"));
				return;
			}
			AddInput();
			R.Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick), 0.f);
			R.PreExit = FCoreDelegates::OnEnginePreExit.AddStatic(&OnPreExit);
			// length: the fixed part (001: all of it; 002: intro + outro, the loop's turns come on top)
			Say(FString::Printf(TEXT("S47: bumper START frames=%u fps=%u size=%ux%u length=%.2fs loop=%u+%u outro=%u sound=%s"),
				R.Pack.Frames, R.Pack.Fps, R.Pack.Width, R.Pack.Height, S47Bumper::Length(R.Pack.Fps, R.Pack.Frames - R.Pack.LoopFrames),
				R.Pack.LoopStart, R.Pack.LoopFrames, R.Pack.HasLoop() ? R.Pack.Frames - R.Pack.OutroStart() : 0u, *Sound));
			return;
		}
		R.Bytes.Empty();
		R.Pack = S47Bumper::FPack();
		Say(FString::Printf(TEXT("S47: bumper END reason=nopack t=0.00 shown=0 late=0 ready_at=-1.00 (%s: %s)"), *Path, *Error));
	}
}

// ---------- the pure parts ----------

bool S47Bumper::IsToolRun(const FString& CommandLine, bool bUnattended)
{
	if (bUnattended) return true;
	static const TCHAR* const Marks[] = { TEXT("Test"), TEXT("Shot"), TEXT("Views"), TEXT("Review"), TEXT("Audit"), TEXT("Journey"), TEXT("Smoke"),
		TEXT("Seconds"), TEXT("Export"), TEXT("Capture"), TEXT("Sweep"), TEXT("Contract"), TEXT("Tour"), TEXT("Probe"), TEXT("Bench"), TEXT("Relaunched") };
	const TCHAR* S = *CommandLine;
	FString Tok;
	while (FParse::Token(S, Tok, false))
	{
		if (!Tok.StartsWith(TEXT("-S47"), ESearchCase::CaseSensitive)) continue;
		const int32 Eq = Tok.Find(TEXT("="));
		const FString Name = (Eq == INDEX_NONE ? Tok : Tok.Left(Eq)).Mid(4);
		if (Name == TEXT("Bumper") || Name == TEXT("NoBumper") || Name == TEXT("BumperShot")) continue;
		for (const TCHAR* Mark : Marks) if (Name.Contains(Mark, ESearchCase::CaseSensitive)) return true;
	}
	return false;
}

float S47Bumper::MasterVolumeFrom(const FString& SettingsJson)
{
	const S47J::FObj Store = SettingsJson.IsEmpty() ? S47J::FObj() : S47J::Read(SettingsJson);
	const double V = S47J::Num(Store, TEXT("vol"), 0.8); // (US47Flow::LoadStore's key and default)
	return FMath::IsFinite(V) ? float(FMath::Clamp(V, 0.0, 1.0)) : 0.8f;
}

bool S47Bumper::ParsePack(const uint8* Bytes, int64 Num, FPack& Out, FString& Error)
{
	Out = FPack();
	if (!Bytes || Num < 32) { Error = TEXT("shorter than a header"); return false; }
	if (Num > MaxPackBytes) { Error = TEXT("larger than 96 MB"); return false; }
	const bool bV2 = !FMemory::Memcmp(Bytes, "S47TV002", 8);
	if (!bV2 && FMemory::Memcmp(Bytes, "S47TV001", 8)) { Error = TEXT("neither S47TV001 nor S47TV002"); return false; }
	using S47BumperLocal::U32;
	const uint32 Fps = U32(Bytes + 8), W = U32(Bytes + 12), H = U32(Bytes + 16), N = U32(Bytes + 20);
	const uint32 LoopStart = bV2 ? U32(Bytes + 24) : 0, LoopFrames = bV2 ? U32(Bytes + 28) : 0;
	const int64 Table = bV2 ? 32 : 24;
	if (Fps < 1 || Fps > 30) { Error = FString::Printf(TEXT("fps %u outside 1..30"), Fps); return false; }
	if (!W || !H || (W & 1) || (H & 1) || W > 1024 || H > 768) { Error = FString::Printf(TEXT("size %ux%u not even and at most 1024x768"), W, H); return false; }
	if (N < 1 || N > 18000) { Error = FString::Printf(TEXT("%u frames outside 1..18000"), N); return false; }
	if (bV2 && (LoopStart < 1 || LoopFrames < 1 || int64(LoopStart) + LoopFrames >= int64(N)))
	{ Error = FString::Printf(TEXT("loop %u+%u of %u frames: an intro, a loop and an outro of at least one frame each are needed"), LoopStart, LoopFrames, N); return false; }
	const int64 First = Table + 4 * (int64(N) + 1);
	if (First > Num) { Error = TEXT("offset table runs past the end"); return false; }
	Out.Offsets.Reserve(N + 1);
	for (uint32 I = 0; I <= N; ++I)
	{
		const uint32 At = U32(Bytes + Table + 4 * I);
		if ((I == 0 && At != First) || (I > 0 && At <= Out.Offsets.Last()) || int64(At) > Num)
		{ Error = FString::Printf(TEXT("offset %u (%u) out of order"), I, At); Out = FPack(); return false; }
		Out.Offsets.Add(At);
	}
	if (int64(Out.Offsets.Last()) != Num) { Error = TEXT("the last offset is not the file's size (truncated?)"); Out = FPack(); return false; }
	Out.Fps = Fps; Out.Width = W; Out.Height = H; Out.Frames = N; Out.LoopStart = LoopStart; Out.LoopFrames = LoopFrames;
	return true;
}

int32 S47Bumper::FrameAt(double Seconds, uint32 Fps, uint32 Frames)
{
	if (!Fps || !Frames) return int32(Frames);
	if (!(Seconds > 0)) return 0;
	// (a hair over, so that 0.04 s at 25 fps is frame 1 and not 0.9999999)
	const double F = FMath::FloorToDouble(Seconds * Fps + 1e-9);
	return F >= double(Frames) ? int32(Frames) : int32(F);
}

int32 S47Bumper::FrameAt(const FPack& P, double Seconds, double SwitchAt)
{
	if (!P.HasLoop()) return FrameAt(Seconds, P.Fps, P.Frames);
	if (!(Seconds > 0)) return 0;
	const double Intro = P.IntroLen();
	if (SwitchAt >= 0 && Seconds >= SwitchAt)
	{
		const double F = FMath::FloorToDouble((Seconds - SwitchAt) * P.Fps + 1e-9);
		return F >= double(P.Frames - P.OutroStart()) ? int32(P.Frames) : int32(P.OutroStart() + uint32(F));
	}
	if (Seconds < Intro) return FMath::Min(int32(FMath::FloorToDouble(Seconds * P.Fps + 1e-9)), int32(P.LoopStart) - 1);
	const int64 F = int64(FMath::FloorToDouble((Seconds - Intro) * P.Fps + 1e-9));
	return int32(P.LoopStart + uint32(F % int64(P.LoopFrames)));
}

bool S47Bumper::FSoundFeed::Next(double SwitchAt, int64 Max, int64& From, int64& Count)
{
	const bool bLoop = LoopFrames > 0;
	for (int32 Guard = 0; Guard < 8; ++Guard)
	{
		int64 End = 0;
		if (Section == 0)
		{
			End = SampleOf(bLoop ? LoopStart : Frames);
			if (Pos >= End)
			{
				if (!bLoop) { Section = 3; return false; }
				if (SwitchAt >= 0) { Section = 2; Pos = SampleOf(LoopStart + LoopFrames); }
				else Section = 1;
				continue;
			}
		}
		else if (Section == 1)
		{
			if (SwitchAt >= 0 && FedUntil() >= SwitchAt - 1e-9) { Section = 2; Pos = SampleOf(LoopStart + LoopFrames); continue; }
			End = SampleOf(LoopStart + LoopFrames);
			if (Pos >= End) { Pos = SampleOf(LoopStart); continue; }
		}
		else if (Section == 2)
		{
			End = SampleOf(Frames);
			if (Pos >= End) { Section = 3; return false; }
		}
		else return false;
		From = Pos;
		Count = FMath::Min(End - Pos, FMath::Max(Max, int64(1)));
		Pos += Count;
		Fed += Count;
		return true;
	}
	return false;
}

double S47Bumper::Length(uint32 Fps, uint32 Frames) { return Fps ? double(Frames) / Fps : 0; }

const TCHAR* S47Bumper::CoverOff(bool bSwitchOff, int32 CVar, bool bShowing, bool bEditor, bool bMoviePlayer, bool bMoviePlaying, bool bSlate)
{
	if (bSwitchOff) return TEXT("-S47NoBumperCover");
	if (CVar == 0) return TEXT("s47.startup.BumperCover 0");
	if (!bShowing) return TEXT("the tape is not on the screen");
	if (bEditor) return TEXT("the editor");
	if (!bMoviePlayer) return TEXT("no MoviePlayer");
	if (bMoviePlaying) return TEXT("a loading screen plays already");
	if (!bSlate) return TEXT("no Slate");
	return nullptr;
}

bool S47Bumper::SelfTest(TArray<FString>& Out)
{
	bool bOk = true;
	auto Check = [&](const TCHAR* Name, bool bPass, const FString& Got = FString())
	{
		Out.Add(bPass ? FString::Printf(TEXT("ok  bumper: %s"), Name) : FString::Printf(TEXT("FAIL bumper: %s %s"), Name, *Got));
		bOk &= bPass;
	};
	// a tiny pack: 10 fps, 4x2, two "JPEGs" of 3 and 5 bytes (the parser does not decode)
	auto Make = [](uint32 Fps, uint32 W, uint32 H) -> TArray<uint8>
	{
		TArray<uint8> B;
		auto Put = [&B](uint32 V) { for (int32 I = 0; I < 4; ++I) B.Add(uint8(V >> (8 * I))); };
		for (const char C : { 'S', '4', '7', 'T', 'V', '0', '0', '1' }) B.Add(uint8(C));
		Put(Fps); Put(W); Put(H); Put(2);
		const uint32 First = 24 + 4 * 3;
		Put(First); Put(First + 3); Put(First + 8);
		for (int32 I = 0; I < 8; ++I) B.Add(uint8(0xA0 + I));
		return B;
	};
	FPack P;
	FString Err;
	{
		const TArray<uint8> Good = Make(10, 4, 2);
		const bool bGood = ParsePack(Good.GetData(), Good.Num(), P, Err);
		Check(TEXT("a good pack parses"), bGood && P.Fps == 10 && P.Width == 4 && P.Height == 2 && P.Frames == 2 && P.Offsets.Num() == 3 && P.Offsets[0] == 36 && P.Offsets[2] == uint32(Good.Num()), Err);
		Check(TEXT("its length is frames / fps"), FMath::IsNearlyEqual(Length(P.Fps, P.Frames), 0.2));
		TArray<uint8> Cut = Good; Cut.Pop();
		Check(TEXT("a truncated pack is refused"), !ParsePack(Cut.GetData(), Cut.Num(), P, Err) && P.Frames == 0);
		Check(TEXT("a pack cut inside the header is refused"), !ParsePack(Good.GetData(), 20, P, Err));
		Check(TEXT("a pack cut inside the offsets is refused"), !ParsePack(Good.GetData(), 33, P, Err));
		TArray<uint8> Magic = Good; Magic[7] = '2';
		Check(TEXT("a wrong magic is refused"), !ParsePack(Magic.GetData(), Magic.Num(), P, Err));
		TArray<uint8> Same = Good; Same[28] = Same[24]; Same[29] = Same[25]; Same[30] = Same[26]; Same[31] = Same[27];
		Check(TEXT("offsets that do not increase are refused"), !ParsePack(Same.GetData(), Same.Num(), P, Err));
		TArray<uint8> FirstOff = Good; FirstOff[24] = 40;
		Check(TEXT("a first offset not at the table's end is refused"), !ParsePack(FirstOff.GetData(), FirstOff.Num(), P, Err));
		TArray<uint8> Longer = Good; Longer.Add(0);
		Check(TEXT("bytes after the last frame are refused"), !ParsePack(Longer.GetData(), Longer.Num(), P, Err));
		Check(TEXT("more than 96 MB is refused"), !ParsePack(Good.GetData(), MaxPackBytes + 1, P, Err));
		Check(TEXT("a null pointer is refused"), !ParsePack(nullptr, 100, P, Err));
	}
	{
		const TArray<uint8> Fps0 = Make(0, 4, 2), Fps31 = Make(31, 4, 2), Fps30 = Make(30, 4, 2);
		Check(TEXT("0 fps and 31 fps are refused, 30 accepted"), !ParsePack(Fps0.GetData(), Fps0.Num(), P, Err) && !ParsePack(Fps31.GetData(), Fps31.Num(), P, Err) && ParsePack(Fps30.GetData(), Fps30.Num(), P, Err));
		const TArray<uint8> Big = Make(10, 1024, 768), Wide = Make(10, 1026, 480), Tall = Make(10, 640, 770), Odd = Make(10, 641, 480), Zero = Make(10, 0, 480), Vhs = Make(25, 640, 480);
		Check(TEXT("1024x768 and 640x480 accepted"), ParsePack(Big.GetData(), Big.Num(), P, Err) && ParsePack(Vhs.GetData(), Vhs.Num(), P, Err) && P.Width == 640 && P.Height == 480);
		Check(TEXT("too wide, too tall, odd and empty sizes are refused"), !ParsePack(Wide.GetData(), Wide.Num(), P, Err) && !ParsePack(Tall.GetData(), Tall.Num(), P, Err)
			&& !ParsePack(Odd.GetData(), Odd.Num(), P, Err) && !ParsePack(Zero.GetData(), Zero.Num(), P, Err));
		TArray<uint8> NoFrames = Make(10, 4, 2); NoFrames[20] = 0;
		Check(TEXT("zero frames are refused"), !ParsePack(NoFrames.GetData(), NoFrames.Num(), P, Err));
	}
	{
		Check(TEXT("frame 0 at the start and before it"), FrameAt(0, 25, 50) == 0 && FrameAt(-1, 25, 50) == 0 && FrameAt(0.0399, 25, 50) == 0);
		Check(TEXT("frame 1 from 0.04 s at 25 fps"), FrameAt(0.04, 25, 50) == 1 && FrameAt(0.079, 25, 50) == 1, FString::FromInt(FrameAt(0.04, 25, 50)));
		Check(TEXT("the last frame just before the end"), FrameAt(1.999, 25, 50) == 49);
		Check(TEXT("the end at the length and after it"), FrameAt(Length(25, 50), 25, 50) == 50 && FrameAt(2.0, 25, 50) == 50 && FrameAt(1e9, 25, 50) == 50);
		Check(TEXT("a whole second at 30 fps is frame 30"), FrameAt(1.0, 30, 900) == 30 && FrameAt(29.99, 30, 900) == 899 && FrameAt(30.0, 30, 900) == 900);
		Check(TEXT("no fps or no frames is over at once"), FrameAt(1, 0, 10) == 10 && FrameAt(1, 25, 0) == 0);
	}
	// S47TV002: a header of 32 bytes; N frames of one byte each
	auto MakeV2 = [](uint32 N, uint32 LoopStart, uint32 LoopFrames) -> TArray<uint8>
	{
		TArray<uint8> B;
		auto Put = [&B](uint32 V) { for (int32 I = 0; I < 4; ++I) B.Add(uint8(V >> (8 * I))); };
		for (const char C : { 'S', '4', '7', 'T', 'V', '0', '0', '2' }) B.Add(uint8(C));
		Put(10); Put(4); Put(2); Put(N); Put(LoopStart); Put(LoopFrames);
		const uint32 First = 32 + 4 * (N + 1);
		for (uint32 I = 0; I <= N; ++I) Put(First + I);
		for (uint32 I = 0; I < N; ++I) B.Add(uint8(I));
		return B;
	};
	{
		const TArray<uint8> V2 = MakeV2(5, 2, 2);
		Check(TEXT("a 002 pack parses with its loop"), ParsePack(V2.GetData(), V2.Num(), P, Err) && P.Frames == 5 && P.LoopStart == 2 && P.LoopFrames == 2 && P.OutroStart() == 4 && P.Offsets[0] == 56, Err);
		const TArray<uint8> NoIntro = MakeV2(5, 0, 2), NoLoop = MakeV2(5, 2, 0), NoOutro = MakeV2(5, 2, 3), Past = MakeV2(5, 4, 3);
		Check(TEXT("a 002 pack without intro, loop or outro is refused"), !ParsePack(NoIntro.GetData(), NoIntro.Num(), P, Err) && !ParsePack(NoLoop.GetData(), NoLoop.Num(), P, Err)
			&& !ParsePack(NoOutro.GetData(), NoOutro.Num(), P, Err) && !ParsePack(Past.GetData(), Past.Num(), P, Err));
		TArray<uint8> Cut = V2; Cut.Pop();
		Check(TEXT("a truncated 002 pack is refused"), !ParsePack(Cut.GetData(), Cut.Num(), P, Err));
		const TArray<uint8> V1 = Make(10, 4, 2);
		Check(TEXT("a 001 pack has no loop"), ParsePack(V1.GetData(), V1.Num(), P, Err) && !P.HasLoop() && P.LoopStart == 0 && FMath::IsNearlyEqual(P.IntroLen(), 0.2));
	}
	{
		// 10 fps, 30 frames: intro 0..9 (1 s), loop 10..19 (1 s a turn), outro 20..29 (1 s)
		FPack T; T.Fps = 10; T.Frames = 30; T.LoopStart = 10; T.LoopFrames = 10;
		Check(TEXT("the intro"), FrameAt(T, 0, -1) == 0 && FrameAt(T, -1, -1) == 0 && FrameAt(T, 0.55, -1) == 5 && FrameAt(T, 0.999, -1) == 9);
		Check(TEXT("the loop's first turn"), FrameAt(T, 1.0, -1) == 10 && FrameAt(T, 1.55, -1) == 15 && FrameAt(T, 1.999, -1) == 19);
		Check(TEXT("the loop turns over and over"), FrameAt(T, 2.0, -1) == 10 && FrameAt(T, 2.95, -1) == 19 && FrameAt(T, 5.3, -1) == 13 && FrameAt(T, 101.05, -1) == 10,
			FString::FromInt(FrameAt(T, 5.3, -1)));
		Check(TEXT("a switch mid-loop: the loop until then, the outro from it"), FrameAt(T, 2.34, 2.35) == 13 && FrameAt(T, 2.35, 2.35) == 20 && FrameAt(T, 3.34, 2.35) == 29);
		Check(TEXT("the tape is over when the outro's last frame has had its time"), FrameAt(T, 3.35, 2.35) == 30 && FrameAt(T, 50, 2.35) == 30);
		Check(TEXT("READY in the intro: straight from the intro to the outro"), SwitchTime(T, 0.4) == 1.0 && FrameAt(T, 0.99, 1.0) == 9 && FrameAt(T, 1.0, 1.0) == 20
			&& FrameAt(T, 1.99, 1.0) == 29 && FrameAt(T, 2.0, 1.0) == 30);
		Check(TEXT("READY in the loop: the switch where the sound is queued to"), SwitchTime(T, 1.7) == 1.7);
		FPack V1; V1.Fps = 25; V1.Frames = 50;
		Check(TEXT("001 is unchanged and ignores a switch"), FrameAt(V1, 1.0, 0.5) == 25 && FrameAt(V1, 2.0, 0.5) == 50 && FrameAt(V1, 1.999, -1) == 49);

		// the sound in the same sections: 100 samples a second, so frame I starts at sample 10 * I; pieces of at most 7 or 10
		auto FeedTo = [](S47Bumper::FSoundFeed& F, double Ts, int64 Until, int64& LastFrom) { int64 From = 0, Count = 0; bool bMore = true; while (F.Fed < Until && (bMore = F.Next(Ts, 10, From, Count))) LastFrom = From; return bMore; };
		S47Bumper::FSoundFeed F; F.Init(T, 100);
		int64 LastFrom = -1, From = 0, Count = 0;
		bool bEdges = true;
		while (F.Fed < 100) { F.Next(-1, 7, From, Count); bEdges &= From + Count <= 100; }
		Check(TEXT("the sound's intro: pieces end at the loop's edge"), bEdges && F.Fed == 100 && F.Pos == 100);
		FeedTo(F, -1, 250, LastFrom);
		Check(TEXT("the sound's loop turns over at the outro's edge"), F.Section == 1 && F.Fed == 250 && F.Pos == 150, FString::Printf(TEXT("%lld %lld"), F.Fed, F.Pos));
		const double Ts = F.FedUntil();
		Check(TEXT("a switch: the next piece is the outro's first sample"), F.Next(Ts, 7, From, Count) && From == 200 && F.Section == 2);
		const bool bLeft = FeedTo(F, Ts, 100000, LastFrom);
		Check(TEXT("the outro plays to the end, then nothing"), !bLeft && F.Fed == 350 && F.Section == 3 && !F.Next(Ts, 7, From, Count));
		S47Bumper::FSoundFeed G; G.Init(T, 100);
		FeedTo(G, 1.0, 100, LastFrom);
		Check(TEXT("the sound: READY in the intro goes straight to the outro"), G.Next(1.0, 7, From, Count) && From == 200 && G.Section == 2);
		S47Bumper::FSoundFeed H; H.Init(V1, 100);
		FeedTo(H, -1, 100000, LastFrom);
		Check(TEXT("the sound of a 001 tape: straight through, then nothing"), H.Fed == 200 && H.Section == 3);
	}
	{
		// BUMPER-PLAY-20261117: Tom's launchers get the tape; tests, tools and relaunches do not.
		const bool bPlayer = !IsToolRun(TEXT(""), false) && !IsToolRun(TEXT("-S47Title"), false) && !IsToolRun(TEXT("-S47Title -S47FarmV2"), false)
			&& !IsToolRun(TEXT("-S47Title -S47PulseCause=transmitter"), false) && !IsToolRun(TEXT("-S47Title -S47Quality=low -S47Picture=off -windowed -ResX=1280 -ResY=720"), false)
			&& !IsToolRun(TEXT("-S47Title -S47FarmV2 -S47DevWaves=play"), false) && !IsToolRun(TEXT("-S47Title -S47BumperShot=/tmp/b.png"), false);
		Check(TEXT("Tom's launchers (Play.sh, Play-Low.sh, the desktop shortcuts) get the tape"), bPlayer);
		const bool bTool = IsToolRun(TEXT("-S47Title"), true)
			&& IsToolRun(TEXT("-S47Title -S47SelfTest -S47SmokeTest -S47Seconds=10 -S47Shot=/tmp/a.png"), false)
			&& IsToolRun(TEXT("-S47Title -S47SmokeTest -S47NormalJourney -S47JourneyPhase=2"), false)
			&& IsToolRun(TEXT("-S47Case=0 -S47Relaunched -S47Freeform -S47DevWaves=play"), false)
			&& IsToolRun(TEXT("-S47ProductionViews"), false) && IsToolRun(TEXT("-S47Freeform -S47FreeformTest"), false)
			&& IsToolRun(TEXT("-S47GraphicsReview"), false) && IsToolRun(TEXT("-S47HighwayAudit"), false) && IsToolRun(TEXT("-S47ExportSounds"), false);
		Check(TEXT("unattended runs, tests, tools and relaunches get no tape"), bTool);
		Check(TEXT("volume: no file or no key reads the default 0.8"), FMath::IsNearlyEqual(MasterVolumeFrom(FString()), 0.8f) && FMath::IsNearlyEqual(MasterVolumeFrom(TEXT("{\"music\":0.2}")), 0.8f));
		Check(TEXT("volume: the saved master is read, mute is 0"), FMath::IsNearlyEqual(MasterVolumeFrom(TEXT("{\"vol\":0.35}")), 0.35f) && MasterVolumeFrom(TEXT("{\"vol\":0}")) == 0.f);
		Check(TEXT("volume: out of range is clamped"), MasterVolumeFrom(TEXT("{\"vol\":3}")) == 1.f && MasterVolumeFrom(TEXT("{\"vol\":-1}")) == 0.f);
	}
	{
		// BUMPER-COVER-20261123: the long first frame is covered only while the tape shows, in a game, with MoviePlayer free
		auto Why = [](const TCHAR* S) { return FString(S ? S : TEXT("")); };
		Check(TEXT("cover: the tape on the screen in a game is covered"), CoverOff(false, 1, true, false, true, false, true) == nullptr);
		Check(TEXT("cover: -S47NoBumperCover and the cvar at 0 keep the old way, before anything else"), CoverOff(true, 1, true, false, true, false, true) != nullptr
			&& CoverOff(false, 0, true, false, true, false, true) != nullptr && Why(CoverOff(true, 0, false, true, false, true, false)) == TEXT("-S47NoBumperCover"));
		Check(TEXT("cover: any cvar value but 0 covers"), CoverOff(false, 2, true, false, true, false, true) == nullptr && CoverOff(false, -1, true, false, true, false, true) == nullptr);
		Check(TEXT("cover: no tape (every test and tool run, the tape over) is never covered"), Why(CoverOff(false, 1, false, false, true, false, true)) == TEXT("the tape is not on the screen"));
		Check(TEXT("cover: not in the editor, without MoviePlayer, over a loading screen that plays, or without Slate"),
			CoverOff(false, 1, true, true, true, false, true) != nullptr && CoverOff(false, 1, true, false, false, false, true) != nullptr
			&& Why(CoverOff(false, 1, true, false, true, true, true)) == TEXT("a loading screen plays already") && CoverOff(false, 1, true, false, true, false, false) != nullptr);
		// the paint clock: 3 paints at 10.0 (begin), 10.1, 10.15, 10.55
		FPaintClock C; C.Begin(10.0);
		Check(TEXT("paint clock: begun empty"), C.Paints == 0 && C.Longest == 0 && FMath::IsNearlyEqual(C.LongestTo(10.25), 0.25) && C.Rate(10.0) == 0);
		C.Note(10.1); C.Note(10.15); C.Note(10.55);
		Check(TEXT("paint clock: counts and keeps the longest wait"), C.Paints == 3 && FMath::IsNearlyEqual(C.Longest, 0.4) && FMath::IsNearlyEqual(C.Last, 10.55), FString::Printf(TEXT("%d %.3f"), C.Paints, C.Longest));
		Check(TEXT("paint clock: the wait still open at the end counts, a shorter one does not"), FMath::IsNearlyEqual(C.LongestTo(11.55), 1.0) && FMath::IsNearlyEqual(C.LongestTo(10.6), 0.4));
		Check(TEXT("paint clock: the rate is paints per second since the begin"), FMath::IsNearlyEqual(C.Rate(11.0), 3.0) && C.Rate(9.0) == 0);
		C.Begin(20.0);
		Check(TEXT("paint clock: a new begin starts over"), C.Paints == 0 && C.Longest == 0 && C.From == 20.0 && C.Last == 20.0);
	}
	return bOk;
}

// ---------- the running tape ----------

void S47Bumper::OnPreLoadMap()
{
	S47BumperLocal::FRun& R = S47BumperLocal::Run();
	if (R.bTried || GIsEditor) return;
	R.bTried = true; // the first map load only, once per process
	const TCHAR* Cmd = FCommandLine::Get();
	const bool bForced = FParse::Param(Cmd, TEXT("S47Bumper"));
	const TCHAR* Off = FParse::Param(Cmd, TEXT("S47NoBumper")) ? TEXT("-S47NoBumper")
		: FParse::Param(Cmd, TEXT("S47NoStartup")) ? TEXT("-S47NoStartup")
		: !IsMoviePlayerEnabled() ? TEXT("no MoviePlayer")
		: !FApp::CanEverRender() ? TEXT("no rendering")
		: !bForced && S47BumperLocal::AutomatedRun() ? TEXT("a test or tool run")
		: nullptr;
	if (Off) { S47BumperLocal::Say(FString::Printf(TEXT("S47: bumper END reason=disabled t=0.00 shown=0 late=0 ready_at=-1.00 (%s)"), Off)); return; }
	S47BumperLocal::Start();
}

void S47Bumper::StartupReady()
{
	S47BumperLocal::FRun& R = S47BumperLocal::Run();
	if (!R.bActive) return;
	R.ReadyAt = S47BumperLocal::Now();
	R.bReady = true; // (the decoder turns from the loop to the outro)
	// the loading screen goes now: the tape stays, over the title, until it ends or is skipped
	if (!R.Layer.IsValid() && GEngine && GEngine->GameViewport)
	{
		R.Layer = MakeLayer();
		GEngine->GameViewport->AddViewportWidgetContent(R.Layer.ToSharedRef(), 10001);
	}
}

void S47Bumper::Shutdown()
{
	S47BumperLocal::FRun& R = S47BumperLocal::Run();
	S47BumperLocal::End(TEXT("exit"));
	if (R.bReleasePending) S47BumperLocal::ReleaseTexture();
	S47BumperLocal::RemoveInput();
	if (R.Ticker.IsValid()) { FTSTicker::GetCoreTicker().RemoveTicker(R.Ticker); R.Ticker.Reset(); }
	if (R.PreExit.IsValid()) { FCoreDelegates::OnEnginePreExit.Remove(R.PreExit); R.PreExit.Reset(); }
	R.Over = nullptr;
}

bool S47Bumper::Playing() { return S47BumperLocal::Run().bActive; }

bool S47Bumper::Showing()
{
	const S47BumperLocal::FRun& R = S47BumperLocal::Run();
	return R.bShowing.load() && !R.bOver.load();
}

void S47Bumper::WhenOver(TFunction<void()> Fn)
{
	if (!Fn) return;
	if (!Playing()) { Fn(); return; }
	S47BumperLocal::Run().Over = MoveTemp(Fn);
}

TSharedRef<SWidget> S47Bumper::MakeLayer()
{
	if (!Playing()) return SNullWidget::NullWidget;
	return SNew(S47BumperLocal::SLayer);
}

// BUMPER-COVER-20261123: MoviePlayer is free at this point (its map-load session ended at PostLoadMap, which also cleared its
// attributes); a widget-only session with bAutoCompleteWhenLoadingCompletes ends at once in WaitForMovieToFinish, as the map
// load's own does. The widget is the bare tape layer, not SS47Loading: the loading thread draws no text while the game thread
// loads fonts and makes widgets.
S47Bumper::FCover::FCover(const TCHAR* InWhere) : Where(InWhere)
{
	using namespace S47BumperLocal;
	FRun& R = Run();
	if (!R.bActive || !IsInGameThread()) return; // (no tape: nothing to cover and nothing to say, as in every test and tool run)
	IGameMoviePlayer* Movie = IsMoviePlayerEnabled() ? GetMoviePlayer() : nullptr;
	const bool bPlaying = MoviePlaying();
	const TCHAR* Off = CoverOff(FParse::Param(FCommandLine::Get(), TEXT("S47NoBumperCover")), CvBumperCover.GetValueOnGameThread(), Showing(), GIsEditor,
		Movie && Movie->IsInitialized(), bPlaying, FSlateApplication::IsInitialized());
	const double T = FPlatformTime::Seconds();
	// the map load's loading screen, from the tape's start to now (read only when no loading thread runs: that one has been joined)
	FString Load = TEXT("a loading thread paints now");
	if (!bPlaying)
	{
		const S47Bumper::FPaintClock Before = R.Paints;
		Load = FString::Printf(TEXT("before it, from the tape's start: %d paints by a loading thread (%.1f/s), longest wait %.0f ms"),
			Before.Paints, Before.Rate(T), 1000 * Before.LongestTo(T));
	}
	if (Off) { Say(FString::Printf(TEXT("S47: bumper cover not used over %s (%s) at t=%.2f; %s"), Where, Off, Now(), *Load)); return; }
	R.Paints.Begin(T);
	FLoadingScreenAttributes A;
	A.bAutoCompleteWhenLoadingCompletes = true;
	A.bMoviesAreSkippable = false;
	A.bWaitForManualStop = false;
	A.bAllowEngineTick = false;
	A.WidgetLoadingScreen = MakeLayer();
	Movie->SetupLoadingScreen(A);
	bOn = Movie->PlayMovie();
	At = T;
	if (!bOn) Movie->SetupLoadingScreen(FLoadingScreenAttributes()); // (nothing stale for the next map load)
	Say(FString::Printf(TEXT("S47: bumper cover %s over %s at t=%.2f; %s"), bOn ? TEXT("on") : TEXT("did not start"), Where, Now(), *Load));
}

void S47Bumper::FCover::End()
{
	using namespace S47BumperLocal;
	if (!bOn) return;
	bOn = false;
	const double T = FPlatformTime::Seconds();
	if (!MoviePlaying()) { Say(FString::Printf(TEXT("S47: bumper cover over %s was ended elsewhere (after %.2fs)"), Where, T - At)); return; }
	// WaitForMovieToFinish gives the window back to the game viewport and focuses it (S47Startup::Prepare has focused its screen)
	const TSharedPtr<SWidget> Focus = FSlateApplication::IsInitialized() ? FSlateApplication::Get().GetKeyboardFocusedWidget() : nullptr;
	GetMoviePlayer()->WaitForMovieToFinish();
	if (Focus.IsValid() && FSlateApplication::IsInitialized()) FSlateApplication::Get().SetAllUserFocus(Focus, EFocusCause::SetDirectly);
	const S47Bumper::FPaintClock& P = Run().Paints; // (the loading thread is joined: read it now)
	const double Stopped = FPlatformTime::Seconds();
	Say(FString::Printf(TEXT("S47: bumper cover off after %.2fs over %s: %d paints by MoviePlayer's thread (%.1f/s), longest wait %.0f ms, %.0f ms to stop; the tape at t=%.2f"),
		T - At, Where, P.Paints, P.Rate(T), 1000 * P.LongestTo(T), 1000 * (Stopped - T), Now()));
}
