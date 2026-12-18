#include "S47MidnightReview.h"

int32 FS47MidnightReview::Units() const
{
	return Shelf[0]+Shelf[1]+Shelf[2];
}
int32 FS47MidnightReview::Hygiene() const
{
	return int32(bApronClean)+int32(bAisleClear)+int32(bCounterClear);
}
int32 FS47MidnightReview::StarsInTenths() const
{
	const int32 Points=Units()+Hygiene()*3+(Sign.IsEmpty()?0:9);
	return FMath::RoundToInt(50.*Points/27.);
}

FString FS47MidnightReview::Screen() const
{
	const int32 Stars=StarsInTenths();
	return FString::Printf(TEXT("CUSTOMER RATING   %d.%d / 5\n"
		"Display   %d / 9 items   |   Cola %d   Crackers %d   Batteries %d\n"
		"Clean areas   %d / 3   |   Apron %s   Aisle %s   Counter %s\n"
		"Customer sign   %s%s"),Stars/10,Stars%10,Units(),Shelf[0],Shelf[1],Shelf[2],Hygiene(),
		bApronClean?TEXT("clean"):TEXT("oil"), bAisleClear?TEXT("clear"):TEXT("cups"),
		bCounterClear?TEXT("clear"):TEXT("needs cleanup"), Sign.IsEmpty()?TEXT("empty rail"):*Sign,
		bBinSeen?TEXT("\nBin   limbs over the rim"):TEXT("")); // BINPILE: its own label, not a clean area
}
FString FS47MidnightReview::Comment() const
{
	// The least satisfactory part of the actual shop supplies a specific reason.
	if(!bCounterClear && bBlood) return TEXT("Blood on the tile by the register. I nearly turned round at the door."); // S2 GORE
	if(!bCounterClear) return TEXT("There was broken merchandise by my shoes at checkout.");
	if(bBinSeen) return TEXT("Somebody's arm is hanging out of your trash. I came in anyway."); // BINPILE
	if(Hygiene()*3<=Units() && Hygiene()<3 && (Hygiene()<2 || !Sign.IsEmpty()))
		return !bAisleClear ? TEXT("Had to step over cups to get to the register.") : TEXT("Nearly slipped on that oil out by the pumps.");
	if(Units()<5)
	{
		int32 Low=0;
		for(int32 Row=1;Row<FS47MidnightRetail::RowCount;++Row) if(Shelf[Row]<Shelf[Low]) Low=Row;
		const TCHAR* Lines[]={TEXT("Not much left in the cola row tonight."),TEXT("The cracker row looked pretty bare."),TEXT("I could see the shelf through the battery packs.")};
		return Lines[Low];
	}
	if(Sign.IsEmpty()) return TEXT("Blank rail by the till. Couldn't tell what the shop had on special.");
	return FString::Printf(TEXT("Read the sign while I browsed: \"%s\"."),*Sign);
}
