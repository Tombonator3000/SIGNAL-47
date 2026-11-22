#include "S47DevFreeform.h"
#include "S47BrokeJourney.h"
#include "S47DevEvents.h"
#include "S47EconFollow.h"
#include "S47Fatigue.h"
#include "S47FieldLife.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47Happenings.h"
#include "S47Json.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Openings.h"
#include "S47Outfit.h"
#include "S47Walker.h"
#include "S47World.h"

// F10, M7 (Tom, 9 November): the loop money, motivation, upgrades, going out. What a card pays now and for what, the week's sheet
// as it stands, what the stores list has and what it waits for, the truck as stock and with its upgrades (top speed, the pull from a
// stand, the tank and the parcel, in numbers from the same rules the truck drives by), gear giving out, and the direction finder.
// Each line turns the game's own rules on (TestLiveRules), as a real game has them. -S47DevSweep=/tmp/dir
// -S47DevSweepGroup="Economy (M7)" runs the group in turn, a picture after each line.
void FS47DevFreeform::AddEconomy(FS47DevEvents& E)
{
	static const TCHAR* const Group = TEXT("Economy (M7)");
	E.AddFreeform(Group, TEXT("Money: this week's sheet so far"), TEXT("the budget, the next review and what it will ask, the array's fault tariff an antenna out, the pump's price, side money left, cards tonight"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Field) { Tell(false, TEXT("Freeform only")); return; }
		F->TestLiveRules();
		const int32 Week = (F->Day() - 1) / 7 + 1;
		const int32 Halves = FS47FreeformSession::UpkeepHalves(Week);
		Tell(true, FString::Printf(TEXT("Day %d, week %d. Budget $%d, carried $%d. Next review %s. Fault tariff $%d.%02d an antenna out (%d in service: $%d). Pump $%.2f a unit. Side money left this week $%d of $%d. Cards filed tonight %d. Repairs due $%d."),
			F->Day(), Week, F->Budget(), F->Arrears(), *F->NextReviewText(), Halves / 2, Halves % 2 * 50, F->AvailableDishCount(), F->ReviewPowerNow(), 1.0 / F->Field->FuelPerDollar(),
			F->SideLeftThisWeek(), int32(FS47FreeformSession::SideCap), F->CardsTonight(), F->RepairsDue()), 14);
	});
	E.AddFreeform(Group, TEXT("Money: what a card pays, good and sloppy"), TEXT("the base by age and the bonus for good work: on time, a clean recording, an anomaly controlled"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F) { Tell(false, TEXT("Freeform only")); return; }
		using S = FS47FreeformSession;
		Tell(true, FString::Printf(TEXT("Base $%d on its day and the next, $%d two days old, $%d three, $%d after. On top: $%d on time, $%d for a recording that reads (quality %.1f or better), $%d for an anomaly carried through its control. Good card $%d, sloppy on time $%d, sloppy late $%d (was $20 flat)."),
			S::PayAfterDays(0), S::PayAfterDays(2), S::PayAfterDays(3), S::PayAfterDays(4), S::OnTimeBonus, S::CleanBonus, S::CleanRecordQuality, S::ControlBonus,
			S::PayAfterDays(0) + S::OnTimeBonus + S::CleanBonus, S::PayAfterDays(0) + S::OnTimeBonus, S::PayAfterDays(3)), 14);
	});
	// D45-20261110: in the bands OPS SUPPLIES shows them (can buy now, coming, in hand), each with its kind
	E.AddFreeform(Group, TEXT("Stores list: can buy now, coming, in hand"), TEXT("each offer in its band on OPS SUPPLIES, with its kind, price and week"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F) { Tell(false, TEXT("Freeform only")); return; }
		TArray<FString> CanBuy, Coming, Held;
		for (const FS47KitOffer& O : FS47Openings::Defs())
		{
			const FString Waits = F->KitWaits(O.Id);
			const FString Line = FString::Printf(TEXT("%s %s $%d wk%d"), FS47Openings::Kind(O.Id), O.Id, F->KitPrice(O.Id), O.Week);
			(F->HasKit(O.Id) ? Held : Waits.IsEmpty() ? CanBuy : Coming).Add(Line);
		}
		const FString Said = FString::Printf(TEXT("Day %d. CAN BUY NOW: %s. COMING: %s. IN HAND: %s."), F->Day(), CanBuy.IsEmpty() ? TEXT("none") : *FString::Join(CanBuy, TEXT("; ")),
			Coming.IsEmpty() ? TEXT("none") : *FString::Join(Coming, TEXT("; ")), Held.IsEmpty() ? TEXT("none") : *FString::Join(Held, TEXT("; ")));
		UE_LOG(LogTemp, Display, TEXT("S47: F10 economy: stores: %s"), *Said);
		Tell(true, Said, 16);
	});
	E.AddFreeform(Group, TEXT("Truck: as it is now, against stock"), TEXT("top speed and the pull from a stand on the blacktop and on dirt, the tank and range, the parcel"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F) { Tell(false, TEXT("Freeform only")); return; }
		const FString Said = FS47Outfit::Compare(FS47Outfit::TuneFor(F));
		UE_LOG(LogTemp, Display, TEXT("S47: F10 economy: truck now: %s"), *Said);
		Tell(true, Said, 14);
	});
	E.AddFreeform(Group, TEXT("Truck: fit all four upgrades"), TEXT("tires, bed rack, auxiliary tank and engine rebuild, as if bought; drive it and see"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F) { Tell(false, TEXT("Freeform only")); return; }
		for (const TCHAR* Id : { TEXT("truck_tires"), TEXT("truck_rack"), TEXT("truck_tank"), TEXT("truck_engine") }) F->TestGiveKit(Id);
		const FString Said = FS47Outfit::Compare(FS47Outfit::TuneFor(F));
		UE_LOG(LogTemp, Display, TEXT("S47: F10 economy: truck upgraded: %s"), *Said);
		Tell(true, TEXT("Fitted. ") + Said, 14);
	});
	// JEEP2-LAMPS-20261118: the two lamp sets, each on its own, as if bought or sold back (FS47Outfit fits them at the next step)
	for (const TCHAR* Id : { TEXT("truck_lamps"), TEXT("truck_lightbar") })
	{
		const FString Kit = Id; const FS47KitOffer* O = FS47Openings::Def(Kit);
		E.AddFreeform(Group, FString::Printf(TEXT("Truck: %s on/off"), O ? O->Title : Id), TEXT("fits or removes this lamp set as if bought; it burns with the headlights"), [this, Kit]
		{
			FS47FreeformSession* F = Session();
			if (!F) { Tell(false, TEXT("Freeform only")); return; }
			const bool bHas = F->HasKit(Kit);
			if (bHas) F->TestTakeKit(Kit); else F->TestGiveKit(Kit);
			Tell(true, FString::Printf(TEXT("%s: %s. Lamp sets now %d (1 driving, 2 roof bar)."), *Kit, bHas ? TEXT("taken off") : TEXT("fitted"), FS47Outfit::LampsFor(F)), 8);
		});
	}
	E.AddFreeform(Group, TEXT("Truck: back to stock"), TEXT("the four truck upgrades taken off again"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F) { Tell(false, TEXT("Freeform only")); return; }
		for (const TCHAR* Id : { TEXT("truck_tires"), TEXT("truck_rack"), TEXT("truck_tank"), TEXT("truck_engine") }) F->TestTakeKit(Id);
		Tell(true, TEXT("Stock again. ") + FS47Outfit::Compare(FS47Outfit::TuneFor(F)), 10);
	});
	// D45-20261110 (D45-29): the alien bobblehead on the dash: where it sits, how its head stands, and a shove to see it wobble
	// (from the driver's seat it is on the pad to the right of the compass). Without the imported meshes: says so.
	E.AddFreeform(Group, TEXT("Truck: the dashboard bobblehead"), TEXT("where it sits and how its head stands, and a shove to its head; sit in the truck to see it wobble"), [this]
	{
		FS47Truck* T = M->World ? M->World->TruckHere() : nullptr;
		if (!T && M->World) T = M->World->SaroTruck();
		FS47Bobblehead* B = T ? T->Bobblehead() : nullptr;
		if (!B) { Tell(false, T ? TEXT("No bobblehead on this truck: import it (Tools/alienbubblehead/import_assets.sh), Jeep cab only") : TEXT("No truck here"), 10); return; }
		B->Spring.Kick(2.5, 1.5);
		TArray<FString> Lines;
		const bool bOk = B->Audit(Lines, false, true);
		UE_LOG(LogTemp, Display, TEXT("S47: F10 truck bobblehead: %s %s"), *B->Describe(), *FString::Join(Lines, TEXT("; ")));
		Tell(true, (bOk ? FString() : FString(TEXT("CHECK FAILED (see the log). "))) + B->Describe(), 12);
	});
	E.AddFreeform(Group, TEXT("Gear gives out: the flashlight"), TEXT("as if close to something: the lamp's cell cooks, and $4 goes on the next sheet"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F) { Tell(false, TEXT("Freeform only")); return; }
		F->TestLiveRules();
		if (M->Night && M->Night->Flashlight) { M->Night->Flashlight->SetBattery(0); M->Night->Flashlight->bOn = false; }
		F->BreakGear(TEXT("flashlight"), 4);
		Tell(true, FString::Printf(TEXT("The flashlight died; repairs due $%d. The next review: %s."), F->RepairsDue(), *F->NextReviewText()), 10);
	});
	E.AddFreeform(Group, TEXT("Direction finder: a bearing now"), TEXT("the loop on the cab, given and read at once (in the cab, at night, with something out there)"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Outfit) { Tell(false, TEXT("Freeform only")); return; }
		F->TestGiveKit(TEXT("rdf"));
		F->Outfit->DevRdfNow();
		Tell(true, M->World && M->World->bDriving ? TEXT("The loop is read now: a bearing comes up if something keys the band within 3 km.") : TEXT("Given. It reads only in the cab, at night."), 8);
	});
	// GAMEPLAY-03 (S47BrokeJourney.h): the broke journey's start in the game as it stands, to play it by hand; -S47BrokeJourneyTest plays
	// it through and logs every game minute and dollar. The clock to 17:00 (forward, as the other lines move it), the budget spent to $0
	// (the requisition as it stands), the relays and donors out of stock, a burnt relay at the next ordinary antenna, the Jeep stuck in
	// the mud 9.5 m east of the stock tank and the operator at its rack. The game's own rules from here (TestLiveRules), as this group has.
	E.AddFreeform(Group, TEXT("Broke journey (GAMEPLAY-03)"), TEXT("17:00, the budget at $0, no relay in stock, a burnt relay at the next antenna, the truck stuck in the mud by the stock tank and you at its rack; the plan in the log"), [this]
	{
		FS47FreeformSession* F = Session();
		if (!F || !F->Field || !F->Care || !F->Happenings || !M->World) { Tell(false, TEXT("Freeform only")); return; }
		F->TestLiveRules();
		if (!F->Field->HasArrayFault() && !F->PowerFault()) F->Field->TriggerServiceFault(false, F->Field->NextServiceDish());
		ToLandPlace(TEXT("tank"), 12, S47BrokeJourney::StartHour, 18.9, [this](double WorldX, double WorldZ)
		{
			FS47FreeformSession* G = Session();
			if (!G || !G->Field || !G->Care || !G->Happenings || !M->World || !M->Player) { Tell(false, TEXT("Freeform only")); return; }
			const FVector Road = S47Legs::ORIGINS(TEXT("road"));
			FVector T3 = FVector::ZeroVector;
			if (!G->Happenings->DevWorldOf(WorldX - Road.X + S47BrokeJourney::TruckOffX, WorldZ - Road.Z + S47BrokeJourney::TruckOffZ, T3)) { Tell(false, TEXT("no ground for the truck by the stock tank")); return; }
			auto Pose = S47J::New();
			S47J::Set(Pose, TEXT("at"), FString(TEXT("diner"))); S47J::Set(Pose, TEXT("x"), T3.X); S47J::Set(Pose, TEXT("y"), T3.Y); S47J::Set(Pose, TEXT("z"), T3.Z); S47J::Set(Pose, TEXT("h"), -UE_DOUBLE_PI / 2);
			M->World->PlaceTruck(TEXT("diner"), Pose);
			M->Player->Place(T3.X - S47BrokeJourney::BehindM, T3.Z, -UE_DOUBLE_PI / 2);
			G->Care->TestStick();
			int32 Relays = 0;
			for (const TCHAR* Id : { TEXT("relay"), TEXT("donor"), TEXT("recorder_donor") })
			{
				const bool bRelay = FCString::Strcmp(Id, TEXT("relay")) == 0;
				while (G->Field->InventoryCount(Id) > 0 && G->Field->Consume(Id)) { if (bRelay) ++Relays; }
			}
			const int32 Had = G->Budget();
			if (Had > 0) G->Spend(Had);
			const int32 Pay = FS47FreeformSession::PayAfterDays(0) + FS47FreeformSession::OnTimeBonus + FS47FreeformSession::CleanBonus;
			const int32 Relay = FS47FreeformWorld::ShopPrice(TEXT("relay"));
			const int32 Write = S47EconFollow::CardTime() ? S47EconFollow::CardMinutes : 0;
			for (const FString& Line : S47BrokeJourney::Plan(G->Debt(), Pay, Relay, G->Care->DigTime(), Write)) UE_LOG(LogTemp, Display, TEXT("S47: F10 broke journey plan: %s"), *Line);
			const int32 Secs = int32(FMath::Fmod(FMath::Max(0., G->Clock()), 86400.));
			Tell(true, FString::Printf(TEXT("Broke journey, day %d %02d:%02d: $%d spent to $0 (requisition $%d), %d relay%s out of stock, the command relay burnt at %s, the truck stuck in the %s by the stock tank and you at its rack. Dig out (%.0f min; the winch is $%d at OPS), home, OPS cards from 19:00 ($%d a good one, %d min to write up), Caliche for the relay ($%d; after 20:00 the emergency requisition), home, GARAGE RECEIVING, the antenna. The plan is in the log."),
				G->Day(), Secs / 3600, (Secs / 60) % 60, Had, G->Debt(), Relays, Relays == 1 ? TEXT("") : TEXT("s"), G->Field->HasArrayFault() ? *G->Field->ServiceDishId() : TEXT("(no antenna: a fault was already open or the power is out)"),
				S47EconFollow::Winch() ? TEXT("mud") : TEXT("sand-free ground (s47.econ.FollowWinch 0)"), G->Care->DigTime(), G->KitPrice(TEXT("truck_winch")), Pay, Write, Relay), 16);
		});
	});
}
