#include "S47NightLine.h"
#include "S47TextCritic.h"
#include "S47Radio.h"
#include "S47Weather.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47HiveFieldManifest.h"
#include "S47Happenings.h"
#include "S47RadioTips.h"
#include "S47EventPlaces.h"
#include "S47Places.h"
#include "S47Ledger.h"
#include "Internationalization/Regex.h"

// The text filter every other voice on the air goes through (S47Happenings.cpp), and its compass words.
namespace S47Hap
{
 bool Clean(const FString& Text);
 FString Compass(double Az);
}

// Written for Socorro County in the spring of 1986: Earl, the people who call him, the town and its roads. Nobody real, no make of
// anything, no real song or singer (the records and their singers are made up), American spelling. NIGHT-RADIO-20261109.
namespace
{
 struct FPiece { const TCHAR* Id; const TCHAR* W1; const TCHAR* T1; const TCHAR* W2=nullptr; const TCHAR* T2=nullptr; const TCHAR* W3=nullptr; const TCHAR* T3=nullptr; };

 // Earl between the records. The first three are his recorded words, kept exactly so that his own voice says them.
 const FPiece EARL[]={
  {TEXT("rec_cold"),TEXT("host"),TEXT("Cold one out there. Thirty-eight on the bank sign, and the wind has laid down."),TEXT("host"),TEXT("Phones are open. If you are up anyway, you might as well talk to somebody.")},
  {TEXT("rec_crew"),TEXT("host"),TEXT("This one goes out to the night crew up at the observatory. Somebody has to listen to the sky.")},
  {TEXT("rec_comet"),TEXT("host"),TEXT("Halley's comet is low in the south this week. Get out past the last streetlight and give your eyes ten minutes.")},
  {TEXT("e01"),TEXT("host"),TEXT("My mother used to say nothing good happens after midnight. She never ran a radio station.")},
  {TEXT("e02"),TEXT("host"),TEXT("Somebody left a sack of green chile on the station steps tonight. No note. Whoever you are, thank you. They're hot ones.")},
  {TEXT("e03"),TEXT("host"),TEXT("Fella asked me why we play the same records every night. It's because we own the same records.")},
  {TEXT("e04"),TEXT("host"),TEXT("If you're on the county road tonight, dim your brights for the other fella. There's maybe three of you out there. Be nice to each other.")},
  {TEXT("e05"),TEXT("host"),TEXT("The coffee in here has been on the burner since six. It isn't coffee anymore. It's a decision.")},
  {TEXT("e06"),TEXT("host"),TEXT("Got a letter from a lady in Belen who says she can hear us on her stove. Ma'am, I don't know how, but welcome.")},
  {TEXT("e07"),TEXT("host"),TEXT("Quiet night. The phone's just sitting there like it's thinking something over.")},
  {TEXT("e08"),TEXT("host"),TEXT("The air conditioner in this studio quit in nineteen seventy-nine. Nobody misses it until about June.")},
  {TEXT("e09"),TEXT("host"),TEXT("For everybody working nights, at the gas station, the hospital in Socorro, out at the dishes: we see you. Well. We hear you.")},
  {TEXT("e10"),TEXT("host"),TEXT("My nephew wants me to play some of that new music. I told him we'll play it when it's old.")},
  {TEXT("e11"),TEXT("host"),TEXT("There's a moth in the studio the size of a silver dollar. He's been sitting on the microphone an hour. He's my producer now.")},
  {TEXT("e12"),TEXT("host"),TEXT("Somebody asked what I do between records. Mostly I listen to the transmitter hum and think about pie.")},
  {TEXT("e13"),TEXT("host"),TEXT("A word from the county: no burn barrels when the wind's up. The wind is always up. Use your judgment.")},
  {TEXT("e14"),TEXT("host"),TEXT("I want to thank the lady who calls every night just to say good night and hang up. Good night to you too.")},
  {TEXT("e15"),TEXT("host"),TEXT("We're the only thing on this end of the dial for a hundred miles. Some nights that feels like a lot to carry.")},
  {TEXT("e16"),TEXT("host"),TEXT("Out the studio window I can see the light on at the feed store and two stars. That's the view. I've had worse.")},
  {TEXT("e17"),TEXT("host"),TEXT("If your dog's barking at nothing, it's a skunk. If he isn't barking at all, let him in anyway.")},
  {TEXT("e18"),TEXT("host"),TEXT("A man came in today to ask if we take requests. We do. We just don't play them.")},
  {TEXT("e19"),TEXT("host"),TEXT("That's the end of my sandwich, and the end of my news. Back to the records.")},
  {TEXT("e20"),TEXT("host"),TEXT("My uncle says a radio station is a lighthouse for people in cars. He sells insurance, but he's right about that one.")},
  {TEXT("e21"),TEXT("host"),TEXT("If you hear static for a minute, that's not your set. That's the transmitter catching its breath. It's older than I am.")},
  {TEXT("e22"),TEXT("host"),TEXT("Somebody's got a cow bawling down by the river and it carries all the way into town. Somebody go see what she wants.")},
  {TEXT("e23"),TEXT("host"),TEXT("Spring in Socorro County: you can get sunburned and frostbit the same day. I have.")},
  {TEXT("e24"),TEXT("host"),TEXT("Lost and found: one brown work glove, left hand, at the Mesa. If you've got the right one, you know where the left one is.")},
  {TEXT("e26"),TEXT("host"),TEXT("It's Earl on the Night Line. If you saw a light, tell me what it went behind. A light by itself could be anywhere.")},
  {TEXT("e27"),TEXT("host"),TEXT("Open phones tonight. Please turn down the radio before you start. If I hear myself ask you twice, I start to think the first time was my fault.")},
  {TEXT("e28"),TEXT("host"),TEXT("A fellow sent me three pages about a noise and forgot to say where he was standing. I've got a map here, sir. Call me and we'll start with that.")},
  {TEXT("e29"),TEXT("host"),TEXT("If you and your neighbor saw the same thing, call separately. Tell me what you remember before you find out what she remembers.")},
  {TEXT("e30"),TEXT("host"),TEXT("A woman wrote to ask if she has to use her name. No, ma'am. But tell us if you saw it yourself or if somebody told you.")},
  {TEXT("e31"),TEXT("host"),TEXT("You can call this station and change your mind. I don't mind if you come back with a shorter story.")},
  {TEXT("e25"),TEXT("host"),TEXT("Long night yet, folks. Put the kettle on.")},
  // RADIO-CONTENT-20261118 (Tom: «er innholdet på radio litt tynt»): more of Earl between the records.
  {TEXT("e32"),TEXT("host"),TEXT("Ray came by to look at the transmitter tonight. He patted it twice and went home. That's the whole maintenance program.")},
  {TEXT("e33"),TEXT("host"),TEXT("If you just tuned in, nothing has happened yet. I'll let you know.")},
  {TEXT("e34"),TEXT("host"),TEXT("The bank sign has the time wrong again. If you set your watch by it, you're about six minutes into tomorrow.")},
  {TEXT("e35"),TEXT("host"),TEXT("I've been doing this show twelve years. The phone still makes me jump when it rings.")},
  {TEXT("e36"),TEXT("host"),TEXT("A lady asked me what I look like. I said like a man who talks on the radio at night. She said that's what she was afraid of.")},
  {TEXT("e37"),TEXT("host"),TEXT("If your screen door is banging tonight, it's not ghosts. It's the latch. Fix the latch.")},
  {TEXT("e38"),TEXT("host"),TEXT("I keep a pencil behind my ear and another one in the drawer for when I lose the first one. I have not seen either one since nine.")},
  {TEXT("e39"),TEXT("host"),TEXT("Somebody's dog got into the studio this evening through the back door. Nice dog. He listened to two records and left. Better than most.")},
  {TEXT("e40"),TEXT("host"),TEXT("To the truckers rolling through on sixty: we're the little station with the big tower on the hill. Wave when you go by. I can't see you, but wave.")},
  {TEXT("e41"),TEXT("host"),TEXT("I put the porch light on at the station every night. Nobody visits. It just seems right.")},
  {TEXT("e42"),TEXT("host"),TEXT("My mother called. She doesn't listen, she just likes to know I'm still at it. I am, Mother.")},
  {TEXT("e43"),TEXT("host"),TEXT("The man who reads the meters for the co-op says this station uses more power than the school. I believe it. The school goes home at three.")},
  {TEXT("e44"),TEXT("host"),TEXT("If you're out on the mesa tonight with a telescope, I'm jealous. Tell me what you see, if it's something you can say on the radio.")},
  {TEXT("e45"),TEXT("host"),TEXT("I counted the records on the shelf tonight. Thirty. Same as last week. Nobody's stealing them, which tells you something about the records.")},
  {TEXT("e46"),TEXT("host"),TEXT("Somebody up at the dishes used to call around three with a request. Always the same slow one. Haven't heard from him in a while. The line's still open.")},
  {TEXT("e62"),TEXT("host"),TEXT("You know you live in Caliche when there's dust on the windowsill an hour after you wiped it.")},
  {TEXT("e48"),TEXT("host"),TEXT("I don't do the news. The news is in Albuquerque. Out here we do the weather and whose cows are out.")},
  {TEXT("e49"),TEXT("host"),TEXT("Somebody asked if I'm lonely in here. I've got the board, the phone and the moth. It's a full house.")},
  {TEXT("e50"),TEXT("host"),TEXT("For the man at the gravel pit who keeps his radio on the dash all night: you're the reason I don't play the same record three times.")},
  {TEXT("e51"),TEXT("host"),TEXT("My uncle says if you leave a radio on in an empty house, the house knows somebody cares. He also says a lot of other things.")},
  {TEXT("e52"),TEXT("host"),TEXT("The tower light on the hill is red, it blinks, and it's supposed to. If it ever stops, call me. If it turns green, call somebody else.")},
  {TEXT("e53"),TEXT("host"),TEXT("I had pie for supper. Just pie. Nobody here to tell me different.")},
  {TEXT("e54"),TEXT("host"),TEXT("Here's a tip for the night drivers. Roll the window down a crack. The night air keeps you honest.")},
  {TEXT("e55"),TEXT("host"),TEXT("Some of you write in and say this station comes in better after midnight. That's not the station. That's everybody else going to bed.")},
  {TEXT("e56"),TEXT("host"),TEXT("If you're up with a sick kid tonight, I'm sorry. Put the radio low. Records don't mind being quiet.")},
  {TEXT("e57"),TEXT("host"),TEXT("The light at the feed store just went off. That's the second-to-last light in Caliche. Guess whose is the last.")},
  {TEXT("e58"),TEXT("host"),TEXT("A note on the station door this evening said Earl, play something happy. No name. I'll do my best, whoever you are.")},
  {TEXT("e59"),TEXT("host"),TEXT("When I started here, the man before me left one piece of advice in the drawer. Don't read a letter out loud till you've read it once to yourself.")},
  {TEXT("e60"),TEXT("host"),TEXT("I can hear the train out past the river tonight. It sounds like it's thinking about stopping. It never does.")},
  {TEXT("e61"),TEXT("host"),TEXT("That's my second pot of coffee, folks. If I start talking fast, that's why. If I stop talking altogether, that's also why.")},
 };
 // CRIT9: the two recorded lines that say what the night is like play only on a night that is so (the weather in the same hour says
 // the rest); on any other night their slot gets these written ones instead, once each where the recording would have been.
 const FPiece EARL_MILD={TEXT("e_mild"),TEXT("host"),TEXT("Not a bad night out there for the time of year. Phones are open. If you are up anyway, you might as well talk to somebody.")};
 const FPiece EARL_CLOUD={TEXT("e_cloud"),TEXT("host"),TEXT("Halley's comet is up there somewhere this week, low in the south, behind all that cloud. Try again tomorrow night.")};
 // REAL-1986-20261108: the comet's slot on a night past its real days (S47LedgerText::RealSayable, the paper's own gate).
 const FPiece EARL_LATE={TEXT("e_late"),TEXT("host"),TEXT("The almanac says the nights get shorter from here on. It doesn't feel like it from in here.")};

 // Callers who cannot sleep, and what Earl says back.
 const FPiece SLEEPLESS[]={
  {TEXT("c01"),TEXT("woman"),TEXT("Earl, I can't sleep, so I'm ironing. I've ironed everything in the house. I ironed a dish towel."),TEXT("host"),TEXT("Iron mine next. I'll leave them on your step.")},
  {TEXT("c02"),TEXT("man"),TEXT("I drive the milk truck out of Socorro. I go on at four, so I don't see the point of going to bed."),TEXT("host"),TEXT("Drive careful, and say hello to the cows.")},
  {TEXT("c03"),TEXT("old"),TEXT("My wife's been gone two years, and the house is too quiet without the radio. That's all. Thank you for being on."),TEXT("host"),TEXT("We're here till four, sir. Every night.")},
  {TEXT("c04"),TEXT("woman"),TEXT("The baby's teething. We're walking the floor. Could you play something slow?"),TEXT("host"),TEXT("Next one's slow. Next three, if you need them.")},
  {TEXT("c05"),TEXT("man"),TEXT("Earl, settle a bet. Is the Rio Salado a river or a creek?"),TEXT("host"),TEXT("It's whatever it is that week. Go to bed, both of you.")},
  {TEXT("c06"),TEXT("woman"),TEXT("I work the desk at the motel. Nobody's checked in since supper. I've done the crossword twice."),TEXT("host"),TEXT("Do it in pen the third time. Keeps it interesting.")},
  {TEXT("c07"),TEXT("old"),TEXT("The doctor says it's my age that keeps me up. I told him I'm the same age I always was."),TEXT("host"),TEXT("That's the spirit.")},
  {TEXT("c08"),TEXT("man"),TEXT("Just got off at the gravel pit. Nobody up at home, so I'm calling you."),TEXT("host"),TEXT("Glad you did. Go eat something.")},
  {TEXT("c09"),TEXT("woman"),TEXT("My husband snores like a stock trailer on a washboard road. I'm out in the kitchen with you."),TEXT("host"),TEXT("Kitchen's the best room in any house anyhow.")},
  {TEXT("c10"),TEXT("man"),TEXT("I can never sleep before a sale. Taking forty head to the barn in the morning."),TEXT("host"),TEXT("Good luck to you, and good prices.")},
  {TEXT("c11"),TEXT("woman"),TEXT("My daughter's at college in Las Cruces and she hasn't called all week. Is that normal?"),TEXT("host"),TEXT("She'll call Sunday wanting money, ma'am. That's normal.")},
  {TEXT("c12"),TEXT("old"),TEXT("I listen every night on a set I built myself in nineteen fifty-two. Still works. Just wanted you to know."),TEXT("host"),TEXT("Works better than ours, I'd bet.")},
  {TEXT("c13"),TEXT("man"),TEXT("I'm parked at the Y with my rig, and the little TV in the sleeper only gets snow out here. You're the only one awake."),TEXT("host"),TEXT("Then keep me company, and I'll keep you company.")},
  {TEXT("c14"),TEXT("woman"),TEXT("I'm up baking for a funeral tomorrow. Fourteen pies. I wanted to hear somebody's voice."),TEXT("host"),TEXT("I'm sorry for your loss, ma'am. Fourteen pies is a lot of love.")},
  {TEXT("c15"),TEXT("man"),TEXT("My wife's having the baby at the hospital in Socorro, and they sent me out for coffee. I'm calling you instead."),TEXT("host"),TEXT("Go back in there. Right now. Call us with a name.")},
  {TEXT("c16"),TEXT("old"),TEXT("I drove a school bus in this county for thirty-one years. I still wake up at a quarter to six."),TEXT("host"),TEXT("Then you've got some sleeping to catch up on, sir.")},
  {TEXT("c17"),TEXT("woman"),TEXT("Earl, is there a word for being tired and not sleepy at the same time?"),TEXT("host"),TEXT("Yes, ma'am. Radio.")},
  {TEXT("c18"),TEXT("man"),TEXT("The wind took my shed roof off this afternoon. I'm sitting up with a flashlight waiting for it to come back."),TEXT("host"),TEXT("If it comes back, call us. That'd be news.")},
  {TEXT("c19"),TEXT("woman"),TEXT("I'm a nurse on the night ward. I've got ten minutes of break, and I spent it calling you."),TEXT("host"),TEXT("Ten minutes well spent. Back to work.")},
  {TEXT("c20"),TEXT("old"),TEXT("My knees say rain's coming. They've been wrong since nineteen sixty-one, but I keep listening."),TEXT("host"),TEXT("That's loyal of you.")},
  {TEXT("c21"),TEXT("man"),TEXT("I'm a welder on swing shift. I eat my supper at midnight, like everybody else eats breakfast."),TEXT("host"),TEXT("Supper at midnight sounds about right in here too.")},
  {TEXT("c22"),TEXT("woman"),TEXT("The kids are asleep and the dishes are done, and it's the first quiet I've had all week. I don't want to waste it sleeping."),TEXT("host"),TEXT("Then don't. We'll be quiet with you.")},
  {TEXT("c23"),TEXT("man"),TEXT("I'm studying for my contractor's license, and the words have quit making sense. Say something normal."),TEXT("host"),TEXT("Corn's up a nickel at the feed store. That normal enough?")},
  {TEXT("c24"),TEXT("old"),TEXT("I don't hear so good, so I put the radio on the pillow. If you hear snoring, it's me."),TEXT("host"),TEXT("Sleep well, sir.")},
  {TEXT("c25"),TEXT("woman"),TEXT("Our cow had her calf this evening. Heifer. We named her after you."),TEXT("host"),TEXT("Well. That's the nicest thing anybody's done for me in a while.")},
  {TEXT("c26"),TEXT("man"),TEXT("I teach at the high school, and I've got thirty papers on the Louisiana Purchase to grade. Talk me through it."),TEXT("host"),TEXT("Grade them easy. It was a long time ago.")},
  {TEXT("c27"),TEXT("woman"),TEXT("I sit up for my husband. He drives the bread route and gets home late. I like knowing somebody else is up."),TEXT("host"),TEXT("Somebody is. Tell him to drive careful.")},
  {TEXT("c28"),TEXT("old"),TEXT("My brother and I haven't spoken in nine years. I thought about calling him tonight. I called you instead."),TEXT("host"),TEXT("Call him tomorrow. In the daytime. That's when it works.")},
  // RADIO-CONTENT-20261118: ranchers, truckers, the night ward, and kids who ought to be asleep.
  {TEXT("c29"),TEXT("man"),TEXT("I'm calling from the pay phone at the truck stop. Hauling onions to Amarillo. Just wanted to hear a voice that wasn't the CB."),TEXT("host"),TEXT("Glad to oblige. Mind the wind on the flats.")},
  {TEXT("c30"),TEXT("boy"),TEXT("Hi, Earl. My mom's asleep. Can you say my name on the radio? It's Tony."),TEXT("host"),TEXT("Hello, Tony. Now go to bed before your mom hears me say it.")},
  {TEXT("c31"),TEXT("woman"),TEXT("It's the night nurse again at the clinic. We've got one patient and he's asleep, and the floor polisher is louder than he is."),TEXT("host"),TEXT("Then you've got the quietest job in the county tonight. Enjoy it.")},
  {TEXT("c32"),TEXT("old"),TEXT("I've been checking heifers all night. First calf heifers, you can't trust them. I'm in the barn with a lantern and your station."),TEXT("host"),TEXT("Good luck, sir. Call us when she's had it.")},
  {TEXT("c33"),TEXT("boy"),TEXT("Earl, is it true the radio waves go out into space forever?"),TEXT("host"),TEXT("That's what they tell me, son. So say something nice. Then go to sleep.")},
  {TEXT("c34"),TEXT("man"),TEXT("I drive the propane truck. I've got a delivery at six in Datil and I'm sitting in the yard waiting for the coffee to kick in."),TEXT("host"),TEXT("It never does. You just get used to it.")},
  {TEXT("c35"),TEXT("woman"),TEXT("I run the laundromat. I'm in there folding other people's sheets at midnight because nobody came for them. Is that strange?"),TEXT("host"),TEXT("It's kind, is what it is.")},
  {TEXT("c36"),TEXT("old"),TEXT("Earl, I had the radio on and fell asleep in the chair, and I dreamed you were reading the cattle prices. Were you?"),TEXT("host"),TEXT("No, sir. But that's not a bad idea.")},
  {TEXT("c37"),TEXT("boy"),TEXT("My sister and me are under the covers with a flashlight. She says you're not real. Are you real?"),TEXT("host"),TEXT("Real as your sister. Lights out, both of you.")},
  {TEXT("c38"),TEXT("man"),TEXT("I'm on the night crew for the highway department. We're patching the grade, and the foreman says I can call in one request. I don't have one. I just wanted to call."),TEXT("host"),TEXT("That counts. Tell the foreman thanks.")},
  {TEXT("c39"),TEXT("woman"),TEXT("I'm sitting up with my mother. She's ninety-one and she wanted to hear the waltzes. Do you have any more waltzes?"),TEXT("host"),TEXT("We've got a few. The next one's for her.")},
  {TEXT("c40"),TEXT("man"),TEXT("I've got sheep in the pen and a coyote on the hill and a rifle on my knees. I'm not going to shoot anything. I just like having the radio on."),TEXT("host"),TEXT("We'll keep you company. The coyote's on his own.")},
  {TEXT("c41"),TEXT("boy"),TEXT("Earl, my dog had puppies in the closet. Six. Mom doesn't know yet."),TEXT("host"),TEXT("She will by morning, son. Six is hard to hide.")},
  {TEXT("c42"),TEXT("old"),TEXT("When I was young we danced at the grange till two and drove home with no lights. Nobody else on the road then. Nobody now, either."),TEXT("host"),TEXT("Some things hold, sir.")},
  {TEXT("c43"),TEXT("woman"),TEXT("My husband's on the rig down in Texas and he calls Sundays. It's Tuesday. I just like knowing somebody's talking."),TEXT("host"),TEXT("Somebody is, ma'am. All night.")},
  {TEXT("c44"),TEXT("man"),TEXT("Earl, I'm a deputy, off duty, and I can't sleep after a shift. Don't say my name."),TEXT("host"),TEXT("I won't. Go get some rest. You earned it.")},
  {TEXT("c45"),TEXT("woman"),TEXT("I'm the cook at the Mesa. I start the biscuits at four, so there's no point going to bed. Tell everybody the gravy's good tomorrow."),TEXT("host"),TEXT("You heard her, folks. Gravy's good tomorrow.")},
  {TEXT("c46"),TEXT("boy"),TEXT("I'm supposed to be asleep, but there's a test tomorrow on the state capitals. What's the capital of Nevada?"),TEXT("host"),TEXT("Carson City. Now you've got one. Go to sleep for the rest.")},
  {TEXT("c59"),TEXT("old"),TEXT("I've been married fifty-one years tonight. She's asleep. I'm too happy to sleep. That's all I called to say."),TEXT("host"),TEXT("Congratulations to you both, sir. That's a good call.")},
  {TEXT("c48"),TEXT("man"),TEXT("I've got a flat on sixty and I walked to the pay phone. Nobody I know is awake but you. I'm not asking for anything."),TEXT("host"),TEXT("If anybody's headed west with a jack, the man at the pay phone could use a hand.")},
  {TEXT("c49"),TEXT("woman"),TEXT("I'm a night clerk at the motel in Socorro. A man checked in tonight and asked for a room where he couldn't hear the highway. We don't have one."),TEXT("host"),TEXT("Nobody does, out here. Give him a radio.")},
  {TEXT("c50"),TEXT("man"),TEXT("I just finished fixing a windmill by headlights. It's turning now. Took me since supper."),TEXT("host"),TEXT("Good work. Go home and wash your hands.")},
  {TEXT("c51"),TEXT("boy"),TEXT("Earl, my grandpa says you used to be younger. Is that true?"),TEXT("host"),TEXT("It is. Tell him I said hello, and tell him so was he.")},
  {TEXT("c52"),TEXT("woman"),TEXT("I drive the night ambulance out of Socorro. Nothing so far tonight, knock on wood. I'm knocking on the dashboard."),TEXT("host"),TEXT("Keep knocking, ma'am. We'll keep playing.")},
  {TEXT("c53"),TEXT("old"),TEXT("My hens quit laying. My wife says it's the moon. I say it's the hens. What do you say?"),TEXT("host"),TEXT("I say I'm staying out of it.")},
  {TEXT("c54"),TEXT("man"),TEXT("I'm the one who drives the mail truck out to the ranches. If anybody's waiting on a check, it's coming Thursday. Don't call the post office."),TEXT("host"),TEXT("Thursday, folks. Leave the post office alone.")},
  {TEXT("c55"),TEXT("woman"),TEXT("I'm painting my kitchen at one in the morning. It's yellow. I don't know why I picked yellow."),TEXT("host"),TEXT("Yellow's good in the morning. You'll see.")},
  {TEXT("c56"),TEXT("boy"),TEXT("Earl, there's a bug on my window as big as my hand. Is it going to get in?"),TEXT("host"),TEXT("Not if the window's shut, son. Leave him be. He's looking at your light.")},
  {TEXT("c57"),TEXT("man"),TEXT("I'm parked at the rest stop with a load of hay. There's a lady in the next truck with a parakeet. It's whistling along with your records."),TEXT("host"),TEXT("Tell the bird thank you. It's the first fan mail this week.")},
  {TEXT("c58"),TEXT("old"),TEXT("I keep a notebook of every record you play. Twelve years. You've played the porch light one more than any other."),TEXT("host"),TEXT("I believe you, sir. I'm a little ashamed, but I believe you.")},
 };

 // Before midnight (Hint): what anybody could explain away, and Earl does. The first is a recorded caller and Earl's recorded answer.
 const FPiece STRANGE_HINT[]={
  {TEXT("rec_dolores"),TEXT("woman"),TEXT("Earl, it's Dolores out on the Hondo road. The lights are back over the mesa. Same as last fall."),TEXT("host"),TEXT("Dolores, I believe you. Now turn the porch light off and go to bed.")},
  {TEXT("h01"),TEXT("man"),TEXT("There's a light sitting on the ridge west of town, and it hasn't moved in an hour. Somebody tell me it's a radio tower."),TEXT("host"),TEXT("It's a radio tower. Probably.")},
  {TEXT("h02"),TEXT("woman"),TEXT("My television's had a hum on channel seven all evening. Like a tuning fork. Anybody else?"),TEXT("host"),TEXT("Wind on the antenna, I'd guess.")},
  {TEXT("h03"),TEXT("old"),TEXT("The well pump came on by itself tonight. Twice. Nobody running any water."),TEXT("host"),TEXT("Pressure switch. They get tired, same as us.")},
  {TEXT("h04"),TEXT("man"),TEXT("Saw a light go across slow over the Magdalenas, and then it just quit. No sound at all."),TEXT("host"),TEXT("Satellites do that. Or so I'm told.")},
  {TEXT("h05"),TEXT("woman"),TEXT("The dog won't go out tonight. Sat at the door with his ears down, then went and lay under the bed."),TEXT("host"),TEXT("Some nights they just don't want to. Usually it's a bath coming.")},
  {TEXT("h06"),TEXT("man"),TEXT("Anybody else's radio squeal for a second about an hour ago? Not you, Earl. The whole set."),TEXT("host"),TEXT("Sunspots, they tell me. They tell me a lot of things.")},
  {TEXT("h07"),TEXT("old"),TEXT("There's a hum out by the stock tank. Low. You feel it more than you hear it. Three nights now."),TEXT("host"),TEXT("Could be the power line. Could be the windmill.")},
  {TEXT("h08"),TEXT("woman"),TEXT("My kitchen clock and my wristwatch have been five minutes apart since supper. They never were before."),TEXT("host"),TEXT("Pick the one you like better.")},
  {TEXT("h09"),TEXT("man"),TEXT("Coming back from Socorro my headlights flickered the whole way past the dishes. The battery's new."),TEXT("host"),TEXT("Bad ground. It's always a bad ground.")},
  {TEXT("h10"),TEXT("woman"),TEXT("The coyotes all started up at once tonight and quit all at once. Like somebody turned them off."),TEXT("host"),TEXT("They do that. Mostly.")},
  {TEXT("h11"),TEXT("old"),TEXT("Little green light down in the arroyo a while ago. Kids with a flashlight, I'd guess. Didn't hear any kids."),TEXT("host"),TEXT("Kids are quiet when they're up to something.")},
  {TEXT("h12"),TEXT("man"),TEXT("There's a smell like a struck match all down the county road tonight. No fire anywhere I can see."),TEXT("host"),TEXT("Somebody burning trash where they shouldn't. Call the fire department if you see smoke.")},
  {TEXT("h13"),TEXT("woman"),TEXT("The porch light keeps going dim and coming back. The kitchen light doesn't."),TEXT("host"),TEXT("Bulb's going. Or the co-op's tired.")},
  // N1110 (Caliche history, approved by Tom 10 November): a grandmother's rule, the cave under Main Street, the motel's register card.
  {TEXT("h14"),TEXT("woman"),TEXT("Earl, my grandmother told me never to wave at the lights. I waved at one tonight. Just a little. I'd like to know if anybody else ever did that, and what happened. No, I'm fine. I'm just asking."),TEXT("host"),TEXT("Your grandmother was a wise woman. You're fine. Just don't make a habit of it.")},
  {TEXT("h15"),TEXT("man"),TEXT("Earl, the Breather was going the wrong way this evening. I felt it come up through the grate on Main Street. Cold as a cellar. I went home and turned the porch light off."),TEXT("host"),TEXT("Caves do that when the weather changes. Porch light was a good idea anyway.")},
  {TEXT("h16"),TEXT("woman"),TEXT("Earl, I'm calling from the motel. I've got the register card here, and it has a box that says Lights, with a question mark. Do I check it if I'm not sure?"),TEXT("host"),TEXT("Check it. Everybody does. Then get some sleep.")},
  {TEXT("h_tower"),TEXT("woman"),TEXT("I heard two knocks at San Isidro. My sister was in the church and says she heard one."),TEXT("host"),TEXT("Where were you standing?"),TEXT("woman"),TEXT("Behind the wall. The second one sounded like it was on my side.")},
  {TEXT("h_plaza"),TEXT("man"),TEXT("There was a moving patch on the back wall at the Plaza. I thought it was the picture getting out through a door."),TEXT("host"),TEXT("Was the door open?"),TEXT("man"),TEXT("I went over and looked. It was shut. That's why I called.")},
  {TEXT("h_meter"),TEXT("old"),TEXT("Three porch lights in the trailer park came on right down the row. I used to read the meters there."),TEXT("host"),TEXT("Same circuit?"),TEXT("old"),TEXT("First two, yes. The last place had its meter pulled.")},
  // RADIO-CONTENT-20261118: more that anybody could explain away.
  {TEXT("h17"),TEXT("man"),TEXT("Earl, my CB's been picking up somebody counting. Just numbers, slow, in a flat voice. No call sign."),TEXT("host"),TEXT("Kid with a new set, I'd bet. They count to see if it works.")},
  {TEXT("h18"),TEXT("woman"),TEXT("The cattle guard by our gate rang tonight like somebody drove over it. Nobody did. I was looking right at it."),TEXT("host"),TEXT("Iron talks when the air cools off. It does that at night.")},
  {TEXT("h19"),TEXT("old"),TEXT("The birds went up out of the salt cedar all at once at sundown. Hundreds. Circled twice and came back down."),TEXT("host"),TEXT("Hawk, probably. You'd circle too.")},
  {TEXT("h20"),TEXT("man"),TEXT("Every streetlight on Main blinked at the same time just now. Just once. Did the station lose power?"),TEXT("host"),TEXT("Not us. Co-op switching something, I'd guess.")},
  {TEXT("h21"),TEXT("woman"),TEXT("My son's model airplane radio is buzzing in his closet. It's not even turned on. The switch is off. I checked."),TEXT("host"),TEXT("Take the battery out, ma'am. Batteries do funny things.")},
  {TEXT("h22"),TEXT("old"),TEXT("There's a glow over the ridge to the north like a town. There isn't any town up there."),TEXT("host"),TEXT("Somebody's yard light on the far side, I'd say. It carries on a clear night.")},
  {TEXT("h23"),TEXT("man"),TEXT("My compass on the dash has been pointing at the mesa all evening, whichever way I drive."),TEXT("host"),TEXT("Dash compasses. They point wherever the radio speaker tells them.")},
  {TEXT("h24"),TEXT("woman"),TEXT("The phone rang three times tonight and nobody was on it. Just a sort of wind sound."),TEXT("host"),TEXT("Lines cross out here in the wind. Happens to us too.")},
  {TEXT("h25"),TEXT("old"),TEXT("I found the gate chain wrapped the other way round this evening. I've wrapped it the same way forty years. Nobody's been out there."),TEXT("host"),TEXT("Neighbor's kid closing up for you, could be.")},
  {TEXT("h26"),TEXT("man"),TEXT("Earl, the frogs in the ditch all quit at once. Then the crickets. Then it was just my engine."),TEXT("host"),TEXT("Your engine scared them. It'd scare me.")},
  {TEXT("h27"),TEXT("woman"),TEXT("My kitchen radio picked you up and then for a second it was a man reading off a list. Times and degrees. Then you came back."),TEXT("host"),TEXT("Some airport, I'd guess. They talk all night.")},
  {TEXT("h28"),TEXT("old"),TEXT("The horses have been standing nose to tail in a line by the fence all evening, all of them looking one way."),TEXT("host"),TEXT("Wind, sir. They put their backs to it.")},
  {TEXT("h29"),TEXT("man"),TEXT("There's a spot on the county road where my radio goes quiet. Not static. Quiet. About a hundred yards, and then you come back."),TEXT("host"),TEXT("Low spot. Radio doesn't like a low spot.")},
  {TEXT("h30"),TEXT("woman"),TEXT("I heard somebody whistling outside, a little tune, three notes, over and over. When I opened the door it stopped."),TEXT("host"),TEXT("Mockingbird, ma'am. They pick up anything.")},
 };

 // Midnight to two (Glimpse): a figure or a light a long way off, gone when anybody looks again. Never near, never touched. The
 // first is recorded; it says "since one", so it comes in the hour from one.
 const FPiece STRANGE_GLIMPSE[]={
  {TEXT("rec_dog"),TEXT("man"),TEXT("My dog won't come out from under the trailer. He's been under there since one."),TEXT("host"),TEXT("Smart dog.")},
  {TEXT("g01"),TEXT("man"),TEXT("Coming home on sixty I saw somebody standing way out on the flat, past the fence line. Just standing. No car. I didn't stop."),TEXT("host"),TEXT("Rancher checking water, probably. Probably.")},
  {TEXT("g02"),TEXT("woman"),TEXT("Something tall crossed the road way up ahead of me in the high beams. Too tall for an elk. It was gone when I got there."),TEXT("host"),TEXT("Elk get big out here, ma'am.")},
  {TEXT("g03"),TEXT("old"),TEXT("Somebody's walking the ridge line with no light. I can see him against the sky. He's been walking a good while."),TEXT("host"),TEXT("The sheriff's number is in the front of your phone book, sir.")},
  {TEXT("g04"),TEXT("man"),TEXT("Pulled over to stretch at the turnout, and there was something out by the windmill, a long way off. It didn't move, and neither did I."),TEXT("host"),TEXT("Then you both did the right thing.")},
  {TEXT("g05"),TEXT("woman"),TEXT("My boy says there was a man way out past the corral, by the far fence. Thin, he says. When I looked there wasn't anybody."),TEXT("host"),TEXT("Kids see things at night. Lock the door anyway.")},
  {TEXT("g06"),TEXT("man"),TEXT("Something low ran across the road way up ahead of me on all fours. Not a dog. Moved wrong for a dog."),TEXT("host"),TEXT("Badger, could be. They're bigger than you'd think.")},
  {TEXT("g07"),TEXT("old"),TEXT("There's a light way out on the playa that goes on and off, slow. Like something breathing."),TEXT("host"),TEXT("Somebody's lantern, sir.")},
  {TEXT("g08"),TEXT("woman"),TEXT("There was a figure at the edge of my lights by the mile marker. I looked again and it was a fence post. I'm almost sure it was a fence post."),TEXT("host"),TEXT("Most things are fence posts.")},
  {TEXT("g09"),TEXT("man"),TEXT("Something's standing out in the stock tank, way out, up to its knees. Hasn't moved in twenty minutes. I've got the binoculars on it from the porch."),TEXT("host"),TEXT("Stay on the porch.")},
  {TEXT("g10"),TEXT("old"),TEXT("All week the cattle have faced the same way at night. Tonight they're all facing my house."),TEXT("host"),TEXT("Maybe they want breakfast.")},
  {TEXT("g11"),TEXT("woman"),TEXT("Somebody was standing way out in the middle of the alfalfa with his arms down at his sides. Too far to see a face. I flashed the porch light and he was gone."),TEXT("host"),TEXT("Leave the light on tonight.")},
  {TEXT("g12"),TEXT("man"),TEXT("Way out east there's a row of little lights, low down, like a road where there isn't any road."),TEXT("host"),TEXT("Highway crew working nights, could be.")},
  {TEXT("g13"),TEXT("woman"),TEXT("The neighbor's horses are bunched up tight in the corner of the pasture, all looking at the hill. I can't see what at."),TEXT("host"),TEXT("Horses know things. Close your curtains.")},
  {TEXT("g_mine"),TEXT("man"),TEXT("I saw a blue speck over Esperanza. It went down behind the tipple and I waited for it to come out the other side."),TEXT("host"),TEXT("How long did you wait?"),TEXT("man"),TEXT("Till the truck behind me honked. I never saw it come out.")},
  {TEXT("g_rim"),TEXT("woman"),TEXT("My husband saw it above the ridge. I saw it below the ridge. We were both at the sink."),TEXT("host"),TEXT("Were you looking through the same pane?"),TEXT("woman"),TEXT("No. His had the porch light in it. I suppose I ought to ask him again.")},
  {TEXT("g_wash"),TEXT("old"),TEXT("A little light went down the wash against the water. I could see it through the rails of the bridge."),TEXT("host"),TEXT("Any sound apart from the water?"),TEXT("old"),TEXT("One loose rail rattled. It quit when the light went under.")},
  // RADIO-CONTENT-20261118: more of what stands a long way off and is gone when anybody looks again.
  {TEXT("g14"),TEXT("man"),TEXT("I'm on the grade above the flats. There's a light way down there, walking pace, going nowhere near any road."),TEXT("host"),TEXT("Somebody looking for a cow, sir. Keep driving.")},
  {TEXT("g15"),TEXT("woman"),TEXT("From the kitchen window I can see somebody standing on the far rim, against the sky. Very tall, or very far."),TEXT("host"),TEXT("Far, I'd say. Pull the curtain.")},
  {TEXT("g16"),TEXT("old"),TEXT("There's a light by the old windmill on the Baca lease, low to the ground, and it goes out every time a car comes by on the road."),TEXT("host"),TEXT("Somebody who doesn't want to be seen, then. Let them be.")},
  {TEXT("g17"),TEXT("man"),TEXT("Something stood up in the middle of the road a quarter mile ahead of me. Stood up, like it had been lying down. Then it went off into the dark."),TEXT("host"),TEXT("A calf getting up, I'd bet. Go slow through there.")},
  {TEXT("g18"),TEXT("woman"),TEXT("There are two lights out on the flat, a long way apart. When one goes off, the other comes on. They've been doing it for half an hour."),TEXT("host"),TEXT("Two ranchers with flashlights, ma'am. Signaling each other.")},
  {TEXT("g19"),TEXT("old"),TEXT("Somebody's sitting on the stock tank out past my south fence. I can see the shape of him against the water. He's been there since I came out for wood."),TEXT("host"),TEXT("Bring the wood in and stay in, sir.")},
  {TEXT("g20"),TEXT("man"),TEXT("I'm at the turnout by the cattle pens. There's a shape up on the ridge that wasn't there when I pulled in. It's the size of a man. It hasn't moved."),TEXT("host"),TEXT("Then you move, son. Get on home.")},
  {TEXT("g21"),TEXT("woman"),TEXT("Way out past the alfalfa there's a light the color of a TV left on in a dark room. Blue. It's sitting on the ground."),TEXT("host"),TEXT("Somebody's camper, maybe. Leave it alone tonight.")},
  {TEXT("g22"),TEXT("man"),TEXT("I passed somebody walking the shoulder way out past the Y, facing away from me. When I looked in the mirror there wasn't anybody."),TEXT("host"),TEXT("Mirrors are no good at night. Neither am I.")},
  {TEXT("g23"),TEXT("old"),TEXT("The coyotes are singing on the far hill, and there's one voice in there that isn't a coyote. Lower. It quits when they quit."),TEXT("host"),TEXT("An old dog in with them, sir. It happens.")},
 };

 // From two (Full): what came close. Earl stops joking. The first is recorded; it is about a little after two.
 const FPiece STRANGE_FULL[]={
  {TEXT("rec_tv"),TEXT("man"),TEXT("Anybody else lose the TV a little after two? Just a hum, most of a minute. Then it came back."),TEXT("host"),TEXT("We lost the transmitter about then. Needle went to nothing for most of a minute. Ray, if you are listening, that one is yours.")},
  {TEXT("f01"),TEXT("woman"),TEXT("Earl, there's a light in my yard so bright I can read the clock by it, and there's no sound. None. The dog isn't even barking."),TEXT("host"),TEXT("Ma'am, stay inside. Stay on the line with me.")},
  {TEXT("f02"),TEXT("man"),TEXT("My brother went out to the truck for his cigarettes at midnight and came back in at two. He says he was gone five minutes."),TEXT("host"),TEXT("Is he all right?"),TEXT("man"),TEXT("He keeps washing his hands.")},
  {TEXT("f03"),TEXT("old"),TEXT("Something knocked on my window. Three times. I sleep upstairs."),TEXT("host"),TEXT("Don't open it. I mean that.")},
  {TEXT("f04"),TEXT("woman"),TEXT("I woke up and my husband was standing at the bedroom window looking out. He doesn't remember getting up. There's dirt on his feet."),TEXT("host"),TEXT("Keep him in tonight, ma'am.")},
  {TEXT("f05"),TEXT("man"),TEXT("I'm at the pay phone at the Y. My truck died, the lights died, and there's something in the field right beside it. I'm not going back out there."),TEXT("host"),TEXT("Stay in the light, son. I'm calling the sheriff right now.")},
  {TEXT("f06"),TEXT("woman"),TEXT("The baby's been laughing in the dark for ten minutes, at the window. He's never done that."),TEXT("host"),TEXT("Pick him up and go in the kitchen. Turn on every light you've got.")},
  {TEXT("f07"),TEXT("old"),TEXT("I lost two hours tonight. I was watching the late news, and then it was the flag on the screen. I didn't sleep. I know I didn't."),TEXT("host"),TEXT("Write down what you remember, sir. Write it down now.")},
  {TEXT("f08"),TEXT("man"),TEXT("There were three of them at the end of my driveway. Small. No car. I turned the yard light on, and there were two."),TEXT("host"),TEXT("Lock your door. Now.")},
  {TEXT("f09"),TEXT("woman"),TEXT("My kitchen radio's getting you and something under you. Like somebody breathing right up against a microphone."),TEXT("host"),TEXT("That's not us, ma'am. I'd know.")},
  {TEXT("f10"),TEXT("man"),TEXT("My mare came back to the barn shaking, and there's a ring burned in the grass behind the corral, round as a plate."),TEXT("host"),TEXT("Keep her in tonight. Keep yourself in.")},
  {TEXT("f11"),TEXT("old"),TEXT("There's a man in a long coat standing in my yard looking at the house. He's been there an hour, and I don't believe he's breathing."),TEXT("host"),TEXT("Sir, call the sheriff. Then call me back.")},
  {TEXT("f12"),TEXT("woman"),TEXT("I came to in my car on the shoulder of sixty with the engine off and the keys in my lap. I left the house at eleven. Look at the time."),TEXT("host"),TEXT("Ma'am, are you hurt? Stay where you are. Somebody'll come.")},
  {TEXT("f13"),TEXT("man"),TEXT("Something just walked across my roof. Slow, heavy steps, and then nothing. No bird is that heavy."),TEXT("host"),TEXT("Stay off that roof till daylight.")},
  {TEXT("f_tape"),TEXT("woman"),TEXT("I was taping a birthday message. On the playback there's a knock, and then me telling my sister to stay in the kitchen. On the tape the knock is inside the room."),TEXT("host"),TEXT("Have you let your sister hear it?"),TEXT("woman"),TEXT("She says there's a knock all right. She just can't hear me.")},
  {TEXT("f_home"),TEXT("man"),TEXT("Somebody at the trailer used my dad's knock. Two with his knuckle and one with his ring. He hasn't lived there in years."),TEXT("host"),TEXT("Did you see who it was?"),TEXT("man"),TEXT("No. He asked where we'd put the old light switch.")},
  {TEXT("f_lamp"),TEXT("old"),TEXT("My work light went out by the mine. Then the whole front of my truck lit up and I could see the shadow of the steering wheel on my shirt."),TEXT("host"),TEXT("Where did that light come from?"),TEXT("old"),TEXT("Through the back window. There was a bank of dirt right behind it.")},
  {TEXT("f_watch"),TEXT("woman"),TEXT("My watch ran all night. I heard the record you played just before two, and I heard it again when my watch said one fifty."),TEXT("host"),TEXT("We do play the same record twice, ma'am. Did you write down both times?"),TEXT("woman"),TEXT("On the same page. The second one's above the first.")},
  // RADIO-CONTENT-20261118: more of what came close.
  {TEXT("f14"),TEXT("woman"),TEXT("Earl, the light's come in through every window on one side of the house at once. Every one. And the clock on the stove has stopped."),TEXT("host"),TEXT("Get to the other side of the house, ma'am. Stay on with me.")},
  {TEXT("f15"),TEXT("man"),TEXT("I'm calling from the barn. Something's walked all the way around it twice, slow. Not a cow. I can hear it breathing through the boards."),TEXT("host"),TEXT("Stay in the barn. Don't open that door for anything.")},
  {TEXT("f16"),TEXT("old"),TEXT("My wife's voice called me from the yard. Called my name, twice, plain as day. My wife's asleep in the next room. I checked."),TEXT("host"),TEXT("Don't go out, sir. Whatever it says. I mean that.")},
  {TEXT("f17"),TEXT("man"),TEXT("My pickup's been running in the yard for ten minutes. I didn't start it. The keys are on the nail."),TEXT("host"),TEXT("Leave it run. It'll quit when the gas does. Stay inside.")},
  {TEXT("f18"),TEXT("woman"),TEXT("There's a man at my screen door. He's standing too close to it. He hasn't knocked, he just keeps saying he's lost, very politely, the same words."),TEXT("host"),TEXT("Don't open it, ma'am. Hang up and call the sheriff. Now.")},
  {TEXT("f19"),TEXT("old"),TEXT("Every animal on the place is in the yard tonight. The dogs, the goats, the barn cats. All of them pressed up against the house."),TEXT("host"),TEXT("Then you stay in it with them. Lock up, sir.")},
  {TEXT("f20"),TEXT("man"),TEXT("I was driving home and the road was there and then I was parked at my own gate with the engine cold. My watch says two hours since I left the Mesa. It's a fifteen minute drive."),TEXT("host"),TEXT("Son, go inside and write down the time you left. Do it now.")},
  {TEXT("f21"),TEXT("woman"),TEXT("The light was right over the trailer. I could hear it in my teeth. My little girl says somebody was in her room, standing by the closet, watching her sleep."),TEXT("host"),TEXT("Keep her with you tonight, ma'am. Every light on.")},
  {TEXT("f22"),TEXT("man"),TEXT("There's a hand print on my windshield. On the outside. Long fingers, too many joints. The truck's been in the shed all night with the door shut."),TEXT("host"),TEXT("Leave it be till morning. Don't wipe it off.")},
  {TEXT("f23"),TEXT("old"),TEXT("I got up for water and there was somebody standing at the end of my bed. Not moving. When I turned the lamp on there was dirt on the floor in a ring."),TEXT("host"),TEXT("Sir, keep the lamp on. Call me back in an hour. I'll be here.")},
 };
 // RADIO-CONTENT-20261118: tonight's own thing, once it has come (FS47Happenings::OutTonight, never one still to come), as a caller
 // has it and Earl explains it away. Never a place or a way: what anybody driving by could say. Two of them, for two later hours.
 const FPiece TONIGHT[]={
  {TEXT("tn_landing1"),TEXT("man"),TEXT("Earl, did anybody else see lights coming down slow a while ago? They just set down and went out."),TEXT("host"),TEXT("Flares off the range, I'd guess. That's what they always tell me.")},
  {TEXT("tn_landing2"),TEXT("woman"),TEXT("Second call tonight about those lights coming down. I saw them too, Earl. They didn't fall. They came down like they meant it."),TEXT("host"),TEXT("I'm writing it down, ma'am. That's all I can do from in here.")},
  {TEXT("tn_carcass1"),TEXT("man"),TEXT("I passed a cow down by the fence tonight with the rest of the herd standing off from her in a half circle. None of them grazing."),TEXT("host"),TEXT("Sick cow, probably. They know before we do.")},
  {TEXT("tn_carcass2"),TEXT("old"),TEXT("There's a cow down tonight and the coyotes won't go near her. I watched for an hour. Not a one."),TEXT("host"),TEXT("Call the brand inspector in the morning, sir.")},
  {TEXT("tn_cattle_ring1"),TEXT("woman"),TEXT("Some cattle I passed tonight are bunched up in a ring, heads in, tails out. Not a one of them grazing."),TEXT("host"),TEXT("Something spooked them. A dog, I'd say.")},
  {TEXT("tn_cattle_ring2"),TEXT("man"),TEXT("Still those cattle in a ring. I drove by twice. They haven't moved, and they're quiet. Cattle aren't quiet."),TEXT("host"),TEXT("Leave them be till daylight.")},
  {TEXT("tn_missing_person1"),TEXT("woman"),TEXT("Earl, I passed a blue pickup sitting with its door standing open. Dome light on. I didn't stop."),TEXT("host"),TEXT("Somebody gone to look at their fence, most likely. I'll tell the deputy.")},
  {TEXT("tn_missing_person2"),TEXT("man"),TEXT("That blue pickup's still sitting with the door open. I'd like somebody to tell me they went and looked."),TEXT("host"),TEXT("Somebody will, sir. Not you. Not tonight.")},
  {TEXT("tn_stranded_rv1"),TEXT("old"),TEXT("I passed a camper tonight with every light in it burning. Tourists, I guess. Nobody camps around here."),TEXT("host"),TEXT("Tourists will camp anywhere, sir. Let them have it.")},
  {TEXT("tn_stranded_rv2"),TEXT("woman"),TEXT("That camper with all its lights on. It's still burning every one of them. I haven't seen anybody move in it."),TEXT("host"),TEXT("They're asleep with the lights on, ma'am. Like half this county.")},
  {TEXT("tn_cb_stranded1"),TEXT("man"),TEXT("I passed a rig on the shoulder with its flashers going. Driver's not answering on the CB."),TEXT("host"),TEXT("Asleep in the sleeper, I'd bet. Some of them sleep hard.")},
  {TEXT("tn_cb_stranded2"),TEXT("old"),TEXT("That rig's still sitting with its flashers going. They're slowing down. Like the battery's going, or something's drinking it."),TEXT("host"),TEXT("Battery, sir. I'll ask the deputy to swing by.")},
  {TEXT("tn_windmill_knock1"),TEXT("man"),TEXT("Earl, anybody out by the Baca lease tonight? The windmill wheel's dead still in a flat calm, and the pump rod's banging like a blacksmith."),TEXT("host"),TEXT("Rusty sucker rod settles in a cool night, sir. Keeps beat on its own.")},
  {TEXT("tn_windmill_knock2"),TEXT("woman"),TEXT("Second call about that windmill out east. I shut my windows and I can still count three beats off the metal."),TEXT("host"),TEXT("Wind in the draw, ma'am. Doesn't need to blow down by the road to move a wheel.")},
  {TEXT("tn_road_glimpse1"),TEXT("old"),TEXT("Just passed the old highway turnoff. Somebody tall stood right at the white line in my high beams and didn't blink once."),TEXT("host"),TEXT("Surveyor checking stakes before heat, sir. Some folks work odd hours.")},
  {TEXT("tn_road_glimpse2"),TEXT("man"),TEXT("Still that tall figure near the turnoff, Earl. Stepped clear off the pavement in one stride without bending a knee."),TEXT("host"),TEXT("Long coat in the headlights plays tricks, friend. Keep both hands on the wheel.")},
 };

 // What the town wants said: church, school, the county. {day} is the night's.
 const TCHAR* const NOTICES[]={
  TEXT("The Altar Society at the Catholic church is holding its enchilada supper {day} evening. Three dollars, and kids under six eat free."),
  TEXT("The Caliche volunteer fire department meets {day} at seven at the firehouse. They need two more volunteers and somebody who can fix the siren."),
  TEXT("The high school band is selling peanut brittle door to door, and they'll be on your street {day}. Buy some. It's for new uniforms."),
  TEXT("The county extension office says the youth rabbit show is {day} at the fairgrounds in Socorro."),
  TEXT("The library will be open late {day} evening for story hour. Bring the little ones in their pajamas."),
  TEXT("Choir practice at the Methodist church is moved to {day} evening. The organist has a dentist appointment."),
  TEXT("Blood drive at the school gym {day}. They give you a cookie and orange juice, and you save a life. That's a good deal."),
  TEXT("The rosary for Manuel Griego is {day} evening at the Catholic church, and the family thanks everybody for all the food."),
  TEXT("Caliche plays Magdalena in baseball {day}. First pitch at four, if the wind lets them."),
  TEXT("The school mothers' bake sale is {day} morning out in front of the post office. Mrs. Trujillo's bizcochitos are gone by ten, so plan accordingly."),
  TEXT("Rummage sale at the veterans' hall {day}. Bring your own bags."),
  TEXT("The school board meets {day} at seven about the new roof on the gym. The public is invited, and so is the rain."),
  TEXT("Bingo at the senior center {day} night. Bring quarters."),
  TEXT("Free tuberculosis screening at the county clinic {day}. It doesn't hurt, they promise."),
  TEXT("First Communion classes start {day} at the parish hall. See Sister Agnes."),
  TEXT("Kindergarten roundup at the elementary school {day}. Bring the birth certificate and the shot record."),
  TEXT("Square dance at the community hall {day} night. Beginners welcome, and so are folks with two left feet."),
  TEXT("The garden club's plant swap is {day} behind the library. Bring a cutting, take a cutting."),
  TEXT("They're branding at the Lucero place {day} and need hands. They feed you."),
  TEXT("The high school track team is washing cars at the gas station {day} to get to the state meet."),
  TEXT("Revival meeting {day} night under the tent behind the Assembly church. Everybody's welcome. Bring a lawn chair."),
  TEXT("The county commission meets {day} morning in Socorro to hear about the gravel on the Alderete road. If you've got an opinion, and you do, go say it."),
  TEXT("Spelling bee at the elementary school {day}. Last year's champion is back, and she is not nervous."),
  TEXT("The Ladies Auxiliary is collecting canned goods for the food pantry. Leave them at the church {day}."),
  TEXT("The youth group from the Baptist church is selling light bulbs door to door {day}. Buy a few. Nobody ever had too many light bulbs."),
  S47TextCritic::T(TEXT("Senior portraits will be made at the high school {day}. Seniors, wear a clean shirt."),TEXT("Graduation pictures get taken at the high school {day}. Seniors, wear a clean shirt.")),
  TEXT("The Mesa Diner will be closed {day} for the cook's daughter's wedding. Congratulations to the family."),
  TEXT("The swimming pool committee meets {day}. There isn't any pool yet. That's what the committee is for."),
  TEXT("Free cheese and butter from the county {day} at the community center. Bring a sack."),
  TEXT("The Catholic church needs drivers {day} to take the shut-ins to the clinic in Socorro. Call the rectory."),
  // RADIO-CONTENT-20261118
  TEXT("The Caliche Four-H club is selling raffle tickets for a heifer, drawing {day}. A dollar a ticket. You don't have to take the heifer home, but you do."),
  TEXT("The elementary school needs egg cartons for the art room. Leave them at the office {day}. They'll take the ones with the broken lid."),
  TEXT("The Rosary Society's cake walk is {day} at the parish hall. Bring a cake or bring a quarter. Either one gets you in."),
  TEXT("Little League sign-ups are {day} at the firehouse. Bring a glove if you have one, and a parent if you have one of those."),
  TEXT("The county nurse will give the school shots {day}. Parents, tell your kids it doesn't hurt. Then tell them the truth afterward."),
  TEXT("The Grange is holding a potluck {day}. If your last name starts with A through M, bring a dessert. The rest of you bring beans."),
  TEXT("The water board reminds folks along the ditch that it's your turn to clean the headgate {day}. Bring a shovel. Bring two."),
  TEXT("The high school drama club puts on its spring play {day} in the gym. It's a mystery. The mystery is whether the stage holds."),
  TEXT("The Methodist ladies are holding a quilt show {day} in the fellowship hall. No touching, they say, but they'll let you look a long time."),
  TEXT("The fire department is testing the new siren {day}. If you hear it go off, don't panic. Unless you see smoke."),
  TEXT("The senior center is looking for somebody to play piano at the birthday lunch {day}. They're not picky. They're really not picky."),
  TEXT("The livestock auction in Socorro is {day}. The man at the sale barn says bring your own coffee. His machine is down."),
  TEXT("The library has a new box of paperbacks, mostly westerns. They go out {day}, two at a time, and bring them back this time."),
  TEXT("The veterans' post is putting new flags on the graves at the cemetery {day}. They'd like a few more hands."),
  TEXT("The Assembly church youth are holding a car wash at the Caliche Service {day}. Pay what you want. They'd rather you wanted a lot."),
  TEXT("Dance lessons for the wedding season, {day} at the community hall. The two-step and the waltz, and how to get off somebody's foot."),
  TEXT("The county extension agent will look at your soil {day}. Bring a coffee can of it from the garden, not from the driveway."),
  TEXT("The high school seniors are washing windows on Main Street {day} for the class trip. They'll do yours whether you ask or not."),
  TEXT("The Altar Society is collecting old eyeglasses at the back of the church {day}. If you can still see through them, somebody else can too."),
  TEXT("Story time at the library {day} is about a coyote who loses his shadow. The librarian says it's a happy ending. She's read ahead."),
 };
 // Days only (CRIT9): a notice that needs a time of day says it in its own words, so a day never brings a second time.
 const TCHAR* const NOTICE_DAYS[]={TEXT("Saturday"),TEXT("Friday"),TEXT("Thursday"),TEXT("Sunday"),TEXT("Tuesday"),TEXT("next Saturday"),TEXT("Wednesday"),TEXT("Monday")};

 // The roads, as the deputy or somebody on the CB has them.
 const TCHAR* const ROADS[]={TEXT("U.S. sixty west of Magdalena"),TEXT("the county road past the Y"),TEXT("the Rio Salado bridge"),TEXT("the grade up toward Datil"),TEXT("the interstate south of Socorro"),TEXT("the Alderete road"),TEXT("the highway north of Caliche"),TEXT("the road out past the dishes"),TEXT("the old grade by the cattle pens"),TEXT("the river road below Lemitar"),TEXT("the Datil road past the turnout"),TEXT("the frontage road by the truck stop"),TEXT("the stretch of sixty past the Y"),TEXT("the county road out to the Baca lease"),TEXT("the low-water crossing on the Rio Salado"),TEXT("the grade down into Caliche from the north")};
 const TCHAR* const ROAD_IS[]={TEXT("has cattle out on the pavement, so go slow"),TEXT("still has the highway crew's cones out in one lane"),TEXT("has fresh gravel where they patched it. Mind your windshield"),TEXT("has a deer down on the shoulder"),TEXT("has sand drifted across the low spots"),TEXT("has the state police running radar"),TEXT("has a stock trailer broke down on the shoulder with its flashers going"),TEXT("has a washout sign up at the arroyo crossing. Believe it"),TEXT("is slow behind a hay truck that isn't in any hurry"),TEXT("is clear and empty, and that's the whole report"),TEXT("has a tumbleweed the size of a car sitting in the eastbound lane"),TEXT("has a soft shoulder where the rain took it last fall"),TEXT("has horses loose on it from the Lujan place. They're friendly, and they don't move"),TEXT("has a mule deer standing in the middle of it like he's waiting for a ride"),TEXT("has a highway patrol car parked at the top of the grade with his lights off"),TEXT("has a hay bale fallen off somebody's truck right in the lane. Somebody claim it"),TEXT("has dust blowing across it so thick you'll want your lights on low"),TEXT("is being graded, so follow the pilot car if you see one"),TEXT("has a cattle truck pulled over with a flat, and the driver says he's fine"),TEXT("has a shopping cart in the ditch. Don't ask me. I just read them")};
 const TCHAR* const ROAD_HEAD[]={TEXT("On the roads tonight: "),TEXT("Road report from the deputy: "),TEXT("If you're driving tonight, "),TEXT("Word from a driver on the CB: ")};

 // The records (made up, every one) and how Earl brings them on. Tune: which of the station's three recordings plays (S47Radio).
 struct FRecord { const TCHAR* Title; const TCHAR* Artist; const TCHAR* Tune; };
 const FRecord RECORDS[]={
  {TEXT("Chamisa in the Rain"),TEXT("Lupe Archuleta"),TEXT("waltz")},{TEXT("Two Hours to Socorro"),TEXT("the Dry Creek Ramblers"),TEXT("twostep")},
  {TEXT("Her Porch Light Stays On"),TEXT("Wendell Pruitt"),TEXT("ballad")},{TEXT("Rio Salado Waltz"),TEXT("the Baca Brothers"),TEXT("waltz")},
  {TEXT("A Dollar Two a Gallon"),TEXT("Hollis Ray Tatum"),TEXT("twostep")},{TEXT("Last Dance at the Grange"),TEXT("Ida Mae Curry"),TEXT("waltz")},
  {TEXT("Cattle Guard Rattle"),TEXT("the Pecos Valley Five"),TEXT("twostep")},{TEXT("Whatever Became of Lorena"),TEXT("Wendell Pruitt"),TEXT("ballad")},
  {TEXT("Datil Grade"),TEXT("Sonny Villanueva"),TEXT("twostep")},{TEXT("The Night Shift Waltz"),TEXT("June Kettering"),TEXT("waltz")},
  {TEXT("Pie at Ten O'Clock"),TEXT("the Dry Creek Ramblers"),TEXT("twostep")},{TEXT("Salt Cedar Blues"),TEXT("Hollis Ray Tatum"),TEXT("ballad")},
  {TEXT("Moon Over the Mesa Diner"),TEXT("Lupe Archuleta"),TEXT("ballad")},{TEXT("She Took the Pickup and the Dog"),TEXT("Buck Lindell"),TEXT("twostep")},
  {TEXT("Wind in the Tamarisk"),TEXT("June Kettering"),TEXT("waltz")},{TEXT("Slow Train to Belen"),TEXT("the Baca Brothers"),TEXT("ballad")},
  {TEXT("The Windmill Don't Turn"),TEXT("Buck Lindell"),TEXT("ballad")},{TEXT("Magdalena Two-Step"),TEXT("the Pecos Valley Five"),TEXT("twostep")},
  {TEXT("Leave the Gate Like You Found It"),TEXT("Sonny Villanueva"),TEXT("twostep")},{TEXT("Coffee Cold at the Y"),TEXT("Ida Mae Curry"),TEXT("ballad")},
  {TEXT("Nobody Waltzes Anymore"),TEXT("Hollis Ray Tatum"),TEXT("waltz")},{TEXT("Arroyo After Rain"),TEXT("Lupe Archuleta"),TEXT("waltz")},
  {TEXT("Ninety Miles of Fence"),TEXT("Buck Lindell"),TEXT("twostep")},{TEXT("Senorita of the Sale Barn"),TEXT("the Baca Brothers"),TEXT("twostep")},
  {TEXT("Long Way Home from Lemitar"),TEXT("Wendell Pruitt"),TEXT("ballad")},{TEXT("Last Light on the Magdalenas"),TEXT("June Kettering"),TEXT("ballad")},
  {TEXT("Hay Truck Heartache"),TEXT("Sonny Villanueva"),TEXT("twostep")},{TEXT("The Porch Swing Waltz"),TEXT("Ida Mae Curry"),TEXT("waltz")},
  {TEXT("Tumbleweed Telephone"),TEXT("the Dry Creek Ramblers"),TEXT("twostep")},{TEXT("Dust on the Dashboard"),TEXT("the Pecos Valley Five"),TEXT("ballad")},
 };
 const TCHAR* const INTROS[]={
  TEXT("Here's {artist} with \"{title}.\""),TEXT("\"{title},\" from {artist}. I've about worn this one thin."),TEXT("Now {artist}, and \"{title}.\" My mother's favorite."),
  TEXT("Here's one for the folks on the road. {artist}, \"{title}.\""),TEXT("Off the shelf: {artist}, \"{title}.\""),TEXT("Back to the records. {artist}, \"{title}.\""),
  TEXT("Somebody asked for this one last week, so here it is. {artist}, \"{title}.\""),TEXT("{artist}. \"{title}.\" Turn it up if you're alone."),
  // RADIO-CONTENT-20261118
  TEXT("This next one's for the night crew at the clinic. {artist}, \"{title}.\""),TEXT("Here's {artist}. \"{title}.\" Sing along if nobody's listening."),
  TEXT("I've been saving this one. {artist}, \"{title}.\""),TEXT("Here's a slow one for the drivers on sixty. {artist}, \"{title}.\""),
  TEXT("{artist} recorded this one in a garage, they tell me. Sounds like it. \"{title}.\""),TEXT("For the ranchers checking heifers tonight, {artist} with \"{title}.\""),
  TEXT("Little scratch on this one, folks. That's the good part. {artist}, \"{title}.\""),TEXT("Here's \"{title}.\" {artist}. My uncle swears he knew them."),
  TEXT("A request from a lady in Lemitar. She didn't give her name. {artist}, \"{title}.\""),TEXT("{artist}, \"{title}.\" If you're dancing in the kitchen, mind the stove."),
  TEXT("Here's one for whoever's up at the dishes tonight. {artist}, \"{title}.\""),TEXT("Back to the shelf. \"{title},\" from {artist}."),
 };
 // How long each of the station's recordings is let play: nearly the whole record (S47Radio's Track: 246.4, 211.8 and 159 seconds).
 double RecordLen(const FString& Tune){return Tune==TEXT("ballad")?238.:Tune==TEXT("twostep")?204.:152.;}

 // The hour's station call. At midnight Earl's recorded one, word for word.
 const TCHAR* const CALLS[]={TEXT("Fourteen-twenty, Caliche. The Night Line. It's {time}."),TEXT("It's {time} on the Night Line, fourteen-twenty."),
  TEXT("You're up late with Earl on fourteen-twenty, Caliche. It's {time}."),TEXT("{Time}, Caliche. This is fourteen-twenty, and this is the Night Line.")};
 const TCHAR* const QUIET[]={TEXT("Bear with us, folks. Got to change a reel."),TEXT("Hang on. The transmitter's thinking about something."),TEXT("Give me a minute here. The board's acting up."),TEXT("Hold on, folks. Ray, if you're listening, the needle's doing it again."),TEXT("Just a second. Something's humming in here and it isn't me."),TEXT("Stand by. We'll be right back, or close to it.")};

 // RADIO-CONTENT-20261118: the station's sponsors, read by Earl from the card. Every business is made up or the town's own (the Mesa
 // Diner, Caliche Service, Caliche Feed and Hardware, the Plaza, the Sierra Motor Court); every picture at the Plaza is made up too.
 const TCHAR* const ADS[]={
  TEXT("The Night Line is brought to you by the Mesa Diner on the highway. Open at five for the early birds, pie till ten for everybody else."),
  TEXT("A word from the Mesa Diner: the green chile stew is back on Thursdays, and the coffee's free with any pie. They asked me to say any pie."),
  TEXT("The Mesa Diner says their booths are open and their grill is hot. Truckers, there's room in the back lot. Ranchers, there's room at the counter."),
  TEXT("Mesa Diner. Eggs any way you like them, and a waitress who'll remember how. Out on the highway, just past the Y."),
  TEXT("Caliche Service, at the turnoff. Gas, diesel and towing. If you break down at two in the morning, call the number on the sign. He'll answer. He won't be happy, but he'll answer."),
  TEXT("Caliche Service says check your tires before you head out on sixty. The flats are long, and the next station is a lot of them away."),
  TEXT("This hour is brought to you by Caliche Service. Oil changes on Saturday mornings, while you wait or while you go to the diner."),
  TEXT("Caliche Service has radiator hose, fan belts, and the man who knows which one you need. Out at the turnoff, open till nine."),
  TEXT("Caliche Feed and Hardware has salt blocks, range cubes and barbed wire by the roll. They'll put it in your truck. They'll even tie it down."),
  TEXT("A word from Caliche Feed and Hardware: garden seed is in. Chile, squash, beans and corn. Don't plant before Mother's Day. They'll sell it to you anyway."),
  TEXT("Caliche Feed and Hardware has canning jars by the case and a new shipment of work gloves. Left and right, they want you to know."),
  TEXT("Feed and Hardware on Main has baby chicks in the back, under the lamp, through the end of the month. Go look. You'll come home with six."),
  TEXT("Now showing at the Plaza: Corporal Hubbard's Last Furlough, with a picture before it about a talking mule. Seven o'clock, Friday and Saturday. Popcorn's a quarter."),
  TEXT("The Plaza on Main has a double feature Saturday: Pinto Beans at Sundown and The Saddle Clerk Rides Again. Kids under twelve half price, and no kicking the seats."),
  TEXT("This week at the Plaza: A Wedding at Coyote Wells, a picture for grown-ups. That means kissing. Seven-thirty, and the balcony is open."),
  TEXT("The Plaza says the new projector bulb is in, so you can see the faces this time. Showing Thursday through Sunday, seven o'clock."),
  TEXT("The Sierra Motor Court on the highway has clean rooms, a television in every one, and a quiet that money can't buy. Eight dollars a night. They'll leave the light on."),
  TEXT("The Sierra Motor Court says weekly rates for working men, and a coffee pot in the office that never goes cold. Ask at the desk. Ring the bell."),
  TEXT("Folks with company coming, the Sierra Motor Court has rooms. Your relatives will be close, but not too close."),
  TEXT("Saltgrass Implement in Socorro has used swathers, used balers and one used tractor that they swear runs. Ask for the man with the clipboard."),
  TEXT("Two Ditches Tire and Battery in Socorro: when your battery dies on a cold morning, it's because it was already tired. Get a new one before it tells you."),
  TEXT("The Caliche Laundromat is open till midnight with six washers and four dryers that work. Bring your quarters and a good book."),
  TEXT("The Rolling Pin Bakery on Main has sweet rolls every morning and wedding cakes by order. They ask that you order before the wedding."),
  TEXT("The Corner Bell Grocery has fresh tortillas daily, cold sodas and night crawlers in the cooler. Don't mix them up. Main Street, by the post office."),
  TEXT("The bank on Main reminds you that it's open till noon on Saturdays now, and the time and temperature sign is free to look at all night."),
  TEXT("The Plumb Line Barber Shop is open Tuesday through Saturday. Flat tops, crew cuts, and whatever your mother says. Walk-ins welcome."),
  TEXT("Deep Hole Drilling has been finding water in this county for thirty years. If your well's gone dry, call them before you call the preacher."),
  TEXT("The souvenir shop on Main has postcards of the dishes, rocks from the mesa and a jar of the county's own red dirt. A quarter for the dirt."),
  TEXT("Arc and Ember Welding will fix your trailer hitch, your gate and your stock tank, and they'll tell you how you broke it. No charge for that part."),
  TEXT("Sixpenny Hardware in Socorro has the new kerosene heaters in. For the nights when the propane runs out first."),
 };
 // RADIO-CONTENT-20261118: the station between the records, without a time in it (the hour's own call has the time).
 const TCHAR* const STATION_IDS[]={
  TEXT("Fourteen-twenty, Caliche. The Night Line."),TEXT("You're on the Night Line, fourteen-twenty AM, Caliche, New Mexico."),
  TEXT("This is fourteen-twenty, the voice of Socorro County after dark."),TEXT("Fourteen-twenty on your AM dial. Earl's still here."),
  TEXT("The Night Line, fourteen-twenty. The only light on this end of the dial."),TEXT("Fourteen-twenty, Caliche. If you can hear me, you're not alone out there."),
  TEXT("This is the Night Line on fourteen-twenty. Keep it here, and keep it low if the baby's asleep."),TEXT("Fourteen-twenty AM, Caliche. Records, weather and whatever you call in about."),
  TEXT("You're listening to fourteen-twenty, Caliche. The phones are open."),TEXT("Fourteen-twenty. The Night Line. Same as yesterday, and the day before that."),
  TEXT("Night Line, fourteen-twenty. For the truckers, the ranchers and the ones who can't sleep."),TEXT("This is fourteen-twenty, Caliche. A thousand watts and one man with a coffee pot."),
  TEXT("Fourteen-twenty AM. If you're just tuning in, welcome. If you never left, thank you."),TEXT("The Night Line on fourteen-twenty, Caliche. We're on till four."),
  TEXT("Fourteen-twenty, Caliche, New Mexico. Night Line."),TEXT("You've found fourteen-twenty. Stay a while."),
  TEXT("This is the Night Line. Fourteen-twenty on your dial, and Earl at the board."),TEXT("Fourteen-twenty AM. Caliche's own, after dark."),
  TEXT("Night Line, fourteen-twenty. Phones open, coffee on."),TEXT("You're with Earl on fourteen-twenty, Caliche."),
  TEXT("Fourteen-twenty, the Night Line. For whoever's still up."),TEXT("This is fourteen-twenty, Caliche. Turn it up a little. There, that's better."),
  TEXT("The Night Line, on fourteen-twenty. We play records and we answer the phone. That's the whole show."),TEXT("Fourteen-twenty, Caliche. If you're driving, keep your eyes on the road and your ears on us."),
  TEXT("Night Line. Fourteen-twenty AM. Same station your folks listened to."),TEXT("This is fourteen-twenty, the little station on the hill in Caliche."),
  TEXT("Fourteen-twenty, the Night Line. We'll be here when you get where you're going."),TEXT("You're tuned to fourteen-twenty, Caliche. Thanks for keeping us company."),
 };

 // ---------------------------------------------------------------- the seed
 uint32 Mix(uint32 A,uint32 B)
 {
  uint32 H=A*0x9E3779B1u^(B+0x7F4A7C15u+(A<<6)+(A>>2));
  H^=H>>16;H*=0x85EBCA6Bu;H^=H>>13;H*=0xC2B2AE35u;H^=H>>16;return H;
 }
 // A list gone through in the seed's order, a fresh order each time round: in the first time round (Count a night, N items) nothing
 // comes twice, so with N at least 14 x Count nothing repeats in the first two weeks.
 int32 Pick(int32 N,int32 Count,int32 Night,int32 K,uint32 Seed,uint32 Salt)
 {
  const int32 G=FMath::Max(0,Night-1)*Count+K,Round=G/N,At=G%N;
  TArray<int32> P;P.SetNum(N);for(int32 I=0;I<N;++I)P[I]=I;
  const uint32 S=Mix(Mix(Seed,Salt),uint32(Round));
  for(int32 I=N-1;I>0;--I)P.Swap(I,int32(Mix(S,uint32(I))%uint32(I+1)));
  return P[At];
 }
 double Roll(uint32 Seed,int32 Night,uint32 Salt){return double(Mix(Mix(Seed,uint32(Night)),Salt)&0xFFFFFF)/double(0x1000000);}

 FString Cap(FString S){if(!S.IsEmpty())S[0]=FChar::ToUpper(S[0]);return S;}
 // Story's number is never said: a minute on is as good a time.
 FString SafeTime(double Clock){const int32 M=FMath::FloorToInt(FMath::Fmod(FMath::Fmod(Clock,86400.)+86400.,86400.)/60.)%60;return S47Radio::SayTime(M==47?Clock+60:Clock);}
 FString Number(int32 N)
 {
  static const TCHAR* const Ones[]={TEXT("zero"),TEXT("one"),TEXT("two"),TEXT("three"),TEXT("four"),TEXT("five"),TEXT("six"),TEXT("seven"),TEXT("eight"),TEXT("nine"),TEXT("ten"),TEXT("eleven"),TEXT("twelve"),TEXT("thirteen"),TEXT("fourteen"),TEXT("fifteen"),TEXT("sixteen"),TEXT("seventeen"),TEXT("eighteen"),TEXT("nineteen")};
  static const TCHAR* const Tens[]={TEXT(""),TEXT(""),TEXT("twenty"),TEXT("thirty"),TEXT("forty"),TEXT("fifty"),TEXT("sixty"),TEXT("seventy"),TEXT("eighty"),TEXT("ninety")};
  N=FMath::Clamp(N,0,109);if(N==47)N=48;
  if(N>=100)return N==100?FString(TEXT("a hundred")):FString(TEXT("a hundred and "))+Ones[FMath::Min(N-100,19)];
  if(N<20)return Ones[N];
  return FString(Tens[N/10])+(N%10?FString(TEXT("-"))+Ones[N%10]:FString());
 }

 struct FItem { FString Id; ES47Allowed Tier=ES47Allowed::Hint; TArray<FS47RadioLine> Lines; };
 FS47RadioLine Line(const FString& Text,const FString& Who){return FS47RadioLine(Text,Who,Who==TEXT("host")?FString():FString(TEXT("a caller")));}
 FItem Of(const FPiece& P,ES47Allowed Tier)
 {
  FItem I;I.Id=P.Id;I.Tier=Tier;
  for(const auto& WT:{TPair<const TCHAR*,const TCHAR*>(P.W1,P.T1),TPair<const TCHAR*,const TCHAR*>(P.W2,P.T2),TPair<const TCHAR*,const TCHAR*>(P.W3,P.T3)})
   if(WT.Key&&WT.Value)I.Lines.Add(Line(WT.Value,WT.Key));
  return I;
 }
 FItem Host(const FString& Id,const FString& Text){FItem I;I.Id=Id;I.Lines.Add(Line(Text,TEXT("host")));return I;}
 FItem HostAt(const FString& Id,const FString& Template)
 {
  FItem I;I.Id=Id;
  I.Lines.Add(FS47RadioLine([Template](double C){return FString(Template).Replace(TEXT("{Time}"),*Cap(SafeTime(C)),ESearchCase::CaseSensitive).Replace(TEXT("{time}"),*SafeTime(C),ESearchCase::CaseSensitive);},TEXT("host")));
  return I;
 }

 // The night's weather, from the day the sky and the paper have (S47Weather).
 FString Sky(float Cloud,bool bNight){return Cloud<.2f?(bNight?TEXT("clear"):TEXT("sunny")):Cloud<.5f?(bNight?TEXT("a few clouds"):TEXT("partly cloudy")):TEXT("mostly cloudy");}
 FItem Weather(const FS47NightLineIn& In,int32 Hour,int32 NowF=-1)
 {
  const S47Weather::FDay Today=S47Weather::Day(In.Seed,FMath::Max(1,In.Night)),Next=S47Weather::Forecast(In.Seed,FMath::Max(1,In.Night),FMath::Max(1,In.Night)+1);
  const int32 V=int32(Mix(Mix(uint32(In.Seed),uint32(In.Night)),uint32(Hour))%3u);
  const FString Wind=Today.NightStorm>.5f?TEXT("Southwest wind hanging on past midnight, gusty at times."):Today.NightStorm>.2f?TEXT("A little breeze out of the southwest."):TEXT("Winds light.");
  FString Tomorrow=FString::Printf(TEXT("Tomorrow %s, high near %s"),*Sky(Next.CloudPm,false),*Number(Next.HighF));
  if(Next.bDust)Tomorrow+=TEXT(", with a strong southwest wind in the afternoon and blowing sand");
  else if(Next.bShower)Tomorrow+=TEXT(", and a stray shower late in the day, most of it drying up before it gets here");
  else if(Next.Windy())Tomorrow+=TEXT(", and breezy");
  Tomorrow+=TEXT(".");
  static const TCHAR* const Heads[]={TEXT("Socorro County weather."),TEXT("Weather, from the man at the airport in Socorro."),TEXT("Here's your weather.")};
  FItem I;I.Id=FString::Printf(TEXT("wx%d.%d.%d"),Hour,Next.LowF,Next.HighF);
  if(Hour>=26){I.Lines.Add(Line(FString(TEXT("For anybody planning a day: "))+Tomorrow,TEXT("host")));return I;}
  // Tonight's low is the one before tomorrow's daylight (the forecast's for the next day); now is on the way down to it.
  const int32 Low=Next.LowF,Now=NowF>=0?NowF:FMath::RoundToInt(Low+(Today.HighF-Low)*FMath::Clamp((26.-Hour)*.08,0.,.5));
  I.Lines.Add(Line(FString::Printf(TEXT("%s Tonight %s, low around %s. %s"),Heads[V],*Sky(Today.CloudNight,true),*Number(Low),*Wind),TEXT("host")));
  // D46-20261110 (D46-4): a storm night's lightning, where the sky flashes it and the paper prints it
  if(Today.Storm())I.Lines.Add(Line(FString::Printf(TEXT("And there's dry lightning out to the %s tonight, a long way off. No rain in it, so mind your cigarettes in the brush."),*S47Weather::LightningWay(Today)),TEXT("host")));
  if(Hour>=22)I.Lines.Add(Line(FString::Printf(TEXT("It's %s degrees in Caliche right now. %s"),*Number(Now),*Tomorrow),TEXT("host")));
  else I.Lines.Add(Line(Tomorrow,TEXT("host")));
  return I;
 }
 FItem Road(const FS47NightLineIn& In,int32 K)
 {
  const int32 NR=UE_ARRAY_COUNT(ROADS),NC=UE_ARRAY_COUNT(ROAD_IS);
  const int32 P=Pick(NR*NC,2,In.Night,K,uint32(In.Seed),0x524f4144u),R=P/NC,C=P%NC;
  const int32 H=int32(Mix(uint32(In.Seed)+uint32(In.Night),uint32(K))%UE_ARRAY_COUNT(ROAD_HEAD));
  FString Head=ROAD_HEAD[H];
  FString Text=Head+(Head.EndsWith(TEXT(": "))?Cap(ROADS[R]):FString(ROADS[R]))+TEXT(" ")+ROAD_IS[C]+TEXT(".");
  FItem I;I.Id=FString::Printf(TEXT("rd%d"),P);I.Lines.Add(Line(Text,TEXT("host")));
  // CB-TRUCK / the county's trust: the deputy says he'll come by (FS47FreeformSession::SheriffTrust).
  if(K==0&&In.SheriffTrust>=1){I.Id+=TEXT("+trust");I.Lines.Add(Line(TEXT("The deputy asked me to say he'll swing by the dishes tonight, so the night crew knows it's him at the gate."),TEXT("host")));}
  return I;
 }
 FItem Notice(const FS47NightLineIn& In,int32 K)
 {
  const int32 N=UE_ARRAY_COUNT(NOTICES),T=Pick(N,2,In.Night,K,uint32(In.Seed),0x4e4f5449u);
  const int32 D=int32(Mix(uint32(In.Seed)^0x44415953u,uint32(In.Night*3+K))%UE_ARRAY_COUNT(NOTICE_DAYS));
  static const TCHAR* const Heads[]={TEXT("Around town: "),TEXT("From the bulletin board: "),TEXT("Somebody asked me to read this. "),TEXT("")};
  const int32 H=int32(Mix(uint32(In.Seed),uint32(In.Night*7+K))%UE_ARRAY_COUNT(Heads));
  FItem I;I.Id=FString::Printf(TEXT("an%02d"),T);I.Lines.Add(Line(FString(Heads[H])+FString(NOTICES[T]).Replace(TEXT("{day}"),NOTICE_DAYS[D]),TEXT("host")));
  return I;
 }


 // REAL-1986-20261108 (22 November): the news at ten and at midnight, as Earl reads it off the wire. Real events of 1986 only as
 // news: no name of a person, no quote, no make or brand, and every date in words (the numeral 47 is never on the air). Each item
 // has the window it may be read in (First to Last as month*100+day, 0 open) on top of S47LedgerText::RealSayable, so nothing is
 // read before it happened, and what is still to come is not read after. Sources in Docs/Research/REAL_1986_KILDER.md.
 // Cvar s47.news.Real1986 at 0: no bulletin (S47LedgerText::Real1986On).
 struct FNews{const TCHAR* Text;int32 First,Last;};
 const FNews NEWS[]={
  {TEXT("The Soviet Union says there has been an accident at a nuclear power plant in the Ukraine, and that a reactor was damaged. Sweden says it has measured more radiation in the air than normal. That is all that is known at this hour."),428,429},
  {TEXT("Federal officials say they are watching the air for any trace of the accident at the nuclear power plant in the Ukraine, and that there is no danger to people in this country."),430,510},
  {TEXT("The Soviet government says thousands of people have been moved out of the area around the nuclear power plant in the Ukraine, where crews are still at work."),506,531},
  {TEXT("Officials in Washington say American planes struck targets in Libya in the night, an answer to a bombing at a nightclub in West Berlin. Libya says civilians were killed."),415,417},
  {TEXT("Security is tight at airports and American embassies abroad since the air raid on Libya in the middle of April, officials say."),418,531},
  {TEXT("Halley's comet came closest to the earth in April, about thirty-nine million miles. Astronomers say it is fading now, and can be found low in the south before dawn on a dark night."),412,430},
  {TEXT("The country is still mourning the seven crew members lost when the space shuttle Challenger broke apart after liftoff on January twenty-eighth."),128,215},
  {TEXT("The space shuttle fleet is still grounded since the Challenger accident in January, and a commission is still at work on what went wrong. No new launch date has been set."),216,608},
  {TEXT("The commission has made its report on the Challenger accident. NASA says the shuttles will not fly again until what went wrong is fixed."),609,0},
  {TEXT("Organizers say millions of people will join hands in a line across the country on Sunday, May twenty-fifth, to raise money for the hungry and homeless. The line is to cross New Mexico."),401,524},
  {TEXT("It is Sunday, and people are lining up along the route to join hands across the country and raise money for the hungry and homeless."),525,525},
  {TEXT("Regular gasoline is selling for about ninety cents a gallon, down sharply from a year ago, as oil prices fall."),0,0},
  {TEXT("Pump prices keep falling. Regular is down to about ninety cents a gallon at most stations in the state."),0,0},
 };
 bool NewsOn(const FNews& E,int32 MonthDay)
 {
  const bool bDate=MonthDay<=0||((E.First<=0||MonthDay>=E.First)&&(E.Last<=0||MonthDay<=E.Last));
  return bDate&&S47LedgerText::RealSayable(E.Text,MonthDay);
 }
 // The bulletin: the call, one item off the wire (in the seed's order, one a bulletin, none twice in a row) and the weather desk's line.
 FItem News(const FS47NightLineIn& In,int32 Hour)
 {
  FItem I;
  if(!S47LedgerText::Real1986On())return I;
  TArray<int32,TInlineAllocator<16>> Ok;
  for(int32 N=0;N<UE_ARRAY_COUNT(NEWS);++N)if(NewsOn(NEWS[N],In.MonthDay))Ok.Add(N);
  if(Ok.IsEmpty())return I;
  const int32 Slot=Hour>=24?1:0;
  const int32 At=Ok[(FMath::Max(1,In.Night)*2+Slot+int32(Mix(uint32(In.Seed),0x4e455753u)%97u))%Ok.Num()];
  const S47Weather::FDay Next=S47Weather::Forecast(In.Seed,FMath::Max(1,In.Night),FMath::Max(1,In.Night)+1);
  FString Wx=FString::Printf(TEXT("And the weather desk in Socorro says tomorrow %s in the county, high near %s"),*Sky(Next.CloudPm,false),*Number(Next.HighF));
  if(Next.bDust)Wx+=TEXT(", with blowing sand in the afternoon");
  else if(Next.bShower)Wx+=TEXT(", and a stray shower late in the day");
  Wx+=TEXT(".");
  I.Id=FString::Printf(TEXT("nw%02d.%d"),At,Slot);
  I.Lines.Add(Line(Slot?TEXT("The midnight news, off the wire."):TEXT("The ten o'clock news, off the wire."),TEXT("host")));
  I.Lines.Add(Line(NEWS[At].Text,TEXT("host")));
  I.Lines.Add(Line(Wx,TEXT("host")));
  return I;
 }

 // RADIO-CONTENT-20261118: a sponsor's card, and the station between the records.
 FItem Ad(const FS47NightLineIn& In,int32 K)
 {
  const int32 T=Pick(UE_ARRAY_COUNT(ADS),2,In.Night,K,uint32(In.Seed),0x41445653u);
  FItem I;I.Id=FString::Printf(TEXT("ad%02d"),T);I.Lines.Add(Line(ADS[T],TEXT("host")));return I;
 }
 FItem StationId(const FS47NightLineIn& In,int32 K)
 {
  const int32 T=Pick(UE_ARRAY_COUNT(STATION_IDS),2,In.Night,K,uint32(In.Seed),0x53494453u);
  FItem I;I.Id=FString::Printf(TEXT("sid%02d"),T);I.Lines.Add(Line(STATION_IDS[T],TEXT("host")));return I;
 }
 // Tonight's own thing once it has come (In.TonightKind): the first or second caller about it. None when nothing has come.
 TArray<FItem> Tonight(const FS47NightLineIn& In,int32 Which)
 {
  TArray<FItem> Out;
  if(In.TonightKind.IsEmpty())return Out;
  // the second call only when the first about the same thing was on the air tonight (FS47Station keeps what it played)
  if(Which==2&&In.TonightFirst!=In.TonightKind)return Out;
  const FString Id=FString::Printf(TEXT("tn_%s%d"),*In.TonightKind,Which);
  for(const FPiece& P:TONIGHT)if(Id==P.Id){Out.Add(Of(P,ES47Allowed::Hint));break;}
  return Out;
 }

 struct FHourPlan { TArray<TSharedPtr<FS47RadioSeg>> Segs; TArray<FString> Ids; TArray<ES47Allowed> Tiers; double Secs=0; };
 void AddTalk(FHourPlan& P,const FItem& I)
 {
  if(I.Lines.IsEmpty())return;
  auto S=MakeShared<FS47RadioSeg>();S->Kind=TEXT("talk");S->Lines=I.Lines;P.Segs.Add(S);P.Ids.Add(I.Id);P.Tiers.Add(I.Tier);
  P.Secs+=0.4;for(const FS47RadioLine& L:I.Lines)P.Secs+=S47Radio::SecsOf(L.At(0))+0.7;
 }
 void AddRecord(FHourPlan& P,const FS47NightLineIn& In,int32 Hour,int32 K,bool bIntro)
 {
  const int32 NR=UE_ARRAY_COUNT(RECORDS);
  const uint32 H=Mix(Mix(uint32(In.Seed)^0x52454353u,uint32(In.Night)),uint32(Hour*64+K));
  const FRecord& R=RECORDS[H%uint32(NR)];
  if(bIntro)
  {
   const int32 V=int32((H>>8)%UE_ARRAY_COUNT(INTROS));
   FString Said=FString(INTROS[V]).Replace(TEXT("{title}"),R.Title).Replace(TEXT("{artist}"),R.Artist);
   FItem I;I.Id=FString::Printf(TEXT("mu%02d.%d"),int32(H%uint32(NR)),V);I.Lines.Add(Line(Cap(Said),TEXT("host")));AddTalk(P,I);
  }
  auto S=MakeShared<FS47RadioSeg>();S->Kind=TEXT("music");S->Tune=R.Tune;S->Len=RecordLen(R.Tune);P.Segs.Add(S);P.Secs+=S->Len;
 }
 void AddQuiet(FHourPlan& P,const FS47NightLineIn& In,int32 Hour)
 {
  const uint32 H=Mix(uint32(In.Seed)^0x51554945u,uint32(In.Night*32+Hour));
  if(H%3u)AddTalk(P,Host(TEXT("qt"),QUIET[(H>>4)%UE_ARRAY_COUNT(QUIET)]));
  // S47Radio's "static" kind: the station still on the air, nothing on it but the carrier's hiss.
  auto S=MakeShared<FS47RadioSeg>();S->Kind=TEXT("static");S->Len=40+double((H>>8)%60u);P.Segs.Add(S);P.Secs+=S->Len;
  P.Ids.Add(TEXT("st"));P.Tiers.Add(ES47Allowed::Hint);
 }
 // What a voice calls a place, as the night events have it (FS47Happenings::Spoken): never a sign's capitals, never all of "the salt
 // lick and trough".
 FString Said(const FString& Title)
 {
  if(Title.Contains(TEXT("STATION")))return TEXT("the old survey station up the track");
  bool bCaps=Title.Len()>3;for(const TCHAR C:Title)if(FChar::IsLower(C)){bCaps=false;break;}
  if(bCaps)return Title.ToLower();
  FString Short=Title;const int32 And=Short.Find(TEXT(" and "));
  if(And>4)Short=Short.Left(And);
  return Short;
 }
 // What the player has done, as Earl has heard of it. Empty: nothing tonight.
 TArray<FItem> Answering(const FS47NightLineIn& In,int32 Hour)
 {
  TArray<FItem> Out;
  const uint32 V=Mix(uint32(In.Seed),uint32(In.Night))%3u;
  // The big night, the three nights after (FS47Happenings: 1420 talks about it). Earl's own words; the callers have theirs.
  if(Hour==20&&In.BigNight>0&&In.Night>In.BigNight&&In.Night<=In.BigNight+3)
  {
   const FString Where=In.BigPlace.IsEmpty()?FString(TEXT("out past the dishes")):FString(TEXT("out toward "))+Said(In.BigPlace);
   static const TCHAR* const Big[]={
    TEXT("Phones haven't quit since the other night. Everybody saw it {where}, and nobody saw the same thing. I'll take your calls. I won't take sides."),
    TEXT("Still getting calls about the other night, {where}. The sheriff's office says to quit calling the sheriff's office."),
    TEXT("A few of you are still asking about the other night, {where}. I don't know any more than you do. Less, probably.")};
   Out.Add(Host(FString::Printf(TEXT("rx_big%d"),FMath::Clamp(In.Night-In.BigNight,1,3)),FString(Big[FMath::Clamp(In.Night-In.BigNight,1,3)-1]).Replace(TEXT("{where}"),*Where)));
  }
  // A tip of the player's that Earl read, the night or two after (FS47RadioTips: TOWN-USE-20261108).
  if(Hour==21&&!In.TipPlace.IsEmpty()&&In.TipNight>0&&In.Night>In.TipNight&&In.Night<=In.TipNight+2)
  {
   static const TCHAR* const Tip[]={
    TEXT("Phones lit up after that note from the dishes about {place}. Most of you saw nothing. One of you saw a coyote. Thank you all the same."),
    TEXT("About that note from out at the dishes, {place}: nobody's called to say they saw a thing. I'm reading that as good news."),
    TEXT("Whoever's working nights at the dishes, folks are still talking about {place}. You've given this town something to do.")};
   Out.Add(Host(TEXT("rx_tip"),FString(Tip[V]).Replace(TEXT("{place}"),*Said(In.TipPlace))));
  }
  // The county's trust (FS47FreeformSession::SheriffTrust): the sheriff's office has a word for the station.
  if(Hour==22&&In.SheriffTrust>=2)Out.Add(Host(TEXT("rx_sheriff"),TEXT("The sheriff's office called to say thank you to whoever's keeping that log out at the observatory. I don't know what that means. I'm passing it on.")));
  // Last night's records (the night log): a time, and which way from the dishes, as the bearing on the map has it.
  if(Hour==22)for(const FS47NightLineIn::FLogged& L:In.Logged)
  {
   const FString When=L.Clock>=0?FString::Printf(TEXT(" a little after %s"),*SafeTime(L.Clock)):FString();
   const FString Way=L.Az>=0?FString::Printf(TEXT(" off to the %s of the dishes"),*S47Hap::Compass(L.Az)):FString(TEXT(" out past the dishes"));
   if(L.Kind==TEXT("landing")){Out.Add(Host(TEXT("rx_land"),FString::Printf(TEXT("Sheriff's office says they had a couple of calls last night about lights coming down low%s,%s. Flares off the range, they figure. That's what they figure."),*Way,*When)));break;}
   if(L.Kind==TEXT("burst")){Out.Add(Host(TEXT("rx_burst"),FString::Printf(TEXT("Some of you lost the TV picture last night%s. Snow for a second, then back. If you live%s, that was you."),*When,*Way)));break;}
   if(L.Kind==TEXT("dark")){Out.Add(Host(TEXT("rx_dark"),FString::Printf(TEXT("Caliche lost the lights last night%s. The co-op says it was a transformer. The co-op always says it was a transformer."),*When)));break;}
   if(L.Kind==TEXT("windmill")){Out.Add(Host(TEXT("rx_windmill"),FString::Printf(TEXT("Folks out by the Baca lease heard the windmill hammering three beats last night%s in a dead calm. Loose pump rod, county says."),*When)));break;}
   if(L.Kind==TEXT("dishes")){Out.Add(Host(TEXT("rx_dishes"),FString::Printf(TEXT("Folks south of the mesa saw the big observatory dishes turn together last night%s without a soul at the fence. Regular calibration, I'm told."),*When)));break;}
   if(L.Kind==TEXT("shed")){Out.Add(Host(TEXT("rx_shed"),FString::Printf(TEXT("Word at the diner is somebody knocked the latch clean off the Alderete feed shed last night%s. Bold coyotes we got this spring."),*When)));break;}
   if(L.Kind==TEXT("road")){Out.Add(Host(TEXT("rx_road"),FString::Printf(TEXT("Two drivers called in a very tall pedestrian past the turnoff last night%s. State highway inspector, likely. Prefers not to blink."),*When)));break;}
  }
  return Out;
 }
}

TArray<TSharedPtr<FS47RadioSeg>> S47NightLine::Hour(const FS47NightLineIn& In,int32 Hour,TArray<FString>* OutIds,TArray<ES47Allowed>* OutTiers)
{
 Hour=FMath::Clamp(Hour,20,27);
 const uint32 Seed=uint32(In.Seed);const int32 Night=FMath::Max(1,In.Night);
 // CRIT9: Earl's recorded "Thirty-eight on the bank sign, and the wind has laid down" only in the midnight hour of a still night
 // whose low is at most thirty-eight (and then the weather in the same hour says thirty-eight right now); the comet only under a sky
 // that is not mostly cloudy. Otherwise the slot's written stand-in (the same slot, so nothing comes twice).
 const S47Weather::FDay WxToday=S47Weather::Day(In.Seed,Night),WxNext=S47Weather::Forecast(In.Seed,Night,Night+1);
 bool bColdSaid=false;
 const auto Earl=[&](int32 K)
 {
  const FPiece& E=EARL[Pick(UE_ARRAY_COUNT(EARL),3,Night,K,Seed,0x4541524cu)];
  if(FCString::Strcmp(E.Id,TEXT("rec_cold"))==0)
  {
   if(Hour==24&&WxToday.NightStorm<=.2f&&WxNext.LowF<=38){bColdSaid=true;return Of(E,ES47Allowed::Hint);}
   return Of(EARL_MILD,ES47Allowed::Hint);
  }
  // REAL-1986-20261108: a line naming a real event of 1986 only on a date it may be said (the comet to the end of May).
  if(!S47LedgerText::RealSayable(E.T1,In.MonthDay))return Of(EARL_LATE,ES47Allowed::Hint);
  if(FCString::Strcmp(E.Id,TEXT("rec_comet"))==0&&WxToday.CloudNight>=.5f)return Of(S47LedgerText::RealSayable(EARL_CLOUD.T1,In.MonthDay)?EARL_CLOUD:EARL_LATE,ES47Allowed::Hint);
  return Of(E,ES47Allowed::Hint);
 };
 const auto Caller=[&](int32 K){return Of(SLEEPLESS[Pick(UE_ARRAY_COUNT(SLEEPLESS),3,Night,K,Seed,0x534c4550u)],ES47Allowed::Hint);};
 // In the hour the tier allows, and never earlier: before midnight a hint, the hour from one a glimpse, from two what came close.
 const auto Strange=[&](const FPiece* List,int32 N,ES47Allowed Tier,uint32 Salt){return Of(List[Pick(N,1,Night,0,Seed,Salt)],Tier);};

 FHourPlan P;
 // The hour's talk, in order, with a record or two after each.
 TArray<FItem> Talk;
 if(Hour==20)Talk.Add(HostAt(TEXT("op_on"),TEXT("Good evening. This is fourteen-twenty, Caliche, New Mexico, and this is the Night Line. I'm Earl, and I'm with you till four. It's {time}.")));
 else if(Hour==24)
 {
  // Earl's recorded call, the words his recording has (the time is his own recorded time words).
  FItem Call;Call.Id=TEXT("op_rec");
  Call.Lines.Add(FS47RadioLine(TEXT("This is the Night Line on fourteen-twenty, Caliche. We are on till four."),TEXT("host")));
  Call.Lines.Add(FS47RadioLine([](double C){return FString(TEXT("It's "))+SafeTime(C)+FString(TEXT(" in Caliche."));},TEXT("host")));
  Talk.Add(Call);
 }
 else{const int32 V=int32(Mix(Seed^0x43414c4cu,uint32(Night*32+Hour))%UE_ARRAY_COUNT(CALLS));Talk.Add(HostAt(FString::Printf(TEXT("op%d"),V),CALLS[V]));}
 Talk.Append(Answering(In,Hour));
 // REAL-1986-20261108: the news at ten and at midnight (nothing with s47.news.Real1986 at 0).
 if(Hour==22||Hour==24){const FItem Bulletin=News(In,Hour);if(!Bulletin.Lines.IsEmpty())Talk.Add(Bulletin);}
 switch(Hour)
 {
  // RADIO-CONTENT-20261118: a sponsor at ten and at midnight, Earl and a third caller at eleven, the station between the records at
  // one and at three, and tonight's own thing (once it has come) at eleven and at two.
  case 20:Talk.Add(Notice(In,0));Talk.Add(Weather(In,Hour));Talk.Add(Earl(0));break;
  case 21:Talk.Add(Caller(0));Talk.Add(Road(In,0));Talk.Add(Strange(STRANGE_HINT,UE_ARRAY_COUNT(STRANGE_HINT),ES47Allowed::Hint,0x48494e54u));break;
  case 22:Talk.Add(Notice(In,1));Talk.Add(Ad(In,0));Talk.Add(Weather(In,Hour));break;
  case 23:Talk.Add(Road(In,1));Talk.Add(Earl(2));Talk.Append(Tonight(In,1));Talk.Add(Caller(2));break;
  case 24:Talk.Add(Earl(1));Talk.Add(Ad(In,1));Talk.Add(Weather(In,Hour,bColdSaid?38:-1));break;
  case 25:Talk.Add(StationId(In,0));Talk.Add(Strange(STRANGE_GLIMPSE,UE_ARRAY_COUNT(STRANGE_GLIMPSE),ES47Allowed::Glimpse,0x474c494du));break;
  case 26:Talk.Add(Strange(STRANGE_FULL,UE_ARRAY_COUNT(STRANGE_FULL),ES47Allowed::Full,0x46554c4cu));Talk.Append(Tonight(In,2));Talk.Add(Weather(In,Hour));break;
  default:Talk.Add(Caller(1));Talk.Add(StationId(In,1));break;
 }
 // A stretch of static once or twice a night: always in one of the late hours, sometimes before midnight too.
 const int32 QuietHour=24+int32(Mix(Seed^0x51484f55u,uint32(Night))%3u);
 const bool bQuiet=Hour==QuietHour||(Hour==22&&Roll(Seed,Night,0x51323232u)<.5);
 int32 K=0;
 for(int32 I=0;I<Talk.Num();++I)
 {
  AddTalk(P,Talk[I]);
  // A short follow-up before the first record at nine. Keep the station call, songs,
  // the tip and other reactions. The live Slot on the previous night may have been busy.
  if(I==0&&Hour==21&&!In.LurePlace.IsEmpty())
   AddTalk(P,Host(TEXT("rx_lure"),FString::Printf(TEXT("About that hum out by %s last night. If it starts up again, hold the phone out the window. I'd like to hear it myself."),*In.LurePlace)));
  AddRecord(P,In,Hour,K++,I>0);
  if(I==1&&bQuiet)AddQuiet(P,In,Hour);
  const bool bIntro=(K&1)==0;AddRecord(P,In,Hour,K++,bIntro);
 }
 // The last hour: toward its end, Earl says what is left.
 if(Hour==27){while(P.Secs<2700){const bool bIntro=(K%3)!=2;AddRecord(P,In,Hour,K++,bIntro);}AddTalk(P,Host(TEXT("op_late"),TEXT("Getting on toward four. A few more records, and then the anthem.")));}
 // Records to the end of the hour and a little past it: the next hour's call cuts in at its own time.
 while(P.Secs<3900){const bool bIntro=(K%3)!=2;AddRecord(P,In,Hour,K++,bIntro);}
 if(OutIds)*OutIds=P.Ids;
 if(OutTiers)*OutTiers=P.Tiers;
 return P.Segs;
}

void S47NightLine::ReadLogged(const FString& Text,double& OutClock,double& OutAz)
{
 OutClock=-1;OutAz=-1;
 FRegexMatcher T(FRegexPattern(TEXT("^At ([0-9]{2}):([0-9]{2})")),Text);
 if(T.FindNext())OutClock=FCString::Atoi(*T.GetCaptureGroup(1))*3600.+FCString::Atoi(*T.GetCaptureGroup(2))*60.;
 FRegexMatcher A(FRegexPattern(TEXT("about ([0-9]{1,3}) degrees from SARO")),Text);
 if(A.FindNext())OutAz=FCString::Atod(*A.GetCaptureGroup(1));
}

bool S47NightLine::Fill(const US47Main* M,FS47NightLineIn& In)
{
 if(!M||!M->IsFreeform()||!M->Freeform)return false;
 const FS47FreeformSession& F=*M->Freeform;
 In=FS47NightLineIn();
 const FName Lure=FS47HiveFieldManifest::LastNightLure(F);
 if(Lure==TEXT("barn_yard"))In.LurePlace=TEXT("the Alderete barn");
 else if(Lure==TEXT("gate_west"))In.LurePlace=TEXT("the west gate at the observatory");
 In.Night=FMath::Max(1,F.Day());In.Seed=F.Seed();In.SheriffTrust=F.SheriffTrust();In.TownTrust=F.TownTrust();
 {const FDateTime On=F.Date();In.MonthDay=On.GetMonth()*100+On.GetDay();} // REAL-1986-20261108
 if(F.Happenings.IsValid()){In.BigNight=FMath::Max(0,F.Happenings->BigLatest());In.BigPlace=F.Happenings->BigPlaceTitle();} // CHAIN-4-20261109: the latest round's
 if(F.Tips.IsValid())for(const FS47RadioTips::FGiven& G:F.Tips->Given())
 {
  if(G.Stage<1||G.ReadDay<=0||G.ReadDay>=In.Night||G.ReadDay<In.TipNight)continue;
  In.TipNight=G.ReadDay;
  In.TipPlace=F.EventPlaces.IsValid()?F.EventPlaces->TitleOf(G.Place):FS47Places::Def(G.Place)?FString(FS47Places::Def(G.Place)->Title):FString();
  if(In.TipPlace==TEXT("somewhere out there"))In.TipPlace.Empty();
 }
 // RADIO-CONTENT-20261118: what has come tonight already and still stands out there (never one still to come).
 if(F.Happenings.IsValid())
 {
  FString Event,Title;double X=0,Z=0;bool bAhead=false;
  if(F.Happenings->OutTonight(FS47FreeformSession::NightOf(F.Clock()),Event,Title,X,Z,bAhead)&&!bAhead)In.TonightKind=Event;
 }
 // RADIO-SHOWS-20261124: the latest nights of what the programmes echo (S47RadioShows)
 for(const TPair<FString,int32>& K:F.FindingDayMap())
 {
  if(K.Key.StartsWith(TEXT("taken-")))In.LostNight=FMath::Max(In.LostNight,K.Value);
  else if(K.Key.StartsWith(TEXT("blackout_d")))In.DarkNight=FMath::Max(In.DarkNight,K.Value);
  else if(K.Key.StartsWith(TEXT("array_burst_d")))In.ArrayNight=FMath::Max(In.ArrayNight,K.Value);
 }
 // Last night's records, by the keys the night's events keep (FS47Happenings, S47FirstDay, S47SpineWeek1, S47WeekCase).
 const int32 Last=In.Night-1;
 const TPair<const TCHAR*,const TCHAR*> Keys[]={
  {TEXT("landing_seen_d"),TEXT("landing")},{TEXT("landing_logged_d"),TEXT("landing")},{TEXT("array_burst_d"),TEXT("burst")},{TEXT("blackout_d"),TEXT("dark")},
  {TEXT("windmill_knock_d"),TEXT("windmill")},{TEXT("road_glimpse_d"),TEXT("road")},{TEXT("road_tracks_d"),TEXT("road")},
  {TEXT("weekcase_shed_a_d"),TEXT("shed")},{TEXT("weekcase_shed_b_d"),TEXT("shed")},{TEXT("weekcase_shed_c_d"),TEXT("shed")},
  {TEXT("weekcase_shed_d_d"),TEXT("shed")},{TEXT("weekcase_shed_e_d"),TEXT("shed")},
  {TEXT("array_turn_d"),TEXT("dishes")},{TEXT("array_log_0214_d"),TEXT("dishes")},
 };
 if(Last>=1)for(const auto& Key:Keys)
 {
  const FString Id=FString(Key.Key)+FString::FromInt(Last);
  if(!F.HasFinding(Id))continue;
  FS47NightLineIn::FLogged L;L.Kind=Key.Value;ReadLogged(F.FindingText(Id),L.Clock,L.Az);
  if(FCString::Strcmp(Key.Key,TEXT("road_tracks_d"))==0&&L.Clock>=6.*3600.&&L.Clock<19.*3600.)L.Clock=-1;
  if(!In.Logged.ContainsByPredicate([&L](const FS47NightLineIn::FLogged& X){return X.Kind==L.Kind;}))In.Logged.Add(L);
 }
 return true;
}

bool S47NightLine::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s night line: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The pools are long enough for two weeks without a repeat (Count a night each).
 Check(UE_ARRAY_COUNT(EARL)>=42&&UE_ARRAY_COUNT(SLEEPLESS)>=42&&UE_ARRAY_COUNT(ADS)>=28&&UE_ARRAY_COUNT(STATION_IDS)>=28&&UE_ARRAY_COUNT(STRANGE_HINT)>=14&&UE_ARRAY_COUNT(STRANGE_GLIMPSE)>=14&&UE_ARRAY_COUNT(STRANGE_FULL)>=14&&UE_ARRAY_COUNT(NOTICES)>=28,
  TEXT("every list holds two weeks of nights without saying anything twice"));
 // Words a voice on the air never says, beyond the night events' own filter: the radio tips' (no British spelling, no make).
 static const TCHAR* const NotSaid[]={TEXT("kerb"),TEXT("petrol"),TEXT("lorry"),TEXT("kinski"),TEXT("tyre"),TEXT("tyres"),TEXT("grey"),TEXT("colour"),TEXT("programme"),TEXT("cadillac"),TEXT("chevy"),TEXT("ford"),TEXT("jeep")};
 const auto Plain=[](const FString& Text)
 {
  if(!S47Hap::Clean(Text))return false;
  FString L=Text.ToLower(),W;TArray<FString> Words;
  for(const TCHAR C:L){if(FChar::IsAlpha(C))W.AppendChar(C);else if(!W.IsEmpty()){Words.Add(W);W.Reset();}}
  if(!W.IsEmpty())Words.Add(W);
  for(const FString& X:Words)for(const TCHAR* Bad:NotSaid)if(X==Bad)return false;
  for(const TCHAR* Far:{TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("flying")})if(L.Contains(Far))return false;
  return Text.Len()<260;
 };
 for(const int32 Seed:{470001,1986,90210})
 {
  TSet<FString> Nights;TMap<FString,int32> FirstNight;bool bRepeat=false,bTier=true,bClean=true,bStrange=true;FString Repeat,Tier,Dirty;
  for(int32 Night=1;Night<=30;++Night)
  {
   FS47NightLineIn In;In.Night=Night;In.Seed=Seed;FString Whole;int32 Glimpses=0,Fulls=0;
   for(int32 H=20;H<=27;++H)
   {
    TArray<FString> Ids;TArray<ES47Allowed> Tiers;const auto Segs=Hour(In,H,&Ids,&Tiers);
    for(int32 I=0;I<Ids.Num();++I)
    {
     Whole+=Ids[I]+TEXT(" ");
     // Before midnight only hints; nothing ever holds more than its hour allows.
     const ES47Allowed Allowed=S47NightTiers::At(FMath::Fmod(double(H),24.)+.01,Night);
     if(uint8(Tiers[I])>uint8(Allowed)||(H<24&&Tiers[I]!=ES47Allowed::Hint)){bTier=false;Tier=FString::Printf(TEXT("%s at %d, night %d"),*Ids[I],H,Night);}
     Glimpses+=Tiers[I]==ES47Allowed::Glimpse;Fulls+=Tiers[I]==ES47Allowed::Full;
     // The written ones (Earl's, the callers', the town's and the roads') never twice in the first two weeks.
     const FString& Id=Ids[I];
     const bool bWritten=Id.StartsWith(TEXT("e"))||Id.StartsWith(TEXT("c"))||Id.StartsWith(TEXT("h"))||Id.StartsWith(TEXT("g"))||Id.StartsWith(TEXT("f"))||Id.StartsWith(TEXT("rec_"))||Id.StartsWith(TEXT("an"))||Id.StartsWith(TEXT("rd"))||Id.StartsWith(TEXT("ad"));
     if(bWritten&&Night<=14)
     {
      if(const int32* Was=FirstNight.Find(Id)){bRepeat=true;Repeat=FString::Printf(TEXT("%s on nights %d and %d"),*Id,*Was,Night);}
      else FirstNight.Add(Id,Night);
     }
    }
    for(const auto& S:Segs)for(const FS47RadioLine& L:S->Lines)for(const double At:{H*3600.+600,H*3600.+47*60})
    {const FString Text=L.At(FMath::Fmod(At,86400.));if(!Plain(Text)){bClean=false;Dirty=Text.Left(80);}}
   }
   bStrange&=Glimpses==1&&Fulls==1;
   Nights.Add(Whole);
  }
  Check(Nights.Num()==30,FString::Printf(TEXT("seed %d: no two of nights 1 to 30 have the same programme"),Seed));
  Check(!bRepeat,FString::Printf(TEXT("seed %d: nothing written is said twice before the third week%s"),Seed,bRepeat?*(TEXT(": ")+Repeat):TEXT("")));
  Check(bTier,FString::Printf(TEXT("seed %d: before midnight only hints, a far glimpse from one, what came close from two%s"),Seed,bTier?TEXT(""):*(TEXT(": ")+Tier)));
  Check(bStrange,FString::Printf(TEXT("seed %d: one far glimpse and one close call a night, no more"),Seed));
  Check(bClean,FString::Printf(TEXT("seed %d: the text filter lets every line through, the time checks too%s"),Seed,bClean?TEXT(""):*(TEXT(": ")+Dirty)));
 }
 // Every written line, whatever night it would come on.
 {
  bool bAll=true;FString Bad;
  const auto Each=[&](const FPiece* List,int32 N){for(int32 I=0;I<N;++I)for(const TCHAR* T:{List[I].T1,List[I].T2,List[I].T3})if(T&&!Plain(T)){bAll=false;Bad=FString(T).Left(80);}};
  Each(EARL,UE_ARRAY_COUNT(EARL));Each(&EARL_MILD,1);Each(&EARL_CLOUD,1);Each(&EARL_LATE,1);Each(SLEEPLESS,UE_ARRAY_COUNT(SLEEPLESS));Each(STRANGE_HINT,UE_ARRAY_COUNT(STRANGE_HINT));Each(STRANGE_GLIMPSE,UE_ARRAY_COUNT(STRANGE_GLIMPSE));Each(STRANGE_FULL,UE_ARRAY_COUNT(STRANGE_FULL));Each(TONIGHT,UE_ARRAY_COUNT(TONIGHT));
  for(const TCHAR* T:ADS)if(!Plain(T)){bAll=false;Bad=FString(T).Left(80);}
  for(const TCHAR* T:STATION_IDS)if(!Plain(T)){bAll=false;Bad=FString(T).Left(80);}
  for(const TCHAR* T:QUIET)if(!Plain(T)){bAll=false;Bad=FString(T).Left(80);}
  for(const TCHAR* T:NOTICES)for(const TCHAR* D:NOTICE_DAYS)if(!Plain(FString(T).Replace(TEXT("{day}"),D))){bAll=false;Bad=FString(T).Left(80);}
  // CRIT9: a day is only a day, so a notice never has two times of day ("Thursday at seven ... First pitch at four").
  for(const TCHAR* D:NOTICE_DAYS)for(const TCHAR* W:{TEXT(" at "),TEXT("morning"),TEXT("afternoon"),TEXT("evening"),TEXT("night")})if(FString(D).Contains(W)){bAll=false;Bad=D;}
  for(const TCHAR* R:ROADS)for(const TCHAR* C:ROAD_IS)if(!Plain(FString(R)+TEXT(" ")+C)){bAll=false;Bad=FString(R)+TEXT(" ")+C;}
  for(const FRecord& R:RECORDS)for(const TCHAR* I:INTROS)if(!Plain(FString(I).Replace(TEXT("{title}"),R.Title).Replace(TEXT("{artist}"),R.Artist))){bAll=false;Bad=R.Title;}
  for(int32 N=0;N<110;++N)bAll&=!Number(N).Contains(TEXT("forty-seven"));
  Check(bAll,FString(TEXT("the text filter lets through every written line, notice, road, record and number"))+(bAll?TEXT(""):*(TEXT(": ")+Bad)));
 }

 // REAL-1986-20261108: the bulletins. Plain words and no numeral, each item only on its own dates (with the real windows too), a
 // bulletin at ten and at midnight, the weather desk's line in it, and nothing at all with the cvar at 0.
 {
  bool bWords=true,bDates=true,bBoth=true,bOff=true;FString Why;
  for(const FNews& E:NEWS){if(!Plain(E.Text)){bWords=false;Why=FString(E.Text).Left(60);}for(const TCHAR C:FString(E.Text))if(FChar::IsDigit(C)){bWords=false;Why=FString(E.Text).Left(60);}}
  for(const int32 Md:{0,413,415,420,429,505,525,526,601,610})for(int32 Night=1;Night<=6;++Night)
  {
   FS47NightLineIn In;In.Night=Night;In.Seed=1986;In.MonthDay=Md;
   TArray<FString> A,B;Hour(In,22,&A);Hour(In,24,&B);
   bBoth&=A.ContainsByPredicate([](const FString& Id){return Id.StartsWith(TEXT("nw"));})&&B.ContainsByPredicate([](const FString& Id){return Id.StartsWith(TEXT("nw"));});
   for(const int32 H:{22,24})
   {
    const FItem Item=News(In,H);
    if(Item.Lines.Num()!=3||!Item.Lines[2].At(0).StartsWith(TEXT("And the weather desk"))){bBoth=false;continue;}
    const FString Said=Item.Lines[1].At(0);
    for(const FNews& E:NEWS)if(Said==E.Text&&!NewsOn(E,Md)){bDates=false;Why=FString::Printf(TEXT("%d: %s"),Md,*Said.Left(50));}
    bDates&=S47LedgerText::RealSayable(Said,Md);
   }
  }
  if(IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.news.Real1986")))
  {
   const int32 Was=Cv->GetInt();Cv->Set(0,ECVF_SetByCode);
   FS47NightLineIn In;In.Night=3;In.Seed=1986;In.MonthDay=505;
   TArray<FString> A;Hour(In,22,&A);bOff=News(In,22).Lines.IsEmpty()&&!A.ContainsByPredicate([](const FString& Id){return Id.StartsWith(TEXT("nw"));});
   Cv->Set(Was,ECVF_SetByCode);
  }
  Check(bWords&&bDates&&bBoth&&bOff,FString(TEXT("REAL-1986: the news at ten and at midnight (Chernobyl from 28 April, the Libya raid from 15 April, the comet, Challenger, Hands Across America to 25 May, gas prices, the weather desk) in plain words and each only on its dates; none with s47.news.Real1986 at 0"))+((bWords&&bDates&&bBoth&&bOff)?TEXT(""):*FString::Printf(TEXT(": words %d, dates %d, both %d, off %d %s"),bWords,bDates,bBoth,bOff,*Why)));
 }
 // CRIT9: Earl's recorded cold line never against the weather of its hour, the comet never under a mostly cloudy night.
 {
  bool bFits=true;FString Why;
  for(const int32 Seed:{470001,1986,90210,7,123})for(int32 Night=1;Night<=40;++Night)for(const int32 H:{20,24})
  {
   FS47NightLineIn In;In.Night=Night;In.Seed=Seed;TArray<FString> Ids;const auto Segs=Hour(In,H,&Ids);
   const S47Weather::FDay T=S47Weather::Day(Seed,Night),Nx=S47Weather::Forecast(Seed,Night,Night+1);
   if(Ids.Contains(TEXT("rec_cold")))
   {
    bool bNow38=false;for(const auto& S:Segs)for(const FS47RadioLine& L:S->Lines)bNow38|=L.At(0).Contains(TEXT("thirty-eight degrees in Caliche right now"));
    if(H!=24||T.NightStorm>.2f||Nx.LowF>38||!bNow38){bFits=false;Why=FString::Printf(TEXT("rec_cold, seed %d night %d at %d"),Seed,Night,H);}
   }
   if(Ids.Contains(TEXT("rec_comet"))&&T.CloudNight>=.5f){bFits=false;Why=FString::Printf(TEXT("rec_comet under cloud, seed %d night %d"),Seed,Night);}
  }
  Check(bFits,FString(TEXT("Earl's recorded cold night and comet only on a night that is so"))+(bFits?TEXT(""):*(TEXT(": ")+Why)));
 }
 // REAL-1986-20261108: nothing on the air names a real event of 1986 on a date it may not be said (S47LedgerText::RealSayable, the
 // paper's gate): the comet is talked of in May and never in June, its slot then gets the written stand-in; with no date, as before.
 {
  bool bSayable=true;FString Said;int32 CometMay=0,CometJune=0,LateJune=0,LateNone=0;
  for(const int32 Md:{0,413,427,515,531,601,620})for(const int32 Seed:{470001,1986,7})for(int32 Night=1;Night<=30;++Night)for(int32 H=20;H<=27;++H)
  {
   FS47NightLineIn In;In.Night=Night;In.Seed=Seed;In.MonthDay=Md;TArray<FString> Ids;const auto Segs=Hour(In,H,&Ids);
   for(const auto& Sg:Segs)for(const FS47RadioLine& L:Sg->Lines){const FString T=L.At(0);if(!S47LedgerText::RealSayable(T,Md)){bSayable=false;Said=FString::Printf(TEXT("%d: %s"),Md,*T.Left(60));}}
   const bool bComet=Ids.Contains(TEXT("rec_comet"))||Ids.Contains(TEXT("e_cloud")),bLate=Ids.Contains(TEXT("e_late"));
   if(Md==515&&bComet)++CometMay;
   if(Md>=601&&bComet)++CometJune;
   if(Md>=601&&bLate)++LateJune;
   if(Md==0&&bLate)++LateNone;
  }
  Check(bSayable&&CometMay>0&&CometJune==0&&LateJune>0&&LateNone==0,FString::Printf(TEXT("REAL-1986: the Night Line holds real events to their dates: the comet %d times in mid-May, %d in June (its stand-in %d), the stand-in %d times with no date%s"),
   CometMay,CometJune,LateJune,LateNone,bSayable?TEXT(""):*(TEXT(": ")+Said)));
 }
 // What the player has done comes back on the air.
 {
  FS47NightLineIn In;In.Night=5;In.Seed=1986;In.SheriffTrust=2;In.BigNight=3;In.BigPlace=TEXT("the windmill on the Baca lease");In.TipPlace=TEXT("the old mine");In.TipNight=4;
  FS47NightLineIn::FLogged L;L.Kind=TEXT("landing");L.Clock=2*3600+14*60;L.Az=63;In.Logged.Add(L);
  TArray<FString> All;FString Land;
  for(int32 H=20;H<=27;++H){TArray<FString> Ids;const auto Segs=Hour(In,H,&Ids);All.Append(Ids);if(H==22)for(const auto& S:Segs)for(const FS47RadioLine& X:S->Lines)if(X.At(0).Contains(TEXT("lights coming down")))Land=X.At(0);}
  Check(All.Contains(TEXT("rx_big2"))&&All.Contains(TEXT("rx_tip"))&&All.Contains(TEXT("rx_sheriff"))&&All.ContainsByPredicate([](const FString& Id){return Id.EndsWith(TEXT("+trust"));}),
   TEXT("the big night, a tip Earl read and the county's trust are talked of the nights after"));
  Check(Land.Contains(TEXT("north-east"))&&Land.Contains(TEXT("two fourteen"))&&Plain(Land),TEXT("last night's landing comes back with its time and its side of the dishes, as the log has them"));
  In.LurePlace=TEXT("the Alderete barn");
  int32 FollowUps=0;bool bWindow=true;
  for(int32 H=20;H<=27;++H)
  {
   TArray<FString> Ids;const auto Segs=Hour(In,H,&Ids);
   for(const auto& Id:Ids)if(Id==TEXT("rx_lure")){++FollowUps;bWindow&=H==21;}
   if(H==21)bWindow&=Ids.Contains(TEXT("rx_tip"))&&Ids.IsValidIndex(1)&&Ids[1]==TEXT("rx_lure")
    &&Segs.IsValidIndex(1)&&Segs[1]->Lines.Num()==1&&Segs[1]->Lines[0].At(0).Contains(In.LurePlace)&&Plain(Segs[1]->Lines[0].At(0));
  }
  Check(FollowUps==1&&bWindow,TEXT("one follow-up after the nine o'clock call, preserving the tip and naming the landmark"));
  FS47NightLineIn None;None.Night=5;None.Seed=1986;TArray<FString> Quiet;for(int32 H=20;H<=27;++H){TArray<FString> Ids;Hour(None,H,&Ids);Quiet.Append(Ids);}
  Check(!Quiet.ContainsByPredicate([](const FString& Id){return Id.StartsWith(TEXT("rx_"))||Id.EndsWith(TEXT("+trust"));}),TEXT("with nothing done, nothing said about it"));
  double C=0,A=0;ReadLogged(TEXT("At 02:14 lights came down out on the land, about 63 degrees from SARO, give or take 12, and went out on the ground."),C,A);
  Check(FMath::IsNearlyEqual(C,2*3600.+14*60)&&FMath::IsNearlyEqual(A,63.),TEXT("a night log line's time and bearing are read back"));
  bool bWeekRx=true;
  for(const TCHAR* Kind:{TEXT("windmill"),TEXT("dishes"),TEXT("shed"),TEXT("road")})
  {
   FS47NightLineIn W;W.Night=5;W.Seed=1986;FS47NightLineIn::FLogged WL;WL.Kind=Kind;WL.Clock=2*3600+14*60;W.Logged.Add(WL);
   TArray<FString> Ids;const auto Segs=Hour(W,22,&Ids);
   const FString Expect=FString(TEXT("rx_"))+Kind;
   bWeekRx&=Ids.Contains(Expect);
   for(const auto& S:Segs)for(const FS47RadioLine& X:S->Lines)bWeekRx&=Plain(X.At(22*3600));
  }
  Check(bWeekRx,TEXT("nights 1 to 7 spine kinds come back cleanly on 1420 answering"));
 }
 // RADIO-CONTENT-20261118: tonight's own thing once it has come, at eleven and at two, from every kind that can come; nothing without.
 {
  bool bBoth=true;FString Missing;
  for(const TCHAR* Kind:{TEXT("landing"),TEXT("carcass"),TEXT("cattle_ring"),TEXT("missing_person"),TEXT("stranded_rv"),TEXT("cb_stranded"),TEXT("windmill_knock"),TEXT("road_glimpse")})
  {
   FS47NightLineIn In;In.Night=4;In.Seed=1986;In.TonightKind=Kind;TArray<FString> Ids23,Ids26,Alone;Hour(In,23,&Ids23);Hour(In,26,&Alone);
   In.TonightFirst=Kind;Hour(In,26,&Ids26);
   // the second call only after the first was on the air
   if(!Ids23.Contains(FString::Printf(TEXT("tn_%s1"),Kind))||!Ids26.Contains(FString::Printf(TEXT("tn_%s2"),Kind))||Alone.ContainsByPredicate([](const FString& Id){return Id.StartsWith(TEXT("tn_"));})){bBoth=false;Missing=Kind;}
  }
  FS47NightLineIn None;None.Night=4;None.Seed=1986;TArray<FString> Any;for(int32 H=20;H<=27;++H){TArray<FString> Ids;Hour(None,H,&Ids);Any.Append(Ids);}
  Check(bBoth&&!Any.ContainsByPredicate([](const FString& Id){return Id.StartsWith(TEXT("tn_"));}),FString(TEXT("tonight's own thing comes back on the air once it has come (the second call only after the first was on), and nothing when nothing has"))+(bBoth?TEXT(""):*(TEXT(": ")+Missing)));
 }
 // RADIO-CONTENT-20261118: no line of any list is written twice, and every id is its own.
 {
  TSet<FString> Ids,Texts;bool bOwn=true;FString Twice;
  const auto Own=[&](const FString& Id,const FString& Text){if(Ids.Contains(Id)||Texts.Contains(Text)){bOwn=false;Twice=Id+TEXT(" ")+Text.Left(40);}Ids.Add(Id);Texts.Add(Text);};
  for(const auto& List:{TPair<const FPiece*,int32>(EARL,UE_ARRAY_COUNT(EARL)),TPair<const FPiece*,int32>(SLEEPLESS,UE_ARRAY_COUNT(SLEEPLESS)),TPair<const FPiece*,int32>(STRANGE_HINT,UE_ARRAY_COUNT(STRANGE_HINT)),
   TPair<const FPiece*,int32>(STRANGE_GLIMPSE,UE_ARRAY_COUNT(STRANGE_GLIMPSE)),TPair<const FPiece*,int32>(STRANGE_FULL,UE_ARRAY_COUNT(STRANGE_FULL)),TPair<const FPiece*,int32>(TONIGHT,UE_ARRAY_COUNT(TONIGHT))})
   for(int32 I=0;I<List.Value;++I)Own(List.Key[I].Id,List.Key[I].T1);
  int32 N=0;for(const TCHAR* T:NOTICES)Own(FString::Printf(TEXT("an%d"),N++),T);
  N=0;for(const TCHAR* T:ADS)Own(FString::Printf(TEXT("ad%d"),N++),T);
  N=0;for(const TCHAR* T:STATION_IDS)Own(FString::Printf(TEXT("sid%d"),N++),T);
  N=0;for(const TCHAR* T:INTROS)Own(FString::Printf(TEXT("mu%d"),N++),T);
  Check(bOwn,FString::Printf(TEXT("every line is written once: %d of Earl's, %d callers, %d strange, %d notices, %d sponsors, %d station breaks, %d record intros%s"),
   int32(UE_ARRAY_COUNT(EARL)),int32(UE_ARRAY_COUNT(SLEEPLESS)),int32(UE_ARRAY_COUNT(STRANGE_HINT)+UE_ARRAY_COUNT(STRANGE_GLIMPSE)+UE_ARRAY_COUNT(STRANGE_FULL)+UE_ARRAY_COUNT(TONIGHT)),
   int32(UE_ARRAY_COUNT(NOTICES)),int32(UE_ARRAY_COUNT(ADS)),int32(UE_ARRAY_COUNT(STATION_IDS)),int32(UE_ARRAY_COUNT(INTROS)),bOwn?TEXT(""):*(TEXT(": ")+Twice)));
 }
 // The hours: on from eight in the evening, off from the sign-off at four.
 Check(OnAir(20*3600)&&OnAir(23.9*3600)&&OnAir(0)&&OnAir(3.9*3600)&&!OnAir(4*3600)&&!OnAir(12*3600)&&!OnAir(19.9*3600),TEXT("1420 is on from eight in the evening to four"));
 {
  FS47NightLineIn In;In.Night=2;In.Seed=7;double Secs=0;
  for(const auto& S:Hour(In,23))Secs+=S->Kind==TEXT("talk")?2:S->Len;
  Check(Secs>=3600,TEXT("an hour's programme fills its hour"));
 }
 return OK;
}
