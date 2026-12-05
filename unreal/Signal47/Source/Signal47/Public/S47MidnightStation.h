#pragma once
#include "CoreMinimal.h"

class US47Main;
class UPrimitiveComponent;
struct FHitResult;
class FS47MidnightCounter;
enum class ES47MapPacket : uint8;
enum class ES47CountyReply : uint8 { Unanswered, Pickup, Watch };

// The bonus clerk's world at the actual Caliche gas station. Coordinates use web metres, y up.
class FS47MidnightStation
{
public:
	explicit FS47MidnightStation(US47Main* InMain);
	~FS47MidnightStation();
	void Start();
	void Stop();
	void Arrive(int32 Appearance, int32 ObservedTagIndex, ES47MapPacket Packet, int32 ShelfRequest);
	void RemoveMapPacket();
	void ShowDriverTurn(bool bWrongWay);
	void Depart(bool bShot = false);
	bool SidearmInReach() const;
	void TakeSidearm();
	void ReturnSidearm();
	bool StartReload();
	bool Armed() const;
	bool HandsFreeForCarrier() const;
	void OpenAnimalTransferDoor();
	static bool VisibleSurface(US47Main* M, const FVector& From, const FVector& To, FHitResult& Hit, bool bRequireClearPath=false);
	bool HasSidearm() const;
	bool SelectBelt(bool bDraw);
	int32 Rounds() const;
	// Consumes one game round. Returns true only on contact with the current shopper.
	bool FireSidearm();
	void StartHunt(int32 Escaped, int32 Night, int32 HuntsSurvived);
	void SetOutWarningSensor();
	FString SensorReport() const;
	bool SensorStoppedContact() const;
#if !UE_BUILD_SHIPPING
	void ProbeInjuryForTest();
	FName RetailShelfForTest() const;
	int32 RetailRemainingForTest() const;
	int32 RetailSalesForTest() const;
	bool RetailVisibleForTest() const;
	bool DriverFacingForTest(bool bAwayFromDoor) const;
	bool MorningRideRenderedForTest() const;
	void ProbeMindForTest();
	void ProbeDuoForTest();
	bool CircuitMatchesForTest(bool bPowered) const;
#endif
	void StartPumpVisit(int32 PumpNumber, int32 Gallons, const FString& Plate);
	const FString& NotedPlate() const;
	void StartShiftEvents(int32 Seed, int32 Night);
	void CallCountyVisitor(ES47CountyReply Reply);
	bool CountyContactMade() const;
	void CallMorningRide();
	bool MorningRideInReach() const;
	void StartServiceClub(int32 Seed,int32 Night,int32 Tokens,int32 Pins);
	int32 TokenBalance() const;
	int32 PrizePins() const;
	int32 WheelCashCents() const;
	bool WheelTurning() const;
	FString ClubReport() const;
	FString ClubPrompt() const;
	void UseServiceClub();
	bool NoticeBoardInReach() const;
	bool DinerEditionInReach() const;
	FString NoticeText() const;
	static FString RosterHeading(int32 Night);
	static FString RosterResult(int32 Night, bool bPassed);
	static bool BreakerDue(int32 Night);
	int32 ExtraDutyCents() const;
	FString ReliefCall() const;
	void CallRelief();
	bool ReliefInReach() const;
	FString ReliefBadge() const;
	void DecideRelief(bool bAdmit);
	FString EventsReport() const;
	void ShowBasket(FS47MidnightCounter& Counter);
	int32 ProductSlotInReach() const;
	bool RegisterInReach() const;
	void ClearPartner();
	struct FShopperView
	{
		int32 Serial=0, Role=0, Phase=0;
		FVector2D Position=FVector2D::ZeroVector;
		double Heading=0.;
		bool Carrying=false;
		TArray<int32> Bag;
	};
	FShopperView ShopperView() const;
	void MirrorShopper(const FShopperView& View);
	void MirrorPower(bool Powered);
	void MirrorSidearm(bool OnTray);
	static FVector2D GuestCounterSpot();
	void ShowPartner(const FVector2D& XZ, double Yaw, double Pitch, bool bGuest);
	bool CanWalkPartner(const FVector2D& From, const FVector2D& To) const;
	int32 SlotAtView(const FVector& Eye, const FVector& Forward) const;
	bool RegisterAtView(const FVector& Eye, const FVector& Forward) const;
	void MirrorBasket(const FString& Id,const TArray<int32>& Slots,const TArray<int32>& Inventory,int32 Bagged,const FString& Total);
	void StepCountyFloor(double Dt);
#if !UE_BUILD_SHIPPING
	bool AimForCountyPair(int32 Slot) const;
	bool PartnerVisibleForTest() const;
	bool PackedItemForTest(int32 Slot) const;
#endif

	void HandOverGroceries();
	bool ShopperHasBag() const;
	void SaleSound() const;
	bool CardReaderInReach() const;
	bool PumpVisitDone() const;
	void Step(double Dt, bool bDriverInterview = false);
	bool AtCounter() const;
	bool CounterInReach() const;
	bool DriverInReach() const;
	UPrimitiveComponent* DriverMesh() const;
	UPrimitiveComponent* ProductMesh(int32 Slot) const;
	UPrimitiveComponent* ReaderMesh() const;
	void FocusOn(UPrimitiveComponent* Target);
#if !UE_BUILD_SHIPPING
	bool FocusIsOnForTest(const UPrimitiveComponent* Target) const;
#endif
	bool TerminalInReach() const;
	void TripShopCircuit();
	bool ShopPowerOut() const;
	bool HuntActive() const;
	int32 Health() const;
	FString HuntCondition() const;
	bool WasCaught() const;
	int32 WorkDone() const;
	FString Condition() const;
	bool OrderFleetCase();
	bool FitForecourtAlarm();
	bool FleetCaseDelivered() const;
	FString WorkHint() const;
	FString Prompt() const;
	bool Use();
	static bool Anchor(FName Key, FVector& Stand, FVector& Aim);
private:
	struct FState;
	void DrawBasket(const TArray<int32>& Slots, int32 Bagged, const FString& Total);
	TUniquePtr<FState> State;
};
