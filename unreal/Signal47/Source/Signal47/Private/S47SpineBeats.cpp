#include "S47SpineBeats.h"
#include "S47SpineWeek1.h"
#include "S47CloseEncounter.h"
#include "S47NightTiers.h"
#include "HAL/IConsoleManager.h"

// TOM-1127-22, slice 2's rest: see the header.
static TAutoConsoleVariable<int32> CVarSpineWeeks24b(TEXT("s47.spine.Weeks24b"),1,TEXT("TOM-1127-22 (night spine, slice 2's rest; with s47.spine.Weeks24 and s47.story.NightSpine): 1 night 10's low lights come over the dishes from 20:30 once the player is at SARO, and seeing the player near they report: figure_near is planned from 23:00 where the player is (the rhythm still asks); night 19 from 00:30 the lights come with one over the truck in the yard, and from 02:50 1420 drowns in a carrier and the walkie opens on nobody; night 21 from 21:00 the lights work over the flat-top rock west of town while the player is in town, and the attendant stops to watch them (text, no voice); night 25 from 15:00 the desk at OPS has been tidied by someone, two strips ringed at the same minute, before the big night's round 3. Each waits for the player, has a row on TONIGHT/NOW, and missed is pencilled missed on the map with a slip the next morning. 0 = as before."),ECVF_Default);

static TAutoConsoleVariable<int32> CVarSpineHoldPlace(TEXT("s47.spine.HoldPlace"),1,TEXT("Integration review 1 Dec: 1 the place a spine beat holds tonight (night 21: the flat-top rock, where the Director's farm_lights works from 21:00) is kept out of the cattle rig drive-out's draw and the hive's land places that night, and the drive-out's call waits while the Director has something on the ground. 0 = as before."),ECVF_Default);

namespace S47Hap
{
 bool Clean(const FString& Text);
}

bool S47SpineBeats::On(){return CVarSpineWeeks24b.GetValueOnAnyThread()!=0&&S47SpineWeek1::WeeksOn();}

namespace S47SpineBeatsLocal
{
 using FBeat=S47SpineBeats::FBeat;
 using EBeat=S47SpineBeats::EBeat;
 const FBeat Beats[]={
  // Night 10: over the dishes at dusk, the Director's dusk_orb hours (18:30 to 23:15); the OLD MINE row comes after midnight.
  {EBeat::Drone10,10,20.5,23.25,18.,TEXT("array"),TEXT("low light"),
   TEXT("ANTENNA FIELD / From 20:30, out among the dishes. Look up now and then."),
   TEXT("A slip by the phone, in a hard square hand: \"A low light came in over the dishes last evening and hung there, the way they do when they are looking for something. Nobody was out on the ground to see it. D.\""),
   true,EBeat::Num},
  // Night 19: after the dogs (the ALDERETE PLACE row from 22:00), the yard from 00:30, the truck in it.
  {EBeat::Truck19,19,24.5,26.5,24.,TEXT("saro_yard"),TEXT("light over the yard"),
   TEXT("SARO YARD / Be back after 00:30, the truck in the yard."),
   TEXT("A slip by the phone, in a hard square hand: \"A light came down low over the yard after midnight, over where the truck stands, and hung there a long while. Nobody was here. D.\""),
   true,EBeat::Num},
  {EBeat::Drown19,19,26.+50./60.,29.,-1.,nullptr,nullptr,nullptr,nullptr,true,EBeat::Truck19},
  // Night 21: from the forecourt (the CALICHE GAS row), the lights over the flat-top rock west of town.
  {EBeat::Flat21,21,21.,25.,18.,TEXT("saucer_rock"),TEXT("lights on the rock"),
   TEXT("WEST OF TOWN / After 21:00, from the gas station, watch the flat-top rock."),
   TEXT("A slip by the phone, in a hard square hand: \"There were lights over the flat-top rock west of town last night, working back and forth like a man walking a field. Nobody from here was in town to see them. D.\""),
   true,EBeat::Num},
  {EBeat::Attendant21,21,21.,25.,-1.,nullptr,nullptr,nullptr,nullptr,true,EBeat::Flat21},
  // Night 25: the afternoon at OPS, before the big night's round 3 (fixed at night, BigFixedNight(3)); no Weeks24 row needed.
  {EBeat::Desk25,25,15.,22.,12.,TEXT("saro"),TEXT("desk"),
   TEXT("SARO OPS / Back at the desk after 15:00."),
   TEXT("A slip by the phone, in a hard square hand: \"Somebody was in the building yesterday afternoon with nobody on watch. The desk is tidied and two strips are gone off the printer. Who was at my station? D.\""),
   false,EBeat::Num},
  // Night 19 follow-on: after Drown19, ~03:10 by the east yard fence at the yard lamp edge.
  {EBeat::FencePale19,19,27.+10./60.,29.,-1.,nullptr,nullptr,nullptr,nullptr,true,EBeat::Drown19},
 };
 static_assert(UE_ARRAY_COUNT(Beats)==S47SpineBeats::BeatCount,"one row per beat");
 constexpr uint32 AllBits=(1u<<S47SpineBeats::BeatCount)-1u;
}

const S47SpineBeats::FBeat& S47SpineBeats::Of(EBeat B)
{
 const int32 I=FMath::Clamp(int32(B),0,BeatCount-1);
 return S47SpineBeatsLocal::Beats[I];
}
TArrayView<const S47SpineBeats::FBeat> S47SpineBeats::All(){return TArrayView<const FBeat>(S47SpineBeatsLocal::Beats,BeatCount);}

S47J::FObj S47SpineBeats::Save(const FState& S)
{
 if(!S.Done&&!S.Missed&&!S.Opened&&!S.Came&&!S.Slips&&!S.bReported&&!S.N3.Any())return S47J::FObj();
 const S47J::FObj O=S47J::New();
 S47J::Set(O,TEXT("done"),int32(S.Done));S47J::Set(O,TEXT("missed"),int32(S.Missed));S47J::Set(O,TEXT("opened"),int32(S.Opened));
 S47J::Set(O,TEXT("came"),int32(S.Came));S47J::Set(O,TEXT("slips"),int32(S.Slips));
 if(S.bReported)S47J::Set(O,TEXT("reported"),true);
 if(S.N3.Any())
 {
  const S47J::FObj N=S47J::New();
  if(S.N3.bPostPosted)S47J::Set(N,TEXT("postPosted"),true);
  if(S.N3.bPostPicked)S47J::Set(N,TEXT("postPicked"),true);
  if(S.N3.bPostPaid)S47J::Set(N,TEXT("postPaid"),true);
  if(S.N3.bDewRuined)S47J::Set(N,TEXT("dewRuined"),true);
  if(S.N3.AwaySeconds>0)S47J::Set(N,TEXT("awaySec"),S.N3.AwaySeconds);
  if(S.N3.bWasAway)S47J::Set(N,TEXT("wasAway"),true);
  if(S.N3.bOpsDone)S47J::Set(N,TEXT("opsDone"),true);
  if(S.N3.bLogbookNote)S47J::Set(N,TEXT("logbook"),true);
  S47J::Set(O,TEXT("n3"),N);
 }
 return O;
}
S47SpineBeats::FState S47SpineBeats::Load(const S47J::FObj& O)
{
 FState S;
 if(!O.IsValid())return S;
 const auto Bits=[&O](const TCHAR* K){const int32 V=S47J::Int(O,K);return V>0?uint32(V)&S47SpineBeatsLocal::AllBits:0u;};
 S.Done=Bits(TEXT("done"));S.Missed=Bits(TEXT("missed"));S.Opened=Bits(TEXT("opened"));S.Came=Bits(TEXT("came"));S.Slips=Bits(TEXT("slips"));
 S.bReported=S47J::Bool(O,TEXT("reported"));
 if(const S47J::FObj N=S47J::Obj(O,TEXT("n3")))
 {
  S.N3.bPostPosted=S47J::Bool(N,TEXT("postPosted"));
  S.N3.bPostPicked=S47J::Bool(N,TEXT("postPicked"));
  S.N3.bPostPaid=S47J::Bool(N,TEXT("postPaid"));
  S.N3.bDewRuined=S47J::Bool(N,TEXT("dewRuined"));
  const double Away=S47J::Num(N,TEXT("awaySec"));S.N3.AwaySeconds=FMath::IsFinite(Away)&&Away>0?Away:0.;
  S.N3.bWasAway=S47J::Bool(N,TEXT("wasAway"));
  S.N3.bOpsDone=S47J::Bool(N,TEXT("opsDone"));
  S.N3.bLogbookNote=S47J::Bool(N,TEXT("logbook"));
 }
 return S;
}

bool S47SpineBeats::Live(bool bOn,const FBeat& B,int32 Night,bool bRowScheduled,bool bBigLive)
{
 return bOn&&B.Night>0&&Night==B.Night&&(!B.bNeedsRow||bRowScheduled)&&!bBigLive;
}
bool S47SpineBeats::HoldPlaceOn(){return CVarSpineHoldPlace.GetValueOnAnyThread()!=0;}
TArray<FString> S47SpineBeats::PlacesTonight(bool bOn,const FState& S,int32 Night,bool bRowScheduled,bool bBigLive)
{
 TArray<FString> Out;
 for(const FBeat& B:All())
  if(B.Place&&*B.Place&&!S.IsMissed(B.Beat)&&Live(bOn,B,Night,bRowScheduled,bBigLive))Out.AddUnique(FString(B.Place));
 return Out;
}
bool S47SpineBeats::Ready(const FState& S,const FBeat& B)
{
 // A follow-on follows its beat once it came, or once the player came for it and it never could (night 19: at SARO without the truck).
 return !S.IsDone(B.Beat)&&!S.IsMissed(B.Beat)&&(B.After==EBeat::Num||S.IsDone(B.After)||S.Has(S.Came,B.After));
}
bool S47SpineBeats::InWindow(const FBeat& B,double NightHour){return NightHour>=B.From&&NightHour<B.Until;}
double S47SpineBeats::CloseAt(const FBeat& B){return B.Night>0?(B.Night-1)*86400.+B.Until*3600.:-1.;}
bool S47SpineBeats::MissNow(const FState& S,const FBeat& B,double Clock)
{
 if(!B.Place||!FMath::IsFinite(Clock)||CloseAt(B)<0||Clock<CloseAt(B))return false;
 return S.Has(S.Opened,B.Beat)&&!S.Has(S.Came,B.Beat)&&!S.IsDone(B.Beat)&&!S.IsMissed(B.Beat);
}
FString S47SpineBeats::RowText(const FState& S,const FBeat& B,double NightHour)
{
 if(!B.Row||B.RowFrom<0||!Ready(S,B)||NightHour<B.RowFrom||NightHour>=B.Until)return FString();
 return B.Row;
}

bool S47SpineBeats::DroneSees(bool bOutside,double DistM,double ForS)
{
 return bOutside&&FMath::IsFinite(DistM)&&DistM<=DroneSeesM&&ForS>=DroneSeesS;
}
double S47SpineBeats::PaleFrom(double NightHour)
{
 if(!FMath::IsFinite(NightHour)||NightHour>=PaleLatest)return -1.;
 return FMath::Max(PaleEarliest,NightHour+.25);
}
double S47SpineBeats::PalePlanned(double Existing,double Pale,double SlotAt,bool bOtherDanger,bool bCalm)
{
 if(Existing>=0)return Existing;
 if(Pale<0||bOtherDanger||bCalm)return -1.;
 return SlotAt>Pale&&SlotAt<PaleLatest?SlotAt:Pale;
}
double S47SpineBeats::SlipGoneAt(const FBeat& B){return B.Night>0?double(B.Night)*86400.+20*3600.:-1.;}
FString S47SpineBeats::ClockSafe(double Clock)
{
 int32 Min=int32(FMath::Fmod(FMath::Max(0.,FMath::IsFinite(Clock)?Clock:0.),86400.))/60;
 if((Min%60)==47)++Min; // (an hour never reads 47)
 Min%=1440;
 return FString::Printf(TEXT("%02d:%02d"),Min/60,Min%60);
}
bool S47SpineBeats::AttendantSees(bool bLightsUp,double DistM,bool bAway)
{
 return bLightsUp&&!bAway&&FMath::IsFinite(DistM)&&DistM<=AttendantNearM;
}
bool S47SpineBeats::N3OpsReady(const FN3State& N3,double NightHour,bool bInOps)
{
 if(N3.bOpsDone||!bInOps||NightHour<N3OpsHour||NightHour>=30.)return false;
 return N3.bPostPicked||(N3.bWasAway&&N3.AwaySeconds>=N3AwayOpsS);
}
FString S47SpineBeats::N3RowText(const FN3State& N3,double NightHour,double Clock)
{
 if(N3.bPostPosted&&!N3.bPostPicked&&!N3.bDewRuined&&NightHour>=N3FromHour&&Clock<N3DewAt)
  return TEXT("POST BOX / by 20:30 / bring in the mail");
 if(N3.bLogbookNote&&NightHour<30.)return TEXT("NOW: LOG BOOK / another hand");
 if(N3.bDewRuined&&!N3.bPostPaid&&NightHour<26.)return TEXT("NOW: CREDIT SLIP");
 return FString();
}

// ---------------------------------------------------------------- the words
FString S47SpineBeats::Key(EBeat B)
{
 switch(B)
 {
 case EBeat::Drone10: return TEXT("spine_lights_saw_d10");
 case EBeat::Truck19: return TEXT("spine_yard_light_d19");
 case EBeat::Drown19: return TEXT("spine_drowned_d19");
 case EBeat::Flat21: return TEXT("spine_rock_lights_d21");
 case EBeat::Attendant21: return TEXT("spine_attendant_d21");
 case EBeat::Desk25: return TEXT("spine_two_strips_d25");
 case EBeat::FencePale19: return TEXT("spine_fence_pale_d19");
 default: return FString();
 }
}
FString S47SpineBeats::ReportRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s one of the low lights over the dishes stopped dead over me and held there. Then it went, straight up and gone, as if it had seen what it came for."),*Clock);
}
FString S47SpineBeats::DrownToast(bool bCarSet,bool bOffAir)
{
 if(!bCarSet)return TEXT("The walkie opens on nobody, one long flat hiss with nothing under it, and shuts.");
 return bOffAir
  ?FString(TEXT("1420 has been off the air since four. The dead air on it goes under a flat carrier for seven seconds, louder than the station ever is, and then back to nothing."))
  :FString(TEXT("1420 goes under. A flat carrier sits on top of Earl for seven seconds, with nothing in it. Then Earl again, in the middle of a word."));
}
FString S47SpineBeats::DrownRecord(const FString& Clock,bool bCarSet,bool bOffAir,bool bAfterLight)
{
 return FString::Printf(TEXT("At %s %s%s"),*Clock,bAfterLight?TEXT(" A light stood over the truck in the yard earlier tonight."):TEXT(""),
  !bCarSet?TEXT("the walkie opened by itself on one long flat hiss with nobody on it.")
  :bOffAir?TEXT("the dead air on 1420, off the air since four, went under one flat carrier for about seven seconds.")
  :TEXT("1420 went under one flat carrier for about seven seconds, Earl gone under it mid-word."));
}
FString S47SpineBeats::AttendantToast()
{
 return TEXT("The attendant has seen it too. He has stopped where he stands and is looking west, at the light over the flat-top rock. He does not look round, and he says nothing.");
}
FString S47SpineBeats::AttendantRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s lights worked back and forth over the flat-top rock west of town. The night man at the gas station stopped and watched them the whole time, and would not say a word about it."),*Clock);
}
FString S47SpineBeats::DeskToast()
{
 return TEXT("OPS DESK / Somebody has been at the desk. It is tidied, and two strips lie side by side: one off the array's printer, one off a field logger's tape. The same minute is ringed in pencil on both, 02:14. Not my hand. The coffee in the cup is still warm.");
}
FString S47SpineBeats::DeskRecord()
{
 return TEXT("Day 25: someone was at the OPS desk while I was out. Two strips laid side by side, the array's printer and a field logger's tape, the same minute ringed on both, 02:14. Not my hand. Fresh tracks in the gravel by the gate.");
}
FString S47SpineBeats::FencePaleToast()
{
 return TEXT("Something pale stands low by the east fence at the edge of the yard lamp, then draws back into the dark.");
}
FString S47SpineBeats::FencePaleRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s something pale stood low by the east fence at the edge of the yard lamp, watching the yard. When I looked straight at it, it pulled back into the dark."),*Clock);
}
FString S47SpineBeats::N3DalePostToast()
{
 return TEXT("Mail's at the box. Ward's envelope. Bring it in before the dew. That's your film money for the station.");
}
FString S47SpineBeats::N3PostPaidToast(int32 Pay)
{
 return FString::Printf(TEXT("POST BOX / Ward's envelope brought in dry before the dew. Film allowance credited (+$%d)."),Pay);
}
FString S47SpineBeats::N3DewToast()
{
 return TEXT("POST BOX / The dew got to Ward's envelope on the post. The damp check will wait for a credit slip tomorrow.");
}
FString S47SpineBeats::N3OpsToast(bool bLogbook)
{
 return bLogbook
  ?FString(TEXT("OPS CONTROL / The overhead lamp is off, the console chair is swung toward the window, headphones hiss faintly on the desk with a three-beat pulse, and a logbook note points toward Alderete."))
  :FString(TEXT("OPS CONTROL / The overhead lamp is off, the console chair is swung toward the window, and the headphones on the desk carry faint static and a three-beat pulse."));
}
FString S47SpineBeats::N3PostRecord(const FString& Clock,int32 Pay)
{
 return FString::Printf(TEXT("At %s I brought Ward's envelope in from the mailbox before the dew settled, keeping the station's film allowance ($%d)."),*Clock,Pay);
}
FString S47SpineBeats::N3DewRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s Ward's envelope at the mailbox was damp from the night dew. The check cannot be cashed tonight; noted for a credit slip on night 4."),*Clock);
}
FString S47SpineBeats::N3OpsRecord(const FString& Clock,bool bChairTurned)
{
 return FString::Printf(TEXT("At %s back in OPS control: the overhead lamp was out%s, and the headphones on the desk carried faint static with a quiet three-beat motif."),*Clock,bChairTurned?TEXT(", the console chair turned toward the window"):TEXT(", the console chair facing the window"));
}
FString S47SpineBeats::N3LogbookRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s another hand had left a line open in the OPS logbook pointing toward the Alderete place."),*Clock);
}

bool S47SpineBeats::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* What){OK&=B;Lines.Add(FString::Printf(TEXT("%s spine beats: %s"),B?TEXT("PASS"):TEXT("FAIL"),What));};
 // The table: one row per beat in order, on nights 10, 19, 21 and 25, inside the night, each with its place, pin, row and slip; a
 // follow-on has none of them and follows a beat of its own night.
 {
  bool bTable=All().Num()==BeatCount;
  for(int32 I=0;I<BeatCount;++I)
  {
   const FBeat& B=All()[I];
   bTable&=int32(B.Beat)==I&&(B.Night==10||B.Night==19||B.Night==21||B.Night==25)&&B.From>=8.&&B.From<B.Until&&B.Until<=30.;
   if(B.Place)bTable&=B.Pin&&*B.Pin&&B.Row&&*B.Row&&B.Slip&&*B.Slip&&B.RowFrom>=0&&B.RowFrom<=B.From&&B.After==EBeat::Num;
   else bTable&=!B.Pin&&!B.Row&&!B.Slip&&B.After!=EBeat::Num&&Of(B.After).Night==B.Night&&(Of(B.After).Place!=nullptr||Of(B.After).After!=EBeat::Num)&&B.From>=Of(B.After).From;
  }
  Check(bTable,TEXT("a beat each on nights 10, 19, 21 and 25 with its place, pin, row and slip; the drowning, fence pale and attendant follow their night's beats"));
 }
 // Tom's rules: nights 10, 19 and 21 only with their Weeks24 row scheduled (S47SpineWeek1::BigHolds and the mission keep it off a
 // big night's night); night 25 is the big night's (round 3, at night), so its beat is in the afternoon, ended hours before the round.
 {
  const FBeat& Desk=Of(EBeat::Desk25);
  bool bRows=true;
  for(const FBeat& B:All())if(B.bNeedsRow)bRows&=S47SpineWeek1::RowOf(B.Night)!=nullptr;
  Check(bRows&&!Desk.bNeedsRow&&S47SpineWeek1::RowOf(25)==nullptr&&Desk.From>=12.&&Desk.Until<=22.&&Desk.Until+3.<=26.,
   TEXT("10, 19 and 21 ride on their Weeks24 row (none on a big night's night); 25's desk is the afternoon's, over by 22:00, before round 3"));
  Check(Live(true,Of(EBeat::Drone10),10,true,false)&&!Live(false,Of(EBeat::Drone10),10,true,false)&&!Live(true,Of(EBeat::Drone10),11,true,false)
   &&!Live(true,Of(EBeat::Drone10),10,false,false)&&!Live(true,Of(EBeat::Truck19),19,true,true)&&Live(true,Desk,25,false,false)&&!Live(true,Desk,25,false,true),
   TEXT("live only switched on, on its night, with its row (25 without), never with the big night on the ground"));
 }
 // Integration review (1 Dec): tonight's beat holds its place; night 21's rock while its row is scheduled, also once its lights came, not
 // once missed, never switched off, on another night or with the big night on the ground.
 {
  FState S;FState Came;Came.Done=Bit(EBeat::Flat21);FState Missed;Missed.Missed=Bit(EBeat::Flat21);
  const TArray<FString> N21=PlacesTonight(true,S,21,true,false);
  Check(N21.Num()==1&&N21[0]==TEXT("saucer_rock")&&PlacesTonight(true,Came,21,true,false).Contains(TEXT("saucer_rock"))&&PlacesTonight(true,Missed,21,true,false).IsEmpty()
   &&PlacesTonight(false,S,21,true,false).IsEmpty()&&PlacesTonight(true,S,21,false,false).IsEmpty()&&PlacesTonight(true,S,21,true,true).IsEmpty()
   &&PlacesTonight(true,S,20,true,false).IsEmpty()&&PlacesTonight(true,S,22,true,false).IsEmpty()&&PlacesTonight(true,S,25,false,false)==TArray<FString>{TEXT("saro")},
   TEXT("tonight's beat holds its place (night 21: the flat-top rock) while live, also once it came, not once missed, never off, on another night or the big night's"));
 }
 // The low lights' hours (dusk_orb 18:30 to 23:15 over the dishes; in the dark at the yard), the lights over the rock in the dark.
 {
  const FBeat& Drone=Of(EBeat::Drone10);const FBeat& Truck=Of(EBeat::Truck19);const FBeat& Flat=Of(EBeat::Flat21);
  Check(Drone.From>=18.5&&Drone.Until<=23.25&&Truck.From>=19.&&Truck.Until<=30.&&Flat.From>=19.&&Flat.Until<=30.&&FCString::Strcmp(Drone.Place,TEXT("array"))==0
   &&FCString::Strcmp(Truck.Place,TEXT("saro_yard"))==0&&FCString::Strcmp(Flat.Place,TEXT("saucer_rock"))==0&&FCString::Strcmp(Of(EBeat::Desk25).Place,TEXT("saro"))==0,
   TEXT("the lights over the dishes inside the dusk visit's hours, the yard's and the rock's in the dark, each at its catalogue place"));
 }
 // The chain: the drowning only after the light over the truck, the attendant only after the lights over the rock.
 {
  FState S;
  const bool bBefore=!Ready(S,Of(EBeat::Drown19))&&!Ready(S,Of(EBeat::Attendant21))&&Ready(S,Of(EBeat::Truck19))&&Ready(S,Of(EBeat::Flat21));
  S.Done|=Bit(EBeat::Truck19)|Bit(EBeat::Flat21);
  const bool bAfter=Ready(S,Of(EBeat::Drown19))&&Ready(S,Of(EBeat::Attendant21))&&!Ready(S,Of(EBeat::Truck19));
  S.Missed|=Bit(EBeat::Desk25);
  FState CameOnly;CameOnly.Came=Bit(EBeat::Truck19);
  FState DrownDone;DrownDone.Done=Bit(EBeat::Drown19);
  const FBeat& Fence=Of(EBeat::FencePale19);
  Check(bBefore&&bAfter&&!Ready(S,Of(EBeat::Desk25))&&Ready(FState(),Of(EBeat::Desk25))&&Ready(CameOnly,Of(EBeat::Drown19))
   &&!Ready(S,Fence)&&Ready(DrownDone,Fence)&&Fence.Night==19&&FMath::IsNearlyEqual(Fence.From,27.+10./60.)&&Fence.Until==29.&&!MissNow(DrownDone,Fence,30*86400.)
   &&!DrownRecord(TEXT("02:50"),false,false,false).Contains(TEXT("truck")),
   TEXT("the drowning follows the light over the truck (or the player come to SARO for it without the truck), fence pale follows drowning, the attendant the lights over the rock; done or missed is never asked again"));
 }
 // A miss: only at the close of its window, only when it was open with nothing but the player's absence keeping it back, never when the
 // player came (a refusal then lapses it), never for a follow-on.
 {
  const FBeat& Drone=Of(EBeat::Drone10);
  const double Close=9*86400.+23.25*3600.;
  FState Open;Open.Opened=Bit(EBeat::Drone10);
  FState Came=Open;Came.Came=Bit(EBeat::Drone10);
  FState Done=Open;Done.Done=Bit(EBeat::Drone10);
  FState Never;
  FState Drown;Drown.Opened=Bit(EBeat::Drown19);
  Check(CloseAt(Drone)==Close&&!MissNow(Open,Drone,Close-1)&&MissNow(Open,Drone,Close)&&MissNow(Open,Drone,Close+86400.)&&!MissNow(Came,Drone,Close)&&!MissNow(Done,Drone,Close)
   &&!MissNow(Never,Drone,Close)&&!MissNow(Drown,Of(EBeat::Drown19),30*86400.),
   TEXT("missed at its window's close only when it was open and the player never came; never when it came or was refused to the player, never for a follow-on"));
  Check(S47SpineWeek1::SlipDue(10,10*86400.+S47SpineWeek1::SlipHour*3600.)&&!S47SpineWeek1::SlipDue(10,9*86400.+23.5*3600.),TEXT("its slip is read the next morning from 09:30, as a row's"));
 }
 // The rows: from RowFrom to the window's close, gone once done.
 {
  const FBeat& Drone=Of(EBeat::Drone10);
  FState S;FState Done;Done.Done=Bit(EBeat::Drone10);
  Check(RowText(S,Drone,18.).StartsWith(TEXT("ANTENNA FIELD"))&&RowText(S,Drone,17.9).IsEmpty()&&RowText(S,Drone,23.25).IsEmpty()&&RowText(Done,Drone,20.).IsEmpty()
   &&RowText(S,Of(EBeat::Drown19),27.).IsEmpty()&&RowText(S,Of(EBeat::Desk25),12.).StartsWith(TEXT("SARO OPS"))&&RowText(S,Of(EBeat::Truck19),24.).StartsWith(TEXT("SARO YARD")),
   TEXT("each row from its hour to its window's close, gone once it has come; a follow-on has none"));
 }
 // Night 10: seen near (out on the ground within 40 m for 4 s), and the pale one never before 22:00 nor before night 5 (CE-3).
 {
  Check(DroneSees(true,40.,4.)&&!DroneSees(false,10.,10.)&&!DroneSees(true,40.1,10.)&&!DroneSees(true,20.,3.9),TEXT("the lights see the player out on the ground within 40 m for four seconds, never indoors"));
  bool bLate=true;
  for(double H=18.;H<32.;H+=.25){const double P=PaleFrom(H);if(P>=0)bLate&=P>=S47NightTiers::NearFreeHour&&P>=S47CloseEncounter::LateHour&&P>=PaleEarliest&&P>=H;}
  Check(bLate&&PaleFrom(20.6)==PaleEarliest&&FMath::IsNearlyEqual(PaleFrom(23.1),23.35)&&PaleFrom(PaleLatest)<0&&Of(EBeat::Drone10).Night>=S47CloseEncounter::LateNight&&S47CloseEncounter::OfEvent(TEXT("figure_near"))>=S47CloseEncounter::EKind::CE3&&S47CloseEncounter::CanTake(TEXT("figure_near")),
   TEXT("reported, the pale one (figure_near, a CE-3 that can take) is planned from 23:00 at the earliest, never before 22:00 or night 5, not past 04:00"));
  Check(PalePlanned(25.,23.,25.,false,false)==25.&&PalePlanned(22.5,23.,-1,true,true)==22.5&&PalePlanned(-1,23.,-1,false,false)==23.&&PalePlanned(-1,23.,25.5,false,false)==25.5
   &&PalePlanned(-1,23.,22.,false,false)==23.&&PalePlanned(-1,23.,-1,true,false)<0&&PalePlanned(-1,23.,-1,false,true)<0&&PalePlanned(-1,-1,25.,false,false)<0&&PalePlanned(-1,23.,PaleLatest,false,false)==23.,
   TEXT("a figure_near the night drew stays on its hour (its forewarnings with it); none drawn, one is added only with no other danger and no calm, at the slot's hour when later"));
 }
 // The records' clock never reads 47 (xx:47 goes a minute on); the slip's last hour is 20:00 the next day; 1420 is off the air from four.
 {
  bool bNo47=true;
  for(int32 Mn=0;Mn<1440;++Mn)bNo47&=!ClockSafe(Mn*60.+30.).Contains(TEXT("47"));
  Check(bNo47&&ClockSafe(20*3600.+47*60.)==TEXT("20:48")&&ClockSafe(23*3600.+47*60.+59.)==TEXT("23:48")&&ClockSafe(2*3600.+50*60.)==TEXT("02:50")&&ClockSafe(9*86400.+21*3600.)==TEXT("21:00")
   &&SlipGoneAt(Of(EBeat::Drone10))==10*86400.+20*3600.&&!S47SpineWeek1::SlipDue(10,SlipGoneAt(Of(EBeat::Drone10)))&&S47SpineWeek1::SlipDue(10,SlipGoneAt(Of(EBeat::Drone10))-1)
   &&SignOffHour==24.+4.&&Of(EBeat::Drown19).From<SignOffHour&&Of(EBeat::Drown19).Until>SignOffHour&&!DrownToast(true,true).Contains(TEXT("Earl again")),
   TEXT("the records' clock never reads 47; a slip is let go at 20:00 the next day; after four 1420's dead air drowns, never Earl"));
 }
 // Night 21: the attendant watches only while the lights are up, at his post, the player near the station.
 Check(AttendantSees(true,60.,false)&&!AttendantSees(false,10.,false)&&!AttendantSees(true,10.,true)&&!AttendantSees(true,60.1,false)&&FlatNearM>AttendantNearM,
  TEXT("the attendant watches the lights only while they are up, when he is at his post and the player is by the station"));
 // Saved and loaded as it was; nothing to keep keeps nothing; an older save or a new game starts empty.
 {
  FState S;S.Done=Bit(EBeat::Drone10)|Bit(EBeat::Truck19);S.Missed=Bit(EBeat::Flat21);S.Opened=Bit(EBeat::Flat21)|Bit(EBeat::Drone10);S.Came=Bit(EBeat::Drone10);S.Slips=Bit(EBeat::Flat21);S.bReported=true;
  S.N3.bPostPosted=true;S.N3.bPostPicked=true;S.N3.bPostPaid=true;S.N3.AwaySeconds=1500.;S.N3.bWasAway=true;S.N3.bOpsDone=true;S.N3.bLogbookNote=true;
  const FState L=Load(Save(S));
  const S47J::FObj Junk=S47J::New();S47J::Set(Junk,TEXT("done"),int32(0x7fffffff));S47J::Set(Junk,TEXT("missed"),-5);
  const FState J=Load(Junk);
  Check(L.Done==S.Done&&L.Missed==S.Missed&&L.Opened==S.Opened&&L.Came==S.Came&&L.Slips==S.Slips&&L.bReported
   &&L.N3.bPostPosted&&L.N3.bPostPicked&&L.N3.bPostPaid&&!L.N3.bDewRuined&&FMath::IsNearlyEqual(L.N3.AwaySeconds,1500.)&&L.N3.bWasAway&&L.N3.bOpsDone&&L.N3.bLogbookNote
   &&!Save(FState()).IsValid()&&Load(S47J::FObj()).Done==0&&!Load(S47J::FObj()).N3.Any()
   &&!Load(S47J::FObj()).bReported&&J.Done==S47SpineBeatsLocal::AllBits&&J.Missed==0&&(J.Done&Bit(EBeat::FencePale19))!=0,TEXT("kept in the save as it was; an older save or a new game has none; a bad number keeps only real beats"));
 }
 // Night 19 FencePale19: window (27+10/60 .. 29), off-window/live rules, chaining after Drown19, missed/no-miss follow-on rules, and save-load persistence.
 {
  const FBeat& Fence=Of(EBeat::FencePale19);
  const bool bWindow=InWindow(Fence,27.+10./60.)&&InWindow(Fence,27.2)&&InWindow(Fence,28.99)
   &&!InWindow(Fence,24.5)&&!InWindow(Fence,27.)&&!InWindow(Fence,27.+9.99/60.)&&!InWindow(Fence,29.)&&!InWindow(Fence,29.5);
  const bool bLive=Live(true,Fence,19,true,false)&&!Live(false,Fence,19,true,false)&&!Live(true,Fence,18,true,false)
   &&!Live(true,Fence,20,true,false)&&!Live(true,Fence,19,false,false)&&!Live(true,Fence,19,true,true);
  FState TruckOnly;TruckOnly.Done=Bit(EBeat::Truck19);
  FState DrownDone;DrownDone.Done=Bit(EBeat::Drown19);
  FState DrownCame;DrownCame.Came=Bit(EBeat::Drown19);
  FState DrownMissed;DrownMissed.Missed=Bit(EBeat::Drown19);
  FState FenceDone=DrownDone;FenceDone.Done|=Bit(EBeat::FencePale19);
  FState FenceMissed=DrownDone;FenceMissed.Missed|=Bit(EBeat::FencePale19);
  FState TruckMissed=DrownDone;TruckMissed.Missed=Bit(EBeat::Truck19);
  const bool bChain=!Ready(FState(),Fence)&&!Ready(TruckOnly,Fence)&&Ready(DrownDone,Fence)&&Ready(DrownCame,Fence)
   &&!Ready(DrownMissed,Fence)&&!Ready(FenceDone,Fence)&&!Ready(FenceMissed,Fence)
   &&RowText(DrownDone,Fence,27.2).IsEmpty()&&PlacesTonight(true,TruckMissed,19,true,false).IsEmpty();
  FState FenceOpen=DrownDone;FenceOpen.Opened|=Bit(EBeat::FencePale19);
  const bool bNoMiss=CloseAt(Fence)==18.*86400.+29.*3600.&&SlipGoneAt(Fence)==19.*86400.+20.*3600.
   &&!MissNow(FenceOpen,Fence,CloseAt(Fence)-1.)&&!MissNow(FenceOpen,Fence,CloseAt(Fence))&&!MissNow(FenceOpen,Fence,30.*86400.)
   &&FencePaleStandS>0.&&FencePaleStareGoneS>0.&&FencePaleMaxS>0.&&FencePaleNearM>0.&&FencePaleMaxS!=47.;
  FState FReady=FenceOpen;
  const FState FReadyL=Load(Save(FReady));
  const FState FDoneL=Load(Save(FenceDone));
  const FState FMissL=Load(Save(FenceMissed));
  const bool bSave=Ready(FReadyL,Fence)&&FReadyL.Has(FReadyL.Opened,EBeat::FencePale19)
   &&FDoneL.IsDone(EBeat::FencePale19)&&FDoneL.IsDone(EBeat::Drown19)&&!FDoneL.IsMissed(EBeat::FencePale19)&&!Ready(FDoneL,Fence)
   &&FMissL.IsMissed(EBeat::FencePale19)&&!Ready(FMissL,Fence);
  Check(bWindow&&bLive&&bChain&&bNoMiss&&bSave,
   TEXT("night 19 FencePale19: window 03:10-05:00 only, off-window/live rules, chains only after Drown19, follow-on never missed, and save/load keeps state"));
 }
 // Night 3: post box row until 20:40 dew deadline, OPS return ready with mail or >=20 min away from 20:10+.
 {
  FN3State N;N.bPostPosted=true;
  Check(N3RowText(N,19.5,2.*86400.+19.5*3600.)==TEXT("POST BOX / by 20:30 / bring in the mail")
   &&N3RowText(N,N3DewHour,N3DewAt).IsEmpty()&&!N3OpsReady(N,20.0,true)&&!N3OpsReady(N,20.5,true),
   TEXT("night 3 post box row holds from 19:30 until the 20:40 dew deadline; OPS return waits until 20:10 with mail or >=20 min away"));
  N.bPostPicked=true;
  Check(N3RowText(N,20.,2.*86400.+20.*3600.).IsEmpty()&&N3OpsReady(N,N3OpsHour,true)&&!N3OpsReady(N,N3OpsHour,false),
   TEXT("night 3 mail pickup clears the post box row and readies OPS return from 20:10 indoors"));
  FN3State Away;Away.bWasAway=true;Away.AwaySeconds=N3AwayOpsS;
  Check(N3OpsReady(Away,N3OpsHour,true)&&!N3OpsReady(FN3State{true,false,false,true,0.,false,false,false},N3OpsHour,true),
   TEXT("night 3 OPS return triggers after 20 min away too; dew alone does not trigger it"));
  Away.bOpsDone=true;Away.bLogbookNote=true;
  Check(N3RowText(Away,21.,2.*86400.+21.*3600.)==TEXT("NOW: LOG BOOK / another hand"),
   TEXT("night 3 >=40 min away sets NOW: LOG BOOK / another hand"));
  // Night 3 thorough coverage: N3OpsReady, N3RowText, dew/paid/OPS/logbook transitions + Save/Load round-trip.
  const bool bN3Windows=N3RowText(N,19.49,2.*86400.+19.49*3600.).IsEmpty()
   &&!N3OpsReady(N,N3OpsHour-.01,true)&&N3OpsReady(N,29.99,true)&&!N3OpsReady(N,30.,true);
  FN3State Paid;Paid.bPostPosted=true;Paid.bPostPicked=true;Paid.bPostPaid=true;
  const bool bN3Paid=N3RowText(Paid,20.2,2.*86400.+20.2*3600.).IsEmpty()&&N3OpsReady(Paid,N3OpsHour,true)&&!N3OpsReady(Paid,N3OpsHour,false);
  FN3State Dew;Dew.bPostPosted=true;Dew.bDewRuined=true;Dew.bWasAway=true;Dew.AwaySeconds=600.;
  const bool bN3Dew=N3RowText(Dew,20.8,N3DewAt+60.)==TEXT("NOW: CREDIT SLIP")&&N3RowText(Dew,26.,N3DewAt+6*3600.).IsEmpty()
   &&!N3OpsReady(Dew,20.8,true);
  FN3State ShortAway;ShortAway.bWasAway=true;ShortAway.AwaySeconds=N3AwayOpsS-1.;
  const bool bN3Away=!N3OpsReady(ShortAway,N3OpsHour,true)&&!N3OpsReady(Away,N3OpsHour,true)
   &&N3RowText(Away,29.9,2.*86400.+29.9*3600.)==TEXT("NOW: LOG BOOK / another hand")
   &&N3RowText(Away,30.,2.*86400.+30.*3600.).IsEmpty();
  FN3State BothLogDew=Dew;BothLogDew.bOpsDone=true;BothLogDew.bLogbookNote=true;BothLogDew.AwaySeconds=N3AwayLogbookS;
  const bool bN3Order=N3RowText(BothLogDew,21.,2.*86400.+21.*3600.)==TEXT("NOW: LOG BOOK / another hand");
  FState S3Dew;S3Dew.N3=Dew;
  const FState L3Dew=Load(Save(S3Dew));
  FState S3Full;S3Full.N3=Paid;S3Full.N3.bWasAway=true;S3Full.N3.AwaySeconds=N3AwayLogbookS;S3Full.N3.bOpsDone=true;S3Full.N3.bLogbookNote=true;
  const FState L3Full=Load(Save(S3Full));
  const S47J::FObj BadN3Root=S47J::New(),BadN3=S47J::New();
  S47J::Set(BadN3,TEXT("awaySec"),-50.);S47J::Set(BadN3Root,TEXT("n3"),BadN3);
  const FState L3Bad=Load(BadN3Root);
  const bool bN3Save=L3Dew.N3.bPostPosted&&L3Dew.N3.bDewRuined&&!L3Dew.N3.bPostPaid&&!L3Dew.N3.bPostPicked
   &&L3Dew.N3.bWasAway&&FMath::IsNearlyEqual(L3Dew.N3.AwaySeconds,600.)&&N3RowText(L3Dew.N3,21.,2.*86400.+21.*3600.)==TEXT("NOW: CREDIT SLIP")
   &&L3Full.N3.bPostPosted&&L3Full.N3.bPostPicked&&L3Full.N3.bPostPaid&&L3Full.N3.bWasAway&&FMath::IsNearlyEqual(L3Full.N3.AwaySeconds,N3AwayLogbookS)
   &&L3Full.N3.bOpsDone&&L3Full.N3.bLogbookNote&&!N3OpsReady(L3Full.N3,21.,true)&&N3RowText(L3Full.N3,21.,2.*86400.+21.*3600.)==TEXT("NOW: LOG BOOK / another hand")
   &&L3Bad.N3.AwaySeconds==0.&&!L3Bad.N3.Any();
  Check(bN3Windows&&bN3Paid&&bN3Dew&&bN3Away&&bN3Order&&bN3Save,
   TEXT("night 3 FN3State: N3OpsReady, N3RowText, dew/paid/OPS/logbook transitions and Save/Load round-trip"));
 }
 // Night 21 (Flat21 -> Attendant21): chaining, windows across 21..29, miss rules, and Save/Load.
 {
  const FBeat& Flat=Of(EBeat::Flat21);
  const FBeat& Att=Of(EBeat::Attendant21);
  const bool bN21Window=InWindow(Flat,21.)&&InWindow(Flat,22.5)&&InWindow(Flat,24.99)&&!InWindow(Flat,20.99)&&!InWindow(Flat,25.)&&!InWindow(Flat,27.)&&!InWindow(Flat,29.)
   &&InWindow(Att,21.)&&InWindow(Att,22.5)&&InWindow(Att,24.99)&&!InWindow(Att,20.99)&&!InWindow(Att,25.)&&!InWindow(Att,27.)&&!InWindow(Att,29.);
  const bool bN21Live=Live(true,Flat,21,true,false)&&Live(true,Att,21,true,false)
   &&!Live(false,Flat,21,true,false)&&!Live(true,Flat,21,false,false)&&!Live(true,Flat,21,true,true)&&!Live(true,Att,20,true,false)&&!Live(true,Att,21,true,true);
  FState Fresh,FlatCame,FlatDone,FlatMissed,AttDone;
  FlatCame.Opened=Bit(EBeat::Flat21);FlatCame.Came=Bit(EBeat::Flat21);
  FlatDone.Opened=Bit(EBeat::Flat21);FlatDone.Came=Bit(EBeat::Flat21);FlatDone.Done=Bit(EBeat::Flat21);
  FlatMissed.Opened=Bit(EBeat::Flat21);FlatMissed.Missed=Bit(EBeat::Flat21);FlatMissed.Slips=Bit(EBeat::Flat21);
  AttDone=FlatDone;AttDone.Done|=Bit(EBeat::Attendant21);
  const bool bN21Chain=Ready(Fresh,Flat)&&!Ready(Fresh,Att)&&Ready(FlatCame,Att)&&Ready(FlatDone,Att)&&!Ready(FlatDone,Flat)
   &&!Ready(FlatMissed,Flat)&&!Ready(FlatMissed,Att)&&!Ready(AttDone,Att)
   &&RowText(Fresh,Flat,18.).StartsWith(TEXT("WEST OF TOWN"))&&RowText(Fresh,Flat,17.99).IsEmpty()&&RowText(Fresh,Flat,25.).IsEmpty()
   &&RowText(FlatDone,Flat,22.).IsEmpty()&&RowText(FlatDone,Att,22.).IsEmpty()
   &&CloseAt(Flat)==20.*86400.+25.*3600.&&!MissNow(FlatCame,Flat,CloseAt(Flat))&&!MissNow(FlatDone,Att,30.*86400.);
  const FState L21Came=Load(Save(FlatCame)),L21Done=Load(Save(AttDone)),L21Miss=Load(Save(FlatMissed));
  const bool bN21Save=Ready(L21Came,Att)&&PlacesTonight(true,L21Came,21,true,false)==TArray<FString>{TEXT("saucer_rock")}
   &&L21Done.IsDone(EBeat::Flat21)&&L21Done.IsDone(EBeat::Attendant21)&&!Ready(L21Done,Att)&&PlacesTonight(true,L21Done,21,true,false).Contains(TEXT("saucer_rock"))
   &&L21Miss.IsMissed(EBeat::Flat21)&&!Ready(L21Miss,Att)&&PlacesTonight(true,L21Miss,21,true,false).IsEmpty();
  Check(bN21Window&&bN21Live&&bN21Chain&&bN21Save,
   TEXT("night 21 Flat21 -> Attendant21: windows across 21..29, live rules, chaining, no-miss follow-on and Save/Load"));
 }
 // Night 25 (Desk25): afternoon window (15..22 covering 15..19 before round 3), !bNeedsRow, miss rules, and Save/Load.
 {
  const FBeat& Desk=Of(EBeat::Desk25);
  const bool bN25Window=!Desk.bNeedsRow&&InWindow(Desk,15.)&&InWindow(Desk,17.)&&InWindow(Desk,19.)&&InWindow(Desk,21.99)
   &&!InWindow(Desk,14.99)&&!InWindow(Desk,22.)&&!InWindow(Desk,25.);
  const bool bN25Live=Live(true,Desk,25,false,false)&&Live(true,Desk,25,true,false)&&!Live(false,Desk,25,false,false)&&!Live(true,Desk,24,false,false)&&!Live(true,Desk,25,false,true);
  FState Fresh,Open,Done,Missed;
  Open.Opened=Bit(EBeat::Desk25);
  Done.Opened=Bit(EBeat::Desk25);Done.Came=Bit(EBeat::Desk25);Done.Done=Bit(EBeat::Desk25);
  Missed.Opened=Bit(EBeat::Desk25);Missed.Missed=Bit(EBeat::Desk25);Missed.Slips=Bit(EBeat::Desk25);
  const double DeskClose=24.*86400.+22.*3600.;
  const bool bN25Rules=RowText(Fresh,Desk,12.).StartsWith(TEXT("SARO OPS"))&&RowText(Fresh,Desk,15.).StartsWith(TEXT("SARO OPS"))&&RowText(Fresh,Desk,19.).StartsWith(TEXT("SARO OPS"))
   &&RowText(Fresh,Desk,11.99).IsEmpty()&&RowText(Fresh,Desk,22.).IsEmpty()&&RowText(Done,Desk,16.).IsEmpty()&&RowText(Missed,Desk,16.).IsEmpty()
   &&CloseAt(Desk)==DeskClose&&SlipGoneAt(Desk)==25.*86400.+20.*3600.
   &&!MissNow(Open,Desk,DeskClose-1.)&&MissNow(Open,Desk,DeskClose)&&!MissNow(Done,Desk,DeskClose)
   &&PlacesTonight(true,Fresh,25,false,false)==TArray<FString>{TEXT("saro")}&&PlacesTonight(true,Missed,25,false,false).IsEmpty();
  const FState L25Open=Load(Save(Open)),L25Done=Load(Save(Done)),L25Miss=Load(Save(Missed));
  const bool bN25Save=Ready(L25Open,Desk)&&MissNow(L25Open,Desk,DeskClose)&&RowText(L25Open,Desk,16.).StartsWith(TEXT("SARO OPS"))
   &&L25Done.IsDone(EBeat::Desk25)&&!Ready(L25Done,Desk)&&RowText(L25Done,Desk,16.).IsEmpty()
   &&L25Miss.IsMissed(EBeat::Desk25)&&L25Miss.Has(L25Miss.Slips,EBeat::Desk25)&&!Ready(L25Miss,Desk)&&PlacesTonight(true,L25Miss,25,false,false).IsEmpty();
  Check(bN25Window&&bN25Live&&bN25Rules&&bN25Save,
   TEXT("night 25 Desk25: afternoon window (15..19..22), !bNeedsRow, row/miss/place rules and Save/Load"));
 }
 // The words: plain, nothing of the far side, no em dash, never 47; the keys are their own.
 {
  TArray<FString> All_={ReportRecord(TEXT("20:41")),DrownToast(true,false),DrownToast(true,true),DrownToast(false,false),DrownRecord(TEXT("02:50"),true,false,true),DrownRecord(TEXT("04:10"),true,true,false),
   DrownRecord(TEXT("02:50"),false,false,true),FencePaleToast(),FencePaleRecord(TEXT("03:15")),N3DalePostToast(),N3PostPaidToast(N3FilmMoney),N3DewToast(),
   N3OpsToast(false),N3OpsToast(true),N3PostRecord(TEXT("19:45"),N3FilmMoney),N3DewRecord(TEXT("20:40")),N3OpsRecord(TEXT("20:15"),true),N3LogbookRecord(TEXT("20:30")),
   AttendantToast(),AttendantRecord(TEXT("21:40")),DeskToast(),DeskRecord()};
  for(const FBeat& B:All()){if(B.Row)All_.Add(B.Row);if(B.Slip)All_.Add(B.Slip);if(B.Pin)All_.Add(B.Pin);}
  bool bClean=true;
  const TCHAR EmDash=TCHAR(0x2014);
  for(const FString& T:All_)bClean&=!T.IsEmpty()&&S47Hap::Clean(T)&&!T.Contains(FString(1,&EmDash))&&!T.Contains(TEXT("47"));
  TSet<FString> Keys;for(int32 I=0;I<BeatCount;++I){const FString K=Key(EBeat(I));bClean&=!K.IsEmpty()&&!K.Contains(TEXT("47"));Keys.Add(K);}
  Check(bClean&&Keys.Num()==BeatCount,TEXT("its words are clean: nothing of the far side, no em dash, no 47; a record key each"));
 }
 return OK;
}
