#include "S47RadioTips.h"
#include "S47FieldOutcome.h"
#include "S47Ordinary.h"
#include "S47TextCritic.h"
#include "S47RadioShows.h"
#include "S47Ledger.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Places.h"
#include "S47EventPlaces.h"
#include "S47TownUse.h"
#include "S47Townsfolk.h"
#include "S47Visitors.h"
#include "S47CB.h"
#include "S47Dossier.h"
#include "S47FieldRadio.h"
#include "S47Radio.h"
#include "S47RadioVoice.h"
#include "S47NightLine.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47World.h"
#include "Misc/Crc.h"
#include "HAL/IConsoleManager.h"
#include "S47Audio.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Rhythm.h"
#include "S47PointOut.h"

// Written for April 1986: drivers, ranch hands and night callers in Socorro County. Nobody real. Short, dry, and most of it about
// nothing. A place id means it points somewhere; Needs is a finding the player must already hold, for the ones that talk about
// the player; Trust is how well the county has to know the station before anybody says it.
const TArray<FS47RadioTips::FLine>& FS47RadioTips::CbLines()
{
 static const TArray<FLine> L={
  // The county on nineteen, spring 1986: the road, the weather, the cattle. None of it means anything.
  {TEXT("cb37"),TEXT("Northbound, you got a county mounty with radar at the turnoff. Keep it on the double nickel."),nullptr,nullptr,0},
  {TEXT("cb38"),TEXT("Brand inspector's set up at the Y checking trailers. Have your papers, or have a real good story."),nullptr,nullptr,0},
  {TEXT("cb39"),TEXT("Rattlers are out on the blacktop after dark, soaking up the heat. Counted three on the county road. Watch where you step."),nullptr,nullptr,0},
  {TEXT("cb40"),TEXT("Rain's hanging out of that cloud over the Magdalenas like a curtain. Not a drop of it getting down here."),nullptr,nullptr,0},
  {TEXT("cb41"),TEXT("Ladies are selling tamales out of a cooler by the church after Mass Sunday. Four dollars a dozen, red or green. Get there early."),nullptr,nullptr,0},
  {TEXT("cb42"),TEXT("Following a cattle truck into Socorro and the wind's coming off it. If I go quiet, that's why."),nullptr,nullptr,0},
  {TEXT("cb43"),TEXT("Anybody headed back from Socorro? My daughter needs a corsage for the prom Saturday, and that's the closest florist there is."),nullptr,nullptr,0},
  {TEXT("cb01"),TEXT("Break one-nine. Anybody northbound, there's a county car sitting at the grain elevator with his lights off."),nullptr,nullptr,0},
  {TEXT("cb02"),TEXT("You got the Tumbleweed here, hauling hay to Magdalena. Coffee's gone and I'm talking to myself."),nullptr,nullptr,0},
  {TEXT("cb03"),TEXT("Eastbound on sixty, you've got a mattress in the left lane about mile ninety. Queen size."),nullptr,nullptr,0},
  {TEXT("cb04"),TEXT("Anybody got a radio check? ... Well, I hear you fine. Who is this?"),nullptr,nullptr,0},
  {TEXT("cb05"),TEXT("Diner in Caliche quit serving pie at ten. I'm just telling you so you don't get your hopes up."),nullptr,nullptr,0},
  {TEXT("cb06"),TEXT("Gas is ninety-one a gallon at the Y and it's a dollar two at the place by the church. Same gas."),nullptr,nullptr,0},
  {TEXT("cb07"),TEXT("Wind's quit up on the flats. You can hear your own tires."),nullptr,nullptr,0},
  {TEXT("cb08"),TEXT("Lost my mud flap around the Rio Salado bridge. If you see it, it's got a lady on it. Keep it."),nullptr,nullptr,0},
  {TEXT("cb09"),TEXT("Ten-four, it's a cabover, not a long-nose, and I'll thank you to remember that."),nullptr,nullptr,0},
  {TEXT("cb10"),TEXT("Elk on the road past Datil. Big one. Not moving for anybody."),nullptr,nullptr,0},
  {TEXT("cb11"),TEXT("My wife says it's going to be a wet spring. My wife has not been right about the weather in her life."),nullptr,nullptr,0},
  {TEXT("cb12"),TEXT("Anybody know a tire man open this side of Socorro? Anybody? ... That's what I figured."),nullptr,nullptr,0},
  {TEXT("cb13"),TEXT("Seen that comet yet? I got out and looked. Looks like a thumbprint on a window."),nullptr,nullptr,0},
  {TEXT("cb14"),TEXT("Cold front's supposed to come through Friday. They said that last Friday."),nullptr,nullptr,0},
  {TEXT("cb15"),TEXT("Whoever's stepping on channel nineteen with that heater, knock it off. Nobody wants to hear your carrier."),nullptr,nullptr,0},
  {TEXT("cb16"),TEXT("Radio's picking up a station out of Juarez clear as a bell tonight. Must be the air."),nullptr,nullptr,0},
  {TEXT("cb17"),TEXT("Next time you pass that yellow house at the junction, wave. She's up all night and she waves back."),nullptr,nullptr,0},
  {TEXT("cb18"),TEXT("I'm parked, I'm eating a sandwich. That's the report."),nullptr,nullptr,0},
  {TEXT("cb52"),TEXT("Did the whole channel just drop out for everybody, or just me? Not static. Nothing."),nullptr,nullptr,0},
  {TEXT("cb53"),TEXT("Somebody's painting arrows on the blacktop south of the turnoff. White, every half mile or so, all of them pointing back the way I came."),nullptr,nullptr,0},
  {TEXT("cb54"),TEXT("Coyotes are quiet tonight. Most nights they carry on till sunup."),nullptr,nullptr,0},
  {TEXT("cb55"),TEXT("What time's everybody got? My watch says one thing and the dash clock says another."),nullptr,nullptr,0},
  {TEXT("cb56"),TEXT("There's a bear taking pictures southbound past Lemitar. Back it down, drivers."),nullptr,nullptr,0},
  {TEXT("cb19"),TEXT("Somebody's wired the tail on the Baca windmill so she won't turn. Why would a man do that?"),TEXT("windmill"),nullptr,0},
  {TEXT("cb20"),TEXT("Went by the old mine road. Somebody took the boards off. Stacked them real nice."),TEXT("mine"),nullptr,0},
  {TEXT("cb21"),TEXT("There's a dead cow up against the fence south of the turnoff and nothing's been at her. Been three days I've been looking at that cow."),TEXT("cow"),nullptr,0},
  {TEXT("cb22"),TEXT("Fella at the feed store says there's a stake with a flag on it off the survey track, brand new. Nobody's surveying anything."),TEXT("stake"),nullptr,0},
  {TEXT("cb23"),TEXT("Saw a big rag of orange cloth out east of the road, near that stock trail. Weather balloon or a real ugly parachute."),TEXT("balloon"),nullptr,0},
  {TEXT("cb24"),TEXT("Cattle won't go near that salt trough down the Tres Lagunas side. I'd move it, but it isn't mine."),TEXT("trough"),nullptr,0},
  {TEXT("cb25"),TEXT("You been up to that tank on the old grade? Full of water and not a track around it."),TEXT("tank"),nullptr,0},
  {TEXT("cb26"),TEXT("Somebody's been up at the line shack. There was a light in it Tuesday. Hasn't been a line rider up there in fifteen years."),TEXT("shack"),nullptr,0},
  {TEXT("cb27"),TEXT("That rock pile up on the rise has gotten taller. I go by it every week. Two rocks higher, maybe three."),TEXT("cairn"),nullptr,0},
  {TEXT("cb28"),TEXT("That white truck from the observatory was out at the windmill. I'm not saying anything. It's a free country."),nullptr,TEXT("place_windmill"),0},
  {TEXT("cb29"),TEXT("You the new one from SARO? Somebody saw you up at the old mine. Bring a coat, is all I'll say."),nullptr,TEXT("place_mine"),0},
  {TEXT("cb30"),TEXT("Heard somebody from the antennas went looking at that cow. Well? ... No, I guess you wouldn't say."),nullptr,TEXT("place_cow"),0},
  {TEXT("cb31"),TEXT("Saw somebody on foot out past the fence the other night, no truck anywhere near. That you? You all right?"),nullptr,TEXT("lost_ground"),0},
  {TEXT("cb32"),TEXT("Deputy says you people at SARO write a good letter. He's been driving out your way. Thought you'd want to know."),nullptr,nullptr,1},
  // Talk the day after: what somebody else saw, or says they saw. As often wrong as right.
  {TEXT("cb44"),TEXT("Used to be three, four rigs sleeping at the pull-off north of the dishes. Lately everybody pushes on through."),nullptr,nullptr,0},
  {TEXT("cb45"),TEXT("Anybody pick up a lady walking south of the cattle guard last night? I didn't stop. I'd like somebody to tell me they stopped."),nullptr,nullptr,0},
  {TEXT("cb46"),TEXT("Something lit up the wash under the west mesa about three and then quit. Flare off the range, I guess. Long way north for a flare."),nullptr,nullptr,0},
  {TEXT("cb47"),TEXT("My nephew swears the sky over the playa went white for a second last night. My nephew also drives with one headlight."),nullptr,nullptr,0},
  {TEXT("cb48"),TEXT("Fella at the Mesa's looking for his brother-in-law, a schoolteacher. Took his camper out on the flats a week ago. Cream, brown stripe."),nullptr,nullptr,0},
  // Said to the player only for what the player has done: a place found (Needs), or a station the county knows (Trust).
  {TEXT("cb49"),TEXT("Heard one of you from the dishes was down at that salt trough. Cattle still won't go near it. How close did you get?"),nullptr,TEXT("place_trough"),0},
  {TEXT("cb50"),TEXT("Hear you've been up to that rock pile on the rise. Don't take any rocks off it. I mean that."),nullptr,TEXT("place_cairn"),0},
  {TEXT("cb51"),TEXT("You're the dish people that keep a log? Then put this in it: lights over the Hondo road Sunday, about two, low and slow."),nullptr,nullptr,1},
  {TEXT("cb63"),TEXT("Anybody on the west road hear that rattle? Check your tailgate before you tell Earl it's coming from the sky."),nullptr,nullptr,0},
  {TEXT("cb64"),TEXT("Radio check by the church. I get you twice down here, once good and once way down in the noise."),nullptr,nullptr,0},
  {TEXT("cb65"),TEXT("You know those white posts by the old mine? On the way in they look like lights. On the way out they look like posts."),nullptr,nullptr,0},
  {TEXT("cb66"),TEXT("Caliche bound, can you tell the cook I owe him for the cup? I put it down on the bumper. It's a long story."),nullptr,nullptr,0},
  {TEXT("cb67"),TEXT("When you pass the trailer park, cut those high beams. Everybody out there knows how bright they are."),nullptr,nullptr,0},
  // SISTERS-20261124: the Mesa's two waitresses, remarked on once
  {TEXT("cb69"),TEXT("Which one of the Mesa girls poured for you last night? I can't tell them apart myself, and I asked."),nullptr,nullptr,0},
  {TEXT("cb68"),TEXT("Anybody gets the same station twice down in the wash, try it again up on the grade. I want to know if it's this set or the hill."),nullptr,nullptr,0},
  // Once you have opened the locker next to yours, the air has more to say about who had it (FS47Predecessor).
  {TEXT("cb35"),TEXT("Anybody with a scanner picking up an open carrier on the service band out off the old grade? Been sitting there for weeks. Nobody ever comes on it."),nullptr,TEXT("reyes_locker"),0},
  {TEXT("cb36"),TEXT("That white district wagon's still out on the flat, county tag on the mirror. I slowed down. I didn't get out."),nullptr,TEXT("reyes_locker"),0},
  // What the town has seen the player buy (S47TownUse): somebody always notices.
  {TEXT("cb57"),TEXT("Somebody's setting out salt blocks on open range, nowhere near a tank. Cattle are walking off the lease after them."),nullptr,TEXT("shop:lure"),0},
  {TEXT("cb59"),TEXT("Old Baca's dog is out on the county road all by itself. Anybody been up to his place lately?"),nullptr,TEXT("visit:baca_gone"),0},
  {TEXT("cb60"),TEXT("That painted van with the Sky Watch people is out on the flats with the side door open. Nobody in it. Nobody."),nullptr,TEXT("visit:van_empty"),0},
  {TEXT("cb61"),TEXT("Two black sedans at first light, government plates, parked off the road like they owned it. Didn't wave."),nullptr,TEXT("visit:military"),0},
  {TEXT("cb62"),TEXT("Helicopter came over real low at sunup, no markings I could see. Cattle went every which way."),nullptr,TEXT("visit:military_seen"),0},
  {TEXT("cb58"),TEXT("White pickup from the dishes has a little rubber spaceman on the dash. Waved at me. The spaceman, I mean."),nullptr,TEXT("shop:spaceman"),0},
  {TEXT("cb33"),TEXT("You got a friend at the sheriff's now? Ask him who else has been asking about that survey track."),TEXT("stake"),nullptr,1},
  {TEXT("cb34"),TEXT("Between you and me, that tank's not on the county's plat. Nobody knows who put it there. Ask anybody over sixty."),TEXT("tank"),nullptr,2},
 };
 return L;
}
// CB-ONLY-REAL-20261116: what anybody hears on 9 and 19 while driving the county, round and round. Scraps first (a few words caught
// and the rest lost: CB-CAPTION-20261116, never merged), then whole overs: truckers, ranchers, the diner, the station, the sheriff,
// the cattle, the weather. A few at the end are uneasy and explain nothing.
const TArray<const TCHAR*>& FS47RadioTips::CbTalk()
{
 static const TArray<const TCHAR*> L={
  TEXT("…breaker one-nine… westbound… copy?…"),TEXT("…smokey at the fifty mile… southbound…"),
  TEXT("…ten-four, good buddy…"),TEXT("…you got your ears on…"),TEXT("…come back… come back…"),
  TEXT("…rolling easy… past the truck stop…"),TEXT("…a bear sittin' under the overpass…"),
  TEXT("…that's a big ten-four…"),TEXT("…anybody got the weather on Lordsburg…"),TEXT("…shiny side up, driver…"),
  TEXT("…coffee at the next exit… copy?…"),TEXT("…wind's kickin' up out past Vaughn…"),
  TEXT("…radio check… one, two…"),TEXT("…dust on the road… slow it down…"),TEXT("…headed for the house… over…"),
  TEXT("…you're breakin' up… say again…"),TEXT("…rest area's closed… try the next one…"),
  TEXT("…breaker one-nine… anybody…?"),TEXT("…got my ears on… go ahead…"),TEXT("…pedal down… see you on the flip…"),
  TEXT("…ten-twenty on that rig…?"),TEXT("…good buddy… come back…"),TEXT("…four wheels on the road… easy…"),
  TEXT("…lights over the mesa again…"),TEXT("…nobody on the road but us… copy?…"),TEXT("…something on the hill… gone…"),
  // whole overs
  TEXT("Breaker nineteen, this is Hay Bale headed for the house. Somebody tell the diner in Caliche to leave the light on."),
  TEXT("Channel nine, the Baca cows are out on the county road again. Somebody call the brand man before somebody hits one."),
  TEXT("Westbound, you got a pickup with a horse trailer doing about thirty on the grade. Just so you know."),
  TEXT("Mercy, that wind. Had a tumbleweed the size of a bathtub come right across my hood."),
  TEXT("Diner's got the green chile stew on tonight. That's the only news worth giving."),
  TEXT("Station at the Caliche turnoff's gone dark. Pumps are locked. Don't count on it after nine."),
  TEXT("Sheriff's unit just went by northbound, no lights, no hurry. Going home for supper, I expect."),
  TEXT("I'm down at the stock tank fixing a float. If the wife comes on asking, I'm fixing a float."),
  TEXT("Anybody headed to Socorro, pick me up a box of fence staples at the feed store? I'll square it Sunday."),
  TEXT("Radio check, radio check. ... Thank you, whoever that was."),
  TEXT("Dust coming off the plains of San Agustin. Headlights on, drivers, and back it down."),
  TEXT("Got my ears on, eastbound, hauling pipe for Carrizozo. Quiet night. Real quiet."),
  TEXT("Somebody left the gate open at the cattle guard on the old grade. Cows are halfway to town."),
  TEXT("Cook at the diner says the coffee's fresh. Cook's been saying that since Tuesday."),
  TEXT("Bear in the air? ... No, that's the crop duster going home. Never mind."),
  TEXT("Frost on the windshield this morning and eighty by noon. April in this county."),
  TEXT("Calf's down in the arroyo behind my place. Anybody with a rope and a strong back, come by the Ortega gate."),
  TEXT("Who's got the rocking chair tonight? I'm stuck in the middle and I'm falling asleep."),
  TEXT("Anybody get the weather out of Albuquerque? This set only pulls in the preacher."),
  TEXT("Pulling in at the station for gas and a pack of crackers. Keep the channel warm for me."),
  TEXT("Deputy's eating pie at the diner. I didn't say anything. I'm just saying where he is."),
  TEXT("Rained on the windshield for about a minute out by the junction. That's our rain for the year."),
  TEXT("Spring branding at the Lujan place Saturday. Bring your own gloves. Bring your own lunch."),
  TEXT("Mule deer standing in the eastbound lane past the mile marker. Just standing there, looking at me."),
  TEXT("Smokey's running radar out of the gravel pit by the Y. Back it down, back it down."),
  TEXT("Waitress at the diner says there's one slice of cherry left and it's got my name on it. Don't nobody touch it."),
  TEXT("County's grading the shoulder west of the turnoff. Loose gravel. Mind your windshield."),
  TEXT("Ten-four, good buddy, I'll catch you on the flip side. Hay Bale's gone."),
  TEXT("This is Lonesome Dove on nine, anybody out there between here and Datil? ... Guess not."),
  TEXT("Sheriff's got his cruiser parked at the church with a dummy in it. Fooled me twice. Not tonight."),
  TEXT("Feed store's got salt blocks on sale through Friday. That's it. That's the whole call."),
  // RADIO-CONTENT-20261118 (Tom: «er innholdet på radio litt tynt»): more of nineteen at night. Truckers, ranch hands, a lost
  // tourist, the weather and the bears, and the slang only now and then.
  TEXT("…northbound… got a bear in the median… back it down…"),TEXT("…that's a copy… ten-four…"),TEXT("…say again your twenty…"),
  TEXT("…westbound out of Socorro… hammer down…"),TEXT("…anybody… the grade… icy…"),TEXT("…clean shot to the state line… copy?…"),
  TEXT("…wall to wall and treetop tall…"),TEXT("…breaker… you on here, Hay Bale?…"),TEXT("…keep the shiny side up…"),
  TEXT("Breaker one-nine, can anybody tell me how to get back to the interstate? I've been on this road an hour and I haven't seen a sign."),
  TEXT("This is the fellow with the camper from Ohio again. I found a sign. It's got bullet holes in it. Which way is Albuquerque?"),
  TEXT("Ohio camper, stay on sixty east to the river and turn north. Can't miss it. Well, you can, but don't."),
  TEXT("Hay Bale's back on, eastbound. Smokey's parked at the rest area with his dome light on, reading the paper."),
  TEXT("Anybody got the weather east of the mountains? I've got a load of eggs and I'd like them to stay eggs."),
  TEXT("Anybody know if the scale house at the state line is open tonight? I'd like to plan my coffee around it."),
  TEXT("Who's got a copy on the cattle guard at the Y? Somebody said they took the rails out for welding."),
  TEXT("This is Two Socks, hauling cattle to Belen. Thirty head and every one of them has an opinion."),
  TEXT("Southbound, the county's got a flagman at the arroyo. Night work. Wave at him, he's been out there since six."),
  TEXT("Who's got the wet coffee pot? I'm about to run off the road and I've got four hours yet."),
  TEXT("Little Bit here, on the ranch base. Supper's cold, boys. Come on home or I'm feeding it to the dog."),
  TEXT("Ten-four, Little Bit. Coming in from the north pasture. Leave the gate open."),
  TEXT("Anybody want a free dog? Showed up at the pens tonight and won't leave. Brown, one ear up."),
  TEXT("Sheriff's car went by southbound with the lights going, no siren. That's two tonight. Something's going on in Socorro."),
  TEXT("No, it was a deer. Never mind. Big deer. Never mind."),
  TEXT("Rattlesnake on the blacktop at the cattle guard. Long one. He's not moving and I'm not getting out."),
  TEXT("Eastbound, there's a flatbed lost a load of pipe at the bottom of the grade. Take it slow and stay left."),
  TEXT("Who's that whistling on the channel? ... Well, quit it. You're flat."),
  TEXT("Pecos Pete, you got a copy on me? I'm at the turnout with a hot engine and a cold lunch."),
  TEXT("Bear in the air over the interstate, drivers. Helicopter with a spotlight. Keep it legal."),
  TEXT("Somebody's tumbleweed fence finally gave up by the Lemitar exit. They're all over the road. Go slow."),
  TEXT("I'm sitting at the Caliche Service waiting on a fan belt. The man says an hour. He said that an hour ago."),
  TEXT("Anybody on here headed to the sale barn Saturday? I need a ride for one old cow and one old man."),
  TEXT("Just passed a fella on a bicycle at the Y with a flashlight taped to the handlebars. Give him room."),
  TEXT("This is Lonesome Dove again, still between here and Datil. Still nobody. Good night, nobody."),
  TEXT("Night crew on the grade, we're shutting down at two. Anybody coming through after that, it's one lane and no lights."),
  TEXT("Hey, tourist, the one with the luggage on the roof. You've got a suitcase strap flapping. Pull over before it goes."),
  TEXT("Coyotes chasing alongside my truck for half a mile out past the Y. Running like they had somewhere to be."),
  TEXT("Channel's quiet tonight. Everybody must be home. Or asleep at the wheel. Talk to me, somebody."),
  TEXT("Mesa Diner's got the light on and three rigs in the lot. That's as close to a party as this county gets."),
  // uneasy, and nobody says what it was
  TEXT("I keep hearing my own voice come back on this channel about a second late. Anybody else get that? ... There it is again."),
  TEXT("Passed the same mile marker twice. I'm sure of it. Same bent post. I'm on a straight road."),
  TEXT("Somebody keyed up just now and breathed. Just breathed. If that's you, Hay Bale, it isn't funny."),
  TEXT("Every light on the dash just went dim and came back. Engine never missed. Anybody else out by the flats?"),
  // uneasy, and nobody says what it was
  TEXT("Anybody else see that light sitting low over the mesa? Not a plane. It isn't doing anything. It's just sitting there."),
  TEXT("My dog's been growling at the dark for an hour. Nothing out there. I looked twice."),
  TEXT("There's a hum on this channel tonight, under everything. You hear it? ... Must be my set."),
  TEXT("Passed a car on the shoulder by the cattle guard, door open, dome light on. Nobody around. I kept going."),
  TEXT("Something knocked on the side of my trailer at the pull-off. Three times, slow. I'm not going back there."),
  TEXT("Cows are bawling all night out past the wash. Something's got them stirred up and it isn't me."),
 };
 return L;
}
// RADIO-CONTENT-20261118: the walkie's other two channels in words, for S47FieldRadio to say when nothing else is on them (not
// wired here: the channel logic is S47FieldRadio's). Channel 2, the district's service band: the co-op, the county road crew, the
// sheriff's dispatch in plain words, the water district. Channel 3, nobody's: almost voices, rare, and nothing that says what.
const TArray<const TCHAR*>& FS47RadioTips::ServiceBandTalk()
{
 static const TArray<const TCHAR*> L={
  TEXT("Co-op two to the yard. Line's back up on the Alderete feeder. Going on to the next one."),
  TEXT("Yard to co-op two, copy. Watch the poles past the arroyo, the crossarm's split on one of them."),
  TEXT("County road crew, unit four. We're pulling the cones off the grade. Clear by midnight."),
  TEXT("Dispatch to unit six. Cattle out on sixty west of the Y, a passing driver called it in. See if you can find the owner."),
  TEXT("Unit six, copy. On my way. If it's the Baca cows again, I'm calling the brand man and going home."),
  TEXT("Dispatch, unit two. I'm out at the motor court on a noise complaint. It's a television. Clearing."),
  TEXT("Water district, this is the pump house. Tank's full, shutting down number two. Good night."),
  TEXT("Co-op three. Transformer's humming at the Lucero place. I'll come back for it in daylight."),
  TEXT("Road crew to yard, the grader's got a flat. We'll leave it on the shoulder with flares."),
  TEXT("Dispatch to all units. Welfare check on an older man out the county road, his daughter in Belen can't reach him. Whoever's closest."),
  TEXT("Unit four, I'll take it. Twenty minutes out."),
  TEXT("Unit four to dispatch. He's fine. Phone was off the hook. He sends his thanks and says to quit calling."),
  TEXT("Highway department night crew, clear of the Datil grade. Loose gravel for a mile. Signs are up."),
  TEXT("Co-op yard, all trucks. Wind's coming up after two. Nobody climbs a pole after that."),
  TEXT("Dispatch, unit six. Found the cows. Found the owner too. He was asleep in his truck by the gate."),
  TEXT("Pump house to district. Pressure's dropping on the south line again. Somebody's watering at midnight."),
  TEXT("Dispatch to unit two, a driver reports a deer struck at mile marker ninety. Not a hazard yet. Have a look when you can."),
  TEXT("Survey crew, last call. We're leaving the stakes in. Don't let anybody pull them."),
  TEXT("Co-op two, radio check. ... Thank you. Battery's going on this set."),
  TEXT("Unit six, I'm on a coffee break at the Mesa. Ten minutes. Call if anything happens, and nothing will."),
  TEXT("Dispatch, unit two. Streetlights are out on the north end of Caliche. Somebody tell the co-op in the morning."),
  TEXT("District to the yard. The new pump's in. Old one's on the trailer if anybody wants it for parts."),
  TEXT("Road crew to unit four. There's a car on the shoulder at the low-water crossing, doors locked, hood's warm. Just letting you know."),
  TEXT("Unit four, copy. I'll swing by. Probably walked to the station for gas."),
 };
 return L;
}
const TArray<const TCHAR*>& FS47RadioTips::NobodysTalk()
{
 static const TArray<const TCHAR*> L={
  TEXT("…is anybody… on this…"),TEXT("…hello… hello…"),TEXT("…I can see the lights from here…"),TEXT("…don't… the window…"),
  TEXT("…come back… come back…"),TEXT("…it's cold… it's so…"),TEXT("…it's still out there…"),TEXT("…where did everybody go…"),
  TEXT("…counting… one… two…"),TEXT("…I'm on the road… the same road…"),TEXT("…please… if you can hear…"),TEXT("…it knows the way…"),
 };
 return L;
}
int32 FS47RadioTips::PickTalk(const TArray<int32>& Recent,int32 Num,uint32 Roll)
{
 if(Num<=0)return INDEX_NONE;
 TArray<int32> Free;
 for(int32 N=0;N<Num;++N)if(!Recent.Contains(N))Free.Add(N);
 if(Free.IsEmpty())return Recent.IsEmpty()?0:Recent[0]; // (a Recent as long as the list: the oldest)
 return Free[int32(Roll%uint32(Free.Num()))];
}
void FS47RadioTips::NoteTalk(TArray<int32>& Recent,int32 N,int32 Num)
{
 if(N<0||N>=Num)return;
 Recent.Remove(N);Recent.Add(N);
 const int32 Keep=TalkWindow(Num);
 if(Recent.Num()>Keep)Recent.RemoveAt(0,Recent.Num()-Keep);
}
FS47RadioTips::ECbTurn FS47RadioTips::ChooseTurn(bool bTelling,bool bOnce,float TellRoll,float TellOdds,float TalkRoll)
{
 // the hints keep the odds they always had over the plain lines (and every turn once those are spent): the talk never takes one
 if(bTelling&&(!bOnce||TellRoll<TellOdds))return ECbTurn::Hint;
 return bOnce&&TalkRoll<.5f?ECbTurn::Once:ECbTurn::Talk;
}
const TArray<FS47RadioTips::FCall>& FS47RadioTips::AmCalls()
{
 static const TArray<FCall> L={
  // Caliche on the phone: the stew, the boosters, the frost. Most calls are this.
  {TEXT("am23"),TEXT("woman"),TEXT("The Mesa's got the green chile stew back. Thursdays only, and she says don't come in asking on a Wednesday."),TEXT("I came in asking on a Wednesday."),nullptr,nullptr,0},
  {TEXT("am24"),TEXT("woman"),TEXT("The high school boosters are washing cars at the gas station Saturday, two dollars. It's for new lights on the football field."),TEXT("For two dollars they can have my truck. They'll be sorry."),nullptr,nullptr,0},
  {TEXT("am25"),TEXT("old"),TEXT("Don't anybody put their chile in yet. There was frost on my windshield this morning."),TEXT("After Mother's Day, my mother always said. Not a day before."),nullptr,nullptr,0},
  {TEXT("am26"),TEXT("man"),TEXT("Branding at the Sedillo place Saturday. They want two who can rope and one who can cook, and not the same fella for both."),TEXT("Then I'm cooking."),nullptr,nullptr,0},
  {TEXT("am27"),TEXT("woman"),TEXT("The souvenir place has postcards of the dishes now, a quarter apiece. I bought one and I can't think who to send it to."),TEXT("Send it to the dishes."),nullptr,nullptr,0},
  {TEXT("am28"),TEXT("man"),TEXT("Drove by the Plaza about one in the morning and the doors were flickering like there was a picture on. Nothing shows past ten."),TEXT("Then somebody fell asleep in the booth."),nullptr,nullptr,0},
  {TEXT("am29"),TEXT("woman"),TEXT("There's a light on in that old house across from the laundromat again. Nobody's lived there since the Montoyas went to Belen."),TEXT("Kids, I'd guess. It's usually kids."),nullptr,nullptr,0},
  {TEXT("am01"),TEXT("man"),TEXT("Earl, can you tell the fella with the blue pickup he left his lunch at the elevator."),TEXT("He heard you. Everybody heard you."),nullptr,nullptr,0},
  {TEXT("am02"),TEXT("woman"),TEXT("Earl, the church rummage sale is Saturday now, not Friday."),TEXT("Saturday. Bring your own bags."),nullptr,nullptr,0},
  {TEXT("am03"),TEXT("old"),TEXT("I've got a question about the comet. Is it coming back?"),TEXT("Seventy-six years, they tell me. I wouldn't wait up."),nullptr,nullptr,0},
  {TEXT("am04"),TEXT("man"),TEXT("My neighbor's rooster goes off at three in the morning. Is there an ordinance?"),TEXT("Not for roosters."),nullptr,nullptr,0},
  {TEXT("am05"),TEXT("woman"),TEXT("I just wanted to say the music's been nice tonight."),TEXT("Well. It's been the same record for a while."),nullptr,nullptr,0},
  {TEXT("am06"),TEXT("old"),TEXT("Used to be you could see the lights of Magdalena from my porch."),TEXT("Used to be there were lights in Magdalena."),nullptr,nullptr,0},
  {TEXT("am07"),TEXT("man"),TEXT("Anybody selling a good used stock trailer, I'm at the Y."),TEXT("Y's a big place, friend, but all right."),nullptr,nullptr,0},
  {TEXT("am08"),TEXT("woman"),TEXT("The lady at the bank says the sign's been stuck on thirty-eight since Sunday."),TEXT("I'd been wondering why it was so steady."),nullptr,nullptr,0},
  {TEXT("am09"),TEXT("man"),TEXT("Earl, my horses won't come in to the barn tonight. Stood out at the far fence till I quit calling them."),TEXT("Could be a coyote. Could be they just like the fence."),nullptr,nullptr,0},
  {TEXT("am10"),TEXT("old"),TEXT("We had rain in '41 you wouldn't believe. Washed the road right out."),TEXT("I believe you, Pete."),nullptr,nullptr,0},
  {TEXT("am11"),TEXT("woman"),TEXT("There's a cat at the post office. Orange. If it's yours, come get it."),TEXT("It's nobody's, Ruth. It's been there since the flood."),nullptr,nullptr,0},
  {TEXT("am12"),TEXT("man"),TEXT("There's a gate standing open on the observatory's service road. Cattle are going to find it before they do."),TEXT("Well, they've heard now."),nullptr,nullptr,0},
  {TEXT("am13"),TEXT("man"),TEXT("That windmill on the Baca lease isn't turning. Hasn't got a thing wrong with it. It's wired off."),TEXT("Maybe they don't need the water."),TEXT("windmill"),nullptr,0},
  {TEXT("am14"),TEXT("old"),TEXT("My brother worked that mine on the west side. He always said they shut it for no good reason. Now somebody's opened it up."),TEXT("Your brother said a lot of things."),TEXT("mine"),nullptr,0},
  {TEXT("am15"),TEXT("woman"),TEXT("You know the rock pile on the rise past the Alderete road? You can see all the way to those dishes from there. I don't like it."),TEXT("It's a rock pile."),TEXT("cairn"),nullptr,0},
  {TEXT("am16"),TEXT("man"),TEXT("There's a cow dead by the fence, past the turnoff. Vet won't come look. Says he's busy."),TEXT("Vets are busy."),TEXT("cow"),nullptr,0},
  {TEXT("am17"),TEXT("old"),TEXT("Line shack up there has got a tally on the door. I never made that tally and I'm the last one who worked it."),TEXT("How long ago was that?"),TEXT("shack"),nullptr,0},
  {TEXT("am18"),TEXT("woman"),TEXT("Earl, I hear somebody from out at the dishes has been driving around the back roads at night. Should we be worried?"),TEXT("I expect they got turned around."),nullptr,TEXT("place_tank"),0},
  {TEXT("am19"),TEXT("man"),TEXT("The new one at the dishes went out to that balloon, I hear. It's just a balloon. I could have told them it's just a balloon."),TEXT("Well, now they know."),nullptr,TEXT("place_balloon"),0},
  {TEXT("am20"),TEXT("woman"),TEXT("Somebody ought to check on whoever's working nights at SARO. Their truck went by my place at four in the morning, slow, like they didn't know the road."),TEXT("I'm sure they know about it."),nullptr,TEXT("lost_clock"),0},
  {TEXT("am21"),TEXT("man"),TEXT("I'll say it on the air: the deputy's been out by the station every other night, and I'd like to know what for."),TEXT("You could ask him."),nullptr,nullptr,1},
  {TEXT("am22"),TEXT("old"),TEXT("Seeing as the SARO people listen in now. There was a survey party out here when I was a boy. Never said what for. Their line ran the way those dishes point."),TEXT("Thank you, Pete. Go to bed."),TEXT("stake"),nullptr,2},
  {TEXT("am30"),TEXT("old"),TEXT("Earl, the one who was out at the dishes before this one, the quiet one. Anybody hear anything?"),TEXT("Not that I've heard, and I hear most."),nullptr,TEXT("reyes_locker"),0},
  {TEXT("am31"),TEXT("woman"),TEXT("That girl from the district, with the wagon. They ever find her?"),TEXT("No, ma'am. Next caller."),nullptr,TEXT("reyes_locker"),0},
  {TEXT("am32"),TEXT("woman"),TEXT("Earl, somebody left a whole box of canning jars on my step tonight, washed, lids on. If they're yours, I'm keeping them."),TEXT("That's the nicest thing I've heard all week."),nullptr,nullptr,0},
  {TEXT("am33"),TEXT("old"),TEXT("Not a breath of wind out here, and the porch swing's going. Slow. I watched it a good while."),TEXT("Go on back in the house, Pete."),nullptr,nullptr,0},
  {TEXT("am34"),TEXT("man"),TEXT("Anybody know a farrier this side of Magdalena? Mine moved to Belen."),TEXT("Anybody? Phones are open."),nullptr,nullptr,0},
  // What the night left behind, as the callers have it. Hearsay; Earl believes none of it out loud.
  {TEXT("am40"),TEXT("man"),TEXT("Feed and Seed's out of salt blocks again. Third week running. Who in this county is buying up all the salt?"),TEXT("Not me. I'd like to know too."),nullptr,nullptr,0},
  {TEXT("am41"),TEXT("old"),TEXT("There's water running in the arroyo out past the Y. Hasn't rained since March. I'd like to know where it's coming from."),TEXT("Snowmelt off the high country, Pete. Most likely."),nullptr,nullptr,0},
  {TEXT("am42"),TEXT("woman"),TEXT("Father says somebody's been lighting candles in the church after he locks up. Paying for them, too. Exact change in the box."),TEXT("Father's a patient man."),nullptr,nullptr,0},
  {TEXT("am35"),TEXT("old"),TEXT("Coyotes out under the east rim have quit. Three nights now. I didn't know I listened for them."),nullptr,nullptr,nullptr,0},
  {TEXT("am36"),TEXT("old"),TEXT("That man they were looking for out on the flats. Anybody hear if he turned up?"),TEXT("If he did, he hasn't called me."),nullptr,nullptr,0},
  {TEXT("am37"),TEXT("old"),TEXT("My dad used to say the old-timers never built a house facing that flat out past the dishes. He never said why, and I never asked."),TEXT("Thank you. I think."),nullptr,nullptr,2},
  {TEXT("am38"),TEXT("old"),TEXT("Somebody from the dishes found that flag stake, they tell me. So who put it there? You people ought to know."),TEXT("Maybe they don't."),nullptr,TEXT("place_stake"),0},
  {TEXT("am50"),TEXT("woman"),TEXT("Those Sky Watch people were in the Mesa all morning telling everybody what they saw last night. I'd like my booth back."),TEXT("They'll be on next week, I expect."),nullptr,TEXT("visit:van_back"),0},
  {TEXT("am43"),TEXT("man"),S47TextCritic::T(TEXT("The souvenir man's got a new picture in his window. Lights over the flats, he says, shot by somebody from the dishes."),TEXT("The souvenir man's got a new picture in his window. Lights over the flats, he says, taken by somebody from the dishes.")),TEXT("I'll go look. I won't believe it, but I'll look."),nullptr,TEXT("shop:sold_odd"),0},
  {TEXT("am44"),TEXT("old"),TEXT("Took the souvenir man's tour Sunday. Five dollars to look at a rock. He says it's the rock."),TEXT("It's a nice rock, Pete."),nullptr,TEXT("shop:tour"),0},
  {TEXT("am45"),TEXT("woman"),TEXT("My sister in Belen got a postcard of the dishes from somebody who works out there. She wants to know is it safe."),TEXT("Tell her it's a postcard."),nullptr,TEXT("shop:postcard"),0},
  // One of the town's own gone (S47Townsfolk).
  {TEXT("am46"),TEXT("woman"),TEXT("Earl, the deputy's car hasn't been in front of the substation in a couple of days and nobody answers the phone there."),TEXT("I'll call Socorro for you."),nullptr,TEXT("town:away_deputy"),0},
  {TEXT("am47"),TEXT("man"),TEXT("Gas station's got a card in the night window. BACK SOON. It's been up a good while now."),TEXT("He'll turn up. They do."),nullptr,TEXT("town:away_attendant"),0},
  {TEXT("am48"),TEXT("old"),TEXT("The shop man's not on his stoop. Thirty years he's sat on that stoop, Earl."),TEXT("I noticed, Pete."),nullptr,TEXT("town:away_souvenir_man"),0},
  {TEXT("am49"),TEXT("woman"),TEXT("The Mesa's short a waitress this week. The cook's doing both and he is not happy about it."),TEXT("Tip him, then."),nullptr,TEXT("town:away_waitress"),0},
  // And back again (S47Townsfolk: "back_", three days after): the town notices that too, and what is not right about it.
  {TEXT("am51"),TEXT("man"),TEXT("Deputy's car was back out front of the substation this morning. He didn't wave. He always waves."),TEXT("Give him a day."),nullptr,TEXT("town:back_deputy"),0},
  {TEXT("am52"),TEXT("man"),TEXT("Gas station's open again. He gave me my change twice and never noticed. I gave it back."),TEXT("Good man."),nullptr,TEXT("town:back_attendant"),0},
  {TEXT("am53"),TEXT("old"),TEXT("The shop man's back on his stoop. Sat there all morning with his hat in his lap. Thirty years I never saw him without it on."),TEXT("I saw that too, Pete."),nullptr,TEXT("town:back_souvenir_man"),0},
  {TEXT("am54"),TEXT("woman"),TEXT("The waitress is back at the Mesa. Poured my coffee this morning and kept pouring after the cup was full. Just stood there."),TEXT("Be kind to her."),nullptr,TEXT("town:back_waitress"),0},
  {TEXT("am39"),TEXT("woman"),TEXT("I live in the yellow house at the junction. The last one on nights at the dishes waved every morning on the way by. I still look up when that truck comes past."),nullptr,nullptr,TEXT("reyes_locker"),0},
 };
 return L;
}
void FS47RadioTips::Begin(const S47J::FObj& Saved)
{
 Used.Reset();Tipped.Reset();ToConfirm.Reset();ConfirmedCount=0;bTellNext=false;Wit.Load(S47J::Obj(Saved,TEXT("witness")));
 // PLAN-CHECK-5 / P3: an older save has neither
 for(const auto& V:S47J::Arr(Saved,TEXT("confirm")))
 {
  if(!V||V->Type!=EJson::Object||ToConfirm.Num()>=MaxConfirm)continue;const auto O=V->AsObject();
  FConfirm Cf;Cf.Id=S47J::Str(O,TEXT("id"));const double At=S47J::Num(O,TEXT("at"));Cf.At=FMath::IsFinite(At)?FMath::Max(0.,At):0.;
  if(!Cf.Id.IsEmpty()&&Cf.Id.Len()<=32&&!ToConfirm.ContainsByPredicate([&Cf](const FConfirm& X){return X.Id==Cf.Id;}))ToConfirm.Add(Cf);
 }
 ConfirmedCount=FMath::Clamp(S47J::Int(Saved,TEXT("confirmed")),0,1000);CbIn=FMath::FRandRange(30.f,60.f);AmIn=FMath::FRandRange(40.f,80.f);
 for(const FString& S:S47J::Strs(Saved,TEXT("said")))if(!S.IsEmpty()&&S.Len()<16)Used.Add(S);
 for(const auto& V:S47J::Arr(Saved,TEXT("given")))
 {
  if(!V||V->Type!=EJson::Object||Tipped.Num()>=64)continue;const auto O=V->AsObject();FGiven G;
  G.Place=S47J::Str(O,TEXT("place")).Left(64);G.Day=FMath::Clamp(S47J::Int(O,TEXT("day")),0,1000000);G.Stage=FMath::Clamp(S47J::Int(O,TEXT("stage")),0,2);
  G.ReadDay=FMath::Clamp(S47J::Int(O,TEXT("read")),0,1000000);G.Back=S47J::Str(O,TEXT("back")).Left(400);G.BackPlace=S47J::Str(O,TEXT("backPlace")).Left(64);
  if(!G.Place.IsEmpty()&&G.Day>0&&!Gave(G.Place))Tipped.Add(G);
 }
}
S47J::FObj FS47RadioTips::Save() const
{
 auto O=S47J::New();if(Used.IsEmpty()&&Tipped.IsEmpty()&&Wit.Records().IsEmpty()&&ToConfirm.IsEmpty()&&ConfirmedCount==0)return O;
 if(!ToConfirm.IsEmpty()) // PLAN-CHECK-5 / P3
 {TArray<TSharedPtr<FJsonValue>> List;for(const FConfirm& Cf:ToConfirm){auto X=S47J::New();S47J::Set(X,TEXT("id"),Cf.Id);S47J::Set(X,TEXT("at"),Cf.At);List.Add(MakeShared<FJsonValueObject>(X));}O->SetArrayField(TEXT("confirm"),List);}
 if(ConfirmedCount>0)S47J::Set(O,TEXT("confirmed"),ConfirmedCount);
 if(!Wit.Records().IsEmpty())S47J::Set(O,TEXT("witness"),Wit.Save()); // N1110
 if(!Used.IsEmpty()){TArray<FString> A=Used.Array();A.Sort();S47J::Set(O,TEXT("said"),A);}
 if(!Tipped.IsEmpty())
 {
  TArray<TSharedPtr<FJsonValue>> List;
  for(const FGiven& G:Tipped)
  {
   auto X=S47J::New();S47J::Set(X,TEXT("place"),G.Place);S47J::Set(X,TEXT("day"),G.Day);S47J::Set(X,TEXT("stage"),G.Stage);S47J::Set(X,TEXT("read"),G.ReadDay);
   if(!G.Back.IsEmpty())S47J::Set(X,TEXT("back"),G.Back);if(!G.BackPlace.IsEmpty())S47J::Set(X,TEXT("backPlace"),G.BackPlace);
   List.Add(MakeShared<FJsonValueObject>(X));
  }
  O->SetArrayField(TEXT("given"),List);
 }
 return O;
}
bool FS47RadioTips::Ready(const TCHAR* Needs,int32 Trust) const
{
 auto& F=*M->Freeform;
 if(Trust>F.TownTrust())return false;
 // Something the town has seen the player do (S47TownUse::Seen): "shop:lure" and the like.
 if(Needs&&FString(Needs).StartsWith(TEXT("shop:")))return F.TownUse&&F.TownUse->Seen(FString(Needs).Mid(5));
 // One of Caliche's regulars gone (S47Townsfolk::Has): "town:away_deputy" and the like.
 if(Needs&&FString(Needs).StartsWith(TEXT("town:")))return F.Townsfolk&&F.Townsfolk->Has(FString(Needs).Mid(5));
 // From outside town (S47Visitors::Has): "visit:baca_gone", "visit:military" and the like.
 if(Needs&&FString(Needs).StartsWith(TEXT("visit:")))return F.Visitors&&F.Visitors->Has(FString(Needs).Mid(6));
 return !Needs||F.HasFinding(Needs);
}
FS47RadioTips::ECabTurn FS47RadioTips::CabTurn(double Drive,bool bHush,bool bBusy,bool bOn,double Gap,bool bHaveText)
{
 if(bHush||Drive<CabAfter)return ECabTurn::Off;
 if(bOn&&bBusy)return ECabTurn::Off; // LOOP-R7B fix 17 Nov: the CB or Dale on the air takes the far channel off
 if(bOn||bBusy||Gap>0||!bHaveText)return ECabTurn::Wait;
 return ECabTurn::Say;
}
void FS47RadioTips::CabOff()
{
 if(bCabOn&&M&&IsValid(M->Audio))M->Audio->CabRadio(FString());
 bCabOn=false;CabLeft=0;
}
bool FS47RadioTips::CabHush() const
{
 // Something is under way or coming: the radio goes quiet first (the night's one danger slot open, a presence seen, what holds a rest).
 if(M->OneAtATime())return true;
 if(M->Rhythm&&M->Rhythm->DangerSlotOpen())return true;
 if(M->FieldRadio&&(M->FieldRadio->PresenceSeen()||M->FieldRadio->PresenceHunting()))return true;
 if(M->Freeform->Director&&!M->Freeform->Director->RestBlock().IsEmpty())return true;
 if(M->Freeform->Happenings&&!M->Freeform->Happenings->Ground().IsEmpty())return true; // LOOP-R7B fix 17 Nov: one on the ground
 return false;
}
void FS47RadioTips::StepCab(double Dt)
{
 const bool bDrive=M&&M->Freeform&&M->World&&M->World->bDriving&&M->Freeform->RulesLive()&&FS47FieldRadio::CbAtHand(M);
 if(!bDrive){DriveFor=0;CabOff();return;}
 if(M->ModalOpen()){CabOff();return;} // LOOP-R7B fix 17 Nov: a panel open takes the far channel off (its line ran on)
 DriveFor+=Dt;CabGap-=Dt;
 if(bCabOn){CabLeft-=Dt;if(CabLeft<=0){CabOff();CabGap=FMath::FRandRange(60.f,120.f);}}
 const bool bHush=CabHush();
 const bool bBusy=(M->CB.IsValid()&&M->CB->bBusy)||FS47FieldRadio::DaleOnAir(M);
 const int32 Num=CbTalk().Num();
 const int32 N=Num>0?PickTalk(TalkRecent,Num,uint32(FMath::Rand())):INDEX_NONE;
 switch(CabTurn(DriveFor,bHush,bBusy,bCabOn,CabGap,N!=INDEX_NONE))
 {
 case ECabTurn::Off:
  if(bCabOn)UE_LOG(LogTemp,Display,TEXT("S47: cab radio hushed"));
  CabOff();if(bHush)CabGap=FMath::Max(CabGap,CabHushHold);return;
 case ECabTurn::Wait:return;
 case ECabTurn::Say:break;
 }
 if(!IsValid(M->Audio)||!M->UI)return;
 const FString Text=CbTalk()[N];const double Secs=CabSecs(Text);
 M->Audio->CabRadio(TEXT("line"));M->Audio->CabLevel(.45f);bCabOn=true;CabLeft=Secs;
 M->UI->Toast(TEXT("CB, ANOTHER CHANNEL, FAINT: ")+Text,float(Secs)+1.f);
 NoteTalk(TalkRecent,N,Num);
 UE_LOG(LogTemp,Display,TEXT("S47: cab radio, far channel line %d after %.0f s at the wheel"),N,DriveFor);
}
void FS47RadioTips::Step(double Dt)
{
 // FELT-0212 (s47.field.Outcomes, s47.field.Ordinary): field results that change the world, and the ordinary leads; each its own switch
 S47FieldOutcome::Step(M,Dt);
 S47Ordinary::Step(M,Dt);
 StepCab(Dt);
 if(!M||!M->Freeform||!M->World||!M->World->bDriving||M->ModalOpen()||!M->Freeform->RulesLive())return;
 CbIn-=Dt;AmIn-=Dt;
 if(CbIn<=0){CbIn=FMath::FRandRange(70.f,150.f);StepCb();}
 if(AmIn<=0){AmIn=FMath::FRandRange(90.f,180.f);StepAm();}
}
// REAL-1986-20261108: a caller's line (and Earl's answer) naming a real event of 1986 only in its days (S47LedgerText::RealSayable).
bool FS47RadioTips::SayableOn(const TCHAR* Text,const TCHAR* Answer,int32 MonthDay)
{
 return S47LedgerText::RealSayable(Text?FString(Text):FString(),MonthDay)&&S47LedgerText::RealSayable(Answer?FString(Answer):FString(),MonthDay);
}
int32 FS47RadioTips::TodayMd() const
{
 if(!M||!M->Freeform)return 0;
 const FDateTime On=M->Freeform->Date();return On.GetMonth()*100+On.GetDay();
}
void FS47RadioTips::StepCb()
{
 // Only where there is a CB: sitting in the truck (CB-TRUCK-20261109). Never on foot, never at SARO.
 if(!FS47FieldRadio::CbAtHand(M))return;
 // Several that mean nothing for each that does; each line once in a game, until there are none left.
 TArray<const FLine*> Plain,Telling;
 const int32 Md=TodayMd();
 for(const FLine& L:CbLines())
 {
  if(Used.Contains(L.Id)||!Ready(L.Needs,L.Trust)||!SayableOn(L.Text,nullptr,Md))continue;
  if(L.Place&&M->Freeform->Places&&(M->Freeform->Places->Found(L.Place)||M->Freeform->Places->Heard(L.Place)))continue;
  (L.Place||L.Needs?Telling:Plain).Add(&L);
 }
 // CB-ONLY-REAL-20261116: a hint has the turn as it always had; otherwise a plain line said once, or the everyday talk (CbTalk)
 const ECbTurn Turn=ChooseTurn(!Telling.IsEmpty(),!Plain.IsEmpty(),FMath::FRand(),.2f+.1f*M->Freeform->TownTrust(),FMath::FRand());
 static const TCHAR* const Drivers[]={TEXT("man"),TEXT("old"),TEXT("man"),TEXT("woman")};
 // Busy with another call (MSG-ONE-20261109: or Dale on the walkie): soon again.
 const auto TryLater=[this]{if((M->CB.IsValid()&&M->CB->bBusy)||FS47FieldRadio::DaleOnAir(M)){CbIn=FMath::Min(CbIn,12.);return true;}return false;};
 if(Turn==ECbTurn::Talk)
 {
  const int32 Num=CbTalk().Num();
  const int32 N=PickTalk(TalkRecent,Num,uint32(FMath::Rand()));
  if(N==INDEX_NONE)return;
  const FString Text=CbTalk()[N];
  if(FS47FieldRadio::CbSay(M,{Text},Drivers[FCrc::StrCrc32(*Text)%4])){NoteTalk(TalkRecent,N,Num);UE_LOG(LogTemp,Display,TEXT("S47: CB talk %d"),N);return;}
  if(TryLater())return;
  // No sound to play it with: the words.
  if(M->UI)M->UI->Toast(TEXT("CB: ")+Text,7);
  NoteTalk(TalkRecent,N,Num);
  return;
 }
 const auto& Pool=Turn==ECbTurn::Hint?Telling:Plain;if(Pool.IsEmpty())return;
 const FLine* L=Pool[FMath::RandRange(0,Pool.Num()-1)];
 // CB-WALKIE-20261108: out of the CB's own speaker and on its HUD line, in a driver's voice, and said once it has really begun: a
 // call cut off before its first word can come again.
 const FString SaidId=L->Id;const TWeakObjectPtr<US47Main> WeakMain=M;
 const auto Begun=[WeakMain,SaidId]{if(WeakMain.IsValid()&&WeakMain->Freeform&&WeakMain->Freeform->Tips)WeakMain->Freeform->Tips->MarkSaid(SaidId);};
 if(FS47FieldRadio::CbSay(M,{FString(L->Text)},Drivers[FCrc::StrCrc32(L->Id)%4],Begun))return;
 if(TryLater())return;
 // No sound to play it with: the words.
 if(M->UI)M->UI->Toast(FString(TEXT("CB: "))+L->Text,7);
 MarkSaid(SaidId);
}
void FS47RadioTips::KeepStatement(const FString& Id,const FString& Who,const FString& Place,const FString& Text)
{
 if(!M||!M->Freeform)return;
 FS47Witness::FRec R;R.Id=Id;R.Who=Who;R.PlaceId=Place;R.Text=Text;R.Clock=M->Freeform->Clock();
 // FIELD-SOURCES-20261114 trinn 1: a statement about the place where tonight's source is (nothing said differs)
 if(const FS47Places::FDef* D=FS47Places::Def(Place))R.SourceId=M->Freeform->SourceNear(D->X,D->Z,R.Clock);
 if(Wit.Add(R)){M->Freeform->SourceLink(R.SourceId,TEXT("witness"),R.Id.Left(32));UE_LOG(LogTemp,Display,TEXT("S47: witness statement %s kept (%s)"),*Id,*Place);}
}
void FS47RadioTips::MarkSaid(const FString& Id)
{
 if(!M||!M->Freeform||Used.Contains(Id))return;
 const FLine* L=CbLines().FindByPredicate([&Id](const FLine& Each){return Id==Each.Id;});
 if(!L)return;
 Used.Add(Id);
 if(L->Place&&M->Freeform->Places)M->Freeform->Places->Hear(L->Place);
 if(L->Place)KeepStatement(L->Id,TEXT("A driver on the CB"),L->Place,L->Text); // N1110 PHOTO-03
 UE_LOG(LogTemp,Display,TEXT("S47: CB %s%s"),L->Id,L->Place?TEXT(" (points somewhere)"):TEXT(""));
 M->RequestAutosave();
}
void FS47RadioTips::StepAm()
{
 // Only with the truck's radio on 1420, and in its own turn on the station's programme.
 if(!M->CarRadio||!M->CarRadio->Live()||M->CarRadio->Station!=TEXT("caliche")||!M->Radio||!M->Story)return;
 const auto* Found=M->Radio->Stations.Find(TEXT("caliche"));if(!Found||!Found->IsValid())return;
 // A tip of the player's comes first, in its own turn (TOWN-USE-20261108).
 if(StepTipped(**Found))return;
 // PLAN-CHECK-5 / P3: then a call the station's photograph backed up, in Earl's own recorded words
 if(StepConfirm(**Found))return;
 TArray<const FCall*> Plain,Telling;
 const int32 Md=TodayMd();
 for(const FCall& C:AmCalls())
 {
  if(Used.Contains(C.Id)||!Ready(C.Needs,C.Trust)||!SayableOn(C.Text,C.Answer,Md))continue;
  (C.Place||C.Needs?Telling:Plain).Add(&C);
 }
 const bool bTell=!Telling.IsEmpty()&&(bTellNext||Plain.IsEmpty()||FMath::FRand()<.25f+.1f*M->Freeform->TownTrust());
 const auto& Pool=bTell?Telling:Plain;if(Pool.IsEmpty())return;
 const FCall* C=Pool[FMath::RandRange(0,Pool.Num()-1)];
 TArray<FS47RadioLine> Lines;
 Lines.Add(FS47RadioLine(FString(C->Text),FString(C->Who),TEXT("a caller")));
 if(C->Answer&&*C->Answer)Lines.Add(FS47RadioLine(FString(C->Answer),TEXT("host")));
 if(!(*Found)->Slot(Lines,M->Story->Clock()))return; // Not its turn: it tries again later, with nothing spent.
 if(bTell)bTellNext=false;
 Used.Add(C->Id);
 if(C->Place&&M->Freeform->Places)M->Freeform->Places->Hear(C->Place);
 if(C->Place)KeepStatement(C->Id,FString(TEXT("A "))+(FCString::Stricmp(C->Who,TEXT("old"))==0?TEXT("old-timer"):FCString::Stricmp(C->Who,TEXT("woman"))==0?TEXT("woman"):TEXT("man"))+TEXT(" calling 1420"),C->Place,C->Text); // N1110 PHOTO-03
 UE_LOG(LogTemp,Display,TEXT("S47: 1420 AM %s%s"),C->Id,C->Place?TEXT(" (points somewhere)"):TEXT(""));
 M->RequestAutosave();
}
bool FS47RadioTips::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s radio tips: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 {
  // REAL-1986-20261108: the CB and 1420's callers name the comet only in its days; the everyday talk and the walkie's words name no
  // dated real event at all (they have no date gate of their own).
  int32 Named=0;bool bGated=true,bOpen=true;
  const auto Gate=[&](const TCHAR* T,const TCHAR* A){int32 F=0,La=0;const FString Both=FString(T)+TEXT(" ")+(A?A:TEXT(""));if(!S47LedgerText::RealWindow(Both,F,La))return;++Named;
   for(const int32 Md:{0,101,415,515,531,601,701})bGated&=SayableOn(T,A,Md)==S47LedgerText::RealSayable(Both,Md);bGated&=!SayableOn(T,A,601)||(F==0&&La==0);};
  for(const FLine& L:CbLines())Gate(L.Text,nullptr);
  for(const FCall& C:AmCalls())Gate(C.Text,C.Answer);
  for(const TArray<const TCHAR*>* List:{&CbTalk(),&ServiceBandTalk(),&NobodysTalk()})for(const TCHAR* T:*List){int32 F=0,La=0;if(S47LedgerText::RealWindow(T,F,La))bOpen&=F==0&&La==0;}
  Check(bGated&&bOpen&&Named>=2&&!SayableOn(TEXT("Seen that comet yet?"),nullptr,601)&&SayableOn(TEXT("Seen that comet yet?"),nullptr,515),TEXT("REAL-1986: the CB's and 1420's comet callers only in the comet's days; the everyday talk names no dated real event"));
 }
 {
  // LOOP-R7B-20261116: the far channel in the truck: only after a minute at the wheel, only with words, off before something comes
  using E=ECabTurn;
  Check(CabTurn(59,false,false,false,0,true)==E::Off&&CabTurn(61,false,false,false,0,true)==E::Say&&CabTurn(61,false,false,false,0,false)==E::Wait
   &&CabTurn(300,true,false,true,0,true)==E::Off&&CabTurn(300,false,true,false,0,true)==E::Wait&&CabTurn(300,false,false,true,0,true)==E::Wait&&CabTurn(300,false,false,false,5,true)==E::Wait&&CabTurn(300,false,true,true,0,true)==E::Off,
   TEXT("LOOP-R7B cab radio: on after 60 s of driving, a line only with its words, never over the CB or Dale, off when something is coming"));
  const US47Audio::FCabMix Line=US47Audio::CabMix(TEXT("line")),Off=US47Audio::CabMix(FString());
  Check(Line.Talk>0&&Line.Hiss==0&&Line.Swell==0&&Line.Car==0&&Off.Talk==0&&Off.Hiss==0&&US47Audio::CabMix(TEXT("talk")).Hiss>0,TEXT("LOOP-R7B cab radio: the far channel's mix has no static, only the words' voice"));
  bool bWords=CbTalk().Num()>3;for(const TCHAR* T:CbTalk())bWords&=FCString::Strlen(T)>8&&CabSecs(T)>=4&&CabSecs(T)<=10;
  Check(bWords,TEXT("LOOP-R7B cab radio: every far-channel line is real CB talk, captioned for 4 to 10 s"));
 }
 int32 Plain=0,Telling=0;TSet<FString> Ids;bool bPlaces=true,bClean=true,bPlainWords=true;FString Offender;
 // The text critic, 8 November: every word of the lines as they are said, the callers' and Earl's answers too. No make of car or
 // drink, and the county's own American spelling.
 static const TCHAR* const NotSaid[]={TEXT("chevy"),TEXT("chevrolet"),TEXT("ford"),TEXT("dodge"),TEXT("gmc"),TEXT("jeep"),TEXT("winnebago"),TEXT("cadillac"),TEXT("coke"),TEXT("pepsi"),TEXT("kinski"),TEXT("tyre"),TEXT("tyres"),TEXT("windscreen"),TEXT("grey"),TEXT("programme"),TEXT("colour"),TEXT("kerb"),TEXT("petrol"),TEXT("lorry")};
 const auto Words=[](const FString& Said)
 {
  TArray<FString> Out;FString Word;
  for(const TCHAR Ch:Said.ToLower()){if(FChar::IsAlpha(Ch))Word.AppendChar(Ch);else if(!Word.IsEmpty()){Out.Add(Word);Word.Reset();}}
  if(!Word.IsEmpty())Out.Add(Word);
  return Out;
 };
 const auto Look=[&](const TCHAR* Id,const TCHAR* Text,const TCHAR* Answer,const TCHAR* Place,const TCHAR* Needs)
 {
  Ids.Add(Id);(Place||Needs?Telling:Plain)+=1;
  if(Place)bPlaces&=FS47Places::Def(Place)!=nullptr;
  for(const TCHAR* Said:{Text,Answer})
  {
   if(!Said)continue;
   const FString T=FString(Said).ToLower();
   for(const TCHAR* W:{TEXT("alien"),TEXT("ufo"),TEXT("flying saucer"),TEXT("abduct")})bClean&=!T.Contains(W);
   bClean&=T.Len()<190;
   for(const FString& Word:Words(T))for(const TCHAR* Bad:NotSaid)if(Word==Bad){bPlainWords=false;Offender=FString(Bad)+TEXT(" in ")+Id;}
  }
 };
 for(const FLine& L:CbLines())Look(L.Id,L.Text,nullptr,L.Place,L.Needs);
 for(const FCall& C:AmCalls())Look(C.Id,C.Text,C.Answer,C.Place,C.Needs);
 // CB-ONLY-REAL-20261116: the everyday talk through the same checks (not counted with the once-said lines and their ids) and the
 // design's word check (S47Dossier::LintWords), each line its own
 {
  const TArray<const TCHAR*>& Talk=CbTalk();
  const int32 P=Plain,T=Telling;const TSet<FString> KeptIds=Ids;TSet<FString> Each;TArray<FString> All;
  for(const TCHAR* Said:Talk){Look(TEXT("talk"),Said,nullptr,nullptr,nullptr);Each.Add(Said);All.Add(Said);}
  Ids=KeptIds;Plain=P;Telling=T;
  const FString Bad=S47Dossier::LintWords(All);
  Check(Talk.Num()>=50&&Each.Num()==Talk.Num()&&Bad.IsEmpty(),TEXT("CB-ONLY-REAL: the everyday talk on the CB, every line its own and through the word check"));
  if(!Bad.IsEmpty())Lines.Add(FString(TEXT("FAIL radio tips: "))+Bad.Left(400));
  // round and round: never the same twice running, none again within the window, every line heard in a long drive
  TArray<int32> Recent;TArray<int32> Heard;Heard.Init(0,Talk.Num());TMap<int32,int32> LastAt;bool bSpread=true;int32 MinApart=MAX_int32;
  FRandomStream R(1986);
  for(int32 Turn=0;Turn<2000;++Turn)
  {
   const int32 N=PickTalk(Recent,Talk.Num(),R.GetUnsignedInt());
   if(N<0||N>=Talk.Num()){bSpread=false;break;}
   if(const int32* Was=LastAt.Find(N))MinApart=FMath::Min(MinApart,Turn-*Was);
   LastAt.Add(N,Turn);++Heard[N];NoteTalk(Recent,N,Talk.Num());
  }
  for(const int32 H:Heard)bSpread&=H>0;
  Check(bSpread&&MinApart>TalkWindow(Talk.Num()),*FString::Printf(TEXT("CB-ONLY-REAL: the talk comes round: all %d heard in 2000 turns, the same line never again within %d others"),Talk.Num(),MinApart-1));
  // a hint keeps its turn: always when the plain lines are spent, at its odds otherwise, and the talk never takes it
  bool bHintFirst=ChooseTurn(true,false,.99f,.2f,.0f)==ECbTurn::Hint&&ChooseTurn(true,true,.1f,.2f,.0f)==ECbTurn::Hint&&ChooseTurn(true,true,.1f,.2f,.9f)==ECbTurn::Hint;
  bHintFirst&=ChooseTurn(false,false,.0f,.2f,.0f)==ECbTurn::Talk&&ChooseTurn(true,true,.5f,.2f,.9f)==ECbTurn::Talk&&ChooseTurn(true,true,.5f,.2f,.1f)==ECbTurn::Once;
  int32 Hints=0;FRandomStream Q(1986);for(int32 I=0;I<4000;++I){const float Tell=Q.FRand(),Talky=Q.FRand();Hints+=ChooseTurn(true,true,Tell,.25f,Talky)==ECbTurn::Hint;}
  Check(bHintFirst&&Hints>800&&Hints<1200,*FString::Printf(TEXT("CB-ONLY-REAL: a hint goes before the talk (%d of 4000 turns at the 25%% odds)"),Hints));
 }
 // RADIO-CONTENT-20261118: the walkie's channels 2 and 3 in words, through the same checks, every line its own
 {
  const int32 P=Plain,T=Telling;const TSet<FString> KeptIds=Ids;TSet<FString> Each;TArray<FString> All;
  for(const TArray<const TCHAR*>* List:{&ServiceBandTalk(),&NobodysTalk()})for(const TCHAR* Said:*List){Look(TEXT("walkie"),Said,nullptr,nullptr,nullptr);Each.Add(Said);All.Add(Said);}
  Ids=KeptIds;Plain=P;Telling=T;
  const FString Bad=S47Dossier::LintWords(All);
  Check(ServiceBandTalk().Num()>=20&&NobodysTalk().Num()>=10&&Each.Num()==All.Num()&&Bad.IsEmpty(),TEXT("RADIO-CONTENT: the service band and nobody's channel in words, every line its own and through the word check"));
  if(!Bad.IsEmpty())Lines.Add(FString(TEXT("FAIL radio tips: "))+Bad.Left(400));
 }
 Check(bPlainWords,TEXT("no make of car or drink, and no British spelling, in anything said on the CB or on 1420"));
 if(!bPlainWords)Lines.Add(FString(TEXT("FAIL radio tips: "))+Offender);
 Check(Ids.Num()==CbLines().Num()+AmCalls().Num(),TEXT("every line has its own id, so that it comes once"));
 Check(Plain>Telling,TEXT("more of them mean nothing than something"));
 Check(bPlaces,TEXT("what points somewhere points at a place that exists"));
 Check(bClean,TEXT("short, and nobody says what it is"));
 TSet<FString> Pointed;for(const FLine& L:CbLines())if(L.Place)Pointed.Add(L.Place);for(const FCall& C:AmCalls())if(C.Place)Pointed.Add(C.Place);
 Check(Pointed.Num()>=8,TEXT("all the places can be heard of"));
 FS47RadioTips None(nullptr);None.Begin(nullptr);Check(None.Save()->Values.Num()==0,TEXT("an older save has said nothing and writes nothing"));
 // TOWN-USE-20261108: a tip given, read and called back about survives a Continue, and Earl's words never name the thing.
 {
  auto T=S47J::New();TArray<TSharedPtr<FJsonValue>> G;
  auto A=S47J::New();S47J::Set(A,TEXT("place"),TEXT("windmill"));S47J::Set(A,TEXT("day"),3);S47J::Set(A,TEXT("stage"),1);S47J::Set(A,TEXT("read"),3);G.Add(MakeShared<FJsonValueObject>(A));
  auto B=S47J::New();S47J::Set(B,TEXT("place"),TEXT("windmill"));S47J::Set(B,TEXT("day"),4);G.Add(MakeShared<FJsonValueObject>(B));
  T->SetArrayField(TEXT("given"),G);
  FS47RadioTips Tip(nullptr);Tip.Begin(S47J::Read(S47J::Write(T)));
  Check(Tip.Given().Num()==1&&Tip.Gave(TEXT("windmill"))&&Tip.Given()[0].Stage==1&&Tip.Given()[0].ReadDay==3,TEXT("a tip given to 1420 survives a Continue, each place once"));
  FS47RadioTips Again(nullptr);Again.Begin(S47J::Read(S47J::Write(Tip.Save())));
  Check(Again.Given().Num()==1&&S47J::Write(Again.Save())==S47J::Write(Tip.Save()),TEXT("and is written again the same"));
  const FString Air=OnAirLine(TEXT("the windmill on the Baca lease")).ToLower();
  Check(Air.Contains(TEXT("windmill"))&&!Air.Contains(TEXT("alien"))&&!Air.Contains(TEXT("ufo"))&&Air.Len()<220,TEXT("Earl reads a tip with its place and without saying what it was"));
 }
 auto O=S47J::New();S47J::Set(O,TEXT("said"),TArray<FString>{TEXT("am02"),TEXT("cb01")});FS47RadioTips Back(nullptr);Back.Begin(S47J::Read(S47J::Write(O)));Check(Back.Said().Num()==2&&S47J::Write(Back.Save())==S47J::Write(O),TEXT("what was said stays said after a Continue"));
 // NIGHT-RADIO-20261109: Earl's Night Line, made for each night (S47NightLine).
 OK&=S47NightLine::SelfTest(Lines);
 // RADIO-SHOWS-20261124: the stations' new programmes (S47RadioShows)
 OK&=S47RadioShows::SelfTest(Lines);
 // N1110 PHOTO-03: witness statements and the photograph that backs them up
 OK&=FS47Witness::SelfTest(Lines);
 return OK;
}

bool FS47RadioTips::DevCb()
{
 // Said at once with no sound, or begun on the CB (marked said as its first word comes).
 const int32 Before=Used.Num();const bool bWasBusy=M&&M->CB.IsValid()&&M->CB->bBusy;
 if(M&&M->Freeform)StepCb();
 return Used.Num()>Before||(!bWasBusy&&M&&M->CB.IsValid()&&M->CB->bBusy);
}

bool FS47RadioTips::DevAm()
{
 const int32 Before=Used.Num();
 if(M&&M->Freeform)StepAm();
 return Used.Num()>Before;
}

// ---------- TOWN-USE-20261108: the player's tips to 1420 AM ----------

FString FS47RadioTips::TitleOf(const FString& Place) const
{
 if(M&&M->Freeform&&M->Freeform->EventPlaces)return M->Freeform->EventPlaces->TitleOf(Place);
 if(const FS47Places::FDef* D=FS47Places::Def(Place))return D->Title;
 return TEXT("somewhere out there");
}

bool FS47RadioTips::CanGive() const
{
 if(!M||!M->Freeform)return false;
 const int32 Today=M->Freeform->Day();
 return !Tipped.ContainsByPredicate([Today](const FGiven& G){return G.Day==Today;});
}

bool FS47RadioTips::Give(const FString& Place)
{
 if(!M||!M->Freeform||Place.IsEmpty()||Gave(Place)||!CanGive()||Tipped.Num()>=64)return false;
 FGiven G;G.Place=Place.Left(64);G.Day=M->Freeform->Day();Tipped.Add(G);
 UE_LOG(LogTemp,Display,TEXT("S47: 1420 tip given: %s, day %d"),*G.Place,G.Day);
 M->RequestAutosave();
 return true;
}

FString FS47RadioTips::OnAirLine(const FString& Title)
{
 // Earl as he is with the callers: dry, and nothing in it that says what anybody thinks it was.
 return FString::Printf(TEXT("Got a note here from somebody who works nights out at the dishes. Something going on out by %s, they say, late. Anybody else out that way, phones are open."),*Title);
}

FString FS47RadioTips::CallBack(const FGiven& G,FString& OutPlace,FString& OutAnswer,FString* OutVoice) const
{
 OutPlace.Empty();OutAnswer.Empty();
 const FString Tip=TitleOf(G.Place);
 const uint32 Salt=FCrc::StrCrc32(*G.Place)+uint32(G.Day);
 // Never back at the place the tip was about (it may itself be one nobody has told the player of yet).
 if(M&&M->Freeform&&M->Freeform->Places)for(int32 Try=0;Try<8&&(OutPlace.IsEmpty()||OutPlace==G.Place);++Try)OutPlace=M->Freeform->Places->NextUnknown(int32((Salt+uint32(Try)*7919u)%100000u));
 if(OutPlace==G.Place)OutPlace.Empty();
 const int32 Pick=int32(Salt%3u);
 if(!OutPlace.IsEmpty())
 {
  const FString New=TitleOf(OutPlace);
  static const TCHAR* const Lines[]={
   TEXT("That caller from the dishes, about {tip}. I didn't see a thing there. You want to see something, go look at {new}. I'm not saying more on the radio."),
   TEXT("Earl, about {tip}. My husband saw a light that same night, only it was out by {new}. He won't talk about it, so I am."),
   TEXT("Whoever called about {tip}. Ask them if they've been out to {new}. I go by it every week and I don't stop anymore.")};
  static const TCHAR* const Answers[]={TEXT("Well. There you go."),TEXT("Thank you, ma'am. Phones are open."),TEXT("I'll pass it along.")};
  // The voice goes with the words: a woman about her husband (and "ma'am" back), a man for the other two.
  static const TCHAR* const LineVoices[]={TEXT("man"),TEXT("woman"),TEXT("old")};
  OutAnswer=Answers[Pick];if(OutVoice)*OutVoice=LineVoices[Pick];
  return FString(Lines[Pick]).Replace(TEXT("{tip}"),*Tip).Replace(TEXT("{new}"),*New);
 }
 static const TCHAR* const Nothing[]={
  TEXT("About {tip}. I drove by in the morning. Nothing there. Tire tracks, is all, and I expect those were theirs."),
  TEXT("Earl, about {tip}. My dog wouldn't go out that night, if that's worth anything."),
  TEXT("About {tip}: I was up all night with the baby and I'd have seen it. I didn't see it.")};
 // The drive by is a man's; the dog an old man's; up with the baby, a young mother.
 static const TCHAR* const NothingVoices[]={TEXT("man"),TEXT("old"),TEXT("woman")};
 OutAnswer=TEXT("Well, now we know.");if(OutVoice)*OutVoice=NothingVoices[Pick];
 return FString(Nothing[Pick]).Replace(TEXT("{tip}"),*Tip);
}

void FS47RadioTips::Back(FGiven& G)
{
 FString Where,Answer;
 G.Back=CallBack(G,Where,Answer);G.BackPlace=Where;G.Stage=2;
 if(!Where.IsEmpty()&&M&&M->Freeform&&M->Freeform->Places)M->Freeform->Places->Hear(Where);
 if(!Where.IsEmpty())KeepStatement(FString(TEXT("back-"))+G.Place+FString::FromInt(G.Day),TEXT("A caller on 1420"),Where,G.Back); // N1110 PHOTO-03
 UE_LOG(LogTemp,Display,TEXT("S47: 1420 tip %s called back about: %s"),*G.Place,Where.IsEmpty()?TEXT("nothing new"):*Where);
 if(M)M->RequestAutosave();
}

bool FS47RadioTips::StepTipped(FS47Station& Station)
{
 if(!M||!M->Freeform||!M->Story)return false;
 const int32 Today=M->Freeform->Day();
 for(FGiven& G:Tipped)
 {
  TArray<FS47RadioLine> Lines;
  if(G.Stage==0)Lines.Add(FS47RadioLine(OnAirLine(TitleOf(G.Place)),TEXT("host")));
  else if(G.Stage==1&&Today>G.ReadDay)
  {
   FString Where,Answer,Voice;const FString Said=CallBack(G,Where,Answer,&Voice);
   Lines.Add(FS47RadioLine(Said,Voice.IsEmpty()?FString(TEXT("man")):Voice,TEXT("a caller")));
   Lines.Add(FS47RadioLine(Answer,TEXT("host")));
  }
  else continue;
  if(!Station.Slot(Lines,M->Story->Clock()))return true; // Not its turn: it waits, and nothing else takes the turn meant for it.
  // M7 (Tom, 9 November): 1420 pays five dollars for a tip it reads, inside the week's cap on side money (FS47FreeformSession::EarnSide)
  if(G.Stage==0)
  {
   G.Stage=1;G.ReadDay=Today;const int32 Paid=M->Freeform->EarnOdd(TipPay,TEXT("1420 tip"));/* ECON-R3-20261117: small change, outside the allowance */UE_LOG(LogTemp,Display,TEXT("S47: 1420 tip %s read on the air, $%d"),*G.Place,Paid);
   // CRIT6-20261109: what the tip paid is said, as the photo credit and the souvenir copies say theirs (one set of words for the cap).
   if(M->UI)M->UI->Toast(Paid>=TipPay?FString::Printf(TEXT("1420 / Earl reads your tip: $%d from the station."),Paid)
    :Paid>0?FString::Printf(TEXT("1420 / Earl reads your tip: $%d of the $%d, and with that today's $%d of small change is used up."),Paid,int32(TipPay),int32(FS47FreeformSession::OddCap))
    :FString::Printf(TEXT("1420 / Earl reads your tip. Today's $%d of small change is used up: no payment."),int32(FS47FreeformSession::OddCap)),5);
   M->RequestAutosave();
  }
  else Back(G);
  return true;
 }
 return false;
}

namespace S47RadioTipsLocal
{
 // TOWN-USE-20261123
 TAutoConsoleVariable<int32> CVarNotePays(TEXT("s47.townuse.TipNotePays"),1,
  TEXT("TOWN-USE: 1 a tip Earl read on the air while nobody at SARO was listening is still paid: its $5 (the day's small change cap as ever) is in the envelope with his note on the lobby's spike or said on the request line; 0 as before (paid only when heard in the truck)."));
}
bool FS47RadioTips::NotesWaiting() const
{
 if(!M||!M->Freeform)return false;
 const int32 Today=M->Freeform->Day();
 const double Now=M->Freeform->Clock();
 return (S47PointOut::On()&&ToConfirm.ContainsByPredicate([Now](const FConfirm& Cf){return Now-Cf.At>=NoteAfter;}))||Tipped.ContainsByPredicate([Today](const FGiven& G){return G.Stage<2&&Today>=G.Day+2;});
}
FString FS47RadioTips::TakeNotes()
{
 if(!M||!M->Freeform)return FString();
 const int32 Today=M->Freeform->Day();
 TArray<FString> Notes;
 for(FGiven& G:Tipped)
 {
  // Read on the air or not, by the second day the call-back has come in; nobody heard it in the truck, so it is on Earl's spike.
  if(G.Stage>=2||Today<G.Day+2)continue;
  const bool bWasRead=G.Stage==1;
  // TOWN-USE-20261123 (s47.townuse.TipNotePays): read with nobody listening, it was read all the same, and the station pays for it
  // (FS47FreeformSession::EarnOdd: inside the day's small change, as a tip heard in the truck)
  int32 Paid=-1;
  if(!bWasRead&&S47RadioTipsLocal::CVarNotePays.GetValueOnGameThread()!=0){Paid=M->Freeform->EarnOdd(TipPay,TEXT("1420 tip"));UE_LOG(LogTemp,Display,TEXT("S47: 1420 tip %s read with nobody listening: $%d with the note"),*G.Place,Paid);}
  Back(G);
  // Earl's own words, with the caller's inside them in single quotes; one paragraph a tip (S47TownUse frames them).
  // (what the cap let through, plainly: a smaller sum, or no envelope at all)
  const FString Pay=Paid>0?FString::Printf(TEXT(" $%d in the envelope for it."),Paid):FString();
  Notes.Add(FString::Printf(TEXT("%sSomebody called back, said '%s'%s"),bWasRead?TEXT(""):TEXT("Read your note on the air. "),*G.Back,*Pay));
 }
 // PLAN-CHECK-5 / P3: a confirmation nobody heard on the air, in writing (no voice)
 // (only after Earl's turns have had NoteAfter to take it on the air: the note never gets ahead of him)
 if(S47PointOut::On())for(FString Id;PopConfirm(ToConfirm,M->Freeform->Clock(),NoteAfter,Id);)
 {
  if(S47FieldOutcome::IsEarlId(Id)){Notes.Add(S47FieldOutcome::EarlNote(M,Id));SaidConfirm(Id,false);continue;} // FELT-0212 slice D
  const FS47Witness::FRec* R=Wit.Find(Id);
  Notes.Add(S47PointOut::LogText(R?R->Who:FString(TEXT("A caller on 1420")),R?TitleOf(R->PlaceId):FString(TEXT("somewhere out there")),false));
  SaidConfirm(Id,false);
 }
 return FString::Join(Notes,TEXT("\n\n"));
}

FString FS47RadioTips::DevNext()
{
 if(!M||!M->Freeform)return FString();
 for(FGiven& G:Tipped)
 {
  if(G.Stage==0){G.Stage=1;G.ReadDay=M->Freeform->Day()-1;const FString Air=OnAirLine(TitleOf(G.Place));UE_LOG(LogTemp,Display,TEXT("S47: 1420 tip %s read on the air (F10)"),*G.Place);return TEXT("EARL: ")+Air;}
  if(G.Stage==1){Back(G);return TEXT("CALLER: ")+G.Back;}
 }
 return FString();
}

// ---------- PLAN-CHECK-5 / P3: Earl confirms on 1420 (S47PointOut.h) ----------

bool FS47RadioTips::Confirm(const FString& StatementId)
{
 if(!S47PointOut::On()||StatementId.IsEmpty()||StatementId.Len()>32||ToConfirm.Num()>=MaxConfirm||ToConfirm.ContainsByPredicate([&StatementId](const FConfirm& X){return X.Id==StatementId;}))return false;
 if(M&&M->Freeform&&M->Freeform->HasFinding(TEXT("earl-confirmed.")+StatementId))return false;
 FConfirm Cf;Cf.Id=StatementId;Cf.At=M&&M->Freeform?M->Freeform->Clock():0.;ToConfirm.Add(Cf);
 UE_LOG(LogTemp,Display,TEXT("S47: 1420 statement %s backed up by a registered photograph: waiting for Earl"),*StatementId);
 if(M)M->RequestAutosave();
 return true;
}
bool FS47RadioTips::StepConfirm(FS47Station& Station)
{
 if(ToConfirm.IsEmpty()||!S47PointOut::On()||!M||!M->Story)return false;
 // Earl's recorded words only (OnAirText is the Night Line's rx_sheriff, exactly): no new line goes to a voice.
 TArray<FS47RadioLine> Lines;Lines.Add(FS47RadioLine(FString(S47PointOut::OnAirText()),TEXT("host")));
 if(!Station.Slot(Lines,M->Story->Clock()))return true; // Not its turn: it waits, and nothing else takes the turn meant for it.
 FString Id;if(PopConfirm(ToConfirm,TNumericLimits<double>::Max(),0.,Id))SaidConfirm(Id,true); // (copied off the queue first: nothing refers into it)
 return true;
}
bool FS47RadioTips::Withdraw(const FString& StatementId)
{
 return ToConfirm.RemoveAll([&StatementId](const FConfirm& X){return X.Id==StatementId;})>0;
}
bool FS47RadioTips::PopConfirm(TArray<FConfirm>& Queue,double Now,double MinWait,FString& OutId)
{
 const int32 At=Queue.IndexOfByPredicate([Now,MinWait](const FConfirm& Cf){return Now-Cf.At>=MinWait;});
 if(At==INDEX_NONE)return false;
 OutId=Queue[At].Id;Queue.RemoveAt(At);return true;
}
void FS47RadioTips::SaidConfirm(FString StatementId,bool bHeard)
{
 ++ConfirmedCount;
 // The next caller who points somewhere comes in Earl's next turn, and that turn is sooner.
 bTellNext=true;AmIn=FMath::Min(AmIn,S47PointOut::SoonerS);
 if(!M||!M->Freeform)return;
 // FELT-0212 slice D: the station's own documented night (S47FieldOutcome), in the same recorded words; its own toast and record.
 // (review S4, kept on purpose) It counts in ConfirmedCount above, so Earl reading the station's work raises the town's trust as a
 // caller he confirms does: TownTrust takes Confirmed() as one step at most, whatever the count, and Confirm refuses an id already said
 // ("earl-confirmed.<id>") or waiting, so each source or case is queued and said once and can raise it at most once.
 if(S47FieldOutcome::IsEarlId(StatementId)){S47FieldOutcome::EarlSaid(M,StatementId,bHeard);return;}
 const FS47Witness::FRec* R=Wit.Find(StatementId);
 const FString Who=R?R->Who:FString(TEXT("A caller on 1420")),Title=R?TitleOf(R->PlaceId):FString(TEXT("somewhere out there"));
 M->Freeform->RecordEvidence(TEXT("earl-confirmed.")+StatementId,S47PointOut::LogText(Who,Title,bHeard));
 if(bHeard&&M->UI)M->UI->Toast(S47PointOut::ToastText(Who,Title),8);
 UE_LOG(LogTemp,Display,TEXT("S47: 1420 Earl confirms statement %s (%s), town trust now %d"),*StatementId,bHeard?TEXT("on the air"):TEXT("in his note"),M->Freeform->TownTrust());
 M->RequestAutosave();
}
