// BUMPER-20261117: the start tape (S47Bumper.h). Threads: the pack is read, the texture, the sound and the input filter
// are made and ended on the game thread; the decoder thread reads only the immutable pack bytes and its own buffers and
// hands each frame to the render thread; the widgets (the game thread's Slate and MoviePlayer's loading thread) read
// only atomics and the texture pointer, which is released on the render thread after the widgets stop handing it out.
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

	// any -S47 switch but the picture setting and the bumper's own two is a test or a tool run: no tape there
	bool AutomatedRun()
	{
		if (FApp::IsUnattended()) return true;
		const TCHAR* S = FCommandLine::Get();
		FString Tok;
		while (FParse::Token(S, Tok, false))
		{
			if (!Tok.StartsWith(TEXT("-S47"))) continue;
			const int32 Eq = Tok.Find(TEXT("="));
			const FString Name = Eq == INDEX_NONE ? Tok : Tok.Left(Eq);
			if (Name == TEXT("-S47Bumper") || Name == TEXT("-S47NoBumper") || Name == TEXT("-S47BumperShot")) continue;
			if (Name.StartsWith(TEXT("-S47Picture")) && !Name.Contains(TEXT("Test"))) continue;
			return true;
		}
		return false;
	}

	class FDecoder;

	struct FRun
	{
		// game thread only
		bool bTried = false, bActive = false, bReleasePending = false;
		double ReadyAt = -1;
		S47Bumper::FPack Pack;
		TArray<uint8> Bytes;              // immutable while the decoder runs
		UAudioComponent* Audio = nullptr; // rooted while it plays
		USoundWaveProcedural* Wave = nullptr;
		int32 WaveBytes = 0;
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
		std::atomic<double> StartAt{ 0 }, Length{ 0 };
		std::atomic<FSlateTexture2DRHIRef*> Texture{ nullptr };
		std::atomic<int32> Shown{ 0 }, Late{ 0 }, InFlight{ 0 };
		std::atomic<uint32> Width{ 0 }, Height{ 0 };
	};
	FRun& Run() { static FRun R; return R; }

	double Now() { return FPlatformTime::Seconds() - Run().StartAt.load(); }

	// The decoder: the JPEG for the time now, once per new index; late frames are skipped, at most two uploads wait.
	class FDecoder : public FRunnable
	{
	public:
		FDecoder(const S47Bumper::FPack& InPack, const uint8* InBytes, IImageWrapperModule& InModule) : Pack(InPack), Bytes(InBytes), Module(InModule) {}
		virtual uint32 Run() override
		{
			FRun& R = S47BumperLocal::Run();
			const TSharedPtr<IImageWrapper> Jpeg = Module.CreateImageWrapper(EImageFormat::JPEG);
			if (!Jpeg.IsValid()) return 1;
			int32 Last = -1;
			bool bSaidBad = false;
			while (!bStop.load())
			{
				const int32 Frame = S47Bumper::FrameAt(Now(), Pack.Fps, Pack.Frames);
				if (Frame >= int32(Pack.Frames)) break;
				if (Frame != Last && R.InFlight.load() < 2)
				{
					if (Last >= 0 && Frame > Last + 1) R.Late += Frame - Last - 1;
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
				// to the next frame's start, never longer than 20 ms (the stop flag), never a busy loop
				const double Next = double(Frame + 1) / Pack.Fps - Now();
				FPlatformProcess::SleepNoStats(float(FMath::Clamp(Next, 0.002, 0.02)));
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
			if (R.ReadyAt >= 0 && !bRepeat) End(TEXT("skipped"));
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
			S47Bumper::FrameAt(Now(), R.Pack.Fps, R.Pack.Frames), Size.X, Size.Y, *Path));
	}

	bool Tick(float)
	{
		FRun& R = Run();
		if (R.bActive)
		{
			DebugShot();
			// The sound is only started by an audio device update. If the one forced at the start did not take, it would come in
			// some twenty seconds late, out of step with the picture: then the picture plays alone.
			if (!R.bSoundChecked && R.Wave && Now() > 1)
			{
				R.bSoundChecked = true;
				if (R.Wave->GetAvailableAudioByteCount() >= R.WaveBytes)
				{
					Say(FString::Printf(TEXT("S47: bumper sound had not started by t=%.2f; stopped so the picture plays silent"), Now()));
					StopSound();
				}
			}
			if (Now() >= R.Length.load()) End(TEXT("finished"));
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
		Say(FString::Printf(TEXT("S47: bumper END reason=%s t=%.2f shown=%d late=%d ready_at=%.2f"), Reason, T, R.Shown.load(), R.Late.load(), R.ReadyAt));
	}

	void End(const TCHAR* Reason)
	{
		FRun& R = Run();
		if (!R.bActive) return;
		const double T = Now();
		R.bActive = false;
		R.bShowing = false;
		StopDecoder();
		StopSound();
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

	// The PCM16 the procedural wave gets, once and whole; empty when the file is missing or not what the tape needs.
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
	FString StartSound()
	{
		FRun& R = Run();
		int32 Channels = 0, Rate = 0;
		TArray<int16> Pcm;
		FString Why;
		if (!LoadSound(Channels, Rate, Pcm, Why)) return Why;
		FAudioDevice* Device = GEngine ? GEngine->GetMainAudioDeviceRaw() : nullptr;
		if (!Device) return TEXT("nodevice");
		R.Wave = NewObject<USoundWaveProcedural>(GetTransientPackage());
		R.Wave->AddToRoot();
		R.Wave->SetSampleRate(uint32(Rate));
		R.Wave->NumChannels = Channels;
		R.Wave->Duration = INDEFINITELY_LOOPING_DURATION; // (as the engine's own streamed voice: the end is ours)
		R.Wave->SoundGroup = SOUNDGROUP_Default;
		R.Wave->bLooping = false;
		R.WaveBytes = Pcm.Num() * int32(sizeof(int16));
		R.Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()), R.WaveBytes);
		R.Audio = NewObject<UAudioComponent>(GetTransientPackage());
		R.Audio->AddToRoot();
		R.Audio->bAutoActivate = false;
		R.Audio->bAutoDestroy = false;
		R.Audio->bIsUISound = true;
		R.Audio->bIgnoreForFlushing = true;
		R.Audio->bAllowSpatialization = false;
		R.Audio->SetSound(R.Wave);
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
			FPlatformProcess::SleepNoStats(0.005f);
			bStarted = R.Wave->GetAvailableAudioByteCount() < R.WaveBytes;
		}
		return FString::Printf(TEXT("%dch@%dHz,%s"), Channels, Rate, bStarted ? TEXT("started") : TEXT("unconfirmed"));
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
			R.Length = S47Bumper::Length(R.Pack.Fps, R.Pack.Frames);
			IImageWrapperModule& Module = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
			FSlateTexture2DRHIRef* Tex = new FSlateTexture2DRHIRef(R.Pack.Width, R.Pack.Height, PF_B8G8R8A8, nullptr, TexCreate_Dynamic | TexCreate_ShaderResource, true);
			BeginInitResource(Tex);
			R.Texture = Tex;
			const FString Sound = StartSound();
			// the picture's clock starts with the sound
			R.StartAt = FPlatformTime::Seconds();
			R.bActive = true;
			R.bShowing = true;
			R.Decoder = new FDecoder(R.Pack, R.Bytes.GetData(), Module);
			R.Thread = FRunnableThread::Create(R.Decoder, TEXT("S47Bumper"), 0, TPri_Normal);
			if (!R.Thread)
			{
				delete R.Decoder; R.Decoder = nullptr;
				R.bActive = false; R.bShowing = false;
				StopSound();
				ReleaseTexture();
				R.Bytes.Empty();
				Say(TEXT("S47: bumper END reason=disabled t=0.00 shown=0 late=0 ready_at=-1.00 (no thread)"));
				return;
			}
			AddInput();
			R.Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick), 0.f);
			R.PreExit = FCoreDelegates::OnEnginePreExit.AddStatic(&OnPreExit);
			Say(FString::Printf(TEXT("S47: bumper START frames=%u fps=%u size=%ux%u length=%.2fs sound=%s"),
				R.Pack.Frames, R.Pack.Fps, R.Pack.Width, R.Pack.Height, R.Length.load(), *Sound));
			return;
		}
		R.Bytes.Empty();
		R.Pack = S47Bumper::FPack();
		Say(FString::Printf(TEXT("S47: bumper END reason=nopack t=0.00 shown=0 late=0 ready_at=-1.00 (%s: %s)"), *Path, *Error));
	}
}

// ---------- the pure parts ----------

bool S47Bumper::ParsePack(const uint8* Bytes, int64 Num, FPack& Out, FString& Error)
{
	Out = FPack();
	if (!Bytes || Num < 32) { Error = TEXT("shorter than a header"); return false; }
	if (Num > MaxPackBytes) { Error = TEXT("larger than 96 MB"); return false; }
	if (FMemory::Memcmp(Bytes, "S47TV001", 8)) { Error = TEXT("not S47TV001"); return false; }
	using S47BumperLocal::U32;
	const uint32 Fps = U32(Bytes + 8), W = U32(Bytes + 12), H = U32(Bytes + 16), N = U32(Bytes + 20);
	if (Fps < 1 || Fps > 30) { Error = FString::Printf(TEXT("fps %u outside 1..30"), Fps); return false; }
	if (!W || !H || (W & 1) || (H & 1) || W > 1024 || H > 768) { Error = FString::Printf(TEXT("size %ux%u not even and at most 1024x768"), W, H); return false; }
	if (N < 1 || N > 18000) { Error = FString::Printf(TEXT("%u frames outside 1..18000"), N); return false; }
	const int64 First = 24 + 4 * (int64(N) + 1);
	if (First > Num) { Error = TEXT("offset table runs past the end"); return false; }
	Out.Offsets.Reserve(N + 1);
	for (uint32 I = 0; I <= N; ++I)
	{
		const uint32 At = U32(Bytes + 24 + 4 * I);
		if ((I == 0 && At != First) || (I > 0 && At <= Out.Offsets.Last()) || int64(At) > Num)
		{ Error = FString::Printf(TEXT("offset %u (%u) out of order"), I, At); Out = FPack(); return false; }
		Out.Offsets.Add(At);
	}
	if (int64(Out.Offsets.Last()) != Num) { Error = TEXT("the last offset is not the file's size (truncated?)"); Out = FPack(); return false; }
	Out.Fps = Fps; Out.Width = W; Out.Height = H; Out.Frames = N;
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

double S47Bumper::Length(uint32 Fps, uint32 Frames) { return Fps ? double(Frames) / Fps : 0; }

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
		: !bForced && S47BumperLocal::AutomatedRun() ? TEXT("an automated run")
		: nullptr;
	if (Off) { S47BumperLocal::Say(FString::Printf(TEXT("S47: bumper END reason=disabled t=0.00 shown=0 late=0 ready_at=-1.00 (%s)"), Off)); return; }
	S47BumperLocal::Start();
}

void S47Bumper::StartupReady()
{
	S47BumperLocal::FRun& R = S47BumperLocal::Run();
	if (!R.bActive) return;
	R.ReadyAt = S47BumperLocal::Now();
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
	return R.bShowing.load() && S47BumperLocal::Now() < R.Length.load();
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
