#pragma once

#include <array>
#include <optional>
#include "S47MidnightProducts.h"

// s47.caliche.WholeShop: the stocked sections beyond the grocery endcap, carried on the timecard.
// Recorded stays false with the switch off, so the card is written exactly as before.
struct FS47MidnightShelfTake
{
	static constexpr int Facings=12;
	bool Recorded=false;
	std::array<int,Facings> Shelf{}, Back{};
	int OrderMask=0;
};

// The handover records units by SKU. The bought invoice stays separate from today's debit.
struct FS47MidnightStockTake
{
	std::array<int,3> Shelf{}, Reserve{}, Bins{};
	std::array<int,9> Carton{};
	int Remaining=0, InvoiceNight=0, InvoiceCents=0, ReceivedMask=0;
	std::array<int,3> CaseLeft{};
	int CaseSize=0, ParkedMask=0;
	bool Recorded=false, Unloaded=false;
	FS47MidnightShelfTake Sections;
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

// s47.caliche.WholeShop (default 1). The whole shop as stocked sections. Section 0 is the grocery endcap above,
// kept in FS47MidnightRetail with its own numbers; sections 1 to 4 are rows of this table. 0 leaves them as scenery.
class FS47MidnightShelves
{
public:
	static constexpr int SectionCount=5, FacingCount=FS47MidnightShelfTake::Facings;
	// Per facing in the back store; the van fills each facing to StandingLevel on nights 1, 5, 9 and 13.
	static constexpr int BackCapacity=12, StandingLevel=8, LowMark=1, CartonCapacity=14;
	struct FFacing { ES47Product Product; int Section; int Capacity; };
	struct FSection { const TCHAR* Label; int First, Count; int CaseUnits, CaseCents; };
	static const FFacing Facings[FacingCount];
	static const FSection Sections[SectionCount];
	static bool Enabled();
	static int FacingOf(ES47Product Product);
	static int SectionOf(ES47Product Product);
	static int ProductBit(ES47Product Product) { return Product==ES47Product::None ? 0 : 1<<int(Product); }

	int Shelf(int Facing) const { return Valid(Facing) ? Units[Facing] : 0; }
	int Back(int Facing) const { return Valid(Facing) ? Backs[Facing] : 0; }
	bool Low(int Facing) const { return Valid(Facing) && Units[Facing]<=LowMark; }
	int Free(int Facing) const { return Valid(Facing) ? Facings[Facing].Capacity-Units[Facing]-AtTill[Facing] : 0; }
	int Gaps(int Section) const;
	int BackIn(int Section) const;
	int LowFacings(int Section) const;

	// A shopper takes one unit of each product in the mask; the return value holds the products whose facing was empty.
	int Pick(int ProductMask);
	void Settle(ES47BasketOutcome Outcome);
	int SoldUnits() const { return Sold; }
	int SoldCents() const { return SoldValue; }
	int ShortUnits() const { return Short; }
	// S5 Restless (s47.caliche.Restless): one unit off a facing without a basket (pocketed, carried off, spoiled in an open cooler),
	// and one lifted unit put back on the same facing (or its back store when the gap was filled meanwhile); false when the facing
	// has none to give, or nothing was lifted.
	bool Lift(int Facing);
	bool Restore(int Facing);
	int LiftedUnits() const { return Lifted; }

	// Start of a night: van top-up on nights 1, 5, 9, 13, cases ordered on the last card, then the day clerk's sales.
	void DayShift(int Seed,int Night);
	int DayTaken() const { return DaySold; }

	// One carton per section, filled from that section's back store for its gaps.
	bool CanPack(int Section) const;
	bool Pack(int Section);
	int CartonSection() const { return Carton; }
	int CartonLeft() const;
	int CartonUnits(int Facing) const { return Valid(Facing) ? InCarton[Facing] : 0; }
	int NextFacing() const;
	// Places the next product of the carton on its own facing: units placed, 0 with nothing to place, -1 at another section.
	int Place(int Section);
	int CartonsShelved() const { return Shelved; }

	// County PC: one case per section and night, delivered with the next clock-in.
	bool Order(int Section);
	int OrderedMask() const { return Ordered; }
	int OrderCents() const { return Debit; }

	void Close(FS47MidnightShelfTake& Out) const;
	bool Open(const FS47MidnightShelfTake& In);
	static bool SelfTest();
private:
	static bool Valid(int Facing) { return Facing>=0 && Facing<FacingCount; }
	static bool ValidSection(int Section) { return Section>0 && Section<SectionCount; }
	std::array<int,FacingCount> Units=Full(), Backs=Standing(), AtTill{}, InCarton{};
	static std::array<int,FacingCount> Full();
	static std::array<int,FacingCount> Standing();
	int Carton=-1, Shelved=0, Ordered=0, Debit=0, Sold=0, SoldValue=0, Short=0, DaySold=0;
	int Lifted=0; // S5 Restless
};

class FJsonObject;
// Timecard fields for FS47MidnightShelfTake, inside "stockHandover" under "shelfSections". Nothing is written while
// Recorded is false; a card without the field, or with a damaged one, reads as Recorded=false (a fresh shop).
namespace S47MidnightShelfSave
{
	void Write(const TSharedPtr<FJsonObject>& Handover,const FS47MidnightShelfTake& Take);
	void Read(const TSharedPtr<FJsonObject>& Handover,FS47MidnightShelfTake& Out);
	bool SelfTest();
}
