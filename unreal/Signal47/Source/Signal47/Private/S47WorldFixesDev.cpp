#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47EconFollow.h"
#include "S47Fab1123.h"
#include "S47Fab1123B.h"
#include "S47FarmWorld.h"
#include "S47FreeformTerrain.h"
#include "S47Main.h"
#include "S47Places.h"
#include "S47RoadTerrain.h"
#include "S47RouteNature.h"
#include "S47Sky.h"
#include "S47TerrainOwned.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WorldLife.h"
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
		if (FS47RouteNature* R = FS47RouteNature::Live()) { R->DevBefore(false); R->DevRayTracing(true); }
		S47TerrainOwned::DevBefore(false);
		S47Fab1123::DevBefore(false);
		S47Fab1123B::DevBefore(false);
		S47Fab1123B::DevPump(false);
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
	// takes them all in turn, fab23-<line>-<now|before>.png. Nothing here is saved.
	static const TCHAR* const Fab23 = TEXT("FAB 23 Nov (M6)");
	const auto Fab23Report = [this](const FString& What, bool bTerrain)
	{
		TArray<FString> Lines;
		S47Fab1123::Report(Lines);
		if (bTerrain && M && M->Web) S47FreeformTerrain::Report(M->Web.Get(), Lines);
		for (const FString& Line : Lines) UE_LOG(LogS47WorldFixes, Display, TEXT("S47: FAB 23 Nov %s: %s"), *What, *Line);
	};
	// A view: stand, look, and the pictures now (wide, then close with a narrower view) and before (close, then wide).
	const auto Fab23Steps = [Steps, Zoom](const FString& N, TFunction<void()> Aim, float CloseDeg, TFunction<void()> Done)
	{
		Steps({
			{ N + TEXT("-now-wide"), Aim },
			{ N + TEXT("-now-close"), [Zoom, Aim, CloseDeg] { Zoom(CloseDeg); Aim(); } },
			{ N + TEXT("-before-close"), [] { S47Fab1123::DevBefore(true); } },
			{ N + TEXT("-before-wide"), [Zoom] { Zoom(-1.f); } },
			{ FString(), [] { S47Fab1123::DevBefore(false); } },
		}, Done);
	};
	E.AddFreeform(Fab23, TEXT("Cliffs at the range's foot (FAB 23 Nov)"), TEXT("17:30 on the highway, looking at the FAB 23 Nov cliff nearest the farm: wide, close, then as before (s47.look.Fab1123 0)"), [this, Fab23Steps, Fab23Report]
	{
		S47Fab1123::FCliff Cliff;
		if (!S47Fab1123::NearestCliff(150, 210, Cliff))
		{
			Tell(false, TEXT("no FAB 23 Nov cliff stands at the range's foot (the pack not imported, s47.look.RangeOwned 0 or the land flat; -S47Fab1123Off)"));
			return;
		}
		const FString Area = TEXT("diner");
		const FVector At = S47FarmWorld::RoadToArea(Area, FVector(Cliff.Road.X < 0 ? -3. : 3., 0, FMath::Clamp(Cliff.Road.Z, -1500., 3000.)));
		const FVector Look = S47FarmWorld::RoadToArea(Area, FVector(Cliff.Road.X, Cliff.Road.Y + Cliff.Height * .45, Cliff.Road.Z));
		FStage S; S.From = 17.5; S.To = 18; S.Area = Area; S.Where = [At] { return FVector2D(At.X, At.Z); };
		Go(S, [this, Look, Cliff, Fab23Steps, Fab23Report]
		{
			const auto Aim = [this, Look] { AimAt(Look); };
			Aim();
			Fab23Steps(TEXT("fab23-cliffs"), Aim, 10.f, [this, Cliff, Fab23Report]
			{
				Fab23Report(TEXT("cliffs"), true);
				Tell(true, FString::Printf(TEXT("FAB 23 Nov: a %.0f m layered cliff on the range's foot, %.0f m off the highway at road z %.0f: now and as before"), Cliff.Height, FMath::Abs(Cliff.Road.X), Cliff.Road.Z), 9);
			});
		});
	});
	E.AddFreeform(Fab23, TEXT("Playa: dry cracked mud (FAB 23 Nov)"), TEXT("11:00 at the playa east of the Baca lease (land:playa), looking across it: now and as before"), [this, Fab23Steps, Fab23Report]
	{
		const S47Fab1123::FPlaya P = S47Fab1123::Playa();
		const FString Area = TEXT("road");
		const FVector At = S47FarmWorld::RoadToArea(Area, FVector(P.X - P.RadiusX - 14, 0, P.Z - 10));
		const FVector Across = S47FarmWorld::RoadToArea(Area, FVector(P.X + P.RadiusX * .4, 0, P.Z));
		FStage S; S.From = 11; S.To = 11.5; S.Area = Area; S.Where = [At] { return FVector2D(At.X, At.Z); };
		Go(S, [this, Across, Fab23Steps, Fab23Report]
		{
			// a little down onto the land, across the playa
			const auto Aim = [this, Across] { if (M && M->Player) AimAt(FVector(Across.X, M->Player->FloorY + M->Player->Eye - 5, Across.Z)); };
			Aim();
			Fab23Steps(TEXT("fab23-playa"), Aim, 20.f, [this, Fab23Report]
			{
				Fab23Report(TEXT("playa"), true);
				Tell(true, TEXT("FAB 23 Nov: the playa's cracked mud by day, now and as before"), 9);
			});
		});
	});
	E.AddFreeform(Fab23, TEXT("Stock tank mud at dusk (FAB 23 Nov)"), TEXT("18:30 by the water tank on the old grade, looking at the churned mud round it: now and as before (the mud is the winch's, s47.econ.FollowWinch)"), [this, Fab23Steps, Fab23Report]
	{
		const FS47Places::FDef* Tank = FS47Places::Def(TEXT("tank"));
		if (!Tank) { Tell(false, TEXT("no tank place")); return; }
		if (!S47EconFollow::Winch()) { Tell(false, TEXT("s47.econ.FollowWinch is 0: no mud at the tank, nothing to show")); return; }
		const FString Area = TEXT("diner");
		const FVector Water = S47FarmWorld::RoadToArea(Area, FVector(Tank->X, 0, Tank->Z));
		const FVector At = S47FarmWorld::RoadToArea(Area, FVector(Tank->X + 15, 0, Tank->Z - 7));
		FStage S; S.From = 18.5; S.To = 19; S.Area = Area; S.Where = [At] { return FVector2D(At.X, At.Z); };
		Go(S, [this, Water, Fab23Steps, Fab23Report]
		{
			const auto Aim = [this, Water] { if (M && M->Player) AimAt(FVector(Water.X, M->Player->FloorY + .2, Water.Z)); };
			Aim();
			Fab23Steps(TEXT("fab23-tankmud"), Aim, 25.f, [this, Fab23Report]
			{
				Fab23Report(TEXT("tank mud"), false);
				Tell(true, TEXT("FAB 23 Nov: the mud round the stock tank at dusk, now and as before (the same patches as the mud the truck sinks in)"), 9);
			});
		});
	});
	E.AddFreeform(Fab23, TEXT("Caliche gravel lot: the feed store (FAB 23 Nov)"), TEXT("11:00 on the highway's shoulder in Caliche, looking at the feed store's gravel lot: now and as before"), [this, Fab23Steps, Fab23Report]
	{
		const FString Area = TEXT("diner");
		const FVector At = S47FarmWorld::RoadToArea(Area, FVector(-3.5, 0, 2192));
		const FVector Lot = S47FarmWorld::RoadToArea(Area, FVector(-10, 0, 2202));
		FStage S; S.From = 11; S.To = 11.5; S.Area = Area; S.Where = [At] { return FVector2D(At.X, At.Z); };
		Go(S, [this, Lot, Fab23Steps, Fab23Report]
		{
			const auto Aim = [this, Lot] { if (M && M->Player) AimAt(FVector(Lot.X, M->Player->FloorY, Lot.Z)); };
			Aim();
			Fab23Steps(TEXT("fab23-gravellot"), Aim, 30.f, [this, Fab23Report]
			{
				Fab23Report(TEXT("gravel lot"), false);
				Tell(true, TEXT("FAB 23 Nov: a Caliche gravel lot on the gravel road scan, under its old ragged outline; now and as before"), 9);
			});
		});
	});
	E.AddFreeform(Fab23, TEXT("SARO walk gate: KEEP OUT (FAB 23 Nov)"), TEXT("11:00 in SARO's yard, looking at the sign on the fence beside the walk gate to the array: now and as before"), [this, Fab23Steps, Fab23Report]
	{
		FStage S; S.From = 11; S.To = 11.5; S.Area = TEXT("saro"); S.Where = [] { return FVector2D(1.6, -14.5); };
		Go(S, [this, Fab23Steps, Fab23Report]
		{
			const auto Aim = [this] { if (M && M->Player) AimAt(FVector(1.0, M->Player->FloorY + 1.33, -19.95)); };
			Aim();
			Fab23Steps(TEXT("fab23-keepout"), Aim, 18.f, [this, Fab23Report]
			{
				Fab23Report(TEXT("KEEP OUT"), false);
				Tell(true, TEXT("FAB 23 Nov: DANGER / KEEP OUT on the fence beside SARO's walk gate, now and as before (no sign)"), 9);
			});
		});
	});
	E.AddFreeform(Fab23, TEXT("Substation fence: HIGH VOLTAGE (FAB 23 Nov)"), TEXT("11:00 outside the Caliche Junction substation, looking at the sign on its front fence: now and as before"), [this, Fab23Steps, Fab23Report]
	{
		FStage S; S.From = 11; S.To = 11.5; S.Area = TEXT("road"); S.Where = [] { return FVector2D(7894, 523.4); };
		Go(S, [this, Fab23Steps, Fab23Report]
		{
			const auto Aim = [this] { AimAt(FVector(7895.7, .26, 528.96)); };
			Aim();
			Fab23Steps(TEXT("fab23-highvoltage"), Aim, 18.f, [this, Fab23Report]
			{
				Fab23Report(TEXT("HIGH VOLTAGE"), false);
				Tell(true, TEXT("FAB 23 Nov: CAUTION HIGH VOLTAGE on the substation's front fence, now and as before (no sign)"), 9);
			});
		});
	});
	E.AddFreeform(Fab23, TEXT("Cacti round outcrop 5 (FAB 23 Nov)"), TEXT("16:30 on the road's edge by the outcrop on the middle highway, looking at the ground round it: now and as before"), [this, Fab23Steps, Fab23Report]
	{
		FS47RouteNature* R = FS47RouteNature::Live();
		if (!R) { Tell(false, TEXT("no route nature (the private kit is not in this build)")); return; }
		FVector RoadAt = FVector::ZeroVector; double Side = 0; bool bFound = false;
		for (const FS47RouteNature::FRock& K : R->Rocks()) if (K.Cluster == 4 && !bFound) { RoadAt = K.Road; Side = K.Side; bFound = true; }
		if (!bFound) { Tell(false, TEXT("no rock in outcrop 5 (the clearances took it)")); return; }
		const FString Area = TEXT("diner");
		const FVector At = S47FarmWorld::RoadToArea(Area, FVector(Side * 3.5, 0, RoadAt.Z - 22));
		const FVector Rock = S47FarmWorld::RoadToArea(Area, FVector(RoadAt.X, 0, RoadAt.Z));
		FStage S; S.From = 16.5; S.To = 17; S.Area = Area; S.Where = [At] { return FVector2D(At.X, At.Z); };
		Go(S, [this, Rock, Fab23Steps, Fab23Report]
		{
			const auto Aim = [this, Rock] { if (M && M->Player) AimAt(FVector(Rock.X, M->Player->FloorY + .6, Rock.Z)); };
			Aim();
			Fab23Steps(TEXT("fab23-cacti"), Aim, 22.f, [this, Fab23Report]
			{
				Fab23Report(TEXT("cacti"), false);
				Tell(true, TEXT("FAB 23 Nov: cactus medium 11 and the branch cactus round outcrop 5, now and as before"), 9);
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
			TEXT("diner"), 11, 7981.6, 2110.3, 7977.75, -.9, 2109.05, 40.f, TEXT("the sheriff's dispatch: a spare chair, the fan on the credenza, a radio cable by the rack") },
		{ TEXT("fab23b-lobby"), TEXT("Sheriff's lobby: lamp, files, map roll, calendar (FAB 23 Nov B)"), TEXT("11:00 in the sheriff's lobby, looking at the clerk desk and the file cabinets behind it: now and as before"),
			TEXT("diner"), 11, 7982.4, 2101.6, 7978.9, -.7, 2100.0, 30.f, TEXT("the sheriff's lobby: a jointed lamp and files on the clerk desk, a map roll and a calendar block on the cabinets") },
		{ TEXT("fab23b-corridor"), TEXT("Sheriff's corridor: pinboard (FAB 23 Nov B)"), TEXT("11:00 in the sheriff's corridor, looking at the felt pinboard on its north wall: now and as before"),
			TEXT("diner"), 11, 7972.0, 2106.6, 7970.45, -.2, 2104.7, 30.f, TEXT("the sheriff's corridor: a felt pinboard between the store shelf and the records door") },
		{ TEXT("fab23b-radiator"), TEXT("Sheriff's corridor: radiator (FAB 23 Nov B)"), TEXT("11:00 in the sheriff's corridor, looking east at the radiator under the street window: now and as before"),
			TEXT("diner"), 11, 7980.6, 2106.2, 7983.58, -1.2, 2106.55, 30.f, TEXT("the sheriff's corridor: a cast-iron radiator under the street window") },
		{ TEXT("fab23b-sheriff-front"), TEXT("Sheriff's front: trash can, call box (FAB 23 Nov B)"), TEXT("11:00 on the street in front of the sheriff's, looking at the stoop and the fire alarm call box: now and as before"),
			TEXT("diner"), 11, 7991.0, 2103.0, 7986.0, -1.0, 2099.5, 35.f, TEXT("the sheriff's front: a trash can on the stoop, a fire alarm call box on the sidewalk") },
		{ TEXT("fab23b-sheriff-yard"), TEXT("Sheriff's back yard: tarp (FAB 23 Nov B)"), TEXT("16:00 in the sheriff's back yard, looking at the tarp on the ground: now and as before"),
			TEXT("diner"), 16, 7966.0, 2109.0, 7966.0, -1.6, 2113.2, 40.f, TEXT("the sheriff's back yard: a wrinkled tarp spread on the ground") },
		{ TEXT("fab23b-feed-office"), TEXT("Feed & Seed office: radiator, chair (FAB 23 Nov B)"), TEXT("11:00 in the Feed & Seed's office, looking at the radiator under the north window and the chair by the street wall: now and as before"),
			TEXT("diner"), 11, 7982.0, 2202.0, 7983.0, -.9, 2198.8, 40.f, TEXT("the Feed & Seed's office: a radiator under the window, a visitor's chair") },
		{ TEXT("fab23b-feed-packing"), TEXT("Feed & Seed packing table: toolbox, tools, spool (FAB 23 Nov B)"), TEXT("11:00 in the Feed & Seed's packing room, looking at the packing table: now and as before"),
			TEXT("diner"), 11, 7977.0, 2200.6, 7977.0, -.7, 2198.65, 35.f, TEXT("the Feed & Seed's packing table: a toolbox, hand tools laid out, a spool of wire") },
		{ TEXT("fab23b-feed-store"), TEXT("Feed & Seed store and bay: cement, cable (FAB 23 Nov B)"), TEXT("11:00 in the Feed & Seed's store, looking at the cement sacks in the corner by the shop door: now and as before"),
			TEXT("diner"), 11, 7972.5, 2211.0, 7974.45, -1.2, 2213.3, 35.f, TEXT("the Feed & Seed's store: cement sacks in the corner (the power cable is on the bay's pallets)") },
		{ TEXT("fab23b-feed-front"), TEXT("Feed & Seed front: mailbox, newspaper, can (FAB 23 Nov B)"), TEXT("11:00 on the street in front of the Feed & Seed, looking at the collection mailbox and the veranda: now and as before"),
			TEXT("diner"), 11, 7992.0, 2204.0, 7987.5, -.8, 2202.0, 35.f, TEXT("the Feed & Seed's front: a blue collection mailbox, a newspaper and a can on the veranda") },
		{ TEXT("fab23b-feed-back"), TEXT("Feed & Seed back wall: electrical box (FAB 23 Nov B)"), TEXT("16:00 behind the Feed & Seed, looking at the electrical box on the store's back wall: now and as before"),
			TEXT("diner"), 16, 7961.5, 2207.0, 7965.0, -.3, 2208.5, 30.f, TEXT("the Feed & Seed's back wall: an electrical box north of the back door") },
		{ TEXT("fab23b-substation"), TEXT("Substation yard: electrical cabinet (FAB 23 Nov B)"), TEXT("11:00 outside the Caliche Junction substation, looking through the fence at the cabinet in its front-right corner: now and as before"),
			TEXT("road"), 11, 7896.0, 523.4, 7897.97, -.6, 530.04, 30.f, TEXT("the substation: an old electrical cabinet inside the fence beside the HIGH VOLTAGE sign") },
		{ TEXT("fab23b-gasback"), TEXT("Gas station's back: rusty wheel (FAB 23 Nov B)"), TEXT("16:00 behind the gas station, looking at the wheel on the ground: now and as before"),
			TEXT("diner"), 16, 7968.5, 2075.5, 7970.8, -1.5, 2073.8, 35.f, TEXT("behind the gas station: a rusty wheel lying past the cone") },
		{ TEXT("fab23b-saro"), TEXT("SARO corridor: pinboard (FAB 23 Nov B)"), TEXT("11:00 in SARO's corridor, looking at the felt pinboard on its north wall: now and as before"),
			TEXT("saro"), 11, .45, 6.2, .45, -.2, 4.84, 30.f, TEXT("SARO's corridor: an empty felt pinboard opposite the bay") },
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
