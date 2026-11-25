// HIVE-20261125: the hive's planner played without the engine. Build and run: Tools/hive/harness/run.sh
// The same S47HiveCore.h the game compiles; the catalog from the same director data (gen_catalog.py); the scenarios' nights a stand-in
// (in the game each scenario's own rule answers).
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
typedef int32_t int32;typedef uint32_t uint32;typedef uint8_t uint8;typedef int16_t int16;typedef uint16_t uint16;
typedef char TCHAR;
#define TEXT(x) x
#include "S47HiveCore.h"
using namespace S47HiveCore;

static const FRaw Raws[]={
#include "catalog.inc"
};
static FAct Acts[MaxActs];static int32 ActN=0;
static bool Quiet(int32 Seed,int32 Night){const auto Raw=[&](int32 N){return N>=3&&Roll(Seed,N,0x51554945u)<.22f;};return Raw(Night)&&!Raw(Night-1);}
static void FixedOn(int32 Seed,int32 Night,bool* On)
{
 for(int32 I=0;I<ActN;++I)if(Acts[I].bFixed&&Acts[I].Source==SScenario&&Acts[I].ToNight>0&&Night>=Acts[I].FromNight&&Night<=Acts[I].ToNight)
  On[I]=Roll(Seed,Night,0x5343454eu+uint32(I))<.35f;
}
static const char* PhaseNames[]={"survey","sample","listener","retrieve","gone"};
static const char* MoodNames[]={"cautious","curious","bold"};
static const char* TacticNames[]={"watch from afar","work the station","work the land","draw the operator out","test the operator","cover the tracks","take what is kept"};
static const char* RoleNames[]={"quiet","hint","beat"};
static const char* StyleNames[]={"homebody","roamer","photographer","sceptic"};

static void PrintMonth(int32 Seed,int32 Style)
{
 FMind M;Reset(M,Seed);
 printf("--- seed %d, %s: temper cautious %.2f curious %.2f bold %.2f\n",Seed,StyleNames[Style],M.Cautious,M.Curious,M.Bold);
 for(int32 Night=1;Night<=32;++Night)
 {
  bool On[MaxActs]={};FixedOn(Seed,Night,On);
  PlanNight(Acts,ActN,M,Night,PhaseOfMonth(Night),Quiet(Seed,Night),On);
  const FPlan& P=M.Plan;
  std::string L;
  for(int32 K=0;K<P.Count;++K){L+=K?", ":"";L+=Acts[P.Act[K]].Id;L+="(";L+=RoleNames[P.Role[K]];L+=P.Act[K]==P.Foreshadow?", ahead":"";L+=")";}
  std::string F;
  for(int32 K=0;K<P.FixedCount;++K){F+=K?", ":"";F+=Acts[P.Fixed[K]].Id;}
  printf("night %2d (%s, mood %s): plan = [%s] because [%s; why %x]%s%s\n",Night,PhaseNames[P.Phase],MoodNames[P.Mood],L.c_str(),P.Phase>=PhaseGone?"gone":TacticNames[P.Tactic],P.Why,F.empty()?"":" also out: ",F.c_str());
  SimNight(Acts,ActN,M,Night,Style);
 }
 printf("    memory: atSaro %.2f away %.2f hidesLit %.2f photos %.2f provokes %.2f keeps %.2f investigates %.2f; noticed %.2f\n",M.Mem.AtSaro,M.Mem.Away,M.Mem.HidesLit,M.Mem.Photographs,M.Mem.Provokes,M.Mem.KeepsOriginals,M.Mem.Investigates,M.Noticed);
 for(int32 I=0;I<ActN;++I)if(M.Belief[I])printf("    learned: the operator %s %s (%.2f after %d)\n",M.Belief[I]==1?"ignores":"reacts to",Acts[I].Id,M.React[I],M.Trials[I]);
}

int main(int argc,char** argv)
{
 for(const FRaw& R:Raws)Acts[ActN++]=ActOf(R);
 for(const FScen& S:Scens)Acts[ActN++]=ActOf(S);
 int32 Plannable=0,ByTier[5]={};
 for(int32 I=0;I<ActN;++I)if(Acts[I].bPlannable){++Plannable;++ByTier[Acts[I].Tier];}
 printf("catalog: %d acts, %d the hive can plan (tier 1: %d, 2: %d, 3: %d, 4: %d)\n",ActN,Plannable,ByTier[1],ByTier[2],ByTier[3],ByTier[4]);
 if(argc>1&&!strcmp(argv[1],"catalog"))
 {
  // the catalog as HIVE.md lists it: what the hive plans by tier, what has its own nights, what is not theirs
  static const char* IntentNames[]={"survey","sample","listen","retrieve","scare","lure","hide"};
  for(int32 T=1;T<=4;++T)
  {
   printf("tier %d:",T);
   for(int32 I=0;I<ActN;++I)if(Acts[I].bPlannable&&Acts[I].Tier==T){printf(" %s (",Acts[I].Id);bool bFirst=true;for(int32 B=0;B<7;++B)if(Acts[I].Intents&(1<<B)){printf("%s%s",bFirst?"":"/",IntentNames[B]);bFirst=false;}printf(", risk %.2f)%s",Acts[I].Risk,",");}
   printf("\n");
  }
  printf("own nights:");for(int32 I=0;I<ActN;++I)if(Acts[I].bFixed)printf(" %s%s(t%d),",Acts[I].Id,Acts[I].bCrew?"":"[cryptid]",Acts[I].Tier);
  printf("\nnot the hive's:");for(int32 I=0;I<ActN;++I)if(!Acts[I].bFixed&&!Acts[I].bPlannable)printf(" %s,",Acts[I].Id);
  printf("\n");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"print")){PrintMonth(argc>2?atoi(argv[2]):47,argc>3?atoi(argv[3]):0);return 0;}
 const int32 Seeds=60;
 bool bAll=true,bSame=true;
 double ApartSeeds=0,ApartStyles=0;int32 PairsSeeds=0,PairsStyles=0;float MinSeeds=1,MinStyles=1;
 double Distinct=0,Count=0,ShownN=0,Dead=0,Beliefs=0,TacticsSum=0,Ahead=0;double Week[4]={};int32 Months=0,Nights=0;bool bRise=true;
 static FMonth Mo[Seeds+1][StyleN];double Emits=0,Lures=0,EmitW[4]={};
 for(int32 Seed=1;Seed<=Seeds;++Seed)for(int32 St=0;St<StyleN;++St)
 {
  FMonth& X=Mo[Seed][St];
  RunMonth(Acts,ActN,Seed*7919+13,St,Quiet,FixedOn,X);
  FMonth Again;RunMonth(Acts,ActN,Seed*7919+13,St,Quiet,FixedOn,Again);
  bSame&=SameMonth(X,Again);
  const bool bOk=X.bCaps&&X.bCount&&X.bNoRepeat&&X.bGone&&X.bBoost&&X.bEmit;
  Emits+=X.Emits;Lures+=X.Lures;for(int32 W=0;W<4;++W)EmitW[W]+=X.WeekEmit[W];
  if(!bOk)printf("FAIL seed %d style %d: caps %d count %d norepeat %d gone %d boost %d emit %d\n",Seed,St,X.bCaps,X.bCount,X.bNoRepeat,X.bGone,X.bBoost,X.bEmit);
  bAll&=bOk;
  Distinct+=X.Distinct;Beliefs+=X.Beliefs;TacticsSum+=X.TacticsUsed;Ahead+=X.Ahead;++Months;
  for(int32 N=1;N<=30;++N){Count+=X.Count[N];ShownN+=X.Shown[N];Dead+=X.Shown[N]==0?1:0;++Nights;}
  for(int32 W=0;W<4;++W)Week[W]+=X.WeekBeat[W];
  
 }
 for(int32 A=1;A<=Seeds;++A)for(int32 B=A+1;B<=Seeds;++B)for(int32 St=0;St<StyleN;++St){const float D=MonthsApart(Mo[A][St],Mo[B][St]);ApartSeeds+=D;++PairsSeeds;MinSeeds=Min2(MinSeeds,D);}
 for(int32 A=1;A<=Seeds;++A)for(int32 S1=0;S1<StyleN;++S1)for(int32 S2=S1+1;S2<StyleN;++S2){const float D=MonthsApart(Mo[A][S1],Mo[A][S2]);ApartStyles+=D;++PairsStyles;MinStyles=Min2(MinStyles,D);}
 printf("rules hold in %d months: %s; same seed and same play the same month: %s\n",Months,bAll?"yes":"NO",bSame?"yes":"NO");
 printf("months apart: other seed, same play: mean %.3f (least %.3f); same seed, other play: mean %.3f (least %.3f)\n",ApartSeeds/PairsSeeds,MinSeeds,ApartStyles/PairsStyles,MinStyles);
 printf("a month: %.1f different acts, %.2f acts planned a night, %.2f came a night, %.1f%% of nights none of the plan came, %.1f tactics used, %.1f a tier ahead, %.1f beliefs\n",Distinct/Months,Count/Nights,ShownN/Nights,100.*Dead/Nights,TacticsSum/Months,Ahead/Months,Beliefs/Months);
 // the memory steers: in the listener's week, acts at the station for the homebody against the roamer
 {
  int32 Home=0,Roam=0,HomeWins=0;
  for(int32 A=1;A<=Seeds;++A){int32 H=0,R=0;for(int32 N=15;N<=21;++N){for(int32 K=0;K<Mo[A][0].Count[N];++K)H+=(Acts[Mo[A][0].Act[N][K]].Where&WSaro)?1:0;for(int32 K=0;K<Mo[A][1].Count[N];++K)R+=(Acts[Mo[A][1].Act[N][K]].Where&WSaro)?1:0;}Home+=H;Roam+=R;HomeWins+=H>R?1:0;}
  int32 H10=0,R10=0;
  for(int32 A=1;A<=10;++A)for(int32 N=15;N<=21;++N){for(int32 K=0;K<Mo[A][0].Count[N];++K)H10+=(Acts[Mo[A][0].Act[N][K]].Where&WSaro)?1:0;for(int32 K=0;K<Mo[A][1].Count[N];++K)R10+=(Acts[Mo[A][1].Act[N][K]].Where&WSaro)?1:0;}
  printf("week three, acts at the station: homebody %d, roamer %d (homebody more in %d of %d seeds; first ten seeds %d against %d)\n",Home,Roam,HomeWins,Seeds,H10,R10);
 }
 // a replan after a taking: what is shown stays, the rest only the smallest things; at most MaxReplans
 {
  bool bOk=true;
  for(int32 Seed=2000;Seed<2060;++Seed)
  {
   FMind M;Reset(M,Seed);bool Fixed[MaxActs]={};
   for(int32 Night=1;Night<=23;++Night){PlanNight(Acts,ActN,M,Night,PhaseOfMonth(Night),false,Fixed);SimNight(Acts,ActN,M,Night,0);}
   PlanNight(Acts,ActN,M,24,3,false,Fixed);
   const int32 Kept=M.Plan.Act[0];
   NoteShown(M,Kept,24);
   bool B=Replan(Acts,ActN,M,24,3,false,Fixed,YRest);bool bHas=false;
   for(int32 K=0;K<M.Plan.Count;++K){bHas|=M.Plan.Act[K]==Kept&&M.Plan.bShown[K];B&=M.Plan.Act[K]==Kept||Acts[M.Plan.Act[K]].Tier==1;}
   B&=bHas&&M.Plan.Count>=MinPlan&&M.Plan.Tactic==TCoverTracks&&(M.Plan.Why&YRest)&&(M.Plan.Why&YReplan);
   B&=Replan(Acts,ActN,M,24,3,false,Fixed,YPhotographed)&&!Replan(Acts,ActN,M,24,3,false,Fixed,YPhotographed);
   if(!B)printf("replan FAIL seed %d count %d tactic %d why %x has %d\n",Seed,M.Plan.Count,M.Plan.Tactic,M.Plan.Why,bHas);
   bOk&=B;
  }
  printf("replan after a taking: %s\n",bOk?"ok":"FAIL");bAll&=bOk;
 }
 printf("emissions: %.1f a month (%.1f of them lures), mean strength by week %.2f %.2f %.2f %.2f\n",Emits/Months,Lures/Months,EmitW[0]/Months,EmitW[1]/Months,EmitW[2]/Months,EmitW[3]/Months);
 bRise=Week[0]<Week[1]&&Week[1]<Week[2]&&Week[2]<Week[3];
 printf("the beat's tier by week, the mean of all months: %.2f %.2f %.2f %.2f (rises week by week: %s)\n",Week[0]/Months,Week[1]/Months,Week[2]/Months,Week[3]/Months,bRise?"yes":"NO");
 return bAll&&bSame&&bRise?0:1;
}
