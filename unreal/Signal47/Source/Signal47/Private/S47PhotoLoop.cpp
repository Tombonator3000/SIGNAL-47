#include "S47PhotoLoop.h"
#include "S47Album.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47LoopDesk.h"
#include "S47NightRhythm.h"
#include "S47Places.h"
#include "S47Json.h"
#include "HAL/IConsoleManager.h"

// PHOTO-LOOP-20261122 (S47PhotoLoop.h): the four settings and the pure rules behind them. The world's side is where each was woven in:
// the album's subjects and the Director's frame test (the landmarks), RegisterPhotoClaim and RegisterFieldRecord (the coherence pay),
// FS47FreeformSession::RegisterOnPrint (the bench and the film counter), FS47Places (the trips and the narrower bearing) and
// S47DriveOut.cpp (the harmless drive-out).

namespace
{
 TAutoConsoleVariable<int32> CvCoherence(TEXT("s47.photo.Coherence"),1,TEXT("Photographs: 1 a frame that shows its subject and a known landmark (the dish array from out on the land, the Baca windmill, the trailer park's water tower, the Mesa Diner's sign) pays $10 more outside the field allowance, said on the slip and the print; 0 as before."));
 TAutoConsoleVariable<int32> CvPayAtPickup(TEXT("s47.photo.PayAtPickup"),1,TEXT("Photographs: 1 a print's claims and its night's field record are registered and paid as it is picked up (SARO's wet bench, the Caliche film counter); OPS files what is left. 0 as before (the bench only with s47.loop.Desk, the counter never)."));
 TAutoConsoleVariable<int32> CvNarrowAfterMiss(TEXT("s47.photo.NarrowAfterMiss"),1,TEXT("Bearings: 1 after two trips into a circle that brought nothing back, the next bearing given is a step narrower (a called-in one never under 15 degrees), and the slip says so; 0 as before."));
 TAutoConsoleVariable<int32> CvDriveOut(TEXT("s47.photo.DriveOut"),1,TEXT("Night: 1 once in four nights from night 3, two lights backing a stock trailer to a far gate, called in on the CB or by Dale: a circle on the map, harmless, a photo chance; 0 none."));

 // The mended branches' ladder (FS47Places::SpreadFor 0 to 4), widest first.
 constexpr double Ladder[]={40.,20.,12.,7.,4.};
 bool Has(const TArray<TPair<FString,FVector2D>>& Targets,const FString& Key)
 {
  return Targets.ContainsByPredicate([&Key](const TPair<FString,FVector2D>& T){return T.Key==Key;});
 }
}

namespace S47PhotoLoop
{
bool Coherence(){return CvCoherence.GetValueOnAnyThread()!=0;}
bool PayAtPickup(){return CvPayAtPickup.GetValueOnAnyThread()!=0;}
bool NarrowAfterMiss(){return CvNarrowAfterMiss.GetValueOnAnyThread()!=0;}
bool DriveOut(){return CvDriveOut.GetValueOnAnyThread()!=0;}

// ---------------------------------------------------------------- (a)
const TArray<FString>& Landmarks()
{
 static const TArray<FString> L={TEXT("array"),TEXT("windmill"),TEXT("tower"),TEXT("diner")};
 return L;
}
FString LandmarkKey(const FString& Mark){return FString(LandmarkTarget)+Mark;}
FString LandmarkWords(const FString& Mark)
{
 if(Mark==TEXT("array"))return TEXT("the dish array");
 if(Mark==TEXT("windmill"))return TEXT("the windmill on the Baca lease");
 if(Mark==TEXT("tower"))return TEXT("the trailer park's water tower");
 if(Mark==TEXT("diner"))return TEXT("the Mesa Diner's sign");
 return FString();
}
FString LandmarkIn(const TArray<TPair<FString,FVector2D>>& Targets,bool bTrip)
{
 if(bTrip)return FString();
 for(const FString& Mark:Landmarks())if(Has(Targets,LandmarkKey(Mark)))return Mark;
 return FString();
}
FString CoherentWith(const TArray<TPair<FString,FVector2D>>& Targets,const FString& ClaimId,bool bTrip)
{
 if(bTrip||ClaimId.IsEmpty()||ClaimId.StartsWith(TEXT("strange.place."))||!Has(Targets,TEXT("freeform:")+ClaimId))return FString();
 for(const FString& Mark:Landmarks())
 {
  if(!Has(Targets,LandmarkKey(Mark)))continue;
  if(Mark==TEXT("array")&&ClaimId.StartsWith(TEXT("strange.sabotage.")))continue; // the forced cabinet stands in the array: it is its ground
  return Mark;
 }
 return FString();
}
FString SlipLine(const FString& Mark,int32 Pay){return FString::Printf(TEXT("+$%d %s in the frame with it: it shows where"),Pay,*LandmarkWords(Mark));}
FString ToastLine(const FString& Mark,int32 Pay)
{
 FString W=LandmarkWords(Mark);if(!W.IsEmpty())W[0]=FChar::ToUpper(W[0]);
 return FString::Printf(TEXT("+$%d, outside the field allowance: %s is in the frame with it, and that shows where it was."),Pay,*W);
}
FString PrintLine(const FString& Mark)
{
 FString W=LandmarkWords(Mark);if(W.IsEmpty())return FString();
 W[0]=FChar::ToUpper(W[0]);
 return FString::Printf(TEXT("%s is in the frame with it."),*W);
}
FString ReceiptLine(const FString& Mark,int32 Pay){return FString::Printf(TEXT("\nIn the frame with it: %s. $%d outside the allowance."),*LandmarkWords(Mark),Pay);}
FString SlipBeforeLine(const FString& Mark){return FString::Printf(TEXT("%s in the frame with it again: paid once a record, with its first print"),*LandmarkWords(Mark));}
FString ReceiptBeforeLine(const FString& Mark){return FString::Printf(TEXT("\nIn the frame with it: %s. Paid once a night record, with the first print of it."),*LandmarkWords(Mark));}

// ---------------------------------------------------------------- (b)
bool BenchPays(){return S47LoopDesk::On()||PayAtPickup();}
FString CounterLine(int32 Prints,int32 Registered,bool bAtPickup)
{
 const TCHAR* S=Prints==1?TEXT(""):TEXT("s");
 if(!bAtPickup)return FString::Printf(TEXT("FILM COUNTER: %d print%s back from Socorro, in your album. OPS takes them like any from the darkroom."),Prints,S);
 if(Registered<=0)return FString::Printf(TEXT("FILM COUNTER: %d print%s back from Socorro, in your album."),Prints,S);
 return Registered==1?FString::Printf(TEXT("FILM COUNTER: %d print%s back from Socorro, in your album. The field photograph on them is registered and paid over the counter."),Prints,S)
  :FString::Printf(TEXT("FILM COUNTER: %d print%s back from Socorro, in your album. %d field photographs on them are registered and paid over the counter."),Prints,S,Registered);
}

// ---------------------------------------------------------------- (c)
double Narrower(double Spread,double Floor)
{
 if(!FMath::IsFinite(Spread)||Spread<=0)return Spread;
 const double Least=FMath::Min(FMath::Max(FMath::IsFinite(Floor)?Floor:0.,1.),Spread);
 for(const double L:Ladder)if(L<Spread-1e-6)return FMath::Max(L,Least);
 return Spread;
}
bool FrameFinds(const FS47AlbumShot& Shot)
{
 if(Shot.bUnavailable||Shot.Url.IsEmpty())return false;
 const int32 NightLen=FCString::Strlen(FS47FreeformSession::NightTarget),SmallLen=FCString::Strlen(FS47FreeformDirector::SmallPrefix);
 for(const TPair<FString,FVector2D>& T:Shot.Targets)
 {
  if(T.Key.StartsWith(TEXT("freeform:")))return true; // a claim (the Director's own, a strange thing, a place's)
  if(T.Key.Len()>NightLen&&T.Key.StartsWith(FS47FreeformSession::NightTarget))return true; // a night's happening's subject
  if(T.Key.Len()>SmallLen&&T.Key.StartsWith(FS47FreeformDirector::SmallPrefix))return true; // something for the enlarger
 }
 return false;
}
bool TripFound(const TArray<FS47AlbumShot>& Shots,double From,double To)
{
 if(!FMath::IsFinite(From)||!FMath::IsFinite(To)||From<0)return false;
 for(const FS47AlbumShot& S:Shots)if(FMath::IsFinite(S.Clock)&&S.Clock>=From-TripLeadS&&S.Clock<=To&&FrameFinds(S))return true;
 return false;
}
FString NarrowSlipWords(double Spread)
{
 return FString::Printf(TEXT("WORKED TIGHTER / THE LAST TWO TRIPS OUT CAME BACK WITH NOTHING, SO THE PLOTTER TOOK THIS ONE DOWN TO GIVE OR TAKE %.0f."),FMath::RoundToDouble(Spread));
}
FString NarrowRecordWords(double Spread)
{
 return FString::Printf(TEXT(" Worked tighter than the last ones, give or take %.0f: the last two trips out came back with nothing."),FMath::RoundToDouble(Spread));
}
FString NarrowSaid(){return TEXT(" OPS worked it tighter: the last two trips out came back with nothing.");}
FString MissToast(){return TEXT("BEARINGS / Two trips out with nothing to show. OPS will work the next bearing tighter.");}

// ---------------------------------------------------------------- (d)
int32 NightOfBlock(int32 Seed,int32 Night)
{
 if(Night<FromNight)return 0;
 const int32 Block=(Night-FromNight)/EveryNights;
 const int32 Pick=FMath::Clamp(int32(FS47NightRhythm::Roll(Seed,Block,0x44524f42u)*EveryNights),0,EveryNights-1);
 return FromNight+Block*EveryNights+Pick;
}
bool Tonight(int32 Seed,int32 Night){return Night>=FromNight&&NightOfBlock(Seed,Night)==Night;}
double CallHour(int32 Seed,int32 Night){return CallFrom+double(FS47NightRhythm::Roll(Seed,Night,0x44524f43u))*(CallTo-CallFrom);}
double BackOffset(double Age)
{
 if(!FMath::IsFinite(Age)||Age<=0)return BackM;
 if(Age>=BackS)return 0.;
 // two pulls: most of it in the first, a stop, then the last of it
 const double T=Age/BackS;
 const double First=FMath::SmoothStep(0.,.45,T)*.6,Second=FMath::SmoothStep(.6,1.,T)*.4;
 return FMath::Max(0.,BackM*(1.-First-Second));
}
bool Backing(double Age)
{
 if(!FMath::IsFinite(Age)||Age<0||Age>=BackS)return false;
 const double T=Age/BackS;
 return T<.45||T>=.6;
}
TArray<FString> CbLines(const FString& Place)
{
 return {FString::Printf(TEXT("Breaker one-nine. Somebody's got two lights sitting out past %s, low down, by a gate. Been backing and filling out there a good while."),*Place),
  TEXT("Can't make out a thing from the highway. Just the two lights.")};
}
FString DaleLine(const FString& Place)
{
 return FString::Printf(TEXT("A driver on nineteen says two lights have been sitting low out past %s, by a gate, backing and filling. He couldn't make out what."),*Place);
}
FString CallNote(const FString& Clock,const FString& Place)
{
 return FString::Printf(TEXT("At %s on the CB: two lights low by a gate out past %s, backing and filling a good while. The caller couldn't make out what."),*Clock,*Place);
}
FString Record(const FString& Clock,const FString& Place,bool bNear)
{
 return FString::Printf(TEXT("At %s out past %s: two lights low by a gate, backing slow, a few feet and a stop, then holding there."),*Clock,*Place)+(bNear?NearLine():FString());
}
FString NearLine(){return TEXT(" Close enough to make out: a pickup and a stock trailer, backed up to the gate. Nobody came over.");}
FString NowRow(const FString& Where){return FString::Printf(TEXT("CB / Two lights by a gate out there, called in on nineteen. Circled on your map, %s."),*Where);}
FString MapSaid(const FString& MapKey){return FString::Printf(TEXT("On your map: about where he said the two lights are (%s)."),*MapKey);}

// ---------------------------------------------------------------- self-test
bool SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 auto Check=[&](bool B,const FString& Name){bOk&=B;Lines.Add(FString(B?TEXT("PASS "):TEXT("FAIL "))+TEXT("PHOTO-LOOP: ")+Name);return B;};
 Check(Coherence()&&PayAtPickup()&&NarrowAfterMiss()&&DriveOut(),TEXT("s47.photo.Coherence, PayAtPickup, NarrowAfterMiss and DriveOut are 1 as shipped (Tom 22 Nov, A4 a-d)"));
 { // (a)
  TArray<TPair<FString,FVector2D>> T={{TEXT("freeform:strange.tall.n6"),FVector2D(.5,.5)},{LandmarkKey(TEXT("windmill")),FVector2D(.3,.6)}};
  const bool bWith=CoherentWith(T,TEXT("strange.tall.n6"),false)==TEXT("windmill");
  const bool bOther=CoherentWith(T,TEXT("strange.pale.n6"),false).IsEmpty(); // not that claim's frame
  const bool bTrip=CoherentWith(T,TEXT("strange.tall.n6"),true).IsEmpty()&&LandmarkIn(T,true).IsEmpty()&&LandmarkIn(T,false)==TEXT("windmill");
  TArray<TPair<FString,FVector2D>> Place={{TEXT("freeform:strange.place.n6.windmill"),FVector2D(.5,.5)},{LandmarkKey(TEXT("windmill")),FVector2D(.5,.5)}};
  TArray<TPair<FString,FVector2D>> Cab={{TEXT("freeform:strange.sabotage.n6.S03"),FVector2D(.5,.5)},{LandmarkKey(TEXT("array")),FVector2D(.5,.2)}};
  TArray<TPair<FString,FVector2D>> CabMill=Cab;CabMill.Add({LandmarkKey(TEXT("windmill")),FVector2D(.9,.5)});
  TArray<TPair<FString,FVector2D>> None={{TEXT("freeform:strange.tall.n6"),FVector2D(.5,.5)},{TEXT("freeform-place:windmill"),FVector2D(.5,.5)}};
  Check(bWith&&bOther&&bTrip&&CoherentWith(Place,TEXT("strange.place.n6.windmill"),false).IsEmpty()&&CoherentWith(Cab,TEXT("strange.sabotage.n6.S03"),false).IsEmpty()
   &&CoherentWith(CabMill,TEXT("strange.sabotage.n6.S03"),false)==TEXT("windmill")&&CoherentWith(None,TEXT("strange.tall.n6"),false).IsEmpty(),
   TEXT("(a) a frame pays for its landmark only with its own claim's subject in it; never a place's own photograph, a cabinet in the array for the array, a trip camera's frame, or a place merely named"));
  bool bWords=Landmarks().Num()==4;
  for(const FString& Mark:Landmarks())bWords&=!LandmarkWords(Mark).IsEmpty()&&SlipLine(Mark,CoherencePay).Contains(TEXT("$10"))&&ToastLine(Mark,CoherencePay).Contains(TEXT("outside the field allowance"))
   &&PrintLine(Mark).Contains(TEXT("in the frame"))&&ReceiptLine(Mark,CoherencePay).Contains(LandmarkWords(Mark))
   &&SlipBeforeLine(Mark).Contains(LandmarkWords(Mark))&&!SlipBeforeLine(Mark).Contains(TEXT("$"))&&ReceiptBeforeLine(Mark).Contains(LandmarkWords(Mark))&&!ReceiptBeforeLine(Mark).Contains(TEXT("$"));
  Check(bWords&&LandmarkWords(TEXT("tank")).IsEmpty()&&PrintLine(TEXT("tank")).IsEmpty()&&LandmarkKey(TEXT("array"))==TEXT("freeform-landmark:array"),TEXT("(a) four landmarks, each named on the slip, the toast, the print and the receipt"));
  FS47AlbumShot Mark;Mark.Id=TEXT("free1@80000");Mark.Url=TEXT("data:x");Mark.Targets.Add({LandmarkKey(TEXT("diner")),FVector2D(.5,.5)});
  Check(!Mark.HasSeenTarget()&&!FrameFinds(Mark),TEXT("(a) a landmark alone raises nothing of a print's worth and is no find"));
 }
 { // (b)
  Check(BenchPays()==(S47LoopDesk::On()||PayAtPickup())&&CounterLine(3,0,false).Contains(TEXT("OPS takes them"))&&!CounterLine(3,0,true).Contains(TEXT("OPS"))
   &&CounterLine(1,1,true).Contains(TEXT("paid over the counter"))&&CounterLine(4,2,true).Contains(TEXT("2 field photographs")),
   TEXT("(b) the bench pays with either setting; the counter says what it paid, and the old line with PayAtPickup 0"));
 }
 { // (c)
  const bool bLadder=Narrower(40,4)==20&&Narrower(20,4)==12&&Narrower(12,4)==7&&Narrower(7,4)==4&&Narrower(4,4)==4&&Narrower(18,4)==12;
  const bool bFloor=Narrower(30,CallFloor)==20&&Narrower(20,CallFloor)==15&&Narrower(15,CallFloor)==15&&Narrower(12,CallFloor)==12;
  Check(bLadder&&bFloor,TEXT("(c) one step down the branches' ladder, never under its floor (a called-in bearing never under 15), never wider"));
  FS47AlbumShot Thing;Thing.Id=TEXT("free2@90000");Thing.Url=TEXT("data:x");Thing.Clock=90000;Thing.Targets.Add({FString(FS47FreeformSession::NightTarget)+TEXT("driveout_rig"),FVector2D(.5,.5)});
  FS47AlbumShot Bare=Thing;Bare.Targets={{TEXT("freeform-read"),FVector2D(.5,.5)},{TEXT("freeform-place:windmill"),FVector2D(.5,.5)}};
  FS47AlbumShot Lost=Thing;Lost.bUnavailable=true;
  const TArray<FS47AlbumShot> Shots={Bare,Thing};
  Check(FrameFinds(Thing)&&!FrameFinds(Bare)&&!FrameFinds(Lost)&&TripFound(Shots,90000-100,91000)&&TripFound(Shots,90000+TripLeadS-1,91000)&&!TripFound(Shots,90000+TripLeadS+1,91000)
   &&!TripFound(Shots,85000,89000)&&!TripFound({Bare},80000,99999),TEXT("(c) a trip found something by a frame with something on it, taken from just before the circle to its end"));
  Check(MissesAfter(0,false)==1&&MissesAfter(1,false)==MissesToNarrow&&MissesAfter(MissesToNarrow,true)==0&&MissesAfter(MostMisses,false)==MostMisses,TEXT("(c) misses count up, a find clears them"));
  Check(NarrowSlipWords(12).Contains(TEXT("GIVE OR TAKE 12"))&&NarrowRecordWords(20).Contains(TEXT("give or take 20"))&&!MissToast().IsEmpty()&&!NarrowSaid().IsEmpty(),TEXT("(c) the slip, the record and the toast say it"));
  // the bearings: no misses in a new game or an older save; two kept through a save; the called-in circle kept as one
  FS47Places Fresh(nullptr);Fresh.Begin(nullptr);
  const S47J::FObj Saved=S47J::New();S47J::Set(Saved,TEXT("misses"),2);
  FS47Places Two(nullptr);Two.Begin(Saved);
  FS47Places Back(nullptr);Back.Begin(Two.Save());
  Check(Fresh.Misses()==0&&!Fresh.NarrowDue()&&Two.Misses()==2&&Two.NarrowDue()==NarrowAfterMiss()&&Back.Misses()==2,TEXT("(c) an older save has no misses; the misses are kept through a save"));
  Two.NarrowSpent(TEXT("test"));
  Check(Two.Misses()==0&&!Two.NarrowDue(),TEXT("(c) the narrower bearing given, the misses are spent"));
  FS47Places Call(nullptr);Call.Begin(nullptr);
  const bool bMade=Call.CallCircle(TEXT("windmill"),170,720,23*3600.,3,Narrower(30,CallFloor),8,.4f,LiveS);
  const bool bOnce=!Call.CallCircle(TEXT("windmill"),170,720,23.5*3600.,3,30,8,.4f,LiveS);
  FS47Places Kept(nullptr);Kept.Begin(Call.Save());
  const FS47Places::FBearing* B=Kept.Bearings().Num()==1?&Kept.Bearings()[0]:nullptr;
  Check(bMade&&bOnce&&B&&B->Why==FS47Places::NoteCall&&B->bTo&&B->bRing&&FMath::IsNearlyEqual(B->Spread,20.)&&B->Until>B->Clock&&Kept.HasNote(FS47Places::NoteCall,3)
   &&FS47Places::NoteRow(*B).StartsWith(TEXT("CB / "))&&FMath::Abs(FMath::FindDeltaAngleDegrees(B->Az,FS47Places::AzimuthOf(B->FromX,B->FromZ,170,720)))>=5-1e-6,
   TEXT("(c, d) a called-in circle: once a day, kept through a save as a call, off the true line, its NOW row the CB's"));
  FS47Places::FBearing Trip;Trip.Clock=1000;Trip.Until=50000;Trip.VisitAt=2000;
  Check(!FS47Places::TripOver(Trip,2000+TripLeadS-1,true)&&FS47Places::TripOver(Trip,2000+TripLeadS+1,true)&&!FS47Places::TripOver(Trip,2000+3600,false)&&FS47Places::TripOver(Trip,2000+TripWindowS,false)
   &&FS47Places::TripOver(Trip,50000,false),TEXT("(c) a trip is over back at SARO, at the end of its window, or when its slip goes cold"));
 }
 { // (d)
  bool bOne=true,bFrom=true,bHour=true,bSame=true;
  for(int32 Seed=1;Seed<=40;++Seed)
  {
   for(int32 N=1;N<FromNight;++N)bFrom&=!Tonight(Seed,N)&&NightOfBlock(Seed,N)==0;
   for(int32 Block=0;Block<10;++Block)
   {
    int32 In=0;for(int32 K=0;K<EveryNights;++K){const int32 N=FromNight+Block*EveryNights+K;In+=Tonight(Seed,N)?1:0;bSame&=Tonight(Seed,N)==Tonight(Seed,N);}
    bOne&=In==1;
   }
   for(int32 N=FromNight;N<45;++N){const double H=CallHour(Seed,N);bHour&=H>=CallFrom&&H<CallTo&&H<CallLast;}
  }
  Check(bOne&&bFrom&&bHour&&bSame,TEXT("(d) one night in each four from night 3, none before, the same every time it is asked, the call between 22:00 and 00:30"));
  bool bMono=BackOffset(0)==BackM&&BackOffset(BackS)==0&&BackOffset(-1)==BackM;double Was=BackM;
  for(double A=0;A<=BackS;A+=.5){const double O=BackOffset(A);bMono&=O<=Was+1e-9&&O>=0;Was=O;}
  Check(bMono&&Backing(1)&&!Backing(BackS*.5)&&Backing(BackS*.8)&&!Backing(BackS+1),TEXT("(d) it backs the last metres to the gate in two pulls with a stop between, never forward"));
  const FString All=FString::Join(CbLines(TEXT("the windmill")),TEXT(" "))+DaleLine(TEXT("the windmill"))+CallNote(TEXT("23:10"),TEXT("the windmill"))+Record(TEXT("23:40"),TEXT("the windmill"),true)+NowRow(TEXT("a mile north of SARO"))+MapSaid(TEXT("M"));
  const FString Low=All.ToLower();
  Check(!Low.Contains(TEXT("47"))&&!Low.Contains(TEXT("taken"))&&!Low.Contains(TEXT("alien"))&&!Low.Contains(TEXT("ufo"))&&!Low.Contains(TEXT("nobody in it"))&&All.Contains(TEXT("the windmill"))
   &&Record(TEXT("23:40"),TEXT("x"),false).EndsWith(TEXT("holding there."))&&Record(TEXT("23:40"),TEXT("x"),true).EndsWith(NearLine())&&FString(RecordKey)!=FString(CallKey).Left(FCString::Strlen(RecordKey)),
   TEXT("(d) its words name the place and explain nothing; the far record is the lights only, the near one what was made out; the call's note is no night record"));
 }
 return bOk;
}
}
