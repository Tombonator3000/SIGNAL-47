#include "S47MidnightCounter.h"
#include "S47MidnightRetail.h"
#include "S47MidnightReview.h"
#include "S47MidnightTraffic.h"
#include "S47MidnightLocals40.h" // LOCALS40

#include "Math/RandomStream.h"
#include "Algo/Count.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ScopeExit.h"

namespace
{
	struct FAccount
	{
		const TCHAR* Name;
		const TCHAR* Birth;
		const TCHAR* Account;
		const TCHAR* Tag;
		const TCHAR* Dispatch;
		const TCHAR* Docket;
		const TCHAR* Arrival;
		const TCHAR* Clothes;
		const TCHAR* Face;
	};

	// Order also selects the local customer's existing Caliche character rig.
	const FAccount Accounts[] = {
		{TEXT("Ben Aragon"), TEXT("14 FEB 1948"), TEXT("C-118"), TEXT("17"), TEXT("the county tire shed"), TEXT("four retreads"), TEXT("Could I have a second bag? Last one tore on the walk back."), TEXT("green mechanic's coveralls"), TEXT("wavy brown hair folded over the forehead")},
		{TEXT("Leon Perea"), TEXT("09 JUN 1942"), TEXT("C-263"), TEXT("28"), TEXT("the sheriff's motor pool"), TEXT("a radio fuse"), TEXT("Leave the change on the counter. I've got oil on both hands."), TEXT("brown deputy uniform"), TEXT("short dark hair swept to one side, square jaw")},
		{TEXT("Walt Maddox"), TEXT("28 AUG 1938"), TEXT("C-471"), TEXT("36"), TEXT("the AM transmitter gate"), TEXT("a reel of ground wire"), TEXT("Got the ball game on? Lost the station halfway up the hill."), TEXT("brown jacket over a striped shirt"), TEXT("swept-back grey hair, long narrow face")},
		{TEXT("Ruth Velez"), TEXT("02 MAY 1955"), TEXT("C-529"), TEXT("41"), TEXT("the east survey line"), TEXT("six survey stakes"), TEXT("Put the receipt on top. Everything in my truck is covered in chalk."), TEXT("open cardigan over a light blouse"), TEXT("dark hair pinned up with loose side curls")},
		{TEXT("Jesse Luna"), TEXT("16 SEP 1951"), TEXT("C-654"), TEXT("52"), TEXT("the Baca windmill"), TEXT("two drive belts"), TEXT("Heard gravel under my tires all the way here. Road's been paved ten years."), TEXT("blue button-down shirt and tan trousers"), TEXT("short grey hair, thick moustache")},
		{TEXT("Inez Chavez"), TEXT("03 MAR 1956"), TEXT("C-712"), TEXT("63"), TEXT("the telephone exchange"), TEXT("a test handset"), TEXT("Lights were on in the exchange when I left. Nobody else has a key."), TEXT("striped wrap over a long dress"), TEXT("silver hair gathered back, centre part")},
		{TEXT("Roy Bell"), TEXT("21 NOV 1939"), TEXT("C-835"), TEXT("74"), TEXT("the rock shop loading bay"), TEXT("a crate of geodes"), TEXT("Coffee smells good from the door. Tastes better out of my old cup."), TEXT("light Western shirt and blue jeans"), TEXT("short dark curls above the brow")},
		{TEXT("Lena Soto"), TEXT("30 JUL 1960"), TEXT("C-946"), TEXT("85"), TEXT("the Mesa Diner kitchen"), TEXT("a box of pie tins"), TEXT("Haven't sat down since supper. Mind if I lean on the counter?"), TEXT("blue diner dress with a white apron"), TEXT("auburn fringe with loose wisps at the temples")}
	};

	// The dated signature card is retained by the county, independently of the fuel card.
	const bool SignsLeft[] = {false, true, true, false, true, false, false, true};
	static_assert(UE_ARRAY_COUNT(SignsLeft) == UE_ARRAY_COUNT(Accounts));
	const TCHAR* const FaceReplies[] = {
		TEXT("Wind gets in my hair every time I open the tow truck window."),
		TEXT("Lost my cap at the wash this morning. I'd have worn it for the photo."),
		TEXT("Hair went grey before I ever started climbing those towers."),
		TEXT("Pins are all that keep my hair out of the survey sight."),
		TEXT("Wife says she married the moustache. Guess I'm keeping it."),
		TEXT("I've worn that middle part since they took my first exchange photo."),
		TEXT("My mother swore the curls would straighten out. Still waiting."),
		TEXT("Cut my fringe myself after the supper shift. Is it that crooked?")
	};
	const TCHAR* const ClothesReplies[] = {
		TEXT("Wear these coveralls every shift. Pennies keep disappearing into the lining."),
		TEXT("It's the county uniform. Laundry pressed the star right into my shirt last week."),
		TEXT("This old jacket blocks the wind up on the tower."),
		TEXT("It's a cardigan. I need the pockets for my chalk."),
		TEXT("Blue shirt for feeders, clean shirt for church. Today's a feeder day."),
		TEXT("Mama gave me this wrap. That switch room gets cold at night."),
		TEXT("Only Western shirt I've got with all its snaps."),
		TEXT("The diner bought the dress. The apron was my own.")
	};
	static_assert(UE_ARRAY_COUNT(FaceReplies) == UE_ARRAY_COUNT(Accounts) && UE_ARRAY_COUNT(ClothesReplies) == UE_ARRAY_COUNT(Accounts));

	// Each mismatch has an independent source the clerk can cross-check in dispatch.
	enum EDetail : uint8 { Birth = 1, Tag = 2, Route = 4, Docket = 8 };
	const uint8 WithCopiedTag[] = {Tag | Docket, Tag | Birth, Tag | Route};
	const uint8 WithMatchingTag[] = {Birth | Route, Route | Docket, Birth | Docket};
	const TCHAR* const Shapes[] = {TEXT("round"), TEXT("square"), TEXT("diamond"), TEXT("oblong")};

	constexpr ES47Product FeaturedGoods[] = {
		ES47Product::SparkPlug, ES47Product::OrangeSoda, ES47Product::MintGum, ES47Product::SunflowerSeeds
	};

	FString TillAmount(int32 Cents)
	{
		return FString::Printf(TEXT("$%d.%02d"), Cents / 100, Cents % 100);
	}

	TAutoConsoleVariable<int32> CVarCopyRamp(TEXT("s47.caliche.CopyRamp"), 1,
		TEXT("Caliche Night Shift: copies grow more skilled over the contract. Nights 1-6 keep the d312 roster; from night 7 the clothes tell is gone, ")
		TEXT("from night 9 the door tell is gone too and three to four copies come. 0 = d312 roster every night."));
	TAutoConsoleVariable<int32> CVarLocalPatience(TEXT("s47.caliche.LocalPatience"), 1,
		TEXT("Caliche Night Shift: a local asked more than four different questions sighs, puts back the display extra and leaves a sour note; ")
		TEXT("a copy answers everything calmly. Counted in questions, not seconds. 0 = d312."));

	struct FCopyPlan
	{
		int32 Min = 2, Max = 4;
		bool bClothesTell = true, bTurnTell = true;
	};
	// One RandRange draw either way, so nights one to six stay bit-identical to d312 with the ramp on.
	FCopyPlan CopyPlan(int32 ShiftNumber, bool bRamp)
	{
		FCopyPlan Plan;
		Plan.Max = ShiftNumber == 1 ? 3 : 4;
		if (!bRamp) return Plan;
		Plan.Min = ShiftNumber >= 9 ? 3 : 2;
		Plan.bClothesTell = ShiftNumber < 7;
		Plan.bTurnTell = ShiftNumber < 9;
		return Plan;
	}
	// More than this many different questions tries a local's patience. A copy never tires.
	constexpr int32 PatienceLimit = 4;

	// LOCALS40 (s47.caliche.Locals40): forty accounts. 0-7 are the table above, unchanged; 8-39 come from S47MidnightLocals40.
	// Every lookup by index takes all forty (a saved card may name a new local with the switch since turned off); the roster and the
	// county index take S47MidnightLocals40::Active() (eight with the switch off).
	namespace L40 = S47MidnightLocals40;
	static_assert(UE_ARRAY_COUNT(Accounts) == L40::OldCount);
	constexpr int32 AllAccounts = L40::Count;
	const FAccount& Acc(int32 Index)
	{
		static const TArray<FAccount> All = []
		{
			TArray<FAccount> Out;
			for (const FAccount& Own : Accounts) Out.Add(Own);
			for (int32 I = L40::OldCount; I < L40::Count; ++I)
			{
				const L40::FPerson& P = *L40::Person(I);
				Out.Add({P.Name, P.Birth, P.Account, P.Tag, P.Dispatch, P.Docket, P.Arrival, L40::FiledClothes(I), L40::FiledFace(I)});
			}
			return Out;
		}();
		return All[FMath::Clamp(Index, 0, All.Num() - 1)];
	}
	bool SignsLeftOf(int32 Index)
	{
		if (const L40::FPerson* P = L40::Person(Index)) return P->bSignsLeft;
		return SignsLeft[FMath::Clamp(Index, 0, L40::OldCount - 1)];
	}
	const TCHAR* FaceReplyOf(int32 Index)
	{
		if (const L40::FPerson* P = L40::Person(Index)) return P->FaceReply;
		return FaceReplies[FMath::Clamp(Index, 0, L40::OldCount - 1)];
	}
	const TCHAR* ClothesReplyOf(int32 Index)
	{
		if (const L40::FPerson* P = L40::Person(Index)) return P->ClothesReply;
		return ClothesReplies[FMath::Clamp(Index, 0, L40::OldCount - 1)];
	}
	// What the county file says and what the clerk sees, in the forty's wording (the eight's own clothes and face, the parts after).
	FString FortyClothes(int32 Look)
	{
		const int32 Owner = L40::LookAccount(Look);
		return L40::ClothesText(Look, Owner < L40::OldCount ? Accounts[FMath::Max(0, Owner)].Clothes : nullptr);
	}
	FString FortyFace(int32 Look)
	{
		const int32 Owner = L40::LookAccount(Look);
		return L40::FaceText(Look, Owner < L40::OldCount ? Accounts[FMath::Max(0, Owner)].Face : nullptr);
	}
}

void FS47MidnightCounter::Start(int32 Seed, int32 ShiftNumber, const TArray<FString>& PriorClosed, int32 Attempt)
{
	const bool bCopyRamp = CVarCopyRamp.GetValueOnAnyThread() != 0;
	if (Attempt <= 0)
	{
		StartRoster(Seed, ShiftNumber, PriorClosed, bCopyRamp);
		return;
	}
	// G-12 (s47.caliche.RetryReshuffle): attempt 0 is the contract seed. Each later attempt mixes its number into the seed and
	// draws again with the next salt until the roster differs from the previous attempt's, so a retry never replays the same night.
	StartRoster(Seed, ShiftNumber, PriorClosed, bCopyRamp, true);
	FString Previous = RosterKey();
	const int32 Last = FMath::Min(Attempt, MaxAttempt);
	int32 Drawn = Seed;
	for (int32 Try = 1; Try <= Last; ++Try)
	{
		for (int32 Salt = 0; Salt < 16; ++Salt)
		{
			Drawn = RetrySeed(Seed, Try, Salt);
			StartRoster(Drawn, ShiftNumber, PriorClosed, bCopyRamp, true);
			if (RosterKey() != Previous) break;
		}
		Previous = RosterKey();
	}
	// Every draw above is quiet; the roster kept is drawn once more aloud so the copy-ramp line is logged once per night.
	if (bCopyRamp && ShiftNumber >= 7) StartRoster(Drawn, ShiftNumber, PriorClosed, bCopyRamp);
}

int32 FS47MidnightCounter::RetrySeed(int32 Seed, int32 Attempt, int32 Salt)
{
	return static_cast<int32>(HashCombineFast(GetTypeHash(Seed), GetTypeHash(0x52650000u + uint32(Attempt) * 16u + uint32(Salt))));
}

FString FS47MidnightCounter::RosterKey() const
{
	// Who comes, in which order, which of them are copies and which mismatches and tells they carry.
	TArray<FString> Parts;
	for (const FTicket& Visit : Tickets)
		Parts.Add(FString::Printf(TEXT("%d.%d.%d%d%d"), Visit.AccountIndex, Visit.Discrepancies, Visit.CopyIndex, Visit.bSwappedClothes, Visit.bWrongTurn)
			+ (bForty ? FString::Printf(TEXT("w%d"), Visit.Wrong) : FString())); // LOCALS40
	return FString::Join(Parts, TEXT(" "));
}

void FS47MidnightCounter::StartRoster(int32 Seed, int32 ShiftNumber, const TArray<FString>& PriorClosed, bool bCopyRamp, bool bQuiet)
{
	*this = FS47MidnightCounter();
	bForty = L40::On(); // LOCALS40: read once per night; the county index follows the night, not the live switch
	if (!bQuiet) L40::LatchNight(bForty);
	const int32 Roster = bForty ? L40::Count : UE_ARRAY_COUNT(Accounts);
	DutyDate += FTimespan::FromDays(FMath::Clamp(ShiftNumber, 1, 1000000) - 1);
	Closed = PriorClosed;
	bDinerNight = ShiftNumber == 2;
	FRandomStream Random(static_cast<int32>(HashCombineFast(GetTypeHash(Seed), GetTypeHash(ShiftNumber))));
	TArray<int32> People;
	for (int32 I = 0; I < Roster; ++I)
	{
		People.Add(I);
	}
	for (int32 I = 0; I < CustomersPerShift; ++I)
	{
		People.Swap(I, Random.RandRange(I, People.Num() - 1));
		FTicket& Ticket = Tickets.AddDefaulted_GetRef();
		Ticket.bPaperPermit = ShiftNumber >= 4 && ShiftNumber % 4 == 0 && I == ((ShiftNumber/4-1) % CustomersPerShift);
		Ticket.AccountIndex = People[I];
		// A swapped key must have a different silhouette even when its engraved number is hard to read.
		TArray<int32> OtherShapes;
		for (int32 J = 0; J < Roster; ++J)
		{
			if (J % UE_ARRAY_COUNT(Shapes) != People[I] % UE_ARRAY_COUNT(Shapes)) OtherShapes.Add(J);
		}
		Ticket.CopyIndex = OtherShapes[Random.RandRange(0, OtherShapes.Num() - 1)];
		const int32 Count = Random.RandRange(2, MaxBasketSize);
		for (int32 J = 0; J < Count; ++J)
		{
			ES47Product Product = S47Products::Decode(Random.RandRange(0, int32(ES47Product::SparkPlug)-1));
			while (Ticket.Contains(Product))
			{
				Product = S47Products::Decode((int32(Product)+1) % int32(ES47Product::SparkPlug));
			}
			Ticket.Lines.Add({Product});
		}
		// The fourth basket has a county supply slot. Keep the original roster RNG and stocked rows.
		if (I % 2 == 1)
		{
			FS47CheckoutLine* Special = Ticket.Lines.FindByPredicate([](const FS47CheckoutLine& Line)
			{
				return S47Products::StockRow(Line.Product) == INDEX_NONE;
			});
			const int32 ShiftIndex = FMath::Max(1, ShiftNumber) - 1;
			if (Special) Special->Product = I == 3
				? S47Products::CountySupplies[ShiftIndex % UE_ARRAY_COUNT(S47Products::CountySupplies)]
				: FeaturedGoods[(ShiftIndex % UE_ARRAY_COUNT(FeaturedGoods) + I / 2) % UE_ARRAY_COUNT(FeaturedGoods)];
		}
	}

	// First night opens on an ordinary transaction. Aliens can wear any customer's face.
	const int32 FirstPossible = ShiftNumber == 1 ? 1 : 0;
	TArray<int32> AvailableSlots;
	for (int32 I = FirstPossible; I < CustomersPerShift; ++I)
	{
		AvailableSlots.Add(I);
	}
	const FCopyPlan Plan = CopyPlan(ShiftNumber, bCopyRamp);
	const int32 Intruders = Random.RandRange(Plan.Min, Plan.Max);
	if (bCopyRamp && ShiftNumber >= 7 && !bQuiet)
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: copy ramp night=%d copies=%d clothesTell=%d turnTell=%d"),
			ShiftNumber, Intruders, Plan.bClothesTell, Plan.bTurnTell);
	int32 FirstCopySlot = INDEX_NONE;
	for (int32 I = 0; I < Intruders; ++I)
	{
		const int32 Pick = Random.RandRange(0, AvailableSlots.Num() - 1);
		if (I == 0) FirstCopySlot = AvailableSlots[Pick];
		// Include one forged tag and one authentic tag carried by an impostor each night.
		const bool bCopiedTag = I == 0 || (I > 1 && Random.RandRange(0, 1) != 0);
		const int32 Detail = Random.RandRange(0, UE_ARRAY_COUNT(WithCopiedTag) - 1);
		FTicket& Copy = Tickets[AvailableSlots[Pick]];
		Copy.Discrepancies = bCopiedTag ? WithCopiedTag[Detail] : WithMatchingTag[Detail];
		Copy.bSwappedClothes = I == 0 && Plan.bClothesTell;
		Copy.bWrongTurn = I == 1 && Plan.bTurnTell;
		AvailableSlots.RemoveAtSwap(Pick);
	}
	// Without visible tells the UV lamp becomes the clerk's tool: at least one copy carries a reprinted birth line.
	if (!Plan.bTurnTell && FirstCopySlot != INDEX_NONE
		&& !Tickets.ContainsByPredicate([](const FTicket& Visit) { return (Visit.Discrepancies & Birth) != 0; }))
		Tickets[FirstCopySlot].Discrepancies = Tag | Birth;
	// The night-two clipping concerns a specific supper shift. Reserve one of the existing
	// copied identities for the diner worker and retain the usual number and kinds of copies.
	if (bDinerNight)
	{
		const int32 Scheduled = Random.RandRange(2,4);
		FTicket& Diner = Tickets[Scheduled];
		if (!Diner.Discrepancies)
		{
			const int32 Donor = Tickets.IndexOfByPredicate([](const FTicket& T) { return T.Discrepancies != 0; });
			Swap(Diner.Discrepancies,Tickets[Donor].Discrepancies);
			Swap(Diner.bSwappedClothes,Tickets[Donor].bSwappedClothes);
			Swap(Diner.bWrongTurn,Tickets[Donor].bWrongTurn);
		}
		constexpr int32 DinerAccount = 7; // Lena Soto, the kitchen worker on the county roll.
		People.Swap(Scheduled,People.Find(DinerAccount));
		Diner.bDinerVisitor = true;
	}
	// Keep living drivers in the legitimate slots. A closed identity can still be copied by a visitor.
	for (int32 I = 0; I < Tickets.Num() && !Closed.IsEmpty(); ++I)
	{
		if (Tickets[I].Discrepancies || !IsDeceased(People[I])) continue;
		int32 Donor = INDEX_NONE;
		for (int32 Slot = 0; Slot < People.Num(); ++Slot)
		{
			if (IsDeceased(People[Slot]) || (Tickets.IsValidIndex(Slot) && (!Tickets[Slot].Discrepancies || Tickets[Slot].bDinerVisitor))) continue;
			Donor = Slot;
			break;
		}
		if (Donor != INDEX_NONE) People.Swap(I, Donor);
		else Tickets[I].Discrepancies = WithMatchingTag[Random.RandRange(0, UE_ARRAY_COUNT(WithMatchingTag)-1)];
	}
	for (int32 I = 0; I < Tickets.Num(); ++I)
	{
		FTicket& Ticket = Tickets[I];
		Ticket.AccountIndex = People[I];
		if (Ticket.CopyIndex % UE_ARRAY_COUNT(Shapes) == Ticket.AccountIndex % UE_ARRAY_COUNT(Shapes))
			Ticket.CopyIndex = (Ticket.AccountIndex+1) % Roster;
		// LOCALS40: the copy's clothes tell is the real recipe with one part wrong (coarse early, fine later), drawn apart from the roster.
		if (bForty && Ticket.bSwappedClothes)
			Ticket.Wrong = uint8(L40::WrongFor(L40::Recipe(Ticket.AccountIndex), ShiftNumber,
				HashCombineFast(GetTypeHash(Seed), GetTypeHash(uint32(ShiftNumber) * 64u + uint32(I) + 0x4C400000u))));
	}
	if (ShiftNumber > 1)
	{
		// Receipt status is assigned separately from the customer identity.
		const int32 Unpaid = Random.RandRange(0, CustomersPerShift - 1);
		const int32 Paid = (Unpaid + Random.RandRange(1, CustomersPerShift - 1)) % CustomersPerShift;
		Tickets[Unpaid].Packet = ES47MapPacket::WithoutReceipt;
		Tickets[Paid].Packet = ES47MapPacket::WithReceipt;
	}
	for (const FTicket& Ticket : Tickets)
	{
		if (Ticket.Discrepancies == 0)
		{
			for (const FS47CheckoutLine& Line : Ticket.Lines)
			{
				TargetCents += S47Products::Get(Line.Product).Cents;
			}
		}
	}
	// Round the target down: a printed whole-dollar goal does not disclose a person's subtotal.
	TargetCents = FMath::Max(100, TargetCents / 100 * 100);
}

bool FS47MidnightCounter::BeginCustomer()
{
	if (bAtCounter || !Tickets.IsValidIndex(TicketsClosed))
	{
		return false;
	}
	bAtCounter = true;
	bReadCard = false;
	DriverChecks.Reset();
	QuestionOnFile.Reset();
	ShownPhoto = INDEX_NONE;
	PendingStatement.Reset();
	PatienceCue.Reset();
	PutBackRows = 0;
	bUsedFile = false;
	SubtotalCents = 0;
	LastDetail = FString::Printf(TEXT("\"%s\""), Acc(Appearance()).Arrival);
	if (RemembersRefusal()) // LOCALS40: a local turned away on a signed night says so; a copy wearing the face does not know
	{
		LastDetail = FString::Printf(TEXT("\"%s\""), L40::RememberLine());
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: locals40 remembers account=%d ticket=%d"), Appearance(), TicketsClosed + 1);
	}
	return true;
}

int32 FS47MidnightCounter::Appearance() const
{
	return bAtCounter ? Tickets[TicketsClosed].AccountIndex : INDEX_NONE;
}

int32 FS47MidnightCounter::ObservedAppearance() const
{
	if (!bAtCounter) return INDEX_NONE;
	const FTicket& Ticket = Tickets[TicketsClosed];
	// LOCALS40: the forty's clothes tell is the owner's look with one part wrong (a look code past 39), not another body.
	if (Ticket.bSwappedClothes && bForty) return L40::LookCode(Ticket.AccountIndex, L40::EWrong(Ticket.Wrong));
	return Ticket.bSwappedClothes ? Ticket.CopyIndex : Ticket.AccountIndex;
}

bool FS47MidnightCounter::TurnsAwayFromDoor() const
{
	return bAtCounter && Tickets[TicketsClosed].bWrongTurn;
}

int32 FS47MidnightCounter::ObservedTagIndex() const
{
	if (!bAtCounter) return INDEX_NONE;
	const FTicket& Ticket = Tickets[TicketsClosed];
	return (Ticket.Discrepancies & Tag) ? Ticket.CopyIndex : Ticket.AccountIndex;
}

FString FS47MidnightCounter::TagShape(int32 TagIndex)
{
	if (TagIndex < 0 || TagIndex >= AllAccounts) return {};
	return Shapes[TagIndex % UE_ARRAY_COUNT(Shapes)];
}

FString FS47MidnightCounter::TagStamp(int32 TagIndex)
{
	if (TagIndex < 0 || TagIndex >= AllAccounts) return {};
	return Acc(TagIndex).Tag;
}

void FS47MidnightCounter::VisitGroceryDisplay(const FS47MidnightReview& Shop)
{
	if (!HasCustomer() || BaggedCount()) return;
	auto& Ticket=Tickets[TicketsClosed];
	if (!Ticket.ShopComment.IsEmpty()) return;
	Ticket.ShopComment=Shop.Comment();
	if (Ticket.Lines.Num()!=2 || Shop.StarsInTenths()<40) return;

	// The three-counter-item limit is physical. Leave enough units for all later printed orders
	// before using a displayed item for a discretionary purchase.
	ES47Product BestProduct=ES47Product::None;
	int32 BestShelfCount=0;
	for (ES47Product Id : {ES47Product::Crackers, ES47Product::Batteries, ES47Product::Cola})
	{
		const int32 Row=S47Products::StockRow(Id);
		if (Shop.Shelf[Row]<=BestShelfCount || Ticket.Contains(Id)) continue;
		int32 Reserved=0;
		for (int32 Future=TicketsClosed+1; Future<Tickets.Num(); ++Future)
			if (Tickets[Future].Contains(Id)) ++Reserved;
		if (Shop.Shelf[Row]+Shop.Reserve[Row]<=Reserved) continue;
		BestShelfCount=Shop.Shelf[Row];
		BestProduct=Id;
	}
	if (BestProduct==ES47Product::None) return;
	Ticket.DisplayExtra=BestProduct;
	Ticket.Lines.Add({BestProduct});
}

FString FS47MidnightCounter::ExtraFromDisplay() const
{
	if (!HasCustomer()) return {};
	const FTicket& Ticket=Tickets[TicketsClosed];
	if (Ticket.DisplayExtra==ES47Product::None || !Ticket.Contains(Ticket.DisplayExtra)) return {};
	return FString::Printf(TEXT("Saw the sign and stopped to browse. I'll take the %s as well."),S47Products::Get(Ticket.DisplayExtra).Name);
}

FString FS47MidnightCounter::LastShopReview() const
{
	if (!Tickets.IsValidIndex(TicketsClosed-1)) return {};
	const FTicket& Ticket=Tickets[TicketsClosed-1];
	if (Ticket.ShopComment.IsEmpty() && !Ticket.bImpatient) return {};
	if (!Ticket.bServed && Ticket.DisplayExtra==ES47Product::None && !Ticket.bImpatient) return {};
	FString Result=FString::Printf(TEXT("Visit %d   /   %s"),TicketsClosed,Acc(Ticket.AccountIndex).Name);
	if (Ticket.bServed && !Ticket.ShopComment.IsEmpty()) Result+=TEXT("   /   ")+Ticket.ShopComment;
	if (Ticket.DisplayExtra!=ES47Product::None)
	{
		const auto& Product=S47Products::Get(Ticket.DisplayExtra);
		const bool InBag=Ticket.Contains(Ticket.DisplayExtra);
		const FString Outcome=Ticket.bExtraPutBack ? TEXT("Put back during the questioning. No charge.")
			: !InBag ? TEXT("Unavailable at pickup. No charge.") : !Ticket.bServed ? TEXT("Sale declined. No charge.")
			: FString::Printf(TEXT("%s paid at the register."),*TillAmount(Product.Cents));
		Result+=FString::Printf(TEXT("   Extra from display: %s. %s"),Product.Name,*Outcome);
	}
	if (Ticket.bImpatient)
		Result+=TEXT("   Note left on the counter: \"Twenty questions for a bag of groceries. Next time I shop in town.\"");
	return Result;
}

TConstArrayView<FS47CheckoutLine> FS47MidnightCounter::Basket() const
{
	return bAtCounter ? MakeArrayView(Tickets[TicketsClosed].Lines) : TConstArrayView<FS47CheckoutLine>();
}
int32 FS47MidnightCounter::BaggedCount() const
{
	return Algo::CountIf(Basket(),[](const FS47CheckoutLine& Line) { return Line.bBagged; });
}
int32 FS47MidnightCounter::NextSlot() const
{
	return Basket().IndexOfByPredicate([](const FS47CheckoutLine& Line) { return !Line.bBagged; });
}
ES47Product FS47MidnightCounter::ProductOnTicket(int32 Slot) const
{
	const auto Lines=Basket();
	return Lines.IsValidIndex(Slot) ? Lines[Slot].Product : ES47Product::None;
}
ES47Product FS47MidnightCounter::ProductAtSlot(int32 Slot) const
{
	const auto Lines=Basket();
	return Lines.IsValidIndex(Slot) && !Lines[Slot].bBagged ? Lines[Slot].Product : ES47Product::None;
}

FString FS47MidnightCounter::ProductNameAtSlot(int32 Slot) const
{
	const ES47Product Product = ProductAtSlot(Slot);
	return Product == ES47Product::None ? FString() : FString(S47Products::Get(Product).Name);
}

bool FS47MidnightCounter::ScanSlot(int32 Slot)
{
	const ES47Product Index = ProductAtSlot(Slot);
	if (Index == ES47Product::None) return false;
	Tickets[TicketsClosed].Lines[Slot].bBagged = true;
	const FS47SaleProduct& Item = S47Products::Get(Index);
	SubtotalCents += Item.Cents;
	LastDetail = FString::Printf(TEXT("%s   %s   /   %d of %d bagged   /   %s"), Item.Name, *TillAmount(Item.Cents),
		BaggedCount(), BasketSize(), *TillAmount(SubtotalCents));
	return true;
}

FString FS47MidnightCounter::RegisterLines() const
{
	TArray<FString> Lines;
	for (const FS47CheckoutLine& Line:Basket())
	{
		const FS47SaleProduct& Item=S47Products::Get(Line.Product);
		Lines.Add(FString::Printf(TEXT("%-7s  %-22s  %s"),Line.bBagged ? TEXT("BAGGED") : TEXT("ON BELT"),
			Item.Name,*TillAmount(Item.Cents)));
	}
	return FString::Join(Lines,TEXT("\n"));
}

FString FS47MidnightCounter::RegisterDisplay() const
{
	return FString::Printf(TEXT("%s   %d/%d"), *TillAmount(SubtotalCents), BaggedCount(), BasketSize());
}

ES47Product FS47MidnightCounter::NextProduct() const
{
	return ProductOnTicket(NextSlot());
}

int32 FS47MidnightCounter::ShelfRequest() const
{
	int32 Rows=0;
	for (const FS47CheckoutLine& Line:Basket())
	{
		const int32 Row=S47Products::StockRow(Line.bBagged ? ES47Product::None : Line.Product);
		if (Row!=INDEX_NONE) Rows |= 1<<Row;
	}
	return Rows;
}

FString FS47MidnightCounter::RemoveProducts(int32 ProductMask)
{
	if (!bAtCounter || BaggedCount() || !ProductMask) return {};
	FTicket& Ticket=Tickets[TicketsClosed];
	TArray<FString> Missing;
	int32 Lost=0;
	Ticket.Lines.RemoveAll([&](const FS47CheckoutLine& Line)
	{
		if (Line.Product==ES47Product::None || int32(Line.Product)>=31 || !(ProductMask & (1<<int32(Line.Product)))) return false;
		Missing.Add(S47Products::Get(Line.Product).Name);
		Lost+=S47Products::Get(Line.Product).Cents;
		return true;
	});
	// Only a local's basket is in the target. The lost lines come off it in whole dollars, never below the one-dollar floor.
	if (Lost && !Ticket.Discrepancies)
	{
		ShelfShort+=Lost;
		TargetCents=FMath::Max(100,TargetCents-FMath::DivideAndRoundUp(Lost,100)*100);
	}
	return FString::Join(Missing,TEXT(", "));
}

FString FS47MidnightCounter::RemoveUnavailable(int32 MissingRows)
{
	if (!bAtCounter || BaggedCount() || !MissingRows) return {};
	auto& Lines=Tickets[TicketsClosed].Lines;
	TArray<FString> Missing;
	Lines.RemoveAll([&](const FS47CheckoutLine& Line)
	{
		const int32 Row=S47Products::StockRow(Line.Product);
		if (Row==INDEX_NONE || !(MissingRows&(1<<Row))) return false;
		Missing.Add(S47Products::Get(Line.Product).Name);
		return true;
	});
	return FString::Join(Missing,TEXT(", "));
}

ES47MapPacket FS47MidnightCounter::MapPacket() const
{
	return bAtCounter && !Tickets[TicketsClosed].bPacketHeld ? Tickets[TicketsClosed].Packet : ES47MapPacket::None;
}

FString FS47MidnightCounter::CustomerName() const
{
	return bAtCounter ? Acc(Appearance()).Name : TEXT("");
}

FString FS47MidnightCounter::Greeting() const
{
	if (DinerVisitor()) return TEXT("Do I smell like onions? I came straight from the grill at Mesa Diner.");
	if (RemembersRefusal()) return L40::RememberLine(); // LOCALS40
	return bAtCounter ? Acc(Appearance()).Arrival : FString();
}

bool FS47MidnightCounter::DinerVisitor() const
{
	return bAtCounter && Tickets[TicketsClosed].bDinerVisitor;
}

void FS47MidnightCounter::ReadDinerEdition()
{
	if (bDinerNight) bReadDinerEdition = true;
}

bool FS47MidnightCounter::DinerClaimHeard() const
{
	return DinerVisitor() && Tickets[TicketsClosed].bAskedDiner;
}

bool FS47MidnightCounter::CanChallengeDiner() const
{
	return DinerClaimHeard() && bReadDinerEdition;
}

FString FS47MidnightCounter::InterviewReply(ES47MidnightAction Action) const
{
	if (!bAtCounter) return {};
	switch (Action)
	{
	case ES47MidnightAction::CheckFace: return CustomerName() + TEXT("   ") + FaceReplyOf(Appearance()) + PatienceCue;
	case ES47MidnightAction::CheckClothes: return CustomerName() + TEXT("   ") + ClothesReplyOf(Appearance()) + PatienceCue;
	case ES47MidnightAction::AskDinerShift: case ES47MidnightAction::ShowDinerClipping:
	case ES47MidnightAction::CheckHands: case ES47MidnightAction::CheckTurn:
	case ES47MidnightAction::AskRoute: case ES47MidnightAction::AskAccount:
		return CustomerName() + TEXT("   ") + LastDetail;
	default: return LastDetail;
	}
}

TArray<int32> FS47MidnightCounter::FindAccounts(const FString& Search)
{
	const FString Query = Search.TrimStartAndEnd();
	TArray<int32> Matches;
	for (int32 Index = 0; Index < L40::Active(); ++Index) // LOCALS40: forty with the switch on
	{
		if (Query.IsEmpty() || AccountLabel(Index).Contains(Query)) Matches.Add(Index);
	}
	return Matches;
}

FString FS47MidnightCounter::AccountLabel(int32 Index)
{
	if (Index < 0 || Index >= AllAccounts) return {};
	return FString::Printf(TEXT("%s   %s"), Acc(Index).Account, Acc(Index).Name);
}

bool FS47MidnightCounter::IsDeceased(int32 Index) const
{
	return Index >= 0 && Index < AllAccounts && Closed.Contains(Acc(Index).Account);
}

int32 FS47MidnightCounter::LivingAccounts() const
{
	int32 Living = 0;
	for (int32 I = 0; I < (bForty ? L40::Count : UE_ARRAY_COUNT(Accounts)); ++I) Living += !IsDeceased(I);
	return Living;
}

TArray<FString> FS47MidnightCounter::AccountsClaimedByServedCopies() const
{
	TArray<FString> Claimed;
	int32 Room = FMath::Max(0, LivingAccounts() - MinLiving());
	for (int32 I = 0; I < TicketsClosed && I < Tickets.Num() && Room > 0; ++I)
	{
		const FTicket& Visit = Tickets[I];
		if (!Visit.Discrepancies || !Visit.bServed || IsDeceased(Visit.AccountIndex)) continue;
		const FString Account = Acc(Visit.AccountIndex).Account;
		if (Claimed.Contains(Account)) continue;
		Claimed.Add(Account);
		--Room;
	}
	return Claimed;
}

FString FS47MidnightCounter::DeathNotice(const FString& Account)
{
	for (int32 I = 0; I < AllAccounts; ++I)
		if (const FAccount& Owner = Acc(I); Account == Owner.Account)
			// Name only: account numbers such as C-471 would print the forbidden digits on the timecard.
			return FString::Printf(TEXT("County death notice: %s. Truck found at %s before dawn, engine cold. The county has the last receipt from this till."),
				Owner.Name, Owner.Dispatch);
	return {};
}

FString FS47MidnightCounter::AccountHolder(const FString& Account)
{
	for (int32 I = 0; I < AllAccounts; ++I)
		if (Account == Acc(I).Account) return Acc(I).Name;
	return {};
}

FString FS47MidnightCounter::RegistrySummary() const
{
	TArray<FString> Names;
	for (int32 I=0; I<AllAccounts; ++I)
		if (IsDeceased(I)) Names.Add(Acc(I).Name);
	return Names.IsEmpty() ? FString() : TEXT("County death notices: ") + FString::Join(Names, TEXT(", "));
}

FString FS47MidnightCounter::CountyDate() const
{
	return DutyDate.ToString(TEXT("%Y-%m-%d"));
}

FDateTime FS47MidnightCounter::ExpiryFor(int32 AccountIndex) const
{
	// Renewals are filed a fortnight after expiry. Both records follow the account, including on later contracts.
	static const FDateTime Terms[] = {
		{1986,4,8}, {1987,6,30}, {1986,8,31}, {1986,4,14},
		{1987,9,30}, {1986,11,30}, {1987,5,31}, {1986,7,31}
	};
	static_assert(UE_ARRAY_COUNT(Terms) == UE_ARRAY_COUNT(Accounts));
	const L40::FPerson* New = L40::Person(AccountIndex); // LOCALS40
	const FDateTime First = New ? FDateTime(New->TermYear, New->TermMonth, New->TermDay) : Terms[FMath::Clamp(AccountIndex, 0, L40::OldCount - 1)];
	const int32 Cycles = FMath::Max(0, (DutyDate.GetYear() - First.GetYear()) / 4);
	const int32 Year = First.GetYear() + 4 * Cycles;
	const FDateTime Through(Year, First.GetMonth(), First.GetDay());
	return DutyDate > Through + FTimespan::FromDays(14)
		? FDateTime(Year + 4, First.GetMonth(), First.GetDay()) : Through;
}

FString FS47MidnightCounter::AccountFile(int32 Index) const
{
	if (Index < 0 || Index >= AllAccounts) return {};
	const FAccount& Owner = Acc(Index);
	const FDateTime Through = ExpiryFor(Index);
	return FString::Printf(TEXT("County file: %s   %s   DOB %s   key tag %s, stamped %s\nTonight: %s   /   collection: %s\nWork clothes: %s\nPhoto ID: %s\nSignature hand: %s"),
		Owner.Name, Owner.Account, Owner.Birth, *TagShape(Index), *TagStamp(Index), Owner.Dispatch, Owner.Docket, *FiledClothesText(Index), *FiledFaceText(Index),
		SignsLeftOf(Index) ? TEXT("left") : TEXT("right"))
		+ (IsDeceased(Index) ? TEXT("\nStatus: DECEASED / fuel privileges withdrawn.") : TEXT("\nStatus: ACTIVE"))
		+ FString::Printf(TEXT("\nFuel card: %s   /   valid through %s"),
			DutyDate > Through ? TEXT("EXPIRED") : TEXT("CURRENT"), *Through.ToString(TEXT("%Y-%m-%d")))
		+ S47MidnightTraffic::FileLine(Index); // S4 TRAFFIC: the account's car and plate (nothing with the switch off)
}

bool FS47MidnightCounter::PaperPermit() const
{
	return bAtCounter && Tickets[TicketsClosed].bPaperPermit;
}

FString FS47MidnightCounter::PresentedCard(bool bPrinted) const
{
	if (!bAtCounter) return {};
	const FTicket& Ticket = Tickets[TicketsClosed];
	const FAccount& Owner = Acc(Ticket.AccountIndex);
	const FAccount& BirthRecord = Acc((Ticket.Discrepancies & Birth) ? Ticket.CopyIndex : Ticket.AccountIndex);
	if (PaperPermit())
		return FString::Printf(TEXT("TEMPORARY COUNTY FUEL PERMIT\nIssued to %s\nDate of birth   %s\nSHIFT DATE   %s\nValid for this shift."), Owner.Name, BirthRecord.Birth, *CountyDate());
	const FString Expires = ExpiryFor(Ticket.AccountIndex).ToString(TEXT("%Y-%m-%d"));
	if (bPrinted) return FString::Printf(TEXT("%s\nACCOUNT   %s\nBORN      %s\nEXPIRES   %s"), Owner.Name, Owner.Account, BirthRecord.Birth, *Expires);
	return FString::Printf(TEXT("Card: %s   %s   DOB %s   Expires %s"), Owner.Name, Owner.Account, BirthRecord.Birth, *Expires);
}

bool FS47MidnightCounter::SealInterrupted() const
{
	return bAtCounter && (Tickets[TicketsClosed].Discrepancies & Birth) != 0;
}

FString FS47MidnightCounter::SealUnderLamp() const
{
	if (!bAtCounter) return {};
	// A reprinted birth line interrupts the fluorescent county seal. A borrowed intact card still passes.
	return SealInterrupted() ? TEXT("Under the lamp there is a gap in the blue stripe below the printed date.")
		: TEXT("Under the lamp a continuous blue stripe runs beneath the printed date.");
}

bool FS47MidnightCounter::PullAccount(int32 Index)
{
	if (Index < 0 || Index >= AllAccounts) return false;
	if (bAtCounter && Index == Appearance()) bUsedFile = true;
	return true;
}

// LOCALS40: the file's wording and what the clerk sees. With the switch off, the D319 table exactly.
FString FS47MidnightCounter::FiledClothesText(int32 Index) const
{
	return bForty ? FortyClothes(Index) : FString(Acc(Index).Clothes);
}
FString FS47MidnightCounter::FiledFaceText(int32 Index) const
{
	return bForty ? FortyFace(Index) : FString(Acc(Index).Face);
}
FString FS47MidnightCounter::SeenClothes() const
{
	return bForty ? FortyClothes(ObservedAppearance()) : FString(Acc(ObservedAppearance()).Clothes);
}
FString FS47MidnightCounter::SeenFace() const
{
	return bForty ? FortyFace(ObservedAppearance()) : FString(Acc(ObservedAppearance()).Face);
}
bool FS47MidnightCounter::RemembersRefusal() const
{
	return bForty && bAtCounter && Tickets.IsValidIndex(TicketsClosed) && !Tickets[TicketsClosed].Discrepancies && !Tickets[TicketsClosed].bDinerVisitor
		&& L40::Remembered().Contains(Acc(Tickets[TicketsClosed].AccountIndex).Account);
}
TArray<FString> FS47MidnightCounter::ServedLocals() const
{
	TArray<FString> Out;
	for (int32 I = 0; I < TicketsClosed && I < Tickets.Num(); ++I)
		if (!Tickets[I].Discrepancies && Tickets[I].bServed) Out.AddUnique(Acc(Tickets[I].AccountIndex).Account);
	return Out;
}
TArray<FString> FS47MidnightCounter::TurnedAwayLocals() const
{
	TArray<FString> Out;
	for (int32 I = 0; I < TicketsClosed && I < Tickets.Num(); ++I)
	{
		const FTicket& Visit = Tickets[I];
		if (!Visit.Discrepancies && !Visit.bServed && !Visit.bShot && !Visit.bWalkedOut) Out.AddUnique(Acc(Visit.AccountIndex).Account);
	}
	return Out;
}

// S1 TrueForm (S47MidnightTurn): a refused copy with two of these turns at the till from night 5.
int32 FS47MidnightCounter::ProvenTells() const
{
	using A = ES47MidnightAction;
	if (!bAtCounter || !Tickets.IsValidIndex(TicketsClosed)) return 0;
	const FTicket& Ticket = Tickets[TicketsClosed];
	if (!Ticket.Discrepancies) return 0;
	const auto Asked = [this](std::initializer_list<A> Any) { for (A Check : Any) if (DriverChecks.Contains(Check)) return true; return false; };
	return int32((Ticket.Discrepancies & Birth) && Asked({ A::AskBirth })) + int32((Ticket.Discrepancies & Tag) && Asked({ A::Inspect }))
		+ int32((Ticket.Discrepancies & Route) && Asked({ A::AskRoute, A::CheckHands })) + int32((Ticket.Discrepancies & Docket) && Asked({ A::AskAccount }))
		+ int32(Ticket.bSwappedClothes && Asked({ A::CheckClothes, A::CheckFace })) + int32(Ticket.bWrongTurn && Ticket.bAskedToTurn);
}

bool FS47MidnightCounter::AskFromFile(int32 FileAccount, ES47MidnightAction Field)
{
	using A = ES47MidnightAction;
	if (!bAtCounter || FileAccount < 0 || FileAccount >= AllAccounts) return false;
	PatienceCue.Reset();
	const int32 ChecksBefore = DriverChecks.Num();
	ON_SCOPE_EXIT { if (DriverChecks.Num() > ChecksBefore) NotePatience(); };
	const FTicket& Ticket = Tickets[TicketsClosed];
	const FAccount& Record = Acc(FileAccount);
	const FAccount& Owner = Acc(Appearance());
	const FAccount& Copy = Acc(Ticket.CopyIndex);
	FString Filed, FieldName, Reply, Observation;
	switch (Field)
	{
	case A::AskBirth:
		FieldName = TEXT("Date of birth");
		Filed = Record.Birth;
		Reply = FString::Printf(TEXT("My birthday? %s. Same as I gave the county."), (Ticket.Discrepancies & Birth) ? Copy.Birth : Owner.Birth);
		break;
	case A::AskStatus:
		FieldName = TEXT("County status");
		Filed = IsDeceased(FileAccount) ? TEXT("DECEASED / fuel privileges withdrawn") : TEXT("ACTIVE");
		Reply = TEXT("That account is open. I used it on my last run.");
		break;
	case A::CheckFace:
		FieldName = TEXT("Identification photo");
		Filed = FiledFaceText(FileAccount);
		Reply = FaceReplyOf(Appearance());
		Observation = FString::Printf(TEXT("At the counter: %s."), *SeenFace());
		break;
	case A::AskRoute:
		FieldName = TEXT("Dispatch");
		Filed = Record.Dispatch;
		Reply = FString::Printf(TEXT("They sent me to %s tonight."), (Ticket.Discrepancies & Route) ? Copy.Dispatch : Owner.Dispatch);
		break;
	case A::AskAccount:
		FieldName = TEXT("Collection order");
		Filed = Record.Docket;
		Reply = FString::Printf(TEXT("I'm meant to pick up %s."), (Ticket.Discrepancies & Docket) ? Copy.Docket : Owner.Docket);
		break;
	default:
		return false;
	}
	ShownPhoto = Field == A::CheckFace ? FileAccount : INDEX_NONE;
	QuestionOnFile = AccountLabel(FileAccount) + TEXT("  /  ") + FieldName + TEXT("  /  ") + Filed;
	if (FileAccount != Appearance())
	{
		PendingStatement.Reset();
		LastDetail = FString::Printf(TEXT("Wait, whose file is that? I'm %s. Check the number on my fuel card."), Owner.Name);
		return true;
	}
	DriverChecks.Add(Field);
	LastDetail = MoveTemp(Reply);
	PendingStatement = QuestionOnFile + TEXT("  /  Driver: ") + LastDetail;
	if (!Observation.IsEmpty()) PendingStatement += TEXT("  /  ") + Observation;
	return true;
}

bool FS47MidnightCounter::KeepStatement()
{
	if (!HasStatementToKeep()) return false;
	Tickets[TicketsClosed].InterviewCarbon = PendingStatement;
	return true;
}

const FString& FS47MidnightCounter::RetainedStatement() const
{
	static const FString Empty;
	return bAtCounter ? Tickets[TicketsClosed].InterviewCarbon : Empty;
}

FString FS47MidnightCounter::FirstCustomerHint(bool bViewedRecord) const
{
	if (!bReadCard) return TEXT("First sale: the fuel card is on the black reader, just right of the till.");
	if (!bViewedRecord) return TEXT("Turn to the computer on your right. Compare the file with the date printed on the fuel card.");
	if (DriverChecks.IsEmpty()) return TEXT("Look back at the driver. Check their face, then ask about the run on file.");
	if (DriverChecks.Num() == 1) return TEXT("One check recorded. Ask about a different detail or start bagging.");
	if (NextProduct() != ES47Product::None) return TEXT("Scan the groceries on the left side of the till, one at a time.");
	return TEXT("The basket is bagged. Press the register keys to take payment, or tell the driver you cannot serve them.");
}

FString FS47MidnightCounter::Summary() const
{
	if (!bAtCounter)
	{
		return LastDetail;
	}
	const FTicket& Ticket = Tickets[TicketsClosed];
	FString Page = FString::Printf(TEXT("Sale %d/%d   |   %d/%d bagged   |   %s"), TicketsClosed + 1,
		CustomersPerShift, BaggedCount(), Ticket.Lines.Num(), *TillAmount(SubtotalCents));
	if (bReadCard)
	{
		Page += TEXT("\n") + PresentedCard();
	}
	if (bUsedFile)
	{
		Page += TEXT("\n") + AccountFile(Ticket.AccountIndex);
	}
	if (MapPacket() != ES47MapPacket::None)
		Page += TEXT("\nA sealed map packet lies apart from this basket. Pump-paid packets carry a blue slip.");
	return Page + TEXT("\n\n") + LastDetail;
}

TArray<FS47MidnightChoice> FS47MidnightCounter::Choices() const
{
	using A = ES47MidnightAction;
	if (!bAtCounter)
	{
		return {};
	}
	TArray<FS47MidnightChoice> Result = {
		{A::Inspect, TEXT("Inspect the brass key tag")}, {A::ReadID, TEXT("Read the fuel card")},
		{A::CheckFace, TEXT("Check the driver's face")}, {A::CheckHands, TEXT("Ask which hand signs the carbon")},
		{A::CheckClothes, TEXT("Check the driver's work clothes")}, {A::CheckTurn, TEXT("Ask the driver to face the shop door")},
		{A::AskRoute, TEXT("Ask where dispatch sent them")},
		{A::AskAccount, TEXT("Ask what they were sent to collect")}
	};
	const FTicket& Ticket = Tickets[TicketsClosed];
	if (BaggedCount() < Ticket.Lines.Num())
	{
		const FS47SaleProduct& Next = S47Products::Get(NextProduct());
		Result.Add({A::Scan, FString::Printf(TEXT("Scan and bag %s   %s"), Next.Name, *TillAmount(Next.Cents))});
	}
	else
	{
		Result.Add({A::Serve, FString::Printf(TEXT("Ring up sale   %s"), *TillAmount(SubtotalCents))});
	}
	if (MapPacket() != ES47MapPacket::None)
	{
		Result.Add({A::InspectPacket, TEXT("Check the map packet for its pump receipt")});
		Result.Add({A::HoldPacket, TEXT("Hold the map packet as unpaid stock")});
	}
	if (Ticket.bDinerVisitor)
	{
		Result.Add({A::AskDinerShift, TEXT("Ask about the Mesa Diner shift")});
		if (CanChallengeDiner()) Result.Add({A::ShowDinerClipping, TEXT("Show the April 10 clipping")});
		if (Ticket.bShownClipping) Result.Add({A::RefuseDinerClaim, TEXT("File the grill claim and refuse sale")});
	}
	Result.Add({A::Refuse, TEXT("Block sale and flag suspected impersonation")});
	return Result;
}

bool FS47MidnightCounter::Choose(ES47MidnightAction Action)
{
	using A = ES47MidnightAction;
	if (!bAtCounter)
	{
		return false;
	}
	PatienceCue.Reset();
	const int32 ChecksBefore = DriverChecks.Num();
	ON_SCOPE_EXIT { if (DriverChecks.Num() > ChecksBefore) NotePatience(); };
	FTicket& Ticket = Tickets[TicketsClosed];
	const FAccount& Owner = Acc(Ticket.AccountIndex);
	const FAccount& Shown = Acc(Ticket.CopyIndex);
	switch (Action)
	{
	case A::AskDinerShift:
		if (!DinerVisitor()) return false;
		Ticket.bAskedDiner = true;
		DriverChecks.Add(Action);
		LastDetail = TEXT("Thursday, April tenth. I fried onions on Mesa's gas griddle at nine. The clock above the hatch was slow.");
		return true;
	case A::ShowDinerClipping:
		if (!CanChallengeDiner()) return false;
		Ticket.bShownClipping = true;
		LastDetail = TEXT("Six o'clock? No. I lit it myself. Ask the woman who ate at the end of the counter.");
		return true;
	case A::Inspect:
		DriverChecks.Add(Action);
		LastDetail = FString::Printf(TEXT("The brass tag on the counter is %s, stamped %s."),
			*TagShape(ObservedTagIndex()), *TagStamp(ObservedTagIndex()));
		return true;
	case A::CheckHands:
	{
		DriverChecks.Add(Action);
		const bool bSignsLeft = SignsLeftOf(Appearance()) != ((Ticket.Discrepancies & Route) != 0);
		LastDetail = bSignsLeft ? TEXT("I sign with my left hand. Slide the pen over this way.")
			: TEXT("My right hand. Give me a flat spot for the carbon and I'll show you.");
		return true;
	}
	case A::CheckFace:
		DriverChecks.Add(Action);
		LastDetail = FString::Printf(TEXT("You take a closer look: %s."), *SeenFace());
		return true;
	case A::CheckClothes:
		DriverChecks.Add(Action);
		LastDetail = FString::Printf(TEXT("At the counter you see %s."), *SeenClothes());
		return true;
	case A::CheckTurn:
		DriverChecks.Add(Action);
		Ticket.bAskedToTurn = true;
		LastDetail = TEXT("\"The shop door? Sure.\"");
		return true;
	case A::ReadID:
		bReadCard = true;
		if(PaperPermit()) { LastDetail = TEXT("The carbon copy carries a name but no magnetic stripe."); return true; }
		LastDetail = TEXT("The signature is worn smooth under the laminate. The account number and date are clear.");
		return true;
	case A::Lookup:
		if(PaperPermit()) return false;
		bReadCard = true;
		LastDetail = TEXT("Fuel card read. Compare its date and the driver's answers with the county file.");
		return PullAccount(Appearance());
	case A::AskRoute:
		DriverChecks.Add(Action);
		LastDetail = FString::Printf(TEXT("\"Dispatch sent me to %s tonight.\""),
			(Ticket.Discrepancies & Route) ? Shown.Dispatch : Owner.Dispatch);
		return true;
	case A::AskAccount:
		DriverChecks.Add(Action);
		LastDetail = FString::Printf(TEXT("\"I'm down to collect %s. Same order they phoned in.\""),
			(Ticket.Discrepancies & Docket) ? Shown.Docket : Owner.Docket);
		return true;
	case A::Scan:
		return ScanSlot(NextSlot());
	case A::InspectPacket:
		if (MapPacket() == ES47MapPacket::None) return false;
		LastDetail = Ticket.Packet == ES47MapPacket::WithReceipt
			? TEXT("The blue slip is stamped PAID AT PUMP for one county map packet on this shift.")
			: TEXT("There is only the stock label on the wrapper. No pump receipt is tucked under the band.");
		return true;
	case A::HoldPacket:
		if (MapPacket() == ES47MapPacket::None) return false;
		Ticket.bPacketHeld = true;
		if (Ticket.Packet == ES47MapPacket::WithReceipt)
		{
			StockLoss += 100;
			LastDetail = TEXT("The customer produces the paid slip. You return the packet and issue a $1 service credit.");
		}
		else LastDetail = TEXT("The packet has no receipt. You put it back behind the till and record the recovered stock.");
		return true;
	case A::Serve:
		if (BaggedCount() != Ticket.Lines.Num())
		{
			return false;
		}
		Ticket.bServed = true;
		TillCents += SubtotalCents;
		AliensServed += (Ticket.Discrepancies != 0);
		LastDetail = FString::Printf(TEXT("Receipt %02d. %s paid %s and took the bag."), TicketsClosed + 1, Owner.Name, *TillAmount(SubtotalCents));
		break;
	case A::Shoot:
		Ticket.bShot = true;
		if (Ticket.Discrepancies)
		{
			++AlienIncidents;
			LastDetail = TEXT("The customer's outline slips and vanishes from the counter. Dispatch logs an alien stopped.");
		}
		else
		{
			++LocalIncidents;
			Closed.AddUnique(Owner.Account);
			LastDetail = TEXT("Dispatch records the driver's death and closes the county account. A $15 incident charge is recorded.");
		}
		break;
	case A::RefuseDinerClaim:
		if (!DinerVisitor() || !Ticket.bShownClipping) return false;
		Ticket.bFiledDiner = true;
		[[fallthrough]];
	case A::Refuse:
		// S5 Restless: a local who walked out after waiting alone is a lost sale, not a refusal.
		if (Ticket.bWalkedOut) { LastDetail = FString::Printf(TEXT("Ticket %02d: %s waited at the till, gave up and walked out. No sale."), TicketsClosed + 1, Owner.Name); break; }
		LocalsRefused += (Ticket.Discrepancies == 0);
		LastDetail = FString::Printf(TEXT("Dispatch log %02d: suspicious card use reported for %s. Sale blocked. The grocery basket stays at the till."), TicketsClosed + 1, Owner.Name);
		if (Ticket.bFiledDiner) LastDetail += TEXT(" County dispatch attaches the April 10 utility notice and the driver's 9 PM grill claim.");
		if (!Ticket.InterviewCarbon.IsEmpty()) LastDetail += TEXT(" Your retained statement goes to county dispatch with the refusal.");
		if (MapPacket() != ES47MapPacket::None) LastDetail += TEXT(" The driver leaves with the separate map packet.");
		break;
	default:
		return false;
	}
	if (Ticket.Packet == ES47MapPacket::WithoutReceipt && !Ticket.bPacketHeld && !Ticket.bShot)
		StockLoss += 225;
	bAtCounter = false;
	++TicketsClosed;
	return true;
}

// S5 Restless: only a local's open ticket, and only once.
bool FS47MidnightCounter::MarkWalkOut()
{
	if (!bAtCounter || !Tickets.IsValidIndex(TicketsClosed) || Tickets[TicketsClosed].Discrepancies || Tickets[TicketsClosed].bWalkedOut) return false;
	Tickets[TicketsClosed].bWalkedOut = true;
	UE_LOG(LogTemp, Display, TEXT("S47 Midnight: restless walkout ticket=%d"), TicketsClosed + 1);
	return true;
}

bool FS47MidnightCounter::PatienceOn() const
{
	return PatienceOverride >= 0 ? PatienceOverride != 0 : CVarLocalPatience.GetValueOnAnyThread() != 0;
}

bool FS47MidnightCounter::LocalOutOfPatience() const
{
	return bAtCounter && Tickets[TicketsClosed].bImpatient;
}

int32 FS47MidnightCounter::TakePutBackRows()
{
	const int32 Rows = PutBackRows;
	PutBackRows = 0;
	return Rows;
}

// Called once for each new kind of question. Thoroughness costs a local's goodwill; a copy has all night.
void FS47MidnightCounter::NotePatience()
{
	if (!bAtCounter || DriverChecks.Num() <= PatienceLimit || !PatienceOn()) return;
	FTicket& Ticket = Tickets[TicketsClosed];
	if (Ticket.Discrepancies)
	{
		PatienceCue = TEXT(" They answer at once, calm as ever, and keep their eyes on you.");
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: copy stayed calm visit=%d checks=%d"), TicketsClosed + 1, DriverChecks.Num());
	}
	else if (!Ticket.bImpatient)
	{
		Ticket.bImpatient = true;
		const ES47Product ExtraItem = Ticket.DisplayExtra;
		const int32 Slot = ExtraItem == ES47Product::None ? INDEX_NONE : Ticket.Lines.IndexOfByPredicate([ExtraItem](const FS47CheckoutLine& Line)
		{
			return Line.Product == ExtraItem && !Line.bBagged;
		});
		if (Slot != INDEX_NONE)
		{
			Ticket.Lines.RemoveAt(Slot);
			Ticket.bExtraPutBack = true;
			const int32 Row = S47Products::StockRow(ExtraItem);
			if (Row != INDEX_NONE) PutBackRows |= 1 << Row;
			PatienceCue = FString::Printf(TEXT(" A long sigh. \"Forget the %s. Just ring me up.\""), S47Products::Get(ExtraItem).Name);
		}
		else PatienceCue = TEXT(" A long sigh. \"Is this going to take all night?\"");
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: local patience ran out visit=%d checks=%d putBack=%d"),
			TicketsClosed + 1, DriverChecks.Num(), Ticket.bExtraPutBack);
	}
	else PatienceCue = TEXT(" They drum their fingers on the counter.");
	LastDetail += PatienceCue;
}

FString FS47MidnightCounter::EndReport() const
{
	if (TicketsClosed != CustomersPerShift)
	{
		return FString::Printf(TEXT("%d/%d tickets closed. Till %s. Target %s."), TicketsClosed, CustomersPerShift, *TillAmount(TillCents), *TillAmount(TargetCents));
	}
	FString Report = FString::Printf(TEXT("Counter sales %s.\nAliens admitted: %d. Local customers turned away: %d."),
		*TillAmount(TillCents), AliensServed, LocalsRefused);
	for (const FTicket& Ticket : Tickets)
	{
		const bool bAlien = Ticket.Discrepancies != 0;
		const TCHAR* Outcome = Ticket.bWalkedOut ? TEXT("local walked out after waiting") : Ticket.bShot ? (bAlien ? TEXT("alien stopped at the till") : TEXT("local shot, $15 charge")) : bAlien ? (Ticket.bServed ? TEXT("alien admitted") : TEXT("alien turned away"))
			: (Ticket.bServed ? TEXT("local served") : TEXT("local turned away"));
		Report += FString::Printf(TEXT("\n%s: %s"), Acc(Ticket.AccountIndex).Name, Outcome);
		if (Ticket.Packet == ES47MapPacket::WithoutReceipt)
			Report += Ticket.bPacketHeld || Ticket.bShot ? TEXT(" / map stock recovered") : TEXT(" / unreceipted map left the shop (-$2.25)");
		else if (Ticket.Packet == ES47MapPacket::WithReceipt && Ticket.bPacketHeld)
			Report += TEXT(" / paid map challenged (-$1 credit)");
		if (bAlien)
		{
			TArray<FString> Details;
			if (Ticket.bSwappedClothes) Details.Add(TEXT("driver appearance"));
			if (Ticket.bWrongTurn && Ticket.bAskedToTurn) Details.Add(TEXT("turned away from the shop door"));
			if (Ticket.Discrepancies & Birth) Details.Add(TEXT("date of birth"));
			if (Ticket.Discrepancies & Tag) Details.Add(TEXT("key tag"));
			if (Ticket.Discrepancies & Route) Details.Add(TEXT("destination"));
			if (Ticket.Discrepancies & Docket) Details.Add(TEXT("collection order"));
			Report += TEXT(" (mismatch: ") + FString::Join(Details, TEXT(", ")) + TEXT(")");
		}
		if (Ticket.bDinerVisitor)
		{
			if (Ticket.bFiledDiner) Report += TEXT("\n   April 10 incident filed: driver claimed a 9 PM gas-grill shift; the utility sealed the line at 6 PM. County dispatch received both statements.");
			else if (Ticket.bShownClipping) Report += TEXT("\n   Driver challenged about the 9 PM grill. No diner incident was filed with dispatch.");
			else if (Ticket.bAskedDiner) Report += TEXT("\n   Driver claimed a 9 PM grill shift. The diner claim was left unverified.");
			else Report += TEXT("\n   The diner shift was not discussed.");
		}
		if (!Ticket.InterviewCarbon.IsEmpty())
			Report += TEXT("\n   Clerk's carbon: ") + Ticket.InterviewCarbon;
		if (Ticket.bImpatient)
			Report += Ticket.bExtraPutBack ? TEXT("\n   Lost patience with the questioning and put the display extra back.")
				: TEXT("\n   Lost patience with the questioning and left a sour note.");
	}
	return Report;
}

void FS47MidnightCounter::SelfTest(TFunctionRef<void(bool, const FString&)> Check)
{
	using A = ES47MidnightAction;
	// LOCALS40: every check below was written for D319's eight accounts and holds the switch at 0; the forty's checks are at the end.
	const S47MidnightLocals40::FTestHold EightAsBefore(0);
	FS47MidnightCounter Clerk;
	Clerk.Start(47);
	{
		FS47MidnightCounter Basket;
		Basket.Start(47);
		Basket.Tickets[0].Lines={{ES47Product::Cola},{ES47Product::Batteries},{ES47Product::Postcards}}; // cola, batteries and postcards
		bool Ok=Basket.BeginCustomer() && Basket.ShelfRequest()==5;
		Ok &= Basket.RemoveUnavailable(4).Contains(TEXT("AA batteries")) && Basket.ShelfRequest()==1;
		Ok &= Basket.BasketSize()==2 && Basket.RemoveUnavailable(4).IsEmpty();
		Ok &= Basket.ScanSlot(1) && Basket.RemoveUnavailable(1).IsEmpty() && Basket.ShelfRequest()==1;
		Ok &= Basket.ScanSlot(0) && Basket.Choose(A::Serve) && Basket.SalesCents()==S47Products::Get(ES47Product::Cola).Cents+S47Products::Get(ES47Product::Postcards).Cents;
		Check(Ok && FS47MidnightRetail::SelfTest(),TEXT("Shopper takes all requested lines; only physical stock reaches the till; sorted cartons and finite reserve"));
	}
	{
		// s47.caliche.WholeShop: a line lost at an empty section facing leaves the basket and the target, and is kept as shelf short.
		FS47MidnightCounter Basket;
		Basket.Start(47);
		Basket.Tickets[0].Discrepancies=0;
		Basket.Tickets[0].Lines={{ES47Product::Cola},{ES47Product::WorkGloves},{ES47Product::Peanuts}};
		const int32 Target=Basket.QuotaCents();
		const int32 Gloves=S47Products::Get(ES47Product::WorkGloves).Cents, Nuts=S47Products::Get(ES47Product::Peanuts).Cents;
		bool Ok=Basket.BeginCustomer() && Basket.RemoveProducts(1<<int32(ES47Product::WorkGloves))==TEXT("Work gloves");
		Ok &= Basket.BasketSize()==2 && Basket.ShelfShortCents()==Gloves && Basket.QuotaCents()==FMath::Max(100,Target-FMath::DivideAndRoundUp(Gloves,100)*100);
		Ok &= Basket.ScanSlot(0) && Basket.RemoveProducts(1<<int32(ES47Product::Peanuts)).IsEmpty() && Basket.ShelfShortCents()==Gloves;
		Ok &= Nuts>0 && Basket.QuotaCents()>=100 && Basket.QuotaCents()%100==0;
		Check(Ok,TEXT("Whole shop: an empty section facing takes the line off the basket and the target, never after bagging"));
	}
	{
		TSet<ES47Product> SpecialsSold;
		bool Exact=true;
		for (int32 Night=1; Night<=12; ++Night)
		{
			FS47MidnightCounter Register;
			Register.Start(47,Night);
			int32 Receipts=0;
			while (Register.BeginCustomer())
			{
				for (int32 Slot=0; Slot<Register.BasketSize(); ++Slot)
				{
					const ES47Product Product=Register.ProductOnTicket(Slot);
					Receipts+=S47Products::Get(Product).Cents;
					Exact &= Register.ScanSlot(Slot) && !Register.ScanSlot(Slot);
					if (Product>=ES47Product::SparkPlug) SpecialsSold.Add(Product);
				}
				Exact &= Register.Choose(A::Serve) && Register.SalesCents()==Receipts;
			}
		}
		Check(Exact && SpecialsSold.Num()==int32(ES47Product::Count)-int32(ES47Product::SparkPlug),
			TEXT("Caliche specials and county supplies enter ordinary customer baskets; each SKU is charged exactly once"));
	}
	{
		FS47MidnightCounter Interview;
		Interview.Start(47);
		bool Valid = !Interview.AskFromFile(0,A::AskBirth) && !Interview.KeepStatement();
		FString SignedCarbon;
		bool KeptAlien = false;
		while (Interview.BeginCustomer())
		{
			const int32 Person = Interview.Appearance();
			const FTicket& Visit = Interview.Tickets[Interview.Completed()];
			const int32 Other = (Person + 1) % UE_ARRAY_COUNT(Accounts);
			Valid &= Interview.RetainedStatement().IsEmpty() && !Interview.KeepStatement();
			Valid &= Interview.AskFromFile(Other,A::CheckFace) && Interview.InterviewPhoto() == Other
				&& Interview.LatestDetail().Contains(Accounts[Person].Name) && !Interview.KeepStatement();
			Valid &= Interview.AskFromFile(Person,A::AskBirth) && Interview.InterviewPhoto() == INDEX_NONE
				&& Interview.FileQuestion().Contains(Accounts[Person].Birth)
				&& Interview.LatestDetail().Contains(Accounts[(Visit.Discrepancies & Birth) ? Visit.CopyIndex : Person].Birth);
			if (!Visit.Discrepancies || KeptAlien) { Interview.Choose(A::Refuse); continue; }
			const A Field = (Visit.Discrepancies & Route) ? A::AskRoute : (Visit.Discrepancies & Docket) ? A::AskAccount : A::AskBirth;
			Valid &= Interview.AskFromFile(Person,Field) && Interview.KeepStatement() && Interview.IsCurrentStatementKept();
			SignedCarbon = Interview.RetainedStatement();
			Valid &= Interview.KeepStatement() && Interview.RetainedStatement() == SignedCarbon;
			Valid &= Interview.AskFromFile(Other,A::AskStatus) && !Interview.KeepStatement()
				&& Interview.RetainedStatement() == SignedCarbon;
			Valid &= Interview.Choose(A::Refuse) && Interview.LatestDetail().Contains(TEXT("retained statement"));
			KeptAlien = true;
		}
		const FString Filed = TEXT("Clerk's carbon: ") + SignedCarbon;
		Check(Valid && KeptAlien && Interview.EndReport().Contains(Filed)
			&& Interview.EndReport().Find(Filed) == Interview.EndReport().Find(Filed,ESearchCase::CaseSensitive,ESearchDir::FromEnd),
			TEXT("Midnight county interview: selected file and actual witness stay separate, one retained carbon follows that visit to the closing sheet"));
	}
	{
		FS47MidnightCounter Paper;
		Paper.Start(47,4);
		bool Correct=Paper.BeginCustomer() && Paper.PaperPermit() && Paper.Choose(A::ReadID) && !Paper.Choose(A::Lookup);
		auto Matches=FindAccounts(Paper.CustomerName());
		Correct &= Matches.Num()==1 && Paper.PullAccount(Matches[0]) && Paper.AskFromFile(Matches[0],A::AskBirth);
		Correct &= Paper.Choose(A::Refuse) && Paper.BeginCustomer() && !Paper.PaperPermit() && Paper.Choose(A::Lookup);
		Check(Correct,TEXT("Paper permits require a manual county match and the next striped card still scans"));
	}
	{
		FS47MidnightCounter Good, Poor, Declined, Missing;
		FS47MidnightReview Strong, Weak;
		for (int32 Row=0; Row<FS47MidnightRetail::RowCount; ++Row)
		{
			Strong.Shelf[Row]=3; Strong.Reserve[Row]=2;
		}
		Strong.bApronClean=Strong.bAisleClear=Strong.bCounterClear=true;
		Strong.Sign=TEXT("Cold soda after dark");
		Weak.bCounterClear=true;
		auto SetUp=[](FS47MidnightCounter& C)
		{
			C.Start(47,2); C.Tickets[0].Lines={{ES47Product::Coffee},{ES47Product::HoseTape}}; C.BeginCustomer();
		};
		SetUp(Good); SetUp(Poor); SetUp(Declined); SetUp(Missing);
		bool OK=Strong.StarsInTenths()==50 && Weak.StarsInTenths()<20;
		const int32 Quota=Good.QuotaCents();
		Poor.VisitGroceryDisplay(Weak);
		Good.VisitGroceryDisplay(Strong); Good.VisitGroceryDisplay(Strong);
		const ES47Product Id=Good.ProductAtSlot(2);
		OK &= Poor.BasketSize()==2 && Good.BasketSize()==3 && Id!=ES47Product::None && Strong.Screen().Contains(Strong.Sign);
		if(Id!=ES47Product::None)
		{
			const int32 Row=S47Products::StockRow(Id);
			OK &= Row!=INDEX_NONE && Good.ShelfRequest()==(1<<Row) && Good.ExtraFromDisplay().Contains(S47Products::Get(Id).Name);
			Declined.VisitGroceryDisplay(Strong); Missing.VisitGroceryDisplay(Strong);
			Missing.RemoveUnavailable(1<<Row);
			while(Good.Choose(A::Scan)) {} while(Poor.Choose(A::Scan)) {} while(Missing.Choose(A::Scan)) {}
			OK &= Good.Choose(A::Serve) && Poor.Choose(A::Serve) && Declined.Choose(A::Refuse) && Missing.Choose(A::Serve);
			OK &= Good.SalesCents()==Poor.SalesCents()+S47Products::Get(Id).Cents && Good.QuotaCents()==Quota
				&& Missing.SalesCents()==Poor.SalesCents() && Declined.SalesCents()==0
				&& Good.LastShopReview().Contains(TEXT("paid at the register")) && Missing.LastShopReview().Contains(TEXT("Unavailable"))
				&& Declined.LastShopReview().Contains(TEXT("Sale declined"));
		}
		FS47MidnightCounter SoldOut, OneSpare;
		auto ReserveFuture=[&SetUp](FS47MidnightCounter& Counter)
		{
			SetUp(Counter);
			for(int32 I=1;I<Counter.Tickets.Num();++I)
				Counter.Tickets[I].Lines=I<=3 ? TArray<FS47CheckoutLine>{{ES47Product::Cola},{ES47Product::Crackers},{ES47Product::Batteries}} : TArray<FS47CheckoutLine>{{ES47Product::Coffee},{ES47Product::HoseTape}};
		};
		ReserveFuture(SoldOut); ReserveFuture(OneSpare);
		for (int32 Row=0; Row<FS47MidnightRetail::RowCount; ++Row) Strong.Reserve[Row]=0;
		SoldOut.VisitGroceryDisplay(Strong);
		Strong.Reserve[1]=1;
		OneSpare.VisitGroceryDisplay(Strong);
		OK &= SoldOut.BasketSize()==2 && OneSpare.BasketSize()==3 && OneSpare.ProductAtSlot(2)==ES47Product::Crackers;
		Check(OK,TEXT("Shop review affects a real stocked basket; extra can be refused or lost on pickup; only paid stock reaches the till; fixed quota"));
	}
	{
		FS47MidnightCounter Dates;
		Dates.Start(47, 2);
		bool Correct = Dates.CountyDate() == TEXT("1986-04-10") && Dates.DutyDate.GetDayOfWeek() == EDayOfWeek::Thursday
			&& Dates.AccountFile(0).Contains(TEXT("EXPIRED   /   valid through 1986-04-08"));
		Dates.Start(47, 6);
		Correct &= Dates.AccountFile(3).Contains(TEXT("CURRENT   /   valid through 1986-04-14"));
		Dates.Start(47, 7);
		Correct &= Dates.AccountFile(3).Contains(TEXT("EXPIRED   /   valid through 1986-04-14"));
		Dates.Start(47, 14);
		Correct &= Dates.CountyDate() == TEXT("1986-04-22");
		Dates.Start(47, 23);
		Correct &= Dates.CountyDate() == TEXT("1986-05-01") && Dates.AccountFile(0).Contains(TEXT("CURRENT   /   valid through 1990-04-08"));

		bool ServedLocal=false, SawCopy=false;
		for (int32 Seed=0; Seed<32 && (!ServedLocal || !SawCopy); ++Seed)
		{
			Dates.Start(Seed, 1);
			bool CheckReceipt=false;
			while (Dates.BeginCustomer())
			{
				const auto& Visit=Dates.Tickets[Dates.Completed()];
				const int32 Owner=Dates.Appearance();
				if (!Visit.Discrepancies && Owner==0)
				{
					Correct &= Dates.Choose(A::ReadID) && Dates.PresentedCard(true).Contains(TEXT("EXPIRES   1986-04-08"))
						&& !Dates.SealInterrupted() && Dates.Choose(A::Lookup)
						&& Dates.Choose(A::CheckFace) && Dates.LatestDetail().Contains(Accounts[0].Face)
						&& Dates.AskFromFile(Owner,A::AskRoute) && Dates.LatestDetail().Contains(Accounts[0].Dispatch);
					const int32 Before=Dates.SalesCents();
					while (Dates.Choose(A::Scan)) {}
					Correct &= Dates.Choose(A::Serve) && Dates.SalesCents()>Before && Dates.LatestDetail().Contains(TEXT("Ben Aragon paid"));
					ServedLocal=CheckReceipt=true;
				}
				else
				{
					SawCopy |= Visit.Discrepancies && Owner!=0 && Dates.AccountFile(Owner).Contains(TEXT("Fuel card: CURRENT"));
					Dates.Choose(A::Refuse);
				}
			}
			if (CheckReceipt) Correct &= Dates.EndReport().Contains(TEXT("Ben Aragon: local served"));
		}
		Check(Correct && ServedLocal && SawCopy,TEXT("County calendar and actual printed term: expired local with intact seal, matching face and route can pay, an impostor can carry a current card"));
	}
	bool DinerSequence = true;
	for (int32 Seed = 1; Seed <= 12; ++Seed)
	{
		FS47MidnightCounter Filed, Paid;
		Filed.Start(Seed,2); Paid.Start(Seed,2);
		Paid.ReadDinerEdition();
		int32 Scheduled = 0;
		while (Filed.BeginCustomer() && Paid.BeginCustomer())
		{
			DinerSequence &= Filed.DinerVisitor() == Paid.DinerVisitor() && Filed.Appearance() == Paid.Appearance();
			if (!Filed.DinerVisitor())
			{
				DinerSequence &= !Filed.Choose(A::AskDinerShift) && !Paid.Choose(A::RefuseDinerClaim);
				Filed.Choose(A::Refuse); Paid.Choose(A::Refuse); continue;
			}
			++Scheduled;
			DinerSequence &= Filed.Completed() >= 2 && Filed.Completed() <= 4 && Filed.Appearance() == 7
				&& !Filed.Choose(A::RefuseDinerClaim) && !Paid.Choose(A::ShowDinerClipping);
			DinerSequence &= Filed.Choose(A::AskDinerShift) && Paid.Choose(A::AskDinerShift)
				&& !Filed.CanChallengeDiner() && Paid.CanChallengeDiner();
			Filed.ReadDinerEdition();
			DinerSequence &= Filed.Choose(A::ShowDinerClipping) && Filed.Choose(A::RefuseDinerClaim)
				&& Paid.Choose(A::ShowDinerClipping);
			while (Paid.Choose(A::Scan)) {}
			DinerSequence &= Paid.Choose(A::Serve) && Paid.EscapedAliens() == 1;
		}
		DinerSequence &= Scheduled == 1 && Filed.EndReport().Contains(TEXT("April 10 incident filed"))
			&& Paid.EndReport().Contains(TEXT("No diner incident was filed"));
	}
	Check(DinerSequence,TEXT("Midnight diner: one repeatable third-to-fifth visitor, either order of hearing and reading, grounded refusal and an admitted claimant give distinct closing reports"));
	const auto NameSearch = FindAccounts(TEXT("   aragon "));
	const auto NumberSearch = FindAccounts(TEXT("c-118"));
	Check(NameSearch.Num() == 1 && NumberSearch == NameSearch && FindAccounts(TEXT("not filed")).IsEmpty()
		&& FindAccounts(TEXT("")).Num() == UE_ARRAY_COUNT(Accounts) && !Clerk.Choose(A::Lookup),
		TEXT("Midnight terminal searches filed names or account numbers and cannot scan an empty till"));
	bool bEvidenceMatches = true;
	bool bNoDoublePosting = true;
	int32 CopiedTags = 0, AliensWithMatchingTag = 0, SwappedClothes = 0, WrongTurns = 0;
	TSet<int32> Seen;
	for (int32 I = 0; I < CustomersPerShift; ++I)
	{
		if (!Clerk.BeginCustomer())
		{
			Check(false, TEXT("Midnight shift can open each of six tickets"));
			return;
		}
		bNoDoublePosting &= !Clerk.BeginCustomer() && !Clerk.Choose(A::Serve);
		Seen.Add(Clerk.Appearance());
		const FAccount& File = Accounts[Clerk.Appearance()];
		Clerk.Choose(A::ReadID);
		int32 Mismatches = !Clerk.Summary().Contains(File.Birth);
		Clerk.PullAccount((Clerk.Appearance() + 1) % UE_ARRAY_COUNT(Accounts));
		bEvidenceMatches &= !Clerk.Summary().Contains(TEXT("County file: "));
		Clerk.Choose(A::Lookup);
		bEvidenceMatches &= Clerk.Summary().Contains(File.Birth) && Clerk.Summary().Contains(File.Dispatch)
			&& Clerk.Summary().Contains(File.Docket) && Clerk.Summary().Contains(File.Tag);
		Clerk.Choose(A::Inspect);
		const bool bTagWrong = !Clerk.LastDetail.Contains(File.Tag);
		Mismatches += bTagWrong;
		bEvidenceMatches &= Clerk.LastDetail.Contains(TagShape(Clerk.ObservedTagIndex()))
			&& Clerk.LastDetail.Contains(TagStamp(Clerk.ObservedTagIndex()))
			&& (bTagWrong == (TagShape(Clerk.ObservedTagIndex()) != TagShape(Clerk.Appearance())));
		CopiedTags += bTagWrong;
		Clerk.Choose(A::AskRoute);
		Mismatches += !Clerk.LastDetail.Contains(File.Dispatch);
		Clerk.Choose(A::AskAccount);
		Mismatches += !Clerk.LastDetail.Contains(File.Docket);
		bEvidenceMatches &= Mismatches == 0 || Mismatches == 2;
		const bool bAlien = Mismatches > 0;
		const bool bDifferentClothes = Clerk.ObservedAppearance() != Clerk.Appearance();
		bEvidenceMatches &= Clerk.Choose(A::CheckClothes) && Clerk.LastDetail.Contains(Accounts[Clerk.ObservedAppearance()].Clothes)
			&& Clerk.AccountFile(Clerk.Appearance()).Contains(File.Clothes)
			&& ((!bDifferentClothes && !Clerk.TurnsAwayFromDoor()) || bAlien);
		bEvidenceMatches &= Clerk.Choose(A::CheckFace) && Clerk.LatestDetail().Contains(Accounts[Clerk.ObservedAppearance()].Face)
			&& Clerk.AccountFile(Clerk.Appearance()).Contains(File.Face);
		SwappedClothes += bDifferentClothes;
		WrongTurns += Clerk.TurnsAwayFromDoor();
		AliensWithMatchingTag += bAlien && !bTagWrong;
		if (Mismatches == 0)
		{
			while (Clerk.Choose(A::Scan)) {}
			bEvidenceMatches &= Clerk.Choose(A::Serve);
		}
		else
		{
			Clerk.Choose(A::Scan);
			bEvidenceMatches &= Clerk.Choose(A::Refuse);
		}
		const int32 Posted = Clerk.SalesCents();
		bNoDoublePosting &= !Clerk.Choose(A::Serve) && !Clerk.Choose(A::Refuse) && Clerk.SalesCents() == Posted;
	}
	Check(bEvidenceMatches && CopiedTags > 0 && AliensWithMatchingTag > 0 && Seen.Num() == CustomersPerShift && !Clerk.BeginCustomer(),
		TEXT("Midnight shift: six distinct accounts, two independent contradictions on each copied identity"));
	Check(SwappedClothes > 0 && WrongTurns > 0 && !Clerk.Choose(A::CheckTurn) && Clerk.ObservedAppearance() == INDEX_NONE,
		TEXT("Midnight shift: copies can show the wrong working clothes or mirror the door check, and both stop at an empty till"));
	Check(bNoDoublePosting && Clerk.EscapedAliens() == 0 && Clerk.WrongRefusals() == 0
		&& Clerk.SalesCents() >= Clerk.QuotaCents(), TEXT("Midnight shift: evidence-based checkout meets quota, voids and repeat inputs cannot post twice"));

	Clerk.Start(47);
	for (int32 I = 0; Clerk.BeginCustomer(); ++I)
	{
		if (I == 0)
		{
			Clerk.Choose(A::Refuse);
		}
		else
		{
			while (Clerk.Choose(A::Scan)) {}
			Clerk.Choose(A::Serve);
		}
	}
	bool StockChecks = true, AlienWithoutSlip = false, LocalWithoutSlip = false;
	for (int32 Seed = 1; Seed <= 16; ++Seed)
	{
		FS47MidnightCounter Checked, Missed;
		Checked.Start(Seed, 2);
		Missed.Start(Seed, 2);
		int32 Paid = 0, Recovered = 0;
		while (Checked.BeginCustomer() && Missed.BeginCustomer())
		{
			const ES47MapPacket Packet = Checked.MapPacket();
			if (Packet != ES47MapPacket::None)
			{
				Paid += Packet == ES47MapPacket::WithReceipt;
				Recovered += Packet == ES47MapPacket::WithoutReceipt;
				const bool Alien = Checked.Tickets[Checked.Completed()].Discrepancies != 0;
				AlienWithoutSlip |= Packet == ES47MapPacket::WithoutReceipt && Alien;
				LocalWithoutSlip |= Packet == ES47MapPacket::WithoutReceipt && !Alien;
				StockChecks &= Checked.Choose(A::InspectPacket)
					&& (Checked.LatestDetail().Contains(TEXT("PAID AT PUMP")) == (Packet == ES47MapPacket::WithReceipt));
				StockChecks &= Checked.Choose(A::HoldPacket) && !Checked.Choose(A::HoldPacket);
			}
			Checked.Choose(A::Refuse);
			Missed.Choose(A::Refuse);
		}
		StockChecks &= Paid == 1 && Recovered == 1 && Checked.StockLossCents() == 100 && Missed.StockLossCents() == 225;
	}
	Check(StockChecks && AlienWithoutSlip && LocalWithoutSlip && Clerk.StockLossCents() == 0,
		TEXT("Midnight stock: one paid and one unreceipted packet after night one, slips independent of identity, losses posted once"));
	FS47MidnightCounter Roster;
	Roster.Start(47);
	Roster.BeginCustomer(); // The first visitor in a fresh file is the tutorial's genuine local.
	const int32 Deceased = Roster.Appearance();
	const TArray<FString> ClockIn = Roster.ClosedAccounts();
	Roster.Choose(A::Shoot);
	const TArray<FString> AfterIncident = Roster.ClosedAccounts();
	bool StatusCorrect = AfterIncident.Num() == 1 && Roster.AccountFile(Deceased).Contains(TEXT("DECEASED"));
	Roster.Start(47, 1, ClockIn);
	Roster.BeginCustomer();
	StatusCorrect &= Roster.Appearance() == Deceased && !Roster.IsDeceased(Deceased);
	bool CopiedDeadIdentity = false;
	for (int32 Day=2; Day<=16; ++Day)
	{
		Roster.Start(47, Day, AfterIncident);
		StatusCorrect &= Roster.IsDeceased(Deceased);
		for (const auto& Ticket : Roster.Tickets)
		{
			if (Ticket.AccountIndex != Deceased) continue;
			CopiedDeadIdentity = true;
			StatusCorrect &= Ticket.Discrepancies != 0;
		}
	}
	TArray<FString> ClosedFiles;
	for (int32 I=0; I<UE_ARRAY_COUNT(Accounts); ++I)
	{
		ClosedFiles.Add(Accounts[I].Account);
		Roster.Start(47, 10, ClosedFiles);
		int32 LegitimateCents = 0, LocalCount = 0;
		TSet<int32> Identities;
		for (const auto& Ticket : Roster.Tickets)
		{
			Identities.Add(Ticket.AccountIndex);
			if (Ticket.Discrepancies) continue;
			StatusCorrect &= !Roster.IsDeceased(Ticket.AccountIndex);
			++LocalCount;
			for (const FS47CheckoutLine& Line : Ticket.Lines) LegitimateCents += S47Products::Get(Line.Product).Cents;
		}
		StatusCorrect &= Identities.Num() == CustomersPerShift && LegitimateCents + 100 >= Roster.QuotaCents();
		if (ClosedFiles.Num() == UE_ARRAY_COUNT(Accounts)-1) StatusCorrect &= LocalCount==1;
		if (ClosedFiles.Num() == UE_ARRAY_COUNT(Accounts)) StatusCorrect &= LocalCount==0 && Roster.QuotaCents()==100;
	}
	Check(StatusCorrect && CopiedDeadIdentity,
		TEXT("Midnight records: a death follows its account across shifts, copied dead identities are always aliens; retry restores clock-in and the till stays attainable with one or zero living drivers"));
	FS47MidnightCounter Armed;
	Armed.Start(47);
	while (Armed.BeginCustomer())
	{
		Armed.Choose(A::Scan);
		Armed.Choose(A::Shoot);
	}
	Check(Armed.AliensStopped() >= 2 && Armed.IncidentLossCents() == (CustomersPerShift - Armed.AliensStopped()) * 1500
		&& !Armed.EscapedAliens() && !Armed.SalesCents() && !Armed.Choose(A::Shoot)
		&& Armed.EndReport().Contains(TEXT("alien stopped")) && Armed.EndReport().Contains(TEXT("local shot")),
		TEXT("Midnight sidearm: each incident closes one ticket, charges only locals, and prevents an admitted alien"));
	Check(Clerk.Completed() == CustomersPerShift && Clerk.WrongRefusals() == 1 && Clerk.EscapedAliens() >= 2,
		TEXT("Midnight shift: a fresh till and the same roster record a wrongful refusal and admitted aliens"));
	{
		// s47.caliche.CopyRamp: nights one to six match d312; later copies come in larger groups without visible tells.
		bool Ramp = true;
		double Copies[14] = {};
		for (int32 Night = 1; Night <= 13; ++Night)
		{
			bool ClothesTell = false, TurnTell = false;
			for (int32 Seed = 1; Seed <= 60; ++Seed)
			{
				FS47MidnightCounter On, Off;
				On.StartRoster(Seed, Night, {}, true);
				Off.StartRoster(Seed, Night, {}, false);
				if (Night == 1) Ramp &= On.Tickets[0].Discrepancies == 0;
				if (Night >= 9) Ramp &= On.Tickets.ContainsByPredicate([](const FTicket& Visit) { return (Visit.Discrepancies & Birth) != 0; });
				for (int32 I = 0; I < On.Tickets.Num(); ++I)
				{
					const FTicket& Visit = On.Tickets[I];
					if (Night <= 6)
						Ramp &= Visit.Discrepancies == Off.Tickets[I].Discrepancies && Visit.AccountIndex == Off.Tickets[I].AccountIndex
							&& Visit.bSwappedClothes == Off.Tickets[I].bSwappedClothes && Visit.bWrongTurn == Off.Tickets[I].bWrongTurn;
					if (!Visit.Discrepancies) { Ramp &= !Visit.bSwappedClothes && !Visit.bWrongTurn; continue; }
					Copies[Night] += 1. / 60.;
					Ramp &= FMath::CountBits(Visit.Discrepancies) >= 2;
					ClothesTell |= Visit.bSwappedClothes;
					TurnTell |= Visit.bWrongTurn;
				}
			}
			if (Night <= 3) Ramp &= ClothesTell && TurnTell;
			if (Night >= 7) Ramp &= !ClothesTell;
			if (Night >= 9) Ramp &= !TurnTell;
		}
		const double Opening = (Copies[2] + Copies[3] + Copies[4] + Copies[5] + Copies[6]) / 5.;
		const double Closing = (Copies[9] + Copies[10] + Copies[11] + Copies[12] + Copies[13]) / 5.;
		Ramp &= Copies[1] < Opening && Opening + .25 < Closing;
		Check(Ramp, FString::Printf(TEXT("Midnight copy ramp: d312 roster to night six, tells gone from night seven and nine, a split UV seal from nine, copies per night %.2f / %.2f / %.2f, two contradictions each"),
			Copies[1], Opening, Closing));
	}
	{
		// s47.caliche.LocalPatience: the fifth different question costs a local the display extra and leaves a note. A copy is unmoved.
		bool Patience = true;
		int32 Variant = 0;
		// Names the first step that misses, so a failing gate run says which premise broke.
		auto Step = [&Patience, &Variant](bool bOk, const TCHAR* What)
		{
			if (!bOk && Patience) UE_LOG(LogTemp, Warning, TEXT("S47 Midnight: patience step missed variant=%d: %s"), Variant, What);
			Patience &= bOk;
		};
		const int32 Coffee = S47Products::Get(ES47Product::Coffee).Cents, Tape = S47Products::Get(ES47Product::HoseTape).Cents;
		const int32 Crackers = S47Products::Get(ES47Product::Crackers).Cents;
		for (Variant = 0; Variant < 3; ++Variant) // local, copy, local with the switch off
		{
			FS47MidnightCounter Desk;
			Desk.StartRoster(47, 2, {}, true);
			Desk.PatienceOverride = Variant == 2 ? 0 : 1;
			FTicket& Visit = Desk.Tickets[0];
			Visit.Discrepancies = Variant == 1 ? uint8(Birth | Route) : uint8(0);
			Visit.bSwappedClothes = Visit.bWrongTurn = false;
			Visit.Lines = {{ES47Product::Coffee}, {ES47Product::HoseTape}, {ES47Product::Crackers}};
			Visit.DisplayExtra = ES47Product::Crackers;
			Step(Desk.BeginCustomer(), TEXT("first visit opens"));
			for (A Question : {A::Inspect, A::AskRoute, A::AskAccount, A::CheckHands, A::Inspect})
				Step(Desk.Choose(Question), TEXT("four different questions and a repeat are accepted"));
			Step(Desk.DistinctDriverChecks() == 4 && Desk.BasketSize() == 3 && !Desk.LocalOutOfPatience() && Desk.PatienceCue.IsEmpty(),
				TEXT("a repeated question does not count; four questions cost nothing"));
			Step(Desk.Choose(A::CheckFace) && Desk.DistinctDriverChecks() == 5, TEXT("the fifth different question is recorded"));
			const FString Reply = Desk.InterviewReply(A::CheckFace);
			if (Variant == 0)
			{
				Step(Desk.LocalOutOfPatience() && Desk.BasketSize() == 2, TEXT("the local loses patience and the extra leaves the basket"));
				Step(Reply.Contains(TEXT("Forget the")) && Desk.ExtraFromDisplay().IsEmpty(), TEXT("the reply names the put-back extra"));
				Step(Desk.TakePutBackRows() == (1 << S47Products::StockRow(ES47Product::Crackers)) && Desk.TakePutBackRows() == 0,
					TEXT("the put-back row is reported once"));
			}
			else if (Variant == 1)
				Step(!Desk.LocalOutOfPatience() && Desk.BasketSize() == 3 && Reply.Contains(TEXT("calm as ever")) && Desk.TakePutBackRows() == 0,
					TEXT("a copy stays calm and keeps the basket"));
			else // The face replies are free text ("survey sight"), so look for the cue phrases, not bare words.
				Step(!Desk.LocalOutOfPatience() && Desk.BasketSize() == 3 && Desk.PatienceCue.IsEmpty() && !Reply.Contains(TEXT("A long sigh"))
					&& !Reply.Contains(TEXT("calm as ever")) && Desk.TakePutBackRows() == 0, TEXT("switch off keeps d312"));
			if (Variant == 0)
				Step(Desk.Choose(A::CheckClothes) && Desk.LatestDetail().Contains(TEXT("drum their fingers")), TEXT("a sixth question drums fingers"));
			while (Desk.Choose(A::Scan)) {}
			Step(Desk.Choose(A::Serve) && Desk.SalesCents() == Coffee + Tape + (Variant == 0 ? 0 : Crackers), TEXT("the till charges only what was bagged"));
			const FString Slip = Desk.LastShopReview();
			Step(Variant == 0 ? Slip.Contains(TEXT("Put back during the questioning")) && Slip.Contains(TEXT("shop in town")) : !Slip.Contains(TEXT("shop in town")),
				TEXT("the shop slip carries the note only for an impatient local"));
			// EndReport lists visits only once the whole shift is closed; turn the other drivers away so it does.
			while (Desk.BeginCustomer()) Step(Desk.Choose(A::Refuse), TEXT("the rest of the shift closes"));
			Step(Desk.EndReport().Contains(TEXT("Lost patience")) == (Variant == 0), TEXT("the end report names the lost patience only for the local"));
		}
		Check(Patience, TEXT("Midnight patience: five different questions cost a local the display extra and leave a note; a copy stays calm; switch off keeps d312"));
	}
	{
		// G-02: a served copy's account closes at signing. Over a whole contract with every copy served, the county never
		// closes more than the cap allows, every night keeps locals on the roster and night one still opens on a local.
		bool Claims = true;
		int32 MostClaimed = 0;
		for (int32 ContractSeed = 1; ContractSeed <= 60; ++ContractSeed)
		{
			TArray<FString> Dead;
			for (int32 Night = 1; Night <= 13; ++Night)
			{
				FS47MidnightCounter Shift;
				Shift.Start(ContractSeed, Night, Dead);
				if (Night == 1) Claims &= Shift.Tickets.IsValidIndex(0) && Shift.Tickets[0].Discrepancies == 0;
				int32 Locals = 0;
				for (const FTicket& Visit : Shift.Tickets) Locals += Visit.Discrepancies == 0;
				Claims &= Locals >= 2 && Shift.QuotaCents() >= 100 && Shift.LivingAccounts() >= MinLivingAccounts;
				while (Shift.BeginCustomer())
				{
					while (Shift.Choose(A::Scan)) {}
					Claims &= Shift.Choose(A::Serve);
				}
				const TArray<FString> New = Shift.AccountsClaimedByServedCopies();
				for (const FString& Account : New)
				{
					Claims &= !Dead.Contains(Account) && !DeathNotice(Account).IsEmpty();
					Dead.Add(Account);
				}
				MostClaimed = FMath::Max(MostClaimed, Dead.Num());
				Claims &= UE_ARRAY_COUNT(Accounts) - Dead.Num() >= MinLivingAccounts;
			}
		}
		// Nothing served, nothing claimed; a turned-away copy claims nothing either.
		FS47MidnightCounter Careful;
		Careful.Start(47);
		while (Careful.BeginCustomer()) Claims &= Careful.Choose(A::Refuse);
		Claims &= Careful.AccountsClaimedByServedCopies().IsEmpty() && DeathNotice(TEXT("C-000")).IsEmpty();
		Check(Claims && MostClaimed == UE_ARRAY_COUNT(Accounts) - MinLivingAccounts,
			FString::Printf(TEXT("Midnight claimed accounts: served copies close their accounts, capped at %d of %d over 60 contracts; locals every night, night one opens on a local"),
				UE_ARRAY_COUNT(Accounts) - MinLivingAccounts, UE_ARRAY_COUNT(Accounts)));
	}
	{
		// G-12 (s47.caliche.RetryReshuffle): attempt 0 is today's roster; every retry differs from the attempt before it,
		// the same attempt always draws the same night, copies keep two mismatches and night one still opens on a local.
		bool Reshuffle = true;
		int32 Compared = 0;
		for (int32 Seed = 0; Seed < 60; ++Seed)
			for (int32 Night = 1; Night <= 15; ++Night)
			{
				FS47MidnightCounter Plain, Again;
				Plain.StartRoster(Seed, Night, {}, CVarCopyRamp.GetValueOnAnyThread() != 0);
				Again.Start(Seed, Night, {}, 0);
				Reshuffle &= Plain.RosterKey() == Again.RosterKey();
				FString Previous = Plain.RosterKey();
				for (int32 Attempt = 1; Attempt <= 3; ++Attempt)
				{
					FS47MidnightCounter Retry, Reload;
					Retry.Start(Seed, Night, {}, Attempt);
					Reload.Start(Seed, Night, {}, Attempt);
					Reshuffle &= Retry.RosterKey() != Previous && Retry.RosterKey() == Reload.RosterKey() && Retry.TargetCents >= 100;
					Reshuffle &= Night != 1 || !Retry.Tickets[0].Discrepancies;
					for (const FTicket& Visit : Retry.Tickets)
					{
						int32 Mismatches = 0;
						for (uint8 Bits = Visit.Discrepancies; Bits; Bits &= uint8(Bits - 1)) ++Mismatches;
						Reshuffle &= !Visit.Discrepancies || Mismatches >= 2;
					}
					Previous = Retry.RosterKey();
					++Compared;
				}
			}
		Check(Reshuffle, FString::Printf(TEXT("Midnight retry reshuffle: attempt 0 keeps the contract roster, %d retries over 60 seeds and 15 nights each drew a new deterministic roster"), Compared));
	}
	{
		// S5 Restless: a local who walks out closes the ticket without a sale or a refusal; a copy never walks out.
		bool Walk = true, SawLocal = false, SawCopy = false;
		for (int32 Night = 2; Night <= 9; ++Night)
		{
		FS47MidnightCounter Shop;
		Shop.Start(47, Night);
		while (Shop.BeginCustomer())
		{
			const int32 Before = Shop.Completed(), Refused = Shop.WrongRefusals(), Till = Shop.SalesCents();
			if (Shop.CurrentIsCopy()) { SawCopy = true; Walk &= !Shop.MarkWalkOut() && Shop.Choose(A::Refuse); continue; }
			SawLocal = true;
			Walk &= Shop.MarkWalkOut() && !Shop.MarkWalkOut() && Shop.Choose(A::Refuse) && Shop.Completed() == Before + 1 && Shop.WrongRefusals() == Refused
				&& Shop.SalesCents() == Till && Shop.LatestDetail().Contains(TEXT("walked out")) && !Shop.MarkWalkOut();
		}
		Walk &= Shop.EndReport().Contains(TEXT("local walked out after waiting")) && !Shop.EndReport().Contains(TEXT("local turned away"));
		}
		Check(Walk && SawLocal && SawCopy, TEXT("Midnight restless walkout: a local walks out as a lost sale, never a refusal; a copy cannot walk out"));
	}
	// LOCALS40 (s47.caliche.Locals40): with the switch at 0 the roster is D319's eight; the module's pure checks; then the counter with forty.
	{
		bool Eight = !L40::On() && FindAccounts(TEXT("")).Num() == UE_ARRAY_COUNT(Accounts);
		for (int32 Night = 1; Night <= 15; ++Night)
		{
			FS47MidnightCounter Old;
			Old.Start(47, Night);
			Eight &= !Old.bForty;
			for (const FTicket& Visit : Old.Tickets) Eight &= Visit.AccountIndex < L40::OldCount && Visit.CopyIndex < L40::OldCount && !Visit.Wrong;
			while (Old.BeginCustomer()) { Eight &= Old.ObservedAppearance() < L40::OldCount && Old.AccountFile(Old.Appearance()).Contains(Accounts[Old.Appearance()].Clothes); Old.Choose(A::Refuse); }
		}
		Check(Eight, TEXT("Caliche locals40 switch 0: eight accounts in the index, the roster, the copies' borrowed records and the clothes tell, the D319 file lines"));
	}
	L40::SelfTest(Check);
	{
		// The eight's shown lines (as D319 has them, and composed with the forty's parts) carry no banned word. D319's own wording has
		// three "grey" (Walt Maddox's and Jesse Luna's faces, Maddox's face reply, this file's table): known, left as they are, and the
		// only words let through, so a new one still fails.
		const TCHAR* const Banned[] = { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("alien"),
			TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("cable"), TEXT("thermos"), TEXT("47") };
		auto Clean = [&Banned](FString Line)
		{
			for (const TCHAR* Known : { TEXT("swept-back grey hair"), TEXT("short grey hair"), TEXT("Hair went grey") }) Line.ReplaceInline(Known, TEXT(""));
			for (const TCHAR* Word : Banned) if (Line.Contains(Word, ESearchCase::IgnoreCase)) return false;
			return true;
		};
		bool Shown = true;
		for (int32 I = 0; I < L40::OldCount; ++I)
		{
			const FAccount& Own = Accounts[I];
			for (const TCHAR* Line : { Own.Name, Own.Birth, Own.Tag, Own.Dispatch, Own.Docket, Own.Arrival, Own.Clothes, Own.Face, FaceReplies[I], ClothesReplies[I] })
				Shown &= Clean(Line);
			Shown &= Clean(FortyClothes(I)) && Clean(FortyFace(I));
			for (int32 W = 1; W < L40::WrongKinds; ++W) Shown &= Clean(FortyClothes(L40::LookCode(I, L40::EWrong(W)))) && Clean(FortyFace(L40::LookCode(I, L40::EWrong(W))));
		}
		Check(Shown, TEXT("Caliche locals40: the eight's lines, D319's and composed with parts, carry no banned word beyond D319's three known \"grey\""));
	}
	{
		const L40::FTestHold Forty(1);
		TSet<FString> Names;
		for (int32 I = 0; I < AllAccounts; ++I) Names.Add(Acc(I).Name);
		bool Same = Names.Num() == AllAccounts && FindAccounts(TEXT("")).Num() == AllAccounts, OneWrong = true, FirstLocal = true, Dead = true;
		TSet<int32> Came;
		int32 Tells = 0;
		for (int32 Seed : {46, 47, 54})
			for (int32 Night = 1; Night <= 15; ++Night)
			{
				FS47MidnightCounter Shop, Again;
				Shop.Start(Seed, Night);
				Again.Start(Seed, Night);
				Same &= Shop.bForty && Shop.RosterKey() == Again.RosterKey();
				FirstLocal &= Night != 1 || !Shop.Tickets[0].Discrepancies;
				while (Shop.BeginCustomer())
				{
					const FTicket& Visit = Shop.Tickets[Shop.Completed()];
					const int32 Owner = Shop.Appearance(), Look = Shop.ObservedAppearance();
					Came.Add(Owner);
					Shop.Choose(A::CheckClothes);
					const bool bClothes = Shop.LatestDetail().Contains(Shop.FiledClothesText(Owner));
					Shop.Choose(A::CheckFace);
					const bool bFace = Shop.LatestDetail().Contains(Shop.FiledFaceText(Owner));
					if (Visit.bSwappedClothes)
					{
						++Tells;
						OneWrong &= Look >= L40::Count && L40::LookAccount(Look) == Owner && L40::Body(Look) == L40::Recipe(Owner).Body && bClothes != bFace;
						const L40::EWrong Wrong = L40::LookWrong(Look);
						OneWrong &= (Wrong == L40::EWrong::Hat || Wrong == L40::EWrong::Glasses) == (Night <= 3);
					}
					else OneWrong &= Look == Owner && bClothes && bFace;
					Shop.Choose(A::Refuse);
				}
			}
		// Who died stays dead: ten closed accounts, among them new locals, never come as locals; copies may still wear them.
		TArray<FString> Closed10;
		for (int32 I : {0, 3, 8, 9, 12, 17, 22, 30, 35, 39}) Closed10.Add(Acc(I).Account);
		for (int32 Seed = 0; Seed < 40; ++Seed)
		{
			FS47MidnightCounter Later;
			Later.Start(Seed, 6, Closed10);
			for (const FTicket& Visit : Later.Tickets) Dead &= Visit.Discrepancies || !Later.IsDeceased(Visit.AccountIndex);
			Dead &= Later.LivingAccounts() == AllAccounts - Closed10.Num();
		}
		Check(Same && OneWrong && FirstLocal && Dead && Tells > 10 && Came.Num() >= 30,
			FString::Printf(TEXT("Caliche locals40: forty distinct names in the index; the same seed draws the same night; %d different locals came in 45 nights; ")
				TEXT("%d clothes tells, each the owner's look with one wrong part seen in clothes or face, coarse to night 3; the dead never come as locals"), Came.Num(), Tells));
		// Turned away remembers: a local turned away on a signed night greets the clerk with it; a copy wearing that face does not.
		const TArray<FString> Before = L40::Remembered();
		bool Remembers = false, CopyForgets = false, Listed = true;
		for (int32 Seed = 0; Seed < 20 && !(Remembers && CopyForgets); ++Seed)
		{
			FS47MidnightCounter Night2;
			Night2.Start(Seed, 2);
			L40::Remembered().Reset();
			for (const FTicket& Visit : Night2.Tickets) L40::Remembered().Add(Acc(Visit.AccountIndex).Account);
			while (Night2.BeginCustomer())
			{
				const bool bLine = Night2.LatestDetail() == FString::Printf(TEXT("\"%s\""), L40::RememberLine()) && Night2.Greeting() == L40::RememberLine();
				const FTicket& Visit = Night2.Tickets[Night2.Completed()];
				if (Visit.bDinerVisitor) { Night2.Choose(A::Refuse); continue; }
				if (Visit.Discrepancies) { CopyForgets |= !bLine; Listed &= !bLine; }
				else { Remembers |= bLine; Listed &= bLine; }
				Night2.Choose(A::Refuse);
			}
			TArray<FString> Locals;
			for (const FTicket& Visit : Night2.Tickets) if (!Visit.Discrepancies) Locals.AddUnique(Acc(Visit.AccountIndex).Account);
			Listed &= Night2.TurnedAwayLocals() == Locals;
		}
		L40::Remembered() = Before;
		Check(Remembers && CopyForgets && Listed,
			TEXT("Caliche locals40: a local turned away before says so at the till, a copy wearing the face does not; tonight's turned-away locals are listed for the signature"));
	}
}
