#include "S47DaleLights.h"
#include "S47Dossier.h"
#include "S47PredecessorText.h"
#include "HAL/IConsoleManager.h"

// DALE-ORBHINT-20261124: see the header.
namespace S47DaleLightsLocal
{
 TAutoConsoleVariable<int32> CvOrbHint(TEXT("s47.dale.OrbHint"),1,TEXT("DALE-ORBHINT-20261124 (Tom 24 Nov): 1 Dale, called on the walkie within about a real minute (18 game minutes) of the low lights being seen, answers with a practical word about them in place of his grumble: once a sighting, twice a night, never when he would not answer anyway. 0 his ordinary replies, as before. Read each time."));
 enum EId : int32 { First, Walk, Mended, Counter, Flash, Alone, Up, Away, Week1, Week3, Week4, Num };
 const TCHAR* const IdText[Num]={TEXT("lights_first"),TEXT("lights_walk"),TEXT("lights_mended"),TEXT("lights_counter"),TEXT("lights_flash"),TEXT("lights_alone"),TEXT("lights_up"),TEXT("lights_away"),TEXT("lights_week1"),TEXT("lights_week3"),TEXT("lights_week4")};
 TArray<int32> Pool(int32 Week)
 {
  if(Week<=1)return {Walk,Mended,Counter,Flash,Up,Week1};
  if(Week==2)return {Walk,Mended,Counter,Flash,Alone,Up};
  if(Week==3)return {Walk,Mended,Counter,Flash,Alone,Up,Week3};
  return {Week4,Up,Counter,Alone,Flash};
 }
}

bool S47DaleLights::On(){return S47DaleLightsLocal::CvOrbHint.GetValueOnGameThread()!=0;}
TArrayView<const TCHAR* const> S47DaleLights::Ids(){return MakeArrayView(S47DaleLightsLocal::IdText,int32(S47DaleLightsLocal::Num));}
void S47DaleLights::Seen(FState& S,double Clock,bool bAway)
{
 if(!FMath::IsFinite(Clock))return;
 if(Clock-S.SeenClock>WindowS||Clock<S.SeenClock||bAway!=S.bAway||S.Sighting==0)++S.Sighting;
 S.SeenClock=Clock;S.bAway=bAway;
}
bool S47DaleLights::InWindow(double SeenClock,double Now){return FMath::IsFinite(SeenClock)&&FMath::IsFinite(Now)&&Now>=SeenClock&&Now-SeenClock<=WindowS;}
bool S47DaleLights::May(const FState& S,double Now,int32 Night)
{
 return S.Sighting>0&&S.Hinted!=S.Sighting&&InWindow(S.SeenClock,Now)&&(S.Night!=Night?0:S.Tonight)<PerNight;
}
int32 S47DaleLights::Pick(int32 Week,bool bAway,bool bFirst,int32 Last,uint32 Roll)
{
 using namespace S47DaleLightsLocal;
 if(bAway&&Last!=Away)return Away;
 if(bFirst&&Last!=First)return First;
 const TArray<int32> P=Pool(Week);
 int32 I=P[int32(Roll%uint32(P.Num()))];
 if(I==Last)I=P[int32((Roll+1)%uint32(P.Num()))];
 return I;
}
const TCHAR* S47DaleLights::Take(FState& S,double Now,int32 Night,bool bFirst,uint32 Roll)
{
 if(!May(S,Now,Night))return nullptr;
 if(S.Night!=Night){S.Night=Night;S.Tonight=0;}
 const int32 I=Pick(FMath::Max(1,(Night-1)/7+1),S.bAway,bFirst,S.Last,Roll);
 S.Last=I;S.Hinted=S.Sighting;++S.Tonight;
 return S47DaleLightsLocal::IdText[I];
}
bool S47DaleLights::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s dale lights: %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));bOk&=b;};
 Check(InWindow(100,100)&&InWindow(100,100+WindowS)&&!InWindow(100,101+WindowS)&&!InWindow(100,99)&&WindowS>=600&&WindowS<=1200,TEXT("the window: from the sighting to 18 minutes of the clock after, about a real minute"));
 FState S;const double N1=3*86400.+21*3600.;
 Check(!May(S,N1,3),TEXT("nothing seen, nothing said"));
 Seen(S,N1,false);Seen(S,N1+60,false);
 Check(S.Sighting==1&&May(S,N1+300,3)&&!May(S,N1+60+WindowS+1,3),TEXT("lights kept in sight are one sighting; the window runs from the last look"));
 const TCHAR* A=Take(S,N1+300,3,true,7);
 Check(A&&FCString::Strcmp(A,TEXT("lights_first"))==0&&!Take(S,N1+320,3,false,7),TEXT("his first word the first time, and once a sighting"));
 Seen(S,N1+3000,true);const TCHAR* B=Take(S,N1+3100,3,false,9);
 Seen(S,N1+6000,false);const TCHAR* C3=Take(S,N1+6100,3,false,9);
 Check(B&&FCString::Strcmp(B,TEXT("lights_away"))==0&&!C3,TEXT("out on the land the searching one; at most twice a night"));
 Seen(S,N1+86400.,false);Check(Take(S,N1+86400.+60,4,false,9)!=nullptr,TEXT("the next night he has a word again"));
 bool bNoRepeat=true;TSet<int32> Used;
 for(int32 W=1;W<=5;++W){int32 Last=-1;for(uint32 R=0;R<40;++R){const int32 I=Pick(W,(R%5)==0,false,Last,R*2654435761u);bNoRepeat&=I!=Last&&I>=0&&I<S47DaleLightsLocal::Num;Used.Add(I);Last=I;}}
 Check(bNoRepeat&&Used.Num()>=8,FString::Printf(TEXT("never the same line twice in a row, %d of %d lines in use over the weeks"),Used.Num(),int32(S47DaleLightsLocal::Num)));
 Check(Pick(3,false,false,-1,6)==S47DaleLightsLocal::Week3&&Pick(5,false,false,-1,0)==S47DaleLightsLocal::Week4&&Pick(1,false,false,-1,5)==S47DaleLightsLocal::Week1,TEXT("week one curious, week three the mended dish, week four terse"));
 TArray<FString> Words;bool bAll=true,bOut=true,bPlain=true;
 static const TCHAR* const Never[]={TEXT("drone"),TEXT("craft"),TEXT("visitor"),TEXT("alien"),TEXT("ufo"),TEXT("taken"),TEXT("ship"),TEXT("saucer")};
 for(const TCHAR* Id:Ids())
 {
  const FString L=S47PredecessorText::WalkieLine(Id);bAll&=!L.IsEmpty();bOut&=L.EndsWith(TEXT("Out."));Words.Add(L);
  const FString Low=L.ToLower();for(const TCHAR* W:Never)bPlain&=!Low.Contains(W);
 }
 const FString Lint=S47Dossier::LintWords(Words);
 Check(bAll&&bOut&&bPlain&&Lint.IsEmpty(),Lint.IsEmpty()?TEXT("every line is in the walkie table, ends Out., names nothing and passes LintWords"):TEXT("words: ")+Lint);
 return bOk;
}
