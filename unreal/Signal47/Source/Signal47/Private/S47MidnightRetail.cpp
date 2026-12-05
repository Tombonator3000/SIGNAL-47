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
	auto& Bins = FromReserve ? Reserve : OnShelf;
	for (int Row=0; Row<RowCount; ++Row)
	{
		const int Bit=1<<Row;
		if ((Rows&Bit) && Bins[Row]>0)
		{
			--Bins[Row];
			Rows &= ~Bit;
		}
	}
	return Rows;
}

int FS47MidnightRetail::Missing() const
{
	int MissingUnits = 0;
	for (int Units : OnShelf) MissingUnits += RowCapacity - Units;
	return MissingUnits;
}

bool FS47MidnightRetail::PackCarton()
{
	if (Remaining() || !Missing()) return false;
	Placed = Packed = 0;
	for (int Depth = 0; Depth < RowCapacity; ++Depth)
		for (int Row = 0; Row < RowCount; ++Row)
			if (Depth < RowCapacity - OnShelf[Row]) PackedRows[Packed++] = Row;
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
	if (Row < 0 || Row != NextRow() || Stock(Row) >= RowCapacity) return false;
	++OnShelf[Row];
	++Placed;
	if (!Remaining()) ++SignedCartons;
	return true;
}

bool FS47MidnightRetail::SelfTest()
{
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
