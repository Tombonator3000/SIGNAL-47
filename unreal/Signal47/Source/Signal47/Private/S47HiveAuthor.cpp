// HIVE-AUTHOR-20261203: see the header.
#include "S47HiveAuthor.h"
#include "HAL/IConsoleManager.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47Crosstalk.h"
#include "S47Dread30.h"
#include "S47DreadHaunt.h"
#include "S47EventPlaces.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformJobs.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47OpenLand.h"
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

namespace S47HiveAuthorLocal
{
 using namespace S47HiveCore;
 using S47HiveAuthor::FBook;
 TAutoConsoleVariable<int32> CvAuthor(TEXT("s47.hive.Author"),1,TEXT("HIVE-AUTHOR-20261203 (Tom 2 Dec: «Hive må være hjernen»): 1 with s47.alien.Hive the hive authors the night: the dread ledger fires only the signature beats tonight's plan lists (by its tactic: watching wants the station's wrongness, drawing out the lure and what happens while you are away, testing the field; by its mood and what worked on this player), within the ledger's own caps, barred nights and rhythm; the glimpses, the tall one at the PC screen, the cow lift and the dusk lights' night are opened or closed by the plan; what the player did after each beat (followed, photographed, fled, hid, ignored) is learned. 0: as before (the ledger and the draws on their own)."));
 TAutoConsoleVariable<int32> CvHook(TEXT("s47.hive.LureHook"),1,TEXT("HIVE-AUTHOR-20261203 (aliens-horror E4.1): 1 the hive's lure always leads to an act chosen by the week (week 2 a low land act, week 3 the site visit or the light over the truck, week 4 the waiting landing or the light; near contact never before 22:00 or night 5; every gate as ever) and, caught or followed, that act comes as a planned beat would; no lures from night 28. 0: as before (the lure's act is the plan's last, if it is out on the land)."));
 TAutoConsoleVariable<int32> CvAway(TEXT("s47.hive.LureAway"),1,TEXT("HIVE-AUTHOR-20261203 (E4.2): 1 a lure followed out in weeks 2-4 puts the station's wrongness (the night operator, the empty chair, the wrong call, the dishes, the lights) first on tonight's dread list: something visits SARO while you were drawn away. Needs s47.hive.Author. 0: as before."));
 TAutoConsoleVariable<int32> CvMask(TEXT("s47.signal.LureMask"),1,TEXT("HIVE-AUTHOR-20261203 (E4.3): 1 from week 3 the lure keys like the act it leads to (the too-regular beat is gone), and once in week 4 a real act keys as a lure. 0: as before (the lure always the clean regular beat)."));
 TAutoConsoleVariable<int32> CvLearn(TEXT("s47.hive.LureLearn"),1,TEXT("HIVE-AUTHOR-20261203 (E4.4): 1 the hive learns which bait bites per pattern and per place (land, road, town) and chooses the lure's act by it; from week 3 the lure points at the player's habit spot when one is known (S47DreadHaunt's cells, read only). 0: as before."));
 TAutoConsoleVariable<int32> CvHook2(TEXT("s47.signal.LureHook2"),1,TEXT("HIVE-AUTHOR-20261203 (E4.5): 1 in weeks 3-4, arrived where a lure pointed and its act has not come after 3 to 6 minutes of the clock: the night hushes and a craft passes over the place, silent, then the whoosh and the boom (CE1, no danger), and its marks are left; at most once a week. 0: as before."));
 TAutoConsoleVariable<int32> CvAnswer(TEXT("s47.hive.AnswerBack"),1,TEXT("HIVE-AUTHOR-20261203 (D3, E4.6): 1 a CE5 answer (the take sent back out, the lamp or the walkie on channel 3 at their lights) brings the next lure, within a week, to the bearing the player answered from; in week 4 to SARO itself (the craft over the yard). 0: as before (the answer only moves the hive's numbers)."));
 TAutoConsoleVariable<int32> CvOps(TEXT("s47.hive.LureOps"),1,TEXT("HIVE-AUTHOR-20261203 (Tom 2 Dec: does the signal come to a player who only works the OPS PC?): 1 from week 2 a carrier on the air leaves one dry, unexplained line in the OPS console log, caught or not (RX UNSCHED  CARRIER f MHz  BRG d), at most three a night. 0: nothing in the log."));
 TAutoConsoleVariable<int32> CvFake(TEXT("s47.hive.FakeJob"),1,TEXT("HIVE-AUTHOR-20261203: 1 once a game, on a night of week 3 or 4 that is not a big night, a week case's night or a quiet night, the hive's lure is an ordinary-looking job card on OPS / DAILY WORK (one wrong detail: tomorrow's day in its id, an issue time still to come, no sign-off); taking it circles the lure's place on the map, and driving out leads into the lure's hook. Never in weeks 1-2. 0: none."));
 int32 Force=-1; // the self-test's hold: every switch at this value

 FBook Book;
 uint32 Ver=1;
 bool bAnswerPending=false;
 S47HiveAuthor::FCloseCraft CloseCraft=nullptr;
 S47HiveAuthor::FTropeCall TropeWant=nullptr,TropeStart=nullptr;
 bool CallCraft(int32 Night,double Hour)
 {
  if(CloseCraft)return CloseCraft(Night,Hour);
#if S47_HAS_UFOCLOSE
  return S47UfoClose::PlanCraft(Night,Hour);
#else
  return false; // TODO(close craft): S47UfoClose::PlanCraft(Night, Hour) once claude/ufo-close-20261203 is merged (wired by __has_include)
#endif
 }
 // what came tonight (the hook acts' outcomes, LureHook2's wait)
 int32 ShownNight=0;TSet<FName> Shown;
 // the dread watches: a beat that came, and what the player did after it
 struct FDreadWatch{int32 Row=-1,Night=0;double Until=0;int32 Photos0=0,Invest0=0,Answers0=0;bool bInside0=false,bDriving0=false,bLit0=false,bStarted=false;};
 TArray<FDreadWatch> Watches;
 constexpr double WatchSeconds=1800.;
 int32 ClosedNight=0;uint8 ClosedSaid=0;
 // the craft over the lure's site
 TUniquePtr<FS47UfoPresentation> Craft;TUniquePtr<FS47OrbAscent> Whoosh;
 double PassT=-1;FVector PassAt=FVector::ZeroVector,PassDir=FVector(1,0,0);uint32 PassSeed=0;
 constexpr double PassSecs=11.;
 // the player's habit spot (road-local), once a night
 int32 HabitNight=0;bool bHabit=false;FVector2D Habit=FVector2D::ZeroVector;

 bool Sw(const TAutoConsoleVariable<int32>& V){return Force>=0?Force!=0:V.GetValueOnGameThread()!=0;}
 int32 Bits(uint16 M){int32 N=0;for(;M;M&=uint16(M-1))++N;return N;}
 int32 Find(const TArray<FAct>& A,const TCHAR* Id){for(int32 I=0;I<A.Num();++I)if(SameId(A[I].Id,Id))return I;return -1;}
 int32 FindIn(const FAct* A,int32 N,const TCHAR* Id){for(int32 I=0;I<N;++I)if(SameId(A[I].Id,Id))return I;return -1;}
 int32 WeekOf(int32 Night){return Night<=0?0:Night>30?0:Night>=22?4:(Night-1)/7+1;}
 void Journal(const S47J::FObj& O){S47Hive::Journal(S47J::Write(O));}
 bool Forced();
}

using namespace S47HiveAuthorLocal;

bool S47HiveAuthorLocal::Forced(){return Book.bHookForced&&(S47HiveAuthor::AnswerBackOn()||S47HiveAuthor::FakeJobOn());}

bool S47HiveAuthor::AuthorOn(){return Sw(CvAuthor)&&S47Hive::On();}
bool S47HiveAuthor::LureHookOn(){return Sw(CvHook)&&S47Hive::On();}
bool S47HiveAuthor::LureAwayOn(){return Sw(CvAway)&&AuthorOn();}
bool S47HiveAuthor::LureMaskOn(){return Sw(CvMask)&&S47Hive::On();}
bool S47HiveAuthor::LureLearnOn(){return Sw(CvLearn)&&S47Hive::On();}
bool S47HiveAuthor::LureHook2On(){return Sw(CvHook2)&&S47Hive::On();}
bool S47HiveAuthor::AnswerBackOn(){return Sw(CvAnswer)&&S47Hive::On();}
bool S47HiveAuthor::LureOpsOn(){return Sw(CvOps)&&S47Hive::On();}
bool S47HiveAuthor::FakeJobOn(){return Sw(CvFake)&&S47Hive::On();}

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
 if(bLearn)for(int32 I=0;I<DreadN;++I)if(((Mask>>I)&1)&&B.DreadTrials[I]>=LearnFrom&&B.DreadReact[I]<=IgnoresAt&&Bits(Mask)>2)Mask&=uint16(~(1u<<I));
 // the mood: a cautious mind keeps off its heaviest, a bold one adds the best of the rest
 if(P.Mood==MCautious&&Bits(Mask)>2)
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
int32 S47HiveAuthor::HookAct(const FAct* A,int32 N,const FMind& M,const FBook& B,int32 Night,bool bLearn)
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
  const int32 I=FindIn(A,N,List[K].Id);
  if(I<0)continue;
  const FAct& X=A[I];
  if(!X.bCrew||Night<X.FromNight||(X.ToNight>0&&Night>X.ToNight)||(X.Tier>=3&&Night<5)||!(X.Where&(WLand|WRoad)))continue;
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
FEmission S47HiveAuthor::MakeLure(const FMind& M)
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
FString S47HiveAuthor::FakeJobId(int32 Day,int32 Cards){return FString::Printf(TEXT("FF-D%04d-J%d"),FMath::Max(1,Day)+1,FMath::Clamp(Cards,0,8)+1);}
namespace S47HiveAuthorLocal
{
 int32 Whole(double Deg){int32 W=FMath::RoundToInt(FMath::Fmod(FMath::Fmod(Deg,360.)+360.,360.))%360;if(W%100==47)W=(W+1)%360;return W;} // (as CROSSTALK writes a bearing)
}
FString S47HiveAuthor::FakeJobSource(double BearingDeg,double Metres)
{
 return FString::Printf(TEXT("FIELD CHECK / BRG %03d %.1f KM"),Whole(BearingDeg),FMath::Clamp(Metres,0.,99000.)/1000.);
}
FString S47HiveAuthor::FakeJobPage(int32 Day,int32 Cards,double BearingDeg,double Metres,const FString& IssuedClock)
{
 return FString::Printf(TEXT("SARO OPS / DAILY WORK\nJOB %s / FIELD CHECK\nCARRIER LOGGED OFF THE CARD. CONFIRM AT THE SOURCE.\nBEARING %03d FROM SARO, %.1f KM.\nDRIVE OUT, LISTEN, NOTE THE TIME.\nISSUED %s\nSIGNED ---"),
  *FakeJobId(Day,Cards),Whole(BearingDeg),FMath::Clamp(Metres,0.,99000.)/1000.,*IssuedClock);
}
FString S47HiveAuthor::OpsLine(double Mhz,bool bBearing,double Deg)
{
 const double F=FMath::IsFinite(Mhz)?Mhz:0.;
 return bBearing?FString::Printf(TEXT("RX UNSCHED  CARRIER %.2f MHz  BRG %03d"),F,Whole(Deg)):FString::Printf(TEXT("RX UNSCHED  CARRIER %.2f MHz  BRG ---"),F);
}
double S47HiveAuthor::Hook2Wait(int32 Seed,int32 Night){return 180.+180.*double(Roll(Seed,Night,0x484b3257u));}
bool S47HiveAuthor::Hook2Due(bool bOn,int32 Week,uint8 WeeksDone,double SinceArrive,double Wait,bool bActCame)
{
 return bOn&&Week>=3&&Week<=4&&!(WeeksDone&(1u<<(Week-1)))&&!bActCame&&FMath::IsFinite(SinceArrive)&&SinceArrive>=Wait;
}

// ---------------------------------------------------------------- the game

S47HiveAuthor::FBook& S47HiveAuthor::Live(){return Book;}
uint32 S47HiveAuthor::Version(){return Ver;}
void S47HiveAuthor::StopGame()
{
 Watches.Reset();Shown.Reset();ShownNight=0;ClosedNight=0;ClosedSaid=0;bAnswerPending=false;HabitNight=0;bHabit=false;
 if(Craft)Craft->Hide();
 PassT=-1;
}
void S47HiveAuthor::Begin(const S47J::FObj& Saved)
{
 StopGame();
 Reset(Book);++Ver;
 if(!Saved.IsValid())return;
 const auto F01=[](double V,float D){return FMath::IsFinite(V)?float(FMath::Clamp(V,0.,1.)):D;};
 {
  const TArray<double> R=S47J::Nums(Saved,TEXT("dreadReact")),T=S47J::Nums(Saved,TEXT("dreadTrials"));
  for(int32 I=0;I<DreadN&&I<R.Num()&&I<T.Num();++I){Book.DreadReact[I]=F01(R[I],.5f);Book.DreadTrials[I]=uint8(FMath::Clamp(int32(T[I]),0,250));}
 }
 {
  const TArray<double> R=S47J::Nums(Saved,TEXT("lureReact")),T=S47J::Nums(Saved,TEXT("lureTrials"));
  for(int32 I=0;I<PatternN*PlaceN&&I<R.Num()&&I<T.Num();++I){Book.LureReact[I/PlaceN][I%PlaceN]=F01(R[I],.5f);Book.LureTrials[I/PlaceN][I%PlaceN]=uint8(FMath::Clamp(int32(T[I]),0,250));}
 }
 const auto N=[&Saved](const TCHAR* K){return FMath::Clamp(S47J::Int(Saved,K),0,100000);};
 Book.LuredNight=N(TEXT("luredNight"));Book.AnswerNight=N(TEXT("answerNight"));Book.AnswerUsed=N(TEXT("answerUsed"));Book.AnswerTonight=N(TEXT("answerTonight"));
 Book.AnswerDeg=FMath::Fmod(FMath::Abs(S47J::Num(Saved,TEXT("answerDeg"))),360.);Book.AnswerM=FMath::Clamp(S47J::Num(Saved,TEXT("answerM")),0.,20000.);
 if(!FMath::IsFinite(Book.AnswerDeg))Book.AnswerDeg=0;
 if(!FMath::IsFinite(Book.AnswerM))Book.AnswerM=0;
 Book.FakeNight=N(TEXT("fakeNight"));Book.bFakeDone=S47J::Bool(Saved,TEXT("fakeDone"));
 Book.Hook2Weeks=uint8(N(TEXT("hook2Weeks"))&15);Book.CraftWeeks=uint8(N(TEXT("craftWeeks"))&15);
 Book.HookNight=N(TEXT("hookNight"));Book.bHookForced=S47J::Bool(Saved,TEXT("hookForced"));
 Book.HookAct=int16(Find(S47Hive::Catalog(),*S47J::Str(Saved,TEXT("hookAct"))));
 if(Book.HookAct<0)Book.HookNight=0;
}
S47J::FObj S47HiveAuthor::Save()
{
 auto O=S47J::New();
 bool bAny=false;
 {TArray<double> R,T;for(int32 I=0;I<DreadN;++I){R.Add(Book.DreadReact[I]);T.Add(Book.DreadTrials[I]);bAny|=Book.DreadTrials[I]>0;}S47J::Set(O,TEXT("dreadReact"),R);S47J::Set(O,TEXT("dreadTrials"),T);}
 {TArray<double> R,T;for(int32 P=0;P<PatternN;++P)for(int32 L=0;L<PlaceN;++L){R.Add(Book.LureReact[P][L]);T.Add(Book.LureTrials[P][L]);bAny|=Book.LureTrials[P][L]>0;}S47J::Set(O,TEXT("lureReact"),R);S47J::Set(O,TEXT("lureTrials"),T);}
 const auto SetN=[&O,&bAny](const TCHAR* K,int32 V){if(V!=0){S47J::Set(O,K,V);bAny=true;}};
 SetN(TEXT("luredNight"),Book.LuredNight);SetN(TEXT("answerNight"),Book.AnswerNight);SetN(TEXT("answerUsed"),Book.AnswerUsed);SetN(TEXT("answerTonight"),Book.AnswerTonight);
 if(Book.AnswerNight>0){S47J::Set(O,TEXT("answerDeg"),Book.AnswerDeg);S47J::Set(O,TEXT("answerM"),Book.AnswerM);}
 SetN(TEXT("fakeNight"),Book.FakeNight);if(Book.bFakeDone){S47J::Set(O,TEXT("fakeDone"),true);bAny=true;}
 SetN(TEXT("hook2Weeks"),Book.Hook2Weeks);SetN(TEXT("craftWeeks"),Book.CraftWeeks);
 const TArray<FAct>& A=S47Hive::Catalog();
 if(Book.HookNight>0&&A.IsValidIndex(Book.HookAct)){S47J::Set(O,TEXT("hookNight"),Book.HookNight);S47J::Set(O,TEXT("hookAct"),A[Book.HookAct].Id);if(Book.bHookForced)S47J::Set(O,TEXT("hookForced"),true);bAny=true;}
 return bAny?O:S47J::FObj();
}

void S47HiveAuthor::PrepareNight(US47Main* M,FS47FreeformSession& S,int32 Night)
{
 // the job card: missed nights spend it (never more than once a game)
 if(Book.FakeNight>0&&Book.FakeNight<Night&&!Book.bFakeDone){Book.bFakeDone=true;++Ver;}
 if(FakeJobOn()&&Book.FakeNight==0&&!Book.bFakeDone)
 {
  bool bBarred=S.QuietNight(Night)||(S.Happenings&&S.Happenings->BigOwns(Night));
  bBarred|=S.WeekCase&&S.WeekCase->CaseNight()==Night;
  bBarred|=S.WeekPost&&S.WeekPost->PostNow().Night==Night;
  bBarred|=S.WeekChurch&&S.WeekChurch->PlannedNight()==Night;
  bBarred|=FS47WeekCaseField::CrosstalkHook(S.WeekField.Get(),Night);
  if(FakeJobMay(true,Night,false,FakeJobFirst(S.Seed()),bBarred)){Book.FakeNight=Night;++Ver;UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the lure goes out as a job card on OPS"),Night);}
 }
 // the player's habit spot out on the land (S47DreadHaunt's cells, read only), once a night
 HabitNight=Night;bHabit=false;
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
   Best=I;Habit=FVector2D(Rx,Rz);bHabit=true;
  }
 }
 (void)M;
}

void S47HiveAuthor::OnPlan(int32 Night)
{
 FMind* Mind=S47Hive::LiveMind();
 if(!Mind||Mind->Plan.Night!=Night)return;
 const TArray<FAct>& A=S47Hive::Catalog();
 const int32 Week=WeekOf(Night);
 Book.HookNight=Night;Book.HookAct=-1;Book.bHookForced=false;
 const bool bAnswer=AnswerAims(AnswerBackOn(),Night,Book.AnswerNight,Book.AnswerUsed)&&Mind->Plan.Phase>=1;
 const bool bFake=FakeJobOn()&&Book.FakeNight==Night&&!Book.bFakeDone;
 if(bAnswer){Book.AnswerUsed=Night;Book.AnswerTonight=Night;}
 if(LureHookOn()||bAnswer||bFake)Book.HookAct=int16(HookAct(A.GetData(),A.Num(),*Mind,Book,Night,LureLearnOn()));
 // week four: the answer is answered at the station itself, the craft over the yard
 if(bAnswer&&Week>=4){const int32 Pass=Find(A,TEXT("close_pass"));if(Pass>=0)Book.HookAct=int16(Pass);}
 Book.bHookForced=(bAnswer||bFake)&&Night<28;
 // the week's close craft (S47UfoClose::PlanCraft), on the night the hive draws the operator out
 if(LureHookOn()&&CraftNight(Mind->Plan,Mind->Plan.bLure||Book.bHookForced,Book.CraftWeeks,Night))
 {
  double Hour=CraftHour(Mind->Seed,Night);
  if(A.IsValidIndex(Book.HookAct))Hour=FMath::Max(Hour,22.25); // (never before 22:00)
  if(CallCraft(Night,Hour)){Book.CraftWeeks|=uint8(1u<<(Week-1));UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the week's close craft planned at %.2f h"),Night,Hour);}
 }
 // MERGE POINT (claude/ufo-tropes-20261203): tonight's trope as bait or hook
 if(AuthorOn())
 {
  const ETrope Tr=TropeFor(Mind->Plan,Mind->Seed,Night,bAnswer);
  if(Tr!=ETrope::None&&TropeWant&&TropeStart&&TropeWant(TropeName(Tr),Night)&&TropeStart(TropeName(Tr),Night))
   UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the trope %s is tonight's bait"),Night,TropeName(Tr));
 }
 ++Ver;
 if(Book.HookAct>=0||Book.bHookForced)
  UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the lure's hook is %s%s%s"),Night,A.IsValidIndex(Book.HookAct)?A[Book.HookAct].Id:TEXT("none"),bAnswer?TEXT(", sent where the operator answered from"):TEXT(""),bFake?TEXT(", as a job card"):TEXT(""));
}
int32 S47HiveAuthor::Shape(const TArray<FAct>& A,const FMind& M,FEmission* Em,int32 EmN)
{
 const FPlan& P=M.Plan;
 if(!Em||EmN<0||P.Night<=0)return EmN;
 const bool bHook=LureHookOn(),bMine=Book.HookNight==P.Night&&Forced();
 int32 Lure=-1;
 for(int32 K=0;K<EmN;++K)if(Em[K].bLure)Lure=K;
 // a lure of the author's own: an answer to answer, the job card
 if(Lure<0&&bMine&&EmN<MaxEmit&&P.Phase>=1&&P.Phase<PhaseGone){Em[EmN]=MakeLure(M);Lure=EmN++;}
 // no lures once they are leaving (nights 28-30: only that they go)
 if(Lure>=0&&bHook&&P.Night>=28&&!bMine){for(int32 K=Lure;K+1<EmN;++K)Em[K]=Em[K+1];return EmN-1;}
 if(Lure>=0&&(bHook||bMine)&&Book.HookNight==P.Night&&A.IsValidIndex(Book.HookAct))HookLure(Em[Lure],A.GetData(),A.Num(),Book.HookAct,P.Night);
 return EmN;
}
void S47HiveAuthor::ShapeGame(TArray<FS47HiveEmission>& Out,const FMind& M,int32 GameSeed)
{
 const int32 Night=M.Plan.Night,Week=WeekOf(Night);
 if(Night<=0||Week<=0)return;
 const TArray<FAct>& A=S47Hive::Catalog();
 const int32 Hook=Book.HookNight==Night?Book.HookAct:-1;
 for(FS47HiveEmission& X:Out)
 {
  if(!X.bLure)continue;
  // AnswerBack: to the bearing the player answered from; in week four to the station itself
  if(AnswerBackOn()&&Book.AnswerTonight==Night)
  {
   if(Week>=4){X.bAtSaro=true;X.bBearing=false;X.bNoPlace=false;X.PlaceId.Empty();X.DistanceM=0;}
   else if(Book.AnswerM>=S47Crosstalk::LeakMinM){X.BearingDeg=Book.AnswerDeg;X.DistanceM=FMath::Min(Book.AnswerM,S47Crosstalk::LeakMaxM);X.PlaceId=TEXT("answer");X.bNoPlace=false;X.bBearing=Week>=2;}
  }
  // LureLearn: from week three it points where the player keeps standing
  else if(LureLearnOn()&&Week>=3&&bHabit&&HabitNight==Night)
  {
   const double DX=Habit.X-S47StrikeField::SaroX,DZ=Habit.Y-S47StrikeField::SaroZ;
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
 if(Book.HookNight!=Night||Book.HookAct<0||!(LureHookOn()||Forced()))return false;
 const FMind* Mind=S47Hive::LiveMind();
 const TArray<FAct>& A=S47Hive::Catalog();
 if(!Mind||Mind->Plan.Night!=Night||!A.IsValidIndex(Book.HookAct)||FName(A[Book.HookAct].Id)!=Id)return false;
 const uint8 H=Mind->Plan.EmitHeard[MaxPlan];
 if(H!=EHCaught&&H!=EHFollowed)return false;
 if(ShownTonight(Id,Night))return false;
 float B=BoostBeat*EmitCaughtK;
 if(A[Book.HookAct].Level==LDanger)B=Min2(B,DangerMax);
 Out=ClampF(B,BoostMin,BoostMax);
 return true;
}
FName S47HiveAuthor::HookActName(int32 Night)
{
 const TArray<FAct>& A=S47Hive::Catalog();
 return Book.HookNight==Night&&A.IsValidIndex(Book.HookAct)?FName(A[Book.HookAct].Id):NAME_None;
}
void S47HiveAuthor::NoteHeard(const FS47HiveEmission& E,ES47HiveHeard Heard)
{
 if(!E.bLure&&!E.bMaskLie)return;
 const int32 Week=WeekOf(E.Night);
 const float Score=Heard==ES47HiveHeard::Followed?1.f:Heard==ES47HiveHeard::Caught?.7f:0.f;
 const TArray<FAct>& A=S47Hive::Catalog();
 const int32 I=E.ActId.IsNone()?-1:S47Hive::Find(E.ActId);
 const uint8 Place=E.PlaceId==TEXT("answer")||E.PlaceId==TEXT("habit")||!A.IsValidIndex(I)?uint8(PLand):PlaceOf(A[I].Where);
 if(LureLearnOn())
 {
  NoteLure(Book,uint8(E.Pattern),Place,Score);++Ver;
  UE_LOG(LogTemp,Display,TEXT("S47: hive author: learned of the bait: %s keyed %s at the %s: %.2f after %d"),E.bMaskLie?TEXT("a real act"):TEXT("the lure"),S47Hive::PatternName(E.Pattern),Place==PRoad?TEXT("road"):Place==PTown?TEXT("town"):TEXT("land"),
   Book.LureReact[uint8(E.Pattern)][Place],int32(Book.LureTrials[uint8(E.Pattern)][Place]));
 }
 if(Heard==ES47HiveHeard::Followed&&E.bLure&&LureAwayOn()&&Week>=2&&Week<=4&&Book.LuredNight!=E.Night)
 {
  Book.LuredNight=E.Night;++Ver;
  UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the operator was drawn out: the station is theirs tonight"),E.Night);
 }
 auto O=S47J::New();
 S47J::Set(O,TEXT("t"),TEXT("bait"));S47J::Set(O,TEXT("night"),E.Night);S47J::Set(O,TEXT("pattern"),S47Hive::PatternName(E.Pattern));
 S47J::Set(O,TEXT("place"),Place==PRoad?TEXT("road"):Place==PTown?TEXT("town"):TEXT("land"));S47J::Set(O,TEXT("masked"),E.bMasked||E.bMaskLie);
 S47J::Set(O,TEXT("heard"),Heard==ES47HiveHeard::Followed?TEXT("followed"):Heard==ES47HiveHeard::Caught?TEXT("caught"):TEXT("ignored"));
 Journal(O);
}
void S47HiveAuthor::NoteShownId(FName Id,int32 Night)
{
 if(ShownNight!=Night){Shown.Reset();ShownNight=Night;}
 Shown.Add(Id);
}
bool S47HiveAuthor::ShownTonight(FName Id,int32 Night){return ShownNight==Night&&Shown.Contains(Id);}
void S47HiveAuthor::NoteAnswer(){if(AnswerBackOn())bAnswerPending=true;}
void S47HiveAuthor::NoteDreadBeat(FName Beat,int32 Night)
{
 if(!AuthorOn()||Night<=0)return;
 const int32 Row=DreadRowOf(Beat);
 if(Row<0||Watches.Num()>=16)return;
 FDreadWatch W;W.Row=Row;W.Night=Night;
 Watches.Add(W);
}
bool S47HiveAuthor::DreadTonight(int32 Night,uint16& OutMask,TArray<float>& OutRank)
{
 OutMask=0;OutRank.Reset();
 if(!AuthorOn())return false;
 const FMind* Mind=S47Hive::LiveMind();
 if(!Mind)return false;
 float Rank[DreadN]={};
 if(!DreadPlan(*Mind,Book,Night,LureAwayOn()&&Book.LuredNight==Night,Mind->bLearn,OutMask,Rank))return false;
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
  if(ClosedNight!=Night){ClosedNight=Night;ClosedSaid=0;}
  if(!(ClosedSaid&(1u<<Draw))){ClosedSaid|=uint8(1u<<Draw);UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d (%s) keeps the %s closed"),Night,S47Hive::TacticName(Mind->Plan.Tactic),DrawName(Draw));}
 }
 return bOpen;
}
void S47HiveAuthor::SetCloseCraft(FCloseCraft Fn){CloseCraft=Fn;}
void S47HiveAuthor::SetTropes(FTropeCall Want,FTropeCall Start){TropeWant=Want;TropeStart=Start;}
bool S47HiveAuthor::CraftNight(const FPlan& P,bool bLure,uint8 CraftWeeks,int32 Night)
{
 const int32 Week=WeekOf(Night);
 if(P.Night!=Night||Night<5||Week<2||Week>4||P.Phase>=PhaseGone||(CraftWeeks&(1u<<(Week-1))))return false;
 if(bLure||P.Tactic==TDrawOut||P.Tactic==TWorkLand||P.Tactic==TTestOperator)return true;
 // the week must not pass without one: its last open nights take it whatever the tactic
 const int32 WeekEnd=Week>=4?27:Week*7;
 return Night>=WeekEnd-1;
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
 if(!FakeJobOn()||Book.FakeNight<=0||S47Hive::GameSeed()!=F.Seed())return false;
 const double Now=F.Clock();
 const int32 Night=FS47FreeformSession::NightOf(Now);
 if(Book.FakeNight!=Night)return false;
 for(const FS47HiveEmission& E:S47Hive::TonightEmissions())
 {
  if(!E.bLure||E.Night!=Night||!E.bBearing||E.bAtSaro)continue;
  // on the list from half an hour before its carrier until its act's window is past
  if(Now<E.StartClock-1800.||Now>E.ActClock+S47Crosstalk::FollowAfterS)return false;
  OutId=FakeJobId(F.Day(),FS47FreeformJobs::DayCount(F.Seed(),F.Day()));
  OutSource=FakeJobSource(E.BearingDeg,E.DistanceM);
  OutState=E.Heard==ES47HiveHeard::None||E.Heard==ES47HiveHeard::Ignored?TEXT("OPEN"):TEXT("TAKEN");
  if(!Book.bFakeDone){Book.bFakeDone=true;++Ver;UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the job card %s is on the OPS list"),Night,*OutId);}
  return true;
 }
 return false;
}

namespace S47HiveAuthorLocal
{
 void StepPass(US47Main* M,double Dt)
 {
  if(PassT<0||!M||!M->Web)return;
  PassT+=FMath::Clamp(Dt,0.,.25);
  const double U=FMath::Clamp(PassT/PassSecs,0.,1.);
  if(!Craft)Craft=MakeUnique<FS47UfoPresentation>(M->Web.Get());
  FS47UfoPresentation::FFrame Fr;
  Fr.Position=PassAt+PassDir*(-260.+520.*U)+FVector(0,58.+6.*FMath::Sin(U*PI),0);
  Fr.GroundTarget=FVector(Fr.Position.X,PassAt.Y,Fr.Position.Z);
  Fr.Forward=PassDir;Fr.Seconds=PassT;Fr.Width=13;
  Fr.Opacity=FMath::Clamp(FMath::Min(U,1.-U)*6.,0.,1.);Fr.Beam=0;Fr.NearWhite=.1;Fr.bHull=true;Fr.bCalm=M->Flow&&M->Flow->bCalmFlash;
  Craft->Show(Fr);
  if(PassT>=PassSecs)
  {
   Craft->Hide();
   // the whoosh and the boom of the lights going up, at the craft's scale (FS47OrbAscent)
   if(M->Audio&&M->Player)
   {
    if(!Whoosh)Whoosh=MakeUnique<FS47OrbAscent>();
    Whoosh->Begin(M->Audio.Get(),Fr.Position,M->Player->Pos,FS47OrbAscent::LeaveSeconds,FS47OrbAscent::LeavePace,0.,PassSeed);
   }
   S47Rumble::Pulse(M,.45f,1.2f,S47Rumble::Low);
   UE_LOG(LogTemp,Display,TEXT("S47: hive author: the craft has passed over the lure's place and gone up"));
   PassT=-1;
  }
 }
}
bool S47HiveAuthor::StartPass(US47Main* M,int32 Night,int32 Week)
{
 if(!LureHook2On()||!M||!M->Player||!M->Web||PassT>=0||Week<3||Week>4||(Book.Hook2Weeks&(1u<<(Week-1))))return false;
 Book.Hook2Weeks|=uint8(1u<<(Week-1));++Ver;
 const int32 Seed=S47Hive::GameSeed();
 const double A=2.*PI*double(Roll(Seed,Night,0x50415353u));
 PassDir=FVector(FMath::Cos(A),0,FMath::Sin(A));PassAt=M->Player->Pos;PassSeed=uint32(Seed)^uint32(Night*7919);PassT=0;
 // the night holds its breath first (the ambience hushed, as the under-bed silence does)
 if(M->Audio&&M->Audio->Night.IsValid())M->Audio->Night->Hush(PassSecs+4.,.04,.5,3.);
 // RUMBLE: low .3 the length of the pass (S47Rumble::Pulse at the end only)
 UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d week %d nothing came where the lure pointed: a craft passes over"),Night,Week);
 return true;
}

void S47HiveAuthor::StepGame(US47Main* M,FS47FreeformSession& S,double Dt)
{
 StepPass(M,Dt);
 FMind* Mind=S47Hive::LiveMind();
 if(!M||!Mind)return;
 const double Clock=S.Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 // the answer: where the player sent it from
 if(bAnswerPending)
 {
  bAnswerPending=false;
  FVector2D P;
  if(S.EventPlaces&&S.EventPlaces->PlayerRoad(P))
  {
   const double DX=P.X-S47StrikeField::SaroX,DZ=P.Y-S47StrikeField::SaroZ;
   Book.AnswerNight=Night;Book.AnswerM=FMath::Sqrt(DX*DX+DZ*DZ);Book.AnswerDeg=FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(DX,-DZ))+360.,360.);
   if(!FMath::IsFinite(Book.AnswerDeg))Book.AnswerDeg=0;
   ++Ver;
   UE_LOG(LogTemp,Display,TEXT("S47: hive author: night %d the operator answered them from %.0f m out at %03.0f: the next lure goes there%s"),Night,Book.AnswerM,Book.AnswerDeg,WeekOf(Night+1)>=4?TEXT(" (week four: to the station)"):TEXT(""));
  }
 }
 if(!AuthorOn()){Watches.Reset();return;}
 // the dread beats: what the player did after each
 const bool bInside=S47SaroSave::InStation(M),bDriving=M->World&&M->World->bDriving,bLit=bInside&&S.HasPowerForReactiveLight();
 const FTonight& T=Mind->Now;
 for(int32 K=Watches.Num()-1;K>=0;--K)
 {
  FDreadWatch& W=Watches[K];
  if(!W.bStarted){W.bStarted=true;W.Until=Clock+WatchSeconds;W.Photos0=T.Photos;W.Invest0=T.Investigates;W.Answers0=T.Answers;W.bInside0=bInside;W.bDriving0=bDriving;W.bLit0=bLit;continue;}
  if(Clock<W.Until&&Night==W.Night)continue;
  const TCHAR* Word=TEXT("ignored");
  if(Night!=W.Night){} // (the night turned: its counts are gone; what is left is that nothing came of it)
  else if(T.Photos>W.Photos0)Word=TEXT("photographed");
  else if(T.Investigates>W.Invest0||T.Answers>W.Answers0)Word=TEXT("followed");
  else if((W.bInside0&&!bInside)||(!W.bDriving0&&bDriving))Word=TEXT("fled");
  else if((!W.bInside0&&bInside)||(!W.bLit0&&bLit))Word=TEXT("hid");
  const bool bChanged=NoteDread(Book,W.Row,OutcomeScore(Word));
  auto O=S47J::New();
  S47J::Set(O,TEXT("t"),TEXT("dread"));S47J::Set(O,TEXT("night"),W.Night);S47J::Set(O,TEXT("beat"),DreadNotes[W.Row].Beat);S47J::Set(O,TEXT("outcome"),Word);
  S47J::Set(O,TEXT("react"),FMath::RoundToDouble(Book.DreadReact[W.Row]*100.)/100.);S47J::Set(O,TEXT("trials"),int32(Book.DreadTrials[W.Row]));
  Journal(O);
  UE_LOG(LogTemp,Display,TEXT("S47: hive author: after %s the operator %s (%.2f after %d)%s"),DreadNotes[W.Row].Beat,Word,Book.DreadReact[W.Row],int32(Book.DreadTrials[W.Row]),bChanged?TEXT(": they believe it now"):TEXT(""));
  Watches.RemoveAt(K);++Ver;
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
     L.Did(Night,FName(D.Beat),V,bLie);
     const int32 Rw=DreadRowOf(FName(D.Beat));
     bOnly&=Rw<0||((Mk>>Rw)&1)!=0||Night<S47Dread30::FirstNight;++Fired;
     bCap&=L.SignatureOn(Night)<=S47Dread30::Cap(Night);
    }
   }
  }
  Check(Fired>10&&bOnly&&bCap,FString::Printf(TEXT("six 30-night ledgers fire only the plan's beats (%d fired), the ledger's caps kept"),Fired));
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
  Check(Card==TEXT("FF-D0020-J4")&&FakeJobSource(212.,3100.)==TEXT("FIELD CHECK / BRG 212 3.1 KM")&&Page.Contains(TEXT("SIGNED ---"))&&!Page.Contains(TEXT("- D.")),TEXT("its one wrong detail: tomorrow's day in the id, no sign-off"));
 }
 // 7. the answer's bearing
 {
  Check(AnswerAims(true,11,10,0)&&!AnswerAims(true,10,10,0)&&!AnswerAims(true,18,10,0)&&!AnswerAims(true,12,10,11)&&AnswerAims(true,11,10,11)&&!AnswerAims(false,11,10,0),TEXT("an answer brings the next lure within a week, once"));
  FBook Was=Book;const int32 HNight=HabitNight;const bool bHab=bHabit;
  const int32 WasForce=Force;Force=1;
  bool bAim=true;
  {
  const S47Hive::FTestHold Hold(1);
  for(int32 Week=2;Week<=4;++Week)
  {
   const int32 Night=Week==4?23:Week==3?16:9;
   FMind M=Mind(Night,uint8(Week-1),TDrawOut,MCurious);
   Reset(Book);Book.AnswerTonight=Night;Book.AnswerDeg=212.;Book.AnswerM=2600.;HabitNight=0;
   TArray<FS47HiveEmission> Out;FS47HiveEmission X;X.Night=Night;X.bLure=true;X.bBearing=true;X.BearingDeg=40.;X.DistanceM=900.;X.Pattern=ES47HivePattern::Lure;Out.Add(X);
   ShapeGame(Out,M,1);
   bAim&=Week<4?(FMath::Abs(Out[0].BearingDeg-212.)<1e-6&&Out[0].DistanceM==2600.&&!Out[0].bAtSaro):(Out[0].bAtSaro&&!Out[0].bBearing);
  }
  }
  Force=WasForce;Book=Was;HabitNight=HNight;bHabit=bHab;
  Check(bAim,TEXT("the lure after an answer points where the player answered from; in week 4 at SARO itself"));
 }
 // 8. the console line and the pass
 {
  const FString L=OpsLine(1420.371,true,212.),N=OpsLine(1420.371,false,0.);
  Check(L==TEXT("RX UNSCHED  CARRIER 1420.37 MHz  BRG 212")&&N.EndsWith(TEXT("BRG ---")),TEXT("the dry line in the OPS log"));
  bool bWait=true;for(int32 Night=1;Night<40;++Night){const double W=Hook2Wait(7,Night);bWait&=W>=180.&&W<=360.;}
  Check(bWait&&!Hook2Due(true,2,0,400.,200.,false)&&Hook2Due(true,3,0,400.,200.,false)&&!Hook2Due(true,3,4,400.,200.,false)&&!Hook2Due(true,4,0,400.,200.,true)&&!Hook2Due(true,4,0,100.,200.,false)&&!Hook2Due(false,4,0,400.,200.,false),
   TEXT("the craft over a silent lure site: weeks 3-4, after 3 to 6 minutes, once a week, never when the act came"));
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
 // 9. the words: no forbidden ones in what the player can read
 {
  bool bClean=true;
  for(const FString& W:{FakeJobPage(19,3,47.,1200.,TEXT("02:10")),FakeJobSource(47.,1200.),OpsLine(1420.1,true,47.)})
  {
   const FString Low=W.ToLower();
   for(const TCHAR* Bad:{TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("silhouette"),TEXT("dale"),TEXT("grey"),TEXT("jeep")})bClean&=!Low.Contains(Bad);
   bClean&=!W.Contains(TEXT("BRG 047"));
  }
  Check(bClean,TEXT("the card and the log line are plain station words (and a bearing never reads 47)"));
 }
 // 10. the save
 {
  FBook Was=Book;
  Reset(Book);Book.DreadReact[2]=.9f;Book.DreadTrials[2]=4;Book.LureReact[EPLure][PRoad]=.8f;Book.LureTrials[EPLure][PRoad]=3;Book.LuredNight=12;Book.AnswerNight=11;Book.AnswerDeg=200.;Book.AnswerM=1800.;Book.FakeNight=19;Book.bFakeDone=true;Book.Hook2Weeks=4;
  const S47J::FObj O=Save();FBook Saved=Book;
  Begin(O);
  const bool bSame=Book.DreadTrials[2]==4&&FMath::IsNearlyEqual(Book.DreadReact[2],.9f)&&Book.LureTrials[EPLure][PRoad]==3&&Book.LuredNight==12&&Book.AnswerNight==11&&Book.FakeNight==19&&Book.bFakeDone&&Book.Hook2Weeks==4;
  Begin(S47J::FObj());
  const bool bFresh=Book.DreadTrials[2]==0&&Book.FakeNight==0;
  Book=Was;(void)Saved;
  Check(bSame&&bFresh,TEXT("saved in the hive's block and loaded back; an older save starts fresh"));
 }
 return bOk;
}
