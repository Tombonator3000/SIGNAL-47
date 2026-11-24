#include "S47NpcTalk.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "S47Freeform.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47NpcPanel.h"
#include "S47Predecessor.h"
#include "S47Three.h"
#include "S47TownDay.h"
#include "S47Townsfolk.h"
#include "S47TripoNpcs.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47NpcTalk, Log, All);

namespace S47NpcTalkLocal
{
	TAutoConsoleVariable<int32> CVarTalkOnBody(TEXT("s47.npc.TalkOnBody"), 1,
		TEXT("NPC-TALK: 1 the talk prompt of each of Caliche's people who walk (the deputy, the waitress, the attendant, the shop man) is on the body and goes with it (2.5 m); talking holds their walk, they turn to the player and go on after; the Mesa's hatch answers only while someone is behind it; the view turns gently to the speaker while the talk is open. 0 as before (the fixed spots only). Read live."));

	struct FBody
	{
		TWeakObjectPtr<UStaticMeshComponent> Box;
		bool bLive = false;     // drawn, here, and the switch on: its prompt and use answer
		bool bCollide = false;
	};
	TMap<FString, FBody> Bodies;          // by FS47TripoNpcs' role
	TWeakObjectPtr<AS47Web> BuiltFor;
	TWeakObjectPtr<US47Main> Main;
	FString Held;                          // the role whose walk a talk holds

	const S47NpcTalk::FMover* MoverOf(const FString& Role)
	{
		return S47NpcTalk::Movers().FindByPredicate([&Role](const S47NpcTalk::FMover& X) { return Role == X.Role; });
	}

	// Their posts: where the talk is the post's own (the office inside, the night window, the stoop and the shop's counter).
	bool AtPost(const FString& Role)
	{
		if (S47TownDay::OnTheWay(Role)) return false;
		const FString Spot = S47TownDay::SpotNow(Role);
		if (Role == TEXT("deputy")) return Spot.StartsWith(TEXT("off.")) && Spot != TEXT("off.step") && Spot != TEXT("off.car");
		if (Role == TEXT("attendant")) return Spot == TEXT("gas.counter");
		if (Role == TEXT("souvenir_man")) return Spot == TEXT("souv.stoop") || Spot == TEXT("souv.counter");
		return false;
	}

	// Met away from the post: what is seen instead of the post's own narration (the window, the door, the counter).
	FString AbroadLine(const FString& Role)
	{
		if (Role == TEXT("deputy")) return TEXT("He stops and looks at your jacket before he looks at you.");
		if (Role == TEXT("attendant")) return TEXT("He stops, wipes his hands on a rag and turns to you.");
		return TEXT("He stops and turns to you, a cigarette cupped in one hand.");
	}

	// WAITRESS-BLUE-20261124 (Tom: "the lady in blue is the waitress"): she is behind the counter (the range or the hatch, got there).
	bool AtCounter()
	{
		// (SISTERS-20261124: or Marlene on the night shift at the hatch, FS47TripoNpcs)
		if (S47TownDay::NightSister()) return true;
		const FString Spot = S47TownDay::SpotNow(TEXT("waitress"));
		return (Spot == TEXT("diner.range") || Spot == TEXT("diner.kitchen")) && !S47TownDay::OnTheWay(TEXT("waitress"));
	}
	// SISTERS-20261124: Darlene (the day waitress) met away from her counter: a tired, friendly word, and she goes on.
	void OpenWaitress(US47Main* M)
	{
		const FString Spot = S47TownDay::SpotNow(TEXT("waitress"));
		const bool bIn = S47TownDay::PlaceOf(Spot) == TEXT("diner");
		TArray<FString> Texts;
		if (Spot == TEXT("diner.booth") && !S47TownDay::OnTheWay(TEXT("waitress")))
		{
			Texts.Add(TEXT("She is on her break in the second booth, her shoes off under the table and a plate of eggs half eaten."));
			Texts.Add(TEXT("DARLENE: Ten minutes, hon. Then I'm all yours. Coffee's on the warmer if you can't wait."));
		}
		else if (bIn)
		{
			Texts.Add(TEXT("She stops with the coffee pot in one hand and a rag in the other, and gives you the smile she keeps for the truckers."));
			Texts.Add(TEXT("DARLENE: Sit anywhere you like, hon. I'll be at the counter in two shakes."));
		}
		else
		{
			Texts.Add(TEXT("She has a cardigan on over her uniform and her purse on her arm, and she stops under the light to see who it is."));
			Texts.Add(TEXT("DARLENE: Oh, it's you. My feet are done for the day, hon. The pot's still on if you're headed in."));
		}
		const TWeakObjectPtr<US47Main> Wk(M);
		S47NpcPanel::OpenTexts(M->UI, bIn ? TEXT("MESA DINER / DARLENE") : TEXT("CALICHE / DARLENE"), Texts,
			{ { FString(TEXT("Let her go")), [Wk] { if (US47Main* Run = Wk.Get()) if (Run->UI) Run->UI->Close(); }, true } }, 800);
	}

	void Talk(const FString& Role)
	{
		US47Main* M = Main.Get();
		const S47NpcTalk::FMover* Mv = MoverOf(Role);
		if (!M || !M->UI || !M->Freeform || !M->Player || !Mv) return;
		// they stop where they are and turn to the player; the hold lets go when the talk closes (Step)
		const FVector Eye = S47Three::ToThree(M->Player->EyeUE());
		if (S47TownDay::HoldForTalk(Role, true, Eye.X, Eye.Z)) Held = Role;
		UE_LOG(LogS47NpcTalk, Display, TEXT("S47: npc talk: %s at %s%s"), Mv->Folk, *S47TownDay::SpotNow(Role), S47TownDay::OnTheWay(Role) ? TEXT(" (on the way)") : TEXT(""));
		if (Role == TEXT("waitress"))
		{
			// at her counter: the counter's own talk (hers, the coffee and its price as the counter has them)
			if (AtCounter()) { M->Freeform->Use(TEXT("diner:waitress")); return; }
			OpenWaitress(M);
			return;
		}
		// the deputy at lunch in his booth: the booth's own talk
		if (Role == TEXT("deputy") && S47TownDay::SpotNow(Role) == TEXT("diner.booth") && !S47TownDay::OnTheWay(Role) && M->Inter && M->Inter->Get(TEXT("townday:sheriffLunch")))
		{
			M->Inter->UseId(TEXT("townday:sheriffLunch"));
			return;
		}
		FS47Predecessor* P = M->Freeform->Predecessor.Get();
		if (!P) return;
		if (AtPost(Role)) P->Talk(Mv->Folk);
		else P->TalkAbroad(Mv->Folk, AbroadLine(Role));
	}

	void Build(US47Main* M)
	{
		AS47Web* W = M->Web.Get();
		BuiltFor = W;
		for (auto& Each : Bodies) if (UStaticMeshComponent* C = Each.Value.Box.Get()) C->DestroyComponent();
		Bodies.Reset();
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!W || !Cube || !M->Inter) return;
		for (const S47NpcTalk::FMover& Mv : S47NpcTalk::Movers())
		{
			const FString Role = Mv.Role, Id = S47NpcTalk::UseId(Role), Label = Mv.Label;
			auto* C = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("NpcTalkBox_%s"), Mv.Role));
			C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Cube);
			C->SetHiddenInGame(true); C->SetCastShadow(false); C->SetCanEverAffectNavigation(false); C->SetGenerateOverlapEvents(false);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
			C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
			C->RegisterComponent();
			// a loose node: its owner (here) keeps its place and when it answers; the use trace names it by its id
			const int32 Node = W->AdoptNode(C, INDEX_NONE, Id);
			if (Node < 0) { C->DestroyComponent(); continue; }
			FS47Interactable I; I.Id = Id; I.Object = W->ObjAt(Node); I.Range = S47NpcTalk::TalkRange;
			// (SISTERS-20261124: the waitress's prompt is the name of the sister on shift)
			I.Label = [Role, Label] { const FBody* B = Bodies.Find(Role); return B && B->bLive && S47NpcTalk::On() ? (Role == TEXT("waitress") ? FString(S47TownDay::SisterName(S47TownDay::NightSister())) : Label) : FString(); };
			I.Use = [Role] { const FBody* B = Bodies.Find(Role); if (B && B->bLive && S47NpcTalk::On()) Talk(Role); };
			M->Inter->Add(I); W->MarkUsable(Node, Id);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision); // (MarkUsable turns a box's query on: Step decides)
			FBody& B = Bodies.Add(Role); B.Box = C;
		}
		UE_LOG(LogS47NpcTalk, Display, TEXT("S47: npc talk: %d body boxes for the people who walk"), Bodies.Num());
	}

	// Where an open band's speaker is (Unreal space, at the eyes), for the view's turn.
	bool SpeakerAt(US47Main* M, const FS47TripoNpcs& Npcs, const FString& Speaker, FVector& Out)
	{
		FString Role;
		for (const S47NpcTalk::FMover& Mv : S47NpcTalk::Movers()) if (Speaker == Mv.Speaker) Role = Mv.Role;
		if (Speaker == TEXT("EARL")) Role = TEXT("earl");
		if (Speaker == TEXT("THE WOMAN")) Role = TEXT("radio_woman");
		// (SISTERS-20261124: either sister is the figure in blue)
		if (Speaker == TEXT("DARLENE") || Speaker == TEXT("MARLENE") || Speaker == TEXT("THE WAITRESS")) Role = TEXT("waitress");
		(void)M;
		const UStaticMeshComponent* C = Role.IsEmpty() ? nullptr : Npcs.Component(Role);
		if (!C || !C->GetVisibleFlag()) return false;
		double Sit = 0; S47TownDay::SitNow(Role, Sit);
		Out = C->GetComponentLocation() + FVector(0, 0, FMath::Lerp(160., 120., FMath::Clamp(Sit, 0., 1.)));
		return true;
	}
}

bool S47NpcTalk::On() { return S47NpcTalkLocal::CVarTalkOnBody.GetValueOnGameThread() != 0; }

const TArray<S47NpcTalk::FMover>& S47NpcTalk::Movers()
{
	// (WAITRESS-BLUE-20261124: FS47TripoNpcs' "waitress", the lady in blue, is the waitress; her day is S47TownDay's key "cook" and her
	// gone-ness FS47Townsfolk's "cook" as the body's own; the cook in the kitchen has no figure, no prompt and no speaker)
	static const TArray<FMover> T = {
		{ TEXT("deputy"), TEXT("deputy"), TEXT("The deputy"), TEXT("THE DEPUTY") },
		{ TEXT("waitress"), TEXT("waitress"), TEXT("Darlene"), TEXT("DARLENE") }, // (by day; Marlene at night: SISTERS-20261124)
		{ TEXT("attendant"), TEXT("attendant"), TEXT("The attendant"), TEXT("THE ATTENDANT") },
		{ TEXT("souvenir_man"), TEXT("souvenir_man"), TEXT("The shop man"), TEXT("THE SHOP MAN") },
	};
	return T;
}

FString S47NpcTalk::UseId(const FString& Role) { return TEXT("npc:") + Role; }

void S47NpcTalk::BoxAt(const FVector& Feet, double Sit, FVector& OutCentre, FVector& OutHalf)
{
	// standing: the torso and the head, 85 cm over the feet to 1.85 m (REVIEW2-20261124: no longer the legs and the full capsule width,
	// so the till, a counter or a door beside or behind a standing person stays usable); seated (the figure lowered or sitting in its
	// clip): from the seat up to a lower top, a little wider (the knees out front)
	const double S = FMath::Clamp(Sit, 0., 1.);
	const double Bottom = FMath::Lerp(85., 45., S), Top = FMath::Lerp(185., 150., S), Half = FMath::Lerp(22., 30., S);
	OutCentre = Feet + FVector(0, 0, (Bottom + Top) * .5);
	OutHalf = FVector(Half, Half, (Top - Bottom) * .5);
}

FString S47NpcTalk::HatchLabelOf(const FString& Behind, bool bNight)
{
	// the waitress behind her counter, by the name of the sister on shift; the cook (no figure) through the hatch: the hatch itself,
	// its talk narrated; nobody: no prompt
	return Behind == TEXT("waitress") ? FString(S47TownDay::SisterName(bNight)) : Behind == TEXT("cook") ? FString(TEXT("The hatch")) : FString();
}

FString S47NpcTalk::HatchLabel(const US47Main* M, const FString& Label)
{
	if (!On() || !M || !M->IsFreeform() || !S47TownDay::Active() || Label.IsEmpty()) return Label;
	const FString Behind = S47TownDay::Counter();
	return HatchLabelOf(Behind, S47TownDay::NightSister());
}

bool S47NpcTalk::AwayFromPost(const FString& Role)
{
	// (gone: the post's own empty panel says so, FS47Townsfolk::ShowAway)
	const S47NpcTalk::FMover* Mv = S47NpcTalkLocal::MoverOf(Role);
	if (Mv && FS47Townsfolk::AwayNow(Mv->Folk)) return false;
	return On() && S47TownDay::Active() && !S47TownDay::SpotNow(Role).IsEmpty() && !S47NpcTalkLocal::AtPost(Role);
}

void S47NpcTalk::Step(US47Main* M, const FS47TripoNpcs& Npcs, double Dt)
{
	using namespace S47NpcTalkLocal;
	if (!M || !M->Web || !M->Inter || !M->Web->IsLoaded()) return;
	Main = M;
	if (BuiltFor.Get() != M->Web.Get()) Build(M);
	const bool bOn = On() && M->IsFreeform() && M->Freeform && M->Freeform->Active() && S47TownDay::Active();
	for (const FMover& Mv : Movers())
	{
		FBody* B = Bodies.Find(Mv.Role);
		UStaticMeshComponent* Box = B ? B->Box.Get() : nullptr;
		if (!Box) continue;
		const UStaticMeshComponent* Body = Npcs.Component(Mv.Role);
		// drawn where the day has it (a body inside a house or a back room is not drawn), and not gone
		const bool bLive = bOn && Body && Body->GetVisibleFlag() && !FS47Townsfolk::AwayNow(Mv.Folk);
		if (bLive)
		{
			double Sit = 0; S47TownDay::SitNow(Mv.Role, Sit);
			FVector Centre, Half; BoxAt(Body->GetComponentLocation(), Sit, Centre, Half);
			Box->SetWorldLocationAndRotation(Centre, FRotator(0, Body->GetComponentRotation().Yaw, 0));
			Box->SetWorldScale3D(Half / 50.);
		}
		if (bLive != B->bCollide) { B->bCollide = bLive; Box->SetCollisionEnabled(bLive ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); }
		B->bLive = bLive;
	}
	// the talk closed (or never opened a panel): the walk goes on
	if (!Held.IsEmpty() && (!M->UI || !M->UI->Modal())) { S47TownDay::HoldForTalk(Held, false); Held.Reset(); }
	// the view turns gently to the open band's speaker, when that body is near and roughly ahead (never spun round)
	const FString Speaker = On() ? S47NpcPanel::OpenSpeaker() : FString();
	if (!Speaker.IsEmpty() && M->Player && Dt > 0)
	{
		FVector At;
		if (SpeakerAt(M, Npcs, Speaker, At))
		{
			const FVector Eye = M->Player->EyeUE();
			if (FVector::Dist(Eye, At) < 600.)
			{
				const FVector D = S47Three::ToThree(At) - S47Three::ToThree(Eye);
				const double Want = FMath::Atan2(-D.X, -D.Z); // (the walker looks along (-sin yaw, -cos yaw))
				const double Delta = FMath::FindDeltaAngleRadians(M->Player->Yaw, Want);
				if (FMath::Abs(Delta) > .03 && FMath::Abs(Delta) < FMath::DegreesToRadians(110.))
					M->Player->Yaw += FMath::Clamp(Delta * FMath::Min(1., 3. * Dt), -1.4 * Dt, 1.4 * Dt);
			}
		}
	}
}

bool S47NpcTalk::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const FString& What) { bOk &= bPass; Lines.Add(FString(bPass ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("npc talk: ") + What); };
	// For each one who walks, through two weeks of seeds and days, every half hour of the plan where the body is drawn standing or
	// seated: the box is on the body (its centre within .3 m of the feet across the ground) and holds the torso and head.
	int32 Samples = 0, Off = 0;
	FString First;
	for (const FMover& Mv : Movers())
	{
		const FString Key = FString(Mv.Role) == TEXT("waitress") ? FString(TEXT("cook")) : FString(Mv.Role);
		for (int32 Seed : { 7, 1986, 40417 })
			for (int32 Day = 0; Day < 14; ++Day)
			{
				const TArray<S47TownDay::FRow> Plan = S47TownDay::Plan(Seed, Day, Day % 7, Key);
				for (double Hour = 0; Hour < 24; Hour += .5)
				{
					const S47TownDay::FSpot* Spot = S47TownDay::Spot(S47TownDay::SpotIn(Plan, Hour));
					if (!Spot || Spot->Kind == S47TownDay::FSpot::Hidden || Spot->Kind == S47TownDay::FSpot::Away || Spot->Kind == S47TownDay::FSpot::Anchor) continue;
					const double Sit = Spot->Kind == S47TownDay::FSpot::Sit ? 1. : 0.;
					// the body's feet where the day stands it (S47TownDay::Pose: the spot's place, lowered .42 m behind a table when seated)
					const FVector Feet = S47Three::ToUE(FVector(Spot->X, 4.3 - .42 * Sit, Spot->Z));
					FVector Centre, Half; BoxAt(Feet, Sit, Centre, Half);
					const double Across = FVector::Dist2D(Centre, Feet) / 100.;
					const bool bHolds = Centre.Z - Half.Z <= Feet.Z + 90. && Centre.Z + Half.Z >= Feet.Z + 140.; // (the torso and the head: REVIEW2-20261124)
					++Samples;
					if (Across > .3 || !bHolds) { ++Off; if (First.IsEmpty()) First = FString::Printf(TEXT(" (%s at %s, %.2f h: %.2f m off)"), Mv.Folk, Spot->Id, Hour, Across); }
				}
			}
	}
	Check(Samples > 200 && Off == 0, FString::Printf(TEXT("the talk box is on the body at %d sampled times of the walkers' days, %d off%s"), Samples, Off, *First));
	// walking: the box goes where the body is, each frame (the same rule on a point along a path)
	{
		FVector Centre, Half; BoxAt(FVector(798000, 205750, 430), 0., Centre, Half);
		Check(FVector::Dist2D(Centre, FVector(798000, 205750, 430)) < 1. && Half.X * 2 >= 40 && Half.X * 2 <= 60 && TalkRange >= 2.2 && TalkRange <= 2.8,
			TEXT("on the way the box is over the feet, a torso's width (REVIEW2-20261124), answering from about 2.5 m"));
	}
	Check(Movers().Num() == 4 && UseId(TEXT("deputy")) == TEXT("npc:deputy"), TEXT("the deputy, the waitress, the attendant and the shop man each have a body box"));
	// WAITRESS-BLUE-20261124: the lady in blue is the waitress; nothing points a prompt, a label or a speaker at a cook
	{
		bool bNoCook = true;
		for (const FMover& Mv : Movers()) bNoCook &= !FString(Mv.Label).Contains(TEXT("cook")) && !FString(Mv.Speaker).Contains(TEXT("COOK"));
		const FMover* Blue = Movers().FindByPredicate([](const FMover& Mv) { return FCString::Strcmp(Mv.Role, TEXT("waitress")) == 0; });
		Check(bNoCook && Blue && FString(Blue->Label) == TEXT("Darlene") && FString(Blue->Speaker) == TEXT("DARLENE")
			&& HatchLabelOf(TEXT("waitress"), false) == TEXT("Darlene") && HatchLabelOf(TEXT("waitress"), true) == TEXT("Marlene") && HatchLabelOf(TEXT("cook"), false) == TEXT("The hatch") && HatchLabelOf(FString(), true).IsEmpty()
			&& S47TownDay::KitchenOpen(7) && S47TownDay::KitchenOpen(20.5) && !S47TownDay::KitchenOpen(5.5) && !S47TownDay::KitchenOpen(22),
			TEXT("the figure in blue is the waitress (Darlene by day, Marlene at night: prompt and speaker follow the shift); the hatch reads her name while she is behind it, The hatch for the unseen cook's narrated cup in the kitchen's hours, nothing outside them"));
	}
	// SISTERS-20261124: never both on screen. Over two weeks of seeds and days, every five minutes: the night sister is drawn only while
	// her plan has her on and the day sister is not drawn; the label follows the one drawn; and the day sister has her breaks.
	{
		int32 Both = 0, Night = 0, Breaks = 0, Days = 0; bool bLabel = true;
		for (int32 Seed : { 7, 1986, 40417 })
			for (int32 Day = 0; Day < 14; ++Day)
			{
				const TArray<S47TownDay::FRow> D = S47TownDay::Plan(Seed, Day, Day % 7, TEXT("cook")), Nt = S47TownDay::Plan(Seed, Day, Day % 7, TEXT("mesa_waitress"));
				bool bSmoke = false, bMeal = false;
				for (double H = 0; H < 24; H += 1. / 12.)
				{
					const S47TownDay::FSpot* DS = S47TownDay::Spot(S47TownDay::SpotIn(D, H));
					const bool bDayDrawn = DS && DS->Kind != S47TownDay::FSpot::Hidden && DS->Kind != S47TownDay::FSpot::Away;
					const bool bNightPlan = S47TownDay::BodyAt(TEXT("mesa_waitress"), S47TownDay::SpotIn(Nt, H));
					const bool bNight = S47TownDay::NightSisterShows(bNightPlan, bDayDrawn);
					Both += bNight && bDayDrawn; Night += bNight;
					bLabel &= FString(S47TownDay::SisterName(bNight)) == (bNight ? TEXT("Marlene") : TEXT("Darlene"));
					const FString Sp = S47TownDay::SpotIn(D, H);
					bSmoke |= H > 9.5 && H < 10.6 && Sp == TEXT("diner.back");
					bMeal |= Sp == TEXT("diner.booth");
				}
				Breaks += bSmoke && bMeal; ++Days;
			}
		Check(Both == 0 && Night > 0 && bLabel && Breaks == Days, FString::Printf(TEXT("Darlene and Marlene are never drawn at the same time (%d five-minute steps of the night shift drawn, none with the day sister), the name follows the shift, and every day has her smoke mid-morning and her meal in the booth (%d of %d)"), Night, Breaks, Days));
	}
	return bOk;
}
