#include "S47StationWindow.h"
#include "S47OneStation.h"
#include "S47CalicheLift.h"

#include "Components/BoxComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47Main.h"
#include "S47Props.h"
#include "S47StationLook.h"
#include "S47Three.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47StationWindow, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47StationWindowLocal
{
	using S47StationWindow::FConfig;
	const TCHAR* MasterName = TEXT("s47.look.GasPhoto");
	const TCHAR* PBaseColor = TEXT("BaseColorFactor"); // Interchange's glTF parameters (InterchangeGLTFMaterial.h), in M_Default
	const TCHAR* PMetallic = TEXT("MetallicFactor");
	const TCHAR* PRough = TEXT("RoughnessFactor");
	// SIGNS-20261208: the shop front's glass (S47CalicheLift StoreFront, slot M_StoreGlass) is import_recipe.material()'s: its opacity is
	// the glass map's alpha (the sign painter's letters on it .97), not a parameter, and its colour is the map's. Made metallic and grey
	// as M_GlassNight is, the painted transoms would turn to mirror at night; so only its Specular goes up (to 1: twice the F0 of .5)
	// and its Roughness down to the file's, the paint keeping its colour: a fainter mirror than the station's own pane, never a grey one
	const TCHAR* StoreGlassSlot = TEXT("StoreGlass");
	const TCHAR* RSpecular = TEXT("Specular");
	const TCHAR* RRough = TEXT("Roughness");
	constexpr float RSpecularNight = 1.f;
	const TCHAR* LiftPaneId = TEXT("lift:StoreFront");

	TAutoConsoleVariable<float> CvWindow(TEXT("s47.look.GasPhoto.Window"), 1.f,
		TEXT("LOOK-PLAN L-12 (times s47.look.GasPhoto, and the shop tubes' level: night only, gone at a power cut): the shop's night window and the door's glass reflect the room faintly (a half-silvered M_GlassNight, about a tenth back, the forecourt still seen through it) with Lumen's front-layer translucency reflections in the shop (Config/Props/gas_shop_photo.json window), 0..1; 0: exactly as d312."));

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
	FString FilePath() { return FPaths::ProjectConfigDir() / TEXT("Props") / TEXT("gas_shop_photo.json"); }
	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double Default) { double D; return O->TryGetNumberField(K, D) && FMath::IsFinite(D) ? D : Default; }
	bool Vec3(const TSharedPtr<FJsonObject>& O, const TCHAR* K, FVector& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!O->TryGetArrayField(K, A) || !A || A->Num() != 3) return false;
		const FVector V((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber());
		if (V.ContainsNaN()) return false;
		Out = V;
		return true;
	}
	FString C4(const FLinearColor& C) { return FString::Printf(TEXT("%.3f %.3f %.3f %.3f"), C.R, C.G, C.B, C.A); }
	bool Matches(const FString& Name, const FString& Slot) { return !Slot.IsEmpty() && (Name.Equals(Slot, ESearchCase::IgnoreCase) || Name.Equals(TEXT("M_") + Slot, ESearchCase::IgnoreCase)); }

	struct FSlot
	{
		int32 Index = INDEX_NONE;
		TWeakObjectPtr<UMaterialInterface> Base;
		TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
		S47StationWindow::FGlass Values;
		bool bColour = false, bMetal = false, bRough = false;
		bool bRecipe = false; // SIGNS: the shop front's M_StoreGlass (the recipe's parameter names; alpha its map's)
	};
	struct FPane
	{
		FString Id;
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		TWeakObjectPtr<UStaticMesh> Mesh;
		TArray<FSlot> Slots;
	};
	struct FState
	{
		bool bRead = false;
		S47StationWindow::FConfig Cfg;
		TArray<FPane> Panes;
		TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Made;
		double Applied = -1;   // the strength last written (-1: never: nothing has been touched)
		int32 Reapplied = 0;
		TWeakObjectPtr<AActor> BoxActor;
		TWeakObjectPtr<UBoxComponent> Box;
		TWeakObjectPtr<UPostProcessComponent> Volume;
	};
	FState& State() { static FState S; return S; }

	void Resolve(FState& S, FPane& P, UStaticMeshComponent* Comp)
	{
		P.Comp = Comp;
		P.Mesh = Comp->GetStaticMesh();
		P.Slots.Reset();
		const TArray<FName> Names = Comp->GetMaterialSlotNames();
		TArray<FString> Said;
		for (int32 I = 0; I < Comp->GetNumMaterials(); ++I)
		{
			UMaterialInterface* Mi = Comp->GetMaterial(I);
			UMaterialInterface* Base = Mi;
			// a slot that holds one of our instances (a mesh swap gives the old materials back): its imported material is the parent
			if (UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(Mi))
				if (S.Made.Contains(TWeakObjectPtr<UMaterialInstanceDynamic>(D)) && D->Parent) Base = D->Parent;
			const FString SlotName = Names.IsValidIndex(I) ? Names[I].ToString() : FString();
			const FString MatName = Base ? Base->GetName() : FString();
			const bool bRecipe = Base && (Matches(SlotName, StoreGlassSlot) || Matches(MatName, StoreGlassSlot));
			if (!Base || !(bRecipe || Matches(SlotName, S.Cfg.Slot) || Matches(MatName, S.Cfg.Slot))) continue;
			FSlot G;
			G.Index = I; G.Base = Base; G.bRecipe = bRecipe;
			FLinearColor C;
			float F = 0.f;
			// (the recipe's glass: its Specular held in Metallic's place, its colour never touched)
			if ((G.bColour = !bRecipe && Base->GetVectorParameterValue(FHashedMaterialParameterInfo(PBaseColor), C))) G.Values.Colour = C;
			if ((G.bMetal = Base->GetScalarParameterValue(FHashedMaterialParameterInfo(bRecipe ? RSpecular : PMetallic), F))) G.Values.Metallic = F;
			if ((G.bRough = Base->GetScalarParameterValue(FHashedMaterialParameterInfo(bRecipe ? RRough : PRough), F))) G.Values.Roughness = F;
			for (const TWeakObjectPtr<UMaterialInstanceDynamic>& W : S.Made) if (W.IsValid() && W->Parent == Base && W->GetOuter() == Comp) { G.Mid = W; break; }
			const UMaterial* Root = Base->GetMaterial();
			const UEnum* Blend = StaticEnum<EBlendMode>();
			Said.Add(FString::Printf(TEXT("slot %d '%s' (%s, %s, lighting mode %d, front layer %s): %s %s, %s %s, %s %s"), I, *SlotName, *MatName,
				Blend ? *Blend->GetNameStringByValue(int64(Base->GetBlendMode())) : TEXT("?"), Root ? int32(Root->TranslucencyLightingMode) : -1,
				Base->IsTranslucencyWritingFrontLayerTransparency() ? TEXT("yes") : TEXT("no"),
				// (SIGNS review: the recipe's glass logged by its own names: Specular, held in Metallic's place, and Roughness; its colour untouched)
				PBaseColor, G.bColour ? *C4(G.Values.Colour) : bRecipe ? TEXT("the map's (not touched)") : TEXT("MISSING"),
				bRecipe ? RSpecular : PMetallic, G.bMetal ? *FString::Printf(TEXT("%.3f"), G.Values.Metallic) : TEXT("MISSING"),
				bRecipe ? RRough : PRough, G.bRough ? *FString::Printf(TEXT("%.3f"), G.Values.Roughness) : TEXT("MISSING")));
			P.Slots.Add(G);
		}
		UE_LOG(LogS47StationWindow, Display, TEXT("S47: station look: window glass on %s (%s): %s"), *P.Id, P.Mesh.IsValid() ? *P.Mesh->GetName() : TEXT("no mesh"),
			Said.Num() ? *FString::Join(Said, TEXT("; ")) : *FString::Printf(TEXT("MISSING: no slot named %s or M_%s"), *S.Cfg.Slot, *S.Cfg.Slot));
	}

	UMaterialInterface* Wanted(const FSlot& G, double K) { return K > 0 && G.Mid.IsValid() ? static_cast<UMaterialInterface*>(G.Mid.Get()) : G.Base.Get(); }

	void Apply(FState& S, FPane& P, double K)
	{
		UStaticMeshComponent* Comp = P.Comp.Get();
		if (!Comp) return;
		for (FSlot& G : P.Slots)
		{
			UMaterialInterface* Base = G.Base.Get();
			if (!Base) continue;
			if (K <= 0)
			{
				if (Comp->GetMaterial(G.Index) != Base) Comp->SetMaterial(G.Index, Base); // the imported glass: exactly d312
				continue;
			}
			UMaterialInstanceDynamic* D = G.Mid.Get();
			if (!D)
			{
				D = UMaterialInstanceDynamic::Create(Base, Comp);
				G.Mid = D;
				S.Made.Add(D);
			}
			const S47StationWindow::FGlass V = S47StationWindow::At(G.Values, S.Cfg, K);
			if (G.bColour) D->SetVectorParameterValue(PBaseColor, V.Colour);
			if (G.bMetal) D->SetScalarParameterValue(G.bRecipe ? RSpecular : PMetallic, G.bRecipe ? FMath::Lerp(G.Values.Metallic, RSpecularNight, float(FMath::Min(K, 1.0))) : V.Metallic);
			if (G.bRough) D->SetScalarParameterValue(G.bRecipe ? RRough : PRough, V.Roughness);
			if (Comp->GetMaterial(G.Index) != D) Comp->SetMaterial(G.Index, D);
		}
	}
	bool Kept(const FPane& P, double K)
	{
		const UStaticMeshComponent* Comp = P.Comp.Get();
		if (!Comp) return true;
		for (const FSlot& G : P.Slots) if (G.Base.IsValid() && Comp->GetMaterial(G.Index) != Wanted(G, K)) return false;
		return true;
	}

	// The shop's box: one plain actor, a box with a body (UE 5.8's EncompassesPoint needs one; FS47StationLook::GiveBody) and a
	// post-process component under it that overrides only Lumen's front-layer translucency reflections.
	void Box(FState& S, UWorld* World, bool bOn)
	{
		if (!S.Cfg.bFrontLayer || !World) return;
		if (!S.BoxActor.IsValid() || S.BoxActor->GetWorld() != World)
		{
			if (!bOn) return; // never built while off: nothing at all
			FActorSpawnParameters SP;
			SP.Name = MakeUniqueObjectName(World, AActor::StaticClass(), TEXT("S47StationWindowBox"));
			SP.ObjectFlags |= RF_Transient;
			AActor* A = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, SP);
			if (!A) return;
			const FConfig& C = S.Cfg;
			const FVector Lo = S47Three::ToUE(C.Pivot + C.BoxMin), Hi = S47Three::ToUE(C.Pivot + C.BoxMax);
			UBoxComponent* B = NewObject<UBoxComponent>(A, TEXT("WindowBox"));
			B->SetBoxExtent((Hi - Lo).GetAbs() * .5, false);
			B->SetMobility(EComponentMobility::Movable);
			B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			B->SetGenerateOverlapEvents(false);
			A->SetRootComponent(B);
			B->RegisterComponent();
			B->SetWorldLocation((Lo + Hi) * .5);
			UPostProcessComponent* P = NewObject<UPostProcessComponent>(A, TEXT("WindowReflections"));
			P->SetupAttachment(B);
			P->bUnbound = false;
			P->Priority = 1.f;
			P->BlendRadius = 0.f;
			P->BlendWeight = 1.f;
			P->Settings.bOverride_LumenFrontLayerTranslucencyReflections = true;
			P->Settings.LumenFrontLayerTranslucencyReflections = 1;
			P->RegisterComponent();
			S.BoxActor = A; S.Box = B; S.Volume = P;
			UE_LOG(LogS47StationWindow, Display, TEXT("S47: station look: window reflections box (Lumen front-layer translucency reflections only) %.0f..%.0f, %.0f..%.0f, %.0f..%.0f cm"),
				FMath::Min(Lo.X, Hi.X), FMath::Max(Lo.X, Hi.X), FMath::Min(Lo.Y, Hi.Y), FMath::Max(Lo.Y, Hi.Y), FMath::Min(Lo.Z, Hi.Z), FMath::Max(Lo.Z, Hi.Z));
		}
		if (UPostProcessComponent* P = S.Volume.Get()) P->bEnabled = bOn;
		if (UBoxComponent* B = S.Box.Get()) FS47StationLook::GiveBody(B, bOn);
	}
}
namespace S47WinL = S47StationWindowLocal;

bool S47StationWindow::ReadFile(FConfig& Out, FString* Error)
{
	auto Fail = [&](const FString& Why) { if (Error) *Error = Why; return false; };
	Out = FConfig::Defaults();
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *S47WinL::FilePath())) return Fail(TEXT("no Config/Props/gas_shop_photo.json"));
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) return Fail(TEXT("gas_shop_photo.json does not read"));
	S47WinL::Vec3(J, TEXT("pivot"), Out.Pivot);
	const TSharedPtr<FJsonObject>* W = nullptr;
	if (!J->TryGetObjectField(TEXT("window"), W) || !W || !W->IsValid()) return Fail(TEXT("gas_shop_photo.json has no \"window\" block"));
	const TSharedPtr<FJsonObject>& O = *W;
	TArray<FString> Ids;
	if (O->TryGetStringArrayField(TEXT("props"), Ids) && Ids.Num()) Out.Props = Ids;
	O->TryGetStringField(TEXT("slot"), Out.Slot);
	O->TryGetStringField(TEXT("light"), Out.Light);
	Out.Opacity = S47WinL::Num(O, TEXT("opacity"), Out.Opacity);
	S47WinL::Vec3(O, TEXT("tint"), Out.Tint);
	Out.Metallic = S47WinL::Num(O, TEXT("metallic"), Out.Metallic);
	Out.Roughness = S47WinL::Num(O, TEXT("roughness"), Out.Roughness);
	O->TryGetBoolField(TEXT("front_layer"), Out.bFrontLayer);
	S47WinL::Vec3(O, TEXT("box_min"), Out.BoxMin);
	S47WinL::Vec3(O, TEXT("box_max"), Out.BoxMax);
	return true;
}

S47StationWindow::FGlass S47StationWindow::At(const FGlass& Base, const FConfig& C, double K)
{
	if (K <= 0) return Base; // the imported values, bit for bit
	const float F = float(FMath::Min(K, 1.0));
	FGlass V;
	V.Colour = FLinearColor(FMath::Lerp(Base.Colour.R, float(C.Tint.X), F), FMath::Lerp(Base.Colour.G, float(C.Tint.Y), F), FMath::Lerp(Base.Colour.B, float(C.Tint.Z), F),
		FMath::Lerp(Base.Colour.A, float(C.Opacity), F));
	V.Metallic = FMath::Lerp(Base.Metallic, float(C.Metallic), F);
	V.Roughness = FMath::Lerp(Base.Roughness, float(C.Roughness), F);
	return V;
}

double S47StationWindow::Reflectance(const FGlass& V)
{
	// the alpha blend draws the lit pane times its opacity; a smooth pane's specular colour is the F0: .04 for a dielectric, the
	// base colour for a metal
	const double Grey = (V.Colour.R + V.Colour.G + V.Colour.B) / 3.0;
	return FMath::Clamp(double(V.Colour.A), 0.0, 1.0) * FMath::Lerp(.04, Grey, FMath::Clamp(double(V.Metallic), 0.0, 1.0));
}

double S47StationWindow::Transmission(const FGlass& V) { return 1.0 - FMath::Clamp(double(V.Colour.A), 0.0, 1.0); }

double S47StationWindow::StrengthOf(float MasterValue, float WindowValue, float LightValue)
{
	return S47WinL::Unit(MasterValue) * S47WinL::Unit(WindowValue) * S47WinL::Unit(LightValue);
}

double S47StationWindow::Strength(const FConfig& C)
{
	const IConsoleVariable* V = S47WinL::Master();
	return StrengthOf(V ? V->GetFloat() : 1.f, S47WinL::CvWindow.GetValueOnGameThread(), AS47Props::LitLevel(C.Light));
}

bool S47StationWindow::Toggle()
{
	const bool bOn = S47WinL::CvWindow.GetValueOnGameThread() < .5f;
	S47WinL::CvWindow->Set(bOn ? 1.f : 0.f, ECVF_SetByConsole);
	return bOn;
}

void S47StationWindow::Step(US47Main* M)
{
	if (!M) return;
	S47WinL::FState& S = S47WinL::State();
	if (!S.bRead)
	{
		S.bRead = true;
		FString Error;
		if (!ReadFile(S.Cfg, &Error)) UE_LOG(LogS47StationWindow, Display, TEXT("S47: station look: window: %s, the defaults stand"), *Error);
		UE_LOG(LogS47StationWindow, Display, TEXT("S47: station look: window at full strength: alpha %.2f, colour %.2f %.2f %.2f, metallic %.2f, roughness %.3f (reflects %.3f, lets through %.2f; imported about .004 and .90), fades with %s, front layer %s"),
			S.Cfg.Opacity, S.Cfg.Tint.X, S.Cfg.Tint.Y, S.Cfg.Tint.Z, S.Cfg.Metallic, S.Cfg.Roughness, Reflectance(At(FGlass(), S.Cfg, 1)), Transmission(At(FGlass(), S.Cfg, 1)),
			*S.Cfg.Light, S.Cfg.bFrontLayer ? TEXT("on") : TEXT("off"));
		for (const FString& Id : S.Cfg.Props) { S47WinL::FPane P; P.Id = Id; S.Panes.Add(P); }
	}
	const bool bFree = S47OneStation::LookDrawn(M); // ONE-STATION-20261208 (s47.look.OneStation.Gate): every mode; 0 Freeform or the Night Shift, as before
	const double K = bFree ? Strength(S.Cfg) : 0.0;
	UWorld* World = nullptr;
	bool bChanged = false, bAny = false;
	// SIGNS-20261208: the shop front's panes (S47CalicheLift StoreFront: its frame's glass and the pay sash's) beside the props' glass, one
	// pane each as built now; a pane whose part is gone (the night closed, the lift rebuilt) leaves the list
	{
		TArray<UStaticMeshComponent*> Lift;
		S47CalicheLift::StoreGlassParts(Lift);
		const int32 Was = S.Panes.Num();
		S.Panes.RemoveAll([&Lift](const S47WinL::FPane& P) { return P.Id == S47WinL::LiftPaneId && (!P.Comp.IsValid() || !Lift.Contains(P.Comp.Get())); });
		bool bAdded = false;
		for (UStaticMeshComponent* C : Lift)
			if (!S.Panes.ContainsByPredicate([C](const S47WinL::FPane& P) { return P.Id == S47WinL::LiftPaneId && P.Comp.Get() == C; }))
			{
				S47WinL::FPane& P = S.Panes.AddDefaulted_GetRef();
				P.Id = S47WinL::LiftPaneId;
				S47WinL::Resolve(S, P, C);
				bAdded = true;
			}
		if (bAdded || S.Panes.Num() != Was) { S.Reapplied = 0; bChanged = bAdded; }
	}
	for (S47WinL::FPane& P : S.Panes)
	{
		UStaticMeshComponent* Comp = P.Id == S47WinL::LiftPaneId ? P.Comp.Get() : AS47Props::PlacedMesh(P.Id);
		if (!Comp) continue;
		bAny = true;
		if (!World) World = Comp->GetWorld();
		if (Comp != P.Comp.Get() || Comp->GetStaticMesh() != P.Mesh.Get())
		{
			// a new world or the Night Shift's mesh swap (S47MidnightBackrooms): find the slots again, and nothing written until wanted
			S47WinL::Resolve(S, P, Comp);
			bChanged = true;
		}
	}
	if (!bAny) return;
	// only while it is or was on: before the first night nothing is ever touched
	if (S.Applied < 0 && K <= 0 && !bChanged) return;
	const bool bCross = (K > 0) != (S.Applied > 0);
	if (!bChanged && !bCross && FMath::Abs(K - S.Applied) < .01)
	{
		bool bKept = true;
		for (const S47WinL::FPane& P : S.Panes) bKept &= S47WinL::Kept(P, S.Applied);
		if (bKept) return;
		// someone else set the slot (a mesh swap gives its own back): write again, but never fight over it every frame
		if (S.Reapplied >= 30) return;
		if (++S.Reapplied == 30) UE_LOG(LogS47StationWindow, Warning, TEXT("S47: station look: window: a glass slot keeps being changed by another system; left as it is from now"));
	}
	if (S.Applied < 0 && K <= 0) return;
	for (S47WinL::FPane& P : S.Panes) S47WinL::Apply(S, P, K);
	S47WinL::Box(S, World, K > 0);
	if (bCross || bChanged)
	{
		int32 NSlots = 0;
		for (const S47WinL::FPane& P : S.Panes) NSlots += P.Slots.Num();
		const FGlass Drawn = At(FGlass(), S.Cfg, K);
		UE_LOG(LogS47StationWindow, Display, TEXT("S47: station look: window %s at %.2f (s47.look.GasPhoto x .Window x %s lit %.2f): %d glass slots, reflects %.3f, lets through %.2f; front-layer box %s"),
			K > 0 ? TEXT("mirrors the room") : TEXT("off, the imported glass (d312)"), K, *S.Cfg.Light, AS47Props::LitLevel(S.Cfg.Light), NSlots,
			K > 0 ? Reflectance(Drawn) : 0.0, K > 0 ? Transmission(Drawn) : 1.0,
			S.Volume.IsValid() ? (S.Volume->bEnabled ? (S.Box.IsValid() && S.Box->BodyInstance.IsValidBodyInstance() ? TEXT("on, with a body") : TEXT("on, NO body yet")) : TEXT("off")) : TEXT("not built"));
	}
	S.Applied = K;
}

bool S47StationWindow::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s station window: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };
	const float NaN = std::numeric_limits<float>::quiet_NaN();
	Check(StrengthOf(1, 1, 1) == 1 && StrengthOf(1, 1, 0) == 0 && StrengthOf(1, 1, -1) == 0 && StrengthOf(0, 1, 1) == 0 && StrengthOf(1, 0, 1) == 0
		&& StrengthOf(1, 1, .5f) == .5 && StrengthOf(NaN, 1, 1) == 0 && StrengthOf(1, 1, NaN) == 0,
		TEXT("switches: s47.look.GasPhoto times .Window times the shop tubes' level: 0 by day and at a power cut (level 0), 0 when the level is unknown (-1), half at half-lit, NaN 0"));
	FGlass Imported;
	Imported.Colour = FLinearColor(.0036765f, .0051815f, .0069954f, .1f); Imported.Metallic = 0.f; Imported.Roughness = .02f;
	FConfig F;
	FString Error;
	const bool bFile = ReadFile(F, &Error);
	Check(true, bFile ? FString::Printf(TEXT("gas_shop_photo.json window read: %s"), *FString::Join(F.Props, TEXT(", "))) : FString::Printf(TEXT("%s, the defaults stand"), *Error));
	const FConfig Def = FConfig::Defaults();
	const FConfig* Sets[] = { &Def, &F };
	for (const FConfig* C : Sets)
	{
		const TCHAR* Which = C == &Def ? TEXT("defaults") : TEXT("file");
		const FGlass Z = At(Imported, *C, 0), One = At(Imported, *C, 1), Half = At(Imported, *C, .5);
		Check(Z == Imported && One.Colour.A == float(C->Opacity) && One.Metallic == float(C->Metallic) && Half.Colour.A > Imported.Colour.A && Half.Colour.A < One.Colour.A,
			FString::Printf(TEXT("%s: the imported glass bit for bit at 0, the file's at 1 (alpha %.2f -> %.2f, metallic %.1f -> %.1f), between at .5"), Which, Imported.Colour.A, One.Colour.A, Imported.Metallic, One.Metallic));
		const double R0 = Reflectance(Imported), R1 = Reflectance(One), T1 = Transmission(One);
		Check(R1 >= .05 && R1 <= .20 && R1 > 5 * R0 && T1 >= .65 && C->Roughness >= 0 && C->Roughness <= .15 && C->Opacity <= .35,
			FString::Printf(TEXT("%s: the room comes back visibly but faintly (%.3f of it, imported %.4f; .05 to .20), the forecourt and the watcher's eyes still seen (%.2f through, at least .65), sharp (roughness %.3f)"),
				Which, R1, R0, T1, C->Roughness));
		const FVector Lo = C->BoxMin.ComponentMin(C->BoxMax), Hi = C->BoxMin.ComponentMax(C->BoxMax);
		Check(Lo.X <= -.27 && Hi.X >= -.26 && Lo.Y <= 2.15 && Hi.Y >= 3.91 && Lo.Z <= 5.79 && Hi.Z >= 10.39 && Hi.X - Lo.X < 12 && Hi.Z - Lo.Z < 13,
			FString::Printf(TEXT("%s: the front-layer box holds the night window's pane (x -.264, 2.15..3.90 high, z 5.79..10.39) and stays on the shop"), Which));
	}
	Lines.Add(FString::Printf(TEXT("PASS station window: drawn now at %.2f (%s lit %.2f)"), Strength(F), *F.Light, AS47Props::LitLevel(F.Light)));
	return bOk;
}
