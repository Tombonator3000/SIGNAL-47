#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47EconFollow.h"
#include "S47Fab1123.h"
#include "S47Fab1123B.h"
#include "S47FarmWorld.h"
#include "S47FieldLife.h"
#include "S47Freeform.h"
#include "S47FreeformTerrain.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Props.h"
#include "S47Relief.h"
#include "S47RoadTerrain.h"
#include "S47RouteNature.h"
#include "S47Sky.h"
#include "S47TerrainOwned.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WorldLife.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47WorldFixes, Log, All);

// F10, "World fixes (T)" (Tom's test of d36, 9 November, with pictures): PT-MOON, the moon was a flat white disc and shone through the
// clouds; PT-ROCKS, the big rocks by the road were cut off on one side, parts missing; PT-RANGE-FAR, the far ranges showed their texture
// in stripes. Each line stands where it can be seen and says what it shows. In a sweep (-S47DevSweep=dir -S47DevSweepGroup="World fixes (T)")
// each line also writes its own pictures, named <line>-<what>.png: the moon wide and close, as now and as the painted disc before; the
// rocks as they stand now and as they stood (the authored turn), and with no ray tracing on them; the ranges wide and close. The range's
// before is the material as it was: run the group once before Tools/freeformterrain (S47_FF_MATERIAL_ONLY=1) and once after. Nothing
// here is saved; the moon, the clouds and the rocks are given back when another line starts.
namespace
{
	FS47Sky* SkyOf(US47Main* M) { return M && M->Life ? M->Life->Sky.Get() : nullptr; }

	// N51-CLOUD-NIGHT-20261205, F10 "Night clouds (T)": the night's clouds as now (the three switches 1) and as before (all 0). What they were
	// (value and who set it) is kept when a line first touches them and given back after its pictures, or when another line starts.
	struct FNightCloudsWas { IConsoleVariable* C; FString Value; uint32 SetBy; };
	TArray<FNightCloudsWas> NightCloudsWas;
	// N92-NIGHT-CLOUD-LIGHT-20261205: s47.clouds.NightLit is the fourth switch; with bLitOnly the "before" is d277 (the three N-51 switches
	// 1, only s47.clouds.NightLit 0), for the night-lit-* lines.
	void NightClouds(bool bNow, bool bLitOnly = false)
	{
		for (const TCHAR* Name : { TEXT("s47.sky.NightSunFix"), TEXT("s47.clouds.NightGlowFix"), TEXT("s47.clouds.MoonNight"), TEXT("s47.clouds.NightLit") })
			if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name))
			{
				if (!NightCloudsWas.ContainsByPredicate([C](const FNightCloudsWas& W) { return W.C == C; }))
					NightCloudsWas.Add({ C, C->GetString(), uint32(C->GetFlags()) & uint32(ECVF_SetByMask) });
				const bool bLitSwitch = FCString::Strcmp(Name, TEXT("s47.clouds.NightLit")) == 0;
				C->Set(bNow || (bLitOnly && !bLitSwitch) ? 1 : 0, ECVF_SetByConsole);
			}
		UE_LOG(LogS47WorldFixes, Display, TEXT("S47: NIGHT-CLOUDS switches %s (s47.sky.NightSunFix, s47.clouds.NightGlowFix, s47.clouds.MoonNight, s47.clouds.NightLit)"),
			bNow ? TEXT("1: now") : bLitOnly ? TEXT("d277: s47.clouds.NightLit 0 only") : TEXT("0: before"));
	}
	void NightCloudsGiveBack()
	{
		for (const FNightCloudsWas& W : NightCloudsWas)
		{
			W.C->Set(*W.Value, ECVF_SetByConsole);
			W.C->SetFlags(EConsoleVariableFlags((uint32(W.C->GetFlags()) & ~uint32(ECVF_SetByMask)) | W.SetBy));
		}
		if (NightCloudsWas.Num()) UE_LOG(LogS47WorldFixes, Display, TEXT("S47: NIGHT-CLOUDS switches given back as they were"));
		NightCloudsWas.Reset();
	}

	// FAB 23 Nov's stock tank line: the mud there is the winch's (S47EconFollow), so s47.econ.FollowWinch is 1 while that line runs, and
	// what it was after. bForLine false gives it back, true when there was something to give back.
	int32 Fab23WinchWas = -1;
	bool Fab23Winch(bool bForLine)
	{
		IConsoleVariable* Winch = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.econ.FollowWinch"));
		if (!Winch) return false;
		if (bForLine)
		{
			if (Fab23WinchWas < 0) Fab23WinchWas = Winch->GetInt();
			if (Winch->GetInt() != 1) Winch->Set(1, ECVF_SetByConsole);
			return true;
		}
		if (Fab23WinchWas < 0) return false;
		if (Winch->GetInt() != Fab23WinchWas) Winch->Set(Fab23WinchWas, ECVF_SetByConsole);
		Fab23WinchWas = -1;
		return true;
	}

	// PT-MOON self-test on a sweep's own pictures: the luminance (Rec. 709, 0..255) of a PNG, top row first.
	bool LoadLuma(const FString& File, TArray<uint8>& Out, int32& W, int32& H)
	{
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *File, FILEREAD_Silent) || Bytes.Num() < 8) return false;
		IImageWrapperModule& IW = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
		TSharedPtr<IImageWrapper> Wr = IW.CreateImageWrapper(EImageFormat::PNG);
		TArray<uint8> Raw;
		if (!Wr.IsValid() || !Wr->SetCompressed(Bytes.GetData(), Bytes.Num()) || !Wr->GetRaw(ERGBFormat::BGRA, 8, Raw)) return false;
		W = int32(Wr->GetWidth()); H = int32(Wr->GetHeight());
		if (W <= 0 || H <= 0 || Raw.Num() < W * H * 4) return false;
		Out.SetNumUninitialized(W * H);
		for (int32 K = 0; K < W * H; ++K)
		{
			const uint8* P = Raw.GetData() + K * 4; // B G R A
			Out[K] = uint8((P[2] * 54 + P[1] * 183 + P[0] * 19) >> 8);
		}
		return true;
	}

	// The disc in a close moon picture (Aim put it in the middle): the pixels of the middle window brighter than halfway from the
	// window's edge (the sky) to its brightest; how many, their spread (10th to 90th percentile), and the mask itself.
	struct FMoonDisc { int32 N = 0; int32 P10 = 0, P50 = 0, P90 = 0; TArray<bool> Mask; };
	FMoonDisc DiscOf(const TArray<uint8>& L, int32 W, int32 H)
	{
		FMoonDisc D;
		const int32 R = FMath::Min(W, H) * 45 / 100, X0 = FMath::Max(0, W / 2 - R), X1 = FMath::Min(W, W / 2 + R), Y0 = FMath::Max(0, H / 2 - R), Y1 = FMath::Min(H, H / 2 + R);
		TArray<int32> Edge, All;
		for (int32 Y = Y0; Y < Y1; ++Y) for (int32 X = X0; X < X1; ++X)
		{
			All.Add(L[Y * W + X]);
			if (Y == Y0 || Y == Y1 - 1 || X == X0 || X == X1 - 1) Edge.Add(L[Y * W + X]);
		}
		if (All.IsEmpty() || Edge.IsEmpty()) return D;
		Edge.Sort(); All.Sort();
		const int32 Sky = Edge[Edge.Num() / 2], Top = All[FMath::Min(All.Num() - 1, All.Num() * 995 / 1000)];
		if (Top - Sky < 24) return D; // nothing stands out of the sky
		const int32 Cut = (Sky + Top) / 2;
		D.Mask.SetNumZeroed(W * H);
		TArray<int32> In;
		for (int32 Y = Y0; Y < Y1; ++Y) for (int32 X = X0; X < X1; ++X)
			if (L[Y * W + X] >= Cut) { D.Mask[Y * W + X] = true; In.Add(L[Y * W + X]); }
		if (In.IsEmpty()) return D;
		In.Sort();
		D.N = In.Num(); D.P10 = In[In.Num() / 10]; D.P50 = In[In.Num() / 2]; D.P90 = In[In.Num() * 9 / 10];
		return D;
	}

	// "-now-close" against "-before-close": the textured moon and the painted disc must not be the same picture. False only when
	// both pictures are there and are the same inside the disc (the 9 November fault); Note says what was found either way.
	bool MoonPicturesDiffer(const FString& Dir, const FString& Name, FString& Note)
	{
		TArray<uint8> A, B; int32 Wa = 0, Ha = 0, Wb = 0, Hb = 0;
		if (!LoadLuma(Dir / (Name + TEXT("-now-close.png")), A, Wa, Ha) || !LoadLuma(Dir / (Name + TEXT("-before-close.png")), B, Wb, Hb) || Wa != Wb || Ha != Hb)
		{
			Note = TEXT("pictures not read (not written yet?)");
			return true;
		}
		const FMoonDisc Now = DiscOf(A, Wa, Ha), Before = DiscOf(B, Wb, Hb);
		if (Now.N == 0) { Note = TEXT("no disc found in the now-close picture"); return true; }
		// mean difference where both have the disc, 0..255 (the rim moves by a pixel between two pictures of the same moon: a thin
		// crescent of the same disc measured up to 2.7 so, the textured moon against the painted disc far more)
		double Sum = 0; int32 N = 0;
		if (Before.Mask.Num() == Now.Mask.Num())
			for (int32 K = 0; K < Wa * Ha; ++K)
				if (Now.Mask[K] && Before.Mask[K]) { Sum += FMath::Abs(int32(A[K]) - int32(B[K])); ++N; }
		if (N == 0) { Note = TEXT("no disc found in the before-close picture"); return true; }
		const double Diff = Sum / N;
		Note = FString::Printf(TEXT("now-close disc %d px, luminance p10/p50/p90 %d/%d/%d (spread %d); before-close disc %d px, %d/%d/%d (spread %d); now vs before %.1f per pixel"),
			Now.N, Now.P10, Now.P50, Now.P90, Now.P90 - Now.P10, Before.N, Before.P10, Before.P50, Before.P90, Before.P90 - Before.P10, Diff);
		return Diff >= 6.0;
	}
}

void FS47DevFreeform::AddWorldFixes(FS47DevEvents& E)
{
	static const TCHAR* const Group = TEXT("World fixes (T)");
	WorldFixesClear = [this]
	{
		FS47Sky::DevMoon = FS47Sky::FDevMoon();
		NightCloudsGiveBack();
		if (FS47RouteNature* R = FS47RouteNature::Live()) { R->DevBefore(false); R->DevRayTracing(true); }
		S47TerrainOwned::DevBefore(false);
		S47Fab1123::DevBefore(false);
		S47Fab1123B::DevBefore(false);
		S47Fab1123B::DevPump(false);
		// (FAB 23 Nov's stock tank line: the winch's switch as it was, and the mud by the player laid again by it)
		if (Fab23Winch(false))
		{
			if (FS47FreeformSession* F = Session(); F && F->Care) F->Care->DevLayGround();
		}
		if (M && M->Player && SavedFov > 0) { M->Player->Fov = SavedFov; SavedFov = -1; }
	};
	// A picture with this name, in a sweep only (its own directory).
	const auto Shot = [this](const FString& Name)
	{
		if (SweepDir.IsEmpty()) return;
		FScreenshotRequest::RequestScreenshot(SweepDir / (Name + TEXT(".png")), false, false);
		// PT-MOON: what the moon's plane has on it as its picture is taken (the material and the values on it)
		if (Name.StartsWith(TEXT("moon-")))
			if (FS47Sky* S = SkyOf(M)) UE_LOG(LogS47WorldFixes, Display, TEXT("S47: PT-MOON shot %s: %s"), *Name, *S->MoonDrawn());
	};
	// A run of steps a second apart for the textures to come in: each sets something up and takes its picture.
	using FStep = TPair<FString, TFunction<void()>>;
	const auto Steps = [this, Shot](const TArray<FStep>& List, TFunction<void()> Done)
	{
		// The step holds itself only weakly (critic round 7: a strong self-capture kept every run alive for good); the timer that waits
		// holds it strongly, so the chain lives while a step is due and is freed after the last.
		TSharedRef<TFunction<void(int32)>> Next = MakeShared<TFunction<void(int32)>>();
		const TWeakPtr<TFunction<void(int32)>> WeakNext = Next;
		*Next = [this, Shot, List, Done, WeakNext](int32 I)
		{
			if (I >= List.Num()) { if (Done) Done(); return; }
			if (List[I].Value) List[I].Value();
			const TSharedPtr<TFunction<void(int32)>> Strong = WeakNext.Pin();
			if (!Strong) return;
			After(1.4, [this, Shot, List, Strong, I]
			{
				if (!List[I].Key.IsEmpty()) Shot(List[I].Key);
				// PT-MOON 9 November: the picture is taken when this frame is drawn, after the sky has drawn it; the next step must not
				// set up its state before then. It did (run in the same frame), and every "-now-close" moon showed the painted disc of the
				// "-before" step after it, every "-before-wide" the textured moon. A quarter second is at least one frame (S47DevFreeform::Step).
				After(.25, [Strong, I] { (*Strong)(I + 1); });
			});
		};
		After(1.5, [Next] { (*Next)(0); });
	};
	const auto Zoom = [this](float VerticalDeg)
	{
		if (!M || !M->Player) return;
		if (SavedFov < 0) SavedFov = M->Player->Fov;
		M->Player->Fov = VerticalDeg > 0 ? VerticalDeg : SavedFov;
	};

	// ---- PT-MOON: the moon set where it shows, at its phases, by day and behind cloud ----
	struct FMoonLine { const TCHAR* Name; const TCHAR* Label; double Hour, Az, El, Lit, Cover; };
	static const FMoonLine MoonLines[] = {
		{ TEXT("moon-half"), TEXT("Moon: half, high in the south, 21:30"), 21.5, 180, 42, .5, -1 },
		{ TEXT("moon-crescent"), TEXT("Moon: thin crescent low in the west, 19:20 (earthshine)"), 19.33, 262, 11, .12, -1 },
		{ TEXT("moon-full"), TEXT("Moon: full, rising in the east, 20:30"), 20.5, 96, 7, 1., -1 },
		{ TEXT("moon-gibbous-day"), TEXT("Moon: gibbous by day, 15:00"), 15, 120, 35, .72, -1 },
		{ TEXT("moon-clouds"), TEXT("Moon: three-quarter behind broken cloud, 22:00"), 22, 160, 32, .8, .62 },
	};
	for (const FMoonLine& L : MoonLines)
	{
		E.AddFreeform(Group, L.Label, TEXT("SARO's yard, looking at the moon: as now, close, and as the painted disc of 8 November"), [this, L, Shot, Steps, Zoom]
		{
			FStage S; S.From = L.Hour; S.To = L.Hour + .5; S.Area = TEXT("saro"); S.Where = [] { return FVector2D(7, 19); };
			Go(S, [this, L, Steps, Zoom]
			{
				FS47Sky* Sky = SkyOf(M);
				if (!Sky || !M->Player) { Tell(false, TEXT("no sky here")); return; }
				FS47Sky::DevMoon.bOn = true; FS47Sky::DevMoon.Az = L.Az; FS47Sky::DevMoon.El = L.El; FS47Sky::DevMoon.Lit = L.Lit;
				FS47Sky::DevMoon.CloudCover = L.Cover; FS47Sky::DevMoon.bOld = false;
				const FString Name = L.Name;
				const auto Aim = [this]
				{
					FVector At;
					if (FS47Sky* S2 = SkyOf(M); S2 && S2->MoonWorld(At)) AimAt(S47Three::ToThree(At));
				};
				After(.3, [this, Name, Aim, Steps, Zoom, L]
				{
					Aim();
					Steps({
						{ Name + TEXT("-now-wide"), Aim },
						{ Name + TEXT("-now-close"), [Zoom, Aim] { Zoom(6.f); Aim(); } },
						{ Name + TEXT("-before-close"), [] { FS47Sky::DevMoon.bOld = true; } },
						{ Name + TEXT("-before-wide"), [Zoom] { Zoom(-1.f); } },
						{ FString(), [Zoom] { FS47Sky::DevMoon.bOld = false; } },
					}, [this, Name, L]
					{
						FS47Sky* S3 = SkyOf(M);
						FVector At;
						const bool bDrawn = S3 && S3->MoonWorld(At);
						const bool bClouds = M->Web && M->Web->CloudsActive();
						// what the plane has on it now ("loaded" alone said textured while every close picture showed the painted disc)
						const bool bTexDrawn = S3 && S3->MoonDrawsTexture();
						const bool bWantTex = S3 && S3->MoonTextured();
						const FString Line = FString::Printf(TEXT("%s: %s, %s, az %.0f el %.0f lit %.2f%s"), *Name, bDrawn ? TEXT("drawn") : TEXT("not drawn"),
							bTexDrawn ? TEXT("textured (M_S47_Moon on the plane)") : bWantTex ? TEXT("M_S47_Moon loaded but NOT on the plane") : TEXT("painted disc (M_S47_Moon not imported)"),
							L.Az, L.El, L.Lit,
							L.Cover >= 0 ? (bClouds ? TEXT(", clouds on") : TEXT(", volumetric clouds off here (packaged builds, or -S47EditorClouds)")) : TEXT(""));
						if (S3) UE_LOG(LogS47WorldFixes, Display, TEXT("S47: PT-MOON drawn %s: %s"), *Name, *S3->MoonDrawn());
						// the pictures themselves (a sweep only): the close "now" must not be the painted "before"
						bool bPictures = true;
						if (!SweepDir.IsEmpty() && bWantTex)
						{
							FString Note;
							bPictures = MoonPicturesDiffer(SweepDir, Name, Note);
							UE_LOG(LogS47WorldFixes, Display, TEXT("S47: PT-MOON TEXTURE %s %s: %s"), bPictures ? TEXT("PASS") : TEXT("FAIL"), *Name,
								bPictures ? *Note : *(Note + TEXT(": now and before are the same picture, the textured moon is not what the close picture shows")));
						}
						const bool bPass = bDrawn && (!bWantTex || bTexDrawn) && bPictures;
						UE_LOG(LogS47WorldFixes, Display, TEXT("S47: PT-MOON %s %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), *Line);
						Tell(bPass, Line, 10);
					});
				});
			});
		});
	}
	E.AddFreeform(Group, TEXT("Moon: tonight's own, by the date"), TEXT("SARO's yard at 23:00, looking at it if it is up"), [this, Shot]
	{
		FStage S; S.From = 23; S.To = 23.5; S.Area = TEXT("saro"); S.Where = [] { return FVector2D(7, 19); };
		Go(S, [this, Shot]
		{
			After(.5, [this, Shot]
			{
				FVector At;
				FS47Sky* Sky = SkyOf(M);
				const bool bUp = Sky && Sky->MoonWorld(At);
				if (bUp) AimAt(S47Three::ToThree(At));
				After(1.5, [this, Shot, bUp]
				{
					Shot(TEXT("moon-tonight"));
					Tell(true, bUp ? TEXT("tonight's moon, as the date has it") : TEXT("the moon is not up at 23:00 tonight"), 8);
				});
			});
		});
	});

	// ---- N51-CLOUD-NIGHT-20261205: the night's clouds, now and before (clouds-ref-20261205/PLAN.md) ----
	// SARO's yard, looking up to the west-southwest (22:30, where the old false sunset lit the clouds orange) or at the moon (01:00, full;
	// and with no moon, where it would have been). Each picture twice: <name>-now (the three switches 1) and <name>-before (all 0); then the switches as they were. The
	// cover is held at .15, the most a night has without the evening's deck (-S47CloudCover=.3 on the command line thickens only the clouds'
	// own material, for a fuller picture). In a sweep: -S47DevSweep=<dir> "-S47DevSweepGroup=Night clouds (T)".
	{
		static const TCHAR* const CloudGroup = TEXT("Night clouds (T)");
		// (bLitOnly, N92-NIGHT-CLOUD-LIGHT-20261205: <name>-now against <name>-d277, only s47.clouds.NightLit switched)
		struct FCloudLine { const TCHAR* Name; const TCHAR* Label; double Hour; bool bMoon; double Az, El, Lit; bool bLitOnly; };
		static const FCloudLine CloudLines[] = {
			{ TEXT("night-clouds-2230"), TEXT("Night clouds: 22:30, the old false sunset"), 22.5, false, 0, 0, 0, false },
			{ TEXT("night-clouds-0100-full"), TEXT("Night clouds: 01:00, full moon high in the south-southwest"), 1.0, true, 200, 45, 1., false },
			{ TEXT("night-clouds-0100-nomoon"), TEXT("Night clouds: 01:00, no moon (dark masses against the stars)"), 1.0, true, 200, -20, .02, false },
			{ TEXT("night-lit-0100-full"), TEXT("Night clouds lit: 01:00, full moon high (silver toward the disc), against d277"), 1.0, true, 200, 45, 1., true },
			{ TEXT("night-lit-0100-nomoon"), TEXT("Night clouds lit: 01:00, no moon (faint blue-grey, not black), against d277"), 1.0, true, 200, -20, .02, true },
			{ TEXT("night-lit-0100-half-low"), TEXT("Night clouds lit: 01:00, half moon low in the west (rims toward it), against d277"), 1.0, true, 250, 15, .5, true },
		};
		for (const FCloudLine& L : CloudLines)
		{
			E.AddFreeform(CloudGroup, L.Label, L.bLitOnly ? TEXT("SARO's yard, looking up at the clouds: now, then as d277 (s47.clouds.NightLit 0)")
				: TEXT("SARO's yard, looking up at the clouds: now, then as before (s47.sky.NightSunFix, s47.clouds.NightGlowFix, s47.clouds.MoonNight, s47.clouds.NightLit 0)"), [this, L, Steps]
			{
				FStage S; S.From = L.Hour; S.To = L.Hour + .5; S.Area = TEXT("saro"); S.Where = [] { return FVector2D(7, 19); };
				Go(S, [this, L, Steps]
				{
					if (!SkyOf(M) || !M->Player) { Tell(false, TEXT("no sky here")); return; }
					if (L.bMoon) { FS47Sky::DevMoon.bOn = true; FS47Sky::DevMoon.Az = L.Az; FS47Sky::DevMoon.El = L.El; FS47Sky::DevMoon.Lit = L.Lit; FS47Sky::DevMoon.bOld = false; }
					FS47Sky::DevMoon.CloudCover = .15;
					NightClouds(true);
					const auto Aim = [this, L]
					{
						if (!M || !M->Player) return;
						// the moon's place (or where it would be), else 20 degrees up to the west-southwest; on the sky's own frame, near enough
						const double Az = L.bMoon ? L.Az : 250, El = L.bMoon ? FMath::Max(L.El, 30.0) : 20;
						M->Player->Yaw = -FMath::DegreesToRadians(Az); M->Player->Pitch = FMath::DegreesToRadians(El);
						FVector At;
						if (L.bMoon && L.El > 0) if (FS47Sky* S2 = SkyOf(M); S2 && S2->MoonWorld(At)) AimAt(S47Three::ToThree(At));
						if (M->Player->Pitch > FMath::DegreesToRadians(35.0)) M->Player->Pitch -= FMath::DegreesToRadians(12.0); // the moon high in the frame, the clouds round it
					};
					const FString Name = L.Name;
					const bool bLitOnly = L.bLitOnly;
					After(.3, [this, Name, Aim, Steps, bLitOnly]
					{
						Aim();
						Steps({
							{ Name + TEXT("-now"), Aim },
							{ Name + (bLitOnly ? TEXT("-d277") : TEXT("-before")), [Aim, bLitOnly] { NightClouds(false, bLitOnly); Aim(); } },
							{ FString(), [] { NightCloudsGiveBack(); } },
						}, [this, Name]
						{
							Tell(true, FString::Printf(TEXT("%s: now and before taken (S47: night clouds lines in the log)"), *Name), 8);
						});
					});
				});
			});
		}
	}

	// ---- PT-ROCKS: each composed group by the road, from the road and from behind ----
	E.AddFreeform(Group, TEXT("Rocks: what was measured"), TEXT("which families are turned or sunk (Tools/routenature/cut_faces.py), and where each big rock stands"), [this]
	{
		FS47RouteNature* R = FS47RouteNature::Live();
		if (!R) { Tell(false, TEXT("no route nature (the private kit is not in this build)")); return; }
		for (const FS47RouteNature::FRock& K : R->Rocks())
			UE_LOG(LogS47WorldFixes, Display, TEXT("S47: PT-ROCKS %s group %d side %+.0f at %s"), *K.Family, K.Cluster, K.Side, *K.UE.ToCompactString());
		Tell(true, FString::Printf(TEXT("rocks: %s (the list in LogS47WorldFixes)"), *R->CutNote()), 10);
	});
	for (int32 G = 0; G < 7; ++G)
	{
		E.AddFreeform(Group, FString::Printf(TEXT("Rocks: group %d from the road and from behind"), G + 1),
			TEXT("16:30, on the road's edge 30 m short of the group, then out behind it: now, as before, and without ray tracing"), [this, G, Steps]
		{
			FS47RouteNature* R = FS47RouteNature::Live();
			if (!R) { Tell(false, TEXT("no route nature (the private kit is not in this build)")); return; }
			// The group's cliff (or, if the clearances took it, any of its rocks), in the road's own metres.
			FVector RoadAt = FVector::ZeroVector; double Side = 0; FString Family;
			for (const FS47RouteNature::FRock& K : R->Rocks()) if (K.Cluster == G && (Family.IsEmpty() || K.Family == TEXT("Cliff_A")))
			{
				RoadAt = K.Road; Side = K.Side; Family = K.Family;
			}
			if (Family.IsEmpty()) { Tell(false, TEXT("no rock in this group (the clearances took it)")); return; }
			const FString Area = RoadAt.Z < 100 ? FString(TEXT("saro")) : FString(TEXT("diner"));
			// on the road's edge on the rock's side, 30 m short of it; and out behind it, 22 m further from the road, a little past it
			const FVector Road = S47FarmWorld::RoadToArea(Area, FVector(Side * 3.5, 0, RoadAt.Z - 30));
			const FVector Behind = S47FarmWorld::RoadToArea(Area, FVector(RoadAt.X + Side * 22, 0, RoadAt.Z + 9));
			const FVector Rock = S47FarmWorld::RoadToArea(Area, FVector(RoadAt.X, 0, RoadAt.Z));
			FStage S; S.From = 16.5; S.To = 17; S.Area = Area; S.Where = [Road] { return FVector2D(Road.X, Road.Z); };
			Go(S, [this, G, Road, Behind, Rock, Steps, Family]
			{
				const auto LookAt = [this, Rock] { if (M->Player) AimAt(FVector(Rock.X, M->Player->FloorY + M->Player->Eye + .5, Rock.Z)); };
				const auto Stand = [this, LookAt](const FVector& At) { if (M->Player) { M->Player->Place(At.X, At.Z, 0); LookAt(); } };
				const FString N = FString::Printf(TEXT("rocks-%d"), G + 1);
				LookAt();
				Steps({
					{ N + TEXT("-road-now"), LookAt },
					{ N + TEXT("-road-before"), [] { if (auto* L = FS47RouteNature::Live()) L->DevBefore(true); } },
					{ N + TEXT("-road-nort"), [] { if (auto* L = FS47RouteNature::Live()) { L->DevBefore(false); L->DevRayTracing(false); } } },
					{ N + TEXT("-behind-nort"), [Stand, Behind] { Stand(Behind); } },
					{ N + TEXT("-behind-now"), [] { if (auto* L = FS47RouteNature::Live()) L->DevRayTracing(true); } },
					{ N + TEXT("-behind-before"), [] { if (auto* L = FS47RouteNature::Live()) L->DevBefore(true); } },
					{ FString(), [Stand, Road] { if (auto* L = FS47RouteNature::Live()) L->DevBefore(false); Stand(Road); } },
				}, [this, G, Family]
				{
					FS47RouteNature* R = FS47RouteNature::Live();
					if (!R) { Tell(false, TEXT("the route nature went away")); return; }
					const FString Line = FString::Printf(TEXT("rock group %d (%s): pictures from the road and behind, now, before and without ray tracing; %s"), G + 1, *Family, *R->CutNote());
					UE_LOG(LogS47WorldFixes, Display, TEXT("S47: PT-ROCKS %s"), *Line);
					Tell(true, Line, 10);
				});
			});
		});
	}

	// ---- PT-RANGE-FAR: the far ranges from the highway and from SARO, wide and close ----
	struct FRangeLine { const TCHAR* Name; const TCHAR* Label; const TCHAR* Area; double Hour, X, Z, LookX, LookZ, Lift; };
	static const FRangeLine RangeLines[] = {
		{ TEXT("range-west-11"), TEXT("Far range: west from the highway, 11:00"), TEXT("diner"), 11, 3, 900, -6000, 900, 500 },
		{ TEXT("range-east-11"), TEXT("Far range: east from the highway, 11:00"), TEXT("diner"), 11, -3, 900, 6000, 900, 500 },
		{ TEXT("range-west-1630"), TEXT("Far range: west from the SARO approach, 16:30"), TEXT("saro"), 16.5, 4, -120, -6000, -400, 450 },
		{ TEXT("range-east-1630"), TEXT("Far range: east from the SARO approach, 16:30"), TEXT("saro"), 16.5, -4, -120, 6000, 200, 450 },
		{ TEXT("range-south-1800"), TEXT("Far range: down the highway to the south, 18:00"), TEXT("diner"), 18, 0, 1500, 300, 9000, 300 },
	};
	for (const FRangeLine& L : RangeLines)
	{
		E.AddFreeform(Group, L.Label, TEXT("on the road, looking at the range: wide, then close (a fifth of the view)"), [this, L, Steps, Zoom]
		{
			const FString Area = L.Area;
			const FVector At = S47FarmWorld::RoadToArea(Area, FVector(L.X, 0, L.Z));
			const FVector Look = S47FarmWorld::RoadToArea(Area, FVector(L.LookX, 0, L.LookZ));
			FStage S; S.From = L.Hour; S.To = L.Hour + .5; S.Area = Area; S.Where = [At] { return FVector2D(At.X, At.Z); };
			Go(S, [this, L, Look, Steps, Zoom]
			{
				const auto Aim = [this, Look, L] { if (M->Player) AimAt(FVector(Look.X, M->Player->FloorY + M->Player->Eye + L.Lift, Look.Z)); };
				const FString N = L.Name;
				Aim();
				Steps({
					{ N + TEXT("-wide"), Aim },
					{ N + TEXT("-close"), [Zoom] { Zoom(14.f); } },
					{ FString(), [Zoom] { Zoom(-1.f); } },
				}, [this, N]
				{
					UE_LOG(LogS47WorldFixes, Display, TEXT("S47: PT-RANGE-FAR %s: pictures wide and close"), *N);
					Tell(true, FString::Printf(TEXT("%s: the range wide and close (before: run before the range material is rebuilt)"), *N), 8);
				});
			});
		});
	}

	// ---- T16-02 / T16-03 (Tom 22 Nov: the range and the farm's ground in what we already own): now, then as d179 had them ----
	// Each line takes its pictures now and then with S47TerrainOwned::DevBefore (both cvars as 0) and gives the cvars back after.
	// T16-02: on the highway at dusk, level with the big owned rock nearest the farm, looking at it: wide, then close (10 degrees).
	E.AddFreeform(Group, TEXT("Range foot at dusk: owned rocks (T16-02)"), TEXT("18:10 on the highway, looking at the big owned rock nearest the farm on the range's foot: wide, close, then as d179 (s47.look.RangeOwned 0)"), [this, Steps, Zoom]
	{
		FVector Rock = FVector::ZeroVector; double Height = 0;
		if (!M || !M->Web || !S47FreeformTerrain::OwnedFootRock(M->Web.Get(), 150, 210, Rock, Height))
		{
			Tell(false, TEXT("no owned rock stands at the range's foot (s47.look.RangeOwned 0, the land flat, or neither the sandstone cliff nor the FAB formation imported)"));
			return;
		}
		const FString Area = TEXT("diner");
		const FVector At = S47FarmWorld::RoadToArea(Area, FVector(Rock.X < 0 ? -3. : 3., 0, FMath::Clamp(Rock.Z, -1500., 3000.)));
		const FVector Look = S47FarmWorld::RoadToArea(Area, FVector(Rock.X, Rock.Y + Height * .45, Rock.Z));
		FStage S; S.From = 18.15; S.To = 18.6; S.Area = Area; S.Where = [At] { return FVector2D(At.X, At.Z); };
		Go(S, [this, Look, Steps, Zoom, Rock, Height]
		{
			const auto Aim = [this, Look] { AimAt(Look); };
			Aim();
			Steps({
				{ TEXT("t16-range-dusk-now-wide"), Aim },
				{ TEXT("t16-range-dusk-now-close"), [Zoom, Aim] { Zoom(10.f); Aim(); } },
				{ TEXT("t16-range-dusk-before-close"), [] { S47TerrainOwned::DevBefore(true); } },
				{ TEXT("t16-range-dusk-before-wide"), [Zoom] { Zoom(-1.f); } },
				{ FString(), [] { S47TerrainOwned::DevBefore(false); } },
			}, [this, Rock, Height]
			{
				TArray<FString> Lines;
				if (M && M->Web) S47FreeformTerrain::Report(M->Web.Get(), Lines);
				for (const FString& Line : Lines) UE_LOG(LogS47WorldFixes, Display, TEXT("S47: T16-02 %s"), *Line);
				Tell(true, FString::Printf(TEXT("T16-02: a %.0f m owned rock on the range's foot, %.0f m off the highway at road z %.0f, at dusk: now and as d179"), Height, FMath::Abs(Rock.X), Rock.Z), 9);
			});
		});
	});
	// T16-03: by day on the ranch road west of the yard, looking north and then south over the flats, in the road's terms and in SARO's
	// (where the farm is walked; the ground under it is other meshes there).
	for (const TCHAR* AreaName : { TEXT("road"), TEXT("saro") })
	{
		const FString Area = AreaName;
		E.AddFreeform(Group, FString::Printf(TEXT("Farm ground by day, FAB patches (T16-03, %s)"), AreaName),
			TEXT("11:00 on the ranch road west of the yard, looking north and south over the flats: now, then as d179 (s47.look.FarmGround 0)"), [this, Steps, Area]
		{
			const double Sx = 62, Sz = S47RoadTerrain::RanchZ(62);
			const FVector At = S47FarmWorld::RoadToArea(Area, FVector(Sx, 0, Sz));
			const FVector North = S47FarmWorld::RoadToArea(Area, FVector(150, 0, 360)), South = S47FarmWorld::RoadToArea(Area, FVector(150, 0, 60));
			FStage S; S.From = 11; S.To = 11.5; S.Area = Area; S.Where = [At] { return FVector2D(At.X, At.Z); };
			Go(S, [this, Steps, Area, North, South]
			{
				// a little down onto the land, 130-170 m out
				const auto AimAtFlat = [this](const FVector& P) { if (M && M->Player) AimAt(FVector(P.X, M->Player->FloorY + M->Player->Eye - 6, P.Z)); };
				const auto AimNorth = [AimAtFlat, North] { AimAtFlat(North); };
				const auto AimSouth = [AimAtFlat, South] { AimAtFlat(South); };
				const FString N = FString(TEXT("t16-farm-day-")) + Area;
				AimNorth();
				Steps({
					{ N + TEXT("-north-now"), AimNorth },
					{ N + TEXT("-south-now"), AimSouth },
					{ N + TEXT("-south-before"), [] { S47TerrainOwned::DevBefore(true); } },
					{ N + TEXT("-north-before"), AimNorth },
					{ FString(), [] { S47TerrainOwned::DevBefore(false); } },
				}, [this, N]
				{
					TArray<FString> Lines;
					if (M && M->Web) S47FreeformTerrain::Report(M->Web.Get(), Lines);
					for (const FString& Line : Lines) UE_LOG(LogS47WorldFixes, Display, TEXT("S47: T16-03 %s"), *Line);
					Tell(true, FString::Printf(TEXT("%s: the flats round the farm by day, north and south, now and as d179"), *N), 9);
				});
			});
		});
	}
	// ---- FAB 23 Nov (M6): Tom's Megascans of 23 November, list A (S47Fab1123.h), each where it is used: now, then as before ----
	// The before picture is S47Fab1123::DevBefore (as s47.look.Fab1123 0), given back after. -S47DevSweep=dir "-S47DevSweepGroup=FAB 23 Nov (M6)"
	// takes them all in turn, fab23-<line>-<now|before>-<wide|close>.png. Nothing here is saved.
	// F10 of d188 (the installed 0.9.188): only the two signs showed a change. The cliff line stood 762 m from its cliff and aimed with
	// diner's numbers from SARO's terms (the stage hands the player to SARO there), the playa line stood off the playa looking across 100 m
	// of it, the stock tank's mud was never laid in a developer run (FS47TruckCare::Step waits for the game's rules) and the line was at
	// dusk, the cacti stood 40 to 60 m off with the sun in the picture. Now each line works out where its pieces stand (the cliffs and the
	// playa road-local, the rest as this world has them), stands 10 to 25 m from them with the sun behind, looks straight at them, and logs
	// where the nearest one is from the camera ("SEES IT" or "MISSES"), so a picture that misses says so. Every place is road-local and
	// put in the terms of the area the player is in when it is used.
	static const TCHAR* const Fab23 = TEXT("FAB 23 Nov (M6)");
	const auto Fab23Report = [this](const FString& What, bool bTerrain)
	{
		TArray<FString> Lines;
		S47Fab1123::Report(Lines);
		if (bTerrain && M && M->Web) S47FreeformTerrain::Report(M->Web.Get(), Lines);
		for (const FString& Line : Lines) UE_LOG(LogS47WorldFixes, Display, TEXT("S47: FAB 23 Nov %s: %s"), *What, *Line);
	};
	// Road-local metres in the terms of the area the player is in now, and back from Unreal's world; the area a road-local point is
	// stood in (SARO's or the station's core, else the diner's, which has the town and the land).
	const auto Fab23Here = [this](const FVector& Road) { return S47FarmWorld::RoadToArea(M && M->Web ? M->Web->Area() : FString(TEXT("diner")), Road); };
	const auto Fab23Road = [this](const FVector& World)
	{
		const FVector T = S47Three::ToThree(World);
		double Rx = T.X, Rz = T.Z;
		if (M && M->Web) S47OpenLand::RoadOf(M->Web->Area(), T.X, T.Z, Rx, Rz);
		return FVector(Rx, T.Y, Rz);
	};
	const auto Fab23AreaOf = [](double RoadX, double RoadZ)
	{
		const FString Leg = S47OpenLand::LegFor(TEXT("road"), RoadX, RoadZ);
		return Leg == TEXT("road") ? FString(TEXT("diner")) : Leg;
	};
	// The feet put down at a road-local point (the look is the line's, after)
	const auto Fab23Stand = [this, Fab23Here](double RoadX, double RoadZ)
	{
		if (!M || !M->Player) return;
		const FVector At = Fab23Here(FVector(RoadX, 0, RoadZ));
		M->Player->Place(At.X, At.Z, M->Player->Yaw);
	};
	// The sun's way over the land (toward it; x east, z south), as the sky has it now
	const auto Fab23Sun = [this]
	{
		FVector2D Sun(.55, .84);
		if (FS47Sky* Sky = SkyOf(M); Sky && FVector2D(Sky->SunDir.X, Sky->SunDir.Z).Size() > .05) Sun = FVector2D(Sky->SunDir.X, Sky->SunDir.Z).GetSafeNormal();
		return Sun;
	};
	// The camera of one view: the feet, the floor and the look of the first picture, given again for each picture after it, so the now
	// and the before of a pair come from the one camera (d188's before pictures were taken seconds after their now, unaimed).
	struct FFab23Cam { FString Area; FVector Pos = FVector::ZeroVector; double FloorY = 0, Yaw = 0, Pitch = 0; bool bSet = false; };
	const auto Fab23Hold = [this](FFab23Cam& Cam)
	{
		if (!M || !M->Player || !M->Web) return;
		AS47Walker* P = M->Player.Get();
		if (!Cam.bSet) { Cam.Area = M->Web->Area(); Cam.Pos = P->Pos; Cam.FloorY = P->FloorY; Cam.Yaw = P->Yaw; Cam.Pitch = P->Pitch; Cam.bSet = true; return; }
		if (Cam.Area != M->Web->Area()) return;   // (handed to another area's terms since: left as it stands)
		P->Pos = Cam.Pos; P->MoveFrom = Cam.Pos; P->FloorY = Cam.FloorY; P->Yaw = Cam.Yaw; P->Pitch = Cam.Pitch;
	};
	// Where the pieces (Unreal's world, cm) are from the camera as it stands (the walker's feet, floor and look): the nearest one, how far,
	// how far off the middle of the view and which way, whether it is in the wide picture and in the close one (CloseDeg high), and how
	// many are in the close one within 30 m. Half: how far a piece's side stands from its middle (a cliff's), taken off its distance.
	// Logged ("SEES IT": the nearest within 30 m and in the close picture; else "MISSES"); the verdict for the line's toast.
	const auto Fab23Sees = [this](const FString& Name, const TArray<FVector>& Pieces, float CloseDeg, double Half) -> FString
	{
		if (!M || !M->Player || !M->Web) return TEXT("no camera");
		const AS47Walker* P = M->Player.Get();
		const FVector Eye(P->Pos.X, P->FloorY + P->Eye, P->Pos.Z);
		const double Cy = FMath::Cos(P->Yaw), Sy = FMath::Sin(P->Yaw), PitchDeg = FMath::RadiansToDegrees(P->Pitch);
		const FVector2D Ahead(-Sy, -Cy), Right(Cy, -Sy);
		double Aspect = 1600. / 872.;
		if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
		{
			const FIntPoint Size = GEngine->GameViewport->Viewport->GetSizeXY();
			if (Size.X > 0 && Size.Y > 0) Aspect = double(Size.X) / double(Size.Y);
		}
		const double WideHalf = (SavedFov > 0 ? SavedFov : P->Fov) * .5, CloseHalf = CloseDeg * .5;
		const auto Across = [Aspect](double HalfHigh) { return FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(HalfHigh)) * Aspect)); };
		struct FSeen { double Dist = 1e30, Side = 0, Up = 0; bool bWide = false, bClose = false; };
		const auto SeenFrom = [&](const FVector& World)
		{
			const FVector D = S47Three::ToThree(World) - Eye;
			const FVector2D Flat(D.X, D.Z);
			FSeen One;
			One.Dist = FMath::Max(0., D.Size() - Half);
			One.Side = FMath::RadiansToDegrees(FMath::Atan2(FVector2D::DotProduct(Flat, Right), FVector2D::DotProduct(Flat, Ahead)));
			One.Up = FMath::RadiansToDegrees(FMath::Atan2(D.Y, Flat.Size())) - PitchDeg;
			One.bWide = FMath::Abs(One.Side) <= Across(WideHalf) && FMath::Abs(One.Up) <= WideHalf;
			One.bClose = FMath::Abs(One.Side) <= Across(CloseHalf) && FMath::Abs(One.Up) <= CloseHalf;
			return One;
		};
		FSeen Nearest;
		int32 InClose = 0;
		for (const FVector& Piece : Pieces)
		{
			const FSeen One = SeenFrom(Piece);
			if (One.Dist < Nearest.Dist) Nearest = One;
			InClose += One.bClose && One.Dist <= 30 ? 1 : 0;
		}
		const bool bSees = !Pieces.IsEmpty() && Nearest.bClose && Nearest.Dist <= 30;
		const FString Where = Pieces.IsEmpty() ? FString(TEXT("no piece stands in this world"))
			: FString::Printf(TEXT("the nearest of %d pieces %.1f m off, %.0f deg %s and %.0f deg %s of the middle; in the wide picture %s, in the close %s; %d in the close within 30 m"),
				Pieces.Num(), Nearest.Dist, FMath::Abs(Nearest.Side), Nearest.Side >= 0 ? TEXT("right") : TEXT("left"), FMath::Abs(Nearest.Up), Nearest.Up >= 0 ? TEXT("up") : TEXT("down"),
				Nearest.bWide ? TEXT("yes") : TEXT("NO"), Nearest.bClose ? TEXT("yes") : TEXT("NO"), InClose);
		double Rx = P->Pos.X, Rz = P->Pos.Z;
		S47OpenLand::RoadOf(M->Web->Area(), P->Pos.X, P->Pos.Z, Rx, Rz);
		const double Heading = FMath::Fmod(360. - FMath::RadiansToDegrees(P->Yaw) + 720., 360.);
		UE_LOG(LogS47WorldFixes, Display, TEXT("S47: FAB 23 Nov view %s %s: the camera at road %.1f %.1f (%s %.1f %.1f), the feet %.2f m over the land, looking %.0f deg (0 north, 90 east) %+.1f deg, %.0f and %.0f deg high; %s"),
			*Name, bSees ? TEXT("SEES IT") : TEXT("MISSES"), Rx, Rz, *M->Web->Area(), P->Pos.X, P->Pos.Z, P->FloorY - S47RoadTerrain::SurfaceY(Rx, Rz), Heading, PitchDeg,
			WideHalf * 2, CloseHalf * 2, *Where);
		return bSees ? FString::Printf(TEXT("the nearest piece %.0f m off%s, in both pictures"), Nearest.Dist, Half > 0 ? TEXT(" (its side)") : TEXT("")) : TEXT("MISSES: ") + Where;
	};
	// A view: stand, look, and the pictures in pairs from the one camera (Fab23Hold): now and before wide, then before and now close (a
	// narrower view on the same aim). Seen: the line's log of where its pieces are, once the camera is frozen.
	const auto Fab23Steps = [Steps, Zoom, Fab23Hold](const FString& N, TFunction<void()> Aim, float CloseDeg, TFunction<void()> Seen, TFunction<void()> Done)
	{
		const TSharedRef<FFab23Cam> Cam = MakeShared<FFab23Cam>();
		Steps({
			{ N + TEXT("-now-wide"), [Zoom, Aim, Cam, Fab23Hold, Seen] { S47Fab1123::DevBefore(false); Zoom(-1.f); if (Aim) Aim(); Fab23Hold(*Cam); if (Seen) Seen(); } },
			{ N + TEXT("-before-wide"), [Cam, Fab23Hold] { S47Fab1123::DevBefore(true); Fab23Hold(*Cam); } },
			{ N + TEXT("-before-close"), [Zoom, Cam, Fab23Hold, CloseDeg] { S47Fab1123::DevBefore(true); Zoom(CloseDeg); Fab23Hold(*Cam); } },
			{ N + TEXT("-now-close"), [Zoom, Cam, Fab23Hold, CloseDeg] { S47Fab1123::DevBefore(false); Zoom(CloseDeg); Fab23Hold(*Cam); } },
			{ FString(), [Zoom] { S47Fab1123::DevBefore(false); Zoom(-1.f); } },
		}, Done);
	};
	// The cliffs: of the two big ones (XL 02, XL 14), the one nearest the highway with land one can stand on (the hills' rise at most 3 m,
	// and gentle) 6 to 30 m out from its middle's reach downhill, that side turned to the sun some hour of the day (east through south to
	// west), and its face within 25 m of that land, an XL 02 before an XL 14; failing one of those, the best of the rest in that order.
	// The camera on that land, looking up at the cliff's middle, at the hour the sun stands about 20 degrees round from behind it (the
	// game's sun, S47Sky: 110 deg at 09:00, south at noon, 250 at 15:00). With the cliffs as S47TerrainOwned places them (range_foot.bin)
	// that is the 19 m XL 02 at road 758 -900, 758 m east of the highway's north pull-off, its south face from about 16 m at 13:05.
	E.AddFreeform(Fab23, TEXT("Cliffs at the range's foot (FAB 23 Nov)"), TEXT("by day on the land under the FAB 23 Nov cliff nearest the highway whose face the sun reaches, looking up at it: now and as before (s47.look.Fab1123 0)"),
		[this, Fab23Steps, Fab23Report, Fab23Here, Fab23AreaOf, Fab23Sees]
	{
		struct FPick { S47Fab1123::FCliff Cliff; FVector2D Down = FVector2D::ZeroVector; double Stand = 0, FaceDeg = 0, Off = 1e30; bool bLand = false, bLit = false, bNear = false, bXL02 = false; };
		TOptional<FPick> Best;
		const auto Better = [](const FPick& Pa, const FPick& Pb)
		{
			return Pa.bLand != Pb.bLand ? Pa.bLand : Pa.bLit != Pb.bLit ? Pa.bLit : Pa.bNear != Pb.bNear ? Pa.bNear : Pa.bXL02 != Pb.bXL02 ? Pa.bXL02 : Pa.Off < Pb.Off;
		};
		for (const S47Fab1123::FCliff& C : S47Fab1123::AllCliffs())
		{
			if (C.Mesh != int32(S47Fab1123::EMesh::CliffXL02) && C.Mesh != int32(S47Fab1123::EMesh::CliffXL14)) continue;
			FPick Pick;
			Pick.Cliff = C;
			Pick.Off = S47Fab1123::HighwayM(C.Road.X, C.Road.Z);
			const double Gx = S47Relief::HillAbove(C.Road.X + 8, C.Road.Z) - S47Relief::HillAbove(C.Road.X - 8, C.Road.Z);
			const double Gz = S47Relief::HillAbove(C.Road.X, C.Road.Z + 8) - S47Relief::HillAbove(C.Road.X, C.Road.Z - 8);
			Pick.Down = FVector2D(-Gx, -Gz).Size() > 1e-3 ? FVector2D(-Gx, -Gz).GetSafeNormal() : FVector2D(C.Road.X < 0 ? 1. : -1., 0.);
			Pick.Stand = C.Radius + 14;
			for (double D = C.Radius + 6; D <= C.Radius + 30 && !Pick.bLand; D += 1)
			{
				const double H = S47Relief::HillAbove(C.Road.X + Pick.Down.X * D, C.Road.Z + Pick.Down.Y * D);
				const double Past = S47Relief::HillAbove(C.Road.X + Pick.Down.X * (D + 3), C.Road.Z + Pick.Down.Y * (D + 3));
				if (H <= 3 && FMath::Abs(Past - H) / 3 < S47Relief::HillWalkSlope) { Pick.Stand = D; Pick.bLand = true; }
			}
			Pick.FaceDeg = FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(Pick.Down.X, -Pick.Down.Y)) + 360., 360.);
			Pick.bLit = Pick.FaceDeg >= 80 && Pick.FaceDeg <= 280;
			Pick.bNear = Pick.bLand && Pick.Stand - C.Radius * .6 <= 25;
			Pick.bXL02 = C.Mesh == int32(S47Fab1123::EMesh::CliffXL02);
			if (!Best || Better(Pick, *Best)) Best = Pick;
		}
		if (!Best) { Tell(false, TEXT("no FAB 23 Nov cliff stands at the range's foot (the pack not imported, s47.look.RangeOwned 0 or the land flat; -S47Fab1123Off)")); return; }
		const FPick Pick = *Best;
		const double Fx = Pick.Cliff.Road.X + Pick.Down.X * Pick.Stand, Fz = Pick.Cliff.Road.Z + Pick.Down.Y * Pick.Stand;
		const double Hour = FMath::Clamp(12 + (Pick.FaceDeg + 20 - 180) / 23, 9.25, 15.5);
		const FString Area = Fab23AreaOf(Fx, Fz);
		const FVector At = S47FarmWorld::RoadToArea(Area, FVector(Fx, 0, Fz));
		FStage S; S.From = Hour; S.To = Hour + .5; S.Area = Area; S.Where = [At] { return FVector2D(At.X, At.Z); };
		Go(S, [this, Pick, Hour, Fab23Steps, Fab23Report, Fab23Here, Fab23Sees]
		{
			const S47Fab1123::FCliff& Cliff = Pick.Cliff;
			const FVector Mid(Cliff.Road.X, Cliff.Road.Y + Cliff.Height * .45, Cliff.Road.Z);
			const auto Aim = [this, Mid, Fab23Here] { AimAt(Fab23Here(Mid)); };
			const TSharedRef<FString> Verdict = MakeShared<FString>();
			const double Half = Cliff.Radius * .6;   // (its face toward the camera, about: the cliffs stand long side on to the slope)
			const auto Seen = [Fab23Sees, Fab23Here, Verdict, Half]
			{
				TArray<FVector> Pieces;
				for (const S47Fab1123::FCliff& C : S47Fab1123::AllCliffs()) Pieces.Add(S47Three::ToUE(Fab23Here(FVector(C.Road.X, C.Road.Y + C.Height * .45, C.Road.Z))));
				*Verdict = Fab23Sees(TEXT("cliffs"), Pieces, 30.f, Half);
			};
			Aim();
			Fab23Steps(TEXT("fab23-cliffs"), Aim, 30.f, Seen, [this, Pick, Hour, Verdict, Fab23Report]
			{
				Fab23Report(TEXT("cliffs"), true);
				const int32 Minutes = FMath::RoundToInt(Hour * 60);
				Tell(true, FString::Printf(TEXT("FAB 23 Nov: a %.0f m layered cliff (XL %s) %.0f m off the highway at road %.0f %.0f, from %.0f m below it at %02d:%02d (its face %.0f deg%s): now and as before; %s"),
					Pick.Cliff.Height, Pick.Cliff.Mesh == int32(S47Fab1123::EMesh::CliffXL02) ? TEXT("02") : TEXT("14"), Pick.Off, Pick.Cliff.Road.X, Pick.Cliff.Road.Z, Pick.Stand,
					Minutes / 60, Minutes % 60, Pick.FaceDeg, Pick.bLand ? TEXT("") : TEXT(", no land to stand on near it"), **Verdict), 10);
			});
		});
	});
	// The playa: on its long axis half way out, at the end the sun is behind (on the solid mud, with 14 m of it ahead and the rest beyond),
	// looking down at the mud 14 m ahead.
	E.AddFreeform(Fab23, TEXT("Playa: dry cracked mud (FAB 23 Nov)"), TEXT("11:00 on the playa east of the Baca lease (land:playa), on its long axis with the sun behind, looking at the cracked mud 14 m ahead: now and as before"),
		[this, Fab23Steps, Fab23Report, Fab23Here, Fab23Stand, Fab23Sun]
	{
		const S47Fab1123::FPlaya P = S47Fab1123::Playa();
		const FVector2D Axis(FMath::Cos(FMath::DegreesToRadians(P.TurnDeg)), FMath::Sin(FMath::DegreesToRadians(P.TurnDeg)));
		const FVector At = S47FarmWorld::RoadToArea(TEXT("diner"), FVector(P.X + Axis.X * P.RadiusX * .5, 0, P.Z + Axis.Y * P.RadiusX * .5));
		FStage S; S.From = 11; S.To = 11.5; S.Area = TEXT("diner"); S.Where = [At] { return FVector2D(At.X, At.Z); };
		Go(S, [this, P, Axis, Fab23Steps, Fab23Report, Fab23Here, Fab23Stand, Fab23Sun]
		{
			const double End = FVector2D::DotProduct(Axis, Fab23Sun()) >= 0 ? 1. : -1.;
			const FVector2D Feet = FVector2D(P.X, P.Z) + Axis * (End * P.RadiusX * .5), Ground = Feet - Axis * (End * 14.);
			Fab23Stand(Feet.X, Feet.Y);
			const auto Aim = [this, Ground, Fab23Here] { AimAt(Fab23Here(FVector(Ground.X, S47RoadTerrain::SurfaceY(Ground.X, Ground.Y), Ground.Y))); };
			const TSharedRef<FString> Verdict = MakeShared<FString>();
			const auto Seen = [this, P, Feet, Ground, Verdict]
			{
				const double AtFeet = P.Reach(Feet.X, Feet.Y), AtGround = P.Reach(Ground.X, Ground.Y), Solid = P.Solid();
				const bool bOn = AtFeet <= Solid && AtGround <= Solid;
				double Rx = Feet.X, Rz = Feet.Y;
				if (M && M->Player && M->Web) S47OpenLand::RoadOf(M->Web->Area(), M->Player->Pos.X, M->Player->Pos.Z, Rx, Rz);
				const double Off = FVector2D::Distance(FVector2D(Rx, Rz), Feet);
				UE_LOG(LogS47WorldFixes, Display, TEXT("S47: FAB 23 Nov view playa %s: the camera at road %.1f %.1f (%.1f m from where it was put), %.2f of the way out (solid to %.2f), looking at road %.1f %.1f 14 m ahead, %.2f of the way out; the playa %.0f by %.0f m round road (%.0f, %.0f), turned %.0f deg"),
					bOn && Off < 2 ? TEXT("SEES IT") : TEXT("MISSES"), Rx, Rz, Off, AtFeet, Solid, Ground.X, Ground.Y, AtGround, P.RadiusX * 2, P.RadiusZ * 2, P.X, P.Z, P.TurnDeg);
				*Verdict = bOn && Off < 2 ? FString::Printf(TEXT("standing on the solid mud (%.2f of the way out), looking at it 14 m ahead"), AtFeet)
					: FString::Printf(TEXT("MISSES: the camera %.2f of the way out and the look %.2f (solid to %.2f), %.1f m from where it was put"), AtFeet, AtGround, Solid, Off);
			};
			After(.4, [this, Aim, Seen, Verdict, Fab23Steps, Fab23Report]
			{
				Aim();
				Fab23Steps(TEXT("fab23-playa"), Aim, 30.f, Seen, [this, Verdict, Fab23Report]
				{
					Fab23Report(TEXT("playa"), true);
					Tell(true, FString::Printf(TEXT("FAB 23 Nov: the playa's cracked mud by day, now and as before; %s"), **Verdict), 9);
				});
			});
		});
	});
	// The stock tank: the mud is the winch's (S47EconFollow, s47.econ.FollowWinch 1 for this line, given back after) and laid by the
	// player as FS47TruckCare lays it in a game. 19 m out from the tank with the sun 35 degrees round from behind, looking at the mud at
	// the tank's foot on this side (its patches lie 4 to 11 m from the tank's middle).
	E.AddFreeform(Fab23, TEXT("Stock tank mud by day (FAB 23 Nov)"), TEXT("11:00 by the water tank on the old grade, 19 m out with the sun behind, looking at the churned mud at its foot: now and as before (the winch's mud: s47.econ.FollowWinch 1 for this line)"),
		[this, Fab23Steps, Fab23Here, Fab23AreaOf, Fab23Stand, Fab23Sun, Fab23Sees]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Care) { Tell(false, TEXT("Freeform only")); return; }
		double Tx = 0, Tz = 0;
		if (!(F->Places && F->Places->Spot(TEXT("tank"), Tx, Tz)))
		{
			const FS47Places::FDef* Tank = FS47Places::Def(TEXT("tank"));
			if (!Tank) { Tell(false, TEXT("no tank place")); return; }
			Tx = Tank->X; Tz = Tank->Z;
		}
		const FString Area = Fab23AreaOf(Tx, Tz);
		const FVector At = S47FarmWorld::RoadToArea(Area, FVector(Tx + 13, 0, Tz + 13));
		FStage S; S.From = 11; S.To = 11.5; S.Area = Area; S.Where = [At] { return FVector2D(At.X, At.Z); };
		Go(S, [this, Tx, Tz, Fab23Steps, Fab23Here, Fab23Stand, Fab23Sun, Fab23Sees]
		{
			// (after Go: its ClearRunning gives the switch back)
			Fab23Winch(true);
			const FVector2D Out = Fab23Sun().GetRotated(35.f);
			const FVector2D Feet = FVector2D(Tx, Tz) + Out * 19, Foot = FVector2D(Tx, Tz) + Out * 5.5;
			Fab23Stand(Feet.X, Feet.Y);
			if (FS47FreeformSession* G = Session(); G && G->Care) G->Care->DevLayGround();
			const auto Aim = [this, Foot, Fab23Here] { AimAt(Fab23Here(FVector(Foot.X, S47RoadTerrain::SurfaceY(Foot.X, Foot.Y), Foot.Y))); };
			const TSharedRef<FString> Verdict = MakeShared<FString>();
			const auto Seen = [Fab23Sees, Verdict]
			{
				TArray<FVector> Pieces;
				S47Fab1123::Pieces(S47Fab1123::EPieces::Mud, Pieces);
				*Verdict = Fab23Sees(TEXT("tank mud"), Pieces, 35.f, 0);
			};
			After(.4, [this, Aim, Seen, Verdict, Fab23Steps]
			{
				// (laid again from where the feet came down, in case the first was laid before the stand)
				if (FS47FreeformSession* G = Session(); G && G->Care) G->Care->DevLayGround();
				Aim();
				Fab23Steps(TEXT("fab23-tankmud"), Aim, 35.f, Seen, [this, Verdict]
				{
					TArray<FString> Lines;
					S47Fab1123::Report(Lines);
					for (const FString& Line : Lines) UE_LOG(LogS47WorldFixes, Display, TEXT("S47: FAB 23 Nov tank mud: %s"), *Line);
					if (Fab23Winch(false))
					{
						if (FS47FreeformSession* G = Session(); G && G->Care) G->Care->DevLayGround();
					}
					Tell(true, FString::Printf(TEXT("FAB 23 Nov: the mud round the stock tank by day, now and as before (the same patches as the mud the truck sinks in); %s"), **Verdict), 9);
				});
			});
		});
	});
	// The gravel lot: the one nearest the feed store's frontage (FS47EventPlaces: road -8, 2202), as S47Lived and the town's remodel laid
	// it; 12 m out toward the highway from its middle, a little to the north (the sun of 11:00 behind on the left), looking at it.
	E.AddFreeform(Fab23, TEXT("Caliche gravel lot: the feed store (FAB 23 Nov)"), TEXT("11:00 on the highway in Caliche, 12 m from the feed store's gravel lot, looking at it: now and as before"),
		[this, Fab23Steps, Fab23Report, Fab23Here, Fab23Road, Fab23Stand, Fab23Sees]
	{
		const FVector At = S47FarmWorld::RoadToArea(TEXT("diner"), FVector(1.5, 0, 2200));
		FStage S; S.From = 11; S.To = 11.5; S.Area = TEXT("diner"); S.Where = [At] { return FVector2D(At.X, At.Z); };
		Go(S, [this, Fab23Steps, Fab23Report, Fab23Here, Fab23Road, Fab23Stand, Fab23Sees]
		{
			TArray<FVector> Lots;
			S47Fab1123::Pieces(S47Fab1123::EPieces::Lots, Lots);
			FVector Lot(-10.5, S47RoadTerrain::SurfaceY(-10.5, 2202), 2202);
			double Best = 1e30;
			for (const FVector& World : Lots)
			{
				const FVector R = Fab23Road(World);
				const double D = FVector2D::Distance(FVector2D(R.X, R.Z), FVector2D(-8, 2202));
				if (D < Best) { Best = D; Lot = R; }
			}
			const FVector2D Out = FVector2D(Lot.X < 0 ? 1. : -1., -.18).GetSafeNormal();
			const FVector2D Feet = FVector2D(Lot.X, Lot.Z) + Out * 12;
			Fab23Stand(Feet.X, Feet.Y);
			const auto Aim = [this, Lot, Fab23Here] { AimAt(Fab23Here(Lot)); };
			const TSharedRef<FString> Verdict = MakeShared<FString>();
			const auto Seen = [Fab23Sees, Lots, Verdict] { *Verdict = Fab23Sees(TEXT("gravel lot"), Lots, 35.f, 0); };
			After(.4, [this, Aim, Seen, Verdict, Fab23Steps, Fab23Report]
			{
				Aim();
				Fab23Steps(TEXT("fab23-gravellot"), Aim, 35.f, Seen, [this, Verdict, Fab23Report]
				{
					Fab23Report(TEXT("gravel lot"), false);
					Tell(true, FString::Printf(TEXT("FAB 23 Nov: a Caliche gravel lot on the gravel road scan, under its old ragged outline; now and as before; %s"), **Verdict), 9);
				});
			});
		});
	});
	// The signs, where S47Props stood them (their catalogue rows face +Y): 10 m in front of the sign's face, looking at it. Without the
	// sign (no pack): the same 10 m from where it would stand, as the placement has it (Config/Props).
	struct FFab23Sign { const TCHAR* Line; const TCHAR* Id; const TCHAR* Label; const TCHAR* What; const TCHAR* Area; double X, Up, Z, FaceX, FaceZ; const TCHAR* Told; };
	static const FFab23Sign Signs23[] = {
		{ TEXT("fab23-keepout"), TEXT("fab1123KeepOut"), TEXT("SARO walk gate: KEEP OUT (FAB 23 Nov)"), TEXT("11:00 in SARO's yard, 10 m in front of the sign on the fence beside the walk gate to the array, looking at it: now and as before"),
			TEXT("saro"), 1.0, 1.33, -19.945, .109, .994, TEXT("DANGER / KEEP OUT on the fence beside SARO's walk gate, now and as before (no sign)") },
		{ TEXT("fab23-highvoltage"), TEXT("fab1123HighVoltage"), TEXT("Substation fence: HIGH VOLTAGE (FAB 23 Nov)"), TEXT("11:00 outside the Caliche Junction substation, 10 m in front of the sign on its front fence, looking at it: now and as before"),
			TEXT("road"), 7895.7, .18, 528.96, -.292, -.956, TEXT("CAUTION HIGH VOLTAGE on the substation's front fence, now and as before (no sign)") },
	};
	for (const FFab23Sign& Sign : Signs23)
	{
		E.AddFreeform(Fab23, Sign.Label, Sign.What, [this, Sign, Fab23Steps, Fab23Report, Fab23Sees]
		{
			FStage S; S.From = 11; S.To = 11.5; S.Area = Sign.Area;
			const FVector2D First(Sign.X + Sign.FaceX * 10, Sign.Z + Sign.FaceZ * 10);
			S.Where = [First] { return FVector2D(First.X, First.Y); };
			Go(S, [this, Sign, Fab23Steps, Fab23Report, Fab23Sees]
			{
				// the sign as it stands (its middle; its face +Y), or the placement's numbers over the floor here
				FVector Middle(Sign.X, (M && M->Player ? M->Player->FloorY : 0) + Sign.Up, Sign.Z);
				FVector2D Face(Sign.FaceX, Sign.FaceZ);
				const UStaticMeshComponent* Plate = AS47Props::PlacedMesh(Sign.Id);
				const bool bStands = Plate && M && M->Web && Plate->GetWorld() == M->Web->GetWorld();
				if (bStands)
				{
					Middle = S47Three::ToThree(Plate->Bounds.Origin);
					// its +Y as it stands (Unreal's x, y are three's x, z), where it agrees with the placement's (d188's pictures showed that face)
					const FVector Front = Plate->GetComponentTransform().GetUnitAxis(EAxis::Y);
					const FVector2D Turned = FVector2D(Front.X, Front.Y).GetSafeNormal();
					if (FVector2D::DotProduct(Turned, Face) > .5) Face = Turned;
				}
				if (M && M->Player) M->Player->Place(Middle.X + Face.X * 10, Middle.Z + Face.Y * 10, M->Player->Yaw);
				const auto Aim = [this, Middle] { AimAt(Middle); };
				const TSharedRef<FString> Verdict = MakeShared<FString>();
				const auto Seen = [Fab23Sees, Sign, Middle, bStands, Verdict]
				{
					TArray<FVector> Pieces;
					if (bStands) Pieces.Add(S47Three::ToUE(Middle));
					*Verdict = Fab23Sees(Sign.Line + 6, Pieces, 12.f, 0);
				};
				After(.4, [this, Sign, Aim, Seen, Verdict, Fab23Steps, Fab23Report]
				{
					Aim();
					Fab23Steps(Sign.Line, Aim, 12.f, Seen, [this, Sign, Verdict, Fab23Report]
					{
						Fab23Report(Sign.Line + 6, false);
						Tell(true, FString::Printf(TEXT("FAB 23 Nov: %s; %s"), Sign.Told, **Verdict), 9);
					});
				});
			});
		});
	}
	// The cacti round outcrop 5 (S47RouteNature's Clusters: road -52, 900, on the middle highway), which stand on its side toward the
	// road: 14 m from their middle toward the road, looking at them.
	E.AddFreeform(Fab23, TEXT("Cacti round outcrop 5 (FAB 23 Nov)"), TEXT("11:00 between the road and the outcrop on the middle highway, 14 m from its cacti, looking at them: now and as before"),
		[this, Fab23Steps, Fab23Report, Fab23Here, Fab23Road, Fab23Stand, Fab23Sees]
	{
		if (!FS47RouteNature::Live()) { Tell(false, TEXT("no route nature (the private kit is not in this build)")); return; }
		const double Ox = -52, Oz = 900;
		const double Side = Ox < 0 ? -1. : 1.;
		const FVector At = S47FarmWorld::RoadToArea(TEXT("diner"), FVector(Ox - Side * 24, 0, Oz));
		FStage S; S.From = 11; S.To = 11.5; S.Area = TEXT("diner"); S.Where = [At] { return FVector2D(At.X, At.Z); };
		Go(S, [this, Ox, Oz, Side, Fab23Steps, Fab23Report, Fab23Here, Fab23Road, Fab23Stand, Fab23Sees]
		{
			TArray<FVector> All, Near;
			S47Fab1123::Pieces(S47Fab1123::EPieces::Cacti, All);
			FVector Sum = FVector::ZeroVector;
			for (const FVector& World : All)
			{
				const FVector R = Fab23Road(World);
				if (FVector2D::Distance(FVector2D(R.X, R.Z), FVector2D(Ox, Oz)) <= 20) { Sum += R; Near.Add(World); }
			}
			const FVector Middle = Near.IsEmpty() ? FVector(Ox - Side * 8, S47RoadTerrain::SurfaceY(Ox - Side * 8, Oz) + .8, Oz) : Sum / double(Near.Num());
			Fab23Stand(Middle.X - Side * 14, Middle.Z);
			const auto Aim = [this, Middle, Fab23Here] { AimAt(Fab23Here(Middle)); };
			const TSharedRef<FString> Verdict = MakeShared<FString>();
			const auto Seen = [Fab23Sees, All, Verdict] { *Verdict = Fab23Sees(TEXT("cacti"), All, 25.f, 0); };
			After(.4, [this, Aim, Seen, Verdict, Near, Fab23Steps, Fab23Report]
			{
				Aim();
				const int32 Round = Near.Num();
				Fab23Steps(TEXT("fab23-cacti"), Aim, 25.f, Seen, [this, Verdict, Round, Fab23Report]
				{
					Fab23Report(TEXT("cacti"), false);
					Tell(true, FString::Printf(TEXT("FAB 23 Nov: %s round outcrop 5 (%d of them), now and as before; %s"),
						S47Fab1123::Saguaro() ? TEXT("cactus medium 11 and the branch cactus (a saguaro: s47.look.Fab1123Saguaro 1)") : TEXT("cactus medium 11, no saguaro"), Round, **Verdict), 9);
				});
			});
		});
	});
	E.AddFreeform(Fab23, TEXT("FAB 23 Nov: what is in this build"), TEXT("which of the meshes and materials are here, and what wears them now (the list in LogS47WorldFixes)"), [this, Fab23Report]
	{
		TArray<FString> Lines;
		S47Fab1123::Report(Lines);
		Fab23Report(TEXT("report"), true);
		Tell(true, Lines.IsEmpty() ? FString(TEXT("FAB 23 Nov")) : Lines[0], 10);
	});
	// ---- FAB 23 Nov B (M6): Tom's Megascans of 23 November, list B (S47Fab1123B.h): the office kit and the dressing where each stands,
	// now and as before (S47Fab1123B::DevBefore, as s47.look.Fab1123B 0, given back after), and the gas station's pump: the FAB pump
	// (S47Fab1123B::DevPump, whatever s47.look.Fab1123Pump says) and Tom's Tripo pump. -S47DevSweep=dir "-S47DevSweepGroup=FAB 23 Nov B (M6)"
	// takes them all in turn, fab23b-<line>-<now|before>-<wide|close>.png. Nothing here is saved. Places in three-space metres from the
	// buildings' contracts (Config/TownRemodel: three = root + (bx, bz, -by); the sheriff's root 7984, 7.19, 2106, the Feed & Seed's
	// 7985, 11.33, 2202).
	static const TCHAR* const Fab23B = TEXT("FAB 23 Nov B (M6)");
	const auto Fab23BReport = [](const FString& What)
	{
		TArray<FString> Report;
		S47Fab1123B::Report(Report);
		for (const FString& Line : Report) UE_LOG(LogS47WorldFixes, Display, TEXT("S47: FAB 23 Nov B %s: %s"), *What, *Line);
	};
	const auto Fab23BSteps = [Steps, Zoom](const FString& N, TFunction<void()> Aim, float CloseDeg, TFunction<void()> Done)
	{
		Steps({
			{ N + TEXT("-now-wide"), Aim },
			{ N + TEXT("-now-close"), [Zoom, Aim, CloseDeg] { Zoom(CloseDeg); Aim(); } },
			{ N + TEXT("-before-close"), [] { S47Fab1123B::DevBefore(true); } },
			{ N + TEXT("-before-wide"), [Zoom] { Zoom(-1.f); } },
			{ FString(), [] { S47Fab1123B::DevBefore(false); } },
		}, Done);
	};
	// One line: stand at the feet (three x, z) in its area at its hour, look at the spot (three x, z; its height against the eye), the
	// pictures now and before. The spots are the placements' own (Config/Props/fab1123b_*.json).
	struct FB { const TCHAR* Name; const TCHAR* Label; const TCHAR* What; const TCHAR* Area; double Hour, FeetX, FeetZ, LookX, LookUp, LookZ; float Close; const TCHAR* Told; };
	static const FB Lines23B[] = {
		{ TEXT("fab23b-dispatch"), TEXT("Sheriff's dispatch: chair, fan, cable (FAB 23 Nov B)"), TEXT("11:00 in the sheriff's dispatch room, looking at the spare chair by the north wall, the fan on the credenza and the cable by the radio rack: now and as before"),
			TEXT("diner"), 11, 7981.6, 2110.3, 7977.5, -1.0, 2111.5, 40.f, TEXT("the sheriff's dispatch: a spare chair, the fan on the credenza, a radio cable by the rack") },
		{ TEXT("fab23b-lobby"), TEXT("Sheriff's lobby: lamp, files, map roll, calendar (FAB 23 Nov B)"), TEXT("11:00 in the sheriff's lobby, looking at the clerk desk and the file cabinets behind it: now and as before"),
			TEXT("diner"), 11, 7982.4, 2101.6, 7978.9, -.7, 2100.0, 30.f, TEXT("the sheriff's lobby: a jointed lamp and files on the clerk desk, a map roll and a calendar block on the cabinets") },
		{ TEXT("fab23b-corridor"), TEXT("Sheriff's corridor: pinboard (FAB 23 Nov B)"), TEXT("11:00 in the sheriff's corridor, looking at the felt pinboard on its north wall: now and as before"),
			TEXT("diner"), 11, 7972.0, 2106.6, 7970.45, -.2, 2104.7, 30.f, TEXT("the sheriff's corridor: a felt pinboard between the store shelf and the records door") },
		{ TEXT("fab23b-radiator"), TEXT("Sheriff's corridor: radiator (FAB 23 Nov B)"), TEXT("11:00 in the sheriff's corridor, looking east at the radiator under the street window: now and as before"),
			TEXT("diner"), 11, 7980.6, 2106.2, 7983.58, -1.2, 2106.55, 30.f, TEXT("the sheriff's corridor: a cast-iron radiator under the street window") },
		{ TEXT("fab23b-sheriff-front"), TEXT("Sheriff's front: trash can, call box (FAB 23 Nov B)"), TEXT("11:00 on the street in front of the sheriff's, looking at the stoop and the fire alarm call box: now and as before"),
			TEXT("diner"), 11, 7994.5, 2104.0, 7988.0, -1.0, 2099.5, 35.f, TEXT("the sheriff's front: a trash can on the stoop, a fire alarm call box on the sidewalk") },
		{ TEXT("fab23b-sheriff-yard"), TEXT("Sheriff's back yard: tarp (FAB 23 Nov B)"), TEXT("16:00 in the sheriff's back yard, looking at the tarp on the ground: now and as before"),
			TEXT("diner"), 16, 7966.0, 2109.0, 7966.0, -1.6, 2113.2, 40.f, TEXT("the sheriff's back yard: a wrinkled tarp spread on the ground") },
		{ TEXT("fab23b-feed-office"), TEXT("Feed & Seed office: radiator, chair (FAB 23 Nov B)"), TEXT("11:00 in the Feed & Seed's office, looking at the radiator under the north window and the chair by the street wall: now and as before"),
			TEXT("diner"), 11, 7982.0, 2202.0, 7983.0, -.9, 2198.8, 40.f, TEXT("the Feed & Seed's office: a radiator under the window, a visitor's chair") },
		{ TEXT("fab23b-feed-packing"), TEXT("Feed & Seed packing table: toolbox, tools, spool (FAB 23 Nov B)"), TEXT("11:00 in the Feed & Seed's packing room, looking at the packing table: now and as before"),
			TEXT("diner"), 11, 7977.0, 2200.6, 7977.0, -.7, 2198.65, 35.f, TEXT("the Feed & Seed's packing table: a toolbox, hand tools laid out, a spool of wire") },
		// (the cement's spot since 23 November: against the store's east wall by the drums, under its lamp, s47.look.Fab1123BCementLit 1;
		// seen from the aisle between the store's two islands, bx -12.9, by -7.0)
		{ TEXT("fab23b-feed-store"), TEXT("Feed & Seed store and bay: cement, cable (FAB 23 Nov B)"), TEXT("11:00 in the Feed & Seed's store, looking at the cement sacks against the east wall by the drums: now and as before"),
			TEXT("diner"), 11, 7972.1, 2209.0, 7974.55, -1.2, 2209.29, 35.f, TEXT("the Feed & Seed's store: cement sacks against the east wall by the drums, under the store's lamp (s47.look.Fab1123BCementLit 0: the dark corner of 0.9.189; the power cable is on the bay's pallets)") },
		{ TEXT("fab23b-feed-front"), TEXT("Feed & Seed front: mailbox, newspaper, can (FAB 23 Nov B)"), TEXT("11:00 on the street in front of the Feed & Seed, looking at the collection mailbox and the veranda: now and as before"),
			TEXT("diner"), 11, 7992.0, 2204.0, 7987.5, -.8, 2202.0, 35.f, TEXT("the Feed & Seed's front: a blue collection mailbox, a newspaper and a can on the veranda") },
		{ TEXT("fab23b-feed-back"), TEXT("Feed & Seed back wall: electrical box (FAB 23 Nov B)"), TEXT("16:00 behind the Feed & Seed, looking at the electrical box on the store's back wall: now and as before"),
			TEXT("diner"), 16, 7961.5, 2207.0, 7965.0, -.3, 2208.5, 30.f, TEXT("the Feed & Seed's back wall: an electrical box north of the back door") },
		{ TEXT("fab23b-substation"), TEXT("Substation yard: electrical cabinet (FAB 23 Nov B)"), TEXT("11:00 outside the Caliche Junction substation, looking through the fence at the cabinet in its front-right corner: now and as before"),
			TEXT("road"), 11, 7896.0, 523.4, 7897.97, -.6, 530.04, 30.f, TEXT("the substation: an old electrical cabinet inside the fence beside the HIGH VOLTAGE sign") },
		{ TEXT("fab23b-gasback"), TEXT("Gas station's back: rusty wheel (FAB 23 Nov B)"), TEXT("16:00 behind the gas station, looking at the wheel on the ground: now and as before"),
			TEXT("diner"), 16, 7968.5, 2075.5, 7970.8, -1.5, 2073.8, 35.f, TEXT("behind the gas station: a rusty wheel lying past the cone") },
		{ TEXT("fab23b-saro"), TEXT("SARO corridor: pinboard (FAB 23 Nov B)"), TEXT("11:00 in SARO's corridor, looking at its north wall where 0.9.189 hung the felt pinboard (not hung by default since 23 November): now and as before"),
			TEXT("saro"), 11, .45, 6.2, .45, -.2, 4.84, 30.f, TEXT("SARO's corridor: no pinboard (s47.look.Fab1123BSaroOff 1: the corridor's paint stood in front of its felt; 0 hangs it as in 0.9.189)") },
	};
	for (const FB& Line23B : Lines23B)
	{
		E.AddFreeform(Fab23B, Line23B.Label, Line23B.What, [this, Line23B, Fab23BSteps, Fab23BReport]
		{
			FStage S; S.From = Line23B.Hour; S.To = Line23B.Hour + .5; S.Area = Line23B.Area;
			const FVector2D Feet(Line23B.FeetX, Line23B.FeetZ);
			S.Where = [Feet] { return Feet; };
			Go(S, [this, Line23B, Fab23BSteps, Fab23BReport]
			{
				// (the look's height against the eye over the floor the player stands on)
				const auto Aim = [this, Line23B] { if (M && M->Player) AimAt(FVector(Line23B.LookX, M->Player->FloorY + M->Player->Eye + Line23B.LookUp, Line23B.LookZ)); };
				Aim();
				Fab23BSteps(Line23B.Name, Aim, Line23B.Close, [this, Line23B, Fab23BReport]
				{
					Fab23BReport(Line23B.Name);
					Tell(true, FString::Printf(TEXT("FAB 23 Nov B: %s, now and as before (s47.look.Fab1123B 0)"), Line23B.Told), 9);
				});
			});
		});
	}
	// The pump: the FAB pump (as with s47.look.Fab1123Pump 1) wide and close, then Tom's Tripo pump (the default) close and wide.
	E.AddFreeform(Fab23B, TEXT("Gas station pump: FAB and Tom's Tripo pump (FAB 23 Nov B)"), TEXT("11:00 at the gas station's REGULAR pump, from its meters' side: the FAB pump (s47.look.Fab1123Pump 1), then Tom's Tripo pump (0, the default)"), [this, Steps, Zoom, Fab23BReport]
	{
		FVector Top;
		if (!S47Fab1123B::PumpPoint(Top)) { Tell(false, TEXT("no Tripo pump found yet (the Freeform's parts are built at its start; the private pump not in this build)")); return; }
		FStage S; S.From = 11; S.To = 11.5; S.Area = TEXT("diner");
		const FVector2D Feet(Top.X + 3.2, Top.Z + 1.2);
		S.Where = [Feet] { return Feet; };
		Go(S, [this, Top, Steps, Zoom, Fab23BReport]
		{
			const auto Aim = [this, Top] { AimAt(FVector(Top.X, Top.Y - .5, Top.Z)); };
			Aim();
			Steps({
				{ TEXT("fab23b-pump-fab-wide"), [Aim] { S47Fab1123B::DevPump(true); Aim(); } },
				{ TEXT("fab23b-pump-fab-close"), [Zoom, Aim] { Zoom(30.f); Aim(); } },
				{ TEXT("fab23b-pump-tripo-close"), [] { S47Fab1123B::DevPump(false); } },
				{ TEXT("fab23b-pump-tripo-wide"), [Zoom] { Zoom(-1.f); } },
				{ FString(), [] { S47Fab1123B::DevPump(false); } },
			}, [this, Fab23BReport]
			{
				Fab23BReport(TEXT("pump"));
				Tell(true, TEXT("FAB 23 Nov B: the gas station's pump, the FAB pump and then Tom's Tripo pump (s47.look.Fab1123Pump is 0 by default)"), 9);
			});
		});
	});
	E.AddFreeform(Fab23B, TEXT("FAB 23 Nov B: what is in this build"), TEXT("which of list B's meshes are here, which placements stand, and the pump (the list in LogS47WorldFixes)"), [this, Fab23BReport]
	{
		TArray<FString> Report;
		S47Fab1123B::Report(Report);
		Fab23BReport(TEXT("report"));
		Tell(true, Report.IsEmpty() ? FString(TEXT("FAB 23 Nov B")) : Report[0], 10);
	});
}
