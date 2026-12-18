#include "S47MidnightRestless.h"
#include "S47Json.h"
#include "S47MidnightProducts.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MidnightRestless,Log,All);

namespace
{
	TAutoConsoleVariable<int32> CVarCalicheRestless(TEXT("s47.caliche.Restless"),1,
		TEXT("Night Shift customers who act (S5, 8 Dec): 1 a local kept waiting at the till rings the desk bell (20 s), takes a unit off a stocked section ")
		TEXT("(40 s, a real hole) and walks out (60 s, lost basket and shrink); a copy left alone 45 s goes behind the counter (till short), into the staff hall ")
		TEXT("(reads the timecard: copies know the DESK punch from the next night) or into the open cooler (sodas written off); from night 2 one light-fingered ")
		TEXT("local pockets a unit when nobody watches, the door sensor chirps, a word makes him put it back, and let go he returns the next night and may pay. ")
		TEXT("Read each frame. 0 as D318: customers wait for ever and nobody else comes in."));

	uint32 RestlessMix(int32 A,int32 B,int32 C,uint32 Salt)
	{
		return HashCombineFast(HashCombineFast(GetTypeHash(uint32(A)^Salt),GetTypeHash(B)),GetTypeHash(C));
	}
	FString RestlessMoney(int32 Cents) { return FString::Printf(TEXT("$%d.%02d"),Cents/100,Cents%100); }
	const TCHAR* RestlessRoamPlace(int32 Roam)
	{
		return Roam==0 ? TEXT("behind the counter") : Roam==1 ? TEXT("in the staff hall") : TEXT("in the cooler");
	}
}

bool FS47MidnightRestless::On() { return CVarCalicheRestless.GetValueOnGameThread()!=0; }

int32 FS47MidnightRestless::BellsDue(double Waited)
{
	if(Waited<BellAfter) return 0;
	return 1+FMath::FloorToInt32((FMath::Min(Waited,ShelfAfter-.001)-BellAfter)/RingAgain);
}

int32 FS47MidnightRestless::CopyRoam(int32 InSeed,int32 InNight,int32 Visit)
{
	return int32(RestlessMix(InSeed,InNight,Visit,0x524f414du)%3u);
}

int32 FS47MidnightRestless::ThiefTicket(int32 InSeed,int32 InNight,bool bAisleNight)
{
	// Night 6 has its own shopper at the door (the cola, AdvanceAisleVisitor); the light-fingered local stays home.
	if(InNight<ThiefFromNight || bAisleNight) return 0;
	return 1+int32(RestlessMix(InSeed,InNight,1,0x54484546u)%4u);
}

int32 FS47MidnightRestless::ThiefSection(int32 InSeed,int32 InNight)
{
	return 1+int32(RestlessMix(InSeed,InNight,2,0x53454354u)%4u);
}

bool FS47MidnightRestless::ThiefPays(int32 InSeed,int32 InNight,bool bOnTape)
{
	return bOnTape || (RestlessMix(InSeed,InNight,3,0x50415953u)&1u)!=0;
}

FS47RestlessCard& FS47MidnightRestless::Signed()
{
	static FS47RestlessCard Card;
	return Card;
}

void FS47MidnightRestless::ReadCard(const TSharedPtr<FJsonObject>& Card,FS47RestlessCard& Out)
{
	Out=FS47RestlessCard();
	const auto Field=S47J::Obj(Card,TEXT("restless"));
	if(!Field.IsValid() || S47J::Int(Field,TEXT("version"))!=1) return;
	FS47RestlessCard In;
	In.ThiefRole=S47J::Int(Field,TEXT("thiefRole"),-1);
	In.OwedProduct=S47J::Int(Field,TEXT("owedProduct"),-1);
	In.OwedCents=S47J::Int(Field,TEXT("owedCents"));
	In.bOnTape=S47J::Bool(Field,TEXT("onTape"));
	In.CardReadNight=S47J::Int(Field,TEXT("cardReadNight"));
	// Anything outside a live night's limits reads as nothing carried.
	const bool bThief=In.ThiefRole>=0;
	if(In.ThiefRole<-1 || In.ThiefRole>7 || In.CardReadNight<0 || In.CardReadNight>1000000 || In.OwedCents<0 || In.OwedCents>10000) return;
	if(bThief!=(In.OwedProduct>=0 && In.OwedProduct<int32(ES47Product::Count) && In.OwedCents>0) || (!bThief && (In.OwedProduct!=-1 || In.OwedCents || In.bOnTape))) return;
	Out=In;
}

void FS47MidnightRestless::WriteCard(const TSharedPtr<FJsonObject>& Card,const FS47RestlessCard& In)
{
	// Written only when something is carried, so a D318 card and a card from a quiet night read the same.
	if(!Card.IsValid() || In.IsDefault()) return;
	auto Field=S47J::New();
	S47J::Set(Field,TEXT("version"),1);
	if(In.ThiefRole>=0)
	{
		S47J::Set(Field,TEXT("thiefRole"),In.ThiefRole);
		S47J::Set(Field,TEXT("owedProduct"),In.OwedProduct);
		S47J::Set(Field,TEXT("owedCents"),In.OwedCents);
		if(In.bOnTape) S47J::Set(Field,TEXT("onTape"),true);
	}
	if(In.CardReadNight>0) S47J::Set(Field,TEXT("cardReadNight"),In.CardReadNight);
	S47J::Set(Card,TEXT("restless"),Field);
}

void FS47MidnightRestless::StartNight(int32 InSeed,int32 InNight,int32 InPunch,const FS47RestlessCard& Card)
{
	*this=FS47MidnightRestless();
	Seed=InSeed; Night=InNight; Punch=InPunch; Carried=Card;
	if(Carried.ThiefRole>=0)
	{
		// Last night's thief comes in while the first customer waits. He pays, or (by the seed, never when on tape) does it again.
		bReturning=true; bRepays=ThiefPays(Seed,Night,Carried.bOnTape);
		ThiefRole=Carried.ThiefRole; ThiefAt=1; Thief=EThief::Waiting;
		ThiefSect=ThiefSection(Seed,Night);
	}
	else if(const int32 Ticket=ThiefTicket(Seed,Night,Night==6))
	{
		ThiefAt=Ticket; Thief=EThief::Waiting;
		// Bodies 1 to 7: body 0 is the station coveralls the staff wear (the drawer-pay clerk, the relief, the tall clerk).
		ThiefRole=1+int32(RestlessMix(Seed,Night,4,0x524f4c45u)%7u);
		ThiefSect=ThiefSection(Seed,Night);
	}
}

void FS47MidnightRestless::Visit(FS47RestlessHost& Host,bool bInCopy,int32 InSerial)
{
	(void)Host;
	bCopy=bInCopy; Serial=InSerial;
	Wait=EWait::AtTill; Waited=0.; RoamClock=0.; Bells=0; Held=INDEX_NONE; Section=0; Roam=0;
	bWalkoutTaken=false; bRoamDone=false; bGreeted=false; bSeenOnWatch=false; bTook=false;
}

void FS47MidnightRestless::Departed(FS47RestlessHost& Host)
{
	// A customer shot or served away from the till puts nothing in a pocket: the unit goes back (a walkout has already let go of it).
	PutBack(Host);
	Wait=EWait::Off; Waited=0.;
}

void FS47MidnightRestless::Clear(FS47RestlessHost& Host)
{
	if(Host.Present(1)) Host.Remove();
	Wait=EWait::Off; Thief=EThief::Done;
}

void FS47MidnightRestless::Step(FS47RestlessHost& Host,double Dt,bool bWaiting,bool bCalm,bool bExcused)
{
	if(Dt<=0.) return;
	// Switched off mid-night: a customer away from the till walks back and the extra local leaves; nothing new starts.
	if(!On()) bCalm=false;
	StepWaiting(Host,Dt,bWaiting,bCalm,bExcused);
	StepThief(Host,Dt,bWaiting,bCalm);
}

FVector2D FS47MidnightRestless::RoamSpot(const FS47RestlessHost& Host) const
{
	return Host.Spot(Roam==0 ? ES47RestlessSpot::BehindCounter : Roam==1 ? ES47RestlessSpot::StaffHall : ES47RestlessSpot::Cooler);
}

void FS47MidnightRestless::PutBack(FS47RestlessHost& Host)
{
	if(Held==INDEX_NONE) return;
	Host.ReturnUnit(Held);
	Held=INDEX_NONE;
}

void FS47MidnightRestless::StepWaiting(FS47RestlessHost& Host,double Dt,bool bWaiting,bool bCalm,bool bExcused)
{
	if(Wait==EWait::Off || Wait==EWait::Leaving) return;
	// Only a customer who has reached the till is ours; the walk in from the road is the station's.
	if(Wait==EWait::AtTill && !bWaiting) return;
	if(!bCalm) { if(Wait!=EWait::AtTill) { PutBack(Host); Wait=EWait::Back; } }
	const bool bAway=bCalm && ClerkAway(Host.ClerkAt(),Host.Spot(ES47RestlessSpot::ClerkStand),Host.Spot(ES47RestlessSpot::Till));
	// Night 1 teaches the till: the clock stops at the bells. Work the game asked for holds it where it is.
	const double Ceiling=Night<ActFromNight ? ShelfAfter-.001 : LeaveAfter+1.;
	if(bAway && !bExcused) Waited=FMath::Min(Waited+Dt,Ceiling);
	// A copy that read the timecard on an earlier night greets the clerk by tonight's punch.
	if(bWaiting && !bGreeted && Wait==EWait::AtTill)
	{
		bGreeted=true;
		Serial=Host.Serial(); // an arrival held while the last customer left is counted only now
		if(bCalm && bCopy && Carried.CardReadNight>0 && Carried.CardReadNight<Night && Punch>0)
		{
			Host.Say(FString::Printf(TEXT("“Evening, %03d.” The customer says your DESK punch before you say a word."),Punch));
			Lines.AddUnique(TEXT("Counter: a customer knew my DESK punch."));
			UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless copy said the DESK punch %03d (card read night %d)"),Punch,Carried.CardReadNight);
		}
	}
	switch(Wait)
	{
	case EWait::AtTill:
		if(!bAway) { if(Waited>0.) Waited=0.; Bells=0; return; }
		if(bCopy)
		{
			if(Waited<CopyAfter || Night<ActFromNight) return;
			Roam=CopyRoam(Seed,Night,Serial); Wait=EWait::Roam; RoamClock=0.; ++Roams;
			UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless copy left the till for %s after %.0f s"),RestlessRoamPlace(Roam),Waited);
			return;
		}
		if(BellsDue(Waited)>Bells)
		{
			++Bells; ++TotalBells;
			Host.Sound(ES47RestlessSound::DeskBell,Host.Spot(ES47RestlessSpot::Till));
			// One caption per customer; the later rings are only heard.
			if(Bells==1) Host.Say(TEXT("Ding. The customer at the till rings the desk bell."));
			UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless bell %d after %.0f s away"),Bells,Waited);
		}
		if(LocalStage(Waited)>=2)
		{
			Section=1+int32(RestlessMix(Seed,Night,Serial,0x53484c46u)%4u);
			GapsBefore=Host.SectionGaps(Section);
			Wait=EWait::Shelf;
			UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless customer leaves the till for the %s shelf"),*Host.SectionName(Section));
		}
		return;
	case EWait::Shelf:
		if(!bAway)
		{
			const FString What=Held!=INDEX_NONE ? Host.ProductName(Host.FacingProduct(Held)) : FString();
			PutBack(Host); Wait=EWait::Back;
			if(bCalm && !What.IsEmpty()) Host.Say(FString::Printf(TEXT("The customer you kept waiting puts the %s back and heads for the till."),*What));
			return;
		}
		if(Host.WalkTo(0,Host.Spot(ES47RestlessSpot::Section,Section),Dt))
		{
			Host.Face(0,Host.Spot(ES47RestlessSpot::Shelf,Section));
			if(!bTook)
			{
				bTook=true;
				Held=Host.TakeUnit(Section,int32(RestlessMix(Seed,Night,Serial,0x54414b45u)&0xffff));
				if(Held!=INDEX_NONE)
				{
					++Takes; GapsAfter=Host.SectionGaps(Section);
					Host.Sound(ES47RestlessSound::Take,Host.At(0));
					UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless shelf take %s %s, %d holes"),*Host.SectionName(Section),*Host.ProductName(Host.FacingProduct(Held)),GapsAfter);
				}
			}
		}
		if(Waited<LeaveAfter) return;
		{
			// Gone: the ticket closes as a lost sale (the shift sees WalkoutDue); what is in their hand leaves with them.
			const int32 Cents=Held!=INDEX_NONE ? Host.FacingCents(Held) : 0;
			const FString What=Held!=INDEX_NONE ? Host.ProductName(Host.FacingProduct(Held)) : FString();
			Shrink+=Cents; ++Walkouts; Wait=EWait::Leaving;
			// No caption here: the shift closes the ticket in the same frame and its own toast says the customer walked out.
			Lines.Add(What.IsEmpty() ? FString(TEXT("Counter: a customer waited a minute alone at the till and walked out. No sale."))
				: FString::Printf(TEXT("Counter: a customer waited a minute alone and walked out with the %s, unpaid. No sale. Shrink %s."),*What,*RestlessMoney(Cents)));
			UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless walkout after %.0f s, bells %d, took %s, shrink %d"),Waited,Bells,What.IsEmpty() ? TEXT("nothing") : *What,Cents);
			Held=INDEX_NONE;
		}
		return;
	case EWait::Roam:
		if(!bAway)
		{
			Wait=EWait::Back;
			if(bCalm) Host.Say(Roam==0 ? TEXT("The customer steps out from behind your counter and goes back to the till.")
				: Roam==1 ? TEXT("The customer comes back out of the staff hall and walks to the till.")
				: TEXT("The cooler door thumps shut. The customer walks back to the till."));
			return;
		}
		if(!Host.WalkTo(0,RoamSpot(Host),Dt)) return;
		Host.Face(0,Roam==0 ? Host.Spot(ES47RestlessSpot::Till) : Roam==2 ? Host.Spot(ES47RestlessSpot::CoolerShelf) : Host.Spot(ES47RestlessSpot::StaffHall)+FVector2D(-1.,0.));
		if(bRoamDone) return;
		if(!bExcused) RoamClock+=Dt;
		if(RoamClock<CopyActAfter) return;
		RoamEffect(Host);
		return;
	case EWait::Back:
		if(Host.WalkTo(0,Host.Spot(ES47RestlessSpot::Till),Dt))
		{
			Host.Face(0,Host.Spot(ES47RestlessSpot::Till)+FVector2D(0.,1.));
			Wait=EWait::AtTill; Waited=0.; Bells=0;
		}
		return;
	case EWait::Off:
	case EWait::Leaving:
		return;
	}
}

void FS47MidnightRestless::RoamEffect(FS47RestlessHost& Host)
{
	bRoamDone=true;
	switch(Roam)
	{
	case 0:
		TillShort+=TillShortCents;
		Host.Sound(ES47RestlessSound::Drawer,Host.Spot(ES47RestlessSpot::BehindCounter));
		Host.Say(TEXT("The till drawer rings open. Nobody rang a sale."));
		Lines.Add(FString::Printf(TEXT("Till count: %s short. A customer stood behind the counter while I was away."),*RestlessMoney(TillShortCents)));
		break;
	case 1:
		bCardReadTonight=true;
		Lines.Add(TEXT("Staff hall: a customer stood at the timecard rack while I was away."));
		break;
	default:
	{
		int32 Spoiled=0, Cents=0;
		FString What;
		for(int32 I=0;I<CoolerSpoiled;++I)
		{
			const int32 F=Host.TakeUnit(CoolerSection,I);
			if(F==INDEX_NONE) break;
			++Spoiled; Cents+=Host.FacingCents(F); What=Host.ProductName(Host.FacingProduct(F));
		}
		Shrink+=Cents;
		Host.Say(TEXT("Somewhere in the shop the cooler compressor labours. Its door is standing open."));
		Lines.Add(Spoiled ? FString::Printf(TEXT("Cooler: door found standing open, a customer inside. %d %s written off warm, %s."),Spoiled,*What,*RestlessMoney(Cents))
			: FString(TEXT("Cooler: door found standing open, a customer inside.")));
		break;
	}
	}
	UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless copy roam %s, till short %d, shrink %d, card read %d"),RestlessRoamPlace(Roam),TillShort,Shrink,bCardReadTonight);
}

void FS47MidnightRestless::StepThief(FS47RestlessHost& Host,double Dt,bool bWaiting,bool bCalm)
{
	if(Thief==EThief::None || Thief==EThief::Done) return;
	if(!bCalm)
	{
		// A hunt or a dark shop: he is gone at once, with whatever he holds.
		if(ThiefHeld!=INDEX_NONE)
		{
			OwedProduct=Host.FacingProduct(ThiefHeld); OwedCents=Host.FacingCents(ThiefHeld);
			Shrink+=OwedCents; bThiefGone=true; ThiefHeld=INDEX_NONE;
		}
		if(Host.Present(1)) Host.Remove();
		if(Thief!=EThief::Waiting) Thief=EThief::Done;
		return;
	}
	const FVector2D Stand=Host.Spot(ES47RestlessSpot::Section,ThiefSect);
	switch(Thief)
	{
	case EThief::Waiting:
		if(Serial<ThiefAt || !bWaiting) return;
		if(bReturning && Host.BodyAtTill(ThiefRole)) { ThiefClock=0.; return; }
		if((ThiefClock+=Dt)<8.) return;
		ThiefClock=0.;
		{
			const int32 Body=Host.Spawn(ThiefRole,bReturning);
			if(Body==INDEX_NONE) { Thief=EThief::Done; return; }
			ThiefRole=Body;
		}
		Thief=EThief::Entering;
		UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless local %s, body %d, %s shelf"),
			bReturning ? (bRepays ? TEXT("returns to pay") : TEXT("returns")) : TEXT("comes in"),ThiefRole,*Host.SectionName(ThiefSect));
		return;
	case EThief::Entering:
		if(bReturning && bRepays)
		{
			if(!Host.WalkTo(1,Host.Spot(ES47RestlessSpot::TillSide),Dt)) return;
			Host.Face(1,Host.Spot(ES47RestlessSpot::TillSide)+FVector2D(0.,1.));
			Thief=EThief::Paying; ThiefClock=0.;
			return;
		}
		if(!Host.WalkTo(1,Stand,Dt)) return;
		Thief=EThief::Browsing; ThiefClock=0.;
		return;
	case EThief::Browsing:
		Host.Face(1,Host.Spot(ES47RestlessSpot::Shelf,ThiefSect));
		if(Host.ClerkSees(Host.At(1),ThiefWatchReach,.80)) bThiefWatched=true;
		if((ThiefClock+=Dt)<ThiefBrowse) return;
		if(bThiefWatched)
		{
			Thief=EThief::Leaving;
			Lines.Add(FString::Printf(TEXT("Floor: a browser at the %s shelf left with nothing while I watched."),*Host.SectionName(ThiefSect).ToLower()));
			UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless thief watched, left empty-handed"));
			return;
		}
		ThiefHeld=Host.TakeUnit(ThiefSect,int32(RestlessMix(Seed,Night,5,0x504f434bu)&0xffff));
		if(ThiefHeld==INDEX_NONE) { Thief=EThief::Leaving; return; }
		Host.Sound(ES47RestlessSound::Take,Host.At(1));
		Thief=EThief::Outbound; bSensor=false; bAtDoor=false;
		UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless thief pocketed %s from %s, %d holes"),
			*Host.ProductName(Host.FacingProduct(ThiefHeld)),*Host.SectionName(ThiefSect),Host.SectionGaps(ThiefSect));
		return;
	case EThief::Outbound:
		if(!bSensor && FVector2D::Distance(Host.At(1),Host.Spot(ES47RestlessSpot::DoorInside))<1.)
		{
			bSensor=true;
			Host.Sound(ES47RestlessSound::DoorSensor,Host.Spot(ES47RestlessSpot::DoorInside));
			Host.Say(FString::Printf(TEXT("The front-door sensor chirps. Someone is leaving with the %s."),*Host.ProductName(Host.FacingProduct(ThiefHeld))));
		}
		if(!bAtDoor) { if(Host.WalkTo(1,Host.Spot(ES47RestlessSpot::DoorInside),Dt)) bAtDoor=true; return; }
		if(!Host.WalkTo(1,Host.Spot(ES47RestlessSpot::Pavement),Dt)) return;
		{
			const int32 Cents=Host.FacingCents(ThiefHeld);
			const FString What=Host.ProductName(Host.FacingProduct(ThiefHeld));
			Shrink+=Cents; bThiefGone=true;
			OwedProduct=Host.FacingProduct(ThiefHeld); OwedCents=Cents;
			Lines.Add(FString::Printf(TEXT("Door check: the %s left the shop unpaid in a local's pocket. Shrink %s.%s%s"),*What,*RestlessMoney(Cents),
				bReturning ? TEXT(" Same man as last night.") : TEXT(""),bThiefOnTape ? TEXT(" The station watch has him at the shelf.") : TEXT("")));
			UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless thief walked out with %s, shrink %d, on tape %d"),*What,Cents,bThiefOnTape);
			ThiefHeld=INDEX_NONE;
			Host.Remove(); Thief=EThief::Done;
		}
		return;
	case EThief::Returning:
		if(!Host.WalkTo(1,Stand,Dt)) return;
		Host.Face(1,Host.Spot(ES47RestlessSpot::Shelf,ThiefSect));
		if(ThiefHeld!=INDEX_NONE)
		{
			const FString What=Host.ProductName(Host.FacingProduct(ThiefHeld));
			Host.ReturnUnit(ThiefHeld); ThiefHeld=INDEX_NONE;
			Lines.Add(FString::Printf(TEXT("Door check: the %s went back on the %s shelf after a word. No shrink."),*What,*Host.SectionName(ThiefSect).ToLower()));
			UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless thief put %s back"),*What);
		}
		Thief=EThief::Leaving;
		return;
	case EThief::Paying:
		if((ThiefClock+=Dt)<1.2) return;
		Repaid+=Carried.OwedCents;
		{
			const FString What=Carried.OwedProduct>=0 ? Host.ProductName(Carried.OwedProduct) : FString(TEXT("goods"));
			Host.Sound(ES47RestlessSound::Drawer,Host.Spot(ES47RestlessSpot::TillSide));
			Host.Say(FString::Printf(TEXT("The man from last night lays %s on the counter. “For the %s. Don't make a thing of it.”"),*RestlessMoney(Carried.OwedCents),*What));
			Lines.Add(FString::Printf(TEXT("Restitution: %s paid at the counter for last night's %s."),*RestlessMoney(Carried.OwedCents),*What));
			UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless thief repaid %d (on tape %d)"),Carried.OwedCents,Carried.bOnTape);
		}
		Thief=EThief::Leaving;
		return;
	case EThief::Leaving:
		if(!Host.WalkTo(1,Host.Spot(ES47RestlessSpot::Pavement),Dt)) return;
		Host.Remove(); Thief=EThief::Done;
		// A man who paid may still come back as tonight's thief later; one who did not pay was tonight's thief already.
		return;
	case EThief::None:
	case EThief::Done:
		return;
	}
}

FString FS47MidnightRestless::ConfrontPrompt(const FS47RestlessHost& Host) const
{
	if(!On()) return {};
	if((Thief==EThief::Outbound || Thief==EThief::Browsing) && ThiefHeld!=INDEX_NONE && Host.Present(1) && Host.ClerkSees(Host.At(1),ConfrontReach,.945))
		return TEXT("Ask this shopper for a receipt");
	if((Wait==EWait::Shelf || Wait==EWait::Roam) && Host.ClerkSees(Host.At(0),ConfrontReach,.945))
		return TEXT("Ask the customer back to the till");
	return {};
}

bool FS47MidnightRestless::Confront(FS47RestlessHost& Host)
{
	if(ConfrontPrompt(Host).IsEmpty()) return false;
	if((Thief==EThief::Outbound || Thief==EThief::Browsing) && ThiefHeld!=INDEX_NONE && Host.ClerkSees(Host.At(1),ConfrontReach,.945))
	{
		Thief=EThief::Returning;
		Host.Face(1,Host.ClerkAt());
		Host.Say(FString::Printf(TEXT("“A receipt? … All right, all right.” He turns back to put the %s on the shelf."),*Host.ProductName(Host.FacingProduct(ThiefHeld))));
		UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless thief confronted"));
		return true;
	}
	Host.Face(0,Host.ClerkAt());
	if(bCopy) Host.Say(TEXT("It looks at you without blinking for a long moment. Then it walks back to the till."));
	else
	{
		const FString What=Held!=INDEX_NONE ? Host.ProductName(Host.FacingProduct(Held)) : FString();
		Host.Say(What.IsEmpty() ? FString(TEXT("“I've been ringing for ages.” The customer follows you to the till."))
			: FString::Printf(TEXT("“I've been ringing for ages.” The customer puts the %s back and follows you to the till."),*What));
		PutBack(Host);
	}
	Wait=EWait::Back; Waited=0.;
	UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless customer confronted (%s)"),bCopy ? TEXT("copy") : TEXT("local"));
	return true;
}

void FS47MidnightRestless::CameraFrame(const FS47RestlessHost& Host,const FVector& Mount,const FVector& Aim,double FovDegrees)
{
	if(!On()) return;
	const FVector Axis=(Aim-Mount).GetSafeNormal();
	// Inside the picture with a margin, in the shop's range, and nothing solid between the lens and the chest.
	auto InPicture=[&](int32 Who)
	{
		const FVector Chest=Host.Chest(Who), To=Chest-Mount;
		if(To.Size()<.6 || To.Size()>18.) return false;
		return FVector::DotProduct(To.GetSafeNormal(),Axis)>=FMath::Cos(FMath::DegreesToRadians(FovDegrees*.45)) && Host.ClearLine(Mount,Chest);
	};
	if((Thief==EThief::Browsing || Thief==EThief::Outbound) && Host.Present(1) && !bThiefOnTape && InPicture(1))
	{
		bThiefOnTape=true;
		UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless thief on the station watch (%s)"),Thief==EThief::Browsing ? TEXT("browsing") : TEXT("leaving"));
	}
	if((Wait==EWait::Shelf || Wait==EWait::Roam) && !bSeenOnWatch && InPicture(0))
	{
		bSeenOnWatch=true;
		UE_LOG(LogS47MidnightRestless,Display,TEXT("S47 Midnight: restless customer on the station watch, %s"),Wait==EWait::Shelf ? TEXT("at the shelves") : RestlessRoamPlace(Roam));
	}
}

TArray<FString> FS47MidnightRestless::ReportLines() const
{
	if(!On()) return {};
	TArray<FString> Out=Lines;
	if(TotalBells>0 && Walkouts==0) Out.Insert(FString::Printf(TEXT("Counter: the desk bell rang %d %s while I was away from the till."),TotalBells,TotalBells==1 ? TEXT("time") : TEXT("times")),0);
	if(Shrink+TillShort>NightLossCap)
		Out.Add(FString::Printf(TEXT("Floor losses over %s tonight are written off by the county."),*RestlessMoney(NightLossCap)));
	return Out;
}

FS47RestlessCard FS47MidnightRestless::SignedCard() const
{
	FS47RestlessCard Out;
	Out.CardReadNight=bCardReadTonight ? Night : Carried.CardReadNight;
	if(bThiefGone && OwedCents>0)
	{
		Out.ThiefRole=ThiefRole; Out.OwedProduct=OwedProduct; Out.OwedCents=OwedCents; Out.bOnTape=bThiefOnTape;
	}
	return Out;
}

#if !UE_BUILD_SHIPPING
FS47MidnightRestless::FProbe FS47MidnightRestless::ProbeForTest() const
{
	FProbe P;
	P.Bells=TotalBells; P.Takes=Takes; P.Walkouts=Walkouts; P.Roams=Roams; P.GapsBefore=GapsBefore; P.GapsAfter=GapsAfter;
	P.Section=Section; P.Shrink=Shrink; P.TillShort=TillShort; P.bCopy=bCopy; P.bRoamDone=bRoamDone; P.Waited=Waited;
	return P;
}
#endif

void FS47MidnightRestless::SelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	Check(LocalStage(BellAfter-.1)==0 && LocalStage(BellAfter)==1 && LocalStage(ShelfAfter)==2 && LocalStage(LeaveAfter)==3 && BellAfter<ShelfAfter && ShelfAfter<LeaveAfter,
		TEXT("restless: a waiting local rings, then goes to the shelves, then leaves, in that order"));
	Check(BellsDue(BellAfter-1.)==0 && BellsDue(BellAfter)==1 && BellsDue(BellAfter+RingAgain)==2 && BellsDue(LeaveAfter)==BellsDue(ShelfAfter-.01) && BellsDue(LeaveAfter)<=3,
		TEXT("restless: the bell rings at 20 s and every 12 s until the customer leaves the till, never more than three times"));
	Check(CopyAfter>BellAfter && CopyAfter<LeaveAfter && CopyActAfter>=5., TEXT("restless: a copy waits longer than a local's bell, and stands somewhere a while before anything happens"));
	bool Roams[3]={false,false,false}, RoamRange=true;
	for(int32 Visit=1;Visit<=40;++Visit) { const int32 R=CopyRoam(47,5,Visit); RoamRange&=R>=0 && R<3; if(R>=0 && R<3) Roams[R]=true; }
	Check(RoamRange && Roams[0] && Roams[1] && Roams[2] && CopyRoam(47,5,3)==CopyRoam(47,5,3), TEXT("restless: copies roam behind the counter, the staff hall and the cooler, fixed for a seed, night and visit"));
	bool Ticket=ThiefTicket(47,1,false)==0 && ThiefTicket(47,6,true)==0;
	for(int32 N=2;N<=15;++N) { const int32 T=ThiefTicket(47,N,N==6); Ticket&=N==6 ? T==0 : (T>=1 && T<=4); const int32 S=ThiefSection(47,N); Ticket&=S>=1 && S<=4; }
	Check(Ticket, TEXT("restless: one light-fingered local per night from night 2 (not night 6, the door-check night), at tickets 1 to 4, at a stocked section"));
	int32 Pays=0;
	for(int32 N=2;N<40;++N) Pays+=ThiefPays(47,N,false);
	Check(ThiefPays(47,3,true) && ThiefPays(54,9,true) && Pays>4 && Pays<34, TEXT("restless: a thief on tape always pays the next night; otherwise sometimes"));
	Check(AwayFromTill({7981.15,2071.55+AwayMetres+.1},{7981.15,2071.55}) && !AwayFromTill({7981.15,2071.55+1.},{7981.15,2071.55}),
		TEXT("restless: the clock runs only with the clerk away from the till stand"));
	// Review 8 Dec: the shift board and the spill on the shop side, next to the customer, are not away; the stockroom is.
	const FVector2D Stand(7981.15,2071.55), Customer(7981.1,2068.88);
	Check(!ClerkAway({7980.66,2067.54},Stand,Customer) && !ClerkAway({7982.42,2068.37},Stand,Customer) && ClerkAway({7980.55,2075.05},Stand,Customer)
		&& ClerkAway({7963.42,2076.00},Stand,Customer) && CappedLoss(TillShortCents*3+900)==NightLossCap && CappedLoss(65)==65 && TillShortCents<=NightLossCap,
		TEXT("restless: the clerk beside the customer is not away; a night's shrink and short till together never pass the cap"));
	// The card: nothing written for a quiet night, a carried thief and a read timecard survive, damage reads as nothing.
	FS47RestlessCard Quiet, Back;
	auto Card=S47J::New();
	WriteCard(Card,Quiet);
	bool Saved=!S47J::Has(Card,TEXT("restless"));
	FS47RestlessCard Kept;
	Kept.ThiefRole=3; Kept.OwedProduct=7; Kept.OwedCents=85; Kept.bOnTape=true; Kept.CardReadNight=4;
	WriteCard(Card,Kept); ReadCard(Card,Back);
	Saved&=Back.ThiefRole==3 && Back.OwedProduct==7 && Back.OwedCents==85 && Back.bOnTape && Back.CardReadNight==4;
	S47J::Obj(Card,TEXT("restless"))->SetNumberField(TEXT("thiefRole"),9);
	ReadCard(Card,Back);
	Saved&=Back.IsDefault();
	ReadCard(S47J::New(),Back);
	Saved&=Back.IsDefault();
	Check(Saved, TEXT("restless: the timecard carries last night's thief and a read timecard; an old or damaged card reads as nothing"));
}
