#include "S47MidnightCloserLook.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47Keys.h"
#include "S47Walker.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarCalicheCloserLook(TEXT("s47.caliche.CloserLook"),1,
		TEXT("Night Shift: hold right mouse (LT) for the closer look; through it the roadside eyes count from 60 m (1). 0: d316, no zoom in Night Shift."));
	TAutoConsoleVariable<int32> CVarCalicheLiveCounter(TEXT("s47.caliche.LiveCounter"),1,
		TEXT("Night Shift: 1 keeps non-freezing subtle counter focus zoom responsive while standing at the till; 0 as before."));
	bool bHintTaken=false;
	// Set when Step narrowed the eye; Reset only restores what this code changed.
	bool bTouched=false;
}

#if !UE_BUILD_SHIPPING
bool S47MidnightCloserLook::bHeldForTest=false;
#endif

bool S47MidnightCloserLook::On() { return CVarCalicheCloserLook.GetValueOnGameThread()!=0; }

bool S47MidnightCloserLook::Allowed(bool bOn,bool bActive,bool bLiveStage,bool bModal,bool bArmed,bool bExamining,bool bUnable)
{
	return bOn && bActive && bLiveStage && !bModal && !bArmed && !bExamining && !bUnable;
}

double S47MidnightCloserLook::NextK(double K,bool bHeld,double Dt)
{
	K+=((bHeld ? 1. : 0.)-K)*FMath::Min(1.,FMath::Max(0.,Dt)*Ease);
	return K<.002 ? 0. : K;
}

double S47MidnightCloserLook::WatcherReach(double ZoomK,bool bOn)
{
	return bOn && ZoomK>=ReadK ? LensEyeReach : EyeReach;
}

void S47MidnightCloserLook::Step(US47Main* Main,double Dt,bool bAllowed)
{
	if(!Main || !Main->Player) return;
	AS47Walker* P=Main->Player.Get();
	bool bHeld=false;
#if !UE_BUILD_SHIPPING
	bHeld=bHeldForTest;
#endif
	if(const APlayerController* PC=Cast<APlayerController>(P->GetController())) bHeld|=P->IsActive() && S47Keys::Down(PC,TEXT("zoom"));
	const double Was=Main->ZoomK;
	const double RateScale=CVarCalicheLiveCounter.GetValueOnGameThread()!=0 ? 1.15 : 1.0;
	Main->ZoomK=NextK(Was,bHeld && bAllowed,Dt*RateScale);
	// Touch the eye only while the lens moves, as LookStep does, so a shift without the key keeps the settings' field.
	if(Main->ZoomK<=0. && Was<=0.) return;
	P->Fov=float((Main->Flow ? Main->Flow->BaseFov : 70.f)*(1.-Narrow*Main->ZoomK));
	P->LookFine=1.-FineAim*Main->ZoomK;
	bTouched=Main->ZoomK>0.;
	if(Was<ReadK && Main->ZoomK>=ReadK)
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight: closer look in, field %.1f"),P->Fov);
}

void S47MidnightCloserLook::Reset(US47Main* Main)
{
	if(!bTouched) return;
	bTouched=false;
	if(!Main || !Main->Player) return;
	Main->ZoomK=0.;
	Main->Player->Fov=Main->Flow ? Main->Flow->BaseFov : 70.f;
	Main->Player->LookFine=1.;
}

bool S47MidnightCloserLook::TakeHint()
{
	if(bHintTaken) return false;
	bHintTaken=true;
	return true;
}

void S47MidnightCloserLook::SelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	Check(Allowed(true,true,true,false,false,false,false),TEXT("closer look: allowed on foot in the shift"));
	Check(!Allowed(false,true,true,false,false,false,false),TEXT("closer look: switch off keeps d316 (no zoom)"));
	Check(!Allowed(true,true,true,true,false,false,false),TEXT("closer look: not with a paper or panel open"));
	Check(!Allowed(true,true,true,false,true,false,false),TEXT("closer look: not with the pistol up (right mouse stays free for it)"));
	Check(!Allowed(true,true,true,false,false,true,false),TEXT("closer look: not while the card is held up"));
	Check(!Allowed(true,true,false,false,false,false,false) && !Allowed(true,false,true,false,false,false,false)
		&& !Allowed(true,true,true,false,false,false,true),TEXT("closer look: not off shift, inactive or down"));
	double K=0.;
	for(int32 I=0;I<30;++I) K=NextK(K,true,1./60.);
	Check(K>ReadK && K<1.,TEXT("closer look: half a second held passes the reading point"));
	for(int32 I=0;I<120;++I) K=NextK(K,false,1./60.);
	Check(K==0.,TEXT("closer look: released, the lens returns to exactly zero"));
	Check(NextK(.5,true,0.)==.5 && NextK(.5,true,-1.)==.5,TEXT("closer look: no step without time"));
	Check(WatcherReach(0.,true)==EyeReach && WatcherReach(1.,false)==EyeReach,TEXT("closer look: eyes counted within d316's 30 m without the lens or the switch"));
	Check(WatcherReach(ReadK,true)==LensEyeReach && LensEyeReach>3300.,
		TEXT("closer look: through the lens the eyes count from 60 m, past the 33 m from the till to the road"));
	Check(70.*(1.-Narrow)<35.,TEXT("closer look: the field halves (a 4.8 cm tag stamp reads at the till)"));
}
