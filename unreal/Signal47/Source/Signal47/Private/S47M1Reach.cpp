#include "S47Happenings.h"
#include "S47M1Follow.h"
#include "S47EventsWait.h"
#include "S47Audio.h"
#include "S47CB.h"
#include "S47Drive.h"
#include "S47EventPlaces.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightRhythm.h"
#include "S47Places.h"
#include "S47Predecessor.h"
#include "S47Radio.h"
#include "S47Rhythm.h"
#include "S47Seen.h"
#include "S47Three.h"
#include "S47Taken.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47M1Reach,Log,All);

// M1-REACH-20261121 (the audit of the night's events, ~/scratch-bm/m1-20261121/AUDIT.md; TODO "Milepæler for Freeform", M1: noticed by
// sound or picture, a consequence another system reads, and where the player is). Everything here is behind s47.m1.Reach (default 1);
// 0 gives the game as it was before. The pieces are told in the order of the audit's gaps (1 to 8).
static TAutoConsoleVariable<int32> CVarM1Reach(TEXT("s47.m1.Reach"),1,TEXT("M1 reach: background sites told of to a player under a roof, small SARO sounds leaving a pencil mark, wider hours for the town's night and the road, humour and the AM caller as night records, room 6 and the blackout seen from afar. 0 = as before."),ECVF_Default);
bool S47M1::Reach(){return CVarM1Reach.GetValueOnAnyThread()!=0;}
// M1-WHEREIAM-20261122: things must happen where the player is, and be perceivable there (M1 rule c): a draw turned away for its place is
// drawn again among those that fit where the player is; the SARO control room counts as a view of the dishes; a figure on the rise is kept
// in view of a window while the player is in the room. 0 = as before.
static TAutoConsoleVariable<int32> CVarM1WhereIAm(TEXT("s47.m1.WhereIAm"),1,TEXT("M1 where I am: a happening refused for its place is redrawn among those that fit where the player is, the SARO control room counts as a view of the dishes, a figure on the rise is kept in view of a control room window. 0 = as before."),ECVF_Default);
bool S47M1::WhereIAm(){return CVarM1WhereIAm.GetValueOnAnyThread()!=0;}
// M1-ROOM6SEEN-20261122: room 6's lit window (room6_tv) is only a point light on a wall, which from the road, 650 m off, is nothing (d164 pictures
// R1/R2 equal the baseline). With this the window is also a card of blue additive light that grows with distance, and "seen" is counted within 700 m.
static TAutoConsoleVariable<int32> CVarM1Room6Seen(TEXT("s47.m1.Room6Seen"),1,TEXT("M1: room 6's lit window seen from the road is a blue additive glow that grows with distance and flickers like a screen, counted as seen only within 700 m. 0 = as before (a point light on the wall, counted within 1000 m)."),ECVF_Default);
bool S47M1::Room6Seen(){return CVarM1Room6Seen.GetValueOnAnyThread()!=0;}
static TAutoConsoleVariable<int32> CVarM1SoftGlow(TEXT("s47.m1.SoftGlow"),1,TEXT("M1: the glow of Caliche seen from SARO is a soft additive dome of sodium light that fades to nothing (no edge), not one flat emissive ball. 0 = the old ball."),ECVF_Default);
bool S47M1::SoftGlow(){return CVarM1SoftGlow.GetValueOnAnyThread()!=0;}
static TAutoConsoleVariable<int32> CVarM1FarShade(TEXT("s47.m1.FarShade"),1,TEXT("M1: the far tall shade (far sign F) gets a stronger cold fill so that it reads against the dark ground at 140 m. 0 = the d166 rim."),ECVF_Default);
bool S47M1::FarShade(){return CVarM1FarShade.GetValueOnAnyThread()!=0;}
static TAutoConsoleVariable<int32> CVarM1ShadeSeen(TEXT("s47.m1.ShadeSeen"),1,TEXT("M1: the far tall shade (far sign F) stands in front of a soft card of cold backlight and has a stronger rim, so that it reads as a tall shape at 140 m at night. 0 = as with s47.m1.FarShade alone."),ECVF_Default);
bool S47M1::ShadeSeen(){return CVarM1ShadeSeen.GetValueOnAnyThread()!=0;}
// M1-LULL-20261122
static TAutoConsoleVariable<int32> CVarM1Lull(TEXT("s47.m1.Lull"),1,TEXT("M1 lull: after 75 game minutes with nothing noticed (19:00-05:30, nothing on the ground) one small happening that fits where the player is, at most two a night. 0 = as before."),ECVF_Default);
bool S47M1::Lull(){return CVarM1Lull.GetValueOnAnyThread()!=0;}
// M1 proof 22 Nov (d166 tour, Caliche's street, night 8): the lull's fill was cattle 228 m out, never heard or seen, and its 75 minutes went.
static TAutoConsoleVariable<int32> CVarM1LullHeard(TEXT("s47.m1.LullHeard"),1,TEXT("M1 lull heard first: the lull's fill tries what is heard at the player where they are, then a piece of unease, and only then what is only to be seen. 0 = as before (tonight's order, seen or heard)."),ECVF_Default);
bool S47M1::LullHeard(){return CVarM1LullHeard.GetValueOnAnyThread()!=0;}
// M1 proof 22 Nov (d166 tour, the street on nights 6-8): a redraw put house_lit in the street, where no empty house lies 120-900 m away;
// it fitted the place by its mask, so it was never drawn again and the street's night draw was dead.
static TAutoConsoleVariable<int32> CVarM1RedrawSite(TEXT("s47.m1.RedrawSite"),1,TEXT("M1 redraw on a missing site: a planned happening that fits the place but finds nothing of its own there (no empty house in sight, no phone in an empty building, no ground, no door, no open ground) is drawn again like a wrong place. 0 = as before."),ECVF_Default);
bool S47M1::RedrawSite(){return CVarM1RedrawSite.GetValueOnAnyThread()!=0;}
// M1 proof 22 Nov (d166 town stand, nights 3-6): the school's swing started twelve times 120-240 m from the player and was never heard
// (a place's sound counts as heard within half its reach, PlaceHeardAt); each unheard end let it start again, a lull fill went with two.
static TAutoConsoleVariable<int32> CVarM1HeardBand(TEXT("s47.m1.HeardBand"),1,TEXT("M1 heard band: a night place's sound (windmill, swing, mine, bay door) starts only where it counts as heard, within half its reach. 0 = as before (anywhere in its reach)."),ECVF_Default);
bool S47M1::HeardBand(){return CVarM1HeardBand.GetValueOnAnyThread()!=0;}
// M1 proof 22 Nov (d166 road stand: the truck parked on the highway, nights 1 and 5 with nothing at all): the one small thing the seat had,
// the radio finding an old song, needed the radio on.
static TAutoConsoleVariable<int32> CVarM1RadioWakes(TEXT("s47.m1.RadioWakes"),1,TEXT("M1 radio wakes: in the truck with the radio off, the unease of the radio finding an old song switches the set on by itself (dial lit) and off again 7 s later. 0 = as before (only with the radio on)."),ECVF_Default);
bool S47M1::RadioWakes(){return CVarM1RadioWakes.GetValueOnAnyThread()!=0;}
// M1-UNEASENOTICED-20261122: an unease the player heard or saw where they sit (the regular path, not only the floor's) counts as noticed, as the
// other events do (the d172 road proof: night 1's radio at 23:42 was heard and counted for nothing). 0 = as before.
static TAutoConsoleVariable<int32> CVarM1UneaseNoticed(TEXT("s47.m1.UneaseNoticed"),1,TEXT("M1 unease noticed: a piece of unease that fired at the player counts as noticed (tally, lull, late-night near count). 0 = as before (only the floor's unease counted)."),ECVF_Default);
bool S47M1::UneaseNoticed(){return CVarM1UneaseNoticed.GetValueOnAnyThread()!=0;}
// M1-POWERFELT-20261122: a power cut is felt in the room before it is read: a two-step sag (dip, brief recovery, deeper dip) about 1.2 s long,
// then the cut with the room hum falling away and a relay clack from the rack; the toast follows about 1.5 s later. 0 = as before.
static TAutoConsoleVariable<int32> CVarM1PowerFelt(TEXT("s47.m1.PowerFelt"),1,TEXT("M1 power felt: the feeder cut is a two-step sag of the lights, then the cut with the room hum dropping out and a relay clack in the control room, the toast 1.5 s later. 0 = as before."),ECVF_Default);
bool S47M1::PowerFelt(){return CVarM1PowerFelt.GetValueOnAnyThread()!=0;}
// M1-POWERFELT-20261122: the sag schedule by seconds since it began: 0 dip, 1 recovery, 2 deeper dip, 3 the cut (from 1.2 s).
int32 S47M1::PowerSagStage(double T){return T<.35?0:T<.75?1:T<1.2?2:3;}
// FIRSTHOUR-20261122: unease 6's own wake of the truck's radio, for the first hour's burst and the farm's answer as well (S47FirstDay.cpp,
// S47MissionAlderete.cpp): the set comes on (its dial lit) and goes off after Secs, unless something has switched it off since.
bool S47M1::WakeCarRadio(US47Main* Main,double Secs)
{
 if(!Main||!Main->CarRadio.IsValid())return false;
 if(Main->CarRadio->bOn)return true;
 Main->CarRadio->Set(true);
 US47Audio* A=Main->Audio.Get();
 if(A&&A->Ctx.IsValid()&&FMath::IsFinite(Secs)&&Secs>0)A->Ctx->SetTimeout(Secs,[W=TWeakPtr<FS47Receiver>(Main->CarRadio)]{if(const TSharedPtr<FS47Receiver> R=W.Pin())if(R->bOn)R->Set(false);});
 return true;
}

// S47Happenings.cpp's own table of where the player is (S47Hap, the same numbers) and its text rules.
namespace S47Hap
{
 constexpr uint32 NeedDrive=1,NeedFoot=2,NeedIndoors=4,NeedSaro=8,NeedTown=16,NeedMotel=32,NeedSmall=64,NeedNear=128,NeedWalkie=256;
 bool Clean(const FString& Text);
 bool Concluding(const FString& Text);
 const TCHAR* SiteKindOf(const FString& Id);
 FString ClockText(double Clock);
}
namespace Hap=S47Hap;
namespace S47HapTiers{bool WindowLine(const US47Main* M,const FVector& Feet,const FVector& Fwd,FVector& Out);} // S47Happenings.cpp

// ---------------------------------------------------------------- gap 1: the background sites, told of to a player who would never see them
FS47Happenings::EReach FS47Happenings::ReachKindOf(const FString& SiteKind)
{
 if(SiteKind==TEXT("cattle"))return EReach::Cattle;
 if(SiteKind==TEXT("rv"))return EReach::Rv;
 if(SiteKind==TEXT("carcass"))return EReach::Carcass;
 if(SiteKind==TEXT("houselit"))return EReach::HouseLit;
 if(SiteKind==TEXT("cinema"))return EReach::Cinema;
 if(SiteKind==TEXT("cairnring"))return EReach::Cairn;
 if(SiteKind==TEXT("deadbirds"))return EReach::Birds;
 return EReach::No;
}
const TCHAR* FS47Happenings::ReachEventOf(EReach K)
{
 switch(K)
 {
 case EReach::Cattle:return TEXT("cattle_ring");
 case EReach::Rv:return TEXT("stranded_rv");
 case EReach::Carcass:return TEXT("carcass");
 case EReach::HouseLit:return TEXT("house_lit");
 case EReach::Cinema:return TEXT("cinema_film");
 case EReach::Cairn:return TEXT("cairn_stones");
 case EReach::Birds:return TEXT("trough_birds");
 default:return TEXT("");
 }
}
// Who says it: a stranger on the CB in the seat (the words as he has them), or Dale passing the gist on over the walkie. A place, a
// thing seen or heard, nothing explained, no kind of being named (S47Hap::Clean) and never the answer.
FString FS47Happenings::ReachLine(EReach K,const FString& Named,bool bPassed)
{
 switch(K)
 {
 case EReach::Cattle:return bPassed?FString::Printf(TEXT("A driver says a herd is standing in a close ring out by %s, every head turned the same way, and a bell going. Nobody has been out to look."),*Named)
  :FString::Printf(TEXT("Breaker one-nine. Anybody out toward %s? The whole herd's standing in a ring in the dark, every head turned the same way, and that bell going. I never saw cattle do that."),*Named);
 case EReach::Rv:return bPassed?FString::Printf(TEXT("A driver says a camper is parked out past %s with every light in it burning."),*Named)
  :FString::Printf(TEXT("Breaker one-nine. Who's camping way out past %s? Every light burning, plain as day from the blacktop. Party I wasn't asked to, I guess."),*Named);
 case EReach::Carcass:return bPassed?FString::Printf(TEXT("A rancher has a cow down out by %s and wants a vet. He does not like the look of her."),*Named)
  :FString::Printf(TEXT("Anybody on this channel know a vet who'll come out at night? Got a cow down out by %s and I don't like the look of her."),*Named);
 case EReach::HouseLit:return bPassed?FString::Printf(TEXT("A driver says there is a light on in a window at %s. The house has stood empty a long while."),*Named)
  :FString::Printf(TEXT("Funny thing. There's a light on in a window at %s, and that house has stood empty a long while."),*Named);
 case EReach::Cinema:return bPassed?FString(TEXT("A driver in town says the Plaza's doors are flickering blue-white, long after the last show."))
  :FString(TEXT("Anybody in town this late? The Plaza's doors are flickering blue-white, and the last show let out hours ago."));
 case EReach::Cairn:return bPassed?FString::Printf(TEXT("A rancher says he heard stones knocking together out by %s, dry, a few at a time, and then nothing."),*Named)
  :FString::Printf(TEXT("Anybody camped out toward %s? Something's knocking stones together out there. Dry, a few at a time, then nothing."),*Named);
 case EReach::Birds:return PlaceWord(TEXT("trough_birds"),Named,bPassed);
 default:return FString();
 }
}
// Whether this lasting thing is to be told of now: made tonight, not found, not heard of, far enough off that the player would not
// meet it, and told to a player under a roof or at SARO (not driving), with a CB or the walkie to hear it on, in the dark.
bool FS47Happenings::ReachWants(const FSite& S,const FReachAsk& A)
{
 const EReach K=ReachKindOf(S.Kind);
 if(K==EReach::No||S.bFound||S.bDone)return false;
 const bool bTold=(K==EReach::Rv||K==EReach::Carcass)?S.bHeard:S.bKnown;
 if(bTold||S.Night!=A.Day)return false;
 if(!A.bEars||A.bBusy||A.bDrive||!(A.bSaro||A.bIndoors))return false;
 if(A.Hour<19.5||A.Hour>=30.)return false;
 return A.AwayM>=300.;
}
void FS47Happenings::StepReach()
{
 if(!S47M1::Reach()||!M||!M->Freeform||!M->Player||!M->Web||Paced<ReachTryAt)return;
 auto* F=M->Freeform.Get();
 if(!F->RulesLive()||F->InTutorial()||!Now.Id.IsEmpty()||Uneasy.I>=0||M->ModalOpen())return;
 ReachTryAt=Paced+8;
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(ReachNight!=Night){ReachNight=Night;ReachToldTonight=0;}
 if(ReachToldTonight>=2||Paced<RumorTry||!HeldTips.IsEmpty())return;
 // EVENTS-WAIT-20261127: Dale has a task out (or a call waits, or one came just now): nothing short-lived is told to wait behind it.
 if(M->FieldRadio.IsValid()&&!CanHearCb()&&M->FieldRadio->CallWouldWait())return;
 const uint32 Sit=SituationNow();
 FReachAsk A;
 A.bSaro=(Sit&Hap::NeedSaro)!=0;A.bIndoors=(Sit&Hap::NeedIndoors)!=0;A.bDrive=(Sit&Hap::NeedDrive)!=0;
 A.bEars=CanHearCb()||(M->FieldRadio.IsValid()&&M->FieldRadio->Owned());
 A.bBusy=(M->CB.IsValid()&&M->CB->bBusy)||FS47FieldRadio::DaleOnAir(M);
 A.Hour=HourOfNight(Clock);A.Day=F->Day();
 for(const FSite& S:Sites)
 {
  if(ReachAsked.Contains(S.Serial))continue;
  FVector At;A.AwayM=WorldOf(S.X,S.Z,At)?AwayFrom(At):1e9;
  if(!ReachWants(S,A))continue;
  // Not the moment it is made: a minute or so of the night after, when a driver would have seen it and picked up the mike.
  if(!ReachDueAt.Contains(S.Serial)){ReachDueAt.Add(S.Serial,Paced+FMath::FRandRange(20.f,70.f));continue;}
  if(Paced<ReachDueAt.FindRef(S.Serial))continue;
  const EReach K=ReachKindOf(S.Kind);
  const FString Named=Spoken(S.Title);
  const FString Voice=K==EReach::Cattle||K==EReach::Cinema?FString(TEXT("man")):K==EReach::HouseLit?FString(TEXT("woman")):FString(TEXT("old"));
  ReachAsked.Add(S.Serial);RumorTry=Paced+40;++ReachToldTonight;
  const TWeakPtr<uint8> Guard=Life;const int32 Ser=S.Serial;
  // EVENTS-WAIT-20261127: passed on by Dale it is his task as well (one at a time), until the player has been there or dawn.
  Tip({ReachLine(K,Named,false)},Voice,ReachLine(K,Named,true),[this,Guard,Ser]{if(Guard.IsValid())ReachTold(Ser);},
   S47EventsWait::On()?FS47Predecessor::WillAsk(M,FS47Predecessor::AskAt(M,ReachEventOf(K),S.Place,true,S.X,S.Z)):nullptr);
  UE_LOG(LogS47M1Reach,Display,TEXT("S47: m1 reach: %s at %s told of to a player under a roof (%.0f m off), day %d %s"),ReachEventOf(K),*S.Title,A.AwayM,F->Day(),*Hap::ClockText(Clock));
  return;
 }
}
// Said and heard (the CB's words played, or Dale's walkie report passed on): now it is known, noticed on the radio, and its place goes on
// the map as heard of (a question mark by day, a pencil mark by night; FillMap).
void FS47Happenings::ReachTold(int32 SiteSerial)
{
 if(!M||!M->Freeform)return;
 FSite* S=Sites.FindByPredicate([SiteSerial](const FSite& X){return X.Serial==SiteSerial;});
 if(!S||S->bFound)return;
 const EReach K=ReachKindOf(S->Kind);
 if(K==EReach::No)return;
 if(K==EReach::Rv||K==EReach::Carcass)S->bHeard=true;else S->bKnown=true;
 if(M->Freeform->Places&&!S->Place.IsEmpty())M->Freeform->Places->Hear(S->Place);
 Noticed(ReachEventOf(K),1e6,TEXT("the radio"),S->Serial);
 UE_LOG(LogS47M1Reach,Display,TEXT("S47: m1 reach: %s heard of on the radio and put on the map"),ReachEventOf(K));
 M->RequestAutosave();
}

// ---------------------------------------------------------------- gap 7: the AM caller, kept as a record and said again by Dale at SARO
FString FS47Happenings::AmCallerWrong()
{
 auto* F=M->Freeform.Get();
 // What you saw, or did, last night, told back wrong: another place, another colour, another hour.
 FString Wrong=TEXT("one of the people from out at the dishes was standing on the roof of their truck by the water tank, at about four");
 if(const FSite* L=SiteOf(TEXT("landing")))
 {
  FString Other=TEXT("the old mine");
  if(F->EventPlaces){const TArray<FString> PlaceIds=FS47EventPlaces::Ids();if(PlaceIds.Num())Other=F->EventPlaces->TitleOf(PlaceIds[int32(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x57524f4eu)*PlaceIds.Num())%PlaceIds.Num()]);}
  if(Other==L->Title)Other=TEXT("the old mine");
  Wrong=FString::Printf(TEXT("green lights came down out by %s around nine, three of them, and went back up"),*Other);
 }
 else if(!Deeds.IsEmpty())Wrong=TEXT("somebody from the dishes was out walking the highway with no flashlight, at about four in the morning");
 return Wrong;
}
FString FS47Happenings::AmCallerRecord(const FString& Clock,const FString& Wrong,bool bByDale)
{
 return FString::Printf(TEXT("At %s%s a woman called Earl's program on 1420 and told it back to him wrong: last night %s. She said she saw it herself. Earl said a lot of people were seeing things this spring."),
  *Clock,bByDale?TEXT(", from Dale over the walkie,"):TEXT(", on 1420,"),*Wrong);
}
// At SARO with no car radio on 1420 the caller is not lost: tonight's draw has come (its hour, inside its window), the player is on the
// grounds with Dale's walkie in hand, and Dale says what Earl's program had on. Once, in the place of the radio's own.
void FS47Happenings::StepAmWord()
{
 if(!S47M1::Reach()||!M||!M->Freeform||!M->Player||!M->Web)return;
 auto* F=M->Freeform.Get();
 if(!F->RulesLive()||F->InTutorial()||!Now.Id.IsEmpty()||Paced<RumorTry)return;
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(AmWordNight==Night||LastDays.FindRef(TEXT("am_caller"))==F->Day())return;
 const double* From=Plan.Find(TEXT("am_caller"));
 const double H=HourOfNight(Clock);
 if(!From||H<*From||H>=*From+DrawWindow())return;
 const uint32 Sit=SituationNow();
 if(!(Sit&Hap::NeedSaro)||!(Sit&Hap::NeedWalkie)||Driving()||FS47FieldRadio::DaleOnAir(M))return;
 // EVENTS-WAIT-20261127 (review): not while a call-through would wait or be let go; its night is not spent on one never said.
 if(M->FieldRadio.IsValid()&&M->FieldRadio->CallWouldWait())return;
 AmWordNight=Night;RumorTry=Paced+40;
 const FString Wrong=AmCallerWrong();
 const FString Said=FString::Printf(TEXT("Earl had a caller on 1420 tonight. A woman says last night %s. She says she saw it herself. Earl didn't like it."),*Wrong);
 const TWeakPtr<uint8> Guard=Life;
 FS47FieldRadio::Report(M,Said,[this,Guard,Wrong]
 {
  if(!Guard.IsValid()||!M||!M->Freeform)return;
  auto* S=M->Freeform.Get();
  LastDays.Add(TEXT("am_caller"),S->Day());
  Noticed(TEXT("am_caller"),1e6,TEXT("the radio"),++Serial);
  S->RecordEvidence(FString::Printf(TEXT("am_caller_d%d"),S->Day()),AmCallerRecord(S47Hap::ClockText(S->Clock()),Wrong,true));
  if(S->Places){const FString Next=S->Places->NextUnknown(S->Day()*3+Serial);if(!Next.IsEmpty())S->Places->Hear(Next);}
  UE_LOG(LogS47M1Reach,Display,TEXT("S47: m1 reach: the AM caller said again by Dale at SARO"));
  M->RequestAutosave();
 });
 UE_LOG(LogS47M1Reach,Display,TEXT("S47: m1 reach: no 1420 at SARO: Dale to say what Earl's caller said"));
}

// ---------------------------------------------------------------- gap 6: humour's hours by kind
// The singer at the motel pool and the pink car at the diner may come from ten at night (M1-REACH); the man at the pump and the
// crossing in the headlights stay at the end of the night, from five, when nothing more is coming.
bool FS47Happenings::HumorHourFits(const FString& Kind,double HourOfNightNow)
{
 if(HourOfNightNow>=29.)return true;
 return (Kind==TEXT("car")||Kind==TEXT("singer"))&&HourOfNightNow>=22.;
}

// ---------------------------------------------------------------- gap 2: a small sound at SARO leaves a pencil mark and a line
// WEEK-CURVE-20261122 (C4, measurement first; ~/scratch-bm/m1-20261121/SPENNINGSKURVE_PLAN_20261122.md): a small sound the follow lets
// through (the player could perceive it where they were, S47M1Follow) is counted in the night's tally as its own kind, "small sound"
// (OtherNoticed: once a night for each of the eleven), so that the proof counts SARO's small sounds and can still compare like for like
// without that kind. Only with s47.m1.Follow on (without it nothing says the player could have heard it). 0 = as before (not counted).
static TAutoConsoleVariable<int32> CVarM1SmallTally(TEXT("s47.m1.SmallTally"),1,TEXT("M1 small tally: a small SARO sound the follow lets through (s47.m1.Follow: the player could perceive it) is counted in the night's tally as 'small sound'. 0 = as before (not counted)."),ECVF_Default);
static bool M1SmallTally(){return CVarM1SmallTally.GetValueOnAnyThread()!=0;}
bool FS47Happenings::IsSmallTraceId(const FString& Id)
{
 static const TCHAR* const L[]={TEXT("roof_steps"),TEXT("fence_tap"),TEXT("antenna_creak"),TEXT("rack_click"),TEXT("printer_line"),TEXT("phone_one_ring"),TEXT("radio_crackle"),TEXT("service_door_open"),TEXT("night_hush"),TEXT("roof_tick"),TEXT("empty_car")};
 for(const TCHAR* X:L)if(Id==X)return true;
 return false;
}
void FS47Happenings::SmallTrace(US47Main* Main,const FString& Id,bool bForced)
{
 if(!S47M1::Reach()||bForced||!Main||!Main->IsFreeform()||!Main->Freeform||!Main->Freeform->Happenings||!IsSmallTraceId(Id))return;
 // M1-FOLLOW-20261122: the line, the pencil mark and the thought come a few seconds after the cue, and only if the player could perceive it
 if(S47M1::Follow()&&!S47M1Follow::Firing()){S47M1Follow::QueueSmallTrace(Main,Id);return;}
 Main->Freeform->Happenings->LeaveFloorTrace(Id);
 if(S47M1::Follow()&&M1SmallTally())TellOther(Main,TEXT("small sound"),Id); // WEEK-CURVE-20261122 (C4): perceived, so counted
}

// ---------------------------------------------------------------- gap 8: the town's glow going out, seen from SARO
// Caliche's street is kilometres from SARO: from the grounds, or through a window turned toward it, its glow stands on the horizon
// and goes out in three jumps. A light on the town's own place (a dome on the ground, kept lit for the event), never the star sky and
// no fog; the blackout in the street itself (BeginMore) is as it was. The glow stays lit twenty seconds first, so that a player who looks up in time sees it go.
bool FS47Happenings::BeginGlowOut(bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 const FS47EventPlace* Town=F->EventPlaces?F->EventPlaces->Find(TEXT("gas")):nullptr;
 if(!Town){Why=TEXT("no town in the catalogue");return false;}
 FVector At;if(!WorldOf(Town->X,Town->Z,At)){Why=TEXT("the town is not in this area");return false;}
 if(!bForced&&(Driving()||M->Web->Area()!=TEXT("saro"))){Why=TEXT("not at SARO");return false;}
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FVector Fwd=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal();
 const FVector To=FVector(At.X-Feet.X,0,At.Z-Feet.Z).GetSafeNormal();
 // Out in the yard it is in front of the player; indoors it is out through the pane they are looking out of.
 FVector Through=Fwd;
 const bool bPane=!Outdoors()&&S47HapTiers::WindowLine(M,Feet,Fwd,Through);
 if(!bForced)
 {
  if(!Outdoors()&&!bPane){Why=TEXT("indoors, not at a window");return false;}
  if(FVector::DotProduct(bPane?Through:Fwd,To)<.72){Why=TEXT("not looking toward the town");return false;}
 }
 if(!bForced&&!MayStart(TEXT("town_blackout"))){Why=TEXT("the rhythm says not now");return false;}
 if(!Prop(TEXT("townglow"))){Why=TEXT("nothing to draw it with");return false;}
 Now=FActive();Now.Id=TEXT("town_blackout");Now.Variant=TEXT("horizon");Now.Len=26;Now.bForced=bForced;Now.Serial=Serial+1;Now.Clock=F->Clock();
 Now.Place=Town->Id;Now.Title=TEXT("Caliche");Now.At=At;Now.X=Town->X;Now.Z=Town->Z;
 Deed(TEXT("You watched the glow over Caliche go out from SARO."));
 return true;
}
bool FS47Happenings::StepGlowOut()
{
 auto* F=M->Freeform.Get();
 FProp* Glow=Prop(TEXT("townglow"));
 FVector At;if(!Glow||!WorldOf(Now.X,Now.Z,At)){return false;}
 Now.At=At;
 // Lit twenty seconds with a slow swell, then out in three jumps (never more than three a second) and dark.
 const double Age=Now.Age;
 bool bOn=Age<20.;
 if(Age>=20.&&Age<22.)bOn=int32((Age-20.)/.45)%2==0;
 if(Age>=22.)bOn=false;
 // M1-SOFTGLOW-20261122: the soft dome is one upright card, turned to face the player (the ball needed no facing).
 double Face=0;if(M->Player){const double Dx=M->Player->Pos.X-At.X,Dz=M->Player->Pos.Z-At.Z;if(Dx*Dx+Dz*Dz>1.)Face=FMath::Atan2(Dx,Dz);}
 PoseProp(*Glow,FVector(At.X,At.Y-2.,At.Z),S47M1::SoftGlow()?Face:0.);
 ShowProp(*Glow,bOn);
 if(!Now.bSeen&&Age<21.&&SeenLit(FVector(At.X,At.Y+14.,At.Z),14000,80,LitOwn,TEXT("townglow")))
 {
  Now.bSeen=true;Now.Stage=1;
  Noticed(TEXT("town_blackout"),AwayFrom(At),TEXT("sight"));
  F->RecordEvidence(FString::Printf(TEXT("blackout_d%d"),F->Day()),FString::Printf(TEXT("At %s, from SARO, the glow of Caliche stood low on the horizon, steady, and went out in three jumps. It stayed out."),*S47Hap::ClockText(F->Clock())));
 }
 if(Age>=Now.Len)EndEvent(Now.bSeen);
 return true;
}

// ---------------------------------------------------------------- self-test
bool FS47Happenings::ReachSelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& What){OK&=B;Lines.Add(FString::Printf(TEXT("%s m1 reach: %s"),B?TEXT("PASS"):TEXT("FAIL"),*What));};
 IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.m1.Reach"));
 const int32 Was=Cv?Cv->GetInt():1;
 if(Cv)Cv->Set(1,ECVF_SetByCode);
 // Gap 1: the six lasting things are told of to a player indoors or at SARO, never to one who drives, who has nothing to hear it on, who is busy or who would meet it.
 {
  FSite S;S.Kind=TEXT("cattle");S.Place=TEXT("wash_west");S.Title=TEXT("the west wash");S.Night=6;S.Serial=3;
  FReachAsk In;In.bIndoors=true;In.bEars=true;In.Hour=24.5;In.Day=6;In.AwayM=900;
  FReachAsk Saro=In;Saro.bIndoors=false;Saro.bSaro=true;
  FReachAsk Drive=In;Drive.bDrive=true;FReachAsk Deaf=In;Deaf.bEars=false;FReachAsk Busy=In;Busy.bBusy=true;FReachAsk Near=In;Near.AwayM=120;FReachAsk Day=In;Day.Day=7;FReachAsk Early=In;Early.Hour=18.;
  Check(ReachWants(S,In)&&ReachWants(S,Saro)&&!ReachWants(S,Drive)&&!ReachWants(S,Deaf)&&!ReachWants(S,Busy)&&!ReachWants(S,Near)&&!ReachWants(S,Day)&&!ReachWants(S,Early),
   TEXT("a ring of cattle made tonight is told of to a player under a roof or at SARO with a CB or the walkie, not at the wheel, not deaf, not busy, not near it, not another night"));
  bool bKinds=true;FString Bad;
  for(const TCHAR* Kind:{TEXT("cattle"),TEXT("rv"),TEXT("carcass"),TEXT("houselit"),TEXT("cinema"),TEXT("cairnring"),TEXT("deadbirds")})
  {
   FSite T=S;T.Kind=Kind;
   const EReach K=ReachKindOf(Kind);
   const FString Said=ReachLine(K,TEXT("the west wash"),false),Passed=ReachLine(K,TEXT("the west wash"),true);
   const bool bOne=K!=EReach::No&&ReachWants(T,In)&&*ReachEventOf(K)&&!Said.IsEmpty()&&!Passed.IsEmpty()&&Hap::Clean(Said)&&Hap::Clean(Passed)&&!Hap::Concluding(Said)&&!Hap::Concluding(Passed)&&Said.Contains(TEXT("west wash"))==(K!=EReach::Cinema)
    &&S47Hap::SiteKindOf(ReachEventOf(K))==FString(Kind);
   if(!bOne)Bad+=FString(Kind)+TEXT(" ");
   bKinds&=bOne;
  }
  Check(bKinds,TEXT("each of the seven lasting things has its word on the CB and its word for Dale, a clean one, and an event of its own ")+Bad);
  bool bHeard=true;
  FSite R;R.Kind=TEXT("rv");R.Night=6;R.Serial=4;R.bHeard=true;FSite C=S;C.bKnown=true;FSite Found=S;Found.bFound=true;
  bHeard=!ReachWants(R,In)&&!ReachWants(C,In)&&!ReachWants(Found,In);
  Check(bHeard,TEXT("what has been heard of, or found, is not told of twice"));
  // told: the site is known, its place goes on the map as heard of, and it is noticed on the radio
  FS47Happenings A(nullptr);A.Begin(nullptr);
  FSite Ring=S;Ring.Place=TEXT("");A.Sites.Add(Ring);FSite Camper;Camper.Kind=TEXT("rv");Camper.Night=6;Camper.Serial=9;Camper.Title=TEXT("the pullout");A.Sites.Add(Camper);
  A.ReachTold(3);A.ReachTold(9);
  // (no session without a game: ReachTold keeps to what it can do, and does nothing without one)
  Check(A.Sites.Num()==2&&!A.Sites[0].bFound,TEXT("telling it without a game changes nothing out there"));
  A.Stop();
 }
 // Gap 2: every small sound of the audit is a trace id, and the roof and the car are among them
 {
  bool bAll=true;FString Bad;
  for(const TCHAR* Id:{TEXT("roof_steps"),TEXT("fence_tap"),TEXT("antenna_creak"),TEXT("rack_click"),TEXT("printer_line"),TEXT("phone_one_ring"),TEXT("radio_crackle"),TEXT("service_door_open"),TEXT("night_hush"),TEXT("roof_tick"),TEXT("empty_car")})
  {
   FString L,W,Lb;FloorTraceWords(Id,TEXT("SARO"),TEXT("at SARO"),TEXT("03:12"),L,W,Lb);
   const bool bOne=IsSmallTraceId(Id)&&!L.IsEmpty()&&!W.IsEmpty()&&L.Contains(TEXT("03:12"))&&L.Contains(TEXT("SARO"))&&Lb.EndsWith(TEXT("03:12"))&&!W.StartsWith(TEXT("Something outside"))&&Hap::Clean(L);
   if(!bOne)Bad+=FString(Id)+TEXT(" ");
   bAll&=bOne;
  }
  Check(bAll&&!IsSmallTraceId(TEXT("dogs_hush")),TEXT("each of the eleven small sounds has a line for the notebook, a word for the map's pencil and a place ")+Bad);
 }
 // Gap 3: the floor offers the swing and the bay door to a player in Caliche's street; the motel keeps what it had
 {
  const TArray<FString> Town=FloorOrder(Hap::NeedTown|Hap::NeedFoot,false,47,12,false,false);
  Check(Town.Contains(TEXT("school_swing"))&&Town.Contains(TEXT("bay_door")),TEXT("the 02:00 floor offers the swing and the bay door to a player in town"));
  Cv->Set(0,ECVF_SetByCode);
  const TArray<FString> Off=FloorOrder(Hap::NeedTown|Hap::NeedFoot,false,47,12,false,false);
  Cv->Set(1,ECVF_SetByCode);
  Check(!Off.Contains(TEXT("school_swing"))&&Off.Contains(TEXT("bay_door")),TEXT("with s47.m1.Reach 0 the floor is as it was"));
 }
 // Gap 6: humour's hours by kind
 {
  Check(HumorHourFits(TEXT("singer"),22.5)&&HumorHourFits(TEXT("car"),23.)&&!HumorHourFits(TEXT("pump"),23.)&&!HumorHourFits(TEXT("crossing"),25.)&&HumorHourFits(TEXT("pump"),29.2)&&HumorHourFits(TEXT("crossing"),29.5)&&!HumorHourFits(TEXT("singer"),21.),
   TEXT("the singer and the car from ten at night, the pump and the crossing only from five, nothing before ten"));
  Check(IsNightFinding(TEXT("humor_car_d8"))&&IsNightFinding(TEXT("humor_singer_d8"))&&IsNightFinding(TEXT("humor_crossing_d8"))&&IsNightFinding(TEXT("humor_pump_d8"))&&IsNightFinding(TEXT("am_caller_d3"))
   &&NightFindingKind(TEXT("humor_singer_d8"))==TEXT("humor_singer")&&NightFindingKind(TEXT("am_caller_d3"))==TEXT("am_caller"),
   TEXT("humour's notes and the AM caller's are night findings, each of its own kind"));
 }
 // Gap 7: the caller's record is one line with the minute, where it was heard and what she said
 {
  const FString R=AmCallerRecord(TEXT("22:40"),TEXT("green lights came down out by the old mine"),true);
  Check(R.Contains(TEXT("22:40"))&&R.Contains(TEXT("Dale"))&&R.Contains(TEXT("old mine"))&&Hap::Clean(R.Replace(TEXT("Dale"),TEXT("")))&&!Hap::Concluding(R),TEXT("the AM caller's record names the minute, the walkie and what she said"));
 }
 // M1-POWERFELT-20261122: the sag runs dip, recovery, deeper dip, then the cut, in 1.2 s, and the toast waits behind it
 {
  Check(S47M1::PowerSagStage(0.)==0&&S47M1::PowerSagStage(.5)==1&&S47M1::PowerSagStage(.9)==2&&S47M1::PowerSagStage(1.2)==3&&S47M1::PowerSagStage(5.)==3,TEXT("the power sag is dip, recovery, deeper dip and then the cut, 1.2 s in all"));
  Check(S47M1::PowerToastDelay>1.2,TEXT("the power cut's toast comes after the cut"));
 }
 if(Cv)Cv->Set(Was,ECVF_SetByCode);
 return OK;
}
