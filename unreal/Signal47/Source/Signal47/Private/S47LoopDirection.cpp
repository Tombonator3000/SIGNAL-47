// LOOP-DIRECTION-20261120 (Tom 20 November 2026: carte blanche to iterate on the gameplay loops). The night has a direction: the
// hours before the night watch name one errand from what the game already keeps; what the floor gives a quiet night leaves a record
// and a pencil pin, and says what woke the player; Dale gives a plain read of the night at 19:00 from the director's own numbers.
// Nothing here is a new mechanic: slips, the dossier, the album, the field sources, the floor, the rhythm's curve and Dale's walkie
// do the work. s47.loop.Direction 0 puts every line back as it was. See S47Freeform.h (DirectionOn) for the three pieces.
#include "S47Freeform.h"
#include "S47ArcadeWakes.h"
#include "S47M1Follow.h"
#include "S47MissionAlderete.h"
#include "S47MissionMine.h"
#include "S47Album.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47FieldRadio.h"
#include "S47FieldSources.h"
#include "S47FreeformCases.h"
#include "S47FreeformJobs.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47Happenings.h"
#include "S47HudGauges.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Predecessor.h"
#include "S47Rhythm.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47TextFix.h"
#include "S47Json.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace S47Hap
{
 bool Clean(const FString& Text); // S47Happenings.cpp: the text critic's words
}
namespace
{
 TAutoConsoleVariable<int32> CVarLoopDirection(TEXT("s47.loop.Direction"),1,
  TEXT("LOOP-DIRECTION-20261120: 1 the night's errand, the floor's traces and Dale's night read; 0 the lines as before."));
 TAutoConsoleVariable<int32> CVarErrandAges(TEXT("s47.loop.ErrandAges"),1,
  TEXT("ERRAND-AGES-20261124: 1 a mission's NOW row is the errand for two nights, then the newest; the next evening Dr. Ward's office takes the old one over (one line, its pay given up); 0 the first open row is the errand for as long as it stands."));
 constexpr double SecondsInDay=86400.;
 constexpr double WakeNameWithin=30*60.; // a floor wake is named by what comes within half an hour of the clock
 double ShiftHourOf(double Clock){return FS47FreeformJobs::ShiftClock(FMath::Fmod(FMath::Max(0.,Clock),SecondsInDay))/3600.;}
 FString HhMm(double Clock){const int32 S=int32(FMath::Fmod(FMath::Max(0.,Clock),SecondsInDay));return FString::Printf(TEXT("%02d:%02d"),S/3600,(S/60)%60);}
 FString Cap(const FString& S){return S.IsEmpty()?S:S.Left(1).ToUpper()+S.Mid(1);}
 void SaroRoad(double& X,double& Z){X=0;Z=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,X,Z);}
 // "1.1 miles south-southwest of SARO" from a slip's row ("BEARING SLIP / New circle on your map, <where>. Drive out ...")
 FString SlipPlace(const FString& Row)
 {
  const int32 From=Row.Find(TEXT("on your map, "));if(From==INDEX_NONE)return FString();
  const int32 Start=From+13;const int32 Stop=Row.Find(TEXT(". "),ESearchCase::CaseSensitive,ESearchDir::FromStart,Start);
  return Stop==INDEX_NONE?FString():Row.Mid(Start,Stop-Start);
 }
}

bool FS47FreeformSession::DirectionOn(){return CVarLoopDirection.GetValueOnAnyThread()!=0;}
bool FS47FreeformSession::ErrandAgesOn(){return CVarErrandAges.GetValueOnAnyThread()!=0;}

// ---------- ERRAND-AGES-20261124: a mission row's age ----------
int32 FS47FreeformSession::ErrandRowPick(const TArray<TPair<FString,bool>>& Rows,const TMap<FString,int32>& Opened,int32 Night,bool bAges)
{
 int32 Best=-1,BestNight=0;
 for(int32 I=0;I<Rows.Num();++I)
 {
  if(Rows[I].Value||Rows[I].Key.IsEmpty())continue;
  if(!bAges)return I;
  const int32* F=Opened.Find(Rows[I].Key);const int32 At=F?*F:Night;
  if(ErrandRowAged(At,Night))continue;
  if(Best<0||At>BestNight){Best=I;BestNight=At;}
 }
 return Best;
}
int32 FS47FreeformSession::ErrandHandOverPick(const TArray<TPair<FString,bool>>& Rows,const TMap<FString,int32>& Opened,int32 Night)
{
 int32 Best=-1,BestNight=0;
 for(int32 I=0;I<Rows.Num();++I)
 {
  if(Rows[I].Value||Rows[I].Key.IsEmpty()||Rows[I].Key.StartsWith(TEXT("SARO"),ESearchCase::IgnoreCase))continue;
  const int32* F=Opened.Find(Rows[I].Key);
  if(!F||!ErrandRowAged(*F,Night))continue;
  if(Best<0||*F<BestNight){Best=I;BestNight=*F;}
 }
 return Best;
}
FString FS47FreeformSession::ErrandHandOverWords(const FString& MissionTitle)
{
 FString T=MissionTitle.TrimStartAndEnd();
 if(T.IsEmpty())T=TEXT("that business on your list");
 else if(T.StartsWith(TEXT("The "),ESearchCase::CaseSensitive))T=TEXT("the ")+T.Mid(4);
 return FString::Printf(TEXT("Somebody else went out on %s. Dr. Ward's office has it now, and the pay with it."),*T);
}
void FS47FreeformSession::ErrandRowsNote(TMap<FString,int32>& Opened,const TArray<TPair<FString,bool>>& Rows,int32 Night,int32 MostRows)
{
 TSet<FString> Open;
 for(const TPair<FString,bool>& Row:Rows)if(!Row.Value&&!Row.Key.IsEmpty()&&Row.Key.Len()<=300)Open.Add(Row.Key);
 // ERRAND-AGES review: a row that closed or left the rows forgets its first night (it comes back as new, not as aged)
 for(auto It=Opened.CreateIterator();It;++It)if(!Open.Contains(It.Key()))It.RemoveCurrent();
 for(const TPair<FString,bool>& Row:Rows)
 {
  if(Row.Value||Row.Key.IsEmpty()||Row.Key.Len()>300||Opened.Contains(Row.Key))continue;
  if(Opened.Num()>=MostRows)break; // full of open rows: the rest count from tonight, as with an older save; none is dropped
  Opened.Add(Row.Key,Night);
 }
}
void FS47FreeformSession::NoteErrandRows(int32 Night)
{
 if(!Director||Night<1)return;
 ErrandRowsNote(ErrandRowNight,Director->MissionRows(),Night);
}

FString FS47FreeformSession::PlaceWords(const FString& Title,bool bPlace,double X,double Z)
{
 if(!bPlace||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return Title.IsEmpty()?FString(TEXT("out on the land")):Title;
 double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
 const double Mi=FVector2D(X-SaroX,Z-SaroZ).Size()/1609.34;
 if(Mi<.25)return Title.IsEmpty()?FString(TEXT("SARO")):Title;
 const FString Way=FString::Printf(TEXT("%.1f miles %s of SARO"),Mi,*FS47Places::CompassWord(FS47Places::AzimuthOf(SaroX,SaroZ,X,Z)));
 return Title.IsEmpty()||Title==TEXT("SARO")?Way:Title+TEXT(", ")+Way;
}

// ---------- 1. the errand ----------
bool FS47FreeformSession::ErrandHours(double AtClock,bool bWithCards) const
{
 if(!DirectionOn()||!RulesLive()||Tutorial>0||NightOf(AtClock)<2)return false;
 const double H=ShiftHourOf(AtClock);
 if(H<ErrandFromHour)return false;
 double Up=25.25;
 {double WatchUp=0,Suggested=0;if(NightWatchOpen(WatchUp,Suggested)&&WatchUp>ErrandFromHour)Up=WatchUp;}
 return H<Up&&(bWithCards||CardsUp()==0);
}
FString FS47FreeformSession::ErrandCard(const FString& UpClock,const FString& Short)
{
 if(Short.IsEmpty())return FString();
 const FString Card=FString::Printf(TEXT("NIGHT WATCH // %s. YOUR OWN TIME: %s"),*UpClock,*Short);
 return Card.Len()<=S47HudGauges::CardMost?Card:FString();
}
bool FS47FreeformSession::LineShackWaitsForLanding() const
{
 const FS47Missions* Missions=Director?Director->Mission():nullptr;
 const FS47MissionMine* Mine=Missions?Missions->Mine():nullptr;
 return Mine&&Mine->LandingOwnsOpening(NightOf(WorldClock))&&Happenings&&Happenings->LandingRumorDue(WorldClock);
}
FS47FreeformSession::FErrand FS47FreeformSession::MainFieldLead() const
{
 FErrand Lead;
 if(!RulesLive()||Tutorial>0||!Predecessor)return Lead;
 const auto* Ask=Predecessor->ActiveAsk(WorldClock);
 if(!Ask)return Lead;

 Lead.Kind=Ask->Kind;
 const FS47EventPlace* Site=EventPlaces?EventPlaces->Find(Ask->Place):nullptr;
 const FS47Places::FDef* Place=FS47Places::Def(Ask->Place);
 Lead.Place=!Ask->Title.IsEmpty()?Ask->Title:Site?Site->Title:Place?FString(Place->Title):Ask->Place;
 Lead.Short=Lead.Place.ToUpper()+TEXT(".");
 if(Lead.Short.Len()>32)Lead.Short=TEXT("FOLLOW THE MAIN LEAD ON THE MAP.");

 if(Lead.Kind==TEXT("landing"))
 {
  const TCHAR* Next=Ask->bFieldLead?TEXT("Follow the bearing on the field map and check the ground."):TEXT("Check the ground in the reported area.");
  Lead.Full=FString::Printf(TEXT("MAIN LEAD / Landing report near %s. %s"),*Lead.Place,Next);
 }
 else if(Lead.Kind==TEXT("shack"))
 {
  Lead.Full=FString::Printf(TEXT("MAIN LEAD / %s. Listen there for a fix on the ticks in threes for field pay, or wait for the SARO log."),*Lead.Place);
  Lead.bPlace=true;
  Lead.X=Ask->X;
  Lead.Z=Ask->Z;
 }
 else
 {
  Lead.Full=FString::Printf(TEXT("MAIN LEAD / Check %s and record what you find."),*Lead.Place);
  Lead.bPlace=FMath::IsFinite(Ask->X)&&FMath::IsFinite(Ask->Z);
  Lead.X=Ask->X;
  Lead.Z=Ask->Z;
 }
 return Lead;
}
FS47FreeformSession::FErrand FS47FreeformSession::ErrandNow() const
{
 FErrand E;
 if(!DirectionOn()||!RulesLive()||Tutorial>0)return E;
 const int32 Night=NightOf(WorldClock);
 if(Night<2)return E;
 if(const FErrand Lead=MainFieldLead();Lead.IsSet())return Lead;
 double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
 const auto Named=[this](double X,double Z)->FString
 {
  if(EventPlaces)if(const FS47EventPlace* P=EventPlaces->NearestTo(FVector2D(X,Z),500))return P->Title;
  return FString();
 };
 // 0. PT160-LOOPS-20261121 (playtest d160: Dale said "nothing out there for you tonight" with the Baca windmill on TONIGHT): the night's
 // own mission, while its row is open, is the errand
 // ERRAND-AGES-20261124 (s47.loop.ErrandAges): only while the row is younger than ErrandAgeNights, the newest first (ErrandRowPick)
 if(Director)
 {
  TArray<TPair<FString,bool>> Rows=Director->MissionRows();
  if(LineShackWaitsForLanding())
   for(auto& Row:Rows)if(FS47MissionMine::IsLineShackRow(Row.Key))Row.Value=true;
  const bool bAges=ErrandAgesOn();
  const int32 Pick=ErrandRowPick(Rows,ErrandRowNight,Night,bAges);
  if(Pick>=0)
  {
  const TPair<FString,bool>& Row=Rows[Pick];
  double X=0,Z=0;FString Mark;bool bMark=Director->MissionMark(X,Z,Mark);
  // the map's mission mark is the first open row's mission's (FS47Missions::Mark keeps the rows' order): another row has none here
  if(bAges&&bMark&&Pick!=ErrandRowPick(Rows,ErrandRowNight,Night,false)){bMark=false;Mark.Empty();X=Z=0;}
  FString Title=Mark.IsEmpty()?Row.Key:Mark;{int32 Colon=INDEX_NONE;if(Title.FindChar(TEXT(':'),Colon)&&Colon>0)Title=Title.Left(Colon);}
  Title=Title.Left(40).TrimStartAndEnd();
  E.Kind=TEXT("mission");E.bPlace=bMark;E.X=X;E.Z=Z;E.Place=PlaceWords(Title,bMark,X,Z);
  FString Full=Row.Key.TrimStartAndEnd().ToUpper();if(!Full.EndsWith(TEXT(".")))Full+=TEXT(".");
  E.Full=Full;
  E.Short=FString::Printf(TEXT("%s."),*Title.ToUpper());
  if(E.Short.Len()>32)E.Short=TEXT("TONIGHT'S BUSINESS ON THE MAP.");
  // PLAY-1127-B (1): the title is a place only when the mission has a map mark; a row's own words ("Listen for a fix") are a job, not a place
  if(S47TextFixOn()&&!bMark)E.Dale=FString::Printf(TEXT("Job for tonight: %s. See to it before the watch."),*Title.TrimStartAndEnd().Left(40).ToLower());
  else E.Dale=FString::Printf(TEXT("You've got business at %s tonight. See to it before the watch."),*Title);
  return E;
  }
 }
 // a. an open bearing slip (its circle, before noon)
 if(Places)for(const TPair<FString,bool>& Slip:Places->SlipRows(WorldClock))if(!Slip.Value&&Slip.Key.StartsWith(TEXT("BEARING SLIP /")))
 {
  const FString Where=SlipPlace(Slip.Key);
  E.Kind=TEXT("slip");E.Place=Where.IsEmpty()?FString(TEXT("the slip's circle on your map")):Where;
  E.Full=FString::Printf(TEXT("STAND IN THE BEARING SLIP'S CIRCLE, %s, AND LOOK."),*E.Place.ToUpper());
  E.Short=TEXT("THE SLIP'S CIRCLE.");
  E.Dale=FString::Printf(TEXT("That slip of yours, before the watch. %s. Drive out and stand in the circle."),*Cap(E.Place));
  return E;
 }
 // b. a file of the unknown at OUTLINE: back to where it was first logged
 for(int32 Number=1;Number<=Unknowns.Order().Num();++Number)
 {
  double X=0,Z=0;
  if(Unknowns.StageOfFile(Number)!=S47Dossier::EStage::Outline||!Unknowns.FirstWhereOfFile(Number,X,Z))continue;
  const FString Title=Named(X,Z),File=Unknowns.TitleOf(Number);
  E.Kind=TEXT("outline");E.bPlace=true;E.X=X;E.Z=Z;E.Place=PlaceWords(Title,true,X,Z);
  E.Full=FString::Printf(TEXT("%s: GO BACK TO WHERE IT WAS FIRST LOGGED, %s, AND LOOK AGAIN WITH THE CAMERA. ITS PENCIL MARK IS ON THE FIELD MAP."),*File.ToUpper(),*E.Place.ToUpper());
  E.Short=Title.IsEmpty()?FString::Printf(TEXT("%s'S MARK."),*File.ToUpper()):FString::Printf(TEXT("%s AT %s."),*File.ToUpper(),*Title.ToUpper());
  E.Dale=FString::Printf(TEXT("That file of yours with one thing in it. Go back where you first logged it, %s, and look again before the watch."),*E.Place);
  return E;
 }
 // c. last night's floor trace, out away from SARO
 for(int32 I=FloorTraces.Num()-1;I>=0;--I)
 {
  const FFloorTrace& T=FloorTraces[I];
  if(T.Night!=Night-1||!T.bPlace||FVector2D(T.X-SaroX,T.Z-SaroZ).Size()<400)continue;
  FString What=T.Label;{int32 Sp=INDEX_NONE;if(What.FindLastChar(TEXT(' '),Sp))What=What.Left(Sp);}
  E.Kind=TEXT("trace");E.bPlace=true;E.X=T.X;E.Z=T.Z;E.Place=PlaceWords(T.Title,true,T.X,T.Z);
  E.Full=FString::Printf(TEXT("LAST NIGHT'S %s: GO AND LOOK AT %s. IT IS PENCILLED ON THE FIELD MAP."),*What.ToUpper(),*E.Place.ToUpper());
  E.Short=FString::Printf(TEXT("LAST NIGHT'S %s, %s."),*What.ToUpper(),*(T.Title.IsEmpty()?FString(TEXT("ON THE MAP")):T.Title.ToUpper()));
  if(E.Short.Len()>32)E.Short=FString::Printf(TEXT("LAST NIGHT'S %s."),*What.ToUpper());
  E.Dale=FString::Printf(TEXT("Last night's business, %s. Go and have a look at it before the watch."),*E.Place);
  return E;
 }
 // d. film: prints back at the counter while it is open; exposed film for the wet bench
 if(M&&M->Night&&M->Night->Album)
 {
  const FS47Album& Album=*M->Night->Album;
  int32 Back=0;for(const FS47AlbumShot& Sh:Album.Shots())Back+=Sh.IsAway()&&WorldClock>=Sh.TownUntil?1:0;
  if(Back>0&&Field&&Field->ShopOpen())
  {
   E.Kind=TEXT("roll");E.Place=TEXT("the film counter at Caliche Drug");
   E.Full=TEXT("COLLECT YOUR PRINTS AT THE FILM COUNTER IN CALICHE BEFORE 20:00.");E.Short=TEXT("PRINTS AT THE FILM COUNTER.");
   E.Dale=TEXT("Your prints are back at the film counter in Caliche. Get them before the shop shuts.");
   return E;
  }
  if(Album.PendingLabPhoto())
  {
   E.Kind=TEXT("film");E.Place=TEXT("the photo lab at SARO");
   E.Full=TEXT("DEVELOP YOUR EXPOSED FILM AT THE WET BENCH IN THE PHOTO LAB.");E.Short=TEXT("FILM AT THE WET BENCH.");
   E.Dale=TEXT("You've got film you haven't developed. Do it at the wet bench before the watch.");
   return E;
  }
 }
 // e. a field source with its bearing in hand and nobody out at it yet (tonight's or last night's)
 for(const FS47FieldSources::FSource& S:FieldSources.All())
 {
  if(S.Night<Night-1||S.Night>Night||!FieldSources.Pointed(S.Id)||FS47FieldSources::Looked(S)||S.Settled>=0)continue;
  if(FS47FieldSources::CauseOf(S.Cause)==FS47FieldSources::ECause::Equipment)continue; // inside, at the rack: no place out there
  const FS47EventPlace* P=EventPlaces?EventPlaces->Find(S.Place):nullptr;
  const FString Title=P?P->Title:S.Place;
  E.Kind=TEXT("source");E.bPlace=true;E.X=S.X;E.Z=S.Z;E.Place=PlaceWords(Title,true,S.X,S.Z);
  E.Full=FString::Printf(TEXT("THE BEARING POINTS AT %s: GO AND LOOK, WITH THE CAMERA AND THE WALKIE."),*E.Place.ToUpper());
  E.Short=TEXT("WHERE THE BEARING POINTS.");
  E.Dale=FString::Printf(TEXT("That bearing of yours points at %s. Go and have a look before the watch."),*E.Place);
  return E;
 }
 // f. else the receiver
 E.Kind=TEXT("rx");E.Place=TEXT("the receiver at SARO");
 E.Full=TEXT("LISTEN ON THE RX SWEEP AT THE RECEIVER (centre PC): ANYTHING ON THE BAND THAT IS NOT ON TONIGHT'S CARDS GOES IN YOUR NOTES.");
 E.Short=TEXT("LISTEN ON THE RX SWEEP.");
 E.Dale=TEXT("Nothing out there for you tonight. Sit at the receiver and listen to the sweep till the watch.");
 return E;
}

// ---------- 3. the night read ----------
FS47FreeformSession::ENightRead FS47FreeformSession::NightReadFor(float WeekDanger,bool bQuiet,bool bLeans,bool bBig)
{
 if(bQuiet&&!bBig)return ENightRead::Quiet;
 // the week's danger 0 (nights 1 to 4): lights and noises at most, never a word of danger
 if(!(WeekDanger>0.f))return ENightRead::Restless;
 return bLeans||bBig?ENightRead::StayIn:ENightRead::Restless;
}
FString FS47FreeformSession::NightReadWords(ENightRead Read,float WeekDanger,double StayInClockHour)
{
 if(Read==ENightRead::Quiet)return TEXT("Quiet tonight. Nothing on the air, nothing on the wire.");
 if(Read==ENightRead::Restless)return WeekDanger>0.f?FString(TEXT("Something's restless out there tonight. Keep the truck close.")):FString(TEXT("Something's restless out there tonight. Lights and noises, nothing that comes near."));
 const double H=FMath::Clamp(StayInClockHour,0.,6.);
 static const TCHAR* const Words[]={TEXT("midnight"),TEXT("one"),TEXT("two"),TEXT("three"),TEXT("four"),TEXT("five"),TEXT("six")};
 const FString At=FMath::IsNearlyEqual(H,FMath::RoundToDouble(H),1e-3)?FString(Words[int32(FMath::RoundToDouble(H))]):FString::Printf(TEXT("%02d:%02d"),int32(H),int32(FMath::Fmod(H,1.)*60.+.5));
 return FString::Printf(TEXT("Stay in after %s. I mean it."),*At);
}
FS47FreeformSession::ENightRead FS47FreeformSession::NightReadTonight(float* OutDanger,double* OutHour) const
{
 const int32 Night=NightOf(WorldClock);
 // the same numbers the night itself goes by: the curve's danger for the night (FS47RhythmData::Week, as the floor reads it), the
 // calm night, the floor's lean (FloorLeansDanger, the same roll) and the big night planned for tonight
 const float Danger=M&&M->Rhythm?M->Rhythm->Data().Week(Night).Danger:0.f;
 const bool bQuiet=QuietNight(Night);
 const bool bLeans=FS47Happenings::FloorLeansDanger(Danger,bQuiet,Seed(),Night);
 const bool bBig=Happenings&&Happenings->BigPlan().Night==Night&&Happenings->BigOwns(Night);
 if(OutDanger)*OutDanger=Danger;
 if(OutHour)*OutHour=BodyStartHour(Night);
 return NightReadFor(Danger,bQuiet,bLeans,bBig);
}
FString FS47FreeformSession::NightReadRow() const
{
 if(!DirectionOn()||!RulesLive()||Tutorial>0||NightOf(WorldClock)<2||ShiftHourOf(WorldClock)<ReadDaleHour)return FString();
 float Danger=0;double Hour=2;const ENightRead Read=NightReadTonight(&Danger,&Hour);
 return TEXT("NIGHT READ / ")+NightReadWords(Read,Danger,Hour);
}

void FS47FreeformSession::StepDirection()
{
 if(!DirectionOn()||!RulesLive()||Tutorial>0||!M||Held())return;
 const int32 Night=NightOf(WorldClock);
 if(Night<2)return;
 const double H=ShiftHourOf(WorldClock);
 FS47FieldRadio* Radio=M->FieldRadio.Get();
 const bool bDale=Radio&&Radio->HearsDaleNow()&&!Radio->DaleSpeaking()&&!Radio->Hailing();
 const bool bInside=FS47FieldRadio::InSaroBuilding(M);
 // ERRAND-AGES-20261124: once a minute of the clock, not every frame (MissionRows formats every mission's rows)
 if(ErrandAgesOn()){const int64 Minute=int64(FMath::Max(0.,WorldClock)/60.);if(Minute!=ErrandNotedMinute){ErrandNotedMinute=Minute;NoteErrandRows(Night);}}
 // the read at the start of the night: Dale on the walkie, or the line at OPS for the one in the building; let go at 22:00
 if(ReadSaidNight!=Night&&H>=ReadDaleHour)
 {
  if(H>=22.){ReadSaidNight=Night;return;}
  float Danger=0;double Hour=2;const ENightRead Read=NightReadTonight(&Danger,&Hour);
  const FString Words=NightReadWords(Read,Danger,Hour);
  // ARCADE-WAKES-20261122: the first call of the evening carries the diner's word on its machine, said once (the errand's otherwise)
  const FString Arcade=S47ArcadeWakes::DaleLead(*this,Night);
  if(bDale&&Radio->Message(TEXT("DALE: ")+Arcade+Words)){ReadSaidNight=Night;S47ArcadeWakes::DaleLeadSaid(*this,Night);UE_LOG(LogTemp,Display,TEXT("S47: night read %d on the walkie: %s%s"),Night,*Arcade,*Words);return;}
  if(bInside&&M->UI){M->UI->Toast(TEXT("OPS / NIGHT READ: ")+Words,7);ReadSaidNight=Night;UE_LOG(LogTemp,Display,TEXT("S47: night read %d at OPS: %s"),Night,*Words);return;}
 }
 // the errand at 20:45, once, while its hours hold (cards up first: then it waits; let go once the watch is up)
 // PT160-LOOPS-20261121: with a card still up the errand is said from ErrandLateHour, as what comes after the cards (ErrandSayNow)
 if(ErrandSaidNight!=Night&&H>=ErrandDaleHour)
 {
  if(MainFieldLead().IsSet()){ErrandSaidNight=Night;return;}
  if(LineShackWaitsForLanding())return;
  const bool bFree=ErrandHours(WorldClock),bWithCards=!bFree&&ErrandHours(WorldClock,true);
  if(!ErrandSayNow(H,bFree,bWithCards)){if(H>=25.)ErrandSaidNight=Night;return;}
  const FErrand E=ErrandNow();
  if(!E.IsSet()){ErrandSaidNight=Night;return;}
  // ERRAND-AGES-20261124: the oldest mission row that has stood ErrandAgeNights nights is Dr. Ward's office's now, said once with the errand
  FString HandRow,HandWords;
  if(ErrandAgesOn()&&Director&&Director->Mission())
  {
   NoteErrandRows(Night); // the rows as they stand now: a row that closed this minute is not taken for an aged one
   const TArray<TPair<FString,bool>> Rows=Director->MissionRows();
   const int32 I=ErrandHandOverPick(Rows,ErrandRowNight,Night);
   FString Title;
   if(I>=0&&Director->Mission()->HandOverRow(Rows[I].Key,Night,false,Title)){HandRow=Rows[I].Key;HandWords=ErrandHandOverWords(Title);}
  }
  const auto HandOver=[&]()
  {
   if(HandRow.IsEmpty())return;
   FString Title;
   if(!Director||!Director->Mission()||!Director->Mission()->HandOverRow(HandRow,Night,true,Title))return;
   RecordEvidence(FString::Printf(TEXT("errand_handed_d%d"),Night),FString::Printf(TEXT("Night %d. %s"),Night,*HandWords));
   UE_LOG(LogTemp,Display,TEXT("S47: errand %d: handed over to Dr. Ward's office (open since night %d): %s"),Night,ErrandRowNight.FindRef(HandRow),*HandRow);
  };
  // ARCADE-WAKES-20261122: and the diner's machine that ran in the night, as the diner told him (S47ArcadeWakes::DaleLead)
  const FString Dale=S47ArcadeWakes::DaleLead(*this,Night)+S47M1Follow::DaleLead(*this,Night)+(HandWords.IsEmpty()?FString():HandWords+TEXT(" "))+(bFree?E.Dale:TEXT("Get your cards in first. Then: ")+E.Dale); // M1-FOLLOW-20261122: the one ring, from the exchange
  if(bDale&&Radio->Message(TEXT("DALE: ")+Dale)){ErrandSaidNight=Night;S47ArcadeWakes::DaleLeadSaid(*this,Night);S47M1Follow::DaleLeadSaid(*this,Night);HandOver();Changed();UE_LOG(LogTemp,Display,TEXT("S47: errand %d (%s%s) on the walkie: %s"),Night,*E.Kind,bFree?TEXT(""):TEXT(", after the cards"),*Dale);return;}
  if(bInside&&M->UI){M->UI->Toast(TEXT("OPS / ")+(HandWords.IsEmpty()?FString():HandWords.ToUpper()+TEXT(" "))+TEXT("ERRAND: ")+(bFree?E.Full:ErrandAfterCards(E.Full)),HandWords.IsEmpty()?8:11);ErrandSaidNight=Night;HandOver();Changed();UE_LOG(LogTemp,Display,TEXT("S47: errand %d (%s%s) at OPS"),Night,*E.Kind,bFree?TEXT(""):TEXT(", after the cards"));}
 }
}

// ---------- 2. the floor's trace ----------
void FS47FreeformSession::FloorTrace(const FString& Id,const FString& Title,bool bPlace,double X,double Z)
{
 if(!DirectionOn()||!RulesLive()||Id.IsEmpty()||Id.Len()>40)return;
 const int32 Night=NightOf(WorldClock);
 // M1-REACH-20261121 (audit gap 2): a small sound at SARO (S47SmallHints, the roof's steps) keeps a mark of its own, one of each a night,
 // apart from the floor's one a night; it has no rest to name.
 const bool bSmall=FS47Happenings::IsSmallTraceId(Id);
 if(FloorTraces.ContainsByPredicate([Night,bSmall,&Id](const FFloorTrace& T){return T.Night==Night&&(bSmall?T.Id==Id:!FS47Happenings::IsSmallTraceId(T.Id));}))return; // the floor's one a night
 FFloorTrace T;T.Night=Night;T.Id=Id;T.Title=Title.Left(80);T.bPlace=bPlace&&FMath::IsFinite(X)&&FMath::IsFinite(Z);T.X=T.bPlace?X:0;T.Z=T.bPlace?Z:0;T.Clock=WorldClock;
 const FString At=HhMm(WorldClock);
 const FString Place=PlaceWords(T.Title,T.bPlace,T.X,T.Z);
 const FString Where=Place.StartsWith(TEXT("out "))?Place:TEXT("at ")+Place;
 FS47Happenings::FloorTraceWords(Id,T.Title,Where,At,T.Line,T.Wake,T.Label);
 FloorTraces.Add(T);
 while(FloorTraces.Num()>16)FloorTraces.RemoveAt(0);
 RecordEvidence(bSmall?FString::Printf(TEXT("small_trace_d%d_%s"),Night,*Id):FString::Printf(TEXT("floor_trace_d%d"),Night),T.Line);
 UE_LOG(LogTemp,Display,TEXT("S47: floor trace night %d: %s (%s)"),Night,*T.Line,*T.Label);
 if(bSmall)return;
 // a rest the floor broke: what woke the player is named once it has come
 if(FloorWakeNamedFrom>=0&&WorldClock>=FloorWakeNamedFrom&&WorldClock-FloorWakeNamedFrom<=WakeNameWithin)
 {
  FloorWakeNamedFrom=-1;
  Feedback=FString::Printf(TEXT("%s. %s That is what woke you."),*At,*T.Wake);
  if(M&&M->UI)M->UI->Toast(Feedback,7);
  Changed(Feedback);
 }
}
void FS47FreeformSession::DirectionMap(FS47MapView& View) const
{
 if(!DirectionOn())return;
 double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
 const int32 Tonight=NightOf(WorldClock);
 // in pencil, last night's and tonight's, where they were: "dogs 02:14"
 for(const FFloorTrace& T:FloorTraces)if(T.bPlace&&T.Night>=Tonight-1)
 {FS47MapPin P;P.East=T.X;P.South=T.Z-SaroZ;P.Label=T.Label;P.bHeard=true;View.Pins.Add(P);}
}
void FS47FreeformSession::SaveDirection(const S47J::FObj& Out) const
{
 // ERRAND-AGES-20261124: each open mission row's first night, "errandRows": [ { "row", "night" } ] (absent: every row from the load night)
 if(!ErrandRowNight.IsEmpty())
 {
  TArray<TSharedPtr<FJsonValue>> Rows;
  for(const TPair<FString,int32>& KV:ErrandRowNight){const S47J::FObj O=S47J::New();S47J::Set(O,TEXT("row"),KV.Key);S47J::Set(O,TEXT("night"),KV.Value);Rows.Add(MakeShared<FJsonValueObject>(O));}
  Out->SetArrayField(TEXT("errandRows"),Rows);
 }
 if(FloorTraces.IsEmpty())return; // nothing kept writes nothing: an older save reads the same
 TArray<TSharedPtr<FJsonValue>> List;
 for(const FFloorTrace& T:FloorTraces)
 {
  const S47J::FObj O=S47J::New();
  S47J::Set(O,TEXT("night"),T.Night);S47J::Set(O,TEXT("id"),T.Id);S47J::Set(O,TEXT("title"),T.Title);S47J::Set(O,TEXT("line"),T.Line);
  S47J::Set(O,TEXT("wake"),T.Wake);S47J::Set(O,TEXT("label"),T.Label);S47J::Set(O,TEXT("clock"),T.Clock);
  if(T.bPlace){S47J::Set(O,TEXT("x"),T.X);S47J::Set(O,TEXT("z"),T.Z);}
  List.Add(MakeShared<FJsonValueObject>(O));
 }
 Out->SetArrayField(TEXT("floorTraces"),List);
}
void FS47FreeformSession::LoadDirection(const S47J::FObj& Saved)
{
 FloorTraces.Reset();FloorWakeNamedFrom=-1;ReadSaidNight=ErrandSaidNight=0;ErrandRowNight.Reset();ErrandNotedMinute=-1;
 // a Continue in the middle of the evening does not hear the read or the errand a second time
 {const int32 Night=NightOf(WorldClock);const double H=ShiftHourOf(WorldClock);if(H>=ReadDaleHour+.25)ReadSaidNight=Night;if(H>=ErrandDaleHour+.25)ErrandSaidNight=Night;}
 if(!Saved.IsValid())return;
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(Saved,TEXT("errandRows"))) // ERRAND-AGES-20261124
 {
  const TSharedPtr<FJsonObject>* O=nullptr;if(!V||!V->TryGetObject(O)||!O)continue;
  const FString Row=S47J::Str(*O,TEXT("row"));const int32 At=S47J::Int(*O,TEXT("night"));
  if(Row.IsEmpty()||Row.Len()>300||At<1||At>100000||ErrandRowNight.Num()>=ErrandRowsMost)continue;
  ErrandRowNight.Add(Row,At);
 }
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(Saved,TEXT("floorTraces")))
 {
  const TSharedPtr<FJsonObject>* O=nullptr;if(!V||!V->TryGetObject(O)||!O)continue;
  FFloorTrace T;T.Night=S47J::Int(*O,TEXT("night"));T.Id=S47J::Str(*O,TEXT("id"));T.Title=S47J::Str(*O,TEXT("title"));T.Line=S47J::Str(*O,TEXT("line"));
  T.Wake=S47J::Str(*O,TEXT("wake"));T.Label=S47J::Str(*O,TEXT("label"));T.Clock=S47J::Num(*O,TEXT("clock"));
  T.bPlace=S47J::Has(*O,TEXT("x"))&&S47J::Has(*O,TEXT("z"));T.X=S47J::Num(*O,TEXT("x"));T.Z=S47J::Num(*O,TEXT("z"));
  if(T.Night<1||T.Id.IsEmpty()||T.Id.Len()>40||T.Line.Len()>600||T.Label.Len()>60||!FMath::IsFinite(T.X)||!FMath::IsFinite(T.Z)||FloorTraces.Num()>=16)continue;
  FloorTraces.Add(T);
 }
}

// ---------- self-test ----------
bool FS47FreeformSession::DirectionSelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s loop direction: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.Direction"));
 const int32 Was=Cv?Cv->GetInt():1;
 if(Cv)Cv->Set(1,ECVF_SetByCode);
 double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
 // a second night as an ordinary game has it: the first day's cards in, day 2's two early cards in by 20:30, the watch ahead
 const auto Night2=[](FS47FreeformSession& S,double Hour)
 {
  S.Begin(nullptr);S.Tutorial=0;S.ServiceGuide=0;S.Cash=50;S.Loan=0;S.TestLiveRules();S.TestEveningGate();
  for(FJob& J:S.Work)J.Stage=EJobStage::Filed;
  S.TestAdvance(86400.);
  for(FJob& J:S.Work)if(J.Day==2&&J.Slot<2)J.Stage=EJobStage::Filed;
  S.TestAdvance(FMath::Max(0.,86400.+Hour*3600.-S.Clock()));
 };
 // 1. the errand, from night 2 at 21:00, in a few states
 {
  FS47FreeformSession S(nullptr);Night2(S,21.);
  const FErrand E=S.ErrandNow();
  FString Card;const FString Line=S.WorkActivities(&Card);
  const TArray<FS47Task> Rows=S.Tasks();
  const bool bRow=Rows.ContainsByPredicate([&E](const FS47Task& T){return T.Text==TEXT("ERRAND / ")+E.Full;});
  Check(E.IsSet()&&E.Kind==TEXT("rx")&&!E.Place.IsEmpty()&&!E.Full.IsEmpty()&&E.Dale.Len()<200&&S.ErrandHours(S.Clock())&&bRow,
   FString::Printf(TEXT("night 2 at 21:00 with nothing else open: the errand is the receiver (%s), on the notebook's list"),*E.Short));
  Check(Card.StartsWith(TEXT("NIGHT WATCH // "))&&Card.Contains(TEXT("YOUR OWN TIME: "))&&Card.Contains(E.Short)&&Card.Len()<=S47HudGauges::CardMost
   &&Line.Contains(TEXT("TILL THEN THE TIME IS YOURS"))&&Line.Contains(E.Full)&&!Line.Contains(TEXT("REST")),
   FString::Printf(TEXT("the HUD card and OPS's NEXT name it: \"%s\""),*Card));
  Check(S47Hap::Clean(E.Dale)&&!E.Dale.ToLower().Contains(TEXT("get outside"))&&!E.Dale.ToLower().Contains(TEXT("night log"))&&!E.Dale.ToLower().Contains(TEXT("put it on your map")),
   TEXT("Dale's errand is in plain words and is not taken for one of his asks"));
  // PT160-LOOPS-20261121: the hook that says it (StepDirection, through ErrandSayNow) says it at 20:45 and later with the cards in
  Check(ErrandSayNow(ShiftHourOf(S.Clock()),S.ErrandHours(S.Clock()),false)&&!ErrandSayNow(20.5,true,false),TEXT("PT160: night 2 at 21:00 with the cards in: Dale (or OPS) says the errand now; not before 20:45"));
  {
   // one card left up (as the d160 playtest had it): the row says the errand comes after the cards, and Dale says it from 22:00
   FJob* Up=S.Work.FindByPredicate([](const FJob& J){return J.Day==2&&J.Slot==0&&J.CaseTest<0;});
   const EJobStage StageWas=Up?Up->Stage:EJobStage::Filed;if(Up)Up->Stage=EJobStage::New;
   const TArray<FS47Task> Rows2=S.Tasks();
   const bool bAfter=Rows2.ContainsByPredicate([&E](const FS47Task& T){return T.Text==TEXT("ERRAND / ")+ErrandAfterCards(E.Full);});
   Check(Up&&S.CardsUp()==1&&!S.ErrandHours(S.Clock())&&S.ErrandHours(S.Clock(),true)&&bAfter&&!ErrandSayNow(21.,false,true)&&ErrandSayNow(22.,false,true)&&!ErrandSayNow(22.,false,false),
    TEXT("PT160: one card still up at 21:00: the notebook's row names the errand AFTER THE CARDS, and Dale says it from 22:00, not only once the card's window shuts"));
   if(Up)Up->Stage=StageWas;
  }
  S.WorldClock=86400.+20.*3600.;const bool bEarly=!S.ErrandHours(S.Clock());
  S.WorldClock=86400.+26.*3600.;const bool bLate=!S.ErrandHours(S.Clock());
  Check(bEarly&&bLate,TEXT("its hours: not before 20:30, not once the watch is up"));
  S.Stop();
  FS47FreeformSession One(nullptr);One.Begin(nullptr);One.Tutorial=0;One.TestLiveRules();One.TestAdvance(13.*3600.);
  Check(!One.ErrandNow().IsSet()&&!One.ErrandHours(One.Clock()),TEXT("never on night 1 (the first night is authored)"));
  One.Stop();
 }
 {
  FS47FreeformSession S(nullptr);Night2(S,21.);
  S.TestAdvance(23*3600.);
  const double Clock=S.Clock();
  auto Ask=FS47Predecessor::AskAt(nullptr,TEXT("landing"),TEXT("land:wash"),true,500.,-800.);
  Ask.Title=TEXT("the dry wash");Ask.bFieldLead=true;Ask.DueBy=Clock+5400.;
  S.Predecessor->TestAsk(Ask,Clock);
  const FErrand Lead=S.ErrandNow();
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));Back.TestLiveRules();
  const TArray<FS47Task> Rows=Back.Tasks();
  const int32 MainRows=Rows.FilterByPredicate([](const FS47Task& T){return T.Text.StartsWith(TEXT("MAIN LEAD /"));}).Num();
  Check(Lead.Place==TEXT("the dry wash")&&Lead.Kind==TEXT("landing")&&!Lead.bPlace
    &&Back.MainFieldLead().Full==Lead.Full&&Back.TonightRow()==Lead.Full&&Back.DeadlineLine()==Lead.Full&&MainRows==1,
    TEXT("night 3: the delivered landing assignment keeps the same named place on OPS and the notebook after Continue"));
  Back.Stop();S.Stop();
 }
 {
  // a file of the unknown at OUTLINE, first logged a mile out: the errand goes back there
  FS47FreeformSession S(nullptr);Night2(S,21.);
  const FVector2D Out(SaroX+1300.,SaroZ-900.);
  S.Unknowns.Tag(TEXT("dir-tall"),S47Dossier::EKind::Tall,S47Dossier::EType::Shape,2,23,&Out);
  const FErrand E=S.ErrandNow();
  FString Card;S.WorkActivities(&Card);
  Check(E.Kind==TEXT("outline")&&E.bPlace&&E.X==Out.X&&E.Z==Out.Y&&E.Place.Contains(TEXT("of SARO"))&&E.Full.Contains(TEXT("UNKNOWN"))&&Card.Contains(TEXT("YOUR OWN TIME")),
   FString::Printf(TEXT("a file at OUTLINE: back to where it was first logged (%s)"),*E.Place));
  // a bearing's source not looked at, with no file open: the bearing's place
  FS47FreeformSession Src(nullptr);Night2(Src,21.);
  const FString Id=Src.FieldSources.Ensure(2,TEXT("landing"),TEXT("the dry wash"),SaroX-1500.,SaroZ+600.,Src.Clock()-3600.,-1);
  Src.FieldSources.Link(Id,TEXT("bearing"),TEXT("slip-test"),Src.Clock()-1800.);
  const FErrand ES=Src.ErrandNow();
  Check(ES.Kind==TEXT("source")&&ES.bPlace&&ES.Place.Contains(TEXT("of SARO")),FString::Printf(TEXT("a bearing's source not yet looked at: go and look (%s)"),*ES.Place));
  S.Stop();Src.Stop();
 }
 // 2. the floor's traces: words for every one, a record, the wake, the map, the next night's errand, a Continue
 {
  bool bWords=true;FString Bad;
  for(const FString& Id:FS47Happenings::FloorIds())
  {
   FString L,W,Lb;FS47Happenings::FloorTraceWords(Id,TEXT("the Alderete farm"),TEXT("at the Alderete farm, 1.2 miles north-east of SARO"),TEXT("02:14"),L,W,Lb);
   const bool bOne=!L.IsEmpty()&&!W.IsEmpty()&&!Lb.IsEmpty()&&L.Contains(TEXT("the Alderete farm, 1.2 miles"))&&L.Contains(TEXT("02:14"))&&Lb.EndsWith(TEXT("02:14"))&&!W.Contains(TEXT("%"))&&!W.StartsWith(TEXT("Something outside"));
   if(!bOne)Bad+=Id+TEXT(" ");
   bWords&=bOne;
  }
  Check(bWords&&FS47Happenings::FloorIds().Num()>=20,FString::Printf(TEXT("every event the floor offers and every piece of unease has its record, wake and pencil words (%d)%s"),FS47Happenings::FloorIds().Num(),Bad.IsEmpty()?TEXT(""):*(TEXT(", not: ")+Bad)));
  FString L,W,Lb;FS47Happenings::FloorTraceWords(TEXT("dogs_hush"),TEXT("the Alderete farm"),TEXT("at the Alderete farm"),TEXT("02:14"),L,W,Lb);
  Check(W==TEXT("The dogs at the Alderete farm barked all at once, then stopped."),FString::Printf(TEXT("the dogs' wake names the place: \"%s\""),*W));

  FS47FreeformSession S(nullptr);Night2(S,26.5); // 02:30 of night 2
  const double FarmX=SaroX+1200.,FarmZ=SaroZ-1400.;
  S.FloorWakeNamedFrom=S.Clock()-120.;
  S.FloorTrace(TEXT("dogs_hush"),TEXT("the Alderete farm"),true,FarmX,FarmZ);
  S.FloorTrace(TEXT("knock"),TEXT("SARO"),true,SaroX,SaroZ); // the floor's one a night
  const FString Key=TEXT("floor_trace_d2");
  FS47MapView View;S.DirectionMap(View);
  Check(S.HasFinding(Key)&&S.FloorTraces.Num()==1&&S.Findings.FindRef(Key).Contains(TEXT("the Alderete farm, "))&&S.Findings.FindRef(Key).Contains(TEXT("of SARO"))
   &&View.Pins.ContainsByPredicate([](const FS47MapPin& P){return P.Label.StartsWith(TEXT("dogs "))&&P.bHeard;}),
   FString::Printf(TEXT("the floor's dogs keep a record with the place and the way from SARO, and a pencil pin: \"%s\""),*S.Findings.FindRef(Key)));
  Check(S.Feedback.Contains(TEXT("The dogs at the Alderete farm"))&&S.Feedback.Contains(TEXT("woke you"))&&S.FloorWakeNamedFrom<0,
   FString::Printf(TEXT("a rest the floor broke says what woke the player: \"%s\""),*S.Feedback));
  // the next night's errand may point to it
  for(FJob& J:S.Work)J.Stage=EJobStage::Filed;
  S.TestAdvance(FMath::Max(0.,2*86400.+21.*3600.-S.Clock()));
  for(FJob& J:S.Work)J.Stage=EJobStage::Filed;
  const FErrand E=S.ErrandNow();
  Check(E.Kind==TEXT("trace")&&E.Place.Contains(TEXT("the Alderete farm"))&&E.Full.Contains(TEXT("DOGS")),FString::Printf(TEXT("night 3's errand goes to last night's trace: %s"),*E.Full));
  // a Continue keeps the traces; an older save has none and writes none
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));
  FS47FreeformSession Old(nullptr);Old.Begin(nullptr);
  Check(Back.FloorTraces.Num()==1&&Back.FloorTraces[0].Label==S.FloorTraces[0].Label&&Back.FloorTraces[0].bPlace&&!Old.Save()->HasField(TEXT("floorTraces"))&&ListedSaveKeys().Contains(TEXT("floorTraces")),
   TEXT("the traces survive a Continue; an older save has none and writes none"));
  S.Stop();Back.Stop();Old.Stop();
 }
 // 3. the night read: never real danger while the week's danger is 0, and the same lean as the floor's
 {
  bool bSafe=true,bLean=true;
  for(int32 Seed=1;Seed<=60;++Seed)for(int32 Night=1;Night<=31;++Night)for(const bool bQuiet:{false,true})for(const bool bBig:{false,true})
  {
   const float D=Night<=4?0.f:Night<8?.5f:Night<15?.6f:Night<22?.7f:.85f; // director.json's curve as it stands (checked below when the file is here)
   const bool bLeans=FS47Happenings::FloorLeansDanger(D,bQuiet,Seed,Night);
   const ENightRead R=NightReadFor(D,bQuiet,bLeans,bBig);
   const FString W=NightReadWords(R,D,2.).ToLower();
   if(!(D>0.f))bSafe&=R!=ENightRead::StayIn&&!W.Contains(TEXT("stay in"))&&!W.Contains(TEXT("danger"))&&!W.Contains(TEXT("keep the truck"));
   else bLean&=(R==ENightRead::StayIn)==(!(bQuiet&&!bBig)&&(bLeans||bBig))&&(R==ENightRead::Quiet)==(bQuiet&&!bBig);
   bSafe&=S47Hap::Clean(W);
  }
  Check(bSafe,TEXT("nights 1 to 4 (the week's danger 0) never read as danger, whatever the seed, the calm or the big night"));
  Check(bLean,TEXT("from night 5 the read stays in exactly when the floor leans dangerous or the big night is due, and is quiet on a calm night"));
  FS47RhythmData D;FString Why,Text;
  if(FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Director/director.json")))&&FS47Rhythm::Parse(Text,D,Why))
  {
   bool bCurve=true;for(int32 Night=1;Night<=4;++Night)bCurve&=!(D.Week(Night).Danger>0.f);
   Check(bCurve&&D.Week(5).Danger>0.f,TEXT("director.json: the danger curve is 0 on nights 1 to 4 and opens on night 5"));
  }
  else Lines.Add(TEXT("PASS loop direction: no director.json beside this build to read"));
  FS47FreeformSession S(nullptr);Night2(S,19.5);
  const FString Row=S.NightReadRow();
  Check(Row.StartsWith(TEXT("NIGHT READ / "))&&!Row.Contains(TEXT("Stay in"))&&S.Tasks().ContainsByPredicate([&Row](const FS47Task& T){return T.Text==Row;}),FString::Printf(TEXT("night 2's read on the OPS list: \"%s\""),*Row));
  S.WorldClock=86400.+18.*3600.;
  Check(S.NightReadRow().IsEmpty(),TEXT("no read before 19:00"));
  S.Stop();
 }
 // 4. a forewarning is never of what cannot come, and something follows it
 {
  TMap<FString,double> P;P.Add(TEXT("figure_near"),26.5);P.Add(TEXT("car_light"),25.);P.Add(TEXT("hitchhiker"),24.5);P.Add(TEXT("cb_echo"),27.);
  const TMap<FString,int32> NoFrom;const TSet<FString> NoDone;const TMap<int32,int32> NoLast;const TArray<FString> NoOnce;const TArray<int32> NoTonight;
  bool bNone=true;int32 Some=0;
  for(int32 Seed=1;Seed<=80;++Seed)for(int32 Night=2;Night<=12;++Night)
  {
   bNone&=!FS47Happenings::DrawUneaseWarn(Seed,Night,P,NoFrom,NoDone,NoLast,NoOnce,NoTonight,0.f).IsSet();
   Some+=FS47Happenings::DrawUneaseWarn(Seed,Night,P,NoFrom,NoDone,NoLast,NoOnce,NoTonight,.6f).IsSet()?1:0;
  }
  Check(bNone&&Some>0,FString::Printf(TEXT("no forewarning of a danger while the week's danger is 0 (with it, %d of 880)"),Some));
  using EF=FS47Happenings::EWarnFollow;const double Ev=25.;const double G=FS47Happenings::WarnFollowGraceH;
  Check(FS47Happenings::WarnFollowStep(false,false,25.5,Ev)==EF::None&&FS47Happenings::WarnFollowStep(true,false,Ev+G*.5,Ev)==EF::Wait
   &&FS47Happenings::WarnFollowStep(true,false,Ev+G,Ev)==EF::Force&&FS47Happenings::WarnFollowStep(true,true,Ev+G,Ev)==EF::Done&&FS47Happenings::WarnFollowStep(true,false,FS47Happenings::FloorUntil,Ev)==EF::Done,
   TEXT("a forewarning given waits for its event, then makes something follow, until it has or the night is over"));
  bool bCalm=!FS47Happenings::WarnFollowFallbacks().IsEmpty();
  const TArray<FString> Floor=FS47Happenings::FloorIds();
  for(const FString& Id:FS47Happenings::WarnFollowFallbacks())bCalm&=!FS47Happenings::IsDanger(Id)&&Floor.Contains(Id);
  Check(bCalm,TEXT("what follows in its place is calm and seen or heard where the player is (the floor's own)"));
 }
 // 5. ERRAND-AGES-20261124: a mission row is the errand for two nights, then the newest; the oldest aged one goes to Ward's office
 {
  const FString Ald=TEXT("Alderete place: the fix points at the farm. The house or the barn"),Wash=TEXT("The dry wash under the west mesa: the log's fix points down into it. Go and look, on foot");
  const FString Tank=TEXT("The water tank on the old grade: the fix points there. Look it over, any hour"),Rep=TEXT("SARO: hand in the arroyo field report");
  TArray<TPair<FString,bool>> Rows;Rows.Add({Wash,false});Rows.Add({Tank,false});Rows.Add({Ald,false});
  TMap<FString,int32> Opened;Opened.Add(Ald,2);Opened.Add(Wash,12);Opened.Add(Tank,16);
  // as the proof had them: Alderete from night 2, the wash from 12, the tank from 16
  TArray<TPair<FString,bool>> R2;R2.Add({Ald,false});
  const bool bYoung=ErrandRowPick(R2,Opened,2,true)==0&&ErrandRowPick(R2,Opened,3,true)==0;
  const bool bOld=ErrandRowPick(R2,Opened,4,true)==-1&&ErrandRowPick(R2,Opened,11,false)==0;
  Check(bYoung&&bOld,TEXT("ERRAND-AGES: the Alderete row (open from night 2) is the errand on nights 2 and 3, not from night 4; with s47.loop.ErrandAges 0 it stays the errand"));
  Check(ErrandRowPick(Rows,Opened,16,true)==1&&ErrandRowPick(Rows,Opened,17,true)==1&&ErrandRowPick(Rows,Opened,18,true)==-1&&ErrandRowPick(Rows,Opened,16,false)==0,
   TEXT("ERRAND-AGES: on night 16 the water tank's new row is the errand, not the dry wash's from night 12 (which the old rule kept)"));
  TMap<FString,int32> None;
  Check(ErrandRowPick(Rows,None,20,true)==0,TEXT("ERRAND-AGES: a row with no first night (an older save) counts from tonight: the first open row is the errand"));
  Check(ErrandHandOverPick(Rows,Opened,16)==2&&ErrandHandOverPick(Rows,Opened,3)==-1&&ErrandHandOverPick(Rows,None,30)==-1,
   TEXT("ERRAND-AGES: the oldest aged row goes to Ward's office (the Alderete place on night 16), none younger, none without a first night"));
  TArray<TPair<FString,bool>> R3;R3.Add({Rep,false});TMap<FString,int32> O3;O3.Add(Rep,3);
  Check(ErrandHandOverPick(R3,O3,9)==-1&&ErrandRowPick(R3,O3,9,true)==-1,TEXT("ERRAND-AGES: a report to hand in at SARO is never taken from the player, only no longer the errand"));
  const FString W=ErrandHandOverWords(TEXT("The signal at the Alderete place"));
  Check(W==TEXT("Somebody else went out on the signal at the Alderete place. Dr. Ward's office has it now, and the pay with it.")&&S47Hap::Clean(W)&&W.Len()<120,FString::Printf(TEXT("ERRAND-AGES: the line: \"%s\""),*W));
  // the first nights survive a Continue; an older save has none and writes none
  FS47FreeformSession A(nullptr);Night2(A,21.);A.ErrandRowNight.Reset();A.ErrandRowNight.Add(Ald,2);A.ErrandRowNight.Add(Wash,12);
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(A.Save())));
  FS47FreeformSession Old(nullptr);Old.Begin(nullptr);
  Check(Back.ErrandRowNight.FindRef(Ald)==2&&Back.ErrandRowNight.FindRef(Wash)==12&&Back.ErrandRowNight.Num()==2&&!Old.Save()->HasField(TEXT("errandRows"))&&Old.ErrandRowNight.IsEmpty()&&ListedSaveKeys().Contains(TEXT("errandRows")),
   TEXT("ERRAND-AGES: each row's first night survives a Continue; an older save has none (its rows count from the load night) and writes none"));
  A.Stop();Back.Stop();Old.Stop();
  // review: a row that closed forgets its first night; back on a later phase it is new again, not aged (the barn: night 5, report, retry, barn on night 8)
  {
   const FString Barn=TEXT("Alderete barn: go up at night and look inside"),BarnRep=TEXT("SARO: hand in the Alderete report");
   TMap<FString,int32> O;TArray<TPair<FString,bool>> B;B.Add({Barn,false});
   ErrandRowsNote(O,B,5);
   TArray<TPair<FString,bool>> Rp;Rp.Add({BarnRep,false});ErrandRowsNote(O,Rp,6);
   const bool bGone=!O.Contains(Barn)&&O.FindRef(BarnRep)==6;
   ErrandRowsNote(O,B,8);
   const bool bNew=O.FindRef(Barn)==8&&!O.Contains(BarnRep)&&ErrandRowPick(B,O,8,true)==0&&ErrandHandOverPick(B,O,8)==-1;
   TArray<TPair<FString,bool>> Done;Done.Add({Barn,true});ErrandRowsNote(O,Done,9);
   Check(bGone&&bNew&&O.IsEmpty(),TEXT("ERRAND-AGES: a row that closes forgets its first night: the barn's row back on night 8 is tonight's errand, not handed over"));
   // a full list drops no open row (the aged one stays aged): a new row counts from tonight instead
   TMap<FString,int32> F;TArray<TPair<FString,bool>> Two;Two.Add({Ald,false});ErrandRowsNote(F,Two,2,1);
   Two.Add({Tank,false});ErrandRowsNote(F,Two,16,1);
   Check(F.Num()==1&&F.FindRef(Ald)==2&&ErrandHandOverPick(Two,F,16)==0&&ErrandRowPick(Two,F,16,true)==1,
    TEXT("ERRAND-AGES: a full list keeps its open rows' first nights; the new row counts from tonight"));
  }
 }
 // 6. WARNING-KEPT-20261124: the read's "stay in after two" is kept for one out in the county after the hour
 {
  using H=FS47Happenings;
  const bool bDue=H::WarningKeptDue(true,12,26.,2.,true,false,0)&&H::WarningKeptDue(true,22,25.2,1.2,true,false,0)&&H::WarningKeptDue(true,12,29.4,2.,true,false,11);
  const bool bNot=!H::WarningKeptDue(true,12,25.9,2.,true,false,0)&&!H::WarningKeptDue(true,12,26.5,2.,false,false,0)&&!H::WarningKeptDue(true,12,26.5,2.,true,true,0)
   &&!H::WarningKeptDue(true,12,26.5,2.,true,false,12)&&!H::WarningKeptDue(false,12,26.5,2.,true,false,0)&&!H::WarningKeptDue(true,12,H::FloorUntil,2.,true,false,0);
  bool bWeek1=true;for(int32 Night=1;Night<H::WarningKeptFrom;++Night)for(double Hr=19.;Hr<30.;Hr+=.25)bWeek1&=!H::WarningKeptDue(true,Night,Hr,0.,true,false,0);
  Check(bDue&&bNot,TEXT("WARNING-KEPT: due from the read's hour to the floor's end, out in the county, with no danger met and none kept tonight; not before the hour, at SARO or under a roof, after a danger, twice, or without the read"));
  Check(bWeek1&&H::WarningKeptFrom==8,TEXT("WARNING-KEPT: never in the first week (before night 8), whatever the hour"));
  // what it asks is only the dangers that fit there, danger-first, and nothing on a calm night
  bool bOnly=true,bAny=false;
  for(const uint32 Sit:{1u,2u}) /* S47Hap's NeedDrive and NeedFoot (S47Happenings.cpp) */for(int32 Seed=1;Seed<=20;++Seed)
  {
   const TArray<FString> O=H::FloorOrder(Sit,false,Seed,12,true,false);
   int32 K=0;while(K<O.Num()&&H::IsDanger(O[K]))++K;
   bAny|=K>0;
   bOnly&=H::FloorOrder(Sit,true,Seed,12,true,false).FilterByPredicate([](const FString& Id){return FS47Happenings::IsDanger(Id);}).IsEmpty();
  }
  Check(bAny&&bOnly,TEXT("WARNING-KEPT: in the truck or on foot the floor's danger-first order has dangers to ask; on a calm night none"));
  IConsoleVariable* Wk=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.WarningKept"));
  IConsoleVariable* Ea=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.ErrandAges"));
  Check(Wk&&Wk->GetInt()==1&&H::WarningKeptOn()&&Ea&&ErrandAgesOn(),TEXT("s47.loop.WarningKept and s47.loop.ErrandAges are 1 by default"));
 }
 if(Cv)Cv->Set(0,ECVF_SetByCode);
 {
  FS47FreeformSession S(nullptr);Night2(S,21.);
  FString Card;S.WorkActivities(&Card);
  Check(!S.ErrandNow().IsSet()&&S.NightReadRow().IsEmpty()&&Card.Contains(TEXT("TILL THEN, YOUR OWN TIME."))&&!S.Tasks().ContainsByPredicate([](const FS47Task& T){return T.Text.StartsWith(TEXT("ERRAND / "))||T.Text.StartsWith(TEXT("NIGHT READ / "));}),
   TEXT("s47.loop.Direction 0: the lines as before"));
  S.FloorTrace(TEXT("dogs_hush"),TEXT("the Alderete farm"),true,SaroX+900.,SaroZ);
  Check(S.FloorTraces.IsEmpty(),TEXT("s47.loop.Direction 0: no trace kept"));
  S.Stop();
 }
 if(Cv)Cv->Set(Was,ECVF_SetByCode);
 return OK;
}
