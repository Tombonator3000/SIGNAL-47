#pragma once

#include <array>

// The three fast-moving lines on Caliche's grocery display, in physical shelf order.
class FS47MidnightRetail
{
public:
	static constexpr int RowCount = 3;
	static constexpr int RowCapacity = 3;

	static int ProductRow(int Product);
	int Stock(int Row) const;
	int ReserveStock(int Row) const;
	// Returns the rows the customer still needs after physically visiting this display.
	int PickRequested(int Rows, bool FromReserve);
	int Missing() const;

	bool PackCarton();
	int NextRow() const;
	int Remaining() const;
	bool Place(int Row);
	int CompletedCartons() const { return SignedCartons; }

	static bool SelfTest();
private:
	std::array<int,RowCount> OnShelf{2, 2, 2};
	std::array<int,RowCount> Reserve{2, 2, 2};
	std::array<int,RowCapacity * RowCount> PackedRows{};
	int Packed = 0;
	int Placed = 0;
	int SignedCartons = 0;
};
