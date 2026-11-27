#include "S47FreeformRecords.h"
#include "S47TextCritic.h"

// OPS-RECORDS-20261115: see the header.
namespace S47Records
{
 namespace
 {
  bool Digit(const FString& S,int32 I){return S.IsValidIndex(I)&&FChar::IsDigit(S[I]);}
  // The clock at I ("9:47" or "09:47"), its length in Len; false when there is none there.
  bool ClockAt(const FString& S,int32 I,int32& Hour,int32& Minute,int32& Len)
  {
   if(!Digit(S,I)||Digit(S,I-1))return false;
   const int32 HourLen=Digit(S,I+1)?2:1;
   if(!S.IsValidIndex(I+HourLen)||S[I+HourLen]!=TEXT(':')||!Digit(S,I+HourLen+1)||!Digit(S,I+HourLen+2)||Digit(S,I+HourLen+3))return false;
   Hour=FCString::Atoi(*S.Mid(I,HourLen));Minute=FCString::Atoi(*S.Mid(I+HourLen+1,2));Len=HourLen+3;
   return Hour<24&&Minute<60;
  }
  bool StartsWithAny(const FString& Key,std::initializer_list<const TCHAR*> Heads)
  {
   for(const TCHAR* H:Heads)if(Key.StartsWith(H))return true;
   return false;
  }
  bool HasAny(const FString& Lower,std::initializer_list<const TCHAR*> Words)
  {
   for(const TCHAR* W:Words)if(Lower.Contains(W))return true;
   return false;
  }
  FString WithoutArticle(const FString& Title)
  {
   FString T=Title.TrimStartAndEnd();
   if(T.StartsWith(TEXT("the "),ESearchCase::IgnoreCase))T.RightChopInline(4);
   return T;
  }
 }
 FString TimeOf(const FString& Text)
 {
  for(int32 I=0;I<Text.Len();++I){int32 H=0,Mi=0,L=0;if(ClockAt(Text,I,H,Mi,L))return FString::Printf(TEXT("%02d:%02d"),H,Mi);}
  return FString();
 }
 FString TitleOf(const FString& Text)
 {
  TArray<FString> Lines;Text.ParseIntoArrayLines(Lines,true);
  if(Lines.IsEmpty())return FString();
  FString Line=Lines[0].TrimStartAndEnd();
  // "FIELD OBSERVATION / HIGHWAY" over the record: a heading, the record is under it
  if(Lines.Num()>1&&!Line.IsEmpty()&&Line==Line.ToUpper()&&Line.Contains(TEXT(" ")))Line=Lines[1].TrimStartAndEnd();
  // the sentences of the line; the first that says something once its clock is gone is the title
  TArray<FString> Sentences;
  {
   FString Now;
   for(int32 I=0;I<Line.Len();++I)
   {
    const TCHAR C=Line[I];
    const bool Stop=(C==TEXT('.')||C==TEXT('?')||C==TEXT('!'))&&(I+1==Line.Len()||Line[I+1]==TEXT(' '))&&!(C==TEXT('.')&&Now.EndsWith(TEXT("Dr")));
    if(Stop){Sentences.Add(Now.TrimStartAndEnd());Now.Reset();continue;}
    Now.AppendChar(C);
   }
   if(!Now.TrimStartAndEnd().IsEmpty())Sentences.Add(Now.TrimStartAndEnd());
  }
  for(FString S:Sentences)
  {
   int32 H=0,Mi=0,L=0;
   if(S.StartsWith(TEXT("At "))&&ClockAt(S,3,H,Mi,L))S.RightChopInline(3+L);
   else if(ClockAt(S,0,H,Mi,L))S.RightChopInline(L);
   S.TrimStartInline();
   while(S.StartsWith(TEXT(","))||S.StartsWith(TEXT(";"))){S.RightChopInline(1);S.TrimStartInline();}
   if(S.IsEmpty())continue;
   S[0]=FChar::ToUpper(S[0]);
   return S;
  }
  return Line;
 }
 FString ShortPlace(const FString& Title)
 {
  FString T=WithoutArticle(Title);
  static const TCHAR* const Joins[]={TEXT(" on "),TEXT(" off "),TEXT(" of "),TEXT(" past "),TEXT(" under "),TEXT(" at "),TEXT(" across "),TEXT(" south "),TEXT(" north "),
   TEXT(" east "),TEXT(" west "),TEXT(" below "),TEXT(" by "),TEXT(" beside "),TEXT(" in "),TEXT(" from "),TEXT(" above "),TEXT(" near "),TEXT(" behind "),TEXT(" over "),TEXT(" out ")};
  int32 Cut=T.Len();
  for(const TCHAR* J:Joins){const int32 At=T.Find(J,ESearchCase::IgnoreCase);if(At>0)Cut=FMath::Min(Cut,At);}
  return T.Left(Cut).TrimStartAndEnd().ToUpper();
 }
 bool PlaceOf(const FString& Key,const FString& Text,const TArray<FPlaceName>& Places,FString& OutId,FString& OutTitle,FString& OutShort)
 {
  OutId.Reset();OutTitle.Reset();OutShort.Reset();
  const FString Lower=Text.ToLower();
  // the place's own title in the words
  int32 Best=INDEX_NONE,BestLen=0;
  for(int32 I=0;I<Places.Num();++I)
  {
   const FString T=WithoutArticle(Places[I].Title).ToLower();
   if(T.Len()>=4&&T.Len()>BestLen&&Lower.Contains(T)){Best=I;BestLen=T.Len();}
  }
  // else its short name ("the windmill", "the line shack"), when only one place goes by it
  if(Best==INDEX_NONE)
  {
   TMap<FString,int32> Count;for(const FPlaceName& P:Places)++Count.FindOrAdd(ShortPlace(P.Title));
   for(int32 I=0;I<Places.Num();++I)
   {
    const FString S=ShortPlace(Places[I].Title);
    if(S.Len()>=5&&S.Len()>BestLen&&Lower.Contains(S.ToLower())){Best=I;BestLen=S.Len();}
   }
   if(Best!=INDEX_NONE&&Count.FindRef(ShortPlace(Places[Best].Title))>1){OutShort=ShortPlace(Places[Best].Title);return true;}
  }
  if(Best!=INDEX_NONE){OutId=Places[Best].Id;OutTitle=Places[Best].Title;OutShort=ShortPlace(OutTitle);return true;}
  // words of the land and the station that are no event place
  static const TPair<const TCHAR*,const TCHAR*> Words[]={
   {TEXT("alderete"),TEXT("ALDERETE")},{TEXT("records room"),TEXT("SARO")},{TEXT("control room"),TEXT("SARO")},{TEXT("on the roof"),TEXT("SARO ROOF")},
   {TEXT("motel"),TEXT("MOTEL")},{TEXT("caliche"),TEXT("CALICHE")},{TEXT("highway"),TEXT("HIGHWAY")},{TEXT("the wash"),TEXT("THE WASH")},
   {TEXT("open land"),TEXT("OPEN LAND")},{TEXT("pasture"),TEXT("PASTURE")},{TEXT("the station"),TEXT("SARO")},{TEXT("saro"),TEXT("SARO")},
   {TEXT("every antenna"),TEXT("ARRAY")},{TEXT("the array"),TEXT("ARRAY")},{TEXT("the gate"),TEXT("SARO GATE")}};
  for(const auto& W:Words)if(Lower.Contains(W.Key)){OutShort=W.Value;return true;}
  if(StartsWithAny(Key,{TEXT("service"),TEXT("workshop"),TEXT("donor"),TEXT("feeder-repair"),TEXT("sample-read"),TEXT("sample-ward")})){OutShort=TEXT("BENCH");return true;}
  if(StartsWithAny(Key,{TEXT("round-d"),TEXT("feeder_fault"),TEXT("field-registration.")})){OutShort=TEXT("SARO");return true;}
  return false;
 }
 FString EvidenceOf(const FString& Key,const FString& Text,FString& OutUse)
 {
  const FString Lower=Text.ToLower();
  struct FKind{const TCHAR* Kind;const TCHAR* Use;};
  static const FKind Bench={TEXT("STATION WORK"),TEXT("What was done to the equipment, and when: set it beside a fault or a reading that came after.")};
  static const FKind Instrument={TEXT("INSTRUMENT RECORD"),TEXT("Timed by the station's own equipment: set it beside an original, a control or a sighting of the same minute.")};
  static const FKind Sighting={TEXT("SIGHTING"),TEXT("Seen, not measured: worth most beside an instrument record or a second account of the same night.")};
  static const FKind Trace={TEXT("TRACE"),TEXT("Left on the ground or on a thing: a photograph, a cast or a sample keeps it; the place and the night go with it.")};
  static const FKind Sample={TEXT("SAMPLE"),S47TextCritic::T(TEXT("Material removed: the bench reads it, and the place and the night it came from go with it."),TEXT("Material taken away: the bench reads it, and the place and the night it came from go with it."))};
  static const FKind Statement={TEXT("STATEMENT"),TEXT("Somebody else's word: set it against what the station logged that night.")};
  static const FKind Gap={TEXT("MISSING TIME"),TEXT("A stretch of the night not accounted for: the clock and the log either side of it say how long.")};
  static const FKind Own={TEXT("OWN EXPERIENCE"),TEXT("What was done out there, and what came of it.")};
  static const FKind Receipt={TEXT("PHOTO RECEIPT"),TEXT("Says a photograph was registered: the print itself is what can be compared.")};
  static const FKind Place={TEXT("PLACE NOTE"),TEXT("Where something is, for the map and the next trip out.")};
  static const FKind Note={TEXT("FIELD NOTE"),TEXT("A note from the night: its place and its time are what it can be checked against.")};
  const FKind* K=&Note;
  if(StartsWithAny(Key,{TEXT("service"),TEXT("workshop"),TEXT("donor"),TEXT("feeder-repair"),TEXT("round-d"),TEXT("gear-handed")}))K=&Bench;
  else if(StartsWithAny(Key,{TEXT("sample")}))K=&Sample;
  else if(StartsWithAny(Key,{TEXT("taken-"),TEXT("fogged-")}))K=&Gap;
  else if(StartsWithAny(Key,{TEXT("rule-"),TEXT("attention_rule")}))K=&Own;
  else if(StartsWithAny(Key,{TEXT("field-registration.")}))K=&Receipt;
  else if(StartsWithAny(Key,{TEXT("place_")}))K=&Place;
  else if(StartsWithAny(Key,{TEXT("deputy-round"),TEXT("witness"),TEXT("answer_")}))K=&Statement;
  else if(StartsWithAny(Key,{TEXT("landing_logged"),TEXT("array_burst"),TEXT("extra_pulse"),TEXT("wrong_source"),TEXT("time_disagreement"),TEXT("duplicate_print"),TEXT("carrier_"),
   TEXT("feeder_fault"),TEXT("nightlog_check"),TEXT("pulse-")}))K=&Instrument;
  else if(StartsWithAny(Key,{TEXT("carcass"),TEXT("cattle_ring"),TEXT("door-marks"),TEXT("door-visit"),TEXT("road_tracks"),TEXT("landing_trace"),TEXT("flood-room"),TEXT("tripcam"),
   TEXT("roof_steps"),TEXT("cast")}))K=&Trace;
  else if(StartsWithAny(Key,{TEXT("landing_seen"),TEXT("wardreport_light"),TEXT("highway-light"),TEXT("balloon_lights"),TEXT("house_lit"),TEXT("observer"),TEXT("peek-")}))K=&Sighting;
  else if(HasAny(Lower,{TEXT("the array"),TEXT("antenna"),TEXT("printer"),TEXT("the log"),TEXT("logged"),TEXT("walkie"),TEXT("meter"),TEXT("needle")}))K=&Instrument;
  else if(HasAny(Lower,{TEXT("tracks"),TEXT("marks"),TEXT("dead cow"),TEXT("blood"),TEXT("flattened"),TEXT("prints"),TEXT("a ring of")}))K=&Trace;
  else if(HasAny(Lower,{TEXT("light"),TEXT("saw "),TEXT("seen")}))K=&Sighting;
  OutUse=K->Use;
  return K->Kind;
 }
 int32 NightMinutes(const FString& Time)
 {
  int32 H=0,Mi=0,L=0;
  if(!ClockAt(Time,0,H,Mi,L))return -1;
  return ((H<8?H+24:H)-8)*60+Mi;
 }
 bool SelfTest(TArray<FString>& Lines)
 {
  bool bOk=true;
  const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("OPS-RECORDS: ")+Name);};
  const FString Walkie=TEXT("At 09:47 the walkie went to hiss, out on the open land. Nothing to say which way.");
  Check(TimeOf(Walkie)==TEXT("09:47")&&TimeOf(TEXT("A dead cow, no time."))==FString()&&TimeOf(TEXT("at 1:05 and 123:45"))==TEXT("01:05"),TEXT("TIME is the record's first clock"));
  Check(TitleOf(Walkie)==TEXT("The walkie went to hiss, out on the open land")&&TitleOf(TEXT("FIELD OBSERVATION / HIGHWAY\nA light over the road. It went."))==TEXT("A light over the road")
   &&TitleOf(TEXT("At 02:14. Something tall, out past where I stood."))==TEXT("Something tall, out past where I stood"),TEXT("the title is the first sentence, its clock left to TIME"));
  Check(ShortPlace(TEXT("the windmill on the Baca lease"))==TEXT("WINDMILL")&&ShortPlace(TEXT("STATION 01"))==TEXT("STATION 01")&&ShortPlace(TEXT("the dry wash under the west mesa"))==TEXT("DRY WASH"),TEXT("a place's short name"));
  const TArray<FPlaceName> Places={{TEXT("windmill"),TEXT("the windmill on the Baca lease")},{TEXT("shack"),TEXT("the line shack")},{TEXT("land:wash_west"),TEXT("the dry wash under the west mesa")},{TEXT("land:wash_east"),TEXT("the dry wash out past the line shack")}};
  FString Id,Title,Short;
  const bool bFull=PlaceOf(TEXT("x"),TEXT("Lights over the windmill on the Baca lease."),Places,Id,Title,Short)&&Id==TEXT("windmill")&&Short==TEXT("WINDMILL");
  const bool bShort=PlaceOf(TEXT("x"),TEXT("Out toward the line shack the walkie ticked."),Places,Id,Title,Short)&&Id==TEXT("shack");
  const bool bTwo=PlaceOf(TEXT("x"),TEXT("Down in a dry wash."),Places,Id,Title,Short)&&Id.IsEmpty()&&Short==TEXT("DRY WASH");
  const bool bWord=PlaceOf(TEXT("x"),Walkie,Places,Id,Title,Short)&&Id.IsEmpty()&&Short==TEXT("OPEN LAND")&&!PlaceOf(TEXT("x"),TEXT("Nothing."),Places,Id,Title,Short);
  Check(bFull&&bShort&&bTwo&&bWord,TEXT("PLACE: the title in the words, a short name only one place has, a word of the land, or nothing"));
  FString Use;
  Check(EvidenceOf(TEXT("landing_seen_d3"),TEXT("At 22:10 lights."),Use)==TEXT("SIGHTING")&&!Use.IsEmpty()&&EvidenceOf(TEXT("sample.jar2"),TEXT("x"),Use)==TEXT("SAMPLE")
   &&EvidenceOf(TEXT("cow-thing"),TEXT("A dead cow out by the fence."),Use)==TEXT("TRACE"),TEXT("the kind of record, from its key or its words"));
  Check(NightMinutes(TEXT("08:00"))==0&&NightMinutes(TEXT("07:59"))>NightMinutes(TEXT("23:30"))&&NightMinutes(FString())==-1,TEXT("a night runs from 08:00 to 07:59"));
  return bOk;
 }
}
