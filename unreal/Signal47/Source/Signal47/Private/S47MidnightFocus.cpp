#include "S47MidnightFocus.h"
#include "Components/PostProcessComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "S47Web.h"

namespace
{
	constexpr int32 FocusStencil=247; // The web world's unfogged meshes use 1 and 2.
	TAutoConsoleVariable<int32> CVarCalicheNpcOutline(TEXT("s47.caliche.NpcOutline"), 0,
		TEXT("Caliche AAA: 0 suppresses the hard white focus outline on customer skeletal/poseable meshes in normal play (kept only under -S47MidnightFocusTest); 1 restores it."));
	bool AllowOutline(const UPrimitiveComponent* Target)
	{
		if (!Target) return false;
		if (Cast<USkinnedMeshComponent>(Target))
			return CVarCalicheNpcOutline.GetValueOnGameThread() != 0 || FParse::Param(FCommandLine::Get(), TEXT("S47MidnightFocusTest"));
		return true;
	}
}

void FS47MidnightFocus::Start(AS47Web* World)
{
	if (!World) return;
	auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Signal47/FX/M_CalicheTillFocus.M_CalicheTillFocus"));
	if (!Material) return;
	auto* Pass=NewObject<UPostProcessComponent>(World);
	World->AddInstanceComponent(Pass);
	Pass->SetupAttachment(World->GetRootComponent());
	Pass->bUnbound=true;
	Pass->bEnabled=false;
	Pass->Priority=105.f;
	Pass->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f,Material));
	Pass->RegisterComponent();
	EdgePass=Pass;
}

void FS47MidnightFocus::Set(UPrimitiveComponent* Next)
{
	if (!EdgePass.IsValid()) return;
	if (!IsValid(Next) || !Next->IsRegistered() || !Next->IsVisible() || Next->bHiddenInGame) Next=nullptr;
	const bool bShowEdge=AllowOutline(Next);
	if (Selected.Get()==Next && EdgePass->bEnabled==bShowEdge) return;
	if (auto* Old=Selected.Get())
	{
		Old->SetCustomDepthStencilValue(PreviousValue);
		Old->SetCustomDepthStencilWriteMask(PreviousMask);
		Old->SetRenderCustomDepth(bPreviousDepth);
	}
	Selected=Next;
	if (Next && bShowEdge)
	{
		PreviousValue=Next->CustomDepthStencilValue;
		PreviousMask=Next->CustomDepthStencilWriteMask;
		bPreviousDepth=Next->bRenderCustomDepth;
		Next->SetCustomDepthStencilValue(FocusStencil);
		Next->SetCustomDepthStencilWriteMask(ERendererStencilMask::ERSM_Default);
		Next->SetRenderCustomDepth(true);
	}
	else if (Next)
	{
		PreviousValue=Next->CustomDepthStencilValue;
		PreviousMask=Next->CustomDepthStencilWriteMask;
		bPreviousDepth=Next->bRenderCustomDepth;
	}
	EdgePass->bEnabled=bShowEdge;
}

bool FS47MidnightFocus::IsActiveFor(const UPrimitiveComponent* Target) const
{
	if (!EdgePass.IsValid()) return false;
	if (!Target) return !Selected.IsValid() && !EdgePass->bEnabled;
	if (!AllowOutline(Target)) return Selected.Get()==Target;
	return Selected.Get()==Target && EdgePass->bEnabled && Target->bRenderCustomDepth
		&& Target->CustomDepthStencilValue==FocusStencil;
}

void FS47MidnightFocus::Stop()
{
	Set(nullptr);
	if (EdgePass.IsValid()) EdgePass->DestroyComponent();
	EdgePass.Reset();
}
