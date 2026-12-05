#pragma once
#include "CoreMinimal.h"

class US47Main;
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
	void Arrive(int32 Appearance, int32 ObservedTagIndex, ES47MapPacket Packet);
	void RemoveMapPacket();
	void ShowDriverTurn(bool bWrongWay);
	void Depart(bool bShot = false);
	bool SidearmInReach() const;
	void TakeSidearm();
	void ReturnSidearm();
	bool StartReload();
	bool Armed() const;
	int32 Rounds() const;
	// Consumes one game round. Returns true only on contact with the current shopper.
	bool FireSidearm();
	void StartHunt(int32 Escaped, int32 Night, int32 HuntsSurvived);
	void SetOutWarningSensor();
	FString SensorReport() const;
	bool SensorStoppedContact() const;
#if !UE_BUILD_SHIPPING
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
	bool NoticeBoardInReach() const;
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
	void SetProduct(int32 Index);
	bool ProductInReach() const;
	bool CardReaderInReach() const;
	bool PumpVisitDone() const;
	void Step(double Dt);
	bool AtCounter() const;
	bool CounterInReach() const;
	bool TerminalInReach() const;
	void TripShopCircuit();
	bool ShopPowerOut() const;
	bool HuntActive() const;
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
	TUniquePtr<FState> State;
};
