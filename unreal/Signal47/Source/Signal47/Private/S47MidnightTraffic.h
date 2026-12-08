#pragma once
#include "CoreMinimal.h"

class US47Main;
class FS47MidnightTrafficCar;

// S4 (round 3, 8 Dec), s47.caliche.Traffic: Caliche Night Shift's customers come by car. Headlights far down the road, the beams
// sweep across the shop windows as the car turns in, it parks at a pump or nose-in at the windows, idles, the engine dies, the
// driver gets out and walks in (the station's own arrival from there on). A local walks back to the car afterwards, it backs out
// or pulls away and the tail lights go down the road. One or two cars only pass by on the highway. Every account has its car and
// plate in the county file. A copy's car is a tell (ramped by night like G-04): no headlights, no engine, parked the wrong way, the
// wrong car or the wrong plate for the file; and a copy never comes back to its car, which is left standing on the forecourt until
// the day driver asks about it (an audit note on the closing sheet, no fee).
// It reuses what the night already has: the fleet car's made sounds (v8in, v8idle, v8out, hosebell, carhorntap, carhornlong; behind
// s47.caliche.Sounds), the deputy's road engine (engineDrive), the deputy's spot-lamp headlights, the Free and Tripo vehicle meshes.
// 0 keeps D318 exactly: customers appear on the pavement and nothing drives.
namespace S47MidnightTraffic
{
	bool On();
	enum class ETell : uint8 { None, NoLights, NoEngine, WrongWay, WrongCar, WrongPlate };
	const TCHAR* TellName(ETell Tell);
	// Where a car parks: the road-side pump lane (1), the shop-side pump lane (2), nose-in at the shop windows between them.
	enum class EBay : uint8 { Pump1, Pump2, Windows };
	const TCHAR* BayName(EBay Bay);
	constexpr int32 AccountCount=8;
	// The account's car as the county file has it, and its plate (letters and digits, never reading 47).
	FString VehicleLabel(int32 Account);
	FString Plate(int32 Account);
	// "\nVehicle: ..." for the county file, empty with the switch off or an unknown account.
	FString FileLine(int32 Account);
	// The car tell a copy shows tonight (pure): nights 1-4 no lights or no engine; 5-8 the wrong way or the wrong car;
	// 9 and later only the wrong plate. The first copy of the night always shows it, later ones by the seed.
	ETell TellFor(int32 Seed,int32 Night,int32 CopyOrdinal);
	// PLAY-1208 (Tom 8 Dec: "natt 1 ren, ingen biltegn"; s47.caliche.CleanFirstNight): no copy's car shows a tell before this night.
	constexpr int32 FirstTellNight=2;
	bool CleanNight(int32 Night,bool bSwitch); // pure: true when tonight's copies' cars show nothing
	bool CleanFirstNightOn();
	// PLAY-1208 (Tom 8 Dec: "bil som står igjen: gebyr"; s47.caliche.TowFee): each car left standing in the morning is towed, and the
	// wrecker's fee comes off the night's till (the audit note stays).
	constexpr int32 TowFeeCents=250;
	bool TowFeeOn();
	int32 TowCents(int32 CarsLeft,bool bSwitch); // pure
	// The plate a copy shows with ETell::WrongPlate: one digit off, never reading 47, never the account's own.
	FString WrongPlate(int32 Account);
	// Hose bell: axles of a car whose axles sit AxleHalf either side of its middle, past a hose HoseBefore short of the park point.
	int32 AxlesOverHose(double Along,double ParkAlong,double AxleHalf,double HoseBefore=2.2);
	// Horn when the clerk blocks a car's way: 0 nothing, 1 a tap, 2 a long blast (a tap after 2 s, a blast at 6 s, again every 10 s).
	int32 BlockedHorn(double Waited,int32 Sounded);
	void SelfTest(TFunctionRef<void(bool,const FString&)> Check);
	// D320: the tag on every part of a traffic car (the station's blood marks skip them: a mark on a car that drives off would float).
	inline FName CarTag() { return FName(TEXT("S47TrafficCar")); }
}

class FS47MidnightTraffic
{
public:
	struct FPlaces { FVector2D Pavement; FVector HoseBell; };
	// What the station knows each frame.
	struct FFrame
	{
		FVector2D Clerk=FVector2D::ZeroVector;
		int32 FleetPump=0;      // the fleet car's lane while its visit runs, 0 when there is none
		bool bFleetMoving=false; // the fleet car is rolling in or out (cars wait rather than cross its lane)
		bool bFleetGone=false;   // tonight's fleet visit is over
		bool bHunt=false;        // a hunt is on: nothing new turns in
		bool bWalker=false;      // a customer is on foot (cars wait for them as for the clerk)
		FVector2D Walker=FVector2D::ZeroVector;
		// Review 8 Dec: every other figure standing or walking out there (the hunter, the leaper, the relief and extra clerks, the
		// copy watchers, the bin visitor, the aisle walker, the partner, the day driver): a moving car stops for them too.
		TArray<FVector2D,TInlineAllocator<16>> Others;
	};
	FS47MidnightTraffic(US47Main* Main,const FPlaces& InPlaces,TFunction<void(const FString&)> InSay);
	~FS47MidnightTraffic();
	void Stop();
	// The shift says who comes next (before the station's Arrive): the account on the card, a copy or not, the fleet's lane tonight.
	void Expect(int32 Account,bool bCopy,int32 Seed,int32 Night,int32 Slot,int32 FleetPump);
	// The station's Arrive asks: true when a car brings this customer (the station holds the arrival until TakeDriver).
	bool Hold();
	// The car is parked and the driver is out: where they stand. Once per car.
	bool TakeDriver(FVector2D& Door);
	// The walk from the car's door to the pavement (the station puts it before its own path).
	TArray<FVector2D> WalkIn() const;
	// The driver the station placed is now the one in the shop.
	void DriverPlaced();
	// Leaving by the road: the way back to the car's door (empty for a copy, who walks off without it).
	TArray<FVector2D> WalkBack() const;
	// The driver reached the end of their way out: a local is in the car (it starts and leaves), a copy is gone (the car stays).
	void DriverLeft();
	// The driver will not come back (shot, or a served copy at the refuse hopper): the car stays.
	void DriverGone();
	// D320: the hunt begins: no customer still on the road gets out (S1's door entry walks in on foot); their car stays.
	void HuntBegins();
	void Step(double Dt,const FFrame& Frame);
	// The closing ride: the day driver asks about every car left standing; one at the road-side pump is towed so his car can park.
	void Morning();
	// For the closing sheet: an audit note per car left standing, empty when none.
	FString AuditNote() const;
	// PLAY-1208: the tow fee for the cars left standing this morning (0 before Morning, with the switch off, or none left).
	int32 TowCents() const;
	int32 CarsTowed() const { return Towed; }
	int32 CarsLeftStanding() const;
	struct FTally { int32 Parked=0, DroveOff=0, LeftStanding=0, Sweeps=0, DarkArrivals=0, Passed=0, Moving=0, OnFoot=0, LotFull=0; }; // LotFull: walked up because every allowed bay was taken
	FTally Tally() const;
	bool Quiet() const; // nothing moving and no customer held
	// D320 (with S5 Restless): a car is honking at the clerk standing in its way (the game asks the clerk to step aside), or a
	// customer is still on the road or getting out (not yet at the till). Either holds the restless waiting clock.
	bool ClerkHoldsCar() const;
	bool DriverOnTheWay() const;
	// D321 (with S6 Glimpses): a customer's car standing at a pump that is not about to pull away (its driver in the shop, or left
	// standing): its middle and the pump (1 road side, 2 shop side). A standing car is offered first.
	bool ParkedAtPump(FVector2D& OutMiddle,int32& OutPump) const;
	// A car is driving on the forecourt (in or out).
	bool ForecourtMoving() const;
	// Called once per lit car out on the road, from its place along its heading (S6: the road glimpse walks through the beam).
	TFunction<void(const FVector2D&,const FVector2D&)> OnHeadlights;
	// Review 8 Dec: a traffic car's body (moving or parked) is in this stretch of a pump lane: the fleet car waits for it.
	bool InLane(double LaneX,double Z0,double Z1) const;
	// S3 Odd (S47MidnightOdd): a guest's car (Model: an index in the model table, the pink convertible) drives in to a free pump and
	// stays parked, nobody handed to the station, until GuestLeave. The id, or INDEX_NONE (the switch off, no mesh, no free pump, a hunt).
	int32 GuestArrive(int32 Model);
	bool GuestParked(int32 Id,int32& OutPump) const; // parked (1 road side, 2 shop side)
	void GuestLeave(int32 Id);
	bool GuestGone(int32 Id) const;

private:
	friend class FS47MidnightTrafficCar;
	US47Main* M=nullptr;
	FPlaces Places;
	TFunction<void(const FString&)> Say;
	TArray<TUniquePtr<FS47MidnightTrafficCar>> Cars;
	struct FExpected { int32 Account=INDEX_NONE; bool bCopy=false; int32 Seed=0, Night=1, Slot=0, FleetPump=0; };
	TOptional<FExpected> Next;
	FFrame Last;
	int32 CopiesTonight=0, Serial=0, SweepSays=0;
	int32 Current=INDEX_NONE, Handed=INDEX_NONE; // ids: the car whose driver is in the shop, the car whose driver was just let out
	double Clock=0., PassAt[2]={-1.,-1.};
	int32 Passes=0;
	FTally Count;
	TArray<FString> Notes;
	int32 Towed=0; // PLAY-1208: cars left standing at Morning
	FString PendingSay; double SayIn=0.;
	bool BayFree(S47MidnightTraffic::EBay Bay,int32 Except=INDEX_NONE) const;
	bool BayAllowed(S47MidnightTraffic::EBay Bay,int32 FleetPump) const;
	int32 Moving() const;
	void StartPass();
	void Prune();
	void HoseBell(const FS47MidnightTrafficCar& Car) const;
	FS47MidnightTrafficCar* Find(int32 Id) const;
	bool ForecourtTaken(int32 Except) const;
	int32 PassSeed=0, PassNight=1;
	int32 GuestFleetPump=0; // S3 Odd: tonight's fleet lane as Expect named it; a guest's car keeps out of it until the fleet is gone
};
