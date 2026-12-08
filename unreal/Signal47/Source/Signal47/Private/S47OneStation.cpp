#include "S47OneStation.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "S47BroadcastErrand.h"
#include "S47CalicheLift.h"
#include "S47DevWaves.h"
#include "S47Main.h"
#include "S47MidnightLink.h"
#include "S47MidnightStation.h"
#include "S47Props.h"
#include "S47StationInsects.h"
#include "S47Web.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47OneStation, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47OneStationLocal
{
	TAutoConsoleVariable<int32> CvOne(TEXT("s47.look.OneStation"), 1,
		TEXT("ONE-STATION-20261208 (Tom 8 Dec): 1 Caliche Motor Service is one station in every mode (its models, lamps, fixtures and rooms the same; only the gameplay differs), times .Gate .Fixtures .Rear .Shelf .Insects; 0 every mode exactly as before (S47OneStation.h)."));
	TAutoConsoleVariable<int32> CvGate(TEXT("s47.look.OneStation.Gate"), 1,
		TEXT("ONE-STATION: 1 the station's look layer (modelled parts, look, dressing, surfaces, exterior, shelves, window, grime) wherever the station stands, Dead Air included; 0 Freeform and the Night Shift only, as before. Live."));
	TAutoConsoleVariable<int32> CvFixtures(TEXT("s47.look.OneStation.Fixtures"), 1,
		TEXT("ONE-STATION: 1 the Night Shift's fixed things (checkout kit, breaker box, locker bank, air intake, yard bin, oil stain, goods as units with labels) as static dressing in every other mode; 0 the Night Shift only, as before. Live."));
	TAutoConsoleVariable<int32> CvRear(TEXT("s47.look.OneStation.Rear"), 1,
		TEXT("ONE-STATION: 1 the FAB drum, cartons, cone and two drums that stood behind the old west wall moved out of the back hall and parts room to the rear yard; 0 where they stood, as before. Read when the town's FAB pieces are built."));
	TAutoConsoleVariable<int32> CvShelf(TEXT("s47.look.OneStation.Shelf"), 1,
		TEXT("ONE-STATION: 1 the SARO FIELD SUPPLIES rack 1.59 m east along the shop's north wall, off the workshop doorway (its Freeform use the same), and the same rack as static dressing in the other modes; 0 in front of the doorway in Freeform only, as before. Freeform reads it when its parts are built."));
	TAutoConsoleVariable<int32> CvInsects(TEXT("s47.look.OneStation.Insects"), 1,
		TEXT("ONE-STATION: 1 the moths under the canopy in every mode; 0 Freeform's play only, as before. Live."));
	TAutoConsoleVariable<int32> CvRegular(TEXT("s47.look.GasModels.RegularPump"), 1,
		TEXT("ONE-STATION (Tom's choice, not decided): 1 the modelled REGULAR pump (pump_island.json) in every mode; 0 Tom's Tripo pump in every mode. Read only with s47.look.OneStation 1 (0: Freeform the Tripo pump, the other modes the modelled one, as before); Freeform reads it when its parts are built, the other modes when the back rooms open."));

	IConsoleVariable* Switch(S47OneStation::EPart P)
	{
		switch (P)
		{
		case S47OneStation::EPart::Gate: return CvGate.AsVariable();
		case S47OneStation::EPart::Fixtures: return CvFixtures.AsVariable();
		case S47OneStation::EPart::Rear: return CvRear.AsVariable();
		case S47OneStation::EPart::Shelf: return CvShelf.AsVariable();
		case S47OneStation::EPart::Insects: return CvInsects.AsVariable();
		case S47OneStation::EPart::Count: return nullptr;
		}
		return nullptr;
	}
}

namespace S47OneStationLocal
{
	const TCHAR* StationId = TEXT("gasStation");
	const TCHAR* CanopyId = TEXT("gasCanopyTubes");
	const TCHAR* InsideId = TEXT("gasInsideTubes");

	// .Fixtures: one FS47MidnightStation dressed (never started) and every component it made, with its visibility as built
	struct FFixtures
	{
		TUniquePtr<FS47MidnightStation> Station;
		TWeakObjectPtr<AS47Web> Web;
		TArray<TPair<TWeakObjectPtr<USceneComponent>, bool>> Parts;
		int8 Vis = -1;
		double TriedAt = -1e9;
	};
	// -S47OneStationCheck: one check per mode, once the station has stood still a while
	struct FCheck
	{
		TSet<FString> Done;
		FString Mode, Mesh;
		double Since = 0;
	};
	struct FState
	{
		FFixtures Fix;
		FCheck Chk;
	};
	FState& State() { static FState S; return S; }

	bool InTown(const AS47Web* W) { return W && (W->Area() == TEXT("diner") || W->Area() == TEXT("road")); }

	void Release(FFixtures& F, const TCHAR* Why)
	{
		if (!F.Station) return;
		const int32 N = F.Parts.Num();
		if (F.Web.IsValid()) F.Station->Undress();
		else S47CalicheLift::SetGoodsCovered(false); // (a world gone took its parts with it)
		F.Station.Reset();
		F.Parts.Reset();
		F.Vis = -1;
		UE_LOG(LogS47OneStation, Display, TEXT("S47: one station: the static fixtures (%d parts) taken down: %s"), N, Why);
	}

	void StepFixtures(US47Main* M, UStaticMeshComponent* Station)
	{
		FFixtures& F = State().Fix;
		AS47Web* W = M->Web.Get();
		if (F.Station && F.Web.Get() != W) { F.Web.Reset(); Release(F, TEXT("a new world")); }
		if (!S47OneStation::Wants(S47OneStation::EPart::Fixtures)) { Release(F, TEXT("s47.look.OneStation.Fixtures 0")); return; }
		if (M->Midnight.IsValid()) { Release(F, TEXT("the Night Shift builds its own")); return; }
		if (!F.Station)
		{
			// built where the town is drawn (the ground under the yard bin and the air intake is found then), at most every 5 s
			const double Now = FPlatformTime::Seconds();
			if (!Station || !W || !M->Player || !InTown(W) || Now - F.TriedAt < 5.0) return;
			F.TriedAt = Now;
			TArray<USceneComponent*> Before;
			W->GetComponents<USceneComponent>(Before);
			const TSet<USceneComponent*> Had(Before);
			F.Station = MakeUnique<FS47MidnightStation>(M);
			F.Station->Dress();
			if (!F.Station->Dressed()) { F.Station.Reset(); return; }
			F.Web = W;
			TArray<USceneComponent*> After;
			W->GetComponents<USceneComponent>(After);
			for (USceneComponent* C : After) if (C && !Had.Contains(C)) F.Parts.Emplace(C, C->GetVisibleFlag());
			UE_LOG(LogS47OneStation, Display, TEXT("S47: one station: the Night Shift's fixtures as static dressing in %s: %d parts (s47.look.OneStation.Fixtures)"),
				*S47OneStation::ModeName(M), F.Parts.Num());
		}
		// the parts follow the station's own visibility (the web's areas), each as it was built (a unit past the count stays hidden)
		const bool bVis = Station && Station->IsVisible();
		if (F.Vis != int8(bVis))
		{
			F.Vis = int8(bVis);
			for (const TPair<TWeakObjectPtr<USceneComponent>, bool>& P : F.Parts) if (USceneComponent* C = P.Key.Get()) C->SetVisibility(bVis && P.Value);
		}
	}
}
namespace SOS = S47OneStationLocal;

bool S47OneStation::On() { return SOS::CvOne.GetValueOnGameThread() != 0; }

bool S47OneStation::Wants(EPart P)
{
	const IConsoleVariable* V = SOS::Switch(P);
	return On() && V && V->GetInt() != 0;
}

bool S47OneStation::DrawnFor(bool bOne, bool bFreeform, bool bNightShift) { return bOne || bFreeform || bNightShift; }

bool S47OneStation::LookDrawn(const US47Main* M)
{
	return M && DrawnFor(Wants(EPart::Gate), M->IsFreeform(), M->Midnight.IsValid());
}

bool S47OneStation::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s one station: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };
	// the gate: with it every mode draws the look; without it exactly the old rule (Freeform or the Night Shift)
	bool bGate = true;
	for (int32 I = 0; I < 4; ++I)
	{
		const bool bFree = (I & 1) != 0, bNight = (I & 2) != 0;
		bGate &= DrawnFor(true, bFree, bNight) && DrawnFor(false, bFree, bNight) == (bFree || bNight);
	}
	Check(bGate, TEXT("the look layer's gate: every mode at 1 (Dead Air, the title's town), Freeform or the Night Shift at 0 as before"));
	return bOk;
}

bool S47OneStation::InsectsFor(bool bOne, bool bFreeform, bool bPlay) { return bOne || (bFreeform && bPlay); }

bool S47OneStation::InsectsWanted(const US47Main* M)
{
	return M && InsectsFor(Wants(EPart::Insects), M->IsFreeform(), M->Mode == US47Main::EMode::Play);
}

FString S47OneStation::ModeName(const US47Main* M)
{
	if (!M) return TEXT("none");
	if (M->Midnight.IsValid()) return M->CountyLink.IsValid() && M->CountyLink->SharesShopFloor() ? TEXT("County Desk") : TEXT("Night Shift");
	if (M->IsFreeform()) return FS47DevWaves::On(M) ? TEXT("INVASION") : TEXT("Freeform");
	if (S47BroadcastErrand::Active()) return TEXT("Dead Air");
	return TEXT("title");
}

void S47OneStation::BeforeRooms(US47Main* M, bool bNightShift)
{
	if (!M) return;
	if (bNightShift) SOS::Release(SOS::State().Fix, TEXT("the Night Shift opens"));
}

bool S47OneStation::Check(US47Main* M, const FString& Mode, TArray<FString>& Parts, TArray<FString>& Missing)
{
	using S47CalicheLift::EObject;
	if (!M || !M->Web) { Missing.Add(TEXT("the world")); return false; }
	UStaticMeshComponent* Station = AS47Props::PlacedMesh(SOS::StationId);
	const UStaticMesh* Mesh = Station ? Station->GetStaticMesh().Get() : nullptr;
	if (!Mesh) { Missing.Add(TEXT("the station")); return false; }
	const FString MeshName = Mesh->GetName();
	const bool bStripped = MeshName.EndsWith(TEXT("_Lift"));
	Parts.Add(FString::Printf(TEXT("station %s"), *MeshName));
	if (LookDrawn(M)) Parts.Add(TEXT("look layer")); else if (On()) Missing.Add(TEXT("look layer"));
	// the modelled parts: on a stripped station every wanted and imported one must show (else that part of the shop is a hole: D1)
	for (int32 I = 0; I < int32(EObject::Count); ++I)
	{
		const EObject O = EObject(I);
		if (S47CalicheLift::Shows(O)) { Parts.Add(S47CalicheLift::Name(O)); continue; }
		if (bStripped && S47CalicheLift::IsBaked(O) && S47CalicheLift::Wanted(O) && S47CalicheLift::Imported(O)) Missing.Add(S47CalicheLift::Name(O));
	}
	// the fixed things: the Night Shift's own, else the static ones
	if (!M->Midnight.IsValid())
	{
		const SOS::FFixtures& F = SOS::State().Fix;
		if (F.Station && F.Station->Dressed()) Parts.Add(FString::Printf(TEXT("fixtures (%d parts)"), F.Parts.Num()));
		else if (Wants(EPart::Fixtures)) Missing.Add(TEXT("fixtures"));
	}
	else Parts.Add(TEXT("fixtures (the Night Shift's)"));
	// the lamps at night: the canopy always (no mode cuts it), the shop's tubes unless the Night Shift's power is out
	const int32 Town = M->Web->FloodSet(TEXT("town"));
	const bool bNight = Town >= 0 && M->Web->ExteriorDaylightMask(Town, 8) > .5f;
	const float Canopy = AS47Props::LitLevel(SOS::CanopyId), Inside = AS47Props::LitLevel(SOS::InsideId);
	Parts.Add(FString::Printf(TEXT("canopy lit %.2f"), Canopy));
	Parts.Add(FString::Printf(TEXT("shop tubes lit %.2f"), Inside));
	if (bNight && Canopy <= 0.f) Missing.Add(TEXT("canopy light at night"));
	if (bNight && Inside <= 0.f && !M->Midnight.IsValid()) Missing.Add(TEXT("shop light at night"));
	if (M->StationInsects.IsValid() && M->StationInsects->IsOn()) Parts.Add(TEXT("moths"));
	(void)Mode;
	return Missing.IsEmpty();
}

void S47OneStation::Step(US47Main* M)
{
	if (!M || !M->Web) return;
	UStaticMeshComponent* Station = AS47Props::PlacedMesh(SOS::StationId);
	SOS::StepFixtures(M, Station);
#if !UE_BUILD_SHIPPING
	// -S47OneStationCheck: once per mode, 20 s after the station's mesh last changed in the town (the back rooms open, a pump trim)
	static const bool bCheck = FParse::Param(FCommandLine::Get(), TEXT("S47OneStationCheck"));
	if (!bCheck || !Station || !Station->GetStaticMesh() || !SOS::InTown(M->Web.Get())) return;
	SOS::FCheck& C = SOS::State().Chk;
	const FString Mode = ModeName(M), Mesh = Station->GetStaticMesh()->GetName();
	const double Now = FPlatformTime::Seconds();
	if (Mode != C.Mode || Mesh != C.Mesh) { C.Mode = Mode; C.Mesh = Mesh; C.Since = Now; return; }
	if (Mode == TEXT("title") || C.Done.Contains(Mode) || Now - C.Since < 20.0) return;
	C.Done.Add(Mode);
	TArray<FString> Parts, Missing;
	const bool bOk = Check(M, Mode, Parts, Missing);
	if (bOk) { UE_LOG(LogS47OneStation, Display, TEXT("S47: PASS one station (%s): %s"), *Mode, *FString::Join(Parts, TEXT(", "))); }
	else { UE_LOG(LogS47OneStation, Display, TEXT("S47: FAIL one station (%s): missing %s; present %s"), *Mode, *FString::Join(Missing, TEXT(", ")), *FString::Join(Parts, TEXT(", "))); }
#endif
}
