#include "S47MidnightStoreLook.h"

#include "S47Audio.h"
#include "S47CalicheFx.h"
#include "S47Main.h"
#include "S47MidnightBackrooms.h"
#include "S47MidnightStation.h"
#include "S47Three.h"

namespace
{
	const FVector Till(7981.11,6.55,2070.31);
	const FVector Bag(7980.70,6.49,2069.88);
	const FVector Tube(7980.93,8.42,2070.16);
	const TCHAR* HumKey=TEXT("midnight:till-ballast");
	// CALICHE-SOUNDS-20261208 (s47.caliche.Sounds): the west-wall cooler's compressor, on top of the cabinet, on the shop's power
	const FVector CoolerTop(7973.75,7.65,2069.70);
	const TCHAR* CoolerKey=TEXT("midnight:cooler-hum");

	void Ballast(US47Main* M)
	{
		if (!M->Audio) return;
		const FString Sound=M->Audio->Recorded(TEXT("hum"));
		if (!Sound.IsEmpty()) M->Audio->LoopSfx(HumKey,Sound,FS47Sound{.Gain=.095f,.At=Tube,.Lp=1150.f});
		const FString Cooler=FS47MidnightStation::SoundsOn() ? M->Audio->Recorded(TEXT("coolerhum")) : FString();
		if (!Cooler.IsEmpty()) M->Audio->LoopSfx(CoolerKey,Cooler,FS47Sound{.Gain=.11f,.At=CoolerTop});
	}
}

void FS47MidnightStoreLook::Start(US47Main* M,FS47MidnightBackrooms* InRooms)
{
	Rooms=InRooms;
	if (!M->Web) return;
	Ballast(M);
}

void FS47MidnightStoreLook::SetPower(US47Main* M,bool bPowered)
{
	if (Rooms) Rooms->SetEmergency(bPowered); // (BACKROOMS-3A E2: the lamps are the back rooms' now)
	if (!bPowered) FS47CalicheFx::TriggerPowerArc(M, S47Three::ToUE(7982.26, 7.40, 2080.20));
	if (!M->Audio) return;
	M->Audio->Stop(HumKey,.08f);
	M->Audio->Stop(CoolerKey,.6f); // (the compressor runs down; Ballast starts it again with the power)
	if (bPowered)
	{
		M->Audio->Sfx(M->Audio->Recorded(TEXT("contactor"),TEXT("switch")),FS47Sound{.Gain=.34f,.At=Tube});
		Ballast(M);
	}
}

void FS47MidnightStoreLook::BagSound(US47Main* M) const
{
	if (M->Audio) M->Audio->Sfx(TEXT("paper0"),FS47Sound{.Gain=.33f,.Rate=1.12f,.At=Bag,.When=.12f});
}

void FS47MidnightStoreLook::SaleSound(US47Main* M) const
{
	if (!M->Audio) return;
	M->Audio->Sfx(M->Audio->Or(TEXT("small_switch"),TEXT("click")),FS47Sound{.Gain=.58f,.Rate=.82f,.At=Till});
	M->Audio->Sfx(TEXT("paper1"),FS47Sound{.Gain=.40f,.Rate=1.08f,.At=Till,.When=.15f});
	// CALICHE-SOUNDS-20261208 (s47.caliche.Sounds): the register's keys, its drawer bell and the drawer running out
	const FString Bell=FS47MidnightStation::SoundsOn() ? M->Audio->Recorded(TEXT("tillbell")) : FString();
	if (!Bell.IsEmpty()) { M->Audio->Sfx(Bell,FS47Sound{.Gain=.5f,.At=Till}); UE_LOG(LogTemp,Display,TEXT("S47 Midnight: till drawer bell")); }
}

bool FS47MidnightStoreLook::PowerMatches(bool bPowered) const
{
	return Rooms && Rooms->EmergencyMatches(bPowered);
}

void FS47MidnightStoreLook::Stop(US47Main* M)
{
	if (IsValid(M) && M->Audio) { M->Audio->Stop(HumKey,.05f); M->Audio->Stop(CoolerKey,.05f); }
	Rooms=nullptr;
}
