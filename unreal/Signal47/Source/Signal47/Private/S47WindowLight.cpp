#include "S47WindowLight.h"

#include "Components/LightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "S47Three.h"
#include "S47CountyMap.h"
#include "S47Web.h"

namespace
{
	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double D = 0) { double V = D; if (O) O->TryGetNumberField(K, V); return V; }
	const TArray<TSharedPtr<FJsonValue>>& Arr(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		static const TArray<TSharedPtr<FJsonValue>> Empty;
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		return O && O->TryGetArrayField(K, A) ? *A : Empty;
	}
}

FS47WindowLights::~FS47WindowLights()
{
	FWorldDelegates::OnWorldPostActorTick.Remove(LightTick);
	for (const FWin& Wn : Wins) if (URectLightComponent* L = Wn.Light.Get(); L && L->GetOwner() == Web.Get()) L->DestroyComponent();
}

bool FS47WindowLights::Build(AS47Web* W, const TSharedPtr<FJsonObject>& J)
{
	Web = W;
	if (!J || !W) return false;
	J->TryGetStringField(TEXT("name"), Name);
	Set = int32(Num(J, TEXT("set"), -1));
	BaseScale = FMath::Max(0.001f, W->FloodScaleOf(Set));
	FVector Origin = FVector::ZeroVector;
	const TArray<TSharedPtr<FJsonValue>>& O = Arr(J, TEXT("origin"));
	if (O.Num() == 3) Origin = FVector(O[0]->AsNumber(), O[1]->AsNumber(), O[2]->AsNumber());
	TArray<FVector> Pos;
	const TArray<TSharedPtr<FJsonValue>>& P = Arr(J, TEXT("pos"));
	for (int32 k = 0; k + 2 < P.Num(); k += 3) Pos.Add(FVector(P[k]->AsNumber(), P[k + 1]->AsNumber(), P[k + 2]->AsNumber()));
	const FS47WebNode* N = W->Node(int32(Num(J, TEXT("node"), -1)));
	UStaticMeshComponent* M = N ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
	if (!M) return false;
	Parent = N->Parent;
	// Retire the additive ground projection. These panes now emit from the facade and objects
	// between the window and the ground can cast actual shadows into that light.
	M->SetHiddenInGame(true);
	M->SetVisibility(false);
	M->SetCastShadow(false);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh = M;
	if (S47CountyMap::IsCountyE(W->GetWorld()) && Name != TEXT("saro")) return false;
	for (const TSharedPtr<FJsonValue>& V : Arr(J, TEXT("wins")))
	{
		const TSharedPtr<FJsonObject> Wo = V->AsObject();
		FWin Wn;
		Wo->TryGetStringField(TEXT("id"), Wn.Id);
		Wn.Slot = int32(Num(Wo, TEXT("slot"), -1)); Wn.K = Num(Wo, TEXT("k")); Wn.W0 = Num(Wo, TEXT("w0"), 1); Wn.Level = Num(Wo, TEXT("level"), 1);
		const TArray<TSharedPtr<FJsonValue>>& C = Arr(Wo, TEXT("col"));
		const FLinearColor Col = C.Num() >= 3 ? FLinearColor(C[0]->AsNumber(), C[1]->AsNumber(), C[2]->AsNumber()) : FLinearColor::White;
		const int32 At = int32(Num(Wo, TEXT("at"))), Count = int32(Num(Wo, TEXT("n")));
		// The export's final 5 x 5 glow grid starts on the wall and runs 1.6 m outward. It
		// retains the original pane's span and normal even in older manifests without transforms.
		const int32 Glow = At + Count - 25;
		if (Count >= 25 && Pos.IsValidIndex(Glow) && Pos.IsValidIndex(Glow + 24))
		{
			FVector Sill = FVector::ZeroVector, Outer = FVector::ZeroVector;
			for (int32 I = 0; I < 5; ++I) { Sill += Pos[Glow + I]; Outer += Pos[Glow + 20 + I]; }
			Sill /= 5; Outer /= 5;
			FVector Out = Outer - Sill; Out.Y = 0; Out.Normalize();
			const double Width = FMath::Max(0.5, FVector::Dist(Pos[Glow], Pos[Glow + 4]) - 0.7);
			const bool bTv = Wn.Id.StartsWith(TEXT("tv"));
			// Pane heights are the existing source dimensions in ControlRoom/MotelFront/Town.
			const double Height = Name == TEXT("saro") ? 1.8 : Wn.Id == TEXT("office") ? 1.36 : Wn.Id == TEXT("room6") ? 1.2 : bTv || Wn.Id == TEXT("warm") ? 1.15 : 1.7;
			const double CentreY = Name == TEXT("saro") ? 1.85 : Wn.Id == TEXT("office") ? 1.39 : Wn.Id == TEXT("room6") ? 1.38 : bTv || Wn.Id == TEXT("warm") ? 1.5 : 1.55;
			FVector Location = Origin + Sill + Out * 0.08 + FVector(0, CentreY - 0.02, 0);
			// These three rects belong to Web, not to the moving facade. Only use a
			// committed house offset once, in Three metres, before converting to UE.
			if (Name == TEXT("town") && N == W->Node(1557) && M->GetOwner() == W
				&& Parent == 1431 && Parent == W->Handle(TEXT("world.town.group")) && Set >= 0 && Set == W->FloodSet(TEXT("town")))
			{
				const TCHAR* Home = nullptr;
				if (Wn.Id == TEXT("tv1") && Wn.Slot == 14) Home = TEXT("H01");
				else if (Wn.Id == TEXT("tv2") && Wn.Slot == 15) Home = TEXT("H03");
				else if (Wn.Id == TEXT("warm") && Wn.Slot == -1) Home = TEXT("H04");
				if (Home)
				{
					FVector Offset = FVector::ZeroVector;
					if (W->CalicheHomeOffset(Home, Offset) && !Offset.ContainsNaN()) Location += Offset;
				}
			}
			URectLightComponent* L = NewObject<URectLightComponent>(W);
			L->SetupAttachment(W->GetRootComponent());
			L->SetMobility(EComponentMobility::Movable);
			L->SetIntensityUnits(ELightUnits::Lumens);
			L->SetIntensity(0);
			L->SetLightColor(Col);
			L->SetSourceWidth(float(Width * 100));
			L->SetSourceHeight(float(Height * 100));
			L->SetAttenuationRadius(900);
			L->SetBarnDoorAngle(70);
			L->SetBarnDoorLength(20);
			L->SetCastShadows(true);
			L->SetCastVolumetricShadow(true);
			L->ContactShadowLengthInWS = true; L->ContactShadowLength = 18.f;
			L->ContactShadowCastingIntensity = 0.65f;
			L->SetVolumetricScatteringIntensity(0.35f);
			if ((Name == TEXT("motel") || Name == TEXT("court"))) L->ComponentTags.AddUnique(TEXT("S47Light.motel.window"));
			L->SetVisibility(false);
			L->RegisterComponent();
			L->SetWorldLocationAndRotation(S47Three::ToUE(Location), S47Three::DirToUE(Out).Rotation());
			Wn.Light = L;
		}
		Wins.Add(Wn);
	}
	const TWeakObjectPtr<AS47Web> WeakWeb = W;
	LightTick = FWorldDelegates::OnWorldPostActorTick.AddLambda([this, WeakWeb](UWorld* World, ELevelTick, float)
	{
		if (WeakWeb.IsValid() && WeakWeb->GetWorld() == World) Update();
	});
	Update();
	return Wins.Num() > 0;
}

void FS47WindowLights::SetLevel(const FString& Id, double K)
{
	for (FWin& Wn : Wins) if (Wn.Id == Id && Wn.Slot < 0) Wn.Level = K;
}

TMap<FString, double> FS47WindowLights::Levels() const
{
	TMap<FString, double> O;
	for (const FWin& Wn : Wins) O.Add(Wn.Id, FMath::Max(O.FindRef(Wn.Id), Wn.Level));
	return O;
}

double FS47WindowLights::Darkness() const { return 1; }

void FS47WindowLights::Update()
{
	AS47Web* W = Web.Get();
	if (!W) return;
	if (!bBakedLightsBound && (Name == TEXT("motel") || Name == TEXT("court")) && W->HasBakedOutposts())
	{
		const TArray<ULightComponent*> Baked = W->FindBakedLightsByRole(TEXT("S47Light.motel.window"), true);
		if (!Baked.IsEmpty())
		{
			bBakedLightsBound = true;
			TSet<ULightComponent*> Used;
			for (FWin& Wn : Wins)
			{
				URectLightComponent* Old = Wn.Light.Get();
				if (!Old || Old->GetOwner() != W) continue;
				URectLightComponent* Best = nullptr;
				double BestDistSq = 50.0 * 50.0;
				for (ULightComponent* Cand : Baked)
				{
					if (!Cand || Used.Contains(Cand)) continue;
					URectLightComponent* Rect = Cast<URectLightComponent>(Cand);
					if (!Rect) continue;
					const double DistSq = FVector::DistSquared(Rect->GetComponentLocation(), Old->GetComponentLocation());
					if (DistSq <= BestDistSq) { BestDistSq = DistSq; Best = Rect; }
				}
				if (Best)
				{
					Used.Add(Best);
					Best->SetMobility(EComponentMobility::Movable);
					Best->SetIntensityUnits(ELightUnits::Lumens);
					Best->SetSourceWidth(Old->SourceWidth);
					Best->SetSourceHeight(Old->SourceHeight);
					Best->SetAttenuationRadius(Old->AttenuationRadius);
					Best->SetBarnDoorAngle(Old->BarnDoorAngle);
					Best->SetBarnDoorLength(Old->BarnDoorLength);
					Best->SetCastShadows(Old->CastShadows);
					Best->SetCastVolumetricShadow(Old->bCastVolumetricShadow);
					Best->ContactShadowLengthInWS = Old->ContactShadowLengthInWS;
					Best->ContactShadowLength = Old->ContactShadowLength;
					Best->ContactShadowCastingIntensity = Old->ContactShadowCastingIntensity;
					Best->SetVolumetricScatteringIntensity(Old->VolumetricScatteringIntensity);
					UE_LOG(LogTemp, Display, TEXT("S47: motel window bound to %s, offset %.2f cm"), *Best->GetPathName(), FMath::Sqrt(BestDistSq));
					Wn.Light = Best;
					Old->SetVisibility(false);
					Old->DestroyComponent();
				}
			}
		}
	}
	if (UStaticMeshComponent* M = Mesh.Get()) M->SetVisibility(false);
	const bool bArea = Parent < 0 || FS47Obj(W, Parent).Shown();
	const double Scale = FMath::Max(0.f, W->FloodScaleOf(Set)) / BaseScale;
	for (FWin& Wn : Wins)
	{
		if (Wn.Slot >= 0) Wn.Level = FMath::Max(0.f, W->FloodPos(Set, Wn.Slot).A) / FMath::Max(0.001, Wn.W0);
		if (URectLightComponent* L = Wn.Light.Get())
		{
			const float Lumens = bArea ? float(2000 * Wn.K * FMath::Max(0.0, Wn.Level) * Scale) : 0.f;
			L->SetIntensity(Lumens);
			if (Wn.Slot >= 0) L->SetLightColor(W->FloodCol(Set, Wn.Slot));
			if (L->IsVisible() != (Lumens > 0.01f)) L->SetVisibility(Lumens > 0.01f);
		}
	}
}
