#include "S47RadioShows.h"
#include "S47CB.h"
#include "S47Dossier.h"
#include "S47NightLine.h"
#include "S47Radio.h"
#include "S47Media.h"
#include "S47Weather.h"
#include "S47WebAudio.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Archive.h"

// RADIO-SHOWS-20261124: see S47RadioShows.h.
namespace S47RadioShowsLocal
{
 TAutoConsoleVariable<int32> CvShows(TEXT("s47.radio.MoreShows"),1,TEXT("RADIO-SHOWS-20261124 (Tom 24 Nov: more filler on all the radios): more programmes on 1420 (woven into the Night Line's hours; its records cut short by their length, so every item of the Night Line still plays), 1230 and 1090, captioned and said as the CB's murmur, none twice on a station within 45 game minutes. 1 on, 0 the stations as before. Read at each hour (1420) and each record (1230, 1090)."));
 TAutoConsoleVariable<int32> CvFolder(TEXT("s47.radio.FolderPlaylist"),1,TEXT("RADIO-SHOWS-20261124: every .ogg or .wav in Content/Audio/Raw/media/radio/1420, /1230 and /1090 is one of that station's records (Tom's own music; no list to keep). 1 on, 0 as before. Read when the game starts."));

 uint32 Mix(uint32 A,uint32 B)
 {
  uint32 H=A*0x9E3779B1u^(B+0x7F4A7C15u+(A<<6)+(A>>2));
  H^=H>>16;H*=0x85EBCA6Bu;H^=H>>13;H*=0xC2B2AE35u;H^=H>>16;return H;
 }
 uint32 Hash(const TCHAR* S){uint32 H=2166136261u;for(;S&&*S;++S)H=(H^uint32(*S))*16777619u;return H;}
 FString Cap(FString S){if(!S.IsEmpty())S[0]=FChar::ToUpper(S[0]);return S;}
 // Story's number is never said: a minute on is as good a time (as S47NightLine's SafeTime).
 FString SafeTime(double Clock){const int32 M=FMath::FloorToInt(FMath::Fmod(FMath::Fmod(Clock,86400.)+86400.,86400.)/60.)%60;return S47Radio::SayTime(M==47?Clock+60:Clock);}
 FString Sky(float Cloud,bool bNight){return Cloud<.2f?(bNight?TEXT("clear"):TEXT("sunny")):Cloud<.5f?(bNight?TEXT("a few clouds"):TEXT("partly cloudy")):TEXT("mostly cloudy");}
 FString Feel(int32 HighF){return HighF<60?TEXT("cool"):HighF<75?TEXT("mild"):HighF<88?TEXT("warm"):TEXT("hot");}

 using S47RadioShows::FShow;using S47RadioShows::EAfter;
 // Who: the voice (S47Radio's: host, woman, man, old on 1420; roswell is 1230's announcer; far is 1090); By: the caption's name.
 constexpr const TCHAR* H=TEXT("host");constexpr const TCHAR* W=TEXT("woman");constexpr const TCHAR* Mn=TEXT("man");constexpr const TCHAR* O=TEXT("old");
 constexpr const TCHAR* A=TEXT("roswell");constexpr const TCHAR* F=TEXT("far");
 constexpr const TCHAR* None=TEXT("");constexpr const TCHAR* Caller=TEXT("a caller");constexpr const TCHAR* Farm=TEXT("farm and weather, 1230");constexpr const TCHAR* Far=TEXT("far off on 1090");

 const TArray<FShow>& Table()
 {
  static const TArray<FShow> T={
   // ---------- 1420, the Night Line: Earl and his callers (night hours 20 to 28) ----------
   {TEXT("nl_cattle"),TEXT("caliche"),20,28,EAfter::None,{
    {Mn,Caller,TEXT("Earl, I've been on hold twenty minutes to ask you one thing. What did feeder calves bring at the sale barn Tuesday?")},
    {H,None,TEXT("Steady, is what I heard. A little better on the light ones. Don't hold me to it, I'm a disc jockey.")},
    {Mn,Caller,TEXT("That's more than the paper told me.")},
    {H,None,TEXT("The paper comes out Thursday. I come out every night. That's the difference between us.")}}},
   {TEXT("nl_feedseed"),TEXT("caliche"),20,28,EAfter::None,{
    {H,None,TEXT("The Feed and Seed asked me to say the mineral blocks are in, and the stock salt you've been asking about.")},
    {H,None,TEXT("They close Saturday at noon. Get there early or get there Monday.")},
    {W,Caller,TEXT("Earl, does the Feed and Seed still take a check?")},
    {H,None,TEXT("From you, ma'am, I'd guess so. From me they want cash.")}}},
   {TEXT("nl_dog"),TEXT("caliche"),20,28,EAfter::None,{
    {W,Caller,TEXT("I'm calling about our dog. Red heeler, one ear up and one ear down, answers to Biscuit.")},
    {W,Caller,TEXT("He went under the fence Sunday night and he hasn't come home. He's never done that.")},
    {H,None,TEXT("Biscuit. Red heeler, one ear up. If you see him, call the station and I'll get word to her.")},
    {H,None,TEXT("He'll turn up, ma'am. They mostly do.")}}},
   {TEXT("nl_lights"),TEXT("caliche"),22,28,EAfter::None,{
    {O,Caller,TEXT("Earl, I'm out past the turnoff to the dishes. There's three lights sitting over the big ones. Not blinking.")},
    {H,None,TEXT("Over the telescopes? Could be the night crew up there working late.")},
    {O,Caller,TEXT("They don't move, Earl. Planes move.")},
    {H,None,TEXT("Well. Speaking of things that don't move, the county says the low water crossing on the river road is still out. Take the long way.")}}},
   {TEXT("nl_frost"),TEXT("caliche"),20,26,EAfter::None,{
    {H,None,TEXT("It's {time}. The wind has settled some. Good night to leave a window cracked, if you don't mind the dust.")},
    {Mn,Caller,TEXT("Earl, my wife says it's going to frost tonight. I say it's not. Settle it.")},
    {H,None,TEXT("I'm not getting in the middle of that. Cover the tomatoes and you're both right.")}}},
   {TEXT("nl_requests"),TEXT("caliche"),20,28,EAfter::None,{
    {H,None,TEXT("The request line is open. You call, I play something close to what you asked for.")},
    {W,Caller,TEXT("This is for my husband, hauling a load to El Paso tonight. Tell him the porch light's on.")},
    {H,None,TEXT("You hear that, driver? Porch light's on. Here's one for the road.")},
    {Mn,Caller,TEXT("And one for the girls on the night shift at the hospital in Socorro. They know who they are.")},
    {H,None,TEXT("They do now.")}}},
   {TEXT("nl_trading"),TEXT("caliche"),20,25,EAfter::None,{
    {H,None,TEXT("Trading post. You've got something you don't want, somebody out there's got something you need.")},
    {Mn,Caller,TEXT("I've got a set of tire chains, never used, and a deep freeze that runs a little loud.")},
    {H,None,TEXT("Tire chains, in this county. You must have bought them on a dare.")},
    {W,Caller,TEXT("I'm looking for a baby crib. Clean. I can pay a little or trade eggs.")},
    {H,None,TEXT("Eggs are good money at this hour. Call the station, and I'll put you two together.")}}},
   {TEXT("nl_sleepless"),TEXT("caliche"),23,28,EAfter::None,{
    {Mn,Caller,TEXT("I can't sleep, Earl. I don't want anything. I just wanted to hear somebody.")},
    {H,None,TEXT("That's what we're here for, partner. Stay on a minute.")},
    {Mn,Caller,TEXT("The coyotes quit tonight. All of them at once. That's what woke me.")},
    {H,None,TEXT("Then they're resting too. Here's a slow one.")}}},
   {TEXT("nl_school"),TEXT("caliche"),20,24,EAfter::None,{
    {H,None,TEXT("The school board meets Monday at seven in the cafeteria. The roof is on the agenda again.")},
    {H,None,TEXT("Bring a bucket, they tell me. That's a joke. Mostly.")},
    {W,Caller,TEXT("Earl, tell them the gym leaks too.")},
    {H,None,TEXT("The gym leaks too. They've heard.")}}},
   // after something happened: the two nights after it, once a night
   {TEXT("nl_after_big"),TEXT("caliche"),20,26,EAfter::Big,{
    {H,None,TEXT("Phones have been busy since the other night. I'll take two more and then we're playing records.")},
    {Mn,Caller,TEXT("Earl, my dog howled the whole time. The whole time. And every clock in the house says something different now.")},
    {H,None,TEXT("Set them by the station, friend. We're right twice a day like everybody else.")},
    {W,Caller,TEXT("My sister out on the ranch road saw it too. She won't talk about it on the phone.")},
    {H,None,TEXT("Then neither will we. Here's a record.")}}},
   {TEXT("nl_after_lost"),TEXT("caliche"),21,27,EAfter::Lost,{
    {H,None,TEXT("A couple of you called to say you lost an hour last night. Woke up, and the clock was ahead.")},
    {O,Caller,TEXT("It wasn't the power, Earl. The power was on. The kitchen clock just jumped.")},
    {H,None,TEXT("If anybody finds that hour, bring it by the station. I could use it.")},
    {H,None,TEXT("Serious, now. If somebody in your house came home late and doesn't remember the drive, let them sleep. Check on them in the morning.")}}},
   {TEXT("nl_after_dark"),TEXT("caliche"),20,26,EAfter::Dark,{
    {H,None,TEXT("The lights are back all over town, the co-op tells me. The ice cream at the diner is a total loss.")},
    {W,Caller,TEXT("Earl, when it went out, did anybody else hear a hum first? Like a big transformer, only lower?")},
    {H,None,TEXT("Ma'am, the co-op says it was a transformer. So I guess it was a transformer.")},
    {W,Caller,TEXT("Transformers don't stop the crickets.")},
    {H,None,TEXT("Next caller.")}}},
   {TEXT("nl_after_array"),TEXT("caliche"),20,27,EAfter::Array,{
    {Mn,Caller,TEXT("Earl, I drive past the dishes every morning. Last night they were all turned the same way. Low, toward the hills.")},
    {H,None,TEXT("They turn them, I'm told. That's what they do up there.")},
    {Mn,Caller,TEXT("At that hour? With nobody's car in the lot?")},
    {H,None,TEXT("Maybe the night crew walked. Here's the weather.")}}},
   // the station's own call and its sponsors
   {TEXT("id_1420a"),TEXT("caliche"),20,28,EAfter::None,{{H,None,TEXT("Fourteen-twenty AM, Caliche, New Mexico. The voice of the valley after dark.")}}},
   {TEXT("id_1420b"),TEXT("caliche"),20,28,EAfter::None,{{H,None,TEXT("Night Line requests, call the station. If the line's busy, it's busy. Call again.")}}},
   {TEXT("id_1420c"),TEXT("caliche"),20,26,EAfter::None,{{H,None,TEXT("The Mesa Diner is open late. Pie, coffee, and the Night Line on the counter radio.")}}},

   // ---------- 1230: farm and weather (the day's hours) ----------
   {TEXT("fw_weather"),TEXT("roswell"),6,23,EAfter::None,{
    {A,Farm,TEXT("Twelve-thirty farm and weather. It's {time}. Skies {sky}, and {feel} for the time of year.")},
    {A,Farm,TEXT("Wind out of the southwest, gusty on the mesas in the afternoon. Stockmen, check your tanks and your windmills.")},
    {A,Farm,TEXT("Tonight {nightsky}. Tomorrow {tomorrow}.")}}},
   {TEXT("fw_market"),TEXT("roswell"),6,15,EAfter::None,{
    {A,Farm,TEXT("The livestock market report. A good run of feeder cattle at the sale barn yesterday.")},
    {A,Farm,TEXT("Steer calves under five hundred pounds steady to a dollar higher. Heifer calves steady.")},
    {A,Farm,TEXT("Slaughter cows a dollar lower on a light test. Bulls steady.")},
    {A,Farm,TEXT("Hay holding firm. Good alfalfa in the stack, delivered, if you can find any.")}}},
   {TEXT("fw_roads"),TEXT("roswell"),6,22,EAfter::None,{
    {A,Farm,TEXT("Road conditions from the state highway department.")},
    {A,Farm,TEXT("Dry pavement on the interstate. Watch for blowing sand west of the river this afternoon.")},
    {A,Farm,TEXT("Construction on the state road east of Caliche, one lane with a flagman. Expect a short wait.")},
    {A,Farm,TEXT("And the county reminds you: cattle guards are slick when they're wet. Slow down for them.")}}},
   {TEXT("fw_church"),TEXT("roswell"),7,20,EAfter::None,{
    {A,Farm,TEXT("Church notices.")},
    {A,Farm,TEXT("The Baptist ladies will hold a bake sale Saturday morning in front of the hardware store.")},
    {A,Farm,TEXT("The Methodist youth are washing cars Saturday for their summer trip. Three dollars, and they'll do the windows.")},
    {A,Farm,TEXT("And the community chapel would like its folding chairs back from the reunion. No questions asked.")}}},
   {TEXT("fw_extension"),TEXT("roswell"),6,18,EAfter::None,{
    {A,Farm,TEXT("From the county extension office: the soil testing clinic is Wednesday afternoon. Bring a quart of dirt in a clean bag.")},
    {A,Farm,TEXT("The 4-H calf weigh-in is the first Saturday of next month. Have your papers ready.")},
    {A,Farm,TEXT("And burning permits are required in the county until the end of June. The wind doesn't care what you meant to burn.")}}},
   {TEXT("fw_grain"),TEXT("roswell"),6,14,EAfter::None,{
    {A,Farm,TEXT("Grain and feed. Corn and milo a little softer in Kansas City this morning. Wheat unchanged.")},
    {A,Farm,TEXT("Cotton steady in the valley. Pecans, no quote this week.")},
    {A,Farm,TEXT("Locally, the elevator is paying a nickel under last week for milo.")}}},
   {TEXT("fw_swap"),TEXT("roswell"),8,20,EAfter::None,{
    {A,Farm,TEXT("Swap and Shop on twelve-thirty. Call in, say it once, and leave your number with the girl at the desk.")},
    {A,Farm,TEXT("For sale: a gas range, white, works good. And two good heifers, bred.")},
    {A,Farm,TEXT("Wanted: a used post-hole digger, and a stock trailer, sixteen foot, with a good floor.")},
    {A,Farm,TEXT("Found on the county road by a windmill: a man's straw hat and one work glove. Claim them at the station.")}}},
   {TEXT("fw_garden"),TEXT("roswell"),6,21,EAfter::None,{
    {A,Farm,TEXT("It's {time}. A word for gardeners.")},
    {A,Farm,TEXT("If you set out tomatoes already, keep a bucket handy for the cold nights. It's early yet.")},
    {A,Farm,TEXT("And for the horse people: the vet in Socorro asks that you call ahead before you bring one in. They're full this week.")}}},
   {TEXT("fw_after_dark"),TEXT("roswell"),6,22,EAfter::Dark,{
    {A,Farm,TEXT("The electric co-op reports power restored to all of Caliche after last night's outage.")},
    {A,Farm,TEXT("The co-op asks folks not to call the office about it. They know. They're working on why.")},
    {A,Farm,TEXT("If you lost a freezer, keep your receipts. The co-op may help, they said. May.")}}},
   {TEXT("fw_after_big"),TEXT("roswell"),6,20,EAfter::Big,{
    {A,Farm,TEXT("The sheriff's office asks drivers to stay off the ranch roads outside Caliche today while deputies look into last night's calls.")},
    {A,Farm,TEXT("Ranchers, count your stock, and report any losses to the brand inspector.")},
    {A,Farm,TEXT("That's all the sheriff's office would say. We'll pass along anything more.")}}},
   {TEXT("fw_after_array"),TEXT("roswell"),6,20,EAfter::Array,{
    {A,Farm,TEXT("The observatory out on the flat says its antennas may move at odd hours this week. Maintenance, they say.")},
    {A,Farm,TEXT("They ask that folks not stop on the shoulder to watch. The road is narrow.")},
    {A,Farm,TEXT("Speaking for ourselves, we've seen them turn. It's something to see.")}}},
   {TEXT("fw_after_lost"),TEXT("roswell"),7,19,EAfter::Lost,{
    {A,Farm,TEXT("A note from the clinic in Socorro: if you've been feeling poorly or sleeping strange, come by Tuesday. No charge for the visit.")},
    {A,Farm,TEXT("They say there have been a few of you this week. Probably the weather.")},
    {A,Farm,TEXT("Probably.")}}},
   {TEXT("id_1230a"),TEXT("roswell"),5,24,EAfter::None,{{A,None,TEXT("Twelve-thirty AM. Markets on the hour, weather on the half hour, and the church notices on Saturday.")}}},
   {TEXT("id_1230b"),TEXT("roswell"),5,24,EAfter::None,{{A,None,TEXT("This hour of farm and weather comes to you from the Feed and Seed in Caliche. Feed, seed, fencing, and good advice free with every sack.")}}},
   {TEXT("id_1230c"),TEXT("roswell"),5,24,EAfter::None,{{A,None,TEXT("You're listening to twelve-thirty. If it grows, grazes or blows, we'll tell you about it.")}}},

   // ---------- 1090: far off at night, a line at a time through the static ----------
   {TEXT("far_preacher"),TEXT("far"),0,24,EAfter::None,{
    {F,Far,TEXT("...brothers and sisters, I want you to turn your radio up, I want you to put your hand on it...")},
    {F,Far,TEXT("...because the Lord does not sleep, and he does not ask you why you are awake at this hour...")},
    {F,Far,TEXT("...and the road you are driving tonight, friend, he has driven it before you...")},
    {F,Far,TEXT("...send your love offering to the box number I'll give you after the hymn...")}}},
   {TEXT("far_sports"),TEXT("far"),0,24,EAfter::None,{
    {F,Far,TEXT("...and that's the ballgame, folks, they win it in the tenth...")},
    {F,Far,TEXT("...our phone lines are open, call in and tell me where it all went wrong...")},
    {F,Far,TEXT("...caller, you're on the air... caller... we lost him...")},
    {F,Far,TEXT("...I'll tell you what, that bullpen couldn't hold water in a bucket...")}}},
   {TEXT("far_truckers"),TEXT("far"),0,24,EAfter::None,{
    {F,Far,TEXT("...this one goes out to all the drivers on the long haul tonight...")},
    {F,Far,TEXT("...road report: snow over the passes, chains required, coffee in the next town...")},
    {F,Far,TEXT("...if you're out there, keep it between the ditches...")}}},
   {TEXT("far_news"),TEXT("far"),0,24,EAfter::None,{
    {F,Far,TEXT("...in farm news, the price of beef holding even as the...")},
    {F,Far,TEXT("...the senator said today the bill would not come up before the...")},
    {F,Far,TEXT("...and those are the headlines at the top of the hour...")}}},
   {TEXT("far_frontera"),TEXT("far"),0,24,EAfter::None,{
    {F,Far,TEXT("...para los amigos que manejan esta noche, una canción del recuerdo...")},
    {F,Far,TEXT("...saludos a la familia en Juárez, de parte de su hijo en Denver...")},
    {F,Far,TEXT("...son las... de la madrugada... la voz de la frontera...")}}},
   {TEXT("far_after_big"),TEXT("far"),0,24,EAfter::Big,{
    {F,Far,TEXT("...reports tonight of strange lights over central New Mexico... a spokesman had no comment...")},
    {F,Far,TEXT("...a small radio station in the area went off the air for several minutes...")},
    {F,Far,TEXT("...we'll have more on that story as it comes in...")}}},
   {TEXT("id_1090"),TEXT("far"),0,24,EAfter::None,{{F,Far,TEXT("...clear channel... ten-ninety on your dial... wherever you are tonight...")}}},
  };
  return T;
 }
 int32 EventNight(EAfter E,const FS47NightLineIn& In)
 {
  switch(E)
  {
   case EAfter::Big:return In.BigNight;
   case EAfter::Lost:return In.LostNight;
   case EAfter::Dark:return In.DarkNight;
   case EAfter::Array:return FMath::Max(In.ArrayNight,In.BigNight); // the big night's array turns by itself (S47BigNight)
   default:return 0;
  }
 }
 double LineSecs(const FString& Text){return S47Radio::SecsOf(Text)+.7;}
 void ReadAll(FArchive& Ar,int64 From,TArray<uint8>& Out,int64 Want)
 {
  const int64 N=FMath::Clamp(Want,int64(0),FMath::Max(int64(0),Ar.TotalSize()-From));
  Out.SetNumZeroed(int32(N));if(N<=0)return;
  Ar.Seek(From);Ar.Serialize(Out.GetData(),N);
 }
 uint32 U32(const TArray<uint8>& B,int32 At){return At+4<=B.Num()?uint32(B[At])|uint32(B[At+1])<<8|uint32(B[At+2])<<16|uint32(B[At+3])<<24:0;}
}

bool S47RadioShows::On(){return S47RadioShowsLocal::CvShows.GetValueOnGameThread()!=0;}
bool S47RadioShows::FolderOn(){return S47RadioShowsLocal::CvFolder.GetValueOnGameThread()!=0;}
const TArray<S47RadioShows::FShow>& S47RadioShows::All(){return S47RadioShowsLocal::Table();}

FString S47RadioShows::Fill(const FString& Text,const FS47NightLineIn* In,double Clock)
{
 namespace L=S47RadioShowsLocal;
 FString Out=Text;
 if(Out.Contains(TEXT("{")))
 {
  const int32 Seed=In?In->Seed:0,Night=In?FMath::Max(1,In->Night):1;
  const S47Weather::FDay Today=S47Weather::Day(Seed,Night),Next=S47Weather::Forecast(Seed,Night,Night+1);
  FString Tomorrow=L::Sky(Next.CloudPm,false);
  if(Next.bDust)Tomorrow+=TEXT(", with blowing sand in the afternoon");else if(Next.bShower)Tomorrow+=TEXT(", and a stray shower late");else if(Next.Windy())Tomorrow+=TEXT(" and breezy");
  Out.ReplaceInline(TEXT("{sky}"),*L::Sky(Today.CloudPm,false),ESearchCase::CaseSensitive);
  Out.ReplaceInline(TEXT("{nightsky}"),*L::Sky(Today.CloudNight,true),ESearchCase::CaseSensitive);
  Out.ReplaceInline(TEXT("{tomorrow}"),*Tomorrow,ESearchCase::CaseSensitive);
  Out.ReplaceInline(TEXT("{feel}"),*L::Feel(Today.HighF),ESearchCase::CaseSensitive);
  Out.ReplaceInline(TEXT("{Time}"),*L::Cap(L::SafeTime(Clock)),ESearchCase::CaseSensitive);
  Out.ReplaceInline(TEXT("{time}"),*L::SafeTime(Clock),ESearchCase::CaseSensitive);
 }
 return Out;
}
bool S47RadioShows::Allowed(const FShow& S,const FS47NightLineIn* In,double Hour)
{
 const bool bHour=S.FromHour<=S.ToHour?Hour>=S.FromHour&&Hour<S.ToHour:Hour>=S.FromHour||Hour<S.ToHour;
 if(!bHour)return false;
 if(S.After==EAfter::None)return true;
 if(!In)return false;
 const int32 E=S47RadioShowsLocal::EventNight(S.After,*In);
 return E>0&&In->Night>E&&In->Night<=E+2;
}
const S47RadioShows::FShow* S47RadioShows::Pick(FRotation& R,const FString& Station,const FS47NightLineIn* In,double Clock,double Hour)
{
 namespace L=S47RadioShowsLocal;
 // a clock that went back (a Continue from earlier, a new game): what was played "later" is forgotten
 for(auto It=R.Last.CreateIterator();It;++It)if(It.Value()>Clock+60)It.RemoveCurrent();
 const uint32 Seed=In?uint32(In->Seed):0u;
 const FShow* Best=nullptr;double BestScore=-1;
 const TArray<FShow>& T=All();
 for(int32 I=0;I<T.Num();++I)
 {
  const FShow& S=T[I];
  if(Station!=S.Station||!Allowed(S,In,Hour))continue;
  const double* Was=R.Last.Find(S.Id);
  const bool bEvent=S.After!=EAfter::None;
  if(Was&&Clock-*Was<(bEvent?8*3600.:NoRepeat))continue;
  // an echo of what happened first; then what has not been on yet, in the seed's order; then what was on longest ago
  const double Jitter=double(L::Mix(L::Mix(Seed,uint32(R.Turn/16)),L::Hash(S.Id))%1000u)*1e-3;
  const double Score=(bEvent?1e9:0.)+(Was?Clock-*Was:1e7)+Jitter*60.;
  if(Score>BestScore){BestScore=Score;Best=&S;}
 }
 if(Best){R.Last.Add(Best->Id,Clock);++R.Turn;}
 return Best;
}
TArray<TSharedPtr<FS47RadioSeg>> S47RadioShows::Segs(const FShow& S,const FS47NightLineIn* In,double* OutSecs)
{
 namespace L=S47RadioShowsLocal;
 TArray<TSharedPtr<FS47RadioSeg>> Out;double Secs=0;
 const bool bFar=FCString::Strcmp(S.Station,TEXT("far"))==0;
 const auto Line=[&](const FLine& Ln)
 {
  const FString Text=Ln.Text;
  TOptional<FS47NightLineIn> Copy;if(In)Copy=*In;
  if(Text.Contains(TEXT("{time}"))||Text.Contains(TEXT("{Time}")))
   return FS47RadioLine([Text,Copy](double C){return Fill(Text,Copy.IsSet()?&Copy.GetValue():nullptr,C);},Ln.Who,Ln.By);
  return FS47RadioLine(Fill(Text,In,0),Ln.Who,Ln.By);
 };
 const auto Tone=[&](const TCHAR* Kind,double Len){auto X=MakeShared<FS47RadioSeg>();X->Kind=Kind;X->Len=Len;X->Show=S.Id;Out.Add(X);Secs+=Len;};
 if(!bFar)
 {
  // the station's own tone between items (S47Radio's carrier), then the programme's lines in order
  Tone(TEXT("carrier"),1.6);
  auto X=MakeShared<FS47RadioSeg>();X->Kind=TEXT("talk");X->Show=S.Id;
  Secs+=.4;for(const FLine& Ln:S.Lines){X->Lines.Add(Line(Ln));Secs+=L::LineSecs(X->Lines.Last().At(0));}
  Out.Add(X);
 }
 else
 {
  // a long way off: a line, then the static it fades into
  int32 K=0;
  for(const FLine& Ln:S.Lines)
  {
   Tone(TEXT("static"),3.+double(L::Mix(L::Hash(S.Id),uint32(K++))%6u));
   auto X=MakeShared<FS47RadioSeg>();X->Kind=TEXT("talk");X->Show=S.Id;X->Lines.Add(Line(Ln));
   Secs+=.4+L::LineSecs(X->Lines.Last().At(0));Out.Add(X);
  }
 }
 if(OutSecs)*OutSecs=Secs;
 return Out;
}
int32 S47RadioShows::Weave(TArray<TSharedPtr<FS47RadioSeg>>& Hour,FRotation& R,const FS47NightLineIn* In,double HourStart,int32 NightHour)
{
 // where the records end: a programme goes after the first record that ends past each of these minutes
 static const double Marks[]={8*60.,22*60.,36*60.,50*60.};
 struct FAt{int32 Index;double End;};
 TArray<FAt> Ends;double T=0;
 for(int32 I=0;I<Hour.Num();++I)
 {
  const FS47RadioSeg& S=*Hour[I];
  if(S.Kind==TEXT("talk")){T+=S.Duration.IsSet()?*S.Duration:.4;if(!S.Duration.IsSet())for(const FS47RadioLine& L:S.Lines)T+=S47RadioShowsLocal::LineSecs(L.At(0));}
  else T+=S.Len;
  if(S.Kind==TEXT("music"))Ends.Add({I,T});
 }
 TArray<TPair<int32,TArray<TSharedPtr<FS47RadioSeg>>>> Put;double Taken=0;int32 Used=-1;
 for(const double Mark:Marks)
 {
  const FAt* At=Ends.FindByPredicate([&](const FAt& E){return E.Index>Used&&E.End-Taken>=Mark&&E.End<3300;});
  if(!At)break;
  const double When=At->End-Taken;
  const FShow* S=Pick(R,TEXT("caliche"),In,HourStart+When,NightHour+When/3600.);
  if(!S)continue;
  double Secs=0;TArray<TSharedPtr<FS47RadioSeg>> Segs=S47RadioShows::Segs(*S,In,&Secs);
  // the record before it is cut short by the programme, so the hour keeps its length (a record keeps at least 90 seconds)
  FS47RadioSeg& Rec=*Hour[At->Index];const double Cut=FMath::Min(Secs,FMath::Max(0.,Rec.Len-90.));Rec.Len-=Cut;Taken+=Cut-Secs;
  Used=At->Index;Put.Add({At->Index,MoveTemp(Segs)});
 }
 for(int32 I=Put.Num()-1;I>=0;--I)Hour.Insert(Put[I].Value,Put[I].Key+1);
 return Put.Num();
}
FString S47RadioShows::Folder(const FString& Station)
{
 return Station==TEXT("caliche")?TEXT("1420"):Station==TEXT("roswell")?TEXT("1230"):Station==TEXT("far")?TEXT("1090"):FString();
}
double S47RadioShows::WaveSeconds(const TArray<uint8>& Head,int64 FileLen)
{
 namespace L=S47RadioShowsLocal;
 if(Head.Num()<12||!(Head[0]=='R'&&Head[1]=='I'&&Head[2]=='F'&&Head[3]=='F'&&Head[8]=='W'&&Head[9]=='A'&&Head[10]=='V'&&Head[11]=='E'))return 0;
 // the chunks: fmt's bytes a second, data's size (a data chunk past the first 64 KB: its size from the file's). REVIEW2-20261124: sizes
 // are unsigned 32-bit, walked in 64-bit, and a chunk said to run past the file ends the walk
 uint32 ByteRate=0;int64 At=12;
 while(At+8<=int64(Head.Num())&&At+8<=FileLen)
 {
  const int32 I=int32(At);
  const uint32 Size=L::U32(Head,I+4);
  if(Head[I]=='f'&&Head[I+1]=='m'&&Head[I+2]=='t'&&At+20<=int64(Head.Num()))ByteRate=L::U32(Head,I+16);
  if(Head[I]=='d'&&Head[I+1]=='a'&&Head[I+2]=='t'&&Head[I+3]=='a')
  {
   const int64 Data=FMath::Max(int64(0),FMath::Min(int64(Size),FileLen-At-8));
   return ByteRate>0?double(Data)/double(ByteRate):0;
  }
  const int64 Next=At+8+int64(Size)+int64(Size&1u);
  if(Next>FileLen)return 0;
  At=Next;
 }
 return 0;
}
double S47RadioShows::FileSeconds(const FString& Path)
{
 namespace L=S47RadioShowsLocal;
 TUniquePtr<FArchive> Ar(IFileManager::Get().CreateFileReader(*Path));
 if(!Ar||Ar->TotalSize()<64)return 0;
 TArray<uint8> Head;L::ReadAll(*Ar,0,Head,65536);
 if(Head[0]=='R'&&Head[1]=='I'&&Head[2]=='F'&&Head[3]=='F'&&Head[8]=='W'&&Head[9]=='A'&&Head[10]=='V'&&Head[11]=='E')
 {
  return WaveSeconds(Head,Ar->TotalSize()); // REVIEW2-20261124
 }
 if(Head[0]=='O'&&Head[1]=='g'&&Head[2]=='g'&&Head[3]=='S')
 {
  // the rate from the identification header ("\1vorbis", the rate 12 bytes in), the length from the last page's granule position
  uint32 Rate=0;
  for(int32 I=0;I+16<Head.Num();++I)if(Head[I]==1&&Head[I+1]=='v'&&Head[I+2]=='o'&&Head[I+3]=='r'&&Head[I+4]=='b'&&Head[I+5]=='i'&&Head[I+6]=='s'){Rate=L::U32(Head,I+12);break;}
  if(Rate==0)return 0;
  TArray<uint8> Tail;const int64 From=FMath::Max(int64(0),Ar->TotalSize()-65536);L::ReadAll(*Ar,From,Tail,65536);
  for(int32 I=Tail.Num()-14;I>=0;--I)if(Tail[I]=='O'&&Tail[I+1]=='g'&&Tail[I+2]=='g'&&Tail[I+3]=='S')
  {
   const uint64 G=uint64(L::U32(Tail,I+6))|uint64(L::U32(Tail,I+10))<<32;
   return G>0&&G<(uint64(1)<<40)?double(G)/double(Rate):0;
  }
 }
 return 0;
}
const TArray<S47RadioShows::FTrack>& S47RadioShows::FolderTracks(const FString& Station)
{
 static TMap<FString,TArray<FTrack>> Read;
 if(const TArray<FTrack>* Have=Read.Find(Station))return *Have;
 TArray<FTrack>& Out=Read.Add(Station);
 const FString Sub=Folder(Station);
 if(Sub.IsEmpty())return Out;
 const FString Dir=FPaths::ProjectContentDir()/TEXT("Audio/Raw/media/radio")/Sub;
 TArray<FString> Files;IFileManager::Get().FindFiles(Files,*(Dir/TEXT("*.*")),true,false);
 Files.Sort();
 TSet<FString> Seen;
 for(const FString& Name:Files)
 {
  const FString Ext=FPaths::GetExtension(Name).ToLower(),Base=FPaths::GetBaseFilename(Name);
  if((Ext!=TEXT("ogg")&&Ext!=TEXT("wav"))||Seen.Contains(Base)||Base.Contains(TEXT(" ")))continue;
  // the file the game will play (S47Media's choice between an Ogg and a WAVE of the same name)
  const FString Web=TEXT("radio/")+Sub+TEXT("/")+Base+TEXT(".mp3"),Path=FS47MediaSource::Resolve(Web);
  const double Dur=Path.IsEmpty()?0:FileSeconds(Path);
  if(Dur<30)continue;
  Seen.Add(Base);Out.Add({Sub+TEXT("/")+Base,Dur});
 }
 if(!Out.IsEmpty())UE_LOG(LogTemp,Display,TEXT("S47: radio %s: %d records from %s"),*Sub,Out.Num(),*Dir);
 return Out;
}
bool S47RadioShows::Murmur(const TSharedRef<FS47AudioContext>& Ctx,const TSharedPtr<FS47AudioNode>& Dest,double Secs,double LineAt,double Skip,double Level,TArray<TSharedPtr<FS47BufferSourceNode>>& Sources)
{
 if(!Dest.IsValid()||S47CB::Clips(TEXT("cbmumble"))<=0)return false;
 if(Secs<=Skip)return true;
 auto G=Ctx->CreateGain();G->Gain.SetValue(0);G->Connect(Dest);
 const double From=LineAt+Skip,End=LineAt+Secs;
 G->Gain.SetValueAtTime(0,From);G->Gain.LinearRampToValueAtTime(Level,From+.03);
 // the set drifting a little, as a voice far down the dial does
 for(double D=Skip+.6;D<Secs-.1;D+=.6)G->Gain.LinearRampToValueAtTime(Level*FMath::FRandRange(.8f,1.f),LineAt+D);
 G->Gain.SetValueAtTime(Level*.9,FMath::Max(From+.04,End-.06));G->Gain.LinearRampToValueAtTime(0,End);
 double D=0;int32 Guard=0;
 while(D<Secs-.05&&Guard++<64)
 {
  const TSharedPtr<FS47AudioBuffer> Clip=S47CB::Clip(TEXT("cbmumble"));
  if(!Clip.IsValid()||Clip->Duration()<.2)break;
  // a piece of the clip from somewhere in it, never its very start (the squelch), a little under the rest of the line
  const double Len=FMath::Min(Clip->Duration()-.1,FMath::Min(Secs-D,FMath::FRandRange(1.4f,3.2f)));
  const double In=FMath::FRandRange(.05f,float(FMath::Max(.06,Clip->Duration()-Len-.02)));
  if(D+Len>Skip)
  {
   const double Off=FMath::Max(0.,Skip-D);
   auto Src=Ctx->CreateBufferSource();Src->Buffer=Clip;Src->Connect(G);
   Src->Start(LineAt+D+Off,In+Off,Len-Off);Sources.Add(Src);
  }
  D+=Len;
 }
 return true;
}

bool S47RadioShows::SelfTest(TArray<FString>& Lines)
{
 namespace L=S47RadioShowsLocal;
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s radio shows: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // 1. the words: the lint (Freeform's banned words, nothing named, no 47), a few more for a voice on the air, programme sizes
 {
  static const TCHAR* const NotSaid[]={TEXT("magdalena"),TEXT("dale"),TEXT("flying"),TEXT("grey"),TEXT("programme"),TEXT("colour"),TEXT("tyre"),TEXT("chevy"),TEXT("ford"),TEXT("jeep"),TEXT("the event"),TEXT("kinski")};
  FS47NightLineIn In;In.Night=4;In.Seed=1986;
  TArray<FString> Said;FString Odd;int32 Count=0,Shows=0,Ids=0;TMap<FString,int32> PerStation;TSet<FString> IdsSeen;bool bUnique=true;
  for(const FShow& S:All())
  {
   bUnique&=!IdsSeen.Contains(S.Id);IdsSeen.Add(S.Id);
   const bool bId=FString(S.Id).StartsWith(TEXT("id_"));
   if(bId){++Ids;if(S.Lines.Num()<1||S.Lines.Num()>2)Odd+=FString(S.Id)+TEXT(" ");}
   else{++Shows;if(S.Lines.Num()<3||S.Lines.Num()>8)Odd+=FString(S.Id)+TEXT(" ");}
   for(const FLine& Ln:S.Lines)
   {
    const FString Text=Fill(Ln.Text,&In,22*3600.+12*60.);Said.Add(Text);++Count;PerStation.FindOrAdd(S.Station)++;
    if(Text.Contains(TEXT("{"))||Text.Len()>220)Odd+=FString(S.Id)+TEXT(" ");
    FString Low=Text.ToLower(),Wd;TArray<FString> Words;
    for(const TCHAR C:Low){if(FChar::IsAlpha(C))Wd.AppendChar(C);else if(!Wd.IsEmpty()){Words.Add(Wd);Wd.Reset();}}
    if(!Wd.IsEmpty())Words.Add(Wd);
    for(const TCHAR* Bad:NotSaid)if(Words.Contains(FString(Bad))||(FCString::Strchr(Bad,' ')&&Low.Contains(Bad)))Odd+=FString(S.Id)+TEXT(":")+Bad+TEXT(" ");
   }
  }
  const FString Lint=S47Dossier::LintWords(Said);
  Check(Lint.IsEmpty()&&Odd.IsEmpty()&&bUnique,FString::Printf(TEXT("every caption passes the lint and the radio's own words, programmes of 3 to 8 lines (%s%s)"),*Lint.Left(200),*Odd.Left(200)));
  Check(Count>=60&&Ids>=6&&PerStation.FindRef(TEXT("caliche"))>=30&&PerStation.FindRef(TEXT("roswell"))>=20&&PerStation.FindRef(TEXT("far"))>=12,
   FString::Printf(TEXT("%d caption lines in %d programmes and %d station calls (1420 %d, 1230 %d, 1090 %d)"),Count,Shows,Ids,PerStation.FindRef(TEXT("caliche")),PerStation.FindRef(TEXT("roswell")),PerStation.FindRef(TEXT("far"))));
 }
 // 2. no programme twice on one station within 45 game minutes: each station asked every 3 minutes for six hours
 {
  bool bSpaced=true;int32 Played=0;FString Why;
  for(const TCHAR* St:{TEXT("caliche"),TEXT("roswell"),TEXT("far")})
  {
   FRotation R;TMap<FString,double> Seen;FS47NightLineIn In;In.Night=5;In.Seed=470001;
   const double Base=4*86400.+(FCString::Strcmp(St,TEXT("caliche"))==0?20*3600.:8*3600.);
   for(double T=0;T<6*3600.;T+=180.)
   {
    const double Clock=Base+T,Hour=FCString::Strcmp(St,TEXT("caliche"))==0?20+T/3600.:FMath::Fmod(Clock,86400.)/3600.;
    if(const FShow* S=Pick(R,St,&In,Clock,Hour))
    {
     if(const double* Was=Seen.Find(S->Id);Was&&Clock-*Was<NoRepeat){bSpaced=false;Why=S->Id;}
     Seen.Add(S->Id,Clock);++Played;
    }
   }
  }
  Check(bSpaced&&Played>40,FString::Printf(TEXT("no programme twice on a station within 45 game minutes (%d played in six hours a station%s%s)"),Played,Why.IsEmpty()?TEXT(""):TEXT(", repeated: "),*Why));
 }
 // 3. the echoes of what happened only on the two nights after it, never before it or on its night, never without a game
 {
  const auto Echoes=[](const FS47NightLineIn* In)
  {
   int32 N=0;
   for(const FShow& S:All())if(S.After!=EAfter::None&&Allowed(S,In,FCString::Strcmp(S.Station,TEXT("caliche"))==0?23.:12.))++N;
   return N;
  };
  FS47NightLineIn Quiet;Quiet.Night=6;
  FS47NightLineIn Its;Its.Night=6;Its.BigNight=6;Its.LostNight=6;Its.DarkNight=6;Its.ArrayNight=6;
  FS47NightLineIn Next=Its;Next.Night=7;
  FS47NightLineIn Long=Its;Long.Night=9;
  FS47NightLineIn DarkOnly;DarkOnly.Night=5;DarkOnly.DarkNight=4;
  int32 DarkEchoes=0;bool bOnlyDark=true;
  for(const FShow& S:All())if(S.After!=EAfter::None&&Allowed(S,&DarkOnly,FCString::Strcmp(S.Station,TEXT("caliche"))==0?23.:12.)){++DarkEchoes;bOnlyDark&=S.After==EAfter::Dark;}
  // and picked: on a quiet night the rotation never brings one
  FRotation R;bool bNone=true;
  for(double T=0;T<8*3600.;T+=120.)if(const FShow* S=Pick(R,TEXT("caliche"),&Quiet,5*86400.+20*3600.+T,20+T/3600.))bNone&=S->After==EAfter::None;
  Check(Echoes(nullptr)==0&&Echoes(&Quiet)==0&&Echoes(&Its)==0&&Echoes(&Next)>=8&&Echoes(&Long)==0&&DarkEchoes>=2&&bOnlyDark&&bNone,
   TEXT("a line that echoes the big night, lost hours, the blackout or the array turning comes only on the two nights after its own"));
 }
 // 4. 1420: woven into the Night Line's hour, everything of the hour still there in order, the hour as long, the voiced share kept
 {
  bool bKept=true,bLength=true,bTone=true;double Before=0,After=0,TalkBefore=0,TalkAfter=0;int32 Woven=0;
  for(int32 Hr=20;Hr<=27;++Hr)
  {
   FS47NightLineIn In;In.Night=3;In.Seed=1986;
   TArray<TSharedPtr<FS47RadioSeg>> Hour=S47NightLine::Hour(In,Hr);
   const TArray<TSharedPtr<FS47RadioSeg>> Orig=Hour;
   const auto Len=[](const TArray<TSharedPtr<FS47RadioSeg>>& Segs,bool bShows,double& Talk)
   {
    double T=0;
    for(const auto& S:Segs)
    {
     double X=S->Len;
     if(S->Kind==TEXT("talk")){X=.4;for(const FS47RadioLine& Ln:S->Lines)X+=L::LineSecs(Ln.At(0));}
     T+=X;if(S->Kind==TEXT("talk")&&S->Show.IsEmpty())Talk+=X;
     (void)bShows;
    }
    return T;
   };
   double Tb=0,Ta=0;
   // (the lengths before the cut: the records are shared with Orig, so read them first)
   const double B=Len(Orig,false,Tb);
   FRotation R;Woven+=Weave(Hour,R,&In,3*86400.+Hr*3600.,Hr);
   const double Af=Len(Hour,true,Ta);
   int32 J=0;for(const auto& S:Hour){if(J<Orig.Num()&&S==Orig[J])++J;bTone&=S->Show.IsEmpty()||S->Kind!=TEXT("music");}
   bKept&=J==Orig.Num();bLength&=FMath::Abs(Af-B)<1.;
   Before+=B;After+=Af;TalkBefore+=Tb;TalkAfter+=Ta;
  }
  // with the hours as long, the Night Line's own talk keeps its share of the air to the second
  Check(bKept&&bLength&&bTone&&Woven>=20&&FMath::Abs(TalkBefore-TalkAfter)<.01,
   FString::Printf(TEXT("1420: %d programmes woven into a night's eight hours; every Night Line item still plays in order, each hour as long (%.0f s / %.0f s); the Night Line's own talk %.1f%% of the air before and %.1f%% after"),
    Woven,Before,After,100.*TalkBefore/FMath::Max(1.,Before),100.*TalkAfter/FMath::Max(1.,After)));
 }
 // 5. the folder's records: a WAVE's length from its header bytes (made here in memory: REVIEW2-20261124, nothing on disk)
 {
  TArray<uint8> B;const auto Put32=[&B](uint32 V){for(int32 I=0;I<4;++I)B.Add(uint8(V>>(8*I)));};const auto Put16=[&B](uint16 V){B.Add(uint8(V));B.Add(uint8(V>>8));};
  const uint32 Rate=22050,Frames=22050*3;
  B.Append((const uint8*)"RIFF",4);Put32(36+Frames*2);B.Append((const uint8*)"WAVE",4);
  B.Append((const uint8*)"fmt ",4);Put32(16);Put16(1);Put16(1);Put32(Rate);Put32(Rate*2);Put16(2);Put16(16);
  B.Append((const uint8*)"data",4);Put32(Frames*2);B.AddZeroed(Frames*2);
  // REVIEW2-20261124: from the bytes, nothing written on disk; and a chunk said to be 4 GB long (a negative index before) ends the walk
  const double Secs=WaveSeconds(B,B.Num());
  TArray<uint8> Huge=B;for(int32 I=0;I<4;++I)Huge[16+I]=0xF0; // the fmt chunk's size: 0xF0F0F0F0
  const bool bWrote=Secs>0&&WaveSeconds(Huge,Huge.Num())==0&&WaveSeconds(TArray<uint8>(B.GetData(),20),B.Num())==0;
  Check(bWrote&&FMath::Abs(Secs-3.)<.01&&FileSeconds(TEXT("/nonexistent/x.ogg"))==0&&Folder(TEXT("caliche"))==TEXT("1420")&&Folder(TEXT("roswell"))==TEXT("1230")&&Folder(TEXT("far"))==TEXT("1090"),
   FString::Printf(TEXT("a record's length is read from its file (%.2f s of 3), and each station has its folder under media/radio"),Secs));
 }
 return OK;
}
