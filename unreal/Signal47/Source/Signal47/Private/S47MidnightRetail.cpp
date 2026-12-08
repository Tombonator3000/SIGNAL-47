#include "S47MidnightRetail.h"

#include "HAL/IConsoleManager.h"
#include "Math/RandomStream.h"
#include "S47Json.h"

int FS47MidnightRetail::Stock(int Row) const { return Row>=0 && Row<RowCount ? Display[0].Units[Row] : 0; }
int FS47MidnightRetail::ReserveStock(int Row) const { return Row>=0 && Row<RowCount ? Display[1].Units[Row] : 0; }
int FS47MidnightRetail::FreeBackstock(int Row) const { return BinCapacity-Bins[Row]-(Carrying==Row ? 1 : 0); }

int FS47MidnightRetail::TakeAvailable(int Rows,FDisplay& From,int* HandPacksAtTill)
{
	for (int Row=0; Row<RowCount; ++Row)
	{
		const int Bit=1<<Row;
		if (!(Rows&Bit) || From.Units[Row]<=0) continue;
		Rows &= ~Bit;
		if (From.Take(Row)!=EOrigin::HandPacked) continue;
		if (HandPacksAtTill) *HandPacksAtTill|=Bit;
		else ++TakenByShoppers;
	}
	return Rows;
}
int FS47MidnightRetail::PickForCounter(int Rows,bool FromReserve)
{
	FDisplay& From=Display[FromReserve];
	const int Missing=TakeAvailable(Rows,From,&From.HandAtTill);
	From.AtTill|=Rows & ~Missing;
	return Missing;
}
void FS47MidnightRetail::SettleBasket(ES47BasketOutcome Outcome)
{
	for (FDisplay& From:Display)
	{
		for (int Row=0; Row<RowCount; ++Row)
		{
			if (!(From.AtTill & (1<<Row))) continue;
			const bool Hand=(From.HandAtTill & (1<<Row))!=0;
			switch (Outcome)
			{
			case ES47BasketOutcome::Sold: ++Paid[Row]; TakenByShoppers+=Hand; break;
			case ES47BasketOutcome::Returned: From.Put(Row,Hand?EOrigin::HandPacked:EOrigin::Delivered); ++Restored[Row]; break;
			case ES47BasketOutcome::Forfeited: break;
			}
		}
		From.AtTill=From.HandAtTill=0;
	}
}

void FS47MidnightRetail::ReturnFromTill(int Rows)
{
	for (FDisplay& From:Display)
	{
		for (int Row=0; Row<RowCount; ++Row)
		{
			const int Bit=1<<Row;
			if (!(Rows & From.AtTill & Bit)) continue;
			From.Put(Row,(From.HandAtTill & Bit) ? EOrigin::HandPacked : EOrigin::Delivered);
			++Restored[Row];
			From.AtTill&=~Bit; From.HandAtTill&=~Bit; Rows&=~Bit;
		}
	}
}

bool FS47MidnightRetail::TakeUnpaidCola(bool FromReserve)
{
	FDisplay& From=Display[FromReserve];
	if (UnpaidCola || From.Units[0]<=0) return false;
	UnpaidCola=From.Take(0);
	return true;
}
bool FS47MidnightRetail::CanReturnColaToFront() const
{
	int Committed=RowCapacity-Display[0].Free(0)+int(Carrying==0);
	for (int I=Placed; I<Packed; ++I) if (PackedRows[I]==0) ++Committed;
	return Committed<RowCapacity;
}
bool FS47MidnightRetail::ReturnUnpaidCola(bool ToReserve)
{
	if (!UnpaidCola || !(ToReserve ? Display[1].Free(0)>0 : CanReturnColaToFront())) return false;
	Display[ToReserve].Put(0,*UnpaidCola);
	return LoseUnpaidCola();
}
bool FS47MidnightRetail::LoseUnpaidCola()
{
	const bool HadCola=UnpaidCola.has_value();
	UnpaidCola.reset();
	return HadCola;
}
int FS47MidnightRetail::Missing() const
{
	int MissingUnits = 0;
	for (int Units : Display[0].Units) MissingUnits += RowCapacity - Units;
	return MissingUnits;
}

int FS47MidnightRetail::Backstock(int Row) const
{
	return Row>=0 && Row<RowCount ? Bins[Row] : 0;
}
int FS47MidnightRetail::LastCount(int Row) const
{
	return Row>=0 && Row<RowCount ? Counted[Row] : -1;
}
bool FS47MidnightRetail::SignCount(int Row,int Count)
{
	if (Row<0 || Row>=RowCount || Count<0 || Count>BinCapacity) return false;
	if (Count!=Bins[Row]) { Variance[Row]=true; return false; }
	if (Variance[Row]) ++Corrected;
	Variance[Row]=false; Counted[Row]=Count;
	return true;
}
bool FS47MidnightRetail::NeedsRecount(int Row) const
{
	return Row>=0 && Row<RowCount && Variance[Row];
}
bool FS47MidnightRetail::CanPick(int Row) const
{
	return Carrying<0 && !Remaining() && Backstock(Row)>0 && !NeedsRecount(Row) && LastCount(Row)==Backstock(Row);
}
bool FS47MidnightRetail::CanReceiveDelivery(bool ToBackroom) const
{
	if (Received) return false;
	for (int Row=0; Row<RowCount; ++Row)
		if ((ToBackroom || Display[1].Free(Row)<=0) && FreeBackstock(Row)<=0) return false;
	return true;
}
bool FS47MidnightRetail::ReceiveDelivery(bool ToBackroom)
{
	if (!CanReceiveDelivery(ToBackroom)) return false;
	for (int Row=0; Row<RowCount; ++Row)
	{
		if (ToBackroom || Display[1].Free(Row)<=0) ++Bins[Row];
		else Display[1].Put(Row);
	}
	Received=true;
	return true;
}

void FS47MidnightRetail::CloseStock(FS47MidnightStockTake& Out) const
{
	Out.Recorded=true; Out.Shelf=Display[0].Units; Out.Reserve=Display[1].Units; Out.Bins=Bins;
	// A picked single pack goes back to the space it left in its bin at relief.
	if (Carrying>=0) ++Out.Bins[Carrying];
	Out.Remaining=Remaining();
	for (int I=0; I<Out.Remaining; ++I) Out.Carton[I]=PackedRows[Placed+I];
}

void FS47MidnightRetail::OpenStock(const FS47MidnightStockTake& In)
{
	Display[0].Units=In.Shelf; Display[1].Units=In.Reserve; Bins=In.Bins;
	PackedRows=In.Carton; Placed=0; Packed=In.Remaining;
}
int FS47MidnightRetail::ReceivePurchased(int Row,int Offered)
{
	if(Row<0 || Row>=RowCount || Offered<=0) return 0;
	const int Space=FreeBackstock(Row);
	if (Space<=0) return 0;
	const int ReceivedNow=Offered<Space ? Offered : Space;
	Bins[Row]+=ReceivedNow;
	return ReceivedNow;
}
bool FS47MidnightRetail::PickPack(int Row)
{
	if (!CanPick(Row)) return false;
	--Bins[Row]; Carrying=Row; return true;
}
bool FS47MidnightRetail::ReturnPack(int Row)
{
	if (Row<0 || Row!=Carrying) return false;
	++Bins[Row]; Carrying=-1; return true;
}
bool FS47MidnightRetail::ShelfPack(int Row)
{
	if (Row<0 || Row!=Carrying || Display[0].Free(Row)<=0) return false;
	Display[0].Put(Row,EOrigin::HandPacked); ++ShelvedByHand; Carrying=-1;
	if (!Missing()) StockDutyDone=true;
	return true;
}
bool FS47MidnightRetail::CanPackCarton() const
{
	if (Carrying>=0 || Remaining()) return false;
	for (int Row=0; Row<RowCount; ++Row)
		if (Display[0].Free(Row)>0 && Bins[Row]>0 && !NeedsRecount(Row)) return true;
	return false;
}
bool FS47MidnightRetail::PackCarton()
{
	if (!CanPackCarton()) return false;
	Placed = Packed = 0;
	for (int Depth = 0; Depth < RowCapacity; ++Depth)
		for (int Row = 0; Row < RowCount; ++Row)
			if (Depth < Display[0].Free(Row) && Bins[Row]>0 && !NeedsRecount(Row))
			{
				PackedRows[Packed++]=Row; --Bins[Row];
			}
	return true;
}

int FS47MidnightRetail::NextRow() const
{
	return Remaining() ? PackedRows[Placed] : -1;
}

int FS47MidnightRetail::Remaining() const
{
	return Packed - Placed;
}

bool FS47MidnightRetail::Place(int Row)
{
	if (Row < 0 || Row != NextRow() || Display[0].Free(Row) <= 0) return false;
	Display[0].Put(Row);
	++Placed;
	if (!Remaining())
	{
		++SignedCartons;
		bool HeldRow=false;
		for (int I=0; I<RowCount; ++I) if (NeedsRecount(I) && Display[0].Units[I]<RowCapacity) HeldRow=true;
		if (!HeldRow) StockDutyDone=true;
	}
	return true;
}

bool FS47MidnightRetail::SelfTest()
{
	FS47MidnightRetail Returned;
	if (!Returned.SignCount(0,3) || !Returned.PickPack(0) || !Returned.ShelfPack(0) ||
		Returned.PickForCounter(1,false) || Returned.HandPacksTaken()!=0) return false;
	Returned.SettleBasket(ES47BasketOutcome::Returned);
	if (Returned.Stock(0)!=3 || Returned.HandPacksTaken()!=0 || Returned.PickForCounter(1,false)) return false;
	Returned.SettleBasket(ES47BasketOutcome::Sold);
	Returned.SettleBasket(ES47BasketOutcome::Sold);
	if(Returned.HandPacksTaken()!=1 || Returned.PaidRows()[0]!=1 || Returned.ReturnedRows()[0]!=1 ||
		!Returned.SignCount(0,2) || !Returned.PickPack(0) || !Returned.ShelfPack(0) ||
		!Returned.TakeUnpaidCola() || !Returned.LoseUnpaidCola() || Returned.Stock(0)!=2 ||
		Returned.HandPacksTaken()!=1 || Returned.PaidRows()[0]!=1) return false;
	// s47.caliche.LocalPatience: a put-back extra returns one unit to its own row; the rest of the basket still sells.
	FS47MidnightRetail PutBack;
	if (PutBack.PickForCounter(3,false) || PutBack.Stock(0)!=1 || PutBack.Stock(1)!=1) return false;
	PutBack.ReturnFromTill(2);
	PutBack.ReturnFromTill(2);
	PutBack.SettleBasket(ES47BasketOutcome::Sold);
	if (PutBack.Stock(1)!=2 || PutBack.Stock(0)!=1 || PutBack.PaidRows()[0]!=1 || PutBack.PaidRows()[1]!=0 || PutBack.ReturnedRows()[1]!=1) return false;
	FS47MidnightRetail Paid;
	Paid.ReceiveDelivery(true);
	for (int Row=0; Row<RowCount; ++Row)
	{
		if (!Paid.SignCount(Row,4) || !Paid.ReceivePurchased(Row,1) || Paid.CanPick(Row) ||
			Paid.Backstock(Row)!=5 || Paid.ReceivePurchased(Row,1) || !Paid.SignCount(Row,5) || !Paid.PickPack(Row) ||
			Paid.ShelfPack((Row+1)%RowCount) || !Paid.ShelfPack(Row) || Paid.Backstock(Row)!=4 || Paid.Stock(Row)!=3) return false;
	}
	FS47MidnightRetail B;
	if (B.SignCount(0,2) || !B.NeedsRecount(0) || B.PickPack(0) || B.LastCount(0)!=-1 || !B.SignCount(0,3) || B.CorrectedVariances()!=1 || !B.PickPack(0) ||
		B.PickPack(1) || B.PackCarton() || B.ShelfPack(1) || B.LastCount(0)!=3 || B.Backstock(0)!=2 ||
		B.ReturnPack(1) || !B.ReturnPack(0) || B.ReturnPack(0)) return false;
	B.ReceiveDelivery(true); B.ReceiveDelivery(false);
	if (B.Backstock(0)!=4 || B.PickPack(0) || !B.SignCount(0,4) || !B.PickPack(0) || !B.ShelfPack(0) || B.ShelfPack(0) || B.Stock(0)!=3 ||
		!B.SignCount(0,3) || !B.PickPack(0) || B.ShelfPack(0) || !B.ReturnPack(0) || B.Backstock(0)!=3) return false;
	for (int Row=1; Row<RowCount; ++Row) if (!B.SignCount(Row,4) || !B.PickPack(Row) || !B.ShelfPack(Row)) return false;
	if (!B.StockWorkDone() || B.CompletedCartons()!=0 || B.ManualPacks()!=3 || B.TakeAvailable(7,B.Display[0]) || B.HandPacksTaken()!=3) return false;
	FS47MidnightRetail HeldBin;
	HeldBin.SignCount(0,0);
	if (!HeldBin.PackCarton() || HeldBin.Remaining()!=2 || HeldBin.Backstock(0)!=3 ||
		!HeldBin.Place(1) || !HeldBin.Place(2) || HeldBin.CanPackCarton() || HeldBin.StockWorkDone()) return false;
	if (!HeldBin.SignCount(0,3) || !HeldBin.PickPack(0) || !HeldBin.ShelfPack(0) || !HeldBin.StockWorkDone()) return false;
	FS47MidnightRetail ReceivingWithPack;
	if (ReceivingWithPack.ReceivePurchased(0,2)!=2 || !ReceivingWithPack.SignCount(0,BinCapacity) ||
		!ReceivingWithPack.PickPack(0) || ReceivingWithPack.ReceiveDelivery(true) ||
		ReceivingWithPack.Backstock(1)!=3 || !ReceivingWithPack.ReturnPack(0) ||
		ReceivingWithPack.Backstock(0)!=BinCapacity || !ReceivingWithPack.ReceiveDelivery(false)) return false;
	FS47MidnightRetail Visitor;
	if (Visitor.LoseUnpaidCola() || Visitor.ReturnUnpaidCola(false)) return false;
	if (!Visitor.SignCount(0,3) || !Visitor.PickPack(0) || !Visitor.ShelfPack(0) ||
		!Visitor.TakeUnpaidCola() || Visitor.TakeUnpaidCola() || Visitor.HandPacksTaken() ||
		!Visitor.ReturnUnpaidCola(false) || Visitor.ReturnUnpaidCola(false) || Visitor.Stock(0)!=3 ||
		Visitor.TakeAvailable(1,Visitor.Display[0]) || Visitor.HandPacksTaken()!=1) return false;
	if (!Visitor.TakeUnpaidCola() || !Visitor.LoseUnpaidCola() || Visitor.LoseUnpaidCola() || Visitor.ReturnUnpaidCola(true)) return false;
	FS47MidnightRetail Committed;
	if (!Committed.TakeUnpaidCola() || !Committed.PackCarton() || Committed.CanReturnColaToFront() ||
		Committed.ReturnUnpaidCola(false) || !Committed.ReturnUnpaidCola(true)) return false;
	while (Committed.Remaining()) if (!Committed.Place(Committed.NextRow())) return false;
	Committed.ReceiveDelivery(false);
	if (Committed.ReserveStock(0)!=3 || Committed.Backstock(0)!=2) return false;
	FS47MidnightRetail ReceivedFront;
	ReceivedFront.ReceiveDelivery(false); ReceivedFront.ReceiveDelivery(true);
	if (ReceivedFront.ReserveStock(0)!=3 || ReceivedFront.Backstock(0)!=3 || ReceivedFront.TakeAvailable(7,ReceivedFront.Display[1])) return false;
	FS47MidnightRetail Visit;
	// Two different products come from the display. Once it is empty only the physical reserve can fill this request.
	if (Visit.TakeAvailable(5,Visit.Display[0]) || Visit.TakeAvailable(5,Visit.Display[0]) || Visit.TakeAvailable(7,Visit.Display[0])!=5) return false;
	if (Visit.Stock(1)!=1 || Visit.TakeAvailable(5,Visit.Display[1]) || Visit.TakeAvailable(5,Visit.Display[1]) || Visit.TakeAvailable(5,Visit.Display[1])!=5) return false;
	if (Visit.ReserveStock(1)!=2 || Visit.ReserveStock(0) || Visit.ReserveStock(2)) return false;
	FS47MidnightRetail Shelf;
	if (Shelf.TakeAvailable(1,Shelf.Display[0]) || Shelf.TakeAvailable(1,Shelf.Display[0]) || Shelf.TakeAvailable(1,Shelf.Display[0])!=1) return false;
	if (!Shelf.PackCarton() || Shelf.Remaining() != 5 || Shelf.PackCarton()) return false;
	if (Shelf.Place(1) || Shelf.Place(-1) || Shelf.Remaining() != 5 || Shelf.Stock(0) != 0) return false;
	if (!Shelf.Place(0) || Shelf.NextRow() != 1 || Shelf.TakeAvailable(4,Shelf.Display[0])) return false;
	// Interrupt the job to serve someone. Returning to the case resumes at the next physical pack.
	if (Shelf.PackCarton() || !Shelf.Place(1) || !Shelf.Place(2) || !Shelf.Place(0) || !Shelf.Place(0)) return false;
	if (Shelf.Remaining() || Shelf.CompletedCartons() != 1 || Shelf.Place(-1) || Shelf.Place(0)) return false;
	if (!Shelf.PackCarton() || Shelf.NextRow() != 2 || Shelf.Remaining() != 1) return false;
	return Shelf.Place(2) && !Shelf.Missing() && !Shelf.PackCarton() && Shelf.CompletedCartons() == 2 &&
		FS47MidnightShelves::SelfTest() && S47MidnightShelfSave::SelfTest();
}

namespace
{
	TAutoConsoleVariable<int32> CVarCalicheWholeShop(TEXT("s47.caliche.WholeShop"),1,
		TEXT("Whole-shop stock: 1 the snack and motor endcaps, the cooler and the travel rack hold real units that shoppers take, the day shift leaves gaps, "
			"and the clerk restocks them with one carton per section from the stockroom rack; orders and the timecard carry them. "
			"0 as d312: only the three grocery rows are stocked, everything else is scenery."));
	using EP=ES47Product;
}

// Physical order inside each section: the authored deck from the top down (see the marks in S47MidnightStation.cpp).
const FS47MidnightShelves::FFacing FS47MidnightShelves::Facings[FacingCount]={
	{EP::Peanuts,1,4},{EP::SunflowerSeeds,1,4},{EP::MintGum,1,6},
	{EP::MotorOil,2,3},{EP::SparkPlug,2,4},{EP::LampFuse,2,4},{EP::HoseTape,2,3},{EP::FlashlightBulb,2,4},
	{EP::OrangeSoda,3,6},
	{EP::RoadAtlas,4,3},{EP::Postcards,4,4},{EP::WorkGloves,4,3},
};
// Case prices are about a quarter of shelf value, as the mixed grocery lot is.
const FS47MidnightShelves::FSection FS47MidnightShelves::Sections[SectionCount]={
	{TEXT("GROCERY"),0,0,0,0},
	{TEXT("SNACKS"),0,3,6,200},
	{TEXT("MOTOR"),3,5,4,650},
	{TEXT("COOLER"),8,1,12,200},
	{TEXT("TRAVEL"),9,3,4,800},
};

bool FS47MidnightShelves::Enabled() { return CVarCalicheWholeShop.GetValueOnAnyThread()!=0; }
int FS47MidnightShelves::FacingOf(ES47Product Product)
{
	for (int F=0; F<FacingCount; ++F) if (Facings[F].Product==Product) return F;
	return -1;
}
int FS47MidnightShelves::SectionOf(ES47Product Product)
{
	if (S47Products::StockRow(Product)>=0) return 0;
	const int F=FacingOf(Product);
	return F<0 ? -1 : Facings[F].Section;
}
std::array<int,FS47MidnightShelves::FacingCount> FS47MidnightShelves::Full()
{
	std::array<int,FacingCount> Out{};
	for (int F=0; F<FacingCount; ++F) Out[F]=Facings[F].Capacity;
	return Out;
}
std::array<int,FS47MidnightShelves::FacingCount> FS47MidnightShelves::Standing()
{
	std::array<int,FacingCount> Out{};
	Out.fill(StandingLevel);
	return Out;
}
int FS47MidnightShelves::Gaps(int Section) const
{
	if (!ValidSection(Section)) return 0;
	int Out=0;
	for (int F=Sections[Section].First; F<Sections[Section].First+Sections[Section].Count; ++F) Out+=Facings[F].Capacity-Units[F];
	return Out;
}
int FS47MidnightShelves::BackIn(int Section) const
{
	if (!ValidSection(Section)) return 0;
	int Out=0;
	for (int F=Sections[Section].First; F<Sections[Section].First+Sections[Section].Count; ++F) Out+=Backs[F];
	return Out;
}
int FS47MidnightShelves::LowFacings(int Section) const
{
	if (!ValidSection(Section)) return 0;
	int Out=0;
	for (int F=Sections[Section].First; F<Sections[Section].First+Sections[Section].Count; ++F) Out+=Low(F);
	return Out;
}

int FS47MidnightShelves::Pick(int ProductMask)
{
	int Missing=0;
	for (int F=0; F<FacingCount; ++F)
	{
		const int Bit=ProductBit(Facings[F].Product);
		if (!(ProductMask & Bit)) continue;
		if (Units[F]>0) { --Units[F]; ++AtTill[F]; }
		else { Missing|=Bit; ++Short; }
	}
	return Missing;
}
void FS47MidnightShelves::Settle(ES47BasketOutcome Outcome)
{
	for (int F=0; F<FacingCount; ++F)
	{
		const int Held=AtTill[F];
		AtTill[F]=0;
		switch (Outcome)
		{
		case ES47BasketOutcome::Sold: Sold+=Held; SoldValue+=Held*S47Products::Get(Facings[F].Product).Cents; break;
		case ES47BasketOutcome::Returned: Units[F]+=Held; break;
		case ES47BasketOutcome::Forfeited: break;
		}
	}
}

// S5 Restless: a unit leaves the facing outside any basket; Restore is its way back (never beyond what the facing holds with the till's share).
bool FS47MidnightShelves::Lift(int Facing)
{
	if (!Valid(Facing) || Units[Facing]<=0) return false;
	--Units[Facing]; ++Lifted;
	return true;
}
bool FS47MidnightShelves::Restore(int Facing)
{
	// Only a lifted unit comes back. Review 8 Dec: when the clerk has filled the gap meanwhile, it goes to the back store
	// (never past its capacity) instead of vanishing uncounted.
	if (!Valid(Facing) || Lifted<=0) return false;
	--Lifted;
	if (Free(Facing)>0) ++Units[Facing];
	else if (Backs[Facing]<BackCapacity) ++Backs[Facing];
	return true;
}

void FS47MidnightShelves::DayShift(int Seed,int Night)
{
	Debit=0; DaySold=0;
	if (Night%4==1) for (int& Units_:Backs) Units_=FMath::Max(Units_,int(StandingLevel));
	for (int Section=1; Section<SectionCount; ++Section)
	{
		if (!(Ordered & (1<<Section))) continue;
		for (int F=Sections[Section].First; F<Sections[Section].First+Sections[Section].Count; ++F)
			Backs[F]=FMath::Min(int(BackCapacity),Backs[F]+Sections[Section].CaseUnits);
	}
	Ordered=0;
	// The day clerk sells from the shelves and leaves the gaps. Night one teaches one section and never empties a facing;
	// nights two and three touch two sections; from night four every section, and a facing can be left empty.
	FRandomStream Day(int32(HashCombineFast(GetTypeHash(uint32(Seed)^0x53484C46u),GetTypeHash(Night))));
	int Active=1<<1;
	if (Night>=2 && Night<=3) Active|=1<<(2+Day.RandRange(0,2));
	if (Night>=4) Active=0x1E;
	const int Floor=Night>=4 ? 0 : 1;
	const int Take=Night<4 ? 3 : FMath::Min(2+Night/4,5);
	for (int Section=1; Section<SectionCount; ++Section)
	{
		if (!(Active & (1<<Section))) continue;
		const FSection& Sec=Sections[Section];
		// Night one takes one unit from each facing in turn, so every facing keeps all but one of its units.
		if (Night<=1)
		{
			for (int F=Sec.First, I=0; F<Sec.First+Sec.Count && I<Take; ++F)
				if (Units[F]>Floor) { --Units[F]; ++DaySold; ++I; }
			continue;
		}
		for (int I=0; I<Take; ++I)
		{
			int Open=0;
			for (int F=Sec.First; F<Sec.First+Sec.Count; ++F) Open+=Units[F]>Floor;
			if (!Open) break;
			int Choice=Day.RandRange(0,Open-1);
			for (int F=Sec.First; F<Sec.First+Sec.Count; ++F)
				if (Units[F]>Floor && Choice--==0) { --Units[F]; ++DaySold; break; }
		}
	}
}

bool FS47MidnightShelves::CanPack(int Section) const
{
	if (!ValidSection(Section) || Carton>=0) return false;
	for (int F=Sections[Section].First; F<Sections[Section].First+Sections[Section].Count; ++F)
		if (Free(F)>0 && Backs[F]>0) return true;
	return false;
}
bool FS47MidnightShelves::Pack(int Section)
{
	if (!CanPack(Section)) return false;
	int Total=0;
	for (int F=Sections[Section].First; F<Sections[Section].First+Sections[Section].Count; ++F)
	{
		const int Units_=FMath::Min3(Free(F),Backs[F],int(CartonCapacity)-Total);
		InCarton[F]=Units_; Backs[F]-=Units_; Total+=Units_;
	}
	Carton=Section;
	return true;
}
int FS47MidnightShelves::CartonLeft() const
{
	int Out=0;
	for (int Units_:InCarton) Out+=Units_;
	return Out;
}
int FS47MidnightShelves::NextFacing() const
{
	if (!ValidSection(Carton)) return -1;
	for (int F=Sections[Carton].First; F<Sections[Carton].First+Sections[Carton].Count; ++F) if (InCarton[F]>0) return F;
	return -1;
}
int FS47MidnightShelves::Place(int Section)
{
	if (Carton<0) return 0;
	if (Section!=Carton) return -1;
	const int F=NextFacing();
	int Placed=0;
	if (F>=0)
	{
		Placed=FMath::Min(InCarton[F],FMath::Max(Free(F),0));
		Units[F]+=Placed; InCarton[F]-=Placed;
		// Anything that no longer fits goes back to the stockroom with the empty carton.
		Backs[F]=FMath::Min(int(BackCapacity),Backs[F]+InCarton[F]); InCarton[F]=0;
	}
	if (!CartonLeft()) { ++Shelved; Carton=-1; }
	return Placed;
}

bool FS47MidnightShelves::Order(int Section)
{
	if (!ValidSection(Section) || (Ordered & (1<<Section))) return false;
	Ordered|=1<<Section; Debit+=Sections[Section].CaseCents;
	return true;
}

void FS47MidnightShelves::Close(FS47MidnightShelfTake& Out) const
{
	Out.Recorded=true;
	for (int F=0; F<FacingCount; ++F)
	{
		// A basket still at the till goes back on its shelf; an unfinished carton goes back to the stockroom.
		Out.Shelf[F]=FMath::Min(Units[F]+AtTill[F],Facings[F].Capacity);
		Out.Back[F]=FMath::Min(Backs[F]+InCarton[F],int(BackCapacity));
	}
	Out.OrderMask=Ordered;
}
bool FS47MidnightShelves::Open(const FS47MidnightShelfTake& In)
{
	if (!In.Recorded || (In.OrderMask & ~0x1E)) return false;
	for (int F=0; F<FacingCount; ++F)
		if (In.Shelf[F]<0 || In.Shelf[F]>Facings[F].Capacity || In.Back[F]<0 || In.Back[F]>BackCapacity) return false;
	*this=FS47MidnightShelves();
	Units=In.Shelf; Backs=In.Back; Ordered=In.OrderMask;
	return true;
}

bool FS47MidnightShelves::SelfTest()
{
	// The table: contiguous sections, one facing per product, and the grocery endcap's three lines stay in section 0.
	int Listed=0;
	for (int Section=1; Section<SectionCount; ++Section)
	{
		if (Sections[Section].First!=Listed || Sections[Section].Count<=0 || Sections[Section].CaseUnits<=0 || Sections[Section].CaseCents<=0) return false;
		for (int F=Listed; F<Listed+Sections[Section].Count; ++F)
			if (Facings[F].Section!=Section || FacingOf(Facings[F].Product)!=F || Facings[F].Capacity<=LowMark || S47Products::StockRow(Facings[F].Product)>=0) return false;
		Listed+=Sections[Section].Count;
	}
	if (Listed!=FacingCount || SectionOf(EP::Cola)!=0 || SectionOf(EP::Batteries)!=0 || SectionOf(EP::Coffee)!=-1 || SectionOf(EP::SaroFilm)!=-1 ||
		SectionOf(EP::Peanuts)!=1 || SectionOf(EP::OrangeSoda)!=3 || FacingOf(EP::Cola)!=-1) return false;
	const int Nuts=ProductBit(EP::Peanuts), Soda=ProductBit(EP::OrangeSoda), Atlas=ProductBit(EP::RoadAtlas), Cola=ProductBit(EP::Cola);
	const int NutsF=FacingOf(EP::Peanuts), AtlasF=FacingOf(EP::RoadAtlas), SodaF=FacingOf(EP::OrangeSoda);
	// A basket holds its units at the till; refused goods go back on the same shelf, sold goods are counted once.
	FS47MidnightShelves Till;
	if (Till.Pick(Nuts|Soda|Cola) || Till.Shelf(NutsF)!=3 || Till.Free(NutsF)!=0 || Till.Shelf(SodaF)!=5) return false;
	Till.Settle(ES47BasketOutcome::Returned);
	if (Till.Shelf(NutsF)!=4 || Till.Shelf(SodaF)!=6 || Till.SoldUnits()) return false;
	Till.Pick(Nuts); Till.Settle(ES47BasketOutcome::Sold);
	if (Till.SoldUnits()!=1 || Till.SoldCents()!=S47Products::Get(EP::Peanuts).Cents || Till.Shelf(NutsF)!=3 || Till.Free(NutsF)!=1) return false;
	Till.Pick(Nuts); Till.Settle(ES47BasketOutcome::Forfeited);
	if (Till.Shelf(NutsF)!=2 || Till.SoldUnits()!=1) return false;
	// An empty facing cannot supply a shopper; it shows low before it is out.
	FS47MidnightShelves Empty;
	for (int I=0; I<3; ++I) { if (Empty.Pick(Atlas)) return false; Empty.Settle(ES47BasketOutcome::Sold); }
	if (Empty.Pick(Atlas)!=Atlas || Empty.ShortUnits()!=1 || Empty.Shelf(AtlasF)!=0 || !Empty.Low(AtlasF) || Empty.Gaps(4)!=3) return false;
	// One carton per section: a full section has nothing to pack, the wrong section refuses, the right one fills facing by facing.
	if (Empty.CanPack(2) || Empty.Pack(2) || !Empty.Pack(4) || Empty.CartonSection()!=4 || Empty.CartonLeft()!=3 || Empty.Back(AtlasF)!=StandingLevel-3 ||
		Empty.Pack(1) || Empty.Place(2)!=-1 || Empty.Place(0)!=-1 || Empty.CartonLeft()!=3 || Empty.NextFacing()!=AtlasF) return false;
	if (Empty.Place(4)!=3 || Empty.Shelf(AtlasF)!=3 || Empty.CartonSection()!=-1 || Empty.CartonsShelved()!=1 || Empty.Place(4)!=0 || Empty.Gaps(4)) return false;
	// A unit sold while the carton is out frees its space; the carton holds what fitted when it was packed.
	FS47MidnightShelves Busy;
	Busy.Pick(Nuts); Busy.Settle(ES47BasketOutcome::Sold); Busy.Pick(ProductBit(EP::SunflowerSeeds));
	if (!Busy.Pack(1) || Busy.CartonLeft()!=1 || Busy.Pick(Nuts) || Busy.Place(1)!=1 || Busy.Shelf(NutsF)!=3 || Busy.CartonSection()!=-1) return false;
	Busy.Settle(ES47BasketOutcome::Returned);
	if (Busy.Shelf(NutsF)!=4 || Busy.Shelf(FacingOf(EP::SunflowerSeeds))!=4) return false;
	// The day shift is the same for a seed and night. Night one leaves gaps in the snacks only and never empties a facing.
	FS47MidnightShelves A, B;
	A.DayShift(47,1); B.DayShift(47,1);
	if (A.Units!=B.Units || !A.Gaps(1) || A.Gaps(2) || A.Gaps(3) || A.Gaps(4) || A.DayTaken()!=3) return false;
	for (int F=0; F<FacingCount; ++F) if (A.Shelf(F)<Facings[F].Capacity-1) return false;
	FS47MidnightShelves Late;
	Late.DayShift(47,8);
	for (int Section=1; Section<SectionCount; ++Section) if (!Late.Gaps(Section)) return false;
	// Van nights fill the stockroom to the standing level; a case ordered tonight arrives with the next clock-in.
	FS47MidnightShelves Orders;
	if (Orders.Order(0) || !Orders.Order(3) || Orders.Order(3) || !Orders.Order(1) || Orders.OrderCents()!=Sections[3].CaseCents+Sections[1].CaseCents) return false;
	FS47MidnightShelfTake Card;
	Orders.Close(Card);
	FS47MidnightShelves Next;
	if (!Next.Open(Card) || Next.OrderedMask()!=((1<<3)|(1<<1)) || Next.OrderCents()) return false;
	Next.DayShift(47,2);
	if (Next.Back(SodaF)!=BackCapacity || Next.Back(NutsF)!=FMath::Min(int(BackCapacity),Card.Back[NutsF]+Sections[1].CaseUnits) || Next.OrderedMask() ||
		Next.Back(AtlasF)!=StandingLevel) return false;
	Next.DayShift(47,5);
	for (int F=0; F<FacingCount; ++F) if (Next.Back(F)<StandingLevel) return false;
	// A card keeps an open carton in the stockroom and a basket on its shelf; a damaged card is refused.
	FS47MidnightShelves Carried;
	Carried.Pick(Nuts|Soda);
	FS47MidnightShelfTake Kept;
	Carried.Close(Kept);
	if (!Kept.Recorded || Kept.Shelf[NutsF]!=4 || Kept.Shelf[SodaF]!=6) return false;
	// S5 Restless: a pocketed unit leaves a gap the carton fills; put back, it is on the same facing; an empty facing gives nothing.
	FS47MidnightShelves Pocket;
	if (!Pocket.Lift(NutsF) || Pocket.Shelf(NutsF)!=3 || Pocket.Gaps(1)!=1 || Pocket.LiftedUnits()!=1 || !Pocket.Restore(NutsF) || Pocket.Restore(NutsF) ||
		Pocket.Shelf(NutsF)!=4 || Pocket.LiftedUnits()) return false;
	// Review 8 Dec: put back after the clerk filled the gap from the carton, the unit goes to the back store, not off the books.
	const int PocketBack=Pocket.Back(NutsF);
	if (!Pocket.Lift(NutsF) || !Pocket.Pack(1) || Pocket.Place(1)!=1 || Pocket.Shelf(NutsF)!=4 || Pocket.Back(NutsF)!=PocketBack-1 ||
		!Pocket.Restore(NutsF) || Pocket.Shelf(NutsF)!=4 || Pocket.Back(NutsF)!=PocketBack || Pocket.LiftedUnits()) return false;
	FS47MidnightShelves Bare;
	if (!Bare.Lift(AtlasF) || !Bare.Lift(AtlasF) || !Bare.Lift(AtlasF) || Bare.Lift(AtlasF) || Bare.Gaps(4)!=3) return false;
	FS47MidnightShelfTake Bad=Kept; Bad.Shelf[SodaF]=7;
	FS47MidnightShelfTake Unrecorded;
	FS47MidnightShelves Reader;
	return !Reader.Open(Bad) && !Reader.Open(Unrecorded) && Reader.Open(Kept) && Reader.Shelf(NutsF)==4;
}

void S47MidnightShelfSave::Write(const TSharedPtr<FJsonObject>& Handover,const FS47MidnightShelfTake& Take)
{
	if (!Handover.IsValid() || !Take.Recorded) return;
	auto Sections=S47J::New();
	S47J::Set(Sections,TEXT("version"),1);
	TArray<double> Shelf, Back;
	for (int F=0; F<FS47MidnightShelfTake::Facings; ++F) { Shelf.Add(Take.Shelf[F]); Back.Add(Take.Back[F]); }
	S47J::Set(Sections,TEXT("shelf"),Shelf);
	S47J::Set(Sections,TEXT("back"),Back);
	S47J::Set(Sections,TEXT("ordered"),Take.OrderMask);
	S47J::Set(Handover,TEXT("shelfSections"),Sections);
}
void S47MidnightShelfSave::Read(const TSharedPtr<FJsonObject>& Handover,FS47MidnightShelfTake& Out)
{
	Out=FS47MidnightShelfTake();
	const auto Sections=S47J::Obj(Handover,TEXT("shelfSections"));
	if (!Sections.IsValid() || S47J::Int(Sections,TEXT("version"))!=1) return;
	const TArray<double> Shelf=S47J::Nums(Sections,TEXT("shelf")), Back=S47J::Nums(Sections,TEXT("back"));
	const double Ordered=S47J::Num(Sections,TEXT("ordered"),-1.);
	if (Shelf.Num()!=FS47MidnightShelfTake::Facings || Back.Num()!=FS47MidnightShelfTake::Facings || Ordered!=int32(Ordered)) return;
	FS47MidnightShelfTake Take;
	for (int F=0; F<FS47MidnightShelfTake::Facings; ++F)
	{
		if (Shelf[F]!=int32(Shelf[F]) || Back[F]!=int32(Back[F])) return;
		Take.Shelf[F]=int32(Shelf[F]); Take.Back[F]=int32(Back[F]);
	}
	Take.OrderMask=int32(Ordered); Take.Recorded=true;
	// The same limits as a live shop. Anything outside them reads as a fresh shop.
	if (FS47MidnightShelves().Open(Take)) Out=Take;
}
bool S47MidnightShelfSave::SelfTest()
{
	FS47MidnightShelves Shop;
	Shop.DayShift(47,6);
	Shop.Order(2);
	FS47MidnightShelfTake Take, Back;
	Shop.Close(Take);
	auto Handover=S47J::New();
	Write(Handover,Take);
	Read(Handover,Back);
	if (!Back.Recorded || Back.Shelf!=Take.Shelf || Back.Back!=Take.Back || Back.OrderMask!=Take.OrderMask) return false;
	// An older card has no section field; a switched-off shop writes none.
	auto Old=S47J::New(), Off=S47J::New();
	Read(Old,Back);
	if (Back.Recorded) return false;
	Write(Off,FS47MidnightShelfTake());
	if (S47J::Has(Off,TEXT("shelfSections"))) return false;
	S47J::Obj(Handover,TEXT("shelfSections"))->SetNumberField(TEXT("ordered"),1);
	Read(Handover,Back);
	return !Back.Recorded;
}
