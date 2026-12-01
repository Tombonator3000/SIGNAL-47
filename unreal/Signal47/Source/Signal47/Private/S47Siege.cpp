#include "S47Siege.h"
#include "S47AlienAgenda.h"
#include "S47NightRhythm.h"
#include "S47Sneak.h"
#include "HAL/IConsoleManager.h"

// SCEN-SIEGE-20261122: the pure part of scenario L (S47Siege.h). The world's part is S47SiegePlay.cpp.
namespace S47SiegeLocal
{
 int32 Bits4(uint32 V){int32 C=0;for(;V;V&=V-1)++C;return C;} // SCEN-JN-EARLY-20261122: the self-test's count of a week's nights
 TAutoConsoleVariable<int32> CvSiege(TEXT("s47.scen.Siege"),1,TEXT("Scenario L, the siege at the Baca place (ALIEN_SCENARIOS_20261121): 1 from night 34 (with s47.scen.EarlyJN also on two or three of week four's nights; Baca's calls the evening before, the warm light in his field, the plucked hen, the dog under the house), on the seed's nights from 22:00 to 04:00 small eared figures come to the truck's windows (or the line shack's) one after another while you look elsewhere, Baca's shotgun does nothing; shutters, lights out and still, stay till dawn, out to the truck, a flash photograph; out alone the taking's gate. 0: nothing of it, as before."));
 // Salts of the seed's draws.
 constexpr uint32 SaltPlace=0x53475031u,SaltCall=0x53474331u,SaltNight=0x53474e31u,SaltGroup=0x53474731u,SaltTurn=0x53475431u;
}

const TCHAR* const FS47Siege::Places[3]={TEXT("baca"),TEXT("h08"),TEXT("shack")};

bool FS47Siege::Enabled(){return S47SiegeLocal::CvSiege.GetValueOnGameThread()!=0;}

FString FS47Siege::PlaceFor(int32 Seed)
{
 // The doc's place first: Baca's in three games of five, the trailer in town or the line shack in one each.
 const float R=FS47NightRhythm::Roll(Seed,FirstNight,S47SiegeLocal::SaltPlace);
 return Places[R<.6f?0:R<.8f?1:2];
}
int32 FS47Siege::CallNight(int32 Seed){return FirstNight+(FS47NightRhythm::Roll(Seed,FirstNight,S47SiegeLocal::SaltCall)<.5f?0:1);}
bool FS47Siege::SiegeNight(int32 Seed,int32 Night,int32 ForcedNight,bool bEarly)
{
 if(ForcedNight>0)return Night==ForcedNight;
 // SCEN-JN-EARLY-20261122: in week four the seed's few nights (S47EarlyJN), with s47.scen.EarlyJN; after the month as before.
 if(S47EarlyJN::InWeek(ES47Jn::Siege,Night))return bEarly&&S47EarlyJN::EarlyNight(ES47Jn::Siege,Seed,Night);
 if(Night<FirstNight||Night>LastNight)return false;
 const int32 First=FirstSiege(Seed);
 if(Night<First)return false;
 if(Night==First)return true;
 return FS47NightRhythm::Roll(Seed,Night,S47SiegeLocal::SaltNight)<S47AlienAgenda::CryptidShare(NightShare,Night); // (AGENDA2-20261124: raised in the gap 31-35, S47AlienAgenda::CryptidShare; as before with s47.alien.Agenda 0)
}
int32 FS47Siege::EarlyCall(int32 Seed)
{
 const int32 First=S47EarlyJN::Early()?S47EarlyJN::FirstEarly(ES47Jn::Siege,Seed):0;
 return First>0?First-1:0;
}
bool FS47Siege::Season(int32 Night)
{
 if(Night>=FirstNight&&Night<=LastNight+1)return true;
 return S47EarlyJN::Early()&&Night>=S47EarlyJN::WeekFrom(ES47Jn::Siege)-1&&Night<=S47EarlyJN::WeekTo(ES47Jn::Siege)+1;
}
bool FS47Siege::OpenFor(const FIn& In) const
{
 if(!Enabled()||!In.bLive)return false;
 const bool bWeek4=S47EarlyJN::EarlyOpen(ES47Jn::Siege,In.Night);
 if(!bWeek4&&(In.Night<FirstNight||In.Night>LastNight))return false;
 if(In.bForced)return true;
 const bool bRoom=BeganNight==In.Night||(bWeek4?MetWeek4<EarlyMostMet:MetCount<MostMet);
 return bRoom&&SiegeNight(In.Seed,In.Night);
}
int32 FS47Siege::GroupFor(int32 Seed,int32 Night){return FS47NightRhythm::Roll(Seed,Night,S47SiegeLocal::SaltGroup)<.45f?3:2;}
int32 FS47Siege::PickOpening(uint32 OpenMask,uint32 TakenMask,int32 Looked,int32 Leave,int32 Turn)
{
 int32 Best=-1;bool bBestUnlooked=false;
 const int32 Start=((Turn%MostOpen)+MostOpen)%MostOpen;
 for(int32 I=0;I<MostOpen;++I)
 {
  const int32 J=(I+Start)%MostOpen;
  if(!(OpenMask&(1u<<J))||(TakenMask&(1u<<J))||J==Leave)continue;
  const bool bUnlooked=J!=Looked;
  if(Best<0||(bUnlooked&&!bBestUnlooked)){Best=J;bBestUnlooked=bUnlooked;}
 }
 return Best;
}
const TCHAR* FS47Siege::PhaseName(EPhase InP)
{
 switch(InP){case EPhase::Off:return TEXT("off");case EPhase::Waiting:return TEXT("waiting");case EPhase::Signs:return TEXT("signs");case EPhase::Omen:return TEXT("omen");
  case EPhase::Siege:return TEXT("siege");case EPhase::Edge:return TEXT("edge");case EPhase::After:return TEXT("after");case EPhase::Done:return TEXT("done");}
 return TEXT("off");
}
const TCHAR* FS47Siege::EndName(EEnd E)
{
 switch(E){case EEnd::None:return TEXT("none");case EEnd::Dawn:return TEXT("dawn");case EEnd::Passed:return TEXT("passed");case EEnd::Lured:return TEXT("lured");
  case EEnd::Sealed:return TEXT("sealed");case EEnd::Left:return TEXT("left");case EEnd::Taken:return TEXT("out-and-gone");case EEnd::Scared:return TEXT("scared");}
 return TEXT("none");
}

void FS47Siege::ClearNight()
{
 for(int32 S=0;S<MostShown;++S){SlotAt[S]=-1;SlotSeen[S]=false;SlotUnseen[S]=SlotWatched[S]=SlotTap[S]=SlotFloat[S]=0;}
 ShelterT=ComeT=StillT=SealedT=OutT=ScrapeT=ShotT=TapeT=SoundT=0;
}
void FS47Siege::Finish(FOut& O,EEnd EndedHow,int32 InNight)
{
 EndNight=InNight;EndHow=EndedHow;O.End=EndedHow;
 for(int32 S=0;S<MostShown;++S){SlotAt[S]=-1;SlotFloat[S]=0;}
 P=EPhase::After;
}
void FS47Siege::StoodAt(int32 Opening,double X,double Z)
{
 if(Opening<0||Opening>=MostOpen||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return;
 UsedBits|=1u<<Opening;StoodXZ[Opening]=FVector2D(X,Z);
}
bool FS47Siege::StoodPoint(int32 Opening,FVector2D& OutXZ) const
{
 if(Opening<0||Opening>=MostOpen||!(UsedBits&(1u<<Opening)))return false;
 OutXZ=StoodXZ[Opening];return true;
}
double FS47Siege::Floating(int32 Slot) const
{
 if(Slot<0||Slot>=MostShown||SlotFloat[Slot]<=0||SlotAt[Slot]<0)return -1.;
 return FMath::Clamp(1.-SlotFloat[Slot]/FloatSeconds,0.,1.);
}
void FS47Siege::Found(const TCHAR* What,int32 InNight)
{
 const FString W(What);
 if(W==TEXT("hen"))HenN=InNight;else if(W==TEXT("glow"))GlowN=InNight;else if(W==TEXT("prints"))PrintsN=InNight;else if(W==TEXT("hood"))HoodN=InNight;else if(W==TEXT("shot"))ShotN=InNight;
}
bool FS47Siege::Has(const TCHAR* What,int32 InNight) const
{
 const FString W(What);
 if(W==TEXT("hen"))return HenN==InNight;if(W==TEXT("glow"))return GlowN==InNight;if(W==TEXT("prints"))return PrintsN==InNight;if(W==TEXT("hood"))return HoodN==InNight;
 if(W==TEXT("shot"))return ShotN==InNight;if(W==TEXT("seen"))return SeenN==InNight;if(W==TEXT("shape"))return ShapeN==InNight;if(W==TEXT("tape"))return TapedN==InNight;
 return false;
}
int32 FS47Siege::CallDue(int32 Seed,int32 InNight,double Hour,int32 ForcedNight) const
{
 if(!Enabled()||Hour<CallFrom||Hour>=CallUntil)return 0;
 // The evening before the first siege and the evening of it; SCEN-JN-EARLY-20261122: in week four's (EarlyCall) and again after the month's
 // (a call is due when it was not heard on or after that evening: with s47.scen.EarlyJN 0 exactly once each, as before).
 const int32 Late=ForcedNight>0?ForcedNight-1:CallNight(Seed);
 for(const int32 C:{ForcedNight>0?0:EarlyCall(Seed),Late})
 {
  if(C<=0)continue;
  if(Call1<C&&InNight==C)return 1;
  if(Call2<C+1&&InNight==C+1)return 2;
 }
 return 0;
}

FS47Siege::FOut FS47Siege::Step(double Dt,const FIn& In)
{
 FOut O;
 const double Dtc=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
 // A new night: what is done once a night may come again (not the calls, not a siege that was had).
 if(In.Night!=StepNight){StepNight=In.Night;ClearNight();}
 const bool bOn=Enabled()&&In.bLive;
 const bool bOpen=OpenFor(In);
 // What a siege left: the prints where they stood, from its end until the next evening.
 const auto Prints=[&]{return bOn&&EndNight>0&&UsedBits!=0&&(In.Night==EndNight||(In.Night==EndNight+1&&In.Hour<GlowFrom));};
 if(!bOpen)
 {
  for(int32 S=0;S<MostShown;++S)SlotAt[S]=-1;
  O.bPrints=Prints();
  P=O.bPrints?EPhase::After:MetCount>=MostMet&&bOn?EPhase::Done:EPhase::Off;
  return O;
 }
 const bool bEnded=EndNight==In.Night;
 // 1: the signs. The hen by the trough at Baca's from the morning; the warm light in the field from 21:00; both until the siege is over.
 O.bHen=In.bBaca&&!bEnded&&In.Hour>=HenFrom&&In.Hour<UntilHour;
 O.bGlow=!bEnded&&In.Hour>=GlowFrom&&In.Hour<UntilHour;
 const bool bHours=HourOpen(In.Hour);
 const bool bNear=bHours&&!bEnded&&In.PlaceM<=OmenM;
 const double K=Pace(In.Hour);
 // The dog: once a night, the first time the player is near in the siege's hours.
 if(bNear&&DogsN!=In.Night){DogsN=In.Night;O.bDogs=true;}
 // 2: the siege begins with the player in the shelter at the place for a while, in its hours, near contact allowed, the night's count
 // with room, nothing else on the ground.
 const bool bShelter=In.Shelter!=EShelter::None&&In.PlaceM<=ShelterM;
 if(!On()&&!bEnded&&BeganNight!=In.Night)
 {
  if(bHours&&bShelter&&In.bMayNear&&In.bDangerOk&&In.bGroundFree)
  {
   ShelterT+=Dtc;
   if(ShelterT>=SettleSeconds)
   {
    BeganNight=In.Night;if(S47EarlyJN::EarlyOpen(ES47Jn::Siege,In.Night))++MetWeek4;else ++MetCount;Group=GroupFor(In.Seed,In.Night);ComeCount=SwapCount=0;UsedBits=0;
    TurnAt=int32(FS47NightRhythm::Roll(In.Seed,In.Night,S47SiegeLocal::SaltTurn)*float(MostOpen*3));
    ComeT=ComeSeconds*.6;ShotT=ShotEvery-ShotFirst;StillT=SealedT=OutT=0;
    O.bBegin=true;
   }
  }
  else ShelterT=0;
 }
 bool bSealedNow=false;
 if(On())
 {
  if(In.Hour>=UntilHour)Finish(O,EEnd::Dawn,In.Night);
  else if(In.PlaceM>LeaveM)Finish(O,EEnd::Left,In.Night);
  else if(In.Shelter==EShelter::None)
  {
   // Out of the shelter: they leave the openings. Out alone on foot near the place, one comes for the player; the idling truck stirs them.
   for(int32 S=0;S<MostShown;++S){SlotAt[S]=-1;SlotFloat[S]=0;}
   StillT=0;
   if(In.bOnFoot&&In.PlaceM<=OutM)
   {
    OutT+=S47Sneak::ScenNoticeDt(Dtc/K*(In.bIdleLure?IdleStir:1.),In.SeenK); // SCEN-SNEAK-20261201: later for a body low and dark
    O.OutNear=FMath::Clamp(OutT/OutSeconds,0.,1.);
    if(OutT>=OutSeconds)
    {
     if(In.bTakeOk&&S47EarlyJN::MayTake(In.Night)){O.bTake=true;Finish(O,EEnd::Taken,In.Night);} // (never before night 22)
     else Finish(O,EEnd::Scared,In.Night); // the gate said no: they come up to the player, stop, and go back into the dark
    }
   }
   else OutT=FMath::Max(0.,OutT-Dtc*2.);
  }
  else
  {
   OutT=FMath::Max(0.,OutT-Dtc*2.);
   // Every opening of the room shut: nowhere for them but the roof.
   bSealedNow=In.Shelter==EShelter::Room&&(In.OpenMask&~(1u<<RoofSlot))==0;
   const uint32 Swappable=In.OpenMask&~(1u<<RoofSlot);
   uint32 Held=0;
   for(int32 S=0;S<MostShown;++S)if(SlotAt[S]>=0)Held|=1u<<SlotAt[S];
   for(int32 S=0;S<MostShown;++S)
   {
    if(SlotAt[S]<0)continue;
    // Shot off Baca's roof: it floats down, then it is gone from there (it comes again).
    if(SlotFloat[S]>0){SlotFloat[S]-=Dtc;if(SlotFloat[S]<=0){Held&=~(1u<<SlotAt[S]);SlotAt[S]=-1;SlotFloat[S]=0;ComeT=0;}continue;}
    const int32 From=SlotAt[S];
    // Shut on it (a shutter, a door pulled to): at once to another, or off the openings when there is none.
    if(!(In.OpenMask&(1u<<From)))
    {
     Held&=~(1u<<From);
     const int32 To=PickOpening(Swappable,Held,In.Looked,From,TurnAt++);
     SlotAt[S]=To;SlotSeen[S]=false;SlotUnseen[S]=SlotWatched[S]=SlotTap[S]=0;
     if(To>=0){Held|=1u<<To;O.bSwap=true;O.SwapFrom=From;O.SwapTo=To;O.bCame[S]=true;++SwapCount;}
     continue;
    }
    const bool bLooked=In.Looked==From&&(In.SeeMask&(1u<<From))!=0;
    if(bLooked)
    {
     // Looked at, it does not move.
     SlotUnseen[S]=0;SlotWatched[S]+=Dtc;
     if(!SlotSeen[S]){SlotSeen[S]=true;if(SeenN!=In.Night){SeenN=In.Night;O.bSeen=true;O.SeenAt=From;}}
     // Stared at long enough, it ducks out of sight (to come again where the player is not looking).
     if(SlotWatched[S]>=StaySeconds){Held&=~(1u<<From);SlotAt[S]=-1;SlotSeen[S]=false;SlotWatched[S]=0;ComeT=0;}
    }
    else
    {
     SlotUnseen[S]+=Dtc;SlotWatched[S]=0;
     // The window-change rule: seen there and looked away from, it is at another; never seen, it moves on round the shelter in a while.
     if((SlotSeen[S]&&SlotUnseen[S]>=SwapSeconds*K)||SlotUnseen[S]>=RestlessSeconds*K)
     {
      const int32 To=PickOpening(Swappable,Held&~(1u<<From),In.Looked,From,TurnAt++);
      if(To>=0&&To!=From){Held=(Held&~(1u<<From))|(1u<<To);SlotAt[S]=To;SlotSeen[S]=false;SlotUnseen[S]=SlotTap[S]=0;O.bSwap=true;O.SwapFrom=From;O.SwapTo=To;O.bCame[S]=true;++SwapCount;}
      else SlotUnseen[S]=0; // nowhere to go: it stays a while longer
     }
     // Its claws on the glass where it stands, now and then, while it is not looked at.
     SlotTap[S]+=Dtc;
     if(SlotAt[S]>=0&&SlotAt[S]!=RoofSlot&&SlotTap[S]>=TapEvery*K&&O.Tap<0){SlotTap[S]=0;O.Tap=SlotAt[S];}
    }
   }
   if(bSealedNow)
   {
    for(int32 S=0;S<MostShown;++S){SlotAt[S]=-1;SlotFloat[S]=0;}
    SealedT+=Dtc;
    if(SealedT>=SealedSeconds)Finish(O,EEnd::Sealed,In.Night);
   }
   else
   {
    SealedT=0;
    // Coming: one at a time to an opening not looked at, up to the group (two drawn at once). At Baca's the first goes up on his roof.
    int32 Shows=0;for(int32 S=0;S<MostShown;++S)Shows+=SlotAt[S]>=0;
    if(Shows<FMath::Min(Group,MostShown))
    {
     ComeT+=Dtc;
     if(ComeT>=ComeSeconds*K)
     {
      int32 Slot=-1;for(int32 S=0;S<MostShown;++S)if(SlotAt[S]<0){Slot=S;break;}
      const bool bRoof=In.bBaca&&ComeCount==0&&(In.OpenMask&(1u<<RoofSlot))&&!(Held&(1u<<RoofSlot));
      const int32 To=Slot<0?-1:bRoof?RoofSlot:PickOpening(Swappable,Held,In.Looked,-1,TurnAt++);
      if(To>=0){SlotAt[Slot]=To;SlotSeen[Slot]=false;SlotUnseen[Slot]=SlotWatched[Slot]=SlotTap[Slot]=SlotFloat[Slot]=0;O.bCame[Slot]=true;++ComeCount;ComeT=0;}
     }
    }
    // 3: lights out and still, once they have come: they go by; a light in another room draws them to it.
    if(ComeCount>0&&!In.bLit&&In.bStill)
    {
     StillT+=Dtc;
     if(StillT>=PassAfter(In.SeenK)) // SCEN-SNEAK-20261201: sooner for a body low and dark
     {
      if(In.bLure){O.bLuredNow=true;Finish(O,EEnd::Lured,In.Night);}
      else Finish(O,EEnd::Passed,In.Night);
     }
    }
    else StillT=0;
   }
   if(On())
   {
    // The photograph with one of them lit: SHAPE, once a night; the one lit up, and another comes at once (to the group's most).
    if(In.FlashOf>=0&&In.FlashOf<MostShown&&SlotAt[In.FlashOf]>=0)
    {
     if(ShapeN!=In.Night){ShapeN=In.Night;O.bShape=true;}
     if(Group<MostCount){++Group;O.bMore=true;ComeT=ComeSeconds;}
     SlotWatched[In.FlashOf]=0;
    }
    // Baca's shotgun from his door, now and then while any of them is up: the one on his roof goes over and floats down; the others
    // rock and stand again. Nothing falls.
    int32 Shows=0;for(int32 S=0;S<MostShown;++S)Shows+=SlotAt[S]>=0;
    if(In.bBaca&&Shows>0)
    {
     ShotT+=Dtc;
     if(ShotT>=ShotEvery)
     {
      ShotT=0;O.bShot=true;
      for(int32 S=0;S<MostShown;++S)if(SlotAt[S]==RoofSlot&&SlotFloat[S]<=0){O.ShotAt=S;O.bFloat=true;SlotFloat[S]=FloatSeconds;break;}
      if(O.ShotAt<0)for(int32 S=0;S<MostShown;++S)if(SlotAt[S]>=0&&SlotFloat[S]<=0){O.ShotAt=S;break;}
     }
    }
   }
  }
 }
 // The roof: something scrapes on it now and then, near the place in the siege's hours (more often with nowhere else to go).
 if(bNear)
 {
  ScrapeT+=Dtc;
  const double Every=ScrapeEvery*K*(bSealedNow?.5:1.)*(On()?1.:1.6);
  if(ScrapeT>=Every){ScrapeT=0;O.bScrape=true;}
 }
 // The field recorder running while it scrapes, taps or the shotgun goes: on the tape, once a night.
 if(O.bScrape||O.Tap>=0||O.bShot)SoundT=1.6;else SoundT=FMath::Max(0.,SoundT-Dtc);
 if(SoundT>0&&In.bRecording&&TapedN!=In.Night){TapeT+=Dtc;if(TapeT>=TapeSeconds){TapedN=In.Night;O.bTape=true;}}
 else if(SoundT<=0)TapeT=0;
 for(int32 S=0;S<MostShown;++S)O.Up[S]=SlotAt[S];
 O.bPrints=Prints();
 if(EndNight==In.Night)P=EPhase::After;
 else if(On())P=Edge(In.Hour)?EPhase::Edge:EPhase::Siege;
 else if(bNear)P=EPhase::Omen;
 else P=O.bGlow||O.bHen?EPhase::Signs:EPhase::Waiting;
 return O;
}

S47J::FObj FS47Siege::Save() const
{
 auto O=S47J::New();
 if(Call1>0)S47J::Set(O,TEXT("call1"),Call1);
 if(Call2>0)S47J::Set(O,TEXT("call2"),Call2);
 if(BeganNight>0){S47J::Set(O,TEXT("began"),BeganNight);S47J::Set(O,TEXT("group"),Group);S47J::Set(O,TEXT("comes"),ComeCount);}
 if(EndNight>0){S47J::Set(O,TEXT("ended"),EndNight);S47J::Set(O,TEXT("how"),int32(EndHow));}
 if(MetCount>0)S47J::Set(O,TEXT("met"),MetCount);
 if(MetWeek4>0)S47J::Set(O,TEXT("metEarly"),MetWeek4); // SCEN-JN-EARLY-20261122
 for(const TPair<const TCHAR*,int32>& N:{TPair<const TCHAR*,int32>(TEXT("seen"),SeenN),TPair<const TCHAR*,int32>(TEXT("shape"),ShapeN),TPair<const TCHAR*,int32>(TEXT("shot"),ShotN),
  TPair<const TCHAR*,int32>(TEXT("taped"),TapedN),TPair<const TCHAR*,int32>(TEXT("dogs"),DogsN),TPair<const TCHAR*,int32>(TEXT("glow"),GlowN),TPair<const TCHAR*,int32>(TEXT("hen"),HenN),
  TPair<const TCHAR*,int32>(TEXT("prints"),PrintsN),TPair<const TCHAR*,int32>(TEXT("hood"),HoodN)})
  if(N.Value>0)S47J::Set(O,N.Key,N.Value);
 if(UsedBits)
 {
  S47J::Set(O,TEXT("used"),int32(UsedBits));
  TArray<double> Xz;for(int32 J=0;J<MostOpen;++J){Xz.Add(StoodXZ[J].X);Xz.Add(StoodXZ[J].Y);}
  S47J::Set(O,TEXT("stood"),Xz);
 }
 return O;
}
void FS47Siege::Load(const S47J::FObj& O)
{
 Reset();
 if(!O.IsValid())return;
 const auto N=[&O](const TCHAR* K){return FMath::Clamp(S47J::Int(O,K),0,1000);};
 Call1=N(TEXT("call1"));Call2=N(TEXT("call2"));BeganNight=N(TEXT("began"));EndNight=N(TEXT("ended"));MetCount=FMath::Clamp(S47J::Int(O,TEXT("met")),0,MostMet);MetWeek4=FMath::Clamp(S47J::Int(O,TEXT("metEarly")),0,EarlyMostMet);
 Group=BeganNight>0?FMath::Clamp(S47J::Int(O,TEXT("group"),2),2,MostCount):0;ComeCount=FMath::Clamp(S47J::Int(O,TEXT("comes")),0,10000);
 EndHow=EndNight>0?EEnd(FMath::Clamp(S47J::Int(O,TEXT("how")),1,int32(EEnd::Scared))):EEnd::None;
 SeenN=N(TEXT("seen"));ShapeN=N(TEXT("shape"));ShotN=N(TEXT("shot"));TapedN=N(TEXT("taped"));DogsN=N(TEXT("dogs"));GlowN=N(TEXT("glow"));HenN=N(TEXT("hen"));PrintsN=N(TEXT("prints"));HoodN=N(TEXT("hood"));
 UsedBits=uint32(FMath::Clamp(S47J::Int(O,TEXT("used")),0,(1<<MostOpen)-1));
 const TArray<double> Xz=S47J::Nums(O,TEXT("stood"));
 for(int32 J=0;J<MostOpen;++J)if(Xz.IsValidIndex(J*2+1)&&FMath::IsFinite(Xz[J*2])&&FMath::IsFinite(Xz[J*2+1]))StoodXZ[J]=FVector2D(Xz[J*2],Xz[J*2+1]);else UsedBits&=~(1u<<J);
 // The night saved is the one stepped (the counters start from it; a siege on is still on after a Continue, its bodies come again).
 StepNight=FMath::Max(BeganNight,EndNight);
}

// ---------------------------------------------------------------- the words
FString FS47Siege::PlaceWords(const FString& PlaceId)
{
 if(PlaceId==TEXT("h08"))return TEXT("the trailer past the last house");
 if(PlaceId==TEXT("shack"))return TEXT("the line shack");
 return TEXT("the Baca place");
}
FString FS47Siege::OpeningWords(EShelter Where,int32 Opening)
{
 if(Opening==RoofSlot)return TEXT("up on the edge of Baca's roof");
 if(Where==EShelter::Room)
 {
  switch(Opening){case 0:return TEXT("at the window");case 1:return TEXT("in the doorway");case 2:return TEXT("at the back door");default:return TEXT("on the roof");}
 }
 switch(Opening){case 0:return TEXT("at the driver's window");case 1:return TEXT("at the passenger window");case 2:return TEXT("over the hood");case 3:return TEXT("at the tailgate");default:return TEXT("on the roof");}
}
FString FS47Siege::CallLine(const FString& PlaceId,int32 Which)
{
 if(PlaceId==TEXT("h08"))
  return Which<=1?FString(TEXT("Anybody on this? I'm in the trailer past the last house. A light came down out back of the trailers, slow, like a lantern on a rope, and it's sitting out there in the brush. The dog went under the floor."))
   :FString(TEXT("It's me again from the trailer. That light came down out back again. Something walked on my roof last night, light, like a cat but not a cat. The screen on my kitchen window was pushed out. From inside. I live by myself."));
 if(PlaceId==TEXT("shack"))
  return Which<=1?FString(TEXT("Breaker, anybody. I run cattle up past the old line shack. A light came down by the shack tonight, slow, and it's just sitting there on the ground. My horse won't go near it."))
   :FString(TEXT("Me again, up by the line shack. Same light, same place. The board under the shack's window has been moved, and it was moved from inside. Nobody's been in there since spring."));
 return Which<=1?FString(TEXT("Baca here, out under the east rim. Something came down behind the barn tonight. A light, slow, the way a lantern comes down a well. It's sitting back there in the field. My dog won't go out."))
  :FString(TEXT("Baca again, under the east rim. That light came down behind the barn again, same as I said. This morning one of my laying hens was by the trough with the feathers gone off her back, clean, like a hand took them. And the board on my kitchen window sill was moved. From the inside. I'll be up tonight."));
}
FString FS47Siege::CallPassed(const FString& PlaceId,int32 Which)
{
 const FString Where=PlaceWords(PlaceId);
 return Which<=1?FString::Printf(TEXT("Somebody out at %s called in: a light came down out back tonight and is sitting on the ground there."),*Where)
  :FString::Printf(TEXT("%s called in again, worse: things moved round the place in the night, from the inside, and the light came down again."),*(Where.Left(1).ToUpper()+Where.Mid(1)));
}
FString FS47Siege::GlowRecord(const FString& PlaceId,const FString& Clock)
{
 return FString::Printf(TEXT("At %s, in the far corner of the field at %s: a low warm light on the ground, about what a lantern gives, with nothing making it. It did not move or flicker. The grass round it was lit and nothing else."),*Clock,*PlaceWords(PlaceId));
}
FString FS47Siege::HenRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, by the trough at the Baca place: a laying hen, dead, the feathers gone from her back in one clean patch and the skin under it not broken. The other hens were on the roost and made no sound at all."),*Clock);
}
FString FS47Siege::DogsRecord(const FString& PlaceId,const FString& Clock)
{
 const FString Under=PlaceId==TEXT("h08")?TEXT("under the trailer"):PlaceId==TEXT("shack")?TEXT("under the shack's floor"):TEXT("under the house");
 return FString::Printf(TEXT("At %s at %s: the dog yelped once, high, the way a dog does when it is stepped on, and went %s. It would not come out and it did not bark again."),*Clock,*PlaceWords(PlaceId),*Under);
}
FString FS47Siege::WindowRecord(const FString& PlaceId,EShelter Where,int32 Opening,const FString& Clock)
{
 const FString In=Where==EShelter::Room?TEXT("inside the line shack"):TEXT("sitting in the truck");
 return FString::Printf(TEXT("At %s, %s at %s: a small face %s, close. Ears that stood out from the head, big and pointed. Long arms, the hands down past the knees. It did not move while I looked at it."),
  *Clock,*In,*PlaceWords(PlaceId),*OpeningWords(Where,Opening));
}
FString FS47Siege::SwapRecord(EShelter Where,int32 To,const FString& Clock)
{
 return FString::Printf(TEXT(" At %s I looked away and when I looked back it was %s."),*Clock,*OpeningWords(Where,To));
}
FString FS47Siege::ShotRecord(const FString& Clock,bool bFloat)
{
 return FString::Printf(TEXT("At %s a shotgun went off from Baca's door, both barrels. %s"),*Clock,
  bFloat?TEXT("The one on his roof went over backwards and came down to the ground slow, the way a leaf comes down, and walked off. Nothing on it was hurt that I could see.")
  :TEXT("The one at the truck rocked back with it and stood up again, as if nothing had touched it."));
}
FString FS47Siege::ShapeRecord(const FString& Clock,bool bMore)
{
 return FString::Printf(TEXT("At %s, a photograph through the glass with the light on it: a small figure, the head wide at the top, the ears out past it, the eyes giving the light back.%s"),*Clock,
  bMore?TEXT(" When the light went, another came round the back."):TEXT(""));
}
FString FS47Siege::TapeRecord(const FString& PlaceId,const FString& Clock)
{
 return FString::Printf(TEXT("On the field recorder from %s at %s: something on the roof, light and quick, scratching, stopping, scratching again; and a tapping on glass, close, three and three."),*Clock,*PlaceWords(PlaceId));
}
FString FS47Siege::EndRecord(const FString& PlaceId,EEnd EndedHow,int32 Many,const FString& Clock)
{
 const FString ManyWord=Many>=4?TEXT("four"):Many==3?TEXT("three"):TEXT("two");
 const FString Head=FString::Printf(TEXT("At %s at %s. There were %s of them at the least."),*Clock,*PlaceWords(PlaceId),*ManyWord);
 switch(EndedHow)
 {
  case EEnd::Dawn:return Head+TEXT(" I stayed where I was until it got light. They kept at the windows and on the roof until a little before four, and then there was nothing.");
  case EEnd::Passed:return Head+TEXT(" I put every light out and kept still. They stood at the glass a while longer, and then they were not there.");
  case EEnd::Lured:return Head+TEXT(" I put every light out and kept still. There was still a light on in the other room. They went to it, all of them, and left me alone.");
  case EEnd::Sealed:return Head+TEXT(" I shut everything there was to shut. For a while there was only the roof, then nothing.");
  case EEnd::Left:return Head+TEXT(" I drove off and left the place to them.");
  case EEnd::Taken:return Head+TEXT(" I went out. The next thing I know is the porch, and my watch wrong by most of an hour.");
  case EEnd::Scared:return Head+TEXT(" I went out. They came round toward me, close, and stopped all at once, and went back into the dark.");
  default:return Head;
 }
}
FString FS47Siege::PrintsRecord(const FString& PlaceId,EShelter Where)
{
 const FString Under=Where==EShelter::Room?TEXT("under the shack's window and at both doors"):TEXT("round where the truck stood, under the windows");
 return FString::Printf(TEXT("By daylight at %s: small prints in the dust %s. Four long toes, a claw mark in front of each, and none leading away."),*PlaceWords(PlaceId),*Under);
}
FString FS47Siege::HoodRecord()
{
 return TEXT("By daylight, on the truck's hood: claw marks in the dust, small, four and four, from the windshield to the grille, and the same on the roof of the cab.");
}
FString FS47Siege::BacaAfter(EEnd EndedHow)
{
 switch(EndedHow)
 {
  case EEnd::Dawn:return TEXT("Baca here. They were on my roof till it was light, and your truck sat out there the whole time. I didn't think anybody would stay. I owe you a coffee.");
  case EEnd::Lured:return TEXT("Baca here. When your lights went out they all came across to my kitchen window. I had the lamp on. I won't have it on again.");
  case EEnd::Taken:return TEXT("Baca here. I found you on my porch at first light, sitting up, and you didn't know me. Don't come out here again at night.");
  case EEnd::Scared:return TEXT("Baca here. I saw you get out of the truck last night. They came right up to you and turned round. I don't know what that means.");
  default:return TEXT("Baca here. I shot at them till I ran out of shells. It did nothing. Nothing at all.");
 }
}
bool FS47Siege::Plain(const FString& Text)
{
 const FString L=Text.ToLower();
 for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct"),TEXT("kelly"),TEXT("hopkinsville"),TEXT("goblin"),TEXT("kentucky"),TEXT("grey"),TEXT("gray"),TEXT("siege")})
  if(L.Contains(W))return false;
 return true;
}

// ---------------------------------------------------------------- the self-test
double FS47Siege::PassAfter(double SeenK){return StillSeconds*FMath::Max(PassShareMin,S47Sneak::ScenNoticeDt(1.,SeenK));}
double FS47Siege::OutAfter(double SeenK){return OutSeconds/S47Sneak::ScenNoticeDt(1.,SeenK);}

bool FS47Siege::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s siege: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The place: Baca's the most, the trailer and the shack each in some games; the seed's.
 {
  int32 Baca=0,Trailer=0,Shack=0;bool bSame=true;
  for(int32 Seed=1;Seed<=400;++Seed){const FString P0=PlaceFor(Seed);Baca+=P0==Places[0];Trailer+=P0==Places[1];Shack+=P0==Places[2];bSame&=P0==PlaceFor(Seed);}
  Check(Baca>Trailer&&Baca>Shack&&Trailer>40&&Shack>40&&Baca+Trailer+Shack==400&&bSame,FString::Printf(TEXT("the place is the seed's: Baca's %d, the trailer %d, the shack %d of 400"),Baca,Trailer,Shack));
 }
 // The nights: the first call on 34 or 35, the first siege the night after, always; others the seed's; none outside 34 to 45.
 // SCEN-JN-EARLY-20261122: both modes of s47.scen.EarlyJN (0 as before; 1 also S47EarlyJN's few of week four, the call the evening before).
 {
  bool bCall=true,bFirst=true,bOutside=true,bBoth=true,bSeason=true;int32 More=0,Seeds=0;
  for(int32 Seed=1;Seed<=300;++Seed)
  {
   const int32 C=CallNight(Seed);bCall&=C==34||C==35;
   bFirst&=SiegeNight(Seed,C+1,0,false)&&!SiegeNight(Seed,C,0,false)&&FirstSiege(Seed)==C+1;
   for(int32 Night=1;Night<=60;++Night)
   {
    const bool B=SiegeNight(Seed,Night,0,false),Be=SiegeNight(Seed,Night,0,true),bWeek4=Night>=22&&Night<=30;
    if(Night<FirstNight||Night>LastNight)bOutside&=!B;else if(Night>C+1)More+=B;
    bBoth&=Be==(bWeek4?S47EarlyJN::EarlyNight(ES47Jn::Siege,Seed,Night):B)&&SiegeNight(Seed,Night)==SiegeNight(Seed,Night,0,S47EarlyJN::Early());
    bSeason&=!SiegeNight(Seed,Night)||Season(Night);
   }
   const int32 E=EarlyCall(Seed),F1=S47EarlyJN::FirstEarly(ES47Jn::Siege,Seed);
   bBoth&=S47EarlyJN::Early()?E==(F1>0?F1-1:0):E==0;
   ++Seeds;
  }
  Check(bCall&&bFirst&&bOutside&&More>Seeds&&FirstNight==34&&LastNight==45,FString::Printf(TEXT("Baca calls on night 34 or 35, the first siege is the next night, %d more over 300 games, none outside 34 to 45 (s47.scen.EarlyJN 0)"),More));
  Check(bBoth&&bSeason&&Season(34)&&Season(46)&&!Season(47)&&!Season(20)&&Season(22)==S47EarlyJN::Early(),
   TEXT("s47.scen.EarlyJN 1: also its few of week four (S47EarlyJN's), Baca's first call the evening before the first of them; the nights after the month the same; 0: from 34 to 45 only, as before"));
  {
   // The calls in both windows: week four's evening before and of its first night, then again on 34 or 35 and the evening after.
   int32 Seed=0;for(int32 S0=1;S0<=200&&!Seed;++S0)if(S47EarlyJN::FirstEarly(ES47Jn::Siege,S0)>0)Seed=S0;
   FS47Siege Cl;const int32 Ce=EarlyCall(Seed),CLate=CallNight(Seed);
   bool bCalls=Seed>0;
   if(S47EarlyJN::Early()&&Seed>0)
   {
    bCalls&=Ce>=21&&Cl.CallDue(Seed,Ce,20.,0)==1&&Cl.CallDue(Seed,Ce+1,20.,0)==2;
    Cl.CallHeard(1,Ce);Cl.CallHeard(2,Ce+1);
    bCalls&=Cl.CallDue(Seed,Ce,20.,0)==0&&Cl.CallDue(Seed,Ce+1,20.,0)==0&&Cl.CallDue(Seed,Ce+2,20.,0)==0;
   }
   bCalls&=Cl.CallDue(Seed,CLate,20.,0)==1&&Cl.CallDue(Seed,CLate+1,20.,0)==2;
   Check(bCalls,FString::Printf(TEXT("Baca's two calls in week four (s47.scen.EarlyJN 1: game %d, the evenings of nights %d and %d) and again after the month (%d and %d)"),Seed,Ce,Ce+1,CLate,CLate+1));
  }
  Check(SiegeNight(1,35,35)&&!SiegeNight(1,36,35)&&SiegeNight(9,40,40),TEXT("a test's forced night is a siege's"));
 }
 {
  bool bGroup=true;int32 Two=0,Three=0;
  for(int32 Seed=1;Seed<=100;++Seed)for(int32 Night=34;Night<=45;++Night){const int32 G=GroupFor(Seed,Night);bGroup&=(G==2||G==3)&&G==GroupFor(Seed,Night);Two+=G==2;Three+=G==3;}
  Check(bGroup&&Two>200&&Three>200,FString::Printf(TEXT("two or three begin it: %d twos, %d threes"),Two,Three));
 }
 // The pick: never a shut, taken or left one; one not looked at before one that is; none when there is none.
 {
  const uint32 All=0xFu;
  bool bPick=true;
  for(int32 T=0;T<20;++T)
  {
   const int32 A=PickOpening(All,1u<<1,0,2,T);bPick&=A==3;           // open 0..3, 1 taken, 2 left, 0 looked: 3
   const int32 B=PickOpening(1u<<0,0,0,-1,T);bPick&=B==0;            // only the looked-at one: it, all the same
   bPick&=PickOpening(0,0,-1,-1,T)==-1&&PickOpening(All,All,-1,-1,T)==-1;
  }
  int32 Spread[4]={0,0,0,0};for(int32 T=0;T<40;++T)++Spread[FMath::Clamp(PickOpening(All,0,-1,-1,T),0,3)];
  Check(bPick&&Spread[0]>0&&Spread[1]>0&&Spread[2]>0&&Spread[3]>0,TEXT("a figure goes to an opening that is open, free and not the one it leaves, one not looked at first, round the shelter by turns"));
 }
 Check(UntilHour==28.&&FromHour==22.&&EdgeFrom==UntilHour-.5&&GlowFrom<FromHour&&CallUntil<=24.&&Pace(27.6)<1.&&Pace(23.)==1.,TEXT("from 22:00 to 04:00, the warm light from 21:00, the calls in the evening, the last half hour before the light the quickest"));
 // A siege in the cab at Baca's, stepped: the inputs a player in the truck gives.
 const auto Cab=[](int32 Night,double Hour)
 {
  FIn In;In.Seed=7;In.Night=Night;In.Hour=Hour;In.bLive=true;In.bForced=true;In.bBaca=true;In.PlaceM=20;In.Shelter=EShelter::Cab;
  In.OpenMask=0xFu|(1u<<RoofSlot);In.SeeMask=0x7u|(1u<<RoofSlot);In.bLit=true;In.bMayNear=In.bDangerOk=true;return In;
 };
 const auto Run=[](FS47Siege& G,const FIn& In,double Seconds,FOut* Last=nullptr)->int32
 {
  int32 Steps=0;FOut O;
  for(double T=0;T<Seconds;T+=.1){O=G.Step(.1,In);++Steps;if(Last)*Last=O;if(O.End!=EEnd::None)break;}
  return Steps;
 };
 // Nothing outside a live game, on the other nights, out of its hours, away from a shelter, or without the rules' leave.
 {
  bool bNone=true;
  for(const double H:{12.,21.5,22.5,26.,28.2})
  {
   FS47Siege A;FIn In=Cab(36,H);In.bLive=false;FOut O;Run(A,In,10,&O);bNone&=!A.On()&&!O.bGlow&&!O.bHen&&A.Phase()==EPhase::Off;
   FS47Siege B;In=Cab(36,H);In.bForced=false;In.Seed=3;In.Night=20;Run(B,In,10,&O);bNone&=!B.On();
  }
  FS47Siege E;FIn In=Cab(36,21.6);Run(E,In,12);bNone&=!E.On();
  FS47Siege F;In=Cab(36,23);In.Shelter=EShelter::None;In.bOnFoot=true;Run(F,In,12);bNone&=!F.On();
  FS47Siege G;In=Cab(36,23);In.bMayNear=false;Run(G,In,12);bNone&=!G.On();
  FS47Siege H;In=Cab(36,23);In.bDangerOk=false;Run(H,In,12);bNone&=!H.On();
  FS47Siege I;In=Cab(36,23);In.bGroundFree=false;Run(I,In,12);bNone&=!I.On();
  FS47Siege J;In=Cab(36,23);In.PlaceM=ShelterM+10;Run(J,In,12);bNone&=!J.On();
  Check(bNone,TEXT("nothing outside a live game, off its nights or hours, away from the shelter, or without the tiers, the night's count and free ground"));
 }
 // The signs and the omen: the hen by day at Baca's, the light from 21:00, the dog once, the roof scraping when near.
 {
  FS47Siege S;FIn In=Cab(36,12);In.PlaceM=900;In.Shelter=EShelter::None;FOut O=S.Step(.1,In);
  const bool bDay=O.bHen&&!O.bGlow&&S.Phase()==EPhase::Signs;
  In.Hour=21.2;O=S.Step(.1,In);const bool bDusk=O.bHen&&O.bGlow&&!O.bDogs;
  In.Hour=22.1;In.PlaceM=120;int32 Dogs=0,Scrapes=0;for(int32 I=0;I<400;++I){O=S.Step(.1,In);Dogs+=O.bDogs;Scrapes+=O.bScrape;}
  FIn Trailer=Cab(36,12);Trailer.bBaca=false;FS47Siege T;const FOut To=T.Step(.1,Trailer);
  Check(bDay&&bDusk&&Dogs==1&&Scrapes>=3&&S.Phase()==EPhase::Omen&&!To.bHen,TEXT("by day the hen at Baca's (not elsewhere), the warm light from 21:00; near in the siege's hours the dog once and the roof scraping"));
 }
 // The begin: once, after SettleSeconds in the shelter; counted (bBegin) once a night.
 {
  FS47Siege S;FIn In=Cab(36,22.5);int32 Begins=0;double At=-1,T=0;
  for(int32 I=0;I<300;++I){const FOut O=S.Step(.1,In);T+=.1;if(O.bBegin){++Begins;if(At<0)At=T;}}
  Check(Begins==1&&At>=SettleSeconds-.05&&At<SettleSeconds+.3&&S.On()&&S.Count()>=2&&S.Met()==1,FString::Printf(TEXT("it begins once, %.1f s in the shelter, with %d of them"),At,S.Count()));
 }
 // The coming: to an opening not looked at; at Baca's the first up on his roof.
 {
  FS47Siege S;FIn In=Cab(36,22.5);In.Looked=0;FOut O;int32 FirstAt=-2;
  for(int32 I=0;I<400&&FirstAt==-2;++I){O=S.Step(.1,In);for(int32 Sl=0;Sl<MostShown;++Sl)if(O.bCame[Sl])FirstAt=O.Up[Sl];}
  FS47Siege T;FIn Tr=Cab(36,22.5);Tr.bBaca=false;Tr.OpenMask=0xFu;Tr.Looked=1;int32 TrAt=-2;
  for(int32 I=0;I<400&&TrAt==-2;++I){O=T.Step(.1,Tr);for(int32 Sl=0;Sl<MostShown;++Sl)if(O.bCame[Sl])TrAt=O.Up[Sl];}
  Check(FirstAt==RoofSlot&&TrAt>=0&&TrAt!=1,FString::Printf(TEXT("the first comes where the player is not looking (Baca's roof first: %d; elsewhere at %d, not the looked-at 1)"),FirstAt,TrAt));
 }
 // The window-change rule: looked at, it stays; looked away from after it was seen, it is at another within SwapSeconds.
 {
  FS47Siege S;FIn In=Cab(36,22.5);In.bBaca=false;In.OpenMask=0xFu;In.SeeMask=0x7u;
  FOut O;int32 At=-1;
  for(int32 I=0;I<400&&At<0;++I){O=S.Step(.1,In);if(O.Up[0]>=0&&O.Up[0]<3)At=O.Up[0];}
  // looked at: stays put for ten seconds
  In.Looked=At;bool bStays=true;int32 Seen=0;
  for(int32 I=0;I<100;++I){O=S.Step(.1,In);bStays&=O.Up[0]==At;Seen+=O.bSeen;}
  // looked away (at nothing of it): at another within SwapSeconds and a step
  In.Looked=-1;
  int32 To=-1;double T=0;
  for(int32 I=0;I<40&&To<0;++I){O=S.Step(.1,In);T+=.1;if(O.bSwap&&O.SwapFrom==At)To=O.SwapTo;}
  Check(At>=0&&bStays&&Seen==1&&To>=0&&To!=At&&T<=SwapSeconds+.25&&S.Swaps()>=1,FString::Printf(TEXT("looked at it does not move; looked away from it is at another opening (%d to %d in %.1f s)"),At,To,T));
  // never seen, it moves on round the shelter in RestlessSeconds
  FS47Siege R;FIn Rn=Cab(36,22.5);Rn.bBaca=false;Rn.OpenMask=0xFu;Rn.SeeMask=0x7u;Rn.Looked=-1;int32 Moves=0;
  for(int32 I=0;I<600;++I){O=R.Step(.1,Rn);Moves+=O.bSwap;}
  Check(Moves>=3,FString::Printf(TEXT("unseen they move on round the shelter now and then (%d moves in a minute)"),Moves));
  // stared at for StaySeconds, it ducks away
  FS47Siege D;FIn Dn=Cab(36,22.5);Dn.bBaca=false;Dn.OpenMask=0xFu;Dn.SeeMask=0x7u;int32 DAt=-1;
  for(int32 I=0;I<400&&DAt<0;++I){O=D.Step(.1,Dn);if(O.Up[0]>=0&&O.Up[0]<3)DAt=O.Up[0];}
  Dn.Looked=DAt;double Gone=-1;T=0;for(int32 I=0;I<250&&Gone<0;++I){O=D.Step(.1,Dn);T+=.1;if(O.Up[0]!=DAt)Gone=T;}
  Check(Gone>=StaySeconds-.2&&Gone<StaySeconds+.4,FString::Printf(TEXT("stared at, it ducks out of sight after %.1f s"),Gone));
 }
 // Shutters: shut on it, it is at another at once; all shut, they go after SealedSeconds.
 {
  FS47Siege S;FIn In=Cab(36,25.2);In.bBaca=false;In.Shelter=EShelter::Room;In.OpenMask=0x7u;In.SeeMask=0x7u;
  FOut O;int32 At=-1;for(int32 I=0;I<400&&At<0;++I){O=S.Step(.1,In);if(O.Up[0]>=0)At=O.Up[0];}
  In.OpenMask&=~(1u<<At);O=S.Step(.1,In);
  const bool bMoved=O.bSwap&&O.SwapFrom==At&&O.Up[0]>=0&&O.Up[0]!=At;
  In.OpenMask=0;double T=0;EEnd HowE=EEnd::None;int32 ShownN=0;
  for(int32 I=0;I<500&&HowE==EEnd::None;++I){O=S.Step(.1,In);T+=.1;HowE=O.End;ShownN+=O.Up[0]>=0||O.Up[1]>=0;}
  FS47Siege C;FIn Cn=Cab(36,22.5);Cn.bBaca=false;Cn.OpenMask=0;Run(C,Cn,60);
  Check(At>=0&&bMoved&&HowE==EEnd::Sealed&&ShownN==0&&T>=SealedSeconds-.2&&T<SealedSeconds+.4&&C.How()!=EEnd::Sealed,FString::Printf(TEXT("a shutter shut on one sends it to another at once; the room all shut, only the roof, and they go after %.0f s (the cab is never sealed)"),T));
 }
 // Lights out and still: they go by; a light in another room draws them to it; a light of the player's own or a move keeps them.
 {
  const auto Dark=[&](bool bLure,bool bLit,bool bStill)->EEnd
  {
   FS47Siege S;FIn In=Cab(36,22.5);In.bBaca=bLure;In.bLure=bLure;FOut O;
   for(int32 I=0;I<200;++I)O=S.Step(.1,In); // they have come
   In.bLit=bLit;In.bStill=bStill;
   for(int32 I=0;I<120&&O.End==EEnd::None;++I)O=S.Step(.1,In);
   return O.End;
  };
  Check(Dark(false,false,true)==EEnd::Passed&&Dark(true,false,true)==EEnd::Lured&&Dark(false,true,true)==EEnd::None&&Dark(false,false,false)==EEnd::None,TEXT("lights out and still they go by; a light in another room draws them to it; a light on, or a move, and they stay"));
 }
 // SCEN-SNEAK-20261201 (s47.scen.Sneak): low and dark (FIn::SeenK) they go by sooner, lights out and still, and out alone the one that
 // comes takes longer; a share of 1 (standing, lit, the cab, or the rule off) as before to the bit.
 {
  const double Low=S47Sneak::ScenSeen(1,false,.95,true),Off=S47Sneak::ScenSeen(1,false,.95,false);
  const auto PassedIn=[&](double SeenK)->double
  {
   FS47Siege S;FIn In=Cab(36,22.5);In.bBaca=false;FOut O;
   for(int32 I=0;I<200;++I)O=S.Step(.1,In);
   In.bLit=false;In.bStill=true;In.SeenK=SeenK;double T=0;
   for(int32 I=0;I<120&&O.End==EEnd::None;++I){O=S.Step(.1,In);T+=.1;}
   return O.End==EEnd::Passed?T:-1;
  };
  const auto OutIn=[&](double SeenK)->double
  {
   FS47Siege S;FIn In=Cab(36,22.5);FOut O;for(int32 I=0;I<120;++I)O=S.Step(.1,In);
   In.Shelter=EShelter::None;In.bOnFoot=true;In.bTakeOk=false;In.SeenK=SeenK;double T=0;
   for(int32 I=0;I<400&&O.End==EEnd::None;++I){O=S.Step(.1,In);T+=.1;}
   return T;
  };
  const double PUp=PassedIn(1.),PLow=PassedIn(Low),OUp=OutIn(1.),OLow=OutIn(Low);
  Check(PassAfter(1.)==StillSeconds&&OutAfter(1.)==OutSeconds&&PassAfter(Off)==StillSeconds&&OutAfter(Off)==OutSeconds
   &&PLow>0&&PUp>0&&PLow<PUp-1.&&PLow>=StillSeconds*PassShareMin-.2&&OLow>OUp+3&&FMath::Abs(PUp-StillSeconds)<.3&&FMath::Abs(OUp-OutSeconds)<.3,
   FString::Printf(TEXT("SCEN-SNEAK: lights out and still they go by after %.1f s standing, %.1f s crouched; out alone the one that comes is there after %.1f s standing, %.1f s crouched with the lamp off (s47.scen.Sneak 0: as standing)"),PUp,PLow,OUp,OLow));
 }
 // The photograph lit: SHAPE once a night, one more each time (to MostCount), the next comes at once.
 {
  FS47Siege S;FIn In=Cab(36,22.5);In.bBaca=false;In.OpenMask=0xFu;In.SeeMask=0x7u;FOut O;
  for(int32 I=0;I<300;++I){O=S.Step(.1,In);if(O.Up[0]>=0&&O.Up[0]<3)break;}
  const int32 Before=S.Count();In.FlashOf=0;O=S.Step(.1,In);In.FlashOf=-1;
  const bool bFirst=O.bShape&&O.bMore&&S.Count()==Before+1;
  int32 Shapes=0;for(int32 I=0;I<4;++I){In.FlashOf=0;const FOut Q=S.Step(.1,In);Shapes+=Q.bShape;In.FlashOf=-1;S.Step(.1,In);}
  Check(bFirst&&Shapes==0&&S.Count()==MostCount,FString::Printf(TEXT("a lit photograph: SHAPE once a night, the one seen lit up, another comes (%d then %d, never past %d)"),Before,S.Count(),MostCount));
 }
 // Baca's shotgun: the first up on his roof floats down when it goes off, and is gone; nothing falls.
 {
  FS47Siege S;FIn In=Cab(36,22.5);FOut O;int32 Shots=0,Floats=0;bool bFloated=false,bGone=false;int32 Slot=-1;
  for(int32 I=0;I<900;++I)
  {
   O=S.Step(.1,In);Shots+=O.bShot;
   if(O.bFloat){++Floats;Slot=O.ShotAt;}
   if(Slot>=0&&S.Floating(Slot)>.4)bFloated=true;
   if(bFloated&&Slot>=0&&O.Up[Slot]!=RoofSlot)bGone=true;
  }
  Check(Shots>=2&&Floats==1&&bFloated&&bGone,FString::Printf(TEXT("Baca's shotgun goes off now and then (%d in 90 s): the one on his roof floats down and goes, the rest stand"),Shots));
 }
 // Stay till dawn: at 04:00 it is over (Dawn); drive off: over (Left).
 {
  FS47Siege S;FIn In=Cab(36,27.9);FOut O;Run(S,In,20,&O);
  In.Hour=28.01;O=S.Step(.1,In);
  FS47Siege L;FIn Ln=Cab(36,22.5);FOut Lo;Run(L,Ln,20,&Lo);Ln.PlaceM=LeaveM+50;Ln.Shelter=EShelter::None;Lo=L.Step(.1,Ln);
  Check(O.End==EEnd::Dawn&&S.How()==EEnd::Dawn&&Lo.End==EEnd::Left&&!L.On(),TEXT("stayed in the shelter until 04:00 they are gone (dawn); driven off, it is over"));
 }
 // Out alone: the taking asked after OutSeconds (only then), refused by the gate they stop and go; sooner with the truck idling, and
 // in the last half hour; back in the shelter it falls away.
 {
  const auto Out=[&](bool bTake,bool bIdle,double Hour,double& At)->EEnd
  {
   FS47Siege S;FIn In=Cab(36,Hour);FOut O;for(int32 I=0;I<120;++I)O=S.Step(.1,In);
   In.Shelter=EShelter::None;In.bOnFoot=true;In.bTakeOk=bTake;In.bIdleLure=bIdle;At=0;
   for(int32 I=0;I<300&&O.End==EEnd::None;++I){O=S.Step(.1,In);At+=.1;}
   return O.End;
  };
  double A=0,B=0,C=0,D=0;
  const EEnd Ta=Out(true,false,22.5,A),Sc=Out(false,false,22.5,B),Id=Out(true,true,22.5,C),Ed=Out(true,false,27.6,D);
  FS47Siege S;FIn In=Cab(36,22.5);for(int32 I=0;I<120;++I)S.Step(.1,In);
  In.Shelter=EShelter::None;In.bOnFoot=true;for(int32 I=0;I<50;++I)S.Step(.1,In);
  In.Shelter=EShelter::Cab;for(int32 I=0;I<50;++I)S.Step(.1,In);
  const bool bBack=S.OutFor()<.5&&S.On();
  Check(Ta==EEnd::Taken&&Sc==EEnd::Scared&&Id==EEnd::Taken&&A>=OutSeconds-.2&&C<A&&D<A&&bBack,FString::Printf(TEXT("out alone: the taking after %.1f s (gate refused: they stop and go), %.1f s with the truck idling, %.1f s in the last half hour; back inside it falls away"),A,C,D));
 }
 // Prints until the next evening; the calls; the save.
 {
  FS47Siege S;FIn In=Cab(36,22.5);FOut O;Run(S,In,25,&O);S.StoodAt(1,812,1372);In.Hour=28.01;O=S.Step(.1,In);
  FIn Day=Cab(37,12);Day.bForced=false;Day.Shelter=EShelter::None;Day.PlaceM=900;const FOut Dp=S.Step(.1,Day);
  FIn Eve=Day;Eve.Hour=21.2;const FOut Ep=S.Step(.1,Eve);
  FVector2D At;const bool bPt=S.StoodPoint(1,At)&&At.Equals(FVector2D(812,1372));
  Check(O.bPrints&&Dp.bPrints&&!Ep.bPrints&&bPt,TEXT("the prints where they stood stay from the end until the next evening"));
  FS47Siege C;const int32 N=CallNight(7);
  const bool bDue=C.CallDue(7,N,20.,0)==1&&C.CallDue(7,N+1,20.,0)==2&&C.CallDue(7,N,12.,0)==0&&C.CallDue(7,N+2,20.,0)==0;
  C.CallHeard(1,N);C.CallHeard(2,N+1);
  Check(bDue&&C.CallDue(7,N,20.,0)==0&&C.CallDue(7,N+1,20.,0)==0,TEXT("the calls are due on the two evenings and not again once heard"));
  FS47Siege V;V.CallHeard(1,34);V.CallHeard(2,35);
  FIn Sv=Cab(35,22.5);FOut Vo;Run(V,Sv,30,&Vo);V.StoodAt(2,1,2);V.Found(TEXT("hen"),35);
  FS47Siege L;L.Load(S47J::Read(S47J::Write(V.Save())));FVector2D Lp;
  Check(L.Call(1)==34&&L.Call(2)==35&&L.Began()==35&&L.Met()==1&&L.Count()==V.Count()&&L.Has(TEXT("hen"),35)&&L.StoodPoint(2,Lp)&&Lp.Equals(FVector2D(1,2)),TEXT("it keeps across a Continue: the calls, the siege, its group, what was found, where they stood"));
  // two at the most in a game
  FS47Siege Two;for(int32 Night=35;Night<=45;++Night){FIn Tn=Cab(Night,22.5);Tn.bForced=false;Tn.Seed=11;FOut To;if(SiegeNight(11,Night)){Run(Two,Tn,20,&To);Tn.Hour=28.01;Two.Step(.1,Tn);}}
  const int32 MetN=Two.Met();
  Check(MetN>=1&&MetN<=MostMet,FString::Printf(TEXT("at most %d sieges in a game (%d met)"),MostMet,MetN));
  // SCEN-JN-EARLY-20261122: week four's few nights and then the month after: at most EarlyMostMet in week four (none with s47.scen.EarlyJN
  // 0), and still the sieges of its own after night 30.
  int32 Wseed=0;for(int32 S0=1;S0<=200&&!Wseed;++S0)if(S47SiegeLocal::Bits4(S47EarlyJN::EarlyMask(ES47Jn::Siege,S0))>=2)Wseed=S0;
  FS47Siege Wk;
  for(int32 Night=22;Night<=45;++Night){FIn Tn=Cab(Night,22.5);Tn.bForced=false;Tn.Seed=Wseed;FOut To;if(SiegeNight(Wseed,Night)){Run(Wk,Tn,20,&To);Tn.Hour=28.01;Wk.Step(.1,Tn);}}
  FS47Siege WkBack;WkBack.Load(S47J::Read(S47J::Write(Wk.Save())));
  Check(Wseed>0&&(S47EarlyJN::Early()?Wk.MetEarly()==EarlyMostMet:Wk.MetEarly()==0)&&Wk.Met()>=1&&Wk.Met()<=MostMet&&WkBack.MetEarly()==Wk.MetEarly()&&WkBack.Met()==Wk.Met(),
   FString::Printf(TEXT("game %d: %d met in week four (at most %d; s47.scen.EarlyJN 0: none), %d after the month (at most %d), kept across a Continue"),Wseed,Wk.MetEarly(),EarlyMostMet,Wk.Met(),MostMet));
 }
 // The words: what was seen and heard, where and when; never what it is, never the account's name.
 {
  FString All;
  for(const TCHAR* Pl:Places)for(int32 W=1;W<=2;++W)All+=CallLine(Pl,W)+CallPassed(Pl,W);
  for(const TCHAR* Pl:Places)All+=GlowRecord(Pl,TEXT("21:40"))+DogsRecord(Pl,TEXT("22:10"))+TapeRecord(Pl,TEXT("23:00"))+PrintsRecord(Pl,EShelter::Cab)+PrintsRecord(Pl,EShelter::Room);
  for(int32 J=0;J<MostOpen;++J)All+=WindowRecord(Places[0],EShelter::Cab,J,TEXT("23:05"))+WindowRecord(Places[2],EShelter::Room,J,TEXT("01:05"))+SwapRecord(EShelter::Cab,J,TEXT("23:06"));
  for(int32 E=1;E<=int32(EEnd::Scared);++E)All+=EndRecord(Places[0],EEnd(E),3,TEXT("03:59"))+BacaAfter(EEnd(E));
  All+=HenRecord(TEXT("12:10"))+ShotRecord(TEXT("23:12"),true)+ShotRecord(TEXT("23:13"),false)+ShapeRecord(TEXT("23:16"),true)+HoodRecord();
  Check(Plain(All)&&CallLine(Places[0],1).Contains(TEXT("came down behind the barn"))&&WindowRecord(Places[0],EShelter::Cab,0,TEXT("23:05")).Contains(TEXT("23:05"))&&WindowRecord(Places[0],EShelter::Cab,0,TEXT("23:05")).Contains(TEXT("driver's window"))
   &&EndRecord(Places[1],EEnd::Dawn,4,TEXT("04:00")).Contains(TEXT("four"))&&!Plain(TEXT("the visitors"))&&!Plain(TEXT("Kelly")),TEXT("the records say when, where and what was there to see and hear, and name nothing"));
 }
 return OK;
}
