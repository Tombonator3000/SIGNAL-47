#pragma once

#include "CoreMinimal.h"

enum class ES47MidnightAction : uint8
{
	Inspect,
	ReadID,
	Lookup,
	AskRoute,
	AskAccount,
	Scan,
	Serve,
	Refuse
};

struct FS47MidnightChoice
{
	ES47MidnightAction Action;
	FString Label;
};

// The shop floor owns arrivals and departures. Only a completed sale posts to the till.
class FS47MidnightCounter
{
public:
	static constexpr int32 CustomersPerShift = 6;

	void Start(int32 Seed, int32 ShiftNumber = 1);
	bool BeginCustomer();
	bool HasCustomer() const { return bAtCounter; }
	int32 Completed() const { return TicketsClosed; }
	int32 EscapedAliens() const { return AliensServed; }
	int32 WrongRefusals() const { return LocalsRefused; }
	int32 SalesCents() const { return TillCents; }
	int32 QuotaCents() const { return TargetCents; }
	int32 Appearance() const;
	int32 ObservedTagIndex() const;
	static FString TagShape(int32 TagIndex);
	static FString TagStamp(int32 TagIndex);
	FString CustomerName() const;
	FString Summary() const;
	TArray<FS47MidnightChoice> Choices() const;
	bool Choose(ES47MidnightAction Action);
	FString EndReport() const;
	static void SelfTest(TFunctionRef<void(bool, const FString&)> Check);

private:
	struct FTicket
	{
		int32 AccountIndex = 0;
		int32 CopyIndex = 0;
		uint8 Discrepancies = 0;
		TArray<int32> Products;
		bool bServed = false;
	};
	TArray<FTicket> Tickets;
	int32 TicketsClosed = 0;
	int32 AliensServed = 0;
	int32 LocalsRefused = 0;
	int32 TillCents = 0;
	int32 TargetCents = 0;
	int32 Scanned = 0;
	int32 SubtotalCents = 0;
	bool bAtCounter = false;
	bool bReadCard = false;
	bool bUsedFile = false;
	FString LastDetail;
};
