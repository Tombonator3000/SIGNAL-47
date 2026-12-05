#include "S47MidnightCounter.h"

#include "Math/RandomStream.h"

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
	};

	// Order also selects the local customer's existing Caliche character rig.
	const FAccount Accounts[] = {
		{TEXT("Ben Aragon"), TEXT("14 FEB 1948"), TEXT("C-118"), TEXT("17"), TEXT("the county tire shed"), TEXT("four retreads"), TEXT("Could I have a second bag? Last one tore on the walk back.")},
		{TEXT("Leon Perea"), TEXT("09 JUN 1942"), TEXT("C-263"), TEXT("28"), TEXT("the sheriff's motor pool"), TEXT("a radio fuse"), TEXT("Leave the change on the counter. I've got oil on both hands.")},
		{TEXT("Walt Maddox"), TEXT("28 AUG 1938"), TEXT("C-471"), TEXT("36"), TEXT("the AM transmitter gate"), TEXT("a reel of ground wire"), TEXT("Got the ball game on? Lost the station halfway up the hill.")},
		{TEXT("Ruth Velez"), TEXT("02 MAY 1955"), TEXT("C-529"), TEXT("41"), TEXT("the east survey line"), TEXT("six survey stakes"), TEXT("Put the receipt on top. Everything in my truck is covered in chalk.")},
		{TEXT("Jesse Luna"), TEXT("16 SEP 1951"), TEXT("C-654"), TEXT("52"), TEXT("the Baca windmill"), TEXT("two drive belts"), TEXT("Heard gravel under my tires all the way here. Road's been paved ten years.")},
		{TEXT("Inez Chavez"), TEXT("03 MAR 1956"), TEXT("C-712"), TEXT("63"), TEXT("the telephone exchange"), TEXT("a test handset"), TEXT("Lights were on in the exchange when I left. Nobody else has a key.")},
		{TEXT("Roy Bell"), TEXT("21 NOV 1939"), TEXT("C-835"), TEXT("74"), TEXT("the rock shop loading bay"), TEXT("a crate of geodes"), TEXT("Coffee smells good from the door. Tastes better out of my old cup.")},
		{TEXT("Lena Soto"), TEXT("30 JUL 1960"), TEXT("C-946"), TEXT("85"), TEXT("the Mesa Diner kitchen"), TEXT("a box of pie tins"), TEXT("Haven't sat down since supper. Mind if I lean on the counter?")}
	};

	struct FProduct
	{
		const TCHAR* Name;
		int32 Cents;
	};

	const FProduct Products[] = {
		{TEXT("Coffee"), 55}, {TEXT("Chile crackers"), 79}, {TEXT("AA batteries"), 235},
		{TEXT("Road atlas"), 325}, {TEXT("Work gloves"), 495}, {TEXT("Motor oil"), 149},
		{TEXT("Cola"), 65}, {TEXT("Lamp fuse"), 125}, {TEXT("Postcards"), 80},
		{TEXT("Cooling hose tape"), 175}, {TEXT("Peanuts"), 49}, {TEXT("Flashlight bulb"), 110}
	};

	// Each mismatch has an independent source the clerk can cross-check in dispatch.
	enum EDetail : uint8 { Birth = 1, Tag = 2, Route = 4, Docket = 8 };
	const uint8 WithCopiedTag[] = {Tag | Docket, Tag | Birth, Tag | Route};
	const uint8 WithMatchingTag[] = {Birth | Route, Route | Docket, Birth | Docket};
	const TCHAR* const Shapes[] = {TEXT("round"), TEXT("square"), TEXT("diamond"), TEXT("oblong")};

	FString TillAmount(int32 Cents)
	{
		return FString::Printf(TEXT("$%d.%02d"), Cents / 100, Cents % 100);
	}
}

void FS47MidnightCounter::Start(int32 Seed, int32 ShiftNumber)
{
	*this = FS47MidnightCounter();
	FRandomStream Random(static_cast<int32>(HashCombineFast(GetTypeHash(Seed), GetTypeHash(ShiftNumber))));
	TArray<int32> People;
	for (int32 I = 0; I < UE_ARRAY_COUNT(Accounts); ++I)
	{
		People.Add(I);
	}
	for (int32 I = 0; I < CustomersPerShift; ++I)
	{
		People.Swap(I, Random.RandRange(I, People.Num() - 1));
		FTicket& Ticket = Tickets.AddDefaulted_GetRef();
		Ticket.AccountIndex = People[I];
		// A swapped key must have a different silhouette even when its engraved number is hard to read.
		TArray<int32> OtherShapes;
		for (int32 J = 0; J < UE_ARRAY_COUNT(Accounts); ++J)
		{
			if (J % UE_ARRAY_COUNT(Shapes) != People[I] % UE_ARRAY_COUNT(Shapes)) OtherShapes.Add(J);
		}
		Ticket.CopyIndex = OtherShapes[Random.RandRange(0, OtherShapes.Num() - 1)];
		const int32 Count = Random.RandRange(2, 3);
		for (int32 J = 0; J < Count; ++J)
		{
			int32 Product = Random.RandRange(0, UE_ARRAY_COUNT(Products) - 1);
			while (Ticket.Products.Contains(Product))
			{
				Product = (Product + 1) % UE_ARRAY_COUNT(Products);
			}
			Ticket.Products.Add(Product);
		}
	}

	// First night opens on an ordinary transaction. Aliens can wear any customer's face.
	const int32 FirstPossible = ShiftNumber == 1 ? 1 : 0;
	TArray<int32> AvailableSlots;
	for (int32 I = FirstPossible; I < CustomersPerShift; ++I)
	{
		AvailableSlots.Add(I);
	}
	const int32 Intruders = Random.RandRange(2, ShiftNumber == 1 ? 3 : 4);
	for (int32 I = 0; I < Intruders; ++I)
	{
		const int32 Pick = Random.RandRange(0, AvailableSlots.Num() - 1);
		// Include one forged tag and one authentic tag carried by an impostor each night.
		const bool bCopiedTag = I == 0 || (I > 1 && Random.RandRange(0, 1) != 0);
		const int32 Detail = Random.RandRange(0, UE_ARRAY_COUNT(WithCopiedTag) - 1);
		Tickets[AvailableSlots[Pick]].Discrepancies = bCopiedTag ? WithCopiedTag[Detail] : WithMatchingTag[Detail];
		AvailableSlots.RemoveAtSwap(Pick);
	}
	for (const FTicket& Ticket : Tickets)
	{
		if (Ticket.Discrepancies == 0)
		{
			for (int32 Product : Ticket.Products)
			{
				TargetCents += Products[Product].Cents;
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
	bUsedFile = false;
	Scanned = 0;
	SubtotalCents = 0;
	LastDetail = FString::Printf(TEXT("\"%s\""), Accounts[Appearance()].Arrival);
	return true;
}

int32 FS47MidnightCounter::Appearance() const
{
	return bAtCounter ? Tickets[TicketsClosed].AccountIndex : INDEX_NONE;
}

int32 FS47MidnightCounter::ObservedTagIndex() const
{
	if (!bAtCounter) return INDEX_NONE;
	const FTicket& Ticket = Tickets[TicketsClosed];
	return (Ticket.Discrepancies & Tag) ? Ticket.CopyIndex : Ticket.AccountIndex;
}

FString FS47MidnightCounter::TagShape(int32 TagIndex)
{
	if (TagIndex < 0 || TagIndex >= UE_ARRAY_COUNT(Accounts)) return {};
	return Shapes[TagIndex % UE_ARRAY_COUNT(Shapes)];
}

FString FS47MidnightCounter::TagStamp(int32 TagIndex)
{
	if (TagIndex < 0 || TagIndex >= UE_ARRAY_COUNT(Accounts)) return {};
	return Accounts[TagIndex].Tag;
}

FString FS47MidnightCounter::CustomerName() const
{
	return bAtCounter ? Accounts[Appearance()].Name : TEXT("");
}

FString FS47MidnightCounter::Summary() const
{
	if (!bAtCounter)
	{
		return LastDetail;
	}
	const FTicket& Ticket = Tickets[TicketsClosed];
	const FAccount& Owner = Accounts[Ticket.AccountIndex];
	const FAccount& Shown = Accounts[Ticket.CopyIndex];
	FString Page = FString::Printf(TEXT("Sale %d/%d   |   %d/%d bagged   |   %s"), TicketsClosed + 1,
		CustomersPerShift, Scanned, Ticket.Products.Num(), *TillAmount(SubtotalCents));
	if (bReadCard)
	{
		Page += FString::Printf(TEXT("\nCard: %s   %s   DOB %s"), Owner.Name, Owner.Account,
			(Ticket.Discrepancies & Birth) ? Shown.Birth : Owner.Birth);
	}
	if (bUsedFile)
	{
		Page += FString::Printf(TEXT("\nCounty file: %s   %s   DOB %s   key tag %s, stamped %s\nTonight: %s   /   collection: %s"),
			Owner.Name, Owner.Account, Owner.Birth, *TagShape(Ticket.AccountIndex), *TagStamp(Ticket.AccountIndex), Owner.Dispatch, Owner.Docket);
	}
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
		{A::Lookup, TEXT("Scan the fuel card at the dispatch terminal")}, {A::AskRoute, TEXT("Ask where dispatch sent them")},
		{A::AskAccount, TEXT("Ask what they were sent to collect")}
	};
	const FTicket& Ticket = Tickets[TicketsClosed];
	if (Scanned < Ticket.Products.Num())
	{
		const FProduct& Next = Products[Ticket.Products[Scanned]];
		Result.Add({A::Scan, FString::Printf(TEXT("Scan and bag %s   %s"), Next.Name, *TillAmount(Next.Cents))});
	}
	else
	{
		Result.Add({A::Serve, FString::Printf(TEXT("Ring up sale   %s"), *TillAmount(SubtotalCents))});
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
	FTicket& Ticket = Tickets[TicketsClosed];
	const FAccount& Owner = Accounts[Ticket.AccountIndex];
	const FAccount& Shown = Accounts[Ticket.CopyIndex];
	switch (Action)
	{
	case A::Inspect:
		LastDetail = FString::Printf(TEXT("The brass tag on the counter is %s, stamped %s."),
			*TagShape(ObservedTagIndex()), *TagStamp(ObservedTagIndex()));
		return true;
	case A::ReadID:
		bReadCard = true;
		LastDetail = TEXT("The signature is worn smooth under the laminate. The account number and date are clear.");
		return true;
	case A::Lookup:
		bUsedFile = true;
		LastDetail = TEXT("County dispatch confirmed this run by landline before opening. Check the card, key tag and driver's answers against the file.");
		return true;
	case A::AskRoute:
		LastDetail = FString::Printf(TEXT("\"Dispatch sent me to %s tonight.\""),
			(Ticket.Discrepancies & Route) ? Shown.Dispatch : Owner.Dispatch);
		return true;
	case A::AskAccount:
		LastDetail = FString::Printf(TEXT("\"I'm down to collect %s. Same order they phoned in.\""),
			(Ticket.Discrepancies & Docket) ? Shown.Docket : Owner.Docket);
		return true;
	case A::Scan:
	{
		if (!Ticket.Products.IsValidIndex(Scanned))
		{
			return false;
		}
		const FProduct& Product = Products[Ticket.Products[Scanned++]];
		SubtotalCents += Product.Cents;
		LastDetail = FString::Printf(TEXT("Scanner chirps. %s goes into the bag. Subtotal %s."), Product.Name, *TillAmount(SubtotalCents));
		return true;
	}
	case A::Serve:
		if (Scanned != Ticket.Products.Num())
		{
			return false;
		}
		Ticket.bServed = true;
		TillCents += SubtotalCents;
		AliensServed += (Ticket.Discrepancies != 0);
		LastDetail = FString::Printf(TEXT("Receipt %02d. %s paid %s and took the bag."), TicketsClosed + 1, Owner.Name, *TillAmount(SubtotalCents));
		break;
	case A::Refuse:
		LocalsRefused += (Ticket.Discrepancies == 0);
		LastDetail = FString::Printf(TEXT("Dispatch log %02d: suspicious card use reported for %s. Sale blocked. Goods retained."), TicketsClosed + 1, Owner.Name);
		break;
	default:
		return false;
	}
	bAtCounter = false;
	++TicketsClosed;
	return true;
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
		const TCHAR* Outcome = bAlien ? (Ticket.bServed ? TEXT("alien admitted") : TEXT("alien turned away"))
			: (Ticket.bServed ? TEXT("local served") : TEXT("local turned away"));
		Report += FString::Printf(TEXT("\n%s: %s"), Accounts[Ticket.AccountIndex].Name, Outcome);
		if (bAlien)
		{
			TArray<FString> Details;
			if (Ticket.Discrepancies & Birth) Details.Add(TEXT("date of birth"));
			if (Ticket.Discrepancies & Tag) Details.Add(TEXT("key tag"));
			if (Ticket.Discrepancies & Route) Details.Add(TEXT("destination"));
			if (Ticket.Discrepancies & Docket) Details.Add(TEXT("collection order"));
			Report += TEXT(" (mismatch: ") + FString::Join(Details, TEXT(", ")) + TEXT(")");
		}
	}
	return Report;
}

void FS47MidnightCounter::SelfTest(TFunctionRef<void(bool, const FString&)> Check)
{
	using A = ES47MidnightAction;
	FS47MidnightCounter Clerk;
	Clerk.Start(47);
	bool bEvidenceMatches = true;
	bool bNoDoublePosting = true;
	int32 CopiedTags = 0, AliensWithMatchingTag = 0;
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
		AliensWithMatchingTag += Mismatches > 0 && !bTagWrong;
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
	Check(Clerk.Completed() == CustomersPerShift && Clerk.WrongRefusals() == 1 && Clerk.EscapedAliens() >= 2,
		TEXT("Midnight shift: a fresh till and the same roster record a wrongful refusal and admitted aliens"));
}
