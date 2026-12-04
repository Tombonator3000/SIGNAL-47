// HIVE-MARK-20261203: see the header.
#include "S47HiveMark.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/PackageName.h"
#include "S47FarmSite.h" // GROUND-FX-20261203 (FS47GroundFxParts, the self test)
#include "S47HiveAuthor.h"
#include <limits>

namespace S47HiveMarkLocal
{
 using S47HiveMark::EStage;
 using S47HiveMark::EChannel;
 TAutoConsoleVariable<int32> MkCvOn(TEXT("s47.hive.Mark"),1,TEXT("HIVE-MARK-20261203 (Tom 2 Dec 23:13: the Hive's lure on TUNE needs a graphic identity that does not belong; TOTAL-PAKKE.md 2): 1 the Hive's one mark (three equal beats and a fourth too early, off the line) is drawn and keyed in its channels by the week: the TUNE zoom's sidebands, the waterfall, the TUNED figure, the OPS log's foreign line, the craft's lamps. Never explained, never paid, never 47, within a budget a night. 0: no channel draws it, everything as before."));
 TAutoConsoleVariable<int32> MkCvOnly(TEXT("s47.hive.MarkOnly"),-1,TEXT("HIVE-MARK-20261203 (dev, pictures for Tom): a channel number (0 the TUNE zoom, 1 the waterfall, 2 the TUNED figure, 3 the OPS line, 7 the lamps) is drawn every night on the Hive's acts past the budget, the others not at all. -1: off."));
 TAutoConsoleVariable<int32> MkCvWorld(TEXT("s47.hive.MarkWorld"),1,TEXT("HIVE-MARK2-20261203 (TOTAL-PAKKE.md 2.4 F-M, W4, W9; with s47.hive.Mark): 1 the mark out in the world by the week: the landing marks laid as it (week 4 the fourth under the truck or the player), the lights' formation and the pacer's fourth light, the dog wave's barks (week 4 the nearest whimpers), the extra frame's edge number nnA, the notebook (an indent, the margin, the map), the phone's ring, the dash's pulse, the fourth dish, the creatures' clicks, double pulse and inhale, the player's own sound as the fourth beat in week 4, and night 30's held line. Within the mark's budget, never explained. 0: those as before."));
 TAutoConsoleVariable<int32> MkCvLand(TEXT("s47.hive.LandOnFresh"),1,TEXT("HIVE-NEXT-20261203 (TOTAL-PAKKE.md 8 item 4; with s47.hive.MarkRest): 1 when the Hive's fresh marks stand at the lure's place (week 3), the landing that follows (the lights coming down, the waiting landing, the marked ground found by day) sets down on them: its ring is their middle, the marks and the landing agree. 0: where the landing's own draw put it."));
 TAutoConsoleVariable<int32> MkCvEar(TEXT("s47.hive.EarTag"),1,TEXT("HIVE-NEXT-20261203 (TOTAL-PAKKE.md 7.2 Hereford, 8 item 11; with s47.hive.MarkWorld): 1 in week 2, once a game, the first site whose marks are laid as the Hive's mark has the missing Hereford's yellow ear tag lying in the fourth mark (no text, no toast). 0: none."));
 TAutoConsoleVariable<int32> MkCvRest(TEXT("s47.hive.MarkRest"),1,TEXT("HIVE-MARK3-20261203 (TOTAL-PAKKE.md 8, with s47.hive.Mark and MarkWorld): 1 the fourth point on the player's own photographs of the lights (week 1 once, week 2 on a lure's night), the player noticing the ground's marks (6 m, lamp lit), a print looked at, the OPS line and the waterfall (the Hive leans on them as on TUNE), fresh marks at a week-3 lure's place at the catch, and the craft's fourth lamp from week 2. 0: those as before."));
 // HORROR-CRIT3-20261203 (horror-critique3.md, changes 2, 4, 5, 8)
 TAutoConsoleVariable<int32> MkCvBig(TEXT("s47.hive.MarkBigOnce"),1,TEXT("HORROR-CRIT3-20261203 (horror critique 3, change 2): 1 the first lure night the Hive's mark shows on the TUNE zoom its spurs are plain (6 px wide, .55 of the carrier, no GAIN needed); later nights as subtle as before; the week-3 false digit holds 0.3 s a cycle. 0: as before (2.4 px, .32, 0.07 s)."));
 TAutoConsoleVariable<int32> MkCvPlain(TEXT("s47.hive.MarkPlain"),1,TEXT("HORROR-CRIT3-20261203 (TuneShots pictures 3 Dec: week 2 looked as with the mark off): 1 the Hive's carrier on the TUNE zoom is a clear narrow peak while it is in the window (half its keyed height between keys), and from week 2 its spurs are narrow peaks .42 of it on their beat (.4 of that between, the fourth .8), twice that the first lure night; the waterfall's mark short bright traces three times the old dots. Week 1 and week 3's flat noise as before. 0: the old sizes."));
 TAutoConsoleVariable<int32> MkCvRising(TEXT("s47.hive.MarkRising"),1,TEXT("HORROR-CRIT3-20261203 (TuneShots pictures d241: week 4's spurs were tiny beside its tall keyed carrier, weaker than week 2): 1 week 4's spurs on the TUNE zoom are never smaller than week 2's plain-once night for the same carrier (.84 of it on the beat, half that between, the fourth on the player's dial .92 and wide enough to show either side of the amber TUNED line). 0: week 4 with week 2's ordinary plain sizes, as before."));
 TAutoConsoleVariable<int32> MkCvHonest(TEXT("s47.hive.HonestNotice"),1,TEXT("HORROR-CRIT3-20261203 (horror critique 3, change 4): 1 the Hive counts the mark as noticed only when it was really looked at: a new foreign line in OPS / DAILY WORK's console log in view (not scrolled away) for 3 s with the page open, the TUNE zoom open with the mark drawn on it for 2 s. 0: as before (the page drawn with the line; 3 s listening near the carrier)."));
 TAutoConsoleVariable<int32> MkCvWander(TEXT("s47.hive.RangeWander"),1,TEXT("HORROR-CRIT3-20261203 (horror critique 3, change 5): 1 the OPS line's distance in light years is no countdown: it wanders per game from night to night (weeks 2-3 between -14 and -30, once in to -2..-6 for one night and far again the next), closes in only in week 4 (-1..-12, still not in order), -0 only on night 30, never 47. 0: as before (-31 on night 8 creeping to -0)."));
 TAutoConsoleVariable<int32> MkCvFirst(TEXT("s47.hive.FirstFourth"),1,TEXT("HORROR-CRIT3-20261203 (horror critique 3, change 8; with s47.hive.MarkRest): 1 the week-1 fourth comes: the first sky print taken on night 6 or 7, with the low lights in it or none, carries the fourth point (once in the week; more frames that night too). 0: only the low lights photographed on the week's one night."));
 // HORROR-CRIT4-20261203 (horror-critique4.md, changes 1 and 3)
 TAutoConsoleVariable<int32> MkCvClean(TEXT("s47.hive.CleanReads"),1,TEXT("HORROR-CRIT4-20261203 (horror critique 4, change 1: week 3 and night 28 on TUNE read as an ordinary quiet graph): 1 week 3's too-clean zone round the Hive's carrier on the TUNE zoom is wide (six beat spacings each side, at most a fifth of the plot), ruler-flat (no noise, no spur between its beats) with a hard edge where the noise starts again; nights 28-29 the carrier and its three spurs plain, and where the fourth should stand the floor drops flat for exactly one beat spacing. Weeks 1, 2 and 4 as before. 0: as before."));
 TAutoConsoleVariable<int32> MkCvFallRise(TEXT("s47.hive.FallRising"),1,TEXT("HORROR-CRIT4-20261203 (horror critique 4, change 3: week 4's waterfall blocks were smaller than week 2's): 1 week 4's marked traces in the waterfall are 1.5 times as wide and four rows long (twice week 2's area), the fourth further aside, and the burn after the carrier has gone keeps that size for 180 s. Weeks 1-3 as before. 0: as before."));
 TAutoConsoleVariable<int32> MkCvFewer(TEXT("s47.hive.MarkFewer"),1,TEXT("MARK-FEWER-20261203 (Tom 3 Dec 08:45; horror critique 3: fourteen channels make the mark wallpaper): 1 the Hive's mark leaves the notebook (indent, margin, map), the dogs (their three too), the truck's dash pulse and the phone's ring; those do what they did without the mark. The printer had no early mark; its night-29/30 sheet stays, and the sheet's margin dots now follow the kept channels only. Kept: TUNE and its waterfall and readout, the OPS line, the ground, the lights, the sound, the photographs, the dishes. s47.hive.MarkOnly and the picture tests still show a cut channel when they ask for it. 0: every channel as before."));
 TAutoConsoleVariable<int32> MkCvGroundReads(TEXT("s47.hive.GroundReads"),1,TEXT("GROUND-SEEN-20261203 (markworld shots d245: from 5 m with the lamp on them the ground's marks were one faint ring in the dirt; with s47.hive.MarkWorld): 1 the four marks laid as the Hive's mark read as pressed imprints about a metre across (a darker wall, a darkest core, a lighter rim of pressed-up soil, dust pushed out; week 4 fresher and darker with a faint scorch), matte under the lamp's hotspot, laid in the mark's straight line (three 1.85 m apart, the fourth .62 of a step on and half a step inside) and turned round the ring clear of the herd. The ring's other marks as before. 0: exactly as before."));
 TAutoConsoleVariable<int32> MkCvGroundFx(TEXT("s47.hive.GroundFx"),1,TEXT("GROUND-FX-20261203 (Tom 3 Dec: the ground's marks must be real ground effects, not flat cylinders; with s47.hive.GroundReads): 1 each of the four is a deferred decal on the ground itself (M_Fab1123_SurfaceDecal: a FAB soil scan's dirt pressed into a bowl with a raised, lighter, crumbly rim, the inner wall darkest and the floor only a little darker than the ground, by maps made here; GROUND-FX2), a wider decal of lighter dust pushed out (week 4 a char of cracked mud), a little dust settling once when the lamp first falls on them, and in week 4 a faint ember at the fourth. 0, or the decal material not in this build: GroundReads' pieces as before."));
 TAutoConsoleVariable<int32> MkCvGroundFx3(TEXT("s47.hive.GroundFx3"),1,TEXT("GROUND-FX3-20261204 (N-12; d247/d249 stills: the four read as flat dark puddles; under s47.hive.GroundFx): 1 each imprint reads as a deliberate print pressed and burnt into the soil, and the four stay apart so the hook reads in the lamp's cone at 5 m: a narrower rim and a thin, fainter dust skirt (plain ground between the prints), the floor near the ground's own brightness and smoother (pressed; week 4 glazed and darker by the burn), a steep wall with a crisp dark line, a pale scorched lip outside it, two faint pressed rings in the floor and pebbles shoved out onto the rim. 0: GROUND-FX2's look exactly."));
 TAutoConsoleVariable<int32> MkCvPhotoDecal(TEXT("s47.hive.PhotoDecalMarks"),1,TEXT("PHOTO-DECAL-MARKS-20261204 (N-12 follow-up): 1 a photo's \"marks in the ground\" claim counts the Hive's four also while they are drawn as decals (s47.hive.GroundFx hides their walls). 0: as before, the visible pieces only (the Hive's decal marks counted only with the ring's other marks in frame)."));
 uint32 MkMix(uint32 V){V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;return V^(V>>16);}
 double MkRoll(int32 Seed,int32 Night,uint32 Salt){return double(MkMix(uint32(Seed)*2654435761u^MkMix(uint32(Night)*40503u+0x4d41524bu)^Salt)%100000u)/100000.;}
 constexpr int32 ReceiverGroup=0;
 int32 MkBits(uint32 V){int32 N=0;for(;V;V&=V-1)++N;return N;}
 void WeekSpan(int32 Week,int32& First,int32& Last){First=Week<=1?1:Week==2?8:Week==3?15:22;Last=Week<=1?7:Week==2?14:Week==3?21:27;}
 // the player noticing, once a channel a night (the session's)
 int32 NoticedNight=0;uint32 NoticedTonight=0;
 int32 SaidNight=0;uint32 SaidTonight=0;
 uint32 SessionN=1;
 uint32 MkTestMask=0; // TUNE-SHOTS-20261203 (SetTestChannels)
 int32 MkForceFewer=-1,MkForceOn=-1,MkForceOnly=-2; // MARK-FEWER-20261203 (S47HiveMark::FTestHold; -1/-2 the cvars)
 double Was0Full(double Level,double H){return (25.+75.*Level)*H/200.;} // HORROR-CRIT3-20261203: the old carrier height (the self test)
}

bool S47HiveMark::On(){using namespace S47HiveMarkLocal;return MkForceOn>=0?MkForceOn!=0:MkCvOn.GetValueOnAnyThread()!=0;}
int32 S47HiveMark::OnlyChannel(){using namespace S47HiveMarkLocal;const int32 V=MkForceOnly>=-1?MkForceOnly:MkCvOnly.GetValueOnAnyThread();return V>=0&&V<int32(EChannel::Count)?V:-1;}
void S47HiveMark::SetTestChannels(uint32 Mask)
{
 FString TuneShotsDir;
 // (MARK-WORLD-SHOTS-20261203: the world's picture test, -S47MarkWorldShots=, as TuneShots)
 const bool bShots=FParse::Value(FCommandLine::Get(),TEXT("S47TuneShots="),TuneShotsDir)||FParse::Value(FCommandLine::Get(),TEXT("S47MarkWorldShots="),TuneShotsDir);
 S47HiveMarkLocal::MkTestMask=bShots?Mask&((1u<<int32(EChannel::Count))-1u):0u;
}
S47HiveMark::EStage S47HiveMark::StageFor(int32 Night)
{
 if(Night>=30)return EStage::Complete;
 if(Night>=28)return EStage::Missing;
 if(Night>=22)return EStage::FourthIsYou;
 if(Night>=15)return EStage::FourthFirst;
 if(Night>=8)return EStage::Fourth;
 return EStage::Three;
}
const TCHAR* S47HiveMark::StageName(EStage S)
{
 static const TCHAR* const N[]={TEXT("three"),TEXT("the fourth"),TEXT("the fourth first"),TEXT("the fourth is you"),TEXT("the fourth missing"),TEXT("complete")};
 return N[FMath::Clamp(int32(S),0,5)];
}
const TCHAR* S47HiveMark::ChannelName(EChannel C)
{
 static const TCHAR* const N[]={TEXT("tune"),TEXT("waterfall"),TEXT("readout"),TEXT("ops"),TEXT("printer"),TEXT("notebook"),TEXT("ground"),TEXT("lights"),TEXT("dogs"),TEXT("sound"),TEXT("photo"),TEXT("phone"),TEXT("dash"),TEXT("dishes")};
 static_assert(UE_ARRAY_COUNT(N)==int32(EChannel::Count),"a name for every channel");
 return int32(C)<int32(EChannel::Count)?N[int32(C)]:TEXT("none");
}
int32 S47HiveMark::Group(EChannel C)
{
 switch(C)
 {
 case EChannel::TuneZoom:case EChannel::Waterfall:case EChannel::Sound:return S47HiveMarkLocal::ReceiverGroup;
 case EChannel::Lights:case EChannel::Dash:return 1; // the craft's lamps and the dash's pulse are the one light
 default:return 2+int32(C);
 }
}
bool S47HiveMark::TextChannel(EChannel C){return C==EChannel::OpsLine||C==EChannel::Printer;}
int32 S47HiveMark::WeekOneNight(int32 Seed){return S47HiveMarkLocal::MkRoll(Seed,0,0x57314e54u)<.5?6:7;}
bool S47HiveMark::QuietNight(int32 Seed,int32 Night)
{
 using namespace S47HiveMarkLocal;
 if(Night<8||Night>27)return false;
 const int32 Week=Night>=22?4:Night>=15?3:2;
 int32 First=0,Last=0;WeekSpan(Week,First,Last);
 const int32 N=Last-First+1;
 const int32 A=First+FMath::Min(N-1,int32(MkRoll(Seed,Week,0x51544131u)*N));
 const int32 B=First+(A-First+1+FMath::Min(N-2,int32(MkRoll(Seed,Week,0x51544132u)*(N-1))))%N;
 return Night==A||Night==B;
}
int32 S47HiveMark::Cap(EStage S)
{
 switch(S){case EStage::Three:return 1;case EStage::Fourth:return 2;case EStage::FourthFirst:return 3;case EStage::FourthIsYou:case EStage::Missing:return 4;default:return 16;}
}
bool S47HiveMark::Budget(EChannel C,int32 Night,int32 Seed,uint32 ShownTonight)
{
 using namespace S47HiveMarkLocal;
 if(Night<1||Night>30||int32(C)>=int32(EChannel::Count))return false;
 const uint32 Bit=1u<<int32(C);
 if(ShownTonight&Bit)return true;
 const EStage S=StageFor(Night);
 if(S==EStage::Three&&Night!=WeekOneNight(Seed)&&Group(C)!=ReceiverGroup)return false;
 // never both text channels before night 29
 if(TextChannel(C)&&Night<29)for(int32 I=0;I<int32(EChannel::Count);++I)if(I!=int32(C)&&TextChannel(EChannel(I))&&(ShownTonight&(1u<<I)))return false;
 uint32 Groups=0;
 for(int32 I=0;I<int32(EChannel::Count);++I)if(ShownTonight&(1u<<I))Groups|=1u<<Group(EChannel(I));
 if(S==EStage::Three){if(Group(C)==ReceiverGroup)return true;Groups&=~(1u<<ReceiverGroup);} // (the week-one three is the background, not the mark)
 if(Groups&(1u<<Group(C)))return true;
 return MkBits(Groups)<Cap(S);
}
S47HiveMark::FMark S47HiveMark::ForWith(bool bOn,int32 Only,EChannel C,int32 Night,int32 Seed,bool bHiveAct,bool bLure,uint32 ShownTonight,int32 NoticedN)
{
 using namespace S47HiveMarkLocal;
 FMark Mk;
 Mk.Stage=StageFor(Night);
 static constexpr float Strength[]={.15f,.5f,.7f,.9f,.6f,1.f};
 Mk.Strength=Strength[FMath::Clamp(int32(Mk.Stage),0,5)];
 Mk.bMirror=Mk.Stage==EStage::FourthFirst;
 Mk.bOnPlayer=Mk.Stage==EStage::FourthIsYou;
 if(!bOn||!bHiveAct||Night<1||Night>30||int32(C)>=int32(EChannel::Count))return Mk;
 if(Only>=0){Mk.bShow=int32(C)==Only;return Mk;}
 switch(Mk.Stage)
 {
 case EStage::Three:
  if(Group(C)!=ReceiverGroup&&!(Night==WeekOneNight(Seed)&&(C==EChannel::OpsLine||C==EChannel::Photo)))return Mk;
  break;
 case EStage::Fourth:if(!bLure)return Mk;break;        // an honest sign: sent to be found
 case EStage::FourthFirst:if(bLure)return Mk;break;    // the rule turned: the lures lose it, the acts carry it first
 default:break;
 }
 if(QuietNight(Seed,Night))
 {
  // the Hive leans where the player looked (at most .3 of its quiet nights)
  const bool bLean=NoticedN>=2&&MkRoll(Seed,Night,0x4c45414eu+uint32(C))<.3;
  if(!bLean)return Mk;
 }
 Mk.bShow=Budget(C,Night,Seed,ShownTonight);
 return Mk;
}
bool S47HiveMark::FewerOn(){using namespace S47HiveMarkLocal;return MkForceFewer>=0?MkForceFewer!=0:MkCvFewer.GetValueOnAnyThread()!=0;}
bool S47HiveMark::CutWith(bool bFewer,EChannel C,int32 Night)
{
 if(!bFewer)return false;
 switch(C)
 {
 case EChannel::Notebook:case EChannel::Dogs:case EChannel::Dash:case EChannel::Phone:return true;
 case EChannel::Printer:return Night<29; // (the month's sheet on nights 29 and 30 stays)
 default:return false;
 }
}
bool S47HiveMark::Cut(EChannel C,int32 Night){return CutWith(FewerOn(),C,Night);}
bool S47HiveMark::Asked(EChannel C)
{
 if(int32(C)>=int32(EChannel::Count))return false;
 return (S47HiveMarkLocal::MkTestMask&(1u<<int32(C)))!=0||OnlyChannel()==int32(C);
}
bool S47HiveMark::Refused(EChannel C,int32 Night){return Cut(C,Night)&&!Asked(C);}
S47HiveMark::FTestHold::FTestHold(int32 bFewer,int32 bOn,int32 Only,uint32 Mask)
{
 using namespace S47HiveMarkLocal;
 WasFewer=MkForceFewer;WasOn=MkForceOn;WasOnly=MkForceOnly;WasMask=MkTestMask;
 WasBook=MakeUnique<S47HiveAuthor::FBook>(S47HiveAuthor::Live());
 MkForceFewer=bFewer;MkForceOn=bOn;MkForceOnly=Only;MkTestMask=Mask&((1u<<int32(EChannel::Count))-1u);
 S47HiveAuthor::Live()=S47HiveAuthor::FBook();
}
S47HiveMark::FTestHold::~FTestHold()
{
 using namespace S47HiveMarkLocal;
 MkForceFewer=WasFewer;MkForceOn=WasOn;MkForceOnly=WasOnly;MkTestMask=WasMask;
 if(WasBook)S47HiveAuthor::Live()=*WasBook;
}
S47HiveMark::FMark S47HiveMark::For(EChannel C,int32 Night,int32 Seed,bool bHiveAct,bool bLure)
{
 // HIVE-MARK3-20261203 (s47.hive.MarkRest): what is one thing to the player is noticed as one (the TUNE zoom and its waterfall)
 // TUNE-SHOTS-20261203: the picture test's channels, every night past the budget (SetTestChannels)
 const int32 OnlyC=int32(C)<int32(EChannel::Count)&&(S47HiveMarkLocal::MkTestMask&(1u<<int32(C)))?int32(C):OnlyChannel();
 // MARK-FEWER-20261203: a cut channel gets the stage and nothing to show (as with the mark off), unless MarkOnly or the mask asks for it
 if(Refused(C,Night))return ForWith(false,-1,C,Night,Seed,bHiveAct,bLure,0u,0);
 return ForWith(On(),OnlyC,C,Night,Seed,bHiveAct,bLure,ShownTonight(Night),RestOn()?NoticedGroup(C):Noticed(C));
}

// ---------------------------------------------------------------- the shape
void S47HiveMark::Points(EStage S,FVector2D (&Out)[4],int32& OutN)
{
 Out[0]=FVector2D(0,0);Out[1]=FVector2D(1,0);Out[2]=FVector2D(2,0);Out[3]=FVector2D(2.62,-.5);OutN=4;
 if(S==EStage::Three||S==EStage::Missing){OutN=3;return;} // (Missing: Out[3] is where the fourth would stand, the gap)
 if(S==EStage::FourthFirst){Out[0]=FVector2D(-.62,-.5);Out[1]=FVector2D(0,0);Out[2]=FVector2D(1,0);Out[3]=FVector2D(2,0);}
}
void S47HiveMark::Beats(EStage S,double Period,double (&OutT)[4],float (&OutCents)[4],float (&OutLen)[4],int32& OutN)
{
 const double P=FMath::IsFinite(Period)&&Period>0?Period:1.;
 for(int32 I=0;I<4;++I){OutT[I]=P*I;OutCents[I]=0.f;OutLen[I]=1.f;}
 OutT[3]=2.62*P;OutCents[3]=-50.f;OutLen[3]=.6f;OutN=4;
 if(S==EStage::Three||S==EStage::Missing){OutN=3;return;}
 if(S==EStage::FourthFirst)
 {
  OutT[0]=0;OutCents[0]=-50.f;OutLen[0]=.6f;
  for(int32 I=1;I<4;++I){OutT[I]=(.62+double(I-1))*P;OutCents[I]=0.f;OutLen[I]=1.f;}
 }
}
int32 S47HiveMark::FourthOf(EStage S){return S==EStage::Three||S==EStage::Missing?-1:S==EStage::FourthFirst?0:3;}
double S47HiveMark::FourthKHz(){return -.5;}
FString S47HiveMark::Text(EStage S)
{
 switch(S)
 {
 case EStage::Three:case EStage::Missing:return TEXT(".  .  .");
 case EStage::FourthFirst:return TEXT(". .  .  .");
 default:return TEXT(".  .  . .");
 }
}
uint8 S47HiveMark::FalseDigit(){return 0x0f;}
FString S47HiveMark::FilmFrame(int32 Before){int32 N=FMath::Clamp(Before,1,36);if(N==47)N=46;return FString::Printf(TEXT("%dA"),N);}
int32 S47HiveMark::RangeLy(int32 Night)
{
 if(Night<=8)return -31;
 if(Night>=30)return 0;
 const int32 V=FMath::RoundToInt(31.*double(30-Night)/22.);
 return -(V==47?46:V);
}
FString S47HiveMark::RangeText(int32 Night){return FString::Printf(TEXT("-%d LY"),-RangeLy(Night));}

// ---------------------------------------------------------------- the motif on a clock
int32 S47HiveMark::BeatAt(const FMark& Mk,double T)
{
 if(!Mk.bShow||Mk.Stage==EStage::Three||!FMath::IsFinite(T)||T<0)return -1;
 double At[4];float Cents[4],Len[4];int32 N=0;
 Beats(Mk.Stage,BeatS,At,Cents,Len,N);
 const double U=FMath::Fmod(T,CycleS);
 for(int32 I=0;I<N;++I)if(U>=At[I]&&U<At[I]+.5*BeatS*double(Len[I]))return I;
 return -1;
}
void S47HiveMark::BeatsIn(const FMark& Mk,double From,double To,TFunctionRef<void(double,float,double,bool)> Out)
{
 BeatsInP(Mk,BeatS,CycleS,From,To,false,Out);
}
void S47HiveMark::BeatsInP(const FMark& Mk,double Period,double Cycle,double From,double To,bool bThree,TFunctionRef<void(double,float,double,bool)> Out)
{
 if(!Mk.bShow||(Mk.Stage==EStage::Three&&!bThree)||!FMath::IsFinite(From)||!FMath::IsFinite(To)||!(To>From)||To<0||To-From>3600.)return;
 if(!FMath::IsFinite(Period)||!(Period>.01)||!FMath::IsFinite(Cycle)||Cycle<4.*Period)return;
 double At[4];float Cents[4],Len[4];int32 N=0;
 Beats(Mk.Stage,Period,At,Cents,Len,N);
 const int32 Fourth=FourthOf(Mk.Stage);
 const int64 C0=int64(FMath::FloorToDouble(FMath::Max(0.,From)/Cycle)),C1=int64(FMath::FloorToDouble(To/Cycle));
 for(int64 C=C0;C<=C1;++C)for(int32 I=0;I<N;++I)
 {
  const double T=double(C)*Cycle+At[I];
  if(T>From&&T<=To)Out(T,Cents[I],.5*Period*double(Len[I]),I==Fourth);
 }
}
float S47HiveMark::RateOf(float Cents){return FMath::IsFinite(Cents)?FMath::Pow(2.f,FMath::Clamp(Cents,-2400.f,2400.f)/1200.f):1.f;}
double S47HiveMark::LampPulse(const FMark& Mk,double T,double Period,double Fallback)
{
 if(!Mk.bShow||Mk.Stage==EStage::Three||!FMath::IsFinite(T)||!(Period>.05))return Fallback;
 double At[4];float Cents[4],Len[4];int32 N=0;
 Beats(Mk.Stage,Period,At,Cents,Len,N);
 const double U=FMath::Fmod(FMath::Abs(T),4.4*Period);
 double K=0;
 for(int32 I=0;I<N;++I){const double D=U-At[I];if(D>=0)K=FMath::Max(K,FMath::Exp(-D/(.35*Period*double(Len[I]))));}
 return .15+.85*K;
}

// ---------------------------------------------------------------- the book
void S47HiveMark::NoteShown(EChannel C,int32 Night)
{
 using namespace S47HiveMarkLocal;
 if(Night<1||Night>=S47HiveAuthor::MarkNights||int32(C)>=int32(EChannel::Count))return;
 S47HiveAuthor::FBook& B=S47HiveAuthor::Live();
 const uint16 Bit=uint16(1u<<int32(C));
 if(B.MarkShown[Night]&Bit)return;
 B.MarkShown[Night]|=Bit;
 if(SaidNight!=Night){SaidNight=Night;SaidTonight=0;}
 if(!(SaidTonight&Bit)){SaidTonight|=Bit;UE_LOG(LogTemp,Display,TEXT("S47: hive mark: night %d (%s) shown on the %s"),Night,StageName(StageFor(Night)),ChannelName(C));}
}
uint32 S47HiveMark::ShownTonight(int32 Night)
{
 if(Night<1||Night>=S47HiveAuthor::MarkNights)return 0;
 return S47HiveAuthor::Live().MarkShown[Night];
}
bool S47HiveMark::Shown(EChannel C,int32 Night){return int32(C)<int32(EChannel::Count)&&(ShownTonight(Night)&(1u<<int32(C)))!=0;}
void S47HiveMark::NoteNoticed(EChannel C,int32 Night)
{
 using namespace S47HiveMarkLocal;
 if(int32(C)>=int32(EChannel::Count)||int32(C)>=S47HiveAuthor::MarkChannels)return;
 if(NoticedNight!=Night){NoticedNight=Night;NoticedTonight=0;}
 if(NoticedTonight&(1u<<int32(C)))return;
 NoticedTonight|=1u<<int32(C);
 uint8& N=S47HiveAuthor::Live().MarkNoticed[int32(C)];
 if(N<250)++N;
 UE_LOG(LogTemp,Display,TEXT("S47: hive mark: night %d the operator looked at it on the %s (%d times)"),Night,ChannelName(C),int32(N));
}
void S47HiveMark::ResetSession(){using namespace S47HiveMarkLocal;NoticedNight=SaidNight=0;NoticedTonight=SaidTonight=0;++SessionN;}
uint32 S47HiveMark::Session(){return S47HiveMarkLocal::SessionN;}
int32 S47HiveMark::ShownNights(EChannel C)
{
 if(int32(C)>=int32(EChannel::Count))return 0;
 int32 N=0;const S47HiveAuthor::FBook& B=S47HiveAuthor::Live();
 for(int32 I=1;I<S47HiveAuthor::MarkNights;++I)N+=(B.MarkShown[I]&(1u<<int32(C)))?1:0;
 return N;
}
int32 S47HiveMark::Noticed(EChannel C)
{
 return int32(C)<S47HiveAuthor::MarkChannels?int32(S47HiveAuthor::Live().MarkNoticed[int32(C)]):0;
}

// ---------------------------------------------------------------- HIVE-MARK2-20261203: the channels out in the world
bool S47HiveMark::WorldOn(){return On()&&S47HiveMarkLocal::MkCvWorld.GetValueOnAnyThread()!=0;}
S47HiveMark::FMark S47HiveMark::ForAct(EChannel C,int32 Night,int32 Seed,bool bHiveAct)
{
 return For(C,Night,Seed,bHiveAct,StageFor(Night)==EStage::Fourth);
}
bool S47HiveMark::GroundSlot(EStage S,int32 Index,int32 Count,double& OutSteps,double& OutRadiusK,bool& bOutGap)
{
 OutSteps=double(Index);OutRadiusK=1.;bOutGap=false;
 if(Index<0||Index>3||Count<5||S==EStage::Three)return false;
 FVector2D P[4];int32 N=0;
 Points(S==EStage::Missing?EStage::Fourth:S,P,N);
 OutSteps=P[Index].X;OutRadiusK=1.+.6*P[Index].Y; // (-.5 below the line: .7 of the ring, inside it)
 if(S==EStage::Missing&&Index==3){bOutGap=true;OutRadiusK=1.;}
 return true;
}
bool S47HiveMark::FormationSlot(EStage S,int32 Light,FVector2D& Out,bool& bOutGap)
{
 bOutGap=false;Out=FVector2D::ZeroVector;
 if(Light<0||Light>3)return false;
 FVector2D P[4];int32 N=0;
 Points(S==EStage::Missing?EStage::Fourth:S,P,N);
 if(S==EStage::Three&&Light==3)return false;
 if(S==EStage::Missing&&Light==3)bOutGap=true;
 // centred on the three (the fourth on beyond them, forward, and down)
 const double Mid=S==EStage::FourthFirst?.5:1.;
 Out=FVector2D(P[Light].X-Mid,P[Light].Y);
 return true;
}
double S47HiveMark::FormationLead(EStage S){return S==EStage::FourthFirst?4.:0.;}
void S47HiveMark::DogBarks(EStage S,double Period,FBark (&Out)[4],int32& OutN)
{
 double T[4];float Cents[4],Len[4];int32 N=0;
 Beats(S,Period,T,Cents,Len,N);
 const int32 Fourth=FourthOf(S);
 for(int32 I=0;I<4;++I)Out[I]=FBark();
 for(int32 I=0;I<N;++I){Out[I].T=T[I];Out[I].Cents=Cents[I];Out[I].bOff=I==Fourth;Out[I].bWhimper=I==Fourth&&S==EStage::FourthIsYou;}
 OutN=N;
}
bool S47HiveMark::FrameMarked(EStage S){return S==EStage::FourthFirst||S==EStage::FourthIsYou;}
void S47HiveMark::EdgeNumber(TArray<FColor>& Px,int32 W,int32 H,const FString& Text)
{
 // a 3 x 5 face, row by row (top first), bit 2 the left column: the edge numbers printed on the film's rebate
 static const uint8 Digits[10][5]={{7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,3,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,2,2},{7,5,7,5,7},{7,5,7,1,7}};
 static const uint8 LetterA[5]={2,5,7,5,5};
 if(W<16||H<16||Px.Num()<W*H||Text.IsEmpty())return;
 const int32 Cell=FMath::Max(1,H/110); // a pixel of the face
 const int32 Y0=H-3-5*Cell;
 int32 X0=W/2-int32(Text.Len())*2*Cell;
 const FColor Ink(232,140,40,255); // the film's own orange
 for(const TCHAR Ch:Text)
 {
  const uint8* G=Ch>='0'&&Ch<='9'?Digits[Ch-'0']:(Ch=='A'?LetterA:nullptr);
  if(G)for(int32 R=0;R<5;++R)for(int32 Cx=0;Cx<3;++Cx)if(G[R]&(4>>Cx))
   for(int32 Dy=0;Dy<Cell;++Dy)for(int32 Dx=0;Dx<Cell;++Dx)
   {
    const int32 X=X0+Cx*Cell+Dx,Y=Y0+R*Cell+Dy;
    if(X<0||X>=W||Y<0||Y>=H)continue;
    FColor& P=Px[Y*W+X];
    // printed through the base: mostly the orange, a little of the frame under it
    P=FColor(uint8((Ink.R*3+P.R)/4),uint8((Ink.G*3+P.G)/4),uint8((Ink.B*3+P.B)/4),255);
   }
  X0+=4*Cell;
 }
}
S47HiveMark::ENote S47HiveMark::NoteForm(EStage S)
{
 switch(S){case EStage::Fourth:return ENote::Indent;case EStage::FourthFirst:return ENote::Margin;case EStage::FourthIsYou:return ENote::Map;default:return ENote::None;}
}
int32 S47HiveMark::DishCount(EStage S,int32 Before,bool bQuiet,bool& bOutFourthAtTruck)
{
 bOutFourthAtTruck=false;
 if(Before>=DishMost)return 0;
 // (quiet dread: one or two dishes to reset in the dark, never more: week 3 two at the window, week 4 one at the window and the fourth)
 if(S==EStage::FourthFirst)return bQuiet?2:3;
 if(S==EStage::FourthIsYou){bOutFourthAtTruck=true;return bQuiet?2:4;}
 return 0;
}
void S47HiveMark::VoiceBeats(EStage S,EVoice V,double Period,double (&OutT)[4],float (&OutCents)[4],float (&OutLen)[4],int32& OutN)
{
 const double P=FMath::IsFinite(Period)&&Period>0?Period:1.;
 switch(V)
 {
 case EVoice::Clicks:Beats(S,P,OutT,OutCents,OutLen,OutN);return;
 case EVoice::Double:
  // two of the three: equal, never the fourth
  Beats(EStage::Three,P,OutT,OutCents,OutLen,OutN);OutN=2;return;
 default:
  // only the three; the fourth is the silence after
  Beats(EStage::Three,P,OutT,OutCents,OutLen,OutN);return;
 }
}
FString S47HiveMark::HeldLine(){return FString(TEXT("HELD OVER ARRAY 47 SEC  -0 LY  "))+Text(EStage::Complete);}

// ---------------------------------------------------------------- HIVE-MARK3-20261203: the rest of section 8
bool S47HiveMark::RestOn(){return WorldOn()&&S47HiveMarkLocal::MkCvRest.GetValueOnAnyThread()!=0;}
bool S47HiveMark::LandOnFreshOn(){return RestOn()&&S47HiveMarkLocal::MkCvLand.GetValueOnAnyThread()!=0;}
bool S47HiveMark::LandsOnFresh(bool bOn,bool bFreshStand,bool bSameArea,bool bForced,bool bSpine){return bOn&&bFreshStand&&bSameArea&&!bForced&&!bSpine;}
bool S47HiveMark::EarTagOn(){return WorldOn()&&S47HiveMarkLocal::MkCvEar.GetValueOnAnyThread()!=0;}
bool S47HiveMark::EarTagFits(bool bOn,EStage S,bool bShown,int32 TagNight,int32 SiteNight){return bOn&&bShown&&S==EStage::Fourth&&SiteNight>=8&&SiteNight<=14&&(TagNight<=0||TagNight==SiteNight);}
bool S47HiveMark::PhotoStage(EStage S){return S==EStage::Three||S==EStage::Fourth;}
bool S47HiveMark::PhotoFourth(EStage S,const TArray<FVector2D>& Lights,double Aspect,FVector2D& OutUv)
{
 OutUv=FVector2D::ZeroVector;
 if(!PhotoStage(S)||Lights.Num()<1||!FMath::IsFinite(Aspect)||Aspect<.2||Aspect>5.)return false;
 // on the print in its own proportions (x across Aspect wide, y down 1 high), so the hook keeps its shape
 TArray<FVector2D> Pts;
 for(const FVector2D& L:Lights)if(FMath::IsFinite(L.X)&&FMath::IsFinite(L.Y)&&Pts.Num()<8)Pts.Add(FVector2D(L.X*Aspect,L.Y));
 if(Pts.Num()<1)return false;
 Pts.Sort([](const FVector2D& A,const FVector2D& B){return A.X<B.X;});
 const FVector2D First=Pts[0],Last=Pts.Last();
 FVector2D Along(1.,0.);double Spacing=.05;
 const double Span=(Last-First).Size();
 if(Pts.Num()>=2&&Span>1e-4){Along=(Last-First)/Span;Spacing=FMath::Clamp(Span/double(Pts.Num()-1),.015,.25);}
 // below the line on the print (y grows downward)
 FVector2D Down(-Along.Y,Along.X);
 if(Down.Y<0)Down=-Down;
 const FVector2D P=Last+Along*(.62*Spacing)+Down*(.5*Spacing);
 const FVector2D Uv(P.X/Aspect,P.Y);
 if(Uv.X<.03||Uv.X>.97||Uv.Y<.03||Uv.Y>.97)return false;
 OutUv=Uv;
 return true;
}
void S47HiveMark::FilmPoint(TArray<FColor>& Px,int32 W,int32 H,const FVector2D& Uv,const TArray<FVector2D>& Ref,float Gain)
{
 if(W<8||H<8||Px.Num()<W*H||!FMath::IsFinite(Uv.X)||!FMath::IsFinite(Uv.Y)||!FMath::IsFinite(Gain)||Gain<=0.f)return;
 const double Scale=double(W)/640.;
 // its tint from the lights already on the frame: the brightest pixel near each, averaged
 double Rs=0,Gs=0,Bs=0;int32 Found=0;
 const int32 Look=FMath::Max(2,FMath::RoundToInt(3.*Scale));
 for(const FVector2D& R:Ref)
 {
  if(!FMath::IsFinite(R.X)||!FMath::IsFinite(R.Y))continue;
  const int32 Cx=FMath::RoundToInt(R.X*W),Cy=FMath::RoundToInt(R.Y*H);
  int32 Best=-1;FColor Bc(0,0,0,255);
  for(int32 Y=Cy-Look;Y<=Cy+Look;++Y)for(int32 X=Cx-Look;X<=Cx+Look;++X)
  {
   if(X<0||X>=W||Y<0||Y>=H)continue;
   const FColor& C=Px[Y*W+X];const int32 Lum=C.R*3+C.G*6+C.B;
   if(Lum>Best){Best=Lum;Bc=C;}
  }
  if(Best>=0){Rs+=Bc.R;Gs+=Bc.G;Bs+=Bc.B;++Found;}
 }
 double Tr=240,Tg=232,Tb=214; // a lamp seen far off on night film, when the lights read too faint to take a tint from
 if(Found>0&&(Rs*3+Gs*6+Bs)/double(Found)>=10*90){Tr=Rs/Found;Tg=Gs/Found;Tb=Bs/Found;}
 const double Core=FMath::Max(.7,1.1*Scale),Halo=3.2*Core;
 const int32 Reach=FMath::CeilToInt(3.*Halo);
 const double Cx=Uv.X*W,Cy=Uv.Y*H;
 for(int32 Y=FMath::FloorToInt(Cy)-Reach;Y<=FMath::CeilToInt(Cy)+Reach;++Y)for(int32 X=FMath::FloorToInt(Cx)-Reach;X<=FMath::CeilToInt(Cx)+Reach;++X)
 {
  if(X<0||X>=W||Y<0||Y>=H)continue;
  const double D2=FMath::Square(X+.5-Cx)+FMath::Square(Y+.5-Cy);
  const double K=FMath::Min(1.,double(Gain)*(FMath::Exp(-D2/(2.*Core*Core))+.2*FMath::Exp(-D2/(2.*Halo*Halo))));
  if(K<.004)continue;
  FColor& P=Px[Y*W+X];
  // screen: light added on the emulsion, never darker, never past white
  const auto Screen=[K](uint8 Was,double Tint){return uint8(FMath::Clamp(255.-(255.-double(Was))*(1.-K*Tint/255.),0.,255.));};
  P=FColor(Screen(P.R,Tr),Screen(P.G,Tg),Screen(P.B,Tb),255);
 }
}
bool S47HiveMark::GroundSeen(double DistM,bool bLamp,bool bOnFoot){return bLamp&&bOnFoot&&FMath::IsFinite(DistM)&&DistM>=0.&&DistM<=GroundSeenM;}
bool S47HiveMark::OpsCarries(const FString& Line)
{
 const FString L=Line.TrimEnd();
 return L.EndsWith(TEXT(".  ."))||L.EndsWith(TEXT(". ."));
}
int32 S47HiveMark::NoticedGroup(EChannel C)
{
 if(int32(C)>=int32(EChannel::Count))return 0;
 int32 N=0;
 for(int32 I=0;I<int32(EChannel::Count);++I)if(Group(EChannel(I))==Group(C))N+=Noticed(EChannel(I));
 return N;
}
bool S47HiveMark::FreshBefore(EStage S,bool bLure,bool bPlace){return S==EStage::FourthFirst&&bLure&&bPlace;}
bool S47HiveMark::FreshMayArm(bool bArmed,bool bField,bool bVisitOn){return !bArmed&&!bField&&!bVisitOn;}
bool S47HiveMark::FreshKept(bool bFresh,bool bArmed,bool bRaked,bool bSamePlace){return bFresh&&bArmed&&!bRaked&&bSamePlace;}
bool S47HiveMark::LampSlot(EStage S,double& OutSteps,double& OutRadiusK)
{
 OutSteps=0.;OutRadiusK=1.;
 FVector2D P[4];int32 N=0;
 switch(S)
 {
 case EStage::Fourth:case EStage::Complete:Points(EStage::Fourth,P,N);OutSteps=P[3].X;OutRadiusK=1.+.6*P[3].Y;return true;
 case EStage::FourthFirst:Points(EStage::FourthFirst,P,N);OutSteps=P[0].X;OutRadiusK=1.+.6*P[0].Y;return true;
 case EStage::FourthIsYou:OutSteps=0.;OutRadiusK=0.;return true; // under the middle: over the player
 default:return false;
 }
}
double S47HiveMark::FourthLampPulse(const FMark& Mk,double T,double Period)
{
 const int32 Fourth=FourthOf(Mk.Stage);
 if(!Mk.bShow||Fourth<0||!FMath::IsFinite(T)||!FMath::IsFinite(Period)||!(Period>.05))return 0.;
 double At[4];float Cents[4],Len[4];int32 N=0;
 Beats(Mk.Stage,Period,At,Cents,Len,N);
 if(Fourth>=N)return 0.;
 const double U=FMath::Fmod(FMath::Abs(T),4.4*Period),D=U-At[Fourth];
 return .1+.9*(D>=0.?FMath::Exp(-D/(.35*Period*double(Len[Fourth]))):0.);
}

// ---------------------------------------------------------------- HORROR-CRIT3-20261203 (horror-critique3.md 2, 4, 5, 8)
bool S47HiveMark::BigOnceOn(){return S47HiveMarkLocal::MkCvBig.GetValueOnAnyThread()!=0;}
int32 S47HiveMark::FirstShownFrom(EChannel C,int32 From)
{
 if(int32(C)>=int32(EChannel::Count))return 0;
 const S47HiveAuthor::FBook& B=S47HiveAuthor::Live();
 for(int32 I=FMath::Max(1,From);I<S47HiveAuthor::MarkNights;++I)if(B.MarkShown[I]&(1u<<int32(C)))return I;
 return 0;
}
bool S47HiveMark::BigNight(bool bOn,const FMark& Mk,int32 Night,int32 FirstNight)
{
 return bOn&&Mk.bShow&&Mk.Stage==EStage::Fourth&&Night>=8&&(FirstNight<=0||FirstNight==Night);
}
double S47HiveMark::FalseDigitS(){return BigOnceOn()?.3:.07;}
bool S47HiveMark::PlainOn(){return S47HiveMarkLocal::MkCvPlain.GetValueOnAnyThread()!=0;}
bool S47HiveMark::PlainStage(bool bPlain,const FMark& Mk)
{
 return bPlain&&Mk.bShow&&(Mk.Stage==EStage::Fourth||Mk.Stage==EStage::FourthIsYou);
}
S47HiveMark::FCarrierLook S47HiveMark::CarrierLook(bool bPlainStage,double Level,double H,bool bLive,bool bKeyed,double KeySigma)
{
 FCarrierLook C;
 if(!bPlainStage)
 {
  // as before: drawn only while it keys, (25 + 75 x level) of 200 of the plot, as wide as the neighbour's key
  C.Full=(25.+75.*Level)*H/200.;C.bDraw=bKeyed;C.Amp=bKeyed?C.Full:0.;C.Sigma=KeySigma;
  return C;
 }
 C.Full=(55.+70.*Level)*H/200.;C.bDraw=bLive;C.Amp=bKeyed?C.Full:bLive?C.Full*CarrierRest:0.;C.Sigma=CarrierPx;
 return C;
}
bool S47HiveMark::RisingOn(){return S47HiveMarkLocal::MkCvRising.GetValueOnAnyThread()!=0;}
bool S47HiveMark::RisingStage(bool bRising,bool bPlainStage,const FMark& Mk)
{
 return bRising&&bPlainStage&&Mk.bShow&&Mk.Stage==EStage::FourthIsYou;
}
double S47HiveMark::SpurHeightRising(bool bRising,bool bPlain,bool bBig,bool bFourth,bool bOnBeat)
{
 if(bRising)return PlainSpurH*RisingK*(bFourth?RisingFourthK:1.)*(bOnBeat?1.:RisingOff);
 return SpurHeight(bPlain,bBig,bFourth,bOnBeat);
}
double S47HiveMark::SpurHeight(bool bPlain,bool bBig,bool bFourth,bool bOnBeat)
{
 if(bPlain)return PlainSpurH*(bBig?2.:1.)*(bFourth?PlainFourthK:1.)*(bOnBeat?1.:PlainSpurOff);
 return (bBig?BigSpurH:SpurH)*(bFourth?.6:1.)*(bOnBeat?1.:bBig?.6:.35);
}
bool S47HiveMark::HonestNoticeOn(){return S47HiveMarkLocal::MkCvHonest.GetValueOnAnyThread()!=0;}
bool S47HiveMark::SeenFor(double& Acc,bool bSeen,double Dt,double Need)
{
 if(!bSeen||!FMath::IsFinite(Acc)){Acc=0;return false;}
 const double Was=Acc;
 Acc+=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
 return Was<Need&&Acc>=Need;
}
bool S47HiveMark::RangeWanderOn(){return S47HiveMarkLocal::MkCvWander.GetValueOnAnyThread()!=0;}
int32 S47HiveMark::RangeLyFor(int32 Seed,int32 Night)
{
 using namespace S47HiveMarkLocal;
 if(Night>=30)return 0;
 const int32 N=FMath::Max(8,Night);
 if(N>=22)
 {
  // week 4: it closes in, but not in order (the reach narrows night by night, the value inside it is the seed's)
  const int32 Reach=FMath::Max(4,12-(N-22));
  return -(1+FMath::Min(Reach-1,int32(MkRoll(Seed,N,0x52414e47u)*double(Reach))));
 }
 // weeks 2-3: far, wandering; one night near (10-19) and the next far again
 const int32 Near=10+FMath::Min(9,int32(MkRoll(Seed,0,0x4e454152u)*10.));
 if(N==Near)return -(2+FMath::Min(4,int32(MkRoll(Seed,N,0x4e523031u)*5.)));
 if(N==Near+1)return -(24+FMath::Min(6,int32(MkRoll(Seed,N,0x46415231u)*7.)));
 return -(14+FMath::Min(16,int32(MkRoll(Seed,N,0x57414e44u)*17.)));
}
int32 S47HiveMark::RangeNow(int32 Seed,int32 Night){return RangeWanderOn()?RangeLyFor(Seed,Night):RangeLy(Night);}
bool S47HiveMark::FirstFourthOn(){return S47HiveMarkLocal::MkCvFirst.GetValueOnAnyThread()!=0;}
bool S47HiveMark::FirstFourthShows(bool bOn,int32 Night,int32 ShownOther){return bOn&&(Night==6||Night==7)&&ShownOther<=0;}
int32 S47HiveMark::PhotoNightsWeekOne(int32 Except)
{
 int32 N=0;const S47HiveAuthor::FBook& B=S47HiveAuthor::Live();
 for(int32 I=1;I<=7&&I<S47HiveAuthor::MarkNights;++I)if(I!=Except&&(B.MarkShown[I]&(1u<<int32(EChannel::Photo))))++N;
 return N;
}
bool S47HiveMark::SkyFrame(const FVector& Forward)
{
 const FVector F=Forward.GetSafeNormal();
 return !F.IsNearlyZero()&&F.Y>=SkyUp;
}
FVector S47HiveMark::SkyPointDir(const FVector& Forward,int32 Seed,int32 Shot)
{
 using namespace S47HiveMarkLocal;
 const FVector F=Forward.GetSafeNormal();
 if(F.IsNearlyZero())return F;
 // a few degrees off the middle: 4 to 9 to a side, 2 to 6 up or down (a lens of 40 degrees or more keeps it well in the frame)
 const double Side=(MkRoll(Seed,Shot,0x534b5931u)<.5?-1.:1.)*FMath::DegreesToRadians(4.+5.*MkRoll(Seed,Shot,0x534b5932u));
 const double Up=(MkRoll(Seed,Shot,0x534b5933u)<.5?-1.:1.)*FMath::DegreesToRadians(2.+4.*MkRoll(Seed,Shot,0x534b5934u));
 FVector Right=FVector::CrossProduct(F,FVector(0,1,0)).GetSafeNormal();
 if(Right.IsNearlyZero())Right=FVector(1,0,0);
 const FVector Upv=FVector::CrossProduct(Right,F).GetSafeNormal();
 return (F+Right*FMath::Tan(Side)+Upv*FMath::Tan(Up)).GetSafeNormal();
}

// HORROR-CRIT4-20261203 (horror-critique4.md, changes 1 and 3)
bool S47HiveMark::CleanReadsOn(){return S47HiveMarkLocal::MkCvClean.GetValueOnAnyThread()!=0;}
S47HiveMark::FCleanZone S47HiveMark::CleanZone(bool bOn,const FMark& Mk,bool bAhead,double Delta,double PlotW)
{
 FCleanZone Z;
 if(!bAhead)return Z;
 const double Old=CleanOldDelta*Delta;
 if(bOn&&Mk.bShow&&Mk.Stage==EStage::FourthFirst&&FMath::IsFinite(Delta)&&Delta>0.)
 {
  // week 3: wide, dead flat, a hard edge (never narrower than the old zone)
  Z.Half=FMath::Max(Old,FMath::Min(CleanWideDelta*Delta,CleanWideMaxW*FMath::Max(0.,PlotW)));Z.Ramp=0;Z.bDeadBetween=true;
  return Z;
 }
 Z.Half=Old;Z.Ramp=CleanOldRamp*Delta; // (as before: 2.5 spacings and a half-spacing ramp)
 return Z;
}
double S47HiveMark::CleanAt(const FCleanZone& Z,double Dist)
{
 if(!(Z.Half>0.))return 0.;
 if(!(Z.Ramp>0.))return Dist<=Z.Half?1.:0.;
 return FMath::Clamp(1.-(Dist-Z.Half)/Z.Ramp,0.,1.);
}
bool S47HiveMark::MissingPlain(bool bOn,const FMark& Mk){return bOn&&Mk.bShow&&Mk.Stage==EStage::Missing;}
bool S47HiveMark::InGap(double X,double GapX,double Delta){return FMath::IsFinite(X)&&FMath::IsFinite(GapX)&&Delta>0.&&FMath::Abs(X-GapX)<=.5*Delta;}
bool S47HiveMark::FallRisingOn(){return S47HiveMarkLocal::MkCvFallRise.GetValueOnAnyThread()!=0;}
S47HiveMark::FFallSize S47HiveMark::FallSize(bool bRising,bool bPlain,EStage S)
{
 FFallSize Z; // (as before: a dot one row tall, the fourth .03 aside, the burn a dot for 90 s)
 if(!bPlain)return Z;
 Z.Half=FallHalf;Z.Rows=FallRowsTall;Z.Fourth=FallFourth; // (weeks 2 and 4 plain, as HORROR-CRIT3 drew them)
 if(bRising&&S==EStage::FourthIsYou)
 {
  Z.Half=FallHalf*FallRiseWide;Z.Rows=FallRiseRows;
  Z.Fourth=FMath::Max(FallFourth,2.4f*Z.Half); // (the fourth clear of the three's wider traces)
  Z.BurnHalf=Z.Half;Z.BurnRows=Z.Rows;Z.BurnS=FallRiseBurnS;
 }
 return Z;
}
float S47HiveMark::FallArea(const FFallSize& Z){return 2.f*Z.Half*float(Z.Rows);}

// ---------------------------------------------------------------- GROUND-SEEN-20261203: the ground's marks read
bool S47HiveMark::GroundReadsOn(){return S47HiveMarkLocal::MkCvGroundReads.GetValueOnAnyThread()!=0;}
float S47HiveMark::GroundLum(const FLinearColor& C){return .2126f*C.R+.7152f*C.G+.0722f*C.B;}
S47HiveMark::FGroundLook S47HiveMark::GroundLook(bool bReads,EStage S)
{
 FGroundLook L; // (as before: the old disc, 1.5 x .8 m, dark brown, round the ring)
 if(!bReads||S==EStage::Three)return L;
 const double F=S==EStage::Fourth?.55:S==EStage::FourthFirst?.75:S==EStage::Missing?.85:1.;
 const auto GrTint=[](double V,double G,double B){return FLinearColor(float(V),float(V*G),float(V*B));};
 L.bReads=true;L.Fresh=F;L.StepM=GroundStepM;
 L.W=.9+.2*F;L.D=.82+.18*F; // about a metre across, a little more the fresher
 // matte (no sheen for the lamp's hotspot to turn grey), dark, the core darker still
 L.Wall=GrTint(FMath::Lerp(.035,.018,F),.8,.6);L.WallRough=1.f; // (matte by roughness alone: the web materials have no Specular parameter)
 L.CoreK=.6;L.Core=GrTint(FMath::Lerp(.016,.005,F),.8,.62);
 // the soil pressed up round it, lighter than the dirt
 L.RimK=1.16+.08*F;L.Rim=GrTint(FMath::Lerp(.30,.40,F),.84,.64);
 if(F>=.95){L.HaloK=1.9;L.Halo=GrTint(.02,.8,.65);L.HaloOpacity=.55f;L.bScorch=true;} // week 4 and 30: a faint scorch round it
 else{L.HaloK=1.55+.15*F;L.Halo=GrTint(.33,.85,.64);L.HaloOpacity=float(.22+.18*F);} // dust pushed out
 return L;
}
bool S47HiveMark::GroundLine(EStage S,int32 Index,FVector2D& Out,bool& bOutGap)
{
 Out=FVector2D::ZeroVector;bOutGap=false;
 if(Index<0||Index>3||S==EStage::Three)return false;
 FVector2D P[4];int32 N=0;
 Points(S==EStage::Missing?EStage::Fourth:S,P,N);
 double Lo=P[0].X,Hi=P[0].X;
 for(const FVector2D& Q:P){Lo=FMath::Min(Lo,Q.X);Hi=FMath::Max(Hi,Q.X);}
 Out=FVector2D(P[Index].X-.5*(Lo+Hi),P[Index].Y);
 bOutGap=S==EStage::Missing&&Index==3;
 return true;
}
int32 S47HiveMark::GroundTurn(TArrayView<const FVector2D> Four,TArrayView<const FVector2D> Rest,TArrayView<const FVector2D> Cows,int32 Turns,double ClearM)
{
 if(Turns<=0||Cows.Num()==0||(Four.Num()==0&&Rest.Num()==0))return 0;
 // the least room any of Pts has from a cow at turn K
 const auto RoomAt=[&](TArrayView<const FVector2D> Pts,int32 K)
 {
  const double Th=2.*PI*double(K)/double(Turns),Cs=FMath::Cos(Th),Sn=FMath::Sin(Th);
  double Room=1e18;
  for(const FVector2D& Mk:Pts)
  {
   const FVector2D R(Mk.X*Cs-Mk.Y*Sn,Mk.X*Sn+Mk.Y*Cs);
   for(const FVector2D& Cw:Cows)Room=FMath::Min(Room,FVector2D::Distance(R,Cw));
  }
  return Room;
 };
 for(int32 K=0;K<Turns;++K)if(RoomAt(Four,K)>=ClearM&&RoomAt(Rest,K)>=ClearM)return K; // the whole ring clear
 int32 Best=0;double BestRoom=-1.;
 for(int32 K=0;K<Turns;++K)
 {
  const double Room=RoomAt(Four,K);
  if(Room>=ClearM)return K; // the four clear, the rest as it falls
  if(Room>BestRoom){BestRoom=Room;Best=K;}
 }
 return Best;
}

// ---------------------------------------------------------------- GROUND-FX-20261203: the ground's marks as decals
bool S47HiveMark::GroundFxOn(){return S47HiveMarkLocal::MkCvGroundFx.GetValueOnAnyThread()!=0;}
bool S47HiveMark::GroundFxHas(const TCHAR* ObjectPath)
{
 if(!ObjectPath||!*ObjectPath)return false;
 const FString Pkg=FPackageName::ObjectPathToPackageName(FString(ObjectPath));
 return FPackageName::IsValidLongPackageName(Pkg)&&FPackageName::DoesPackageExist(Pkg);
}
S47HiveMark::EGroundPath S47HiveMark::GroundPath(bool bReadsOn,bool bFxOn,bool bLookReads,bool bDecalThere)
{
 if(!bReadsOn||!bLookReads)return EGroundPath::Old;
 return bFxOn&&bDecalThere?EGroundPath::Fx:EGroundPath::Reads;
}
FLinearColor S47HiveMark::GroundFxTint(const FLinearColor& Want,const float* Mean)
{
 if(!Mean)return Want;
 const auto Ch=[](float W,float Mn){return FMath::Clamp(W/FMath::Max(Mn,1e-3f),0.f,12.f);};
 return FLinearColor(Ch(Want.R,Mean[0]),Ch(Want.G,Mean[1]),Ch(Want.B,Mean[2]),1.f);
}
S47HiveMark::FGroundFx S47HiveMark::GroundFxLook(const FGroundLook& L,double K)
{
 FGroundFx X;
 if(!L.bReads||L.RimK<=1.||L.W<=0.||L.D<=0.)return X;
 const double Kk=FMath::Clamp(K,.1,2.),Wr=L.W*.5*Kk,Dr=L.D*.5*Kk,F=FMath::Clamp(L.Fresh,0.,1.);
 // GROUND-FX2: the wall's edge GroundLook's; the soil pushed up round it wider than the cylinders' thin ring (it has to read at 5-8 m)
 const double Pk=1.+GroundFxRimWiden*(L.RimK-1.);
 X.PrintRX=Pk*Wr;X.PrintRY=Pk*Dr;
 X.WallFrac=1./Pk;X.CoreFrac=FMath::Clamp(L.CoreK,0.,1.)/Pk;
 const double Hk=FMath::Max(L.HaloK,Pk*GroundFxHaloOver);
 X.HaloRX=Hk*Wr;X.HaloRY=Hk*Dr;
 // (the torn edge reaches a little past the radius: the box a seventh wider, and 5 cm)
 X.PrintHalfM=FMath::Max(X.PrintRX,X.PrintRY)*1.15+.05;X.HaloHalfM=FMath::Max(X.HaloRX,X.HaloRY)*1.15+.05;
 // pressed 5-9 cm at the middle, the soil pushed up 2.5-4 cm round it: the fresher, the deeper; the slopes doubled for the grazing lamp
 X.BowlM=(.05+.04*F)*Kk;X.RimUpM=(.025+.015*F)*Kk;X.NormalGain=GroundFxNormalGain;
 // the rim's outer slope feathers into the ground; its edge torn a third of the rim's width (crumbly, not a drawn ellipse)
 const double Band=FMath::Min(X.PrintRX,X.PrintRY)*(1.-X.WallFrac);
 X.FadeM=.55*Band;X.TearM=.3*Band;
 // colours (linear albedo) against the ground's own brightness: the rim lighter (GroundLook's hue), the inner wall darkest, the floor
 // only moderately darker than the ground (the fresher, the darker a little); none of it black
 const float G=GroundFxGroundLum;
 const auto Hue=[](const FLinearColor& C,float Lum){const float L0=GroundLum(C);return L0>1e-5f?FLinearColor(C.R*Lum/L0,C.G*Lum/L0,C.B*Lum/L0,1.f):FLinearColor(Lum,Lum,Lum,1.f);};
 X.Tint=Hue(L.Rim,G*float(FMath::Lerp(1.32,1.42,F)));
 X.WallAO=float(FMath::Lerp(.50,.42,F));X.CoreAO=float(FMath::Lerp(.62,.54,F));
 X.RoughRim=.92f;X.RoughPit=FMath::Max(L.WallRough,.95f);
 X.bScorch=L.bScorch;
 if(L.bScorch){X.Halo=Hue(L.Halo,.085f);X.HaloOpacity=.6f;} // week 4: charred, cracked, darker than the ground, not black
 else{X.Halo=Hue(L.Halo,G*1.45f);X.HaloOpacity=float(FMath::Lerp(.40,.48,F));} // the dust pushed out: lighter, rougher
 return X;
}
// GROUND-FX3-20261204 (N-12): the round-3 look over GROUND-FX2's (S47HiveMark.h)
bool S47HiveMark::PhotoDecalMarksOn(){return S47HiveMarkLocal::MkCvPhotoDecal.GetValueOnAnyThread()!=0;}
bool S47HiveMark::PhotoDecalCounts(bool bOn,bool bShown,bool bDrawnAsDecal){return bOn&&bShown&&bDrawnAsDecal;}
FBox S47HiveMark::PhotoDecalBox(const FVector& AtUE,double HalfCm)
{
 const double H=FMath::Max(HalfCm,1.);
 return FBox(AtUE-FVector(H,H,1.),AtUE+FVector(H,H,1.));
}
bool S47HiveMark::GroundFx3On(){return S47HiveMarkLocal::MkCvGroundFx3.GetValueOnAnyThread()!=0;}
S47HiveMark::FGroundFx S47HiveMark::GroundFxLook(const FGroundLook& L,double K,bool bRound3)
{
 FGroundFx X=GroundFxLook(L,K);
 if(!bRound3||X.PrintRX<=0.||X.PrintRY<=0.)return X;
 const double Kk=FMath::Clamp(K,.1,2.),Wr=L.W*.5*Kk,Dr=L.D*.5*Kk,F=FMath::Clamp(L.Fresh,0.,1.);
 X.bFx3=true;
 // the rim narrower than GROUND-FX2's and the dust a thin skirt: plain ground between the four (the hook, not one dark smear)
 const double Pk=1.+GroundFx3RimWiden*(L.RimK-1.);
 X.PrintRX=Pk*Wr;X.PrintRY=Pk*Dr;
 X.WallFrac=1./Pk;X.CoreFrac=FMath::Clamp(L.CoreK,0.,1.)/Pk;
 const double Hk=Pk*GroundFx3HaloOver;
 X.HaloRX=Hk*Wr;X.HaloRY=Hk*Dr;
 X.PrintHalfM=FMath::Max(X.PrintRX,X.PrintRY)*1.15+.05;X.HaloHalfM=FMath::Max(X.HaloRX,X.HaloRY)*1.15+.05;
 // pressed 5.5-9 cm, the lip 2-3 cm up; the slopes for a lamp held at the hip (a grazing light)
 X.BowlM=(.055+.035*F)*Kk;X.RimUpM=(.02+.012*F)*Kk;X.NormalGain=GroundFx3Gain;
 const double Rmin=FMath::Min(X.PrintRX,X.PrintRY),Band=Rmin*(1.-X.WallFrac);
 X.FadeM=.45*Band;X.TearM=.22*Band;
 X.WallBand=FMath::Clamp(.06*Kk/Rmin,.03,.2); // about 6 cm of steep wall
 X.LipFrac=.38*(1.-X.WallFrac);              // the pale lip about 4-6 cm wide
 X.GrooveM=.006*Kk;X.GrooveW=FMath::Max(.014*Kk/Rmin,.005);
 X.Pebbles=L.bScorch?16:24;X.PebbleRM=.03*Kk;
 // colours against the ground's brightness: the lip pale (week 4 ash-pale), the rim's slope back near the ground, the floor about the
 // ground (a little darker the fresher; week 4 burnt darker), only a narrow line at the wall dark; nothing black
 const float G=GroundFxGroundLum;
 const auto Hue=[](const FLinearColor& C,float Lum){const float L0=GroundLum(C);return L0>1e-5f?FLinearColor(C.R*Lum/L0,C.G*Lum/L0,C.B*Lum/L0,1.f):FLinearColor(Lum,Lum,Lum,1.f);};
 const FLinearColor LipC=L.bScorch?FLinearColor::LerpUsingHSV(L.Rim,FLinearColor(.62f,.60f,.56f),.55f):L.Rim;
 const float LipLum=G*(L.bScorch?1.72f:float(FMath::Lerp(1.50,1.60,F)));
 X.Tint=Hue(LipC,LipLum);
 X.RimAO=FMath::Clamp(G*1.08f/LipLum,.3f,1.f);
 X.CoreAO=FMath::Clamp(G*(L.bScorch?.6f:float(FMath::Lerp(1.,.9,F)))/LipLum,.2f,1.f);
 X.WallAO=FMath::Clamp(G*(L.bScorch?.3f:.4f)/LipLum,.12f,1.f);
 X.RoughPit=L.bScorch?.55f:.68f;X.RoughRim=.95f;
 X.HaloOpacity=L.bScorch?.5f:float(FMath::Lerp(.28,.34,F));
 return X;
}
double S47HiveMark::GroundFxHeight(const FGroundFx& F,double Lx,double Ly)
{
 if(F.PrintRX<=0.||F.PrintRY<=0.)return 0.;
 const double S=FMath::Sqrt(FMath::Square(Lx/F.PrintRX)+FMath::Square(Ly/F.PrintRY)); // 1 at the rim's outer edge
 if(S>=1.)return 0.;
 const double Wf=FMath::Clamp(F.WallFrac,.3,.97);
 if(F.bFx3)
 {
  // GROUND-FX3: a flat pressed floor (a slight dish, two faint rings), a steep wall over WallBand, a lip steep inside and long outside
  const double Wb=FMath::Clamp(F.WallBand,.01,.5*Wf);
  if(S<Wf)
  {
   const double T=FMath::SmoothStep(Wf-Wb,Wf,S),Fl=FMath::Min(S/FMath::Max(Wf-Wb,.05),1.);
   double H=-F.BowlM*(1.-T)*(1.+.12*(1.-Fl*Fl));
   for(const double Rk:{.36,.68})H-=F.GrooveM*(1.-T)*FMath::Exp(-FMath::Square((S-Rk*(Wf-Wb))/FMath::Max(F.GrooveW,1e-3)));
   return H;
  }
  const double R=(S-Wf)/(1.-Wf),Rc=.3;
  return F.RimUpM*(R<Rc?FMath::Sin(.5*PI*R/Rc):FMath::Pow(1.-(R-Rc)/(1.-Rc),1.6));
 }
 if(S<Wf)
 {
  // a floor nearly flat, the wall steepest at its edge (as a hoof or a foot leaves it), the core a little deeper still
  const double Q=S/Wf,Cf=FMath::Clamp(F.CoreFrac/Wf,0.,.95);
  double H=-F.BowlM*(1.-Q*Q*Q);
  if(Cf>0.&&Q<Cf)H-=F.BowlM*.35*(1.-FMath::Square(Q/Cf));
  return H;
 }
 // the rim: up from the wall's edge, steeper on its inside, back down to nothing at its outer edge
 const double R=(S-Wf)/(1.-Wf);
 return F.RimUpM*FMath::Sin(PI*FMath::Pow(R,.7));
}
void S47HiveMark::GroundFxMaps(const FGroundFx& F,double Turn,uint32 Seed,TArray<FColor>& OutNormal,TArray<FColor>& OutOrh)
{
 const int32 N=FMath::Clamp(F.MapSize,8,512);
 OutNormal.SetNumUninitialized(N*N);OutOrh.SetNumUninitialized(N*N);
 const double Span=FMath::Max(2.*F.PrintHalfM,.01),Dx=Span/N,Ct=FMath::Cos(Turn),St=FMath::Sin(Turn);
 const double Wf=FMath::Clamp(F.WallFrac,.3,.97),Gain=FMath::Clamp(F.NormalGain,.25,4.);
 // clods: a value noise in the world's metres (2.5 cm and 1.1 cm), a few millimetres high on the floor, crumbly on the rim
 const auto Hash=[Seed](int32 Ix,int32 Iy){return double(S47HiveMarkLocal::MkMix(uint32(Ix)*73856093u^uint32(Iy)*19349663u^Seed)&0xffffu)/65535.;};
 const auto Value=[&Hash](double Wx,double Wy,double Cell)
 {
  const double Gx=Wx/Cell,Gy=Wy/Cell;const int32 Ix=FMath::FloorToInt(Gx),Iy=FMath::FloorToInt(Gy);const double Fx=Gx-Ix,Fy=Gy-Iy;
  const double A=FMath::Lerp(Hash(Ix,Iy),Hash(Ix+1,Iy),Fx),B=FMath::Lerp(Hash(Ix,Iy+1),Hash(Ix+1,Iy+1),Fx);
  return FMath::Lerp(A,B,Fy)-.5;
 };
 const auto Clod=[&Value](double Wx,double Wy){return .7*Value(Wx,Wy,.025)+.3*Value(Wx+.31,Wy-.17,.011);};
 const auto ClodM=[Wf](double S){return S<Wf?FMath::Lerp(.0018,.0025,FMath::SmoothStep(Wf*.6,Wf,S)):FMath::Lerp(.0035,0.,FMath::SmoothStep(.9,1.15,S));};
 // the shape's slopes times Gain (the bowl and the rim read under a grazing lamp), the clods' as they are (crumbs, not boulders)
 TArray<double> H;H.SetNumUninitialized(N*N);
 TArray<double> Hc;Hc.SetNumUninitialized(N*N);
 TArray<double> Sv;Sv.SetNumUninitialized(N*N);
 // GROUND-FX3: pebbles shoved out onto the rim (in the map's world-square metres), their tops pale and their feet shadowed
 struct FPebble{double X,Y,R;};
 TArray<FPebble> Pebs;TArray<float> PebTop,PebFoot;
 if(F.bFx3&&F.Pebbles>0&&F.PebbleRM>0.)
 {
  FRandomStream Rs(int32(Seed^0x50ebb1e5u));
  for(int32 P=0;P<F.Pebbles;++P)
  {
   const double Ang=Rs.FRandRange(0.f,2.f*PI),Sp=FMath::Lerp(Wf+.4*(1.-Wf),.96,FMath::Pow(double(Rs.FRand()),1.5)); // (most just past the lip, on the outer slope)
   const double Lx=FMath::Cos(Ang)*Sp*F.PrintRX,Ly=FMath::Sin(Ang)*Sp*F.PrintRY;
   Pebs.Add({Lx*Ct-Ly*St,Lx*St+Ly*Ct,F.PebbleRM*double(Rs.FRandRange(.45f,1.f))});
  }
  PebTop.Init(0.f,N*N);PebFoot.Init(0.f,N*N);
 }
 for(int32 J=0;J<N;++J)for(int32 I=0;I<N;++I)
 {
  const double Wx=((I+.5)/N-.5)*Span,Wy=((J+.5)/N-.5)*Span;
  const double Lx=Wx*Ct+Wy*St,Ly=-Wx*St+Wy*Ct;
  const double S=F.PrintRX>0.&&F.PrintRY>0.?FMath::Sqrt(FMath::Square(Lx/F.PrintRX)+FMath::Square(Ly/F.PrintRY)):9.;
  H[J*N+I]=GroundFxHeight(F,Lx,Ly);Hc[J*N+I]=ClodM(S)*2.*Clod(Wx,Wy);Sv[J*N+I]=S;
  if(F.bFx3)
  {
   if(S<Wf)Hc[J*N+I]*=.5; // (the floor pressed smooth)
   double PbH=0.;float Top=0.f,Foot=0.f;
   for(const FPebble& Pb:Pebs)
   {
    const double D=FMath::Sqrt(FMath::Square(Wx-Pb.X)+FMath::Square(Wy-Pb.Y));
    if(D>=1.5*Pb.R)continue;
    if(D<Pb.R){const double U=D/Pb.R;PbH=FMath::Max(PbH,.6*Pb.R*FMath::Sqrt(1.-U*U));Top=FMath::Max(Top,float(FMath::Min(1.,3.*(1.-U*U*U))));}
    else Foot=FMath::Max(Foot,float(1.-(D-Pb.R)/(.5*Pb.R)));
   }
   if(Pebs.Num()){Hc[J*N+I]+=PbH;PebTop[J*N+I]=Top;PebFoot[J*N+I]=Foot;}
  }
 }
 for(int32 J=0;J<N;++J)for(int32 I=0;I<N;++I)
 {
  const int32 I0=FMath::Max(I-1,0),I1=FMath::Min(I+1,N-1),J0=FMath::Max(J-1,0),J1=FMath::Min(J+1,N-1);
  const double Hx=(Gain*(H[J*N+I1]-H[J*N+I0])+Hc[J*N+I1]-Hc[J*N+I0])/(Dx*(I1-I0)),Hy=(Gain*(H[J1*N+I]-H[J0*N+I])+Hc[J1*N+I]-Hc[J0*N+I])/(Dx*(J1-J0));
  const FVector Nn=FVector(-Hx,-Hy,1.).GetSafeNormal();
  OutNormal[J*N+I]=FColor(uint8(FMath::Clamp(FMath::RoundToInt((Nn.X*.5+.5)*255.),0,255)),uint8(FMath::Clamp(FMath::RoundToInt((Nn.Y*.5+.5)*255.),0,255)),uint8(FMath::Clamp(FMath::RoundToInt(Nn.Z*255.),0,255)),255);
  // the colour: the rim's (AO 1), the inner wall darkest, the floor between; a speckle of the clods in it (crumbs and their gaps)
  const double S=Sv[J*N+I],Q=S/Wf;
  const double Wx=((I+.5)/N-.5)*Span,Wy=((J+.5)/N-.5)*Span;
  double Ao,Ro;
  if(F.bFx3)
  {
   // GROUND-FX3: the floor near the ground (two faint rings darker), a narrow dark line down the wall, the pale lip, the rim's slope
   const double Wb=FMath::Clamp(F.WallBand,.01,.5*Wf),Lp=FMath::Max(F.LipFrac,.01);
   if(S<Wf)
   {
    const double Line=FMath::SmoothStep(Wf-1.2*Wb,Wf-.15*Wb,S);
    double Gr=0.;for(const double Rk:{.36,.68})Gr=FMath::Max(Gr,FMath::Exp(-FMath::Square((S-Rk*(Wf-Wb))/FMath::Max(F.GrooveW,1e-3))));
    Ao=FMath::Lerp(double(F.CoreAO),double(F.WallAO),Line)*(1.-.22*Gr*(1.-Line));
    Ro=FMath::Lerp(double(F.RoughPit),1.,Line);
   }
   else
   {
    const double Up=FMath::SmoothStep(Wf,Wf+.2*Lp,S),Dn=FMath::SmoothStep(Wf+.7*Lp,Wf+1.5*Lp,S);
    Ao=FMath::Lerp(double(F.WallAO),FMath::Lerp(1.,double(F.RimAO),Dn),Up);
    Ro=FMath::Lerp(1.,FMath::Lerp(.93,double(F.RoughRim),Dn),Up);
   }
   Ao=FMath::Clamp(Ao*(1.+.14*Clod(Wx*1.7+3.1,Wy*1.7-1.3)),0.,1.);
   if(PebTop.Num())
   {
    Ao*=1.-.45*PebFoot[J*N+I];
    Ao=FMath::Lerp(Ao,.95,double(PebTop[J*N+I]));Ro=FMath::Lerp(Ro,.78,double(PebTop[J*N+I]));
   }
  }
  else
  {
   const double WallW=FMath::SmoothStep(.62,.88,Q),RimW=FMath::SmoothStep(Wf*.97,Wf*1.06,S);
   const double Pit=FMath::Lerp(double(F.CoreAO),double(F.WallAO),WallW);
   Ao=FMath::Clamp(FMath::Lerp(Pit,1.,RimW)*(1.+.18*Clod(Wx*1.7+3.1,Wy*1.7-1.3)),0.,1.);
   Ro=FMath::Lerp(double(F.RoughPit),double(F.RoughRim),RimW);
  }
  OutOrh[J*N+I]=FColor(uint8(FMath::Clamp(FMath::RoundToInt(Ao*255.),0,255)),uint8(FMath::Clamp(FMath::RoundToInt(Ro*255.),0,255)),0,255);
 }
}
double S47HiveMark::GroundFxScreen(const FGroundFx& F,double DistM,double FovDeg)
{
 const double R=FMath::Sqrt(2.*FMath::Square(F.PrintHalfM)+FMath::Square(F.DepthCm*.01));
 const double Half=FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(FovDeg,10.,170.))*.5);
 return DistM>0.?R/(DistM*Half):1e9;
}
bool S47HiveMark::GroundFxLit(bool bLamp,bool bOnFoot,double DistM,double CosToMark){return GroundSeen(DistM,bLamp,bOnFoot)&&CosToMark>=.9;}

// ---------------------------------------------------------------- self test (pure)
bool S47HiveMark::SelfTest(TArray<FString>& Lines)
{
 using namespace S47HiveMarkLocal;
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s hive mark: %s"),b?TEXT("ok"):TEXT("FAIL"),*What));bOk&=b;};
 // 1. the stages by night
 Check(StageFor(1)==EStage::Three&&StageFor(7)==EStage::Three&&StageFor(8)==EStage::Fourth&&StageFor(14)==EStage::Fourth&&StageFor(15)==EStage::FourthFirst&&StageFor(21)==EStage::FourthFirst
  &&StageFor(22)==EStage::FourthIsYou&&StageFor(27)==EStage::FourthIsYou&&StageFor(28)==EStage::Missing&&StageFor(29)==EStage::Missing&&StageFor(30)==EStage::Complete,
  TEXT("three (1-7), the fourth (8-14), the fourth first (15-21), the fourth is you (22-27), missing (28-29), complete (30)"));
 // 2. the shape in space and in time
 {
  FVector2D P[4];int32 N=0;bool bShape=true;
  Points(EStage::Fourth,P,N);bShape&=N==4&&P[0]==FVector2D(0,0)&&P[1]==FVector2D(1,0)&&P[2]==FVector2D(2,0)&&FMath::IsNearlyEqual(P[3].X,2.62)&&FMath::IsNearlyEqual(P[3].Y,-.5);
  Points(EStage::FourthFirst,P,N);bShape&=N==4&&P[0].X<0&&P[0].Y<0&&P[1].Y==0&&P[3].X==2;
  Points(EStage::Missing,P,N);bShape&=N==3&&P[3].Y<0;
  Points(EStage::Three,P,N);bShape&=N==3;
  double T[4];float Cents[4],Len[4];
  Beats(EStage::Fourth,1.,T,Cents,Len,N);
  bShape&=N==4&&T[1]-T[0]==1.&&T[2]-T[1]==1.&&FMath::IsNearlyEqual(T[3]-T[2],.62)&&Cents[3]==-50.f&&Len[3]==.6f&&Cents[0]==0.f&&FourthOf(EStage::Fourth)==3;
  Beats(EStage::FourthFirst,1.,T,Cents,Len,N);
  bShape&=N==4&&T[0]==0.&&Cents[0]==-50.f&&FMath::IsNearlyEqual(T[1],.62)&&FMath::IsNearlyEqual(T[2]-T[1],1.)&&FMath::IsNearlyEqual(T[3]-T[2],1.)&&FourthOf(EStage::FourthFirst)==0;
  Beats(EStage::Missing,1.,T,Cents,Len,N);bShape&=N==3&&FourthOf(EStage::Missing)<0;
  Check(bShape&&FourthKHz()<0.&&FalseDigit()==0x0f,TEXT("three equal points and a fourth .62 on and .5 below; in time three equal beats and a fourth .62 after, a quarter tone low and .6 long; mirrored in week 3; three and a gap at the end; the false digit a, b, c, d without g"));
 }
 // 3. whose: week 2 only the lures, week 3 never the lures, never what is not the Hive's, nothing with the switch off
 {
  bool bWhose=true;
  for(int32 Seed=1;Seed<=120;++Seed)for(int32 Night=1;Night<=30;++Night)for(int32 C=0;C<int32(EChannel::Count);++C)
  {
   const EChannel Ch=EChannel(C);
   bWhose&=!ForWith(false,-1,Ch,Night,Seed,true,true,0,0).bShow&&!ForWith(false,-1,Ch,Night,Seed,true,false,0,0).bShow;
   bWhose&=!ForWith(true,-1,Ch,Night,Seed,false,true,0,0).bShow&&!ForWith(true,-1,Ch,Night,Seed,false,false,0,0).bShow;
   if(StageFor(Night)==EStage::Fourth)bWhose&=!ForWith(true,-1,Ch,Night,Seed,true,false,0,0).bShow;
   if(StageFor(Night)==EStage::FourthFirst)bWhose&=!ForWith(true,-1,Ch,Night,Seed,true,true,0,0).bShow;
  }
  int32 Lured=0;for(int32 Seed=1;Seed<=60;++Seed)for(int32 Night=8;Night<=14;++Night)Lured+=ForWith(true,-1,EChannel::TuneZoom,Night,Seed,true,true,0,0).bShow?1:0;
  Check(bWhose&&Lured>200,FString::Printf(TEXT("only the Hive's: week 2 on its lures (%d of 420 lure nights), week 3 never on a lure, never on what is not the Hive's (crypt ids, the world, the cases); 0 on the switch: nothing anywhere"),Lured));
 }
 // 4. the budget: never over the cap, two quiet nights a week, the week-one fourth once, never both text channels before night 29
 {
  bool bCap=true,bQuiet=true,bOne=true,bText=true;
  for(int32 Seed=1;Seed<=150;++Seed)
  {
   int32 WeekOne=0,Bare[5]={};
   for(int32 Night=1;Night<=30;++Night)
   {
    uint32 Shown=0;
    // every channel asks in a seed's order, twice (lure and not)
    for(int32 K=0;K<2*int32(EChannel::Count);++K)
    {
     const int32 C=int32(MkMix(uint32(Seed*131+Night*7+K))%uint32(EChannel::Count));
     const FMark Mk=ForWith(true,-1,EChannel(C),Night,Seed,true,(K&1)!=0,Shown,0);
     if(Mk.bShow)Shown|=1u<<C;
    }
    uint32 Groups=0;for(int32 C=0;C<int32(EChannel::Count);++C)if(Shown&(1u<<C))Groups|=1u<<Group(EChannel(C));
    const EStage S=StageFor(Night);
    if(S==EStage::Three){Groups&=~(1u<<ReceiverGroup);WeekOne+=Groups?1:0;}
    bCap&=MkBits(Groups)<=Cap(S);
    if(Night<29)bText&=!((Shown&(1u<<int32(EChannel::OpsLine)))&&(Shown&(1u<<int32(EChannel::Printer))));
    if(Night>=8&&Night<=27&&Shown==0)++Bare[Night>=22?4:Night>=15?3:2];
   }
   bOne&=WeekOne<=1;
   for(int32 W=2;W<=4;++W)bQuiet&=Bare[W]>=2;
  }
  Check(bCap&&bQuiet&&bOne&&bText,TEXT("a night's channels never past the week's cap (1, 2, 3, 4); weeks 2-4 two nights with no mark at all; week 1 one fourth in the whole week; never the OPS line and the printer on one night before 29"));
  bool bOnce=true;for(int32 Seed=1;Seed<=100;++Seed){const int32 N=WeekOneNight(Seed);bOnce&=N==6||N==7;}
  int32 Leaned=0;for(int32 Seed=1;Seed<=300;++Seed)for(int32 Night=8;Night<=27;++Night)if(QuietNight(Seed,Night))Leaned+=ForWith(true,-1,EChannel::OpsLine,Night,Seed,true,Night>=22||Night<15,0,3).bShow?1:0;
  Check(bOnce&&Leaned>100&&Leaned<700,FString::Printf(TEXT("the week's one fourth on night 6 or 7; where the player looked the Hive leans on its quiet nights, rarely (%d of 1800)"),Leaned));
 }
 // 5. the words: never 47, the range creeping to -0
 {
  bool bWords=true;int32 Was=-99;
  for(int32 Night=1;Night<=30;++Night)
  {
   const int32 R=RangeLy(Night);bWords&=R<=0&&R>=-31&&R!=-47&&R>=Was;Was=R;
   bWords&=!RangeText(Night).Contains(TEXT("47"))&&!Text(StageFor(Night)).Contains(TEXT("47"));
  }
  bWords&=RangeLy(8)==-31&&RangeLy(30)==0&&RangeText(30)==TEXT("-0 LY")&&RangeText(8)==TEXT("-31 LY")&&Text(EStage::Fourth)==TEXT(".  .  . .")&&Text(EStage::FourthFirst)==TEXT(". .  .  .")&&Text(EStage::Missing)==TEXT(".  .  .")&&FilmFrame(12)==TEXT("12A");
  Check(bWords,TEXT("the text forms; the range from -31 LY on night 8 to -0 LY on night 30, never 47"));
 }
 // 6. the clock: the key and its onsets agree; nothing keyed in week 1 or when not shown; the lamps fall back
 {
  FMark Mk;Mk.Stage=EStage::Fourth;Mk.bShow=true;
  bool bClock=true;int32 Onsets=0,Fourths=0;
  BeatsIn(Mk,0.,CycleS*4.,[&](double At,float Cents,double Len,bool bFourth){++Onsets;Fourths+=bFourth?1:0;bClock&=BeatAt(Mk,At+Len*.5)>=0&&(bFourth==(Cents<0.f));});
  FMark Off=Mk;Off.bShow=false;FMark Three=Mk;Three.Stage=EStage::Three;
  bClock&=Onsets==16&&Fourths==4&&BeatAt(Off,.01)<0&&BeatAt(Three,.01)<0&&LampPulse(Off,1.,.5,.42)==.42&&LampPulse(Mk,0.,.5,.42)>.9;
  FMark Gap=Mk;Gap.Stage=EStage::Missing;int32 GapN=0;BeatsIn(Gap,0.,CycleS,[&GapN](double,float,double,bool){++GapN;});
  Check(bClock&&GapN==3,TEXT("on the monitor's clock: three beats and the fourth a cycle, the key and the onsets agree; the end has three and nothing where the fourth was; off or week 1 nothing; the lamps' pulse falls back"));
 }
 // 7. HIVE-MARK2-20261203: the channels out in the world, each by the week
 {
  // G. the ground: week 1 as before; week 2 three on the arc and the fourth .62 on and inside; week 3 the fourth first; the end a gap
  double St=0,Rk=0;bool bGap=false;bool bGround=!GroundSlot(EStage::Three,0,9,St,Rk,bGap)&&!GroundSlot(EStage::Fourth,4,9,St,Rk,bGap)&&!GroundSlot(EStage::Fourth,0,4,St,Rk,bGap);
  for(int32 I=0;I<3;++I){bGround&=GroundSlot(EStage::Fourth,I,9,St,Rk,bGap)&&St==double(I)&&Rk==1.&&!bGap;}
  bGround&=GroundSlot(EStage::Fourth,3,9,St,Rk,bGap)&&FMath::IsNearlyEqual(St,2.62)&&FMath::IsNearlyEqual(Rk,.7)&&!bGap;
  bGround&=GroundSlot(EStage::FourthFirst,0,9,St,Rk,bGap)&&St<0&&Rk<1.&&GroundSlot(EStage::FourthFirst,3,9,St,Rk,bGap)&&St==2.&&Rk==1.;
  bGround&=GroundSlot(EStage::Missing,3,9,St,Rk,bGap)&&bGap&&GroundSlot(EStage::Missing,2,9,St,Rk,bGap)&&!bGap;
  Check(bGround,TEXT("the ground: week 1 the marks as before; week 2 three on the arc and the fourth .62 of a step on and inside the ring; week 3 the fourth first; 28-29 three and the fourth's place empty"));
  // H. the lights: three in a line in week 1 (no fourth), the fourth forward and down in week 2, first (and leading) in week 3, a gap at the end
  FVector2D O;bool bLights=FormationSlot(EStage::Three,0,O,bGap)&&FormationSlot(EStage::Three,2,O,bGap)&&O.Y==0&&!FormationSlot(EStage::Three,3,O,bGap);
  bLights&=FormationSlot(EStage::Fourth,3,O,bGap)&&O.X>1.&&O.Y<0&&!bGap&&FormationLead(EStage::Fourth)==0.;
  bLights&=FormationSlot(EStage::FourthFirst,0,O,bGap)&&O.X<-1.&&O.Y<0&&FormationLead(EStage::FourthFirst)>0.;
  bLights&=FormationSlot(EStage::Missing,3,O,bGap)&&bGap&&FormationSlot(EStage::FourthIsYou,3,O,bGap)&&!bGap;
  Check(bLights,TEXT("the lights: three and three in week 1; week 2 the fourth drops forward and down; week 3 it comes first and the three join it; 28-29 a hole in the row"));
  // I. the dogs: three barks then still; the fourth too early and off the line; first in week 3; week 4 the fourth whimpers
  FBark Bk[4];int32 N=0;
  DogBarks(EStage::Three,1.,Bk,N);bool bDogs=N==3&&!Bk[0].bOff&&!Bk[2].bOff&&!Bk[2].bWhimper;
  DogBarks(EStage::Fourth,1.,Bk,N);bDogs&=N==4&&Bk[3].bOff&&!Bk[3].bWhimper&&FMath::IsNearlyEqual(Bk[3].T-Bk[2].T,.62)&&Bk[3].Cents<0;
  DogBarks(EStage::FourthFirst,1.,Bk,N);bDogs&=N==4&&Bk[0].bOff&&Bk[0].T==0.&&!Bk[1].bOff;
  DogBarks(EStage::FourthIsYou,1.,Bk,N);bDogs&=N==4&&Bk[3].bWhimper&&!Bk[0].bWhimper;
  DogBarks(EStage::Missing,1.,Bk,N);bDogs&=N==3;
  Check(bDogs,TEXT("the dogs: three yards and then nothing; week 2 a fourth too early from a yard off the line; week 3 the fourth first; week 4 the fourth, the nearest, whimpers and lies down; 28-29 three"));
  // K. the frame: nnA in weeks 3 and 4 only, burned at the print's foot
  TArray<FColor> Px;Px.Init(FColor(20,20,20,255),160*100);
  EdgeNumber(Px,160,100,FilmFrame(12));
  int32 Lit=0,Top=0;for(int32 I=0;I<Px.Num();++I)if(Px[I].R>120){++Lit;if(I/160<80)++Top;}
  Check(!FrameMarked(EStage::Three)&&!FrameMarked(EStage::Fourth)&&FrameMarked(EStage::FourthFirst)&&FrameMarked(EStage::FourthIsYou)&&!FrameMarked(EStage::Missing)&&Lit>20&&Top==0&&FilmFrame(47)!=TEXT("47A"),
   FString::Printf(TEXT("the extra frame: its edge number nnA in weeks 3 and 4, small at the foot of the print (%d pixels), never 47A"),Lit));
  // F. the notebook: nothing in week 1, an indent, the margin, the map, nothing at the end
  Check(NoteForm(EStage::Three)==ENote::None&&NoteForm(EStage::Fourth)==ENote::Indent&&NoteForm(EStage::FourthFirst)==ENote::Margin&&NoteForm(EStage::FourthIsYou)==ENote::Map&&NoteForm(EStage::Missing)==ENote::None,
   TEXT("the notebook: week 1 nothing, week 2 an indent, week 3 the margin of the player's own report, week 4 the map; 28-29 nothing"));
  // phone and dash: the ring's cadence and the pulse on the same motif (week 1 the three when asked for, the fourth short and low)
  FMark Ring;Ring.Stage=EStage::FourthFirst;Ring.bShow=true;int32 Rings=0,Shorts=0;bool bFirst=false;
  BeatsInP(Ring,RingP,RingCycle,-1e-3,RingCycle-1e-3,false,[&](double At,float Cents,double Len,bool bFourth){if(Rings++==0)bFirst=bFourth&&At==0.;Shorts+=(bFourth&&Cents<0.f&&Len<.5*RingP)?1:0;});
  FMark Ring1=Ring;Ring1.Stage=EStage::Three;int32 Ring1N=0,Ring0N=0;
  BeatsInP(Ring1,RingP,RingCycle,-1e-3,RingCycle-1e-3,true,[&Ring1N](double,float,double,bool){++Ring1N;});
  BeatsInP(Ring1,RingP,RingCycle,-1e-3,RingCycle-1e-3,false,[&Ring0N](double,float,double,bool){++Ring0N;});
  FMark Dash;Dash.Stage=EStage::Fourth;Dash.bShow=true;
  const bool bDash=LampPulse(Dash,0.,.5,.3)>.9&&LampPulse(Dash,1.2,.5,.3)<.5&&LampPulse(Dash,1.32,.5,.3)>.9;
  Check(Rings==4&&bFirst&&Shorts==1&&Ring1N==3&&Ring0N==0&&bDash&&FMath::IsNearlyEqual(RateOf(-50.f),.9715f,1e-3f),
   TEXT("the phone: week 3 a short low ring first and then three; week 1 only the three when the channel asks for it; the dash pulses on the same motif"));
  // M. the dishes: none before week 3; three at the window and no fourth; week 4 four, the fourth at the truck; three nights a game
  bool bAtTruck=false;
  bool bDish=DishCount(EStage::Three,0,false,bAtTruck)==0&&DishCount(EStage::Fourth,0,false,bAtTruck)==0&&DishCount(EStage::FourthFirst,0,false,bAtTruck)==3&&!bAtTruck;
  bDish&=DishCount(EStage::FourthIsYou,2,false,bAtTruck)==4&&bAtTruck&&DishCount(EStage::FourthIsYou,3,false,bAtTruck)==0&&DishCount(EStage::Missing,0,false,bAtTruck)==0;
  bDish&=DishCount(EStage::FourthFirst,0,true,bAtTruck)==2&&DishCount(EStage::FourthIsYou,0,true,bAtTruck)==2&&bAtTruck;
  Check(bDish,TEXT("the dishes: week 3 three at the window and no fourth; week 4 the fourth, by the truck, at the truck; quiet dread two at most; never past three nights a game; none at the end"));
  // W9. the voices: the greys' clicks the motif, the pale one's two of the three, the tall one's only the three
  double Vt[4];float Vc[4],Vl[4];int32 Vn=0;
  VoiceBeats(EStage::Fourth,EVoice::Clicks,1.,Vt,Vc,Vl,Vn);bool bVoice=Vn==4&&Vc[3]<0;
  VoiceBeats(EStage::FourthFirst,EVoice::Clicks,1.,Vt,Vc,Vl,Vn);bVoice&=Vn==4&&Vc[0]<0;
  for(const EStage Sg:{EStage::Fourth,EStage::FourthFirst,EStage::FourthIsYou})
  {
   VoiceBeats(Sg,EVoice::Double,1.,Vt,Vc,Vl,Vn);bVoice&=Vn==2&&Vc[0]==0.f&&Vc[1]==0.f&&FMath::IsNearlyEqual(Vt[1]-Vt[0],1.);
   VoiceBeats(Sg,EVoice::Inhale,1.,Vt,Vc,Vl,Vn);bVoice&=Vn==3&&Vc[2]==0.f;
  }
  Check(bVoice,TEXT("the voices: the greys' clicks are the mark; the pale one's double pulse two of the three; the tall one's inhale only the three, the fourth the silence after"));
  // the world switch: ForWith gives nothing with the mark off, so no world channel draws; night 30's line the only 47
  Check(HeldLine().Contains(TEXT("47"))&&HeldLine().EndsWith(TEXT(".  .  . ."))&&HeldLine().Contains(TEXT("-0 LY"))&&!HeldLine().Contains(TEXT("RX"))&&!ForWith(false,-1,EChannel::Ground,23,7,true,false,0,0).bShow,
   TEXT("night 30's line: HELD OVER ARRAY 47 SEC, no sender, -0 LY, all four; with the switch off no channel shows"));
 }
 // 8. HIVE-MARK3-20261203: the rest of section 8
 {
  // 1. the photographs: the fourth .62 of a spacing on and half a spacing low, weeks 1 and 2 only, never off the frame
  const double Asp=1.6;FVector2D Uv;
  const TArray<FVector2D> Row={FVector2D(.4,.4),FVector2D(.3,.4),FVector2D(.5,.4)};
  bool bPhoto=PhotoFourth(EStage::Fourth,Row,Asp,Uv)&&FMath::IsNearlyEqual(Uv.X,.5+.062,1e-6)&&FMath::IsNearlyEqual(Uv.Y,.4+.08,1e-6);
  FVector2D Uv1;bPhoto&=PhotoFourth(EStage::Three,Row,Asp,Uv1)&&Uv1.Equals(Uv,1e-9);
  bPhoto&=!PhotoFourth(EStage::FourthFirst,Row,Asp,Uv1)&&!PhotoFourth(EStage::FourthIsYou,Row,Asp,Uv1)&&!PhotoFourth(EStage::Missing,Row,Asp,Uv1)&&!PhotoFourth(EStage::Complete,Row,Asp,Uv1);
  bPhoto&=!PhotoFourth(EStage::Fourth,TArray<FVector2D>(),Asp,Uv1)&&!PhotoFourth(EStage::Fourth,{FVector2D(.9,.4),FVector2D(.96,.4)},Asp,Uv1);
  // one light alone: a short step on and low; a slanted row: still below its own line
  bPhoto&=PhotoFourth(EStage::Fourth,{FVector2D(.5,.5)},Asp,Uv1)&&Uv1.X>.5&&Uv1.Y>.5&&Uv1.X<.6;
  bPhoto&=PhotoFourth(EStage::Fourth,{FVector2D(.2,.6),FVector2D(.3,.5),FVector2D(.4,.4)},Asp,Uv1)&&Uv1.X>.4&&Uv1.Y>.4-.001;
  Check(bPhoto,TEXT("the photographs: of three lights in a row the fourth .62 of a spacing past the last and half a spacing below; week 1 and week 2 only; one light a short step; nothing off the frame or without lights"));
  // the point on film: small, soft, a little dimmer than the lights it takes its tint from, nothing far from it touched
  TArray<FColor> Px;Px.Init(FColor(12,12,14,255),160*100);
  Px[40*160+40]=FColor(250,200,180,255);
  FilmPoint(Px,160,100,FVector2D(.75,.5),{FVector2D(40./160.,40./100.)},.85f);
  const FColor Mid=Px[50*160+120];int32 Touched=0;
  for(int32 I=0;I<Px.Num();++I)if(Px[I]!=FColor(12,12,14,255)&&I!=40*160+40)++Touched;
  const bool bFar=Px[10*160+10]==FColor(12,12,14,255)&&Px[50*160+140]==FColor(12,12,14,255);
  Check(Mid.R>120&&Mid.R<250&&Mid.R>Mid.B&&Touched>4&&Touched<200&&bFar,FString::Printf(TEXT("the point on film: soft and small (%d pixels), tinted as the lights on it and a little dimmer (%d), nothing far off touched"),Touched,int32(Mid.R)));
  // 2. noticing
  bool bSeen=GroundSeen(5.,true,true)&&GroundSeen(GroundSeenM,true,true)&&!GroundSeen(6.5,true,true)&&!GroundSeen(3.,false,true)&&!GroundSeen(3.,true,false)&&!GroundSeen(-1.,true,true);
  FMark Shown;Shown.Stage=EStage::Fourth;Shown.bShow=true;FMark Hidden=Shown;Hidden.bShow=false;
  bSeen&=OpsCarries(S47HiveAuthor::OpsMarkLine(Shown,1420.37,true,212.,-31))&&!OpsCarries(S47HiveAuthor::OpsMarkLine(Hidden,1420.37,true,212.,-31))&&OpsCarries(Text(EStage::Three))&&OpsCarries(Text(EStage::FourthFirst))
   &&OpsCarries(HeldLine())&&!OpsCarries(TEXT("PRINTER  OUT 1 PAGE"))&&!OpsCarries(TEXT("TELEX RECEIVED  HONDO VALLEY"));
  bSeen&=Group(EChannel::Waterfall)==Group(EChannel::TuneZoom)&&Group(EChannel::Ground)!=Group(EChannel::Photo)&&Group(EChannel::OpsLine)!=Group(EChannel::Printer);
  Check(bSeen,TEXT("noticing: the ground's marks within 6 m with the lamp lit, on foot; an OPS line that ends in the dots (a hidden one does not); the waterfall is the TUNE zoom's own"));
  // 3. fresh marks before the act: week 3, a lure, a place on the land
  Check(FreshBefore(EStage::FourthFirst,true,true)&&!FreshBefore(EStage::FourthFirst,false,true)&&!FreshBefore(EStage::FourthFirst,true,false)&&!FreshBefore(EStage::Fourth,true,true)&&!FreshBefore(EStage::FourthIsYou,true,true),
   TEXT("fresh marks: only week 3's lures with a place on the land, at the catch"));
  // 3A/3B: laid only where nothing stands (armed, raked, a week case's or a landing's are all armed; a field visit; a visit under way);
  // the landing that comes after keeps their layout only at the same place while they stand; the arrival reads them as its marks
  bool bFreshArm=FreshMayArm(false,false,false)&&!FreshMayArm(true,false,false)&&!FreshMayArm(false,true,false)&&!FreshMayArm(false,false,true);
  bFreshArm&=FreshKept(true,true,false,true)&&!FreshKept(false,true,false,true)&&!FreshKept(true,false,false,true)&&!FreshKept(true,true,true,true)&&!FreshKept(true,true,false,false);
  Check(bFreshArm,TEXT("fresh marks: never over a site that stands (armed, raked, a week case's or a landing's, a field visit); nothing comes to them; the landing on them keeps their layout at the same place, not raked"));
  // HIVE-NEXT-20261203: the landing on the fresh marks (not F10's, not the spine's, only in their area); the ear tag in week 2, once a game
  bool bLandEar=LandsOnFresh(true,true,true,false,false)&&!LandsOnFresh(false,true,true,false,false)&&!LandsOnFresh(true,false,true,false,false)
   &&!LandsOnFresh(true,true,false,false,false)&&!LandsOnFresh(true,true,true,true,false)&&!LandsOnFresh(true,true,true,false,true);
  bLandEar&=EarTagFits(true,EStage::Fourth,true,0,9)&&EarTagFits(true,EStage::Fourth,true,9,9)&&!EarTagFits(true,EStage::Fourth,true,9,11)&&!EarTagFits(false,EStage::Fourth,true,0,9)
   &&!EarTagFits(true,EStage::Fourth,false,0,9)&&!EarTagFits(true,EStage::FourthFirst,true,0,16)&&!EarTagFits(true,EStage::Three,true,0,5)&&!EarTagFits(true,EStage::Fourth,true,0,15);
  Check(bLandEar,TEXT("the landing sets down on the fresh marks where they stand in its area (never F10's or night 6's); the ear tag lies once a game, week 2 only, on a site laid as the mark"));
  // 4. the craft's fourth lamp: none in week 1 or 28-29; on past the third and inside in week 2; before the first in week 3; under the middle in week 4
  double St=0,Rk=0;
  bool bLamp=!LampSlot(EStage::Three,St,Rk)&&!LampSlot(EStage::Missing,St,Rk);
  bLamp&=LampSlot(EStage::Fourth,St,Rk)&&FMath::IsNearlyEqual(St,2.62)&&FMath::IsNearlyEqual(Rk,.7);
  bLamp&=LampSlot(EStage::FourthFirst,St,Rk)&&FMath::IsNearlyEqual(St,-.62)&&FMath::IsNearlyEqual(Rk,.7);
  bLamp&=LampSlot(EStage::FourthIsYou,St,Rk)&&St==0.&&Rk==0.;
  FMark Lamp;Lamp.Stage=EStage::Fourth;Lamp.bShow=true;FMark First=Lamp;First.Stage=EStage::FourthFirst;
  bLamp&=FourthLampPulse(Lamp,2.62*.5,.5)>.95&&FourthLampPulse(Lamp,0.,.5)<.15&&FourthLampPulse(Lamp,.5,.5)<.15&&FourthLampPulse(First,0.,.5)>.95&&FourthLampPulse(Hidden,2.62*.5,.5)==0.
   &&FourthLampPulse(Lamp,std::numeric_limits<double>::quiet_NaN(),.5)==0.;
  Check(bLamp,TEXT("the craft's lamps: three and no fourth in week 1 and 28-29; the fourth on past the third and inside the ring in week 2, before the first in week 3, under the middle in week 4; lit only on the fourth beat, early"));
 }
 // 9. HORROR-CRIT3-20261203 (horror-critique3.md 2, 4, 5, 8)
 {
  const auto CvIs1=[](const TCHAR* Name){const IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(Name);return V&&V->GetInt()==1;};
  Check(CvIs1(TEXT("s47.hive.MarkBigOnce"))&&CvIs1(TEXT("s47.hive.HonestNotice"))&&CvIs1(TEXT("s47.hive.RangeWander"))&&CvIs1(TEXT("s47.hive.FirstFourth")),
   TEXT("s47.hive.MarkBigOnce, HonestNotice, RangeWander and FirstFourth exist, default 1"));
  // 2. the plain one: the first week-2 night the zoom draws it, never again, never week 1 or 3, never with the switch off
  FMark Lure;Lure.Stage=EStage::Fourth;Lure.bShow=true;FMark Unshown=Lure;Unshown.bShow=false;FMark Wk3=Lure;Wk3.Stage=EStage::FourthFirst;
  Check(BigNight(true,Lure,9,0)&&BigNight(true,Lure,9,9)&&!BigNight(true,Lure,11,9)&&!BigNight(false,Lure,9,0)&&!BigNight(true,Unshown,9,0)&&!BigNight(true,Wk3,16,0)
   &&BigSpurPx>=2.*SpurPx&&BigSpurH>SpurH*1.5&&BigSpurH<.8,
   TEXT("the mark big once: the first week-2 night it shows on TUNE (wider, taller), never a later night, never another week, never off"));
  // the plain sizes: a spur 35-50 % of the carrier on its beat and well down between, the fourth lower, the plain once about twice
  const double SpOn=SpurHeight(true,false,false,true),SpOff=SpurHeight(true,false,false,false),SpFourth=SpurHeight(true,false,true,true),SpBig=SpurHeight(true,true,false,true);
  Check(SpOn>=.35&&SpOn<=.5&&SpOff<SpOn*.5&&SpFourth<SpOn&&SpFourth>.25&&FMath::IsNearlyEqual(SpBig,2.*SpOn)&&SpBig<1.&&FMath::IsNearlyEqual(SpurHeight(false,false,false,true),SpurH)
   &&CarrierRest>.3&&CarrierRest<1.&&FallFourth>2.f*FallHalf&&CvIs1(TEXT("s47.hive.MarkPlain")),
   TEXT("the plain mark: the spurs .42 of the carrier on their beat, down between, the fourth lower, twice the first lure night; the waterfall's fourth stands clear of the three; s47.hive.MarkPlain default 1 (0 the old sizes)"));
  // the switch 0 (or a stage not plain): the old expressions exactly
  {
   bool bOld=true;
   for(const double Lv:{0.,.25,.7,1.})for(const bool bKey:{false,true})for(const bool bLive:{false,true})
   {
    const FCarrierLook Was=CarrierLook(false,Lv,150.,bLive,bKey,28.);
    bOld&=Was.Full==(25.+75.*Lv)*150./200.&&Was.Amp==(bKey?(25.+75.*Lv)*150./200.:0.)&&Was.Sigma==28.&&Was.bDraw==bKey;
   }
   for(const bool bBig:{false,true})for(const bool bF:{false,true})for(const bool bOn:{false,true})
    bOld&=SpurHeight(false,bBig,bF,bOn)==(bBig?.55:.32)*(bF?.6:1.)*(bOn?1.:bBig?.6:.35);
   const FCarrierLook Plain=CarrierLook(true,.25,150.,true,false,28.),PlainKey=CarrierLook(true,.25,150.,true,true,28.);
   Check(bOld&&Plain.bDraw&&Plain.Amp>0.&&Plain.Amp<PlainKey.Amp&&Plain.Sigma==CarrierPx&&PlainKey.Full>Was0Full(.25,150.),
    TEXT("MarkPlain 0 (or not a plain stage): the carrier and the spurs are the old expressions exactly; plain: a narrow carrier that rests at half height between keys"));
  }
  // the stages: plain only weeks 2 and 4 with the mark shown; week 1, week 3 (too clean), 28-30 and the mark off as before
  {
   FMark Sm;Sm.bShow=true;bool bStages=true;
   for(int32 Nt=1;Nt<=30;++Nt){Sm.Stage=StageFor(Nt);const bool bWant=(Nt>=8&&Nt<=14)||(Nt>=22&&Nt<=27);bStages&=PlainStage(true,Sm)==bWant&&!PlainStage(false,Sm);}
   FMark Off=Sm;Off.Stage=EStage::Fourth;Off.bShow=false;
   bStages&=!PlainStage(true,Off)&&!PlainStage(true,FMark());
   Check(bStages,TEXT("the plain sizes only on weeks 2 and 4 with the mark shown (week 4 as strong as week 2); week 1, week 3's too-clean stage, nights 28-30 and the mark off keep the old sizes"));
  }
  // the mark rises (s47.hive.MarkRising): week 4's spurs at least week 2's for the same carrier (its plain-once night included), every
  // beat and the fourth; the fourth taller than the three on its beat; only week 4 with the plain sizes; 0: SpurHeight exactly
  {
   bool bUp=true,bSame=true;
   for(const bool bF:{false,true})for(const bool bOn:{false,true})
   {
    const double W4=SpurHeightRising(true,true,false,bF,bOn);
    bUp&=W4>=SpurHeight(true,true,bF,bOn)-1e-9&&W4>=SpurHeight(true,false,bF,bOn)-1e-9&&W4<1.;
    for(const bool bP:{false,true})for(const bool bB:{false,true})bSame&=SpurHeightRising(false,bP,bB,bF,bOn)==SpurHeight(bP,bB,bF,bOn);
   }
   // the same inputs on the glass: one carrier level and plot, week 2 (plain once and later lure nights) against week 4, keyed full
   for(const double Lv:{.25,.5,.9})
   {
    const double Full=CarrierLook(true,Lv,150.,true,true,28.).Full;
    for(const bool bF:{false,true})for(const bool bOn:{false,true})
     bUp&=Full*SpurHeightRising(true,true,false,bF,bOn)>=Full*SpurHeight(true,true,bF,bOn)-1e-9;
   }
   bUp&=SpurHeightRising(true,true,false,true,true)>SpurHeightRising(true,true,false,false,false)*1.5&&RisingFourthPx>=PlainSpurPx&&RisingSpurPx>=PlainSpurPx;
   FMark W4;W4.bShow=true;W4.Stage=StageFor(24);FMark W2=W4;W2.Stage=StageFor(10);FMark Hid=W4;Hid.bShow=false;
   const bool bWho=RisingStage(true,true,W4)&&!RisingStage(true,true,W2)&&!RisingStage(false,true,W4)&&!RisingStage(true,false,W4)&&!RisingStage(true,true,Hid);
   Check(bUp&&bSame&&bWho&&CvIs1(TEXT("s47.hive.MarkRising")),TEXT("the mark rises: week 4's spurs never under week 2's (its plain-once night too) for the same carrier, the fourth on the dial taller than the three; only week 4 with the plain sizes; s47.hive.MarkRising default 1 (0 SpurHeight exactly)"));
  }
  // 4. seen for: grows while seen, back to 0 when not, true once at the threshold
  double Acc=0;bool bFire=false;int32 Fires=0;
  for(int32 I=0;I<40;++I){bFire=SeenFor(Acc,true,.1,OpsSeenS);Fires+=bFire?1:0;}
  const bool bAfter=Acc>=OpsSeenS;
  double Acc2=0;for(int32 I=0;I<25;++I)SeenFor(Acc2,true,.1,OpsSeenS);SeenFor(Acc2,false,.1,OpsSeenS);bool bBroke=Acc2==0.;
  for(int32 I=0;I<25;++I)bBroke&=!SeenFor(Acc2,true,.1,OpsSeenS);
  Check(Fires==1&&bAfter&&bBroke&&TuneSeenS<OpsSeenS,TEXT("noticing is real: seen without a break for 3 s (OPS) or 2 s (TUNE) counts once; looking away starts it again"));
  // 5. the range: no countdown
  bool bRange=true;int32 Rises=0,Falls=0,Seeds=0;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   int32 Prev=0;bool bUp=false,bDown=false;double W23=0,W4=0;
   for(int32 Night=8;Night<=30;++Night)
   {
    const int32 R=RangeLyFor(Seed,Night);
    bRange&=R<=0&&R>=-31&&R!=-47&&(Night==30)==(R==0);
    if(Night>8&&Night<=21){bUp|=R>Prev;bDown|=R<Prev;}
    if(Night<=21)W23+=R;else if(Night<=29)W4+=R;
    Prev=R;
   }
   Rises+=bUp?1:0;Falls+=bDown?1:0;Seeds+=(W4/8.)>(W23/14.)?1:0;
   bRange&=RangeLyFor(Seed,12)==RangeLyFor(Seed,12);
  }
  bool bSeedsDiffer=false;for(int32 Night=8;Night<=21;++Night)bSeedsDiffer|=RangeLyFor(3,Night)!=RangeLyFor(4,Night);
  Check(bRange&&Rises==200&&Falls==200&&Seeds==200&&bSeedsDiffer,TEXT("the range wanders: nearer and farther again in weeks 2-3 in every game, nearest on average in week 4, -0 only on night 30, never 47, the game's own"));
  // 8. the first fourth: night 6 or 7, once in the week; a sky frame is one aimed up; its point off the middle and near it
  bool bFirst=FirstFourthShows(true,6,0)&&FirstFourthShows(true,7,0)&&!FirstFourthShows(true,7,1)&&!FirstFourthShows(true,5,0)&&!FirstFourthShows(true,8,0)&&!FirstFourthShows(false,6,0);
  bFirst&=SkyFrame(FVector(0,.3,-1))&&!SkyFrame(FVector(0,0,-1))&&!SkyFrame(FVector(0,-.4,-1))&&!SkyFrame(FVector::ZeroVector);
  for(int32 Shot=0;Shot<40;++Shot)
  {
   const FVector Fw=FVector(.2,.35,-1).GetSafeNormal(),D=SkyPointDir(Fw,11,Shot);
   const double Deg=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Fw,D),-1.,1.)));
   bFirst&=Deg>=4.&&Deg<=11.&&D.IsNormalized();
  }
  Check(bFirst,TEXT("the first fourth: any sky print on night 6 or 7, once in the week; a sky frame is aimed up; the unseen point a few degrees off the middle"));
 }
 // 10. HORROR-CRIT4-20261203 (horror-critique4.md, changes 1 and 3)
 {
  const auto CvIs1=[](const TCHAR* Name){const IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(Name);return V&&V->GetInt()==1;};
  FMark W1;W1.bShow=true;W1.Stage=StageFor(3);FMark W2=W1;W2.Stage=StageFor(10);FMark W3=W1;W3.Stage=StageFor(17);FMark W4=W1;W4.Stage=StageFor(24);
  FMark N28=W1;N28.Stage=StageFor(28);FMark N29=W1;N29.Stage=StageFor(29);FMark Hid3=W3;Hid3.bShow=false;FMark Hid28=N28;Hid28.bShow=false;
  // 1. the clean zone: week 3 wide, flat and hard-edged; week 4 and the switch off the old soft zone exactly; no zone where not ahead
  {
   const double Delta=20.,PlotW=1030.;
   bool bClean=true;
   const FCleanZone Z3=CleanZone(true,W3,true,Delta,PlotW),Z4=CleanZone(true,W4,true,Delta,PlotW),Off3=CleanZone(false,W3,true,Delta,PlotW),Hid=CleanZone(true,Hid3,true,Delta,PlotW);
   bClean&=Z3.Half>=CleanOldDelta*Delta*2.&&Z3.Half<=CleanWideMaxW*PlotW+1e-9&&Z3.Ramp==0.&&Z3.bDeadBetween;
   bClean&=CleanAt(Z3,0.)==1.&&CleanAt(Z3,Z3.Half)==1.&&CleanAt(Z3,Z3.Half+.01)==0.; // (a hard edge: flat to the last pixel, noise right after)
   for(const FCleanZone& Old:{Z4,Off3,Hid})
   {
    bClean&=Old.Half==2.5*Delta&&Old.Ramp==.5*Delta&&!Old.bDeadBetween;
    for(const double D:{0.,30.,50.,55.,60.,80.})bClean&=CleanAt(Old,D)==FMath::Clamp(1.-(D-2.5*Delta)/(.5*Delta),0.,1.);
   }
   bClean&=CleanAt(CleanZone(true,W2,false,Delta,PlotW),0.)==0.&&CleanAt(CleanZone(true,W1,false,Delta,PlotW),0.)==0.;
   bClean&=CleanZone(true,W3,true,Delta,100.).Half==2.5*Delta; // (a narrow plot never makes it narrower than before)
   Check(bClean&&CvIs1(TEXT("s47.hive.CleanReads")),TEXT("CleanReads: week 3's clean zone at least twice as wide, ruler-flat with a hard edge; week 4, the mark hidden and the switch 0 the old soft zone exactly; weeks 1-2 none; s47.hive.CleanReads default 1"));
  }
  // 1. the gap: only 28-29 shown with the switch; exactly one beat spacing wide at the fourth's place
  {
   bool bGap=MissingPlain(true,N28)&&MissingPlain(true,N29)&&!MissingPlain(false,N28)&&!MissingPlain(true,Hid28)&&!MissingPlain(true,W1)&&!MissingPlain(true,W2)&&!MissingPlain(true,W3)&&!MissingPlain(true,W4);
   int32 Inside=0;for(int32 X=0;X<=400;++X)Inside+=InGap(double(X),200.,40.)?1:0;
   bGap&=Inside==41&&InGap(180.,200.,40.)&&InGap(220.,200.,40.)&&!InGap(221.,200.,40.)&&!InGap(200.,-1e9,40.)&&!InGap(200.,-std::numeric_limits<double>::infinity(),40.)&&!InGap(200.,200.,0.)&&GapDipK>0.&&GapDipK<.1;
   Check(bGap,TEXT("CleanReads: nights 28-29 plain with the gap one beat spacing wide where the fourth stood; never another week, the mark hidden or the switch 0"));
  }
  // 3. the waterfall rises: week 4's trace at least 1.5 x week 2's area; weeks 1 and 3 and the switch 0 as before
  {
   const auto Same=[](const FFallSize& A,const FFallSize& B){return A.Half==B.Half&&A.Rows==B.Rows&&A.Fourth==B.Fourth&&A.BurnHalf==B.BurnHalf&&A.BurnRows==B.BurnRows&&A.BurnS==B.BurnS;};
   const FFallSize Was;
   const FFallSize F1=FallSize(true,PlainStage(true,W1),W1.Stage),F2=FallSize(true,PlainStage(true,W2),W2.Stage),F3=FallSize(true,PlainStage(true,W3),W3.Stage),F4=FallSize(true,PlainStage(true,W4),W4.Stage);
   const FFallSize Off4=FallSize(false,true,EStage::FourthIsYou),Off2=FallSize(false,true,EStage::Fourth);
   bool bFall=FallArea(F4)>=1.5f*FallArea(F2)&&F4.Half>F2.Half&&F4.Rows>F2.Rows&&F4.Fourth>=2.f*F4.Half&&F4.BurnS>Was.BurnS&&F4.BurnHalf>Was.BurnHalf;
   bFall&=Same(F1,Was)&&Same(F3,Was)&&Same(FallSize(true,false,EStage::FourthIsYou),Was);
   bFall&=F2.Half==FallHalf&&F2.Rows==FallRowsTall&&F2.Fourth==FallFourth&&Same(F2,Off2)&&Same(Off4,Off2)&&Was.Half==.009f&&Was.Rows==1&&Was.Fourth==.03f&&Was.BurnS==90.;
   Check(bFall&&CvIs1(TEXT("s47.hive.FallRising")),FString::Printf(TEXT("FallRising: week 4's waterfall trace %.3f against week 2's %.3f (at least 1.5x), wider and longer, the burn longer; weeks 1 and 3 and the switch 0 as before; s47.hive.FallRising default 1"),FallArea(F4),FallArea(F2)));
  }
 }
 // 11. MARK-FEWER-20261203: the real For / ForAct with the switch held at 1 and at 0 (an empty book, the mark on, no MarkOnly, no mask)
 {
  const IConsoleVariable* FewerCv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.hive.MarkFewer"));
  // the cut list itself: the notebook, the dogs, the dash and the phone every night; the printer before 29 only; nothing else; nothing at 0
  bool bRule=CutWith(true,EChannel::Printer,28)&&!CutWith(true,EChannel::Printer,29)&&!CutWith(true,EChannel::Printer,30);
  int32 CutN=0;
  for(int32 C=0;C<int32(EChannel::Count);++C)
  {
   const EChannel Ch=EChannel(C);
   const bool bListed=Ch==EChannel::Notebook||Ch==EChannel::Dogs||Ch==EChannel::Dash||Ch==EChannel::Phone||Ch==EChannel::Printer;
   for(int32 Night=1;Night<=30;++Night)bRule&=!CutWith(false,Ch,Night)&&(Night<=28?CutWith(true,Ch,Night)==bListed:CutWith(true,Ch,Night)==(bListed&&Ch!=EChannel::Printer));
   CutN+=CutWith(true,Ch,1)?1:0;
  }
  bRule&=CutN==5;
  // the real For: each channel, every night, both kinds of ask; at 0 exactly as before (ForWith with the same empty book), at 1 the cut
  // ones never and the kept ones as before
  bool bAtZero=true,bAtOne=true;int32 WasShows=0;
  for(const int32 Fewer:{0,1})
  {
   const FTestHold Hold(Fewer);
   for(int32 Seed=1;Seed<=60;++Seed)for(int32 Night=1;Night<=30;++Night)for(int32 C=0;C<int32(EChannel::Count);++C)for(const bool bLure:{false,true})
   {
    const EChannel Ch=EChannel(C);
    const FMark Was=ForWith(true,-1,Ch,Night,Seed,true,bLure,0u,0);
    const FMark Got=For(Ch,Night,Seed,true,bLure);
    const FMark Act=ForAct(Ch,Night,Seed,true);
    const FMark WasAct=ForWith(true,-1,Ch,Night,Seed,true,StageFor(Night)==EStage::Fourth,0u,0);
    if(Fewer==0){bAtZero&=Got.bShow==Was.bShow&&Got.Stage==Was.Stage&&Act.bShow==WasAct.bShow;if(CutWith(true,Ch,Night))WasShows+=Was.bShow?1:0;}
    else if(CutWith(true,Ch,Night))bAtOne&=!Got.bShow&&!Act.bShow&&Got.Stage==Was.Stage&&Refused(Ch,Night);
    else bAtOne&=Got.bShow==Was.bShow&&Got.Stage==Was.Stage&&Act.bShow==WasAct.bShow&&!Refused(Ch,Night);
   }
  }
  // an explicit ask still shows a cut channel: MarkOnly (the dogs) and the picture mask (the notebook), past the cut
  bool bAsk=true;
  {const FTestHold Hold(1,1,int32(EChannel::Dogs));bAsk&=Asked(EChannel::Dogs)&&!Refused(EChannel::Dogs,10)&&For(EChannel::Dogs,10,3,true,true).bShow&&!For(EChannel::Phone,10,3,true,true).bShow;}
  {const FTestHold Hold(1,1,-1,1u<<uint32(EChannel::Notebook));bAsk&=Asked(EChannel::Notebook)&&For(EChannel::Notebook,17,3,true,false).bShow&&!For(EChannel::Dash,17,3,true,false).bShow;}
  Check(bRule&&bAtZero&&bAtOne&&WasShows>0&&bAsk&&FewerCv&&FewerCv->GetInt()==1&&FewerOn()==(FewerCv->GetInt()!=0),
   FString::Printf(TEXT("MarkFewer: the real For at 1 never shows the notebook, the dogs, the dash, the phone, or the printer before 29 (allowed 29-30); at 0 exactly as before (%d cut-channel shows); the kept channels unchanged; MarkOnly and the picture mask still show a cut channel; s47.hive.MarkFewer default 1"),WasShows));
 }
 // 10. GROUND-SEEN-20261203 (s47.hive.GroundReads): the ground's marks read from 5 m under the lamp
 {
  const IConsoleVariable* GrCv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.hive.GroundReads"));
  // the old disc's constants, as FS47FarmSite::Build and Layout wrote them before (Size(1.5*K,.02,.8*K), Color .035/.028/.02, Roughness .95)
  const auto IsOldDisc=[](const FGroundLook& A){return !A.bReads&&A.W==1.5&&A.D==.8&&A.Wall==FLinearColor(.035f,.028f,.02f)&&A.WallRough==.95f&&A.CoreK==0.&&A.RimK==0.&&A.HaloK==0.&&A.HaloOpacity==0.f&&!A.bScorch&&A.StepM==0.;};
  const FLinearColor OldWall(.035f,.028f,.02f);
  const FGroundLook G2=GroundLook(true,EStage::Fourth),G3=GroundLook(true,EStage::FourthFirst),G4=GroundLook(true,EStage::FourthIsYou);
  // the switch 0 (and week 1's three): the old disc exactly
  bool bOld=true;
  for(const EStage GsSt:{EStage::Three,EStage::Fourth,EStage::FourthFirst,EStage::FourthIsYou,EStage::Missing,EStage::Complete})bOld&=IsOldDisc(GroundLook(false,GsSt));
  bOld&=IsOldDisc(GroundLook(true,EStage::Three));
  Check(bOld,TEXT("GroundReads 0 (and week 1's three): the old disc exactly (1.5 x .8 m, .035/.028/.02, roughness .95, no rim, core or dust, round the ring)"));
  // readable: about a metre, a dark matte wall, a darker core, a rim lighter than the wall, dust or scorch round it
  bool bRead=true;
  for(const FGroundLook& G:{G2,G3,G4})
   bRead&=G.bReads&&G.W>=.8&&G.W<=1.2&&G.D>=.8&&G.D<=1.2&&GroundLum(G.Core)<GroundLum(G.Wall)&&GroundLum(G.Wall)<GroundLum(OldWall)&&GroundLum(G.Rim)>8.f*GroundLum(G.Wall)
    &&G.RimK>1.&&G.HaloK>G.RimK&&G.CoreK>0.&&G.CoreK<1.&&G.HaloOpacity>0.f&&G.WallRough==1.f&&G.StepM==GroundStepM;
  Check(bRead,FString::Printf(TEXT("GroundReads: each mark a pressed imprint %.2f-%.2f m across, matte wall, darker core, a rim %.0fx the wall's light, dust or scorch round it"),G2.W,G4.W,GroundLum(G2.Rim)/GroundLum(G2.Wall)));
  // week 4 stronger than week 2: fresher, darker, larger, more contrast, scorched
  const bool bStronger=G4.Fresh>G2.Fresh&&GroundLum(G4.Core)<GroundLum(G2.Core)&&GroundLum(G4.Wall)<GroundLum(G2.Wall)&&G4.W>G2.W&&G4.D>G2.D
   &&GroundLum(G4.Rim)-GroundLum(G4.Core)>GroundLum(G2.Rim)-GroundLum(G2.Core)&&G4.HaloOpacity>G2.HaloOpacity&&G4.bScorch&&!G2.bScorch&&!G3.bScorch
   &&G3.Fresh>G2.Fresh&&G3.Fresh<G4.Fresh;
  Check(bStronger,FString::Printf(TEXT("GroundReads: week 4 stronger than week 2 (core %.4f against %.4f, %.2f m against %.2f m, a scorch), week 3 between"),GroundLum(G4.Core),GroundLum(G2.Core),G4.W,G2.W));
  // the line: three equal steps, the fourth .62 of a step on and half a step inside; week 3 mirrored; 28-29 the gap; week 1 none
  FVector2D L[4];bool bLGap=false;bool bLine=true;
  for(int32 I=0;I<4;++I)bLine&=GroundLine(EStage::Fourth,I,L[I],bLGap)&&!bLGap;
  bLine&=FMath::IsNearlyEqual(L[1].X-L[0].X,1.)&&FMath::IsNearlyEqual(L[2].X-L[1].X,1.)&&FMath::IsNearlyEqual(L[3].X-L[2].X,.62)&&L[0].Y==0.&&L[2].Y==0.&&FMath::IsNearlyEqual(L[3].Y,-.5)
   &&FMath::IsNearlyEqual(L[0].X+L[3].X,0.);
  bLine&=GroundLine(EStage::FourthFirst,0,L[0],bLGap)&&GroundLine(EStage::FourthFirst,1,L[1],bLGap)&&FMath::IsNearlyEqual(L[1].X-L[0].X,.62)&&FMath::IsNearlyEqual(L[0].Y,-.5);
  bLine&=GroundLine(EStage::Missing,3,L[3],bLGap)&&bLGap&&GroundLine(EStage::Missing,2,L[2],bLGap)&&!bLGap&&!GroundLine(EStage::Three,0,L[0],bLGap)&&!GroundLine(EStage::Fourth,4,L[0],bLGap);
  Check(bLine,TEXT("GroundReads: the four in a line, three a step apart and the fourth .62 of a step on and half a step to the inside; week 3 the fourth first; 28-29 the gap; week 1 not laid so"));
  // clear of the herd: a cow on the line turns the four round the ring; no cows: as laid; nowhere clear: the most room
  const FVector2D Four[3]={FVector2D(2.5,0),FVector2D(2.5,1.85),FVector2D(2.5,-1.85)};
  const FVector2D OnLine[1]={FVector2D(2.5,.5)},Far[1]={FVector2D(-30,0)};
  const FVector2D NoRest[1]={FVector2D(-40,0)};
  const int32 Tk=GroundTurn(Four,NoRest,OnLine,9,GroundCowClearM);
  double TRoom=1e9;{const double Th=2.*PI*Tk/9.;for(const FVector2D& Q:Four)TRoom=FMath::Min(TRoom,FVector2D::Distance(FVector2D(Q.X*FMath::Cos(Th)-Q.Y*FMath::Sin(Th),Q.X*FMath::Sin(Th)+Q.Y*FMath::Cos(Th)),OnLine[0]));}
  // the rest of the ring counts too: a ring mark on the cow at the four's first clear turn moves them on to a turn where all stand clear
  const FVector2D RestOnCow[1]={FVector2D(2.5*FMath::Cos(-2.*PI*Tk/9.)-.5*FMath::Sin(-2.*PI*Tk/9.),2.5*FMath::Sin(-2.*PI*Tk/9.)+.5*FMath::Cos(-2.*PI*Tk/9.))}; // (at turn Tk it lies on the cow)
  const int32 TkAll=GroundTurn(Four,RestOnCow,OnLine,9,GroundCowClearM);
  // no turn clears the rest (a cow at the middle, every ring mark near it): the four's clear turn still wins
  const FVector2D GrNearCow[1]={FVector2D(0,0)},GrRingNear[1]={FVector2D(1,0)};
  const bool bHerd=Tk>0&&TRoom>=GroundCowClearM&&TkAll!=Tk&&TkAll>0&&GroundTurn(Four,NoRest,Far,9,GroundCowClearM)==0&&GroundTurn(Four,NoRest,TArrayView<const FVector2D>(),9,GroundCowClearM)==0
   &&GroundTurn(Four,GrRingNear,GrNearCow,9,GroundCowClearM)==0;
  Check(bHerd,FString::Printf(TEXT("GroundReads: a cow on the line turns the four %d step(s) round the ring, %.1f m clear; a ring mark on a cow turns it on (%d); the four first when the whole ring cannot clear; no cow near: as laid"),Tk,TRoom,TkAll));
  Check(GrCv&&GrCv->GetInt()==1&&GroundReadsOn(),TEXT("s47.hive.GroundReads exists, default 1"));
 }
 // 11. GROUND-FX-20261203 (s47.hive.GroundFx): the four as decals on the ground
 {
  const IConsoleVariable* FxCv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.hive.GroundFx"));
  Check(FxCv&&FxCv->GetInt()==1&&GroundFxOn(),TEXT("s47.hive.GroundFx exists, default 1"));
  // which pieces: 0 GroundReads' cylinders; the decal material missing: the same; GroundReads 0 or the old look: the old disc
  const bool bFxPaths=GroundPath(true,true,true,true)==EGroundPath::Fx&&GroundPath(true,false,true,true)==EGroundPath::Reads
   &&GroundPath(true,true,true,false)==EGroundPath::Reads&&GroundPath(false,true,true,true)==EGroundPath::Old&&GroundPath(false,false,true,true)==EGroundPath::Old
   &&GroundPath(true,true,false,true)==EGroundPath::Old;
  Check(bFxPaths,TEXT("GroundFx: 1 the decals; 0 GroundReads' pieces; the decal material missing: GroundReads' pieces; GroundReads 0 (or week 1): the old disc"));
  // the material and the char's maps: in the build, or the fallback; a path that is not there falls back
  const bool bFxDecal=GroundFxHas(GroundFxDecal),bFxChar=GroundFxHas(GroundFxCharColor)&&GroundFxHas(GroundFxCharNormal)&&GroundFxHas(GroundFxCharOrh);
  const bool bFxMissing=!GroundFxHas(TEXT("/Game/Licensed/Fab20261123/Surfaces/M_S47_NoSuchDecal.M_S47_NoSuchDecal"))&&!GroundFxHas(TEXT(""))&&!GroundFxHas(nullptr)&&!GroundFxHas(TEXT("not a path"));
  Check(bFxMissing&&GroundPath(true,true,true,GroundFxHas(TEXT("/Game/Licensed/Fab20261123/Surfaces/M_S47_NoSuchDecal.M_S47_NoSuchDecal")))==EGroundPath::Reads
   &&GroundPath(true,true,true,bFxDecal)==(bFxDecal?EGroundPath::Fx:EGroundPath::Reads),
   FString::Printf(TEXT("GroundFx: %s %s (the char's cracked mud %s); a decal path not in the build falls back to GroundReads' pieces"),GroundFxDecal,bFxDecal?TEXT("in this build: the decals"):TEXT("NOT in this build: GroundReads' pieces"),bFxChar?TEXT("there"):TEXT("not there: the dust's plain maps, dark")));
  // the decals' sizes from GroundLook's: the wall's edge its W x D, the imprint past it to a wider rim, the dust further still
  bool bFxSizes=true;
  for(const EStage FxSt:{EStage::Fourth,EStage::FourthFirst,EStage::Missing,EStage::FourthIsYou})for(const double FxK:{1.,.75})
  {
   const FGroundLook FxG=GroundLook(true,FxSt);const FGroundFx FxX=GroundFxLook(FxG,FxK);
   const double FxPk=1.+GroundFxRimWiden*(FxG.RimK-1.);
   bFxSizes&=FMath::IsNearlyEqual(FxX.PrintRX,FxPk*FxG.W*.5*FxK)&&FMath::IsNearlyEqual(FxX.PrintRY,FxPk*FxG.D*.5*FxK)&&FxX.PrintRX>FxG.RimK*FxG.W*.5*FxK
    &&FxX.HaloRX>=FxX.PrintRX*GroundFxHaloOver-1e-9&&FxX.HaloRX>=FxG.HaloK*FxG.W*.5*FxK-1e-9&&FMath::IsNearlyEqual(FxX.HaloRX/FxX.HaloRY,FxG.W/FxG.D)
    &&FMath::IsNearlyEqual(FxX.WallFrac*FxX.PrintRX,FxG.W*.5*FxK)&&FMath::IsNearlyEqual(FxX.CoreFrac*FxX.PrintRX,FxG.CoreK*FxG.W*.5*FxK)
    &&FxX.PrintHalfM>FMath::Max(FxX.PrintRX,FxX.PrintRY)&&FxX.HaloHalfM>FMath::Max(FxX.HaloRX,FxX.HaloRY)&&FxX.bScorch==FxG.bScorch
    &&FxX.WallAO<FxX.CoreAO&&FxX.CoreAO<1.f&&FxX.RoughPit>=.95f&&FxX.RoughRim>=.9f
    &&FxX.FadeM>0.&&FxX.FadeM<FMath::Min(FxX.PrintRX,FxX.PrintRY)*(1.-FxX.WallFrac)&&FxX.TearM>0.&&FxX.NormalGain>1.;
   if(FxK==1.)bFxSizes&=2.*FxX.PrintRX*FxX.WallFrac>=.8&&2.*FxX.PrintRX*FxX.WallFrac<=1.2&&2.*FxX.PrintRX<=1.7&&2.*FxX.HaloRX<=2.7;
  }
  const FGroundFx FxOld=GroundFxLook(GroundLook(false,EStage::Fourth),1.);
  bFxSizes&=FxOld.PrintRX==0.&&FxOld.HaloRX==0.;
  const FGroundFx FxX4=GroundFxLook(GroundLook(true,EStage::FourthIsYou),1.),FxX2=GroundFxLook(GroundLook(true,EStage::Fourth),1.);
  Check(bFxSizes&&FxX4.BowlM>FxX2.BowlM,FString::Printf(TEXT("GroundFx: the decals from GroundLook's sizes, the rim widened (week 4: wall %.2f m, rim %.2f m, dust %.2f m across; bowl %.0f mm against week 2's %.0f mm)"),
   2.*FxX4.PrintRX*FxX4.WallFrac,2.*FxX4.PrintRX,2.*FxX4.HaloRX,FxX4.BowlM*1000.,FxX2.BowlM*1000.));
  // pressed: below the ground inside, the core lowest, the rim above it, nothing past it; the normal map leans in toward the middle on the
  // wall (a bowl, not a dome) and out on the rim's outside; the AO darkest in the core
  const double FxHm=GroundFxHeight(FxX4,0.,0.),FxHw=GroundFxHeight(FxX4,FxX4.PrintRX*FxX4.WallFrac*.8,0.),FxHr=GroundFxHeight(FxX4,FxX4.PrintRX*(FxX4.WallFrac+1.)*.5,0.),FxHp=GroundFxHeight(FxX4,FxX4.PrintRX*1.01,0.);
  TArray<FColor> FxN,FxO;GroundFxMaps(FxX4,0.,7u,FxN,FxO);
  const int32 FxNm=FxX4.MapSize;const auto FxAt=[&](double FxMx,double FxMy){const int32 I=FMath::Clamp(int32((FxMx/(2.*FxX4.PrintHalfM)+.5)*FxNm),0,FxNm-1),J=FMath::Clamp(int32((FxMy/(2.*FxX4.PrintHalfM)+.5)*FxNm),0,FxNm-1);return J*FxNm+I;};
  const int32 FxWallIn=FxAt(FxX4.PrintRX*FxX4.WallFrac*.9,0.),FxRimOut=FxAt(FxX4.PrintRX*(.25*FxX4.WallFrac+.75),0.),FxMid=FxAt(0.,0.),FxFar=FxAt(0.,FxX4.PrintHalfM*.98);
  // (turned a quarter: the wall on world +Y leans toward -Y)
  TArray<FColor> FxN90,FxO90;GroundFxMaps(FxX4,PI*.5,7u,FxN90,FxO90);
  const int32 FxWallY=FxAt(0.,FxX4.PrintRX*FxX4.WallFrac*.9);
  const bool bFxPressed=FxN.Num()==FxNm*FxNm&&FxO.Num()==FxNm*FxNm&&FxHm<FxHw&&FxHw<0.&&FxHr>0.&&FxHp==0.&&FxN[FxWallIn].R<118&&FxN[FxRimOut].R>138&&FMath::Abs(int32(FxN[FxFar].R)-128)<=2&&FMath::Abs(int32(FxN[FxFar].G)-128)<=2
   &&FxO[FxWallIn].R<FxO[FxMid].R&&FxO[FxMid].R<FxO[FxRimOut].R&&FxO[FxMid].G>=FxO[FxRimOut].G&&FxN90.Num()==FxNm*FxNm&&FxN90[FxWallY].G<118;
  Check(bFxPressed,FString::Printf(TEXT("GroundFx: a pressed imprint (middle %.0f mm, wall %.0f mm, rim +%.0f mm); its normal leans in on the wall (R %d) and out past the rim's crest (R %d), turned with the mark (G %d); AO %d floor, %d wall, %d rim"),
   FxHm*1000.,FxHw*1000.,FxHr*1000.,FxN.IsValidIndex(FxWallIn)?FxN[FxWallIn].R:-1,FxN.IsValidIndex(FxRimOut)?FxN[FxRimOut].R:-1,FxN90.IsValidIndex(FxWallY)?FxN90[FxWallY].G:-1,FxO.IsValidIndex(FxMid)?FxO[FxMid].R:-1,FxO.IsValidIndex(FxWallIn)?FxO[FxWallIn].R:-1,FxO.IsValidIndex(FxRimOut)?FxO[FxRimOut].R:-1));
  // GROUND-FX2-20261203: a pressed imprint in dirt, not a hole (d247: flat, near-black ellipses). Against the ground's own brightness
  // (GroundFxGroundLum): the rim lighter, the inner wall the darkest, the floor only moderately darker and none of it black, read off
  // the AO map itself; the dust lighter than the ground where it lies, week 4's char darker but not black; the soil scan's tint gives
  // the colours back over its mean; the relief's slopes exaggerated in the normal (the wall leans further with the gain than without)
  {
   const float FxG0=GroundFxGroundLum;
   bool bFxTone=true;FString FxToneWhy;
   for(const EStage FxSt:{EStage::Fourth,EStage::FourthFirst,EStage::Missing,EStage::FourthIsYou})
   {
    const FGroundFx FxX=GroundFxLook(GroundLook(true,FxSt),1.);
    const float FxRim=GroundLum(FxX.Tint),FxWall=FxRim*FxX.WallAO,FxCore=FxRim*FxX.CoreAO,FxHalo=GroundLum(FxX.Halo);
    const float FxHaloOn=FxG0*(1.f-FxX.HaloOpacity)+FxHalo*FxX.HaloOpacity; // (the dust where it lies fully, blended over the ground)
    bool bOne=FxRim>FxG0*1.2f&&FxRim<FxG0*1.7f&&FxWall<FxCore&&FxCore<FxG0*.92f&&FxCore>=FxG0*.65f&&FxWall>=FxG0*.5f;
    bOne&=FxX.bScorch?(FxHalo>=.05f&&FxHalo<=.15f&&FxHaloOn<FxG0*.75f):(FxHalo>FxG0*1.3f&&FxHaloOn>FxG0*1.1f&&FxHaloOn<FxG0*1.35f);
    const FLinearColor FxTn=GroundFxTint(FxX.Tint,GroundFxSoilMean),FxTh=GroundFxTint(FxX.Halo,FxX.bScorch?GroundFxCharMean:GroundFxSoilMean);
    bOne&=FMath::IsNearlyEqual(FxTn.R*GroundFxSoilMean[0],FxX.Tint.R,1e-4f)&&FMath::IsNearlyEqual(FxTn.G*GroundFxSoilMean[1],FxX.Tint.G,1e-4f)&&FMath::IsNearlyEqual(FxTn.B*GroundFxSoilMean[2],FxX.Tint.B,1e-4f)
     &&FxTn.R>1.f&&FxTn.G>1.f&&FxTn.B>1.f&&FxTn.R<12.f&&FxTh.R>0.f&&FxTh.R<12.f&&GroundFxTint(FxX.Tint,nullptr)==FxX.Tint;
    bOne&=2.*FxX.PrintHalfM/FxX.MapSize<.0125&&FxX.DustAlpha>=.2f&&GroundLum(FxX.Dust)>FxG0;
    if(!bOne&&FxToneWhy.IsEmpty())FxToneWhy=FString::Printf(TEXT(" FAILED at %s: rim %.3f wall %.3f core %.3f dust %.3f (%.3f laid)"),StageName(FxSt),FxRim,FxWall,FxCore,FxHalo,FxHaloOn);
    bFxTone&=bOne;
   }
   // the maps themselves: the floor's AO at the middle and the wall's, times the rim's colour, against the ground
   const float FxRim4=GroundLum(FxX4.Tint),FxFloorSeen=FxRim4*FxO[FxMid].R/255.f,FxWallSeen=FxRim4*FxO[FxWallIn].R/255.f,FxRimSeen=FxRim4*FxO[FxRimOut].R/255.f;
   bFxTone&=FxFloorSeen>=FxG0*.6f&&FxFloorSeen<FxG0&&FxWallSeen>=FxG0*.4f&&FxWallSeen<FxFloorSeen&&FxRimSeen>FxG0*1.1f;
   // the gain: the same imprint with its slopes as they are leans less on the wall
   FGroundFx FxTrue=FxX4;FxTrue.NormalGain=1.;
   TArray<FColor> FxNt,FxOt;GroundFxMaps(FxTrue,0.,7u,FxNt,FxOt);
   const bool bFxGain=FxNt.IsValidIndex(FxWallIn)&&FxN[FxWallIn].R+10<FxNt[FxWallIn].R&&FxN[FxRimOut].R>FxNt[FxRimOut].R+10;
   Check(bFxTone&&bFxGain&&GroundFxSortDust>60,FString::Printf(TEXT("GroundFx2: dirt pressed, not a hole (ground %.2f): week 4's map reads floor %.3f, wall %.3f, rim %.3f; the wall leans R %d with the gain against %d without; the dust %.3f laid, sorted %d over the farm's own decals%s"),
    FxG0,FxFloorSeen,FxWallSeen,FxRimSeen,FxN.IsValidIndex(FxWallIn)?FxN[FxWallIn].R:-1,FxNt.IsValidIndex(FxWallIn)?FxNt[FxWallIn].R:-1,
    GroundLum(FxX2.Halo)*FxX2.HaloOpacity+FxG0*(1.f-FxX2.HaloOpacity),GroundFxSortDust,*FxToneWhy));
  }
  // seen: drawn from 5 m and still at 20 m (its screen size over the fade size), the lamp on it within the cone only
  const bool bFxSeen=GroundFxScreen(FxX2,20.,70.)>4.*FxX2.FadeScreen&&GroundFxScreen(FxX2,5.,70.)>GroundFxScreen(FxX2,20.,70.)
   &&GroundFxLit(true,true,5.,.95)&&!GroundFxLit(true,true,5.,.8)&&!GroundFxLit(false,true,5.,1.)&&!GroundFxLit(true,false,5.,1.)&&!GroundFxLit(true,true,7.,1.);
  Check(bFxSeen,FString::Printf(TEXT("GroundFx: the mark drawn at 20 m (screen size %.3f against the fade's %.3f); the lamp falls on it within %.0f m and 25 degrees, on foot"),GroundFxScreen(FxX2,20.,70.),FxX2.FadeScreen,GroundSeenM));
  // the site's parts through a scene change: built (four of each), the scene reset (nothing left, no mark drawn, no maps held), built
  // again (four of each, not eight); built twice without the reset the gate would not open
  {
   FS47GroundFxParts FxParts;
   const auto FxBuild=[&FxParts](){for(int32 FxI=0;FxI<4;++FxI)FxParts.AddMark(nullptr,nullptr,nullptr,nullptr);};
   FxBuild();const bool bFxFirst=FxParts.Whole()&&FxParts.Count()==16;
   FxParts.bFxUsed[2]=true;FxParts.FxKey[1]=7;FxParts.bFxScorchLaid[3]=true;FxParts.bFxNiagaraTried=true;FxParts.bFxChar=true;
   FS47GroundFxParts FxTwice=FxParts;for(int32 FxI=0;FxI<4;++FxI)FxTwice.AddMark(nullptr,nullptr,nullptr,nullptr);
   FxParts.Reset();
   bool bFxClear=FxParts.Count()==0&&!FxParts.Whole()&&!FxParts.bFxNiagaraTried&&!FxParts.bFxChar&&!FxParts.FxWhite.IsValid()&&!FxParts.FxDecalMat.IsValid();
   for(int32 FxI=0;FxI<4;++FxI)bFxClear&=!FxParts.bFxUsed[FxI]&&FxParts.FxKey[FxI]==0&&!FxParts.bFxScorchLaid[FxI];
   FxBuild();
   Check(bFxFirst&&bFxClear&&FxParts.Whole()&&FxParts.Count()==16&&!FxTwice.Whole()&&FxTwice.Count()==32,
    FString::Printf(TEXT("GroundFx: a scene change resets the site's decal parts (%d left) and Build lays exactly four of each again (%d); without the reset it would be %d and fall back"),bFxClear?0:-1,FxParts.Count(),FxTwice.Count()));
  }
 }
 // 12. GROUND-FX3-20261204 (s47.hive.GroundFx3, N-12): the prints apart (the hook), pressed not a puddle, a pale lip, a crisp wall
 {
  const IConsoleVariable* F3Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.hive.GroundFx3"));
  Check(F3Cv&&F3Cv->GetInt()==1&&GroundFx3On(),TEXT("s47.hive.GroundFx3 exists, default 1"));
  // 12a. off: GROUND-FX2's look exactly
  bool bF3Off=true;
  for(const EStage F3St:{EStage::Fourth,EStage::FourthFirst,EStage::Missing,EStage::FourthIsYou})for(const double F3K:{1.,.75})
  {
   const FGroundLook F3L=GroundLook(true,F3St);const FGroundFx A=GroundFxLook(F3L,F3K),B=GroundFxLook(F3L,F3K,false);
   bF3Off&=!B.bFx3&&A.PrintRX==B.PrintRX&&A.PrintRY==B.PrintRY&&A.HaloRX==B.HaloRX&&A.WallFrac==B.WallFrac&&A.BowlM==B.BowlM&&A.RimUpM==B.RimUpM&&A.NormalGain==B.NormalGain
    &&A.Tint==B.Tint&&A.WallAO==B.WallAO&&A.CoreAO==B.CoreAO&&A.RoughPit==B.RoughPit&&A.HaloOpacity==B.HaloOpacity&&A.FadeM==B.FadeM&&A.TearM==B.TearM&&B.Pebbles==0;
  }
  {
   const FGroundFx F3Old=GroundFxLook(GroundLook(true,EStage::Fourth),1.,false);
   TArray<FColor> N0,O0,N1,O1;GroundFxMaps(F3Old,.4,7u,N0,O0);FGroundFx F3Same=F3Old;GroundFxMaps(F3Same,.4,7u,N1,O1);
   bF3Off&=N0==N1&&O0==O1&&GroundFxHeight(F3Old,.1,.05)==GroundFxHeight(GroundFxLook(GroundLook(true,EStage::Fourth),1.),.1,.05);
  }
  Check(bF3Off,TEXT("GroundFx3: 0 (bRound3 false) gives GROUND-FX2's sizes, colours, relief and maps exactly"));
  // 12b. the hook: every two of the four (in the mark's own line, GroundStepM a step) have plain ground between their prints
  double F3Gap=1e9,F3OldGap=1e9;
  for(const EStage F3St:{EStage::Fourth,EStage::FourthFirst,EStage::Missing,EStage::FourthIsYou})
  {
   const FGroundLook F3L=GroundLook(true,F3St);const FGroundFx X3=GroundFxLook(F3L,1.,true),X2=GroundFxLook(F3L,1.);
   FVector2D P[4];bool bGap[4]={};int32 Got=0;
   for(int32 Ix=0;Ix<4;++Ix)if(GroundLine(F3St,Ix,P[Ix],bGap[Ix]))++Got;
   if(Got<4){F3Gap=-1.;continue;}
   const auto Reach=[](const FGroundFx& X,const FVector2D& Dir){const double C=Dir.X,Sn=Dir.Y;return 1./FMath::Sqrt(FMath::Square(C/X.PrintRX)+FMath::Square(Sn/X.PrintRY));};
   for(int32 Ia=0;Ia<4;++Ia)for(int32 Ib=Ia+1;Ib<4;++Ib)
   {
    if(bGap[Ia]||bGap[Ib])continue;
    const FVector2D D=(P[Ib]-P[Ia])*GroundStepM;const double Len=D.Size();const FVector2D U=Len>1e-6?D/Len:FVector2D(1,0);
    F3Gap=FMath::Min(F3Gap,Len-2.*Reach(X3,U));F3OldGap=FMath::Min(F3OldGap,Len-2.*Reach(X2,U));
   }
  }
  Check(F3Gap>=.08,FString::Printf(TEXT("GroundFx3: the four's prints stand apart, plain ground between every two (at least %.2f m; GROUND-FX2's %.2f m): the hook reads, not one smear"),F3Gap,F3OldGap));
  // 12c. week 2 along its long axis: the floor about the ground, the wall a narrow dark line, the lip pale, the floor smoother
  {
   FGroundFx X=GroundFxLook(GroundLook(true,EStage::Fourth),1.,true);X.Pebbles=0;
   TArray<FColor> Nm,Om;GroundFxMaps(X,0.,7u,Nm,Om);
   const int32 Nn=X.MapSize;const double Span=2.*X.PrintHalfM;
   const auto Tx=[&](double Lx){return FMath::Clamp(int32((Lx/Span+.5)*Nn),0,Nn-1)+(Nn/2)*Nn;};
   const float TintL=GroundLum(X.Tint);const double Wm=X.WallFrac*X.PrintRX,Bm=X.WallBand*X.PrintRX,Lm=X.LipFrac*X.PrintRX;
   // (an average over a few texels each way: the clods' speckle)
   const auto Lum=[&](double Lx){double Sum=0;for(int32 Dx=-2;Dx<=2;++Dx)Sum+=Om[FMath::Clamp(Tx(Lx)+Dx,0,Nn*Nn-1)].R/255.;return float(Sum/5.)*TintL;};
   const float Floor=Lum(.12*Wm),Wall=Lum(Wm-.35*Bm),Lip=Lum(Wm+.45*Lm),G0=GroundFxGroundLum;
   const int32 RfFloor=Om[Tx(.12*Wm)].G,RfLip=Om[Tx(Wm+.45*Lm)].G;
   const int32 NWall=Nm[Tx(Wm-.5*Bm)].R,NOut=Nm[Tx(Wm+.6*(X.PrintRX-Wm))].R;
   Check(Floor>G0*.85f&&Floor<G0*1.15f&&Wall<G0*.6f&&Lip>G0*1.35f&&RfLip-RfFloor>=45&&NWall<90&&NOut>128&&X.HaloRX<GroundFxLook(GroundLook(true,EStage::Fourth),1.).HaloRX,
    FString::Printf(TEXT("GroundFx3: week 2 pressed, not a puddle (ground %.2f): floor %.3f, wall line %.3f, lip %.3f; roughness floor %d against lip %d; the wall's normal R %d (leans in), the rim's outer slope R %d"),
     G0,Floor,Wall,Lip,RfFloor,RfLip,NWall,NOut));
  }
  // 12d. pebbles: drawn only on the rim, outside the wall's edge; week 4 the floor burnt darker and glazed
  {
   const FGroundFx X=GroundFxLook(GroundLook(true,EStage::FourthIsYou),1.,true);FGroundFx Xn=X;Xn.Pebbles=0;
   TArray<FColor> Na,Oa,Nb,Ob;GroundFxMaps(X,.7,11u,Na,Oa);GroundFxMaps(Xn,.7,11u,Nb,Ob);
   const int32 Nn=X.MapSize;const double Span=2.*X.PrintHalfM,Ct=FMath::Cos(.7),St=FMath::Sin(.7);
   int32 Diff=0,Inside=0;
   for(int32 J=0;J<Nn;++J)for(int32 I=0;I<Nn;++I)if(Oa[J*Nn+I]!=Ob[J*Nn+I]||Na[J*Nn+I]!=Nb[J*Nn+I])
   {
    ++Diff;const double Wx=((I+.5)/Nn-.5)*Span,Wy=((J+.5)/Nn-.5)*Span,Lx=Wx*Ct+Wy*St,Ly=-Wx*St+Wy*Ct;
    if(FMath::Sqrt(FMath::Square(Lx/X.PrintRX)+FMath::Square(Ly/X.PrintRY))<X.WallFrac*.98)++Inside;
   }
   const FGroundFx X2=GroundFxLook(GroundLook(true,EStage::Fourth),1.,true);
   Check(X.Pebbles>0&&Diff>Nn*Nn/400&&Inside==0&&X.CoreAO*GroundLum(X.Tint)<X2.CoreAO*GroundLum(X2.Tint)&&X.RoughPit<X2.RoughPit,
    FString::Printf(TEXT("GroundFx3: %d pebbles on week 4's rim (%d texels, %d inside the wall); its floor burnt darker (%.3f against week 2's %.3f) and glazed (roughness %.2f)"),
     X.Pebbles,Diff,Inside,X.CoreAO*GroundLum(X.Tint),X2.CoreAO*GroundLum(X2.Tint),X.RoughPit));
  }
 }
 // 13. PHOTO-DECAL-MARKS-20261204 (s47.hive.PhotoDecalMarks): the Hive's decal marks count in a photo's "marks in the ground" claim
 {
  const IConsoleVariable* PdCv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.hive.PhotoDecalMarks"));
  const bool bPdRule=PhotoDecalCounts(true,true,true)&&!PhotoDecalCounts(false,true,true)&&!PhotoDecalCounts(true,false,true)&&!PhotoDecalCounts(true,true,false);
  const FBox PdBox=PhotoDecalBox(FVector(100.,-50.,20.),80.);
  const bool bPdBox=PdBox.IsValid&&PdBox.GetCenter().Equals(FVector(100.,-50.,20.))&&FMath::IsNearlyEqual(PdBox.GetSize().X,160.)&&FMath::IsNearlyEqual(PdBox.GetSize().Y,160.)
   &&FMath::IsNearlyEqual(PdBox.GetSize().Z,2.)&&PhotoDecalBox(FVector::ZeroVector,0.).GetSize().X>0.;
  Check(PdCv&&PdCv->GetInt()==1&&PhotoDecalMarksOn()&&bPdRule&&bPdBox,FString::Printf(TEXT("PhotoDecalMarks: a Hive mark drawn as a decal counts in the marks claim only with the switch on and the site shown; its box %.0f x %.0f x %.0f cm round its middle (0: the visible pieces only, as before)"),
   PdBox.GetSize().X,PdBox.GetSize().Y,PdBox.GetSize().Z));
 }
 return bOk;
}
