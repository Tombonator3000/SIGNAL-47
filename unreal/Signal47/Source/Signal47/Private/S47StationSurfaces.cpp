#include "S47StationSurfaces.h"
#include "S47OneStation.h"

#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47Main.h"
#include "S47Props.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47StationSurfaces, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47StationSurfacesLocal
{
	FString FilePath() { return FPaths::ProjectConfigDir() / TEXT("Props") / TEXT("gas_look.json"); }
	const FString& StationId() { static const FString Id(TEXT("gasStation")); return Id; }

	// The look plan's master switch (LOOK-PLAN: s47.look.GasPhoto, 0 turns every photo item off). Several modules read it; whichever
	// declares it at start-up owns it, and this one only registers it at run time when nobody has (so it is never registered twice).
	IConsoleVariable* Master()
	{
		static IConsoleVariable* V = nullptr;
		if (!V)
		{
			V = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.GasPhoto"));
			if (!V) V = IConsoleManager::Get().RegisterConsoleVariable(TEXT("s47.look.GasPhoto"), 1.f,
				TEXT("GAS-PHOTO-20261207 (LOOK-PLAN): the Caliche gas station and shop toward a real 1986 photograph, every item's master, 0..1; 0: exactly d312."), ECVF_Default);
		}
		return V;
	}
	TAutoConsoleVariable<float> CvFloor(TEXT("s47.look.GasPhoto.Floor"), 1.f,
		TEXT("GAS-PHOTO L-03: the shop's VCT floor (the station's M_Vinyl) with a light wax sheen, browner and less salmon, deeper grout (Config/Props/gas_look.json photo.surfaces.floor), 0..1, times s47.look.GasPhoto; 0: the imported material, exactly d312."));
	TAutoConsoleVariable<float> CvSurfaces(TEXT("s47.look.GasPhoto.Surfaces"), 1.f,
		TEXT("GAS-PHOTO L-06: the shop's panelling and wood top finer in the grain and less orange, the counter's laminate a soft sheen, the ceiling tiles yellowed and uneven (photo.surfaces.wood, .laminate, .ceiling), 0..1, times s47.look.GasPhoto; 0: the imported materials."));
	TAutoConsoleVariable<float> CvGrain(TEXT("s47.look.GasPhoto.Surfaces.Grain"), 1.f,
		TEXT("GAS-PHOTO L-06: the wood's finer grain alone (the texture transform's UV scale), 0..1 under s47.look.GasPhoto.Surfaces; 0: the grain at its imported size, the colour and sheen kept."));
	double Unit(float V) { return FMath::IsFinite(V) ? FMath::Clamp(double(V), 0.0, 1.0) : 0.0; }

	// Interchange's glTF parameter names (Engine/Plugins/Interchange/.../InterchangeGLTFMaterial.h; present in M_Default)
	const TCHAR* PBaseColor = TEXT("BaseColorFactor");
	const TCHAR* PRough = TEXT("RoughnessFactor");
	const TCHAR* PNormal = TEXT("NormalScale");
	const TCHAR* PBaseUv = TEXT("BaseColorTexture_OffsetScale");
	const TCHAR* PNormalUv = TEXT("NormalTexture_OffsetScale");
	const TCHAR* PRoughUv = TEXT("MetallicRoughnessTexture_OffsetScale");
	const TCHAR* PSpec = TEXT("SpecularFactor"); // PHOTO-R3 (in M_Default: KHR_materials_specular; whether MI_Default_Opaque_DS draws it, the log says)
	// Slots owned by others or never to be touched: the cooler (S47StationLook), the tubes, the bay's floor, the glass
	const TCHAR* Guarded[] = { TEXT("CoolerLit"), TEXT("InTube"), TEXT("TubeBody"), TEXT("TubeLens"), TEXT("TubeDead"), TEXT("TubeFlicker"), TEXT("BayFloor"), TEXT("Glass") };
	bool IsGuarded(const FString& Name)
	{
		for (const TCHAR* G : Guarded) if (Name.Contains(G)) return true;
		return false;
	}

	FString V3(const FVector& V) { return FString::Printf(TEXT("%.3f %.3f %.3f"), V.X, V.Y, V.Z); }
	FString C4(const FLinearColor& C) { return FString::Printf(TEXT("%.3f %.3f %.3f %.3f"), C.R, C.G, C.B, C.A); }
	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double Default) { double D; return O->TryGetNumberField(K, D) && FMath::IsFinite(D) ? D : Default; }
	void Vec(const TSharedPtr<FJsonObject>& O, const TCHAR* K, FVector& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!O->TryGetArrayField(K, A) || !A || A->Num() != 3) return;
		const FVector V((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber());
		if (!V.ContainsNaN()) Out = V;
	}
	void ReadPart(const TSharedPtr<FJsonObject>& O, FS47StationSurfaces::FPart& P)
	{
		Vec(O, TEXT("tint"), P.Tint);
		P.Roughness = Num(O, TEXT("roughness"), P.Roughness);
		P.NormalScale = Num(O, TEXT("normal_scale"), P.NormalScale);
		P.UvScale = Num(O, TEXT("uv_scale"), P.UvScale);
		P.Specular = Num(O, TEXT("specular"), P.Specular);
		O->TryGetStringField(TEXT("slot"), P.Slot);
	}
	bool In(double V, double Lo, double Hi) { return FMath::IsFinite(V) && V >= Lo && V <= Hi; }
	bool VecIn(const FVector& V, double Lo, double Hi) { return In(V.X, Lo, Hi) && In(V.Y, Lo, Hi) && In(V.Z, Lo, Hi); }
	FLinearColor ScaleUv(const FLinearColor& Uv, float S) { return FLinearColor(Uv.R, Uv.G, Uv.B * S, Uv.A * S); }
}
namespace SSS = S47StationSurfacesLocal;

TArray<FS47StationSurfaces::FPart> FS47StationSurfaces::Defaults()
{
	// The file's values (gas_look.json photo.surfaces), chosen against target_room and target_counter:
	TArray<FPart> Out;
	FPart Floor;  // L-03: wax: roughness .6 of the imported (the plan's .55 to .65); salmon toward brown and cream (red under green,
	              // blue down most), a little darker; the grout deeper
	Floor.Key = TEXT("floor"); Floor.Slot = TEXT("Vinyl"); Floor.bFloor = true;
	Floor.Tint = FVector(.86, .88, .80); Floor.Roughness = .6; Floor.NormalScale = 1.3;
	Floor.Specular = .6; // PHOTO-R3: the waxed floor's highlight under the tubes not blown (kjoel, round 2)
	Out.Add(Floor);
	FPart Panel;  // L-06: panelling: finer grain (1.6 times the repeats), less saturated orange (blue held, red down), a faint varnish
	Panel.Key = TEXT("panel"); Panel.Slot = TEXT("WoodPanel");
	Panel.Tint = FVector(.84, .88, .95); Panel.Roughness = .9; Panel.UvScale = 1.6;
	Out.Add(Panel);
	FPart Top;    // the wood top: the coarsest grain in the pictures (kassa-tre-runder), twice as fine; less orange
	Top.Key = TEXT("top"); Top.Slot = TEXT("WoodTop");
	Top.Tint = FVector(.86, .90, .96); Top.Roughness = .85; Top.UvScale = 2;
	Out.Add(Top);
	FPart Lam;    // the counter's laminate: a soft sheen, a touch aged
	Lam.Key = TEXT("laminate"); Lam.Slot = TEXT("Laminate");
	Lam.Tint = FVector(.97, .96, .93); Lam.Roughness = .7;
	Out.Add(Lam);
	FPart Ceil;   // the ceiling tiles: a light yellowing (in the tiles, never in the tubes) and an uneven face
	Ceil.Key = TEXT("ceiling"); Ceil.Slot = TEXT("Ceiling");
	Ceil.Tint = FVector(.98, .955, .87); Ceil.NormalScale = 1.5;
	Out.Add(Ceil);
	return Out;
}

bool FS47StationSurfaces::ReadFile(TArray<FPart>& Out, FString* Error)
{
	auto Fail = [&](const FString& Why) { if (Error) *Error = Why; return false; };
	Out = Defaults();
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *SSS::FilePath())) return Fail(TEXT("no Config/Props/gas_look.json"));
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) return Fail(TEXT("gas_look.json does not read"));
	const TSharedPtr<FJsonObject>* Photo = nullptr;
	const TSharedPtr<FJsonObject>* Surf = nullptr;
	if (!J->TryGetObjectField(TEXT("photo"), Photo) || !Photo || !Photo->IsValid()) return Fail(TEXT("gas_look.json has no \"photo\" block"));
	if (!(*Photo)->TryGetObjectField(TEXT("surfaces"), Surf) || !Surf || !Surf->IsValid()) return Fail(TEXT("gas_look.json has no \"photo\".\"surfaces\" block"));
	// floor, laminate and ceiling at the block's top; the two woods under "wood"
	const TSharedPtr<FJsonObject>* Wood = nullptr;
	const bool bWood = (*Surf)->TryGetObjectField(TEXT("wood"), Wood) && Wood && Wood->IsValid();
	for (FPart& P : Out)
	{
		const TSharedPtr<FJsonObject>* O = nullptr;
		const bool bInWood = P.Key == TEXT("panel") || P.Key == TEXT("top");
		const TSharedPtr<FJsonObject>& From = bInWood ? (bWood ? *Wood : nullptr) : *Surf;
		if (From.IsValid() && From->TryGetObjectField(P.Key, O) && O && O->IsValid()) SSS::ReadPart(*O, P);
	}
	return true;
}

FS47StationSurfaces::FK FS47StationSurfaces::StrengthOf(float Master, float Floor, float Surfaces, float Grain)
{
	FK K;
	const double Mk = SSS::Unit(Master);
	K.Floor = Mk * SSS::Unit(Floor);
	K.Surfaces = Mk * SSS::Unit(Surfaces);
	K.Grain = K.Surfaces * SSS::Unit(Grain);
	return K;
}

FS47StationSurfaces::FK FS47StationSurfaces::Strength()
{
	IConsoleVariable* V = SSS::Master();
	return StrengthOf(V ? V->GetFloat() : 1.f, SSS::CvFloor.GetValueOnGameThread(), SSS::CvSurfaces.GetValueOnGameThread(), SSS::CvGrain.GetValueOnGameThread());
}

FS47StationSurfaces::FValues FS47StationSurfaces::At(const FPart& P, const FValues& Base, double K, double KGrain)
{
	if (K <= 0) return Base; // the imported values, bit for bit
	FValues V = Base;
	const float F = float(FMath::Min(K, 1.0)), G = float(FMath::Clamp(KGrain, 0.0, 1.0));
	auto L = [F](double Target) { return FMath::Lerp(1.f, float(Target), F); };
	V.BaseColor.R = Base.BaseColor.R * L(P.Tint.X);
	V.BaseColor.G = Base.BaseColor.G * L(P.Tint.Y);
	V.BaseColor.B = Base.BaseColor.B * L(P.Tint.Z);
	V.Roughness = Base.Roughness * L(P.Roughness);
	V.NormalScale = Base.NormalScale * L(P.NormalScale);
	V.Specular = Base.Specular * L(P.Specular);
	const float S = FMath::Lerp(1.f, float(P.UvScale), G);
	V.BaseUv = SSS::ScaleUv(Base.BaseUv, S);
	V.NormalUv = SSS::ScaleUv(Base.NormalUv, S);
	V.RoughUv = SSS::ScaleUv(Base.RoughUv, S);
	return V;
}

int32 FS47StationSurfaces::PartFor(const TArray<FPart>& InParts, const FString& SlotName, const FString& MaterialName)
{
	if (SSS::IsGuarded(SlotName) || SSS::IsGuarded(MaterialName)) return INDEX_NONE;
	for (int32 I = 0; I < InParts.Num(); ++I)
	{
		const FString& S = InParts[I].Slot;
		if (S.IsEmpty()) continue;
		const FString Prefixed = TEXT("M_") + S;
		if (SlotName.Equals(S, ESearchCase::IgnoreCase) || SlotName.Equals(Prefixed, ESearchCase::IgnoreCase)
			|| MaterialName.Equals(S, ESearchCase::IgnoreCase) || MaterialName.Equals(Prefixed, ESearchCase::IgnoreCase)) return I;
	}
	return INDEX_NONE;
}

double FS47StationSurfaces::KOf(int32 PartIndex, const FK& K) const
{
	if (!Parts.IsValidIndex(PartIndex)) return 0;
	return Parts[PartIndex].bFloor ? K.Floor : K.Surfaces;
}

UMaterialInterface* FS47StationSurfaces::Wanted(const FSlot& S, const FK& K) const
{
	return KOf(S.Part, K) > 0 ? static_cast<UMaterialInterface*>(S.Mid.Get()) : S.Base.Get();
}

bool FS47StationSurfaces::Kept(UStaticMeshComponent* Station, const FK& K) const
{
	for (const FSlot& S : Slots)
		if (!S.Base.IsValid() || Station->GetMaterial(S.Index) != Wanted(S, K)) return false;
	return true;
}

void FS47StationSurfaces::Resolve(UStaticMeshComponent* Station, bool bLog)
{
	if (For.Get() != Station) Made.Reset(); // instances belong to their component
	Made.RemoveAll([](const TWeakObjectPtr<UMaterialInstanceDynamic>& W) { return !W.IsValid(); });
	For = Station;
	MeshFor = Station->GetStaticMesh();
	Slots.Reset();
	const TArray<FName> Names = Station->GetMaterialSlotNames();
	TArray<FString> All;
	for (int32 I = 0; I < Station->GetNumMaterials(); ++I)
	{
		UMaterialInterface* Mi = Station->GetMaterial(I);
		// a slot that holds one of our instances (given back by a mesh swap, S47MidnightBackrooms): its imported material is the parent
		UMaterialInterface* Base = Mi;
		if (UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(Mi))
			if (Made.Contains(TWeakObjectPtr<UMaterialInstanceDynamic>(D)) && D->Parent) Base = D->Parent;
		const FString SlotName = Names.IsValidIndex(I) ? Names[I].ToString() : FString();
		const FString MatName = Base ? Base->GetName() : FString();
		All.Add(FString::Printf(TEXT("%d %s=%s"), I, *SlotName, *MatName));
		const int32 P = Base ? PartFor(Parts, SlotName, MatName) : INDEX_NONE;
		if (P == INDEX_NONE) continue;
		FSlot S;
		S.Index = I; S.Part = P; S.Base = Base;
		// the imported values, off the instance or its parent's defaults; which of the parameters it has at all (logged: Interchange's names)
		float F = 0.f;
		FLinearColor C;
		if ((S.bColour = Base->GetVectorParameterValue(FHashedMaterialParameterInfo(SSS::PBaseColor), C))) S.Values.BaseColor = C;
		if ((S.bRough = Base->GetScalarParameterValue(FHashedMaterialParameterInfo(SSS::PRough), F))) S.Values.Roughness = F;
		if ((S.bNormal = Base->GetScalarParameterValue(FHashedMaterialParameterInfo(SSS::PNormal), F))) S.Values.NormalScale = F;
		if ((S.bUv = Base->GetVectorParameterValue(FHashedMaterialParameterInfo(SSS::PBaseUv), C))) S.Values.BaseUv = C;
		if (Base->GetVectorParameterValue(FHashedMaterialParameterInfo(SSS::PNormalUv), C)) S.Values.NormalUv = C;
		if (Base->GetVectorParameterValue(FHashedMaterialParameterInfo(SSS::PRoughUv), C)) S.Values.RoughUv = C;
		if ((S.bSpec = Base->GetScalarParameterValue(FHashedMaterialParameterInfo(SSS::PSpec), F))) S.Values.Specular = F;
		// (a cached instance for this imported material, if one was made on this component before)
		for (const TWeakObjectPtr<UMaterialInstanceDynamic>& W : Made)
			if (W.IsValid() && W->Parent == Base) { S.Mid = W; break; }
		if (bLog) UE_LOG(LogS47StationSurfaces, Display, TEXT("S47: station look: surfaces slot %d '%s' (%s) is %s: %s %s, %s %s, %s %s, %s %s, %s %s (base %s, normal %s, roughness %s)"),
			I, *SlotName, *MatName, *Parts[P].Key,
			SSS::PSpec, S.bSpec ? *FString::Printf(TEXT("%.3f"), S.Values.Specular) : TEXT("MISSING"),
			SSS::PBaseColor, S.bColour ? *SSS::C4(S.Values.BaseColor) : TEXT("MISSING"),
			SSS::PRough, S.bRough ? *FString::Printf(TEXT("%.3f"), S.Values.Roughness) : TEXT("MISSING"),
			SSS::PNormal, S.bNormal ? *FString::Printf(TEXT("%.3f"), S.Values.NormalScale) : TEXT("MISSING"),
			SSS::PBaseUv, S.bUv ? *SSS::C4(S.Values.BaseUv) : TEXT("MISSING"),
			*SSS::C4(S.Values.BaseUv), *SSS::C4(S.Values.NormalUv), *SSS::C4(S.Values.RoughUv));
		Slots.Add(S);
	}
	if (bLog) UE_LOG(LogS47StationSurfaces, Display, TEXT("S47: station look: surfaces on %s (%d slots, %d with a part): %s"),
		MeshFor.IsValid() ? *MeshFor->GetName() : TEXT("no mesh"), All.Num(), Slots.Num(), *FString::Join(All, TEXT(", ")));
}

void FS47StationSurfaces::Apply(UStaticMeshComponent* Station, const FK& K)
{
	int32 NOn = 0, NOff = 0;
	TArray<FString> Said;
	for (FSlot& S : Slots)
	{
		UMaterialInterface* Base = S.Base.Get();
		if (!Base) continue;
		const double Kp = KOf(S.Part, K);
		if (Kp <= 0)
		{
			// exactly d312: the imported material back on the slot (the instance kept for the next time)
			if (Station->GetMaterial(S.Index) != Base) Station->SetMaterial(S.Index, Base);
			++NOff;
			continue;
		}
		UMaterialInstanceDynamic* D = S.Mid.Get();
		if (!D)
		{
			D = UMaterialInstanceDynamic::Create(Base, Station);
			S.Mid = D;
			Made.Add(D);
		}
		const FPart& P = Parts[S.Part];
		const FValues V = At(P, S.Values, Kp, P.bFloor ? Kp : K.Grain);
		if (S.bColour) D->SetVectorParameterValue(SSS::PBaseColor, V.BaseColor);
		if (S.bRough) D->SetScalarParameterValue(SSS::PRough, V.Roughness);
		if (S.bNormal) D->SetScalarParameterValue(SSS::PNormal, V.NormalScale);
		if (S.bSpec && P.Specular != 1) D->SetScalarParameterValue(SSS::PSpec, V.Specular);
		if (S.bUv && P.UvScale != 1)
		{
			D->SetVectorParameterValue(SSS::PBaseUv, V.BaseUv);
			D->SetVectorParameterValue(SSS::PNormalUv, V.NormalUv);
			D->SetVectorParameterValue(SSS::PRoughUv, V.RoughUv);
		}
		if (Station->GetMaterial(S.Index) != D) Station->SetMaterial(S.Index, D);
		++NOn;
		Said.Add(FString::Printf(TEXT("%s %.2f: colour %s roughness %.3f normal %.3f specular %.3f%s uv %.2f%s"), *P.Key, Kp, *SSS::C4(V.BaseColor), V.Roughness, V.NormalScale, V.Specular,
			!S.bSpec && P.Specular != 1 ? TEXT(" (no SpecularFactor: specular unchanged)") : TEXT(""), V.BaseUv.B,
			!S.bUv && P.UvScale != 1 ? TEXT(" (no texture transform: grain unchanged)") : TEXT("")));
	}
	// Etappe 7: mask baked opaque M_OilStain geometry slots on the gas station when look photo surfaces are active; clear override at d312 (<= 0).
	if (UMaterialInterface* MaskedBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Masked.M_Web_Lit_Masked")))
	{
		const TArray<FName> SlotNames = Station->GetMaterialSlotNames();
		for (int32 SlotIdx = 0; SlotIdx < Station->GetNumMaterials(); ++SlotIdx)
		{
			const FString SlotStr = SlotNames.IsValidIndex(SlotIdx) ? SlotNames[SlotIdx].ToString() : FString();
			UMaterialInterface* CurMat = Station->GetMaterial(SlotIdx);
			UMaterialInstanceDynamic* CurMid = Cast<UMaterialInstanceDynamic>(CurMat);
			const bool bIsMasked = (CurMid && CurMid->Parent == MaskedBase);
			const bool bIsOilSlot = SlotStr.Contains(TEXT("OilStain")) || (CurMat && CurMat->GetName().Contains(TEXT("OilStain")));
			if (K.Surfaces > 0.0 && bIsOilSlot && !bIsMasked)
			{
				UMaterialInstanceDynamic* Gone = UMaterialInstanceDynamic::Create(MaskedBase, Station);
				Gone->SetScalarParameterValue(TEXT("Opacity"), 0.f);
				Station->SetMaterial(SlotIdx, Gone);
				UE_LOG(LogS47StationSurfaces, Display, TEXT("S47: station look: masked baked M_OilStain slot %d on %s"),
					SlotIdx, Station->GetStaticMesh() ? *Station->GetStaticMesh()->GetName() : TEXT("station"));
			}
			else if (K.Surfaces <= 0.0 && bIsMasked && SlotStr.Contains(TEXT("OilStain")))
			{
				Station->SetMaterial(SlotIdx, nullptr);
			}
		}
	}
	UE_LOG(LogS47StationSurfaces, Display, TEXT("S47: station look: surfaces floor %.2f, wood/laminate/ceiling %.2f, grain %.2f (s47.look.GasPhoto .Floor .Surfaces .Surfaces.Grain): %d slots drawn, %d as imported (d312)%s%s"),
		K.Floor, K.Surfaces, K.Grain, NOn, NOff, Said.Num() ? TEXT("; ") : TEXT(""), *FString::Join(Said, TEXT("; ")));
}

void FS47StationSurfaces::Step()
{
	if (!M) return;
	const bool bFree = S47OneStation::LookDrawn(M); // ONE-STATION-20261208 (s47.look.OneStation.Gate): every mode; 0 Freeform or the Night Shift, as before
	UStaticMeshComponent* Station = AS47Props::PlacedMesh(SSS::StationId());
	if (!Station) return;
	if (!bRead)
	{
		bRead = true;
		FString Error;
		if (!ReadFile(Parts, &Error)) UE_LOG(LogS47StationSurfaces, Display, TEXT("S47: station look: surfaces: %s, the defaults stand"), *Error);
		for (const FPart& P : Parts)
			UE_LOG(LogS47StationSurfaces, Display, TEXT("S47: station look: surfaces %s (M_%s, %s): tint %s roughness x%.2f normal x%.2f specular x%.2f uv x%.2f"),
				*P.Key, *P.Slot, P.bFloor ? TEXT("s47.look.GasPhoto.Floor") : TEXT("s47.look.GasPhoto.Surfaces"), *SSS::V3(P.Tint), P.Roughness, P.NormalScale, P.Specular, P.UvScale);
	}
	// Cheap every frame: four cvars, the component, its mesh and the few slots' materials
	const FK K = bFree ? Strength() : FK();
	const bool bNew = Station != For.Get() || Station->GetStaticMesh() != MeshFor.Get();
	if (!bNew && bAppliedOnce && K == Applied && Kept(Station, K)) return;
	if (!bNew && bAppliedOnce && K == Applied)
	{
		// someone else set one of these slots (a mesh swap gives its own back): look again, but never fight over a slot every frame
		if (Reapplied >= 30) return;
		if (++Reapplied == 30) UE_LOG(LogS47StationSurfaces, Warning, TEXT("S47: station look: surfaces: a slot keeps being changed by another system; left as it is from now"));
	}
	Resolve(Station, bNew || !bAppliedOnce);
	bAppliedOnce = true;
	Applied = K;
	Apply(Station, K);
}

bool FS47StationSurfaces::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s station surfaces: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };
	TArray<FPart> File;
	FString Error;
	const bool bFile = ReadFile(File, &Error);
	// either way a pass: the line says which (the photo block is merged into gas_look.json by the lead)
	Lines.Add(FString::Printf(TEXT("PASS station surfaces: %s"), bFile ? TEXT("gas_look.json photo.surfaces read") : *FString::Printf(TEXT("%s, the defaults stand"), *Error)));
	const TArray<FPart> Def = Defaults();
	const TArray<FPart>* Sets[] = { &Def, &File };
	for (const TArray<FPart>* Set : Sets)
	{
		const TCHAR* Which = Set == &Def ? TEXT("defaults") : TEXT("file");
		for (const FPart& P : *Set)
		{
			// in range; nothing brightened (the room is already bright against Tom's targets); the floor's sheen within the plan's band
			const bool bRange = SSS::VecIn(P.Tint, .6, 1.0) && SSS::In(P.Roughness, .3, 1.1) && SSS::In(P.NormalScale, .5, 2.5) && SSS::In(P.UvScale, .5, 4) && SSS::In(P.Specular, .2, 1);
			Check(bRange && !P.Slot.IsEmpty() && !SSS::IsGuarded(P.Slot),
				FString::Printf(TEXT("%s %s (M_%s): tint %s roughness x%.2f normal x%.2f specular x%.2f uv x%.2f in range, never brighter, not a guarded slot"), Which, *P.Key, *P.Slot, *SSS::V3(P.Tint), P.Roughness, P.NormalScale, P.Specular, P.UvScale));
			// strength 0 is the imported material's values bit for bit, 1 the factors over them
			FValues B;
			B.BaseColor = FLinearColor(.8f, .5f, .4f, 1.f); B.Roughness = .9f; B.NormalScale = 1.f; B.Specular = .8f; B.BaseUv = B.NormalUv = B.RoughUv = FLinearColor(.1f, .2f, 1.f, 1.f);
			const FValues Z = At(P, B, 0, 0), One = At(P, B, 1, 1), NoGrain = At(P, B, 1, 0);
			const bool bOne = FMath::IsNearlyEqual(One.BaseColor.G, float(B.BaseColor.G * P.Tint.Y), 1e-5f) && FMath::IsNearlyEqual(One.Roughness, float(B.Roughness * P.Roughness), 1e-5f)
				&& FMath::IsNearlyEqual(One.BaseUv.B, float(P.UvScale), 1e-5f) && One.BaseUv.R == B.BaseUv.R && One.BaseColor.A == B.BaseColor.A
				&& FMath::IsNearlyEqual(One.Specular, float(B.Specular * P.Specular), 1e-5f) && One.Specular <= B.Specular;
			Check(Z == B && bOne && NoGrain.BaseUv == B.BaseUv && NoGrain.NormalUv == B.NormalUv,
				FString::Printf(TEXT("%s %s: imported values at strength 0, the factors at 1 (roughness %.3f -> %.3f, uv %.2f -> %.2f; grain 0 keeps the uv)"), Which, *P.Key, Z.Roughness, One.Roughness, Z.BaseUv.B, One.BaseUv.B));
			if (P.Key == TEXT("floor"))
				Check(P.bFloor && SSS::In(P.Roughness, .35, .7) && P.Tint.X <= P.Tint.Y && P.Tint.Z <= P.Tint.Y,
					FString::Printf(TEXT("%s floor: wax at %.2f of the roughness, tint %s less salmon (red not over green) and browner (blue under green)"), Which, P.Roughness, *SSS::V3(P.Tint)));
			if (P.Key == TEXT("panel") || P.Key == TEXT("top"))
				Check(P.Tint.X <= P.Tint.Y && P.Tint.Y <= P.Tint.Z && P.UvScale >= 1,
					FString::Printf(TEXT("%s %s: less orange (tint %s: red under green under blue), the grain finer or kept (uv x%.2f)"), Which, *P.Key, *SSS::V3(P.Tint), P.UvScale));
			if (P.Key == TEXT("ceiling"))
				Check(P.Tint.Z <= P.Tint.X && P.Tint.GetMin() >= .8,
					FString::Printf(TEXT("%s ceiling: a light yellowing (tint %s, blue lowest, none under .8)"), Which, *SSS::V3(P.Tint)));
		}
		// the station's materials (gas_station/Materials): each matched by at most one part, the floor by M_Vinyl, the guarded never
		static const TCHAR* Known[] = { TEXT("M_Vinyl"), TEXT("M_BayFloor"), TEXT("M_WoodPanel"), TEXT("M_WoodTop"), TEXT("M_Laminate"), TEXT("M_Ceiling"),
			TEXT("M_CoolerLit"), TEXT("M_InTube"), TEXT("M_InTubeDead"), TEXT("M_InTubeFlicker"), TEXT("M_TubeBody"), TEXT("M_TubeLens"), TEXT("M_GlassNight"),
			TEXT("M_Glass"), TEXT("M_PanelWhite"), TEXT("M_InPaint"), TEXT("M_Soffit"), TEXT("M_ShelfCream"), TEXT("M_Pegboard"), TEXT("M_Concrete") };
		int32 NHit = 0;
		bool bGuardOk = true, bFloorOk = false;
		for (const TCHAR* Name : Known)
		{
			const int32 P = PartFor(*Set, Name, Name);
			if (P == INDEX_NONE) continue;
			++NHit;
			if (SSS::IsGuarded(Name)) bGuardOk = false;
			if (FString(Name) == TEXT("M_Vinyl")) bFloorOk = (*Set)[P].bFloor;
		}
		Check(NHit == Set->Num() && bGuardOk && bFloorOk,
			FString::Printf(TEXT("%s: %d of the station's materials matched for %d parts, the floor M_Vinyl, the cooler, tubes, bay floor and glass never"), Which, NHit, Set->Num()));
	}
	// the switches: the master times each, NaN and out of range clamped, 0 everywhere at master 0
	const FK A = StrengthOf(1, 1, 1, 1), Off = StrengthOf(0, 1, 1, 1), Half = StrengthOf(.5f, 1, .5f, 0), Bad = StrengthOf(std::numeric_limits<float>::quiet_NaN(), 2, -1, 1);
	Check(A.Floor == 1 && A.Surfaces == 1 && A.Grain == 1 && Off == FK() && Half.Floor == .5 && Half.Surfaces == .25 && Half.Grain == 0 && Bad == FK(),
		TEXT("switches: s47.look.GasPhoto times .Floor and .Surfaces (and .Surfaces.Grain under .Surfaces), 0 at master 0, clamped"));
	const FK Now = Strength();
	Lines.Add(FString::Printf(TEXT("PASS station surfaces: drawn now at floor %.2f, surfaces %.2f, grain %.2f"), Now.Floor, Now.Surfaces, Now.Grain));
	return bOk;
}
