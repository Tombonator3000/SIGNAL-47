// LIGHTS-ONE-20261203: one light act a night (S47LightAct.h).
#include "S47LightAct.h"
#include "S47LoudSlots.h"
#include "S47Hive.h"
#include "S47HiveAuthor.h"
#include "S47HiveCore.h"
#include "HAL/IConsoleManager.h"

namespace S47LightActLocal
{
	TAutoConsoleVariable<int32> CvLightsNoOverlap(TEXT("s47.lights.NoOverlap"), 1, TEXT("LIGHTS-ONE-20261203 (TOTAL-PAKKE.md 5, cuts 10-14): 1 one light act a night of the family that overlapped: flyover or response_lights over SARO (one act, two forms), farm_lights or town_lights (one act, lights over a place), the sky formations after week one (only on the Hive's formation nights, with its mark), and the light at SARO's windows (once a game); the Hive's plan picks which, the rest yield. The Story's LineLights and StarHole do not come. 0: as before."));
	int32 LaNight = 0;
	FString LaId;
	int32 LaDropNight = 0;
	int32 LaForce = -1;
}

bool S47LightAct::NoOverlap() { return S47LightActLocal::LaForce >= 0 ? S47LightActLocal::LaForce > 0 : S47LightActLocal::CvLightsNoOverlap.GetValueOnGameThread() > 0; }
void S47LightAct::SetForTest(int32 On) { S47LightActLocal::LaForce = On < 0 ? -1 : On > 0 ? 1 : 0; }

S47LightAct::EForm S47LightAct::FormOf(const FString& Id)
{
	if (Id == TEXT("flyover") || Id == TEXT("response_lights")) return EForm::OverSaro;
	if (Id == TEXT("farm_lights") || Id == TEXT("town_lights")) return EForm::OverPlace;
	if (Id == TEXT("sky_formation")) return EForm::Formation;
	if (Id == TEXT("saro_windows")) return EForm::Windows;
	return EForm::None;
}
bool S47LightAct::IsLight(const FString& Id) { return FormOf(Id) != EForm::None; }
const TCHAR* S47LightAct::FormName(EForm F)
{
	switch (F)
	{
	case EForm::OverSaro: return TEXT("lights over SARO");
	case EForm::OverPlace: return TEXT("lights over a place");
	case EForm::Formation: return TEXT("a formation");
	case EForm::Windows: return TEXT("light at SARO's windows");
	default: return TEXT("none");
	}
}

bool S47LightAct::MayWith(bool bOn, const FString& Id, int32 Night, int32 ClaimNight, const FString& ClaimId, const FString& Pick)
{
	if (!bOn || !IsLight(Id)) return true;
	if (ClaimNight == Night && !ClaimId.IsEmpty()) return ClaimId == Id;
	return Pick.IsEmpty() || Pick == Id;
}
FString S47LightAct::PickOf(const TArray<FString>& PlanOrder)
{
	for (const FString& Id : PlanOrder) if (IsLight(Id)) return Id;
	return FString();
}
bool S47LightAct::FormationWith(bool bOn, int32 Night, bool bHiveMarkNight) { return !bOn || Night <= BackgroundNights || bHiveMarkNight; }
bool S47LightAct::WindowsWith(bool bOn, bool bHadBefore) { return !bOn || !bHadBefore; }
bool S47LightAct::PickHolds(double NightHour, bool bDropped) { return !bDropped && (NightHour < 0 || NightHour < PickCutoff); }

FString S47LightAct::HivePick(int32 Night)
{
	if (Night <= 0 || !S47Hive::On()) return FString();
	const S47HiveCore::FMind* Mind = S47Hive::LiveMind();
	if (!Mind) return FString();
	const TArray<S47HiveCore::FAct>& Acts = S47Hive::Catalog();
	TArray<FString> Order;
	// the lure's hook first: the act the author chose to draw the operator to
	const S47HiveAuthor::FBook& Book = S47HiveAuthor::Live();
	if (Book.HookNight == Night && Acts.IsValidIndex(Book.HookAct) && Acts[Book.HookAct].Id) Order.Add(Acts[Book.HookAct].Id);
	if (Mind->Plan.Night == Night)
		for (int32 I = 0; I < Mind->Plan.Count && I < S47HiveCore::MaxPlan; ++I)
			if (Acts.IsValidIndex(Mind->Plan.Act[I]) && Acts[Mind->Plan.Act[I]].Id) Order.Add(Acts[Mind->Plan.Act[I]].Id);
	return PickOf(Order);
}
// LOUD-SLOTS-20261203 (s47.hive.LoudSlots): the light act is loud, but for week one's background formations; the window flood asks as
// S47UfoClose's own (ESys::Flood). Asked here (nothing spent), counted when it comes (Note).
static bool S47LightLoud(const FString& Id, int32 Night)
{
	if (!S47LightAct::IsLight(Id) || Id == TEXT("saro_windows")) return false;
	return !(S47LightAct::FormOf(Id) == S47LightAct::EForm::Formation && Night <= S47LightAct::BackgroundNights);
}
bool S47LightAct::May(const FString& Id, int32 Night, double NightHour)
{
	if (S47LightLoud(Id, Night) && !S47LoudSlots::May(S47LoudSlots::ESys::Light, Night, NightHour, false, Id)) return false;
	if (!NoOverlap() || !IsLight(Id)) return true;
	const FString Pick = PickHolds(NightHour, PickDropped(Night)) ? HivePick(Night) : FString();
	return MayWith(true, Id, Night, S47LightActLocal::LaNight, S47LightActLocal::LaId, Pick);
}
void S47LightAct::DropPick(int32 Night, const FString& Pick)
{
	if (Night <= 0 || S47LightActLocal::LaDropNight == Night) return;
	S47LightActLocal::LaDropNight = Night;
	S47LoudSlots::Release(S47LoudSlots::ESys::Light, Night); // LOUD-SLOTS-20261203: its hold on the night's loud slot goes with it
	UE_LOG(LogTemp, Display, TEXT("S47: lights: the Hive's pick %s cannot come on night %d; the night's light act is free"), *Pick, Night);
}
bool S47LightAct::PickDropped(int32 Night) { return Night > 0 && S47LightActLocal::LaDropNight == Night; }
void S47LightAct::Note(const FString& Id, int32 Night)
{
	if (!IsLight(Id) || Night <= 0) return;
	if (S47LightActLocal::LaNight == Night && !S47LightActLocal::LaId.IsEmpty()) return; // the first of the night holds it
	if (S47LightLoud(Id, Night)) S47LoudSlots::Took(S47LoudSlots::ESys::Light, Night, false, Id); // LOUD-SLOTS-20261203: it came, it counts
	S47LightActLocal::LaNight = Night; S47LightActLocal::LaId = Id;
	UE_LOG(LogTemp, Display, TEXT("S47: lights: night %d's light act is %s (%s)"), Night, *Id, FormName(FormOf(Id)));
}
int32 S47LightAct::ClaimedNight() { return S47LightActLocal::LaNight; }
FString S47LightAct::ClaimedId() { return S47LightActLocal::LaId; }
void S47LightAct::Load(const S47J::FObj& Saved)
{
	S47LightActLocal::LaNight = 0; S47LightActLocal::LaId.Empty(); S47LightActLocal::LaDropNight = 0;
	if (!Saved.IsValid()) return;
	S47LightActLocal::LaDropNight = FMath::Clamp(S47J::Int(Saved, TEXT("dropped"), 0), 0, 10000);
	const FString Id = S47J::Str(Saved, TEXT("id"));
	const int32 Night = S47J::Int(Saved, TEXT("night"), 0);
	if (!IsLight(Id) || Night <= 0 || Night > 10000) return;
	S47LightActLocal::LaNight = Night; S47LightActLocal::LaId = Id;
}
S47J::FObj S47LightAct::Save()
{
	const bool bClaim = S47LightActLocal::LaNight > 0 && !S47LightActLocal::LaId.IsEmpty();
	if (!bClaim && S47LightActLocal::LaDropNight <= 0) return nullptr;
	S47J::FObj O = S47J::New();
	if (bClaim) { S47J::Set(O, TEXT("night"), S47LightActLocal::LaNight); S47J::Set(O, TEXT("id"), S47LightActLocal::LaId); }
	if (S47LightActLocal::LaDropNight > 0) S47J::Set(O, TEXT("dropped"), S47LightActLocal::LaDropNight);
	return O;
}

bool S47LightAct::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s lights: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };
	const TArray<FString> Family = { TEXT("flyover"), TEXT("response_lights"), TEXT("farm_lights"), TEXT("town_lights"), TEXT("sky_formation"), TEXT("saro_windows") };
	// one light act a night: whichever came first holds the night, the rest of the family yield (another night is free again)
	{
		bool bOne = true;
		for (int32 Night = 1; Night <= 31; ++Night)
			for (const FString& First : Family)
			{
				int32 Came = 0;
				int32 ClaimN = Night - 1; FString ClaimI = TEXT("flyover"); // last night's act holds nothing tonight
				TArray<FString> Asked = { First };
				for (const FString& Id : Family) if (Id != First) Asked.Add(Id);
				for (const FString& Ask : Asked)
					if (MayWith(true, Ask, Night, ClaimN, ClaimI, FString())) { ++Came; if (ClaimN != Night) { ClaimN = Night; ClaimI = Ask; } }
				bOne &= Came == 1 && ClaimI == First && MayWith(true, First, Night, ClaimN, ClaimI, FString()) && MayWith(true, TEXT("town_lights"), Night + 1, ClaimN, ClaimI, FString());
			}
		bOne &= !MayWith(true, TEXT("response_lights"), 9, 9, TEXT("flyover"), FString()) && !MayWith(true, TEXT("flyover"), 9, 9, TEXT("response_lights"), FString());
		bOne &= !MayWith(true, TEXT("town_lights"), 9, 9, TEXT("farm_lights"), FString()) && !MayWith(true, TEXT("farm_lights"), 9, 9, TEXT("town_lights"), FString());
		bOne &= MayWith(true, TEXT("landing"), 9, 9, TEXT("flyover"), TEXT("town_lights")) && MayWith(true, TEXT("car_dies"), 9, 9, TEXT("farm_lights"), FString());
		Check(bOne, TEXT("one light act a night: flyover or response_lights, farm or town lights, a formation, the windows; the first holds the night, other events untouched"));
	}
	// the Hive picks which
	{
		const FString Pick = PickOf({ TEXT("dogs_hush"), TEXT("town_lights"), TEXT("flyover"), TEXT("landing") });
		bool bHive = Pick == TEXT("town_lights") && PickOf({ TEXT("dogs_hush"), TEXT("landing") }).IsEmpty();
		bHive &= MayWith(true, TEXT("town_lights"), 12, 0, FString(), Pick) && !MayWith(true, TEXT("flyover"), 12, 0, FString(), Pick) && !MayWith(true, TEXT("sky_formation"), 12, 0, FString(), Pick)
			&& !MayWith(true, TEXT("farm_lights"), 12, 0, FString(), Pick) && MayWith(true, TEXT("cattle_ring"), 12, 0, FString(), Pick);
		bHive &= PickHolds(-1., false) && PickHolds(22., false) && PickHolds(26.4, false) && !PickHolds(26.5, false) && !PickHolds(28., false) && !PickHolds(23., true);
		Check(bHive, TEXT("the Hive's plan picks the night's light act (the first in its order), the others yield to it until 02:30 or until it is refused for the night"));
	}
	// formations: week one's background, then only the Hive's formation nights; the windows once a game
	{
		bool bForm = true;
		for (int32 Night = 1; Night <= 7; ++Night) bForm &= FormationWith(true, Night, false);
		for (int32 Night = 8; Night <= 40; ++Night) bForm &= !FormationWith(true, Night, false) && FormationWith(true, Night, true) && FormationWith(false, Night, false);
		bForm &= !WindowsWith(true, true) && WindowsWith(true, false) && WindowsWith(false, true);
		Check(bForm, TEXT("the scheduled formations are week one's background, then only on the Hive's formation nights; the windows' light once a game"));
	}
	// the switch off: as before
	{
		bool bOff = true;
		for (const FString& A : Family) for (const FString& B : Family) bOff &= MayWith(false, A, 9, 9, B, TEXT("flyover"));
		Check(bOff, TEXT("s47.lights.NoOverlap 0: every light on its own, as before"));
	}
	// the save keeps the night's act through a Continue, and nonsense is dropped
	{
		const int32 WasNight = S47LightActLocal::LaNight; const FString WasId = S47LightActLocal::LaId; const int32 WasDrop = S47LightActLocal::LaDropNight;
		S47LightActLocal::LaNight = 14; S47LightActLocal::LaId = TEXT("response_lights");
		const S47J::FObj O = Save();
		Load(nullptr);
		bool bSave = ClaimedNight() == 0 && ClaimedId().IsEmpty() && O.IsValid();
		Load(O);
		bSave &= ClaimedNight() == 14 && ClaimedId() == TEXT("response_lights");
		Note(TEXT("flyover"), 14);
		bSave &= ClaimedId() == TEXT("response_lights");
		S47J::FObj Bad = S47J::New(); S47J::Set(Bad, TEXT("night"), 3); S47J::Set(Bad, TEXT("id"), TEXT("landing"));
		Load(Bad);
		bSave &= ClaimedNight() == 0 && !Save().IsValid();
		DropPick(15, TEXT("flyover"));
		bSave &= PickDropped(15) && !PickDropped(14);
		const S47J::FObj Dropped = Save();
		Load(nullptr);
		bSave &= !PickDropped(15);
		Load(Dropped);
		bSave &= PickDropped(15) && ClaimedNight() == 0;
		S47LightActLocal::LaNight = WasNight; S47LightActLocal::LaId = WasId; S47LightActLocal::LaDropNight = WasDrop;
		Check(bSave, TEXT("the night's light act survives a Continue; the first of the night is kept"));
	}
	return bOk;
}
