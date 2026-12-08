#include "S47MidnightLocals40.h"

#include "S47Json.h"
#include "S47Web.h"
#include "S47TripoCreature.h"
#include "S47CreatureClips.h"

#include "Components/PoseableMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "TextureResource.h"
#include "UObject/StrongObjectPtr.h"

namespace S47MidnightLocals40Local
{
	using namespace S47MidnightLocals40;

	TAutoConsoleVariable<int32> CVarLocals40(TEXT("s47.caliche.Locals40"), 1,
		TEXT("Caliche Night Shift (LOCALS40, round 3 S7): forty county locals, each one of the eight bodies with its own build, tint, hat, glasses ")
		TEXT("and hand item; county photos taken in the game; a copy's clothes tell is one wrong part; a local turned away remembers it. ")
		TEXT("0 = D319's eight locals exactly."));
	TAutoConsoleVariable<int32> CVarLocals40Photos(TEXT("s47.caliche.Locals40Photos"), 1,
		TEXT("Caliche Night Shift (LOCALS40): 1 every county photo is taken in the game of the figure itself; 0 the eight D319 locals keep their ")
		TEXT("painted portraits (the new locals are always photographed). Read when a photo is asked for."));
	int32 Hold = -1;

	FRecipe R(uint8 Body, EBuild Build, ETint Tint, EHat Hat, uint8 Shade, bool bGlasses, EHand Hand)
	{
		FRecipe Out;
		Out.Body = Body; Out.Build = Build; Out.Tint = Tint; Out.Hat = Hat; Out.HatShade = Shade; Out.bGlasses = bGlasses; Out.Hand = Hand;
		return Out;
	}
	// Shades of the headwear: 0 red, 1 navy, 2 green, 3 tan, 4 white, 5 black, 6 brown.
	const TCHAR* const ShadeNames[] = { TEXT("red"), TEXT("navy"), TEXT("green"), TEXT("tan"), TEXT("white"), TEXT("black"), TEXT("brown") };
	const FLinearColor ShadeColors[] = { {.42f,.05f,.04f}, {.035f,.05f,.16f}, {.07f,.18f,.07f}, {.52f,.40f,.24f}, {.74f,.72f,.66f}, {.025f,.025f,.025f}, {.19f,.11f,.05f} };
	static_assert(UE_ARRAY_COUNT(ShadeNames) == UE_ARRAY_COUNT(ShadeColors));

	// Accounts 8-39: five to a body (the D319 local plus four), invented 1986 county names, no real persons. The body's wording
	// (clothes, face) is the same mesh as the D319 local who wears it; the parts tell them apart.
	const FPerson People[] = {
		// Body 0: the attendant's coveralls
		{TEXT("Eddie Trujillo"), TEXT("11 OCT 1957"), TEXT("C-125"), TEXT("12"), TEXT("the gravel pit scale house"), TEXT("a case of brake fluid"),
			TEXT("Pit boss wants the scale ticket by six. He says that every night."),
			TEXT("Mama cuts my hair at the kitchen table. Same way since I was nine."),
			TEXT("Red cap's from the feed store raffle. Only thing I ever won."), false, 1987, 3, 31, R(0, EBuild::Lean, ETint::None, EHat::Cap, 0, false, EHand::Cup)},
		{TEXT("Gil Montoya"), TEXT("23 JAN 1953"), TEXT("C-139"), TEXT("23"), TEXT("the Salado cattle guard"), TEXT("a bucket of lug nuts"),
			TEXT("Cattle guard on the Salado road is loose again. Rattles like a train."),
			TEXT("Doctor says I need the glasses for driving. I need them for reading menus."),
			TEXT("Hat came from my uncle. The coveralls came from the county."), true, 1986, 10, 31, R(0, EBuild::Stout, ETint::Warm, EHat::Cowboy, 3, true, EHand::None)},
		{TEXT("Rudy Archuleta"), TEXT("06 JUN 1961"), TEXT("C-152"), TEXT("34"), TEXT("the county garage night bay"), TEXT("two fan belts"),
			TEXT("Night bay radio's been squawking all shift. Nobody on the other end."),
			TEXT("Hair won't lie flat. Never has, never will."),
			TEXT("Walkie-talkie's the garage's. I sign it out and sign it back."), false, 1988, 1, 31, R(0, EBuild::Average, ETint::Cool, EHat::None, 0, false, EHand::Walkie)},
		{TEXT("Wes Pruitt"), TEXT("19 MAR 1949"), TEXT("C-186"), TEXT("45"), TEXT("the propane yard"), TEXT("a pressure gauge"),
			TEXT("Propane yard smells worse at night. Don't ask me why."),
			TEXT("Got these glasses off the drugstore rack. Two dollars."),
			TEXT("Navy cap and a clipboard. Makes people think I'm the boss."), false, 1986, 4, 2, R(0, EBuild::Broad, ETint::None, EHat::Cap, 1, true, EHand::Papers)},
		// Body 1: the brown county uniform
		{TEXT("Hector Ulibarri"), TEXT("02 DEC 1944"), TEXT("C-208"), TEXT("56"), TEXT("the courthouse boiler room"), TEXT("a box of fuses"),
			TEXT("Courthouse boiler knocks at two every morning. I go down and knock back."),
			TEXT("Same haircut as my badge photo. The barber on Main does it free."),
			TEXT("Night watchman's uniform. The hat's mine, the radio's the county's."), false, 1987, 8, 31, R(1, EBuild::Average, ETint::None, EHat::Cowboy, 6, false, EHand::Walkie)},
		{TEXT("Clay Whitaker"), TEXT("27 JUL 1950"), TEXT("C-231"), TEXT("67"), TEXT("the stock inspector's pens"), TEXT("a brand book"),
			TEXT("Two heifers came in with no brand at all. I'll be writing all night."),
			TEXT("Glasses for the brand book. Small print, smaller brands."),
			TEXT("Inspector's papers go everywhere I go. Even here."), true, 1987, 2, 28, R(1, EBuild::Lean, ETint::Warm, EHat::Cowboy, 5, true, EHand::Papers)},
		{TEXT("Manny Quintana"), TEXT("15 APR 1956"), TEXT("C-250"), TEXT("78"), TEXT("the jail kitchen"), TEXT("a sack of pinto beans"),
			TEXT("Breakfast for eleven prisoners and one deputy. Beans again."),
			TEXT("My wife trims the sides. The top's my own business."),
			TEXT("Hairnet's the health code. I forget I'm wearing it."), false, 1986, 12, 31, R(1, EBuild::Stout, ETint::Cool, EHat::Hairnet, 5, false, EHand::Cup)},
		{TEXT("Orville Teague"), TEXT("08 SEP 1941"), TEXT("C-288"), TEXT("89"), TEXT("the county road grader shed"), TEXT("a grease gun"),
			TEXT("Grader shed lights won't switch off. I pulled the fuse and they stayed on."),
			TEXT("Reading glasses. I keep losing them on top of my head."),
			TEXT("Green cap from the implement dealer. They give them out like candy."), false, 1988, 6, 30, R(1, EBuild::Broad, ETint::Warm, EHat::Cap, 2, true, EHand::None)},
		// Body 2: the brown jacket over a striped shirt
		{TEXT("Homer Kittredge"), TEXT("30 MAY 1921"), TEXT("C-302"), TEXT("13"), TEXT("the grange hall"), TEXT("a bundle of folding chairs"),
			TEXT("Grange meeting ran late. Somebody turned all the chairs to face the window."),
			TEXT("Wore spectacles since the war. Not the last one. The one before."),
			TEXT("White hat for meetings. The minutes stay in my hand where I can see them."), false, 1987, 5, 31, R(2, EBuild::Lean, ETint::None, EHat::Cowboy, 4, true, EHand::Papers)},
		{TEXT("Cecil Varela"), TEXT("12 NOV 1931"), TEXT("C-319"), TEXT("24"), TEXT("the acequia headgate"), TEXT("a padlock and chain"),
			TEXT("Somebody opened the headgate again. Water all over the Archuleta field."),
			TEXT("My hair went silver at forty. My father's did at thirty."),
			TEXT("Tan cap keeps the sun off. The bottle's water, before you ask."), false, 1986, 9, 30, R(2, EBuild::Average, ETint::Warm, EHat::Cap, 3, false, EHand::Bottle)},
		{TEXT("Abel Sandoval"), TEXT("05 AUG 1930"), TEXT("C-356"), TEXT("35"), TEXT("the church bell tower"), TEXT("a can of bell grease"),
			TEXT("Bell rang once at midnight. Nobody was in the tower. I checked."),
			TEXT("Glasses since Korea. The left lens is a little scratched."),
			TEXT("Coffee from the rectory. Father makes it strong enough to stand a spoon in."), true, 1987, 11, 30, R(2, EBuild::Stout, ETint::Cool, EHat::None, 0, true, EHand::Cup)},
		{TEXT("Lyle Pettibone"), TEXT("21 FEB 1928"), TEXT("C-382"), TEXT("46"), TEXT("the old mine office"), TEXT("a roll of tar paper"),
			TEXT("Mine office roof leaks on the old ledgers. Tar paper should hold till spring."),
			TEXT("Face like a saddle, my wife says. She means it kindly."),
			TEXT("Brown hat, brown jacket. I dress like the hills."), false, 1988, 3, 31, R(2, EBuild::Broad, ETint::None, EHat::Cowboy, 6, false, EHand::None)},
		// Body 3: the open cardigan over a light blouse
		{TEXT("Marta Gallegos"), TEXT("18 SEP 1958"), TEXT("C-415"), TEXT("57"), TEXT("the county library"), TEXT("a box of overdue notices"),
			TEXT("The library night drop was full of books nobody checked out. Our stamps, though."),
			TEXT("Glasses for the card catalog. I can't read my own handwriting without them."),
			TEXT("These are overdue notices. Half the county owes me a dime."), false, 1987, 7, 31, R(3, EBuild::Lean, ETint::None, EHat::None, 0, true, EHand::Papers)},
		{TEXT("Peggy Lindquist"), TEXT("03 JUN 1952"), TEXT("C-438"), TEXT("68"), TEXT("the school district office"), TEXT("a ream of mimeo paper"),
			TEXT("District office wants the bus routes printed by seven. On a mimeograph."),
			TEXT("I've had these frames since college. They came back in style twice."),
			TEXT("The cap's my son's. The coffee is mine and I'm keeping it."), true, 1986, 8, 31, R(3, EBuild::Average, ETint::Warm, EHat::Cap, 4, true, EHand::Cup)},
		{TEXT("Rosa Apodaca"), TEXT("26 JAN 1959"), TEXT("C-460"), TEXT("79"), TEXT("the clinic on Second Street"), TEXT("a carton of lab vials"),
			TEXT("The clinic's freezer went warm at midnight. I'm moving the vials to the hospital."),
			TEXT("Pins hold everything. Hair, hem, my whole night."),
			TEXT("Hairnet's for the lab. The bottle is iodine. Don't drink it."), false, 1988, 4, 30, R(3, EBuild::Average, ETint::Cool, EHat::Hairnet, 5, false, EHand::Bottle)},
		{TEXT("Joan Merrill"), TEXT("14 OCT 1950"), TEXT("C-493"), TEXT("91"), TEXT("the weather station"), TEXT("a box of chart paper"),
			TEXT("Barometer at the weather station drops every night at the same minute."),
			TEXT("My hair does what the wind tells it."),
			TEXT("Hat's for the wind. The radio's for the station. I check in on the hour."), false, 1987, 1, 31, R(3, EBuild::Stout, ETint::None, EHat::Cowboy, 3, false, EHand::Walkie)},
		// Body 4: the blue button-down shirt and tan trousers
		{TEXT("Ramon Lucero"), TEXT("09 JUL 1950"), TEXT("C-506"), TEXT("14"), TEXT("the feed lot office"), TEXT("a sack of salt blocks"),
			TEXT("Cattle at the feed lot are all standing facing east. Every one."),
			TEXT("The moustache stays. My mother-in-law hates it."),
			TEXT("Brown hat, brown boots. The soda's for the drive back."), false, 1986, 11, 30, R(4, EBuild::Stout, ETint::None, EHat::Cowboy, 6, false, EHand::Bottle)},
		{TEXT("Dwight Hollis"), TEXT("22 APR 1943"), TEXT("C-561"), TEXT("25"), TEXT("the bank night drop"), TEXT("a canvas deposit bag"),
			TEXT("The bank wants the night drop emptied twice now. Something about the count."),
			TEXT("Glasses for the ledgers. Bankers' eyes go first."),
			TEXT("Deposit slips. Count them if you want, I already did twice."), false, 1987, 10, 31, R(4, EBuild::Lean, ETint::Cool, EHat::None, 0, true, EHand::Papers)},
		{TEXT("Frank Esquibel"), TEXT("01 MAR 1944"), TEXT("C-583"), TEXT("37"), TEXT("the sale barn"), TEXT("a tally book"),
			TEXT("Sale barn's quiet till Thursday. I'm just checking the pens."),
			TEXT("Moustache since high school. Never seen my own lip."),
			TEXT("Black hat for the auction ring. The tally book never leaves me."), false, 1988, 9, 30, R(4, EBuild::Broad, ETint::Warm, EHat::Cowboy, 5, false, EHand::Papers)},
		{TEXT("Lloyd Parnell"), TEXT("16 NOV 1948"), TEXT("C-608"), TEXT("48"), TEXT("the irrigation pump house"), TEXT("a pump impeller"),
			TEXT("Pump house motor runs backward some nights. The electrician says it can't."),
			TEXT("Glasses fog up in the pump house. I wipe them on my shirt."),
			TEXT("Radio's so the farm can find me. Cap's so the sun can't."), true, 1987, 4, 30, R(4, EBuild::Average, ETint::None, EHat::Cap, 2, true, EHand::Walkie)},
		// Body 5: the striped wrap over a long dress
		{TEXT("Opal Herrera"), TEXT("07 MAY 1933"), TEXT("C-625"), TEXT("59"), TEXT("the post office back room"), TEXT("a sack of parcels"),
			TEXT("Post office got a parcel addressed to this station. No sender. I left it on the step."),
			TEXT("These glasses have read every postcard in Caliche. Don't tell anyone."),
			TEXT("The forms go with me. The county wants everything in triplicate."), false, 1986, 7, 31, R(5, EBuild::Average, ETint::Warm, EHat::None, 0, true, EHand::Papers)},
		{TEXT("Vera Ortiz"), TEXT("29 AUG 1937"), TEXT("C-680"), TEXT("61"), TEXT("the rest home on the hill"), TEXT("a box of night lights"),
			TEXT("The rest home wants night lights in every room. The residents asked. All of them."),
			TEXT("I've worn my hair back since nursing school."),
			TEXT("Hairnet's from the kitchen. The coffee's for the drive home."), false, 1987, 12, 31, R(5, EBuild::Lean, ETint::None, EHat::Hairnet, 6, true, EHand::Cup)},
		{TEXT("Edna Pryor"), TEXT("13 DEC 1930"), TEXT("C-693"), TEXT("72"), TEXT("the parish rectory"), TEXT("a box of altar candles"),
			TEXT("Father wants new altar candles before early Mass. The old ones burned down overnight."),
			TEXT("Silver since I was fifty. I like it better."),
			TEXT("My late husband's hat. Fits me better than it fit him."), false, 1988, 2, 28, R(5, EBuild::Stout, ETint::Cool, EHat::Cowboy, 4, false, EHand::None)},
		{TEXT("Consuelo Romero"), TEXT("20 FEB 1935"), TEXT("C-729"), TEXT("83"), TEXT("the dry goods store"), TEXT("a bolt of muslin"),
			TEXT("The dry goods store had its door open at eleven. Nothing missing. Everything moved."),
			TEXT("My glasses are on a chain. I've lost three pairs."),
			TEXT("Coffee keeps me awake for the drive. The wrap keeps me warm."), true, 1986, 6, 30, R(5, EBuild::Average, ETint::None, EHat::None, 0, true, EHand::Cup)},
		// Body 6: the light Western shirt and blue jeans
		{TEXT("Danny Benavidez"), TEXT("04 APR 1962"), TEXT("C-750"), TEXT("94"), TEXT("the rodeo grounds"), TEXT("a coil of lariat rope"),
			TEXT("Horses at the rodeo grounds won't settle. Kicked the boards all night."),
			TEXT("Curls from my mother. Temper from my father."),
			TEXT("Hat's for the arena. The shirt's my lucky one."), false, 1987, 6, 30, R(6, EBuild::Lean, ETint::Warm, EHat::Cowboy, 3, false, EHand::None)},
		{TEXT("Curtis Rhodes"), TEXT("25 SEP 1956"), TEXT("C-768"), TEXT("16"), TEXT("the motel ice machine"), TEXT("a box of room keys"),
			TEXT("The motel ice machine makes a noise like somebody talking. I'm here to fix it."),
			TEXT("Curls get worse when it rains. Which it never does."),
			TEXT("Red cap so the guests know I work there. Radio so the manager knows where."), false, 1988, 8, 31, R(6, EBuild::Average, ETint::None, EHat::Cap, 0, false, EHand::Walkie)},
		{TEXT("Joe Medina"), TEXT("10 JAN 1954"), TEXT("C-791"), TEXT("27"), TEXT("the trading post"), TEXT("a crate of turquoise blanks"),
			TEXT("Trading post sold out of road maps again. Everybody's driving somewhere."),
			TEXT("Glasses for the stones. You can't grade turquoise squinting."),
			TEXT("Soda from the trading post. My brother-in-law runs it, so it's free."), true, 1986, 12, 31, R(6, EBuild::Stout, ETint::Cool, EHat::None, 0, true, EHand::Bottle)},
		{TEXT("Hank Lowry"), TEXT("17 JUN 1958"), TEXT("C-813"), TEXT("38"), TEXT("the drive-in projection booth"), TEXT("two reels of film"),
			TEXT("Drive-in played the second reel to an empty lot. Projector started on its own."),
			TEXT("Glasses from staring at the lamp all night."),
			TEXT("The cap's from the drive-in. The papers are tomorrow's show times."), false, 1987, 9, 30, R(6, EBuild::Broad, ETint::None, EHat::Cap, 5, true, EHand::Papers)},
		// Body 7: the blue diner dress with a white apron
		{TEXT("Tina Garza"), TEXT("28 FEB 1963"), TEXT("C-859"), TEXT("49"), TEXT("the bowling alley snack bar"), TEXT("a box of paper boats"),
			TEXT("Bowling alley's dark, but the pinsetter keeps resetting lane six."),
			TEXT("The fringe is new. Tell me it's not crooked."),
			TEXT("Hairnet's for the snack bar. Order slips stay in my hand so I don't lose them."), false, 1988, 5, 31, R(7, EBuild::Lean, ETint::None, EHat::Hairnet, 6, false, EHand::Papers)},
		{TEXT("Debbie Kowalski"), TEXT("19 NOV 1961"), TEXT("C-882"), TEXT("51"), TEXT("the hospital laundry"), TEXT("a bag of safety pins"),
			TEXT("The hospital laundry came back with a sheet folded nobody's way."),
			TEXT("Glasses since third grade. The kids called me Owl."),
			TEXT("Soda's my dinner tonight. Don't tell my mother."), true, 1987, 3, 31, R(7, EBuild::Average, ETint::Warm, EHat::None, 0, true, EHand::Bottle)},
		{TEXT("Yolanda Sisneros"), TEXT("31 JUL 1964"), TEXT("C-905"), TEXT("62"), TEXT("the cafe at the bus depot"), TEXT("a crate of coffee filters"),
			TEXT("The last bus came through with every seat empty. The driver didn't stop."),
			TEXT("My fringe needs a trim. My boss says so every shift."),
			TEXT("Hairnet and coffee. That's the whole uniform at the depot."), false, 1986, 10, 31, R(7, EBuild::Average, ETint::Cool, EHat::Hairnet, 5, false, EHand::Cup)},
		{TEXT("Carla Weems"), TEXT("06 MAY 1959"), TEXT("C-930"), TEXT("73"), TEXT("the truck stop counter"), TEXT("a carton of pie forks"),
			TEXT("Truck stop's had the same rig parked out back three days. No driver."),
			TEXT("I cut my own hair. You can tell, right?"),
			TEXT("Red cap from the truck stop. Coffee from the truck stop. Life from the truck stop."), false, 1988, 7, 31, R(7, EBuild::Stout, ETint::None, EHat::Cap, 0, false, EHand::Cup)},
	};
	static_assert(UE_ARRAY_COUNT(People) == Count - OldCount, "forty accounts: the eight and thirty-two new locals");

	// The body's wording for the new locals (the mesh the D319 local wears; the eight keep the counter's own wording).
	const TCHAR* const BodyClothes[] = {
		TEXT("green mechanic's coveralls"), TEXT("a brown county uniform"), TEXT("a brown jacket over a striped shirt"), TEXT("an open cardigan over a light blouse"),
		TEXT("a blue button-down shirt and tan trousers"), TEXT("a striped wrap over a long dress"), TEXT("a light Western shirt and blue jeans"),
		TEXT("a blue diner dress with a white apron")
	};
	const TCHAR* const BodyFace[] = {
		TEXT("wavy brown hair folded over the forehead"), TEXT("short dark hair swept to one side, square jaw"), TEXT("swept-back silver hair, long narrow face"),
		TEXT("dark hair pinned up with loose side curls"), TEXT("short silver hair, thick moustache"), TEXT("silver hair gathered back, centre part"),
		TEXT("short dark curls above the brow"), TEXT("auburn fringe with loose wisps at the temples")
	};
	static_assert(UE_ARRAY_COUNT(BodyClothes) == OldCount && UE_ARRAY_COUNT(BodyFace) == OldCount);
	const TCHAR* const Roles[] = { TEXT("attendant"), TEXT("deputy"), TEXT("earl"), TEXT("nora"), TEXT("patron"), TEXT("radio_woman"), TEXT("souvenir_man"), TEXT("waitress") };
	static_assert(UE_ARRAY_COUNT(Roles) == OldCount);

	const TCHAR* const Banned[] = { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("alien"),
		TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("cable"), TEXT("thermos"), TEXT("47") };
	bool Clean(const FString& Line)
	{
		for (const TCHAR* Word : Banned) if (Line.Contains(Word, ESearchCase::IgnoreCase)) return false;
		return true;
	}

	FString HatText(const FRecipe& Look)
	{
		const TCHAR* Shade = ShadeNames[FMath::Min<int32>(Look.HatShade, UE_ARRAY_COUNT(ShadeNames) - 1)];
		switch (Look.Hat)
		{
		case EHat::None: return TEXT("bare-headed");
		case EHat::Cap: return FString::Printf(TEXT("a %s feed cap"), Shade);
		case EHat::Cowboy: return FString::Printf(TEXT("a %s cowboy hat"), Shade);
		case EHat::Hairnet: return TEXT("a hairnet");
		}
		return {};
	}
	FString HandText(const FRecipe& Look)
	{
		const TCHAR* Side = Look.bLeftHand ? TEXT("left") : TEXT("right");
		switch (Look.Hand)
		{
		case EHand::None: return TEXT("empty hands");
		case EHand::Cup: return FString::Printf(TEXT("a coffee cup in the %s hand"), Side);
		case EHand::Bottle: return FString::Printf(TEXT("a soda bottle in the %s hand"), Side);
		case EHand::Walkie: return FString::Printf(TEXT("a walkie-talkie in the %s hand"), Side);
		case EHand::Papers: return FString::Printf(TEXT("a fold of papers in the %s hand"), Side);
		}
		return {};
	}
	// After the clothes, so a filed line is never the tail of a seen one with a word put in front.
	const TCHAR* TintText(ETint Tint)
	{
		switch (Tint)
		{
		case ETint::None: return TEXT("");
		case ETint::Warm: return TEXT(", sun-faded");
		case ETint::Cool: return TEXT(", dark-washed");
		}
		return TEXT("");
	}
	const TCHAR* BuildText(EBuild Build)
	{
		switch (Build)
		{
		case EBuild::Average: return TEXT("");
		case EBuild::Lean: return TEXT(", lean build");
		case EBuild::Stout: return TEXT(", stout build");
		case EBuild::Broad: return TEXT(", broad build");
		}
		return TEXT("");
	}

	struct FFiled { TArray<FString> Clothes, Face; };
	const FFiled& Filed()
	{
		static const FFiled Texts = []
		{
			FFiled Out;
			for (int32 Account = 0; Account < Count; ++Account)
			{
				Out.Clothes.Add(Account < OldCount ? FString() : ClothesText(Account, nullptr));
				Out.Face.Add(Account < OldCount ? FString() : FaceText(Account, nullptr));
			}
			return Out;
		}();
		return Texts;
	}

	TArray<FString>& Memory() { static TArray<FString> Accounts; return Accounts; }
}

using namespace S47MidnightLocals40Local;

// ---------- pure ----------

bool S47MidnightLocals40::On() { return Hold >= 0 ? Hold != 0 : CVarLocals40.GetValueOnAnyThread() != 0; }
bool S47MidnightLocals40::PhotosOn() { return CVarLocals40Photos.GetValueOnAnyThread() != 0; }
int32 S47MidnightLocals40::Active() { return On() ? Count : OldCount; }

S47MidnightLocals40::FTestHold::FTestHold(int32 Value) : Previous(Hold) { Hold = Value; }
S47MidnightLocals40::FTestHold::~FTestHold() { Hold = Previous; }

const TCHAR* S47MidnightLocals40::WrongName(EWrong Wrong)
{
	switch (Wrong)
	{
	case EWrong::None: return TEXT("none");
	case EWrong::Hat: return TEXT("hat");
	case EWrong::Glasses: return TEXT("glasses");
	case EWrong::Tint: return TEXT("tint");
	case EWrong::HandSide: return TEXT("hand");
	case EWrong::Build: return TEXT("build");
	}
	return TEXT("none");
}

const S47MidnightLocals40::FPerson* S47MidnightLocals40::Person(int32 Account)
{
	return Account >= OldCount && Account < Count ? &People[Account - OldCount] : nullptr;
}

S47MidnightLocals40::FRecipe S47MidnightLocals40::Recipe(int32 Account)
{
	if (const FPerson* P = Person(Account)) return P->Look;
	FRecipe Plain;
	Plain.Body = uint8(FMath::Clamp(Account, 0, OldCount - 1));
	return Plain;
}

int32 S47MidnightLocals40::LookCode(int32 Account, EWrong Wrong)
{
	if (Account < 0 || Account >= Count) return INDEX_NONE;
	return Wrong == EWrong::None ? Account : Count + Account * WrongKinds + int32(Wrong);
}
int32 S47MidnightLocals40::LookAccount(int32 Code)
{
	if (Code < 0) return INDEX_NONE;
	return Code < Count ? Code : FMath::Min((Code - Count) / WrongKinds, Count - 1);
}
S47MidnightLocals40::EWrong S47MidnightLocals40::LookWrong(int32 Code)
{
	return Code < Count ? EWrong::None : EWrong((Code - Count) % WrongKinds);
}
S47MidnightLocals40::FRecipe S47MidnightLocals40::Shown(int32 Code)
{
	return Apply(Recipe(FMath::Max(0, LookAccount(Code))), LookWrong(Code));
}
int32 S47MidnightLocals40::Body(int32 Code)
{
	if (Code >= 0 && Code < OldCount) return Code;
	return Code < 0 ? 0 : Recipe(LookAccount(Code)).Body;
}

S47MidnightLocals40::EWrong S47MidnightLocals40::WrongFor(const FRecipe& Look, int32 Night, uint32 Roll)
{
	// Coarse to night 3 (a hat that is not theirs, glasses missing or added); fine from night 4 (the tint, the hand, the build).
	TArray<EWrong, TInlineAllocator<4>> Kinds;
	if (Night <= 3) Kinds = { EWrong::Hat, EWrong::Glasses };
	else
	{
		Kinds = { EWrong::Tint, EWrong::Build };
		if (Look.Hand != EHand::None) Kinds.Add(EWrong::HandSide);
	}
	return Kinds[Roll % uint32(Kinds.Num())];
}

S47MidnightLocals40::FRecipe S47MidnightLocals40::Apply(const FRecipe& From, EWrong Wrong)
{
	FRecipe Out = From;
	switch (Wrong)
	{
	case EWrong::None: break;
	case EWrong::Hat:
		// Bare-headed gets a cap; a cap a cowboy hat; a cowboy hat a cap; a hairnet a cap. Always another shape, not only a shade.
		Out.Hat = From.Hat == EHat::Cap ? EHat::Cowboy : EHat::Cap;
		Out.HatShade = uint8((From.HatShade + 3) % UE_ARRAY_COUNT(ShadeNames));
		break;
	case EWrong::Glasses: Out.bGlasses = !From.bGlasses; break;
	case EWrong::Tint: Out.Tint = ETint((int32(From.Tint) + 1) % 3); break;
	case EWrong::HandSide: Out.bLeftHand = !From.bLeftHand; break;
	case EWrong::Build: Out.Build = From.Build == EBuild::Average ? EBuild::Stout : From.Build == EBuild::Stout ? EBuild::Broad : EBuild::Average; break;
	}
	return Out;
}

FString S47MidnightLocals40::ClothesText(int32 Code, const TCHAR* OwnBase)
{
	const FRecipe Look = Shown(Code);
	const TCHAR* Base = OwnBase ? OwnBase : BodyClothes[Look.Body % OldCount];
	return FString::Printf(TEXT("%s%s%s; %s; %s"), Base, TintText(Look.Tint), BuildText(Look.Build), *HatText(Look), *HandText(Look));
}

FString S47MidnightLocals40::FaceText(int32 Code, const TCHAR* OwnBase)
{
	const FRecipe Look = Shown(Code);
	const TCHAR* Base = OwnBase ? OwnBase : BodyFace[Look.Body % OldCount];
	return FString::Printf(TEXT("%s; %s"), Base, Look.bGlasses ? TEXT("horn-rimmed glasses") : TEXT("no glasses"));
}

const TCHAR* S47MidnightLocals40::FiledClothes(int32 Account)
{
	return Account >= OldCount && Account < Count ? *Filed().Clothes[Account] : TEXT("");
}
const TCHAR* S47MidnightLocals40::FiledFace(int32 Account)
{
	return Account >= OldCount && Account < Count ? *Filed().Face[Account] : TEXT("");
}

TArray<FString>& S47MidnightLocals40::Remembered() { return Memory(); }

TArray<FString> S47MidnightLocals40::ReadCardFile(const FString& Path)
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Path)) return {};
	TArray<FString> Accounts = S47J::Strs(S47J::Read(Text), TEXT("turnedAwayLocals"));
	Accounts.SetNum(FMath::Min(Accounts.Num(), Count));
	return Accounts;
}

void S47MidnightLocals40::WriteCard(const TSharedPtr<FJsonObject>& Card)
{
	// Written only when someone remembers: a card without it reads as nobody turned away (D319's cards).
	if (Card.IsValid() && !Memory().IsEmpty()) S47J::Set(Card, TEXT("turnedAwayLocals"), Memory());
}

void S47MidnightLocals40::SignNight(const TArray<FString>& TurnedAwayTonight)
{
	for (const FString& Account : TurnedAwayTonight)
		if (Memory().Num() < Count) Memory().AddUnique(Account);
	if (!TurnedAwayTonight.IsEmpty())
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: locals40 remembered turned away=%s total=%d"), *FString::Join(TurnedAwayTonight, TEXT(",")), Memory().Num());
}

const TCHAR* S47MidnightLocals40::RememberLine()
{
	return TEXT("\"You turned me away the last time I came in. Same card, same face. Let's try it again.\"");
}

// ---------- engine ----------

namespace S47MidnightLocals40Local
{
	const TCHAR* const SphereMesh = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* const CubeMesh = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const CylinderMesh = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* const LitMaterial = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
	const TCHAR* const PaperMaterial = TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper.M_ArchiveProps_Paper");
	const TCHAR* const CupModel = TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_Cup.retro_office_props_Cup");
	const TCHAR* const BottleModel = TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_Bottle01.SM_Bottle01");
	const TCHAR* const WalkieModel = TEXT("/Game/Licensed/TripoNew/SM_Tripo_Walkie.SM_Tripo_Walkie");
	const TCHAR* const BodyFolder = TEXT("/Game/Licensed/TripoNPC/Rigged/");

	// Where the parts sit on a Tripo body, in its component centimetres at the rest pose (the prepared FBX faces +Y, up +Z; the
	// crown is the top of the mesh's bounds). Measured by eye on the D319 bodies' proportions, not on the models: the engine shows.
	constexpr double EyesBelowCrown = 11.5, FaceFront = 9.5, EyeHalfSpan = 3.1, CapSink = 4., BrimSink = 4.5;
	const FVector Forward(0., 1., 0.);
	// The build: the body's width (X and Y of the mesh) and its height (the figure's own stature).
	FVector Width(EBuild Build)
	{
		switch (Build)
		{
		case EBuild::Average: return FVector(1.);
		case EBuild::Lean: return FVector(.92, .92, 1.);
		case EBuild::Stout: return FVector(1.12, 1.12, 1.);
		case EBuild::Broad: return FVector(1.07, 1.05, 1.);
		}
		return FVector(1.);
	}
	double Height(EBuild Build)
	{
		switch (Build)
		{
		case EBuild::Average: return 1.;
		case EBuild::Lean: return 1.025;
		case EBuild::Stout: return .975;
		case EBuild::Broad: return 1.03;
		}
		return 1.;
	}
	FLinearColor TintColor(ETint Tint)
	{
		switch (Tint)
		{
		case ETint::None: return FLinearColor::White;
		case ETint::Warm: return FLinearColor(1.f, .94f, .88f);
		case ETint::Cool: return FLinearColor(.89f, .94f, 1.f);
		}
		return FLinearColor::White;
	}

	template<class TAsset> TAsset* Load(const TCHAR* Path) { return LoadObject<TAsset>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet); }

	UMaterialInterface* Paint(AS47Web* W, const FLinearColor& Color)
	{
		UMaterialInterface* Base = Load<UMaterialInterface>(LitMaterial);
		if (!Base) return nullptr;
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, W);
		Mid->SetVectorParameterValue(TEXT("Color"), Color);
		return Mid;
	}

	// A part in the body's component space (rest pose) placed under a bone (or the static body itself): the mesh's bounds are fitted
	// to Size (Uniform: by height only, for real models) and centred on Center.
	UStaticMeshComponent* PartOn(AS47Web* W, USceneComponent* Parent, FName Bone, const FTransform& BoneRest, const TCHAR* MeshPath,
		const FVector& Size, const FVector& Center, const FQuat& Rot, UMaterialInterface* Material, bool bUniform)
	{
		UStaticMesh* Mesh = Load<UStaticMesh>(MeshPath);
		if (!W || !Parent || !Mesh) return nullptr;
		const FBox Box = Mesh->GetBoundingBox();
		const FVector Extent = Box.GetSize().ComponentMax(FVector(.01));
		const FVector Scale = bUniform ? FVector(Size.Z / Extent.Z) : Size / Extent;
		const FVector At = Center - Rot.RotateVector(Box.GetCenter() * Scale);
		auto* C = NewObject<UStaticMeshComponent>(W);
		W->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		if (Material) C->SetMaterial(0, Material);
		C->SetupAttachment(Parent, Bone);
		C->RegisterComponent();
		C->SetRelativeTransform(FTransform(Rot, At, Scale).GetRelativeTransform(BoneRest));
		return C;
	}

	// The worn parts of every dressed figure: removed with the body (the station's FFigure::Remove does not know them) and hidden with it.
	struct FWorn { TWeakObjectPtr<USceneComponent> Body; TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts; };
	TArray<FWorn>& Worn() { static TArray<FWorn> List; return List; }

	struct FStudio
	{
		int32 Account = INDEX_NONE;
		double DueAt = 0.;
		TWeakObjectPtr<USceneComponent> Root;
		TUniquePtr<FS47TripoCreature> Rig;
		TWeakObjectPtr<UStaticMeshComponent> Static;
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
		TWeakObjectPtr<USceneCaptureComponent2D> Camera;
		double Top = 0.;
		void Clear()
		{
			for (auto& Part : Parts) if (Part.IsValid()) Part->DestroyComponent();
			if (Camera.IsValid()) Camera->DestroyComponent();
			if (Rig && Rig->Mesh.IsValid()) Rig->Mesh->DestroyComponent();
			if (Static.IsValid()) Static->DestroyComponent();
			if (Root.IsValid()) Root->DestroyComponent();
			*this = FStudio();
		}
	};
	FStudio& Studio() { static FStudio One; return One; }
	TArray<int32>& PhotoQueue() { static TArray<int32> Queue; return Queue; }
	TMap<int32, TStrongObjectPtr<UTexture2D>>& Photos() { static TMap<int32, TStrongObjectPtr<UTexture2D>> Cache; return Cache; }
	TSet<int32>& Unavailable() { static TSet<int32> Refused; return Refused; }
	TStrongObjectPtr<UTextureRenderTarget2D>& Film() { static TStrongObjectPtr<UTextureRenderTarget2D> Target; return Target; }
	TWeakObjectPtr<AS47Web>& LastWeb() { static TWeakObjectPtr<AS47Web> Web; return Web; }
	constexpr int32 PhotoW = 192, PhotoH = 240;
	// The studio: a kilometre under the web actor, out of every view; the lens frames head and shoulders from the front.
	const FVector StudioDrop(0., 0., -100000.);
	constexpr double LensDistance = 150., LensFov = 17., CrownMargin = .08, StreamWait = .5;

#if !UE_BUILD_SHIPPING
	S47MidnightLocals40::FRouteStats& Stats() { static S47MidnightLocals40::FRouteStats Route; return Route; }
#endif

	// Every part the recipe asks for, on a body just built (rest pose). Returns the number of parts made.
	int32 PutOn(AS47Web* W, UPoseableMeshComponent* Rig, UStaticMeshComponent* Static, const FRecipe& Look, double& Stature,
		TArray<TWeakObjectPtr<UStaticMeshComponent>>& Out, double* OutTop = nullptr)
	{
		UMeshComponent* Body = Rig ? static_cast<UMeshComponent*>(Rig) : static_cast<UMeshComponent*>(Static);
		if (!W || !Body) return 0;
		if (Look.Tint != ETint::None)
			for (int32 Slot = 0; Slot < Body->GetNumMaterials(); ++Slot)
				if (UMaterialInstanceDynamic* D = Body->CreateDynamicMaterialInstance(Slot)) D->SetVectorParameterValue(TEXT("TextureTint"), TintColor(Look.Tint));
		Stature *= Height(Look.Build);
		if (Rig) Rig->SetRelativeScale3D(Rig->GetRelativeScale3D() * Width(Look.Build));
		else Static->SetWorldScale3D(Static->GetComponentScale() * Width(Look.Build));

		// The head: its bone at rest and the crown above it.
		FName HeadBone = NAME_None;
		FTransform HeadRest = FTransform::Identity;
		FVector Head;
		double Top;
		if (Rig)
		{
			const int32 HeadIndex = Rig->GetBoneIndex(TEXT("head"));
			const USkinnedAsset* Asset = Rig->GetSkinnedAsset();
			if (HeadIndex == INDEX_NONE || !Asset) return 0;
			HeadBone = TEXT("head");
			HeadRest = Rig->GetBoneTransform(HeadIndex, FTransform::Identity);
			Head = HeadRest.GetLocation();
			const FBoxSphereBounds Bounds = Asset->GetBounds();
			Top = Bounds.Origin.Z + Bounds.BoxExtent.Z;
		}
		else
		{
			const FBox Box = Static->GetStaticMesh() ? Static->GetStaticMesh()->GetBoundingBox() : FBox(ForceInit);
			if (!Box.IsValid) return 0;
			Top = Box.Max.Z;
			Head = FVector(Box.GetCenter().X, Box.GetCenter().Y, Top - 18.);
		}
		if (OutTop) *OutTop = Top;
		const int32 Before = Out.Num();
		auto Add = [&Out](UStaticMeshComponent* C) { if (C) Out.Add(C); };
		const FQuat Upright = FQuat::Identity;
		const FVector Crown(Head.X, Head.Y, Top);
		if (Look.Hat != EHat::None)
		{
			UMaterialInterface* Felt = Paint(W, Look.Hat == EHat::Hairnet ? FLinearColor(.05f, .035f, .025f)
				: ShadeColors[FMath::Min<int32>(Look.HatShade, UE_ARRAY_COUNT(ShadeColors) - 1)]);
			switch (Look.Hat)
			{
			case EHat::None: break;
			case EHat::Cap:
				Add(PartOn(W, Body, HeadBone, HeadRest, SphereMesh, FVector(19., 21., 11.), Crown - FVector(0., 0., CapSink), Upright, Felt, false));
				Add(PartOn(W, Body, HeadBone, HeadRest, CubeMesh, FVector(15., 9., 1.), Crown + Forward * 12. - FVector(0., 0., 6.),
					FQuat(FVector(1., 0., 0.), FMath::DegreesToRadians(-8.)), Felt, false));
				break;
			case EHat::Cowboy:
				Add(PartOn(W, Body, HeadBone, HeadRest, CylinderMesh, FVector(17., 19.5, 11.), Crown + FVector(0., 0., 1.), Upright, Felt, false));
				Add(PartOn(W, Body, HeadBone, HeadRest, CylinderMesh, FVector(40., 43., 1.2), Crown - FVector(0., 0., BrimSink), Upright, Felt, false));
				break;
			case EHat::Hairnet:
				Add(PartOn(W, Body, HeadBone, HeadRest, SphereMesh, FVector(20.5, 22.5, 10.), Crown - FVector(0., 0., 5.), Upright, Felt, false));
				break;
			}
		}
		if (Look.bGlasses && Rig)
		{
			UMaterialInterface* Frame = Paint(W, FLinearColor(.035f, .03f, .028f));
			const FVector Eyes(Head.X, Head.Y + FaceFront, Top - EyesBelowCrown);
			const FQuat Facing(FVector(1., 0., 0.), FMath::DegreesToRadians(90.)); // a disc's axis from up to forward
			for (const double Side : { -1., 1. })
			{
				Add(PartOn(W, Body, HeadBone, HeadRest, CylinderMesh, FVector(4.6, 4.6, .4), Eyes + FVector(Side * EyeHalfSpan, 0., 0.), Facing, Frame, false));
				Add(PartOn(W, Body, HeadBone, HeadRest, CubeMesh, FVector(.35, 9., .35), Eyes + FVector(Side * (EyeHalfSpan + 2.4), -4.5, .5), Upright, Frame, false));
			}
			Add(PartOn(W, Body, HeadBone, HeadRest, CubeMesh, FVector(1.8, .4, .4), Eyes + FVector(0., 0., .6), Upright, Frame, false));
		}
		if (Look.Hand != EHand::None && Rig)
		{
			const FName HandBone = Look.bLeftHand ? FName(TEXT("hand_l")) : FName(TEXT("hand_r"));
			const FName ArmBone = Look.bLeftHand ? FName(TEXT("lowerarm_l")) : FName(TEXT("lowerarm_r"));
			const int32 HandIndex = Rig->GetBoneIndex(HandBone), ArmIndex = Rig->GetBoneIndex(ArmBone);
			if (HandIndex != INDEX_NONE && ArmIndex != INDEX_NONE)
			{
				const FTransform HandRest = Rig->GetBoneTransform(HandIndex, FTransform::Identity);
				const FVector Along = (HandRest.GetLocation() - Rig->GetBoneTransform(ArmIndex, FTransform::Identity).GetLocation()).GetSafeNormal();
				// Held upright when the arm hangs: the item's up runs from the hand back toward the elbow, a little into the fingers.
				const FQuat Grasp = FRotationMatrix::MakeFromZ(-Along).ToQuat();
				const FVector Grip = HandRest.GetLocation() + Along * 5.;
				switch (Look.Hand)
				{
				case EHand::None: break;
				case EHand::Cup: Add(PartOn(W, Body, HandBone, HandRest, CupModel, FVector(10.), Grip, Grasp, nullptr, true)); break;
				case EHand::Bottle: Add(PartOn(W, Body, HandBone, HandRest, BottleModel, FVector(22.), Grip, Grasp, nullptr, true)); break;
				case EHand::Walkie: Add(PartOn(W, Body, HandBone, HandRest, WalkieModel, FVector(20.), Grip, Grasp, nullptr, true)); break;
				case EHand::Papers: Add(PartOn(W, Body, HandBone, HandRest, CubeMesh, FVector(21.5, .6, 28.), Grip, Grasp, Load<UMaterialInterface>(PaperMaterial), false)); break;
				}
			}
		}
		return Out.Num() - Before;
	}

	// ---------- the county photo ----------

	UTextureRenderTarget2D* FilmFor()
	{
		if (!Film().IsValid())
		{
			UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
			Target->RenderTargetFormat = RTF_RGBA16f;
			Target->ClearColor = FLinearColor::Black;
			Target->bAutoGenerateMips = false;
			Target->InitAutoFormat(PhotoW, PhotoH);
			Target->UpdateResourceImmediate(true);
			Film().Reset(Target);
		}
		return Film().Get();
	}

	bool OpenStudio(AS47Web* W, int32 Account)
	{
		FStudio& S = Studio();
		S.Clear();
		if (!W || !W->GetWorld() || !W->GetWorld()->Scene) return false;
		const FRecipe Look = Recipe(Account);
		auto* Root = NewObject<USceneComponent>(W);
		W->AddInstanceComponent(Root);
		Root->SetMobility(EComponentMobility::Movable);
		Root->SetupAttachment(W->GetRootComponent());
		Root->RegisterComponent();
		S.Root = Root;
		S.Account = Account;
		const FString Role = Roles[Look.Body % OldCount];
		const FString Skin = FString(BodyFolder) + TEXT("SK_Tripo_") + Role + TEXT(".SK_Tripo_") + Role;
		UPoseableMeshComponent* Mesh = nullptr;
		if (auto* Asset = Load<USkeletalMesh>(*Skin))
		{
			S.Rig = MakeUnique<FS47TripoCreature>();
			const FName Unique = MakeUniqueObjectName(W, UPoseableMeshComponent::StaticClass(), TEXT("CalicheLocalsPhotoBody"));
			if (S.Rig->Build(W, Root, Unique.ToString(), *Skin))
			{
				Mesh = S.Rig->Mesh.Get();
				Mesh->SetRelativeRotation(FRotator::ZeroRotator);
				if (!S.Rig->Clips) S.Rig->Clips = FS47ClipBank::For(Asset, *S.Rig, *(FString(BodyFolder) + TEXT("A_Tripo_") + Role + TEXT("_")));
			}
		}
		if (!Mesh)
		{
			if (auto* Baked = Load<UStaticMesh>(*(FString(TEXT("/Game/Licensed/TripoNPC/SM_Tripo_")) + Role + TEXT(".SM_Tripo_") + Role)))
			{
				auto* C = NewObject<UStaticMeshComponent>(W);
				W->AddInstanceComponent(C);
				C->SetMobility(EComponentMobility::Movable);
				C->SetupAttachment(Root);
				C->RegisterComponent();
				C->SetStaticMesh(Baked);
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				S.Static = C;
			}
		}
		if (!Mesh && !S.Static.IsValid()) { S.Clear(); return false; }
		double Stature = 1.;
		PutOn(W, Mesh, S.Static.Get(), Look, Stature, S.Parts, &S.Top);
		const FVector Floor = W->GetActorLocation() + StudioDrop;
		Root->SetWorldTransform(FTransform(FRotator::ZeroRotator, Floor, FVector(Stature)));
		if (Mesh)
		{
			Mesh->SetCastShadow(false);
			Mesh->bForceMipStreaming = true;
			Mesh->PrestreamTextures(StreamWait + 1., true);
			if (S.Rig && S.Rig->Clips)
			{
				FS47ClipPose Pose;
				Pose.Clock = 0.;
				Pose.Stand = ES47Clip::Idle;
				Pose.Move = ES47Clip::Idle;
				S.Rig->PlayClips(Pose);
			}
		}
		if (S.Static.IsValid()) { S.Static->SetCastShadow(false); S.Static->bForceMipStreaming = true; }
		for (auto& Part : S.Parts) if (Part.IsValid()) Part->bForceMipStreaming = true;

		auto* Lens = NewObject<USceneCaptureComponent2D>(W);
		W->AddInstanceComponent(Lens);
		Lens->TextureTarget = FilmFor();
		Lens->CaptureSource = ESceneCaptureSource::SCS_BaseColor;
		Lens->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
		Lens->bCaptureEveryFrame = false;
		Lens->bCaptureOnMovement = false;
		Lens->FOVAngle = LensFov;
		Lens->SetMobility(EComponentMobility::Movable);
		Lens->SetupAttachment(W->GetRootComponent());
		Lens->RegisterComponent();
		if (Mesh) Lens->ShowOnlyComponent(Mesh);
		if (S.Static.IsValid()) Lens->ShowOnlyComponent(S.Static.Get());
		for (auto& Part : S.Parts) if (Part.IsValid()) Lens->ShowOnlyComponent(Part.Get());
		// Head and shoulders: the crown CrownMargin from the top of the frame, the lens level with the eyes, looking back along -Y.
		const double FrameW = 2. * LensDistance * FMath::Tan(FMath::DegreesToRadians(LensFov * .5));
		const double FrameH = FrameW * PhotoH / PhotoW;
		const FVector Crown = Floor + FVector(0., 0., S.Top * Stature);
		const FVector Aim = Crown - FVector(0., 0., (.5 - CrownMargin) * FrameH);
		Lens->SetWorldLocationAndRotation(Aim + Forward * LensDistance, FRotator(0., -90., 0.));
		S.Camera = Lens;
		return true;
	}

	// The black-and-white county print from the base colour: a pale backdrop where nothing was drawn, the figure lifted in contrast,
	// a soft key from above, a fine print raster and grain, and a white border.
	UTexture2D* Develop(const TArray<FLinearColor>& Pixels, int32 Account, int32& FigurePixels)
	{
		FigurePixels = 0;
		if (Pixels.Num() != PhotoW * PhotoH) return nullptr;
		TArray<FColor> Print;
		Print.SetNumUninitialized(PhotoW * PhotoH);
		for (int32 Y = 0; Y < PhotoH; ++Y)
			for (int32 X = 0; X < PhotoW; ++X)
			{
				const FLinearColor& P = Pixels[Y * PhotoW + X];
				const double U = double(X) / (PhotoW - 1) - .5, V = double(Y) / (PhotoH - 1);
				const double Luma = .3 * P.R + .59 * P.G + .11 * P.B;
				double Tone;
				if (P.R + P.G + P.B <= 1e-4f)
					Tone = .80 - .10 * V - .22 * (U * U); // the backdrop, a little darker toward the bottom and the sides
				else
				{
					++FigurePixels;
					const double Gamma = FMath::Pow(FMath::Clamp(Luma, 0., 1.), 1. / 2.2);
					Tone = FMath::Clamp((Gamma - .5) * 1.3 + .5, 0., 1.) * (.86 + .18 * (1. - V));
				}
				const uint32 Hash = HashCombineFast(GetTypeHash(X * 7919 + Y), GetTypeHash(Account + 0x4C40));
				Tone += (double(Hash % 1000) / 1000. - .5) * .06;
				if (Y % 3 == 0) Tone *= .95;
				const bool bBorder = X < 5 || Y < 5 || X >= PhotoW - 5 || Y >= PhotoH - 5;
				const uint8 Grey = uint8(FMath::RoundToInt(255. * FMath::Clamp(bBorder ? .93 : Tone, 0., 1.)));
				Print[Y * PhotoW + X] = FColor(Grey, Grey, Grey, 255);
			}
		// A capture that drew nothing of the figure is no photo (no renderer, a body that did not load).
		if (FigurePixels < PhotoW * PhotoH / 30) return nullptr;
		UTexture2D* Photo = UTexture2D::CreateTransient(PhotoW, PhotoH, PF_B8G8R8A8);
		if (!Photo) return nullptr;
		Photo->SRGB = true;
		Photo->Filter = TF_Bilinear;
		void* Data = Photo->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
		FMemory::Memcpy(Data, Print.GetData(), Print.Num() * sizeof(FColor));
		Photo->GetPlatformData()->Mips[0].BulkData.Unlock();
		Photo->UpdateResource();
		return Photo;
	}

	UTexture2D* Shoot()
	{
		FStudio& S = Studio();
		const int32 Account = S.Account;
		UTexture2D* Photo = nullptr;
		int32 Figure = 0;
		if (USceneCaptureComponent2D* Lens = S.Camera.Get())
		{
			Lens->CaptureScene();
			TArray<FLinearColor> Pixels;
			if (FTextureRenderTargetResource* Resource = FilmFor()->GameThread_GetRenderTargetResource(); Resource && Resource->ReadLinearColorPixels(Pixels))
				Photo = Develop(Pixels, Account, Figure);
		}
		S.Clear();
		if (Photo)
		{
			Photos().Add(Account, TStrongObjectPtr<UTexture2D>(Photo));
#if !UE_BUILD_SHIPPING
			++Stats().Photos;
#endif
			UE_LOG(LogTemp, Display, TEXT("S47 Midnight: locals40 photo account=%d taken in the game (%d figure pixels)"), Account, Figure);
		}
		else if (Account != INDEX_NONE)
		{
			Unavailable().Add(Account);
#if !UE_BUILD_SHIPPING
			++Stats().PhotoFails;
#endif
			UE_LOG(LogTemp, Display, TEXT("S47 Midnight: locals40 photo account=%d could not be taken (%d figure pixels); the painted portrait stays"), Account, Figure);
		}
		return Photo;
	}

	AS47Web* FindWeb()
	{
		if (AS47Web* W = LastWeb().Get()) return W;
		if (!GEngine) return nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			UWorld* World = Context.World();
			if (!World || !World->IsGameWorld()) continue;
			TActorIterator<AS47Web> It(World);
			if (It) { LastWeb() = *It; return *It; }
		}
		return nullptr;
	}

	bool Tick(float)
	{
		// The worn parts follow their body: gone with it, hidden with it.
		for (int32 I = Worn().Num() - 1; I >= 0; --I)
		{
			FWorn& Entry = Worn()[I];
			USceneComponent* Body = Entry.Body.Get();
			if (!Body)
			{
				for (auto& Part : Entry.Parts) if (Part.IsValid()) Part->DestroyComponent();
				Worn().RemoveAtSwap(I);
				continue;
			}
			const bool bShown = Body->IsVisible();
			for (auto& Part : Entry.Parts) if (Part.IsValid() && Part->IsVisible() != bShown) Part->SetVisibility(bShown);
		}
		// One photo at a time: the studio stands StreamWait seconds so the textures stream in, then the shutter.
		FStudio& S = Studio();
		const double Now = FPlatformTime::Seconds();
		if (S.Account != INDEX_NONE)
		{
			if (!S.Camera.IsValid()) S.Clear();
			else if (Now >= S.DueAt) Shoot();
			return true;
		}
		if (!LastWeb().IsValid()) { PhotoQueue().Reset(); return true; }
		while (!PhotoQueue().IsEmpty())
		{
			const int32 Next = PhotoQueue()[0];
			PhotoQueue().RemoveAt(0);
			if (Photos().Contains(Next) || Unavailable().Contains(Next)) continue;
			if (OpenStudio(LastWeb().Get(), Next)) S.DueAt = Now + StreamWait;
			else Unavailable().Add(Next);
			break;
		}
		return true;
	}

	void EnsureTicker()
	{
		static bool bStarted = false;
		if (bStarted) return;
		bStarted = true;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick));
	}
}

void S47MidnightLocals40::Dress(AS47Web* W, USceneComponent* Root, UPoseableMeshComponent* Rig, UStaticMeshComponent* Static, int32 Code, double& Stature)
{
	if (!On() || !W || Code < 0) return;
	EnsureTicker();
	LastWeb() = W;
	const int32 Account = LookAccount(Code);
	// Card creation: this account's photo first in line, then everyone else's for the county index.
	PhotoQueue().Remove(Account);
	PhotoQueue().Insert(Account, 0);
	for (int32 Other = PhotosOn() ? 0 : OldCount; Other < Active(); ++Other) PhotoQueue().AddUnique(Other);
	const FRecipe Look = Shown(Code);
	int32 Made = 0;
	if (!Look.Plain() || Look.bLeftHand)
	{
		FWorn Entry;
		Entry.Body = Rig ? static_cast<USceneComponent*>(Rig) : static_cast<USceneComponent*>(Static);
		Made = PutOn(W, Rig, Static, Look, Stature, Entry.Parts);
		if (Entry.Body.IsValid() && !Entry.Parts.IsEmpty()) Worn().Add(MoveTemp(Entry));
	}
#if !UE_BUILD_SHIPPING
	Stats().Dressed.Add(Code);
	Stats().Parts += Made;
#endif
	UE_LOG(LogTemp, Display, TEXT("S47 Midnight: locals40 dressed account=%d look=%d body=%s wrong=%s parts=%d stature=%.3f"), Account, Code,
		Roles[Look.Body % OldCount], WrongName(LookWrong(Code)), Made, Stature);
	(void)Root;
}

UTexture2D* S47MidnightLocals40::CountyPhoto(int32 Account)
{
	if (!On() || Account < 0 || Account >= Count) return nullptr;
	if (Account < OldCount && !PhotosOn()) return nullptr;
	if (const TStrongObjectPtr<UTexture2D>* Taken = Photos().Find(Account)) return Taken->Get();
	if (Unavailable().Contains(Account)) return nullptr;
	// Asked for before its turn (a file opened from the index): taken now, without waiting for the textures to stream.
	EnsureTicker();
	if (Studio().Account != INDEX_NONE) Studio().Clear();
	AS47Web* W = FindWeb();
	if (!W) return nullptr; // no game world yet (the title): asked again later
	if (!OpenStudio(W, Account)) { Unavailable().Add(Account); return nullptr; }
	return Shoot();
}

bool S47MidnightLocals40::HasTakenPhoto(int32 Account) { return Photos().Contains(Account); }

#if !UE_BUILD_SHIPPING
S47MidnightLocals40::FRouteStats& S47MidnightLocals40::RouteStats() { return Stats(); }
#endif

// ---------- self-test (pure) ----------

void S47MidnightLocals40::SelfTest(TFunctionRef<void(bool, const FString&)> Check)
{
	const FTestHold Forty(1);
	// Forty unique names and account numbers, nothing banned or reading 47 in any new record or filed line.
	{
		TSet<FString> Names, Numbers, Tags;
		bool bClean = true;
		for (int32 Account = OldCount; Account < Count; ++Account)
		{
			const FPerson& P = *Person(Account);
			Names.Add(P.Name); Numbers.Add(P.Account); Tags.Add(P.Tag);
			for (const TCHAR* Line : { P.Name, P.Birth, P.Account, P.Tag, P.Dispatch, P.Docket, P.Arrival, P.FaceReply, P.ClothesReply, FiledClothes(Account), FiledFace(Account) })
				bClean &= Clean(Line);
			bClean &= FDateTime::Validate(P.TermYear, P.TermMonth, P.TermDay, 0, 0, 0, 0) && P.TermYear >= 1986;
		}
		// The eight's names (the counter's table) are distinct from these: checked by the counter's own self-test with them in hand.
		bClean &= Clean(RememberLine());
		for (int32 Code = 0; Code < Count * (WrongKinds + 1); ++Code) bClean &= Clean(ClothesText(Code, nullptr)) && Clean(FaceText(Code, nullptr));
		Check(Names.Num() == Count - OldCount && Numbers.Num() == Count - OldCount && Tags.Num() == Count - OldCount && bClean,
			TEXT("Caliche locals40: thirty-two new names, account numbers and key tags, all unique; no banned word and no 47 in any record or filed line"));
	}
	// Combinations: every recipe differs; no two share body, headwear and hand; five to a body; parts the models have.
	{
		TSet<uint32> Whole, BodyHatHand;
		TArray<int32> PerBody;
		PerBody.Init(0, OldCount);
		bool bParts = true;
		for (int32 Account = 0; Account < Count; ++Account)
		{
			const FRecipe Look = Recipe(Account);
			Whole.Add(uint32(Look.Body) | uint32(Look.Build) << 4 | uint32(Look.Tint) << 8 | uint32(Look.Hat) << 12 | uint32(Look.HatShade) << 16
				| uint32(Look.bGlasses) << 20 | uint32(Look.Hand) << 24);
			BodyHatHand.Add(uint32(Look.Body) | uint32(Look.Hat) << 4 | uint32(Look.Hand) << 8);
			bParts &= Look.Body < OldCount && Look.HatShade < UE_ARRAY_COUNT(ShadeNames) && !Look.bLeftHand && (Account < OldCount) == Look.Plain();
			if (Look.Body < OldCount) ++PerBody[Look.Body];
		}
		for (int32 N : PerBody) bParts &= N == Count / OldCount;
		Check(Whole.Num() == Count && BodyHatHand.Num() == Count && bParts,
			TEXT("Caliche locals40: forty recipes, no two alike and no two sharing body, headwear and hand; five to a body; the eight wear their own body plain"));
	}
	// A copy's look: exactly one part differs from the file, the filed line is not inside what the clerk sees, coarse to night 3, fine after.
	{
		bool bOne = true, bRamp = true;
		for (int32 Account = 0; Account < Count; ++Account)
			for (int32 Night = 1; Night <= 15; ++Night)
				for (uint32 Roll = 0; Roll < 6; ++Roll)
				{
					const FRecipe FiledLook = Recipe(Account);
					const EWrong Wrong = WrongFor(FiledLook, Night, Roll);
					const int32 Code = LookCode(Account, Wrong);
					const FRecipe Seen = Shown(Code);
					const int32 Diff = int32(Seen.Hat != FiledLook.Hat || Seen.HatShade != FiledLook.HatShade) + int32(Seen.bGlasses != FiledLook.bGlasses)
						+ int32(Seen.Tint != FiledLook.Tint) + int32(Seen.bLeftHand != FiledLook.bLeftHand) + int32(Seen.Build != FiledLook.Build) + int32(Seen.Body != FiledLook.Body)
						+ int32(Seen.Hand != FiledLook.Hand);
					bOne &= Diff == 1 && LookAccount(Code) == Account && LookWrong(Code) == Wrong && Body(Code) == FiledLook.Body;
					bOne &= Wrong == EWrong::Glasses
						? FaceText(Code, nullptr) != FaceText(Account, nullptr) && !FaceText(Code, nullptr).Contains(FaceText(Account, nullptr)) && ClothesText(Code, nullptr) == ClothesText(Account, nullptr)
						: !ClothesText(Code, nullptr).Contains(ClothesText(Account, nullptr)) && FaceText(Code, nullptr) == FaceText(Account, nullptr);
					const bool bCoarse = Wrong == EWrong::Hat || Wrong == EWrong::Glasses;
					bRamp &= bCoarse == (Night <= 3) && (Wrong != EWrong::HandSide || FiledLook.Hand != EHand::None);
				}
		bool bBodies = true;
		for (int32 Code = 0; Code < OldCount; ++Code) bBodies &= Body(Code) == Code && LookCode(Code, EWrong::None) == Code;
		Check(bOne && bRamp && bBodies,
			TEXT("Caliche locals40: every copy look has exactly one wrong part, seen in its own line (clothes or face); hat or glasses to night 3, tint, hand or build after; 0-7 are their own bodies"));
	}
	// The switch: off, eight accounts and no photo taken in the game; the memory reads and writes only when someone remembers.
	{
		bool bOff;
		{
			const FTestHold Eight(0);
			bOff = Active() == OldCount && !CountyPhoto(OldCount) && !CountyPhoto(0);
		}
		const TArray<FString> Before = Remembered();
		Remembered().Reset();
		auto Card = S47J::New();
		WriteCard(Card);
		const bool bEmpty = !Card->HasField(TEXT("turnedAwayLocals"));
		SignNight({ TEXT("C-125"), TEXT("C-125") });
		WriteCard(Card);
		const bool bWritten = S47J::Strs(Card, TEXT("turnedAwayLocals")) == TArray<FString>{ TEXT("C-125") };
		Remembered() = Before;
		Check(bOff && Active() == Count && bEmpty && bWritten,
			TEXT("Caliche locals40: switch 0 keeps the eight and the painted portraits; the turned-away memory is written only when someone remembers, once per account"));
	}
}
