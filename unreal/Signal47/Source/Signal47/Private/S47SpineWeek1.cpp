#include "S47SpineWeek1.h"
#include "S47EventsWait.h"
#include "S47Tension.h"
#include "S47Rhythm.h"
#include "HAL/IConsoleManager.h"

// TOM-1127-22: see the header.
static TAutoConsoleVariable<int32> CVarSpineWeek1b(TEXT("s47.spine.Week1b"),1,TEXT("TOM-1127-22 (night spine, slice 1, second part; with s47.story.NightSpine): 1 the night after the first big night points at its marks with a written row, and missed by dawn they are trodden in (pencilled missed on the map, a slip the next morning); night 4 at 02:14 the OPS printer strikes one line toward the Alderete feed shed (row from 18:00, a rest at SARO wakes at 01:55), and read, night 5's bearing slip to the farm is not printed again. 0 = as before."),ECVF_Default);

namespace S47Hap
{
 bool Clean(const FString& Text);
 FString Compass(double Az);
}

static TAutoConsoleVariable<int32> CVarSpineWeeks24(TEXT("s47.spine.Weeks24"),1,TEXT("TOM-1127-22 (night spine, slice 2; with s47.story.NightSpine): 1 night 8's dead cow (carcass, its from_day waived), night 16's sabotage (certain, waiting for the player at SARO from 23:30, anyway from 04:00) and night 22's room 6 window (room6_tv) are the night's lead: scheduled, waiting at their place, a written row pointing there, and missed by dawn pencilled missed on the map with a slip by the phone the next morning. 0 = as before."),ECVF_Default);

bool S47SpineWeek1::On(){return CVarSpineWeek1b.GetValueOnAnyThread()!=0&&S47Tension::NightSpineOn();}
bool S47SpineWeek1::WeeksOn(){return CVarSpineWeeks24.GetValueOnAnyThread()!=0&&S47Tension::NightSpineOn();}

// ---------------------------------------------------------------- (a) the aftermath
int32 S47SpineWeek1::AftermathNight(int32 BigNight){return BigNight==2||BigNight==3?BigNight+1:0;}
double S47SpineWeek1::AftermathDawn(int32 BigNight)
{
 const int32 Night=AftermathNight(BigNight);
 // A night runs 08:00 to 08:00 (FS47FreeformSession::NightOf); its dawn is 06:00 of the morning that ends it (S47EventsWait::DawnOf).
 return Night>0?(Night-1)*86400.+30*3600.:-1.;
}
bool S47SpineWeek1::AftermathOpen(bool bOn,int32 BigNight,int32 Night,bool bFound,bool bMissed)
{
 return bOn&&!bFound&&!bMissed&&Night>0&&Night==AftermathNight(BigNight);
}
bool S47SpineWeek1::AftermathMissed(bool bOn,int32 BigNight,double Clock,bool bFound)
{
 const double Dawn=AftermathDawn(BigNight);
 return bOn&&!bFound&&Dawn>0&&Clock>=Dawn;
}
FString S47SpineWeek1::AftermathRow(const FString& Title)
{
 return FString::Printf(TEXT("MARKED GROUND / Past %s. Walk out and look at it before dawn."),*Title);
}
FString S47SpineWeek1::AftermathMissSlip(const FString& Title)
{
 return FString::Printf(TEXT("A slip by the phone, in a hard square hand: \"Nobody went out to the marks past %s. Alderete's cattle went through there in the night. What it left is trodden in now. D.\""),*Title);
}
const TCHAR* S47SpineWeek1::AftermathTrodden()
{
 return TEXT("Cattle have been through here in the night. Hoof prints across every mark, the middle trodden flat, dung on the scorch. The counter hardly moves. Nothing left here worth writing down.");
}

// ---------------------------------------------------------------- (b) the array log, night 4
bool S47SpineWeek1::LogDue(bool bOn,bool bStorySchedule,int32 CaseNight,int32 Night,double Hour,bool bPrinted)
{
 return bOn&&bStorySchedule&&!bPrinted&&CaseNight==LogNight+1&&Night==LogNight&&Hour>=LogHour&&Hour<30.;
}
bool S47SpineWeek1::LogReadable(int32 CaseNight,int32 Night,double Hour)
{
 if(CaseNight!=LogNight+1)return false;
 return (Night==LogNight&&Hour>=LogHour)||(Night==LogNight+1&&Hour<LogTornAt);
}
FString S47SpineWeek1::LogRow(bool bOn,bool bStorySchedule,int32 CaseNight,int32 Night,double Hour,bool bPrinted,bool bRead)
{
 if(!bOn||!bStorySchedule||CaseNight!=LogNight+1||bRead)return FString();
 if(!bPrinted)return Night==LogNight&&Hour>=LogRowFrom&&Hour<30.?FString(TEXT("SARO OPS / Be at the desk by 02:10. Watch the printer.")):FString();
 return LogReadable(CaseNight,Night,Hour)?FString(TEXT("SARO OPS / The printer ran at 02:14. Read the line.")):FString();
}
int32 S47SpineWeek1::LogAz(double Az)
{
 int32 A=FMath::RoundToInt(FMath::Fmod(FMath::Fmod(FMath::IsFinite(Az)?Az:0.,360.)+360.,360.))%360;
 if(FString::FromInt(A).Contains(TEXT("47")))A=(A+1)%360; // never Story's number (S47Hap::Bearing's rule)
 return A;
}
FString S47SpineWeek1::LogToast(double Az,bool bAtDesk)
{
 const int32 A=LogAz(Az);
 return bAtDesk
  ?FString::Printf(TEXT("ARRAY LOG / 02:14. The drives ran three seconds by themselves and stopped. The printer struck once: DRIVES 3 S  AZ %03d  CARRIER 1. That bearing runs out past the Alderete place, over the feed shed."),A)
  :FString::Printf(TEXT("ARRAY LOG / One line on the printer from 02:14, with nobody at the desk: DRIVES 3 S  AZ %03d  CARRIER 1. That bearing runs out past the Alderete place, over the feed shed. The drives went unlogged."),A);
}
FString S47SpineWeek1::LogRecord(double Az,bool bAtDesk)
{
 const int32 A=LogAz(Az);
 return FString::Printf(TEXT("At 02:14 the array's drives ran for three seconds by themselves, and the printer struck one line: %03d degrees (%s), out past the Alderete place, over its feed shed. Nothing on the command log.%s"),
  A,*S47Hap::Compass(A),bAtDesk?TEXT(" I watched it print."):TEXT(" Nobody was at the desk to log the drives."));
}
FString S47SpineWeek1::LogKey(){return FString::Printf(TEXT("array_log_0214_d%d"),LogNight);}
double S47SpineWeek1::LogNudgeAz(double CurAz,double ShedAz)
{
 const double Cur=FMath::IsFinite(CurAz)?CurAz:0.;
 const double Delta=FMath::FindDeltaAngleDegrees(Cur,FMath::IsFinite(ShedAz)?ShedAz:Cur);
 const double To=FMath::Abs(Delta)<1.?Cur+LogNudgeDeg:Cur+FMath::Clamp(Delta,-LogNudgeDeg,LogNudgeDeg);
 return FMath::Fmod(FMath::Fmod(To,360.)+360.,360.);
}

// ---------------------------------------------------------------- the spine's own rows (night 2 with the big night on 3; slice 2)
namespace S47SpineRows
{
 using FRow=S47SpineWeek1::FRow;
 // Night 2: the windmill on the Baca lease knocks with no wind (NIGHT31-PLACES' windmill_knock, heard from 320 m and only when the
 //   player comes: it waits for them out there until a quarter past twelve, its own last hour).
 // Night 8: a cow down out on the range (carcass, from 20:30; it lies there two days, the row and the map's "cow" point to her).
 // Night 22: room 6's set lit in its window at the Sierra (room6_tv, from 23:00 until 04:00, seen from the road or the lot).
 const FRow Rows[]={
  {2,TEXT("n02_windmill"),TEXT("windmill_knock"),21.,24.25,TEXT("windmill"),TEXT("windmill"),
   TEXT("BACA WINDMILL / Walk out after 21:00 and listen to it, by 00:15."),
   TEXT("A slip by the phone, in a hard square hand: \"The windmill on the Baca lease knocked till past midnight with no wind to turn it. Nobody from here went out to it. D.\""),
   nullptr,true},
  {8,TEXT("n08_carcass"),TEXT("carcass"),20.5,26.,nullptr,TEXT("cow"),
   TEXT("DEAD COW / Out by %s. Look at her before dawn."),
   TEXT("A slip by the phone, in a hard square hand: \"The cow out by %s lay there all night and nobody went out to her. Coyotes have been at her since. D.\""),
   TEXT("Coyotes have been at her in the night. She is torn open and dragged a yard from where she lay, and the ring of flat grass is trampled out. Nothing left here worth writing down."),false},
  // TOM-1127-22 (1 Dec, slice 2 rest): nights 10, 14, 19 and 21, each an existing NIGHT31-PLACES happening or dogs_hush at its place,
  // waiting there for the player (it starts only when they come within its band), in the story's direction for the night:
  // 10, the knocking down in the old mine under the west mesa (the hole in the mesa; the player out on foot after midnight, where the
  //   Pale One's own figure_near may find them, never forced by the row); 14, the lamp in the line shack's window (the shack on the
  //   horizon the story's night 14 sends the player to); 19, the dogs at the Alderete place going quiet all at once (the first of the
  //   night's signs); 21, the bay door at the gas station going up with nobody there (the post the attendant was taken from).
  {10,TEXT("n10_mine"),TEXT("mine_knock"),24.25,27.5,TEXT("mine"),TEXT("knocking"),
   TEXT("OLD MINE / After midnight, go out on foot toward the old mine on the west side and listen."),
   TEXT("A slip by the phone, in a hard square hand: \"Something was knocking down in %s most of the night, three at a time. Nobody from here went out to listen. D.\""),
   nullptr,false},
  {14,TEXT("n14_shack"),TEXT("shack_lamp"),21.,26.,TEXT("shack"),TEXT("lamp"),
   TEXT("LINE SHACK / After 21:00, drive out toward the line shack and watch its window."),
   TEXT("A slip by the phone, in a hard square hand: \"There was a lamp lit in the window at %s last night, and nobody lives out there. Nobody from here went to look. D.\""),
   nullptr,false},
  {19,TEXT("n19_dogs"),TEXT("dogs_hush"),22.,25.5,TEXT("farm"),TEXT("dogs"),
   TEXT("ALDERETE PLACE / After 22:00, stand out by the Alderete place on foot and listen to the dogs."),
   TEXT("A slip by the phone, in a hard square hand: \"The dogs at %s barked all at once last night and then went dead quiet. Nobody from here was out to hear it. D.\""),
   nullptr,false},
  {21,TEXT("n21_bay_door"),TEXT("bay_door"),21.,26.,TEXT("gas"),TEXT("bay door"),
   TEXT("CALICHE GAS / After 21:00, walk past the gas station on foot."),
   TEXT("A slip by the phone, in a hard square hand: \"The roll-up door on the service bay at %s went up in the night with no light on in the bay. Nobody from here walked by to see it. D.\""),
   nullptr,false},
  {22,TEXT("n22_room6"),TEXT("room6_tv"),23.,28.,TEXT("motel"),TEXT("room 6"),
   TEXT("SIERRA MOTOR COURT / After 23:00, look at room 6 from the road."),
   TEXT("A slip by the phone, in a hard square hand: \"Room 6 at the Sierra had its set on till four with the curtains open. Nobody drove by to look. D.\""),
   nullptr,false},
 };
}
const S47SpineWeek1::FRow* S47SpineWeek1::RowOf(int32 Night)
{
 for(const FRow& R:S47SpineRows::Rows)if(R.Night==Night)return &R;
 return nullptr;
}
const S47SpineWeek1::FRow* S47SpineWeek1::Scheduled(int32 Night,int32 BigNight,bool bWeek1b,bool bWeeks24)
{
 const FRow* R=RowOf(Night);
 if(!R)return nullptr;
 if(R->bWeek1b)return bWeek1b&&BigNight==3&&Night==2?R:nullptr;
 return bWeeks24?R:nullptr;
}
bool S47SpineWeek1::BigHolds(int32 Night,int32 PlannedBig,int32 CameOn)
{
 return Night>0&&(Night==PlannedBig||Night==CameOn);
}
bool S47SpineWeek1::YieldsToLure(bool bOn,const FRow* R,bool bLureCaught,bool bStarted)
{
 return bOn&&R&&!R->bWeek1b&&bLureCaught&&!bStarted;
}
bool S47SpineWeek1::HeldForOthers(const FHeldBy& H){return H.bScenario||H.bBig||H.bMission||H.bCase||H.bOtherOn;}
bool S47SpineWeek1::MissionTakes(const FRow& R,const TArray<FString>& MissionPlaces){return R.Place&&*R.Place&&MissionPlaces.Contains(FString(R.Place));}
bool S47SpineWeek1::OpenNow(const FRow& R,double NightHour,bool bStarted,const FHeldBy& H)
{
 return !bStarted&&NightHour>=R.From&&NightHour<R.Until&&!HeldForOthers(H);
}
bool S47SpineWeek1::FromDayWaived(bool bWeeks24,const FString& Id,int32 Night)
{
 const FRow* R=RowOf(Night);
 return bWeeks24&&R&&!R->bWeek1b&&R->Happening&&Id==R->Happening;
}
FString S47SpineWeek1::RowText(const FRow& R,const FString& Title){return R.Row?FString(R.Row).Replace(TEXT("%s"),*Title):FString();}
FString S47SpineWeek1::SlipText(const FRow& R,const FString& Title){return R.Slip?FString(R.Slip).Replace(TEXT("%s"),*Title):FString();}
double S47SpineWeek1::MissAt(int32 Night){return Night>0?(Night-1)*86400.+30*3600.:-1.;}
bool S47SpineWeek1::SlipDue(int32 MissNight,double Clock)
{
 if(MissNight<=0||!FMath::IsFinite(Clock))return false;
 // The next night's day (a night runs 08:00 to 08:00): from SlipHour to 20:00 of that day.
 const double DayStart=double(MissNight)*86400.;
 return Clock>=DayStart+SlipHour*3600.&&Clock<DayStart+20*3600.;
}

// ---------------------------------------------------------------- night 16: the sabotage certain
bool S47SpineWeek1::SabotageNow(bool bOn,int32 Night,double Hour,bool bAtSaro)
{
 if(!bOn||Night!=SabNight)return false;
 if(Hour>=SabFrom)return bAtSaro;
 return Hour<5.&&(bAtSaro||Hour>=SabAnyway);
}
bool S47SpineWeek1::SabHeldForBig(int32 Night,int32 BigNight,double BigHour,double ClockHour)
{
 if(Night!=SabNight||BigNight!=Night||!FMath::IsFinite(BigHour))return false;
 const double H=ClockHour<8.?ClockHour+24.:ClockHour;
 if(H>=24.+SabAnyway)return false; // the 04:00 cap
 return H>=BigHour-SabBigBefore&&H<BigHour+SabBigAfter;
}
S47SpineWeek1::ERowSlot S47SpineWeek1::RowSlot(const FString& Lead,const FString& Row)
{
 return Row.IsEmpty()?ERowSlot::None:Lead.IsEmpty()?ERowSlot::Lead:ERowSlot::Task;
}
double S47SpineWeek1::SabOpensAt(){return (SabNight-1)*86400.+SabFrom*3600.;}
double S47SpineWeek1::SabClosesAt(){return (SabNight-1)*86400.+(24.+5.)*3600.;}
bool S47SpineWeek1::SabSkipped(bool bOn,double From,double To)
{
 return bOn&&FMath::IsFinite(From)&&FMath::IsFinite(To)&&From<SabClosesAt()&&To>=SabClosesAt();
}
FString S47SpineWeek1::SabotageRow(bool bOn,int32 Night,double NightHour,bool bCame)
{
 if(!bOn||Night!=SabNight||bCame||NightHour<18.||NightHour>=29.)return FString();
 return TEXT("SARO OPS / Stay at the station from 23:30. Keep the array in sight.");
}
const TCHAR* S47SpineWeek1::SabotageSlip()
{
 return TEXT("A slip by the phone, in a hard square hand: \"Something got at the equipment toward four this morning, and nobody was here to hear the alarm. Find what it was before tonight. D.\"");
}

// ---------------------------------------------------------------- the week
S47SpineWeek1::FLead S47SpineWeek1::Lead(int32 Night,int32 BigNight)
{
 FLead L;
 const bool bBig2=BigNight==2;
 switch(Night)
 {
 case 1:
  L={TEXT("n01_array_turn"),TEXT("rest refused before 00:41 (\"Not yet. Twenty to one.\"); the slip toward Baca"),TEXT("Dale on the array left on one bearing; the needle toward Alderete")};break;
 case 2:
  // TOM-1127-22 (1 Dec, later): with the big night on 3, night 2's own lead at the Baca windmill (Scheduled, S47SpineRows)
  L=bBig2?FLead{TEXT("n02_big_night"),TEXT("the dogs go quiet, Dale stops answering, the animals run; a rest wakes for it"),TEXT("slept through: the marks out there, the array still pointed, Dale's morning or his slip")}
   :BigNight==3?FLead{TEXT("n02_windmill"),TEXT("BACA WINDMILL row from 18:00: walk out after 21:00 and listen, by 00:15; it knocks only when the player comes within earshot"),TEXT("not heard by 00:15: windmill, missed on the map; a slip by the phone the next morning")}
   :FLead{TEXT("n02_first_mark"),TEXT("the first night's circle on the map until noon"),TEXT("the circle lapses at noon (no new consequence)")};break;
 case 3:
  L=bBig2?FLead{TEXT("n03_aftermath"),TEXT("Dale's morning or slip, and the MARKED GROUND row"),TEXT("missed at dawn: marks pencilled missed, a slip next morning, the ground trodden in")}
   :FLead{TEXT("n02_big_night"),TEXT("the dogs go quiet, Dale stops answering, the animals run; a rest wakes for it"),TEXT("slept through: the marks out there, the array still pointed, Dale's morning or his slip")};break;
 case 4:
  // With the big night on 3 its aftermath is a second row tonight (AftermathNight(3)), under the shed's.
  L={TEXT("n04_shed_day"),TEXT("Dale's hook or slip, ALDERETE SHED by 18:00, then SARO OPS by 02:10 (a rest wakes at 01:55)"),TEXT("the 02:14 line printed to an empty room, the drives unlogged; unread by 19:00 on night 5 it is torn off and the evening's slip comes instead")};break;
 case 5:
  L={TEXT("n05_shed"),TEXT("ALDERETE SHED row, Dale at 01:50, the 02:14 bearing (or the evening's slip)"),TEXT("way out A: the door broken outward, Dale's morning, the record")};break;
 case 6:
  L={TEXT("n06_landing"),TEXT("SARO YARD row from 23:00"),TEXT("the ring left at the windmill")};break;
 case 7:
  L={TEXT("n07_road_glimpse"),TEXT("HIGHWAY row after 00:15"),TEXT("the prints at the turnoff")};break;
 // ---- slice 2 (s47.spine.Weeks24). 25 is no row: it is the big night's round 3 (BigFixedNight(3)), and the field logger has no
 //      happening of its own to wait at a place (the player sets it at SARO's posts; its tape is read against a job's original
 //      already, FS47FieldLogger::ChooseOriginal). Nights 9, 11, 12, 15, 17, 18, 20, 23, 24 and 26 to 30: their scenes are new.
 case 10:
  L={TEXT("n10_mine"),TEXT("OLD MINE row from 18:00: on foot toward the old mine after midnight; it knocks only when the player comes within earshot"),TEXT("not heard by 03:30: knocking, missed on the map; a slip the next morning")};break;
 case 14:
  L={TEXT("n14_shack"),TEXT("LINE SHACK row from 18:00: watch the shack's window after 21:00; the lamp is lit only with the shack in front of the player"),TEXT("not seen by 02:00: lamp, missed on the map; a slip the next morning")};break;
 case 19:
  L={TEXT("n19_dogs"),TEXT("ALDERETE PLACE row from 18:00: out by the farm on foot after 22:00; the dogs go quiet when the player is there to hear it"),TEXT("not heard by 01:30: dogs, missed on the map; a slip the next morning")};break;
 case 21:
  L={TEXT("n21_bay_door"),TEXT("CALICHE GAS row from 18:00: past the gas station on foot after 21:00; the bay door goes up when the player is within earshot"),TEXT("not heard by 02:00: bay door, missed on the map; a slip the next morning")};break;
 case 8:
  L={TEXT("n08_carcass"),TEXT("DEAD COW row once she is down (from 20:30), her place on the map as cow"),TEXT("not looked at by dawn: cow, missed on the map, a slip the next morning, coyotes at her when the player goes after all")};break;
 case 16:
  L={TEXT("n16_sabotage"),TEXT("SARO OPS row from 18:00: at the station from 23:30; then the alarm"),TEXT("nobody at SARO: it comes at 04:00 to an empty station, the fault waits, a slip the next morning to find it")};break;
 case 22:
  L={TEXT("n22_room6"),TEXT("SIERRA MOTOR COURT row from 18:00, the key from the morning after night 21: room 6 from the road after 23:00"),TEXT("not seen by 04:00: room 6, missed on the map; a slip the next morning")};break;
 default:break;
 }
 return L;
}

bool S47SpineWeek1::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* What){OK&=B;Lines.Add(FString::Printf(TEXT("%s spine week 1: %s"),B?TEXT("PASS"):TEXT("FAIL"),What));};
 // Every night 1 to 7 has a lead, what points there and what a miss leaves, for both big nights.
 {
  bool bAll=true;
  for(int32 Big=2;Big<=3;++Big)for(int32 N=1;N<=7;++N)
  {
   const FLead L=Lead(N,Big);
   bAll&=L.Id&&L.Pointer&&L.Miss&&*L.Id&&*L.Pointer&&*L.Miss;
  }
  Check(bAll&&Lead(9,2).Id==nullptr,TEXT("each night 1 to 7 has a lead with a pointer and a miss consequence, with the big night on 2 and on 3"));
  Check(FCString::Strcmp(Lead(2,2).Id,TEXT("n02_big_night"))==0&&FCString::Strcmp(Lead(3,2).Id,TEXT("n03_aftermath"))==0&&FCString::Strcmp(Lead(3,3).Id,TEXT("n02_big_night"))==0
   &&FCString::Strcmp(Lead(4,3).Id,TEXT("n04_shed_day"))==0,TEXT("the big night stands where the seed put it; its aftermath is the night after (4 under the shed's row when it came on 3)"));
 }
 // (a) the aftermath.
 {
  const double N3=2*86400.,Dawn3=N3+30*3600.;
  Check(AftermathNight(2)==3&&AftermathNight(3)==4&&AftermathNight(0)==0&&AftermathNight(-1)==0&&AftermathNight(13)==0,
   TEXT("the aftermath is the night after the first big night on 2 or 3, none for a later round or none at all"));
  Check(AftermathDawn(2)==Dawn3&&AftermathDawn(3)==Dawn3+86400.&&AftermathDawn(0)<0&&S47EventsWait::DawnOf(N3+20*3600.)==Dawn3,
   TEXT("it waits to 06:00 ending its night, the same dawn the waiting places keep"));
  Check(AftermathOpen(true,2,3,false,false)&&!AftermathOpen(true,2,2,false,false)&&!AftermathOpen(true,2,4,false,false)&&!AftermathOpen(true,2,3,true,false)
   &&!AftermathOpen(true,2,3,false,true)&&!AftermathOpen(false,2,3,false,false)&&AftermathOpen(true,3,4,false,false),
   TEXT("the row shows only on its night, until the marks are found or missed; switched off never"));
  Check(!AftermathMissed(true,2,Dawn3-1,false)&&AftermathMissed(true,2,Dawn3,false)&&!AftermathMissed(true,2,Dawn3+3600,true)&&!AftermathMissed(false,2,Dawn3,false)
   &&!AftermathMissed(true,0,Dawn3,false)&&!AftermathMissed(true,3,Dawn3,false)&&AftermathMissed(true,3,Dawn3+86400.,false),
   TEXT("missed at dawn when not looked at; found, switched off or no big night, never"));
  Check(SlipHour>=9.5,TEXT("the slip about missed marks never comes before 09:30, clear of the day's hook at 08:30"));
 }
 // (b) the 02:14 line: on night 4 only.
 {
  bool bOnly4=true;
  for(int32 N=1;N<=30;++N)for(double H=8.;H<32.;H+=.25)if(LogDue(true,true,5,N,H,false)&&N!=LogNight)bOnly4=false;
  Check(bOnly4&&LogDue(true,true,5,4,LogHour,false)&&!LogDue(true,true,5,4,LogHour-1./60.,false)&&!LogDue(true,true,5,4,LogHour,true)&&LogDue(true,true,5,4,29.9,false)&&!LogDue(true,true,5,4,30.,false),
   TEXT("the 02:14 log prints on night 4 only, from 02:14 to dawn, once"));
  Check(!LogDue(false,true,5,4,LogHour,false)&&!LogDue(true,false,5,4,LogHour,false)&&!LogDue(true,true,6,4,LogHour,false)&&!LogDue(true,true,4,4,LogHour,false),
   TEXT("switched off, the old schedule, or a case kept on another night: no line"));
  Check(LogReadable(5,4,LogHour)&&LogReadable(5,5,12.)&&!LogReadable(5,5,LogTornAt)&&!LogReadable(5,4,LogHour-.1)&&!LogReadable(6,4,LogHour),
   TEXT("it waits on the printer from 02:14 to 19:00 on night 5, then it is torn off"));
  Check(LogRow(true,true,5,4,LogRowFrom,false,false).StartsWith(TEXT("SARO OPS / Be at the desk"))&&LogRow(true,true,5,4,17.9,false,false).IsEmpty()
   &&LogRow(true,true,5,5,9.,true,false).Contains(TEXT("02:14"))&&LogRow(true,true,5,5,9.,true,true).IsEmpty()&&LogRow(true,true,5,5,LogTornAt,true,false).IsEmpty()
   &&LogRow(false,true,5,4,20.,false,false).IsEmpty()&&LogRow(true,true,5,3,20.,false,false).IsEmpty(),
   TEXT("the row: be at the desk from 18:00 on night 4, read the line once printed, gone when read or torn off"));
  bool bNo47=true;
  for(int32 D=0;D<360;++D)bNo47&=!FString::FromInt(LogAz(D)).Contains(TEXT("47"))&&!FString::Printf(TEXT("%03d"),LogAz(D)).Contains(TEXT("47"));
  Check(bNo47&&LogAz(147)==148&&LogAz(247)==248&&LogAz(347)==348&&LogAz(470-360)==110&&LogAz(47.2)==48&&LogAz(-10)==350&&LogAz(359.7)==0&&LogAz(131.4)==131&&!LogToast(47,true).Contains(TEXT("047"))&&LogToast(131,false).Contains(TEXT("AZ 131")),
   TEXT("the bearing printed whole, never reading 47 (047, 147, 247, 347)"));
  Check(LogToast(131,true).Contains(TEXT("Alderete place, over the feed shed"))&&LogToast(131,false).Contains(TEXT("feed shed"))&&LogRecord(131,false).Contains(TEXT("131 degrees"))
   &&LogRecord(131,false).Contains(TEXT("feed shed"))&&LogKey()==TEXT("array_log_0214_d4"),TEXT("the line gives the bearing and points at the night-5 shed"));
 }
 // (d) the 02:14 drives: a few degrees toward the shed, never a swing.
 {
  Check(FMath::IsNearlyEqual(LogNudgeAz(100,131),107.5)&&FMath::IsNearlyEqual(LogNudgeAz(131,131),131+LogNudgeDeg)&&FMath::IsNearlyEqual(LogNudgeAz(350,5),357.5)
   &&FMath::IsNearlyEqual(LogNudgeAz(10,350),2.5)&&FMath::IsNearlyEqual(LogNudgeAz(128,131),131.)&&LogNudgeDeg<=10.&&LogNudgeDeg/LogSlew<=4.,
   TEXT("at 02:14 the dishes turn a few degrees toward the shed (past it when already on it), in about three seconds of the drives"));
 }
 // The spine's own rows: every listed night has its lead, its pointer and its miss.
 {
  bool bRows=true;
  for(const int32 N:{2,8,10,14,19,21,22})
  {
   const FRow* R=RowOf(N);
   bRows&=R&&R->Night==N&&R->Lead&&*R->Lead&&R->Happening&&*R->Happening&&R->Row&&*R->Row&&R->Slip&&*R->Slip&&R->Pin&&*R->Pin&&R->From>=19.&&R->From<R->Until&&R->Until<=30.;
  }
  Check(bRows&&RowOf(6)==nullptr&&RowOf(7)==nullptr&&RowOf(9)==nullptr&&RowOf(16)==nullptr&&RowOf(25)==nullptr,
   TEXT("rows on nights 2, 8, 10, 14, 19, 21 and 22, each with its happening, hours in the night, a written row, a pin and a slip; 6 and 7 stay the happenings' own, 16 the sabotage's, 25 the big night's"));
  bool bLeads=true;
  for(const int32 N:{8,10,14,16,19,21,22}){const FLead L=Lead(N,2);bLeads&=L.Id&&L.Pointer&&L.Miss&&*L.Id&&*L.Pointer&&*L.Miss;}
  {const FLead L=Lead(2,3);bLeads&=L.Id&&FCString::Strcmp(L.Id,TEXT("n02_windmill"))==0&&L.Pointer&&*L.Pointer&&L.Miss&&*L.Miss;}
  for(const int32 N:{8,10,14,19,21,22})bLeads&=FCString::Strcmp(Lead(N,2).Id,RowOf(N)->Lead)==0;
  Check(bLeads,TEXT("nights 2 (with the big night on 3), 8, 10, 14, 16, 19, 21 and 22 have a lead with a pointer and a miss consequence"));
  Check(Scheduled(2,3,true,true)==RowOf(2)&&Scheduled(2,2,true,true)==nullptr&&Scheduled(2,0,true,true)==nullptr&&Scheduled(2,3,false,true)==nullptr
   &&Scheduled(8,2,false,true)==RowOf(8)&&Scheduled(8,2,true,false)==nullptr&&Scheduled(22,3,false,true)==RowOf(22)&&Scheduled(22,3,true,false)==nullptr&&Scheduled(6,2,true,true)==nullptr,
   TEXT("night 2's row only with the big night planned on 3 and Week1b; 8 and 22 only with Weeks24; switched off, as before"));
  // Slice 2's rest (10, 14, 19, 21): Weeks24 only, each at its place in the catalogue's words, its hours inside the happening's own
  // (director.json: mine_knock 00:00 to 03:45, shack_lamp 20:30 to 02:00, dogs_hush the night, bay_door 21:00 to 03:00), the dogs
  // not before 22:00 (the story's hour), and never on a big night's night.
  {
   bool bRest=true;
   for(const int32 N:{10,14,19,21})bRest&=Scheduled(N,2,false,true)==RowOf(N)&&Scheduled(N,3,true,false)==nullptr&&RowOf(N)->Place!=nullptr&&!RowOf(N)->bWeek1b;
   bRest&=FCString::Strcmp(RowOf(10)->Happening,TEXT("mine_knock"))==0&&RowOf(10)->From>=24.&&RowOf(10)->Until<=27.75
    &&FCString::Strcmp(RowOf(14)->Happening,TEXT("shack_lamp"))==0&&RowOf(14)->From>=20.5&&RowOf(14)->Until<=26.
    &&FCString::Strcmp(RowOf(19)->Happening,TEXT("dogs_hush"))==0&&RowOf(19)->From>=22.&&FCString::Strcmp(RowOf(19)->Place,TEXT("farm"))==0
    &&FCString::Strcmp(RowOf(21)->Happening,TEXT("bay_door"))==0&&RowOf(21)->From>=21.&&RowOf(21)->Until<=27.&&FCString::Strcmp(RowOf(21)->Place,TEXT("gas"))==0;
   Check(bRest,TEXT("nights 10, 14, 19 and 21: the old mine, the line shack, the Alderete dogs and the gas station's bay door, Weeks24 only, inside their own hours"));
   Check(BigHolds(13,13,0)&&BigHolds(14,14,0)&&BigHolds(19,25,19)&&!BigHolds(14,16,13)&&!BigHolds(19,25,16)&&!BigHolds(0,0,0)&&!BigHolds(10,13,0),
    TEXT("a row gives way to a big night planned for its night or come on it (the old windows' 14 or 19), and to nothing else"));
   Check(SlipText(*RowOf(10),TEXT("the old mine on the west side")).Contains(TEXT("down in the old mine on the west side"))&&SlipText(*RowOf(14),TEXT("the line shack")).Contains(TEXT("window at the line shack"))
    &&SlipText(*RowOf(19),TEXT("the Alderete place")).Contains(TEXT("dogs at the Alderete place"))&&SlipText(*RowOf(21),TEXT("the gas station")).Contains(TEXT("bay at the gas station"))
    &&!RowText(*RowOf(10),FString()).Contains(TEXT("%"))&&!RowText(*RowOf(21),FString()).Contains(TEXT("%")),TEXT("their slips name the place; their rows need no name"));
  }
  // Review (1 Dec): never missed for what the player could not help.
  {
   const FRow& Mine=*RowOf(10);
   FHeldBy Free;
   bool bHeld=true;
   for(int32 K=0;K<5;++K){FHeldBy H;(K==0?H.bScenario:K==1?H.bBig:K==2?H.bMission:K==3?H.bCase:H.bOtherOn)=true;bHeld&=HeldForOthers(H)&&!OpenNow(Mine,25.,false,H);}
   Check(bHeld&&!HeldForOthers(Free)&&OpenNow(Mine,25.,false,Free)&&!OpenNow(Mine,25.,true,Free)&&!OpenNow(Mine,24.,false,Free)&&!OpenNow(Mine,27.5,false,Free)&&OpenNow(*RowOf(8),21.,false,Free),
    TEXT("a row counts as open only in its hours, not begun, with nothing but the player's absence keeping it back (a scenario, the big night, the mission, the week's case, another happening hold it)"));
   Check(MissionTakes(Mine,{TEXT("mine")})&&!MissionTakes(Mine,{TEXT("shack"),TEXT("farm")})&&!MissionTakes(Mine,{})&&!MissionTakes(*RowOf(8),{TEXT("cow")})&&MissionTakes(*RowOf(22),{TEXT("motel")}),
    TEXT("the night's mission at a row's place takes the night from the row; the cow has no place of her own to take"));
  }
  // Tom's rules: no near contact before night 5 (none of these is near contact at all), never on a week's case or big night's night.
  bool bSafe=true;
  for(const FRow& R:S47SpineRows::Rows)
  {
   bSafe&=!FS47Rhythm::IsNearContact(FName(R.Happening));
   for(const int32 Busy:{5,12,13,16,17,18,25,26})bSafe&=R.Night!=Busy;
  }
  Check(bSafe&&!FS47Rhythm::IsNearContact(FName(TEXT("carcass")))&&FS47Rhythm::IsNearContact(FName(TEXT("field_visit"))),
   TEXT("no row is near contact (none before night 5 or 22:00), and none falls on a week's case or a big night"));
  // (Night 16's lead is no row here: it is the sabotage (FS47Attention), on the big night's round 2 night by design, kept off that
  // round's hour by SabHeldForBig below.)
  Check(FromDayWaived(true,TEXT("carcass"),8)&&!FromDayWaived(false,TEXT("carcass"),8)&&!FromDayWaived(true,TEXT("carcass"),9)&&!FromDayWaived(true,TEXT("windmill_knock"),2)&&!FromDayWaived(true,TEXT("landing"),8),
   TEXT("the dead cow's from_day 22 is waived on night 8 only, and only with Weeks24"));
  const double Dawn8=7*86400.+30*3600.;
  Check(MissAt(8)==Dawn8&&MissAt(2)==86400.+30*3600.&&MissAt(0)<0&&S47EventsWait::DawnOf(7*86400.+22*3600.)==Dawn8,TEXT("a row is missed at the dawn ending its night, the waiting places' dawn"));
  Check(!SlipDue(8,8*86400.+9.*3600.)&&SlipDue(8,8*86400.+SlipHour*3600.)&&SlipDue(8,8*86400.+19.9*3600.)&&!SlipDue(8,8*86400.+20*3600.)&&!SlipDue(8,9*86400.+10*3600.)&&!SlipDue(0,10*3600.),
   TEXT("its slip is read the next morning from 09:30 to 20:00, not on another day"));
  Check(RowText(*RowOf(8),TEXT("the trough")).Contains(TEXT("Out by the trough."))&&SlipText(*RowOf(8),TEXT("the trough")).Contains(TEXT("out by the trough"))&&!RowText(*RowOf(2),TEXT("x")).Contains(TEXT("%")),
   TEXT("the rows and slips name the place"));
 }
 // Night 16: the sabotage certain, waiting for the player at SARO.
 {
  Check(SabotageNow(true,16,23.5,true)&&!SabotageNow(true,16,23.4,true)&&!SabotageNow(true,16,23.6,false)&&!SabotageNow(true,16,2.,false)&&SabotageNow(true,16,2.,true)
   &&SabotageNow(true,16,4.,false)&&!SabotageNow(true,16,5.,true)&&!SabotageNow(false,16,23.6,true)&&!SabotageNow(true,15,23.6,true)&&!SabotageNow(true,17,1.,true),
   TEXT("night 16's sabotage comes from 23:30 when the player is at SARO, from 04:00 anyway, never before 23:30 or on another night"));
  Check(SabHeldForBig(16,16,26.5,2.25)&&SabHeldForBig(16,16,26.5,3.9)&&!SabHeldForBig(16,16,26.5,2.2)&&!SabHeldForBig(16,16,26.5,0.)&&!SabHeldForBig(16,16,26.5,23.9)
   &&!SabHeldForBig(16,16,27.6,4.)&&!SabHeldForBig(15,15,26.5,2.5)&&!SabHeldForBig(16,25,26.5,2.5)&&!SabHeldForBig(16,16,26.5,4.5),
   TEXT("night 16 is also the big night's round 2: the sabotage keeps from 15 minutes before its hour to 100 after, the 04:00 cap holding"));
  Check(SabotageRow(true,16,18.,false).StartsWith(TEXT("SARO OPS"))&&SabotageRow(true,16,17.9,false).IsEmpty()&&SabotageRow(true,16,22.,true).IsEmpty()&&SabotageRow(false,16,22.,false).IsEmpty()
   &&SabotageRow(true,15,22.,false).IsEmpty()&&SabotageRow(true,16,29.,false).IsEmpty(),TEXT("its row from 18:00 until it has come; switched off none"));
  // INTEG-FIX-20261201: night 4 with the big night on 3: the 02:14 desk row is the lead, the marks' row a task line beside it (not hidden)
  {
   const FString Desk=LogRow(true,true,5,4,20.,false,false),Marks=AftermathRow(TEXT("the dry lake"));
   Check(!Desk.IsEmpty()&&RowSlot(FString(),Desk)==ERowSlot::Lead&&RowSlot(Desk,Marks)==ERowSlot::Task&&RowSlot(FString(),Marks)==ERowSlot::Lead&&RowSlot(Desk,FString())==ERowSlot::None,
    TEXT("a spine row is the lead when none stands, else a task line beside it: the aftermath's marks stay listed beside night 4's desk row"));
  }
  // INTEG-FIX-20261201: the window on the world clock matches SabotageNow's hours, and a rest past its close skips it.
  const double Base16=15*86400.;
  Check(SabOpensAt()==Base16+23.5*3600.&&SabClosesAt()==Base16+29*3600.&&SabotageNow(true,16,23.5,true)&&!SabotageNow(true,16,5.,false)&&SabotageNow(true,16,4.99,false)
   &&SabSkipped(true,Base16+22*3600.,Base16+32*3600.)&&SabSkipped(true,Base16+28.5*3600.,SabClosesAt())&&SabSkipped(true,14*86400.+20*3600.,Base16+33*3600.)
   &&!SabSkipped(true,Base16+22*3600.,Base16+28.9*3600.)&&!SabSkipped(true,SabClosesAt(),Base16+32*3600.)&&!SabSkipped(false,Base16+22*3600.,Base16+32*3600.),
   TEXT("night 16's window is 23:30 to 05:00 on the world clock; a rest across its close skips it, one ending inside it or begun after it does not, none switched off"));
 }
 // The words: plain, no far side, no em dash, never 47.
 {
  TArray<FString> All={AftermathRow(TEXT("the dry lake")),AftermathMissSlip(TEXT("the dry lake")),AftermathTrodden(),LogRow(true,true,5,4,20.,false,false),LogRow(true,true,5,5,9.,true,false),
   LogToast(131,true),LogToast(131,false),LogRecord(131,true),LogRecord(131,false),SabotageRow(true,16,20.,false),FString(SabotageSlip())};
  for(const FRow& R:S47SpineRows::Rows){All.Add(RowText(R,TEXT("the trough")));All.Add(SlipText(R,TEXT("the trough")));if(R.Gone)All.Add(R.Gone);}
  bool bClean=true;
  const TCHAR EmDash=TCHAR(0x2014);
  for(const FString& T:All)bClean&=!T.IsEmpty()&&S47Hap::Clean(T)&&!T.Contains(FString(1,&EmDash))&&!T.Contains(TEXT("47"));
  Check(bClean,TEXT("its words are clean: nothing of the far side, no em dash, no 47"));
 }
 {
  // HOOK-WAITS-20261203 (s47.hive.HookWaits): night 10's mine (and any weeks-two-to-four row) yields to a lure caught on its night, before
  // it has begun; skipped, as the spine has no later night for it. Night 2's week-1b row never; no lure, begun already, or 0: as before.
  bool bYield=YieldsToLure(true,RowOf(10),true,false)&&YieldsToLure(true,RowOf(8),true,false)&&YieldsToLure(true,RowOf(14),true,false);
  bYield&=!YieldsToLure(true,RowOf(10),false,false)&&!YieldsToLure(true,RowOf(10),true,true)&&!YieldsToLure(true,RowOf(2),true,false)&&!YieldsToLure(true,nullptr,true,false);
  for(const int32 N:{2,8,10,14,19,21,22})for(const bool bCaught:{false,true})for(const bool bBegun:{false,true})bYield&=!YieldsToLure(false,RowOf(N),bCaught,bBegun);
  // no later night to move it to: each row's night is its own (one row a night), and night 14's row is the shack, not the mine
  bYield&=FCString::Strcmp(RowOf(14)->Happening,TEXT("mine_knock"))!=0;
  for(const FRow& RA:S47SpineRows::Rows)for(const FRow& RB:S47SpineRows::Rows)bYield&=&RA==&RB||RA.Night!=RB.Night;
  Check(bYield,TEXT("hook waits: a night's row yields to a lure caught that night before it has begun (skipped: one row a night, no later night free); week 1b's night 2 never; 0: never"));
 }
 return OK;
}
