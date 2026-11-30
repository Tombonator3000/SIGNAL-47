#include "S47Cairn.h"
#include "S47AlienKinds.h"
#include "S47NightRhythm.h"
#include "HAL/IConsoleManager.h"

// SCEN-CAIRN-20261121: the pure part of scenario E (S47Cairn.h). The world's part is S47CairnPlay.cpp.
namespace S47CairnLocal
{
 TAutoConsoleVariable<int32> CvCairn(TEXT("s47.scen.Cairn"),1,TEXT("Scenario E, the man at the cairn (ALIEN_SCENARIOS_20261121): 1 on some nights from 8 to 21, from seven in the evening, a still figure at the cairn on the rise (or the motel's lot, or the pull-off north of SARO) who is gone when looked at and nearer each time, never within 40 m, with his chord on the receiver's take and the car radio, and the cairn's top stone set back by morning; never dangerous. 0 as before."));
 TAutoConsoleVariable<float> CvPale(TEXT("s47.scen.CairnPale"),1.f,TEXT("SCEN-READABLE-20261121: the cairn man's own pale (a moonlight on him alone, lighting channel 1: the ground and the sky stay as they are), times this. 0 as before (unlit in the dark)."));
 TAutoConsoleVariable<int32> CvSneakClose(TEXT("s47.sneak.CairnClose"),1,TEXT("Sneaking (PHOTO-SNEAK-20261130): 1 crouched with the lamp off the player may come to 30 m of the cairn man (40) and he holds 6 s looked at (4); 0 as before."));
 constexpr uint32 SaltPlace=0x43415031u,SaltNight=0x43414e32u,SaltFirst=0x43414633u;
 // The words a record may not have (the brief's list, as S47CattleGuard's): no kind of being, nothing explained.
 bool Plain(const FString& Text)
 {
  const FString L=Text.ToLower();
  for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("nordic"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct"),TEXT("silver man")})if(L.Contains(W))return false;
  return true;
 }
}

const TCHAR* const FS47Cairn::Places[3]={TEXT("cairn"),TEXT("motel"),TEXT("road:pullout_north")};

bool FS47Cairn::Enabled(){return S47CairnLocal::CvCairn.GetValueOnGameThread()!=0;}
bool FS47Cairn::SneakClose(){return S47CairnLocal::CvSneakClose.GetValueOnGameThread()!=0;}
double FS47Cairn::Pale(){return FMath::Clamp(double(S47CairnLocal::CvPale.GetValueOnGameThread()),0.,4.);}

FString FS47Cairn::PlaceFor(int32 Seed)
{
 // The doc's place first: the cairn in three games of five, the motel's lot or the pull-off north in one each.
 const float R=FS47NightRhythm::Roll(Seed,1,S47CairnLocal::SaltPlace);
 return Places[R<.6f?0:R<.8f?1:2];
}
bool FS47Cairn::HisNight(int32 Seed,int32 Night)
{
 if(!NightOpen(Night))return false;
 const int32 First=FirstNight+FMath::Min(2,int32(FS47NightRhythm::Roll(Seed,1,S47CairnLocal::SaltFirst)*3.f));
 return Night==First||FS47NightRhythm::Roll(Seed,Night,S47CairnLocal::SaltNight)<NightShare;
}
ES47AlienKind FS47Cairn::TakeKind(int32 Seed,int32 Night,ES47AlienKind Lean)
{
 return Enabled()&&HisNight(Seed,Night)?ES47AlienKind::Nordic:Lean;
}
double FS47Cairn::StandoffFor(int32 Sightings)
{
 // SCEN-READABLE-20261121 (Tom, 21 November: «he is invisible in every picture»): near enough to be read at night, 75 m the first time
 // (was 180, 130, 95: a few pixels in the dark), then nearer each time, never within MinM.
 static const double Steps[]={75,62,52,45};
 const int32 K=FMath::Clamp(Sightings,0,int32(UE_ARRAY_COUNT(Steps)));
 return K<int32(UE_ARRAY_COUNT(Steps))?Steps[K]:MinM;
}
FVector2D FS47Cairn::StandAt(const FVector2D& Player,const FVector2D& Place,int32 Sightings)
{
 // On the line from the player to the place, the standoff away: the first time between the player and the cairn (or past it, the
 // player being nearer), then nearer each time (SCEN-READABLE-20261121: no longer at the place itself, 200 m off in the dark).
 const double S=StandoffFor(Sightings);
 const FVector2D To=Place-Player;const double D=To.Size();
 const FVector2D Dir=D>1?To/D:FVector2D(1,0);
 return Player+Dir*S;
}
const TCHAR* FS47Cairn::PhaseName(EPhase InP)
{
 switch(InP){case EPhase::Off:return TEXT("off");case EPhase::Waiting:return TEXT("waiting");case EPhase::Omen:return TEXT("omen");case EPhase::Standing:return TEXT("standing");
  case EPhase::Watched:return TEXT("watched");case EPhase::Gone:return TEXT("gone");case EPhase::Done:return TEXT("done");}
 return TEXT("off");
}
const TCHAR* FS47Cairn::GoneName(EGone G)
{
 switch(G){case EGone::None:return TEXT("none");case EGone::Held:return TEXT("looked at");case EGone::LookedAway:return TEXT("looked away from");case EGone::Approached:return TEXT("come at");
  case EGone::Unseen:return TEXT("never seen");case EGone::Ground:return TEXT("the ground taken by something else");}
 return TEXT("none");
}

void FS47Cairn::Down(FOut& O,EGone Why)
{
 if(!bUp)return;
 bUp=false;bWatched=false;O.Gone=Why;Cool=ComeBackSeconds;UpFor=WatchFor=AwayFor=0;
 if(Why==EGone::Approached)bApproached=true;
}

FS47Cairn::FOut FS47Cairn::Step(double Dt,const FIn& In)
{
 FOut O;
 if(In.Night!=StepNight)
 {
  // A new night: what was once a night may come again (the sightings, the stone and the file carry on).
  StepNight=In.Night;Times=0;Cool=0;TapeFor=0;bSeenTonight=false;bUp=bWatched=false;UpFor=WatchFor=AwayFor=0;
 }
 const double Dtc=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
 const bool bHis=Enabled()&&In.bLive&&(In.bForced?NightOpen(In.Night):HisNight(In.Seed,In.Night));
 if(!bHis||!HourOpen(In.Hour))
 {
  Down(O,EGone::Ground);
  P=!Enabled()||!In.bLive||!NightOpen(In.Night)?EPhase::Off:EPhase::Waiting;
  return O;
 }
 // The chord on the car radio near the place, while he may be there.
 if(In.bRadioNear&&In.PlaceM<ChordM)O.Chord=FMath::Clamp(.35+.65*(ChordM-In.PlaceM)/(ChordM-MinM),.35,1.);
 if(bUp)
 {
  UpFor+=Dtc;
  const bool bClose=SneakClose(); // PHOTO-SNEAK-20261130: low and dark, nearer and a longer hold
  if(!In.bGroundFree)Down(O,EGone::Ground);
  else if(In.FigureM<MinFor(In.bLowDark,bClose))Down(O,EGone::Approached);
  else if(In.bSeen)
  {
   if(!bWatched){bWatched=true;++SeenCount;O.bSeenNow=true;bSeenTonight=true;if(FirstSeenNight==0)FirstSeenNight=In.Night;}
   AwayFor=0;WatchFor+=Dtc;
   if(WatchFor>=HoldFor(In.bLowDark,bClose))Down(O,EGone::Held);
  }
  else if(bWatched){AwayFor+=Dtc;if(AwayFor>=LookAwaySeconds)Down(O,EGone::LookedAway);}
  else if(UpFor>=UnseenSeconds)Down(O,EGone::Unseen);
 }
 else
 {
  Cool=FMath::Max(0.,Cool-Dtc);
  if(Times<MostPerNight&&Cool<=0&&In.bGroundFree&&In.bOutside&&In.PlaceM<=AppearM&&!In.bSpotInView)
  {
   bUp=true;bWatched=false;UpFor=WatchFor=AwayFor=0;++Times;O.bAppear=true;
  }
 }
 // The field recorder running while he stands (heard or not) or his chord plays: once a night, on the tape.
 if(In.bRecording&&(bUp||O.Chord>0)&&TapedNight!=In.Night){TapeFor+=Dtc;if(TapeFor>=TapeSeconds){TapedNight=In.Night;O.bTape=true;}}
 // Seen, and then left be: the night goes easier.
 if(bSeenTonight&&!bUp&&In.PlaceM>LeaveM&&EasedNight!=In.Night){EasedNight=In.Night;O.bEase=true;}
 P=bUp?(bWatched?EPhase::Watched:EPhase::Standing):Times>=MostPerNight?EPhase::Done:Times>0?EPhase::Gone:EPhase::Omen;
 return O;
}

bool FS47Cairn::StoneStep(int32 Night,double Hour,bool bOff,double CairnM,bool bCairnInView)
{
 bool bLeft=false;
 // Left off: he has been seen (it is his cairn now), on an open night, and the player walks away from it with the stone off.
 if(bOff&&SeenCount>0&&NightOpen(Night)&&StoneOffNight!=Night&&RightedNight<=StoneOffNight&&CairnM>StoneAwayM)
 {
  // (a stone left off an earlier night and not yet set back: this is the same stone)
  if(StoneOffNight==0||RightedNight>=StoneOffNight){StoneOffNight=Night;bLeft=true;}
 }
 // Set back the next morning, from half past five, while nobody is near and nobody looks.
 if(StoneOffNight>0&&RightedNight<StoneOffNight&&!bRightDue)
 {
  const bool bMorning=Night>StoneOffNight||(Night==StoneOffNight&&Hour>=RightedAfter);
  if(bMorning&&CairnM>StoneAwayM&&!bCairnInView)bRightDue=true;
 }
 return bLeft;
}

S47J::FObj FS47Cairn::Save() const
{
 auto O=S47J::New();
 if(SeenCount>0)S47J::Set(O,TEXT("seen"),SeenCount);
 if(FirstSeenNight>0)S47J::Set(O,TEXT("first"),FirstSeenNight);
 if(TapedNight>0)S47J::Set(O,TEXT("taped"),TapedNight);
 if(EasedNight>0)S47J::Set(O,TEXT("eased"),EasedNight);
 if(StoneOffNight>0)S47J::Set(O,TEXT("stone"),StoneOffNight);
 if(RightedNight>0)S47J::Set(O,TEXT("righted"),RightedNight);
 if(bApproached)S47J::Set(O,TEXT("near"),true);
 return O;
}
void FS47Cairn::Load(const S47J::FObj& O)
{
 Reset();
 if(!O.IsValid())return;
 SeenCount=FMath::Clamp(S47J::Int(O,TEXT("seen")),0,1000);FirstSeenNight=FMath::Clamp(S47J::Int(O,TEXT("first")),0,1000);
 TapedNight=FMath::Clamp(S47J::Int(O,TEXT("taped")),0,1000);EasedNight=FMath::Clamp(S47J::Int(O,TEXT("eased")),0,1000);
 StoneOffNight=FMath::Clamp(S47J::Int(O,TEXT("stone")),0,1000);RightedNight=FMath::Clamp(S47J::Int(O,TEXT("righted")),0,1000);
 bApproached=S47J::Bool(O,TEXT("near"));
}

FString FS47Cairn::PlaceWords(const FString& PlaceId)
{
 if(PlaceId==TEXT("motel"))return TEXT("the far end of the motel lot");
 if(PlaceId==TEXT("road:pullout_north"))return TEXT("the pull-off north of the station");
 return TEXT("the cairn on the rise");
}
FString FS47Cairn::SeenRecord(const FString& PlaceId,const FString& Clock,int32 Sightings,double Metres)
{
 const FString Far=Metres>=150?TEXT("a long way off"):Metres>=80?TEXT("nearer than before"):TEXT("nearer again, close enough to see his hair was pale");
 return FString::Printf(TEXT("At %s, by %s: a man standing, %s, tall, quite still, his arms at his sides, facing me. %s I looked at him and then he was not there. Nothing moved off the rise."),*Clock,*PlaceWords(PlaceId),*Far,
  Sightings<=1?TEXT("No car, no horse, nothing he could have come in."):TEXT("The same man as before, I think."));
}
FString FS47Cairn::NearRecord(const FString& Clock,bool bDay)
{
 return FString::Printf(TEXT("At %s, where he stood%s: nothing. No prints in the dust, not mine either until I stepped there, no stone moved, no smell. The dust lay as if nobody had stood on it this year."),*Clock,bDay?TEXT(""):TEXT(", by the lamp"));
}
FString FS47Cairn::ChordRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, in the truck near the rise: the radio lost the station and held one clean chord instead, three notes that went slowly out of tune with each other while I listened, and came back."),*Clock);
}
FString FS47Cairn::TapeRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, the field recorder running: on the tape, under the wind, a clean chord like an organ's that goes slowly out of tune. Nothing like that was in the air out there that I heard."),*Clock);
}
FString FS47Cairn::StoneRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, at the cairn on the rise: I took the flat top stone off and left it lying beside the cairn."),*Clock);
}
FString FS47Cairn::RightedRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, at the cairn on the rise: the top stone is back on, laid exactly as it was, square to the post. No prints round the cairn but my own from before."),*Clock);
}

bool FS47Cairn::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s cairn man: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 using namespace S47CairnLocal;
 // The place: one of the three from the doc, the cairn the most; the seed's.
 {
  int32 C=0,Mo=0,Pu=0;bool bSame=true;
  for(int32 Seed=1;Seed<=400;++Seed){const FString P0=PlaceFor(Seed);C+=P0==Places[0];Mo+=P0==Places[1];Pu+=P0==Places[2];bSame&=P0==PlaceFor(Seed);}
  Check(C>Mo&&C>Pu&&Mo>40&&Pu>40&&C+Mo+Pu==400&&bSame,FString::Printf(TEXT("the place is the seed's: the cairn %d, the motel %d, the pull-off north %d of 400"),C,Mo,Pu));
 }
 // Gating: his nights only within 8 to 21, about NightShare of them, always one of 8 to 10; never before night 8 (no danger in 1 to 4
 // either way: he is none).
 {
  bool bWindow=true,bEarly=true;int32 His=0,Open=0;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   bool bOneEarly=false;
   for(int32 N=1;N<=30;++N){const bool H=HisNight(Seed,N);bWindow&=!H||(N>=8&&N<=21);if(N>=8&&N<=21){++Open;His+=H;}if(N>=8&&N<=10)bOneEarly|=H;}
   bEarly&=bOneEarly;
  }
  const float Share=float(His)/Open;
  bool bHours=true;for(double H=17;H<32;H+=.05)bHours&=HourOpen(H)==(H>=19&&H<29.5);
  Check(bWindow&&bEarly&&bHours&&Share>.35f&&Share<.6f,FString::Printf(TEXT("his nights only from 8 to 21 (%.0f%% of them), one of 8 to 10 always; from 19:00 to 05:30"),Share*100));
 }
 // The standoff: nearer each time, never within 40 m; where he stands keeps it from the player wherever the player is.
 {
  bool bDown=true,bFar=true;
  for(int32 K=0;K<12;++K){bDown&=StandoffFor(K+1)<=StandoffFor(K);bFar&=StandoffFor(K)>=MinM;}
  for(int32 K=0;K<10;++K)for(double D=0;D<700;D+=13)
  {
   const FVector2D Pl(100,-50),Pp=Pl+FVector2D(D*.6,-D*.8);const FVector2D At=StandAt(Pp,Pl,K);
   bFar&=FVector2D::Distance(At,Pp)>=StandoffFor(K)-.01&&FVector2D::Distance(At,Pp)>=MinM-.01;
   bFar&=FMath::IsNearlyEqual(FVector2D::Distance(At,Pp),StandoffFor(K),.01);
  }
  Check(bDown&&bFar&&StandoffFor(0)>=60&&StandoffFor(0)<=80&&StandoffFor(20)==MinM,TEXT("he stands 75 m off the first time, toward the place, then nearer the player each time he is seen, never within 40 m"));
 }
 // A night with him: unseen he comes; looked at he holds four seconds and is gone; looked away from he is gone; he comes back nearer.
 const auto Base=[](int32 Night,double Hour){FIn In;In.Seed=7;In.Night=Night;In.Hour=Hour;In.bLive=true;In.bForced=true;In.PlaceM=250;In.FigureM=StandoffFor(0);In.bOutside=true;return In;};
 {
  FS47Cairn C;TArray<EPhase> Seen;int32 Appears=0,Seens=0;EGone Last=EGone::None;
  FIn In=Base(9,20.5);
  In.bSpotInView=true;for(int32 I=0;I<40;++I)Appears+=C.Step(.05,In).bAppear;
  const bool bNotInView=Appears==0&&!C.Up();
  In.bSpotInView=false;Appears+=C.Step(.05,In).bAppear;Seen.Add(C.Phase());
  In.bSeen=true;
  for(int32 I=0;I<100;++I){const FOut O=C.Step(.05,In);Seens+=O.bSeenNow;if(O.Gone!=EGone::None)Last=O.Gone;if(Seen.Last()!=C.Phase())Seen.Add(C.Phase());}
  Check(bNotInView&&Appears==1&&Seens==1&&Last==EGone::Held&&C.Sightings()==1&&C.FirstSeen()==9&&Seen.Contains(EPhase::Standing)&&Seen.Contains(EPhase::Watched)&&Seen.Last()==EPhase::Gone,
   TEXT("he comes only where the player is not looking; looked at, he holds four seconds and is gone (standing > watched > gone)"));
  // (a second of the hundred steps above was already after he went)
  In.bSeen=false;int32 Again=0;double Waited=1;
  while(Again==0&&Waited<60){Again+=C.Step(.05,In).bAppear;Waited+=.05;}
  const bool bWaits=Waited>=ComeBackSeconds-.2;
  In.FigureM=StandoffFor(C.Sightings());In.bSeen=true;C.Step(.05,In);In.bSeen=false;
  EGone Away=EGone::None;for(int32 I=0;I<20;++I){const FOut O=C.Step(.05,In);if(O.Gone!=EGone::None)Away=O.Gone;}
  Check(bWaits&&Again==1&&Away==EGone::LookedAway&&C.Sightings()==2&&StandoffFor(2)<StandoffFor(1),TEXT("he comes back after a while, nearer; seen and then looked away from, he is gone"));
  // Come at: gone before 40 m.
  for(int32 I=0;I<int32(ComeBackSeconds/.05)+5;++I)C.Step(.05,In);
  In.FigureM=MinM-1;EGone Near=EGone::None;for(int32 I=0;I<3;++I){const FOut O=C.Step(.05,In);if(O.Gone!=EGone::None)Near=O.Gone;}
  Check(C.Up()==false&&Near==EGone::Approached&&C.Approached(),TEXT("come at, he is gone before the player is within 40 m"));
  // At most four times a night; then done.
  In.FigureM=200;for(int32 K=0;K<10;++K){for(int32 I=0;I<int32(ComeBackSeconds/.05)+5;++I)C.Step(.05,In);In.bSeen=true;for(int32 I=0;I<100;++I)C.Step(.05,In);In.bSeen=false;}
  Check(C.Tonight()==MostPerNight&&C.Phase()==EPhase::Done,TEXT("four times a night at the most"));
 }
 // PHOTO-SNEAK-20261130 (5, s47.sneak.CairnClose): crouched with the lamp off, nearer and a longer hold; otherwise as before.
 {
  Check(SneakClose(),TEXT("PHOTO-SNEAK: s47.sneak.CairnClose is 1 as shipped (Tom 30 Nov)"));
  Check(MinFor(true,true)==30.&&HoldFor(true,true)==6.&&MinFor(false,true)==MinM&&HoldFor(false,true)==HoldSeconds&&MinFor(true,false)==MinM&&HoldFor(true,false)==HoldSeconds,
   TEXT("PHOTO-SNEAK (5): low and dark he goes only within 30 m and holds 6 s looked at (CairnClose 1); standing, lit, or CairnClose 0: 40 m and 4 s"));
  const bool bRule=SneakClose();
  FS47Cairn C;FIn In=Base(9,20.5);In.bLowDark=true;
  const bool bCame=C.Step(.05,In).bAppear;
  In.FigureM=35;In.bSeen=true;EGone Gone=EGone::None;
  for(int32 I=0;I<100;++I){const FOut O=C.Step(.05,In);if(O.Gone!=EGone::None)Gone=O.Gone;}
  const bool bHeldOn=Gone==EGone::None&&C.Up(); // 35 m off and five seconds looked at
  for(int32 I=0;I<25;++I){const FOut O=C.Step(.05,In);if(O.Gone!=EGone::None)Gone=O.Gone;}
  const bool bWent=Gone==EGone::Held;
  FS47Cairn Near;FIn NIn=Base(9,20.5);NIn.bLowDark=true;Near.Step(.05,NIn);
  NIn.FigureM=31;Near.Step(.05,NIn);const bool bAt31=Near.Up();
  NIn.FigureM=29;EGone NearGone=EGone::None;{const FOut O=Near.Step(.05,NIn);NearGone=O.Gone;}
  Check(!bRule||(bCame&&bHeldOn&&bWent&&bAt31&&NearGone==EGone::Approached),
   TEXT("PHOTO-SNEAK (5): low and dark he stays at 35 m through five seconds of being looked at and goes at six; at 31 m he stays, under 30 he goes"));
 }
 // Never outside his nights or hours, never indoors, never while something else holds the ground, nothing with the switch off.
 {
  bool bNone=true;
  for(int32 N=1;N<=30;++N)for(const double H:{18.,18.9,19.,22.,26.,29.4,29.6,31.})
  {
   FS47Cairn C;FIn In=Base(N,H);In.bForced=false;In.Seed=11;int32 A=0;for(int32 I=0;I<10;++I)A+=C.Step(.05,In).bAppear;
   bNone&=(A>0)==(HisNight(11,N)&&H>=19&&H<29.5);
  }
  FS47Cairn In1;FIn I1=Base(9,21);I1.bOutside=false;const bool bIn=!In1.Step(.05,I1).bAppear;
  FS47Cairn G1;FIn I2=Base(9,21);I2.bGroundFree=false;const bool bHeld=!G1.Step(.05,I2).bAppear;
  FS47Cairn F1;FIn I3=Base(9,21);I3.PlaceM=AppearM+1;const bool bFarOff=!F1.Step(.05,I3).bAppear;
  FS47Cairn L1;FIn I4=Base(9,21);I4.bLive=false;const FOut O4=L1.Step(.05,I4);
  FS47Cairn U1;FIn I5=Base(9,21);U1.Step(.05,I5);I5.bGroundFree=false;const FOut O5=U1.Step(.05,I5);
  Check(bNone&&bIn&&bHeld&&bFarOff&&!O4.bAppear&&L1.Phase()==EPhase::Off&&O5.Gone==EGone::Ground&&!U1.Up(),TEXT("only on his nights from 19:00 to 05:30, out of doors, near the place, with the ground free; gone at once when something else comes; nothing outside a live game"));
 }
 // The chord near the place in the truck, the tape once a night, the ease once a night after he was seen and left.
 {
  FS47Cairn C;FIn In=Base(10,21);In.bRadioNear=true;In.PlaceM=120;In.bSpotInView=true;double Chord=0;int32 Tapes=0;
  In.bRecording=true;for(int32 I=0;I<200;++I){const FOut O=C.Step(.05,In);Chord=FMath::Max(Chord,O.Chord);Tapes+=O.bTape;}
  In.PlaceM=ChordM+5;const double Off=C.Step(.05,In).Chord;
  FS47Cairn E;FIn Ie=Base(10,21);int32 Eases=0;E.Step(.05,Ie);Ie.bSeen=true;for(int32 I=0;I<100;++I)Eases+=E.Step(.05,Ie).bEase;
  Ie.bSeen=false;Ie.PlaceM=LeaveM+10;Ie.bOutside=false;for(int32 I=0;I<50;++I)Eases+=E.Step(.05,Ie).bEase;
  FS47Cairn Nb;FIn In2=Base(10,21);In2.PlaceM=LeaveM+10;int32 NoEase=0;for(int32 I=0;I<50;++I)NoEase+=Nb.Step(.05,In2).bEase;
  Check(Chord>.6&&Off==0&&Tapes==1&&C.Taped()&&Eases==1&&NoEase==0,TEXT("the car radio falls into his chord near the place; the recorder keeps it once; seen and then left be, the night goes easier once"));
 }
 // The top stone: left off once he has been seen, set back the next morning out of sight; kept across a Continue.
 {
  FS47Cairn C;FIn In=Base(12,21);C.Step(.05,In);In.bSeen=true;C.Step(.05,In);
  const bool bNear=!C.StoneStep(12,21.2,true,5,true);
  const bool bLeft=C.StoneStep(12,21.3,true,StoneAwayM+5,false)&&C.StoneNight()==12;
  const bool bOnce=!C.StoneStep(12,21.4,true,StoneAwayM+50,false);
  C.StoneStep(12,27.,true,500,false);const bool bNotYet=!C.RightNow();
  C.StoneStep(12,29.6,true,10,false);const bool bNotNear=!C.RightNow();
  C.StoneStep(12,29.6,true,300,true);const bool bNotSeen=!C.RightNow();
  C.StoneStep(12,29.7,true,300,false);const bool bDue=C.RightNow();C.Righted(12);
  FS47Cairn L;L.Load(S47J::Read(S47J::Write(C.Save())));
  FS47Cairn Never;const bool bUnseen=!Never.StoneStep(12,21.,true,100,false);
  Check(bNear&&bLeft&&bOnce&&bNotYet&&bNotNear&&bNotSeen&&bDue&&!C.RightNow()&&L.StoneNight()==12&&L.RightedOn()==12&&L.Sightings()==1&&L.FirstSeen()==12&&bUnseen,
   TEXT("the top stone left off is kept once; it is set back from half past five, with nobody near and nobody looking; it all keeps across a Continue"));
 }
 // The receiver's take is his chord on his nights only.
 {
  bool bTake=true;
  for(int32 N=1;N<=30;++N)bTake&=(TakeKind(5,N,ES47AlienKind::Tall)==ES47AlienKind::Nordic)==HisNight(5,N);
  Check(bTake,TEXT("the receiver's unusual take carries his chord on his nights, the night's lean otherwise"));
 }
 // The words: when, where and what was seen; never what he is.
 {
  const FString All=SeenRecord(Places[0],TEXT("20:40"),1,260)+SeenRecord(Places[1],TEXT("21:10"),3,60)+SeenRecord(Places[2],TEXT("21:10"),2,120)+NearRecord(TEXT("21:12"),false)
   +ChordRecord(TEXT("20:20"))+TapeRecord(TEXT("20:21"))+StoneRecord(TEXT("22:02"))+RightedRecord(TEXT("09:15"));
  Check(Plain(All)&&SeenRecord(Places[1],TEXT("21:10"),1,260).Contains(TEXT("motel"))&&!NearRecord(TEXT("09:00"),true).Contains(TEXT("lamp")),TEXT("the records say when, where and what was there to see, and name nothing"));
 }
 return OK;
}
