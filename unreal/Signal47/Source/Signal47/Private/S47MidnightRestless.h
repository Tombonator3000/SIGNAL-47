#pragma once
#include "CoreMinimal.h"

class FJsonObject;

// S5 Restless (s47.caliche.Restless, round 3, 8 Dec): customers who act in the shop when the clerk leaves them waiting.
// Owner's words: "customers who do something in the shop (if you ignore them too long maybe they steal? with consequences)".
//
// - A local at the till with the clerk away: rings the desk bell (BellAfter), walks to a stocked section and takes a unit off
//   the facing (ShelfAfter, a real hole in the shelf count the clerk restocks), and walks out (LeaveAfter): the basket is lost,
//   the ticket closes without a sale and the unit in their hand is shrink. The clerk coming back, or a word at the shelf, ends it.
// - A copy never gets impatient. Left alone CopyAfter seconds it goes where it should not: behind the counter (the drawer rings,
//   the till is short), into the staff hall (it reads the timecard: from the next night copies greet the clerk by the DESK punch)
//   or into the cooler (the door stands open, two sodas are written off). CopyActAfter seconds there before anything happens.
// - From night 2, one light-fingered local per night comes in beside a waiting customer, browses a section, and pockets a unit
//   when nobody watches (the clerk's eyes, or the station watch showing him). The door sensor chirps as he leaves. A word stops
//   him and he puts it back. Let go, he walks out with it (shrink) and comes back the next night: on tape, he pays at the counter;
//   otherwise by the seed he pays or does it again.
// Money: shrink and the short till go through FS47MidnightStation::AisleLossCents (net till and the closing sheet's stock line),
// a returned payment through ExtraDutyCents. 0 keeps D318: customers wait for ever and nobody else comes in.
//
// The station floor (FState in S47MidnightStation.cpp) lends its walkers, shelves and sounds through FS47RestlessHost.

// Carried on the timecard (caliche-night-shift.json, "restless"); a card without it reads as this default.
struct FS47RestlessCard
{
	int32 ThiefRole=-1;      // the body (0 to 7) of the local who walked out with a unit last night; -1 none
	int32 OwedProduct=-1;    // what he took (ES47Product)
	int32 OwedCents=0;
	bool bOnTape=false;      // the station watch showed him at the shelf
	int32 CardReadNight=0;   // the night a copy stood at the timecard rack in the staff hall; 0 never
	bool IsDefault() const { return ThiefRole<0 && OwedCents==0 && !bOnTape && CardReadNight==0; }
};

// Till: where a customer stands; ClerkStand: where the clerk serves; Section/Shelf: a section's stand and its shelf face.
enum class ES47RestlessSpot : uint8 { Till, ClerkStand, TillSide, Pavement, DoorInside, Section, Shelf, BehindCounter, StaffHall, Cooler, CoolerShelf };
enum class ES47RestlessSound : uint8 { DeskBell, DoorSensor, Drawer, Take, Step };

class FS47RestlessHost
{
public:
	virtual ~FS47RestlessHost()=default;
	// Who 0 is the customer at the till (the station's own patron), Who 1 the extra local (spawned here).
	virtual FVector2D ClerkAt() const=0;
	// The station's count of customers who have come in tonight (the one at the till included).
	virtual int32 Serial() const=0;
	// The clerk faces At with a clear line within Reach metres.
	virtual bool ClerkSees(const FVector2D& At,double Reach,double MinDot) const=0;
	// The extra local at the pavement: Role's body (another body when the customer at the till wears it, unless bExact). The body used, or INDEX_NONE.
	virtual int32 Spawn(int32 Role,bool bExact)=0;
	// The customer at the till wears this body (review 8 Dec: last night's thief waits for another customer rather than stand beside his twin).
	virtual bool BodyAtTill(int32 Role) const=0;
	virtual void Remove()=0;
	virtual bool Present(int32 Who) const=0;
	virtual FVector2D At(int32 Who) const=0;
	// Walks Who toward Goal (repaths as needed); true once there.
	virtual bool WalkTo(int32 Who,const FVector2D& Goal,double Dt)=0;
	virtual void Face(int32 Who,const FVector2D& Toward)=0;
	virtual FVector2D Spot(ES47RestlessSpot Spot,int32 Section=0) const=0;
	// A standing figure's chest (web coordinates), and a clear line between two points (the station watch's lens and a chest).
	virtual FVector Chest(int32 Who) const=0;
	virtual bool ClearLine(const FVector& From,const FVector& To) const=0;
	// One unit off a stocked facing of the section (Pick chooses among those with stock); INDEX_NONE with none. The shelf shows it.
	virtual int32 TakeUnit(int32 Section,int32 Pick)=0;
	virtual void ReturnUnit(int32 Facing)=0;
	virtual int32 SectionGaps(int32 Section) const=0;
	virtual int32 FacingCents(int32 Facing) const=0;
	virtual int32 FacingProduct(int32 Facing) const=0;
	virtual FString ProductName(int32 Product) const=0;
	virtual FString SectionName(int32 Section) const=0;
	virtual void Sound(ES47RestlessSound Sound,const FVector2D& At)=0;
	virtual void Say(const FString& Words)=0;
};

class FS47MidnightRestless
{
public:
	// Seconds the clerk has been away from the till (more than AwayMetres from the clerk's till stand).
	static constexpr double BellAfter=20., RingAgain=12., ShelfAfter=40., LeaveAfter=60., CopyAfter=45., CopyActAfter=10.;
	static constexpr double AwayMetres=2.5, ConfrontReach=2.25;
	// Review 8 Dec: a local acts (shelf, walkout) and a copy roams only from ActFromNight (night 1 teaches the till: bells only).
	// Shrink and a short till together cost at most NightLossCap a night (the three shop chores pay as much), so the restless
	// customers alone can never put the target out of reach; the rest is written off on the sheet. A lost basket is not capped.
	static constexpr int32 ThiefFromNight=2, ActFromNight=2, TillShortCents=300, NightLossCap=300, CoolerSpoiled=2, CoolerSection=3;
	static constexpr double ThiefBrowse=6., ThiefWatchReach=7.5;
	static bool On();
	static bool AwayFromTill(const FVector2D& Clerk,const FVector2D& TillStand) { return FVector2D::Distance(Clerk,TillStand)>AwayMetres; }
	// Review 8 Dec: also with the customer on the shop side of the counter (the shift board, the evening paper, the spill and the
	// broken stock all lie within 1.5 m of the customer's spot), the clerk is not away. The carton and the bin at the back of the
	// counter (3.5 and 4.2 m from the stand) and the way out round the counter end (about 5.5 m) are away.
	static bool ClerkAway(const FVector2D& Clerk,const FVector2D& TillStand,const FVector2D& Customer) { return AwayFromTill(Clerk,TillStand) && AwayFromTill(Clerk,Customer); }
	// The stage a waiting local has reached after Waited seconds alone: 0 calm, 1 bell, 2 at the shelves, 3 gone.
	static int32 LocalStage(double Waited) { return Waited>=LeaveAfter ? 3 : Waited>=ShelfAfter ? 2 : Waited>=BellAfter ? 1 : 0; }
	// Bells rung by a local who has waited this long (one at BellAfter, one more every RingAgain until it leaves for the shelves).
	static int32 BellsDue(double Waited);
	// Where a copy goes when left alone: 0 behind the counter, 1 the staff hall, 2 the cooler. Fixed for a seed, night and visit.
	static int32 CopyRoam(int32 Seed,int32 Night,int32 Visit);
	// The light-fingered local's ticket (after this many visits have arrived) and section; 0 with no thief tonight.
	static int32 ThiefTicket(int32 Seed,int32 Night,bool bAisleNight);
	static int32 ThiefSection(int32 Seed,int32 Night);
	// Last night's thief comes back: he pays when the watch showed him, otherwise by the seed.
	static bool ThiefPays(int32 Seed,int32 Night,bool bOnTape);
	static void SelfTest(TFunctionRef<void(bool,const FString&)> Check);

	// The card carried between signed nights (set by the shift from the timecard, read by the station at clock-in).
	static FS47RestlessCard& Signed();
	static void ReadCard(const TSharedPtr<FJsonObject>& Card,FS47RestlessCard& Out);
	static void WriteCard(const TSharedPtr<FJsonObject>& Card,const FS47RestlessCard& In);

	void StartNight(int32 InSeed,int32 InNight,int32 InPunch,const FS47RestlessCard& Card);
	// A new customer reached the floor (the shift knows whether it is a copy).
	void Visit(FS47RestlessHost& Host,bool bCopy,int32 Serial);
	// The visit closed at the till (any outcome); the customer is the station's again and a unit still in their hand goes back.
	void Departed(FS47RestlessHost& Host);
	// bCalm false: a hunt, a dark shop, a partner or a scripted figure; whoever is away walks back and the extra local leaves.
	// bExcused: the clerk is doing work the game asked for right now (a spill, a delivery, a word with staff or the door-check
	// shopper): the waiting clock stands still, nothing new starts, nothing is undone.
	void Step(FS47RestlessHost& Host,double Dt,bool bWaiting,bool bCalm,bool bExcused=false);
	void Clear(FS47RestlessHost& Host);
	// The customer is away from the till (at the shelves, behind the counter, in the hall or the cooler, or walking back).
	bool CustomerAway() const { return Wait!=EWait::AtTill && Wait!=EWait::Off; }
	bool WalkoutDue() const { return Wait==EWait::Leaving && !bWalkoutTaken; }
	void TakeWalkout() { bWalkoutTaken=true; }
	FString ConfrontPrompt(const FS47RestlessHost& Host) const;
	bool Confront(FS47RestlessHost& Host);
	void CameraFrame(const FS47RestlessHost& Host,const FVector& Mount,const FVector& Aim,double FovDegrees);
	int32 LossCents() const { return CappedLoss(Shrink+TillShort); }
	static int32 CappedLoss(int32 Raw) { return FMath::Clamp(Raw,0,NightLossCap); }
	int32 CreditCents() const { return Repaid; }
	TArray<FString> ReportLines() const;
	FS47RestlessCard SignedCard() const;
#if !UE_BUILD_SHIPPING
	struct FProbe { int32 Bells=0, Takes=0, Walkouts=0, Roams=0, GapsBefore=0, GapsAfter=0, Section=0, Shrink=0, TillShort=0; bool bCopy=false, bRoamDone=false; double Waited=0.; };
	FProbe ProbeForTest() const;
#endif

private:
	enum class EWait : uint8 { Off, AtTill, Shelf, Roam, Back, Leaving };
	enum class EThief : uint8 { None, Waiting, Entering, Browsing, Outbound, Returning, Leaving, Paying, Done };
	EWait Wait=EWait::Off;
	EThief Thief=EThief::None;
	int32 Seed=0, Night=0, Punch=0, Serial=0;
	bool bCopy=false, bWalkoutTaken=false, bRoamDone=false, bGreeted=false, bSeenOnWatch=false, bTook=false;
	double Waited=0., RoamClock=0.;
	int32 Bells=0, Section=0, Held=INDEX_NONE, Roam=0;
	int32 Shrink=0, TillShort=0, Repaid=0;
	// Tonight's thief
	int32 ThiefAt=0, ThiefRole=0, ThiefHeld=INDEX_NONE, ThiefSect=0;
	double ThiefClock=0.;
	bool bThiefWatched=false, bThiefOnTape=false, bThiefGone=false, bReturning=false, bRepays=false, bSensor=false, bAtDoor=false;
	int32 OwedProduct=-1, OwedCents=0;
	FS47RestlessCard Carried;
	bool bCardReadTonight=false;
	TArray<FString> Lines;
	int32 Walkouts=0, Takes=0, Roams=0, GapsBefore=0, GapsAfter=0, TotalBells=0;
	void StepWaiting(FS47RestlessHost& Host,double Dt,bool bWaiting,bool bCalm,bool bExcused);
	void StepThief(FS47RestlessHost& Host,double Dt,bool bWaiting,bool bCalm);
	void RoamEffect(FS47RestlessHost& Host);
	FVector2D RoamSpot(const FS47RestlessHost& Host) const;
	void PutBack(FS47RestlessHost& Host);
};
