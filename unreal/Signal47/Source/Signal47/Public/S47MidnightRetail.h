#pragma once

#include <array>
#include <optional>

// The handover records units by SKU. The bought invoice stays separate from today's debit.
struct FS47MidnightStockTake
{
	std::array<int,3> Shelf{}, Reserve{}, Bins{};
	std::array<int,9> Carton{};
	int Remaining=0, InvoiceNight=0, InvoiceCents=0, ReceivedMask=0;
	std::array<int,3> CaseLeft{};
	int CaseSize=0, ParkedMask=0;
	bool Recorded=false, Unloaded=false;
};

enum class ES47BasketOutcome { Sold, Returned, Forfeited };

// The three fast-moving lines on Caliche's grocery display, in physical shelf order.
class FS47MidnightRetail
{
public:
	static constexpr int RowCount = 3;
	static constexpr int RowCapacity = 3;

	int Stock(int Row) const;
	int ReserveStock(int Row) const;
	static constexpr int BinCapacity=5, SupplierCaseSize=15;
	int ReceivePurchased(int Row,int Offered);
	int PickForCounter(int Rows,bool FromReserve);
	void SettleBasket(ES47BasketOutcome Outcome);
	// s47.caliche.LocalPatience: a local put these display rows back during questioning; one unit per row returns to its shelf.
	void ReturnFromTill(int Rows);
	const std::array<int,3>& PaidRows() const { return Paid; }
	const std::array<int,3>& ReturnedRows() const { return Restored; }
	int Backstock(int Row) const;
	int LastCount(int Row) const;
	bool NeedsRecount(int Row) const;
	bool CanPick(int Row) const;
	int CorrectedVariances() const { return Corrected; }
	bool SignCount(int Row,int Count);
	bool PickPack(int Row);
	bool ReturnPack(int Row);
	bool ShelfPack(int Row);
	int CarriedRow() const { return Carrying; }
	int ManualPacks() const { return ShelvedByHand; }
	bool StockWorkDone() const { return StockDutyDone; }
	bool CanReceiveDelivery(bool ToBackroom) const;
	bool ReceiveDelivery(bool ToBackroom);
	void CloseStock(FS47MidnightStockTake& Out) const;
	void OpenStock(const FS47MidnightStockTake& In);
	int HandPacksTaken() const { return TakenByShoppers; }
	bool TakeUnpaidCola(bool FromReserve=false);
	bool CanReturnColaToFront() const;
	bool ReturnUnpaidCola(bool ToReserve);
	bool LoseUnpaidCola();
	int Missing() const;

	bool CanPackCarton() const;
	bool PackCarton();
	int NextRow() const;
	int Remaining() const;
	bool Place(int Row);
	int CompletedCartons() const { return SignedCartons; }

	static bool SelfTest();
private:
	enum class EOrigin { Delivered, HandPacked };
	struct FDisplay
	{
		std::array<int,RowCount> Units{2,2,2};
		std::array<std::array<EOrigin,RowCapacity>,RowCount> Origins{};
		int AtTill=0, HandAtTill=0;

		int Free(int Row) const { return RowCapacity-Units[Row]-((AtTill>>Row)&1); }
		EOrigin Take(int Row) { return Origins[Row][--Units[Row]]; }
		void Put(int Row,EOrigin Origin=EOrigin::Delivered) { Origins[Row][Units[Row]++]=Origin; }
	};
	FDisplay Display[2];
	int TakeAvailable(int Rows,FDisplay& From,int* HandPacksAtTill=nullptr);
	int FreeBackstock(int Row) const;
	std::array<int,3> Paid{}, Restored{};
	std::array<int,RowCount> Bins{3,3,3}, Counted{-1,-1,-1};
	int Carrying=-1, ShelvedByHand=0, TakenByShoppers=0;
	std::optional<EOrigin> UnpaidCola;
	bool Received=false, StockDutyDone=false;
	std::array<bool,RowCount> Variance{};
	int Corrected=0;
	std::array<int,RowCapacity * RowCount> PackedRows{};
	int Packed = 0;
	int Placed = 0;
	int SignedCartons = 0;
};
