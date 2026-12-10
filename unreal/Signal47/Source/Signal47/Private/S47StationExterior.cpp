#include "S47StationExterior.h"
#include "S47OneStation.h"

#include "Components/RectLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47Main.h"
#include "S47Props.h"
#include "S47Three.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47StationExterior, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47StationExteriorLocal
{
	const TCHAR* CanopyId = TEXT("gasCanopyTubes");
	const TCHAR* SignId = TEXT("gasSignFaces");
	const TCHAR* MasterName = TEXT("s47.look.GasPhoto");

	TAutoConsoleVariable<float> CvCanopy(TEXT("s47.look.GasPhoto.Canopy"), 1.f,
		TEXT("LOOK-PLAN L-04 (times s47.look.GasPhoto): the Caliche gas station's canopy lamps warm white instead of sodium orange at the same luminance, pools under the canopy (the soft fill down, the main tube's barn doors in), their own scattering thinner (gas_look.json photo.exterior.canopy), 0..1; 0: exactly as d312. The global fog, the fog pockets and the star sky are not touched."));
	TAutoConsoleVariable<float> CvNeon(TEXT("s47.look.GasPhoto.Neon"), 1.f,
		TEXT("LOOK-PLAN L-07 (times s47.look.GasPhoto): the roadside sign's neon lights its box, the pole and the ground red and blue, the DIESEL tube flutters faintly, the price board dimmed to old yellowed plastic (gas_look.json photo.exterior.neon), 0..1; 0: exactly as d312."));

	// The shared master: whoever defines it first. Another module's TAutoConsoleVariable is registered at load, before any step, and
	// is found; if none does, it is registered here, once.
	IConsoleVariable* Master()
	{
		static IConsoleVariable* Found = nullptr;
		if (!Found)
		{
			Found = IConsoleManager::Get().FindConsoleVariable(MasterName);
			if (!Found) Found = IConsoleManager::Get().RegisterConsoleVariable(MasterName, 1.f,
				TEXT("LOOK-PLAN (night 7-8 Dec): the Caliche gas station and its shop as a 1986 photograph, master 0..1 (each item has its own s47.look.GasPhoto.<item>); 0: exactly as d312."), ECVF_Default);
		}
		return Found;
	}
	double Unit(float V) { return FMath::IsFinite(V) ? FMath::Clamp(double(V), 0.0, 1.0) : 0.0; }
	double MasterK() { const IConsoleVariable* V = Master(); return V ? Unit(V->GetFloat()) : 1.0; }
	bool IsCalicheAAA()
	{
		static IConsoleVariable* V = nullptr;
		if (!V) V = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.CalicheAAA"));
		return !V || V->GetInt() != 0;
	}

	FString LookPath() { return FPaths::ProjectConfigDir() / TEXT("Props") / TEXT("gas_look.json"); }
	FString TownPath() { return FPaths::ProjectConfigDir() / TEXT("Props") / TEXT("town.json"); }
	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double Default) { double D; return O->TryGetNumberField(K, D) ? D : Default; }
	bool Vec3(const TSharedPtr<FJsonObject>& O, const TCHAR* K, FVector& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!O->TryGetArrayField(K, A) || A->Num() != 3) return false;
		const FVector V((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber());
		if (V.ContainsNaN()) return false;
		Out = V;
		return true;
	}
	void Nums(const TSharedPtr<FJsonObject>& O, const TCHAR* K, TArray<double>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!O->TryGetArrayField(K, A)) return;
		Out.Reset();
		for (const TSharedPtr<FJsonValue>& V : *A) Out.Add(V.IsValid() ? V->AsNumber() : -1.0);
	}
	void ReadWash(const TSharedPtr<FJsonObject>& O, S47StationExterior::FWash& W)
	{
		Vec3(O, TEXT("at"), W.At);
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (O->TryGetArrayField(TEXT("size"), A) && A->Num() == 2) W.Size = FVector2D((*A)[0]->AsNumber(), (*A)[1]->AsNumber());
		Vec3(O, TEXT("colour"), W.Colour);
		W.Lumens = Num(O, TEXT("lumens"), W.Lumens);
		W.ReachM = Num(O, TEXT("reach_m"), W.ReachM);
	}
	FString V3(const FVector& V) { return FString::Printf(TEXT("%.3f %.3f %.3f"), V.X, V.Y, V.Z); }
	FLinearColor Lin(const FVector& V) { return FLinearColor(float(V.X), float(V.Y), float(V.Z)); }
	FLinearColor LerpColour(const FLinearColor& A, const FLinearColor& B, double K) { return FLinearColor(FMath::Lerp(A.R, B.R, float(K)), FMath::Lerp(A.G, B.G, float(K)), FMath::Lerp(A.B, B.B, float(K)), A.A); }
	double Hash(double X) { return FMath::Frac(FMath::Sin(X * 12.9898) * 43758.5453); }

	// town.json's gasCanopyTubes lamps' own "haze" (AddLit's default .4): the scattering they had before anything raised it
	TArray<float> FileHazes()
	{
		TArray<float> Out;
		FString Text;
		TSharedPtr<FJsonObject> J;
		if (!FFileHelper::LoadFileToString(Text, *TownPath()) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) return Out;
		const TArray<TSharedPtr<FJsonValue>>* Props = nullptr;
		if (!J->TryGetArrayField(TEXT("props"), Props)) return Out;
		for (const TSharedPtr<FJsonValue>& P : *Props)
		{
			const TSharedPtr<FJsonObject> O = P.IsValid() ? P->AsObject() : nullptr;
			FString Id;
			if (!O.IsValid() || !O->TryGetStringField(TEXT("id"), Id) || Id != CanopyId) continue;
			const TSharedPtr<FJsonObject>* Lit = nullptr;
			const TArray<TSharedPtr<FJsonValue>>* Lights = nullptr;
			if (!O->TryGetObjectField(TEXT("lit"), Lit) || !(*Lit)->TryGetArrayField(TEXT("lights"), Lights)) return Out;
			for (const TSharedPtr<FJsonValue>& L : *Lights) Out.Add(float(L.IsValid() && L->AsObject().IsValid() ? Num(L->AsObject(), TEXT("haze"), .4) : .4));
			return Out;
		}
		return Out;
	}

	// A prop's rect lamps (S47Props::AddLit's "PropLit<n>_<lamp>", attached to its mesh), by lamp index
	TArray<TWeakObjectPtr<URectLightComponent>> LampsOf(UStaticMeshComponent* C)
	{
		TArray<TWeakObjectPtr<URectLightComponent>> Out;
		if (!C) return Out;
		for (USceneComponent* Child : C->GetAttachChildren())
		{
			URectLightComponent* R = Cast<URectLightComponent>(Child);
			if (!R || !R->GetName().StartsWith(TEXT("PropLit"))) continue;
			FString Left, Right;
			if (!R->GetName().Split(TEXT("_"), &Left, &Right, ESearchCase::CaseSensitive, ESearchDir::FromEnd) || !Right.IsNumeric()) continue;
			const int32 I = FCString::Atoi(*Right);
			if (I < 0 || I > 63) continue;
			if (Out.Num() <= I) Out.SetNum(I + 1);
			Out[I] = R;
		}
		return Out;
	}

	struct FKeep
	{
		TWeakObjectPtr<URectLightComponent> Light;
		float Reach = 0.f, Barn = 88.f, BarnLength = 10.f, Haze = .4f;
		float HazeSet = -1.f; // what this module wrote last (-1: never): written again only when it changes
		bool bCanopySide = false; // PHOTO-R3: a sign face light shining toward the canopy
	};
	struct FMat
	{
		TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
		FLinearColor Base = FLinearColor::Black; // its parent's EmissiveFactor: what S47Props scales by the flood's level
	};
	struct FState
	{
		TWeakObjectPtr<UStaticMeshComponent> Canopy, Sign;
		S47StationExterior::FConfig Cfg = S47StationExterior::FConfig::Defaults();
		bool bRead = false;
		TArray<FKeep> CanopyLamps, SignLamps;
		double CanopyApplied = -1, NeonApplied = -1;
		int32 AAAApplied = -1;
		FMat Panel, Blue;
		TWeakObjectPtr<URectLightComponent> WashRed, WashBlue;
		TWeakObjectPtr<URectLightComponent> CanopyFasciaEast, CanopyFasciaSouth;
		bool bNeonLive = false; // the per-frame part ran last frame (going back to 0 writes S47Props' values once)
	};
	FState& State() { static FState S; return S; }

	void ReadConfig(FState& S)
	{
		FString Why;
		const bool bOk = S47StationExterior::ReadFile(S.Cfg, &Why);
		const FString From = bOk ? FString(TEXT("read from gas_look.json photo.exterior")) : FString::Printf(TEXT("defaults (%s)"), *Why);
		if (!S.bRead) UE_LOG(LogS47StationExterior, Display, TEXT("S47: station look: forecourt config %s"), *From);
		S.bRead = true;
	}

	void LogParams(const FMat& Mt, const TCHAR* What)
	{
		const UMaterialInstanceDynamic* Mid = Mt.Mid.Get();
		if (!Mid) { UE_LOG(LogS47StationExterior, Warning, TEXT("S47: station look: neon %s material not found on %s (left as it is)"), What, SignId); return; }
		TArray<FMaterialParameterInfo> Infos;
		TArray<FGuid> Ids;
		Mid->GetAllVectorParameterInfo(Infos, Ids);
		FString Names;
		for (const FMaterialParameterInfo& I : Infos) Names += (Names.IsEmpty() ? TEXT("") : TEXT(", ")) + I.Name.ToString();
		UE_LOG(LogS47StationExterior, Display, TEXT("S47: station look: neon %s material %s (parent %s), vector parameters [%s], EmissiveFactor as imported %.3f %.3f %.3f"),
			What, *Mid->GetName(), Mid->Parent ? *Mid->Parent->GetName() : TEXT("none"), *Names, Mt.Base.R, Mt.Base.G, Mt.Base.B);
	}

	void GatherCanopy(FState& S, UStaticMeshComponent* C)
	{
		S.Canopy = C;
		S.CanopyApplied = -1;
		S.CanopyLamps.Reset();
		S.CanopyFasciaEast.Reset();
		S.CanopyFasciaSouth.Reset();
		const TArray<float> Hazes = FileHazes();
		const TArray<TWeakObjectPtr<URectLightComponent>> Lamps = LampsOf(C);
		for (int32 I = 0; I < Lamps.Num(); ++I)
		{
			FKeep K;
			K.Light = Lamps[I];
			if (const URectLightComponent* R = Lamps[I].Get())
			{
				K.Reach = R->AttenuationRadius; K.Barn = R->BarnDoorAngle; K.BarnLength = R->BarnDoorLength;
				K.Haze = Hazes.IsValidIndex(I) ? Hazes[I] : R->VolumetricScatteringIntensity;
			}
			S.CanopyLamps.Add(K);
		}
		const S47StationExterior::FCanopy& Cn = S.Cfg.Canopy;
		FString Each;
		for (int32 I = 0; I < S.CanopyLamps.Num(); ++I)
		{
			const FKeep& K = S.CanopyLamps[I];
			float G1 = 1.f;
			FLinearColor C1;
			S47StationExterior::CanopyLamp(Cn, I, 1.0, FLinearColor(1.f, .68f, .36f), G1, C1);
			const double Barn1 = Cn.Barn.IsValidIndex(I) && Cn.Barn[I] >= 0 ? Cn.Barn[I] : K.Barn;
			Each += FString::Printf(TEXT(" [%d: gain 1 -> %.2f, barn %.0f -> %.0f, haze %.2f -> %.2f]"), I, G1, K.Barn, Barn1, K.Haze, K.Haze * Cn.HazeScale);
		}
		UE_LOG(LogS47StationExterior, Display, TEXT("S47: station look: canopy %s has %d lamps (town.json hazes %d); at 0 the file's, at 1 colour %s%s%s, glow tint %s"),
			CanopyId, S.CanopyLamps.Num(), Hazes.Num(), *V3(Cn.Colour), Cn.bKeepLuminance ? TEXT(" (luminance kept)") : TEXT(""), *Each, *V3(Cn.GlowTint));
	}

	void GatherSign(FState& S, UStaticMeshComponent* C)
	{
		S.Sign = C;
		S.NeonApplied = -1;
		S.bNeonLive = false;
		S.SignLamps.Reset();
		for (const TWeakObjectPtr<URectLightComponent>& L : LampsOf(C))
		{
			FKeep K;
			K.Light = L;
			if (const URectLightComponent* R = L.Get())
			{
				K.Reach = R->AttenuationRadius; K.Haze = R->VolumetricScatteringIntensity;
				K.bCanopySide = S47StationExterior::FacesCanopy(R->GetRelativeLocation(), R->GetRelativeRotation().Vector());
			}
			S.SignLamps.Add(K);
		}
		S.Panel = FMat();
		S.Blue = FMat();
		for (int32 I = 0; I < C->GetNumMaterials(); ++I)
		{
			UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(C->GetMaterial(I));
			if (!Mid || !Mid->Parent) continue;
			const FString Name = Mid->Parent->GetName();
			FMat* Into = Name.Contains(TEXT("RoadPricePanel")) ? &S.Panel : Name.Contains(TEXT("RoadNeonBlue")) ? &S.Blue : nullptr;
			if (!Into) continue;
			FLinearColor F;
			if (!Mid->Parent->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveFactor")), F)) continue;
			Into->Mid = Mid;
			Into->Base = F;
		}
		LogParams(S.Panel, TEXT("price board"));
		LogParams(S.Blue, TEXT("DIESEL"));
		const S47StationExterior::FNeon& N = S.Cfg.Neon;
		FString Sides;
		for (int32 I = 0; I < S.SignLamps.Num(); ++I)
			Sides += FString::Printf(TEXT(" %d %s %.1f m;"), I, S.SignLamps[I].bCanopySide ? TEXT("toward the canopy, to") : TEXT("away, to"),
				S47StationExterior::FaceReachCm(N, S.SignLamps[I].Reach, S.SignLamps[I].bCanopySide, 1.0) / 100.0);
		UE_LOG(LogS47StationExterior, Display, TEXT("S47: station look: neon r3: face lamps at 1:%s the canopy's end fascia %.2f m from the sign's faces (gas_look.json photo.exterior.neon.canopy_side_reach_m %.1f)"),
			Sides.IsEmpty() ? TEXT(" none;") : *Sides, S47StationExterior::FasciaDistanceM(FVector(1.456, 6.78, -22.627)), N.CanopySideReachM);
		UE_LOG(LogS47StationExterior, Display, TEXT("S47: station look: neon %s has %d face lamps; at 0 the file's, at 1 faces x%.2f to %.1f m, red wash %.0f lm, blue wash %.0f lm, DIESEL flutter %.2f, price board glow x%.2f tint %s"),
			SignId, S.SignLamps.Num(), N.FaceGain, N.FaceReachM, N.Red.Lumens, N.Blue.Lumens, N.FlutterDepth, N.PanelGlow, *V3(N.PanelTint));
	}

	void ApplyCanopy(FState& S, double K)
	{
		const S47StationExterior::FCanopy& Cn = S.Cfg.Canopy;
		const FLinearColor Tint = LerpColour(FLinearColor::White, Lin(Cn.GlowTint), K);
		// LAMP-HEADS-20261126: M_TubeLens + emissive_tint + GlowTint settles near 0.80 linear at GlowGain 1 (below night BloomThreshold 1.14);
		// 3.6 brings lit canopy tubes (~2.88 HDR, matching M_CalicheLift_CanopySignLit) above threshold while dead tubes stay below it and outages/daytime remain 0.
		const float GlowGain = float(FMath::Lerp(1.0, 3.6, K));
		int32 Index = 0;
		AS47Props::SetLitLook(CanopyId, GlowGain, Tint, [&Cn, &Index, K](const FVector&, const FVector&, const FLinearColor& FileColour, float& Gain, FLinearColor& Colour)
		{
			S47StationExterior::CanopyLamp(Cn, Index++, K, FileColour, Gain, Colour);
		});
		for (int32 I = 0; I < S.CanopyLamps.Num(); ++I)
		{
			FKeep& Kp = S.CanopyLamps[I];
			URectLightComponent* R = Kp.Light.Get();
			if (!R) continue;
			const double Barn1 = Cn.Barn.IsValidIndex(I) && Cn.Barn[I] >= 0 ? Cn.Barn[I] : Kp.Barn;
			const double Len1 = Cn.BarnLength.IsValidIndex(I) && Cn.BarnLength[I] >= 0 ? Cn.BarnLength[I] : Kp.BarnLength;
			const float Barn = float(FMath::Lerp(double(Kp.Barn), Barn1, K)), Len = float(FMath::Lerp(double(Kp.BarnLength), Len1, K));
			if (!FMath::IsNearlyEqual(R->BarnDoorAngle, Barn, .01f)) R->SetBarnDoorAngle(Barn);
			if (!FMath::IsNearlyEqual(R->BarnDoorLength, Len, .01f)) R->SetBarnDoorLength(Len);
			// (the scattering is the lamp's own as far as S47LampLift and S47Atmos are concerned: written once per change, they re-read it)
			const float Haze = float(Kp.Haze * S47StationExterior::Toward(Cn.HazeScale, K));
			if (!FMath::IsNearlyEqual(Kp.HazeSet, Haze, .0005f)) { R->SetVolumetricScatteringIntensity(Haze); Kp.HazeSet = Haze; }
			const float ContactLen = K > 0 && IsCalicheAAA() ? 0.05f : 0.0f;
			if (!FMath::IsNearlyEqual(R->ContactShadowLength, ContactLen, 1e-4f)) { R->ContactShadowLength = ContactLen; R->MarkRenderStateDirty(); }
		}
	}

	URectLightComponent* MakeRectWash(UStaticMeshComponent* Parent, const FVector& AtThree, const FVector& DirThree,
		const FVector2D& SizeM, double ReachM, const FVector& Colour, float Haze, float Specular, const TCHAR* Name)
	{
		// (not "S47Exterior_": S47LampLift would take it for a street head; this name is no kind of its)
		// (a unique name: one left pending kill under the same parent would make a fixed name a replace, not a new object)
		URectLightComponent* R = NewObject<URectLightComponent>(Parent, MakeUniqueObjectName(Parent, URectLightComponent::StaticClass(), FName(Name)));
		R->SetupAttachment(Parent);
		R->SetMobility(EComponentMobility::Movable);
		R->SetRelativeLocation(S47Three::ToUE(AtThree));
		R->SetRelativeRotation(S47Three::DirToUE(DirThree).Rotation());
		R->SetSourceWidth(float(SizeM.X * 100.0));
		R->SetSourceHeight(float(SizeM.Y * 100.0));
		R->SetIntensityUnits(ELightUnits::Lumens);
		R->SetIntensity(0.f);
		R->SetLightColor(Lin(Colour));
		R->SetAttenuationRadius(float(ReachM * 100.0));
		R->SetCastShadows(false);
		R->SetVolumetricScatteringIntensity(Haze);
		R->SetSpecularScale(Specular);
		R->SetVisibility(false);
		R->RegisterComponent();
		return R;
	}

	URectLightComponent* MakeWash(UStaticMeshComponent* Sign, const S47StationExterior::FWash& W, const TCHAR* Name)
	{
		return MakeRectWash(Sign, W.At, FVector(0, -1, 0), W.Size, W.ReachM, W.Colour, .1f, .5f, Name);
	}

	void ApplyNeonLamps(FState& S, double K)
	{
		const S47StationExterior::FNeon& N = S.Cfg.Neon;
		const float Gain = float(S47StationExterior::Toward(N.FaceGain, K));
		AS47Props::SetLitLook(SignId, 1.f, FLinearColor::White, [Gain](const FVector&, const FVector&, const FLinearColor& FileColour, float& OutGain, FLinearColor& Colour)
		{
			OutGain = Gain;
			Colour = FileColour;
		});
		for (FKeep& Kp : S.SignLamps)
			if (URectLightComponent* R = Kp.Light.Get())
			{
				const float Reach = float(S47StationExterior::FaceReachCm(N, Kp.Reach, Kp.bCanopySide, K)); // PHOTO-R3: not onto the canopy's fascia
				if (!FMath::IsNearlyEqual(R->AttenuationRadius, Reach, .5f)) R->SetAttenuationRadius(Reach);
			}
	}

	void SetGlow(const FMat& Mt, const FLinearColor& Want)
	{
		UMaterialInstanceDynamic* Mid = Mt.Mid.Get();
		if (!Mid) return;
		FLinearColor Now;
		if (Mid->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveFactor")), Now) && Now.Equals(Want, 1e-3f)) return;
		Mid->SetVectorParameterValue(TEXT("EmissiveFactor"), Want);
	}

	void SetWash(URectLightComponent* R, float Lumens)
	{
		if (!R) return;
		const bool bOn = Lumens > .01f;
		if (R->IsVisible() != bOn) R->SetVisibility(bOn);
		if (!FMath::IsNearlyEqual(R->Intensity, Lumens, .05f)) R->SetIntensity(Lumens);
	}

	// Every frame while the neon is on or has just gone off: the price board's and the DIESEL tube's glow over S47Props' (its flood level),
	// the two washes. At K 0 (once): S47Props' own values back, the washes hidden.
	void StepNeon(FState& S, double K, double T)
	{
		const S47StationExterior::FNeon& N = S.Cfg.Neon;
		const float Lit = FMath::Max(0.f, AS47Props::LitLevel(SignId));
		const float Flu = S47StationExterior::Flutter(T, N.FlutterDepth * K);
		const FLinearColor PanelK = LerpColour(FLinearColor::White, Lin(N.PanelTint), K) * float(S47StationExterior::Toward(N.PanelGlow, K));
		SetGlow(S.Panel, S.Panel.Base * PanelK * Lit);
		SetGlow(S.Blue, S.Blue.Base * (Lit * Flu));
		if (K > 0 && S.Sign.IsValid())
		{
			if (!S.WashRed.IsValid()) S.WashRed = MakeWash(S.Sign.Get(), N.Red, TEXT("S47StationNeonWash_Red"));
			if (!S.WashBlue.IsValid()) S.WashBlue = MakeWash(S.Sign.Get(), N.Blue, TEXT("S47StationNeonWash_Blue"));
		}
		SetWash(S.WashRed.Get(), float(N.Red.Lumens * K * Lit));
		SetWash(S.WashBlue.Get(), float(N.Blue.Lumens * K * Lit * Flu));
	}
}
namespace S47SExtL = S47StationExteriorLocal;

S47StationExterior::FConfig S47StationExterior::FConfig::Defaults()
{
	FConfig C;
	// town.json gasCanopyTubes: 0 the main tube (700 lm, 1.2 x 8 m, shadowed), 1 the shop-side strip (420 lm), 2 the soft fill over the
	// whole canopy (320 lm, 4.2 x 18 m: the even wash), 3 the shop-side fill (220 lm)
	C.Canopy.Gains = { 1.0, 1.0, .45, .75 };
	C.Canopy.Barn = { 60.0, -1.0, -1.0, 70.0 };
	C.Canopy.BarnLength = { 50.0, -1.0, -1.0, 30.0 };
	// the sign's neon box: GAS (red) 10.57..11.44 m and DIESEL (blue) 10.0..10.3 m over the ground (prepare_roadside_neon.py), the
	// pivot at 3.94 m, the two faces at z -23.187 and -22.627: the washes in the box's middle plane, each under its word
	C.Neon.Red.At = FVector(1.456, 6.6, -22.907);
	C.Neon.Red.Colour = FVector(1, .2, .12);
	C.Neon.Red.Lumens = 90;
	C.Neon.Blue.At = FVector(1.456, 6.1, -22.907);
	C.Neon.Blue.Colour = FVector(.04, .24, 1); // (M_CalicheRoadNeonBlue's glow .22 1.35 5.7, normalised)
	C.Neon.Blue.Lumens = 70;
	return C;
}

bool S47StationExterior::ReadFile(FConfig& Out, FString* Error)
{
	Out = FConfig::Defaults();
	auto Fail = [Error](const TCHAR* Why) { if (Error) *Error = Why; return false; };
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *S47SExtL::LookPath())) return Fail(TEXT("no Config/Props/gas_look.json"));
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) return Fail(TEXT("gas_look.json does not read"));
	const TSharedPtr<FJsonObject>* Photo = nullptr;
	const TSharedPtr<FJsonObject>* Ext = nullptr;
	if (!J->TryGetObjectField(TEXT("photo"), Photo) || !(*Photo)->TryGetObjectField(TEXT("exterior"), Ext)) return Fail(TEXT("no photo.exterior block"));
	FConfig C = FConfig::Defaults();
	const TSharedPtr<FJsonObject>* Ca = nullptr;
	if ((*Ext)->TryGetObjectField(TEXT("canopy"), Ca))
	{
		S47SExtL::Vec3(*Ca, TEXT("colour"), C.Canopy.Colour);
		bool bKeep = C.Canopy.bKeepLuminance;
		if ((*Ca)->TryGetBoolField(TEXT("keep_luminance"), bKeep)) C.Canopy.bKeepLuminance = bKeep;
		S47SExtL::Nums(*Ca, TEXT("gains"), C.Canopy.Gains);
		S47SExtL::Nums(*Ca, TEXT("barn"), C.Canopy.Barn);
		S47SExtL::Nums(*Ca, TEXT("barn_length"), C.Canopy.BarnLength);
		C.Canopy.HazeScale = S47SExtL::Num(*Ca, TEXT("haze_scale"), C.Canopy.HazeScale);
		S47SExtL::Vec3(*Ca, TEXT("glow_tint"), C.Canopy.GlowTint);
	}
	const TSharedPtr<FJsonObject>* Ne = nullptr;
	if ((*Ext)->TryGetObjectField(TEXT("neon"), Ne))
	{
		C.Neon.FaceGain = S47SExtL::Num(*Ne, TEXT("face_gain"), C.Neon.FaceGain);
		C.Neon.FaceReachM = S47SExtL::Num(*Ne, TEXT("face_reach_m"), C.Neon.FaceReachM);
		C.Neon.CanopySideReachM = S47SExtL::Num(*Ne, TEXT("canopy_side_reach_m"), C.Neon.CanopySideReachM);
		const TSharedPtr<FJsonObject>* W = nullptr;
		if ((*Ne)->TryGetObjectField(TEXT("red"), W)) S47SExtL::ReadWash(*W, C.Neon.Red);
		if ((*Ne)->TryGetObjectField(TEXT("blue"), W)) S47SExtL::ReadWash(*W, C.Neon.Blue);
		C.Neon.FlutterDepth = S47SExtL::Num(*Ne, TEXT("flutter_depth"), C.Neon.FlutterDepth);
		C.Neon.PanelGlow = S47SExtL::Num(*Ne, TEXT("panel_glow"), C.Neon.PanelGlow);
		S47SExtL::Vec3(*Ne, TEXT("panel_tint"), C.Neon.PanelTint);
	}
	Out = C;
	return true;
}

double S47StationExterior::CanopyStrength() { return S47SExtL::MasterK() * S47SExtL::Unit(S47SExtL::CvCanopy.GetValueOnGameThread()); }
double S47StationExterior::NeonStrength() { return S47SExtL::MasterK() * S47SExtL::Unit(S47SExtL::CvNeon.GetValueOnGameThread()); }

bool S47StationExterior::ToggleCanopy()
{
	const bool bOn = S47SExtL::CvCanopy.GetValueOnGameThread() < .5f;
	S47SExtL::CvCanopy->Set(bOn ? 1.f : 0.f, ECVF_SetByConsole);
	return bOn;
}

bool S47StationExterior::ToggleNeon()
{
	const bool bOn = S47SExtL::CvNeon.GetValueOnGameThread() < .5f;
	S47SExtL::CvNeon->Set(bOn ? 1.f : 0.f, ECVF_SetByConsole);
	return bOn;
}

double S47StationExterior::Luma(const FLinearColor& C) { return .2126 * C.R + .7152 * C.G + .0722 * C.B; }

double S47StationExterior::FaceReachCm(const FNeon& N, double FileCm, bool bCanopySide, double K)
{
	const double T = FMath::IsFinite(K) ? FMath::Clamp(K, 0.0, 1.0) : 0.0;
	if (T <= 0) return FileCm;
	const double M = bCanopySide ? FMath::Min(N.FaceReachM, N.CanopySideReachM) : N.FaceReachM;
	return FMath::Lerp(FileCm, M * 100.0, T);
}

FVector S47StationExterior::CanopyInSign() { return FVector(6.406 - 8.35, 4.68, -9.907); }

bool S47StationExterior::FacesCanopy(const FVector& AtUE, const FVector& FacingUE)
{
	return FVector::DotProduct(FacingUE.GetSafeNormal(), S47Three::ToUE(CanopyInSign()) - AtUE) > 0;
}

double S47StationExterior::FasciaDistanceM(const FVector& AtThree)
{
	// the near end fascia: a plate at z -19.3575 (three, from the station's pivot), x 2.406..10.406, y 4.76..5.51; in the sign's terms x - 8.35
	constexpr double Z = 2045.55 - 2064.9075, Y0 = 8.70 - 3.94, Y1 = 9.45 - 3.94, X0 = -14.25 + 16.656 - 8.35, X1 = -6.25 + 16.656 - 8.35;
	const FVector Near(FMath::Clamp(AtThree.X, X0, X1), FMath::Clamp(AtThree.Y, Y0, Y1), Z);
	return FVector::Dist(Near, AtThree);
}

double S47StationExterior::Toward(double V, double K) { return FMath::Lerp(1.0, V, FMath::Clamp(K, 0.0, 1.0)); }

void S47StationExterior::CanopyLamp(const FCanopy& C, int32 Index, double K, const FLinearColor& FileColour, float& OutGain, FLinearColor& OutColour)
{
	const double Kc = FMath::Clamp(K, 0.0, 1.0);
	if (Kc <= 0) { OutGain = 1.f; OutColour = FileColour; return; }
	OutColour = S47SExtL::LerpColour(FileColour, S47SExtL::Lin(C.Colour), Kc);
	const double G = C.Gains.IsValidIndex(Index) && C.Gains[Index] >= 0 ? C.Gains[Index] : 1.0;
	// (the same luminance as the file's colour gave at this gain: a whiter light at the same lumens reads brighter in the frame)
	const double LumNow = Luma(OutColour);
	const double Keep = C.bKeepLuminance && LumNow > 1e-4 ? Luma(FileColour) / LumNow : 1.0;
	OutGain = float(FMath::Lerp(1.0, G, Kc) * Keep);
}

float S47StationExterior::Flutter(double T, double Depth)
{
	const double D = FMath::Clamp(Depth, 0.0, 1.0);
	if (D <= 0) return 1.f;
	// every 7.3 s a chance (three in five) of a 0.8 s stutter somewhere in the cycle: 18 steps a second, dim or nearly lit by turns
	constexpr double Period = 7.3, Window = .8;
	const double Cycle = FMath::FloorToDouble(T / Period);
	if (S47SExtL::Hash(Cycle + .37) < .4) return 1.f;
	const double Start = S47SExtL::Hash(Cycle + 5.11) * (Period - Window);
	const double P = T - Cycle * Period - Start;
	if (P < 0 || P >= Window) return 1.f;
	const double N = S47SExtL::Hash(FMath::FloorToDouble(T * 18.0) + .91);
	return float(1.0 - D * (N > .5 ? 1.0 : .3));
}

void S47StationExterior::Step(US47Main* M)
{
	if (!M) return;
	S47SExtL::FState& S = S47SExtL::State();
	const bool bFree = S47OneStation::LookDrawn(M); // ONE-STATION-20261208 (s47.look.OneStation.Gate): every mode; 0 Freeform or the Night Shift, as before
	const double Kc = bFree ? CanopyStrength() : 0.0, Kn = bFree ? NeonStrength() : 0.0;

	UStaticMeshComponent* Canopy = AS47Props::PlacedMesh(S47SExtL::CanopyId);
	UStaticMeshComponent* Sign = AS47Props::PlacedMesh(S47SExtL::SignId);
	if ((Canopy && S.Canopy.Get() != Canopy) || (Sign && S.Sign.Get() != Sign)) S47SExtL::ReadConfig(S);
	if (Canopy && S.Canopy.Get() != Canopy) S47SExtL::GatherCanopy(S, Canopy);
	if (Sign && S.Sign.Get() != Sign) { S.WashRed.Reset(); S.WashBlue.Reset(); S47SExtL::GatherSign(S, Sign); }

	// the canopy: only when its strength changes (nothing at all while it has never been on: the file's look exactly)
	const int32 AaaOn = bFree && S47SExtL::IsCalicheAAA() ? 1 : 0;
	if (Canopy && (Kc != S.CanopyApplied || AaaOn != S.AAAApplied))
	{
		if (S.CanopyApplied < 0 && Kc <= 0) { S.CanopyApplied = 0; S.AAAApplied = AaaOn; }
		else
		{
			const bool bWasOn = S.CanopyApplied > 0;
			S47SExtL::ApplyCanopy(S, Kc);
			S.CanopyApplied = Kc;
			S.AAAApplied = AaaOn;
			if ((Kc > 0) != bWasOn)
				UE_LOG(LogS47StationExterior, Display, TEXT("S47: station look: canopy %s at %.2f (s47.look.GasPhoto x .Canopy): colour %s, haze x%.2f"),
					Kc > 0 ? TEXT("on") : TEXT("off, the file's"), Kc, *S47SExtL::V3(Kc > 0 ? FVector(S47SExtL::LerpColour(FLinearColor(1.f, .68f, .36f), S47SExtL::Lin(S.Cfg.Canopy.Colour), Kc)) : FVector(1, .68, .36)), Toward(S.Cfg.Canopy.HazeScale, Kc));
		}
	}
	// D327/D329: broad, gentle warm grazing bounce along exterior white-and-red canopy fascia (no harsh center cutout; off in outages / AAA off)
	if (Canopy)
	{
		if (AaaOn && Kc > 0)
		{
			const FVector BounceTint(1.0, 0.80, 0.56);
			if (!S.CanopyFasciaEast.IsValid())
			{
				S.CanopyFasciaEast = S47SExtL::MakeRectWash(Canopy, FVector(12.20, 4.90, -9.907), FVector(-0.85, 0.52, 0.0),
					FVector2D(18.0, 0.35), 14.0, BounceTint, 0.f, 0.12f, TEXT("S47CalicheCanopyFascia_East"));
				if (S.CanopyFasciaEast.IsValid())
				{
					S.CanopyFasciaEast->SetBarnDoorAngle(88.0f);
					S.CanopyFasciaEast->SetBarnDoorLength(0.1f);
				}
			}
			if (!S.CanopyFasciaSouth.IsValid())
			{
				S.CanopyFasciaSouth = S47SExtL::MakeRectWash(Canopy, FVector(6.406, 4.90, -21.20), FVector(0.0, 0.52, 0.85),
					FVector2D(8.5, 0.35), 10.0, BounceTint, 0.f, 0.12f, TEXT("S47CalicheCanopyFascia_South"));
				if (S.CanopyFasciaSouth.IsValid())
				{
					S.CanopyFasciaSouth->SetBarnDoorAngle(88.0f);
					S.CanopyFasciaSouth->SetBarnDoorLength(0.1f);
				}
			}
		}
		const float CanopyLit = (AaaOn && Kc > 0) ? FMath::Max(0.f, AS47Props::LitLevel(S47SExtL::CanopyId)) * float(Kc) : 0.f;
		S47SExtL::SetWash(S.CanopyFasciaEast.Get(), 26.f * CanopyLit);
		S47SExtL::SetWash(S.CanopyFasciaSouth.Get(), 24.f * CanopyLit);
	}

	// the neon: its lamps when the strength changes; its glow, flutter and washes every frame while on, and once more going off
	if (Sign)
	{
		if (Kn != S.NeonApplied)
		{
			if (S.NeonApplied < 0 && Kn <= 0) S.NeonApplied = 0;
			else
			{
				const bool bWasOn = S.NeonApplied > 0;
				S47SExtL::ApplyNeonLamps(S, Kn);
				S.NeonApplied = Kn;
				if ((Kn > 0) != bWasOn)
					UE_LOG(LogS47StationExterior, Display, TEXT("S47: station look: neon %s at %.2f (s47.look.GasPhoto x .Neon): faces x%.2f to %.1f m, washes red %.0f blue %.0f lm, price board x%.2f"),
						Kn > 0 ? TEXT("on") : TEXT("off, the file's"), Kn, Toward(S.Cfg.Neon.FaceGain, Kn), FMath::Lerp(4.0, S.Cfg.Neon.FaceReachM, Kn), S.Cfg.Neon.Red.Lumens * Kn, S.Cfg.Neon.Blue.Lumens * Kn, Toward(S.Cfg.Neon.PanelGlow, Kn));
			}
		}
		if (Kn > 0 || S.bNeonLive)
		{
			const UWorld* World = Sign->GetWorld();
			S47SExtL::StepNeon(S, Kn, World ? World->GetTimeSeconds() : 0.0);
			S.bNeonLive = Kn > 0;
		}
	}
}

bool S47StationExterior::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&Lines, &bOk](bool bPass, const FString& What) { Lines.Add((bPass ? TEXT("PASS station exterior: ") : TEXT("FAIL station exterior: ")) + What); bOk &= bPass; };
	auto In = [](double V, double Lo, double Hi) { return FMath::IsFinite(V) && V >= Lo && V <= Hi; };
	FConfig C;
	FString Why;
	const bool bRead = ReadFile(C, &Why);
	// (until the photo block is merged into gas_look.json the defaults stand: they are the block's values)
	Lines.Add(FString::Printf(TEXT("PASS station exterior: config %s"), bRead ? TEXT("read from gas_look.json photo.exterior") : *FString::Printf(TEXT("defaults (%s)"), *Why)));

	// the canopy's light: warm white, not orange (red over green over blue, blue at least .6), in range
	const FVector& Col = C.Canopy.Colour;
	Check(In(Col.X, .5, 1) && In(Col.Y, .5, 1) && In(Col.Z, .5, 1) && Col.X >= Col.Y && Col.Y >= Col.Z && Col.Z >= .6,
		FString::Printf(TEXT("canopy colour %s (warm white fluorescent: red >= green >= blue, blue at least .6; the file's sodium [1 .68 .36] is not)"), *S47SExtL::V3(Col)));
	bool bRange = In(C.Canopy.HazeScale, 0, 1) && In(C.Canopy.GlowTint.GetMin(), .5, 2) && In(C.Canopy.GlowTint.GetMax(), .5, 2);
	for (double G : C.Canopy.Gains) bRange &= In(G, 0, 2);
	for (double B : C.Canopy.Barn) bRange &= B < 0 || In(B, 0, 90);
	for (double L : C.Canopy.BarnLength) bRange &= L < 0 || In(L, 0, 200);
	Check(bRange, FString::Printf(TEXT("canopy values in range: haze x%.2f (0..1), %d gains (0..2), barn angles 0..90, lengths 0..200 cm, glow tint %s"), C.Canopy.HazeScale, C.Canopy.Gains.Num(), *S47SExtL::V3(C.Canopy.GlowTint)));
	const FVector Glow = FVector(1, .84, .6) * C.Canopy.GlowTint;
	Check(Glow.X >= Glow.Y && Glow.Y >= Glow.Z && Glow.Z / FMath::Max(Glow.X, 1e-6) >= .6,
		FString::Printf(TEXT("canopy tubes' glow over town.json's emissive_tint [1 .84 .6] gives %s (warm white, not orange)"), *S47SExtL::V3(Glow)));

	// the mapping: exact at 0, the config's at 1, the luminance kept
	const FLinearColor File(1.f, .68f, .36f);
	bool bZero = true, bOne = true;
	FString Gains;
	for (int32 I = 0; I < 4; ++I)
	{
		float G0 = -1.f, G1 = -1.f;
		FLinearColor C0, C1;
		CanopyLamp(C.Canopy, I, 0.0, File, G0, C0);
		CanopyLamp(C.Canopy, I, 1.0, File, G1, C1);
		bZero &= G0 == 1.f && C0 == File;
		const double Want = C.Canopy.Gains.IsValidIndex(I) && C.Canopy.Gains[I] >= 0 ? C.Canopy.Gains[I] : 1.0;
		bOne &= C1.Equals(S47SExtL::Lin(C.Canopy.Colour), 1e-5f) && (!C.Canopy.bKeepLuminance || FMath::IsNearlyEqual(Luma(C1) * G1, Luma(File) * Want, 1e-4));
		Gains += FString::Printf(TEXT(" %.3f"), G1);
	}
	Check(bZero, TEXT("canopy at strength 0: every lamp's gain 1 and the file's colour exactly (d312)"));
	Check(bOne, FString::Printf(TEXT("canopy at strength 1: the config's colour, lumens gains%s (luma x gain = the file's luma x the config's gain)"), *Gains));
	Check(Toward(.33, 0) == 1.0 && FMath::IsNearlyEqual(Toward(.33, 1), .33, 1e-9) && FMath::IsNearlyEqual(Toward(2.5, .5), 1.75, 1e-9), TEXT("a factor drawn at strength: 1 at 0, its value at 1, halfway at .5"));

	// the neon: in range; the flutter within its depth and steady most of the time, none at depth 0
	const FNeon& N = C.Neon;
	Check(In(N.FaceGain, 1, 6) && In(N.FaceReachM, 1, 20) && In(N.Red.Lumens, 0, 400) && In(N.Blue.Lumens, 0, 400) && In(N.Red.ReachM, 1, 20) && In(N.Blue.ReachM, 1, 20)
		&& In(N.FlutterDepth, 0, .6) && In(N.PanelGlow, .2, 1) && In(N.PanelTint.GetMin(), .4, 1) && N.PanelTint.X >= N.PanelTint.Z
		&& N.Red.Colour.X > N.Red.Colour.Z && N.Blue.Colour.Z > N.Blue.Colour.X,
		FString::Printf(TEXT("neon values in range: faces x%.2f %.1f m, washes red %.0f blue %.0f lm, flutter %.2f, price board x%.2f tint %s (yellowed)"),
			N.FaceGain, N.FaceReachM, N.Red.Lumens, N.Blue.Lumens, N.FlutterDepth, N.PanelGlow, *S47SExtL::V3(N.PanelTint)));
	double Lo = 1, Sum = 0;
	int32 Count = 0, Dips = 0;
	bool bSteady = true;
	for (double T = 0; T < 120.0; T += .01)
	{
		const float F = Flutter(T, N.FlutterDepth);
		Lo = FMath::Min(Lo, double(F)); Sum += F; ++Count; Dips += F < 1.f ? 1 : 0;
		bSteady &= Flutter(T, 0) == 1.f;
	}
	const double Mean = Sum / FMath::Max(Count, 1);
	Check(bSteady && Lo >= 1.0 - N.FlutterDepth - 1e-5 && Mean >= .97 && (N.FlutterDepth <= 0 || Dips > 0),
		FString::Printf(TEXT("DIESEL flutter over 120 s: lowest %.2f (depth %.2f), mean %.3f, dimmed %.1f%% of the time; none at depth 0"), Lo, N.FlutterDepth, Mean, 100.0 * Dips / FMath::Max(Count, 1)));
	// PHOTO-R3: the face light toward the canopy stops short of its near end fascia; the other reaches as far as before; the file's at 0.
	// The two face lamps as town.json has them (the sign's terms): one faces the canopy, one away
	{
		const FVector AtA(1.456, 6.78, -23.187), AtB(1.456, 6.78, -22.627);
		const bool bA = FacesCanopy(S47Three::ToUE(AtA), S47Three::DirToUE(FVector(0, 0, -1))), bB = FacesCanopy(S47Three::ToUE(AtB), S47Three::DirToUE(FVector(0, 0, 1)));
		const double DA = FasciaDistanceM(AtA), DB = FasciaDistanceM(AtB);
		const double R0 = FaceReachCm(N, 400, true, 0), R1 = FaceReachCm(N, 400, true, 1), Away1 = FaceReachCm(N, 400, false, 1);
		Check(!bA && bB && In(N.CanopySideReachM, .5, 20) && R0 == 400 && R1 <= DB * 100 - 10 && FMath::IsNearlyEqual(Away1, N.FaceReachM * 100, 1e-9) && DB > 3 && DB < 4 && DA > DB,
			FString::Printf(TEXT("neon r3: the face lamp toward the canopy (town.json's second) reaches %.1f m at 1, short of the canopy's end fascia %.2f m away (the first faces away: %.1f m); 4.0 m at 0 (the file's)"),
				R1 / 100, DB, Away1 / 100));
	}
	const double Kc = CanopyStrength(), Kn = NeonStrength();
	Check(In(Kc, 0, 1) && In(Kn, 0, 1), FString::Printf(TEXT("drawn now at canopy %.2f neon %.2f (s47.look.GasPhoto x .Canopy / .Neon, 0..1)"), Kc, Kn));
	return bOk;
}
