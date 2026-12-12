#include "S47FieldTicker.h"

#include "S47AnchorRegistry.h"
#include "S47Audio.h"
#include "S47Cryptid.h"
#include "S47FieldFrame.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47HiveFieldManifest.h"
#include "S47LoudSlots.h"
#include "S47Main.h"
#include "S47NightShape.h"
#include "S47NightTally.h"
#include "S47Omen.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCase.h"
#include "S47World.h"

namespace S47FieldTickerLocal
{
	struct FTickerRun
	{
		bool bActive = false;
		FS47FieldTickerDef Def;
		FS47AnchorEntry Anchor;
		int32 Night = 0;
		double LeadLeftS = 0.0;
		bool bAudioFired = false;
		TWeakObjectPtr<US47Main> Main;
	};

	TSet<FName>& DoneOnceSet()
	{
		static TSet<FName>* S = new TSet<FName>();
		return *S;
	}

	// The roll bucket already prevents repeated attempts. Only persist an event that actually started.
	void RememberOutcome(const FS47FieldTickerDef& Def, bool bStarted)
	{
		if (Def.bOnce && bStarted) DoneOnceSet().Add(Def.Id);
	}

	// ResolveAnchorFor also serves unnamed lures and can synthesize an emergency point.
	// Neither that point nor a similarly named entry can authorize a named roll.
	bool AllowsPlacement(const FS47AnchorRegistry& Registry, const FS47FieldTickerDef& Def,
		const FS47AnchorEntry& Pick, bool bPreferSaro)
	{
		if (Def.AnchorId.IsNone()) return true;
		const auto* Exact = Registry.Find(Def.Area, Def.Kind, Def.AnchorId);
		if (!Exact || !Pick.bHasAreaPosThree || Pick.AreaPosThree.ContainsNaN()) return false;
		const auto* Selected = Registry.Find(Pick.Area, Pick.Kind, Pick.Id);
		if (!Selected || Selected->Source != Pick.Source || !Selected->AreaPosThree.Equals(Pick.AreaPosThree)) return false;
		return Selected == Exact || (bPreferSaro && Pick.Area == TEXT("saro")
			&& (Pick.Kind == TEXT("lure") || Pick.Kind == TEXT("stage")));
	}

	FTickerRun& Run()
	{
		static FTickerRun* R = new FTickerRun();
		return *R;
	}

	int32 LastRollNight = 0;
	int32 LastRollBucket = -1;

	void PlayLeadAudio(US47Main* M, const FS47FieldTickerDef& Def, const FVector& AtThree)
	{
		if (!M || !M->Audio) return;
		US47Audio* A = M->Audio.Get();
		if (Def.Sys == S47LoudSlots::ESys::Dread)
		{
			A->Far(TEXT("dog0"), AtThree + FVector(6.0, 1.5, -4.0), 0.24f, 0.96f);
		}
		else if (Def.Sys == S47LoudSlots::ESys::Hook)
		{
			A->Beep(740.f, 0.09f, 0.08f, 0.0f, TEXT("sine"));
			A->Far(TEXT("owl"), AtThree + FVector(-8.0, 4.0, 5.0), 0.22f, 1.0f);
		}
		else if (Def.bFalseAlarm)
		{
			A->Far(TEXT("dog1"), AtThree + FVector(12.0, 1.0, 8.0), 0.18f, 1.04f);
		}
		else
		{
			A->RelayClack(AtThree, false);
			A->Far(TEXT("dog1"), AtThree + FVector(10.0, 1.5, 6.0), 0.20f, 0.92f);
		}
	}

	void PostComingOmen(US47Main* M, const FS47FieldTickerDef& Def, const FVector& AtThree, double DurationS)
	{
		if (!M || !M->Omen) return;
		FS47OmenSource Src;
		Src.Id = FString::Printf(TEXT("ticker:%s"), *Def.Id.ToString());
		Src.At = AtThree;
		Src.Severity = Def.bFalseAlarm ? 0.22 : (Def.Sys == S47LoudSlots::ESys::Dread ? 0.55 : 0.42);
		Src.Reach = Def.bFalseAlarm ? 90.0 : 180.0;
		Src.bComing = true;
		Src.bResidual = false;
		M->Omen->Post(Src, FMath::Max(0.0, DurationS));
	}

	void ClearComingOmen(US47Main* M, const FS47FieldTickerDef& Def)
	{
		if (!M || !M->Omen) return;
		FS47OmenSource Src;
		Src.Id = FString::Printf(TEXT("ticker:%s"), *Def.Id.ToString());
		M->Omen->Post(Src, 0.0);
	}

	void UpdateLead(US47Main* M, FTickerRun& Active)
	{
		const FString Leg = S47FieldFrame::ActiveLeg(M);
		if (Leg.IsEmpty())
		{
			ClearComingOmen(M, Active.Def);
			return;
		}
		const FVector At = S47FieldFrame::Scene(Active.Anchor, Leg);
		if (!Active.bAudioFired)
		{
			Active.bAudioFired = true;
			PlayLeadAudio(M, Active.Def, At);
		}
		PostComingOmen(M, Active.Def, At, FMath::Max(1.0, Active.LeadLeftS + 1.0));
	}

	const TArray<FS47FieldTickerDef>& BuildCatalog()
	{
		static TArray<FS47FieldTickerDef>* List = nullptr;
		if (List) return *List;
		List = new TArray<FS47FieldTickerDef>();

		auto Add = [&](const TCHAR* Id, S47LoudSlots::ESys Sys, int32 MinN, int32 MaxN, double MinH, double MaxH,
			bool bOnce, bool bFalseAlarm, double LeadS, double HoldS,
			const TCHAR* Area, const TCHAR* Kind, const TCHAR* AnchorId, float Chance, const TCHAR* Notice)
		{
			FS47FieldTickerDef D;
			D.Id = FName(Id);
			D.Sys = Sys;
			D.MinNight = MinN;
			D.MaxNight = MaxN;
			D.MinHour = MinH;
			D.MaxHour = MaxH;
			D.bOnce = bOnce;
			D.bFalseAlarm = bFalseAlarm;
			D.AudioLeadS = LeadS;
			D.HoldS = HoldS;
			D.Area = FName(Area);
			D.Kind = FName(Kind);
			D.AnchorId = FName(AnchorId);
			D.Chance = Chance;
			D.NoticeText = Notice;
			List->Add(MoveTemp(D));
		};

		// Natt 1-7+: 12 varierte VotV-inspirerte hendelser (3 falske alarmer = 25 %)
		Add(TEXT("ft_substation_arc"), S47LoudSlots::ESys::Light, 1, 10, 19.5, 28.5, false, true, 3.5, 18.0,
			TEXT("saro"), TEXT("lure"), TEXT("substation_fence"), 0.28f,
			TEXT("A dry ceramic crackle snaps from the feeder fence; wind shakes loose tumbleweed off the insulators and nothing else moves."));
		Add(TEXT("ft_brush_wind"), S47LoudSlots::ESys::Trope, 1, 8, 20.0, 29.0, false, true, 4.0, 18.0,
			TEXT("saro"), TEXT("stage"), TEXT("saro_north"), 0.25f,
			TEXT("A hot desert gust rattles the north chain-link fence; after three seconds the crickets start up again."));
		Add(TEXT("ft_road_coyote"), S47LoudSlots::ESys::Dread, 2, 12, 20.5, 28.5, false, true, 4.5, 18.0,
			TEXT("road"), TEXT("lure"), TEXT("culvert_east"), 0.22f,
			TEXT("Gravel shifts down in the county road culvert, then two scrub coyotes bolt across the bar ditch."));
		Add(TEXT("ft_farm_df_hum"), S47LoudSlots::ESys::Light, 1, 14, 20.0, 28.5, false, false, 5.0, 150.0,
			TEXT("farm"), TEXT("lure"), TEXT("windmill_pad"), 0.32f,
			TEXT("Steady sixty-cycle hum on the air and a pale amber glow holding near the Alderete windmill."));
		Add(TEXT("ft_outpost_horizon_light"), S47LoudSlots::ESys::Light, 1, 12, 19.8, 28.0, false, false, 4.5, 150.0,
			TEXT("land"), TEXT("stage"), TEXT("east_ridge"), 0.30f,
			TEXT("Low horizon flare drifting slowly above the east caliche ridge."));
		Add(TEXT("ft_road_df_bearing"), S47LoudSlots::ESys::Hook, 2, 16, 21.0, 28.5, false, false, 5.5, 160.0,
			TEXT("road"), TEXT("lure"), TEXT("mile_post_7"), 0.28f,
			TEXT("Clean bearing pulse along County Road 7 pointing toward a dark wedge above the borrow pit."));
		Add(TEXT("ft_saro_fence_watcher"), S47LoudSlots::ESys::Dread, 5, 30, 22.0, 29.0, false, false, 5.0, 125.0,
			TEXT("saro"), TEXT("lure"), TEXT("gate_west"), 0.24f,
			TEXT("Night noise cuts dead by the west perimeter gate; something upright holds just past the saltbush."));
		Add(TEXT("ft_farm_crawler"), S47LoudSlots::ESys::Dread, 4, 24, 22.0, 28.5, false, false, 4.5, 120.0,
			TEXT("farm"), TEXT("stage"), TEXT("barn_yard"), 0.22f,
			TEXT("Slow dry scraping along the timber side of the Alderete barn."));
		Add(TEXT("ft_town_beacon"), S47LoudSlots::ESys::Light, 3, 20, 20.5, 28.0, false, false, 5.0, 140.0,
			TEXT("town"), TEXT("lure"), TEXT("caliche_edge"), 0.26f,
			TEXT("Cold white light hanging still above the old spur line south of Caliche."));
		Add(TEXT("ft_deep_arroyo_signal"), S47LoudSlots::ESys::Trope, 6, 30, 23.0, 29.0, true, false, 6.0, 180.0,
			TEXT("land"), TEXT("lure"), TEXT("arroyo_bend"), 0.25f,
			TEXT("Every band drops flat for three seconds while an unfamiliar form stands in the arroyo wash."));
		Add(TEXT("ft_yard_cable_snap"), S47LoudSlots::ESys::Light, 3, 18, 21.0, 28.5, true, false, 4.0, 130.0,
			TEXT("saro"), TEXT("lure"), TEXT("array_apron"), 0.26f,
			TEXT("Ozone crackle over the array apron as a low metallic rim clears the eastern pedestals."));
		Add(TEXT("ft_dusk_relay_light"), S47LoudSlots::ESys::Hook, 2, 15, 19.5, 25.5, false, false, 3.5, 135.0,
			TEXT("town"), TEXT("stage"), TEXT("caliche_pole"), 0.20f,
			TEXT("Double squelch burst on the scanner -- a pale point holds steady above the roadside power pole."));

		return *List;
	}
}

const TArray<FS47FieldTickerDef>& FS47FieldTicker::Catalog()
{
	return S47FieldTickerLocal::BuildCatalog();
}

const FS47FieldTickerDef* FS47FieldTicker::FindDef(FName Id)
{
	for (const FS47FieldTickerDef& D : Catalog())
	{
		if (D.Id == Id) return &D;
	}
	return nullptr;
}

bool FS47FieldTicker::PreRollAllows(const US47Main* M, const FS47FreeformSession& S, int32 Night, double NightHour)
{
	if (!M || !S.RulesLive() || S.InTutorial() || S.Held()) return false;
	if (S.Director && S.Director->IsHushed()) return false;
	if (!M->Web || !M->Web->IsLoaded() || !M->Player || !M->World || M->World->bBusy) return false;
	if (M->ModalOpen() || S47FieldFrame::ActiveLeg(M).IsEmpty()) return false;
	if (S.Jobs().ContainsByPredicate([](const FS47FreeformSession::FJob& J)
		{ return J.Stage == FS47FreeformSession::EJobStage::Integrating; }))
	{
		return false;
	}
	if (S47NightTally::Busy() || M->OneAtATime()) return false;
	if (FS47WeekCase::Holds(M) || FS47WeekCase::WeekCaseNightHolds(M) || S47Cryptid::Quiet()) return false;
	if (S47LoudSlots::StoryNight(Night)) return false;
	if (S.Happenings && (S.Happenings->BigOwns(Night) || S.Happenings->BigLive())) return false;
	if (Busy() || FS47HiveFieldManifest::Active()) return false;
	(void)NightHour;
	return true;
}

const FS47FieldTickerDef* FS47FieldTicker::PickForRoll(int32 Seed, int32 Night, double NightHour, const TSet<FName>& DoneOnce, bool bIgnoreLiveGates)
{
	if (Night < 1) return nullptr;

	TArray<const FS47FieldTickerDef*> Pool;
	const S47NightShape::FShape& Shape = S47NightShape::Live();
	const S47LoudSlots::FNight& Book = S47LoudSlots::Tonight();
	S47NightShape::FCtx Ctx;
	Ctx.bChase = Shape.bChase;
	Ctx.bAfterUsed = Shape.bAfterUsed;
	Ctx.bAtSaro = Shape.bPeakAtSaro;
	Ctx.bSingle = S47NightShape::CapOf(Book) <= 1;
	Ctx.bRoom = S47NightShape::PeakRoom(Book);

	for (const FS47FieldTickerDef& D : Catalog())
	{
		if (Night < D.MinNight || Night > D.MaxNight) continue;
		if (NightHour < D.MinHour || NightHour > D.MaxHour) continue;
		if (D.bOnce && DoneOnce.Contains(D.Id)) continue;
		if (!bIgnoreLiveGates)
		{
			const FString What = D.Id.ToString();
			// Had() makes May() idempotent for an existing owner. A fresh warning
			// must never reuse (and possibly refund) an earlier completed event.
			if (S47LoudSlots::On() && S47LoudSlots::Had(D.Sys, Night, What)) continue;
			if (!S47LoudSlots::May(D.Sys, Night, NightHour, false, What)) continue;
			if (!S47NightShape::Permits(S47NightShape::On(), S47NightShape::Now(), D.Sys, What, false, Ctx)) continue;
		}
		Pool.Add(&D);
	}
	if (Pool.IsEmpty()) return nullptr;

	const int32 SafeSeed = S47NightTally::Seed(Seed);
	const int32 Bucket = FMath::Clamp(int32(FMath::FloorToDouble(NightHour * 2.0)), 0, 96);
	const uint32 PickSalt = S47NightTally::SaltOf(0x4654504Bu, Bucket);
	const float PickR = S47NightTally::DrawWith(SafeSeed, Night, PickSalt);
	const int32 Idx = FMath::Clamp(int32(FMath::FloorToDouble(double(PickR) * double(Pool.Num()))), 0, Pool.Num() - 1);
	const FS47FieldTickerDef* Chosen = Pool[Idx];

	const uint32 GateSalt = S47NightTally::SaltOf(0x46544348u, Bucket + int32(Chosen->Sys) * 1009);
	const float GateR = S47NightTally::DrawWith(SafeSeed, Night, GateSalt);
	return GateR < Chosen->Chance ? Chosen : nullptr;
}

void FS47FieldTicker::BeforeClockSkip(US47Main* M, FS47FreeformSession& S, double To)
{
	if (!M || M->Freeform.Get() != &S || !FMath::IsFinite(To) || To <= S.Clock()) return;
	// A lead only has a real-time countdown. It cannot survive skipped world time.
	const auto& Pending = S47FieldTickerLocal::Run();
	if (Pending.bActive && Pending.Main.Get() == M) CancelForTest();
	FS47HiveFieldManifest::BeforeClockSkip(M, S, To);
}

void FS47FieldTicker::Step(US47Main* M, FS47FreeformSession& S, double Dt)
{
	using namespace S47FieldTickerLocal;
	FTickerRun& Active = Run();

	if (!M || !S.Active() || !S.RulesLive() || S.InTutorial() || (S.Director && S.Director->IsHushed()))
	{
		if (Active.bActive) CancelForTest();
		return;
	}
	if (Active.bActive && Active.Night != FS47FreeformSession::NightOf(S.Clock()))
	{
		CancelForTest();
		return;
	}
	if (S.Held())
	{
		if (Active.bActive) ClearComingOmen(M, Active.Def);
		return;
	}

	if (Active.bActive)
	{
		const double SafeDt = FMath::Clamp(Dt, 0.0, 0.1);
		Active.LeadLeftS -= SafeDt;
		UpdateLead(M, Active);
		S47NightTally::Keep(Active.Def.Sys, Active.Night, Active.Def.Id.ToString(), false,
			FMath::Max(10.0, Active.LeadLeftS + (Active.Def.bFalseAlarm ? 6.0 : Active.Def.HoldS)));

		if (Active.LeadLeftS <= 0.0)
		{
			const FS47FieldTickerDef FinishedDef = Active.Def;
			const FS47AnchorEntry FinishedAnchor = Active.Anchor;
			const int32 FinishedNight = Active.Night;
			Active = FTickerRun();
			ClearComingOmen(M, FinishedDef);

			if (FinishedDef.bFalseAlarm)
			{
				if (M->UI && !FinishedDef.NoticeText.IsEmpty())
				{
					M->UI->Toast(FinishedDef.NoticeText, 5.f);
				}
				RememberOutcome(FinishedDef, true);
				const FString What = FinishedDef.Id.ToString();
				if (S47NightTally::Owns(FinishedDef.Sys, What)) S47NightTally::End(FinishedDef.Sys, What, TEXT("false_alarm"));
				S47LoudSlots::Untake(FinishedDef.Sys, FinishedNight, What);
				UE_LOG(LogTemp, Display, TEXT("S47: field ticker %s resolved as false_alarm on night %d"),
					*What, FinishedNight);
			}
			else
			{
				const bool bStarted = FS47HiveFieldManifest::TriggerFromTicker(M, S, FinishedDef, &FinishedAnchor);
				RememberOutcome(FinishedDef, bStarted);
				if (!bStarted)
				{
					const FString What = FinishedDef.Id.ToString();
					if (S47NightTally::Owns(FinishedDef.Sys, What)) S47NightTally::End(FinishedDef.Sys, What, TEXT("manifest_skipped"));
					S47LoudSlots::Untake(FinishedDef.Sys, FinishedNight, What);
				}
			}
		}
		return;
	}

	const double Clock = S.Clock();
	const int32 Night = FS47FreeformSession::NightOf(Clock);
	const double NightHour = FS47Happenings::NightHour(Clock);
	if (!PreRollAllows(M, S, Night, NightHour)) return;

	const int32 Bucket = FMath::Clamp(int32(FMath::FloorToDouble(NightHour * 2.0)), 0, 96);
	if (LastRollNight == Night && LastRollBucket == Bucket) return;
	LastRollNight = Night;
	LastRollBucket = Bucket;

	const FS47FieldTickerDef* Picked = PickForRoll(S.Seed(), Night, NightHour, DoneOnceSet(), false);
	if (!Picked) return;

	const bool bPreferSaro = FS47HiveFieldManifest::ShouldPrioritizeSaro(Night);
	FS47AnchorEntry Resolved = FS47HiveFieldManifest::ResolveAnchorFor(M, Picked->Area, Picked->Kind, Picked->AnchorId, bPreferSaro);
	if (!AllowsPlacement(FS47AnchorRegistry::Get(), *Picked, Resolved, bPreferSaro))
	{
		// Keep the roll bucket, but take no loud slot, tally, omen or one-shot credit.
		UE_LOG(LogTemp, Display, TEXT("S47: skipped ticker %s, required %s.%s.%s, resolved %s.%s.%s"),
			*Picked->Id.ToString(), *Picked->Area.ToString(), *Picked->Kind.ToString(), *Picked->AnchorId.ToString(),
			*Resolved.Area.ToString(), *Resolved.Kind.ToString(), *Resolved.Id.ToString());
		return;
	}
	const FString What = Picked->Id.ToString();
	S47LoudSlots::Took(Picked->Sys, Night, false, What, true);
	S47NightTally::Keep(Picked->Sys, Night, What, false, Picked->AudioLeadS + (Picked->bFalseAlarm ? 12.0 : Picked->HoldS));

	Active.bActive = true;
	Active.Def = *Picked;
	Active.Anchor = Resolved;
	Active.Night = Night;
	Active.LeadLeftS = FMath::Max(1.0, Picked->AudioLeadS);
	Active.bAudioFired = false;
	Active.Main = M;

	S47FieldFrame::Freeze(Active.Anchor, S47FieldFrame::ActiveLeg(M));
	UpdateLead(M, Active);

	UE_LOG(LogTemp, Display, TEXT("S47: field ticker %s triggered on night %d at %.2f h (anchor %s.%s, false=%d)"),
		*What, Night, NightHour, *Resolved.Area.ToString(), *Resolved.Id.ToString(), Picked->bFalseAlarm ? 1 : 0);
}

bool FS47FieldTicker::Busy()
{
	return S47FieldTickerLocal::Run().bActive;
}

bool FS47FieldTicker::HasDone(FName Id)
{
	return S47FieldTickerLocal::DoneOnceSet().Contains(Id);
}

S47J::FObj FS47FieldTicker::Save()
{
	using namespace S47FieldTickerLocal;
	TArray<FString> Done;
	for (const FName& Id : DoneOnceSet())
	{
		Done.Add(Id.ToString());
	}
	Done.Sort();
	if (Done.IsEmpty() && LastRollNight <= 0) return S47J::FObj();
	auto O = S47J::New();
	if (!Done.IsEmpty()) S47J::Set(O, TEXT("doneOnce"), Done);
	if (LastRollNight > 0)
	{
		S47J::Set(O, TEXT("rollNight"), LastRollNight);
		S47J::Set(O, TEXT("rollBucket"), LastRollBucket);
	}
	return O;
}

void FS47FieldTicker::Load(const S47J::FObj& Saved)
{
	using namespace S47FieldTickerLocal;
	CancelForTest();
	DoneOnceSet().Reset();
	LastRollNight = 0;
	LastRollBucket = -1;
	if (!Saved.IsValid()) return;
	for (const FString& S : S47J::Strs(Saved, TEXT("doneOnce")))
	{
		if (!S.IsEmpty()) DoneOnceSet().Add(FName(*S));
	}
	LastRollNight = FMath::Clamp(S47J::Int(Saved, TEXT("rollNight")), 0, 1000000);
	LastRollBucket = FMath::Clamp(S47J::Int(Saved, TEXT("rollBucket"), -1), -1, 128);
}

void FS47FieldTicker::Reset()
{
	using namespace S47FieldTickerLocal;
	CancelForTest();
	DoneOnceSet().Reset();
	LastRollNight = 0;
	LastRollBucket = -1;
}

void FS47FieldTicker::CancelForTest()
{
	using namespace S47FieldTickerLocal;
	FTickerRun& Active = Run();
	if (!Active.bActive) return;
	const FS47FieldTickerDef Def = Active.Def;
	const int32 Night = Active.Night;
	US47Main* MainPtr = Active.Main.Get();
	const FString What = Def.Id.ToString();
	Active = FTickerRun();
	if (MainPtr && !IsEngineExitRequested() && !GExitPurge && !IsGarbageCollecting() && IsValid(MainPtr))
	{
		ClearComingOmen(MainPtr, Def);
	}
	if (S47NightTally::Owns(Def.Sys, What)) S47NightTally::End(Def.Sys, What, TEXT("cancelled"));
	S47LoudSlots::Untake(Def.Sys, Night, What);
}

bool FS47FieldTicker::SelfTest(TArray<FString>& Lines)
{
	using namespace S47FieldTickerLocal;
	bool bOk = true;
	const auto Check = [&](bool bCond, const TCHAR* What)
	{
		bOk &= bCond;
		Lines.Add(FString::Printf(TEXT("%s field ticker: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), What));
	};

	// Bevar live-tilstand rundt selvtesten.
	const TSet<FName> SavedDone = DoneOnceSet();
	const int32 SavedNight = LastRollNight;
	const int32 SavedBucket = LastRollBucket;
	Reset();

	const TArray<FS47FieldTickerDef>& Cat = Catalog();
	int32 FalseCount = 0;
	for (const FS47FieldTickerDef& D : Cat) if (D.bFalseAlarm) ++FalseCount;
	const double FalseRatio = Cat.Num() > 0 ? double(FalseCount) / double(Cat.Num()) : 0.0;
	Check(Cat.Num() >= 10 && FalseRatio >= 0.18 && FalseRatio <= 0.30,
		TEXT("catalog has 10+ VotV field tickers with ~20-25% false alarms"));

	{
		FS47AnchorRegistry Local;
		Local.ClearAll();
		FS47FieldTickerDef Named;
		Named.Area = TEXT("farm");
		Named.Kind = TEXT("stage");
		Named.AnchorId = TEXT("barn_yard");
		FS47AnchorEntry Yard;
		Yard.Area = Named.Area;
		Yard.Kind = Named.Kind;
		Yard.Id = Named.AnchorId;
		Yard.bHasAreaPosThree = true;
		Yard.AreaPosThree = FVector(128., 0., 160.);
		FS47AnchorEntry Other = Yard;
		Other.Kind = TEXT("lure");
		Other.Id = TEXT("backroom");
		Local.RegisterFallbackDef(Other);
		FS47AnchorEntry WrongKind = Yard;
		WrongKind.Kind = TEXT("lure");
		Local.RegisterFallbackDef(WrongKind);
		FS47AnchorEntry Saro = Yard;
		Saro.Area = TEXT("saro");
		Saro.Id = TEXT("array_gap");
		Local.RegisterFallbackDef(Saro);
		Check(!AllowsPlacement(Local, Named, Other, false) && !AllowsPlacement(Local, Named, WrongKind, false)
			&& !AllowsPlacement(Local, Named, Yard, false) && !AllowsPlacement(Local, Named, Saro, true),
			TEXT("missing exact ticker key rejects another lure, wrong kind, synthetic match and SARO override"));
		Local.RegisterFallbackDef(Yard);
		Check(AllowsPlacement(Local, Named, Yard, false) && !AllowsPlacement(Local, Named, Other, true)
			&& !AllowsPlacement(Local, Named, Saro, false) && AllowsPlacement(Local, Named, Saro, true),
			TEXT("registered default works and only explicit SARO priority redirects a named roll"));
		FS47AnchorEntry Moved = Yard;
		Moved.Source = S47AnchorRegistry::ESource::LiveActor;
		Moved.AreaPosThree.X += 1.;
		Local.RegisterLiveEntry(Moved);
		Check(!AllowsPlacement(Local, Named, Yard, false) && AllowsPlacement(Local, Named, Moved, false),
			TEXT("the selected ticker point must match the current registry winner"));
		Named.AnchorId = NAME_None;
		Check(AllowsPlacement(Local, Named, Other, false), TEXT("unnamed selection keeps its fallback"));
	}

	// Deterministisk trekning med S47NightTally::DrawWith.
	TSet<FName> EmptyDone;
	int32 HitNight = -1;
	double HitHour = 21.0;
	FName HitId;
	for (int32 N = 1; N <= 7 && HitNight < 0; ++N)
	{
		for (double H = 19.5; H <= 28.5; H += 0.5)
		{
			if (const FS47FieldTickerDef* P = PickForRoll(4242, N, H, EmptyDone, true))
			{
				HitNight = N;
				HitHour = H;
				HitId = P->Id;
				break;
			}
		}
	}
	const FS47FieldTickerDef* Repeat = HitNight > 0 ? PickForRoll(4242, HitNight, HitHour, EmptyDone, true) : nullptr;
	Check(HitNight > 0 && Repeat && Repeat->Id == HitId,
		TEXT("PickForRoll is deterministic for identical seed, night and hour"));

	// PreRollAllows blokkeres uten gyldig live-verden / eller med Integrering / Hush.
	FS47FreeformSession Dummy(nullptr);
	Check(!PreRollAllows(nullptr, Dummy, 1, 21.0),
		TEXT("PreRollAllows gates out null/inactive world"));

	// Save / Load av DoneOnce.
	FS47FieldTickerDef Once;
	Once.Id = TEXT("ft_deep_arroyo_signal");
	Once.bOnce = true;
	RememberOutcome(Once, false);
	Check(!HasDone(Once.Id), TEXT("A failed presentation does not consume a one-shot event"));
	RememberOutcome(Once, true);
	Check(HasDone(Once.Id), TEXT("A successful presentation consumes a one-shot event"));
	LastRollNight = 6;
	LastRollBucket = 12;
	const S47J::FObj Saved = Save();
	Reset();
	Check(!HasDone(TEXT("ft_deep_arroyo_signal")), TEXT("Reset clears DoneOnce"));
	Load(Saved);
	Check(HasDone(TEXT("ft_deep_arroyo_signal")) && LastRollNight == 6 && LastRollBucket == 12,
		TEXT("Save/Load preserves DoneOnce and roll bucket"));

	Reset();
	DoneOnceSet() = SavedDone;
	LastRollNight = SavedNight;
	LastRollBucket = SavedBucket;
	return bOk;
}
