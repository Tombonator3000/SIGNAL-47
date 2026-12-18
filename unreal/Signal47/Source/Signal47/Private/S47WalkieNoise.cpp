#include "S47WalkieNoise.h"
#include "S47Dossier.h"
#include "S47Marginalia.h"
#include "S47Noise.h"
#include "S47PredecessorText.h"

// WALKIE-NOISE-20261124: see the header.
namespace S47WalkieNoiseLocal
{
 const TCHAR* const Dale[]={TEXT("noise_1"),TEXT("noise_2"),TEXT("noise_3"),TEXT("noise_4"),TEXT("noise_5")};
}
bool S47WalkieNoise::On(){return true;}
double S47WalkieNoise::Range(double Loud,bool bIndoors){return S47Noise::Reach(Loud)*ListenK*(bIndoors?WallK:1.);}
bool S47WalkieNoise::Heard(double Dist,double Loud,bool bIndoors,bool bOn){return bOn&&FMath::IsFinite(Dist)&&Dist>=0&&Dist<=Range(Loud,bIndoors);}
const TCHAR* S47WalkieNoise::Thought(){return TEXT("That carried. Too far.");}
TArrayView<const TCHAR* const> S47WalkieNoise::DaleIds(){return MakeArrayView(S47WalkieNoiseLocal::Dale);}
int32 S47WalkieNoise::PickDale(int32 Last,uint32 Roll)
{
 const int32 N=UE_ARRAY_COUNT(S47WalkieNoiseLocal::Dale);
 int32 I=int32(Roll%uint32(N));
 if(I==Last)I=(I+1)%N;
 return I;
}
bool S47WalkieNoise::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s walkie noise: %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));bOk&=b;};
 const double Call=Range(CallLoud,false),Reply=Range(ReplyLoud,false),In=Range(CallLoud,true);
 Check(Heard(Call-.1,CallLoud,false,true)&&!Heard(Call+.1,CallLoud,false,true)&&Heard(1,CallLoud,false,true)&&!Heard(1e9,CallLoud,false,true),FString::Printf(TEXT("a call is heard within %.0f m out of doors and not beyond"),Call));
 Check(Reply<Call&&In<Call&&!Heard(In+.1,CallLoud,true,true)&&Heard(In-.1,CallLoud,true,true),FString::Printf(TEXT("Dale's voice from the set carries less (%.1f m), and through walls a call carries %.0f m"),Reply,In));
 Check(!Heard(1,CallLoud,false,false)&&!Heard(0,ReplyLoud,false,false),TEXT("with s47.walkie.Noise 0 nothing hears it"));
 Check(CallAttention>0&&CallAttention<=1.&&ReplyAttention<CallAttention&&CallLoud<=2.,TEXT("the attention: 1 for a call (a photograph's base, a sixth of a close one), half that for his voice"));
 TArray<FString> Words{Thought()};bool bLines=true;
 for(const TCHAR* Id:DaleIds()){const FString L=S47PredecessorText::WalkieLine(Id);bLines&=!L.IsEmpty()&&L.EndsWith(TEXT("Out."));Words.Add(L);}
 bool bRot=true;int32 Last=-1;for(uint32 R=0;R<30;++R){const int32 I=PickDale(Last,R*2246822519u);bRot&=I!=Last&&I>=0&&I<DaleIds().Num();Last=I;}
 const FString Lint=S47Dossier::LintWords(Words);bool bKind=false;for(const FString& W:Words)bKind|=S47Marginalia::NamesKind(W)||W.ToLower().Contains(TEXT("taken"));
 Check(bLines&&bRot&&Lint.IsEmpty()&&!bKind,Lint.IsEmpty()?TEXT("the thought and Dale's warnings (in the walkie table, never twice in a row) pass LintWords and name nothing"):TEXT("words: ")+Lint);
 return bOk;
}
