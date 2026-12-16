#include "S47GameMode.h"
#include "S47HUD.h"
#include "S47Web.h"
#include "S47Story.h"
#include "S47Walker.h"
#include "Engine/World.h"
#include "S47Startup.h"
#include "S47CountyMap.h"
#include "Engine/Level.h"
#include "Engine/TargetPoint.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/MessageDialog.h"
#if WITH_EDITOR
#include "Editor.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

#include "Engine/LevelStreaming.h"
#include "Components/RectLightComponent.h"
#include "Components/DecalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ScopeExit.h"
#include "S47WorldLayer.h"
#include "S47Props.h"
#include "S47Obj.h"
#include "S47Fab1123B.h"
#include "S47OptionalMeshPart.h"

bool S47ReuseBuildShell(AS47Web* Web, UStaticMeshComponent* Shell);
bool S47ReuseShellBounce(AS47Web* Web, UStaticMeshComponent* Shell);

struct FS47ShellReuse
{
 TWeakObjectPtr<AS47OptionalMeshPart> Part;
 TWeakObjectPtr<UStaticMeshComponent> Mesh;
 TArray<TWeakObjectPtr<UMaterialInterface>> Slots;
 bool Original(UWorld* World, bool First, bool Exterior=false)
 {
  const int32 Count=Exterior?9:8;
  const FName Tag(Exterior?TEXT("S47SaroPart.lived.LivedSaroExterior"):TEXT("S47SaroPart.lived.LivedSaroShell"));
  const FString Path(Exterior?TEXT("/Game/Lived/Saro/SM_Lived_SaroExterior.SM_Lived_SaroExterior")
                             :TEXT("/Game/Lived/Shell/SM_Lived_SaroShell.SM_Lived_SaroShell"));
  int32 Copies=0;
  AActor* Owner=nullptr;
  for(ULevel* L:World->GetLevels())if(IsValid(L))for(AActor* A:L->Actors)if(IsValid(A))
  {
   if(A->ActorHasTag(Tag)){if(Owner)return false;Owner=A;}
   for(UActorComponent* P:A->GetComponents())
    if(auto* C=Cast<UStaticMeshComponent>(P);IsValid(C)&&C->IsRegistered()&&C->GetStaticMesh()&&C->GetStaticMesh()->GetPathName()==Path)++Copies;
  }
  auto* A=Cast<AS47OptionalMeshPart>(Owner);
  auto* C=A?A->StaticMeshComponent.Get():nullptr;
  if(Copies!=1||!A||!IsValid(C)||A->Tags.Num()!=1||!A->IsHidden()||A->GetActorEnableCollision()
   ||A->GetLevel()->GetOutermost()->GetName()!=TEXT("/Game/Signal47/Maps/SARO_Observatory")
   ||C->GetOwner()!=A||!C->IsRegistered()||!C->GetVisibleFlag()||C->bHiddenInGame||!C->CastShadow
   ||C->GetAttachParent()!=A->GetRootComponent()||!C->GetComponentTransform().Equals(FTransform::Identity,.0001)
   ||C->BodyInstance.GetCollisionEnabled(false)!=ECollisionEnabled::NoCollision
   ||!AS47OptionalMeshPart::HasPlacementResponses(C,false)||C->CanEverAffectNavigation()||C->GetGenerateOverlapEvents()
   ||!C->LightingChannels.bChannel0||C->LightingChannels.bChannel1||C->LightingChannels.bChannel2
   ||!C->GetStaticMesh()||C->GetStaticMesh()->GetPathName()!=Path||C->GetNumMaterials()!=Count)return false;
  if(First){Part=A;Mesh=C;}
  if(Part.Get()!=A||Mesh.Get()!=C)return false;
  for(int32 I=0;I<Count;++I)
  {
   auto* Mat=C->GetMaterial(I);
   if(!IsValid(Mat))return false;
   if(First)Slots.Add(Mat);
   if(!Slots.IsValidIndex(I)||Slots[I].Get()!=Mat)return false;
  }
  return Slots.Num()==Count&&S47ReuseShellBounce(nullptr,C);
 }
 // Shell.Borrow has already built both wall nodes and run the real channel pass.
 bool CheckExterior(AS47Web* Web,int32 Round)
 {
  auto* A=Part.Get();
  auto* C=Mesh.Get();
  if(!A||!C||!Web->SaroLayer||!Web->SaroLayer->Borrows(A)||A->IsHidden()||A->GetActorEnableCollision()
   ||!C->IsRegistered()||C->bHiddenInGame||!C->LightingChannels.bChannel2||!Web->UsableAt(C).IsEmpty())return false;
  const int32 Id=Web->NodeOf(C);
  const auto* Node=Id>=0?Web->Node(Id):nullptr;
  if(!Node||Node->Name!=TEXT("LivedSaroExterior")||Node->Comp.Get()!=C||Node->Parent<0
   ||Node->Parent!=Web->Handle(TEXT("ext.group"))||!Node->bVis||C->GetVisibleFlag()!=Web->ObjAt(Id).Shown())return false;
  int32 Copies=0;
  for(int32 I=0;I<Web->PartCount();++I)
   if(const auto* N=Web->Node(I))
    if(auto* P=Cast<UStaticMeshComponent>(N->Comp.Get());IsValid(P)&&P->GetStaticMesh()==C->GetStaticMesh())++Copies;
  if(Copies!=1||Slots.Num()!=9||C->GetNumMaterials()!=9)return false;
  for(int32 I=0;I<9;++I)if(!Slots[I].IsValid()||Slots[I].Get()!=C->GetMaterial(I))return false;
  Web->SetVisible(Id,false);
  if(C->GetVisibleFlag()||C->BodyInstance.GetCollisionEnabled(false)!=ECollisionEnabled::NoCollision)return false;
  UE_LOG(LogTemp,Display,TEXT("S47 exterior reuse claim round=%d actor=%u mesh=%u channel2=1 visible=0 slots=9"),Round,A->GetUniqueID(),C->GetUniqueID());
  return true;
 }
 bool Borrow(AS47Web* Web,int32 Round)
 {
  auto* A=Part.Get();
  auto* C=Mesh.Get();
  if(!A||!C||!Web->SaroLayer||!Web->SaroLayer->Borrows(A)||!A->IsHidden()||Web->NodeOf(C)!=INDEX_NONE
   ||!S47ReuseBuildShell(Web,C)||A->IsHidden()||A->GetActorEnableCollision()||!S47ReuseShellBounce(Web,C))return false;
  Web->SetVisible(Web->NodeOf(C),false);
  if(C->GetVisibleFlag()||!C->IsRegistered()||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return false;
  UE_LOG(LogTemp,Display,TEXT("S47 shell reuse claim round=%d actor=%u mesh=%u channel2=1 visible=0 slots=8"),Round,A->GetUniqueID(),C->GetUniqueID());
  return true;
 }
};

static bool S47CheckOwners(UWorld* W, int32 WantedWeb, int32 WantedStory)
{
	int32 Web = 0, Story = 0;
	TSet<ULevel*> Loaded;
	Loaded.Add(W->PersistentLevel);
	for (ULevel* L : W->GetLevels()) if (IsValid(L)) Loaded.Add(L);
	for (ULevelStreaming* S : W->GetStreamingLevels())
		if (IsValid(S) && IsValid(S->GetLoadedLevel())) Loaded.Add(S->GetLoadedLevel());
	for (ULevel* L : Loaded)
		for (AActor* A : L->Actors)
		{
			if (!IsValid(A)) continue;
			if (A->IsA<AS47Web>()) ++Web;
			else if (A->IsA<AS47Story>()) ++Story;
			else continue;
			if (L != W->PersistentLevel || A->GetLevel() != L || A->GetWorld() != W) return false;
		}
	UE_LOG(LogTemp, Display, TEXT("S47 world owners web=%d story=%d"), Web, Story);
	return Web == WantedWeb && Story == WantedStory;
}

// Only the isolated two-Web test. No player or Hero tick is involved.
struct FS47ArrivalReuse
{
	struct FPart
	{
		FName Key;
		TWeakObjectPtr<AActor> Actor;
		TWeakObjectPtr<UDecalComponent> Decal;
	};
	TArray<FPart> Parts;
	TWeakObjectPtr<ULevel> Saro;
	TWeakObjectPtr<UMaterialInterface> Base;
	TWeakObjectPtr<UDecalComponent> Changed;
	TWeakObjectPtr<UMaterialInstanceDynamic> Override;

	bool Original() const
	{
		if (!Saro.IsValid() || !Base.IsValid() || Parts.Num() != 39) return false;
		for (const FPart& P : Parts)
		{
			auto* D = P.Decal.Get();
			auto* A = P.Actor.Get();
			if (!D || !A || A->GetLevel() != Saro.Get() || !Saro->Actors.Contains(A) || A->GetRootComponent() != D || D->GetOwner() != A || !A->ActorHasTag(P.Key)
				|| !A->IsHidden() || !D->IsRegistered() || !D->GetVisibleFlag() || D->bHiddenInGame
				|| D->GetDecalMaterial() != Base.Get()) return false;
		}
		return true;
	}

	bool Borrow(AS47Web* Web, int32 Round)
	{
		auto* Layer = Web->SaroLayer.Get();
		auto* Level = Layer ? Layer->Get() : nullptr;
		if (!Level || Level->GetOutermost()->GetName() != TEXT("/Game/Signal47/Maps/SARO_Observatory")) return false;
		if (Round == 1)
		{
			Saro = Level;
			Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Signal47/Look/M_SaroHero_GroundDecal.M_SaroHero_GroundDecal"));
			for (AActor* A : Level->Actors) if (IsValid(A))
				for (FName Tag : A->Tags) if (Tag.ToString().StartsWith(TEXT("S47SaroDecal.Arrival")))
					Parts.Add(FPart{Tag, A, Cast<UDecalComponent>(A->GetRootComponent())});
		}
		if (Level != Saro.Get() || !Original()) return false;
		auto* Pale = UMaterialInstanceDynamic::Create(Base.Get(), Web);
		auto* Ledge = UMaterialInstanceDynamic::Create(Base.Get(), Web);
		if (!Pale || !Ledge || Pale == Ledge || Pale->Parent.Get() != Base.Get() || Ledge->Parent.Get() != Base.Get()) return false;
		for (int32 I = 0; I < 39; ++I)
		{
			const FName Key(*FString::Printf(TEXT("S47SaroDecal.Arrival%s_%03d"), I < 37 ? TEXT("Pale") : TEXT("Ledge"), I < 37 ? I : I - 37));
			const FPart* P = Parts.FindByPredicate([Key](const FPart& Part) { return Part.Key == Key; });
			if (!P || !Layer->Borrows(P->Actor.Get())) return false;
			auto* Shared = I < 37 ? Pale : Ledge;
			UMaterialInstanceDynamic* Bound = nullptr;
			auto* D = Layer->ClaimDecal(Key, Base.Get(), Bound, Shared);
			if (!D || D != P->Decal.Get() || Bound != Shared || D->GetDecalMaterial() != Shared
				|| D->GetOwner()->IsHidden() || !D->IsVisible() || !Layer->SetDecalVisible(D, false) || D->GetVisibleFlag()) return false;
		}
		if (Round == 2)
		{
			// One later writer wins, both now and through EndPlay. Leave the component
			// visible as it was originally, since our lease no longer owns its flags.
			const FPart& P = Parts[0];
			auto* D = P.Decal.Get();
			if (!Layer->SetDecalVisible(D, true) || !D->IsVisible()) return false;
			Changed = D;
			Override = UMaterialInstanceDynamic::Create(Base.Get(), D);
			if (!Override.IsValid()) return false;
			D->SetDecalMaterial(Override.Get());
			UMaterialInstanceDynamic* Bound = nullptr;
			auto* Replacement = P.Key.ToString().Contains(TEXT("ArrivalPale_")) ? Ledge : Pale;
			if (Layer->ClaimDecal(P.Key, Base.Get(), Bound, Replacement) || Bound || !Layer->SetDecalVisible(D, false)
				|| !D->GetVisibleFlag() || D->GetDecalMaterial() != Override.Get()) return false;
		}
		return true;
	}

	bool UndoOverride()
	{
		auto* D = Changed.Get();
		if (!D || !Override.IsValid() || !Base.IsValid() || D->GetDecalMaterial() != Override.Get()) return false;
		const bool bVisible = D->GetVisibleFlag();
		D->SetDecalMaterial(Base.Get());
		Changed.Reset();
		return bVisible;
	}
};

// Editor-only probe of the three *current* Web-owned packing table props. No pumping the clock,
// no resetting the production cache between rounds. Inspect all phases even on a failed toggle.
struct FS47PackingProbe
{
	TWeakObjectPtr<UStaticMeshComponent> Live[3];

	bool Measure(AS47Web* Web, int32 Round, const TCHAR* Phase, bool bOn)
	{
		static const TCHAR* const Roles[] = { TEXT("Toolbox"), TEXT("HandTools"), TEXT("WireSpool") };
		static const double X[] = { 797590., 797705., 797800. };
		const int32 Parent = Web->Handle(TEXT("world.town.group"));
		const auto* Root = Web->Node(Parent);
		bool Good = Root && Web->Area() == TEXT("diner") && Web->ObjAt(Parent).Shown() && S47Fab1123B::On() == bOn;
		FCollisionResponseContainer Mask(ECR_Ignore);
		Mask.SetResponse(ECC_Visibility, ECR_Block);
		const auto Mode = bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision;
		for (int32 I = 0; I < 3; ++I)
		{
			const FString Id = FString(TEXT("fab1123bPack")) + Roles[I];
			const FString Name = TEXT("prop:") + Id;
			UStaticMeshComponent* C = AS47Props::PlacedMesh(Id);
			if (!IsValid(C)) { UE_LOG(LogTemp, Error, TEXT("S47 Pack missing %s"), *Id); Good = false; continue; }
			if (!Live[I].IsValid()) Live[I] = C;
			const int32 Index = Web->NodeOf(C);
			const auto* N = Web->Node(Index);
			int32 Named = 0, Copies = 0;
			for (int32 J = 0; J < Web->PartCount(); ++J)
				if (const auto* P = Web->Node(J); P && P->Name == Name) ++Named;
			const FString Mesh = FString::Printf(TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_%s.SM_Fab1123_%s"), Roles[I], Roles[I]);
			const FString Slot = FString::Printf(TEXT("/Game/Licensed/Fab20261123/Meshes/Materials/M_Fab1123_%s.M_Fab1123_%s"), Roles[I], Roles[I]);
			for (ULevel* Level : Web->GetWorld()->GetLevels()) if (IsValid(Level))
				for (AActor* A : Level->Actors) if (IsValid(A))
					for (UActorComponent* Part : A->GetComponents())
						if (auto* Other = Cast<UStaticMeshComponent>(Part); IsValid(Other) && Other->IsRegistered()
							&& Other->GetStaticMesh() == C->GetStaticMesh()) ++Copies;
			const FTransform Plan(FRotator(0., I == 1 ? -90. : 0., 0.), FVector(X[I], 219865., 1222.56));
			const bool Pose = C->GetComponentTransform().Equals(Plan, .001);
			const bool Bound = Root && N && N->Parent == Parent && N->Name == Name && N->Comp.Get() == C && N->bVis
				&& C->GetOwner() == Web && C->IsRegistered() && C->GetAttachParent() == (Root->Comp.IsValid() ? Root->Comp.Get() : Web->GetRootComponent())
				&& Web->ObjAt(Index).Shown() && Web->UsableAt(C).IsEmpty() && Live[I].Get() == C;
			const bool Query = C->GetCollisionEnabled() == Mode && C->BodyInstance.GetCollisionEnabled(false) == Mode
				&& C->GetCollisionResponseToChannels() == Mask && !Web->Colliders().ContainsByPredicate([&](const FS47Rect& R)
				{ return R.Id == Name || R.Id.StartsWith(Name + TEXT(":")); });
			const bool Draw = C->IsVisible() && !Web->IsHidden() && !C->bHiddenInGame;
			const bool Correct = Pose && Bound && Named == 1 && Copies == 1 && Query && Draw == bOn
				&& C->GetVisibleFlag() && bool(C->bHiddenInGame) != bOn && C->CastShadow && C->bReceivesDecals
				&& C->GetNumMaterials() == 1 && Mesh == GetPathNameSafe(C->GetStaticMesh()) && Slot == GetPathNameSafe(C->GetMaterial(0));
			UE_LOG(LogTemp, Display, TEXT("S47 Pack round=%d phase=%s id=%s uid=%u bound=%d nodes=%d copies=%d pose=%d drawn=%d hidden=%d queryOnly=%d collisionOK=%d ok=%d mesh=%s slot=%s"),
				Round, Phase, *Id, C->GetUniqueID(), int32(Bound), Named, Copies, int32(Pose), int32(Draw), int32(C->bHiddenInGame),
				int32(C->GetCollisionEnabled() == ECollisionEnabled::QueryOnly), int32(Query), int32(Correct),
				*GetPathNameSafe(C->GetStaticMesh()), *GetPathNameSafe(C->GetMaterial(0)));
			Good &= Correct;
		}
		return Good;
	}

	bool Cycle(AS47Web* Web, int32 Round)
	{
		if (Web->Area() != TEXT("saro") || !S47Fab1123B::On() || S47Fab1123B::PumpOn()) return false;
		Web->Enter(TEXT("diner"));
		S47Fab1123B::Reconcile(Web);
		bool Good = Measure(Web, Round, TEXT("on"), true);
		S47Fab1123B::DevBefore(true);
		S47Fab1123B::Reconcile(Web);
		Good &= Measure(Web, Round, TEXT("off"), false);
		S47Fab1123B::DevBefore(false);
		S47Fab1123B::Reconcile(Web);
		Good &= Measure(Web, Round, TEXT("restore"), true);
		Web->Enter(TEXT("saro"));
		for (const auto& Item : Live) if (!Item.IsValid() || Item->GetVisibleFlag()) Good = false;
		UE_LOG(LogTemp, Display, TEXT("S47 Pack round=%d cycle=%d area=%s"), Round, int32(Good), *Web->Area());
		return Good && Web->Area() == TEXT("saro");
	}

	bool Returned(int32 Round) const
	{
		int32 Left = 0;
		for (const auto& Item : Live) if (Item.IsValid()) ++Left;
		UE_LOG(LogTemp, Display, TEXT("S47 Pack round=%d stillLive=%d"), Round, Left);
		return Left == 0;
	}
};

// Real Web BeginPlay/EndPlay in the same game world, before HUD timers or a player session.
// Keep all five authored streams and their original level objects. Only projections may come and go.
static bool S47CheckWebReuse(UWorld* W)
{
	W->FlushLevelStreaming(EFlushLevelStreamingType::Full);
	if (!W->HasBegunPlay() || W->GetStreamingLevels().Num() != 5 || !S47CheckOwners(W, 0, 0)) return false;
	TMap<ULevelStreaming*, ULevel*> Levels;
	for (ULevelStreaming* S : W->GetStreamingLevels())
	{
		if (!IsValid(S) || !IsValid(S->GetLoadedLevel())) return false;
		Levels.Add(S, S->GetLoadedLevel());
	}
	const auto SameLevels = [&]()
	{
		for (const auto& Pair : Levels)
			if (!IsValid(Pair.Key) || !W->GetStreamingLevels().Contains(Pair.Key)
				|| Pair.Key->GetIsRequestingUnloadAndRemoval() || !IsValid(Pair.Value)
				|| Pair.Key->GetLoadedLevel() != Pair.Value) return false;
		return Levels.Num() == 5;
	};
	const auto FixtureLights = [&]()
	{
		int32 Count = 0;
		for (const auto& Pair : Levels)
			for (AActor* A : Pair.Value->Actors)
				if (IsValid(A))
					for (UActorComponent* C : A->GetComponents())
						if (IsValid(C) && C->IsA<URectLightComponent>() && C->IsRegistered()
							&& C->GetName().StartsWith(TEXT("PropLit"))) ++Count;
		UE_LOG(LogTemp, Display, TEXT("S47 Web reuse mounted lamps %d"), Count);
		return Count;
	};
	if (FixtureLights() != 0) return false;
	TSet<TWeakObjectPtr<AActor>> Original;
	for (AActor* A : W->PersistentLevel->Actors) if (IsValid(A)) Original.Add(A);
	const bool bArrival = FParse::Param(FCommandLine::Get(), TEXT("S47ArrivalDecalAudit"));
	const bool bShell=FParse::Param(FCommandLine::Get(),TEXT("S47ShellAudit"));
	const bool bExterior=FParse::Param(FCommandLine::Get(),TEXT("S47ExteriorAudit"));
	const bool bPack = FParse::Param(FCommandLine::Get(), TEXT("S47PackAudit"));
	// One optional lease probe per isolated world. Shell reuse calls BuildOutside directly.
	if (int32(bPack) + int32(bShell) + int32(bArrival) > 1
		|| (bExterior && !bShell)
		|| (bShell && FParse::Param(FCommandLine::Get(), TEXT("S47LivedOff")))
		|| (bPack && (FParse::Param(FCommandLine::Get(), TEXT("S47PropsOff"))
			|| FParse::Param(FCommandLine::Get(), TEXT("S47Fab1123Off")))))
	{
		UE_LOG(LogTemp, Error, TEXT("S47 incompatible Web probe flags"));
		return false;
	}
	FS47ShellReuse Shell, Exterior;
	if(bExterior&&!Exterior.Original(W,true,true))return false;
	if(bShell&&!Shell.Original(W,true))return false;
	FS47ArrivalReuse Arrival;
	ON_SCOPE_EXIT { if (Arrival.Changed.IsValid()) Arrival.UndoOverride(); };
	for (int32 Round = 1; Round <= 2; ++Round)
	{
		UE_LOG(LogTemp, Display, TEXT("S47 Web reuse round %d"), Round);
		AS47Web* Web = W->SpawnActor<AS47Web>();
		if (!IsValid(Web) || !Web->HasActorBegunPlay() || !Web->IsLoaded() || !Web->HasBakedTerrainRoads()
			|| !Web->HasBakedOutposts() || !S47CheckOwners(W, 1, 0) || !SameLevels()
			|| W->GetStreamingLevels().Num() != 8 || FixtureLights() != 18) return false;
		FS47PackingProbe Pack;
		const bool bToggled = !bPack || Pack.Cycle(Web, Round);
		const bool bClaimed = !bArrival || Arrival.Borrow(Web, Round);
		const bool bExteriorFree=!bExterior||(Exterior.Mesh.IsValid()&&Web->NodeOf(Exterior.Mesh.Get())==INDEX_NONE);
		const bool bShellOk=bExteriorFree&&(!bShell||Shell.Borrow(Web,Round));
		const bool bExteriorOk=!bExterior||(bShellOk&&Exterior.CheckExterior(Web,Round));
		if (!Web->Destroy()) return false;
		FS47WorldLayer::FlushRetired(W);
		W->FlushLevelStreaming(EFlushLevelStreamingType::Full);
		if (bPack && (!Pack.Returned(Round) || !bToggled)) return false;
		if(bExterior)
		{
			if(!bExteriorOk||!Exterior.Original(W,false,true))return false;
			UE_LOG(LogTemp,Display,TEXT("S47 exterior reuse returned round=%d actor=%u mesh=%u channel2=0 visible=1 slots=9"),Round,Exterior.Part->GetUniqueID(),Exterior.Mesh->GetUniqueID());
		}
		if(bShell)
		{
			if(!bShellOk||!Shell.Original(W,false))return false;
			UE_LOG(LogTemp,Display,TEXT("S47 shell reuse returned round=%d actor=%u mesh=%u channel2=0 visible=1 slots=8"),Round,Shell.Part->GetUniqueID(),Shell.Mesh->GetUniqueID());
		}
		if (bArrival)
		{
			if (!bClaimed || (Round == 2 && !Arrival.UndoOverride()) || !Arrival.Original()) return false;
			UE_LOG(LogTemp, Display, TEXT("S47 Web reuse arrival round %d: claimed 39/39 hidden 39/39 shared 37+2 restored %d override %d original 39/39"),
				Round, Round == 1 ? 39 : 38, Round == 2 ? 1 : 0);
		}
		bool Clean = true;
		for (const TWeakObjectPtr<AActor>& A : Original)
			if (!A.IsValid() || A->GetLevel() != W->PersistentLevel || !W->PersistentLevel->Actors.Contains(A.Get()))
			{
				UE_LOG(LogTemp, Error, TEXT("S47 Web reuse lost a persistent actor"));
				Clean = false;
			}
		for (AActor* A : W->PersistentLevel->Actors)
			if (IsValid(A) && !Original.Contains(A))
			{
				UE_LOG(LogTemp, Error, TEXT("S47 Web reuse orphan %s"), *A->GetPathName());
				Clean = false;
			}
		UE_LOG(LogTemp, Display, TEXT("S47 Web reuse returned %d levels"), W->GetStreamingLevels().Num());
		if (!Clean || !S47CheckOwners(W, 0, 0) || !SameLevels() || W->GetStreamingLevels().Num() != 5
			|| FixtureLights() != 0) return false;
	}
	return true;
}

bool S47TestBorrowedLayers(UWorld* World);

void AS47GameMode::StartPlay()
{
	const auto* Cmd = FCommandLine::Get();
	if ((FParse::Param(Cmd, TEXT("S47PackAudit")) && !FParse::Param(Cmd, TEXT("S47WebReuseTest")))
		|| ((FParse::Param(Cmd, TEXT("S47ShellAudit")) || FParse::Param(Cmd, TEXT("S47ExteriorAudit")))
			&& FParse::Param(Cmd, TEXT("S47LayerReuseTest"))))
	{
		UE_LOG(LogTemp, Error, TEXT("S47 requested audit on unsupported test route"));
		FPlatformMisc::RequestExitWithStatus(false, 1);
		return;
	}
	if (int32(FParse::Param(Cmd, TEXT("S47WebReuseTest"))) + int32(FParse::Param(Cmd, TEXT("S47LayerReuseTest")))
		+ int32(FParse::Param(Cmd, TEXT("S47OwnerAudit"))) > 1)
	{
		UE_LOG(LogTemp, Error, TEXT("S47 conflicting world reuse or owner tests"));
		FPlatformMisc::RequestExitWithStatus(false, 1);
		return;
	}
	if (!bLayerReuseTest)
	{
		Super::StartPlay();
		if (FParse::Param(FCommandLine::Get(), TEXT("S47OwnerAudit")) && !S47CheckOwners(GetWorld(), 1, 1))
		{
			UE_LOG(LogTemp, Error, TEXT("S47 world ownership mismatch"));
			FPlatformMisc::RequestExitWithStatus(false, 1);
		}
		return;
	}

	// Standalone editor game only. No Story, savegame or return to normal play.
	UWorld* W = GetWorld();
	FString Dir = FPaths::ProjectUserDir();
	FPaths::NormalizeDirectoryName(Dir);
	const bool bIsolated = FParse::Param(FCommandLine::Get(), TEXT("unattended"))
		&& Dir.StartsWith(TEXT("/tmp/s47-reuse-"), ESearchCase::CaseSensitive)
		&& FPaths::GetPath(Dir) == TEXT("/tmp") && W->GetNetMode() == NM_Standalone
		&& W->GetOutermost()->GetName() == TEXT("/Game/Signal47/Maps/CalicheCounty_Main")
		&& !W->HasBegunPlay() && !TActorIterator<AS47Web>(W) && !TActorIterator<AS47Story>(W);
	if (FParse::Param(FCommandLine::Get(), TEXT("S47WebReuseTest")))
	{
		if (bIsolated) Super::StartPlay();
		const bool bPassed = bIsolated && S47CheckWebReuse(W);
		if (bPassed) { UE_LOG(LogTemp, Display, TEXT("S47 Web reuse PASS 2x5")); }
		else UE_LOG(LogTemp, Error, TEXT("S47 Web reuse FAIL isolated=%d"), int32(bIsolated));
		FPlatformMisc::RequestExitWithStatus(false, bPassed ? 0 : 1);
		return;
	}
	const bool bOK = bIsolated && S47TestBorrowedLayers(W);
	if (bOK) { UE_LOG(LogTemp, Display, TEXT("S47 layer reuse PASS 5x2")); }
	else UE_LOG(LogTemp, Error, TEXT("S47 layer reuse FAIL isolated=%d"), int32(bIsolated));
	FPlatformMisc::RequestExitWithStatus(false, bOK ? 0 : 1);
}
#endif

AS47GameMode::AS47GameMode()
{
	HUDClass = AS47HUD::StaticClass();
	DefaultPawnClass = AS47Walker::StaticClass();
}

namespace
{
	// Establish the gameplay frame once, before Web, the pawn or station systems
	// exist. Keep the authored package transforms and all station-local checks.
	bool PrepareCountyWorld(UWorld* World)
	{
		if (!World->IsGameWorld() || World->HasBegunPlay() || !World->PersistentLevel) return false;
		ULevel* Station = S47CountyMap::FindLayer(World, S47CountyMap::Saro);
		ULevel* Radio = S47CountyMap::FindLayer(World, S47CountyMap::Radio);
		if (!Station || !S47CountyMap::FindLayer(World, S47CountyMap::Art)
			|| !S47CountyMap::FindLayer(World, S47CountyMap::Fuel)
			|| !Radio) return false;

		ATargetPoint* Pivot = nullptr;
		TArray<AActor*> Preview;
		for (AActor* Actor : World->PersistentLevel->Actors)
		{
			if (!IsValid(Actor)) continue;
			if (Actor->ActorHasTag(TEXT("Caliche6B.Plot_saro")))
			{
				if (Pivot || !Actor->IsA<ATargetPoint>()) return false;
				Pivot = CastChecked<ATargetPoint>(Actor);
			}
			// The gameplay clock and FS47Sky own these roles at runtime.
			if (Actor->ActorHasTag(TEXT("S47Pilot.Pilot.Sun")) || Actor->ActorHasTag(TEXT("S47Pilot.Pilot.Sky"))
				|| Actor->ActorHasTag(TEXT("S47Pilot.Pilot.Sky.Light"))) Preview.Add(Actor);
		}
		if (!Pivot || !Pivot->GetRootComponent() || !Pivot->GetActorTransform().IsValid()
			|| !Pivot->GetActorQuat().Equals(FQuat::Identity, .0001)
			|| !Pivot->GetActorScale3D().Equals(FVector::OneVector, .0001)) return false;
		const FVector Offset = Pivot->GetActorLocation();
		// World origin is integral centimetres. Never round an unsupported authoring edit silently.
		const FVector Absolute = FVector(World->OriginLocation) + Offset;
		if (Absolute.GetAbsMax() > double(MAX_int32) || !Absolute.Equals(Absolute.GridSnap(1.), .00001)) return false;
		const FIntVector Origin(Absolute.GridSnap(1.));
		if (!World->SetNewWorldOrigin(Origin) || !Pivot->GetActorLocation().IsNearlyZero(.00001)) return false;
#if PLATFORM_LINUX
		// AP4 GB18: cooked Vulkan loses the original Nanite shell and rooms while
		// their lights and collision remain. Use their own fallback LODs, never
		// change the asset, the reference town or a replacement mesh in the editor.
		int32 RadioFallbacks = 0;
		for (AActor* Actor : Radio->Actors)
		{
			if (!IsValid(Actor)) continue;
			auto* Component = Cast<UStaticMeshComponent>(Actor->GetRootComponent());
			UStaticMesh* Mesh = Component ? Component->GetStaticMesh() : nullptr;
			if (!IsValid(Mesh) || !Mesh->HasValidNaniteData()) continue;
			const FString Name = Mesh->GetName();
			if (!Name.StartsWith(TEXT("SM_TR_Radio_")) ||
				!Actor->ActorHasTag(FName(*(TEXT("S47TownPart.radio.") + Name))) ||
				Mesh->GetOutermost()->GetName() != TEXT("/Game/TownRemodel/Radio/") + Name) continue;
			Component->SetForceDisableNanite(true);
			++RadioFallbacks;
		}
		UE_LOG(LogTemp, Display, TEXT("S47 County AM1420: %d local fallback meshes"), RadioFallbacks);
#endif
		// Only the survey height lookup needs the pre-rebase coordinates. Keep
		// material projection in the same world space as the active Landscape.
		const FName GroundOrigin(TEXT("CountySurveyOriginCm"));
		int32 GroundMeshes = 0;
		for (ULevel* Level : World->GetLevels())
		{
			if (!IsValid(Level)) continue;
			for (AActor* Actor : Level->Actors)
			{
				if (!IsValid(Actor)) continue;
				for (UActorComponent* Part : Actor->GetComponents())
				{
					auto* Mesh = Cast<UStaticMeshComponent>(Part);
					if (!Mesh || !Mesh->ComponentHasTag(TEXT("S47.County.GroundBlend"))) continue;
					const int32 Slot = Mesh->GetCustomPrimitiveDataIndexForVectorParameter(GroundOrigin);
					if (Slot == INDEX_NONE)
					{
						UE_LOG(LogTemp, Warning, TEXT("S47 GroundBlend missing origin parameter on %s"), *Mesh->GetPathName());
						continue;
					}
					Mesh->SetCustomPrimitiveDataVector3(Slot, FVector(Origin));
					++GroundMeshes;
				}
			}
		}
		UE_LOG(LogTemp, Display, TEXT("S47 GroundBlend rebased %d components"), GroundMeshes);
		for (AActor* Actor : Preview)
		{
			Actor->SetActorHiddenInGame(true);
			if (USceneComponent* Root = Actor->GetRootComponent()) Root->SetVisibility(false, true);
		}
		UE_LOG(LogTemp, Display, TEXT("S47 County: gameplay origin %s, preview lights/sky hidden %d"), *Origin.ToString(), Preview.Num());
		return true;
	}
}

void AS47GameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
#if WITH_EDITOR
	if (!GIsEditor && !IsRunningCommandlet() && GetWorld()->WorldType == EWorldType::Game
		&& (FParse::Param(FCommandLine::Get(), TEXT("S47LayerReuseTest"))
			|| FParse::Param(FCommandLine::Get(), TEXT("S47WebReuseTest"))))
	{
		bLayerReuseTest = true;
		return;
	}
#endif
	if (S47CountyMap::IsCountyE(GetWorld()) && !PrepareCountyWorld(GetWorld()))
	{
		ErrorMessage = TEXT("Caliche County could not load the SARO frame or its required map layers.");
		UE_LOG(LogTemp, Error, TEXT("S47 County: %s"), *ErrorMessage);
		DefaultPawnClass = nullptr;
		if (!FApp::IsUnattended() && !IsRunningCommandlet())
			FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(ErrorMessage));
#if WITH_EDITOR
		if (GIsEditor)
		{
			if (GEditor && GetWorld()->WorldType == EWorldType::PIE) GEditor->RequestEndPlayMap();
			return;
		}
#endif
		FPlatformMisc::RequestExitWithStatus(false, 1);
		return;
	}
	S47Startup::Begin(GetWorld());
	// The station is built before the player is spawned, so there is a floor to stand on.
	GetWorld()->SpawnActor<AS47Web>();
	GetWorld()->SpawnActor<AS47Story>();
}
