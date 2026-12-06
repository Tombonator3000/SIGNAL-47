#include "S47MidnightRetail.h"

int FS47MidnightRetail::ProductRow(int Product)
{
	// These are the actual counter SKUs for cola, chile crackers and AA batteries.
	switch (Product)
	{
		case 6: return 0;
		case 1: return 1;
		case 2: return 2;
		default: return -1;
	}
}

int FS47MidnightRetail::Stock(int Row) const
{
	return Row >= 0 && Row < RowCount ? OnShelf[Row] : 0;
}

int FS47MidnightRetail::ReserveStock(int Row) const
{
	return Row >= 0 && Row < RowCount ? Reserve[Row] : 0;
}

int FS47MidnightRetail::PickRequested(int Rows, bool FromReserve)
{
	return TakeAvailable(Rows,FromReserve,nullptr);
}
int FS47MidnightRetail::TakeAvailable(int Rows,bool FromReserve,int* HandPacksAtTill)
{
	auto& Display = FromReserve ? Reserve : OnShelf;
	for (int Row=0; Row<RowCount; ++Row)
	{
		const int Bit=1<<Row;
		if ((Rows&Bit) && Display[Row]>0)
		{
			--Display[Row];
			auto& Origins=FromReserve ? ReserveHandPacked : HandPacked;
			if (Origins[Row][Display[Row]])
			{
				if (HandPacksAtTill) *HandPacksAtTill|=Bit;
				else ++TakenByShoppers;
				Origins[Row][Display[Row]]=false;
			}
			Rows &= ~Bit;
		}
	}
	return Rows;
}

int FS47MidnightRetail::FreeShelf(int Row) const
{
	return RowCapacity-OnShelf[Row]-((AtTill[0]>>Row)&1);
}
int FS47MidnightRetail::FreeReserve(int Row) const
{
	return RowCapacity-Reserve[Row]-((AtTill[1]>>Row)&1);
}
int FS47MidnightRetail::FreeBackstock(int Row) const
{
	return BinCapacity-Bins[Row]-(Carrying==Row ? 1 : 0);
}

int FS47MidnightRetail::PickForCounter(int Rows,bool FromReserve)
{
	const int Source=FromReserve ? 1 : 0;
	const int Missing=TakeAvailable(Rows,FromReserve,&HandAtTill[Source]);
	AtTill[Source]|=Rows & ~Missing;
	return Missing;
}
void FS47MidnightRetail::SettleBasket(bool ReturnToStock,bool Sold)
{
	for(int Source=0;Source<2;++Source)
	{
		auto& Units=Source ? Reserve : OnShelf;
		auto& Origin=Source ? ReserveHandPacked : HandPacked;
		for(int Row=0;Row<RowCount;++Row)
		{
			if (!(AtTill[Source] & (1<<Row))) continue;
			if(Sold)
			{
				++Paid[Row];
				if(HandAtTill[Source] & (1<<Row)) ++TakenByShoppers;
			}
			if(ReturnToStock)
			{
				// Keep each slot reserved until payment, including while the clerk works on the display.
				Origin[Row][Units[Row]++]=(HandAtTill[Source]&(1<<Row))!=0;
				++Restored[Row];
			}
		}
		AtTill[Source]=0; HandAtTill[Source]=0;
	}
}

bool FS47MidnightRetail::TakeUnpaidCola(bool FromReserve)
{
	auto& Display=FromReserve ? Reserve : OnShelf;
	auto& Origin=FromReserve ? ReserveHandPacked : HandPacked;
	if (UnpaidOutstanding || Display[0]<=0) return false;
	const int Slot=--Display[0];
	UnpaidOutstanding=true; UnpaidFromHand=Origin[0][Slot];
	Origin[0][Slot]=false;
	return true;
}
bool FS47MidnightRetail::CanReturnColaToFront() const
{
	int Committed=RowCapacity-FreeShelf(0)+int(Carrying==0);
	for (int I=Placed; I<Packed; ++I) if (PackedRows[I]==0) ++Committed;
	return Committed<RowCapacity;
}
bool FS47MidnightRetail::ReturnUnpaidCola(bool ToReserve)
{
	if (!UnpaidOutstanding) return false;
	if (ToReserve)
	{
		if (FreeReserve(0)<=0) return false;
		ReserveHandPacked[0][Reserve[0]++]=UnpaidFromHand; UnpaidOutstanding=false; return true;
	}
	if (!CanReturnColaToFront()) return false;
	HandPacked[0][OnShelf[0]++]=UnpaidFromHand; UnpaidOutstanding=false;
	return true;
}
bool FS47MidnightRetail::LoseUnpaidCola()
{
	if (!UnpaidOutstanding) return false;
	UnpaidOutstanding=false; return true;
}
int FS47MidnightRetail::Missing() const
{
	int MissingUnits = 0;
	for (int Units : OnShelf) MissingUnits += RowCapacity - Units;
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
		if ((ToBackroom || FreeReserve(Row)<=0) && FreeBackstock(Row)<=0) return false;
	return true;
}
bool FS47MidnightRetail::ReceiveDelivery(bool ToBackroom)
{
	if (!CanReceiveDelivery(ToBackroom)) return false;
	for (int Row=0; Row<RowCount; ++Row)
	{
		if (ToBackroom || FreeReserve(Row)<=0) ++Bins[Row];
		else ++Reserve[Row];
	}
	Received=true;
	return true;
}

void FS47MidnightRetail::CloseStock(FS47MidnightStockTake& Out) const
{
	Out.Recorded=true; Out.Shelf=OnShelf; Out.Reserve=Reserve; Out.Bins=Bins;
	// A picked single pack goes back to the space it left in its bin at relief.
	if (Carrying>=0) ++Out.Bins[Carrying];
	Out.Remaining=Remaining();
	for (int I=0; I<Out.Remaining; ++I) Out.Carton[I]=PackedRows[Placed+I];
}

void FS47MidnightRetail::OpenStock(const FS47MidnightStockTake& In)
{
	OnShelf=In.Shelf; Reserve=In.Reserve; Bins=In.Bins;
	PackedRows=In.Carton; Placed=0; Packed=In.Remaining;
}
bool FS47MidnightRetail::ReceivePurchasedPack(int Row)
{
	return ReceivePurchased(Row,1)==1;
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
	if (Row<0 || Row!=Carrying || FreeShelf(Row)<=0) return false;
	HandPacked[Row][OnShelf[Row]]=true;
	++OnShelf[Row]; ++ShelvedByHand; Carrying=-1;
	if (!Missing()) StockDutyDone=true;
	return true;
}
bool FS47MidnightRetail::CanPackCarton() const
{
	if (Carrying>=0 || Remaining()) return false;
	for (int Row=0; Row<RowCount; ++Row)
		if (FreeShelf(Row)>0 && Bins[Row]>0 && !NeedsRecount(Row)) return true;
	return false;
}
bool FS47MidnightRetail::PackCarton()
{
	if (!CanPackCarton()) return false;
	Placed = Packed = 0;
	for (int Depth = 0; Depth < RowCapacity; ++Depth)
		for (int Row = 0; Row < RowCount; ++Row)
			if (Depth < FreeShelf(Row) && Bins[Row]>0 && !NeedsRecount(Row))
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
	if (Row < 0 || Row != NextRow() || FreeShelf(Row) <= 0) return false;
	++OnShelf[Row];
	++Placed;
	if (!Remaining())
	{
		++SignedCartons;
		bool HeldRow=false;
		for (int I=0; I<RowCount; ++I) if (NeedsRecount(I) && OnShelf[I]<RowCapacity) HeldRow=true;
		if (!HeldRow) StockDutyDone=true;
	}
	return true;
}

bool FS47MidnightRetail::SelfTest()
{
	FS47MidnightRetail Returned;
	if (!Returned.SignCount(0,3) || !Returned.PickPack(0) || !Returned.ShelfPack(0) ||
		Returned.PickForCounter(1,false) || Returned.HandPacksTaken()!=0) return false;
	Returned.SettleBasket(true,false);
	if (Returned.Stock(0)!=3 || Returned.HandPacksTaken()!=0 || Returned.PickForCounter(1,false)) return false;
	Returned.SettleBasket(false,true);
	Returned.SettleBasket(false,true);
	if(Returned.HandPacksTaken()!=1 || Returned.PaidRows()[0]!=1 || Returned.ReturnedRows()[0]!=1 ||
		!Returned.SignCount(0,2) || !Returned.PickPack(0) || !Returned.ShelfPack(0) ||
		!Returned.TakeUnpaidCola() || !Returned.LoseUnpaidCola() || Returned.Stock(0)!=2 ||
		Returned.HandPacksTaken()!=1 || Returned.PaidRows()[0]!=1) return false;
	FS47MidnightRetail Paid;
	Paid.ReceiveDelivery(true);
	for (int Row=0; Row<RowCount; ++Row)
	{
		if (!Paid.SignCount(Row,4) || !Paid.ReceivePurchasedPack(Row) || Paid.CanPick(Row) ||
			Paid.Backstock(Row)!=5 || Paid.ReceivePurchasedPack(Row) || !Paid.SignCount(Row,5) || !Paid.PickPack(Row) ||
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
	if (!B.StockWorkDone() || B.CompletedCartons()!=0 || B.ManualPacks()!=3 || B.PickRequested(7,false) || B.HandPacksTaken()!=3) return false;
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
		Visitor.PickRequested(1,false) || Visitor.HandPacksTaken()!=1) return false;
	if (!Visitor.TakeUnpaidCola() || !Visitor.LoseUnpaidCola() || Visitor.LoseUnpaidCola() || Visitor.ReturnUnpaidCola(true)) return false;
	FS47MidnightRetail Committed;
	if (!Committed.TakeUnpaidCola() || !Committed.PackCarton() || Committed.CanReturnColaToFront() ||
		Committed.ReturnUnpaidCola(false) || !Committed.ReturnUnpaidCola(true)) return false;
	while (Committed.Remaining()) if (!Committed.Place(Committed.NextRow())) return false;
	Committed.ReceiveDelivery(false);
	if (Committed.ReserveStock(0)!=3 || Committed.Backstock(0)!=2) return false;
	FS47MidnightRetail ReceivedFront;
	ReceivedFront.ReceiveDelivery(false); ReceivedFront.ReceiveDelivery(true);
	if (ReceivedFront.ReserveStock(0)!=3 || ReceivedFront.Backstock(0)!=3 || ReceivedFront.PickRequested(7,true)) return false;
	FS47MidnightRetail Visit;
	// Two different products come from the display. Once it is empty only the physical reserve can fill this request.
	if (Visit.PickRequested(5,false) || Visit.PickRequested(5,false) || Visit.PickRequested(7,false)!=5) return false;
	if (Visit.Stock(1)!=1 || Visit.PickRequested(5,true) || Visit.PickRequested(5,true) || Visit.PickRequested(5,true)!=5) return false;
	if (Visit.ReserveStock(1)!=2 || Visit.ReserveStock(0) || Visit.ReserveStock(2)) return false;
	FS47MidnightRetail Shelf;
	if (Shelf.PickRequested(1,false) || Shelf.PickRequested(1,false) || Shelf.PickRequested(1,false)!=1) return false;
	if (!Shelf.PackCarton() || Shelf.Remaining() != 5 || Shelf.PackCarton()) return false;
	if (Shelf.Place(1) || Shelf.Place(-1) || Shelf.Remaining() != 5 || Shelf.Stock(0) != 0) return false;
	if (!Shelf.Place(0) || Shelf.NextRow() != 1 || Shelf.PickRequested(4,false)) return false;
	// Interrupt the job to serve someone. Returning to the case resumes at the next physical pack.
	if (Shelf.PackCarton() || !Shelf.Place(1) || !Shelf.Place(2) || !Shelf.Place(0) || !Shelf.Place(0)) return false;
	if (Shelf.Remaining() || Shelf.CompletedCartons() != 1 || Shelf.Place(-1) || Shelf.Place(0)) return false;
	if (!Shelf.PackCarton() || Shelf.NextRow() != 2 || Shelf.Remaining() != 1) return false;
	return Shelf.Place(2) && !Shelf.Missing() && !Shelf.PackCarton() && Shelf.CompletedCartons() == 2;
}
