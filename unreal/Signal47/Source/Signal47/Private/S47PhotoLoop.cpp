#include "S47PhotoLoop.h"
#include "S47Album.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47LoopDesk.h"
#include "S47NightRhythm.h"
#include "S47Places.h"
#include "S47Json.h"
#include "S47Attention.h"
#include "S47Dossier.h"
#include "S47FarmSite.h"
#include "S47LoopLedger.h"
#include "S47Main.h"
#include "S47SkyVisitors.h"
#include "S47OrbPhoto.h"
#include "S47PhotoOwn.h"
#include "S47CameraKit.h"
#include "S47Three.h"
#include "HAL/IConsoleManager.h"
#include <limits>

// PHOTO-LOOP-20261122 (S47PhotoLoop.h): the four settings and the pure rules behind them. The world's side is where each was woven in:
// the album's subjects and the Director's frame test (the landmarks), RegisterPhotoClaim and RegisterFieldRecord (the coherence pay),
// FS47FreeformSession::RegisterOnPrint (the bench and the film counter), FS47Places (the trips and the narrower bearing) and
// S47DriveOut.cpp (the harmless drive-out).

namespace
{
 TAutoConsoleVariable<int32> CvCoherence(TEXT("s47.photo.Coherence"),1,TEXT("Photographs: 1 a frame that shows its subject and a known landmark (the dish array from out on the land, the Baca windmill, the trailer park's water tower, the Mesa Diner's sign) pays $10 more outside the field allowance, said on the slip and the print; 0 as before."));
 TAutoConsoleVariable<int32> CvPayAtPickup(TEXT("s47.photo.PayAtPickup"),1,TEXT("Photographs: 1 a print's claims and its night's field record are registered and paid as it is picked up (SARO's wet bench, the Caliche film counter); OPS files what is left. 0 as before (the bench only with s47.loop.Desk, the counter never)."));
 TAutoConsoleVariable<int32> CvNarrowAfterMiss(TEXT("s47.photo.NarrowAfterMiss"),1,TEXT("Bearings: 1 after two trips into a circle that brought nothing back, the next bearing given is a step narrower (a called-in one never under 15 degrees), and the slip says so; 0 as before."));
 TAutoConsoleVariable<int32> CvPhotoGrade(TEXT("s47.photo.Grade"),1,TEXT("Photographs (PHOTO-GRADE-20261124): 1 each frame with a recorded subject is graded at the shutter (near, centred, watching, coming at the last moment, a landmark with it, a still hand) and the grade, FAINT, FAIR, CLEAR or CLOSE, is on the back of the developed print; it multiplies the claim's pay (x0.75 to x1.6) and Dr. Ward reads it. 0 no grade, as before."));
 double GPhotoHand=0; // the hand at the shutter, smoothed (NoteHand)
 TAutoConsoleVariable<int32> CvUnseenGrade(TEXT("s47.photo.UnseenGrade"),1,TEXT("Photographs (PHOTO-SNEAK-20261130): 1 a frame of a subject within 30 m that was not watching or coming grades 2 points higher, and watching counts 0 and coming 1: the close frame nobody noticed grades best; 0 the grade's points as before."));
 TAutoConsoleVariable<int32> CvFlashClose(TEXT("s47.photo.FlashClose"),1,TEXT("Photographs (PHOTO-SNEAK-20261130): 1 a flash frame of a subject within the flash's 16 m grades at least CLOSE (the flash still gives the player away and starts the hunt); 0 as before."));
 TAutoConsoleVariable<int32> CvCattleRig2(TEXT("s47.events.CattleRig2"),1,TEXT("PLAY-1126-08: 1 the drive-out's rig is a real pickup (the 1966 C10) and the farm's stock trailer, a driver at the wheel in his cab lamp, cattle heard and kicking in the trailer, the engine idling; it waits until the player is near with it in sight (260 m) or close (60 m) and then backs 14 m in two pulls over 48 s, the reverse lamps lit until 20 s after; 0 the old rig of basic shapes, backing from 700 m as before."));
 // FELT-0212 (S47PhotoLoop.h (f)): the camera felt as it is used
 TAutoConsoleVariable<int32> CvLiveFocus(TEXT("s47.photo.LiveFocus"),1,TEXT("FELT-0212: 1 the Freeform viewfinder reads the subject live: a split-image rangefinder patch closing in steps at 70, 30 and 12 m, a STEADY needle settling as the frame is held, a light meter needle twitching with what is out there and how much they mind you (slammed to the pin with a knock when that jumps), a faint rising tone, the roll's frame counter in the corner; 0 the fixed ROUTINE REFERENCE line as before."));
 TAutoConsoleVariable<int32> CvHoldSteady(TEXT("s47.photo.HoldSteady"),1,TEXT("FELT-0212: 1 a frame held still on its subject for 1.5 s or more grades one point higher (the STEADY needle on its mark); 0 the grade's points as before."));
 TAutoConsoleVariable<int32> CvShutterFeel(TEXT("s47.photo.ShutterFeel"),1,TEXT("FELT-0212: 1 the shutter tells a frame that caught something (its words, a short white hold, the film wound twice, a heartbeat; more for a hot frame) from an empty or black one (its words, a dead click); the grade is still only on the print; 0 as before."));
 // HORROR-SETS-20261202 (the horror critique, 7 and 8)
 TAutoConsoleVariable<int32> CvShutterQuietCaught(TEXT("s47.photo.ShutterQuietCaught"),1,TEXT("HORROR-SETS-20261202: 1 a frame that caught something but was not watched being taken gets only the film wound on twice at the shutter (no 'Something in the frame.', no IN FRAME stamp, no white hold, no heartbeat): whether anything is on it waits for the darkroom; a hot frame keeps its heartbeat and HOT FRAME; 0 as FELT-0212."));
 TAutoConsoleVariable<int32> CvMeterLies(TEXT("s47.photo.MeterLies"),1,TEXT("HORROR-SETS-20261202: 1 the viewfinder's light meter wanders 15% either way of what it reads and now and then twitches up with nothing behind it (about one window in four, seeded by the night); the slam to the pin is still only the real thing; 0 the reading as it is."));
 constexpr uint32 SaltJitter=0x4d4a4954u,SaltFalse=0x4d46414cu,SaltWhen=0x4d57484eu;
 double GPhotoSteady=0; // FELT-0212: how long the frame has been held still on a subject (NoteSteady)
 double GPhotoTurn=0;   // FELT-0212: how fast the view turns with the camera up (NoteTurn)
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
bool CattleRig2(){return CvCattleRig2.GetValueOnAnyThread()!=0;}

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
bool BenchPays(){return BenchPaysFor(S47LoopDesk::On(),PayAtPickup(),S47PhotoOwn::PayAtOps());}
// PAY-AT-OPS-20261127 (S47PhotoLoop.h): the OPS PC's PHOTO PAY
FFiledPlan PlanFiled(const TArray<FFiled>& Filed,int32 Left)
{
 FFiledPlan P;
 TSet<FString> Seen;
 for(const FFiled& F:Filed)
 {
  if(F.bPaid||F.Key.IsEmpty()||Seen.Contains(F.Key))continue;
  Seen.Add(F.Key);
  if(Left>0&&P.Owed>=Left){++P.Deferred;continue;}
  P.Keys.Add(F.Key);
  P.Owed+=FMath::Max(0,F.Owed);
 }
 return P;
}
FString FiledRow(const FString& Frame,const FString& Shows,int32 Owed)
{
 return FString::Printf(TEXT("%s / %s / up to $%d"),*Frame,*Shows.Left(48),FMath::Max(0,Owed));
}
FString FiledSum(const FFiledPlan& Plan,int32 Left,int32 Cap)
{
 const int32 Num=Plan.Keys.Num();
 if(Num==0)return FString::Printf(TEXT("Nothing filed. Develop prints at the wet bench; the OPS PC registers them. Allowance $%d of $%d left this week."),FMath::Max(0,Left),Cap);
 const FString N=Num==1?FString(TEXT("1 print ready to register.")):FString::Printf(TEXT("%d prints ready to register."),Num);
 return Left<=0?N+TEXT(" $0 remains in this week's field allowance. The prints can still go on record.")
  :N+FString::Printf(TEXT(" Allowance $%d of $%d left this week."),Left,Cap)
    +(Plan.Deferred>0?FString::Printf(TEXT(" %d held for next week's allowance."),Plan.Deferred):FString());
}
FString CounterOpsTail(){return TEXT(" File them for pay at the OPS PC.");}
FString RegistrationLine(const FString& Name,int32 Allowance,const FString& Detail,const FString& Standing)
{
 FString Line=FString::Printf(TEXT("%s registered. Field allowance: $%d."),*Name,Allowance);
 if(!Detail.IsEmpty())Line+=TEXT(" ")+Detail;
 if(!Standing.IsEmpty())Line+=TEXT(" ")+Standing;
 return Line;
}
FString ReceiptCreditLine(int32 Cash,int32 DebtPaid)
{
 const FString Held=DebtPaid>0?FString::Printf(TEXT(" Of that, $%d went to supply credit."),DebtPaid):FString();
 return FString::Printf(TEXT("\nTotal credited: $%d."),Cash+DebtPaid)+Held;
}
FString NothingFiledLine(){return TEXT("OPS: No prints registered. Check each frame below.");}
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
double BackOffsetFor(double Age,double Secs,double Metres)
{
 if(!FMath::IsFinite(Age)||Age<=0||!(Secs>0))return Metres;
 if(Age>=Secs)return 0.;
 // two pulls: most of it in the first, a stop, then the last of it
 const double T=Age/Secs;
 const double First=FMath::SmoothStep(0.,.45,T)*.6,Second=FMath::SmoothStep(.6,1.,T)*.4;
 return FMath::Max(0.,Metres*(1.-First-Second));
}
bool BackingFor(double Age,double Secs)
{
 if(!FMath::IsFinite(Age)||Age<0||!(Secs>0)||Age>=Secs)return false;
 const double T=Age/Secs;
 return T<.45||T>=.6;
}
double BackOffset(double Age){return BackOffsetFor(Age,BackS,BackM);}
bool Backing(double Age){return BackingFor(Age,BackS);}
bool BackStarts(bool bRig2,double Away,bool bSight,double NearFor)
{
 if(!FMath::IsFinite(Away)||Away<0)return false;
 if(!bRig2)return Away<ApproachM;
 return Away<Rig2CloseM||(Away<Rig2StartM&&(bSight||(FMath::IsFinite(NearFor)&&NearFor>=Rig2WaitS)));
}
bool ReverseLit(double Age){return FMath::IsFinite(Age)&&Age>=0&&Age<Rig2BackS+Rig2HoldS;}
bool Jolt(double WasAge,double Age,double Secs)
{
 if(!FMath::IsFinite(WasAge)||!FMath::IsFinite(Age)||!(Secs>0)||Age<=WasAge)return false;
 for(const double T:{0.,.45,.6,1.}){const double At=T*Secs;if(WasAge<At&&Age>=At)return true;}
 return false;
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
// ---------------------------------------------------------------- (e) PHOTO-GRADE-20261124
bool Grade(){return CvPhotoGrade.GetValueOnAnyThread()!=0;}
bool UnseenGrade(){return CvUnseenGrade.GetValueOnAnyThread()!=0;}
bool FlashClose(){return CvFlashClose.GetValueOnAnyThread()!=0;}
bool Unseen(const FGradeIn& In){return !In.bWatching&&!In.bComing&&In.DistM>=0&&FMath::IsFinite(In.DistM)&&In.DistM<=NearM&&In.Size>=SmallSize;}
int32 GradePoints(const FGradeIn& In){return GradePointsFor(In,UnseenGrade(),HoldSteady());}
int32 FlashGradeFor(int32 G,bool bFlash,double DistM,bool bRule)
{
 if(!bRule||!bFlash||G<GradeFaint||!(DistM>=0)||!FMath::IsFinite(DistM)||DistM>S47CameraKit::FlashLightM)return G;
 return FMath::Max(G,GradeClose);
}
int32 GradePointsFor(const FGradeIn& In,bool bUnseenRule,bool bSteadyRule)
{
 int32 Near=0;
 if(In.DistM>=0&&FMath::IsFinite(In.DistM))Near=In.DistM<=CloseM?3:In.DistM<=NearM?2:In.DistM<=FarM?1:0;
 else{const double Q=FMath::IsFinite(In.Size)?In.Size:0.;Near=Q>=.30?3:Q>=.15?2:Q>=.06?1:0;}
 if(!(In.Size>=SmallSize))Near=FMath::Min(Near,1); // a speck is a speck however near
 const double Off=FMath::Sqrt(FMath::Square((In.Centre.X-.5)*1.6)+FMath::Square(In.Centre.Y-.5));
 int32 P=Near+(FMath::IsFinite(Off)&&Off<=CentredOff?1:0)+(In.bLandmark?1:0);
 if(bUnseenRule)P+=(In.bComing?1:0)+(Unseen(In)?UnseenPoints:0); // PHOTO-SNEAK-20261130: near and unnoticed is the best frame
 else P+=(In.bWatching?1:0)+(In.bComing?2:0);
 const double Hand=FMath::IsFinite(In.HandSpeed)?In.HandSpeed:0.;
 P-=Hand>RunHand?2:Hand>WalkHand?1:0;
 if(bSteadyRule&&SteadyEarned(In.SteadyFor)&&Hand<=SteadyHand&&FMath::IsFinite(In.TurnRate)&&In.TurnRate<=SteadyTurnDeg)P+=SteadyPoints; // FELT-0212 (s47.photo.HoldSteady): held still on it
 return P;
}
int32 GradeFromPoints(int32 Points){return Points>=6?GradeClose:Points>=4?GradeClear:Points>=2?GradeFair:GradeFaint;}
FString GradeWord(int32 G)
{
 switch(G){case GradeFaint:return TEXT("FAINT");case GradeFair:return TEXT("FAIR");case GradeClear:return TEXT("CLEAR");case GradeClose:return TEXT("CLOSE");default:return FString();}
}
double GradeFactor(int32 G){return G==GradeFaint?.75:G==GradeClear?1.25:G==GradeClose?1.6:1.;}
int32 GradedPay(int32 Reward,int32 G){return Reward<=0?Reward:FMath::Max(1,FMath::RoundToInt(Reward*GradeFactor(G)));}
FString GradeBackLine(int32 G)
{
 switch(G)
 {
 case GradeFaint:return TEXT("On the back, in grease pencil: FAINT. Far off, soft, or off to one side.");
 case GradeFair:return TEXT("On the back, in grease pencil: FAIR. It is there and it can be read.");
 case GradeClear:return TEXT("On the back, in grease pencil: CLEAR. Near enough, held still, square in the frame.");
 case GradeClose:return UnseenGrade()?TEXT("On the back, in grease pencil: CLOSE. Shot near, every line of it plain."):TEXT("On the back, in grease pencil: CLOSE. Shot near, and at the last moment.");
 default:return FString();
 }
}
FString GradeSlipLine(int32 G,int32 Base,int32 Paid)
{
 if(G<0||Paid==Base)return FString();
 return FString::Printf(TEXT("graded %s on the back: $%d for $%d"),*GradeWord(G),Paid,Base);
}
void NoteHand(double V){if(FMath::IsFinite(V)&&V>=0)GPhotoHand=FMath::Min(V,20.);}
double HandSpeed(){return GPhotoHand;}
void NoteSteady(double V){GPhotoSteady=FMath::IsFinite(V)&&V>0?FMath::Min(V,600.):0.;}
double SteadyNow(){return GPhotoSteady;}
void NoteTurn(double V){GPhotoTurn=FMath::IsFinite(V)&&V>0?FMath::Min(V,720.):0.;}
double TurnNow(){return GPhotoTurn;}
void JudgeFrame(const US47Main* M,FGradeIn& In,const TOptional<FVector>& At)
{
 In.HandSpeed=HandSpeed();In.SteadyFor=SteadyNow();In.TurnRate=TurnNow();
 if(!M||!M->Freeform)return;
 const FS47FreeformSession& F=*M->Freeform;
 In.bWatching=F.Attention&&S47LoopLedger::HotFrame(F.Attention->Score());
 if(const FS47FarmSite* Site=F.FarmSite.Get())
 {
  // the body out at a visit, when it is the subject (or the subject is not placed): what it knows of the player, and whether it comes
  const TOptional<FVector> Eye=Site->VisitBodyEye();
  const bool bIt=Eye&&(!At||FVector::Dist(*Eye,*At)<=3.);
  if(bIt)
  {
   const FS47FieldChase& C=Site->FieldChase();
   In.bWatching|=C.Alert();
   In.bComing=Site->VisitBodyComing()||(C.Phase()==FS47FieldChase::EPhase::Hunt&&C.SeenNow());
  }
 }
 // ORB-PHOTO-20261125: the light over the land when it is the subject: coming at the player (fleeing or going up is not coming)
 if(S47OrbPhoto::On()&&M->SkyVisitors&&At)
 {
  FVector Orb;bool bOrbComing=false;double OrbStart=0;
  if(M->SkyVisitors->AwayPhoto(Orb,bOrbComing,OrbStart)&&FVector::Dist(Orb,*At)<=3.)In.bComing|=bOrbComing;
 }
}
int32 ShutterGrade(const FGradeIn& In,bool bFlash){return FlashGradeFor(GradeOf(In),bFlash,In.DistM,FlashClose());}
int32 GradeNow(US47Main* M,const FS47AlbumShot& Shot,double Quality,const FBox2D& Region,const TOptional<FVector>& At)
{
 if(!Grade()||!M||!M->Freeform||Quality<.025||!FMath::IsFinite(Quality))return GradeNone;
 if(Shot.Id.StartsWith(TEXT("trail"))||Shot.Id.StartsWith(TEXT("trip")))return GradeNone; // nobody's hand framed it
 FGradeIn In;In.Size=Quality;
 if(Region.bIsValid)In.Centre=Region.GetCenter();
 if(At&&Shot.Pose.IsSet())In.DistM=FVector::Dist(Shot.Pose->Eye,*At);
 In.bLandmark=!LandmarkIn(Shot.Targets,false).IsEmpty();
 JudgeFrame(M,In,At); // FELT-0212: the same judging as the live finder's
 const int32 Graded=GradeOf(In);
 // PHOTO-SNEAK-20261130 (s47.photo.FlashClose): the flash on a subject within its reach is a CLOSE frame (the hunt it starts is the price)
 const int32 G=ShutterGrade(In,Shot.bFlash);
 UE_LOG(LogTemp,Display,TEXT("S47: photo grade %s for %s: size %.3f, %.1f m, centre %.2f %.2f, watching %d, coming %d, unseen %d, landmark %d, hand %.1f m/s, steady %.1f s, flash %d%s"),*GradeWord(G),*Shot.Id,In.Size,In.DistM,In.Centre.X,In.Centre.Y,In.bWatching?1:0,In.bComing?1:0,UnseenGrade()&&Unseen(In)?1:0,In.bLandmark?1:0,In.HandSpeed,In.SteadyFor,Shot.bFlash?1:0,G!=Graded?TEXT(" (raised by the flash)"):TEXT(""));
 return G;
}

// ---------------------------------------------------------------- (f) FELT-0212
bool LiveFocus(){return CvLiveFocus.GetValueOnAnyThread()!=0;}
bool HoldSteady(){return CvHoldSteady.GetValueOnAnyThread()!=0;}
bool ShutterFeel(){return CvShutterFeel.GetValueOnAnyThread()!=0;}
int32 BandOf(const FGradeIn& In)
{
 // the same nearness GradePointsFor counts (a speck is never nearer than the farthest band)
 int32 Near=0;
 if(In.DistM>=0&&FMath::IsFinite(In.DistM))Near=In.DistM<=CloseM?3:In.DistM<=NearM?2:In.DistM<=FarM?1:0;
 else{const double Q=FMath::IsFinite(In.Size)?In.Size:0.;Near=Q>=.30?3:Q>=.15?2:Q>=.06?1:0;}
 if(!(In.Size>=SmallSize))Near=FMath::Min(Near,1);
 return Near;
}
double SplitFor(int32 Band){return Band>=3?0.:Band==2?.28:Band==1?.6:1.;}
double PriceOf(double OmenLevel,double Attention)
{
 const double O=FMath::IsFinite(OmenLevel)?FMath::Clamp(OmenLevel,0.,1.):0.;
 const double A=FMath::IsFinite(Attention)?FMath::Clamp(Attention/75.,0.,1.):0.; // FS47Attention::VisitAt
 return FMath::Max(O,A);
}
FPreview PreviewIn(const FGradeIn& In,bool bSubject,double Price)
{
 FPreview P;
 P.Price=FMath::IsFinite(Price)?FMath::Clamp(Price,0.,1.):0.;
 P.bSubject=bSubject;
 if(!bSubject)return P;
 P.Band=BandOf(In);P.Split=SplitFor(P.Band);
 P.Points=GradePoints(In);P.Grade=GradeOf(In);
 const double Hand=FMath::IsFinite(In.HandSpeed)?In.HandSpeed:0.;
 P.Steady01=Hand>SteadyHand||!FMath::IsFinite(In.SteadyFor)?0.:FMath::Clamp(In.SteadyFor/SteadyHoldS,0.,1.);
 P.bSteady=Hand<=SteadyHand&&SteadyEarned(In.SteadyFor);
 return P;
}
bool ShutterQuietCaught(){return CvShutterQuietCaught.GetValueOnAnyThread()!=0;}
FShutterFeel FeelOf(EShot Shot,bool bHot,int32 G,bool bNight){return FeelOfFor(Shot,bHot,G,bNight,ShutterQuietCaught());}
FShutterFeel FeelOfFor(EShot Shot,bool bHot,int32 G,bool bNight,bool bQuietCaught)
{
 FShutterFeel F;
 switch(Shot)
 {
 case EShot::Caught:
  // HORROR-SETS-20261202 (s47.photo.ShutterQuietCaught): not watched, only the double wind-on; the darkroom tells the rest
  if(bQuietCaught&&!bHot){F.Clicks=2;break;}
  F.Stamp=bHot?TEXT("HOT FRAME"):TEXT("IN FRAME");F.bWhite=true;F.Hold=bHot?.5:G>=GradeClear?.46:.4;F.Clicks=2;
  F.Beats=bHot?2:1;
  break;
 case EShot::Kept:F.Stamp=TEXT("ON FILE");F.Clicks=2;break;
 // SHUTTER-QUIET-20261120 (kept, review of FELT-0212): nothing said or stamped; only the dead click tells it
 case EShot::Dark:case EShot::Speck:case EShot::Empty:F.bDead=true;break;
 default:break; // Unknown: the plain shutter
 }
 (void)bNight;
 if(Shot==EShot::Caught)F.Line=FeltShutterLineFor(Shot,bHot,bQuietCaught);
 return F;
}
double SteadyStep(double SteadyFor,double Dt,bool bStill,double TurnRate)
{
 if(!FMath::IsFinite(SteadyFor)||SteadyFor<0)SteadyFor=0;
 if(!FMath::IsFinite(TurnRate)||TurnRate>SteadyTurnDeg)return 0.; // re-aimed: earned again from nothing
 const double Step=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,SteadyStepS):0.;
 return bStill?FMath::Min(SteadyFor+Step,SteadyMostS):FMath::Max(0.,SteadyFor-Step*4.);
}
FString FeltShutterLine(EShot Shot,bool bHot){return FeltShutterLineFor(Shot,bHot,ShutterQuietCaught());}
FString FeltShutterLineFor(EShot Shot,bool bHot,bool bQuietCaught)
{
 if(Shot!=EShot::Caught)return FString();
 // HORROR-SETS-20261202: the plain words every frame gets (S47PhotoOwn::ShutterLine's late title), so nothing tells it from an empty one
 if(bQuietCaught&&!bHot)return S47PhotoOwn::ShutterLine(0,true);
 return FString(TEXT("Photo exposed. Something in the frame."))+(bHot?S47LoopLedger::HotShutterTail():FString()); // LOOP-LEDGER's own tail
}

bool MeterLies(){return CvMeterLies.GetValueOnAnyThread()!=0;}
bool FalseTwitchAt(double T,int32 Seed)
{
 if(!FMath::IsFinite(T)||T<0)return false;
 const int32 Slot=int32(FMath::Min(FMath::FloorToDouble(T/FalseSlotS),2.e9));
 if(FS47NightRhythm::Roll(Seed,Slot,SaltFalse)>=float(FalseOdds))return false;
 const double Start=double(Slot)*FalseSlotS+(FalseSlotS-FalseTwitchS)*double(FS47NightRhythm::Roll(Seed,Slot,SaltWhen));
 return T>=Start&&T<Start+FalseTwitchS;
}
double MeterReading(double Price,double T,int32 Seed,bool bLies)
{
 const double P=FMath::IsFinite(Price)?FMath::Clamp(Price,0.,1.):0.;
 if(!bLies||!FMath::IsFinite(T)||T<0)return P;
 // the slow wander: a seeded value each MeterJitterS, eased from one to the next
 const double S=FMath::Min(T/MeterJitterS,2.e9);
 const int32 K=int32(FMath::FloorToDouble(S));
 const double Fr=S-double(K),E=Fr*Fr*(3.-2.*Fr);
 const double J=FMath::Lerp(double(FS47NightRhythm::Roll(Seed,K,SaltJitter))*2.-1.,double(FS47NightRhythm::Roll(Seed,K+1,SaltJitter))*2.-1.,E);
 double R=P*(1.+MeterJitter*J);
 // the false twitch: up and back in FalseTwitchS, nothing behind it
 if(FalseTwitchAt(T,Seed))
 {
  const int32 Slot=int32(FMath::FloorToDouble(T/FalseSlotS));
  const double Start=double(Slot)*FalseSlotS+(FalseSlotS-FalseTwitchS)*double(FS47NightRhythm::Roll(Seed,Slot,SaltWhen));
  R+=FalseKick*FMath::Sin(PI*FMath::Clamp((T-Start)/FalseTwitchS,0.,1.));
 }
 return FMath::Clamp(R,0.,1.);
}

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
  Check(BenchPays()==BenchPaysFor(S47LoopDesk::On(),PayAtPickup(),S47PhotoOwn::PayAtOps())&&CounterLine(3,0,false).Contains(TEXT("OPS takes them"))&&!CounterLine(3,0,true).Contains(TEXT("OPS"))
   &&CounterLine(1,1,true).Contains(TEXT("paid over the counter"))&&CounterLine(4,2,true).Contains(TEXT("2 field photographs")),
   TEXT("(b) the bench pays with either setting; the counter says what it paid, and the old line with PayAtPickup 0"));
 }
 { // PAY-AT-OPS-20261127 (s47.econ.PayAtOps)
  Check(!S47PhotoOwn::PayAtOps()||(!BenchPays()&&!S47PhotoOwn::PayAtBench()),TEXT("PAY-AT-OPS: with s47.econ.PayAtOps 1 the wet bench pays nothing (and every line that said so says the OPS PC)"));
  bool bOld=true,bNone=true;
  for(int32 D=0;D<2;++D)for(int32 P=0;P<2;++P){bOld&=BenchPaysFor(D!=0,P!=0,false)==(D!=0||P!=0)&&CounterPaysFor(P!=0,false)==(P!=0);bNone&=!BenchPaysFor(D!=0,P!=0,true)&&!CounterPaysFor(P!=0,true);}
  Check(bOld&&bNone,TEXT("PAY-AT-OPS: with it at 1 neither the bench nor the film counter pays, whatever s47.loop.Desk and PayAtPickup say; at 0 the old rule exactly"));
  const TArray<FFiled> Filed={{TEXT("strange.tall.n3"),26,false},{TEXT("strange.sky.n3"),20,true},{TEXT("album7"),8,false},{TEXT("strange.tall.n3"),26,false}};
  const FFiledPlan Once=PlanFiled(Filed,60),Capped=PlanFiled(Filed,10),Spent=PlanFiled(Filed,0);
  TArray<FFiled> After=Filed;for(FFiled& F:After)F.bPaid|=Once.Keys.Contains(F.Key);
  const FFiledPlan Again=PlanFiled(After,60);
  const FString Filled=FiledSum(Spent,0,60);
  const FString Note=RegistrationLine(TEXT("Field photograph"),0,FString(),TEXT("Dr. Ward's file on the station is the better for it."));
  Check(Once.Keys.Num()==2&&Once.Keys[0]==TEXT("strange.tall.n3")&&Once.Keys[1]==TEXT("album7")&&Once.Owed==34
   &&Capped.Keys.Num()==1&&Capped.Deferred==1&&Spent.Keys==Once.Keys&&Again.Keys.IsEmpty()&&Again.Owed==0&&Filled.Contains(TEXT("2 prints ready to register"))&&Filled.Contains(TEXT("$0 remains"))
   &&Note.Contains(TEXT("registered. Field allowance: $0."))&&Note.Contains(TEXT("Dr. Ward's file")),
   TEXT("PAY-AT-OPS: an exhausted allowance still registers each eligible original once, and its receipt can show $0 alongside Ward credit"));
  bool bWords=true;
  for(const FString& L:{FiledRow(TEXT("F03"),TEXT("tall figure"),26),FiledSum(Once,60,60),Filled,NothingFiledLine(),FiledSum(Again,60,60),CounterOpsTail(),S47PhotoOwn::ShutterLine(26,false),S47PhotoOwn::ShutterLine(26,true),S47PhotoOwn::CollectLine(TEXT("tall figure"),26),FString(S47PhotoOwn::FirstArmLine(false)),FString(S47PhotoOwn::FlashBlurb(false))})
   bWords&=!L.Contains(TEXT("taken"),ESearchCase::IgnoreCase)&&!L.Contains(TEXT("bench pays"))&&!L.Contains(TEXT("pays there"));
  if(S47PhotoOwn::PayAtOps())Check(bWords&&S47PhotoOwn::CollectLine(TEXT("tall figure"),26).Contains(TEXT("OPS PC"))&&S47PhotoOwn::ShutterLine(26,false).Contains(TEXT("OPS PC"))&&FiledRow(TEXT("F03"),TEXT("tall figure"),26)==TEXT("F03 / tall figure / up to $26"),
   TEXT("PAY-AT-OPS: the lines say the OPS PC pays, never the bench, and none says \"taken\""));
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
  { // PLAY-1126-08 (s47.events.CattleRig2): it waits for the player, and backs long enough to be watched
   double NotANumber=-1;NotANumber=FMath::Sqrt(NotANumber);
   Check(!BackStarts(true,ApproachM-1,false)&&!BackStarts(true,Rig2StartM-1,false)&&BackStarts(true,Rig2StartM-1,true)&&!BackStarts(true,Rig2StartM+1,true)
    &&BackStarts(true,Rig2CloseM-1,false)&&!BackStarts(true,-1,true)&&!BackStarts(true,NotANumber,true)&&BackStarts(false,ApproachM-1,false)&&!BackStarts(false,ApproachM+1,true),
    TEXT("(d2) the new rig starts backing only near with it in sight, or close whatever way the player looks; never from an unknown distance; the old one from 700 m as before"));
   Check(BackStarts(true,59.,false)&&!BackStarts(true,61.,false)&&BackStarts(true,59.,false,0)&&!BackStarts(true,200.,false,Rig2WaitS-1)&&BackStarts(true,200.,false,Rig2WaitS)
    &&!BackStarts(true,Rig2StartM+1,false,Rig2WaitS*10)&&!BackStarts(true,200.,false,NotANumber)&&BackStarts(false,200.,false,0)&&Rig2WaitS>=240&&Rig2WaitS<=420,
    TEXT("(d2) within 60 m it starts unseen; a player near it for five minutes without ever seeing it sets it going too, never from further than 260 m"));
   bool bMono2=BackOffsetFor(0,Rig2BackS,Rig2BackM)==Rig2BackM&&BackOffsetFor(Rig2BackS,Rig2BackS,Rig2BackM)==0;double Was2=Rig2BackM;
   for(double A=0;A<=Rig2BackS;A+=.25){const double O=BackOffsetFor(A,Rig2BackS,Rig2BackM);bMono2&=O<=Was2+1e-9&&O>=0;Was2=O;}
   // the old rig against its own numbers as they stood before (75 s, 7 m, 8.4 m from the gate, from 700 m; the stop from .45 to .6)
   const bool bOldSame=BackS==75.&&BackM==7.&&RestM==8.4&&ApproachM==700.&&BackOffset(-1)==7.&&BackOffset(0)==7.&&FMath::IsNearlyEqual(BackOffset(33.75),2.8,1e-9)
    &&FMath::IsNearlyEqual(BackOffset(45.),2.8,1e-9)&&BackOffset(75.)==0.&&Backing(33.7)&&!Backing(33.8)&&!Backing(44.9)&&Backing(45.)&&!Backing(75.);
   Check(bMono2&&bOldSame&&BackOffsetFor(Rig2BackS*.5,Rig2BackS,Rig2BackM)>0&&BackOffsetFor(Rig2BackS*.5,Rig2BackS,Rig2BackM)<Rig2BackM*.5&&Rig2BackS>=40&&Rig2BackM>=BackM,
    TEXT("(d2) the new rig backs its 14 m in two pulls over at least 40 s, never forward; the old rig's measures unchanged"));
   int32 Jolts=0;double WasJ=-1;for(double A=0;A<=Rig2BackS+5;A+=.1){Jolts+=Jolt(WasJ,A,Rig2BackS)?1:0;WasJ=A;}
   Check(Jolts==4&&!Jolt(5,5,Rig2BackS)&&!Jolt(6,5,Rig2BackS)&&Jolt(-1,0,Rig2BackS)&&ReverseLit(0)&&ReverseLit(Rig2BackS*.5)&&ReverseLit(Rig2BackS+Rig2HoldS-.1)&&!ReverseLit(Rig2BackS+Rig2HoldS)&&!ReverseLit(-1),
    TEXT("(d2) four jolts (each pull starting and stopping), the reverse lamps lit from the first pull through the stop until 20 s after the last"));
   Check(CattleRig2()&&Rig2StartM==260.&&Rig2CloseM==60.&&Rig2BackS==48.&&Rig2BackM==14.&&Rig2HoldS==20.&&Rig2WaitS==300.,
    TEXT("(d2) s47.events.CattleRig2 is 1 as shipped with the 260 m / 60 m triggers, 14 m / 48 s backing and 20 s reverse-lamp hold"));
   // Rig2 geometry and hitch contract (three-space metres: +z forward/nose, +y up, +x left):
   // 1966 C10 pickup (4.90 m long) at Rig2PickupZ; SM_Yard_StockTrailer (body [-2.48, +2.45], coupler [+2.45, +3.87] along +x)
   // rotated by -HALF_PI at z = -4.85 so tongue +x aims +z toward the pickup ball without overlapping the pickup body or the gate.
   constexpr double C10HalfLen=2.45,TrailerZ=-4.85,TrailerBodyMinX=-2.48,TrailerBodyMaxX=2.45,TrailerCouplerMaxX=3.87,PatronSeatHipsM=.5928;
   const double PickupRearZ=Rig2PickupZ-C10HalfLen,TrailerFrontZ=TrailerZ+TrailerBodyMaxX,TrailerTailZ=TrailerZ+TrailerBodyMinX,CouplerTipZ=TrailerZ+TrailerCouplerMaxX;
   const bool bNoOverlap=PickupRearZ>TrailerFrontZ+1.0&&CouplerTipZ<=PickupRearZ+0.05&&CouplerTipZ>=PickupRearZ-0.25&&RestM+TrailerTailZ>0.5;
   const FVector DriverLook=S47Three::Euler(0,Rig2DriverTurn,0).RotateVector(FVector(0,0,1));
   const bool bDriverSeated=Rig2SeatX>.2&&Rig2SeatX<.7&&Rig2SeatZ>=Rig2PickupZ-.5&&Rig2SeatZ<=Rig2PickupZ+.8
    &&Rig2SeatY>.05&&Rig2SeatY<.35&&(Rig2SeatY+PatronSeatHipsM)<1.&&Rig2DriverTurn<0.&&Rig2DriverTurn>-HALF_PI
    &&DriverLook.Z>.5&&DriverLook.X<-.2;
   bool bRigidYaw=true;
   for(const double RigYaw:{0.,1.2,UE_DOUBLE_PI,4.7})
   {
    const FQuat RigTurn=S47Three::Euler(0,RigYaw,0);
    const FVector PickupPos=RigTurn.RotateVector(FVector(0,0,Rig2PickupZ));
    const FVector TrailerPos=RigTurn.RotateVector(FVector(0,0,TrailerZ));
    const FVector SeatPos=RigTurn.RotateVector(FVector(Rig2SeatX,Rig2SeatY,Rig2SeatZ));
    bRigidYaw&=FMath::IsNearlyEqual(FVector::Dist(PickupPos,TrailerPos),Rig2PickupZ-TrailerZ,1e-6)
     &&FMath::IsNearlyEqual(FVector::Dist(SeatPos,PickupPos),FVector(Rig2SeatX,Rig2SeatY,Rig2SeatZ-Rig2PickupZ).Size(),1e-6);
   }
   Check(bNoOverlap&&bDriverSeated&&bRigidYaw,
    TEXT("(d2) pickup, trailer hitch and left-bench driver looking over right shoulder align cleanly with no overlap across gate yaws"));
   const double Pull1End=Rig2BackS*.45,Pull2Start=Rig2BackS*.6,HoldEnd=Rig2BackS+Rig2HoldS;
   const double StopOffset=Rig2BackM*.4;
   const bool bPullCurve=BackingFor(.1,Rig2BackS)&&BackingFor(Pull1End-.1,Rig2BackS)&&!BackingFor(Pull1End,Rig2BackS)&&!BackingFor(Rig2BackS*.5,Rig2BackS)
    &&!BackingFor(Pull2Start-.1,Rig2BackS)&&BackingFor(Pull2Start,Rig2BackS)&&BackingFor(Rig2BackS-.1,Rig2BackS)&&!BackingFor(Rig2BackS,Rig2BackS)
    &&FMath::IsNearlyEqual(BackOffsetFor(Pull1End,Rig2BackS,Rig2BackM),StopOffset,1e-9)
    &&FMath::IsNearlyEqual(BackOffsetFor(Rig2BackS*.5,Rig2BackS,Rig2BackM),StopOffset,1e-9)
    &&FMath::IsNearlyEqual(BackOffsetFor(Pull2Start,Rig2BackS,Rig2BackM),StopOffset,1e-9)
    &&BackOffsetFor(Rig2BackS,Rig2BackS,Rig2BackM)==0.;
   const double InfVal=std::numeric_limits<double>::infinity();
   const bool bRevWindow=ReverseLit(0.)&&ReverseLit(Pull1End)&&ReverseLit(Rig2BackS*.5)&&ReverseLit(Rig2BackS)&&ReverseLit(HoldEnd-.05)
    &&!ReverseLit(-.01)&&!ReverseLit(HoldEnd)&&!ReverseLit(NotANumber)&&!ReverseLit(InfVal);
   Check(bPullCurve&&bRevWindow,
    TEXT("(d2) two-pull backing curve pauses at 5.6 m between 21.6 s and 28.8 s, finishes at 48 s, and keeps reverse lamps lit until 68 s"));
  }
  const FString All=FString::Join(CbLines(TEXT("the windmill")),TEXT(" "))+DaleLine(TEXT("the windmill"))+CallNote(TEXT("23:10"),TEXT("the windmill"))+Record(TEXT("23:40"),TEXT("the windmill"),true)+NowRow(TEXT("a mile north of SARO"))+MapSaid(TEXT("M"));
  const FString Low=All.ToLower();
  Check(!Low.Contains(TEXT("47"))&&!Low.Contains(TEXT("taken"))&&!Low.Contains(TEXT("alien"))&&!Low.Contains(TEXT("ufo"))&&!Low.Contains(TEXT("nobody in it"))&&All.Contains(TEXT("the windmill"))
   &&Record(TEXT("23:40"),TEXT("x"),false).EndsWith(TEXT("holding there."))&&Record(TEXT("23:40"),TEXT("x"),true).EndsWith(NearLine())&&FString(RecordKey)!=FString(CallKey).Left(FCString::Strlen(RecordKey)),
   TEXT("(d) its words name the place and explain nothing; the far record is the lights only, the near one what was made out; the call's note is no night record"));
 }
 { // (e) PHOTO-GRADE-20261124
  FGradeIn Far;Far.Size=.03;Far.DistM=120;Far.Centre=FVector2D(.85,.2);
  FGradeIn Plain;Plain.Size=.08;Plain.DistM=45;
  FGradeIn Near;Near.Size=.2;Near.DistM=10;
  FGradeIn NearWatched=Near;NearWatched.bWatching=true;NearWatched.bLandmark=true;
  FGradeIn Late;Late.Size=.1;Late.DistM=25;Late.bComing=true;Late.bWatching=true;
  FGradeIn LateFar=Late;LateFar.DistM=90;LateFar.Size=.05;
  Check(Grade(),TEXT("(e) s47.photo.Grade is 1 as shipped (Tom 24 Nov)"));
  // (the rules as they were: s47.photo.UnseenGrade 0)
  Check(GradeOfFor(Far,false)==GradeFaint&&GradeOfFor(Plain,false)==GradeFair&&GradeOfFor(Near,false)==GradeClear&&GradeOfFor(NearWatched,false)==GradeClose&&GradeOfFor(Late,false)==GradeClose,
   TEXT("(e) far and off to the side FAINT; a plain frame FAIR; near and centred CLEAR; near with it watching and a landmark, or late, CLOSE (UnseenGrade 0)"));
  FGradeIn Safe=Near;Safe.bLandmark=true;
  Check(GradeOfFor(Safe,false)==GradeClear&&GradeOfFor(LateFar,false)<=GradeClear,TEXT("(e) UnseenGrade 0: CLOSE is never had without the danger: near, centred and a landmark with nothing watching is CLEAR, and a late frame from far is no more"));
  FGradeIn Ran=NearWatched;Ran.HandSpeed=4;FGradeIn Walked=Near;Walked.HandSpeed=1.6;FGradeIn Speck=Near;Speck.Size=.02;Speck.DistM=5;
  for(const bool bRule:{false,true})
   Check(GradeOfFor(Ran,bRule)<GradeClose&&GradeOfFor(Walked,bRule)<GradeOfFor(Near,bRule)&&GradeOfFor(Speck,bRule)<=GradeFair,
    FString::Printf(TEXT("(e) a frame taken at a run or walking grades lower; a speck in the frame grades low however near (UnseenGrade %d)"),bRule?1:0));
  FGradeIn Zoom;Zoom.Size=.32;Zoom.Centre=FVector2D(.5,.5); // no distance known: the size in the frame stands for it
  Check(GradePointsFor(Zoom,false)==4&&GradePointsFor(Zoom,true)==4&&GradeOfFor(Zoom,true)==GradeClear,TEXT("(e) without a distance the size in the frame grades nearness, and is never counted unseen (the long lens is no way round it)"));
  // PHOTO-SNEAK-20261130 (1): near and unnoticed grades best
  Check(UnseenGrade()&&FlashClose(),TEXT("PHOTO-SNEAK: s47.photo.UnseenGrade and FlashClose are 1 as shipped (Tom 30 Nov)"));
  Check(Unseen(Near)&&!Unseen(NearWatched)&&!Unseen(Late)&&!Unseen(Plain)&&!Unseen(Zoom)&&!Unseen(Speck),TEXT("PHOTO-SNEAK (1): unseen is a placed subject within 30 m, not watching, not coming, not a speck"));
  Check(GradeOfFor(Near,true)==GradeClose&&GradeOfFor(Safe,true)==GradeClose&&GradeOfFor(NearWatched,true)==GradeClear&&GradeOfFor(Late,true)==GradeClear&&GradeOfFor(LateFar,true)==GradeFair
   &&GradeOfFor(Far,true)==GradeFaint&&GradeOfFor(Plain,true)==GradeFair&&GradeOfFor(Near,true)>GradeOfFor(NearWatched,true),
   TEXT("PHOTO-SNEAK (1): with UnseenGrade 1 a near, centred frame nobody noticed is CLOSE; the same frame with it watching is CLEAR, a late one CLEAR, a late one from far FAIR"));
  Check(GradeOf(Near)==GradeOfFor(Near,UnseenGrade())&&GradePoints(NearWatched)==GradePointsFor(NearWatched,UnseenGrade()),TEXT("PHOTO-SNEAK (1): the game's grade is the rule its switch names"));
  // PHOTO-SNEAK-20261130 (3): the flash on a near subject
  Check(FlashGradeFor(GradeFair,true,10,true)==GradeClose&&FlashGradeFor(GradeFaint,true,S47CameraKit::FlashLightM,true)==GradeClose&&FlashGradeFor(GradeClose,true,5,true)==GradeClose
   &&FlashGradeFor(GradeFair,true,S47CameraKit::FlashLightM+.5,true)==GradeFair&&FlashGradeFor(GradeFair,false,10,true)==GradeFair&&FlashGradeFor(GradeFair,true,-1,true)==GradeFair
   &&FlashGradeFor(GradeNone,true,10,true)==GradeNone&&FlashGradeFor(GradeFair,true,10,false)==GradeFair,
   TEXT("PHOTO-SNEAK (3): with FlashClose 1 a flash frame of a subject within 16 m grades at least CLOSE; beyond the flash, without it, unplaced or ungraded, as before; FlashClose 0 as before"));
  Check(GradedPay(20,GradeFaint)==15&&GradedPay(20,GradeFair)==20&&GradedPay(20,GradeClear)==25&&GradedPay(20,GradeClose)==32&&GradedPay(20,GradeNone)==20&&GradedPay(1,GradeFaint)==1&&GradedPay(0,GradeClose)==0,
   TEXT("(e) the grade multiplies the claim's pay x0.75, x1, x1.25, x1.6; an ungraded (older) frame pays as before; never under $1"));
  bool bWords=true;TArray<FString> Said;
  for(int32 G=GradeFaint;G<=GradeClose;++G){bWords&=!GradeWord(G).IsEmpty()&&GradeBackLine(G).Contains(GradeWord(G));Said.Add(GradeBackLine(G));}
  Said.Add(GradeSlipLine(GradeClose,20,32));
  Check(bWords&&GradeWord(GradeNone).IsEmpty()&&GradeBackLine(GradeNone).IsEmpty()&&GradeSlipLine(GradeFair,20,20).IsEmpty()&&GradeSlipLine(GradeClose,20,32).Contains(TEXT("CLOSE"))&&S47Dossier::LintWords(Said).IsEmpty(),
   TEXT("(e) four named grades on the back in plain words; nothing for an ungraded frame or a pay the grade did not change"));
  FS47AlbumShot G1;G1.Id=TEXT("free3@9000");G1.Grade=GradeClear;
  Check(GradeNow(nullptr,G1,.2,FBox2D(ForceInit),TOptional<FVector>())==GradeNone,TEXT("(e) nothing is graded without a game"));
 }
 { // (f) FELT-0212: the live viewfinder, the steady hand and the shutter's feel
  Check(LiveFocus()&&HoldSteady()&&ShutterFeel(),TEXT("FELT-0212: s47.photo.LiveFocus, HoldSteady and ShutterFeel are 1 as shipped"));
  FGradeIn Far;Far.Size=.03;Far.DistM=120;Far.Centre=FVector2D(.85,.2);
  FGradeIn Mid;Mid.Size=.08;Mid.DistM=45;
  FGradeIn Near;Near.Size=.2;Near.DistM=10;
  FGradeIn Late;Late.Size=.1;Late.DistM=25;Late.bComing=true;Late.bWatching=true;
  FGradeIn Zoom;Zoom.Size=.32;
  FGradeIn Ran=Near;Ran.HandSpeed=4;
  bool bSame=true;
  for(FGradeIn In:{Far,Mid,Near,Late,Zoom,Ran})for(const double Held:{0.,.7,1.5,3.})
  {
   In.SteadyFor=Held;
   const FPreview P=PreviewIn(In,true,.3);
   bSame&=P.Grade==GradeOf(In)&&P.Points==GradePoints(In)&&P.bSubject;
  }
  Check(bSame,TEXT("FELT-0212 (1): the viewfinder's preview grades exactly as the shutter does (GradeOf) for the same frame, held or not"));
  // FELT-0212 (review): the shared path. GradeNow and the live finder both fill the judging by JudgeFrame and GradeNow returns
  // ShutterGrade; without the flash the preview is that grade for the same frame, judged the same way
  {
   bool bShared=true;
   const double HandWas=HandSpeed(),SteadyWas=SteadyNow(),TurnWas=TurnNow();
   NoteHand(.1);NoteSteady(SteadyHoldS+.2);NoteTurn(2.);
   for(FGradeIn In:{Far,Mid,Near,Late,Zoom,Ran})
   {
    JudgeFrame(nullptr,In,TOptional<FVector>());
    bShared&=In.HandSpeed==.1&&In.SteadyFor==SteadyHoldS+.2&&In.TurnRate==2.;
    bShared&=PreviewIn(In,true,0).Grade==ShutterGrade(In,false)&&ShutterGrade(In,true)>=PreviewIn(In,true,0).Grade;
   }
   NoteHand(HandWas);NoteSteady(SteadyWas);NoteTurn(TurnWas);
   FGradeIn Lit=Near;Lit.DistM=S47CameraKit::FlashLightM-1;
   Check(bShared&&ShutterGrade(Lit,true)==FlashGradeFor(GradeOf(Lit),true,Lit.DistM,FlashClose()),
    TEXT("FELT-0212 (review): the shutter's grade (GradeNow's ShutterGrade) and the finder's preview come from the same judging (JudgeFrame); they differ only by the flash, which only raises"));
  }
  const FPreview None=PreviewIn(Near,false,.5);
  Check(!None.bSubject&&None.Grade==GradeNone&&None.Split==1.&&None.Band==0&&!None.bSteady&&None.Price==.5,TEXT("FELT-0212 (1): with nothing in the frame the patch stands open, no grade, the meter still reads the price"));
  Check(BandOf(Far)==0&&BandOf(Mid)==1&&BandOf(Late)==2&&BandOf(Near)==3&&BandOf(Zoom)==3&&SplitFor(0)>SplitFor(1)&&SplitFor(1)>SplitFor(2)&&SplitFor(2)>SplitFor(3)&&SplitFor(3)==0.,
   TEXT("FELT-0212 (1): the rangefinder closes in steps as the subject comes inside 70, 30 and 12 m (by its size without a distance), shut at the nearest"));
  FGradeIn Speck=Near;Speck.Size=.02;Speck.DistM=5;
  Check(BandOf(Speck)<=1,TEXT("FELT-0212 (1): a speck never closes the patch, however near (the grade's own rule)"));
  Check(PriceOf(0,0)==0.&&PriceOf(.4,0)==.4&&PriceOf(0,75)==1.&&PriceOf(.2,37.5)==.5&&PriceOf(2,200)==1.&&PriceOf(-1,-5)==0.,TEXT("FELT-0212 (1): the meter's price is the stronger of the omens near and the attention against the visit's number, 0 to 1"));
  // (2) the steady point
  FGradeIn Plain;Plain.Size=.1;Plain.DistM=25; // 2 for within 30 m, 1 centred: FAIR with nothing watching (UnseenGrade 0)
  FGradeIn Held=Plain;Held.SteadyFor=SteadyHoldS;FGradeIn Short=Plain;Short.SteadyFor=SteadyHoldS-.1;FGradeIn Walked=Held;Walked.HandSpeed=1.;
  bool bOld=true;
  for(const bool bUnseen:{false,true})for(FGradeIn In:{Far,Mid,Near,Late,Zoom,Ran,Plain,Walked})
  {
   In.SteadyFor=0;const int32 Before=GradePointsFor(In,bUnseen,false);
   In.SteadyFor=5;bOld&=GradePointsFor(In,bUnseen,false)==Before&&GradePointsFor(In,bUnseen)==Before;
  }
  Check(bOld,TEXT("FELT-0212 (2): s47.photo.HoldSteady 0 gives the old points, held or not"));
  Check(GradePointsFor(Held,true,true)==GradePointsFor(Held,true,false)+SteadyPoints&&GradePointsFor(Short,true,true)==GradePointsFor(Short,true,false)&&GradePointsFor(Walked,true,true)==GradePointsFor(Walked,true,false)
   &&GradeOfFor(Held,false,true)==GradeClear&&GradeOfFor(Held,false,false)==GradeFair,
   TEXT("FELT-0212 (2): held still 1.5 s on it grades a point higher (a plain frame FAIR to CLEAR); a moment less, or walking, nothing"));
  FGradeIn Turned=Held;Turned.TurnRate=SteadyTurnDeg+1;
  Check(GradePointsFor(Turned,false,true)==GradePointsFor(Turned,false,false),TEXT("FELT-0212 (review): the steady point is never had while the view is turning"));
  {
   double S=0;for(int32 I=0;I<100;++I)S=SteadyStep(S,.05,true,0.);
   const bool bCap=FMath::IsNearlyEqual(S,SteadyMostS,1e-9);
   const double Hitch=SteadyStep(0,2.,true,0.);
   const double Turn=SteadyStep(SteadyMostS,.016,true,SteadyTurnDeg+.5);
   const double Drift=SteadyStep(SteadyMostS,.1,false,0.);
   double Re=0;for(double T=0;T<SteadyHoldS-.2;T+=.05)Re=SteadyStep(Re,.05,true,0.);
   Check(bCap&&Hitch==SteadyStepS&&Turn==0.&&Drift<SteadyMostS&&Drift>0&&!SteadyEarned(Re)&&SteadyStep(-1,.05,true,0.)>0&&SteadyStep(1,std::numeric_limits<double>::quiet_NaN(),true,0.)==1.,
    TEXT("FELT-0212 (review): the held time is capped at 2 s (nothing banked), a hitch counts a tenth of a second at most, a turn past 7 degrees a second wipes it, and a new aim must be held the full 1.5 s again"));
  }
  const FPreview PH=PreviewIn(Held,true,0),PS=PreviewIn(Short,true,0),PW=PreviewIn(Walked,true,0);
  Check(PH.bSteady&&PH.Steady01==1.&&!PS.bSteady&&PS.Steady01>.9&&PS.Steady01<1.&&!PW.bSteady&&PW.Steady01==0.,TEXT("FELT-0212 (2): the STEADY needle reaches its mark exactly when the point is earned, and drops for a moving hand"));
  Check(!AttentionTell(.25)&&!AttentionTell(TellRise-.01)&&AttentionTell(1.)&&!AttentionTell(std::numeric_limits<double>::quiet_NaN()),
   TEXT("FELT-0212 (4): a jump of the attention (a photograph noticed: 1 point and up) slams the meter; a stare's creep (0.15 a quarter second) does not"));
  // (3) the shutter's feel
  // (as FELT-0212 had it: s47.photo.ShutterQuietCaught 0; the quiet rule is checked after)
  const auto FeelOld=[](EShot Sh,bool bH,int32 G,bool bN){return FeelOfFor(Sh,bH,G,bN,false);};
  const FShutterFeel Hot=FeelOld(EShot::Caught,true,GradeClose,true),Got=FeelOld(EShot::Caught,false,GradeFair,true),Black=FeelOld(EShot::Empty,false,GradeNone,true),
   Day=FeelOld(EShot::Empty,false,GradeNone,false),Dk=FeelOld(EShot::Dark,false,GradeNone,true),Sp=FeelOld(EShot::Speck,false,GradeNone,true),Kp=FeelOld(EShot::Kept,false,GradeFair,true);
  const FShutterFeel Un=FeelOld(EShot::Unknown,false,GradeNone,true);
  bool bQuiet=true;
  for(const FShutterFeel& Q:{Black,Day,Dk,Sp})bQuiet&=Q.Line.IsEmpty()&&Q.Stamp.IsEmpty()&&Q.bDead&&!Q.bWhite&&Q.Beats==0&&Q.Clicks==1;
  Check(Hot.bWhite&&Got.bWhite&&Hot.Beats>Got.Beats&&Got.Beats>0&&Got.Clicks==2&&Hot.Hold>Black.Hold&&Got.Hold>Black.Hold&&!Got.bDead&&!Hot.bDead
   &&Hot.Stamp==TEXT("HOT FRAME")&&!Got.Line.IsEmpty()&&bQuiet&&Kp.Line.IsEmpty()&&!Un.bDead&&!Un.bWhite&&Un.Beats==0&&Un.Line.IsEmpty()&&Un.Stamp.IsEmpty(),
   TEXT("FELT-0212 (3): a frame that caught something is held white, wound on twice over a heartbeat (two for a hot one), and said so; an empty, black or far-off one is never named at the shutter (SHUTTER-QUIET), only its dead click; an unjudged one is the plain shutter"));
  bool bNoGrade=true;
  for(const FString& L:{Hot.Line,Got.Line,Black.Line,Day.Line,Dk.Line,Sp.Line})for(int32 G=GradeFaint;G<=GradeClose;++G)bNoGrade&=!L.Contains(GradeWord(G));
  Check(bNoGrade&&Hot.Line.Contains(TEXT("HOT FRAME"))&&FeltShutterLineFor(EShot::Kept,false,false).IsEmpty()&&FeltShutterLineFor(EShot::Dark,false,false).IsEmpty()&&FeltShutterLineFor(EShot::Empty,true,false).IsEmpty()
   &&S47Dossier::LintWords({Hot.Line,Got.Line,Black.Line,Day.Line,Dk.Line,Sp.Line,Hot.Stamp,Got.Stamp,Black.Stamp,Dk.Stamp,Sp.Stamp,Kp.Stamp}).IsEmpty(),
   TEXT("FELT-0212 (3): the shutter's words say what is in the frame, never its grade (that stays on the print), in plain words"));
  bool bClean=true;
  for(const FString& L:{Hot.Line,Got.Line,Black.Line,Day.Line,Dk.Line,Sp.Line})
  {
   const FString Low=L.ToLower();
   for(const TCHAR* W:{TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("47"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("taken"),TEXT("the event")})bClean&=!Low.Contains(W);
  }
  Check(bClean,TEXT("FELT-0212 (3): none of the shutter's words is on the happenings' list"));
  // HORROR-SETS-20261202 (critique 7): s47.photo.ShutterQuietCaught
  {
   const FShutterFeel QGot=FeelOfFor(EShot::Caught,false,GradeClose,true,true),QHot=FeelOfFor(EShot::Caught,true,GradeClose,true,true),QBlack=FeelOfFor(EShot::Empty,false,GradeNone,true,true);
   const FString PlainWords=S47PhotoOwn::ShutterLine(0,true);
   Check(ShutterQuietCaught(),TEXT("HORROR-SETS: s47.photo.ShutterQuietCaught is 1 as shipped"));
   Check(QGot.Clicks==2&&QGot.Beats==0&&!QGot.bWhite&&!QGot.bDead&&QGot.Stamp.IsEmpty()&&QGot.Line==PlainWords&&!QGot.Line.Contains(TEXT("Something"))
    &&QGot.Line==S47PhotoOwn::DarkShutterLine(true),
    TEXT("HORROR-SETS (7): a caught frame nobody watched is only wound on twice: no words but the plain ones every frame gets, no stamp, no white hold, no heartbeat"));
   Check(QHot.Stamp==TEXT("HOT FRAME")&&QHot.Beats==Hot.Beats&&QHot.bWhite&&QHot.Line==Hot.Line&&QBlack.bDead&&QBlack.Stamp.IsEmpty()&&QBlack.Line.IsEmpty()&&QBlack.Clicks==1,
    TEXT("HORROR-SETS (7): a hot frame keeps its heartbeat, its white hold and HOT FRAME; an empty one keeps its dead click (SHUTTER-QUIET)"));
   const FShutterFeel OGot=FeelOfFor(EShot::Caught,false,GradeFair,true,false);
   Check(OGot.Stamp==TEXT("IN FRAME")&&OGot.Beats==1&&OGot.bWhite&&OGot.Line.Contains(TEXT("Something in the frame.")),TEXT("HORROR-SETS (7): s47.photo.ShutterQuietCaught 0: the caught frame as FELT-0212 (IN FRAME, a heartbeat, its words)"));
  }
  // HORROR-SETS-20261202 (critique 8): the meter lies a little
  {
   Check(MeterLies(),TEXT("HORROR-SETS: s47.photo.MeterLies is 1 as shipped"));
   bool bAsIs=true,bBand=true,bRepeat=true,bMoves=false,bNoFalseOff=true;
   int32 Slots=0,Twitched=0;
   for(int32 Seed:{3,47,1986})
   {
    for(double T=0;T<600.;T+=.05)
    {
     for(const double P:{0.,.2,.5,.9})
     {
      bAsIs&=MeterReading(P,T,Seed,false)==P;
      const double R=MeterReading(P,T,Seed,true);
      bRepeat&=R==MeterReading(P,T,Seed,true);
      if(!FalseTwitchAt(T,Seed))bBand&=R>=P*(1.-MeterJitter)-1e-9&&R<=FMath::Min(1.,P*(1.+MeterJitter))+1e-9;
      else bNoFalseOff&=R>=FMath::Min(1.,P*(1.-MeterJitter));
      bMoves|=P>0&&FMath::Abs(R-P)>P*.05;
     }
    }
    for(int32 Slot=0;Slot<400;++Slot)
    {
     ++Slots;bool bAny=false;
     for(double T=Slot*FalseSlotS;T<(Slot+1)*FalseSlotS;T+=.05)bAny|=FalseTwitchAt(T,Seed);
     Twitched+=bAny?1:0;
    }
   }
   const double Share=double(Twitched)/double(FMath::Max(1,Slots));
   Check(bAsIs&&bBand&&bRepeat&&bMoves&&bNoFalseOff,TEXT("HORROR-SETS (8): the needle wanders within 15 % of the price either way, the same for the same night and moment; s47.photo.MeterLies 0: the price exactly"));
   Check(Share>.18&&Share<.32&&MeterReading(0.,1.,47,true)>=0.&&MeterReading(std::numeric_limits<double>::quiet_NaN(),1.,47,true)==0.,
    FString::Printf(TEXT("HORROR-SETS (8): about one window in four (%.0f %%) the needle twitches up with nothing behind it"),Share*100.));
  }
  NoteSteady(-3);const bool bZero=SteadyNow()==0.;NoteSteady(2);const bool bTwo=SteadyNow()==2.;NoteSteady(0);
  Check(bZero&&bTwo&&SteadyNow()==0.,TEXT("FELT-0212 (2): the held time is never below nothing, and is put back after the test"));
 }
 return bOk;
}
}
