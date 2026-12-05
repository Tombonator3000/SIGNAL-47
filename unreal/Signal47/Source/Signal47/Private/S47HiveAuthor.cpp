// HIVE-AUTHOR-20261203: see the header.
#include "S47HiveAuthor.h"
#include "S47Cryptid.h"
#include "HAL/IConsoleManager.h"
#include "S47AlienAgenda.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47Crosstalk.h"
#include "S47Dread30.h"
#include "S47EarlyJN.h"
#include "S47DreadHaunt.h"
#include "S47EventPlaces.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformJobs.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47OrbAscent.h"
#include "S47Rumble.h"
#include "S47SaroSave.h"
#include "S47StrikeField.h"
#include "S47UfoPresentation.h"
#include "S47Walker.h"
#include "S47WeekCase.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47WeekCasePost.h"
#include "S47World.h"
#if __has_include("S47UfoClose.h")
#include "S47UfoClose.h"
#define S47_HAS_UFOCLOSE 1
#else
#define S47_HAS_UFOCLOSE 0
#endif
#if __has_include("S47UfoTropes.h")
#include "S47UfoTropes.h"
#define S47_HAS_UFOTROPES 1
#else
#define S47_HAS_UFOTROPES 0
#endif
#include "S47HiveMark.h"
#include "S47HiveLures.h"
#include "S47LightAct.h"
#include "S47LoudSlots.h"
#include "S47NightTally.h"
#include "S47NightShape.h"

namespace S47HiveAuthorLocal
{
 using namespace S47HiveCore;
 using S47HiveAuthor::FBook;
 TAutoConsoleVariable<int32> AuCvAuthor(TEXT("s47.hive.Author"),1,TEXT("HIVE-AUTHOR-20261203 (Tom 2 Dec: «Hive må være hjernen»): 1 with s47.alien.Hive the hive authors the night: the dread ledger fires only the signature beats tonight's plan lists (by its tactic: watching wants the station's wrongness, drawing out the lure and what happens while you are away, testing the field; by its mood and what worked on this player), within the ledger's own caps, barred nights and rhythm; the glimpses, the tall one at the PC screen, the cow lift and the dusk lights' night are opened or closed by the plan; what the player did after each beat (followed, photographed, fled, hid, ignored) is learned. 0: as before (the ledger and the draws on their own)."));
 TAutoConsoleVariable<int32> AuCvHook(TEXT("s47.hive.LureHook"),1,TEXT("HIVE-AUTHOR-20261203 (aliens-horror E4.1): 1 the hive's lure always leads to an act chosen by the week (week 2 a low land act, week 3 the site visit or the light over the truck, week 4 the waiting landing or the light; near contact never before 22:00 or night 5; every gate as ever) and, caught or followed, that act comes as a planned beat would; no lures from night 28. 0: as before (the lure's act is the plan's last, if it is out on the land)."));
 TAutoConsoleVariable<int32> AuCvAway(TEXT("s47.hive.LureAway"),1,TEXT("HIVE-AUTHOR-20261203 (E4.2): 1 a lure followed out in weeks 2-4 puts the station's wrongness (the night operator, the empty chair, the wrong call, the dishes, the lights) first on tonight's dread list: something visits SARO while you were drawn away. Needs s47.hive.Author. 0: as before."));
 TAutoConsoleVariable<int32> AuCvMask(TEXT("s47.signal.LureMask"),1,TEXT("HIVE-AUTHOR-20261203 (E4.3): 1 from week 3 the lure keys like the act it leads to (the too-regular beat is gone), and once in week 4 a real act keys as a lure. 0: as before (the lure always the clean regular beat)."));
 TAutoConsoleVariable<int32> AuCvLearn(TEXT("s47.hive.LureLearn"),1,TEXT("HIVE-AUTHOR-20261203 (E4.4): 1 the hive learns which bait bites per pattern and per place (land, road, town) and chooses the lure's act by it; from week 3 the lure points at the player's habit spot when one is known (S47DreadHaunt's cells, read only). 0: as before."));
 TAutoConsoleVariable<int32> AuCvHook2(TEXT("s47.signal.LureHook2"),1,TEXT("HIVE-AUTHOR-20261203 (E4.5): 1 in weeks 3-4, arrived where a lure pointed and its act has not come after 3 to 6 minutes of the clock: the night hushes and a craft passes over the place, silent, then the whoosh and the boom (CE1, no danger), and its marks are left; at most once a week. 0: as before."));
 TAutoConsoleVariable<int32> AuCvAnswer(TEXT("s47.hive.AnswerBack"),1,TEXT("HIVE-AUTHOR-20261203 (D3, E4.6): 1 a CE5 answer (the take sent back out, the lamp or the walkie on channel 3 at their lights) brings the next lure, within a week, to the bearing the player answered from; in week 4 to SARO itself (the craft over the yard). 0: as before (the answer only moves the hive's numbers)."));
 TAutoConsoleVariable<int32> AuCvLight(TEXT("s47.hive.LightReports"),1,TEXT("N-58: 1 when the light at the mesa notch on night 10 is seen or glimpsed (the gaze record), a foreign row in the OPS console log, whenever found, says the light logged the player: the minute it was seen and the bearing from SARO to where the player stood. Missed: no row. 0: nothing is written."));
 TAutoConsoleVariable<int32> AuCvYou(TEXT("s47.hive.OpsYou"),1,TEXT("N-43: 1 in week 4 the foreign OPS line's bearing is from SARO to where the player stood on the row's own hour if that hour has passed, otherwise where the player is now (000 at SARO, never 47), not ---. 0: as before (the bearing only while the player is out, else ---)."));
 TAutoConsoleVariable<int32> AuCvOps(TEXT("s47.hive.LureOps"),1,TEXT("HIVE-AUTHOR-20261203 (Tom 2 Dec: does the signal come to a player who only works the OPS PC?): 1 from week 2 a carrier on the air leaves one dry, unexplained line in the OPS console log, caught or not (RX UNSCHED  CARRIER f MHz  BRG d), at most three a night. 0: nothing in the log."));
 TAutoConsoleVariable<int32> AuCvFake(TEXT("s47.hive.FakeJob"),1,TEXT("HIVE-AUTHOR-20261203: 1 once a game, on a night of week 3 or 4 that is not a big night, a week case's night or a quiet night, the hive's lure is an ordinary-looking job card on OPS / DAILY WORK (one wrong detail: tomorrow's day in its id, an issue time still to come, no sign-off); taking it circles the lure's place on the map, and driving out leads into the lure's hook. Never in weeks 1-2. 0: none."));
 TAutoConsoleVariable<int32> AuCvWired(TEXT("s47.hive.Wired"),1,TEXT("HIVE-MARK-20261203 (TOTAL-PAKKE.md 4.2, W1, W2, W8): 1 the author's plan reaches the other branches' parts: tonight's trope is wanted at planning time and times itself (one of the five pointers a night, the others held back), the lure place is pinned where an answer pointed (the receiver's pencil line and the lure's circle the same place), the yard's lamps dying is a Hive beat of drawing out, working the land and testing, and the planned dead air comes half a minute to a minute and a half before a planned act. 0: as before."));
 TAutoConsoleVariable<int32> AuCvCryptid(TEXT("s47.hive.CryptidQuiet"),1,TEXT("HIVE-NEXT-20261203 (TOTAL-PAKKE.md 7.3, 7.5; with s47.cryptid.Quiet): 1 on a night of weeks 2-3 when a cryptid's body is out on the land by its own night rule (Red Hill, the grade, the pump), the Hive goes quiet: a calm night's plan, no lure, no close craft, no job card, no answer's lure, the five pointers held. Week 4 and after: it keeps off the cryptid's place only, as before. 0: as before."));
 int32 AuForce=-1; // the self-test's hold: every switch at this value

 FBook AuBook;
 uint32 AuVer=1;
 bool AubAnswerPending=false;
 S47HiveAuthor::FCloseCraft AuCloseCraft=nullptr;
#if S47_HAS_UFOTROPES
 // HIVE-MARK-20261203 (W1): the adapter to S47UfoTropes. Want says HiveSays(kind, night, 1) and lets the trope time itself (its start
 // hour, its budget, Tom's gates); Start (past the roll, now) is only for a replan in the night, never the 08:00 plan.
 S47HiveAuthor::FTropeCall AuTropeWant=&S47UfoTropes::HiveWant,AuTropeStart=&S47UfoTropes::HiveStart;
#else
 S47HiveAuthor::FTropeCall AuTropeWant=nullptr,AuTropeStart=nullptr;
#endif
 bool AubTropesSet=false; // SetTropes called (a test, a merge): the old path may use them with s47.hive.Wired 0
 bool AuCraftWired()
 {
#if S47_HAS_UFOCLOSE
  return S47UfoClose::HiveWiredOn();
#else
  return false;
#endif
 }
 int32 AuCraftQuota(int32 Night)
 {
#if S47_HAS_UFOCLOSE
  return S47UfoClose::WeeklyQuota(Night);
#else
  return Night>=8&&Night<=30?FMath::Clamp((Night>=22?4:(Night-1)/7+1)-1,0,3):0;
#endif
 }
 bool AuCallCraft(int32 Night,double Hour)
 {
  if(AuCloseCraft)return AuCloseCraft(Night,Hour);
#if S47_HAS_UFOCLOSE
  return S47UfoClose::PlanCraft(Night,Hour);
#else
  return false; // TODO(close craft): S47UfoClose::PlanCraft(Night, Hour) once claude/ufo-close-20261203 is merged (wired by __has_include)
#endif
 }
 // what came tonight (the hook acts' outcomes, LureHook2's wait)
 int32 AuShownNight=0;TSet<FName> AuShown;
 // the dread watches: a beat that came, and what the player did after it
 struct FAuthorDreadWatch{int32 Row=-1,Night=0;double Until=0;int32 Photos0=0,Invest0=0,Answers0=0;bool bInside0=false,bDriving0=false,bLit0=false,bStarted=false;};
 TArray<FAuthorDreadWatch> AuthorWatches;
 constexpr double AuthorWatchSeconds=1800.;
 int32 AuCraftSaid=0;
 int32 AuTropeSaid=0;            // HIVE-MARK-20261203: tonight's trope said again after a Continue (the tropes' book is not saved)
 int32 AuCameNight=0,AuCame=-1;  // HIVE-MARK-20261203 (W3): crafts that really came this week before tonight (S47UfoClose's findings)
 int32 AuClosedNight=0;uint8 AuClosedSaid=0;
 // the craft over the lure's site
 TUniquePtr<FS47UfoPresentation> AuCraft;TUniquePtr<FS47OrbAscent> AuWhoosh;
 double AuPassT=-1;FVector AuPassAt=FVector::ZeroVector,AuPassDir=FVector(1,0,0);uint32 AuPassSeed=0;
 constexpr double AuPassSecs=11.;
 // the player's habit spot (road-local), once a night
 int32 AuHabitNight=0;bool AubHabit=false;FVector2D AuHabit=FVector2D::ZeroVector;
 // LOUD-SLOTS-20261203 (review C): tonight's granted cryptid slot (s47.cryptid.Arc 1), given back when the player never came near it
 int32 AuCryptidNight=0;FString AuCryptidWho;bool AubCryptidMet=false;

 bool AuSw(const TAutoConsoleVariable<int32>& V){return AuForce>=0?AuForce!=0:V.GetValueOnGameThread()!=0;}
 int32 AuBits(uint16 M){int32 N=0;for(;M;M&=uint16(M-1))++N;return N;}
 int32 AuFind(const TArray<FAct>& A,const TCHAR* Id){for(int32 I=0;I<A.Num();++I)if(SameId(A[I].Id,Id))return I;return -1;}
 int32 AuFindIn(const FAct* A,int32 N,const TCHAR* Id){for(int32 I=0;I<N;++I)if(SameId(A[I].Id,Id))return I;return -1;}
 int32 AuWeekOf(int32 Night){return Night<=0?0:Night>30?0:Night>=22?4:(Night-1)/7+1;}
 void AuJournal(const S47J::FObj& O){S47Hive::Journal(S47J::Write(O));}
 bool AuForced();
}

// (no file-scope using: the unity build puts other files' locals beside these; the author's own namespace sees them)
namespace S47HiveAuthor { using namespace S47HiveAuthorLocal; }

bool S47HiveAuthorLocal::AuForced(){return AuBook.bHookForced&&(S47HiveAuthor::AnswerBackOn()||S47HiveAuthor::FakeJobOn()||S47HiveAuthor::RetreatDebtOn());} // (RETREAT-DEBT-20261203: the debt's lure)

bool S47HiveAuthor::AuthorOn(){return AuSw(AuCvAuthor)&&S47Hive::On();}
bool S47HiveAuthor::LureHookOn(){return AuSw(AuCvHook)&&S47Hive::On();}
bool S47HiveAuthor::LureAwayOn(){return AuSw(AuCvAway)&&AuthorOn();}
bool S47HiveAuthor::LureMaskOn(){return AuSw(AuCvMask)&&S47Hive::On();}
bool S47HiveAuthor::LureLearnOn(){return AuSw(AuCvLearn)&&S47Hive::On();}
bool S47HiveAuthor::LureHook2On(){return AuSw(AuCvHook2)&&S47Hive::On();}
bool S47HiveAuthor::AnswerBackOn(){return AuSw(AuCvAnswer)&&S47Hive::On();}
bool S47HiveAuthor::LureOpsOn(){return AuSw(AuCvOps)&&S47Hive::On();}
bool S47HiveAuthor::FakeJobOn(){return AuSw(AuCvFake)&&S47Hive::On();}
bool S47HiveAuthor::CryptidQuietOn(){return AuSw(AuCvCryptid)&&S47Hive::On()&&S47Cryptid::On()&&S47Cryptid::ArcOn();} // (only with the Arc: its two nights)
bool S47HiveAuthor::CryptidNightOf(int32 Seed,int32 Night,const TCHAR** OutWho)
{
 if(Night<8||Night>CryptidQuietLast)return false;
 bool Fixed[MaxActs]={};
 S47Hive::FixedOn(Seed,Night,Fixed);
 for(const TCHAR* Who:{TEXT("redhill"),TEXT("grade"),TEXT("pump")})
 {
  const int32 I=S47Hive::Find(FName(Who));
  if(I>=0&&I<MaxActs&&Fixed[I]){if(OutWho)*OutWho=Who;return true;}
 }
 return false;
}
bool S47HiveAuthor::CryptidNight(int32 Seed,int32 Night){return CryptidQuietOn()&&CryptidNightOf(Seed,Night);}
int32 S47HiveAuthor::CryptidAhead(int32 Seed,int32 Night,int32 WeekEnd,bool bPure)
{
 if(!bPure&&!CryptidQuietOn())return 0;
 int32 N=0;
 for(int32 Ahead=Night+1;Ahead<=FMath::Min(WeekEnd,CryptidQuietLast);++Ahead)if(CryptidNightOf(Seed,Ahead))++N;
 return N;
}
bool S47HiveAuthor::WiredOn(){return AuSw(AuCvWired)&&S47Hive::On();}

void S47HiveAuthor::Reset(FBook& B)
{
 B=FBook();
 for(int32 I=0;I<DreadN;++I)B.DreadReact[I]=.5f;
 for(int32 P=0;P<PatternN;++P)for(int32 L=0;L<PlaceN;++L)B.LureReact[P][L]=.5f;
}

// ---------------------------------------------------------------- pure: the ledger's list

int32 S47HiveAuthor::DreadRow(const TCHAR* Beat)
{
 if(!Beat)return -1;
 const FString B(Beat);
 for(int32 I=0;I<DreadN;++I)if(B.Equals(DreadNotes[I].Beat,ESearchCase::IgnoreCase))return I;
 return -1;
}
int32 S47HiveAuthor::DreadRowOf(FName Beat)
{
 static const TArray<FName> Names=[]{TArray<FName> Out;for(int32 I=0;I<DreadN;++I)Out.Add(FName(DreadNotes[I].Beat));return Out;}();
 return Names.IndexOfByKey(Beat);
}
bool S47HiveAuthor::DreadPlan(const FMind& M,const FBook& B,int32 Night,bool bLuredAway,bool bLearn,uint16& OutMask,float* OutRank)
{
 OutMask=0;
 const FPlan& P=M.Plan;
 if(Night<=0||P.Night!=Night||P.Phase>=PhaseGone||P.Tactic>=TacticN)return false;
 uint16 Mask=DreadTactic[P.Tactic];
 float Rank[DreadN];
 for(int32 I=0;I<DreadN;++I)
 {
  const FDreadNote& D=DreadNotes[I];
  float Fit=.08f;
  for(int32 Bt=0;Bt<7;++Bt)if(D.Intents&(1<<Bt))Fit=Max2(Fit,Goals[P.Phase][Bt]);
  float R=(((Mask>>I)&1)?1.f:0.f)+.3f*Fit+.25f*Roll(M.Seed,Night,0x44524400u+uint32(I));
  if(bLearn&&B.DreadTrials[I]>=LearnFrom)
  {
   R+=.5f*(B.DreadReact[I]-.5f);
   if(B.DreadReact[I]>=ReactsAt)Mask|=uint16(1u<<I); // it worked on this player: written in again
  }
  Rank[I]=R;
 }
 // what this player ignores is let go (never under two beats)
 if(bLearn)for(int32 I=0;I<DreadN;++I)if(((Mask>>I)&1)&&B.DreadTrials[I]>=LearnFrom&&B.DreadReact[I]<=IgnoresAt&&AuBits(Mask)>2)Mask&=uint16(~(1u<<I));
 // the mood: a cautious mind keeps off its heaviest, a bold one adds the best of the rest
 if(P.Mood==MCautious&&AuBits(Mask)>2)
 {
  int32 Drop=-1;
  for(int32 I=0;I<DreadN;++I)if((Mask>>I)&1)if(Drop<0||DreadNotes[I].Tier>DreadNotes[Drop].Tier||(DreadNotes[I].Tier==DreadNotes[Drop].Tier&&Rank[I]<Rank[Drop]))Drop=I;
  if(Drop>=0)Mask&=uint16(~(1u<<Drop));
 }
 else if(P.Mood==MBold)
 {
  int32 Add=-1;
  for(int32 I=0;I<DreadN;++I)if(!((Mask>>I)&1)&&(Add<0||Rank[I]>Rank[Add]))Add=I;
  if(Add>=0)Mask|=uint16(1u<<Add);
 }
 // drawn away: the station is open to them tonight, its wrongness first
 if(bLuredAway)for(int32 I=0;I<DreadN;++I)if(DreadNotes[I].bSaroWrong){Mask|=uint16(1u<<I);Rank[I]+=2.f;}
 OutMask=Mask;
 if(OutRank)for(int32 I=0;I<DreadN;++I)OutRank[I]=Rank[I];
 return true;
}
bool S47HiveAuthor::NoteDread(FBook& B,int32 Row,float Score)
{
 if(Row<0||Row>=DreadN)return false;
 const float S=Clamp01(Score);
 const uint8 Was=B.DreadTrials[Row]>=LearnFrom?(B.DreadReact[Row]<=IgnoresAt?1:B.DreadReact[Row]>=ReactsAt?2:0):0;
 B.DreadReact[Row]=B.DreadTrials[Row]==0?S:B.DreadReact[Row]+LearnRate*(S-B.DreadReact[Row]);
 if(B.DreadTrials[Row]<250)++B.DreadTrials[Row];
 const uint8 Is=B.DreadTrials[Row]>=LearnFrom?(B.DreadReact[Row]<=IgnoresAt?1:B.DreadReact[Row]>=ReactsAt?2:0):0;
 return Is!=Was;
}
float S47HiveAuthor::OutcomeScore(const TCHAR* Word)
{
 const FString W(Word?Word:TEXT(""));
 return W==TEXT("photographed")?1.f:W==TEXT("followed")?.9f:W==TEXT("fled")?.8f:W==TEXT("hid")?.6f:0.f;
}

// ---------------------------------------------------------------- pure: the draws

const TCHAR* S47HiveAuthor::DrawName(uint8 Draw)
{
 switch(Draw){case DGlimpse:return TEXT("glimpse");case DScreenTall:return TEXT("screen_tall");case DCowLift:return TEXT("cow_lift");case DDuskOrb:return TEXT("dusk_orb");default:return TEXT("?");}
}
bool S47HiveAuthor::DrawOpen(uint8 Draw,const FPlan& P,int32 Seed,int32 Night)
{
 if(Night<=0||P.Night!=Night||P.Phase>=PhaseGone||P.Tactic>=TacticN)return true; // no plan: as before
 const float R=Roll(Seed,Night,0x44525700u+uint32(Draw));
 switch(Draw)
 {
 case DGlimpse: // one standing at the edge of the view: not while they cover their tracks; a cautious mind half the nights
  if(P.Tactic==TCoverTracks)return false;
  return P.Mood!=MCautious||R<.5f;
 case DScreenTall: // the station's own: watching it, working it, testing the operator, taking what is kept there
  return P.Tactic==TWorkStation||P.Tactic==TTestOperator||P.Tactic==TTakeKept||(P.Tactic==TWatchFar&&P.Mood!=MCautious);
 case DCowLift: // a sample: working the land, testing, drawing out, or any night of the sampling week but one of covering tracks
  return P.Tactic==TWorkLand||P.Tactic==TTestOperator||P.Tactic==TDrawOut||(P.Phase==1&&P.Tactic!=TCoverTracks);
 case DDuskOrb: // the eyes: not while they cover their tracks or take what is kept
  return P.Tactic!=TCoverTracks&&P.Tactic!=TTakeKept;
 default:return true;
 }
}

// ---------------------------------------------------------------- pure: the lure

uint8 S47HiveAuthor::PlaceOf(uint8 Where)
{
 if(Where&WRoad)return PRoad;
 if((Where&WTown)&&!(Where&WLand))return PTown;
 return PLand;
}
float S47HiveAuthor::LureWeight(const FBook& B,uint8 Pattern,uint8 Place)
{
 if(Pattern>=PatternN||Place>=PlaceN||B.LureTrials[Pattern][Place]==0)return 1.f;
 const float K=Min2(1.f,float(B.LureTrials[Pattern][Place])/float(LearnFrom));
 return ClampF(1.f+K*(B.LureReact[Pattern][Place]-.5f),.5f,1.5f);
}
void S47HiveAuthor::NoteLure(FBook& B,uint8 Pattern,uint8 Place,float Score)
{
 if(Pattern>=PatternN||Place>=PlaceN)return;
 const float S=Clamp01(Score);
 float& R=B.LureReact[Pattern][Place];uint8& T=B.LureTrials[Pattern][Place];
 R=T==0?S:R+LearnRate*(S-R);
 if(T<250)++T;
}
int32 S47HiveAuthor::HookAct(const FAct* A,int32 N,const FMind& M,const FBook& B,int32 Night,bool bLearn,int32 Prefer)
{
 const FPlan& P=M.Plan;
 if(!A||N<=0||P.Night!=Night||P.Phase<1||P.Phase>=PhaseGone)return -1;
 struct FPick{const TCHAR* Id;float W;};
 static const FPick Week2[]={{TEXT("farm_lights"),1.f},{TEXT("landing_trace"),1.f},{TEXT("cattle_ring"),1.f},{TEXT("carcass"),.8f},{TEXT("truck_tracks"),.8f},{TEXT("cairn_stones"),.8f}};
 static const FPick Week3[]={{TEXT("site_visit"),1.f},{TEXT("car_light"),1.f},{TEXT("field_visit"),.6f},{TEXT("highway_ufo"),.6f}};
 static const FPick Week4[]={{TEXT("landing"),1.2f},{TEXT("car_light"),1.f}};
 const FPick* List=P.Phase==1?Week2:P.Phase==2?Week3:Week4;
 const int32 Count=P.Phase==1?UE_ARRAY_COUNT(Week2):P.Phase==2?UE_ARRAY_COUNT(Week3):UE_ARRAY_COUNT(Week4);
 int32 Best=-1;float Top=0;
 for(int32 K=0;K<Count;++K)
 {
  const int32 I=AuFindIn(A,N,List[K].Id);
  if(I<0)continue;
  const FAct& X=A[I];
  if(!X.bCrew||Night<X.FromNight||(X.ToNight>0&&Night>X.ToNight)||(X.Tier>=3&&Night<5)||!(X.Where&(WLand|WRoad)))continue;
  if(Prefer>=0&&I==Prefer)return I; // RETREAT-DEBT-20261203: the act the player avoided, one of the week's and fitting tonight
  float W=List[K].W*(.6f+.8f*Roll(M.Seed,Night,0x484f4f4bu+uint32(I)*13u));
  if(bLearn)W*=LureWeight(B,PatternOf(X.Intents,P.Phase),PlaceOf(X.Where));
  W*=(X.Where&WRoad)?.7f+.6f*M.Mem.Away:.7f+.6f*(1.f-M.Mem.AtSaro*.5f); // where this player is more often out
  if(W>Top){Top=W;Best=I;}
 }
 return Best;
}
void S47HiveAuthor::HookLure(FEmission& E,const FAct* A,int32 N,int32 Act,int32 Night)
{
 if(!A||Act<0||Act>=N)return;
 const FAct& X=A[Act];
 E.Act=int16(Act);E.Tier=X.Tier;
 float Due=E.ActH;
 if(X.HourFrom>=0&&X.HourFrom<=26.5f&&X.HourFrom>Due)Due=X.HourFrom+.25f; // its own hours
 if(X.Tier>=3||X.Level==LDanger)Due=Max2(Due,22.25f);                    // Tom 17 Nov: near contact never before 22:00
 (void)Night;
 E.ActH=Due;
}
S47HiveCore::FEmission S47HiveAuthor::MakeLure(const FMind& M)
{
 const FPlan& P=M.Plan;
 FEmission E;
 E.Night=P.Night;E.Slot=int16(MaxPlan);E.bLure=true;E.Pattern=EPLure;E.Heard=P.EmitHeard[MaxPlan];
 E.StartH=20.f+3.f*Roll(M.Seed,P.Night,0x4c555245u);E.EndH=E.StartH+.6f+.6f*Roll(M.Seed,P.Night,0x4c555246u);E.ActH=E.EndH+.5f;
 E.Strength=ClampF(EmitStrength[P.Phase<4?P.Phase:3]+.2f,.05f,1.f);
 E.bBearing=P.Phase>=EmitBearingFromPhase;
 E.Dir=Roll(M.Seed,P.Night,0x4c555247u);E.Far=Roll(M.Seed,P.Night,0x4c555248u);
 return E;
}

// ---------------------------------------------------------------- pure: the mask, the answer, the card, the line, the pass

uint8 S47HiveAuthor::MaskedPattern(bool bOn,int32 Week,uint8 Pattern,bool bLure,uint8 HookIntents,uint8 Phase)
{
 if(!bOn||!bLure||Week<3)return Pattern;
 uint8 P=PatternOf(HookIntents,Phase);
 if(P==EPLure)P=(HookIntents&ISample)?uint8(EPSample):(HookIntents&IRetrieve)?uint8(EPRetrieve):uint8(EPSurvey);
 return P;
}
int32 S47HiveAuthor::MaskLieNight(int32 Seed){return 22+int32(Roll(Seed,0,0x4d41534bu)*5.f)%5;}
bool S47HiveAuthor::KeysAsLure(const FS47HiveEmission& E){return (E.bLure&&!E.bMasked)||E.bMaskLie;}
bool S47HiveAuthor::AnswerAims(bool bOn,int32 Night,int32 AnswerNight,int32 AnswerUsed)
{
 if(!bOn||AnswerNight<=0||Night<=AnswerNight||Night-AnswerNight>7)return false;
 return AnswerUsed<=AnswerNight||AnswerUsed==Night; // once: the first lure night after it (and all of that night)
}
int32 S47HiveAuthor::FakeJobFirst(int32 Seed){return 15+int32(Roll(Seed,0,0x46414b45u)*12.f)%12;}
bool S47HiveAuthor::FakeJobMay(bool bOn,int32 Night,bool bDone,int32 FirstNight,bool bBarred)
{
 return bOn&&!bDone&&Night>=15&&Night<=27&&Night>=FirstNight&&!bBarred;
}
FString S47HiveAuthor::FakeJobId(int32 Day,int32 Cards){return FString::Printf(TEXT("FF-D%04d-J%d"),FMath::Max(1,Day)+1,FMath::Clamp(Cards,0,8)+11);} // DAY-WORK-WEEKS-20261203: J11 up, past a real day's J1-J9
namespace S47HiveAuthorLocal
{
 int32 AuWhole(double Deg){int32 W=FMath::RoundToInt(FMath::Fmod(FMath::Fmod(Deg,360.)+360.,360.))%360;if(W%100==47)W=(W+1)%360;return W;} // (as CROSSTALK writes a bearing)
}
int32 S47HiveAuthor::OpsYouWhole(double Deg){return S47HiveAuthorLocal::AuWhole(Deg);}
bool S47HiveAuthor::LightReportOn(){return AuSw(AuCvLight)&&S47Hive::On();}
bool S47HiveAuthor::LightReportFor(S47Gaze::EVerdict V,int32 Night,double ClockSec,bool bPlace,double X,double Z,FString& OutLine)
{
 if(V==S47Gaze::EVerdict::Missed||Night!=10||!FMath::IsFinite(ClockSec))return false;
 double Deg=0.,M=0.;
 const bool bBrg=bPlace&&OpsYouBearing(true,X,Z,Deg,M); // (no place known: BRG ---)
 const double C=FMath::Fmod(FMath::Fmod(ClockSec,86400.)+86400.,86400.);
 const int32 H=int32(C/3600.)%24;int32 Mi=int32(C/60.)%60;
 if(Mi==47)Mi=48; // (no clock shows :47)
 OutLine=FString::Printf(TEXT("SUBJECT LOGGED  %02d:%02d  BRG %s  HELD"),H,Mi,*(bBrg?FString::Printf(TEXT("%03d"),AuWhole(Deg)):FString(TEXT("---"))));
 return true;
}
bool S47HiveAuthor::OpsYouOn(){return AuSw(AuCvYou)&&S47Hive::On();}
namespace S47HiveAuthorLocal
{
 struct FYouSlot{int32 Night=-1;double X=0,Z=0;};
 FYouSlot YouRing[24];
}
void S47HiveAuthor::OpsYouNote(int32 Night,double Clock,double X,double Z)
{
 if(!FMath::IsFinite(Clock)||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return;
 S47HiveAuthorLocal::FYouSlot& S=S47HiveAuthorLocal::YouRing[FMath::Clamp(int32(FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.),0,23)];
 S.Night=Night;S.X=X;S.Z=Z;
}
bool S47HiveAuthor::OpsYouAt(int32 Night,double Clock,double& OutX,double& OutZ)
{
 if(!FMath::IsFinite(Clock))return false;
 const S47HiveAuthorLocal::FYouSlot& S=S47HiveAuthorLocal::YouRing[FMath::Clamp(int32(FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.),0,23)];
 if(S.Night!=Night)return false;
 OutX=S.X;OutZ=S.Z;return true;
}
bool S47HiveAuthor::OpsYouBearing(bool bOn,double X,double Z,double& OutDeg,double& OutMetres)
{
 if(!bOn||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return false;
 const double Dx=X-S47StrikeField::SaroX,Dz=Z-S47StrikeField::SaroZ;
 OutMetres=FMath::Sqrt(Dx*Dx+Dz*Dz);
 OutDeg=OutMetres<150.?0.:FS47Places::AzimuthOf(S47StrikeField::SaroX,S47StrikeField::SaroZ,X,Z); // (at SARO: 000)
 return true;
}
FString S47HiveAuthor::FakeJobSource(double BearingDeg,double Metres)
{
 return FString::Printf(TEXT("FIELD CHECK / BRG %03d %.1f KM"),AuWhole(BearingDeg),FMath::Clamp(Metres,0.,99000.)/1000.);
}
FString S47HiveAuthor::FakeJobPage(int32 Day,int32 Cards,double BearingDeg,double Metres,const FString& IssuedClock)
{
 return FString::Printf(TEXT("SARO OPS / DAILY WORK\nJOB %s / FIELD CHECK\nCARRIER LOGGED OFF THE CARD. CONFIRM AT THE SOURCE.\nBEARING %03d FROM SARO, %.1f KM.\nDRIVE OUT, LISTEN, NOTE THE TIME.\nISSUED %s\nSIGNED ---"),
  *FakeJobId(Day,Cards),AuWhole(BearingDeg),FMath::Clamp(Metres,0.,99000.)/1000.,*IssuedClock);
}
FString S47HiveAuthor::OpsLine(double Mhz,bool bBearing,double Deg)
{
 const double F=FMath::IsFinite(Mhz)?Mhz:0.;
 return bBearing?FString::Printf(TEXT("RX UNSCHED  CARRIER %.2f MHz  BRG %03d"),F,AuWhole(Deg)):FString::Printf(TEXT("RX UNSCHED  CARRIER %.2f MHz  BRG ---"),F);
}
FString S47HiveAuthor::OpsMarkLine(const S47HiveMark::FMark& Mk,double Mhz,bool bBearing,double Deg,int32 RangeLy)
{
 double F=FMath::IsFinite(Mhz)?Mhz:0.;
 FString Fq=FString::Printf(TEXT("%.2f"),F);
 if(Fq.Contains(TEXT("47"))){F+=.01;Fq=FString::Printf(TEXT("%.2f"),F);} // (the mark never shows 47)
 const FString Brg=bBearing?FString::Printf(TEXT("%03d"),AuWhole(Deg)):FString(TEXT("---"));
 FString Line=FString::Printf(TEXT("%s  %s  -%d LY"),*Fq,*Brg,FMath::Clamp(-RangeLy,0,31));
 if(Mk.bShow)Line+=TEXT("  ")+S47HiveMark::Text(Mk.Stage);
 return Line;
}
double S47HiveAuthor::OpsStamp(const S47HiveMark::FMark& Mk,double Now,double DueClock,bool bTheMinute)
{
 using S47HiveMark::EStage;
 const double N=FMath::IsFinite(Now)?FMath::Fmod(FMath::Max(0.,Now),86400.):0.;
 double S=FMath::FloorToDouble(N);
 if(Mk.Stage==EStage::FourthIsYou&&bTheMinute)return 2.*3600.+14.*60.+44.; // their minute (the trail camera's, the tape's)
 if(Mk.Stage==EStage::FourthFirst||Mk.Stage==EStage::FourthIsYou)
 {
  // the line comes before the act: stamped with the act's due time, and its seconds always 44
  const double D=FMath::IsFinite(DueClock)&&DueClock>0?FMath::Fmod(DueClock,86400.):N;
  S=FMath::FloorToDouble(D/60.)*60.+44.;
 }
 if(int32(S)%60==47)S+=1.;
 if((int32(S)/60)%60==47)S+=60.;
 return FMath::Fmod(S,86400.);
}
double S47HiveAuthor::Hook2Wait(int32 Seed,int32 Night){return 180.+180.*double(Roll(Seed,Night,0x484b3257u));}
bool S47HiveAuthor::Hook2Due(bool bOn,int32 Week,uint8 WeeksDone,double Now,double ArriveAt,double ActClock,double Wait,bool bActCame,double NightHour,bool bBusy)
{
 if(!bOn||Week<3||Week>4||(WeeksDone&(1u<<(Week-1)))||bActCame||bBusy||!(ArriveAt>0))return false;
 if(!FMath::IsFinite(Now)||!FMath::IsFinite(ActClock)||!FMath::IsFinite(NightHour)||NightHour<22.||NightHour>=29.)return false; // Tom: never before 22:00
 return Now>=FMath::Max(ArriveAt,ActClock)+Wait;
}
bool S47HiveAuthor::CraftBusy()
{
#if S47_HAS_UFOCLOSE
 return S47UfoClose::CarCraftNow();
#else
 return false; // TODO(close craft): S47UfoClose's craft shown now, once that branch is in
#endif
}

// ---------------------------------------------------------------- the game

S47HiveAuthor::FBook& S47HiveAuthor::Live(){return AuBook;}
uint32 S47HiveAuthor::Version(){return AuVer;}
void S47HiveAuthor::StopGame()
{
 for(S47HiveAuthorLocal::FYouSlot& Y:S47HiveAuthorLocal::YouRing)Y=S47HiveAuthorLocal::FYouSlot(); // N-43: a new game or a load never shows the old game's places
 AuthorWatches.Reset();AuShown.Reset();AuShownNight=0;AuClosedNight=0;AuClosedSaid=0;AubAnswerPending=false;AuHabitNight=0;AubHabit=false;AuCraftSaid=0;AuTropeSaid=0;AuCameNight=0;AuCame=-1;
 if(AuCraft)AuCraft->Hide();
 AuPassT=-1;
 DebtStop(); // RETREAT-DEBT-20261203
 S47HiveLures::Stop(); // LURES-20261203
}
void S47HiveAuthor::LoadBook(FBook& Bk,const S47J::FObj& Saved)
{
 Reset(Bk);
 if(!Saved.IsValid())return;
 const auto F01=[](double V,float D){return FMath::IsFinite(V)?float(FMath::Clamp(V,0.,1.)):D;};
 {
  const TArray<double> R=S47J::Nums(Saved,TEXT("dreadReact")),T=S47J::Nums(Saved,TEXT("dreadTrials"));
  for(int32 I=0;I<DreadN&&I<R.Num()&&I<T.Num();++I){Bk.DreadReact[I]=F01(R[I],.5f);Bk.DreadTrials[I]=uint8(FMath::Clamp(int32(T[I]),0,250));}
 }
 {
  const TArray<double> R=S47J::Nums(Saved,TEXT("lureReact")),T=S47J::Nums(Saved,TEXT("lureTrials"));
  for(int32 I=0;I<PatternN*PlaceN&&I<R.Num()&&I<T.Num();++I){Bk.LureReact[I/PlaceN][I%PlaceN]=F01(R[I],.5f);Bk.LureTrials[I/PlaceN][I%PlaceN]=uint8(FMath::Clamp(int32(T[I]),0,250));}
 }
 const auto N=[&Saved](const TCHAR* K){return FMath::Clamp(S47J::Int(Saved,K),0,100000);};
 Bk.LuredNight=N(TEXT("luredNight"));Bk.AnswerNight=N(TEXT("answerNight"));Bk.AnswerUsed=N(TEXT("answerUsed"));Bk.AnswerTonight=N(TEXT("answerTonight"));
 Bk.AnswerDeg=FMath::Fmod(FMath::Abs(S47J::Num(Saved,TEXT("answerDeg"))),360.);Bk.AnswerM=FMath::Clamp(S47J::Num(Saved,TEXT("answerM")),0.,20000.);
 if(!FMath::IsFinite(Bk.AnswerDeg))Bk.AnswerDeg=0;
 if(!FMath::IsFinite(Bk.AnswerM))Bk.AnswerM=0;
 Bk.FakeNight=N(TEXT("fakeNight"));Bk.bFakeDone=S47J::Bool(Saved,TEXT("fakeDone"));
 Bk.CraftPlanNight=N(TEXT("craftPlanNight"));Bk.CraftPlanHour=FMath::Clamp(S47J::Num(Saved,TEXT("craftPlanHour")),0.,32.);if(!FMath::IsFinite(Bk.CraftPlanHour))Bk.CraftPlanHour=0;
 Bk.Hook2Weeks=uint8(N(TEXT("hook2Weeks"))&15);Bk.CraftWeeks=uint8(N(TEXT("craftWeeks"))&15);
 Bk.HookNight=N(TEXT("hookNight"));Bk.bHookForced=S47J::Bool(Saved,TEXT("hookForced"));
 Bk.HookAct=int16(AuFind(S47Hive::Catalog(),*S47J::Str(Saved,TEXT("hookAct"))));
 if(Bk.HookAct<0)Bk.HookNight=0;
 // HIVE-MARK-20261203 (optional: an older save starts blank)
 {const TArray<double> V=S47J::Nums(Saved,TEXT("craftDone"));for(int32 I=0;I<5&&I<V.Num();++I)Bk.CraftDone[I]=uint8(FMath::Clamp(int32(V[I]),0,7));
  if(V.IsEmpty())for(int32 W=1;W<=4;++W)if(Bk.CraftWeeks&(1u<<(W-1)))Bk.CraftDone[W]=1;} // (an older save: its week's one craft already asked)
 Bk.TropeNight=N(TEXT("tropeNight"));Bk.TropeKind=uint8(FMath::Clamp(N(TEXT("tropeKind")),0,9));if(Bk.TropeKind==0)Bk.TropeNight=0;
 {const TArray<double> V=S47J::Nums(Saved,TEXT("markShown"));for(int32 I=0;I<MarkNights&&I<V.Num();++I)Bk.MarkShown[I]=uint16(FMath::Clamp(int32(V[I]),0,65535));}
 {const TArray<double> V=S47J::Nums(Saved,TEXT("markNoticed"));for(int32 I=0;I<MarkChannels&&I<V.Num();++I)Bk.MarkNoticed[I]=uint8(FMath::Clamp(int32(V[I]),0,250));}
 LoadDebt(Bk,Saved); // RETREAT-DEBT-20261203 (optional: an older save has no debt)
}
S47J::FObj S47HiveAuthor::SaveBook(const FBook& Bk)
{
 auto O=S47J::New();
 bool bAny=false;
 {TArray<double> R,T;for(int32 I=0;I<DreadN;++I){R.Add(Bk.DreadReact[I]);T.Add(Bk.DreadTrials[I]);bAny|=Bk.DreadTrials[I]>0;}S47J::Set(O,TEXT("dreadReact"),R);S47J::Set(O,TEXT("dreadTrials"),T);}
 {TArray<double> R,T;for(int32 P=0;P<PatternN;++P)for(int32 L=0;L<PlaceN;++L){R.Add(Bk.LureReact[P][L]);T.Add(Bk.LureTrials[P][L]);bAny|=Bk.LureTrials[P][L]>0;}S47J::Set(O,TEXT("lureReact"),R);S47J::Set(O,TEXT("lureTrials"),T);}
 const auto SetN=[&O,&bAny](const TCHAR* K,int32 V){if(V!=0){S47J::Set(O,K,V);bAny=true;}};
 SetN(TEXT("luredNight"),Bk.LuredNight);SetN(TEXT("answerNight"),Bk.AnswerNight);SetN(TEXT("answerUsed"),Bk.AnswerUsed);SetN(TEXT("answerTonight"),Bk.AnswerTonight);
 if(Bk.AnswerNight>0){S47J::Set(O,TEXT("answerDeg"),Bk.AnswerDeg);S47J::Set(O,TEXT("answerM"),Bk.AnswerM);}
 SetN(TEXT("fakeNight"),Bk.FakeNight);if(Bk.bFakeDone){S47J::Set(O,TEXT("fakeDone"),true);bAny=true;}
 if(Bk.CraftPlanNight>0){SetN(TEXT("craftPlanNight"),Bk.CraftPlanNight);S47J::Set(O,TEXT("craftPlanHour"),Bk.CraftPlanHour);}
 SetN(TEXT("hook2Weeks"),Bk.Hook2Weeks);SetN(TEXT("craftWeeks"),Bk.CraftWeeks);
 const TArray<FAct>& A=S47Hive::Catalog();
 if(Bk.HookNight>0&&A.IsValidIndex(Bk.HookAct)){S47J::Set(O,TEXT("hookNight"),Bk.HookNight);S47J::Set(O,TEXT("hookAct"),A[Bk.HookAct].Id);if(Bk.bHookForced)S47J::Set(O,TEXT("hookForced"),true);bAny=true;}
 // HIVE-MARK-20261203
 if(Bk.TropeNight>0&&Bk.TropeKind>0){SetN(TEXT("tropeNight"),Bk.TropeNight);SetN(TEXT("tropeKind"),Bk.TropeKind);}
 {TArray<double> V;bool bSome=false;for(int32 I=0;I<5;++I){V.Add(Bk.CraftDone[I]);bSome|=Bk.CraftDone[I]>0;}if(bSome){S47J::Set(O,TEXT("craftDone"),V);bAny=true;}}
 {TArray<double> V;bool bSome=false;for(int32 I=0;I<MarkNights;++I){V.Add(Bk.MarkShown[I]);bSome|=Bk.MarkShown[I]>0;}if(bSome){S47J::Set(O,TEXT("markShown"),V);bAny=true;}}
 {TArray<double> V;bool bSome=false;for(int32 I=0;I<MarkChannels;++I){V.Add(Bk.MarkNoticed[I]);bSome|=Bk.MarkNoticed[I]>0;}if(bSome){S47J::Set(O,TEXT("markNoticed"),V);bAny=true;}}
 if(RetreatDebtOn())SaveDebt(Bk,O,bAny); // RETREAT-DEBT-20261203 (only with the switch on; nothing written without a debt)
 return bAny?O:S47J::FObj();
}

void S47HiveAuthor::Begin(const S47J::FObj& Saved){StopGame();LoadBook(AuBook,Saved);++AuVer;S47HiveMark::ResetSession();S47Cryptid::ResetSession();S47EarlyJN::ClearYields();AuCryptidNight=0;AuCryptidWho.Reset();AubCryptidMet=false;
 // LOUD-SLOTS-20261203 (review B): the night's loud budget and the cryptids' yields come back with a Continue (null: a new game)
 const S47J::FObj Loud=Saved.IsValid()?S47J::Obj(Saved,TEXT("loud")):S47J::FObj();
 S47LoudSlots::Load(Loud);
 S47HiveLures::Load(Saved.IsValid()?S47J::Obj(Saved,TEXT("lures")):S47J::FObj()); // LURES-20261203 (review 3): the face and what came of it (optional)
 if(Loud.IsValid())for(const double Y:S47J::Nums(Loud,TEXT("yields")))S47EarlyJN::Yield(ES47Jn(FMath::Clamp(int32(Y)/100,0,int32(ES47Jn::Num)-1)),S47Hive::GameSeed(),int32(Y)%100);
} // (CRYPTID-QUIET-20261203: a new session's quiet from nothing)
S47J::FObj S47HiveAuthor::Save()
{
 S47J::FObj O=SaveBook(AuBook);
 // LOUD-SLOTS-20261203 (review B): tonight's loud budget and the early nights given up, so a Continue never resets them
 S47J::FObj Loud=S47LoudSlots::Save();
 const TArray<int32> Yields=S47EarlyJN::YieldsOf(S47Hive::GameSeed());
 if(!Yields.IsEmpty()){if(!Loud.IsValid())Loud=S47J::New();TArray<double> Ys;for(const int32 Y:Yields)Ys.Add(double(Y));S47J::Set(Loud,TEXT("yields"),Ys);}
 if(Loud.IsValid()){if(!O.IsValid())O=S47J::New();S47J::Set(O,TEXT("loud"),Loud);}
 if(const S47J::FObj Lu=S47HiveLures::Save();Lu.IsValid()){if(!O.IsValid())O=S47J::New();S47J::Set(O,TEXT("lures"),Lu);} // LURES-20261203 (review 3)
 return O;
}
void S47HiveAuthor::PrepareNight(US47Main* M,FS47FreeformSession& S,int32 Night)
{
 // the job card: missed nights spend it (never more than once a game)
 if(AuBook.FakeNight>0&&AuBook.FakeNight<Night&&!AuBook.bFakeDone){AuBook.bFakeDone=true;++AuVer;}
 if(FakeJobOn()&&AuBook.FakeNight==0&&!AuBook.bFakeDone)
 {
  bool bBarred=S.QuietNight(Night)||(S.Happenings&&S.Happenings->BigOwns(Night));
  bBarred|=S.WeekCase&&S.WeekCase->CaseNight()==Night;
  bBarred|=S.WeekPost&&S.WeekPost->PostNow().Night==Night;
  bBarred|=S.WeekChurch&&S.WeekChurch->PlannedNight()==Night;
  bBarred|=FS47WeekCaseField::CrosstalkHook(S.WeekField.Get(),Night);
  bBarred|=CryptidNight(S47Hive::GameSeed(),Night); // HIVE-NEXT-20261203 (s47.hive.CryptidQuiet): never on a cryptid's night
  if(FakeJobMay(true,Night,false,FakeJobFirst(S.Seed()),bBarred)){AuBook.FakeNight=Night;++AuVer;UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the lure goes out as a job card on OPS"),Night);}
 }
 // the player's habit spot out on the land (S47DreadHaunt's cells, read only), once a night
 AuHabitNight=Night;AubHabit=false;
 if(LureLearnOn())
 {
  const S47J::FObj H=S47DreadHaunt::Save();
  const TArray<FString> Areas=S47J::Strs(H,TEXT("spotArea"));
  const TArray<double> Xs=S47J::Nums(H,TEXT("spotX")),Zs=S47J::Nums(H,TEXT("spotZ")),Ss=S47J::Nums(H,TEXT("spotSecs")),Ys=S47J::Nums(H,TEXT("spotY"));
  int32 Best=-1;
  for(int32 I=0;I<Areas.Num()&&I<Xs.Num()&&I<Zs.Num()&&I<Ss.Num();++I)if(Ss[I]>=S47DreadHaunt::SpotLeast&&(Best<0||Ss[I]>Ss[Best]))
  {
   S47DreadHaunt::FSpot P;P.Area=Areas[I];P.CX=int32(Xs[I]);P.CZ=int32(Zs[I]);P.Secs=Ss[I];P.Y=Ys.IsValidIndex(I)?Ys[I]:0.;
   const FVector At=S47DreadHaunt::Middle(P);double Rx=0,Rz=0;
   if(!S47OpenLand::RoadOf(P.Area,At.X,At.Z,Rx,Rz))continue;
   const double D=FVector2D::Distance(FVector2D(Rx,Rz),FVector2D(S47StrikeField::SaroX,S47StrikeField::SaroZ));
   if(D<S47Crosstalk::LeakMinM||D>S47Crosstalk::LeakMaxM)continue;
   Best=I;AuHabit=FVector2D(Rx,Rz);AubHabit=true;
  }
 }
 // HIVE-NEXT-20261203 (s47.hive.CryptidQuiet): a cryptid's night of weeks 2-3: the Hive plans it quiet (S47Hive::Plan, OnPlan)
 {const TCHAR* Who=nullptr;if(CryptidQuietOn()&&CryptidNightOf(S47Hive::GameSeed(),Night,&Who))UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d is %s's: the Hive keeps quiet tonight"),Night,Who?Who:TEXT("a cryptid"));}
 // HIVE-MARK-20261203 (W3): the quota counts the crafts that came, not those asked for: a planned craft that never came is owed still
 AuCameNight=Night;AuCame=-1;
#if S47_HAS_UFOCLOSE
 AuCame=S47UfoClose::CameThisWeek(M,Night);
#endif
 // LOUD-SLOTS-20261203 (s47.hive.LoudSlots): tonight's one loud budget; a week case's, a big night's or the story's own night has its own
 // act counted first (it counts, it is never refused)
 {
  const auto OwnAct=[&S](int32 N)
  {
   bool bOwn=S47LoudSlots::StoryNight(N)||(S.Happenings&&S.Happenings->BigOwns(N));
   bOwn|=S.WeekCase&&S.WeekCase->CaseNight()==N;
   bOwn|=S.WeekPost&&S.WeekPost->PostNow().Night==N;
   bOwn|=S.WeekChurch&&S.WeekChurch->PlannedNight()==N;
   bOwn|=S.WeekField&&S.WeekField->PlannedNight()==N;
   return bOwn;
  };
  // NIGHT-BUDGET-20261203 (s47.night.Budget): the rhythm's calm night has half the points; so has the night after one that had its own
  // act (recorded in the loud book when that night ended, S47LoudSlots::FNight::bAfterOwn), unless tonight has its own or is the finale's
  S47LoudSlots::BeginNight(Night,OwnAct(Night),S.QuietNight(Night));
 }
 // RETREAT-DEBT-20261203: the debt decays a night, tonight is watched from its start, and the debt is never spent on a night the job card
 // keeps off (the rhythm's quiet night, a big night, a week case's, the post's, the church's, the field case's, a cryptid's) nor the story's own
 {
  bool bDebtBarred=S.QuietNight(Night)||(S.Happenings&&S.Happenings->BigOwns(Night))||S47LoudSlots::StoryNight(Night);
  bDebtBarred|=S.WeekCase&&S.WeekCase->CaseNight()==Night;
  bDebtBarred|=S.WeekPost&&S.WeekPost->PostNow().Night==Night;
  bDebtBarred|=S.WeekChurch&&S.WeekChurch->PlannedNight()==Night;
  bDebtBarred|=S.WeekField&&S.WeekField->PlannedNight()==Night;
  bDebtBarred|=FS47WeekCaseField::CrosstalkHook(S.WeekField.Get(),Night);
  bDebtBarred|=CryptidNight(S47Hive::GameSeed(),Night);
  DebtNightBegins(Night,bDebtBarred);
 }
 (void)M;
}

namespace S47HiveAuthorLocal
{
 // the five pointers: at most one a night (the followers keep their own gates)
 void AuHoldPointers(S47HiveAuthor::ETrope Chosen,int32 Night)
 {
#if S47_HAS_UFOTROPES
  using S47HiveAuthor::ETrope;
  if(Chosen==ETrope::None)return; // (week 1: the Hive says nothing, the tropes their own)
  // one pointer a night at most: the one chosen, or none when tonight's trope is not a pointer
  for(const ETrope T:{ETrope::PacerLights,ETrope::RadioSweep,ETrope::DevicesPoint,ETrope::CompassChannel,ETrope::DogWave})
  {
   S47UfoTropes::EKind K;
   if(T!=Chosen&&S47UfoTropes::KindOf(S47HiveAuthor::TropeName(T),K))S47UfoTropes::HiveSays(K,Night,0);
  }
#else
  (void)Chosen;(void)Night;
#endif
 }
 // AnswerBack and AnswerBearing at one place: the lure's circle where the operator answered from (week 4: the station, no place)
 void AuPinAnswer(int32 Night,bool bAnswer,int32 Week)
 {
#if S47_HAS_UFOTROPES
  if(!bAnswer||Week>=4||AuBook.AnswerM<S47Crosstalk::LeakMinM)return;
  const FVector2D P=S47Crosstalk::PointAt(AuBook.AnswerDeg,FMath::Min(AuBook.AnswerM,S47Crosstalk::LeakMaxM));
  S47UfoTropes::SetLurePlace(Night,P.X,P.Y);
  UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the lure place pinned where the operator answered from (%.0f, %.0f)"),Night,P.X,P.Y);
#else
  (void)Night;(void)bAnswer;(void)Week;
#endif
 }
}
bool S47HiveAuthor::CraftQuotaNight(const FPlan& P,bool bLure,int32 Done,int32 Quota,int32 Night,int32 BarredAhead)
{
 const int32 Week=AuWeekOf(Night);
 if(P.Night!=Night||Night<5||Week<2||Week>4||P.Phase>=PhaseGone||Quota<=0||Done>=Quota)return false;
 const int32 WeekEnd=Week>=4?24:Week*7; // week 4: nights 22-24 (25 the big night, 26 the case, 27 authored, 28-30 the end)
 if(Night>WeekEnd)return false;
 if(bLure||P.Tactic==TDrawOut||P.Tactic==TWorkLand||P.Tactic==TTestOperator)return true;
 return WeekEnd-Night-FMath::Max(0,BarredAhead)<=Quota-Done; // the week's last nights make up what it still owes, a night early (the last may be slept through; HIVE-NEXT-20261203: the Hive's quiet nights ahead not counted)
}
bool S47HiveAuthor::ListsOther(FName Beat,int32 Night)
{
 static const FName Lamps(TEXT("LampsDie"));
 if(Beat!=Lamps||!WiredOn()||!AuthorOn())return true;
 const FMind* Mind=S47Hive::LiveMind();
 if(!Mind||Mind->Plan.Night!=Night)return true;
 const uint8 T=Mind->Plan.Tactic;
 return T==TDrawOut||T==TWorkLand||T==TTestOperator; // (W8: the yard's lamps die toward the one they draw out or test)
}
double S47HiveAuthor::DeadAirHour(int32 Night,double Fallback)
{
 if(!WiredOn()||!AuthorOn())return Fallback;
 for(const FS47HiveEmission& E:S47Hive::TonightEmissions())
 {
  if(E.Night!=Night||E.bLure||E.ActId.IsNone()||!FMath::IsFinite(E.ActClock))continue;
  const double H=FS47Happenings::NightHour(E.ActClock);
  if(H<23.||H>27.5)continue;
  return H-(30.+60.*double(Roll(S47Hive::GameSeed(),Night,0x44454144u)))/3600.; // (W8: half a minute to a minute and a half before it)
 }
 return Fallback;
}

void S47HiveAuthor::OnPlan(int32 Night)
{
 FMind* Mind=S47Hive::LiveMind();
 if(!Mind||Mind->Plan.Night!=Night)return;
 const TArray<FAct>& A=S47Hive::Catalog();
 const int32 Week=AuWeekOf(Night);
 AuBook.HookNight=Night;AuBook.HookAct=-1;AuBook.bHookForced=false;
 // HIVE-NEXT-20261203 (s47.hive.CryptidQuiet): a cryptid's night: no answer's lure (it waits for the next night), no card, no hook, no craft
 const bool bCryptidNight=CryptidNight(S47Hive::GameSeed(),Night);
 const bool bAnswer=!bCryptidNight&&AnswerAims(AnswerBackOn(),Night,AuBook.AnswerNight,AuBook.AnswerUsed)&&Mind->Plan.Phase>=1;
 const bool bFake=!bCryptidNight&&FakeJobOn()&&AuBook.FakeNight==Night&&!AuBook.bFakeDone;
 if(bAnswer){AuBook.AnswerUsed=Night;AuBook.AnswerTonight=Night;}
 // RETREAT-DEBT-20261203 (s47.hive.RetreatDebt): what the player turned away from is spent tonight: a lure, its hook the act avoided
 float DebtAmt=0;bool bDebtSaro=false;
 const bool bDebt=RetreatDebtOn()&&Mind->Plan.Phase>=1&&Mind->Plan.Phase<PhaseGone&&DebtSpend(AuBook,Night,Week,bCryptidNight||bAnswer||bFake||DebtBarred(Night)||(Mind->Plan.Why&YQuiet)!=0,DebtAmt,bDebtSaro);
 if(!bCryptidNight&&(LureHookOn()||bAnswer||bFake||bDebt))AuBook.HookAct=int16(HookAct(A.GetData(),A.Num(),*Mind,AuBook,Night,LureLearnOn(),bDebt?int32(AuBook.DebtAct):-1));
 if(bDebt&&bDebtSaro){const int32 Pass=AuFind(A,TEXT("close_pass"));if(Pass>=0&&Night>=5&&A[Pass].bCrew&&Night>=A[Pass].FromNight&&(A[Pass].ToNight<=0||Night<=A[Pass].ToNight))AuBook.HookAct=int16(Pass);else bDebtSaro=false;}
 // week four: the answer is answered at the station itself, the craft over the yard
 if(bAnswer&&Week>=4){const int32 Pass=AuFind(A,TEXT("close_pass"));if(Pass>=0)AuBook.HookAct=int16(Pass);}
 AuBook.bHookForced=(bAnswer||bFake)&&Night<28;
 // LOUD-SLOTS-20261203 (s47.hive.LoudSlots): the Hive's order tonight by its tactic; the hook first asks whether tonight has room for it
 // (a week case's or a big night's own act may have taken the night): refused, the lure leads to the plan's own act as before the hook
 S47LoudSlots::SetOrder(Night,Mind->Plan.Tactic);
 if(A.IsValidIndex(AuBook.HookAct))
 {
  const bool bLightHook=S47LightAct::IsLight(A[AuBook.HookAct].Id); // (a light act as the hook is the night's light act: one slot)
  const S47LoudSlots::ESys HookSys=bLightHook?S47LoudSlots::ESys::Light:S47LoudSlots::ESys::Hook;
  if(!S47LoudSlots::May(HookSys,Night,-1.,false,A[AuBook.HookAct].Id))
  {
   UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the hook %s is dropped: no loud slot left tonight"),Night,A[AuBook.HookAct].Id);
   AuBook.HookAct=-1;
  }
  else
  {
   // its hold counts near its planned hour only: its own hours' start, never before 22:15 (as HookLure times it), else 23:00
   const FAct& Hx=A[AuBook.HookAct];
   const double HookH=Hx.HourFrom>=0&&Hx.HourFrom<=26.5f?FMath::Max(22.25,double(Hx.HourFrom)+.25):23.;
   S47LoudSlots::Expect(HookSys,Night,HookH,Hx.Id); // (NIGHT-BUDGET-20261203: its hold costs what the act costs)
  }
 }
 // RETREAT-DEBT-20261203: spent only when its hook kept the night's loud slot (refused: the debt waits, and decays)
 if(bDebt&&A.IsValidIndex(AuBook.HookAct))
 {
  AuBook.bHookForced=true;
  NoteDebtSpent(Night,DebtAmt,bDebtSaro,AuBook.HookAct); // (SpendDebt: the debt to 0, tonight's spend and aim kept, the cool-down)
 }
 // the week's close craft (S47UfoClose::PlanCraft), on the night the hive draws the operator out. HIVE-MARK-20261203 (W3): with
 // s47.ufo.CraftHiveWired 1 the craft comes only on the nights named here, so the author asks for the whole weekly quota (1, 2, 3 in weeks
 // 2, 3, 4; week 4 only nights 22-24): the Hive chooses which nights, never fewer. Asked once a night (a Continue does not ask again).
 const bool bWiredCraft=AuCraftWired();
 const bool bLureTonight=Mind->Plan.bLure||AuBook.bHookForced;
 const int32 Came=AuCameNight==Night&&AuCame>=0?AuCame:int32(AuBook.CraftDone[Week]);
 // HIVE-NEXT-20261203: never on a cryptid's night, and the make-up counts only the nights ahead the Hive will act on (no week loses its craft)
 const int32 CraftWeekEnd=Week>=4?(bWiredCraft?24:27):Week*7;
 const int32 Barred=CryptidAhead(S47Hive::GameSeed(),Night,CraftWeekEnd);
 if(!bCryptidNight&&LureHookOn()&&Week>=2&&Week<=4&&AuBook.CraftPlanNight!=Night&&(bWiredCraft?CraftQuotaNight(Mind->Plan,bLureTonight,Came,AuCraftQuota(Night),Night,Barred):CraftNight(Mind->Plan,bLureTonight,AuBook.CraftWeeks,Night,Barred)))
 {
  double Hour=CraftHour(Mind->Seed,Night);
  if(A.IsValidIndex(AuBook.HookAct))Hour=FMath::Max(Hour,22.25); // (never before 22:00)
  if(AuCallCraft(Night,Hour)){AuBook.CraftWeeks|=uint8(1u<<(Week-1));if(AuBook.CraftDone[Week]<7)++AuBook.CraftDone[Week];AuBook.CraftPlanNight=Night;AuBook.CraftPlanHour=Hour;AuCraftSaid=Night;UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the week's close craft planned at %.2f h (%d came before it this week, %d owed)"),Night,Hour,Came,AuCraftQuota(Night));}
 }
 // MERGE POINT (claude/ufo-tropes-20261203): tonight's trope as bait or hook. HIVE-MARK-20261203 (W1, W2; s47.hive.Wired): only wanted
 // now (HiveSays 1: the trope times itself, its own start hour and Tom's gates); one pointer a night (the others held back tonight); an
 // answer's lure place pinned first, so the receiver's pencil line and the lure's circle point at one place.
 if(AuthorOn()&&bCryptidNight&&WiredOn())
 {
  AuBook.TropeNight=Night;AuBook.TropeKind=uint8(ETrope::None);AuTropeSaid=Night;
  AuHoldPointers(ETrope::ShadowBand,Night); // (not a pointer: all five held back tonight)
 }
 else if(AuthorOn()&&!bCryptidNight)
 {
  const ETrope Tr=TropeFor(Mind->Plan,Mind->Seed,Night,bAnswer);
  if(WiredOn())
  {
   AuPinAnswer(Night,bAnswer,Week);
   AuBook.TropeNight=Night;AuBook.TropeKind=uint8(Tr);AuTropeSaid=Night;
   if(Tr!=ETrope::None&&AuTropeWant&&AuTropeWant(TropeName(Tr),Night))
    UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the trope %s is tonight's bait (wanted; it times itself)"),Night,TropeName(Tr));
   AuHoldPointers(Tr,Night);
  }
  else if(Tr!=ETrope::None&&AubTropesSet&&AuTropeWant&&AuTropeStart&&AuTropeWant(TropeName(Tr),Night)&&AuTropeStart(TropeName(Tr),Night)) // (off: only a registered pair, as before the merge)
   UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the trope %s is tonight's bait"),Night,TropeName(Tr));
 }
 // LOUD-SLOTS-20261203: what else the plan expects tonight holds its slot (by the order), only near its planned hour, until it comes
 // or is let go
 if(AuBook.CraftPlanNight==Night)S47LoudSlots::Expect(S47LoudSlots::ESys::Craft,Night,AuBook.CraftPlanHour);
 if(AuBook.TropeNight==Night&&AuBook.TropeKind!=uint8(ETrope::None))
 {
  double TropeH=S47LoudSlots::DefaultPlanned;
#if S47_HAS_UFOTROPES
  S47UfoTropes::EKind TropeK;
  if(S47UfoTropes::KindOf(TropeName(ETrope(AuBook.TropeKind)),TropeK))TropeH=FMath::Max(22.,S47UfoTropes::StartHour(TropeK,S47Hive::GameSeed(),Night));
#endif
  S47LoudSlots::Expect(S47LoudSlots::ESys::Trope,Night,TropeH);
 }
 if(Night>=S47Dread30::FirstNight&&S47Dread30::On()){uint16 DMask=0;TArray<float> DRank;if(DreadTonight(Night,DMask,DRank)&&DMask)S47LoudSlots::Expect(S47LoudSlots::ESys::Dread,Night,S47LoudSlots::DefaultPlanned);}
 // ... and a cryptid's early night (S47EarlyJN). REVIEW (C): the early nights are the owner's (22 Nov): with s47.cryptid.Arc 0 they count
 // as exempt fixed acts and never yield; with the Arc the night's cryptid asks last of all, refused it gives the night up (its other
 // nights stay), granted and the player never near it by 03:30 its slot is given back (StepGame)
 if(S47EarlyJN::Early())
  for(int32 Sc=0;Sc<int32(ES47Jn::Num);++Sc)
  {
   const ES47Jn Jn=ES47Jn(Sc);
   if(!S47EarlyJN::InWeek(Jn,Night)||!S47EarlyJN::EarlyNight(Jn,S47Hive::GameSeed(),Night))continue;
   const FString Who=S47EarlyJN::Letter(Jn);
   if(!S47Cryptid::ArcOn())S47LoudSlots::Took(S47LoudSlots::ESys::Cryptid,Night,true,Who);
   else if(S47LoudSlots::May(S47LoudSlots::ESys::Cryptid,Night,-1.,false,Who)){S47LoudSlots::Took(S47LoudSlots::ESys::Cryptid,Night,false,Who);AuCryptidNight=Night;AuCryptidWho=Who;AubCryptidMet=false;}
   else S47EarlyJN::Yield(Jn,S47Hive::GameSeed(),Night);
  }
 ++AuVer;
 if(AuBook.HookAct>=0||AuBook.bHookForced)
  UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the lure's hook is %s%s%s"),Night,A.IsValidIndex(AuBook.HookAct)?A[AuBook.HookAct].Id:TEXT("none"),bAnswer?TEXT(", sent where the operator answered from"):TEXT(""),bFake?TEXT(", as a job card"):TEXT(""));
 S47HiveLures::OnPlan(Night); // LURES-20261203 (s47.hive.MoreLures): tonight's lure face, with the hook known
}
int32 S47HiveAuthor::Shape(const TArray<FAct>& A,const FMind& M,FEmission* Em,int32 EmN)
{
 const FPlan& P=M.Plan;
 if(!Em||EmN<0||P.Night<=0)return EmN;
 const bool bHook=LureHookOn(),bMine=AuBook.HookNight==P.Night&&AuForced();
 int32 Lure=-1;
 for(int32 K=0;K<EmN;++K)if(Em[K].bLure)Lure=K;
 // a lure of the author's own: an answer to answer, the job card
 if(Lure<0&&bMine&&EmN<MaxEmit&&P.Phase>=1&&P.Phase<PhaseGone){Em[EmN]=MakeLure(M);Lure=EmN++;}
 // no lures once they are leaving (nights 28-30: only that they go)
 if(Lure>=0&&bHook&&P.Night>=28&&!bMine){for(int32 K=Lure;K+1<EmN;++K)Em[K]=Em[K+1];return EmN-1;}
 if(Lure>=0&&(bHook||bMine)&&AuBook.HookNight==P.Night&&A.IsValidIndex(AuBook.HookAct))HookLure(Em[Lure],A.GetData(),A.Num(),AuBook.HookAct,P.Night);
 return EmN;
}
void S47HiveAuthor::ShapeGame(TArray<FS47HiveEmission>& Out,const FMind& M,int32 GameSeed)
{
 const int32 Night=M.Plan.Night,Week=AuWeekOf(Night);
 if(Night<=0||Week<=0)return;
 const TArray<FAct>& A=S47Hive::Catalog();
 const int32 Hook=AuBook.HookNight==Night?AuBook.HookAct:-1;
 for(FS47HiveEmission& X:Out)
 {
  if(!X.bLure)continue;
  // AnswerBack: to the bearing the player answered from; in week four to the station itself
  if(AnswerBackOn()&&AuBook.AnswerTonight==Night)
  {
   if(Week>=4){X.bAtSaro=true;X.bBearing=false;X.bNoPlace=false;X.PlaceId.Empty();X.DistanceM=0;}
   else if(AuBook.AnswerM>=S47Crosstalk::LeakMinM){X.BearingDeg=AuBook.AnswerDeg;X.DistanceM=FMath::Min(AuBook.AnswerM,S47Crosstalk::LeakMaxM);X.PlaceId=TEXT("answer");X.bNoPlace=false;X.bBearing=Week>=2;}
  }
  // RETREAT-DEBT-20261203: the debt's lure points at the place the player turned away from; from DebtSaroFrom in weeks 3-4 the station itself
  else if(RetreatDebtOn()&&AuBook.DebtSpent==Night&&AuBook.DebtAmt>0&&(AuBook.bDebtSaro||AuBook.DebtSpentM>=S47Crosstalk::LeakMinM))
  {
   if(AuBook.bDebtSaro){X.bAtSaro=true;X.bBearing=false;X.bNoPlace=false;X.PlaceId.Empty();X.DistanceM=0;}
   else{const double WasM=FMath::Min(AuBook.DebtSpentM,S47Crosstalk::LeakMaxM);X.BearingDeg=AuBook.DebtSpentDeg;X.DistanceM=DebtAimM(LureDebtOn(),AuBook.DebtAmt,AuBook.DebtSpentDeg,WasM);X.PlaceId=TEXT("debt");X.bNoPlace=false;X.bBearing=Week>=2;X.DebtWasM=WasM;X.bDebtPulled=DebtPulled(X.DistanceM,WasM);} // (LURE-DEBT-20261204: nearer by the amount)
   // LURE-DEBT-20261204: stamped as the debt's (what made it; an older save's spend: a place not gone to), so the OPS line and record agree
   if(LureDebtOn())X.DebtWhy=AuBook.DebtSpentWhy?AuBook.DebtSpentWhy:uint8(DebtHomeBit);
  }
  // LureLearn: from week three it points where the player keeps standing
  else if(LureLearnOn()&&Week>=3&&AubHabit&&AuHabitNight==Night)
  {
   const double DX=AuHabit.X-S47StrikeField::SaroX,DZ=AuHabit.Y-S47StrikeField::SaroZ;
   X.BearingDeg=FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(DX,-DZ))+360.,360.);X.DistanceM=FMath::Sqrt(DX*DX+DZ*DZ);X.PlaceId=TEXT("habit");X.bNoPlace=false;X.bBearing=true;
   if(!(X.BearingDeg>=0&&X.BearingDeg<360.))X.BearingDeg=0;
  }
  // the mask: from week three it keys as what it leads to
  if(LureMaskOn()&&Week>=3&&A.IsValidIndex(Hook))
  {
   const uint8 P=MaskedPattern(true,Week,uint8(X.Pattern),true,A[Hook].Intents,M.Plan.Phase);
   if(P!=uint8(X.Pattern)){X.Pattern=ES47HivePattern(P);X.bMasked=true;}
  }
 }
 // once in week four a real act keys as a lure (the regular beat no longer tells)
 if(LureMaskOn()&&Week>=4&&Night==MaskLieNight(GameSeed))
  for(FS47HiveEmission& X:Out)if(!X.bLure&&X.bBearing&&!X.bAtSaro&&!X.bNoPlace){X.Pattern=ES47HivePattern::Lure;X.bMaskLie=true;break;}
}
bool S47HiveAuthor::HookBoost(FName Id,int32 Night,float& Out)
{
 if(AuBook.HookNight!=Night||AuBook.HookAct<0||!(LureHookOn()||AuForced()))return false;
 const FMind* Mind=S47Hive::LiveMind();
 const TArray<FAct>& A=S47Hive::Catalog();
 if(!Mind||Mind->Plan.Night!=Night||!A.IsValidIndex(AuBook.HookAct)||FName(A[AuBook.HookAct].Id)!=Id)return false;
 const uint8 H=Mind->Plan.EmitHeard[MaxPlan];
 // RETREAT-DEBT-20261203: the debt's hook comes even with its lure let go again (the price is paid tonight), by the amount
 const bool bHeard=H==EHCaught||H==EHFollowed,bDebtHook=RetreatDebtOn()&&AuBook.DebtSpent==Night&&AuBook.DebtAmt>0;
 if(!bHeard&&!bDebtHook)return false;
 if(ShownTonight(Id,Night))return false;
 float B=bHeard?BoostBeat*EmitCaughtK:DebtBoost(AuBook.DebtAmt,A[AuBook.HookAct].Level==LDanger);
 if(A[AuBook.HookAct].Level==LDanger)B=Min2(B,DangerMax);
 Out=ClampF(B,BoostMin,BoostMax);
 return true;
}
FName S47HiveAuthor::HookActName(int32 Night)
{
 const TArray<FAct>& A=S47Hive::Catalog();
 return AuBook.HookNight==Night&&A.IsValidIndex(AuBook.HookAct)?FName(A[AuBook.HookAct].Id):NAME_None;
}
bool S47HiveAuthor::HookMay(const FString& Id,int32 Night,double NightHour)
{
 const FName Hook=HookActName(Night);
 if(Hook.IsNone()||Id!=Hook.ToString()||S47LightAct::IsLight(Id))return true;
 if(S47LoudSlots::May(S47LoudSlots::ESys::Hook,Night,NightHour,false,Id))return true;
 // NIGHT-TALLY-20261203 (review 1): refused only because another loud act is in progress (it passes): the hook keeps its hold
 if(S47NightTally::Blocking(S47LoudSlots::ESys::Hook,Night,NightHour,false,Id))return false;
 // NIGHT-SHAPE-20261203 (s47.night.Shape): refused because the night is not at its Peak yet: the hook keeps its hold for the Peak
 if(S47NightShape::Holds(S47LoudSlots::ESys::Hook,Night,NightHour,false,Id))return false;
 S47LoudSlots::Release(S47LoudSlots::ESys::Hook,Night);
 return false;
}
void S47HiveAuthor::NoteHeard(const FS47HiveEmission& E,ES47HiveHeard Heard)
{
 if(!E.bLure&&!E.bMaskLie)return;
 // LOUD-SLOTS-20261203 (review A): the lure let go: its hook will not draw the player tonight, its hold goes
 if(E.bLure&&Heard==ES47HiveHeard::Ignored)S47LoudSlots::Release(S47LoudSlots::ESys::Hook,E.Night);
 const int32 Week=AuWeekOf(E.Night);
 const float Score=Heard==ES47HiveHeard::Followed?1.f:Heard==ES47HiveHeard::Caught?.7f:0.f;
 const TArray<FAct>& A=S47Hive::Catalog();
 const int32 I=E.ActId.IsNone()?-1:S47Hive::Find(E.ActId);
 const uint8 Place=E.PlaceId==TEXT("answer")||E.PlaceId==TEXT("habit")||E.PlaceId==TEXT("debt")||!A.IsValidIndex(I)?uint8(PLand):PlaceOf(A[I].Where);
 if(LureLearnOn())
 {
  NoteLure(AuBook,uint8(E.Pattern),Place,Score);++AuVer;
  UE_LOG(LogTemp,Display,TEXT("S47: hive author: learned of the bait: %s keyed %s at the %s: %.2f after %d"),E.bMaskLie?TEXT("a real act"):TEXT("the lure"),S47Hive::PatternName(E.Pattern),Place==PRoad?TEXT("road"):Place==PTown?TEXT("town"):TEXT("land"),
   AuBook.LureReact[uint8(E.Pattern)][Place],int32(AuBook.LureTrials[uint8(E.Pattern)][Place]));
 }
 if(Heard==ES47HiveHeard::Followed&&E.bLure&&LureAwayOn()&&Week>=2&&Week<=4&&AuBook.LuredNight!=E.Night)
 {
  AuBook.LuredNight=E.Night;++AuVer;
  UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the operator was drawn out: the station is theirs tonight"),E.Night);
 }
 auto O=S47J::New();
 S47J::Set(O,TEXT("t"),TEXT("bait"));S47J::Set(O,TEXT("night"),E.Night);S47J::Set(O,TEXT("pattern"),S47Hive::PatternName(E.Pattern));
 S47J::Set(O,TEXT("place"),Place==PRoad?TEXT("road"):Place==PTown?TEXT("town"):TEXT("land"));S47J::Set(O,TEXT("masked"),E.bMasked||E.bMaskLie);
 S47J::Set(O,TEXT("heard"),Heard==ES47HiveHeard::Followed?TEXT("followed"):Heard==ES47HiveHeard::Caught?TEXT("caught"):TEXT("ignored"));
 AuJournal(O);
}
void S47HiveAuthor::NoteShownId(FName Id,int32 Night)
{
 if(AuShownNight!=Night){AuShown.Reset();AuShownNight=Night;}
 AuShown.Add(Id);
 DebtNoteOn(Id); // RETREAT-DEBT-20261203: something is on (the field watch)
 // LOUD-SLOTS-20261203: the hook act came: its slot counts (a light act counts as the night's light act, S47LightAct::Note)
 if(Id==HookActName(Night)&&!S47LightAct::IsLight(Id.ToString()))S47LoudSlots::Took(S47LoudSlots::ESys::Hook,Night,false,Id.ToString());
}
bool S47HiveAuthor::ShownTonight(FName Id,int32 Night){return AuShownNight==Night&&AuShown.Contains(Id);}
void S47HiveAuthor::NoteAnswer(){if(AnswerBackOn())AubAnswerPending=true;}
void S47HiveAuthor::NoteDreadBeat(FName Beat,int32 Night)
{
 if(!AuthorOn()||Night<=0)return;
 const int32 Row=DreadRowOf(Beat);
 if(Row>=0&&!DreadNotes[Row].bSaroWrong)DebtNoteOn(NAME_None); // RETREAT-DEBT-20261203: a beat out on the land is on (the field watch)
 if(Row<0||AuthorWatches.Num()>=16)return;
 FAuthorDreadWatch W;W.Row=Row;W.Night=Night;
 AuthorWatches.Add(W);
}
bool S47HiveAuthor::DreadTonight(int32 Night,uint16& OutMask,TArray<float>& OutRank)
{
 OutMask=0;OutRank.Reset();
 if(!AuthorOn())return false;
 const FMind* Mind=S47Hive::LiveMind();
 if(!Mind)return false;
 float Rank[DreadN]={};
 if(!DreadPlan(*Mind,AuBook,Night,LureAwayOn()&&AuBook.LuredNight==Night,Mind->bLearn,OutMask,Rank))return false;
 OutRank.Append(Rank,DreadN);
 return true;
}
bool S47HiveAuthor::Opens(uint8 Draw,int32 Night)
{
 if(!AuthorOn()||Draw>=DrawN)return true;
 const FMind* Mind=S47Hive::LiveMind();
 if(!Mind)return true;
 const bool bOpen=DrawOpen(Draw,Mind->Plan,Mind->Seed,Night);
 if(!bOpen)
 {
  if(AuClosedNight!=Night){AuClosedNight=Night;AuClosedSaid=0;}
  if(!(AuClosedSaid&(1u<<Draw))){AuClosedSaid|=uint8(1u<<Draw);UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d (%s) keeps the %s closed"),Night,S47Hive::TacticName(Mind->Plan.Tactic),DrawName(Draw));}
 }
 return bOpen;
}
void S47HiveAuthor::SetCloseCraft(FCloseCraft Fn){AuCloseCraft=Fn;}
void S47HiveAuthor::SetTropes(FTropeCall Want,FTropeCall Start){AuTropeWant=Want;AuTropeStart=Start;AubTropesSet=true;}
bool S47HiveAuthor::CraftNight(const FPlan& P,bool bLure,uint8 CraftWeeks,int32 Night,int32 BarredAhead)
{
 const int32 Week=AuWeekOf(Night);
 if(P.Night!=Night||Night<5||Week<2||Week>4||P.Phase>=PhaseGone||(CraftWeeks&(1u<<(Week-1))))return false;
 if(bLure||P.Tactic==TDrawOut||P.Tactic==TWorkLand||P.Tactic==TTestOperator)return true;
 // the week must not pass without one: its last open nights take it whatever the tactic
 const int32 WeekEnd=Week>=4?27:Week*7;
 return Night>=WeekEnd-1-FMath::Max(0,BarredAhead); // (HIVE-NEXT-20261203: earlier by the Hive's quiet nights ahead)
}
double S47HiveAuthor::CraftHour(int32 Seed,int32 Night){return 22.5+3.5*double(Roll(Seed,Night,0x43524654u));}
const TCHAR* S47HiveAuthor::TropeName(ETrope T)
{
 static const TCHAR* const N[]={TEXT("none"),TEXT("pacer_lights"),TEXT("radio_sweep"),TEXT("devices_point"),TEXT("compass_channel"),TEXT("dog_wave"),TEXT("shadow_band"),TEXT("odometer_miles"),TEXT("sleep_visit"),TEXT("answer_bearing")};
 return N[FMath::Clamp(int32(T),0,9)];
}
S47HiveAuthor::ETrope S47HiveAuthor::TropeFor(const FPlan& P,int32 Seed,int32 Night,bool bAnswered)
{
 if(P.Night!=Night||P.Phase<1||P.Phase>=PhaseGone||P.Tactic>=TacticN)return ETrope::None;
 if(bAnswered)return ETrope::AnswerBearing;
 // bait (draws the operator out) or hook (where the operator is), by the tactic; two to choose from, the seed's
 static const ETrope By[TacticN][2]={
  {ETrope::PacerLights,ETrope::ShadowBand},   // watch from afar
  {ETrope::RadioSweep,ETrope::DevicesPoint},  // work the station
  {ETrope::DogWave,ETrope::CompassChannel},   // work the land
  {ETrope::PacerLights,ETrope::RadioSweep},   // draw out
  {ETrope::OdometerMiles,ETrope::DevicesPoint},// test the operator
  {ETrope::ShadowBand,ETrope::DogWave},       // cover the tracks
  {ETrope::SleepVisit,ETrope::DevicesPoint},  // take what is kept
 };
 return By[P.Tactic][Roll(Seed,Night,0x54524f50u)<.5f?0:1];
}

bool S47HiveAuthor::FakeJobRow(FS47FreeformSession& F,FString& OutId,FString& OutSource,FString& OutState)
{
 OutId.Empty();OutSource.Empty();OutState.Empty();
 if(!FakeJobOn()||AuBook.FakeNight<=0||S47Hive::GameSeed()!=F.Seed())return false;
 const double Now=F.Clock();
 const int32 Night=FS47FreeformSession::NightOf(Now);
 if(AuBook.FakeNight!=Night)return false;
 for(const FS47HiveEmission& E:S47Hive::TonightEmissions())
 {
  if(!E.bLure||E.Night!=Night||!E.bBearing||E.bAtSaro)continue;
  // on the list from half an hour before its carrier until its act's window is past
  if(Now<E.StartClock-1800.||Now>E.ActClock+S47Crosstalk::FollowAfterS)return false;
  OutId=FakeJobId(F.Day(),FS47FreeformJobs::DayCount(F.Seed(),F.Day()));
  OutSource=FakeJobSource(E.BearingDeg,E.DistanceM);
  OutState=E.Heard==ES47HiveHeard::None||E.Heard==ES47HiveHeard::Ignored?TEXT("OPEN"):TEXT("TAKEN");
  if(!AuBook.bFakeDone){AuBook.bFakeDone=true;++AuVer;UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the job card %s is on the OPS list"),Night,*OutId);}
  return true;
 }
 return false;
}

namespace S47HiveAuthorLocal
{
 void AuStepPass(US47Main* M,double Dt)
 {
  if(AuPassT<0||!M||!M->Web)return;
  AuPassT+=FMath::Clamp(Dt,0.,.25);
  const double U=FMath::Clamp(AuPassT/AuPassSecs,0.,1.);
  if(!AuCraft)AuCraft=MakeUnique<FS47UfoPresentation>(M->Web.Get());
  FS47UfoPresentation::FFrame Fr;
  Fr.Position=AuPassAt+AuPassDir*(-260.+520.*U)+FVector(0,58.+6.*FMath::Sin(U*PI),0);
  Fr.GroundTarget=FVector(Fr.Position.X,AuPassAt.Y,Fr.Position.Z);
  Fr.Forward=AuPassDir;Fr.Seconds=AuPassT;Fr.Width=13;
  Fr.Opacity=FMath::Clamp(FMath::Min(U,1.-U)*6.,0.,1.);Fr.Beam=0;Fr.NearWhite=.1;Fr.bHull=true;Fr.bCalm=M->Flow&&M->Flow->bCalmFlash;
  // HIVE-MARK3-20261203 (s47.hive.MarkRest): the Hive's own craft, the fourth lamp off its ring, lit early in the pulse
  if(M->Freeform&&S47HiveMark::RestOn())
  {
   const int32 PassNight=FS47FreeformSession::NightOf(M->Freeform->Clock());
   const S47HiveMark::FMark PassMk=S47HiveMark::For(S47HiveMark::EChannel::Lights,PassNight,M->Freeform->Seed(),true,false); // (as the craft's pulse asks)
   double PassSteps=0,PassRadK=1;
   if(PassMk.bShow&&S47HiveMark::LampSlot(PassMk.Stage,PassSteps,PassRadK))
   {
    Fr.bFourth=true;Fr.FourthSteps=PassSteps;Fr.FourthRadiusK=PassRadK;Fr.FourthPulse=S47HiveMark::FourthLampPulse(PassMk,AuPassT,.55);
    S47HiveMark::NoteShown(S47HiveMark::EChannel::Lights,PassNight);
   }
  }
  AuCraft->Show(Fr);
  if(AuPassT>=AuPassSecs)
  {
   AuCraft->Hide();
   // the whoosh and the boom of the lights going up, at the craft's scale (FS47OrbAscent)
   if(M->Audio&&M->Player)
   {
    if(!AuWhoosh)AuWhoosh=MakeUnique<FS47OrbAscent>();
    AuWhoosh->Begin(M->Audio.Get(),Fr.Position,M->Player->Pos,FS47OrbAscent::LeaveSeconds,FS47OrbAscent::LeavePace,0.,AuPassSeed);
   }
   S47Rumble::Pulse(M,.45f,1.2f,S47Rumble::Low);
   UE_LOG(LogTemp,Display,TEXT("S47: hive author: the craft has passed over the lure's place and gone up"));
   AuPassT=-1;
  }
 }
}
bool S47HiveAuthor::StartPass(US47Main* M,int32 Night,int32 Week)
{
 if(!LureHook2On()||!M||!M->Player||!M->Web||AuPassT>=0||Week<3||Week>4||(AuBook.Hook2Weeks&(1u<<(Week-1))))return false;
 AuBook.Hook2Weeks|=uint8(1u<<(Week-1));++AuVer;
 const int32 Seed=S47Hive::GameSeed();
 const double A=2.*PI*double(Roll(Seed,Night,0x50415353u));
 AuPassDir=FVector(FMath::Cos(A),0,FMath::Sin(A));AuPassAt=M->Player->Pos;AuPassSeed=uint32(Seed)^uint32(Night*7919);AuPassT=0;
 // the night holds its breath first (the ambience hushed, as the under-bed silence does)
 if(M->Audio&&M->Audio->Night.IsValid())M->Audio->Night->Hush(AuPassSecs+4.,.04,.5,3.);
 // RUMBLE: low .3 the length of the pass (S47Rumble::Pulse at the end only)
 UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d week %d nothing came where the lure pointed: a craft passes over"),Night,Week);
 return true;
}

void S47HiveAuthor::StepGame(US47Main* M,FS47FreeformSession& S,double Dt)
{
 AuStepPass(M,Dt);
 FMind* Mind=S47Hive::LiveMind();
 if(!M||!Mind)return;
 const double Clock=S.Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 // LOUD-SLOTS-20261203 (review C): the Arc's cryptid night: near it (its quiet reaches the player) it was met; not by 03:30, its slot goes back
 if(AuCryptidNight==Night&&!AuCryptidWho.IsEmpty())
 {
  if(S47Cryptid::Here()>0.)AubCryptidMet=true;
  else if(!AubCryptidMet&&FS47Happenings::NightHour(Clock)>=27.5){S47LoudSlots::Untake(S47LoudSlots::ESys::Cryptid,Night,AuCryptidWho);AuCryptidWho.Reset();}
 }
 // the answer: where the player sent it from
 if(AubAnswerPending)
 {
  AubAnswerPending=false;
  FVector2D P;
  if(S.EventPlaces&&S.EventPlaces->PlayerRoad(P))
  {
   const double DX=P.X-S47StrikeField::SaroX,DZ=P.Y-S47StrikeField::SaroZ;
   AuBook.AnswerNight=Night;AuBook.AnswerM=FMath::Sqrt(DX*DX+DZ*DZ);AuBook.AnswerDeg=FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(DX,-DZ))+360.,360.);
   if(!FMath::IsFinite(AuBook.AnswerDeg))AuBook.AnswerDeg=0;
   ++AuVer;
   UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the operator answered them from %.0f m out at %03.0f: the next lure goes there%s"),Night,AuBook.AnswerM,AuBook.AnswerDeg,AuWeekOf(Night+1)>=4?TEXT(" (week four: to the station)"):TEXT(""));
  }
 }
 // the close craft planned for tonight is said again after a Continue (S47UfoClose keeps its plans for the night only, unsaved)
 // (HIVE-MARK-20261203: said every step while it is tonight's: S47UfoClose clears its plans when a save is opened, perhaps after this step)
 if(AuBook.CraftPlanNight==Night&&(AuCraftSaid!=Night||AuCraftWired())){AuCraftSaid=Night;AuCallCraft(Night,AuBook.CraftPlanHour);}
 // HIVE-MARK-20261203 (W1): tonight's trope, the held pointers and the answer's pin said again after a Continue (the tropes keep no save)
 if(AuTropeSaid!=Night&&WiredOn()&&AuthorOn()&&CryptidNight(S47Hive::GameSeed(),Night)){AuTropeSaid=Night;AuHoldPointers(ETrope::ShadowBand,Night);} // HIVE-NEXT-20261203: a cryptid's night, after a Continue
 else if(AuBook.TropeNight==Night&&AuTropeSaid!=Night&&WiredOn()&&AuthorOn())
 {
  AuTropeSaid=Night;
  const ETrope Tr=ETrope(FMath::Clamp(int32(AuBook.TropeKind),0,9));
  AuPinAnswer(Night,AuBook.AnswerTonight==Night,AuWeekOf(Night));
  if(Tr!=ETrope::None&&AuTropeWant)AuTropeWant(TropeName(Tr),Night);
  AuHoldPointers(Tr,Night);
 }
 DebtStep(M,S,Night,Clock,AuPassT>=0); // RETREAT-DEBT-20261203: the player left a field place while something was on
 S47HiveLures::Step(M,S,Dt); // LURES-20261203: the lure's face out in the world (the truck, the open channel)
 if(!AuthorOn()){AuthorWatches.Reset();return;}
 // the dread beats: what the player did after each
 const bool bInside=S47SaroSave::InStation(M),bDriving=M->World&&M->World->bDriving,bLit=bInside&&S.HasPowerForReactiveLight();
 const FTonight& T=Mind->Now;
 for(int32 K=AuthorWatches.Num()-1;K>=0;--K)
 {
  FAuthorDreadWatch& W=AuthorWatches[K];
  if(!W.bStarted){W.bStarted=true;W.Until=Clock+AuthorWatchSeconds;W.Photos0=T.Photos;W.Invest0=T.Investigates;W.Answers0=T.Answers;W.bInside0=bInside;W.bDriving0=bDriving;W.bLit0=bLit;continue;}
  if(Clock<W.Until&&Night==W.Night)continue;
  const TCHAR* Word=TEXT("ignored");
  if(Night!=W.Night){} // (the night turned: its counts are gone; what is left is that nothing came of it)
  else if(T.Photos>W.Photos0)Word=TEXT("photographed");
  else if(T.Investigates>W.Invest0||T.Answers>W.Answers0)Word=TEXT("followed");
  else if((W.bInside0&&!bInside)||(!W.bDriving0&&bDriving))Word=TEXT("fled");
  else if((!W.bInside0&&bInside)||(!W.bLit0&&bLit))Word=TEXT("hid");
  const bool bChanged=NoteDread(AuBook,W.Row,OutcomeScore(Word));
  auto O=S47J::New();
  S47J::Set(O,TEXT("t"),TEXT("dread"));S47J::Set(O,TEXT("night"),W.Night);S47J::Set(O,TEXT("beat"),DreadNotes[W.Row].Beat);S47J::Set(O,TEXT("outcome"),Word);
  S47J::Set(O,TEXT("react"),FMath::RoundToDouble(AuBook.DreadReact[W.Row]*100.)/100.);S47J::Set(O,TEXT("trials"),int32(AuBook.DreadTrials[W.Row]));
  AuJournal(O);
  UE_LOG(LogTemp,Display,TEXT("S47: hive author: after %s the operator %s (%.2f after %d)%s"),DreadNotes[W.Row].Beat,Word,AuBook.DreadReact[W.Row],int32(AuBook.DreadTrials[W.Row]),bChanged?TEXT(": they believe it now"):TEXT(""));
  AuthorWatches.RemoveAt(K);++AuVer;
 }
}

// ---------------------------------------------------------------- the self-test (pure, bounded)

bool S47HiveAuthor::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s hive author: %s"),b?TEXT("ok"):TEXT("FAIL"),*What));bOk&=b;};
 const auto Mind=[](int32 Night,uint8 Phase,uint8 Tactic,uint8 Mood){FMind M;S47HiveCore::Reset(M,4711);M.Plan.Night=Night;M.Plan.Phase=Phase;M.Plan.Tactic=Tactic;M.Plan.Mood=Mood;M.Plan.Count=2;return M;};
 FBook B;Reset(B);
 // 1. the plan decides the ledger's beats
 {
  uint16 Draw=0,Watch=0,Test=0,Away=0,None=0;float R[DreadN];
  const bool b1=DreadPlan(Mind(10,1,TDrawOut,MCurious),B,10,false,true,Draw,R);
  const bool b2=DreadPlan(Mind(17,2,TWatchFar,MCurious),B,17,false,true,Watch,R);
  const bool b3=DreadPlan(Mind(17,2,TTestOperator,MCurious),B,17,false,true,Test,R);
  DreadPlan(Mind(10,1,TWorkLand,MCurious),B,10,true,true,Away,R);
  const bool b4=DreadPlan(Mind(10,1,TDrawOut,MCurious),B,11,false,true,None,R);
  const auto Has=[](uint16 Mk,const TCHAR* Beat){const int32 Rw=DreadRow(Beat);return Rw>=0&&((Mk>>Rw)&1)!=0;};
  Check(b1&&b2&&b3&&!b4,TEXT("a list only for the plan's own night"));
  Check(Has(Draw,TEXT("WalkieEcho"))&&Has(Draw,TEXT("TruckPulse"))&&!Has(Draw,TEXT("ArrayFaces")),TEXT("drawing out lists the lure and away beats, not the dishes"));
  Check(Has(Watch,TEXT("ArrayFaces"))&&Has(Watch,TEXT("EmptyChair"))&&!Has(Watch,TEXT("TruckPulse")),TEXT("watching lists the station's wrongness, not the truck"));
  Check(Has(Test,TEXT("NearGap"))&&!Has(Test,TEXT("EmptyChair")),TEXT("testing lists the field"));
  bool bAway=true;for(int32 I=0;I<DreadN;++I)if(DreadNotes[I].bSaroWrong)bAway&=((Away>>I)&1)!=0;
  Check(bAway,TEXT("drawn away by a lure: the station's wrongness is added to any tactic's list"));
  // the ledger under the list: only what is listed ever fires, the pacing kept
  int32 Fired=0;bool bOnly=true,bCap=true;
  for(int32 Seed=1;Seed<=6;++Seed)
  {
   S47Dread30::FLedger L;
   for(int32 Night=1;Night<=30;++Night)for(double Hour=22;Hour<30;Hour+=.5)for(const S47Dread30::FDef& D:S47Dread30::Defs())
   {
    const uint8 Tac=uint8((Seed+Night)%TacticN);
    uint16 Mk=0;DreadPlan(Mind(Night,uint8(Night>=22?3:(Night-1)/7),Tac,MCurious),B,Night,false,true,Mk,R);
    S47Dread30::FIn In;In.Seed=Seed*977;In.Night=Night;In.Hour=Hour;
    In.HiveLists=[Mk](FName Bt){const int32 Rw=DreadRowOf(Bt);return Rw<0||((Mk>>Rw)&1)!=0;};In.HiveKey=Mk;
    int32 V=-1;bool bLie=false;
    if(L.Want(In,FName(D.Beat),V,&bLie))
    {
     const bool bWasDue=L.Due(D,Night,false);
     L.Did(Night,FName(D.Beat),V,bLie);
     const int32 Rw=DreadRowOf(FName(D.Beat));
     bOnly&=Rw<0||((Mk>>Rw)&1)!=0||bWasDue||Night<S47Dread30::FirstNight;++Fired;
     bCap&=L.SignatureOn(Night)<=S47Dread30::Cap(Night);
    }
   }
  }
  Check(Fired>10&&bOnly&&bCap,FString::Printf(TEXT("six 30-night ledgers fire only the plan's beats and the week's written ones (%d fired), the ledger's caps kept"),Fired));
  // the week's musts still land with the hive's list on, whatever the tactic, the old pacing and the quiet one (no takings)
  {
   const auto BigModel=[](int32 N){return N==12||N==13||N==16||N==18||N==26;};
   bool bMust=true;FString Missed;
   for(int32 Mode=0;Mode<2;++Mode)for(int32 Seed=1;Seed<=12;++Seed)
   {
    S47Dread30::FLedger L;
    for(int32 Night=1;Night<=30;++Night)
    {
     uint16 Mk=0;DreadPlan(Mind(Night,uint8(Night>=22?3:(Night-1)/7),uint8((Seed*3+Night)%TacticN),uint8(Night%3)),B,Night,false,true,Mk,R);
     for(double Hour=20;Hour<30;Hour+=.25)for(const S47Dread30::FDef& D:S47Dread30::Defs())
     {
      S47Dread30::FIn In;In.Seed=Seed*7919;In.Night=Night;In.Hour=Hour;
      if(Mode==1){In.bQuiet=In.bRhythm=In.bBig=true;In.BigNight=BigModel;}
      In.HiveLists=[Mk](FName Bt){const int32 Rw=DreadRowOf(Bt);return Rw<0||((Mk>>Rw)&1)!=0;};In.HiveKey=0x48000000u|Mk;
      int32 V=-1;bool bLie=false;
      if(L.Want(In,FName(D.Beat),V,&bLie))L.Did(Night,FName(D.Beat),V,bLie);
     }
    }
    for(const S47Dread30::FDef& D:S47Dread30::Defs())for(int32 W=1;W<=4;++W)
     if((S47Dread30::MustMask(D,Mode==1)&(1<<(W-1)))&&L.DoneInWeek(FName(D.Beat),W)==0){bMust=false;if(Missed.Len()<200)Missed+=FString::Printf(TEXT(" %s/w%d(seed %d, mode %d)"),D.Beat,W,Seed,Mode);}
   }
   Check(bMust,TEXT("with the hive's list on, every beat still lands in each week it is written for (twelve seeds, every tactic, the old and the quiet pacing)")+Missed);
  }
  // off: the ledger exactly as before (no list is the same as every beat listed and no rank)
  bool bSame=true;
  for(int32 Seed=1;Seed<=3;++Seed)
  {
   S47Dread30::FLedger L0,L1;
   for(int32 Night=1;Night<=30;++Night)for(double Hour=22;Hour<30;Hour+=1.)for(const S47Dread30::FDef& D:S47Dread30::Defs())
   {
    S47Dread30::FIn A0;A0.Seed=Seed;A0.Night=Night;A0.Hour=Hour;S47Dread30::FIn A1=A0;A1.HiveLists=[](FName){return true;};
    int32 V0=-1,V1=-1;bool l0=false,l1=false;
    if(L0.Want(A0,FName(D.Beat),V0,&l0))L0.Did(Night,FName(D.Beat),V0,l0);
    if(L1.Want(A1,FName(D.Beat),V1,&l1))L1.Did(Night,FName(D.Beat),V1,l1);
   }
   bSame&=L0.Done.Num()==L1.Done.Num();
   for(int32 I=0;bSame&&I<L0.Done.Num();++I)bSame&=L0.Done[I].Night==L1.Done[I].Night&&L0.Done[I].Beat==L1.Done[I].Beat&&L0.Done[I].Variant==L1.Done[I].Variant;
  }
  Check(bSame,TEXT("with no list (s47.hive.Author 0) the ledger draws exactly as before"));
  // learning: a beat the player keeps ignoring is let go, one that works is written in
  FBook Lb;Reset(Lb);
  const int32 Walkie=DreadRow(TEXT("WalkieEcho")),Faces=DreadRow(TEXT("ArrayFaces"));
  for(int32 I=0;I<4;++I){NoteDread(Lb,Walkie,0.f);NoteDread(Lb,Faces,1.f);}
  uint16 Learned=0;DreadPlan(Mind(10,1,TDrawOut,MCurious),Lb,10,false,true,Learned,R);
  uint16 NoLearn=0;DreadPlan(Mind(10,1,TDrawOut,MCurious),Lb,10,false,false,NoLearn,R);
  Check(!((Learned>>Walkie)&1)&&((Learned>>Faces)&1)&&((NoLearn>>Walkie)&1),TEXT("what the player ignores leaves the list, what works joins it (only with learning)"));
  Check(OutcomeScore(TEXT("photographed"))==1.f&&OutcomeScore(TEXT("fled"))>OutcomeScore(TEXT("hid"))&&OutcomeScore(TEXT("ignored"))==0.f,TEXT("followed, photographed, fled, hid, ignored as scores"));
 }
 // 2. the draws the plan opens and closes
 {
  const FMind Cover=Mind(9,1,TCoverTracks,MCurious),Work=Mind(9,1,TWorkStation,MCurious);
  Check(!DrawOpen(DGlimpse,Cover.Plan,1,9)&&DrawOpen(DGlimpse,Work.Plan,1,9)&&DrawOpen(DGlimpse,Cover.Plan,1,10),TEXT("covering their tracks closes the glimpses; another night (no plan) is as before"));
  Check(DrawOpen(DScreenTall,Work.Plan,1,9)&&!DrawOpen(DScreenTall,Mind(9,1,TWorkLand,MCurious).Plan,1,9),TEXT("the tall one at the screen comes when they work the station, not the land"));
  Check(DrawOpen(DCowLift,Mind(17,2,TWorkLand,MCurious).Plan,1,17)&&!DrawOpen(DCowLift,Mind(17,2,TWorkStation,MCurious).Plan,1,17)&&!DrawOpen(DDuskOrb,Cover.Plan,1,9),TEXT("the cow lift with the land's sampling; the dusk lights closed while they cover their tracks"));
 }
 // 3. the lure's act by week
 {
  const TArray<FAct>& A=S47Hive::Catalog();
  const auto Id=[&A](int32 I){return A.IsValidIndex(I)?FString(A[I].Id):FString(TEXT("none"));};
  bool bW2=true,bW3=true,bW4=true,bW1=true;int32 Seen=0;
  for(int32 Seed=1;Seed<=20;++Seed)
  {
   FMind M2=Mind(9+Seed%6,1,TDrawOut,MCurious);M2.Seed=Seed;
   FMind M3=Mind(15+Seed%6,2,TDrawOut,MCurious);M3.Seed=Seed;
   FMind M4=Mind(22+Seed%6,3,TDrawOut,MCurious);M4.Seed=Seed;
   FMind M1=Mind(3,0,TDrawOut,MCurious);M1.Seed=Seed;
   const int32 I2=HookAct(A.GetData(),A.Num(),M2,B,M2.Plan.Night,true),I3=HookAct(A.GetData(),A.Num(),M3,B,M3.Plan.Night,true),I4=HookAct(A.GetData(),A.Num(),M4,B,M4.Plan.Night,true);
   bW2&=I2<0||(A[I2].Tier<=2&&(A[I2].Where&(WLand|WRoad)));
   const FString S3=Id(I3),S4=Id(I4);
   bW3&=I3<0||S3==TEXT("site_visit")||S3==TEXT("car_light")||S3==TEXT("field_visit")||S3==TEXT("highway_ufo");
   bW4&=I4<0||S4==TEXT("landing")||S4==TEXT("car_light");
   bW1&=HookAct(A.GetData(),A.Num(),M1,B,3,true)<0;
   Seen+=(I2>=0)+(I3>=0)+(I4>=0);
   FEmission E;E.ActH=21.5f;HookLure(E,A.GetData(),A.Num(),I3,M3.Plan.Night);
   bW3&=I3<0||(E.Act==I3&&E.ActH>=22.25f);
  }
  Check(Seen>=20&&bW1&&bW2&&bW3&&bW4,FString::Printf(TEXT("the lure's act by week: none in week 1, a low land act in week 2, site visit / the light over the truck in week 3 (never before 22:00), the landing or the light in week 4 (%d hooks in 60)"),Seen));
  FMind ML=Mind(12,1,TDrawOut,MCurious);
  const FEmission L=MakeLure(ML);
  Check(L.bLure&&L.Slot==MaxPlan&&L.StartH>=20.f&&L.EndH>L.StartH&&L.bBearing,TEXT("a lure of the author's own is the planner's lure, in its slot, from 20:00, with a bearing"));
 }
 // 4. the mask from week 3
 {
  const uint8 Hook=ISample|IScare;
  Check(MaskedPattern(true,2,EPLure,true,Hook,1)==EPLure&&MaskedPattern(true,3,EPLure,true,Hook,2)!=EPLure&&MaskedPattern(false,3,EPLure,true,Hook,2)==EPLure&&MaskedPattern(true,4,EPSample,false,Hook,3)==EPSample,
   TEXT("the lure keys too regular in week 2, like its act from week 3; off, always the regular beat; a real act keeps its own"));
  bool bLie=true;for(int32 Seed=0;Seed<50;++Seed){const int32 N=MaskLieNight(Seed);bLie&=N>=22&&N<=26;}
  FS47HiveEmission E;E.bLure=true;FS47HiveEmission X=E;X.bMasked=true;FS47HiveEmission R;R.bMaskLie=true;
  Check(bLie&&KeysAsLure(E)&&!KeysAsLure(X)&&KeysAsLure(R),TEXT("one night of 22-26 a real act keys as the lure; a masked lure no longer says it is too regular"));
 }
 // 5. learning per pattern and place
 {
  FBook Lb;Reset(Lb);
  NoteLure(Lb,EPLure,PRoad,1.f);NoteLure(Lb,EPLure,PRoad,1.f);NoteLure(Lb,EPLure,PRoad,1.f);NoteLure(Lb,EPSample,PLand,0.f);NoteLure(Lb,EPSample,PLand,0.f);NoteLure(Lb,EPSample,PLand,0.f);
  Check(LureWeight(Lb,EPLure,PRoad)>1.2f&&LureWeight(Lb,EPLure,PLand)==1.f&&LureWeight(Lb,EPSample,PLand)<.8f&&PlaceOf(WRoad)==PRoad&&PlaceOf(WTown)==PTown&&PlaceOf(WLand|WSaro)==PLand,
   TEXT("the bait is learned per pattern and per place (a road lure followed, a land sample ignored)"));
 }
 // 6. the job card: once, never weeks 1-2
 {
  bool bFirst=true,bNever=true;
  for(int32 Seed=0;Seed<60;++Seed){const int32 F=FakeJobFirst(Seed);bFirst&=F>=15&&F<=26;for(int32 N=1;N<15;++N)bNever&=!FakeJobMay(true,N,false,1,false);}
  Check(bFirst&&bNever&&FakeJobMay(true,20,false,18,false)&&!FakeJobMay(true,17,false,18,false)&&!FakeJobMay(true,20,true,18,false)&&!FakeJobMay(true,20,false,18,true)&&!FakeJobMay(false,20,false,18,false)&&!FakeJobMay(true,28,false,18,false),
   TEXT("the job card: never weeks 1-2 or from night 28, from its first night, never on a barred night, once (done: never again), off: never"));
  const FString Card=FakeJobId(19,3),Page=FakeJobPage(19,3,212.,3100.,TEXT("03:12"));
  Check(Card==TEXT("FF-D0020-J14")&&FakeJobSource(212.,3100.)==TEXT("FIELD CHECK / BRG 212 3.1 KM")&&Page.Contains(TEXT("SIGNED ---"))&&!Page.Contains(TEXT("- D.")),TEXT("its one wrong detail: tomorrow's day in the id, no sign-off"));
 }
 // 7. the answer's bearing
 {
  Check(AnswerAims(true,11,10,0)&&!AnswerAims(true,10,10,0)&&!AnswerAims(true,18,10,0)&&!AnswerAims(true,12,10,11)&&AnswerAims(true,11,10,11)&&!AnswerAims(false,11,10,0),TEXT("an answer brings the next lure within a week, once"));
  FBook Was=AuBook;const int32 HNight=AuHabitNight;const bool bHab=AubHabit;
  const int32 WasForce=AuForce;AuForce=1;
  bool bAim=true;
  {
  // (the HUD runs this block with s47.alien.Agenda held at 0, and S47Hive::On needs the agenda: held on here, as S47Hive's own checks do)
  const S47AlienAgenda::FTestHold AgendaOn(1,1);
  const S47Hive::FTestHold Hold(1);
  for(int32 Week=2;Week<=4;++Week)
  {
   const int32 Night=Week==4?23:Week==3?16:9;
   FMind M=Mind(Night,uint8(Week-1),TDrawOut,MCurious);
   Reset(AuBook);AuBook.AnswerTonight=Night;AuBook.AnswerDeg=212.;AuBook.AnswerM=2600.;AuHabitNight=0;
   TArray<FS47HiveEmission> Out;FS47HiveEmission X;X.Night=Night;X.bLure=true;X.bBearing=true;X.BearingDeg=40.;X.DistanceM=900.;X.Pattern=ES47HivePattern::Lure;Out.Add(X);
   ShapeGame(Out,M,1);
   bAim&=Week<4?(FMath::Abs(Out[0].BearingDeg-212.)<1e-6&&Out[0].DistanceM==2600.&&!Out[0].bAtSaro):(Out[0].bAtSaro&&!Out[0].bBearing);
  }
  }
  AuForce=WasForce;AuBook=Was;AuHabitNight=HNight;AubHabit=bHab;
  Check(bAim,TEXT("the lure after an answer points where the player answered from; in week 4 at SARO itself"));
 }
 // 8. the console line and the pass
 {
  const FString L=OpsLine(1420.371,true,212.),N=OpsLine(1420.371,false,0.);
  Check(L==TEXT("RX UNSCHED  CARRIER 1420.37 MHz  BRG 212")&&N.EndsWith(TEXT("BRG ---")),TEXT("the dry line in the OPS log"));
  bool bWait=true;for(int32 Night=1;Night<40;++Night){const double W=Hook2Wait(7,Night);bWait&=W>=180.&&W<=360.;}
  // (Now, arrived at 1000, act due at 1500, wait 200; 23:00 unless said)
  const auto Due=[](bool bOn,int32 Wk,uint8 Done,double Now,bool bCame,double Hour,bool bBusy){return Hook2Due(bOn,Wk,Done,Now,1000.,1500.,200.,bCame,Hour,bBusy);};
  Check(bWait&&!Due(true,2,0,2000.,false,23.,false)&&Due(true,3,0,2000.,false,23.,false)&&!Due(true,3,0,1600.,false,23.,false)&&!Due(true,3,4,2000.,false,23.,false)&&!Due(true,4,0,2000.,true,23.,false)
   &&!Due(true,4,0,2000.,false,21.1,false)&&!Due(true,4,0,2000.,false,23.,true)&&!Due(false,4,0,2000.,false,23.,false)&&Due(true,4,0,2000.,false,25.5,false),
   TEXT("the craft over a silent lure site: weeks 3-4, 3 to 6 minutes after its act was due (not after the arrival alone), never before 22:00, never over a taking, an event or another craft, once a week, never when the act came"));
 }
 // 8b. the week's close craft and the tropes' merge point
 {
  bool bCraft=CraftNight(Mind(10,1,TDrawOut,MCurious).Plan,false,0,10)&&!CraftNight(Mind(10,1,TDrawOut,MCurious).Plan,false,2,10)&&!CraftNight(Mind(3,0,TDrawOut,MCurious).Plan,true,0,3)
   &&!CraftNight(Mind(9,1,TWorkStation,MCurious).Plan,false,0,9)&&CraftNight(Mind(13,1,TWorkStation,MCurious).Plan,false,0,13)&&CraftNight(Mind(9,1,TWorkStation,MCurious).Plan,true,0,9);
  for(int32 Night=5;Night<31;++Night){const double H=CraftHour(3,Night);bCraft&=H>=22.5&&H<=26.;}
  Check(bCraft,TEXT("the close craft: once a week from week 2, on a night they draw the operator out (or the week's last), from 22:00"));
  Check(TropeFor(Mind(3,0,TDrawOut,MCurious).Plan,1,3,false)==ETrope::None&&TropeFor(Mind(10,1,TDrawOut,MCurious).Plan,1,10,true)==ETrope::AnswerBearing&&TropeFor(Mind(10,1,TDrawOut,MCurious).Plan,1,10,false)!=ETrope::None,
   TEXT("a trope as bait or hook from week 2 (the merge point for the tropes branch)"));
 }
 // 8c. HIVE-MARK-20261203: one craft quota with S47UfoClose (W3), the foreign OPS line (W6)
 {
  bool bQuota=true;
  for(int32 Week=2;Week<=4;++Week)for(const uint8 Tac:{uint8(TWatchFar),uint8(TWorkStation),uint8(TDrawOut)})for(int32 Seed=1;Seed<=6;++Seed)
  {
   const int32 First=Week==2?8:Week==3?15:22,Last=Week==2?14:Week==3?21:27,Quota=Week-1;
   int32 Done=0;
   for(int32 Night=First;Night<=Last;++Night)
   {
    FMind Mk=Mind(Night,uint8(Week-1),Tac,MCurious);
    const bool bLure=Roll(Seed,Night,0x51544c52u)<.3f;
    if(CraftQuotaNight(Mk.Plan,bLure,Done,Quota,Night)){++Done;bQuota&=Week<4||Night<=24;}
   }
   bQuota&=Done==Quota;
  }
  bQuota&=!CraftQuotaNight(Mind(6,0,TDrawOut,MCurious).Plan,true,0,1,6)&&!CraftQuotaNight(Mind(25,3,TDrawOut,MCurious).Plan,true,0,3,25);
  Check(bQuota,TEXT("the close craft's one quota: the Hive picks the nights and never fewer (1, 2, 3 in weeks 2, 3, 4; week 4 only nights 22-24; none in week 1)"));
  S47HiveMark::FMark M2;M2.Stage=S47HiveMark::EStage::Fourth;M2.bShow=true;
  S47HiveMark::FMark M3=M2;M3.Stage=S47HiveMark::EStage::FourthFirst;M3.bMirror=true;
  S47HiveMark::FMark M4=M2;M4.Stage=S47HiveMark::EStage::FourthIsYou;
  S47HiveMark::FMark MOff=M2;MOff.bShow=false;
  const FString L2=OpsMarkLine(M2,1420.371,true,212.,-31),L3=OpsMarkLine(M3,1420.371,true,212.,-20),L4=OpsMarkLine(M4,1420.371,false,0.,0),LOff=OpsMarkLine(MOff,1420.471,true,47.,-31);
  const double S2=OpsStamp(M2,86400.*3+23*3600+41*60+7,0.,false),S3=OpsStamp(M3,86400.*3+22*3600+10*60,86400.*3+23*3600+41*60+5,false),S4=OpsStamp(M4,22*3600.,23*3600.,true);
  const double SNo=OpsStamp(M3,0.,23*3600+47*60+12,false);
  Check(L2==TEXT("1420.37  212  -31 LY  .  .  . .")&&L3==TEXT("1420.37  212  -20 LY  . .  .  .")&&L4==TEXT("1420.37  ---  -0 LY  .  .  . .")&&!LOff.Contains(TEXT("47"))&&LOff.EndsWith(TEXT("LY"))
   &&!L2.Contains(TEXT("RX"))&&!L2.Contains(TEXT("CARRIER"))&&S2==23*3600+41*60+7&&S3==23*3600+41*60+44&&S4==2*3600+14*60+44&&int32(SNo)/60%60!=47,
   TEXT("the line that does not belong: no sender, a frequency, a bearing or ---, light years, the mark when shown (mirrored in week 3); its stamp now in week 2, the act's due time with 44 seconds from week 3, once 02:14:44; never 47"));
 }
 // N-43 (s47.hive.OpsYou): week 4's bearing is the player's own, 900 m east of SARO 090, at SARO 000, never 47; off, ---
 {
  S47HiveMark::FMark M4;M4.Stage=S47HiveMark::EStage::FourthIsYou;M4.bShow=true;
  double Deg=0,M=0;
  const bool bEast=OpsYouBearing(true,S47StrikeField::SaroX+900.,S47StrikeField::SaroZ,Deg,M);
  const FString LEast=OpsMarkLine(M4,1420.371,bEast,Deg,0);
  const bool bHome=OpsYouBearing(true,S47StrikeField::SaroX+20.,S47StrikeField::SaroZ-10.,Deg,M);
  const FString LHome=OpsMarkLine(M4,1420.371,bHome,Deg,0);
  const double R=FMath::DegreesToRadians(147.);
  const bool bBad=OpsYouBearing(true,S47StrikeField::SaroX+1000.*FMath::Sin(R),S47StrikeField::SaroZ-1000.*FMath::Cos(R),Deg,M);
  const FString L47=OpsMarkLine(M4,1420.371,bBad,Deg,0);
  const bool bOff=!OpsYouBearing(false,S47StrikeField::SaroX+900.,S47StrikeField::SaroZ,Deg,M);
  const FString LOffYou=OpsMarkLine(M4,1420.371,!bOff,0.,0);
  const S47HiveAuthorLocal::FYouSlot Saved2=S47HiveAuthorLocal::YouRing[2]; // (the ring is the game's: put its slot 2 back after)
  OpsYouNote(77,2*3600.+14*60,S47StrikeField::SaroX+900.,S47StrikeField::SaroZ);
  double Rx=0,Rz=0;
  const bool bRing=OpsYouAt(77,2*3600.+50*60,Rx,Rz)&&FMath::IsNearlyEqual(Rx,S47StrikeField::SaroX+900.)&&!OpsYouAt(78,2*3600.,Rx,Rz)&&!OpsYouAt(77,5*3600.,Rx,Rz);
  S47HiveAuthorLocal::YouRing[2]=Saved2;
  Check(LEast.StartsWith(TEXT("1420.37  090  "))&&LHome.StartsWith(TEXT("1420.37  000  "))&&L47.StartsWith(TEXT("1420.37  148  "))&&!L47.Contains(TEXT("047"))&&bOff&&LOffYou.StartsWith(TEXT("1420.37  ---  "))&&bRing,
   TEXT("s47.hive.OpsYou: week 4's bearing is where the player stood (900 m east 090, at SARO 000, 147 reads 148); off, ---; the ring keeps one place per hour per night"));
 }
 // N-58 (s47.hive.LightReports): the light's row; seen and glimpsed write it, missed none; 900 m east reads 090, never 047, no :47 clock
 {
  FString Ln,Ln2,Ln3,Ln4;
  using V=S47Gaze::EVerdict;
  const bool bSeen=LightReportFor(V::Seen,10,22*3600.+41*60,true,S47StrikeField::SaroX+900.,S47StrikeField::SaroZ,Ln);
  const bool bGlimpse=LightReportFor(V::Glimpsed,10,23*3600.+47*60,true,S47StrikeField::SaroX+900.,S47StrikeField::SaroZ,Ln2);
  const bool bMissed=!LightReportFor(V::Missed,10,22*3600.,true,S47StrikeField::SaroX+900.,S47StrikeField::SaroZ,Ln3)&&Ln3.IsEmpty();
  const bool bOtherNight=!LightReportFor(V::Seen,11,22*3600.,true,S47StrikeField::SaroX+900.,S47StrikeField::SaroZ,Ln3);
  const double R=FMath::DegreesToRadians(147.);
  const bool b47=LightReportFor(V::Seen,10,1*3600.+10*60,true,S47StrikeField::SaroX+1000.*FMath::Sin(R),S47StrikeField::SaroZ-1000.*FMath::Cos(R),Ln4);
  const bool bNone=LightReportFor(V::Seen,10,22*3600.+5*60,false,0.,0.,Ln3)&&Ln3==TEXT("SUBJECT LOGGED  22:05  BRG ---  HELD"); // (no place known)
  Check(bNone&&bSeen&&Ln==TEXT("SUBJECT LOGGED  22:41  BRG 090  HELD")&&bGlimpse&&Ln2.Contains(TEXT("23:48"))&&!Ln2.Contains(TEXT(":47"))&&bMissed&&bOtherNight&&b47&&Ln4.Contains(TEXT("BRG 148"))&&!Ln4.Contains(TEXT("47")),
   TEXT("s47.hive.LightReports: seen and glimpsed give the row (22:41, 090; no place known BRG ---), missed none, only night 10, 23:47 reads 23:48, 147 reads 148"));
 }
 // 9. the words: no forbidden ones in what the player can read
 {
  bool bClean=true;
  S47HiveMark::FMark Wm;Wm.Stage=S47HiveMark::EStage::Fourth;Wm.bShow=true;
  for(const FString& W:{FakeJobPage(19,3,47.,1200.,TEXT("02:10")),FakeJobSource(47.,1200.),OpsLine(1420.1,true,47.),OpsMarkLine(Wm,1420.1,true,47.,-31)})
  {
   const FString Low=W.ToLower();
   for(const TCHAR* Bad:{TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("silhouette"),TEXT("dale"),TEXT("grey"),TEXT("jeep")})bClean&=!Low.Contains(Bad);
   bClean&=!W.Contains(TEXT("BRG 047"));
  }
  Check(bClean,TEXT("the card and the log line are plain station words (and a bearing never reads 47)"));
 }
 // 11. HIVE-NEXT-20261203 (s47.hive.CryptidQuiet): a cryptid's night is one of weeks 2-3 with its body out by its own rule, planned calm
 {
  int32 Found=0;bool bRight=true;
  {
   const S47Cryptid::FTestHold CqArc(1,1);
   for(int32 Seed=1;Seed<=40;++Seed)for(int32 Night=1;Night<=30;++Night)
   {
    const TCHAR* Who=nullptr;
    if(!CryptidNightOf(Seed,Night,&Who))continue;
    ++Found;bRight&=Night>=8&&Night<=CryptidQuietLast&&Who!=nullptr;
   }
   // the craft quota is made up on the nights the Hive acts on: every week 2-4 gets its whole quota, never on a cryptid's night
   for(int32 Week=2;Week<=4;++Week)for(const uint8 Tac:{uint8(TWatchFar),uint8(TWorkStation),uint8(TDrawOut)})for(int32 Seed=1;Seed<=40;++Seed)
   {
    const int32 First=Week==2?8:Week==3?15:22,Last=Week==2?14:Week==3?21:27,Quota=Week-1,End=Week>=4?24:Week*7;
    int32 Done=0;bool bAny=false;uint8 Weeks=0;
    for(int32 Night=First;Night<=Last;++Night)
    {
     if(CryptidNightOf(Seed,Night))continue;
     FMind Mk=Mind(Night,uint8(Week-1),Tac,MCurious);
     const bool bLure=Roll(Seed,Night,0x51544c52u)<.3f;
     if(CraftQuotaNight(Mk.Plan,bLure,Done,Quota,Night,CryptidAhead(Seed,Night,End,true)))++Done;
     if(CraftNight(Mk.Plan,bLure,Weeks,Night,CryptidAhead(Seed,Night,Week>=4?27:Week*7,true))){Weeks|=uint8(1u<<(Week-1));bAny=true;}
    }
    bRight&=Done==Quota&&bAny;
   }
  }
  const TArray<FAct>& CqActs=S47Hive::Catalog();
  FMind CqFresh;S47HiveCore::Reset(CqFresh,4711);
  bool bCalm=true;
  for(int32 Night=8;Night<=21;++Night){FMind Cq=CqFresh;PlanNight(CqActs.GetData(),CqActs.Num(),Cq,Night,uint8((Night-1)/7),true,nullptr);bCalm&=!Cq.Plan.bLure&&Cq.Plan.Count<=MinPlan&&Cq.Plan.Count>=1;}
  const int32 WasForce=AuForce;AuForce=0;
  bool bOff=true;for(int32 Night=8;Night<=21;++Night)bOff&=!CryptidNight(7,Night);
  AuForce=WasForce;
  bool bNoQuiet=true;{const S47Cryptid::FTestHold Cq0(0,-1);for(int32 Night=8;Night<=21;++Night)bNoQuiet&=!CryptidNight(7,Night);}
  bool bNoArc=true;{const S47Cryptid::FTestHold Cq1(1,0);for(int32 Night=8;Night<=21;++Night)bNoArc&=!CryptidNight(7,Night);}
  Check(bRight&&bCalm&&bOff&&bNoQuiet&&bNoArc&&(Found>0||!S47EarlyJN::Early()),FString::Printf(TEXT("with s47.cryptid.Arc 1 a cryptid's night (%d in 40 games) is Red Hill's or the grade's in weeks 2-3; the Hive plans it calm (no lure, the least acts) and every week 2-4 still gets its whole craft quota on other nights (40 games, three tactics); Arc 0, s47.hive.CryptidQuiet 0 or s47.cryptid.Quiet 0: as before"),Found));
 }
 // 10. the save (on a book of its own: the live one is never touched)
 {
  FBook Bk;Reset(Bk);Bk.DreadReact[2]=.9f;Bk.DreadTrials[2]=4;Bk.LureReact[EPLure][PRoad]=.8f;Bk.LureTrials[EPLure][PRoad]=3;Bk.LuredNight=12;Bk.AnswerNight=11;Bk.AnswerDeg=200.;Bk.AnswerM=1800.;Bk.FakeNight=19;Bk.bFakeDone=true;Bk.Hook2Weeks=4;
  Bk.CraftDone[3]=2;Bk.MarkShown[9]=uint16(1u<<3);Bk.MarkNoticed[0]=2; // HIVE-MARK-20261203
  FBook Back;LoadBook(Back,SaveBook(Bk));
  const bool bSame=Back.CraftDone[3]==2&&Back.MarkShown[9]==8&&Back.MarkNoticed[0]==2&&Back.DreadTrials[2]==4&&FMath::IsNearlyEqual(Back.DreadReact[2],.9f)&&Back.LureTrials[EPLure][PRoad]==3&&Back.LuredNight==12&&Back.AnswerNight==11&&Back.FakeNight==19&&Back.bFakeDone&&Back.Hook2Weeks==4;
  FBook Fresh;LoadBook(Fresh,S47J::FObj());
  FBook Empty;Reset(Empty);
  Check(bSame&&Fresh.DreadTrials[2]==0&&Fresh.FakeNight==0&&!SaveBook(Empty).IsValid(),TEXT("saved in the hive's block and loaded back; an older save starts fresh; nothing learned, nothing written"));
 }
 return bOk;
}
