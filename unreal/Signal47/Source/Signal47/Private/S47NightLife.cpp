#include "S47NightLife.h"
#include "S47StreetLamps.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "S47Drive.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Fx.h"
#include "S47Geo.h"
#include "S47Glow.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Moths.h"
#include "S47FxPass.h"
#include "NiagaraComponent.h"
#include "S47Soundscape.h"
#include "S47StationInsects.h"
#include "S47Night.h"
#include "S47Picture.h"
#include "S47RoadShape.h"
#include "S47RoadTerrain.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47Weather.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47WebAudio.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Life2, Log, All);

namespace S47NightLifeBats
{
	TAutoConsoleVariable<int32> CvBats(TEXT("s47.audio.BatSounds"), 1, TEXT("BAT-SOUNDS-20261127 (Tom 27 Nov: «kanskje litt flaggermus lyder innimellom hvis man er nærme? finn gratis lyd»): 1 now and then, on foot within 20 m of a lit lamp whose bats are drawn (the bat hours), a bat is heard at it: a soft wing flutter round the lamp and often a squeak or a short chitter (Raw/night/batwing<n>, batsqueak<n>: Freesound 437935 and 455593, CC0), one every 6-25 s at random, louder within 12 m; never indoors, in the cab, or while the night is hushed. 0 silent as before. Read each time."));
}

namespace
{
	const FVector ROAD_ORIGIN(8000, 0, 0);
	/** The way the wind blows the tumbleweeds and drifts the dust out in the open: towards the north-north-east. */
	const FVector WIND = FVector(0.45, 0, -0.89).GetSafeNormal();
	constexpr double WEED_R = 0.36;
	double Smoothstep(double X, double Min, double Max)
	{
		if (X <= Min) return 0;
		if (X >= Max) return 1;
		const double T = (X - Min) / (Max - Min);
		return T * T * (3 - 2 * T);
	}
	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double D = 0) { double V = D; if (O) O->TryGetNumberField(K, V); return V; }
	const TArray<TSharedPtr<FJsonValue>>& Arr(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		static const TArray<TSharedPtr<FJsonValue>> Empty;
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		return O && O->TryGetArrayField(K, A) ? *A : Empty;
	}
	TSharedPtr<FJsonObject> Obj(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		const TSharedPtr<FJsonObject>* P = nullptr;
		return O && O->TryGetObjectField(K, P) ? *P : nullptr;
	}
	TArray<float> Floats(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		TArray<float> Out;
		for (const TSharedPtr<FJsonValue>& V : Arr(O, K)) Out.Add(float(V->AsNumber()));
		return Out;
	}
	FVector V3(const TArray<TSharedPtr<FJsonValue>>& A) { return A.Num() >= 3 ? FVector(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber()) : FVector::ZeroVector; }
	/** A county road runs north and south 1.4 km east of the highway, beyond the swells (road's terms). */
	double COUNTY(double Z) { return 1450 + 70 * FMath::Sin(Z / 900 + 0.4); }
	const FLinearColor HEAD(1, 0.9f, 0.72f), TAIL(1, 0.05f, 0.03f), POOL(0.11f, 0.085f, 0.05f);
	/** three's applyAxisAngle about +y */
	FVector AboutUp(const FVector& V, double A) { return FVector(V.X * FMath::Cos(A) + V.Z * FMath::Sin(A), V.Y, -V.X * FMath::Sin(A) + V.Z * FMath::Cos(A)); }
	/** three's Quaternion.setFromAxisAngle and premultiply, in its own terms */
	FQuat AxisAngle(const FVector& Axis, double Angle) { const double S = FMath::Sin(Angle / 2); return FQuat(Axis.X * S, Axis.Y * S, Axis.Z * S, FMath::Cos(Angle / 2)); }
	FQuat QMul(const FQuat& A, const FQuat& B)
	{
		return FQuat(A.X * B.W + A.W * B.X + A.Y * B.Z - A.Z * B.Y, A.Y * B.W + A.W * B.Y + A.Z * B.X - A.X * B.Z,
			A.Z * B.W + A.W * B.Z + A.X * B.Y - A.Y * B.X, A.W * B.W - A.X * B.X - A.Y * B.Y - A.Z * B.Z);
	}
	/** Tape keeps its 480-line footprint. Film and Clean use the viewport's full resolution. */
	double LinesNow(const US47Main* M)
	{
		// D45-20261110 (D45-19): Bodycam 1986 is on the same tape
		const bool bTape = M && M->Flow && S47Picture::IsTape(S47Picture::Mode(M->Flow->Picture)) && M->Flow->PictureStrength > 0.f;
		FVector2D Size(1600, 900);
		if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
		return bTape ? FMath::Min(FMath::Max(1.0, Size.Y), 480.0) : FMath::Max(1.0, Size.Y);
	}
	UInstancedStaticMeshComponent* MakeCloud(AS47Web* W, USceneComponent* Under, UMaterialInterface* Base, int32 Floats, TWeakObjectPtr<UMaterialInstanceDynamic>& Mid)
	{
		UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(W);
		I->SetMobility(EComponentMobility::Movable);
		I->SetupAttachment(Under);
		I->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Base, W);
		I->SetMaterial(0, D);
		I->NumCustomDataFloats = Floats;
		I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		I->SetCastShadow(false);
		I->bAffectDistanceFieldLighting = false;
		I->SetVisibleInRayTracing(false);
		I->SetTranslucentSortPriority(3);   // (renderOrder 3: over the lamps' own glows)
		Mid = D;
		return I;
	}
}

FS47LifeActivity S47LifeActivity(double Clock, double Dawn)
{
	// the night cools from about 13 °C at midnight to 6 at dawn: fewer moths as it cools; the bats
	// hunt the lamps in the early night, are gone by half past three, and a few come back before dawn
	double H = FMath::Fmod(FMath::Fmod(Clock, 86400.0) + 86400.0, 86400.0) / 3600;
	if (H > 12) H -= 24;
	const double Temp = 16 - 1.2 * (H + 3), Day = Smoothstep(Dawn, 0.15, 0.45);
	FS47LifeActivity A;
	A.Moth = FMath::Clamp((Temp - 4.5) / 5, 0.15, 1.0) * (1 - Day);
	const double Back = Smoothstep(H, 4.4, 4.7) * (1 - Smoothstep(H, 5.0, 5.3));
	A.Bat = FMath::Max(1 - Smoothstep(H, 2.9, 3.6), 0.6 * Back) * (1 - Smoothstep(Dawn, 0.2, 0.5));
	A.Hour = H;
	return A;
}

double FS47NightLife::Rand()
{
	// rng: s = (s * 1664525 + 1013904223) >>> 0; s / 2^32
	Seed = Seed * 1664525u + 1013904223u;
	return Seed / 4294967296.0;
}

FS47NightLife::FArea* FS47NightLife::Find(const FString& Id) { return Areas.FindByPredicate([&Id](const FArea& A) { return A.Id == Id; }); }

void FS47NightLife::FMotes::Drift(double Dt, const FVector& V)
{
	// the air carries them on at this speed (m/s): changing it changes how they move, not where they are
	Carried += V * Dt;
	Carried = FVector(FMath::Fmod(FMath::Fmod(Carried.X, Box.X) + Box.X, Box.X), FMath::Fmod(FMath::Fmod(Carried.Y, Box.Y) + Box.Y, Box.Y), FMath::Fmod(FMath::Fmod(Carried.Z, Box.Z) + Box.Z, Box.Z));
	if (UMaterialInstanceDynamic* D = Mid.Get()) D->SetVectorParameterValue(TEXT("Drift"), FLinearColor(float(Carried.X), float(Carried.Y), float(Carried.Z), 0));
}

// ---------- boot ----------

void FS47NightLife::Build(US47Main* InM)
{
	M = InM;
	AS47Web* W = M ? M->Web.Get() : nullptr;
	Web = W;
	Seed = uint32((FDateTime::Now().GetTicks() / 10000) % 2147483647) ^ 0x4747u;
	WeedT = Rnd(70, 160); CarT = Rnd(30, 90);
	const TSharedPtr<FJsonObject> L = W ? Obj(W->LifeData(), TEXT("life")) : nullptr;
	if (!L) return;
	UMaterialInterface* MothBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebMoths.M_WebMoths"));
	UMaterialInterface* MoteBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebMotes.M_WebMotes"));
	const TSharedPtr<FJsonObject> As = Obj(L, TEXT("areas"));
	for (const TCHAR* Id : { TEXT("saro"), TEXT("road"), TEXT("station01") })
	{
		const TSharedPtr<FJsonObject> A = Obj(As, Id);
		if (!A) continue;
		FArea Ar;
		Ar.Id = Id;
		// the moths and bats round the area's lamps: one cloud, a quad each
		if (const TSharedPtr<FJsonObject> Mo = Obj(A, TEXT("moths")))
		{
			FMoths C;
			C.Node = int32(Num(Mo, TEXT("node"), -1));
			const TSharedPtr<FJsonObject> N = Obj(Mo, TEXT("n"));
			C.Low = int32(Num(N, TEXT("low"))); C.Moths = int32(Num(N, TEXT("moths"))); C.Bats = int32(Num(N, TEXT("bats"))); C.Resting = int32(Num(N, TEXT("resting")));
			const FS47Obj Pts(W, C.Node);
			for (const TSharedPtr<FJsonValue>& V : Arr(Mo, TEXT("lamps")))
			{
				const TSharedPtr<FJsonObject> O = V->AsObject();
				FLamp Lp;
				Lp.P = V3(Arr(O, TEXT("p")));
				Lp.W = Pts.LocalToWorld(Lp.P);
				const FVector Cl = V3(Arr(O, TEXT("col")));
				Lp.Col = FLinearColor(Cl.X, Cl.Y, Cl.Z);
				bool bBig = false; O->TryGetBoolField(TEXT("big"), bBig); Lp.bBig = bBig;
				Lp.H = Num(O, TEXT("h")); Lp.K0 = Num(O, TEXT("k0"), 1);
				const TArray<TSharedPtr<FJsonValue>>& G = Arr(O, TEXT("glow"));
				if (G.Num() == 2) { Lp.GlowNode = int32(G[0]->AsNumber()); Lp.GlowIndex = int32(G[1]->AsNumber()); }
				C.Lamps.Add(Lp);
				C.Reach += Lp.W;
				if (Lp.bBig) Ar.LampsW.Add(Lp.W);
			}
			// M6, critic round 4: the ragged orange cloud a metre beside each new street lamp's head at night was these moths, still
			// circling where the old head hung (the web's lamp, at the arm's end of the old pole). Each lamp of the cloud with a cobra
			// head of S47StreetLamps within 3.5 m moves to just under that head's bowl, and its moths with it.
			TArray<FVector> Shift; Shift.Init(FVector::ZeroVector, C.Lamps.Num());
			{
				const TMap<FName, S47ExteriorFixtures::FFixture> Heads = S47StreetLamps::Fixtures(W);
				const FTransform Tn = W->NodeWorldThree(C.Node);
				for (int32 i = 0; i < C.Lamps.Num(); ++i)
				{
					double Best = 3.5;
					for (const auto& KV : Heads)
					{
						const double D = FVector::Dist(KV.Value.Aperture, C.Lamps[i].W);
						if (D < Best) { Best = D; Shift[i] = Tn.InverseTransformPosition(KV.Value.Aperture - FVector(0, .15, 0)) - C.Lamps[i].P; }
					}
					if (!Shift[i].IsNearlyZero()) { C.Lamps[i].P += Shift[i]; C.Lamps[i].W = Pts.LocalToWorld(C.Lamps[i].P); C.Reach += C.Lamps[i].W; }
				}
				int32 Moved = 0; for (const FVector& V : Shift) Moved += !V.IsNearlyZero();
				UE_LOG(LogS47Life2, Display, TEXT("S47: the moths of %s: %d of %d lamps moved to a cobra head (%d heads built)"), *FString(Id), Moved, C.Lamps.Num(), Heads.Num());
			}
			// round all the lamps in world terms, 60 m out: farther off nothing of them shows
			C.Reach = C.Reach.ExpandBy(60);
			C.K.Init(1.f, FMath::Max(1, C.Lamps.Num()));
			const TArray<float> Pos = Floats(Mo, TEXT("pos")), Sd = Floats(Mo, TEXT("seed")), Li = Floats(Mo, TEXT("lamp")), Ki = Floats(Mo, TEXT("kind")), Co = Floats(Mo, TEXT("col")), Wa = Floats(Mo, TEXT("wall"));
			const FS47WebNode* Nd = W->Node(C.Node);
			const int32 Count = Pos.Num() / 3;
			if (MothBase && Nd && Nd->Comp.IsValid() && Count > 0 && Sd.Num() >= Count * 4 && Wa.Num() >= Count * 4 && Co.Num() >= Count * 3)
			{
				UInstancedStaticMeshComponent* I = MakeCloud(W, Nd->Comp.Get(), MothBase, 14, C.Mid);
				TArray<FTransform> Tf;
				TArray<float> Cd;
				for (int32 k = 0; k < Count; ++k)
				{
					const int32 Lk = Li.IsValidIndex(k) ? int32(Li[k]) : -1;
					const FVector Off = Shift.IsValidIndex(Lk) ? Shift[Lk] : FVector::ZeroVector;
					Tf.Add(FTransform(FQuat::Identity, S47Three::ToUE(Pos[k * 3] + Off.X, Pos[k * 3 + 1] + Off.Y, Pos[k * 3 + 2] + Off.Z), FVector(0.001)));
					Cd.Append({ Sd[k * 4], Sd[k * 4 + 1], Sd[k * 4 + 2], Sd[k * 4 + 3], Li[k], Ki[k], Co[k * 3], Co[k * 3 + 1], Co[k * 3 + 2], Wa[k * 4], Wa[k * 4 + 1], Wa[k * 4 + 2], Wa[k * 4 + 3],
						// what Low leaves out: the moths after its two thirds (the bats Low leaves out by the material's Low)
						k >= C.Low && k < C.Moths ? 1.f : 0.f });
				}
				I->AddInstances(Tf, false, false, false);
				I->SetCustomData(0, Count - 1, Cd, false);
				I->RegisterComponent();
				I->SetVisibility(false);
				C.Mesh = I;
				const int32 Nl = FMath::Max(1, C.Lamps.Num());
				UTexture2D* Kt = LampRow(C.K);
				C.KTex = Kt;
				if (UMaterialInstanceDynamic* D = C.Mid.Get()) { D->SetTextureParameterValue(TEXT("K"), Kt); D->SetScalarParameterValue(TEXT("Lamps"), float(Nl)); }
			}
			Ar.Moths = C;
		}
		// the far lights out on the land (if it sees the county road), its glow points
		if (const TSharedPtr<FJsonObject> F = Obj(A, TEXT("far")))
		{
			FFar Fr;
			Fr.Node = int32(Num(F, TEXT("node"), -1));
			for (const TSharedPtr<FJsonValue>& V : Arr(F, TEXT("win")))
			{
				const TSharedPtr<FJsonObject> O = V->AsObject();
				FWin Wn;
				Wn.I = int32(Num(O, TEXT("i"), -1)); Wn.Ph = Num(O, TEXT("ph")); Wn.P = V3(Arr(O, TEXT("p")));
				Wn.X = Num(O, TEXT("x")); Wn.Z = Num(O, TEXT("z")); Wn.Y = Num(O, TEXT("y")); Wn.Size = Num(O, TEXT("size"), 1);
				Wn.Col = S47Three::Hex(uint32(Num(O, TEXT("col"))));
				const TArray<TSharedPtr<FJsonValue>>& On = Arr(O, TEXT("on"));
				if (On.Num() == 2) { Wn.On0 = On[0]->AsNumber(); Wn.On1 = On[1]->AsNumber(); }
				Wn.K = Num(O, TEXT("k"), 1);
				bool bTv = false; O->TryGetBoolField(TEXT("tv"), bTv); Wn.bTv = bTv;
				Fr.Win.Add(Wn);
			}
			const TArray<TSharedPtr<FJsonValue>>& Car3 = Arr(F, TEXT("car"));
			for (int32 k = 0; k < 3 && k < Car3.Num(); ++k) Fr.Car[k] = int32(Car3[k]->AsNumber());
			Ar.Far = Fr;
		}
		// its tumbleweed (rolling now and then) and those lying about
		if (const TSharedPtr<FJsonObject> Wd = Obj(A, TEXT("weed")))
		{
			FWeed We;
			We.Node = int32(Num(Wd, TEXT("node"), -1)); We.BaseMat = int32(Num(Wd, TEXT("base"), -1));
			for (const TSharedPtr<FJsonValue>& V : Arr(Wd, TEXT("floods"))) We.FloodMats.Add(int32(V->AsNumber()));
			W->SetVisible(We.Node, false);
			Ar.Weed = We;
		}
		for (const TSharedPtr<FJsonValue>& V : Arr(A, TEXT("resting")))
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			FResting R;
			R.Node = int32(Num(O, TEXT("node"), -1)); R.Centre = V3(Arr(O, TEXT("centre"))); R.Radius = Num(O, TEXT("radius"));
			Ar.Resting.Add(R);
		}
		Areas.Add(Ar);
	}
	// the dust: the flashlight's box holds the near part of its beam whichever way it points, the
	// headlights' the first thirty metres of theirs
	if (MoteBase)
	{
		MotesBuild(Flash, 900, 61, FVector(3.4, 2.6, 3.4), false);
		MotesBuild(Head, 3000, 62, FVector(34, 4.6, 34), true);
		// M5 sweep 2: the sand and the drops as fine streaks, rows of small motes along the wind and the fall (Streaks), more of them
		Sand.Group = 10; Sand.Step = 0.015;
		MotesBuild(Sand, 12000, 63, FVector(28, 6, 28), true);
		Drops.Group = 6; Drops.Step = 0.055;
		MotesBuild(Drops, 3000, 64, FVector(14, 9, 14), false);
	}
	SwarmsBuild(W);
	PassBuild(W);
	UE_LOG(LogS47Life2, Display, TEXT("S47: the life in the night: %d areas, moths %s, dust %s"), Areas.Num(), MothBase ? TEXT("yes") : TEXT("no"), MoteBase ? TEXT("yes") : TEXT("no"));
}

UTexture2D* FS47NightLife::LampRow(const TArray<float>& K)
{
	// Made with its values. MothsUpdate writes the row again only when a lamp's changes; a row left as
	// it was allocated read as lamps gone out (the alpha of every flying moth and lens-hugger is its
	// lamp's), so round the lamps only the dark ones resting on the walls showed, still (Tom, 22 October)
	UTexture2D* Kt = UTexture2D::CreateTransient(K.Num(), 1, PF_R32_FLOAT, NAME_None,
		TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(K.GetData()), int64(K.Num()) * int64(sizeof(float))));
	if (!Kt) return nullptr;
	Kt->SRGB = false; Kt->Filter = TF_Nearest; Kt->AddressX = TA_Clamp; Kt->AddressY = TA_Clamp;
	Kt->UpdateResource();
	return Kt;
}

bool FS47NightLife::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s night life: %s"), bCond ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// the lamps' row holds what it was made with from the first frame (no lamp read as out)
	const TArray<float> K = { 1.f, 0.25f, 1.f };
	UTexture2D* Kt = LampRow(K);
	bool bSame = Kt && Kt->GetPlatformData() && Kt->GetPlatformData()->Mips.Num() > 0;
	if (bSame)
	{
		const float* Px = static_cast<const float*>(Kt->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_ONLY));
		for (int32 i = 0; i < K.Num(); ++i) bSame &= Px && Px[i] == K[i];
		Kt->GetPlatformData()->Mips[0].BulkData.Unlock();
	}
	Check(bSame, TEXT("the lamps' row holds each lamp's strength from the start"));
	// activity(): the moths at the dead of night, fewer as it cools, none by day; the bats early, and back before dawn
	Check(FMath::IsNearlyEqual(S47LifeActivity(2.25 * 3600, 0).Moth, 1.0) && S47LifeActivity(5 * 3600, 0).Moth < 0.5 && S47LifeActivity(2 * 3600, 1).Moth == 0,
		TEXT("the moths by the hour and the dawn"));
	Check(S47LifeActivity(2 * 3600, 0).Bat == 1 && S47LifeActivity(4 * 3600, 0).Bat == 0 && S47LifeActivity(4.85 * 3600, 0).Bat > 0.5, TEXT("the bats by the hour"));
	// BAT-SOUNDS-20261127: heard only near, now and then
	Check(BatSoundLevel(0) == 1 && BatSoundLevel(BatNearM) == 1 && BatSoundLevel(16) > 0 && BatSoundLevel(16) < 1 && BatSoundLevel(BatFarM) == 0 && BatSoundLevel(40) == 0
		&& BatGap(0) == BatGapMin && BatGap(1) == BatGapMax && BatGapMin >= 6 && BatGapMax <= 25 && BatWing <= .4 && BatSqueak <= BatWing,
		FString::Printf(TEXT("the bats are heard at a lamp only near it (whole within %.0f m, none from %.0f m), one every %.0f-%.0f s, quiet (wings %.2f, squeak %.2f); recordings %s"),
			BatNearM, BatFarM, BatGapMin, BatGapMax, BatWing, BatSqueak, FS47Ambience::NightClip(TEXT("batwing")) && FS47Ambience::NightClip(TEXT("batsqueak")) ? TEXT("there") : TEXT("missing (Scripts/make-orb-bat-sounds.py --stage): silent")));
	// MOTHS-SAME-20261115: the pool's lamps: the nearest lit ones within the reach, no more than the pool
	{
		const TArray<FVector> At = { FVector(50, 0, 0), FVector(5, 0, 0), FVector(20, 0, 0), FVector(2, 0, 0), FVector(30, 0, 0), FVector(10, 0, 0) };
		const TArray<float> Kl = { 1.f, 1.f, 1.f, 0.f, 1.f, 1.f };
		const TArray<int32> Two = SwarmPick(At, Kl, FVector::ZeroVector, 2, SwarmM), All = SwarmPick(At, Kl, FVector::ZeroVector, SwarmMax, SwarmM);
		Check(Two == TArray<int32>({ 1, 5 }) && All == TArray<int32>({ 1, 5, 2, 4 }), TEXT("the lamp swarms go to the nearest lit lamps within 45 m, no more than the pool"));
	}
	return bOk;
}

bool FS47NightLife::MotesBuild(FMotes& Mo, int32 N, uint32 InSeed, const FVector& Box, bool bBottom)
{
	// Motes: each mote's place in a box that follows the beam, and four numbers of its own (rng(seed))
	AS47Web* W = Web.Get();
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebMotes.M_WebMotes"));
	if (!W || !Base) return false;
	uint32 S = InSeed;
	auto R = [&S]() { S = S * 1664525u + 1013904223u; return S / 4294967296.0; };
	UInstancedStaticMeshComponent* I = MakeCloud(W, W->GetRootComponent(), Base, 7, Mo.Mid);
	TArray<FTransform> Tf;
	TArray<float> Cd;
	for (int32 k = 0; k < N; ++k)
	{
		// (the headlights' dust lies thicker near the ground)
		const double X = R(), Y = bBottom ? R() * R() : R(), Z = R();
		const float S0 = float(R()), S1 = float(R()), S2 = float(R()), S3 = float(R());
		Tf.Add(FTransform(FQuat::Identity, S47Three::ToUE((X - 0.5) * Box.X, (Y - 0.5) * Box.Y, (Z - 0.5) * Box.Z), FVector(0.001)));
		Cd.Append({ float(X), float(Y), float(Z), S0, S1, S2, S3 });
	}
	I->AddInstances(Tf, false, false, false);
	I->SetCustomData(0, N - 1, Cd, false);
	I->RegisterComponent();
	I->SetVisibility(false);
	Mo.Mesh = I; Mo.N = N; Mo.Box = Box; Mo.Seed = InSeed; Mo.bBottom = bBottom;
	if (UMaterialInstanceDynamic* D = Mo.Mid.Get()) D->SetVectorParameterValue(TEXT("Box"), FLinearColor(float(Box.X), float(Box.Y), float(Box.Z), 0));
	return true;
}

void FS47NightLife::Streaks(FMotes& Mo, const FVector& Dir)
{
	UInstancedStaticMeshComponent* I = Mo.Mesh.Get();
	if (!I || Mo.Group < 2 || Mo.N < Mo.Group) return;
	const FVector Way = Dir.GetSafeNormal();
	if (Way.IsNearlyZero()) return;
	if (!Mo.Streak.IsNearlyZero() && FVector::DotProduct(Way, Mo.Streak) > FMath::Cos(FMath::DegreesToRadians(8.0))) return;
	Mo.Streak = Way;
	// the same box as it was made (its seed), each row's start and its four numbers shared by the row: one streak visible or not, one glint;
	// the motes a little larger toward the leading end
	uint32 S = Mo.Seed;
	auto R = [&S]() { S = S * 1664525u + 1013904223u; return S / 4294967296.0; };
	TArray<float> Cd;
	Cd.Reserve(Mo.N * 7);
	const int32 Rows = Mo.N / Mo.Group;
	for (int32 Row = 0; Row < Rows; ++Row)
	{
		const double X = R(), Y = Mo.bBottom ? R() * R() : R(), Z = R();
		const float S0 = float(R()), S1 = float(R()), S2 = float(R()), S3 = float(R());
		for (int32 K = 0; K < Mo.Group; ++K)
		{
			const FVector At = FVector(X, Y, Z) + Way * (Mo.Step * K) / Mo.Box;
			const float Lead = float(K) / float(Mo.Group - 1);
			Cd.Append({ float(At.X), float(At.Y), float(At.Z), S0, S1, S2, S3 * (0.45f + 0.55f * Lead) });
		}
	}
	// (what is left over when the count does not divide: single motes, hidden)
	for (int32 K = Rows * Mo.Group; K < Mo.N; ++K) Cd.Append({ 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f });
	I->SetCustomData(0, Mo.N - 1, Cd, true);
}

// ---------- every frame ----------

void FS47NightLife::Update(double Dt, double InT, const FS47Cam& Cam, double Dawn, bool bQuiet)
{
	AS47Web* W = Web.Get();
	if (!W || !M) return;
	T = InT; Last = Cam; bHaveLast = true;
	Lines = LinesNow(M);
	const bool bLow = M->Flow && M->Flow->Quality == TEXT("low"), bOn = !bOff;
	const FString Area = M->World ? M->World->Area : FString(TEXT("saro"));
	const FString NewHere = Area == TEXT("saro") ? TEXT("saro") : Area == TEXT("road") || Area == TEXT("diner") ? TEXT("road") : Area == TEXT("station01") ? TEXT("station01") : FString();
	if (NewHere != Here) { for (FArea& A : Areas) if (A.Weed) WeedStop(*A.Weed); Here = NewHere; }
	Act = S47LifeActivity(M->Story ? M->Story->Clock() : 0, Dawn);
	const double Night = 1 - Smoothstep(Dawn, 0.12, 0.4);
	// World.airOut: the title's view, the cab, outdoors
	const bool bOut = M->Mode != US47Main::EMode::Play || (M->World && M->World->bDriving) || M->Space == TEXT("yard");
	// the moths and bats of the area shown, out in the open; its tumbleweeds lying about
	for (FArea& A : Areas)
	{
		if (A.Moths) MothsUpdate(*A.Moths, T, bOn && A.Id == Here && bOut, bLow, Cam.Pos);
		for (const FResting& R : A.Resting) W->SetVisible(R.Node, bOn && A.Id == Here && FVector::Dist(Cam.Pos, R.Centre) < R.Radius + 150);
	}
	SwarmsUpdate(Dt, Cam.Pos, bLow);
	// the far lights and the car on the county road
	CarStep(Dt, bQuiet, bOn && Night > 0.2);
	for (FArea& A : Areas) if (A.Far) FarUpdate(*A.Far, A.Id, bOn && A.Id == Here, Act.Hour, Night, Cam.Pos);
	WeedStep(Dt, Cam, bQuiet, bOn && Night > 0.3, !(M->World && M->World->bDriving), bOut);
	Beams(Dt, Cam, bOn, bLow, bOut);
	Weather(Dt, Cam, bOn, bLow, bOut, Dawn);
	// BAT-SOUNDS-20261127: on foot out in the yard, the night not hushed
	BatSounds(Dt, Cam.Pos, bOn && !bQuiet && M->Mode == US47Main::EMode::Play && M->Space == TEXT("yard") && !(M->World && M->World->bDriving)
		&& !(M->Soundscape && M->Soundscape->Hushed()));
}

bool FS47NightLife::BatSoundsOn() { return S47NightLifeBats::CvBats.GetValueOnGameThread() != 0; }
double FS47NightLife::BatSoundLevel(double Dist) { return FMath::IsFinite(Dist) ? 1 - Smoothstep(Dist, BatNearM, BatFarM) : 0; }
double FS47NightLife::BatGap(double U) { return BatGapMin + (BatGapMax - BatGapMin) * FMath::Clamp(FMath::IsFinite(U) ? U : 0., 0., 1.); }

void FS47NightLife::BatSounds(double Dt, const FVector& Cam, bool bCan)
{
	if (!bCan || !BatSoundsOn() || !M || !M->Audio || !M->Audio->Ctx.IsValid()) return;
	const FArea* A = Areas.FindByPredicate([this](const FArea& X) { return X.Id == Here; });
	if (!A || !A->Moths || A->Moths->DrawnBats <= 0 || Act.Bat <= .01) return;
	FVector Lamp; bool bBig = false;
	if (!NearestLit(Cam, BatFarM, Lamp, bBig)) return;
	const double Dist = FVector::Distance(Lamp, Cam);
	// the wait runs only out here near a lamp; then most often a bat, as many as the hour has
	if ((BatIn -= FMath::Clamp(Dt, 0., .25)) > 0) return;
	BatIn = BatGap(BatRng.FRand());
	if (BatRng.FRand() > Act.Bat) return;
	const TSharedPtr<FS47AudioBuffer> Wing = FS47Ambience::NightClip(TEXT("batwing")), Squeak = FS47Ambience::NightClip(TEXT("batsqueak"));
	if (!Wing && !Squeak) return;
	US47Audio* Au = M->Audio;
	const TSharedRef<FS47AudioContext> Ctx = Au->Ctx.ToSharedRef();
	const TSharedPtr<FS47GainNode> Bus = Au->OutdoorBus.IsValid() ? Au->OutdoorBus : Au->SfxBus;
	if (!Bus) return;
	const double Level = BatSoundLevel(Dist) * FMath::Clamp(Act.Bat, 0., 1.);
	// round the lamp: under a street lamp's bowl, close over a porch light (as S47WildLife flies its own)
	const double R = bBig ? BatRng.FRandRange(1.5f, 3.2f) : BatRng.FRandRange(.8f, 1.8f), Y = Lamp.Y - (bBig ? 1.3 : .2);
	const double A0 = BatRng.FRandRange(0.f, 6.2832f), Way = BatRng.FRand() < .5 ? -1. : 1.;
	auto Round = [&](double Ang) { return FVector(Lamp.X + FMath::Cos(Ang) * R, Y, Lamp.Z + FMath::Sin(Ang) * R); };
	auto Place = [&](const TSharedPtr<FS47AudioBuffer>& Rec, double Gain, double Rate, double Delay, double Turn) -> bool
	{
		if (!Rec) return false;
		const double T0 = Ctx->CurrentTime() + Delay, Len = Rec->Duration() / Rate;
		const TSharedRef<FS47PannerNode> P = Ctx->CreatePanner();
		P->PanningModel = TEXT("equalpower"); P->DistanceModel = ES47DistanceModel::Inverse; P->RefDistance = 3; P->RolloffFactor = 1; P->MaxDistance = 60;
		const FVector From = Round(A0), To = Round(A0 + Way * Turn);
		P->PositionX.SetValueAtTime(From.X, T0); P->PositionY.SetValueAtTime(From.Y, T0); P->PositionZ.SetValueAtTime(From.Z, T0);
		P->PositionX.LinearRampToValueAtTime(To.X, T0 + Len); P->PositionY.LinearRampToValueAtTime(To.Y, T0 + Len); P->PositionZ.LinearRampToValueAtTime(To.Z, T0 + Len);
		const TSharedRef<FS47BufferSourceNode> S = Ctx->CreateBufferSource(); S->Buffer = Rec; S->PlaybackRate.SetValue(Rate);
		const TSharedRef<FS47GainNode> G = Ctx->CreateGain(); G->Gain.SetValue(Gain);
		S->Connect(G); G->Connect(P); P->Connect(Bus); S->Start(T0); S->Stop(T0 + Len + .05);
		const TSharedPtr<FS47PannerNode> Keep = P;
		Ctx->SetTimeout(Delay + Len + .5, [Keep] { if (Keep) Keep->Disconnect(); });
		return true;
	};
	bool bWing = false, bSqueak = false;
	{
		FS47AudioContext::FBatch B(*Ctx);
		// a flutter passing a quarter of the way round, then often a squeak where it went
		bWing = Place(Wing, BatWing * Level, BatRng.FRandRange(.85f, 1.2f), 0, 1.6);
		if (BatRng.FRand() < BatSqueakChance || !bWing) bSqueak = Place(Squeak, BatSqueak * Level, BatRng.FRandRange(.92f, 1.08f), bWing ? BatRng.FRandRange(.2f, .9f) : 0., .4);
	}
	if (!bWing && !bSqueak) return;
	++BatHeard;
	UE_LOG(LogS47Life2, Display, TEXT("S47: bat heard: at the %s %.0f m off (level %.2f, bats %.2f): %s%s%s; next in %.0f s"), bBig ? TEXT("street lamp") : TEXT("porch light"), Dist, Level, Act.Bat,
		bWing ? TEXT("wings") : TEXT(""), bWing && bSqueak ? TEXT(" and ") : TEXT(""), bSqueak ? TEXT("a squeak") : TEXT(""), BatIn);
}

void FS47NightLife::MothsUpdate(FMoths& Mo, double InT, bool bOn, bool bLow, const FVector& Cam)
{
	UInstancedStaticMeshComponent* I = Mo.Mesh.Get();
	const bool bVis = bOn && Act.Moth > 0.01 && Mo.Lamps.Num() > 0 && Mo.Reach.IsInside(Cam);
	Mo.bSeen = bVis;
	if (I && I->IsVisible() != bVis) I->SetVisibility(bVis);
	if (!bVis) { Mo.DrawnMoths = Mo.DrawnBats = 0; return; }
	const int32 Bats = I && !bLow && Act.Bat > 0.01 ? Mo.Bats : 0;
	// MOTHS-SAME-20261115: with the canopy's swarm at the lamps the cloud keeps only its bats and the moths on the walls
	const bool bSwarm = !bNoSwarm;
	Mo.DrawnMoths = !I || bSwarm ? 0 : bLow ? Mo.Low : Mo.Moths; Mo.DrawnBats = Bats;
	if (UMaterialInstanceDynamic* D = Mo.Mid.Get())
	{
		D->SetScalarParameterValue(TEXT("Time"), float(InT));
		D->SetScalarParameterValue(TEXT("MothK"), bSwarm ? 0.f : float(Act.Moth));
		D->SetScalarParameterValue(TEXT("BatK"), Bats ? float(Act.Bat) : 0.f);
		D->SetScalarParameterValue(TEXT("Low"), bLow ? 1.f : 0.f);
		D->SetScalarParameterValue(TEXT("Lines"), float(Lines));
	}
	// each lamp lit as long as its glow is
	AS47Web* W = Web.Get();
	bool bChanged = false;
	for (int32 i = 0; i < Mo.Lamps.Num(); ++i)
	{
		const FLamp& L = Mo.Lamps[i];
		const FS47GlowPoints* G = W ? W->Glow(L.GlowNode) : nullptr;
		const float K = L.bCeded ? 0.f : G && G->Col.IsValidIndex(L.GlowIndex) ? float(FMath::Clamp(G->Col[L.GlowIndex].R / FMath::Max(L.K0, 1e-6), 0.0, 1.0)) : 1.f;
		if (Mo.K.IsValidIndex(i) && Mo.K[i] != K) { Mo.K[i] = K; bChanged = true; }
	}
	UTexture2D* Kt = Mo.KTex.Get();
	if (!bChanged || !Kt || !Kt->GetPlatformData() || Kt->GetPlatformData()->Mips.Num() == 0) return;
	float* Px = static_cast<float*>(Kt->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
	for (int32 i = 0; i < Mo.K.Num(); ++i) Px[i] = Mo.K[i];
	Kt->GetPlatformData()->Mips[0].BulkData.Unlock();
	Kt->UpdateResource();
}

TArray<int32> FS47NightLife::SwarmPick(const TArray<FVector>& At, const TArray<float>& K, const FVector& Cam, int32 N, double Radius)
{
	// the lamps lit (a ceded lamp's K is 0) within Radius of the camera, the nearest N, nearest first
	TArray<TPair<double, int32>> Near;
	for (int32 i = 0; i < At.Num(); ++i)
	{
		const double D = FVector::Dist(At[i], Cam);
		if (K.IsValidIndex(i) && K[i] > .02f && D < Radius) Near.Emplace(D, i);
	}
	Near.Sort([](const TPair<double, int32>& X, const TPair<double, int32>& Y) { return X.Key < Y.Key; });
	TArray<int32> Out;
	for (int32 i = 0; i < Near.Num() && i < N; ++i) Out.Add(Near[i].Value);
	return Out;
}

void FS47NightLife::SwarmsBuild(AS47Web* W)
{
	// MOTHS-SAME-20261115: the pool is made here, behind the loading screen (S47Fx::Make loads, warms and precaches), all inactive;
	// in the game the swarms are only moved. Without the system or with -S47FxOff none is made, and the cloud's own moths stay.
	bool bLamps = false;
	for (const FArea& A : Areas) bLamps |= A.Moths && A.Moths->Lamps.Num() > 0;
	for (int32 i = 0; bLamps && W && i < SwarmMax; ++i)
	{
		UNiagaraComponent* C = S47Moths::Attach(W, W->GetRootComponent(), FVector::ZeroVector, S47Moths::LampExtent(true), *FString::Printf(TEXT("LampMothsFx%d"), i));
		if (!C) break; // (Make has said why)
		Swarms.AddDefaulted_GetRef().C = C;
	}
	bNoSwarm = Swarms.Num() == 0;
	UE_LOG(LogS47Life2, Display, TEXT("S47: lamp swarms: %d in the pool%s"), Swarms.Num(), bNoSwarm ? TEXT("; the night life's own moths stay") : TEXT(""));
}

void FS47NightLife::SwarmsUpdate(double Dt, const FVector& Cam, bool bLow)
{
	// MOTHS-SAME-20261115: the canopy's swarm (S47Moths) at the nearest lit lamps of the area shown, the pool moved from lamp to lamp.
	if (bNoSwarm) return;
	// the night's hush as under the canopy: no more come within a second and a half; after, they come back over ten
	const bool bHush = M && M->Soundscape && M->Soundscape->Hushed();
	if (FMath::IsFinite(Dt) && Dt > 0) SwarmQuiet = bHush ? FMath::Min(1., SwarmQuiet + Dt / 1.5) : FMath::Max(0., SwarmQuiet - Dt / 10.);
	const bool bLowFx = bLow || (M && M->Flow && M->Flow->Graphics.Effects == 0);
	FArea* A = Find(Here);
	FMoths* Mo = A && A->Moths && A->Moths->bSeen ? &A->Moths.GetValue() : nullptr;

	// which lamps: about four times a second, or at once when the area or its being seen changes
	if (FMath::IsFinite(Dt) && Dt > 0) SwarmPickT -= Dt;
	const bool bSeenNow = Mo != nullptr;
	if (SwarmPickT <= 0 || SwarmArea != Here || bSeenNow != bSwarmSeen)
	{
		SwarmPickT = .25; SwarmArea = Here; bSwarmSeen = bSeenNow;
		TArray<int32> Want;
		if (Mo)
		{
			TArray<FVector> At;
			for (const FLamp& L : Mo->Lamps) At.Add(L.W);
			Want = SwarmPick(At, Mo->K, Cam, bLowFx ? SwarmMaxLow : SwarmMax, SwarmM);
		}
		// those already at a wanted lamp stay; the others fade out and are free
		for (FSwarm& S : Swarms)
		{
			if (S.Lamp >= 0 && S.Area == Here && Want.Remove(S.Lamp) > 0) continue;
			if (S.bOn) if (UNiagaraComponent* Off = S.C.Get()) Off->Deactivate();
			S.Lamp = -1; S.bOn = false;
		}
		for (const int32 Li : Want)
		{
			FSwarm* S = Swarms.FindByPredicate([](const FSwarm& X) { return X.Lamp < 0 && X.C.IsValid(); });
			if (!S) break;
			const FLamp& L = Mo->Lamps[Li];
			const FVector Ext = S47Moths::LampExtent(L.bBig);
			UNiagaraComponent* C = S->C.Get();
			// (any still fading at its old lamp go at once: they would jump with it)
			C->DeactivateImmediate();
			// the box hangs from just under a street lamp's bowl; round a porch light's bulb, a little above it
			C->SetWorldLocation(S47Three::ToUE(L.W) + FVector(0, 0, L.bBig ? 0. : Ext.Z * .45));
			C->SetVariableVec3(TEXT("User.Extent"), Ext);
			S->Lamp = Li; S->Area = Here; S->bOn = false; S->bLogged = false;
		}
	}
	if (!Mo) return;

	// each one by the canopy's rule, its lamp's glow for the tubes' light; on only while any come (SetOn under the canopy)
	const S47Weather::FLive& Live = S47Weather::Live();
	for (int32 Si = 0; Si < Swarms.Num(); ++Si)
	{
		FSwarm& S = Swarms[Si];
		UNiagaraComponent* C = S.C.Get();
		if (!C || S.Lamp < 0 || !Mo->Lamps.IsValidIndex(S.Lamp) || !Mo->K.IsValidIndex(S.Lamp)) continue;
		FS47StationInsects::FIn In;
		In.Lit = Mo->K[S.Lamp];
		In.Moth = Act.Moth;
		In.Quiet = SwarmQuiet;
		In.bLow = bLowFx;
		if (Live.bOn) { In.Wind = Live.Wind; In.Rain = Live.Rain; In.Dust = Live.Dust; }
		const bool bNow = FS47StationInsects::InsectRate(In) > 0;
		if (bNow != S.bOn)
		{
			S.bOn = bNow;
			if (bNow) C->Activate(true); else C->Deactivate();
			if (bNow && !S.bLogged)
			{
				// one line per move of the swarm to a lamp, not per frame or per weather change
				S.bLogged = true;
				UE_LOG(LogS47Life2, Display, TEXT("S47: lamp swarm %d on at %.1f %.1f (%s), rate %.1f"), Si, Mo->Lamps[S.Lamp].W.X, Mo->Lamps[S.Lamp].W.Z, *S.Area, FS47StationInsects::InsectRate(In));
			}
		}
		if (bNow) S47Moths::Drive(C, In, S47Moths::LampShare(Mo->Lamps[S.Lamp].bBig));
	}
}

bool FS47NightLife::NearestLit(const FVector& Cam, double Radius, FVector& OutAt, bool& bOutBig) const
{
	// WORLD-LIFE-20261114: the lamps' glows are read into K while the area's cloud is drawn (MothsUpdate); a lamp is lit above 5 %.
	const FArea* A = Areas.FindByPredicate([this](const FArea& X) { return X.Id == Here; });
	if (!A || !A->Moths || !A->Moths->bSeen) return false;
	const FMoths& Mo = A->Moths.GetValue();
	double Best = Radius * Radius;
	int32 Pick = INDEX_NONE;
	for (int32 I = 0; I < Mo.Lamps.Num(); ++I)
	{
		if (!Mo.K.IsValidIndex(I) || Mo.K[I] < .05f || Mo.Lamps[I].bCeded) continue;
		const double D = FVector::DistSquared(Mo.Lamps[I].W, Cam);
		if (D < Best) { Best = D; Pick = I; }
	}
	if (Pick == INDEX_NONE) return false;
	OutAt = Mo.Lamps[Pick].W; bOutBig = Mo.Lamps[Pick].bBig;
	return true;
}

int32 FS47NightLife::Cede(const FString& Area, const FVector& At, double Radius)
{
	// GAS-STATION-LIFT-01: the web export's two lamps at the old canopy (the road area's lamps 8 and 9, glows 16 and 17 of the
	// town's glow points, x -10.25, z 2052 and 2058) keep their glow's colour whatever the power does, so their moths stayed in a
	// power cut. The Niagara swarm under the new tubes (S47StationInsects) follows the tubes instead; these lamps go dark here.
	FArea* A = Find(Area);
	if (!A || !A->Moths) return 0;
	int32 N = 0;
	for (FLamp& L : A->Moths->Lamps) if (!L.bCeded && FVector::Dist(L.W, At) < Radius) { L.bCeded = true; ++N; }
	return N;
}

// ---------- the car on the county road ----------

void FS47NightLife::CarStep(double Dt, bool bQuiet, bool bCan)
{
	const FArea* A = Here.IsEmpty() ? nullptr : Find(Here);
	if (Car)
	{
		Car->Z += Car->Dir * Car->Speed * Dt;
		if ((Car->End - Car->Z) * Car->Dir <= 0 || !bCan) Car.Reset();
		return;
	}
	if (!bCan || bQuiet || !A || !A->Far) return;
	if ((CarT -= Dt) > 0) return;
	CarT = Rnd(200, 480);
	CarNow(false);
}

bool FS47NightLife::CarNow(bool bNear)
{
	// a car on the county road, coming past the camera's place from one end: from out of sight, or
	// (near: the tests, the developer menu) already in view
	const FArea* A = Here.IsEmpty() ? nullptr : Find(Here);
	if (!A || !A->Far || !bHaveLast) return false;
	const FVector C = Last.Pos;
	const double Mz = A->Id == TEXT("saro") ? C.Z + S47Geo::SARO_IN_ROAD.Z : C.Z - ROAD_ORIGIN.Z;
	const double Dir = Rand() < 0.5 ? 1 : -1;
	FCar Cr;
	Cr.Z = Mz - Dir * (bNear ? 700 : 2200); Cr.Dir = Dir; Cr.End = Mz + Dir * 2200; Cr.Speed = Rnd(20, 25);
	Car = Cr;
	return true;
}

double FS47NightLife::CarK() const
{
	// in and out of sight behind the swells of the land, faded at its ends
	const FCar& C = *Car;
	const double S = C.Z * C.Dir, N = FMath::Sin(S * 0.013) * FMath::Sin(S * 0.0071 + 1.3) + 0.4 * FMath::Sin(S * 0.031);
	return Smoothstep(N, -0.55, -0.1) * FMath::Min(1.0, FMath::Abs(C.End - C.Z) / 300);
}

void FS47NightLife::FarUpdate(FFar& F, const FString& Area, bool bOn, double Hour, double Night, const FVector& Cam)
{
	AS47Web* W = Web.Get();
	FS47GlowPoints* G = W ? W->Glow(F.Node) : nullptr;
	if (!G) return;
	const bool bVis = bOn && Night > 0.01;
	if (FS47Obj(W, F.Node).Visible() != bVis) W->SetVisible(F.Node, bVis);
	if (!bVis) return;
	const double GlowScale = Lines / (2 * FMath::Tan(FMath::DegreesToRadians(Last.Fov) / 2));
	auto Set = [G](int32 I, const FLinearColor& C, double K) { G->SetColor(I, FLinearColor(float(C.R * K), float(C.G * K), float(C.B * K))); };
	// a glow's size: its own in metres, but never under three and a half pixels across
	auto Size = [G, GlowScale](int32 I, double Mt, double D)
	{
		if (!G->Size.IsValidIndex(I)) return;
		const double S = FMath::Max(Mt, 3.5 * D / GlowScale);
		if (FMath::Abs(G->Size[I] - S) > 0.05 * S) G->SetSize(I, float(S));
	};
	// a light this far off: dimmer and redder (the air near the ground), twinkling a little more
	auto Far = [this, &Set](int32 I, const FLinearColor& C, double K, double D, double Ph)
	{
		const double Fk = Smoothstep(D, 900, 1900), Amp = 0.04 + 0.16 * Smoothstep(D, 300, 1800);
		const double Tw = 1 + Amp * (0.6 * FMath::Sin(T * 1.9 + Ph) * FMath::Sin(T * 0.73 + Ph * 1.7) + 0.4 * FMath::Sin(T * 3.1 + Ph * 2.3));
		Set(I, FLinearColor(C.R, float(C.G * (1 - 0.12 * Fk)), float(C.B * (1 - 0.3 * Fk))), K * (1 - 0.35 * Fk) * Tw);
	};
	for (const FWin& Wn : F.Win)
	{
		const double Lit = (Hour >= Wn.On0 && Hour < Wn.On1 ? 1 : 0) * Night * Wn.K;
		const double D = FMath::Sqrt(FMath::Square(Wn.P.X - Cam.X) + FMath::Square(Wn.P.Z - Cam.Z));
		// (a television: its light jumps with the pictures, and is greyer between them)
		const double Tv = Wn.bTv ? 0.7 + 0.3 * FMath::Sin(T * 2.3 + Wn.Ph) * FMath::Sin(T * 5.1) + 0.15 * FMath::Sign(FMath::Sin(T * 0.37 + Wn.Ph)) : 1;
		Far(Wn.I, Wn.Col, Lit * Tv, D, Wn.Ph);
		Size(Wn.I, Wn.Size, D);
	}
	const FVector Off(0, -999, 0);
	if (!Car) { if (!F.bGone) for (int32 i = 0; i < 3; ++i) G->SetPosition(F.Car[i], Off); F.bGone = true; return; }
	F.bGone = false;
	const double Z = Car->Z, X = COUNTY(Z), Dx = COUNTY(Z + Car->Dir) - X, H = FMath::Sqrt(Dx * Dx + Car->Dir * Car->Dir);
	const double Fx = Dx / H, Fz = Car->Dir / H;
	// in the area's own terms (the map's are the road's), on its land
	const FVector P = Area == TEXT("saro") ? FVector(X - S47Geo::SARO_IN_ROAD.X, 0, Z - S47Geo::SARO_IN_ROAD.Z) : FVector(X + ROAD_ORIGIN.X, 0, Z + ROAD_ORIGIN.Z);
	double Y;
	if (Area == TEXT("saro"))
	{
		const double Sx = X - S47Geo::SARO_IN_ROAD.X, Sz = Z - S47Geo::SARO_IN_ROAD.Z, Fr = FMath::Sqrt(Sx * Sx + Sz * Sz);
		Y = Fr > 300 ? -2 + FMath::Sin(Sx * 0.004 + Sz * 0.003) * 6 * FMath::Min(1.0, (Fr - 300) / 600) : -0.62;
	}
	else Y = S47RoadTerrain::SurfaceY(X, Z) + ROAD_ORIGIN.Y;
	// the lamps as seen from here: headlights coming, tail lights going, a little of both side on
	const double Tx = Cam.X - P.X, Tz = Cam.Z - P.Z;
	double D = FMath::Sqrt(Tx * Tx + Tz * Tz);
	if (D == 0) D = 1;
	const double Face = (Fx * Tx + Fz * Tz) / D, FarK = 1 - Smoothstep(D, 1700, 2100);
	G->SetPosition(F.Car[0], FVector(P.X, Y + 0.9, P.Z));
	G->SetPosition(F.Car[1], FVector(P.X - Fx * 4, Y + 0.9, P.Z - Fz * 4));
	G->SetPosition(F.Car[2], FVector(P.X + Fx * 30, Y + 0.6, P.Z + Fz * 30));
	const double K = CarK() * FarK * Night;
	Far(F.Car[0], HEAD, K * (0.18 + 0.82 * Smoothstep(Face, -0.35, 0.9)), D, 3.1);
	Far(F.Car[1], TAIL, K * 0.7 * Smoothstep(-Face, -0.2, 0.9), D, 7.7);
	Size(F.Car[0], 8, D); Size(F.Car[1], 5, D);
	Set(F.Car[2], POOL, K);
}

// ---------- tumbleweeds ----------

double FS47NightLife::Ground(const FString& Area, double X, double Z) const
{
	if (Area == TEXT("saro")) return US47Night::SaroFloorAt(Web.Get(), X, Z);
	if (Area == TEXT("station01")) return S47Legs::StationGroundAt(X, Z);
	return S47RoadTerrain::SurfaceY(X - ROAD_ORIGIN.X, Z - ROAD_ORIGIN.Z) + ROAD_ORIGIN.Y;
}

bool FS47NightLife::OnHighway(const FString& Area, double X, double Z) const
{
	(void)Z;
	if (Area == TEXT("saro")) return FMath::Abs(X + S47Geo::SARO_IN_ROAD.X) < 5;
	if (Area == TEXT("road")) return FMath::Abs(X - ROAD_ORIGIN.X) < 5;
	return false;
}

bool FS47NightLife::Blocked(const FString& Area, double X, double Z) const
{
	// what stands in a tumbleweed's way: a wall, a fence, a parked truck (World.ts addArea's blocked)
	AS47Web* W = Web.Get();
	if (!W) return false;
	auto InBoxes = [X, Z](const TArray<FS47Rect>& Bx) { for (const FS47Rect& B : Bx) if (X > B.MinX - 0.4 && X < B.MaxX + 0.4 && Z > B.MinZ - 0.4 && Z < B.MaxZ + 0.4) return true; return false; };
	if (Area == TEXT("saro"))
	{
		// (the fences stop it too: the array's chain-link, and the ranch fence on the south and east lines)
		const bool bFenced = (FMath::Abs(Z - -20) < 0.35 && X > -80 && X < 60 && !(X > -28.6 && X < -19.4))
			|| (FMath::Abs(Z - 34.5) < 0.35 && X > -18.6 && X < 46.5) || (FMath::Abs(X - 46.5) < 0.35 && Z > -19.9 && Z < 34.5);
		return InBoxes(W->CollidersMutable(TEXT("saro"))) || bFenced;
	}
	if (Area == TEXT("station01")) return InBoxes(W->CollidersMutable(TEXT("station01")));
	const TSharedPtr<FJsonObject> L = W->DriveData().IsValid() ? W->DriveData() : nullptr;
	const TSharedPtr<FJsonObject>* Legs = nullptr, *Road = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Obs = nullptr;
	if (L && L->TryGetObjectField(TEXT("legs"), Legs) && (*Legs)->TryGetObjectField(TEXT("road"), Road) && (*Road)->TryGetArrayField(TEXT("obstacles"), Obs))
	{
		for (const TSharedPtr<FJsonValue>& V : *Obs)
		{
			const TArray<TSharedPtr<FJsonValue>>& O = V->AsArray();
			if (O.Num() == 3 && FMath::Sqrt(FMath::Square(X - O[0]->AsNumber()) + FMath::Square(Z - O[1]->AsNumber())) < O[2]->AsNumber() + 0.4) return true;
			if (O.Num() == 4 && X > O[0]->AsNumber() - 0.4 && X < O[1]->AsNumber() + 0.4 && Z > O[2]->AsNumber() - 0.4 && Z < O[3]->AsNumber() + 0.4) return true;
		}
	}
	return InBoxes(W->CollidersMutable(TEXT("road")));
}

void FS47NightLife::WeedStop(FWeed& W)
{
	W.bOn = false;
	if (AS47Web* Wb = Web.Get()) Wb->SetVisible(W.Node, false);
}

void FS47NightLife::WeedPlace(FWeed& W, const FString& Area)
{
	FVector P = W.From + W.Dir * W.S;
	// a wobble across the way, as the wind veers
	P += W.Axis * (0.6 * FMath::Sin(W.S * 0.21) * FMath::Min(1.0, W.S / 6));
	const double Hop = W.Hop.H > 0 ? W.Hop.H * FMath::Sin(UE_DOUBLE_PI * W.Hop.Phase) : 0;
	P.Y = Ground(Area, P.X, P.Z) + WEED_R * 0.85 + Hop;
	W.At = P;
	if (AS47Web* Wb = Web.Get()) Wb->SetLocal(W.Node, P, W.Q, FVector::OneVector);
}

void FS47NightLife::WeedUpdate(FWeed& W, const FString& Area, double Dt, bool bSeen)
{
	if (!W.bOn) return;
	if (W.S >= W.Len)
	{
		// it has come to rest (against a fence, a wall, or the gust has died); gone once unseen
		W.Rest += Dt;
		if (W.Rest > 25 && !bSeen) WeedStop(W);
		return;
	}
	// the gust: up to speed, rolling, and dying away at the end of the way
	const double U = W.S / W.Len, V = W.Top * FMath::Max(0.12, FMath::Pow(FMath::Sin(UE_DOUBLE_PI * FMath::Min(0.999, U * 0.92 + 0.04)), 0.6));
	const double Ds = V * Dt;
	W.S += Ds;
	// a hop over a stone now and then
	if ((W.Hop.Next -= Ds) <= 0) { W.Hop.H = Rnd(0.15, 0.6); W.Hop.Phase = 0; W.Hop.Next = Rnd(2, 8); }
	if (W.Hop.H > 0) { W.Hop.Phase += Ds / (0.9 + W.Hop.H * 2.5); if (W.Hop.Phase >= 1) W.Hop.H = 0; }
	W.Q = QMul(AxisAngle(W.Axis, Ds / WEED_R), W.Q);
	W.Spin += Ds / WEED_R;
	WeedPlace(W, Area);
}

void FS47NightLife::WeedStep(double Dt, const FS47Cam& Cam, bool bQuiet, bool bCan, bool bFoot, bool bOut)
{
	FS47Truck* Tk = M->World && M->World->bDriving ? M->World->CabTruck() : nullptr;
	for (FArea& A : Areas)
	{
		if (!A.Weed || !A.Weed->bOn) continue;
		FWeed& W = *A.Weed;
		if (A.Id != Here || bOff) { WeedStop(W); continue; }
		const FVector D = W.At - Cam.Pos;
		const bool bSeen = D.Size() < 80 && FVector::DotProduct(D.GetSafeNormal(), Cam.Forward) > 0.45;
		WeedUpdate(W, A.Id, Dt, bSeen);
		// the truck runs it down: it goes under
		if (Tk && W.bOn)
		{
			const FVector Tp = Tk->Group.WorldPosition();
			if (FMath::Sqrt(FMath::Square(W.At.X - Tp.X) + FMath::Square(W.At.Z - Tp.Z)) < 3.2) WeedStop(W);
		}
	}
	if (!bCan || bQuiet || Here.IsEmpty() || !bOut || (!bFoot && !Tk)) return;
	if ((WeedT -= Dt) > 0) return;
	WeedT = TumbleNow() ? Rnd(180, 420) : Rnd(25, 50);
}

bool FS47NightLife::TumbleNow(bool bAnywhere)
{
	FArea* A = Here.IsEmpty() ? nullptr : Find(Here);
	AS47Web* Wb = Web.Get();
	if (!bHaveLast || !A || !A->Weed || !Wb) return false;
	const FVector Cam = Last.Pos;
	const FVector F = FVector(Last.Forward.X, 0, Last.Forward.Z).GetSafeNormal();
	FS47Truck* Tk = M->World && M->World->bDriving ? M->World->CabTruck() : nullptr;
	FS47DriveController* Dc = Tk ? M->World->CabDrive() : nullptr;
	for (int32 k = 0; k < 8; ++k)
	{
		FVector Q, Dir;
		double Back, Len;
		if (Tk && Dc)
		{
			// across the road ahead of the truck, so it is over before the truck comes to it
			const FVector H = FVector(Tk->Group.WorldQuaternion().RotateVector(FVector(0, 0, -1)).X, 0, Tk->Group.WorldQuaternion().RotateVector(FVector(0, 0, -1)).Z).GetSafeNormal();
			Q = Tk->Group.WorldPosition() + H * (30 + FMath::Max(0.0, Dc->Speed) * 2.6 + k * 4);
			if (!OnHighway(A->Id, Q.X, Q.Z) && Dc->Surface.Kind == ES47SurfaceKind::Asphalt) continue;
			Dir = FVector(-H.Z, 0, H.X);
			if (FVector::DotProduct(Dir, WIND) < 0) Dir = -Dir;
			Dir = (Dir + (WIND - Dir) * 0.25).GetSafeNormal();
			Back = 13; Len = 34;
		}
		else
		{
			Q = Cam + F * Rnd(10, 26) + FVector(-F.Z, 0, F.X) * Rnd(-7, 7);
			bool bLamp = false;
			for (const FVector& L : A->LampsW) bLamp |= FMath::Sqrt(FMath::Square(L.X - Q.X) + FMath::Square(L.Z - Q.Z)) < 13;
			const bool bTorch = M->Night && M->Night->Flashlight.IsValid() && M->Night->Flashlight->Intensity() > 1 && FVector::Dist(Cam, Q) < 15;
			if (!bLamp && !bTorch && !bAnywhere) continue;
			Dir = AboutUp(WIND, Rnd(-0.4, 0.4));
			Back = 26; Len = 55;
		}
		// what stands in its way: it comes from behind nothing, and stops against whatever it meets
		double B = 0, E = 0;
		while (B < Back && !Blocked(A->Id, Q.X - Dir.X * (B + 1), Q.Z - Dir.Z * (B + 1))) B += 1;
		if (Blocked(A->Id, Q.X, Q.Z) || B < Back * 0.6) continue;
		while (E < Len - Back && !Blocked(A->Id, Q.X + Dir.X * (E + 1), Q.Z + Dir.Z * (E + 1))) E += 1;
		FWeed& W = *A->Weed;
		// start(from, dir, len, top)
		W.From = Q - Dir * B; W.Dir = FVector(Dir.X, 0, Dir.Z).GetSafeNormal();
		W.S = 0; W.Len = B + E; W.Top = Rnd(4.5, 6.5); W.Rest = 0; W.bOn = true; W.Spin = 0;
		W.Axis = FVector::CrossProduct(FVector(0, 1, 0), W.Dir).GetSafeNormal();
		W.Hop = FWeed::FHop(); W.Hop.Next = Rnd(2, 6);
		W.Q = S47Three::Euler(Rand() * 6.283, Rand() * 6.283, Rand() * 6.283);
		// the material for the place: lit by the lamp set that lights it
		int32 Mat = W.BaseMat;
		if (A->Id == TEXT("saro") && W.FloodMats.Num() > 0 && S47Geo::InRect(S47Geo::MOTEL_RECT(), W.From.X, W.From.Z, -12)) Mat = W.FloodMats[0];
		if (A->Id == TEXT("road"))
		{
			const auto& Tn = S47RoadShape::TOWN();
			const FVector DinerAt(8000 + S47RoadShape::DINER().X, 0, S47RoadShape::DINER().Z);
			if (W.FloodMats.Num() > 0 && W.From.X > ROAD_ORIGIN.X + Tn.West && W.From.X < ROAD_ORIGIN.X + Tn.East && W.From.Z > Tn.Z0 && W.From.Z < Tn.Z1) Mat = W.FloodMats[0];
			else if (W.FloodMats.Num() > 1 && FMath::Sqrt(FMath::Square(W.From.X - DinerAt.X) + FMath::Square(W.From.Z - DinerAt.Z)) < 40) Mat = W.FloodMats[1];
		}
		if (const FS47WebNode* N = Wb->Node(W.Node))
		{
			if (UStaticMeshComponent* Mc = Cast<UStaticMeshComponent>(N->Comp.Get())) if (UMaterialInterface* Mi = Wb->MatAsset(Mat)) Mc->SetMaterial(0, Mi);
		}
		Wb->SetVisible(W.Node, true);
		WeedPlace(W, A->Id);
		WeedArea = Here;
		return true;
	}
	return false;
}

// ---------- dust in the beams ----------

void FS47NightLife::PassBuild(AS47Web* W)
{
	if (!W) return;
	USceneComponent* Root = W->GetRootComponent();
	BeamFx = S47FxPass::Make(W, Root, S47FxPass::BeamDust, TEXT("S47NightBeamDust"));
	bExhaustCar = false;
	if (UNiagaraComponent* CarFx = S47Fx::Make(W, Root, TEXT("/Game/Signal47/FX/NS_S47_CarExhaust.NS_S47_CarExhaust"), TEXT("S47TruckExhaust")))
	{
		ExhaustFx = CarFx;
		bExhaustCar = true;
	}
	else
	{
		ExhaustFx = S47FxPass::Make(W, Root, S47FxPass::Smoke, TEXT("S47TruckExhaust"));
	}
	GravelFx = S47FxPass::Make(W, Root, S47FxPass::Smoke, TEXT("S47TruckGravelDust"));
	if (UNiagaraComponent* Drift = S47Fx::Make(W, Root, TEXT("/Game/Signal47/FX/NS_S47_DesertDrift.NS_S47_DesertDrift"), TEXT("S47FreeformDesertDrift")))
	{
		Drift->SetVariableVec3(TEXT("User.Extent"), FVector(1200.f, 1200.f, 140.f));
		Drift->SetVariableLinearColor(TEXT("User.Color"), FLinearColor(0.84f, 0.72f, 0.56f, 0.14f));
		DriftFx = Drift;
	}
}

void FS47NightLife::Beams(double Dt, const FS47Cam& Cam, bool bOn, bool bLow, bool bOut)
{
	if (!M) return;
	// the flashlight's: a box round the near part of its beam, where the dust shows
	USpotLightComponent* L = M->Night && M->Night->Flashlight.IsValid() ? M->Night->Flashlight->Light() : nullptr;
	const double Full = 40 * 1.6;   // (L.userData.full: 40 FLASH_GAIN with the cookie)
	const double K = L ? M->Night->Flashlight->Intensity() / Full : 0;
	auto Show = [](FMotes& Mo, bool bV) { if (Mo.Mesh.IsValid() && Mo.Mesh->IsVisible() != bV) Mo.Mesh->SetVisibility(bV); };
	auto V4 = [](const FVector& V) { return FLinearColor(float(V.X), float(V.Y), float(V.Z), 0); };
	// NIAGARA-PASS-20261116: with NS_S47_BeamDust the lamp's dust is Niagara's, and the mote box stays hidden
	UNiagaraComponent* BeamC = BeamFx.Get();
	if (BeamC)
	{
		const bool bLamp = bOn && L && K > 0.01;
		if (bLamp)
		{
			const S47Weather::FLive& Wx = S47Weather::Live();
			const double SandK = bOut && Wx.bOn ? FMath::Clamp(Wx.Dust * 1.5, 0.0, 1.0) : 0.0;
			const FVector Gale = Wx.bOn ? FVector(Wx.DirX, 0, Wx.DirZ) * (Wx.Mph * 0.447 * 0.6) : FVector::ZeroVector;
			const FVector Drift = bOut ? WIND * 0.35 + Gale * SandK : FVector(0.01, 0.006, -0.004);
			// the lit part of the beam: some fourteen metres, inside the cookie's corona (Beam * 1.12, as the motes' Cos)
			const double Cone = FMath::Atan(0.85 * FMath::Tan(0.4)) * 1.12, Len = 1400;
			const FLinearColor BeamTint = (M->Night && M->Night->Flashlight && M->Night->Flashlight->IsUvLit())
				? FLinearColor(0.55f, 0.25f, 1.0f) : FLinearColor(1.f, .9f, .75f);
			BeamC->SetWorldLocationAndRotation(L->GetComponentLocation(), L->GetComponentRotation());
			S47FxPass::Apply(BeamC, S47FxPass::BeamFrame(Len, Len * FMath::Tan(Cone), K, SandK, S47Three::DirToUE(Drift) * 100, bLow ? S47FxPass::ETier::Low : S47FxPass::Tier(M), BeamTint));
			if (!BeamC->IsActive()) BeamC->Activate(true);
		}
		else if (BeamC->IsActive()) S47FxPass::Apply(BeamC, S47FxPass::BeamFrame(1400, 500, 0, 0, FVector::ZeroVector, S47FxPass::ETier::High, FLinearColor::Black));
	}
	Show(Flash, !BeamC && bOn && K > 0.01);
	if (!BeamC && bOn && K > 0.01 && Flash.Mid.IsValid())
	{
		UMaterialInstanceDynamic* D = Flash.Mid.Get();
		const FVector Center = Cam.Pos + Cam.Forward * 1.6;
		Flash.Mesh->SetWorldLocation(S47Three::ToUE(Center));
		D->SetScalarParameterValue(TEXT("Time"), float(T));
		D->SetScalarParameterValue(TEXT("Lines"), float(Lines));
		D->SetVectorParameterValue(TEXT("Center"), V4(Center));
		D->SetVectorParameterValue(TEXT("BeamPos0"), V4(S47Three::ToThree(L->GetComponentLocation())));
		const FVector Fd = L->GetForwardVector();
		D->SetVectorParameterValue(TEXT("BeamDir0"), V4(FVector(Fd.X, Fd.Z, Fd.Y)));
		D->SetVectorParameterValue(TEXT("BeamK"), FLinearColor(float(K), 0, 0, 0));
		// (the flashlight's beam inside its cookie's corona, core/Flashlight.ts userData.cone)
		const double Beam = FMath::Atan(0.85 * FMath::Tan(0.4));
		D->SetVectorParameterValue(TEXT("Cos"), FLinearColor(float(FMath::Cos(Beam * 1.12)), float(FMath::Cos(Beam * 0.6)), 0, 0));
		D->SetScalarParameterValue(TEXT("Fall"), 0.12f); D->SetScalarParameterValue(TEXT("Size"), 0.02f); D->SetScalarParameterValue(TEXT("Head"), 0.f); D->SetScalarParameterValue(TEXT("Near"), 0.8f);
		D->SetScalarParameterValue(TEXT("Puff"), 2.f);
		// out in the open a breeze carries it (and a few gnats); indoors it hangs in the air
		// (WEATHER-20261108: in blowing sand the beam is full of it, streaming with the wind)
		const S47Weather::FLive& Wx = S47Weather::Live();
		const double SandK = Wx.bOn ? FMath::Clamp(Wx.Dust * 1.5, 0.0, 1.0) : 0.0;
		const FVector Gale = Wx.bOn ? FVector(Wx.DirX, 0, Wx.DirZ) * (Wx.Mph * 0.447 * 0.6) : FVector::ZeroVector;
		if (bOut) { Flash.Drift(Dt, WIND * 0.35 + Gale * SandK); D->SetScalarParameterValue(TEXT("Wobble"), float(0.05 + 0.2 * SandK)); D->SetScalarParameterValue(TEXT("Density"), float((bLow ? 0.375 : 0.75) + (bLow ? 0.125 : 0.25) * SandK)); }
		else { Flash.Drift(Dt, FVector(0.01, 0.006, -0.004)); D->SetScalarParameterValue(TEXT("Wobble"), 0.09f); D->SetScalarParameterValue(TEXT("Density"), bLow ? 0.5f : 1.f); }
		D->SetVectorParameterValue(TEXT("Col"), FLinearColor(1.6f, 0.9f * 1.6f, 0.75f * 1.6f, 0));
	}
	// the truck's headlights: on gravel and dirt fine specks of the dust it raises; when it slows and
	// stops the cloud it trails catches up with it and hangs in the near part of the beam, and settles
	FS47Truck* Tk = M->World && M->World->bDriving ? M->World->CabTruck() : nullptr;
	FS47DriveController* Dc = Tk ? M->World->CabDrive() : nullptr;
	const bool bLoose = Tk && Dc && Dc->Surface.Kind != ES47SurfaceKind::Asphalt;
	const double Sp = Tk && Dc ? FMath::Abs(Dc->Speed) : 0;
	// SLOPE-STOP-20261123 (s47.drive.SlopeFeel): wheels spinning on a bank too steep to climb throw dirt as if driven (the tread's speed),
	// and it hangs thick in the beam; with nothing spinning Tread is Sp and all is as before
	const double Tread = Tk && Dc ? Dc->WheelSpeed() : 0, Spun = Tk && Dc ? Dc->Spin() : 0;
	const double Want = bLoose ? FMath::Clamp(Tread / 10, 0.0, 1.0) : 0;
	Specks += (Want - Specks) * FMath::Min(1.0, Dt * (Want > Specks ? 0.8 : 0.3));
	const double Slowing = Dt > 0 && Tk ? FMath::Max(0.0, LastSpeed - Sp) : 0;
	LastSpeed = Sp;
	Cloud = FMath::Clamp(Cloud + (bLoose ? Slowing * 0.11 * FMath::Min(1.0, Specks * 1.5 + 0.3) + (Spun > 0 ? Spun * Dt * 0.3 : 0.0) : 0) - Dt * 0.09 * (0.4 + Cloud), 0.0, 1.0);
	if (!Tk) Cloud = 0;
	// NIAGARA-PASS-20261116: the exhaust while the truck is driven, and the dust off its back wheels on dirt (world space: it hangs
	// behind the truck and drifts off, lit by what lights the land)
	if (UNiagaraComponent* C = ExhaustFx.Get())
	{
		if (Tk && bOn)
		{
			const FQuat Gq = Tk->Group.WorldQuaternion();
			C->SetWorldLocation(S47Three::ToUE(Tk->Group.LocalToWorld(FVector(0.6, 0.32, 2.55))));
			if (bExhaustCar)
			{
				const FVector BackUE = S47Three::DirToUE(Gq.RotateVector(FVector(0, -0.2, 1)).GetSafeNormal());
				C->SetVariableFloat(TEXT("User.Rate"), bLow ? 5.f : (Sp > 1.0 ? 11.f : 7.f));
				C->SetVariableVec3(TEXT("User.Velocity"), BackUE * 95.0 + FVector(0.0, 0.0, 16.0));
				C->SetVariableLinearColor(TEXT("User.Color"), FLinearColor(0.78f, 0.80f, 0.84f, 0.19f));
			}
			else
			{
				S47FxPass::FSmoke S = S47FxPass::Exhaust(Sp, bLow ? S47FxPass::ETier::Low : S47FxPass::Tier(M));
				S.Velocity = S47Three::DirToUE(Gq.RotateVector(FVector(0, -0.2, 1)).GetSafeNormal()) * 60;
				S47FxPass::Apply(C, S47FxPass::SmokeFrame(S));
			}
			if (!C->IsActive()) C->Activate(true);
		}
		else if (C->IsActive())
		{
			if (bExhaustCar) C->SetVariableFloat(TEXT("User.Rate"), 0.f);
			else S47FxPass::Apply(C, S47FxPass::SmokeFrame(S47FxPass::FSmoke{ 0.f }));
			C->DeactivateImmediate();
		}
	}
	if (UNiagaraComponent* C = DriftFx.Get())
	{
		const bool bFieldOut = bOn && bOut && M->World != nullptr && M->World->Area != TEXT("diner") && M->World->Area != TEXT("saro");
		if (bFieldOut)
		{
			const S47Weather::FLive& Wx = S47Weather::Live();
			const double Wind = Wx.bOn ? FMath::Max(0.25, Wx.Wind) : 0.25;
			const S47FxPass::ETier Tier = bLow ? S47FxPass::ETier::Low : S47FxPass::Tier(M);
			const double TierScale = Tier == S47FxPass::ETier::Low ? 0.35 : Tier == S47FxPass::ETier::Medium ? 0.65 : 0.90;
			const FVector WindDir = Wx.bOn && (FMath::Abs(Wx.DirX) + FMath::Abs(Wx.DirZ) > 0.01)
				? S47Three::DirToUE(FVector(Wx.DirX, 0.0, Wx.DirZ)).GetSafeNormal()
				: FVector(0.45, 0.89, 0.0);
			C->SetWorldLocation(S47Three::ToUE(Cam.Pos + FVector(0, -0.4, 0)));
			C->SetVariableFloat(TEXT("User.Rate"), float((10.0 + 20.0 * Wind) * TierScale));
			C->SetVariableVec3(TEXT("User.Wind"), WindDir * (75.0 + 125.0 * Wind) + FVector(0.0, 0.0, 5.0));
			if (!C->IsActive()) C->Activate(true);
		}
		else if (C->IsActive())
		{
			C->SetVariableFloat(TEXT("User.Rate"), 0.f);
			C->DeactivateImmediate();
		}
	}
	if (UNiagaraComponent* C = GravelFx.Get())
	{
		if (Tk && bOn && bLoose)
		{
			const FQuat Gq = Tk->Group.WorldQuaternion();
			C->SetWorldLocation(S47Three::ToUE(Tk->Group.LocalToWorld(FVector(0, 0.15, 1.7))));
			const FVector Back = S47Three::DirToUE(Gq.RotateVector(FVector(0, 0, 1)));
			S47FxPass::Apply(C, S47FxPass::SmokeFrame(S47FxPass::Gravel(Tread, true, Back, bLow ? S47FxPass::ETier::Low : S47FxPass::Tier(M))));
			if (!C->IsActive()) C->Activate(true);
		}
		else if (C->IsActive()) { S47FxPass::Apply(C, S47FxPass::SmokeFrame(S47FxPass::FSmoke{ 0.f })); C->Deactivate(); }
	}
	const bool bHead = bOn && Tk && Tk->Beam() > 0.01;
	Show(Head, bHead);
	if (bHead && Head.Mid.IsValid())
	{
		UMaterialInstanceDynamic* D = Head.Mid.Get();
		const FQuat Gq = Tk->Group.WorldQuaternion();
		const FVector Gp = Tk->Group.WorldPosition(), Fw = Gq.RotateVector(FVector(0, 0, -1));
		FVector Center = Gp + Fw * 15; Center.Y = Gp.Y + 1.9;
		Head.Mesh->SetWorldLocation(S47Three::ToUE(Center));
		D->SetScalarParameterValue(TEXT("Time"), float(T));
		D->SetScalarParameterValue(TEXT("Lines"), float(Lines));
		D->SetVectorParameterValue(TEXT("Center"), V4(Center));
		const FVector Down = Gq.RotateVector(FVector(0, -0.05, -1).GetSafeNormal());
		D->SetVectorParameterValue(TEXT("BeamPos0"), V4(Tk->Group.LocalToWorld(FVector(-0.62, 0.85, -2.45))));
		D->SetVectorParameterValue(TEXT("BeamPos1"), V4(Tk->Group.LocalToWorld(FVector(0.62, 0.85, -2.45))));
		D->SetVectorParameterValue(TEXT("BeamDir0"), V4(Down));
		D->SetVectorParameterValue(TEXT("BeamDir1"), V4(Down));
		D->SetVectorParameterValue(TEXT("BeamK"), FLinearColor(float(Tk->Beam()), float(Tk->Beam()), 0, 0));
		// (the pool on the road is about its width a dozen metres out: a cone of 12 degrees)
		D->SetVectorParameterValue(TEXT("Cos"), FLinearColor(float(FMath::Cos(0.21)), float(FMath::Cos(0.09)), 0, 0));
		D->SetScalarParameterValue(TEXT("Head"), 1.f); D->SetScalarParameterValue(TEXT("Near"), 0.8f); D->SetScalarParameterValue(TEXT("Fall"), 0.004f);
		const double C = Cloud, S = Specks;
		// (WEATHER-20261108: the headlights full of blowing sand, on the road too)
		const S47Weather::FLive& Wx = S47Weather::Live();
		const double SandK = Wx.bOn ? FMath::Clamp(Wx.Dust * 1.4, 0.0, 1.0) : 0.0;
		const double Dens = FMath::Min(1.0, FMath::Max(0.04, 0.22 * S + 0.7 * C) + 0.75 * SandK);
		D->SetScalarParameterValue(TEXT("Density"), float(bLow ? Dens * 0.5 : Dens));
		D->SetScalarParameterValue(TEXT("Size"), 0.03f);
		D->SetScalarParameterValue(TEXT("Puff"), float(1 - 0.16 * C)); D->SetScalarParameterValue(TEXT("PuffSize"), 2.f); D->SetScalarParameterValue(TEXT("PuffA"), 0.13f);
		D->SetScalarParameterValue(TEXT("Wobble"), float(0.12 + 0.2 * C));
		FVector Dv = WIND * 0.6 + Fw * (1.2 * C); Dv.Y = 0.1 * C;
		if (SandK > 0) Dv += FVector(Wx.DirX, 0, Wx.DirZ) * (Wx.Mph * 0.447 * 0.6 * SandK);
		Head.Drift(Dt, Dv);
		D->SetVectorParameterValue(TEXT("Col"), FLinearColor(float(1 - 0.3 * C), float(0.9 * (1 - 0.3 * C)), float(0.72 * (1 - 0.3 * C)), 0));
	}
}

void FS47NightLife::Weather(double Dt, const FS47Cam& Cam, bool bOn, bool bLow, bool bOut, double Dawn)
{
	// WEATHER-20261108: what the day's weather puts in the air round the eye, out in the open and in the cab (S47Weather::Live)
	const S47Weather::FLive& Wx = S47Weather::Live();
	auto Show = [](FMotes& Mo, bool bV) { if (Mo.Mesh.IsValid() && Mo.Mesh->IsVisible() != bV) Mo.Mesh->SetVisibility(bV); };
	auto V4 = [](const FVector& V) { return FLinearColor(float(V.X), float(V.Y), float(V.Z), 0); };
	const double Day = FMath::Clamp(Dawn, 0.0, 1.0);
	const FVector Blow = FVector(Wx.DirX, 0, Wx.DirZ) * (Wx.Mph * 0.447);
	// Every mote lit alike (the cone wide open, no falloff), brighter toward where the eye looks: the motes' own shader, as the beams
	// use it, with the day for its light.
	auto Common = [&](UMaterialInstanceDynamic* D, const FVector& Center, double K)
	{
		D->SetScalarParameterValue(TEXT("Time"), float(T));
		D->SetScalarParameterValue(TEXT("Lines"), float(Lines));
		D->SetVectorParameterValue(TEXT("Center"), V4(Center));
		D->SetVectorParameterValue(TEXT("BeamPos0"), V4(Cam.Pos));
		D->SetVectorParameterValue(TEXT("BeamDir0"), V4(Cam.Forward));
		D->SetVectorParameterValue(TEXT("BeamK"), FLinearColor(float(K), 0, 0, 0));
		D->SetVectorParameterValue(TEXT("Cos"), FLinearColor(-2.f, -1.5f, 0, 0));
		D->SetScalarParameterValue(TEXT("Fall"), 0.f); D->SetScalarParameterValue(TEXT("Head"), 0.f);
	};
	// the sand: streaming past with the wind, a few soft puffs of it low down; by night only a little shows (the beams have theirs).
	// M5 critic 3: indoors it streams past the windows: the box further out and nothing within a few metres of the eye (the walls hide
	// the rest), no puffs.
	const bool bIndoors = bOn && !bOut && M->Mode == US47Main::EMode::Play;
	const double SandK = bOn && (bOut || bIndoors) && Wx.bOn ? FMath::Clamp(Wx.Dust, 0.0, 1.0) : 0.0;
	Show(Sand, SandK > 0.02);
	if (SandK > 0.02 && Sand.Mid.IsValid())
	{
		UMaterialInstanceDynamic* D = Sand.Mid.Get();
		FVector Center = Cam.Pos + Cam.Forward * (bOut ? 9 : 15); Center.Y = Cam.Pos.Y - 0.6;
		Sand.Mesh->SetWorldLocation(S47Three::ToUE(Center));
		Common(D, Center, FMath::Lerp(0.06, 0.55, Day));
		// at night the lamp lights the sand streaming through its beam (the shader's own cone, as the beam's dust has it)
		USpotLightComponent* Lamp = M->Night && M->Night->Flashlight.IsValid() ? M->Night->Flashlight->Light() : nullptr;
		const double LampK = Lamp ? M->Night->Flashlight->Intensity() / (40 * 1.6) : 0.0;
		if (Day < 0.3 && LampK > 0.01)
		{
			const double Beam = FMath::Atan(0.85 * FMath::Tan(0.4));
			const FVector Fd = Lamp->GetForwardVector();
			D->SetVectorParameterValue(TEXT("BeamPos0"), V4(S47Three::ToThree(Lamp->GetComponentLocation())));
			D->SetVectorParameterValue(TEXT("BeamDir0"), V4(FVector(Fd.X, Fd.Z, Fd.Y)));
			D->SetVectorParameterValue(TEXT("BeamK"), FLinearColor(float(1.4 * LampK), 0, 0, 0));
			D->SetVectorParameterValue(TEXT("Cos"), FLinearColor(float(FMath::Cos(Beam * 1.15)), float(FMath::Cos(Beam * 0.55)), 0, 0));
			D->SetScalarParameterValue(TEXT("Fall"), 0.02f);
		}
		D->SetScalarParameterValue(TEXT("Near"), bOut ? 0.35f : 6.f);
		// M5 sweep 2: fine grains in streaks along the wind, no soft round puffs (they read as bubbles)
		D->SetScalarParameterValue(TEXT("Size"), 0.011f);
		D->SetScalarParameterValue(TEXT("Puff"), 2.f); D->SetScalarParameterValue(TEXT("PuffA"), 0.f);
		D->SetScalarParameterValue(TEXT("Wobble"), float(0.05 + 0.08 * Wx.Wind)); // (a row wobbles as one; much of it would bend the streaks into dots)
		D->SetScalarParameterValue(TEXT("Density"), float(bLow ? SandK * 0.5 : SandK));
		FVector Dv = Blow; Dv.Y = 0.25 * FMath::Sin(T * 0.7);
		Streaks(Sand, FVector(Blow.X, 0, Blow.Z).IsNearlyZero() ? FVector(Wx.DirX, 0, Wx.DirZ) : FVector(Blow.X, 0, Blow.Z));
		Sand.Drift(Dt, Dv);
		D->SetVectorParameterValue(TEXT("Col"), FLinearColor(.95f, .76f, .52f, 0));
	}
	// a shower: drops falling past, slanting with the wind (M5 critic 3: enough to be seen, and past the windows from indoors)
	const double RainK = bOn && (bOut || bIndoors) && Wx.bOn ? FMath::Clamp(Wx.Rain, 0.0, 1.0) : 0.0;
	Show(Drops, RainK > 0.02);
	if (RainK > 0.02 && Drops.Mid.IsValid())
	{
		UMaterialInstanceDynamic* D = Drops.Mid.Get();
		FVector Center = Cam.Pos + Cam.Forward * (bOut ? 4 : 11); Center.Y = Cam.Pos.Y + 1.5;
		Drops.Mesh->SetWorldLocation(S47Three::ToUE(Center));
		Common(D, Center, FMath::Lerp(0.1, 0.7, Day));
		D->SetScalarParameterValue(TEXT("Near"), bOut ? 0.3f : 5.f);
		D->SetScalarParameterValue(TEXT("Size"), 0.006f);
		D->SetScalarParameterValue(TEXT("Puff"), 2.f);
		D->SetScalarParameterValue(TEXT("Wobble"), 0.01f);
		D->SetScalarParameterValue(TEXT("Density"), float((bLow ? 0.4 : 0.8) * RainK));
		FVector Dv = Blow * 0.3; Dv.Y = -7.5;
		Streaks(Drops, Dv);
		Drops.Drift(Dt, Dv);
		D->SetVectorParameterValue(TEXT("Col"), FLinearColor(.75f, .8f, .86f, 0));
	}
}
