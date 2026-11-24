// LOOP-3-20261109 (HELHETLIG_LOKKE step 3, Tom 9 November: "Tidsstempel og samme minutt bærer bevisene"). What the player brings back
// from out on the land comes home as a question that only the station can answer: was there something on the array in the same
// minute? The array keeps its own log of what it caught off schedule (ArrayMarks); a time from the field is set against it when the
// player is back at SARO (the session's Step, once a second: no new button, no pinboard), and the answer prints on the telex as "SAME MINUTE ON
// ARRAY: YES/NO". It is a field record of OUT ON THE LAND (FS47FreeformCases::LandLine): YES strikes Animals and weather there, by
// the visitors' own way of striking the wind (RuleOutWind), NO strikes nothing. No new trust, no threads: the time carries it.
// A photograph from one of the night's happenings out there is also a field record OPS pays for once, under the week's cap.
#include "S47Freeform.h"
#include "S47Album.h"
#include "S47FieldLogger.h"
#include "S47FreeformCases.h"
#include "S47FreeformWorld.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightLog.h"
#include "S47Places.h"
#include "S47CloseEncounter.h"
#include "S47PhotoLoop.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47FreeformMinute, Log, All);

namespace S47FreeformMinuteLocal
{
 // The array's own records, by the start of their keys: what it caught off schedule, each with its "At 02:14" (S47Happenings,
 // S47BigNight, S47Answer). A landing seen from out there was on the array too: it logs whatever comes down, whoever is at SARO.
 const TCHAR* const ArrayKinds[]={TEXT("array_burst_d"),TEXT("landing_logged_d"),TEXT("landing_seen_d"),TEXT("answer_d"),TEXT("reply_d")}; // (CLOSE-ENCOUNTERS-20261118: the answer on the calibration line came in on the array)
 FString KindOf(const FString& Id)
 {
  for(const TCHAR* K:ArrayKinds)if(Id.StartsWith(K)){FString Kind=K;Kind.RemoveFromEnd(TEXT("_d"));return Kind;}
  return FString();
 }
 // What is the array's own at SARO and what is out there: a photograph is from a night out there only by the latter (a landing seen
 // is both: on the array, and out there where the player stood).
 bool OutThere(const FString& Id){return FS47Happenings::IsNightFinding(Id)&&!Id.StartsWith(TEXT("array_burst_d"))&&!Id.StartsWith(TEXT("landing_logged_d"))&&!Id.StartsWith(TEXT("answer_d"));}
 bool NightHour(double Clock)
 {
  if(!FMath::IsFinite(Clock)||Clock<0)return false;
  const double H=FMath::Fmod(Clock,86400.)/3600.;
  return H>=19||H<6;
 }
 FString Safe(const FString& Id)
 {
  FString Out;
  for(const TCHAR C:Id)if(FChar::IsAlnum(C)||C==TEXT('-')||C==TEXT('_'))Out.AppendChar(C);
  return Out.Left(60);
 }
 // Day D runs from 08:00 to 08:00 the next morning (FS47FreeformSession::DayNumber): a time of day kept on day D, as a game clock.
 double OnDay(int32 Day,int32 Seconds){return (FMath::Max(1,Day)-(Seconds<8*3600?0:1))*86400.+Seconds;}
 bool TripFrame(const FS47AlbumShot& S){return S.Text.StartsWith(TEXT("Trip camera"));}
}

void FS47FreeformSession::NoteArrayMinute(double From,double To,const FString& Kind)
{
 if(!FMath::IsFinite(From)||!FMath::IsFinite(To)||From<0||To<From||To-From>6*3600.)return;
 // The same catch told twice (a landing's own end, then its record) is one line in the log: the log is of minutes, not of what.
 for(FArrayMark& X:ArrayMarks)if(From<=X.To+120&&To>=X.From-120){X.From=FMath::Min(X.From,From);X.To=FMath::Max(X.To,To);return;}
 FArrayMark A;A.From=From;A.To=To;A.Kind=Kind.Left(32);
 ArrayMarks.Add(A);
 ArrayMarks.Sort([](const FArrayMark& L,const FArrayMark& R){return L.From<R.From;});
 while(ArrayMarks.Num()>MostArrayMarks)ArrayMarks.RemoveAt(0);
 UE_LOG(LogS47FreeformMinute,Display,TEXT("S47: array log: %s from %.0f to %.0f"),*A.Kind,From,To);
 // (no autosave of its own: the record that comes with it, or the event's end, asks for one; a load reading it again asks for none)
}
bool FS47FreeformSession::SameMinute(const TArray<FArrayMark>& Marks,double Clock)
{
 if(!FMath::IsFinite(Clock))return false;
 for(const FArrayMark& X:Marks)if(Clock>=X.From-SameSlack&&Clock<=X.To+SameSlack)return true;
 return false;
}
bool FS47FreeformSession::ClockIn(const FString& Text,int32& OutSeconds)
{
 const auto Digits=[&Text](int32 At){return At+5<=Text.Len()&&FChar::IsDigit(Text[At])&&FChar::IsDigit(Text[At+1])&&Text[At+2]==TEXT(':')&&FChar::IsDigit(Text[At+3])&&FChar::IsDigit(Text[At+4]);};
 for(int32 I=0;I+3<Text.Len();++I)
 {
  const bool bAt=(Text[I]==TEXT('A')||Text[I]==TEXT('a'))&&Text[I+1]==TEXT('t')&&Text[I+2]==TEXT(' ')&&(I==0||!FChar::IsAlpha(Text[I-1]));
  if(!bAt||!Digits(I+3))continue;
  const int32 H=(Text[I+3]-'0')*10+(Text[I+4]-'0'),Mi=(Text[I+6]-'0')*10+(Text[I+7]-'0');
  if(H>23||Mi>59)continue;
  OutSeconds=H*3600+Mi*60;return true;
 }
 return false;
}
void FS47FreeformSession::NoteArrayRecord(const FString& Id,const FString& Text,bool bKeptNow)
{
 using namespace S47FreeformMinuteLocal;
 // When each night record out there was kept: a photograph is from that night if it was taken near it (NightPhotoFrom).
 if(bKeptNow&&OutThere(Id))
 {
  NightClocks.Add(Id,WorldClock);
  while(NightClocks.Num()>MostNightClocks)
  {
   FString Oldest;double At=1e18;
   for(const auto& KV:NightClocks)if(KV.Value<At){At=KV.Value;Oldest=KV.Key;}
   NightClocks.Remove(Oldest);
  }
 }
 const FString Kind=KindOf(Id);int32 Sec=0;
 if(Kind.IsEmpty()||!ClockIn(Text,Sec))return;
 double At=OnDay(FindingDays.Contains(Id)?FindingDays.FindRef(Id):DayNumber,Sec);
 // Kept the morning after (the big night slept through, an answer delivered later): the time was the night before.
 if(bKeptNow)while(At>WorldClock+120&&At>=86400.)At-=86400.;
 NoteArrayMinute(At,At+59,Kind);
}
FString FS47FreeformSession::NightPhotoFrom(double ShotClock) const
{
 if(!S47FreeformMinuteLocal::NightHour(ShotClock))return FString();
 FString Best;double Near=NightPhotoNear+1;
 for(const auto& KV:NightClocks){const double D=FMath::Abs(KV.Value-ShotClock);if(D<=NightPhotoNear&&D<Near){Near=D;Best=KV.Key;}}
 return Best;
}
namespace S47FreeformMinuteLocal
{
 // TOM-PHOTOCLAIM-20261117: what each kind of night record leaves to photograph: the drawn props of its happening (FS47Happenings'
 // kinds, "x*" any kind beginning "x"), or "place:<id>" a place of the land in the frame (FS47Places::FramePlace), comma-separated.
 // Empty: not by photograph (nothing is drawn: a sound, a reading, the clock, the array's own log). Every NightKeys kind has a row
 // (the self-test), so a new kind fails the test rather than being refused at OPS without a word.
 const TPair<const TCHAR*,const TCHAR*> NightSubjects[]={
  {TEXT("animals_flee"),TEXT("rabbits")},{TEXT("dust_devil"),TEXT("devil")},
  {TEXT("horizon_figure"),TEXT("shade,glimpse_*")},{TEXT("figure_near"),TEXT("shade,glimpse_*,lander")},{TEXT("beam_figure"),TEXT("shade,glimpse_*")},{TEXT("road_glimpse"),TEXT("glimpse_*")},
  {TEXT("landing_seen"),TEXT("lander,ring,embers")},{TEXT("car_light"),TEXT("lander")},{TEXT("cb_echo"),TEXT("lander")},{TEXT("dish_lights"),TEXT("lander")},
  {TEXT("car_dies"),TEXT("passer")},{TEXT("hitcher"),TEXT("hitcher")},{TEXT("phone_empty"),TEXT("phone")},{TEXT("room6_tv"),TEXT("tvlight")},
  {TEXT("eyes_window"),TEXT("eyes,window")},{TEXT("cemetery_lamp"),TEXT("lantern")},{TEXT("shack_lamp"),TEXT("shacklamp")},{TEXT("road_flare"),TEXT("flare")},
  {TEXT("carcass"),TEXT("carcass,deadcow*")},{TEXT("cattle_ring"),TEXT("cattle")},{TEXT("rv"),TEXT("rv")},{TEXT("missing"),TEXT("pickup")},
  {TEXT("house_lit"),TEXT("litwin")},{TEXT("cinema_film"),TEXT("cinemalight")},
  {TEXT("drive_out"),TEXT("driveout_*")}, // PHOTO-LOOP-20261122 (S47DriveOut.cpp): the rig by the gate, its reverse lamps or the gate itself
  {TEXT("cairn_stones"),TEXT("cairnring,place:cairn")},{TEXT("trough_birds"),TEXT("deadbirds,place:trough")},
  {TEXT("windmill_knock"),TEXT("place:windmill")},{TEXT("mine_knock"),TEXT("place:mine")},
  {TEXT("road_tracks"),TEXT("roadtracks*")},{TEXT("truck_tracks"),TEXT("tracks,roadtracks*")},
  {TEXT("lights_trace_bignight"),TEXT("bigglow*")},{TEXT("big_felt"),TEXT("bigglow*,bigmark*")},
  // not by photograph
  {TEXT("clock_ahead"),TEXT("")},{TEXT("cb_empty"),TEXT("")},{TEXT("cb_wrong"),TEXT("")},{TEXT("landing_logged"),TEXT("")},{TEXT("blackout"),TEXT("")},
  {TEXT("array_burst"),TEXT("")},{TEXT("hood_warm"),TEXT("")},{TEXT("dogs_hush"),TEXT("")},{TEXT("geiger_landing"),TEXT("")},{TEXT("geiger_trace"),TEXT("")},
  {TEXT("geiger_sample"),TEXT("")},{TEXT("school_swing"),TEXT("")},{TEXT("bay_door"),TEXT("")},{TEXT("answer"),TEXT("")},
  {TEXT("reply"),TEXT("")},{TEXT("lights_back"),TEXT("")},{TEXT("walkie_back"),TEXT("")},
  {TEXT("humor_car"),TEXT("")},{TEXT("humor_singer"),TEXT("")},{TEXT("humor_crossing"),TEXT("")},{TEXT("humor_pump"),TEXT("")},{TEXT("am_caller"),TEXT("")},
  {TEXT("arcade_wakes"),TEXT("")}}; // ARCADE-WAKES-20261122: the diner's cabinet is no drawn prop (S47DinerArcade), so its note is not paid by photograph. CLOSE-ENCOUNTERS-20261118 (CE-5): the answer is itself the paid record (FS47FreeformSession::AnswerLights), never paid again by photograph
 const TCHAR* NightSubjectsOf(const FString& Kind)
 {
  for(const auto& R:NightSubjects)if(Kind==R.Key)return R.Value;
  return nullptr;
 }
 bool ReadForNight(const TArray<TPair<FString,FVector2D>>& Targets)
 {
  return Targets.ContainsByPredicate([](const TPair<FString,FVector2D>& T){return T.Key==FS47FreeformSession::NightReadTarget;});
 }
}
bool FS47FreeformSession::NightSubjectShown(const FString& RecordId,const TArray<TPair<FString,FVector2D>>& Targets)
{
 const TCHAR* Subjects=S47FreeformMinuteLocal::NightSubjectsOf(FS47Happenings::NightFindingKind(RecordId));
 if(!Subjects||!*Subjects)return false;
 TArray<FString> Whats;FString(Subjects).ParseIntoArray(Whats,TEXT(","));
 for(const TPair<FString,FVector2D>& T:Targets)
 {
  FString Seen;const TCHAR* Head=nullptr;
  if(T.Key.StartsWith(NightTarget)){Seen=T.Key.Mid(FCString::Strlen(NightTarget));Head=TEXT("");}
  else if(T.Key.StartsWith(FS47Places::FramePlaceTarget)){Seen=T.Key.Mid(FCString::Strlen(FS47Places::FramePlaceTarget));Head=TEXT("place:");}
  else continue;
  for(const FString& W:Whats)
  {
   if(*Head&&!W.StartsWith(Head))continue; // (FString::StartsWith is false for an empty prefix: a NightTarget subject has none)
   const FString What=W.Mid(FCString::Strlen(Head));
   if(*Head==0&&What.StartsWith(TEXT("place:")))continue;
   if(What.EndsWith(TEXT("*"))?Seen.StartsWith(What.LeftChop(1)):Seen==What)return true;
  }
 }
 return false;
}
FString FS47FreeformSession::NightPhotoShows(double ShotClock,const TArray<TPair<FString,FVector2D>>& Targets) const
{
 // A frame from before this rule (no NightReadTarget: an older save's) keeps the clock rule, so what is on the roll still pays once.
 if(!S47FreeformMinuteLocal::ReadForNight(Targets))return NightPhotoFrom(ShotClock);
 if(!S47FreeformMinuteLocal::NightHour(ShotClock))return FString();
 FString Best;double Near=NightPhotoNear+1;
 for(const auto& KV:NightClocks){const double D=FMath::Abs(KV.Value-ShotClock);if(D<=NightPhotoNear&&D<Near&&NightSubjectShown(KV.Key,Targets)){Near=D;Best=KV.Key;}}
 return Best;
}
bool FS47FreeformSession::AskedSameMinute(const FString& RecordId) const
{
 if(Asked.Contains(RecordId))return true;
 const FString Id=S47FreeformMinuteLocal::Safe(RecordId);
 return !Id.IsEmpty()&&(HasFinding(TEXT("minute_yes_")+Id)||HasFinding(TEXT("minute_no_")+Id));
}
// Over MostAsked: the oldest that has its record goes first (still asked by the record); a primed one only when none has.
static void S47TrimAsked(TArray<FString>& Asked,int32 Most,const TFunctionRef<bool(const FString&)> HasRecord)
{
 while(Asked.Num()>Most)
 {
  int32 Drop=0;
  for(int32 I=0;I<Asked.Num();++I)if(HasRecord(Asked[I])){Drop=I;break;}
  Asked.RemoveAt(Drop);
 }
}
bool FS47FreeformSession::AskSameMinute(const FString& RecordId,double Clock,const FString& What)
{
 using namespace S47FreeformMinuteLocal;
 if(RecordId.IsEmpty()||AskedSameMinute(RecordId)||!FMath::IsFinite(Clock)||Clock<0)return false;
 Asked.Add(RecordId);
 const bool bYes=SameMinute(ArrayMarks,Clock);
 const FString Id=Safe(RecordId),At=FS47Places::SlipClock(Clock);
 const FString Key=(bYes?TEXT("minute_yes_"):TEXT("minute_no_"))+Id;
 // The record first: it opens OUT ON THE LAND or is a lead in it (FS47FreeformCases::LineForFinding, OpenCaseFor).
 RecordEvidence(Key,bYes?FString::Printf(TEXT("At %s, by %s, OPS set that minute against the array's own log: same minute on array, yes. The array logged something off schedule in that minute."),*At,*What)
  :FString::Printf(TEXT("At %s, by %s, OPS set that minute against the array's own log: same minute on array, no. Nothing on the log within a minute of it."),*At,*What));
 const auto* Land=Cases.Get(FS47FreeformCases::LandLine);
 const bool bFiled=Land&&Land->bConcluded;
 const bool bWasStruck=Land&&Land->bOpen&&Cases.Excluded(FS47FreeformCases::LandLine,0);
 if(bYes&&!bFiled)Cases.RuleOutWind(FS47FreeformCases::LandLine);
 const bool bStruck=bYes&&!bFiled&&!bWasStruck&&Cases.Excluded(FS47FreeformCases::LandLine,0);
 FString Case;
 if(bFiled)Case=TEXT("OUT ON THE LAND / FILED ALREADY: KEPT AS A RECORD WITH ITS TIME.");
 else if(bStruck)Case=TEXT("OUT ON THE LAND / ANIMALS AND WEATHER DO NOT MOVE THE ARRAY: STRUCK.");
 else if(bYes&&bWasStruck)Case=TEXT("OUT ON THE LAND / KEPT AS A RECORD WITH ITS TIME. ANIMALS AND WEATHER STAND STRUCK.");
 else if(bYes)Case=TEXT("OUT ON THE LAND / KEPT AS A RECORD WITH ITS TIME. THE CONTROLS ALREADY DISAGREE: NOTHING STRUCK.");
 else Case=TEXT("OUT ON THE LAND / KEPT AS A RECORD WITH ITS TIME. NOTHING STRUCK.");
 const FString Page=FString::Printf(TEXT("SARO OPS V4.2  ARRAY LOG QUERY  %s\nRECORD / %s, %s\nASKED / THE ARRAY'S OWN LOG, THE SAME MINUTE\n\nSAME MINUTE ON ARRAY: %s\n%s\n%s"),
  *TerminalDate(WorldClock),*What.ToUpper(),*At,bYes?TEXT("YES"):TEXT("NO"),
  bYes?TEXT("THE ARRAY LOGGED SOMETHING OFF SCHEDULE IN THAT MINUTE. THE LOG GIVES THE TIME ONLY; IT CAN'T SAY WHAT IT WAS."):*FString::Printf(TEXT("NOTHING ON THE ARRAY'S LOG FROM %s TO %s."),*FS47Places::SlipClock(Clock-60),*FS47Places::SlipClock(Clock+60)),*Case);
 const bool bTelex=QueueTelex(TEXT("telex-minute-")+Id,TEXT("Array log query: ")+What,bYes?TEXT("SAME MINUTE / YES"):TEXT("SAME MINUTE / NO"),Page);
 UE_LOG(LogS47FreeformMinute,Display,TEXT("S47: same minute on array for %s at %s: %s%s%s"),*RecordId,*At,bYes?TEXT("yes"):TEXT("no"),bStruck?TEXT(", animals and weather struck"):TEXT(""),bTelex?TEXT(""):TEXT(" (telex full: the record only)"));
 S47TrimAsked(Asked,MostAsked,[this](const FString& A){const FString S=Safe(A);return HasFinding(TEXT("minute_yes_")+S)||HasFinding(TEXT("minute_no_")+S);});
 Changed();
 return true;
}
int32 FS47FreeformSession::AskWhatCameBack()
{
 using namespace S47FreeformMinuteLocal;
 if(!M||!M->Night||!M->Night->Album)return 0;
 struct FAsk{FString Id,What;double Clock=0;FAsk(const FString& I,const FString& W,double C):Id(I),What(W),Clock(C){}};
 TArray<FAsk> Due;int32 Look=Asked.Num()*7919+NightClocks.Num()*131;
 for(const FS47AlbumShot& S:M->Night->Album->Shots())
 {
  if(S.bUnavailable||S.Url.IsEmpty()||!S.Enlarged.IsEmpty()||!S.IsDeveloped())continue;
  Look+=1+S.LabStage;
  if(AskedSameMinute(S.Id))continue;
  const bool bTrip=TripFrame(S);
  if(!bTrip&&NightPhotoShows(S.Clock,S.Targets).IsEmpty())continue; // TOM-PHOTOCLAIM-20261117: its subject in the frame (an older frame: its clock)
  Due.Emplace(S.Id,bTrip?TEXT("the trip camera's frame"):TEXT("your photograph"),S.Clock);
 }
 if(Field)for(const FS47FieldLogger::FTape& T:Field->FieldLogger().Tapes)
 {
  if(!T.bRetrieved||T.Levels.IsEmpty()||T.Id.IsEmpty())continue;
  Look+=3;
  if(AskedSameMinute(T.Id)||!NightHour(T.Start))continue;
  // Its loudest minute: what the tape says the land had, and when.
  int32 Peak=0;for(int32 I=1;I<T.Levels.Num();++I)if(T.Levels[I]>T.Levels[Peak])Peak=I;
  Due.Emplace(T.Id,TEXT("the field logger's loudest minute"),T.Start+Peak*60.+30.);
 }
 // FIX10-9 (→ M3): the player's own note from the night just over (OwnNoteFor), once that night has ended at 06:00.
 if(NightLog)
 {
  const TArray<double> OwnAt=NightLog->OwnClocks();
  const int32 NightNow=NightOf(WorldClock);
  Look+=OwnAt.Num()*17+NightNow*5+(FMath::Fmod(WorldClock,86400.)>=6*3600.?1:0);
  for(int32 OwnNight=FMath::Max(1,NightNow-1);OwnNight<=NightNow;++OwnNight)
  {
   if(WorldClock<FS47NightLog::SixOf(OwnNight)||AskedSameMinute(OwnNoteId(OwnNight)))continue;
   const int32 Pick=OwnNoteFor(OwnAt,ArrayMarks,OwnNight);
   if(Pick>=0)Due.Emplace(OwnNoteId(OwnNight),OwnNoteWhat,OwnAt[Pick]);
  }
 }
 if(Look==AskLook&&PrimeBefore<0)return 0;
 AskLook=Look;
 if(PrimeBefore>=0)
 {
  // An older save: what came back before there was a question is not asked now, all at once; what is newer than the load is.
  for(int32 I=Due.Num()-1;I>=0;--I)if(Due[I].Clock<=PrimeBefore){Asked.Add(Due[I].Id);Due.RemoveAt(I);}
  PrimeBefore=-1;S47TrimAsked(Asked,MostAsked,[this](const FString& A){const FString S=Safe(A);return HasFinding(TEXT("minute_yes_")+S)||HasFinding(TEXT("minute_no_")+S);});
 }
 Due.Sort([](const FAsk& L,const FAsk& R){return L.Clock>R.Clock;});
 int32 N=0;
 for(const FAsk& A:Due){if(N>=MostAskedAtOnce)break;N+=AskSameMinute(A.Id,A.Clock,A.What)?1:0;}
 if(N>0)AskLook=-1; // the rest next time
 return N;
}
int32 FS47FreeformSession::OwnNoteFor(const TArray<double>& Clocks,const TArray<FArrayMark>& Marks,int32 Night)
{
 // Only what was noted in that night's dark hours (19:00 to 06:00); the first in the same minute as the array, else the first noted.
 int32 First=-1,Same=-1;
 for(int32 I=0;I<Clocks.Num();++I)
 {
  const double C=Clocks[I];
  if(!S47FreeformMinuteLocal::NightHour(C)||NightOf(C)!=Night)continue;
  if(First<0||C<Clocks[First])First=I;
  if(SameMinute(Marks,C)&&(Same<0||C<Clocks[Same]))Same=I;
 }
 return Same>=0?Same:First;
}
int32 FS47FreeformSession::RegisterNightPhoto(const FString& ShotId,double ShotClock,bool bDeveloped,const FString& Title,const TArray<TPair<FString,FVector2D>>& Targets)
{
 if(ShotId.IsEmpty()||!bDeveloped||NightPhotoRegistered(ShotId))return -1;
 const FString From=NightPhotoShows(ShotClock,Targets);const bool bTrip=Title.StartsWith(TEXT("Trip camera"));
 if(From.IsEmpty()&&!bTrip)return -1;
 // Field allowance, under the week's cap (EarnSide): Dr. Ward counts the photograph in the album whether or not it is registered here.
 // CHAIN-2-20261109: brought in the same night as tonight's lead (the card off, the slip out there), the best rate, still capped.
 const int32 ShotNight=NightOf(ShotClock);
 const bool bSameNight=!bTrip&&Happenings&&Happenings->Lead().IsSet()&&Happenings->Lead().bPointed&&Happenings->Lead().Night==ShotNight&&NightOf(WorldClock)==ShotNight;
 // CLOSE-ENCOUNTERS-20261118: the record's kind on Hynek's scale (S47CloseEncounter.h): a higher kind is worth a little more, still capped
 const S47CloseEncounter::EKind Kind=bTrip?S47CloseEncounter::EKind::None:S47CloseEncounter::OfRecord(From);
 // STANDING-20261124 (s47.econ.EvidenceStanding): half the pay; the frame goes in Dr. Ward's file by its grade, paid or not
 const int32 Offered=EvidencePay(FieldRecordPay+S47CloseEncounter::PayBonus(Kind)+(bSameNight?SameNightPay:0));
 const int32 Paid=EarnSide(Offered,TEXT("field record"));
 const int32 Base=EvidencePay(FieldRecordPay+S47CloseEncounter::PayBonus(Kind));
 LastStandingOffered=LastStandingCounted=0;NoteStanding(PhotoMarks(ShotGrade(ShotId)));
 const FString Standing=StandingNow();
 const FString SameLine=bSameNight&&Paid>Base?FString::Printf(TEXT("\n%s: brought in the night the station's own work pointed out there, $%d more."),SameNightMark,Paid-Base):FString();
 RecordEvidence(TEXT("field-registration.")+ShotId,FString::Printf(TEXT("OPS FIELD RECORD RECEIPT\nPhotograph: %s, %s\nFrom: %s\nField record credit: $%d%s.%s\nPaid once per photograph."),
  *ShotId,*FS47Places::SlipClock(ShotClock),bTrip?TEXT("the trip camera, read in the morning"):TEXT("a night out on the land"),Paid,Paid<Offered?TEXT(" (this week's field allowance is used up)"):TEXT(""),
  *(SameLine+(Kind==S47CloseEncounter::EKind::None?FString():TEXT("\nKind: ")+S47CloseEncounter::RecordLine(Kind))+(Standing.IsEmpty()?FString():TEXT("\n")+Standing))));
 UE_LOG(LogS47FreeformMinute,Display,TEXT("S47: field record %s registered at OPS (%s), $%d"),*ShotId,bTrip?TEXT("trip camera"):*From,Paid);
 return Paid;
}
// PHOTO-LOOP-20261122 (s47.photo.Coherence; review of 22 Nov): the landmark pays once a night record, not once a frame of it (each frame
// of a record within NightPhotoNear is a field record of its own, and EarnOutside is not under the cap)
int32 FS47FreeformSession::PayNightCoherence(double ShotClock,const FString& Title,const TArray<TPair<FString,FVector2D>>& Targets,FString& OutMark)
{
 OutMark.Reset();
 if(!S47PhotoLoop::Coherence())return 0;
 const FString Mark=S47PhotoLoop::LandmarkIn(Targets,Title.StartsWith(TEXT("Trip camera")));
 const FString Rec=Mark.IsEmpty()?FString():NightPhotoShows(ShotClock,Targets);
 if(Rec.IsEmpty())return 0;
 OutMark=Mark;
 if(CoherencePaid.Contains(Rec))return 0;
 // (a record gone from NightClocks is claimed by no frame again, so the list is never longer than they are)
 CoherencePaid.RemoveAll([this](const FString& R){return !NightClocks.Contains(R);});
 CoherencePaid.Add(Rec);
 while(CoherencePaid.Num()>MostNightClocks)CoherencePaid.RemoveAt(0);
 UE_LOG(LogS47FreeformMinute,Display,TEXT("S47: coherence %s on night record %s"),*Mark,*Rec);
 return EarnOutside(S47PhotoLoop::CoherencePay,TEXT("coherence"));
}
void FS47FreeformSession::LoadMinutes(const S47J::FObj& Saved)
{
 ArrayMarks.Reset();NightClocks.Reset();Asked.Reset();CoherencePaid.Reset();AskLook=-1;PrimeBefore=-1;
 const S47J::FObj O=S47J::Obj(Saved,TEXT("minutes"));
 if(!O)
 {
  // An older save: the array's log read again from its own records; nothing that came back before is asked all at once.
  if(Saved.IsValid()&&Saved->Values.Num()>0)PrimeBefore=WorldClock+60;
  for(const auto& KV:Findings)if(!S47FreeformMinuteLocal::KindOf(KV.Key).IsEmpty())NoteArrayRecord(KV.Key,KV.Value,false);
  return;
 }
 const TArray<double> L=S47J::Nums(O,TEXT("log"));const TArray<FString> K=S47J::Strs(O,TEXT("kinds"));
 for(int32 I=0;I+1<L.Num()&&I/2<K.Num();I+=2)
 {
  FArrayMark A;A.From=L[I];A.To=L[I+1];A.Kind=K[I/2].Left(32);
  if(FMath::IsFinite(A.From)&&FMath::IsFinite(A.To)&&A.From>=0&&A.To>=A.From&&A.To-A.From<=6*3600.&&ArrayMarks.Num()<MostArrayMarks)ArrayMarks.Add(A);
 }
 if(const S47J::FObj N=S47J::Obj(O,TEXT("night")))for(const auto& KV:N->Values)
 {
  const FString Key(*KV.Key);double C=0;if(KV.Value.IsValid()&&KV.Value->TryGetNumber(C)&&FMath::IsFinite(C)&&C>=0&&!Key.IsEmpty()&&Key.Len()<=160&&NightClocks.Num()<MostNightClocks)NightClocks.Add(Key,C);
 }
 for(const FString& A:S47J::Strs(O,TEXT("asked")))if(!A.IsEmpty()&&A.Len()<=160&&!Asked.Contains(A)&&Asked.Num()<MostAsked)Asked.Add(A);
 // PHOTO-LOOP-20261122 (PayNightCoherence): optional; only the records still among the night's clocks
 for(const FString& C:S47J::Strs(O,TEXT("coherence")))if(NightClocks.Contains(C)&&!CoherencePaid.Contains(C)&&CoherencePaid.Num()<MostNightClocks)CoherencePaid.Add(C);
}
void FS47FreeformSession::SaveMinutes(const S47J::FObj& Out) const
{
 if(!Out)return;
 // Always written once there is anything: a save that has the field is never read again as an older one.
 auto O=S47J::New();
 TArray<double> L;TArray<FString> K;for(const FArrayMark& A:ArrayMarks){L.Add(FMath::RoundToDouble(A.From));L.Add(FMath::RoundToDouble(A.To));K.Add(A.Kind);}
 if(!L.IsEmpty()){S47J::Set(O,TEXT("log"),L);S47J::Set(O,TEXT("kinds"),K);}
 if(!NightClocks.IsEmpty()){auto N=S47J::New();for(const auto& KV:NightClocks)S47J::Set(N,*KV.Key,FMath::RoundToDouble(KV.Value));S47J::Set(O,TEXT("night"),N);}
 if(!Asked.IsEmpty())S47J::Set(O,TEXT("asked"),Asked);
 if(!CoherencePaid.IsEmpty())S47J::Set(O,TEXT("coherence"),CoherencePaid); // PHOTO-LOOP-20261122
 S47J::Set(Out,TEXT("minutes"),O);
}

bool FS47FreeformSession::MinuteSelfTest(TArray<FString>& Lines)
{
 bool OK=true;auto Check=[&](bool B,const TCHAR* Name){OK&=B;Lines.Add(FString(B?TEXT("PASS "):TEXT("FAIL "))+TEXT("freeform minute: ")+Name);};
 int32 Sec=0;
 Check(ClockIn(TEXT("At 02:14 lights came down."),Sec)&&Sec==2*3600+14*60&&ClockIn(TEXT("An unscheduled printout, TUE APR 29 at 03:08: 31 pulses"),Sec)&&Sec==3*3600+8*60&&!ClockIn(TEXT("Flat 02:14"),Sec)&&!ClockIn(TEXT("nothing"),Sec),
  TEXT("the time in an array record: \"At 02:14\" or \"at 03:08\", nothing else"));
 const double Night4=3*86400.;
 Check(S47FreeformMinuteLocal::OnDay(4,22*3600)==Night4+22*3600.&&S47FreeformMinuteLocal::OnDay(4,2*3600)==4*86400.+2*3600.,TEXT("a time of day kept on day N is that day's evening or the morning after"));
 {
  // A landing out on the land at 22:40 (the array's own record), and a photograph taken there at 22:41: the same minute, YES on the
  // telex, a record of OUT ON THE LAND, and Animals and weather struck. Asked once. A photograph an hour later: NO, nothing struck.
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;
  S.WorldClock=Night4+22*3600.+40*60.;S.DayNumber=4;
  S.RecordEvidence(TEXT("landing_seen_d4"),TEXT("At 22:40 lights came down out on the land, about 110 degrees from SARO, give or take 18, and went out on the ground."));
  const bool bLogged=S.ArrayLog().Num()==1&&S.ArrayLog()[0].Kind==TEXT("landing_seen");
  const double Shot=Night4+22*3600.+41*60.+12;
  const FString From=S.NightPhotoFrom(Shot);
  const bool bAsked=S.AskSameMinute(TEXT("F-0012"),Shot,TEXT("your photograph"))&&!S.AskSameMinute(TEXT("F-0012"),Shot,TEXT("your photograph"));
  const auto* Land=S.CaseFile().Get(FS47FreeformCases::LandLine);
  const bool bTelex=S.TelexQueue().Num()==1&&S.TelexQueue()[0].Page.Contains(TEXT("SAME MINUTE ON ARRAY: YES"))&&S.TelexQueue()[0].Page.Contains(TEXT("STRUCK"))&&!S.TelexQueue()[0].Page.Contains(TEXT("47"));
  Check(bLogged&&From==TEXT("landing_seen_d4")&&bAsked&&S.HasFinding(TEXT("minute_yes_F-0012"))&&Land&&Land->bOpen&&Land->Leads.Contains(TEXT("minute_yes_F-0012"))&&S.CaseFile().Excluded(FS47FreeformCases::LandLine,0)&&bTelex,
   TEXT("a photograph from a night happening is the same minute on the array: YES on the telex, a record of OUT ON THE LAND, Animals and weather struck, asked once"));
  const double Later=Shot+3600;
  const bool bNo=S.AskSameMinute(TEXT("F-0013"),Later,TEXT("your photograph"))&&S.HasFinding(TEXT("minute_no_F-0013"))&&S.TelexQueue().Num()==2&&S.TelexQueue()[1].Page.Contains(TEXT("SAME MINUTE ON ARRAY: NO"))&&S.TelexQueue()[1].Page.Contains(TEXT("NOTHING STRUCK"));
  Check(bNo&&S.NightPhotoFrom(Night4+12*3600.).IsEmpty()&&S.NightPhotoFrom(Shot+2*3600).IsEmpty(),TEXT("an hour later it is NO and strikes nothing; a photograph by day or far from any night record is from no night out there"));
  // A Continue keeps the log, the night's records and what was asked; Animals and weather stay struck (Begin reads it again).
  FS47FreeformSession R(nullptr);R.Begin(S47J::Read(S47J::Write(S.Save())));
  Check(R.ArrayLog().Num()==1&&R.NightPhotoFrom(Shot)==TEXT("landing_seen_d4")&&R.AskedSameMinute(TEXT("F-0012"))&&!R.AskSameMinute(TEXT("F-0012"),Shot,TEXT("x"))&&R.CaseFile().Excluded(FS47FreeformCases::LandLine,0),
   TEXT("the array's log, the night's records and what was asked survive a Continue, and the struck explanation stays struck"));
  // Registration at OPS: once, as field allowance under the week's cap; a photograph from no night out there is refused.
  // TOM-PHOTOCLAIM-20261117: only a frame with the record's subject in it (the lander, kept on the frame at the exposure) is from it.
  const FVector2D Mid(.5,.5);const TPair<FString,FVector2D> Read(NightReadTarget,Mid);
  const TArray<TPair<FString,FVector2D>> Lander={Read,{FString(NightTarget)+TEXT("lander"),Mid}},Rock={Read,{TEXT("freeform:strange.place.n4.saucer_rock"),Mid},{FString(FS47Places::FramePlaceTarget)+TEXT("saucer_rock"),Mid}},Rabbits={Read,{FString(NightTarget)+TEXT("rabbits"),Mid}};
  Check(S.NightPhotoShows(Shot,Lander)==TEXT("landing_seen_d4")&&S.NightPhotoShows(Shot,{Read}).IsEmpty()&&S.NightPhotoShows(Shot,Rock).IsEmpty()&&S.NightPhotoShows(Shot,Rabbits).IsEmpty()
   &&S.NightPhotoShows(Night4+12*3600.,Lander).IsEmpty()&&NightSubjectShown(TEXT("animals_flee_d2"),Rabbits)&&!NightSubjectShown(TEXT("animals_flee_d2"),Rock)&&!NightSubjectShown(TEXT("dogs_hush_d2"),Rabbits)
   &&NightSubjectShown(TEXT("horizon_figure_d3"),{{FString(NightTarget)+TEXT("glimpse_tall"),Mid}})&&NightSubjectShown(TEXT("windmill_knock_d5"),{{FString(FS47Places::FramePlaceTarget)+TEXT("windmill"),Mid}})
   &&!NightSubjectShown(TEXT("windmill_knock_d5"),{{FString(NightTarget)+TEXT("windmill"),Mid}})&&NightSubjectShown(TEXT("room6_tv_d2"),{{FString(NightTarget)+TEXT("tvlight"),Mid}}),
   TEXT("a frame is from a night's record only with its subject in the frame: the lander in it, yes; a rock, nothing or another happening's subject, no; a record that leaves nothing drawn, never"));
  // An older save's frame (no NightReadTarget: taken before the rule) keeps the clock, so a print already on the roll still pays once.
  Check(S.NightPhotoShows(Shot,{})==TEXT("landing_seen_d4")&&S.NightPhotoShows(Shot,{{TEXT("freeform:strange.place.n4.saucer_rock"),Mid}})==TEXT("landing_seen_d4")&&S.NightPhotoShows(Night4+12*3600.,{}).IsEmpty(),
   TEXT("an older frame, read before the subject rule, is from the night by its clock as before"));
  {
   // Every kind of night record has a decision (its subjects, or not by photograph): a new kind fails here, not silently at OPS.
   FString Undecided;
   for(const FString& K:FS47Happenings::NightFindingKinds())if(!S47FreeformMinuteLocal::NightSubjectsOf(K))Undecided+=K+TEXT(" ");
   Check(Undecided.IsEmpty()&&FS47Happenings::NightFindingKinds().Contains(TEXT("animals_flee"))&&S47FreeformMinuteLocal::NightSubjectsOf(TEXT("dogs_hush"))&&!*S47FreeformMinuteLocal::NightSubjectsOf(TEXT("dogs_hush")),
    *(TEXT("every kind of night record says what a photograph of it must show, or that none can")+(Undecided.IsEmpty()?FString():TEXT(" (none for: ")+Undecided.TrimEnd()+TEXT(")"))));
  }
  S.TestLiveRules();S.SideWeek=1;S.SidePaid=FS47FreeformSession::SideCapNow()-5;const int32 Cash0=S.Budget();
  const bool bRockRefused=S.RegisterNightPhoto(TEXT("F-0011"),Shot,true,TEXT("Saucer Rock."),Rock)==-1&&S.Budget()==Cash0&&!S.NightPhotoRegistered(TEXT("F-0011"));
  const int32 Paid=S.RegisterNightPhoto(TEXT("F-0012"),Shot,true,TEXT("Kodak"),Lander);
  Check(bRockRefused&&Paid==5&&S.Budget()==Cash0+5&&S.SidePaid==FS47FreeformSession::SideCapNow()&&S.NightPhotoRegistered(TEXT("F-0012"))&&S.RegisterNightPhoto(TEXT("F-0012"),Shot,true,TEXT("Kodak"),Lander)==-1
   &&S.RegisterNightPhoto(TEXT("F-0020"),Night4+12*3600.,true,TEXT("Kodak"),Lander)==-1&&S.RegisterNightPhoto(TEXT("F-0021"),Shot,false,TEXT("Kodak"),Lander)==-1&&S.RegisterNightPhoto(TEXT("F-0022"),Shot+60,true,TEXT("Kodak"),Lander)==0,
   TEXT("a night photograph registered at OPS pays once, under the week's $60 cap (then nothing); undeveloped, from no night out there or without its subject in the frame it is refused"));
  {
   // PHOTO-LOOP-20261122 (review of 22 Nov): the landmark in a night's field record pays once a record, outside the allowance (used up
   // here): two frames of the landing with the dish array in them pay it once, the second only says so; a frame without a landmark, a
   // trip camera's or one of no record pays none; a Continue keeps it paid. With s47.photo.Coherence 0, none at all.
   TArray<TPair<FString,FVector2D>> Marked=Lander;Marked.Add({S47PhotoLoop::LandmarkKey(TEXT("array")),Mid});
   const int32 CoCash=S.Budget();FString MarkA,MarkB,MarkC,MarkD,MarkE,MarkF;
   const int32 CoFirst=S.PayNightCoherence(Shot+60,TEXT("Kodak"),Marked,MarkA);
   const int32 CoSecond=S.PayNightCoherence(Shot+120,TEXT("Kodak"),Marked,MarkB);
   const int32 CoBare=S.PayNightCoherence(Shot+60,TEXT("Kodak"),Lander,MarkC);
   const int32 CoTrip=S.PayNightCoherence(Shot+60,TEXT("Trip camera, read in the morning"),Marked,MarkD);
   const int32 CoDay=S.PayNightCoherence(Night4+12*3600.,TEXT("Kodak"),Marked,MarkE);
   FS47FreeformSession Co(nullptr);Co.Begin(S47J::Read(S47J::Write(S.Save())));
   const int32 CoAgain=Co.PayNightCoherence(Shot+180,TEXT("Kodak"),Marked,MarkF);
   const bool bOn=S47PhotoLoop::Coherence();
   Check(bOn?CoFirst==S47PhotoLoop::CoherencePay&&MarkA==TEXT("array")&&CoSecond==0&&MarkB==TEXT("array")&&S.Budget()==CoCash+S47PhotoLoop::CoherencePay&&CoAgain==0&&MarkF==TEXT("array")
     &&CoBare==0&&MarkC.IsEmpty()&&CoTrip==0&&MarkD.IsEmpty()&&CoDay==0&&MarkE.IsEmpty()
    :CoFirst==0&&CoSecond==0&&CoAgain==0&&MarkA.IsEmpty()&&S.Budget()==CoCash,
    TEXT("PHOTO-LOOP: a landmark in a night's field record pays once a record outside the allowance; a second frame of it only says so, also after a Continue"));
   Co.Stop();
  }
  S.Stop();R.Stop();
 }
 {
  // FIX10-9 (→ M3): what the player noted by hand from inside on night 4 (21:30, 22:41 and 23:50; one at 07:10 the morning after and
  // one on night 3 are not that night's): the one in the same minute as the array's catch (22:40) is asked, YES, a record of OUT ON
  // THE LAND that strikes Animals and weather; with nothing caught, the night's first, NO, strikes nothing. Once a night.
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;
  S.WorldClock=Night4+22*3600.+40*60.;S.DayNumber=4;
  S.RecordEvidence(TEXT("landing_logged_d4"),TEXT("At 22:40 the array logged something low on the horizon coming down, about 110 degrees from SARO, give or take 40."));
  const TArray<double> Notes={Night4+21*3600.+30*60.,Night4+22*3600.+41*60.,Night4+23*3600.+50*60.,Night4+31*3600.+10*60.,Night4-86400.+22*3600.};
  const int32 Pick=OwnNoteFor(Notes,S.ArrayLog(),4);
  const int32 Quiet=OwnNoteFor(Notes,TArray<FArrayMark>(),4);
  const int32 NoNight=OwnNoteFor(TArray<double>{Night4+12*3600.,Night4+31*3600.+10*60.},S.ArrayLog(),4);
  S.WorldClock=FS47NightLog::SixOf(4)+600;
  const bool bYes=Pick>=0&&S.AskSameMinute(OwnNoteId(4),Notes[Pick],OwnNoteWhat)&&S.HasFinding(TEXT("minute_yes_own-4"))&&S.AskedSameMinute(OwnNoteId(4))&&!S.AskSameMinute(OwnNoteId(4),Notes[0],OwnNoteWhat);
  const auto* Land=S.CaseFile().Get(FS47FreeformCases::LandLine);
  const bool bTelex=S.TelexQueue().Num()==1&&S.TelexQueue()[0].Page.Contains(TEXT("YOUR OWN NOTE IN THE NOTEBOOK"))&&S.TelexQueue()[0].Page.Contains(TEXT("SAME MINUTE ON ARRAY: YES"))&&!S.TelexQueue()[0].Page.Contains(TEXT("47"));
  Check(Pick==1&&Quiet==0&&NoNight==-1&&bYes&&Land&&Land->bOpen&&Land->Leads.Contains(TEXT("minute_yes_own-4"))&&S.CaseFile().Excluded(FS47FreeformCases::LandLine,0)&&bTelex&&FieldRecordKey(TEXT("minute_yes_own-4")),
   TEXT("FIX10-9: a note logged by hand from inside in the array's minute is asked once the night is over: YES on the telex, a record of OUT ON THE LAND, Animals and weather struck; nothing caught, the night's first; never the morning or another night"));
  S.Stop();
 }
 {
  // An older save (no "minutes"): the array's log read again from its own records; what came back before is not asked all at once.
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.WorldClock=Night4+23*3600.;S.DayNumber=4;
  S.RecordEvidence(TEXT("array_burst_d4"),TEXT("At 21:05 the array caught a short burst off the main beam, about 120 degrees from SARO, give or take 18. The printer ran a line by itself."));
  auto Old=S.Save();Old->RemoveField(TEXT("minutes"));
  FS47FreeformSession O(nullptr);O.Begin(S47J::Read(S47J::Write(Old)));
  Check(O.ArrayLog().Num()==1&&SameMinute(O.ArrayLog(),Night4+21*3600.+5*60.+20)&&!SameMinute(O.ArrayLog(),Night4+21*3600.+9*60.)&&O.PrimeBefore>=0,TEXT("an older save's array log is read again from the array's own records"));
  S.Stop();O.Stop();
 }
 {
  // Asked is only a cache: with it emptied (trimmed past MostAsked), a record already asked is never asked again; its YES or NO
  // record is the mark. Past MostAsked the trim drops one with its record first, and keeps a primed one (no record).
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;S.WorldClock=Night4+23*3600.;S.DayNumber=4;
  const bool bOnce=S.AskSameMinute(TEXT("F-0030"),Night4+22*3600.,TEXT("your photograph"));
  S.Asked.Reset();
  const bool bNever=S.AskedSameMinute(TEXT("F-0030"))&&!S.AskSameMinute(TEXT("F-0030"),Night4+22*3600.,TEXT("your photograph"));
  TArray<FString> T={TEXT("primed-0"),TEXT("F-0030"),TEXT("primed-1")};
  S47TrimAsked(T,2,[&S](const FString& A){return S.HasFinding(TEXT("minute_no_")+A)||S.HasFinding(TEXT("minute_yes_")+A);});
  Check(bOnce&&bNever&&T.Num()==2&&T[0]==TEXT("primed-0")&&T[1]==TEXT("primed-1"),
   TEXT("asked once for good: the YES or NO record marks it, so trimming what was asked never asks it again"));
  S.Stop();
 }
 return OK;
}
