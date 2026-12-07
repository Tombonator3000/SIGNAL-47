#include "S47MidnightRetail.h"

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
	return Shelf.Place(2) && !Shelf.Missing() && !Shelf.PackCarton() && Shelf.CompletedCartons() == 2;
}
